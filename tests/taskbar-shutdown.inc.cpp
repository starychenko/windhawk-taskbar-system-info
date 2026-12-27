// Windows closes the taskbar, its XAML and its thread. The widget has to let go
// in every order, come back on a new taskbar and leave nothing when the mod is
// unloaded. A mistake is an access violation, and XAML closes only once in a
// process, so each order runs in a process and on a desktop of its own.
#include <string_view>

namespace shutdownTest {
struct Order {
    const char* name;
    // i: the islands close, w: the taskbar windows go, x: XAML closes,
    // d: the taskbar window closes the island and XAML while it is destroyed,
    // p: messages run, g: XAML is gone, m: a late placement message and hotkey,
    // c: a display change and a refresh reach the taskbar window,
    // q: the taskbar windows go, and a late request reaches them meanwhile,
    // 1: only the main one of two taskbars goes, 2: only the second one,
    // e: the thread ends, n: a new taskbar loads its frame, s: a new taskbar
    // without that event, o: a taskbar of another thread, whose frame waits to
    // load until this one is gone.
    std::string_view steps;
    // The widget can be on the second taskbar, or on both.
    bool panel = false, editor = false, onSecond = false, onBoth = false, reserve = false;
};
constexpr Order kOrders[]{
    {.name = "island, window, XAML, with the panel open", .steps = "iwxp", .panel = true},
    {.name = "window, XAML, a late message", .steps = "wxmp"},
    {.name = "XAML before the window", .steps = "xipgmcpwp"},
    {.name = "XAML while the window is destroyed", .steps = "dp"},
    {.name = "XAML with the move editor open", .steps = "xipgwp", .editor = true},
    {.name = "the widget on the second taskbar", .steps = "iwxp", .onSecond = true},
    {.name = "XAML before the windows of two widgets", .steps = "xipgcppwp", .panel = true, .onBoth = true},
    {.name = "the window alone", .steps = "iwp"},
    {.name = "XAML alone", .steps = "xipg", .panel = true},
    {.name = "XAML, then a taskbar on a new thread", .steps = "iwxpen"},
    {.name = "the thread, then a taskbar on a new one", .steps = "en", .panel = true},
    {.name = "the thread of two widgets, then a new one", .steps = "en", .panel = true, .onBoth = true},
    {.name = "the thread with the move editor open", .steps = "e", .editor = true},
    {.name = "window, then a taskbar on the same thread", .steps = "iwpn", .reserve = true},
    {.name = "window, then a taskbar nobody announces", .steps = "iwps"},
    {.name = "only the second of two taskbars", .steps = "2", .onSecond = true},
    {.name = "only the main one of two taskbars", .steps = "1", .panel = true},
    {.name = "only the main one of two with widgets", .steps = "1", .onBoth = true},
    {.name = "the main one, then the second with the widget", .steps = "1iwxp", .onSecond = true},
    {.name = "a request while the window is destroyed", .steps = "iqp"},
    {.name = "window, while another thread loads a taskbar", .steps = "o"},
};
const Order* order = nullptr;
std::atomic<char> step{'0'};
std::atomic<bool> stepsDone{false}, unloaded{false};
enum Overlap { kNone, kNextStarts, kFrameWaits, kOldIsGone };
std::atomic<int> overlap{kNone};

[[noreturn]] void Fail(const std::string& what) {
    std::printf("FAIL: taskbar shutdown, %s: %s (step '%c')\n", order->name, what.c_str(), step.load());
    std::fflush(stdout);
    TerminateProcess(GetCurrentProcess(), 1);
    std::abort();
}
void Check(bool condition, const char* what) {
    if (!condition) Fail(what);
}
std::string Hex(uint32_t value) {
    char text[9];
    std::snprintf(text, sizeof(text), "%08X", value);
    return text;
}
LONG WINAPI ReportCrash(EXCEPTION_POINTERS* info) {
    auto* address = static_cast<char*>(info->ExceptionRecord->ExceptionAddress);
    HMODULE module = nullptr;
    char path[MAX_PATH]{};
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       address, &module);
    GetModuleFileNameA(module, path, MAX_PATH);
    auto* file = std::strrchr(path, '\\');
    DWORD code = info->ExceptionRecord->ExceptionCode;
    Fail((code == EXCEPTION_ACCESS_VIOLATION ? "access violation " : "exception ") + Hex(code) + " at " +
         (file ? file + 1 : "?") + "+0x" + Hex(static_cast<uint32_t>(address - reinterpret_cast<char*>(module))));
}

