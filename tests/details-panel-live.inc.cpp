// The details panel with the real metrics worker and app reader. It prints only
// numbers. The pictures show the programs of this computer: keep them private.

// A number as the panel shows it: "5.3%", "0,4%", "5,8 GB", "810 MB", "<1 MB".
struct ShownNumber { double value = 0, rounding = 0; };
ShownNumber ParseShown(std::wstring text) {
    std::replace(text.begin(), text.end(), L',', L'.');
    bool percent = Contains(text, L"%");
    bool gigabytes = Contains(text, L"GB") || Contains(text, L"ГБ");
    if (text.starts_with(L"<")) return {.5, .5};
    double unit = gigabytes ? 1024 : 1;
    return {wcstod(text.c_str(), nullptr) * unit, (percent || gigabytes ? .05 : .5) * unit + 1e-6};
}

struct ShownSum {
    double value = 0, rounding = 0, worst = 0;
    int checks = 0;
    void Add(TextBlock text) {
        auto number = ParseShown(std::wstring(text.Text()));
        value += number.value;
        rounding += number.rounding;
    }
    // Every shown number is rounded, so the sum may be off by all of that.
    void Expect(double total, double tolerance, const char* what) {
        double difference = std::abs(value - total);
        if (difference > rounding + tolerance) {
            std::printf("%s: rows %.2f, total %.2f, rounding %.2f\n", what, value, total, rounding);
            PanelCheck(false, what);
        }
        worst = std::max(worst, difference);
        ++checks;
        value = rounding = 0;
    }
};

