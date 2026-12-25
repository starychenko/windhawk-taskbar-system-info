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
# Every handler of the main widget is counted for as long as XAML keeps it.
inject(
    "struct WidgetBorderSubscriptions {",
    "std::atomic<int> g_testHandlers{0};\n"
    "struct TestHandler {\n"
    "    TestHandler() { ++g_testHandlers; }\n"
    "    TestHandler(TestHandler const&) { ++g_testHandlers; }\n"
    "    ~TestHandler() { --g_testHandlers; }\n"
    "};\n"
    "struct WidgetBorderSubscriptions {",
)
for handler in (
    "auto changed = [](DependencyObject const& sender,",
    "g_timer.Tick([](IInspectable const&",
    "auto sizeChanged = [](auto const&",
    "root.LayoutUpdated([](auto const&",
    "g_widget.ActualThemeChanged(\n        [](auto const&",
    "[revoker](IInspectable const& sender,",
):
    captures = handler[handler.index("[") + 1 : handler.index("]")]
    counted = ", ".join(filter(None, (captures, "counted = TestHandler{}")))
    inject(handler, handler.replace(f"[{captures}]", f"[{counted}]"))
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
# The test has a desktop of its own; the programs of a live run are on the usual one.
inject(
    "void PanelSampler::MarkWindows() {\n"
    "    // Nothing in the callback can throw into Windows.\n"
    "    EnumWindows(",
    "BOOL EnumAppWindowsForTest(WNDENUMPROC callback, LPARAM parameter) {\n"
    "    HDESK desktop = OpenDesktopW(L\"Default\", 0, FALSE, DESKTOP_READOBJECTS | DESKTOP_ENUMERATE);\n"
    "    BOOL result = desktop && EnumDesktopWindows(desktop, callback, parameter);\n"
    "    if (desktop) CloseDesktop(desktop);\n"
    "    return result;\n"
    "}\n"
    "void PanelSampler::MarkWindows() {\n"
    "    EnumAppWindowsForTest(",
)
# The panel reads synthetic data, unless the run is a live one, and never starts
# another program.
start = source.index("// ===================== Details panel ===")
end = source.index("// =================== End of details panel ===")
body = source[start:end]
for anchor, replacement in {
    "LatestPanelData()": "panelTest::Latest()",
    "PanelTotalsHistory()": "panelTest::Totals()",
    "StartPanelSampler()": "panelTest::Start()",
    "StopPanelSampler()": "panelTest::Stop()",
    "return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_UKRAINIAN;":
        "return panelTest::ukrainian;",
    "wchar_t text[8]{};":
        "return panelTest::ukrainian ? L\",\" : L\".\";\n    wchar_t text[8]{};",
    "ShellExecuteExW(&info)": "++panelTest::launches",
    # One failure while the panel is built, one between the two lists of rows.
    "auto rest = PanelPart<StackPanel>(p, L\"Rest\");":
        "auto rest = PanelPart<StackPanel>(p, L\"Rest\");\n"
        "    if (std::exchange(panelTest::failBuild, false)) throw std::bad_alloc();",
    "shown.insert(shown.begin() + i, wanted[i]);":
        "if (std::exchange(panelTest::failRows, false)) throw std::bad_alloc();\n"
        "                shown.insert(shown.begin() + i, wanted[i]);",
    "(contrast.dwFlags & HCF_HIGHCONTRASTON);":
        "(panelTest::contrast || (contrast.dwFlags & HCF_HIGHCONTRASTON));",
}.items():
    if anchor not in body:
        raise RuntimeError(f"Panel test anchor changed: {anchor}")
    body = body.replace(anchor, replacement)
hooks = """namespace panelTest {
std::shared_ptr<const PanelData> data;
std::vector<PanelTotals> totals;
bool live = false, ukrainian = false, contrast = false, running = false;
bool failBuild = false, failRows = false;
int starts = 0, launches = 0;
std::shared_ptr<const PanelData> Latest() { return live ? LatestPanelData() : data; }
std::vector<PanelTotals> Totals() { return live ? PanelTotalsHistory() : totals; }
bool Start() { ++starts; return running = !live || StartPanelSampler(); }
void Stop() { running = false; if (live) StopPanelSampler(); }
}  // namespace panelTest
"""
source = source[:start] + hooks + body + source[end:]
output = ROOT / "build-ui-smoke" / "instrumented-mod.wh.cpp"
output.parent.mkdir(parents=True, exist_ok=True)
output.write_text(source, encoding="utf-8", newline="\n")
print(f"Prepared UI fixture source: {output}")