// PanelFixture has XAML objects, which this must do without.
template <class Condition>
bool RunMessages(int milliseconds, Condition condition) {
    auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(milliseconds);
    while (!condition()) {
        if (std::chrono::steady_clock::now() >= end) return false;
        Pump();
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 5, QS_ALLINPUT);
    }
    return true;
}
void RunMessages(int milliseconds) {
    RunMessages(milliseconds, [] { return false; });
}
struct Taskbar {
    HWND window = nullptr;
    Hosting::DesktopWindowXamlSource island{nullptr};
    Grid frame{nullptr}, root{nullptr};
    DWORD thread = GetCurrentThreadId();
};
// Nothing of a thread that ends at once may be cleaned up, so these stay.
std::vector<Taskbar*> taskbars;
struct Xaml {
    Hosting::WindowsXamlManager manager = Hosting::WindowsXamlManager::InitializeForCurrentThread();
};
Xaml* xaml = nullptr;

void CloseIsland(Taskbar& taskbar) {
    taskbar.frame = taskbar.root = nullptr;
    if (auto island = std::exchange(taskbar.island, nullptr)) island.Close();
}
void CloseXaml() {
    std::exchange(xaml->manager, nullptr).Close();
}
// The mod keeps its objects until the window goes, so they can tell.
void CheckXamlIsGone() {
    Check(g_widgetHost && !g_widgetHost.Dispatcher(), "XAML did not close");
}
LRESULT CALLBACK TaskbarProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_DESTROY && step == 'd') {
        for (auto* taskbar : taskbars) CloseIsland(*taskbar);
        CloseXaml();
        RunMessages(300);
        CheckXamlIsGone();
    }
    if (message == WM_NCDESTROY && step == 'q') {
        // The mod has let go already; another thread found the window before.
        ApplyOnTaskbarThreadContext request;
        ApplyOnTaskbarUiThread(&request);
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
// Counts how deep the move editor calls itself.
int editorDepth = 0, editorDeepest = 0;
LRESULT CALLBACK EditorDepthProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR) {
    if (message == WM_NCDESTROY) RemoveWindowSubclass(window, EditorDepthProc, id);
    editorDeepest = std::max(editorDeepest, ++editorDepth);
    auto result = DefSubclassProc(window, message, wParam, lParam);
    --editorDepth;
    return result;
}
// Runs the constructor hook, which waits for the frame to load.
void AnnounceFrame(FrameworkElement frame) {
    TaskbarFrame_Constructor_Original = [](void* self) WINAPI { return self; };
    void* object[]{nullptr, get_abi(frame)};
    TaskbarFrame_Constructor_Hook(object);
}
Taskbar& NewTaskbar(PCWSTR className, bool announced = true) {
    WNDCLASSW cls{};
    cls.lpfnWndProc = TaskbarProc;
    cls.hInstance = GetModuleHandleW(nullptr);
    cls.lpszClassName = className;
    RegisterClassW(&cls);
    auto& taskbar = *taskbars.emplace_back(new Taskbar);
    taskbar.window = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, className, L"", WS_POPUP, 0, 0, 1200, 48,
                                     nullptr, nullptr, cls.hInstance, nullptr);
    Check(taskbar.window, "creating a taskbar window failed");
    taskbar.island = Hosting::DesktopWindowXamlSource();
    auto native = taskbar.island.as<IDesktopWindowXamlSourceNative>();
    check_hresult(native->AttachToWindow(taskbar.window));
    HWND child = nullptr;
    check_hresult(native->get_WindowHandle(&child));
    PanelFixture content;
    Grid repeater;
    repeater.Name(L"TaskbarFrameRepeater");
    repeater.HorizontalAlignment(HorizontalAlignment::Center);
    Button button;
    button.Width(176);
    if (order->reserve) {  // The buttons have to make room for the widget.
        repeater.HorizontalAlignment(HorizontalAlignment::Left);
        button.Width(600);
    }
    repeater.Children().Append(button);
    content.root.Children().Append(repeater);
    taskbar.frame = content.frame;
    taskbar.root = content.root;
    if (announced) AnnounceFrame(content.frame);
    if (overlap == kNextStarts) {
        overlap = kFrameWaits;
        while (overlap == kFrameWaits) Sleep(5);
    }
    content.Attach(taskbar.island, child);
    SetWindowPos(child, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    RunMessages(300);
    return taskbar;
}
FrameworkElement FindFrame(HWND window) {
    for (auto* taskbar : taskbars)
        if (taskbar->window == window && taskbar->thread == GetCurrentThreadId()) return taskbar->frame;
    return nullptr;
}
// On this taskbar, with its notifications and the values that arrive from now on.
bool WidgetWorksOn(Taskbar& taskbar) {
    auto there = [&] {
        uint32_t index = 0;
        try {
            return g_widgetHost && taskbar.root.Children().IndexOf(g_widgetHost, index) && g_timer &&
                   g_notificationWindow == taskbar.window && g_taskbarWindow == taskbar.window &&
                   g_hotkeyRegistered && (!order->reserve || g_reservedMargin > 0);
        } catch (...) {
            return false;
        }
    };
    if (!RunMessages(8000, there)) return false;
    MetricsSnapshot sample;
    sample.capturedAt = SampleTime::clock::now();
    sample.cpuAvailable = true;
    sample.cpu = 77;
    PublishMetrics(sample);
    return RunMessages(5000, [] { return g_cpuUsageText.Text() == L"77%"; }) && there();
}

