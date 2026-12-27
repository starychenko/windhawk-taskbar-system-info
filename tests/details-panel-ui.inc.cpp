// The details panel in an isolated XAML island, fed with synthetic data only.
#include <dwmapi.h>
#include <tlhelp32.h>
#include <source_location>
#include <winrt/Windows.UI.Xaml.Automation.Peers.h>
#include <winrt/Windows.UI.Xaml.Automation.Provider.h>

void PanelCheck(bool condition, const char* what) {
    if (!condition) throw std::runtime_error(std::string("Details panel: ") + what);
}

// The popup is a real top-level window, cloaked as soon as it exists.
LRESULT CALLBACK CloakPanelPopup(int code, WPARAM window, LPARAM value) {
    if (code == HCBT_CREATEWND) {
        BOOL cloak = TRUE;
        DwmSetWindowAttribute(reinterpret_cast<HWND>(window), DWMWA_CLOAK, &cloak, sizeof(cloak));
    }
    return CallNextHookEx(nullptr, code, window, value);
}

struct PanelScene {
    int ageSeconds = 60;  // How long the panel has been open.
    bool hot = false, sensors = true;
    double extraHeat = 0;  // Of the processor.
};
void PublishPanelScene(const PanelScene& scene) {
    auto now = SampleTime::clock::now();
    // Ends at the current value; the small steps look like real samples.
    auto wave = [](int back, double value, double size, double step) {
        return value + size * (1 - std::cos(back / step)) + size * .25 * std::abs(std::sin(back * 1.7));
    };
    panelTest::totals.clear();
    auto data = std::make_shared<PanelData>();
    data->at = now;
    data->appsReady = true;
    data->cpuName = L"Example CPU 9 5900";
    data->cpuGhz = 4.6;
    data->gpuName = L"Example Graphics RX 7900";
    data->gpuFanRpm = scene.hot ? 1480 : 539;
    data->finishedCpu = .4;
    data->interruptsCpu = .6;
    data->systemMemoryMb = 15.1 * 1024;
    data->diskLeader = L"Database Server";
    data->disks = {
        {L"D:", L"Example SSD Two", true, false, 836, 954, 0, 0, 0, 37.0},
        {L"C:", L"Example SSD One", true, true, 295, 930, 22.7, 6.0, 29.6, 53.0},
        {L"E:", L"Example Disk", false, false, 459, 932, 0, 0, 0, std::nullopt}};
    auto app = [&](PCWSTR name, uint32_t processes, uint32_t programs, double cpu, double mb,
                   double gpu, std::optional<double> vram) -> PanelApp& {
        PanelApp item;
        item.key = item.name = name;
        item.processes = processes; item.programs = programs;
        item.cpu = cpu; item.memoryMb = mb; item.gpu = gpu; item.vramMb = vram;
        data->apps.push_back(item);
        return data->apps.back();
    };
    wchar_t system[MAX_PATH]{};
    GetSystemDirectoryW(system, MAX_PATH);
    auto icon = [&](PCWSTR file) { return std::wstring(system) + L"\\" + file; };
    double lead = scene.hot ? 71.2 : 5.3;
    {
        auto& studio = app(L"Studio", 631, 18, lead, 5940, .1, 289.0);
        studio.iconSource = icon(L"mmc.exe");
        double part = lead / 5.3;
        studio.parts = {{L"Script engine", 4, 4.4 * part, 167}, {L"Studio", 19, .3 * part, 1843},
                        {L"Studio Agent", 54, .2 * part, 3380}, {L"shell", 10, .1 * part, 28},
                        {L"Runtime", 177, 0, 272}};
        for (int i = 0; i < 13; ++i)
            studio.parts.push_back({L"Helper " + std::to_wstring(i), 1, .3 * part / 13, 250.0 / 13});
    }
    app(L"Database Server", 2, 1, scene.hot ? 8.4 : 3.3, 2431, 0, 0.0);
    app(L"Virus Scanner", 6, 3, scene.hot ? 5.1 : 2.9, 810, 0, 0.0).iconSource = icon(L"cmd.exe");
    auto& windows = app(L"Windows", 143, 60, scene.hot ? 2.6 : .7, 808, 0, 230.0);
    windows.key = L"win:system";
    windows.isWindows = true;
    windows.iconSource = icon(L"control.exe");
    windows.parts = {{L"System", 1, .4, .1}, {L"Client Server Runtime Process", 2, .2, 9},
                     {L"Example Service", 1, .1, 798.9}};
    app(L"File Search", 1, 1, scene.hot ? 1.3 : .4, 889, 0, 0.0).iconSource = icon(L"charmap.exe");
    app(L"Mouse Options+", 6, 2, .3, 191, 0, 50.0);
    app(L"Cloud Drive", 2, 2, .1, 59, 0, 0.0);
    app(L"Web Browser", 12, 2, scene.hot ? 1.1 : 0, 676, scene.hot ? 61 : 0, 492.0);
    app(L"Linux (VM)", 5, 2, 0, 2757, 0, 0.0);
    auto& compositor = app(L"Desktop Window Manager", 1, 1, 0, 57, scene.hot ? 2.4 : 0, std::nullopt);
    compositor.key = L"win:dwm";
    compositor.isWindows = true;
    while (data->apps.size() < 51) {
        size_t i = data->apps.size();
        app((L"Background service " + std::to_wstring(i)).c_str(), 1, 1, 0, 2.0 + i, 0, 0.0);
    }

    MetricsSnapshot sample;
    sample.capturedAt = now;
    sample.cpuAvailable = sample.gpuAvailable = sample.ramAvailable = sample.vramAvailable =
        sample.netAvailable = true;
    data->cpu = data->finishedCpu + data->interruptsCpu;
    for (auto& item : data->apps) data->cpu += item.cpu;
    data->gpu = scene.hot ? 64 : .1;
    sample.cpu = data->cpu; sample.gpu = data->gpu;
    sample.ram = 47.5; sample.ramUsedGb = 30.4; sample.ramTotalGb = 63.9;
    sample.vram = 8.4; sample.vramUsedGb = 2.0; sample.vramTotalGb = 23.9;
    sample.netDownBytes = 22 * 1024; sample.netUpBytes = 87 * 1024;
    if (scene.sensors) sample.cpuTemp = (scene.hot ? 87 : 68) + scene.extraHeat;
    sample.gpuTemp = scene.hot ? 81 : 49;
    for (int i = 0; i <= 60; ++i) {
        PanelTotals total;
        total.at = now - std::chrono::seconds(60 - i);
        int back = 60 - i;
        total.cpu = scene.hot ? std::min(92.0, 20 + i * 6.0) - 2 * std::abs(std::sin(back * 1.3))
                              : wave(back, 14.1, 22, 9);
        total.ram = wave(back, 47.5, .5, 12);
        total.gpu = scene.hot ? std::min(64.0, 2 + i * 4.0) : .1;
        total.disk = std::max(0.0, wave(back, 22.7, back > 24 && back < 34 ? -30 : 14, 7));
        if (scene.sensors)
            total.cpuTemp = (scene.hot ? std::min(87.0, 64 + i * .6) : wave(back, 68, 4, 11)) + scene.extraHeat;
        total.gpuTemp = scene.hot ? std::min(81.0, 52 + i * .6) : 49;
        total.diskTemp = 53;
        panelTest::totals.push_back(total);
        if (60 - i <= scene.ageSeconds)
            data->apps[0].cpuHistory.emplace_back(total.at, static_cast<float>(*total.cpu * lead / sample.cpu));
    }
    panelTest::data = data;
    PublishMetrics(sample);
}
// A new sample of the same scene, optionally changed by the caller.
template <class Change>
void ChangePanelData(Change change) {
    auto next = std::make_shared<PanelData>(*panelTest::data);
    next->at = SampleTime::clock::now();
    change(*next);
    panelTest::data = next;
}

