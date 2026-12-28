from __future__ import annotations

import re
import sys
from pathlib import Path
from typing import TypeAlias

ROOT = Path(__file__).resolve().parents[1]
SOURCE_PATH = ROOT / "taskbar-system-info.wh.cpp"
README_PATH = ROOT / "README.md"
BUILD_PATH = ROOT / "build.ps1"
METRICS_SMOKE_PATH = ROOT / "tests" / "metrics-smoke.cpp"

SettingValue: TypeAlias = str | int | bool | list[dict[str, str]]
Setting: TypeAlias = dict[str, SettingValue]


def extract_block(source: str, name: str) -> str:
    match = re.search(
        rf"// =={re.escape(name)}==\s*/\*\s*(.*?)\s*\*/\s*// ==/{re.escape(name)}==",
        source,
        re.DOTALL,
    )
    if not match:
        raise AssertionError(f"Missing {name} block")
    return match.group(1)


def extract_cpp_function(source: str, name: str) -> str:
    match = re.search(rf"^.*\b{re.escape(name)}\s*\([^;]*$", source, re.MULTILINE)
    if not match:
        raise AssertionError(f"Missing C++ function: {name}")
    start = match.start()
    opening_brace = source.find("{", match.start())
    if opening_brace < 0:
        raise AssertionError(f"Missing body for C++ function: {name}")
    depth = 0
    for index in range(opening_brace, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[start : index + 1]
    raise AssertionError(f"Unterminated C++ function: {name}")


def canonical_cpp(value: str) -> str:
    value = re.sub(r"/\*.*?\*/", "", value, flags=re.DOTALL)
    value = re.sub(r"//.*", "", value)
    return re.sub(r"\s+", "", value)


def parse_metadata(source: str) -> dict[str, str]:
    match = re.search(
        r"// ==WindhawkMod==\s*(.*?)\s*// ==/WindhawkMod==",
        source,
        re.DOTALL,
    )
    if not match:
        raise AssertionError("Missing WindhawkMod metadata block")

    metadata: dict[str, str] = {}
    for key, value in re.findall(r"^//\s+@(\S+)\s+(.+?)\s*$", match.group(1), re.MULTILINE):
        metadata[key] = value
    return metadata


def parse_scalar(value: str) -> str | int | bool:
    value = value.strip()
    if len(value) >= 2 and value[0] == value[-1] == '"':
        return value[1:-1]
    if value == "true":
        return True
    if value == "false":
        return False
    if re.fullmatch(r"-?\d+", value):
        return int(value)
    return value


def parse_settings(block: str) -> list[Setting]:
    """Parse the deliberately small YAML subset used by Windhawk settings.

    Keeping this validator dependency-free is useful on a fresh Windows system,
    where the bundled Python doesn't necessarily include PyYAML.
    """
    settings: list[Setting] = []
    current: Setting | None = None
    current_options: list[dict[str, str]] | None = None

    for line_number, raw_line in enumerate(block.splitlines(), 1):
        if not raw_line.strip():
            continue

        setting_match = re.fullmatch(r"- ([^:]+):\s*(.*)", raw_line)
        if setting_match:
            current = {
                setting_match.group(1): parse_scalar(setting_match.group(2))
            }
            settings.append(current)
            current_options = None
            continue

        if current is None:
            raise AssertionError(
                f"Settings line {line_number} appears before the first setting"
            )

        property_match = re.fullmatch(r"  (\$[^:]+(?::[^:]+)?):\s*(.*)", raw_line)
        if property_match:
            key, value = property_match.groups()
            if value:
                current[key] = parse_scalar(value)
                current_options = None
            else:
                current_options = []
                current[key] = current_options
            continue

        option_match = re.fullmatch(r"  - ([^:]+):\s*(.*)", raw_line)
        if option_match and current_options is not None:
            current_options.append(
                {option_match.group(1): str(parse_scalar(option_match.group(2)))}
            )
            continue

        raise AssertionError(
            f"Unsupported settings syntax on line {line_number}: {raw_line!r}"
        )

    return settings


def main() -> int:
    source = SOURCE_PATH.read_text(encoding="utf-8")
    repository_readme = README_PATH.read_text(encoding="utf-8")
    embedded_readme = extract_block(source, "WindhawkModReadme")
    for heading, following in [
        ("## Moving and saved positions", "## Placement and spacing"),
        ("## Placement and spacing", "## Metrics and alerts"),
        ("## Metrics and alerts", "## Temperature providers"),
        ("## Temperature providers", "## Setting up HWiNFO temperatures"),
        ("## Setting up HWiNFO temperatures", "## Settings "),
        ("### Layout and sampling", "## Compatibility"),
    ]:
        assert (
            embedded_readme.split(heading, 1)[1].split(following, 1)[0]
            == repository_readme.split(heading, 1)[1].split(following, 1)[0]
        ), f"Embedded and repository README differ: {heading}"
    build_script = BUILD_PATH.read_text(encoding="utf-8")
    metrics_smoke = METRICS_SMOKE_PATH.read_text(encoding="utf-8")
    metadata = parse_metadata(source)

    expected = {
        "id": "taskbar-system-info",
        "version": "1.12.2",
        "author": "Yevhenii Starychenko",
        "github": "https://github.com/starychenko",
        "license": "GPL-3.0",
        "architecture": "x86-64",
    }
    for key, value in expected.items():
        assert metadata.get(key) == value, f"Unexpected @{key}: {metadata.get(key)!r}"

    assert metadata.get("name")
    assert metadata.get("description")
    assert metadata.get("name:uk-UA")
    assert metadata.get("description:uk-UA")

    # Windhawk links the mod with the options from its header. The local build
    # and all test builds of the production source must link the same libraries.
    libraries = re.findall(r"-l\w+", metadata["compilerOptions"])
    assert "-lws2_32" in libraries
    for script_path in (
        BUILD_PATH,
        ROOT / "tests" / "run-regression.ps1",
        ROOT / "tests" / "run-ui-smoke.ps1",
        ROOT / "tests" / "run-panel-smoke.ps1",
    ):
        script = script_path.read_text(encoding="utf-8")
        for library in libraries:
            assert f"'{library}'" in script, f"{script_path.name} misses {library}"

    settings = parse_settings(extract_block(source, "WindhawkModSettings"))
    assert len(settings) == 39, f"Expected 39 settings, got {len(settings)}"
    layout = next(item for item in settings if "preferredLayout" in item)
    assert layout["preferredLayout"] == "full"
    for key in ("$options", "$options:uk-UA"):
        assert {next(iter(option)) for option in layout[key]} == {
            "full", "noGraphs", "compactTwoRows", "compactOneRow"
        }
    for key in ("showCpuGraph", "showGpuGraph"):
        assert next(item for item in settings if key in item)[key] is True
    assert next(item for item in settings if "moveHotkey" in item)["moveHotkey"] == ""

    setting_keys: set[str] = set()
    for index, item in enumerate(settings):
        assert isinstance(item, dict), f"Setting #{index + 1} must be a mapping"
        value_keys = [key for key in item if not str(key).startswith("$")]
        assert len(value_keys) == 1, f"Setting #{index + 1} must have one value key"
        key = str(value_keys[0])
        assert key not in setting_keys, f"Duplicate setting: {key}"
        setting_keys.add(key)

        for localized_key in ("$name", "$name:uk-UA", "$description", "$description:uk-UA"):
            if localized_key in item:
                assert isinstance(item[localized_key], str), (
                    f"{key}.{localized_key} must be a string, got "
                    f"{type(item[localized_key]).__name__}"
                )

    monitor = next(item for item in settings if "monitor" in item)
    assert monitor["monitor"] == 1

    adaptive_colors = next(item for item in settings if "adaptiveColors" in item)
    assert adaptive_colors["adaptiveColors"] is True

    all_monitors = next(item for item in settings if "allMonitors" in item)
    assert all_monitors["allMonitors"] is False

    show_network = next(item for item in settings if "showNetwork" in item)
    assert show_network["showNetwork"] is False

    details_panel = next(item for item in settings if "detailsPanel" in item)
    assert details_panel["detailsPanel"] is False
    panel_background = next(item for item in settings if "panelBackground" in item)
    assert panel_background["panelBackground"] is True

    network_unit = next(item for item in settings if "networkUnit" in item)
    assert network_unit["networkUnit"] == "bytes"
    for options_key in ("$options", "$options:uk-UA"):
        options = network_unit.get(options_key)
        assert isinstance(options, list), f"networkUnit.{options_key} missing"
        assert {
            str(next(iter(option))) for option in options if isinstance(option, dict)
        } == {"bytes", "bits"}

    gpu_memory_mode = next(item for item in settings if "gpuMemoryMode" in item)
    assert gpu_memory_mode["gpuMemoryMode"] == "auto"
    for options_key in ("$options", "$options:uk-UA"):
        options = gpu_memory_mode.get(options_key)
        assert isinstance(options, list), f"gpuMemoryMode.{options_key} missing"
        assert {
            str(next(iter(option))) for option in options if isinstance(option, dict)
        } == {"auto", "dedicated", "shared"}

    temperature_source = next(
        item for item in settings if "temperatureSource" in item
    )
    assert temperature_source["temperatureSource"] == "auto"
    expected_temperature_sources = {
        "auto",
        "hwinfoAuto",
        "sharedMemory",
        "gadgetRegistry",
        "libreHardwareMonitor",
        "coreTemp",
        "windowsNative",
        "disabled",
    }
    for options_key in ("$options", "$options:uk-UA"):
        options = temperature_source.get(options_key)
        assert isinstance(options, list), f"temperatureSource.{options_key} missing"
        assert {
            str(next(iter(option))) for option in options if isinstance(option, dict)
        } == expected_temperature_sources

    memory_decimals = next(item for item in settings if "memoryDecimals" in item)
    assert memory_decimals["memoryDecimals"] == "vram"
    for option_key in ("$options", "$options:uk-UA"):
        options = memory_decimals[option_key]
        assert isinstance(options, list)
        assert [
            str(next(iter(option))) for option in options if isinstance(option, dict)
        ] == ["vram", "both", "none"]

    lhm_port = next(item for item in settings if "libreHardwareMonitorPort" in item)
    assert lhm_port["libreHardwareMonitorPort"] == 8085
    assert "constexpr int kDefaultLhmPort = 8085;" in source
    for item in settings:
        key = next(key for key in item if not key.startswith("$"))
        assert f'Setting(L"{key}")' in source, f"The setting {key} is never read"

    thermal_zone_aggregation = next(
        item for item in settings if "windowsThermalZoneAggregation" in item
    )
    assert thermal_zone_aggregation["windowsThermalZoneAggregation"] == "average"
    for options_key in ("$options", "$options:uk-UA"):
        options = thermal_zone_aggregation.get(options_key)
        assert isinstance(options, list), (
            f"windowsThermalZoneAggregation.{options_key} missing"
        )
        assert {
            str(next(iter(option))) for option in options if isinstance(option, dict)
        } == {"average", "hottest"}

    readme = extract_block(source, "WindhawkModReadme")
    assert "raw.githubusercontent.com/starychenko/windhawk-taskbar-system-info/" in readme
    for documentation_marker in (
        "## Quick start",
        "## Setting up HWiNFO temperatures",
        "Shared Memory Support",
        "Report to Gadget",
        "12 hours",
        "## Setting up LibreHardwareMonitor temperatures",
        "Options > Remote Web Server > Run",
        "## Setting up Core Temp temperatures",
        "## Troubleshooting",
        "[Cristian Figueiredo dos Santos](https://github.com/eusouocristian)",
    ):
        assert documentation_marker in readme
        assert documentation_marker in repository_readme
    # Every setting is described under its English name.
    for item in settings:
        assert f"| **{item['$name']}** |" in repository_readme, item["$name"]
    assert "WMI" not in readme
    assert "Cristian Figueiredo dos Santos (eusouocristian)" in source.split(
        "// ==WindhawkModReadme==", 1
    )[0]
    assert "## Settings guide" in readme
    assert "## Settings reference" in repository_readme

    assert "[[clang::no_destroy]] Grid g_widget{nullptr};" in source
    assert "std::optional<std::thread> g_metricsWorker" in source
    assert "std::shared_ptr<const ModSettings> CurrentSettings()" in source
    assert (
        "[[clang::no_destroy]] std::shared_ptr<const ModSettings>" not in source
    )
    assert "std::optional<std::list<LoadedRevoker>> g_loadedRevokers" in source
    assert "#elif defined(_M_ARM64)" in source
    assert "0xD503237F" in source
    assert "SendMessageW(window, message" in source
    assert "SendMessageTimeoutW(" not in source
    assert "void* context" in source
    assert "g_windowThreadDispatchMutex" not in source
    assert "g_windowThreadCallbackRegistry" in source
    assert "std::unordered_map<ULONG_PTR, WindowThreadCallbackContext*>" in source
    assert "g_nextWindowThreadCallbackToken" in source
    assert "static_cast<LPARAM>(callbackToken)" in source
    assert "attempt < 3" in source
    assert "ERROR_INVALID_HOOK_HANDLE" in source
    assert "size_t elementOffset = 0;" in source
    assert 'Wh_Log(L"Removing stale Taskbar System Info widget")' in source
    assert "HWiNFO_SENS_SM2" in source
    assert "ReadHwInfoSharedMemory" in source
    assert "Software\\\\HWiNFO64\\\\VSB" in source
    assert "enum class TemperatureSource" in source
    assert "case TemperatureSource::SharedMemory:" in source
    assert "case TemperatureSource::GadgetRegistry:" in source
    assert "case TemperatureSource::WindowsNative:" in source
    assert "case TemperatureSource::Disabled:" in source
    assert "NormalizeRegistryTemperature" in source
    assert '\\\\Thermal Zone Information(*)\\\\Temperature' in source
    assert "ReadWindowsThermalZones" in source
    assert "TemperatureProvider::WindowsThermalZones" in source
    assert "TemperatureProvider::WindowsD3dkmt" in source
    assert "D3DKMT_ADAPTER_PERFDATA" in source
    assert "D3DKMTQueryAdapterInfo" in source
    assert "kAdapterPerfDataQueryType = 62" in source
    assert "ReadWindowsGpuTemperature" in source
    assert 'value == L"windowsThermalZones"' not in source

    for helper_name in (
        "ToLower",
        "Contains",
        "NormalizeAdapterIdentity",
        "IdentityTokens",
        "HasDigit",
        "LooksLikeIntegratedGpu",
    ):
        assert canonical_cpp(extract_cpp_function(source, helper_name)) == canonical_cpp(
            extract_cpp_function(metrics_smoke, helper_name)
        ), f"Smoke-test helper drifted from production: {helper_name}"
    # LibreHardwareMonitor is asked over loopback by a client that cannot answer
    # an authentication request or follow a redirect, on its own thread.
    fetch = extract_cpp_function(source, "FetchLhmData")
    assert "address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);" in fetch
    assert "Authorization" not in source
    assert source.count("WSASocketW(") == 1
    for removed in ("winhttp", "wininet", "wbemidl", "iwbem", "getaddrinfo"):
        assert removed not in source.lower(), f"Unexpected dependency: {removed}"
    assert "[[clang::no_destroy]] LhmWorker g_lhm;" in source
    assert "catch (...)" in extract_cpp_function(source, "LhmWorkerProc")
    # Windhawk frees the module once. No thread may keep it or outlive it.
    assert "FreeLibrary" not in source
    assert "GET_MODULE_HANDLE_EX_FLAG_PIN" not in source
    assert "StopLhmWorker();" in extract_cpp_function(source, "CloseMetricSources")
    assert "FetchLhmData(" not in extract_cpp_function(
        source, "ReadLibreHardwareMonitor"
    )
    assert "static_assert(offsetof(HwInfoHeader, pollTime) == 12);" in source
    assert "static_assert(offsetof(HwInfoReadingPrefix, value) == 284);" in source

    temperature_dispatch = source[
        source.index("void ReadTemperatures(") : source.index("uint64_t FileTimeValue(", source.index("void ReadTemperatures("))
    ]
    assert "case TemperatureSource::HwInfoAuto:" in temperature_dispatch
    # An explicit source reads its own provider and nothing else.
    for source_case, readers in (
        ("HwInfoAuto", ["ReadHwInfoTemperatures"]),
        ("SharedMemory", ["ReadHwInfoSharedMemory"]),
        ("GadgetRegistry", ["ReadHwInfoGadgetRegistry"]),
        ("LibreHardwareMonitor", ["ReadLibreHardwareMonitor"]),
        ("CoreTemp", ["ReadCoreTempSharedMemory"]),
        ("WindowsNative", ["ReadWindowsGpuTemperature", "ReadWindowsThermalZones"]),
    ):
        body = temperature_dispatch.split(f"case TemperatureSource::{source_case}:", 1)[
            1
        ].split("break;", 1)[0]
        assert re.findall(r"\bRead\w+", body) == readers, source_case
    assert re.findall(
        r"\bRead\w+\(", extract_cpp_function(source, "ReadHwInfoTemperatures")
    ) == [
        "ReadHwInfoTemperatures(",
        "ReadHwInfoSharedMemory(",
        "ReadHwInfoGadgetRegistry(",
    ]
    # The catalog wants no request to LibreHardwareMonitor by default.
    assert temperature_dispatch.count("ReadLibreHardwareMonitor(") == 1
    assert "TemperatureSource::Auto" not in extract_cpp_function(
        source, "PrepareTemperatures"
    )
    assert "ResolveGpuTemperatureAdapterName(settings)" in temperature_dispatch
    assert "ReadHwInfoTemperatures(snapshot, settings, gpuAdapterName," in temperature_dispatch
    assert "LogHwInfoGpuTemperatureMismatch" in temperature_dispatch
    assert "if (!snapshot.gpuTemp)" in temperature_dispatch
    assert "ReadWindowsGpuTemperature(snapshot, settings);" in temperature_dispatch
    assert "if (!snapshot.cpuTemp)" in temperature_dispatch
    assert "ReadWindowsThermalZones(snapshot, settings);" in temperature_dispatch
    assert "kPdhCounterRetryInterval" in source
    assert "kPdhReadFailureThreshold" in source
    assert "RecordPdhReadFailure" in source
    assert "IsHardPdhArrayFailure" in source
    assert "PDH_CSTATUS_NO_INSTANCE" in source
    assert "g_pdhGpuSampleWasAvailable" not in source
    assert "g_pdhVramSampleWasAvailable" not in source
    assert "InvalidateGpuAdapterCache" in source
    assert "D3DKMTEnumAdapters2" in source
    assert "D3DKMT_ADAPTERREGISTRYINFO" in source
    assert "D3DKMT_SEGMENTSIZEINFO" in source
    assert "GetLiveD3dkmtAdapterInfo" in source
    assert "ResolveCurrentGpuAdapterInfo" in source
    assert "HasGpuAdapterIdentityChanged" not in source
    assert "g_lastResolvedGpuAdapterLuid" in source
    assert "g_gpuAdapterIdentityChanged" in source
    assert 'RecreatePdhSources(L"confirmed GPU adapter LUID change"' in source
    assert "!candidate.description.empty()" in source
    assert "AddPdhCounter(" in source
    assert "g_nextPdhCounterRetry" in source
    assert "TearDownTaskbarUi" in source
    assert "FindAnyWindowOnTaskbarThread" in source
    teardown = source[
        source.index("bool TearDownTaskbarUi()") : source.index("}  // namespace")
    ]
    assert "FindPrimaryTaskbarWindow()" in teardown
    assert 'Wh_Log(L"Initial taskbar UI teardown failed; will retry")' in source
    assert 'Wh_Log(L"Taskbar UI teardown retry failed")' in source
    assert 'GetModuleHandleW(L"gdi32.dll")' in source

    format_capacity = source[
        source.index("std::wstring FormatCapacity(") :
        source.index("enum class AlertLevel")
    ]
    assert "totalGb < 4.0 ? 0.05 : 0.15" in format_capacity
    assert "FormatFixed(totalGb, totalDecimals)" in format_capacity

    shared_memory_reader = source[
        source.index("void ReadHwInfoSharedMemory(") :
        source.index("std::optional<std::wstring> ReadRegistryString(")
    ]
    assert "HwInfoHeader header{};" in shared_memory_reader
    assert "std::memcpy(&header, view, sizeof(header));" in shared_memory_reader
    assert "HwInfoHeader verificationHeader{};" in shared_memory_reader
    assert "std::memcmp(&header, &verificationHeader," in shared_memory_reader
    assert "header->" not in shared_memory_reader
    assert "mappedSize >= sizeof(HwInfoHeader)" in shared_memory_reader
    assert "FixedAnsiToWide(reading.unit" not in shared_memory_reader
    assert "NormalizeHwInfoTemperature(" in shared_memory_reader
    assert "snapshot.cpuTemp = *value;" in shared_memory_reader
    assert "snapshot.gpuTemp = *value;" in shared_memory_reader
    assert shared_memory_reader.index("UnmapViewOfFile(view)") < shared_memory_reader.index(
        "FixedAnsiToWide("
    )
    assert "g_hwInfoInvalidUnitLogged" in shared_memory_reader
    assert "HwInfoSharedMemoryCache" in source
    assert "g_hwInfoSharedMemoryCache.cpuReadingIndex" in shared_memory_reader
    assert "g_hwInfoSharedMemoryCache.gpuReadingIndex" in shared_memory_reader
    assert "HwInfoReadingIdentity" in source
    assert "ReadingIdentity(raw.sensor, raw.reading) != *identity" in source
    assert "kHwInfoCachedReadingFailureLimit" not in source
    assert "cachedCpuReading" in shared_memory_reader
    assert "cachedGpuReading" in shared_memory_reader
    assert "fullScanCopied" in shared_memory_reader
    assert "kSharedMemoryRescanInterval" in shared_memory_reader
    assert "HwInfoRescanDelay(" in shared_memory_reader
    assert "kSharedMemoryPartialRescanInterval" not in source
    assert "GetHwInfoRescanInterval(" not in source
    assert "kHwInfoFastPartialRescanLimit" not in source
    assert "void ReadHwInfoGadgetRegistry(" in source
    assert "bool foundAny" not in source
    assert "HwInfoGadgetRegistryCache" in source
    assert "g_hwInfoGadgetRegistryCache.cpuIndex" in source
    assert "g_hwInfoGadgetRegistryCache.gpuIndex" in source
    assert "HwInfoGadgetReadingIdentity" in source
    assert "readCached(g_hwInfoGadgetRegistryCache.cpuIndex," in source
    assert "g_hwInfoGadgetRegistryCache.cpuIdentity, true, needsCpu" in source
    assert "readCached(g_hwInfoGadgetRegistryCache.gpuIndex," in source
    assert "g_hwInfoGadgetRegistryCache.gpuIdentity, false, needsGpu" in source
    assert "kGadgetRegistryRescanInterval" in source
    assert "kGadgetRegistryPartialRescanInterval" not in source
    assert "[[clang::no_destroy]] HwInfoGadgetRegistryCache" not in source

    normalize_temperature = source[
        source.index("std::optional<double> NormalizeTemperature(") :
        source.index("constexpr char HwInfoTemperatureUnit(")
    ]
    assert (
        "fahrenheit ? (value - 32.0) * 5.0 / 9.0 : value"
        in normalize_temperature
    )
    assert 'unit == L"c"' in normalize_temperature
    assert 'unit == L"f"' in normalize_temperature
    assert "celsiusValue < -50.0" in normalize_temperature

    hwinfo_unit_reader = source[
        source.index("constexpr char HwInfoTemperatureUnit(") :
        source.index("void ReadHwInfoSharedMemory(")
    ]
    assert "MultiByteToWideChar" not in hwinfo_unit_reader
    assert "unit[i] == 'C' || unit[i] == 'c'" in hwinfo_unit_reader
    assert "unit[i] == 'F' || unit[i] == 'f'" in hwinfo_unit_reader
    assert "kHwInfoRawCelsiusUnit" in hwinfo_unit_reader
    assert "kHwInfoRawFahrenheitUnit" in hwinfo_unit_reader
    assert "static_assert(HwInfoTemperatureUnit" in hwinfo_unit_reader

    assert "g_sharedVramCounter" in source
    assert 'L"\\\\GPU Adapter Memory(*)\\\\Shared Usage"' in source
    assert "enum class GpuMemoryMode" in source
    assert "UseSharedGpuMemory(*adapter, settings)" in source
    assert "kAdapterTypeQueryType = 15" in source
    assert "kHybridIntegratedAdapterFlag" in source
    assert "adapter.integrated" in source
    integrated_gpu_heuristic = source[
        source.index("bool LooksLikeIntegratedGpu(") :
        source.index("bool UseSharedGpuMemory(")
    ]
    assert "kMaximumIntegratedCarveout" in integrated_gpu_heuristic
    assert "adapter.sharedSystemMemory > adapter.dedicatedVideoMemory" in integrated_gpu_heuristic
    assert "NormalizeAdapterIdentity(adapter.description)" not in integrated_gpu_heuristic
    assert "vramTotalBytes" in source
    assert "bool gpuAdapterInstanceFound = false" in source
    assert "fresh query confirmed stale GPU counters" in source
    assert "vramAvailable && g_gpuCounter" in source
    assert "generic HWiNFO matching can" in source
    assert "!g_hasResolvedGpuAdapterIdentity" in source
    assert "bool gpuAvailable = false;" in source
    assert "SetTextIfChanged(view.texts[7], snapshot.gpuAvailable" in source
    assert 'L"--%"' in source
    assert "RecoverFromMissingGpuSample" in source
    assert "g_nextGpuAdapterResolve" in source
    assert 'L"No GPU adapter found; retrying automatically"' in source
    assert "RecordD3dkmtAdapterFailure" not in source
    assert "RecordPdhEmptyAdapterSample" not in source
    assert "g_nextPdhEmptyRecovery" not in source
    assert 'RecordPdhReadFailure(L"counter read")' in source
    assert "bool IsSoftPdhArrayAbsence(PDH_STATUS status)" in source
    assert "bool adapterSampleMissing" in source
    assert "IsSoftPdhArrayAbsence(vramReadStatus)" in source
    assert "HasGpuAdapterIdentityChanged(*adapter" not in source
    assert "g_unchangedGpuIdentityChecks" not in source
    assert "g_pdhGpuSampleWasAvailable && !gpuUsage" not in source
    assert "NeedsWindowsThermalZones" in source
    assert "PdhRemoveCounter(g_thermalZoneCounter)" in source
    assert 'L"\\\\Processor Information(_Total)\\\\% Processor Utility"' in source
    assert "ReadCpuUtility" in source
    assert "bool EnsurePdhQuery()" in source
    assert "bool EnsureCpuPdhQuery(const ModSettings& settings)" in source
    assert "if (EnsurePdhQuery())" in source
    assert "MetricsSnapshot CollectMetrics" in source
    assert "PublishMetrics(std::move(snapshot))" in source
    assert "g_cachedD3dkmtAdapterHandle" in source
    assert "GetD3dkmtAdapterHandle" in source
    native_temperature = source[
        source.index("void DeferGpuTemperatureRetry(") :
        source.index("bool MatchesGpuAdapter(")
    ]
    assert "InvalidateGpuAdapterCache" not in native_temperature
    assert "DeferGpuTemperatureRetry(status)" in native_temperature
    assert "g_gpuTemperatureRetry.nextAttempt" in native_temperature
    assert "g_gpuTemperatureRetry.adapterLuid" in native_temperature
    assert "constexpr int kMaxArrayReadAttempts = 4" in source
    assert "status != static_cast<PDH_STATUS>(PDH_MORE_DATA)" in source
    assert "std::optional<double> ReadCpuUsage()" in source
    assert "bool cpuAvailable = false;" in source
    assert "bool ramAvailable = false;" in source
    assert "snapshot.cpuAvailable" in source
    assert "snapshot.ramAvailable" in source
    assert "GpuAdapterIdentityScore" in source
    assert "GpuTemperatureScore(*sensor, *label, settings.gpuTempSensor," in source

    windows_thermal_reader_start = source.index(
        "void ReadWindowsThermalZones(",
        source.index("PDH_STATUS ReadPdhArray(")
    )
    windows_thermal_reader = source[
        windows_thermal_reader_start : source.index(
            "std::optional<double> ReadGpuUsage("
        )
    ]
    assert "PDH_CSTATUS_VALID_DATA" in windows_thermal_reader
    assert "kelvin < 200.0 || kelvin > 473.15" in windows_thermal_reader
    assert "ThermalZoneAggregation::Hottest" in windows_thermal_reader
    assert "aggregate /= validCount" in windows_thermal_reader

    loaded_hook = source[
        source.index("void* WINAPI TaskbarFrame_Constructor_Hook") :
        source.index("bool HookTaskbarDllSymbols()")
    ]
    assert "sender.try_as<FrameworkElement>()" in loaded_hook
    assert "ApplyLoadedTaskbarFrame(loadedFrame);" in loaded_hook
    loaded_apply = source[
        source.index("void ApplyLoadedTaskbarFrame(") :
        source.index("using TaskbarFrame_Constructor_t")
    ]
    assert "FindOnlyTaskbarWindow()" in loaded_apply
    assert "InjectWidget(taskbarFrame)" in loaded_apply
    assert "ApplyOnTaskbarThread();" in loaded_apply
    assert "ApplyOnTaskbarThread(taskbarFrame);" in loaded_apply
    assert "loadedRoot == widgetRoot" in loaded_apply
    assert "winrt::get_abi(loadedRoot)" not in loaded_apply

    assert 'L"Shell_SecondaryTrayWnd"' in source
    assert "CSecondaryTaskBand_ITaskListWndSite_vftable" in source
    assert "CSecondaryTaskBand_GetTaskbarHost_Original" in source
    assert "FindTaskbarWindowForMonitor" in source
    assert "RemoveWidgetForMoveContext" in source
    assert "EnsureConfiguredTaskbarPlacement" in source
    assert 'Wh_Log(L"Retrying taskbar placement")' in source
    assert "ApplyOnTaskbarUiThread" in source
    assert "g_nextPlacementRetry" in source
    assert 'L"Taskbar placement failed; retrying in %u seconds"' in source
    assert 'L"Taskbar placement fell back; re-checking in %u seconds"' in source
    assert "CoreDispatcher" not in source
    assert "RunAsync(" not in source
    assert "g_placementApplyAction" not in source
    assert "ApplyLoadedFrameFallback(context->fallbackFrame" in source
    assert "GetDisplayTopologyFingerprint" not in source
    assert "FindConfiguredTaskbarWindow(monitors, false)" in source
    assert "g_placementIsFallback" in source
    assert "g_placementLocationUnknown" in source
    assert "g_hasFailedPlacementTarget" in source
    assert 'L"Monitor selection is unavailable for the direct-frame fallback"' in source
    assert "kMaximumUnknownPlacementProbeFailures" not in source
    assert "g_unknownPlacementProbesSuspended" not in source
    assert "FindAnyWindowOnTaskbarThread(targetWindow)" not in source
    assert "IsReadyTaskbarFrame" in source
    assert "FrameworkElement FindTaskbarFrame(HWND taskbarWindow)" in source
    assert source.count('winrt::get_class_name(child) == L"Taskbar.TaskbarFrame"') == 1
    # Windows 11 26H2 returns the frame itself as the XAML root content.
    assert "if (isTaskbarFrame(content))" in source
    assert source.count("kTaskbarTreeDepth") == 3
    assert "ApplyWidgetToTaskbarWindow(targetWindow)" in source
    assert "ApplyOnTaskbarThread(nullptr, false, targetWindow)" in source

    timer_management = source[
        source.index("void UpdateTimerInterval()") :
        source.index("ColumnDefinition PixelColumn")
    ]
    assert "g_taskbarThreadId = GetCurrentThreadId();" in timer_management
    assert "CurrentSettings()->updateInterval" in timer_management
    assert "std::chrono::milliseconds(1000)" in timer_management
    assert "g_lastRenderedMetricsSequence" in timer_management
    assert "std::chrono::milliseconds(250)" in timer_management
    assert "std::chrono::milliseconds(g_widget ? 250 : 1000)" not in timer_management
    assert "g_timer.Interval() != interval" in timer_management
    assert "bool StopTimer()" in timer_management

    placement_wrapper = source[
        source.index("void ApplyOnTaskbarUiThread(void* contextValue)") :
        source.index("bool ApplyOnTaskbarThread(")
    ]
    assert "EnsureTimer();" not in placement_wrapper

    remove_widget = source[
        source.index("bool RemoveWidget()") : source.index("bool InjectWidget(")
    ]
    assert "g_timer.Stop()" not in remove_widget
    assert "UpdateTimerInterval();" in remove_widget
    inject_widget = source[
        source.index("bool InjectWidget(") :
        source.index("using RunFromWindowThreadProc")
    ]
    assert "if (!RemoveWidget())" in inject_widget
    remove_taskbar = extract_cpp_function(source, "RemoveFromCurrentTaskbar")
    assert "StopTimer()" in remove_taskbar
    assert "RemoveTaskbarUiContext" in remove_taskbar
    assert "context->succeeded = succeeded" in remove_taskbar
    remove_for_move = source[
        source.index("void RemoveWidgetForMove(") :
        source.index("struct RemoveTaskbarUiContext")
    ]
    assert "context->succeeded = RemoveWidget();" in remove_for_move
    assert "g_lastMonitorCount" not in source
    assert "PinModuleAfterFailedTaskbarTeardown" not in source
    assert "kMaximumTeardownAttempts" not in source

    placement_impl = source[
        source.index("void ApplyOnTaskbarUiThreadImpl(") :
        source.index("void ApplyOnTaskbarUiThread(")
    ]
    assert "HWND currentWindow = g_taskbarWindow.load();" in placement_impl
    assert "FindRememberedTaskbarWindow()" not in placement_impl
    assert "context->requestedWindow" in placement_impl

    apply_settings = source[
        source.index("void ApplyWidgetSettings()") :
        source.index("void UpdateWidgetText(")
    ]
    assert "UpdateTimerInterval();" in apply_settings
    assert "g_timer.Interval(" not in apply_settings
    assert "ThemeOpacityValues opacities" not in apply_settings
    assert ".Opacity(opacities." not in apply_settings

    close_metric_sources = source[
        source.index("void CloseMetricSources()") :
        source.index("bool TearDownTaskbarUi()")
    ]
    assert "g_hwInfoSharedMemoryCache = {};" in close_metric_sources
    assert "g_hwInfoGadgetRegistryCache = {};" in close_metric_sources
    assert "g_hwInfoInvalidUnitLogged = false;" in close_metric_sources

    constructor_hook = source[
        source.index("void* WINAPI TaskbarFrame_Constructor_Hook") :
        source.index("bool HookTaskbarDllSymbols()")
    ]
    assert 'L"Registering taskbar Loaded handler failed' in constructor_hook
    assert "g_loadedRevokers->erase(revoker);" in constructor_hook
    assert "g_taskbarThreadId = GetCurrentThreadId();" in constructor_hook
    assert "g_taskbarUiResourcesRegistered = true;" in constructor_hook

    assert "g_placementApplyPending" in source
    assert "g_resetUnknownPlacementProbesPending" not in source
    assert "placement remains pending" in source
    assert "StartPlacementRetryWorker()" in source
    assert "StopPlacementRetryWorker()" in source
    assert "worker->join();" in source
    assert "worker->detach();" not in source
    assert "kMaximumFastStartupRetryAttempts" in source
    assert "slowBackoff ? 30000 : 1000" in source
    assert "g_taskbarCallbackCleanupFailed" not in source
    assert "g_modulePinnedAfterFailedTeardown" not in source
    assert "GET_MODULE_HANDLE_EX_FLAG_PIN" not in source
    assert "g_taskbarUiResourcesRegistered" in source
    assert "g_windowThreadCallbackRegistry.reset();" in source
    assert "attemptedThreadIds" in source
    assert "kGpuAdapterCacheStaleGrace" not in source
    assert "kGpuAdapterStaleFailureLimit" not in source
    assert "g_lastSuccessfulGpuAdapterResolve" not in source
    assert source.count("InvalidateGpuAdapterCache();") >= 3
    assert "ResetPdhEmptyAdapterRecovery" not in source
    assert source.count("g_hwInfoSharedMemoryCache.nextFullScan = {};") >= 2
    assert "ApplyThemeOpacities(settings);" in source
    assert "settings.adaptiveColors && g_cachedHighContrast" in source
    assert "ResolveThemeOpacities" in source
    assert "static_assert(ResolveThemeOpacities" not in source
    assert "HistoryGapResetIsDeterministic" not in source
    assert "HwInfoPartialRescanBackoffIsBounded" not in source
    assert "-Wno-unneeded-internal-declaration" not in build_script
    assert 'L"Intel(R) Arc(TM) 140V GPU"' in metrics_smoke
    assert 'L"Intel(R) HD Graphics 4000"' in metrics_smoke
    assert 'L"AMD Radeon 890M"' in metrics_smoke
    assert 'L"AMD Radeon(TM) 8060S Graphics"' in metrics_smoke
    assert 'L"AMD Radeon HD 6450"' in metrics_smoke
    assert 'L"AMD Radeon HD 6470M"' in metrics_smoke
    assert "!LooksLikeIntegratedGpu(*liveAdapter)" in metrics_smoke

    mod_init = source[source.index("BOOL Wh_ModInit()") : source.index("void Wh_ModAfterInit()")]
    taskbar_symbols_check = mod_init[
        mod_init.index("if (!HookTaskbarDllSymbols())") :
        mod_init.index("if (HMODULE module = GetTaskbarViewModule())")
    ]
    assert "return FALSE;" in taskbar_symbols_check

    assert "EnsurePdhQuery();" not in mod_init, "PDH must be initialized lazily"
    update_widget = source[
        source.index("void UpdateWidgetText(bool force = false)") :
        source.index("void EnsureTimer()")
    ]
    assert "ApplyHistorySample(g_cpuHistory" in update_widget
    assert "ApplyHistorySample(g_gpuHistory" in update_widget
    assert "CollectMetrics(" not in update_widget, "Metrics must stay off the UI thread"
    assert "MetricsSnapshotIsFresh(snapshot, settings, now)" in update_widget
    assert "if (!force && !hasNewSample && fresh)" in update_widget
    assert "GetMetricsSince(" in update_widget
    assert "for (const MetricsSnapshot& newSnapshot : newSnapshots)" in update_widget
    assert "UpdateTimerInterval();" in update_widget
    assert "std::deque<PublishedMetricsSnapshot> g_publishedMetrics" in source
    assert "RenderWidgetValues(PrimaryElements()" in canonical_cpp(update_widget)
    assert "SetTextIfChanged" in extract_cpp_function(source, "RenderWidgetValues")
    assert "std::chrono::milliseconds(g_widget ? 250 : 1000)" not in source
    assert "TextTrimming::CharacterEllipsis" in source
    assert "RefreshThemeBrushes" in source
    assert "ResolveWidgetTheme" in source
    assert "kLightGraphColor" in source
    assert "SPI_GETHIGHCONTRAST" in source
    assert "COLOR_HIGHLIGHT" in source
    assert "COLOR_WINDOWTEXT" in source
    assert "COLOR_GRAYTEXT" not in source
    assert "ActualThemeChanged" in source
    assert "RefreshWidgetTheme" not in source
    assert "WidgetThemeChanged" not in source
    assert "SystemColorsChanged()" in source
    assert "RefreshThemeBrushes(const ModSettings& settings, bool" not in source
    assert "g_lastAppliedRepeaterMarginLeft" in source
    assert "margin changed externally" in source

    late_hook = source[
        source.index("bool HandleLoadedModuleIfTaskbarView(") :
        source.index("using LoadLibraryExW_t")
    ]
    assert "g_taskbarViewHookAttempted.exchange(true)" in late_hook
    assert "g_taskbarViewDllLoaded = true;" in late_hook
    assert "Taskbar.View symbol hook failed" in late_hook
    load_library_hook_start = source.index("HMODULE WINAPI LoadLibraryExW_Hook")
    load_library_hook = source[
        load_library_hook_start :
        source.index("void CloseMetricSources()", load_library_hook_start)
    ]
    assert "if (module && !g_taskbarViewHookAttempted)" in load_library_hook
    assert "DWORD lastError = GetLastError();" in load_library_hook
    assert "SetLastError(lastError);" in load_library_hook

    metrics_worker = source[
        source.index("void MetricsWorkerProc()") : source.index("bool StartMetricsWorker()")
    ]
    wait_failed = metrics_worker[
        metrics_worker.index("if (waitResult == WAIT_FAILED)") :
        metrics_worker.index("settings = CurrentSettings();", metrics_worker.index("if (waitResult == WAIT_FAILED)"))
    ]
    assert "break;" not in wait_failed
    assert "std::this_thread::sleep_for" in wait_failed
    assert "else if (waitResult == WAIT_OBJECT_0)" in metrics_worker
    assert "ApplyTemperatureHoldover" not in source
    assert "TemperatureHoldover" not in source
    assert "HWiNFO GPU temperature readings found" in source

    reuse_path = inject_widget[
        inject_widget.index("if (g_widgetHost &&") :
        inject_widget.index('Wh_Log(L"Removing stale Taskbar System Info widget")')
    ]
    assert "StartMetricsWorker()" in reuse_path
    assert "EnsureTimer();" in reuse_path

    # Structural guards complement (not replace) the compiled behavioral suite.
    assert "code[3] == 0x28" not in source
    assert "SetWindowSubclass(" in source and "RemoveTaskbarNotifications()" in remove_taskbar
    assert "WM_DISPLAYCHANGE" in source and "WM_SETTINGCHANGE" in source
    assert "PostTaskbarRefresh();" in extract_cpp_function(source, "PublishMetrics")
    assert "PathGeometry" in source and "BuildSparklineRuns" in source
    assert "snapshot.capturedAt" in source and "AdvanceSampleDeadline" in source
    assert "[[clang::no_destroy]] std::shared_ptr<MoveEditorState> g_moveEditor;" in source
    assert "g_rootGrid.SizeChanged(g_rootSizeChangedToken)" in remove_widget
    assert "g_widgetHost = nullptr" in remove_widget
    assert "-lcomctl32" in build_script
    assert "-lgdi32" in build_script
    assert "-lgdiplus" in build_script
    assert "Get-Content -LiteralPath $sourcePath -Raw -Encoding utf8" in build_script

    print(
        "Source validation OK: "
        f"{metadata['id']} v{metadata['version']}, {len(settings)} settings"
    )
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (AssertionError, OSError) as error:
        print(f"Source validation failed: {error}", file=sys.stderr)
        raise SystemExit(1)