void SetUp() {
    auto settings = PanelTestSettings();
    settings->detailsPanel = order->panel;
    settings->allMonitors = order->onBoth;
    settings->reserveSpace = order->reserve;
    // Hotkeys are shared by all desktops, so every order has its own.
    auto index = order - kOrders;
    settings->moveHotkey = (index < 12 ? L"Ctrl+Alt+Shift+F" : L"Ctrl+Alt+F") + std::to_wstring(13 + index % 12);
    g_settings = settings;
    g_loadedRevokers.emplace();
    g_metricsWorker.emplace();  // No providers; only synthetic samples.
    g_testFindTaskbarFrame = FindFrame;
    PublishPanelScene({});
    auto& first = NewTaskbar(L"Shell_TrayWnd");
    auto* unused = new Taskbar;  // Its frame never loads.
    unused->frame = Grid{};
    AnnounceFrame(unused->frame);
    if (order->onSecond || order->onBoth || order->steps.contains('1')) {
        auto& second = NewTaskbar(L"Shell_SecondaryTrayWnd");
        if (order->onSecond) {
            Check(InjectWidget(second.frame), "the widget was not added to the second taskbar");
            RememberTaskbarWindow(second.window);
            RunMessages(300);
        }
        Check(!order->onBoth || RunMessages(5000, [] { return CopyWindows().size() == 1; }),
              "the second widget was not added");
    }
    auto ready = [&] {
        return g_widgetHost && g_widgetHost.ActualWidth() > 0 && g_timer && g_notificationWindow == first.window;
    };
    Check(RunMessages(5000, ready) && g_testHandlers > 0, "the widget was not set up");
    Check(g_hotkeyRegistered, "the hotkey is in use, perhaps by another run of this test");
    if (order->panel) {
        TogglePanel(*g_widgetPanel);
        RunMessages(300);
        Check(g_widgetPanel->open, "the panel did not open");
    }
    if (order->editor) {
        SendMessageW(g_placementControlWindow, WM_HOTKEY, kMoveHotkeyId, 0);
        Check(g_moveEditorWindow && g_moveEditor && g_moveEditor->sourceHidden, "the move editor did not open");
        SetWindowSubclass(g_moveEditorWindow, EditorDepthProc, 1, 0);
    }
}
void TaskbarThread(std::string_view steps, bool first, bool ends);
void RunStep() {
    auto& first = *taskbars.front();
    switch (step) {
        case 'i':
            for (auto* taskbar : taskbars) CloseIsland(*taskbar);
            break;
        case 'w':
        case 'd':
        case 'q':
            for (auto* taskbar : taskbars) DestroyWindow(taskbar->window);
            break;
        case 'x':
            CloseXaml();
            break;
        case 'p':
            RunMessages(500);
            break;
        case 'g':
            CheckXamlIsGone();
            break;
        case 'm':
            g_geometryQueued = false;
            QueueTaskbarPlacement();
            if (g_placementControlWindow) PostMessageW(g_placementControlWindow, WM_HOTKEY, kMoveHotkeyId, 0);
            break;
        case 'c':
            SendMessageW(first.window, WM_DISPLAYCHANGE, 32, MAKELPARAM(1920, 1080));
            PublishPanelScene({});
            break;
        case '1':
        case '2': {
            auto& second = *taskbars.back();
            auto& gone = step == '1' ? first : second;
            auto host = g_widgetHost;
            CloseIsland(gone);
            DestroyWindow(gone.window);
            if (step == '2') SendMessageW(first.window, WM_DISPLAYCHANGE, 32, MAKELPARAM(1920, 1080));
            Check(WidgetWorksOn(step == '1' ? second : first), "the widget does not work on the taskbar that stays");
            Check(step == '2' || !order->onSecond || g_widgetHost == host, "the widget was taken off a taskbar that stays");
            break;
        }
        case 'o': {
            overlap = kNextStarts;
            std::thread next(TaskbarThread, std::string_view("n"), false, false);
            while (overlap == kNextStarts) Sleep(5);
            CloseIsland(first);
            DestroyWindow(first.window);
            overlap = kOldIsGone;
            while (!unloaded) RunMessages(5);
            next.join();
            break;
        }
        case 'n':
        case 's': {
            Check(WidgetWorksOn(NewTaskbar(L"Shell_TrayWnd", step == 'n')),
                  "the widget did not come back on the new taskbar");
            break;
        }
    }
}