std::shared_ptr<ModSettings> PanelTestSettings() {
    auto settings = std::make_shared<ModSettings>();
    settings->fontFamily = L"Segoe UI Variable Text";
    settings->graphColor = kDefaultGraphColor;
    settings->warningColor = kDefaultWarningColor;
    settings->criticalColor = kDefaultCriticalColor;
    return settings;
}

struct PanelFixture {
    Grid frame, root;
    void Attach(Windows::UI::Xaml::Hosting::DesktopWindowXamlSource island, HWND child) {
        root.Name(L"RootGrid");
        root.RequestedTheme(ElementTheme::Dark);
        root.Background(SolidColorBrush(Color{255, 28, 28, 30}));
        frame.Children().Append(root);
        island.Content(frame);
        SetWindowPos(child, nullptr, 0, 0, 1200, 48, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    void Wait(int milliseconds) {
        auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(milliseconds);
        while (std::chrono::steady_clock::now() < end) {
            Pump();
            MsgWaitForMultipleObjects(0, nullptr, FALSE, 5, QS_ALLINPUT);
        }
    }
    template <class Condition>
    bool Until(Condition condition, int milliseconds = 5000) {
        auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(milliseconds);
        while (!condition()) {
            if (std::chrono::steady_clock::now() > end) return false;
            Pump();
            MsgWaitForMultipleObjects(0, nullptr, FALSE, 5, QS_ALLINPUT);
        }
        return true;
    }
    // Activation through the same pattern a screen reader uses.
    void Invoke(Button button) { Automation::Peers::ButtonAutomationPeer(button).Invoke(); }
    uint32_t Popups() { return VisualTreeHelper::GetOpenPopupsForXamlRoot(root.XamlRoot()).Size(); }
    WidgetPanel& Open(std::source_location caller = std::source_location::current()) {
        PanelCheck(g_widgetPanel, "the widget has no panel button");
        // A press right after closing is the one that closed it.
        Until([&] { return SampleTime::clock::now() - g_widgetPanel->closedAt > std::chrono::milliseconds(260); });
        Invoke(g_widgetPanel->button);
        if (!Until([&] { return g_widgetPanel->open && Popups() == 1; })) {
            std::wcout << L"Not open, line " << caller.line() << L": open " << g_widgetPanel->open
                       << L", popups " << Popups() << L"\n";
            PanelCheck(false, "a click did not open it");
        }
        Wait(100);
        return *g_widgetPanel;
    }
    void Close(WidgetPanel& p) {
        Invoke(p.button);
        PanelCheck(Until([&] { return !p.open && Popups() == 0; }), "a second click did not close it");
    }
    void Page(WidgetPanel& p, PanelPage page) {
        p.resources[static_cast<size_t>(page)].button.IsChecked(true);
        PanelCheck(p.page == page, "a resource button did not switch the page");
        Wait(60);
    }
    Button Row(WidgetPanel& p, const std::wstring& key) {
        if (key == kPanelRestKey) return p.restRow->root.as<Button>();
        for (auto& row : p.rows)
            if (row->key == key) return row->root.as<Button>();
        PanelCheck(false, "an expected app row is missing");
        return nullptr;
    }
    std::wstring Text(WidgetPanel& p, PCWSTR name) { return std::wstring(PanelPart(p, name).Text()); }
    void Save(WidgetPanel& p, const std::wstring& folder, const std::wstring& file) {
        // Acrylic cannot be rendered to a bitmap; its fallback color can.
        auto presenter = VisualTreeHelper::GetParent(p.content).as<ContentPresenter>();
        auto material = p.content.Resources().Lookup(box_value(L"Material")).as<AcrylicBrush>();
        presenter.Background(SolidColorBrush(material.FallbackColor()));
        Wait(50);
        SaveImage(presenter, folder, file.c_str());
    }
};

struct PanelLoadCounts { DWORD handles = 0; int threads = 0; };
PanelLoadCounts CountPanelResources() {
    PanelLoadCounts counts;
    GetProcessHandleCount(GetCurrentProcess(), &counts.handles);
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    THREADENTRY32 entry{sizeof(entry)};
    for (BOOL more = Thread32First(snapshot, &entry); more; more = Thread32Next(snapshot, &entry))
        counts.threads += entry.th32OwnerProcessID == GetCurrentProcessId();
    CloseHandle(snapshot);
    return counts;
}
// Keys go only to the input window of this process, never to the desktop.
void PostKeyToPanel(WPARAM key) {
    EnumThreadWindows(GetCurrentThreadId(), [](HWND window, LPARAM key) -> BOOL {
        EnumChildWindows(window, [](HWND child, LPARAM key) -> BOOL {
            wchar_t name[64]{};
            GetClassNameW(child, name, 64);
            if (!wcscmp(name, L"Windows.UI.Input.InputSite.WindowClass")) {
                bool extended = key >= VK_END && key <= VK_DOWN;
                LPARAM code = 1 | (MapVirtualKeyW(static_cast<UINT>(key), MAPVK_VK_TO_VSC) << 16) |
                              (extended ? 1 << 24 : 0);
                PostMessageW(child, WM_KEYDOWN, key, code);
                PostMessageW(child, WM_KEYUP, key, code | 0xC0000000);
            }
            return TRUE;
        }, key);
        return TRUE;
    }, static_cast<LPARAM>(key));
}

// The rows of the list and the pinned rows add up to the shown total.
void CheckPanelTexts(PanelFixture& fixture, WidgetPanel& p) {
    PanelCheck(fixture.Text(p, L"Heading") == L"Busiest app: Studio", "wrong heading");
    PanelCheck(fixture.Text(p, L"Summary") == L"5% of the 14% load", "wrong summary");
    PanelCheck(fixture.Text(p, L"Hardware") == L"Example CPU 9 5900, 4.6 GHz", "wrong hardware line");
    PanelCheck(p.mainCount == 7 && p.shown.size() == 7, "idle apps are not grouped");
    PanelCheck(p.restRow->label.Text() == L"44 more apps and the system" &&
                   p.restRow->main.Text() == L"1.0%", "the pinned row does not hold the rest");
    PanelCheck(p.resources[0].narrator == L"CPU, 14%, 68 \u00B0C", "wrong Narrator name of a resource");
    PanelCheck(p.rows[0]->narrator == L"Studio, CPU 5.3%, Memory 5.8 GB, collapsed",
               "wrong Narrator name of an app");
    PanelFormat en{false, L"."}, uk{true, L","};
    PanelCheck(uk.Count(kPanelProcesses, 1) == L"1 процес" && uk.Count(kPanelProcesses, 3) == L"3 процеси" &&
                   uk.Count(kPanelProcesses, 11) == L"11 процесів" && uk.Count(kPanelProcesses, 14) == L"14 процесів" &&
                   uk.Count(kPanelProcesses, 21) == L"21 процес" && uk.Count(kPanelProcesses, 112) == L"112 процесів" &&
                   uk.Count(kPanelProcesses, 0) == L"0 процесів" && en.Count(kPanelProcesses, 1) == L"1 process" &&
                   en.Count(kPanelProcesses, 21) == L"21 processes", "wrong plural form");
    PanelCheck(uk.Percent(5.34) == L"5,3%" && uk.Percent(.04) == L"0%" && uk.Memory(5940) == L"5,8 ГБ" &&
                   en.Memory(.2) == L"<1 MB" && en.Memory(0) == L"0 MB" && en.Memory(810.4) == L"810 MB",
               "wrong number format");
}

void CheckPanelGraph() {
    auto now = SampleTime::clock::now();
    PanelSeries series;
    for (int i = 70; i >= 0; --i)
        series.emplace_back(now - std::chrono::seconds(i),
                            i == 30 ? std::nullopt : std::optional<double>(i == 0 ? 100 : 50));
    auto geometry = PanelGraph(series, now, std::chrono::seconds(5), 354, 112);
    PanelCheck(geometry.Figures().Size() == 2, "a missing sample is drawn as measured");
    auto last = geometry.Figures().GetAt(1).Segments().GetAt(0).as<PolyLineSegment>().Points();
    auto end = last.GetAt(last.Size() - 1);
    PanelCheck(std::abs(end.X - 354) < .1 && std::abs(end.Y - 1) < .1, "the graph scale is not 0-100");
    PanelCheck(geometry.Figures().GetAt(0).StartPoint().X >= 0, "the graph is longer than a minute");
}

// The heading names an app, says that the load is low or stays neutral.
void CheckPanelHeadings(PanelFixture& fixture, WidgetPanel& p) {
    auto shows = [&](PCWSTR heading, PCWSTR summary) {
        bool shown = fixture.Until([&] {
            return fixture.Text(p, L"Heading") == heading && fixture.Text(p, L"Summary") == summary;
        }, 2500);
        if (!shown)
            std::wcout << L"Instead: " << fixture.Text(p, L"Heading") << L" | " << fixture.Text(p, L"Summary") << L"\n";
        return shown;
    };
    // Every app gets the same small load.
    auto spread = [&](double each, double total) {
        ChangePanelData([&](PanelData& d) {
            for (auto& app : d.apps) { app.cpu = app.gpu = each; }
            d.cpu = d.gpu = total;
        });
        std::lock_guard lock(g_metricsMutex);
        auto& sample = g_publishedMetrics.back().snapshot;
        sample.cpu = sample.gpu = total;
    };
    PublishPanelScene({});
    fixture.Page(p, PanelPage::Cpu);
    PanelCheck(shows(L"Busiest app: Studio", L"5% of the 14% load"), "wrong leader");
    ChangePanelData([](PanelData& d) { d.apps[0].cpu = 2.4; d.apps[1].cpu = 2.9; });
    p.leaderAt = {};
    PanelCheck(shows(L"Busiest app: Database Server", L"3% of the 14% load"), "a small step changed the kind of the heading");
    spread(1.8, 93);
    PanelCheck(shows(L"No single app stands out", L"93% in use"), "a busy processor is called idle");
    spread(.1, 12);
    PanelCheck(shows(L"No single app stands out", L"12% in use"), "the idle state starts too early");
    spread(.1, 6);
    PanelCheck(shows(L"The CPU is almost idle", L"6% in use"), "an idle processor is not called so");
    spread(.1, 12);
    PanelCheck(shows(L"The CPU is almost idle", L"12% in use"), "a small step ended the idle state");
    spread(2.5, 50);
    PanelCheck(shows(L"No single app stands out", L"50% in use"), "an app below the limit became the leader");

    fixture.Page(p, PanelPage::Gpu);
    PanelCheck(shows(L"No single app stands out", L"GPU memory: 2.0 of 23.9 GB"), "a busy graphics card is called idle");
    PublishPanelScene({60, true});
    PanelCheck(shows(L"Busiest app: Web Browser", L"61%, GPU in total 64%"), "wrong graphics card summary");
    p.all = true;
    ChangePanelData([](PanelData& d) {
        d.gpu = 0;
        for (auto& app : d.apps) {
            app.gpu = 0;
            if (app.key != L"Studio") app.vramMb = std::nullopt;
        }
    });
    {
        std::lock_guard lock(g_metricsMutex);
        auto& sample = g_publishedMetrics.back().snapshot;
        sample.gpuAvailable = sample.vramAvailable = false;
    }
    PanelCheck(shows(L"GPU", L"-"), "an unknown graphics card has a load");
    PanelCheck(p.shown.size() == 1 && p.rows[0]->key == L"Studio" && p.rows[0]->main.Text() == L"-" &&
                   p.rows[0]->second.Text() == L"289 MB" && p.restRow->main.Text() == L"-",
               "an unknown load of the graphics card is shown as a number");
    p.all = false;

    PublishPanelScene({});
    fixture.Page(p, PanelPage::Memory);
    PanelCheck(shows(L"Most memory: Studio", L"5.8 GB of 30.4 in use"), "wrong use of memory");
    {
        std::lock_guard lock(g_metricsMutex);
        g_publishedMetrics.back().snapshot.ramAvailable = false;
    }
    ChangePanelData([](PanelData&) {});
    PanelCheck(shows(L"Most memory: Studio", L"5.8 GB"), "an unknown use of memory is shown as a number");

    // A cut name can be read in full.
    PublishPanelScene({});
    const std::wstring name = L"An example of a product whose name is much longer than its row";
    ChangePanelData([&](PanelData& d) { d.apps[0].name = name; });
    p.leaderAt = {};
    auto tip = [](TextBlock text) { return std::wstring(unbox_value_or<hstring>(ToolTipService::GetToolTip(text), L"")); };
    PanelCheck(fixture.Until([&] {
        return tip(p.rows[0]->caption) == name && tip(PanelPart(p, L"Heading")) == L"Most memory: " + name;
    }) && tip(p.rows[1]->caption).empty(), "a cut name cannot be read");
    PublishPanelScene({});
    PanelCheck(fixture.Until([&] { return tip(p.rows[0]->caption).empty() && tip(PanelPart(p, L"Heading")).empty(); }),
               "a name that fits has a tooltip");
}

// No rate runs into the name of its line.
template <class Apply>
void CheckPanelNetwork(PanelFixture& fixture, Apply apply) {
    for (bool bits : {false, true}) {
        apply([&](auto& s) { s.networkBits = bits; });
        PublishPanelScene({});
        auto& p = fixture.Open();
        auto label = PanelPart(p, L"NetworkLabel"), rates = PanelPart(p, L"Network");
        PanelCheck(label.Visibility() == Visibility::Visible, "an ordinary rate hides the name of the line");
        for (double rate : {1.2e3, 9.9e5, 1.2e6, 1.24e7, 1.18e8, 1.25e9}) {
            {
                std::lock_guard lock(g_metricsMutex);
                auto& sample = g_publishedMetrics.back().snapshot;
                sample.netDownBytes = rate;
                sample.netUpBytes = rate * .86;
            }
            UpdatePanel(p);
            p.content.UpdateLayout();
            bool named = label.Visibility() == Visibility::Visible;
            double width = rates.ActualWidth() + (named ? label.ActualWidth() + 6 : 0);
            PanelCheck(!rates.IsTextTrimmed() && !label.IsTextTrimmed() && width <= 142.5,
                       "the network line does not fit");
        }
        fixture.Close(p);
    }
    apply([](auto& s) { s.networkBits = false; });
}

void DetailsPanelChecks(Windows::UI::Xaml::Hosting::DesktopWindowXamlSource island,
                        HWND window, HWND child, const std::wstring& folder) {
    HHOOK cloak = SetWindowsHookExW(WH_CBT, CloakPanelPopup, nullptr, GetCurrentThreadId());
    PanelCheck(cloak, "the popup cannot be kept off the screen");
    PanelFixture fixture;
    fixture.Attach(island, child);
    auto& root = fixture.root;
    auto settings = PanelTestSettings();
    auto apply = [&](auto change) {
        settings = std::make_shared<ModSettings>(*settings);
        change(*settings);
        g_settings = settings;
        ApplyWidgetSettings();
    };
    g_settings = settings;
    g_metricsWorker.emplace();  // No providers; only synthetic samples.
    PublishPanelScene({});
    PanelCheck(InjectWidget(fixture.frame), "the widget was not added");
    fixture.Wait(100);
    if (g_timer) g_timer.Stop();  // The fixture has no taskbar to look for.

    // Off: the widget has no extra element and ignores the mouse.
    PanelCheck(!g_widgetPanel && !g_widgetHost.IsHitTestVisible() && g_widgetHost.Children().Size() == 2,
               "the widget changed with the setting off");
    apply([](auto& s) { s.detailsPanel = true; s.showNetwork = true; });
    PanelCheck(g_widgetPanel && g_widgetHost.IsHitTestVisible() && g_widgetHost.Children().Size() == 3 &&
                   !g_widget.IsHitTestVisible(), "the button is missing with the setting on");
    root.UpdateLayout();
    PanelCheck(!g_widgetPanel->content && !panelTest::starts, "a closed panel does work");
    // Every point of the widget belongs to the button, nothing around it does.
    auto widgetBounds = g_widgetHost.TransformToVisual(nullptr).TransformBounds(
        {0, 0, static_cast<float>(g_widgetHost.ActualWidth()), static_cast<float>(g_widgetHost.ActualHeight())});
    auto hitsButton = [&](float x, float y) {
        auto hits = VisualTreeHelper::FindElementsInHostCoordinates(Point{x, y}, root).First();
        DependencyObject top = hits.HasCurrent() ? hits.Current().as<DependencyObject>() : nullptr;
        while (top && top != g_widgetPanel->button) top = VisualTreeHelper::GetParent(top);
        return top != nullptr;
    };
    for (float x = 4; x < widgetBounds.Width - 2; x += 8) {
        for (float y = 3; y < widgetBounds.Height - 2; y += 6)
            PanelCheck(hitsButton(widgetBounds.X + x, widgetBounds.Y + y), "a part of the widget ignores clicks");
    }
    PanelCheck(!hitsButton(widgetBounds.X + widgetBounds.Width + 4, widgetBounds.Y + 10),
               "the button is larger than the widget");
    CheckPanelGraph();

    // A failure while it is built leaves the button, and the next click works.
    panelTest::failBuild = true;
    fixture.Invoke(g_widgetPanel->button);
    fixture.Wait(100);
    PanelCheck(!panelTest::failBuild && !g_widgetPanel->open && !g_widgetPanel->flyout && !g_widgetPanel->content &&
                   g_widgetPanel->revokers.size() == 1 && !panelTest::starts, "a half-built panel was kept");

    // Just opened: totals at once, apps after the first reading.
    PublishPanelScene({});
    panelTest::data = nullptr;
    auto* p = &fixture.Open();
    PanelCheck(fixture.Text(*p, L"Heading") == L"CPU" && fixture.Text(*p, L"Summary") == L"14% in use" &&
                   p->shown.empty() &&
                   PanelPart<XamlPath>(*p, L"Loading").Visibility() == Visibility::Visible,
               "the first second is not shown honestly");
    panelTest::failRows = true;  // The next update puts the list right.
    PublishPanelScene({});
    fixture.Until([&] { return !p->open || (!panelTest::failRows && p->shown.size() == 7); });
    PanelCheck(p->open, "it closed by itself, for example because another window was activated");
    PanelCheck(PanelPart<StackPanel>(*p, L"Rows").Children().Size() == p->shown.size(),
               "a failed update left rows behind");
    PanelCheck(p->shown.size() == 7, "the apps did not appear");
    CheckPanelTexts(fixture, *p);
    PanelCheck(fixture.Until([&] { return p->icons.size() == 4 && !p->iconJob; }) &&
                   p->rows[0]->icon.Source() && !p->rows[1]->icon.Source() &&
                   p->rows[1]->outline.Visibility() == Visibility::Visible, "wrong app icons");

    // Several samples update the same elements and keep the scroll position.
    fixture.Page(*p, PanelPage::Memory);
    auto list = PanelPart<ScrollViewer>(*p, L"List");
    list.ChangeView(nullptr, 40.0, nullptr, true);
    fixture.Wait(100);
    auto first = p->shown.front();
    for (int i = 1; i <= 3; ++i) {
        ChangePanelData([&](PanelData& d) { d.apps[1].memoryMb += 1024; });
        fixture.Wait(400);
    }
    PanelCheck(p->shown.front() == first && std::abs(list.VerticalOffset() - 40) < 1 &&
                   p->rows.size() < 16, "an update rebuilt or scrolled the list");
    PanelCheck(fixture.Text(*p, L"Heading") == L"Most memory: Studio" &&
                   p->sharedRow->main.Text() == L"15.1 GB", "wrong memory page");

    fixture.Page(*p, PanelPage::Gpu);
    PanelCheck(fixture.Text(*p, L"Hardware") == L"Example Graphics RX 7900, fan 539 rpm",
               "the fan is missing though it fits");
    ChangePanelData([](PanelData& d) { d.gpuName = L"Example Graphics RX 7900 Extended"; });
    fixture.Wait(400);
    PanelCheck(fixture.Text(*p, L"Hardware") == L"Example Graphics RX 7900 Extended" &&
                   PanelPart<Border>(*p, L"RestBox").Visibility() == Visibility::Collapsed,
               "a long name does not replace the fan");

    CheckPanelHeadings(fixture, *p);

    // The order changes only every five seconds and never under the pointer.
    auto top = [&] { return p->order.front(); };
    PublishPanelScene({});
    fixture.Page(*p, PanelPage::Cpu);
    ChangePanelData([](PanelData& d) { d.apps[1].cpu = 50; });
    fixture.Wait(400);
    PanelCheck(top() == L"Studio", "the order changed between two sorts");
    p->pointerOver = true;
    p->orderAt = {};
    fixture.Wait(1200);
    PanelCheck(top() == L"Studio", "the order changed under the pointer");
    p->pointerOver = false;
    fixture.Wait(1200);
    PanelCheck(top() == L"Database Server", "the list was not sorted again");

    // One app opens in place; its parts add up; a closed app disappears.
    PublishPanelScene({});
    p->orderAt = {};
    fixture.Wait(1200);
    fixture.Invoke(fixture.Row(*p, L"Studio"));
    PanelCheck(fixture.Until([&] { return p->selected == L"Studio"; }), "an app did not open");
    PanelCheck(fixture.Text(*p, L"Heading") == L"Studio and all it started" &&
                   fixture.Text(*p, L"Summary") == L"5.3% CPU, 5.8 GB memory, 0.1% GPU" &&
                   p->shown.size() == 8 && p->parts[5]->label.Text() == L"13 more apps" &&
                   p->parts[5]->main.Text() == L"0.3%" && p->contentHeight == 7 * 32 + 6 * 24,
               "wrong content of an open app");
    // An app without parts is marked as well; one that leaves the list is not.
    fixture.Invoke(fixture.Row(*p, L"Database Server"));
    PanelCheck(fixture.Until([&] { return p->selected == L"Database Server"; }), "an app without parts did not open");
    PanelCheck(fixture.Row(*p, L"Database Server").BorderBrush() == PanelBrush(*p, L"HoverEdge") &&
                   !fixture.Row(*p, L"Studio").BorderBrush(), "the chosen app has no frame");
    PanelCheck(std::any_of(p->rows.begin(), p->rows.end(), [](auto& row) {
        return row->key == L"Database Server" && row->narrator.ends_with(L", selected");
    }), "Narrator does not know the chosen app");
    ChangePanelData([](PanelData& d) { d.apps[1].cpu = 0; });
    p->orderAt = {};
    fixture.Page(*p, PanelPage::Gpu);
    fixture.Page(*p, PanelPage::Cpu);
    PanelCheck(p->selected.empty() && fixture.Text(*p, L"Heading") == L"Busiest app: Studio",
               "the heading stayed with an app that is not in the list");
    PublishPanelScene({});
    p->orderAt = {};
    fixture.Wait(1200);
    fixture.Invoke(fixture.Row(*p, L"Studio"));
    PanelCheck(fixture.Until([&] { return p->selected == L"Studio" && p->shown.size() == 8; }),
               "an app did not open again");
    ChangePanelData([](PanelData& d) { d.apps.erase(d.apps.begin()); });
    PanelCheck(fixture.Until([&] { return p->selected.empty() && p->shown.size() == 6; }),
               "a closed app stayed in the list");
    PublishPanelScene({});
    p->orderAt = {};
    fixture.Wait(1200);
    fixture.Invoke(fixture.Row(*p, kPanelRestKey));
    PanelCheck(fixture.Until([&] { return p->all && p->shown.size() == 53; }), "the rest did not open");
    for (auto& row : p->rows)
        PanelCheck(row->key != L"win:dwm" || (row->gear.Visibility() == Visibility::Visible &&
                                              row->outline.Visibility() == Visibility::Collapsed),
                   "a part of Windows without an icon looks like an app");
    fixture.Page(*p, PanelPage::Disk);
    PanelCheck(!p->all && p->shown.size() == 3 &&
                   fixture.Text(*p, L"Heading") == L"Write 30 MB/s, read 6 MB/s" &&
                   p->drives[2]->second.Text() == L"none", "wrong disk page");
    ChangePanelData([](PanelData& d) {
        for (auto& disk : d.disks) disk.active = std::nullopt;
        d.disks[2].ssd = std::nullopt;
    });
    PanelCheck(fixture.Until([&] { return fixture.Text(*p, L"Heading") == L"Disk"; }) &&
                   p->drives[0]->main.Text() == L"-" && fixture.Text(*p, L"Summary") == L"-",
               "an unknown activity is shown as a number");
    p->openedAt = SampleTime::clock::now();
    ChangePanelData([](PanelData& d) { d.disks.clear(); });
    PanelCheck(fixture.Until([&] { return p->shown.empty(); }) &&
                   PanelPart(*p, L"NoApps").Visibility() == Visibility::Collapsed, "missing drives are reported too soon");
    p->openedAt -= std::chrono::seconds(10);
    PanelCheck(fixture.Until([&] { return PanelPart(*p, L"NoApps").Visibility() == Visibility::Visible; }) &&
                   fixture.Text(*p, L"NoApps") == L"The drives could not be read.", "nothing says that the drives are missing");

    // Escape closes, everything that ran for the open panel stops.
    PostKeyToPanel(VK_ESCAPE);
    PanelCheck(fixture.Until([&] { return !p->open && !fixture.Popups(); }), "Escape did not close it");
    PanelCheck(panelTest::starts == 1 && !panelTest::running && !p->timer.IsEnabled() &&
                   (!p->iconJob || p->iconJob->stop),
               "a closed panel still works");
    PublishPanelScene({});
    p = &fixture.Open();
    PanelCheck(p->page == PanelPage::Disk || p->page == PanelPage::Cpu, "wrong page after reopening");
    PanelCheck(p->page == PanelPage::Cpu && p->selected.empty() && !p->all, "reopening kept the old state");

    // Theme, limits and colors change in place while it is open.
    auto content = p->content;
    root.RequestedTheme(ElementTheme::Light);
    PanelCheck(fixture.Until([&] { return p->light; }) && p->content == content &&
                   PanelBrush(*p, L"Accent").Color() == Color{255, 0, 95, 184}, "the light theme was not applied");
    apply([](auto& s) { s.cpuWarningTemp = 50; s.cpuCriticalTemp = 60; });
    PanelCheck(fixture.Until([&] { return p->resources[0].alarm.Visibility() == Visibility::Visible; }) &&
                   p->open && p->resources[0].alarm.Child().as<TextBlock>().Text() == L"Hot 68 \u00B0C" &&
                   fixture.Text(*p, L"Peak") == L"Above 60 \u00B0C for over a minute", "a new limit was not applied");
    // The graph ends at 100 degrees, the highest limit is above that.
    apply([](auto& s) { s.cpuWarningTemp = 90; s.cpuCriticalTemp = 105; });
    PublishPanelScene({.extraHeat = 40});
    PanelCheck(fixture.Until([&] { return fixture.Text(*p, L"LimitLabel") == L"105\u00B0"; }) &&
                   PanelPart<XamlRectangle>(*p, L"LimitMark").Visibility() == Visibility::Visible &&
                   Canvas::GetTop(PanelPart<XamlRectangle>(*p, L"LimitMark")) >= 0,
               "a limit above 100 degrees left the graph");
    PublishPanelScene({});
    apply([](auto& s) { s.adaptiveColors = false; s.graphColor = L"#112233"; });
    PanelCheck(fixture.Until([&] { return PanelBrush(*p, L"Accent").Color() == Color{255, 17, 34, 51}; }),
               "the graph color setting was not applied");
    apply([](auto& s) { s.adaptiveColors = true; s.cpuWarningTemp = 75; s.cpuCriticalTemp = 85; });
    // Turning the setting off removes everything at once.
    apply([](auto& s) { s.detailsPanel = false; });
    PanelCheck(!g_widgetPanel && !g_widgetHost.IsHitTestVisible() && g_widgetHost.Children().Size() == 2 &&
                   !panelTest::running, "the setting did not remove the open panel");
    PanelCheck(fixture.Until([&] { return !fixture.Popups(); }), "the popup outlived the setting");
    root.RequestedTheme(ElementTheme::Dark);
    apply([](auto& s) { s.detailsPanel = true; });
    root.UpdateLayout();

    // A popup that went away without a word stops the work, too.
    PublishPanelScene({});
    p = &fixture.Open();
    p->revokers.back()();  // The handler of its closing.
    p->revokers.pop_back();
    p->flyout.Hide();
    PanelCheck(fixture.Until([&] { return !p->open && !panelTest::running; }), "a lost popup left the panel working");
    apply([](auto& s) { s.detailsPanel = false; });
    apply([](auto& s) { s.detailsPanel = true; });
    root.UpdateLayout();

    // Commands: both close the panel; the move editor closes it as well.
    PublishPanelScene({});
    p = &fixture.Open();
    fixture.Invoke(PanelPart<Button>(*p, L"TaskManager"));
    PanelCheck(fixture.Until([&] { return !p->open && panelTest::launches == 1 && !fixture.Popups(); }),
               "Task Manager was not started once");
    p = &fixture.Open();
    CloseOpenPanel();
    PanelCheck(!p->open && fixture.Until([&] { return !fixture.Popups(); }), "the move editor left it open");
    p = &fixture.Open();
    ++g_panelEpoch;
    PanelCheck(fixture.Until([&] { return !p->open && !fixture.Popups(); }), "another panel left it open");

    // The first reading knows the names and the memory, but no loads yet.
    panelTest::data = nullptr;
    p = &fixture.Open();
    PublishPanelScene({});
    ChangePanelData([](PanelData& d) {
        d.appsReady = false;
        for (auto& app : d.apps) app.cpu = app.gpu = 0;
    });
    auto row = [&](PCWSTR key) -> PanelRowView& {
        for (auto& item : p->rows)
            if (item->key == key) return *item;
        throw std::runtime_error("Details panel: a row is missing");
    };
    PanelCheck(fixture.Until([&] { return !p->shown.empty(); }) &&
                   std::is_sorted(p->order.begin(), p->order.end(), [&](auto& a, auto& b) {
                       return FindPanelApp(*panelTest::data, a)->memoryMb > FindPanelApp(*panelTest::data, b)->memoryMb;
                   }) && row(L"Studio").main.Text() == L"-" && row(L"Studio").second.Text() == L"5.8 GB" &&
                   p->restRow->main.Text() == L"-" && fixture.Text(*p, L"Heading") == L"CPU" &&
                   PanelPart<XamlPath>(*p, L"Loading").Visibility() == Visibility::Collapsed,
               "the apps wait for their loads");
    fixture.Page(*p, PanelPage::Memory);
    PanelCheck(fixture.Text(*p, L"Heading") == L"Most memory: Studio" && row(L"Studio").second.Text() == L"-" &&
                   row(L"Studio").main.Text() == L"5.8 GB" && p->sharedRow->main.Text() == L"15.1 GB",
               "the memory page needs no loads");
    fixture.Page(*p, PanelPage::Gpu);
    PanelCheck(p->shown.empty(), "the graphics card has no apps before their loads");
    fixture.Page(*p, PanelPage::Cpu);
    PublishPanelScene({});
    PanelCheck(fixture.Until([&] { return row(L"Studio").main.Text() == L"5.3%"; }) && p->orderReady &&
                   fixture.Text(*p, L"Heading") == L"Busiest app: Studio", "the loads did not appear");
    fixture.Close(*p);

    // Keyboard: arrows move inside a group, Tab between the groups, Enter opens.
    p = &fixture.Open();
    auto focused = [&] { return Xaml::Input::FocusManager::GetFocusedElement(root.XamlRoot()); };
    PanelCheck(focused() == p->resources[0].button, "opening does not focus the current resource");
    auto press = [&](WPARAM key) { PostKeyToPanel(key); fixture.Wait(60); };
    press(VK_DOWN);
    PanelCheck(p->page == PanelPage::Memory && focused() == p->resources[1].button, "Down does not choose Memory");
    press(VK_UP);
    PanelCheck(p->page == PanelPage::Cpu, "Up does not choose CPU");
    press(VK_TAB);
    PanelCheck(focused() == PanelPart<Button>(*p, L"TaskManager"), "Tab does not leave the resources");
    press(VK_TAB);
    press(VK_TAB);
    PanelCheck(focused() == fixture.Row(*p, L"Studio"), "Tab does not reach the first app");
    ChangePanelData([](PanelData& d) { d.apps[1].cpu = 50; });
    p->orderAt = {};
    fixture.Wait(1200);
    PanelCheck(p->order.front() == L"Studio", "the order changed while the focus is in the list");
    press(VK_DOWN);
    PanelCheck(focused() == fixture.Row(*p, L"Database Server"), "Down does not move to the next app");
    press(VK_HOME);
    press(VK_RETURN);
    PanelCheck(p->selected == L"Studio" && p->shown.size() == 8, "Enter does not open an app");
    press(VK_END);
    PanelCheck(focused() == p->restRow->root, "End does not reach the last row");
    fixture.Close(*p);

    // A copy on another taskbar opens its own panel and closes the first one.
    {
        HWND second = CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 0, 100, 1200, 48, nullptr, nullptr,
                                      GetModuleHandleW(nullptr), nullptr);
        Windows::UI::Xaml::Hosting::DesktopWindowXamlSource other;
        auto native = other.as<IDesktopWindowXamlSourceNative>();
        check_hresult(native->AttachToWindow(second));
        HWND inner = nullptr;
        check_hresult(native->get_WindowHandle(&inner));
        SetWindowPos(inner, nullptr, 0, 0, 1200, 48, SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
        PanelFixture copyFixture;
        copyFixture.root.Name(L"RootGrid");
        copyFixture.frame.Children().Append(copyFixture.root);
        copyFixture.frame.Name(L"TaskbarFrame");
        other.Content(copyFixture.frame);
        static Grid* frameForTest = nullptr;
        frameForTest = &copyFixture.frame;
        g_testFindTaskbarFrame = [](HWND) -> FrameworkElement { return *frameForTest; };
        copyFixture.Wait(100);
        auto copySettings = std::make_shared<ModSettings>(*settings);
        copySettings->allMonitors = true;
        auto model = std::make_shared<WidgetPresentation>(
            WidgetPresentation{g_publishedMetrics.back().snapshot, {}, {}, MeasureWidgetFont(*settings)});
        SyncCopyContext sync{second, copySettings, model};
        SyncCopyOnOwner(&sync);
        auto* copy = FindWidgetCopy(second);
        PanelCheck(sync.succeeded && copy && copy->panel && copy->view.host.IsHitTestVisible(),
                   "a copy has no panel button");
        copyFixture.Wait(100);
        p = &fixture.Open();
        copyFixture.Invoke(copy->panel->button);
        PanelCheck(copyFixture.Until([&] { return copy->panel->open && copyFixture.Popups() == 1; }),
                   "a copy did not open its panel");
        PanelCheck(fixture.Until([&] { return !p->open && !fixture.Popups(); }), "two panels stayed open");
        PanelCheck(panelTest::running, "the second panel lost its sampler");
        PanelCheck(RemoveWidgetCopy(second) && !panelTest::running,
                   "removing a copy left its panel running");
        g_testFindTaskbarFrame = nullptr;
        copyFixture.Wait(300);
        other.Content(nullptr);
        other.Close();
        DestroyWindow(second);
    }
    std::wcout << L"PASS: details panel opens, updates, sorts, expands, closes and follows settings\n";

    // The six states of the mockup in both languages and themes, plus states
    // that need their own look at the texts.
    for (bool ukrainian : {false, true}) {
        panelTest::ukrainian = ukrainian;
        for (bool light : {false, true}) {
            apply([](auto& s) { s.detailsPanel = false; });
            root.RequestedTheme(light ? ElementTheme::Light : ElementTheme::Dark);
            apply([](auto& s) { s.detailsPanel = true; });
            root.UpdateLayout();
            struct State {
                PCWSTR name;
                PanelScene scene;
                PanelPage page = PanelPage::Cpu;
                PCWSTR expand = nullptr;
                bool all = false, contrast = false;
                double height = kPanelHeight;
                double memory = 0;
            } states[] = {{L"1-normal", {}},
                          {L"2-expanded", {}, PanelPage::Cpu, L"Studio"},
                          {L"3-memory", {}, PanelPage::Memory},
                          {L"4-disk", {}, PanelPage::Disk},
                          {L"5-hot", {60, true}},
                          {L"6-just-opened", {6}},
                          {L"7-gpu-warm", {60, true}, PanelPage::Gpu},
                          {L"8-no-sensor-all", {60, false, false}, PanelPage::Cpu, nullptr, true},
                          {L"9-low-screen", {}, PanelPage::Memory, nullptr, false, false, 430, 92},
                          {L"10-contrast", {60, true}, PanelPage::Cpu, L"Studio", false, true, kPanelHeight, 84},
                          {L"11-windows", {}, PanelPage::Cpu, L"win:system"},
                          {L"12-very-low-screen", {}, PanelPage::Cpu, L"Studio", false, false, 330}};
            for (const auto& state : states) {
                panelTest::contrast = state.contrast;
                PublishPanelScene(state.scene);
                if (state.memory) {
                    std::lock_guard lock(g_metricsMutex);
                    auto& sample = g_publishedMetrics.back().snapshot;
                    sample.ram = sample.vram = state.memory;
                    sample.vramUsedGb = 22;
                }
                p = &fixture.Open();
                p->height = state.height;
                SizePanel(*p);
                fixture.Page(*p, state.page);
                if (state.expand) ClickPanelRow(*p, state.expand);
                if (state.all) ClickPanelRow(*p, kPanelRestKey);
                fixture.Until([&] { return p->icons.size() >= 3 && !p->iconJob; }, 2000);
                UpdatePanel(*p);
                fixture.Wait(700);  // Scrolling and opening animations.
                for (PCWSTR name : {L"Heading", L"Summary", L"Hardware", L"Peak", L"TotalLegend",
                                    L"SecondColumn", L"MainColumn"})
                    PanelCheck(!PanelPart(*p, name).IsTextTrimmed(), "a caption does not fit");
                if (state.expand) {
                    auto cells = fixture.Row(*p, state.expand).Content().as<Grid>().Children();
                    PanelCheck(!cells.GetAt(1).as<TextBlock>().IsTextTrimmed(), "the name of an open app does not fit");
                }
                PanelCheck((PanelPart<Canvas>(*p, L"Graph").Visibility() == Visibility::Visible) == (state.height >= 400) &&
                               PanelPart<ScrollViewer>(*p, L"List").ActualHeight() >= 60, "a low screen has no room for the apps");
                for (auto& view : p->resources) {
                    auto pill = view.alarm.Visibility() == Visibility::Visible;
                    double side = pill ? view.alarm.ActualWidth() : view.side.ActualWidth();
                    PanelCheck(view.value.ActualWidth() + side <= 142 && !view.side.IsTextTrimmed(),
                               "a reading does not fit the rail");
                }
                fixture.Save(*p, folder, std::wstring(L"panel-") + state.name + (light ? L"-light" : L"-dark") +
                                             (ukrainian ? L"-uk.png" : L"-en.png"));
                fixture.Close(*p);
            }
            panelTest::contrast = false;
            CheckPanelNetwork(fixture, apply);
        }
    }
    panelTest::ukrainian = false;

    // Teardown with the panel open. Nothing may be left behind.
    PublishPanelScene({});
    auto cycle = [&] {
        PanelCheck(InjectWidget(fixture.frame), "the widget was not added again");
        if (g_timer) g_timer.Stop();
        root.UpdateLayout();
        fixture.Open();
        PanelCheck(RemoveWidget(), "the widget was not removed");
        PanelCheck(!g_widgetPanel && !panelTest::running && !g_openPanel,
                   "teardown left the panel running");
        PanelCheck(fixture.Until([&] { return !fixture.Popups(); }), "teardown left the popup");
    };
    PanelCheck(RemoveWidget(), "the widget was not removed");
    // Windows itself keeps a few handles for every flyout that may leave the
    // taskbar, so an empty one is the baseline.
    auto bare = [&] {
        Flyout flyout;
        flyout.ShouldConstrainToRootBounds(false);
        flyout.Content(TextBlock());
        flyout.ShowAt(root);
        PanelCheck(fixture.Until([&] { return fixture.Popups() == 1; }), "an empty flyout did not open");
        fixture.Wait(100);
        flyout.Hide();
        PanelCheck(fixture.Until([&] { return !fixture.Popups(); }), "an empty flyout did not close");
    };
    auto growth = [&](PCWSTR name, auto repeat) {
        for (int i = 0; i < 3; ++i) repeat();
        fixture.Wait(500);
        auto before = CountPanelResources();
        for (int i = 0; i < 20; ++i) repeat();
        fixture.Wait(500);
        auto after = CountPanelResources();
        std::wcout << name << L" x20: handles " << before.handles << L" -> " << after.handles
                   << L", threads " << before.threads << L" -> " << after.threads << L"\n";
        PanelCheck(after.threads <= before.threads + 2, "teardown leaks threads");
        return static_cast<int>(after.handles) - static_cast<int>(before.handles);
    };
    int baseline = growth(L"Empty system flyout", bare);
    int measured = growth(L"Teardown with the panel open", cycle);
    PanelCheck(measured <= baseline + 10, "teardown leaks handles");
    StopMetricsWorker();
    { std::lock_guard lock(g_metricsMutex); g_publishedMetrics.clear(); g_latestMetricsSequence = 0; }
    g_settings = std::make_shared<ModSettings>();
    island.Content(nullptr);
    UnhookWindowsHookEx(cloak);
    std::wcout << L"PASS: details panel teardown with the panel open\n";
}
