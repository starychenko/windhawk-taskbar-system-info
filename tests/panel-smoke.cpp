// Runs the data side of the details panel against this machine and prints only
// totals and times. --apps also prints the rows of the last refresh.
#include "../taskbar-system-info.wh.cpp"

#include <cstdio>
#include <cstdlib>

namespace {

using Clock = std::chrono::steady_clock;
int failures = 0;

double Milliseconds(Clock::duration duration) {
    return std::chrono::duration<double, std::milli>(duration).count();
}

double ThreadMilliseconds() {
    FILETIME created, exited, kernel, user;
    GetThreadTimes(GetCurrentThread(), &created, &exited, &kernel, &user);
    return static_cast<double>(FileTimeValue(kernel) + FileTimeValue(user)) / 1e4;
}

DWORD Handles() {
    DWORD count = 0;
    GetProcessHandleCount(GetCurrentProcess(), &count);
    return count;
}

void Expect(bool condition, const char* text) {
    std::printf("%s: %s\n", condition ? "PASS" : "FAIL", text);
    failures += !condition;
}

double AppsCpu(const PanelData& data) {
    double sum = 0;
    for (const PanelApp& app : data.apps) {
        sum += app.cpu;
    }
    return sum;
}

bool SumsMatch(const PanelData& data) {
    bool match = std::abs(data.cpu - AppsCpu(data) - data.finishedCpu -
                          data.interruptsCpu) < 1e-6;
    for (const PanelApp& app : data.apps) {
        double cpu = 0, memory = 0;
        uint32_t processes = 0, programs = 0;
        for (const PanelAppPart& part : app.parts) {
            cpu += part.cpu;
            memory += part.memoryMb;
            processes += part.processes;
            programs += part.processes > 0;
        }
        match &= std::abs(app.cpu - cpu) < 1e-6 &&
                 std::abs(app.memoryMb - memory) < 1e-3 &&
                 app.processes == processes && app.programs == programs;
    }
    return match;
}

void Measure(int refreshes, bool printApps) {
    double before = ThreadMilliseconds();
    auto started = Clock::now();
    PanelSampler sampler;
    auto data = sampler.Refresh(started);
    double first = Milliseconds(Clock::now() - started);
    Expect(data && !data->appsReady, "the first refresh has no loads yet");
    std::printf("first refresh: %.1f ms (%.1f ms of processor time)\n", first,
                ThreadMilliseconds() - before);

    std::vector<double> times;
    bool ready = true, match = true;
    double difference = 0;
    before = ThreadMilliseconds();
    for (int i = 0; i < refreshes; i++) {
        std::this_thread::sleep_until(NextPanelRefresh(
            started, Clock::now(), std::chrono::seconds(1)));
        started = Clock::now();
        data = sampler.Refresh(started);
        times.push_back(Milliseconds(Clock::now() - started));
        if (!data) {
            ready = false;
            break;
        }
        ready &= data->appsReady;
        match &= SumsMatch(*data);
        auto history = PanelTotalsHistory();
        double totals = 0;
        if (history.size() >= kPanelMeanTicks) {
            for (size_t j = 0; j < kPanelMeanTicks; j++) {
                totals += history[history.size() - 1 - j].cpu.value_or(0) /
                          kPanelMeanTicks;
            }
            if (i >= static_cast<int>(kPanelMeanTicks)) {
                difference = std::max(difference, std::abs(totals - data->cpu));
            }
        }
    }
    double processor = (ThreadMilliseconds() - before) / refreshes;
    Expect(ready, "every later refresh has loads");
    Expect(match, "apps, finished programs and interrupts add up to the total; "
                  "parts add up to their app");
    if (!data) {
        return;
    }
    std::sort(times.begin(), times.end());
    uint32_t processes = 0, unnamed = 0;
    double vram = 0, gpu = 0;
    for (const PanelApp& app : data->apps) {
        processes += app.processes;
        unnamed += app.name.empty();
        vram += app.vramMb.value_or(0);
        gpu += app.gpu;
    }
    std::printf("refresh, %zu times: median %.1f ms, max %.1f ms, processor time "
                "%.1f ms on average\n",
                times.size(), times[times.size() / 2], times.back(), processor);
    std::printf("%u processes in %zu apps; cpu %.1f%% (apps %.1f, finished %.1f, "
                "interrupts %.1f); furthest from the widget's number: %.2f\n",
                processes, data->apps.size(), data->cpu, AppsCpu(*data),
                data->finishedCpu, data->interruptsCpu, difference);
    std::printf("gpu %.1f%%, vram of apps %.0f MB, other used memory %.0f MB, "
                "%.2f GHz, fan %.0f, disk leader %s\n",
                gpu, vram, data->systemMemoryMb, data->cpuGhz,
                data->gpuFanRpm.value_or(0),
                data->diskLeader.empty() ? "unknown" : "known");
    for (const PanelDisk& disk : data->disks) {
        std::printf("disk: ssd %d, system %d, %.0f of %.0f GB free, active %.1f%%, "
                    "read %.1f, write %.1f MB/s, %.0f C\n",
                    disk.ssd ? *disk.ssd : -1, disk.system, disk.freeGb, disk.totalGb,
                    disk.active.value_or(-1),
                    disk.readMb, disk.writeMb, disk.temp.value_or(-1));
    }
    Expect(!unnamed, "every app has a name");
    Expect(!data->cpuName.empty() && data->cpuGhz > 0, "the processor is described");
    Expect(!data->disks.empty(), "the drives are described");
    if (printApps) {
        SetConsoleOutputCP(CP_UTF8);
        auto utf8 = [](const std::wstring& text) {
            return winrt::to_string(text);
        };
        std::printf("cpu: %s, gpu: %s, disk leader: %s\n",
                    utf8(data->cpuName).c_str(), utf8(data->gpuName).c_str(),
                    utf8(data->diskLeader).c_str());
        for (const PanelDisk& disk : data->disks) {
            std::printf("%s %s\n", utf8(disk.volumes).c_str(),
                        utf8(disk.model).c_str());
        }
        for (const PanelApp& app : data->apps) {
            std::printf("%5.1f%% %7.0f MB gpu %4.1f vram %6.0f  %3u/%2u  %s  [%s]\n",
                        app.cpu, app.memoryMb, app.gpu, app.vramMb.value_or(-1),
                        app.processes, app.programs, utf8(app.name).c_str(),
                        utf8(app.key).c_str());
            for (size_t i = 0; i < app.parts.size() && i < 6; i++) {
                std::printf("            %5.1f%% %7.0f MB %3u  %s\n",
                            app.parts[i].cpu, app.parts[i].memoryMb,
                            app.parts[i].processes, utf8(app.parts[i].name).c_str());
            }
        }
    }
}

void Lifecycle() {
    double slowestStart = 0, slowestStop = 0;
    DWORD before = 0, after = 0;
    // Windows loads some parts late on a busy PC. A leak grows in every round.
    int rounds = 0;
    while (rounds < 2 || (rounds < 5 && after >= before + 20)) {
        before = after;
        // Closed right away, during the first refresh and after it.
        for (int delay : {0, 5, 30, 120, 300, 1500, 0, 0}) {
            auto started = Clock::now();
            if (!StartPanelSampler()) {
                failures++;
            }
            slowestStart =
                std::max(slowestStart, Milliseconds(Clock::now() - started));
            Sleep(delay);
            started = Clock::now();
            StopPanelSampler();
            slowestStop =
                std::max(slowestStop, Milliseconds(Clock::now() - started));
            if (LatestPanelData()) {
                failures++;
            }
        }
        after = Handles();
        rounds++;
    }
    std::printf("opened and closed %d times: start up to %.1f ms, stop up to %.1f "
                "ms, handles %lu -> %lu\n",
                rounds * 8, slowestStart, slowestStop, before, after);
    Expect(slowestStop < 50, "closing waits for nothing");
    Expect(after < before + 20, "no handles are left behind");

    StartPanelSampler();
    auto opened = Clock::now();
    while (!LatestPanelData() && Clock::now() - opened < std::chrono::seconds(3)) {
        Sleep(1);
    }
    double shown = Milliseconds(Clock::now() - opened);
    std::shared_ptr<const PanelData> data;
    while ((!(data = LatestPanelData()) || !data->appsReady) &&
           Clock::now() - opened < std::chrono::seconds(10)) {
        Sleep(1);
    }
    std::printf("after opening: first data in %.0f ms, loads of apps in %.0f ms\n",
                shown, Milliseconds(Clock::now() - opened));
    Expect(data && data->appsReady && SumsMatch(*data),
           "a reopened panel gets its data");
    JoinPanelSampler();
    Expect(!g_panelSampler && !LatestPanelData(), "an unload leaves nothing");
}

double ProcessMilliseconds() {
    FILETIME created, exited, kernel, user;
    GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user);
    return static_cast<double>(FileTimeValue(kernel) + FileTimeValue(user)) / 1e4;
}