void LivePanelChecks(Windows::UI::Xaml::Hosting::DesktopWindowXamlSource island,
                     HWND child, const std::wstring& folder) {
    HHOOK cloak = SetWindowsHookExW(WH_CBT, CloakPanelPopup, nullptr, GetCurrentThreadId());
    PanelCheck(cloak, "the popup cannot be kept off the screen");
    HMODULE gdi32 = GetModuleHandleW(L"gdi32.dll");
    auto load = [&](auto& function, const char* name) {
        function = reinterpret_cast<std::remove_reference_t<decltype(function)>>(GetProcAddress(gdi32, name));
    };
    load(g_d3dkmtOpenAdapterFromLuid, "D3DKMTOpenAdapterFromLuid");
    load(g_d3dkmtQueryAdapterInfo, "D3DKMTQueryAdapterInfo");
    load(g_d3dkmtCloseAdapter, "D3DKMTCloseAdapter");
    load(g_d3dkmtEnumAdapters2, "D3DKMTEnumAdapters2");
    panelTest::live = true;
    panelTest::ukrainian = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_UKRAINIAN;

    PanelFixture fixture;
    fixture.Attach(island, child);
    auto settings = PanelTestSettings();
    settings->detailsPanel = settings->showNetwork = true;
    g_settings = settings;
    PanelCheck(StartMetricsWorker(), "the metrics worker did not start");
    PanelCheck(InjectWidget(fixture.frame), "the widget was not added");
    if (g_timer) g_timer.Stop();
    fixture.Wait(5000);

    using Clock = std::chrono::steady_clock;
    auto milliseconds = [](Clock::time_point since) {
        return std::chrono::duration<double, std::milli>(Clock::now() - since).count();
    };
    auto begin = Clock::now();
    TogglePanel(*g_widgetPanel);
    double opening = milliseconds(begin);
    auto& p = *g_widgetPanel;
    PanelCheck(p.open && p.page == PanelPage::Cpu, "the panel did not open on the processor");
    fixture.Wait(300);
    fixture.Save(p, folder, L"live-0-just-opened.png");
    PanelCheck(fixture.Until([&] { return p.renderedData && p.renderedData->appsReady; }, 10000),
               "no apps in ten seconds");
    std::printf("opening %.1f ms on the UI thread, apps after %.0f ms\n", opening, milliseconds(begin));

    ShownSum cpu, memory, partCpu, partMemory;
    double widgetApart = 0, widgetApartSum = 0, gpuApart = 0;
    auto newest = [] {
        std::lock_guard lock(g_metricsMutex);
        return g_publishedMetrics.back().snapshot.capturedAt;
    };
    std::vector<double> updates, layouts;
    auto check = [&](SampleTime sample) {
        const auto& data = *p.renderedData;
        auto in = ReadPanelInput(p);
        // Between two updates the widget is a second ahead of the apps.
        if (in.data != p.renderedData || in.now.capturedAt != sample || sample > data.at) return;
        std::vector<PanelRowView*> rows;
        for (auto& row : p.rows)
            if (!row->key.empty()) rows.push_back(row.get());
        auto addRows = [&](ShownSum& sum) {
            for (auto* row : rows)
                if (!p.all || std::find(p.order.begin(), p.order.begin() + p.mainCount, row->key) !=
                                  p.order.begin() + p.mainCount)
                    sum.Add(row->main);
            sum.Add(p.restRow->main);
        };
        if (p.page == PanelPage::Cpu) {
            addRows(cpu);
            cpu.Expect(data.cpu, 0, "the processor rows do not add up to the total");
            if (p.all) {
                PanelCheck(rows.size() == p.order.size() + 2, "the opened rest is not complete");
                for (auto* row : rows) cpu.Add(row->main);
                cpu.Expect(data.cpu, 0, "all processor rows do not add up to the total");
            }
            if (p.selected.empty())
                PanelCheck(Contains(fixture.Text(p, L"Summary"), FormatPercent(data.cpu)),
                           "the heading shows another total than the rows");
            double apart = std::abs(in.now.cpu - data.cpu);
            PanelCheck(apart < 2, "the widget and the rows show different processor totals");
            widgetApart = std::max(widgetApart, apart);
            widgetApartSum += apart;
        } else if (p.page == PanelPage::Memory) {
            addRows(memory);
            memory.Add(p.sharedRow->main);
            auto used = ParseShown(std::wstring(p.resources[1].side.Text()) + L" GB");
            memory.Expect(used.value, used.rounding, "the memory rows do not add up to the used memory");
        } else if (p.page == PanelPage::Gpu) {
            for (const auto& app : data.apps)
                PanelCheck(app.gpu <= data.gpu + 1e-6, "an app uses the graphics card more than all of them");
            gpuApart = std::max(gpuApart, std::abs(in.now.gpu - data.gpu));
            PanelCheck(gpuApart < 2, "two different totals of the graphics card");
        } else if (p.page == PanelPage::Disk) {
            for (size_t i = 0; i < p.shown.size(); ++i) {
                auto label = std::wstring(p.drives[i]->label.Text());
                for (const auto& disk : data.disks)
                    if (disk.system && label.starts_with(disk.volumes))
                        PanelCheck(p.drives[i]->main.Text() == p.resources[2].value.Text(),
                                   "the system drive has two activity numbers");
            }
        }
        const auto* app = p.selected.empty() ? nullptr : FindPanelApp(data, p.selected);
        if (app && app->programs > 1 && p.page != PanelPage::Gpu) {
            for (auto& part : p.parts) {
                if (part->root.Visibility() != Visibility::Visible) continue;
                partCpu.Add(part->main);
                partMemory.Add(part->second);
            }
            partCpu.Expect(app->cpu, 0, "the parts do not add up to the load of their app");
            partMemory.Expect(app->memoryMb, 0, "the parts do not add up to the memory of their app");
        }
        // The widget and the panel show one processor number.
        UpdateWidgetText(true);
        PanelCheck(newest() != sample || g_cpuUsageText.Text() == p.resources[0].value.Text(),
                   "the widget and the panel show different processor loads");
    };
    auto watch = [&](int seconds, PCWSTR picture) {
        auto end = Clock::now() + std::chrono::seconds(seconds);
        while (Clock::now() < end) {
            auto seen = p.renderedData;
            PanelCheck(fixture.Until([&] { return p.renderedData != seen; }), "the panel stopped updating");
            auto sample = newest();
            auto started = Clock::now();
            UpdatePanel(p);
            updates.push_back(milliseconds(started));
            started = Clock::now();
            p.content.UpdateLayout();
            layouts.push_back(milliseconds(started));
            check(sample);
        }
        fixture.Save(p, folder, picture);
    };
    watch(7, L"live-1-cpu.png");
    auto family = std::find_if(p.order.begin(), p.order.end(), [&](const auto& key) {
        const auto* app = FindPanelApp(*p.renderedData, key);
        return app && app->programs > 6;
    });
    PanelCheck(family != p.order.end(), "no app with several parts is running");
    if (family - p.order.begin() < static_cast<ptrdiff_t>(p.mainCount)) {
        ClickPanelRow(p, *family);
        watch(4, L"live-2-expanded.png");
        ClickPanelRow(p, p.selected);
    }
    ClickPanelRow(p, kPanelRestKey);
    watch(3, L"live-3-all.png");
    fixture.Page(p, PanelPage::Memory);
    watch(5, L"live-4-memory.png");
    fixture.Page(p, PanelPage::Disk);
    watch(5, L"live-5-disk.png");
    fixture.Page(p, PanelPage::Gpu);
    watch(5, L"live-6-gpu.png");
    // As on a computer where reading the apps takes long.
    int normal = cpu.checks;
    g_panelPeriod = 2;
    fixture.Page(p, PanelPage::Cpu);
    fixture.Wait(7000);  // Until all loads are means of six seconds.
    watch(6, L"live-7-slow.png");
    PanelCheck(cpu.checks > normal, "a slow reader was not checked");

    auto print = [](const char* what, std::vector<double>& times) {
        std::sort(times.begin(), times.end());
        std::printf("%s, %zu times: median %.1f ms, max %.1f ms\n", what, times.size(),
                    times[times.size() / 2], times.back());
    };
    print("updating the panel", updates);
    print("its layout", layouts);
    std::printf("processor rows add up in %d updates (furthest %.2f points), memory rows in %d "
                "(furthest %.0f MB), parts of an app in %d (%.2f points, %.0f MB)\n",
                cpu.checks, cpu.worst, memory.checks, memory.worst, partCpu.checks,
                partCpu.worst, partMemory.worst);
    int unknown[4]{};
    for (const auto& total : PanelTotalsHistory()) {
        unknown[0] += !total.cpu; unknown[1] += !total.ram;
        unknown[2] += !total.gpu; unknown[3] += !total.disk;
    }
    std::printf("gaps in the last minute: processor %d, memory %d, graphics card %d, disk %d\n",
                unknown[0], unknown[1], unknown[2], unknown[3]);
    std::printf("the total of the processor rows and the widget's number: %.2f points apart on "
                "average, %.2f at most; graphics card %.2f at most\n",
                widgetApartSum / std::max(1, cpu.checks), widgetApart, gpuApart);
    PanelCheck(cpu.checks > 5 && memory.checks > 2, "too few updates were checked");

    // Closing, and unloading in the order of the mod with the panel open.
    HidePanel(p);
    auto ended = [] {
        std::lock_guard lock(g_panelSamplerMutex);
        return g_panelSamplerDone;
    };
    PanelCheck(!LatestPanelData() && fixture.Until(ended), "closing left the app reader running");
    fixture.Wait(400);
    auto before = CountPanelResources();
    TogglePanel(p);
    fixture.Wait(1500);
    PanelCheck(p.open && LatestPanelData(), "the panel did not open again");
    begin = Clock::now();
    g_unloading = true;
    JoinPanelSampler();
    StopMetricsWorker();
    PanelCheck(RemoveWidget() && !g_widgetPanel && !g_panelSampler, "unloading left the panel");
    JoinPanelIcons();
    double unloading = milliseconds(begin);
    PanelCheck(fixture.Until([&] { return !fixture.Popups(); }), "unloading left the popup");
    fixture.Wait(300);
    auto after = CountPanelResources();
    std::printf("unloading with the panel open: %.0f ms, threads %d -> %d\n", unloading,
                before.threads, after.threads);
    PanelCheck(after.threads < before.threads, "unloading left a thread");
    g_unloading = false;
    island.Content(nullptr);
    UnhookWindowsHookEx(cloak);
    std::printf("PASS: details panel with real data\n");
}