void TaskbarThread(std::string_view steps, bool first, bool ends) {
    try {
        init_apartment(apartment_type::single_threaded);
        xaml = new Xaml;
        if (first) SetUp();
        for (char next : steps) {
            step = next;
            RunStep();
        }
        if (ends) return;
        bool widget = std::string_view("12nsgo").contains(steps.back());
        Check(widget || (!g_widget && !g_widgetHost && !g_rootGrid && !g_widgetPanel && !g_geometryCache && !g_timer &&
                         !g_placementControlWindow), "the widget keeps objects of a taskbar that is gone");
        Check(widget || (!g_testHandlers && CopyWindows().empty() && g_pendingCopyCleanup.empty()),
              "handlers stay after the taskbar is gone");
        stepsDone = true;
        while (!unloaded) RunMessages(5);
        for (auto* taskbar : taskbars)
            Check(!RemoveWindowSubclass(taskbar->window, TaskbarNotificationsProc, 1),
                  "unloading left the subclass of a taskbar");
    } catch (...) {
        Fail("exception " + Hex(static_cast<uint32_t>(to_hresult())));
    }
}
// What the mod left on a thread that has ended. Another thread may forget these
// objects but not release them. The test keeps each one alive to read its count.
struct LeftObject {
    const char* name;
    ::IUnknown* object;
    ULONG count;
};
std::vector<LeftObject> leftObjects;
ULONG References(::IUnknown* object) {
    object->AddRef();
    return object->Release();
}
void HoldLeftObjects() {
    auto hold = [](const char* name, winrt::Windows::Foundation::IUnknown const& object) {
        if (auto* unknown = static_cast<::IUnknown*>(get_abi(object)))
            leftObjects.push_back({name, unknown, unknown->AddRef()});
    };
    auto holdPanel = [&](const WidgetPanel* panel) {
        if (!panel) return;
        hold("a panel's button", panel->button);
        hold("a panel's flyout", panel->flyout);
        hold("a panel's timer", panel->timer);
    };
    hold("the widget", g_widget);
    hold("its host", g_widgetHost);
    hold("its timer", g_timer);
    hold("its text", g_cpuUsageText);
    hold("its row", g_metricRows[0]);
    hold("its brush", g_textBrush);
    hold("the taskbar's grid", g_rootGrid);
    if (g_geometryCache) hold("the measured taskbar", g_geometryCache->root);
    holdPanel(g_widgetPanel);
    std::lock_guard lock(g_copyWindowsMutex);
    for (auto& [window, owner] : g_copyOwners) {
        hold("the second widget", owner.copy->view.widget);
        hold("the second host", owner.copy->view.host);
        holdPanel(owner.copy->panel);
    }
    for (auto& left : leftObjects) left.count = References(left.object);
}
void CheckLeftObjects() {
    for (auto& left : leftObjects) {
        ULONG count = References(left.object);
        if (count != left.count)
            Fail(std::string(left.name) + " was released on another thread: " + std::to_string(left.count) + " -> " +
                 std::to_string(count));
    }
}
// This thread stands in for the one of Windhawk.
int Run(int index) {
    if (index < 0 || index >= static_cast<int>(std::size(kOrders))) return 2;
    order = &kOrders[index];
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(ReportCrash);
    std::set_terminate([] { Fail("unhandled C++ exception"); });
    std::thread taskbarThread;
    auto rest = order->steps;
    for (bool first = true;; first = false) {
        auto end = rest.find('e');
        taskbarThread = std::thread(TaskbarThread, rest.substr(0, end), first, end != rest.npos);
        if (end == rest.npos) break;
        taskbarThread.join();
        step = 'e';
        bool left = g_widgetHost != nullptr;
        HoldLeftObjects();
        Check(!left || leftObjects.size() >= (order->onBoth ? 12u : order->panel ? 9u : 6u), "the widget did not stay on its thread");
        rest.remove_prefix(end + 1);
        if (rest.empty()) break;
    }
    while (taskbarThread.joinable() && !stepsDone) Sleep(5);
    step = 'u';
    Wh_ModBeforeUninit();
    Wh_ModUninit();
    unloaded = true;
    if (taskbarThread.joinable()) taskbarThread.join();
    CheckLeftObjects();
    Check(g_uiTornDown, "unloading reports a failure");
    Check(!g_widget && !g_widgetHost && !g_rootGrid && !g_widgetPanel && !g_geometryCache && !g_timer &&
              !g_placementControlWindow && !g_moveEditorWindow && !g_moveEditor && !g_notificationWindow &&
              !g_placementRetryWorker, "unloading left something behind");
    Check(editorDeepest < 10, "the move editor closes itself over and over");
    // Handlers in a XAML that never closed end with the thread they belong to.
    bool closed = order->steps.find('e') == order->steps.npos || order->steps.find('x') != order->steps.npos;
    Check(!closed || !g_testHandlers, "unloading left a XAML handler");
    WNDCLASSW cls{};
    for (auto* name : {kPlacementWindowClass, kMoveWindowClass})
        Check(!GetClassInfoW(PlacementModule(), name, &cls), "unloading left a window class");
    auto hotkey = ParseMoveHotkey(g_settings->moveHotkey);
    Check(RegisterHotKey(nullptr, 1, hotkey->modifiers, hotkey->key), "unloading left the hotkey");
    std::fflush(stdout);
    TerminateProcess(GetCurrentProcess(), 0);
    return 0;
}

