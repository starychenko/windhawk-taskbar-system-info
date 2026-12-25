// Included inside regression.cpp's test namespace.
struct TemperatureBench {
    TemperatureBench() { Reset(); }
    ~TemperatureBench() { Reset(); }
    static void Reset() {
        ResetPdh();
        fake::mapping.clear();
        fake::namedMappings.clear();
        fake::openedMappings.clear();
        fake::registry.clear();
        fake::registryWriteTime = 0;
        std::lock_guard lock(fake::retryMutex);
        fake::logLines.clear();
    }
};
MetricsSnapshot Temperatures(const ModSettings& settings) {
    MetricsSnapshot snapshot;
    ReadTemperatures(snapshot, settings);
    return snapshot;
}
bool OpenedCoreTemp() {
    return std::any_of(fake::openedMappings.begin(), fake::openedMappings.end(),
                       [](const std::wstring& name) {
                           return name.find(L"CoreTemp") != std::wstring::npos;
                       });
}

struct CoreTempBlock {
    CoreTempSharedData data{};
    CoreTempBlock(uint32_t coresPerCpu, uint32_t cpus,
                  std::initializer_list<float> temperatures, uint32_t tjMax = 100) {
        data.uiCoreCnt = coresPerCpu;
        data.uiCPUCnt = cpus;
        std::copy(temperatures.begin(), temperatures.end(), data.fTemp);
        std::fill_n(data.uiTjMax, std::min<uint32_t>(cpus, 128), tjMax);
        std::strcpy(data.sCPUName, "Test CPU");
    }
    CoreTempBlock& Fahrenheit() { data.ucFahrenheit = 1; return *this; }
    CoreTempBlock& Delta() { data.ucDeltaToTjMax = 1; return *this; }
    // The older block ends with these fields; the current one continues.
    std::vector<BYTE> Bytes(size_t size = 2688) const {
        std::vector<BYTE> bytes(size);
        std::memcpy(bytes.data(), &data, std::min(size, sizeof(data)));
        return bytes;
    }
};
std::optional<double> CoreTempReading(const std::vector<BYTE>& bytes,
                                      const wchar_t* name = L"CoreTempMappingObjectEx") {
    fake::namedMappings = {{name, bytes}};
    MetricsSnapshot snapshot;
    ReadCoreTempSharedMemory(snapshot);
    fake::namedMappings.clear();
    Check(snapshot.cpuTemp.has_value() ==
              (snapshot.cpuTempProvider == TemperatureProvider::CoreTempSharedMemory),
          "a Core Temp reading always names its provider");
    Check(!snapshot.gpuTemp, "Core Temp never supplies a GPU temperature");
    return snapshot.cpuTemp;
}

