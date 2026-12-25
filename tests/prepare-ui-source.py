"""Instrument a disposable source copy; catalog builds contain no test hooks."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "taskbar-system-info.wh.cpp").read_text(encoding="utf-8")


def inject(anchor: str, replacement: str) -> None:
    global source
    if source.count(anchor) != 1:
        raise RuntimeError(f"UI test injection anchor changed: {anchor}")
    source = source.replace(anchor, replacement)


inject(
    "bool UnregisterWidgetBorderCallbacks(",
    "void (*g_borderRevokeTestHook)(DependencyProperty const&) = nullptr;\n"
    "bool UnregisterWidgetBorderCallbacks(",
)
inject(
    "host.UnregisterPropertyChangedCallback(property, *token);",
    "if (g_borderRevokeTestHook) g_borderRevokeTestHook(property);\n"
    "            host.UnregisterPropertyChangedCallback(property, *token);",
)
inject(
    "FrameworkElement FindTaskbarFrame(HWND taskbarWindow) {",
    "FrameworkElement (*g_testFindTaskbarFrame)(HWND) = nullptr;\n"
    "unsigned g_testFrameLookups = 0;\n"
    "FrameworkElement FindTaskbarFrame(HWND taskbarWindow) {\n"
    "    ++g_testFrameLookups;\n"
    "    if (g_testFindTaskbarFrame) return g_testFindTaskbarFrame(taskbarWindow);",
)
inject(
    "SecondaryWidget* AttachSecondaryWidget(HWND window, Grid root) {",
    "void (*g_secondaryAttachTestHook)() = nullptr;\n"
    "SecondaryWidget* AttachSecondaryWidget(HWND window, Grid root) {",
)
inject(
    "if (!SetTimer(window, kCopySubclass, 1000, nullptr))",
    "if (g_secondaryAttachTestHook) g_secondaryAttachTestHook();\n"
    "        if (!SetTimer(window, kCopySubclass, 1000, nullptr))",
)
inject(
    "bool RemoveWidgetCopy(HWND window) {",
    "void (*g_copyPropertyRemovedTestHook)(HWND) = nullptr;\n"
    "HANDLE RemoveCopyPropertyForTest(HWND window, LPCWSTR name) {\n"
    "    auto value = RemovePropW(window, name);\n"
    "    if (g_copyPropertyRemovedTestHook) g_copyPropertyRemovedTestHook(window);\n"
    "    return value;\n"
    "}\n"
    "bool RemoveWidgetCopy(HWND window) {",
)
copy_property_removal = "RemovePropW(window, kCopyProperty);"
if source.count(copy_property_removal) != 3:
    raise RuntimeError("Copy-property removal injection anchors changed")
source = source.replace(
    copy_property_removal, "RemoveCopyPropertyForTest(window, kCopyProperty);"
)
# The panel reads synthetic data and never starts another program.
start = source.index("// ===================== Details panel ===")
end = source.index("// =================== End of details panel ===")
panel = source[start:end]
contract_end = "// ----- Panel data contract (end)"
head, body = panel.split(contract_end) if contract_end in panel else ("", panel)
for anchor, replacement in {
    "LatestPanelData()": "panelTest::Latest()",
    "PanelTotalsHistory()": "panelTest::totals",
    "StartPanelSampler()": "panelTest::Start()",
    "StopPanelSampler()": "panelTest::Stop()",
    "return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_UKRAINIAN;":
        "return panelTest::ukrainian;",
    "wchar_t text[8]{};":
        "return panelTest::ukrainian ? L\",\" : L\".\";\n    wchar_t text[8]{};",
    "ShellExecuteExW(&info)": "++panelTest::launches",
    "(contrast.dwFlags & HCF_HIGHCONTRASTON);":
        "(panelTest::contrast || (contrast.dwFlags & HCF_HIGHCONTRASTON));",
}.items():
    if anchor not in body:
        raise RuntimeError(f"Panel test anchor changed: {anchor}")
    body = body.replace(anchor, replacement)
hooks = """namespace panelTest {
std::shared_ptr<const PanelData> data;
std::vector<PanelTotals> totals;
bool ukrainian = false, contrast = false, running = false;
int starts = 0, launches = 0;
std::shared_ptr<const PanelData> Latest() { return data; }
bool Start() { ++starts; return running = true; }
void Stop() { running = false; }
}  // namespace panelTest
"""
marker = contract_end if head else ""
source = source[:start] + head + marker + body.replace(
    "// ----- Panel text", hooks + "// ----- Panel text", 1) + source[end:]
output = ROOT / "build-ui-smoke" / "instrumented-mod.wh.cpp"
output.parent.mkdir(parents=True, exist_ok=True)
output.write_text(source, encoding="utf-8", newline="\n")
print(f"Prepared UI fixture source: {output}")