bool RunAll() {
    wchar_t program[MAX_PATH]{};
    GetModuleFileNameW(nullptr, program, MAX_PATH);
    std::atomic<int> next{0}, passed{0};
    auto work = [&] {
        for (int index; (index = next++) < static_cast<int>(std::size(kOrders));) {
            auto name = L"taskbar-shutdown-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(index);
            auto command = L"\"" + std::wstring(program) + L"\" --shutdown " + std::to_wstring(index);
            HDESK desktop = CreateDesktopW(name.c_str(), nullptr, nullptr, 0, GENERIC_ALL, nullptr);
            STARTUPINFOW startup{};
            startup.cb = sizeof(startup);
            startup.lpDesktop = name.data();
            startup.dwFlags = STARTF_USESTDHANDLES;
            startup.hStdOutput = startup.hStdError = GetStdHandle(STD_OUTPUT_HANDLE);
            PROCESS_INFORMATION process{};
            DWORD code = STILL_ACTIVE;
            if (desktop && CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr,
                                          nullptr, &startup, &process)) {
                if (WaitForSingleObject(process.hProcess, 60000) != WAIT_OBJECT_0) {
                    TerminateProcess(process.hProcess, WAIT_TIMEOUT);
                    WaitForSingleObject(process.hProcess, 5000);
                }
                GetExitCodeProcess(process.hProcess, &code);
                CloseHandle(process.hThread);
                CloseHandle(process.hProcess);
            }
            if (desktop) CloseDesktop(desktop);
            if (code == 0) ++passed;
            // The process reports everything except its own sudden end.
            if (code > 1)
                std::printf("FAIL: taskbar shutdown, %s: the process ended with %s\n", kOrders[index].name,
                            Hex(code).c_str());
            std::fflush(stdout);
        }
    };
    std::vector<std::thread> workers;
    for (int i = 0; i < 6; ++i) workers.emplace_back(work);
    for (auto& worker : workers) worker.join();
    bool success = passed == static_cast<int>(std::size(kOrders));
    std::printf("%s: %d of %zu taskbar shutdown orders\n", success ? "PASS" : "FAIL", passed.load(), std::size(kOrders));
    std::fflush(stdout);
    return success;
}
}  // namespace shutdownTest