void CoreTempReadings() {
    TemperatureBench bench;
    auto reads = [](const CoreTempBlock& block, double expected) {
        auto value = CoreTempReading(block.Bytes());
        return value && Near(*value, expected);
    };
    auto refuses = [](const CoreTempBlock& block) {
        return !CoreTempReading(block.Bytes());
    };
    static_assert(offsetof(CoreTempSharedData, uiTjMax) == 1024 &&
                  offsetof(CoreTempSharedData, uiCoreCnt) == 1536 &&
                  offsetof(CoreTempSharedData, fTemp) == 1544 &&
                  offsetof(CoreTempSharedData, sCPUName) == 2584 &&
                  offsetof(CoreTempSharedData, ucFahrenheit) == 2684 &&
                  offsetof(CoreTempSharedData, ucDeltaToTjMax) == 2685);
    CoreTempBlock plain(4, 1, {41, 57, 49, 43});
    Check(reads(plain, 57), "the hottest core is the processor temperature");
    Check(CoreTempReading(plain.Bytes(4740)) == 57 &&
              CoreTempReading(plain.Bytes(), L"CoreTempMappingObject") == 57,
          "both documented mapping names and sizes are read");
    Check(!CoreTempReading(plain.Bytes(2685)), "a mapping that ends before the last field is refused");

    Check(reads(CoreTempBlock(2, 1, {122, 131}).Fahrenheit(), 55), "Fahrenheit becomes Celsius");
    Check(reads(CoreTempBlock(4, 1, {59, 43, 51, 57}).Delta(), 57),
          "a distance to TjMax becomes a temperature, so the smallest distance is the hottest core");
    // Core Temp 1.20.1 began converting TjMax together with the readings.
    Check(reads(CoreTempBlock(1, 1, {90}, 212).Fahrenheit().Delta(), 50) &&
              reads(CoreTempBlock(1, 1, {90}, 100).Fahrenheit().Delta(), 50),
          "a Fahrenheit distance works with TjMax in either unit");
    Check(refuses(CoreTempBlock(4, 1, {59, 43, 51, 57}, 0).Delta()),
          "a distance without TjMax must not be shown as a temperature");
    Check(reads(CoreTempBlock(2, 1, {0, 3}).Delta(), 100), "a zero distance is a core at its limit");
    Check(refuses(CoreTempBlock(4, 1, {0, 0, 0, 0}).Delta()),
          "distances that are all zero are an unfilled block");

    CoreTempBlock sockets(2, 2, {40, 44, 61, 47});
    Check(reads(sockets, 61), "cores of every processor are read");
    CoreTempBlock mixedLimits(2, 2, {40, 50, 30, 45});
    mixedLimits.Delta().data.uiTjMax[1] = 85;
    Check(reads(mixedLimits, 60), "each processor uses its own TjMax");

    Check(refuses(CoreTempBlock(0, 1, {50})) && refuses(CoreTempBlock(1, 0, {50})) &&
              refuses(CoreTempBlock(300, 1, {50})) && refuses(CoreTempBlock(2, 129, {50})) &&
              refuses(CoreTempBlock(200, 2, {50})) && refuses(CoreTempBlock(0x80000001u, 2, {50})),
          "impossible processor and core counts are refused, not clamped");
    CoreTempBlock flags(1, 1, {50});
    flags.data.ucFahrenheit = 7;
    Check(refuses(flags), "an unknown unit flag is refused");
    Check(refuses(CoreTempBlock(3, 1, {0, -5, std::numeric_limits<float>::quiet_NaN()})) &&
              refuses(CoreTempBlock(1, 1, {500})),
          "missing and impossible temperatures are refused");
    Check(reads(CoreTempBlock(3, 1, {0, std::numeric_limits<float>::infinity(), 46}), 46),
          "one unusable core does not hide the others");

    // Another program can keep the block open after Core Temp has exited.
    auto now = SampleTime::clock::now();
    fake::namedMappings = {{L"CoreTempMappingObjectEx", plain.Bytes()}};
    auto at = [&](int seconds) {
        MetricsSnapshot snapshot;
        ReadCoreTempSharedMemory(snapshot, now + std::chrono::seconds(seconds));
        return snapshot.cpuTemp;
    };
    Check(at(0) == 57 && at(59) == 57 && !at(61), "a block that never changes stops being shown");
    ++fake::namedMappings.begin()->second[0];  // Core load.
    Check(at(62) == 57 && at(120) == 57, "a new publication is shown again at once");
}

void ExplicitTemperatureSources() {
    TemperatureBench bench;
    CoreTempBlock coreTemp(2, 1, {61, 63});
    fake::namedMappings = {{L"CoreTempMappingObjectEx", coreTemp.Bytes()}};
    ModSettings settings;
    for (auto source : {TemperatureSource::SharedMemory, TemperatureSource::GadgetRegistry,
                        TemperatureSource::HwInfoAuto, TemperatureSource::Disabled}) {
        settings.temperatureSource = source;
        auto snapshot = Temperatures(settings);
        Check(!snapshot.cpuTemp && !snapshot.gpuTemp && !OpenedCoreTemp(),
              "an HWiNFO-only source never reads another program");
    }
    EnsureCpuPdhQuery(settings);
    settings.temperatureSource = TemperatureSource::WindowsNative;
    ReadCpuUsage();
    CollectMetrics(settings);
    auto native = Temperatures(settings);
    Check(!OpenedCoreTemp() && native.cpuTempProvider != TemperatureProvider::CoreTempSharedMemory,
          "the Windows source never reads another program");
}