// What it costs to read the apps while no panel is open.
void Background(ModSettings settings) {
    settings.updateInterval = 1;
    double cost[2]{};
    for (bool keep : {false, true}) {
        settings.panelBackground = keep;
        g_settings = std::make_shared<const ModSettings>(settings);
        WakeMetricsWorker();
        Sleep(3500);
        double before = ProcessMilliseconds();
        Sleep(10000);
        cost[keep] = (ProcessMilliseconds() - before) / 10;
    }
    std::printf("closed panel, processor time per second: %.1f ms without the apps, %.1f ms with them\n",
                cost[0], cost[1]);
    auto data = LatestPanelData();
    Expect(data && data->appsReady && !g_panelOpen, "the apps are read while no panel is open");
    size_t longest = 0;
    for (const PanelApp& app : data->apps) longest = std::max(longest, app.cpuHistory.size());
    Expect(longest >= 10, "their graphs are there before the panel opens");
    StartPanelSampler();
    data = LatestPanelData();
    Expect(data && data->appsReady && SumsMatch(*data), "a panel that opens has its list at once");
    StopPanelSampler();
    JoinPanelSampler();
    Expect(!g_panelSampler && !LatestPanelData(), "an unload leaves nothing of it");
}

}  // namespace

int main(int argc, char** argv) {
    HMODULE gdi32 = LoadLibraryW(L"gdi32.dll");
    g_d3dkmtOpenAdapterFromLuid = reinterpret_cast<D3DKMTOpenAdapterFromLuid_t>(
        GetProcAddress(gdi32, "D3DKMTOpenAdapterFromLuid"));
    g_d3dkmtQueryAdapterInfo = reinterpret_cast<D3DKMTQueryAdapterInfo_t>(
        GetProcAddress(gdi32, "D3DKMTQueryAdapterInfo"));
    g_d3dkmtCloseAdapter = reinterpret_cast<D3DKMTCloseAdapter_t>(
        GetProcAddress(gdi32, "D3DKMTCloseAdapter"));
    g_d3dkmtEnumAdapters2 = reinterpret_cast<D3DKMTEnumAdapters2_t>(
        GetProcAddress(gdi32, "D3DKMTEnumAdapters2"));
    winrt::init_apartment();

    ModSettings settings;
    settings.detailsPanel = true;
    settings.panelBackground = false;
    settings.updateInterval = 2;
    g_settings = std::make_shared<const ModSettings>(settings);
    Expect(StartMetricsWorker(), "the metrics worker starts");
    Sleep(2500);
    size_t closed = PanelTotalsHistory().size();
    Expect(closed >= 1 && LatestPanelData() == nullptr,
           "totals are kept while no panel is open");

    // As if a panel were open, but with the refreshes on this thread.
    g_panelOpen = true;
    WakeMetricsWorker();
    Sleep(2200);
    Measure(20, argc > 1 && std::string_view(argv[1]) == "--apps");
    g_panelOpen = false;
    Lifecycle();
    Background(settings);
    g_unloading = true;  // As in the mod: from here on nothing starts again.

    auto history = PanelTotalsHistory();
    int known[6]{};
    for (const PanelTotals& item : history) {
        known[0] += item.cpu.has_value();
        known[1] += item.ram.has_value();
        known[2] += item.gpu.has_value();
        known[3] += item.disk.has_value();
        known[4] += item.gpuTemp.has_value();
        known[5] += item.diskTemp.has_value();
    }
    std::printf("totals: %zu samples; cpu %d, ram %d, gpu %d, disk %d, gpu "
                "temperature %d, disk temperature %d\n",
                history.size(), known[0], known[1], known[2], known[3], known[4],
                known[5]);
    auto started = Clock::now();
    StopMetricsWorker();
    CloseMetricSources();
    std::printf("metrics worker stopped in %.0f ms\n",
                Milliseconds(Clock::now() - started));
    Expect(PanelTotalsHistory().empty(), "nothing is kept after a stop");
    return failures ? 1 : 0;
}
