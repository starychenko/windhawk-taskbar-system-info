// A process table made by hand. Only names that the rules mention are real.
struct PanelFixture {
    enum Traits { Console = 1, Window = 2, Hidden = 4, Headless = 8 };
    PanelTable table;
    PanelFolders folders{L"c:\\windows\\",
                         {L"c:\\users\\u\\appdata\\local\\programs\\",
                          L"c:\\users\\u\\appdata\\roaming\\",
                          L"c:\\program files\\windowsapps\\",
                          L"c:\\users\\u\\appdata\\local\\",
                          L"c:\\program files (x86)\\", L"c:\\program files\\",
                          L"c:\\programdata\\", L"c:\\users\\u\\"}};

    PanelProcess& Add(uint32_t pid, uint32_t starter, int64_t created,
                      const wchar_t* path, const wchar_t* name,
                      const wchar_t* company, int traits = 0,
                      const wchar_t* package = L"", uint32_t consoleHost = 0) {
        auto process = std::make_shared<PanelProcess>();
        PanelProcess& result = *process;
        result.pid = pid;
        result.created = created;
        result.path = path;
        result.name = result.path.substr(result.path.rfind(L'\\') + 1);
        result.file = ToLower(result.name);
        if (result.file.ends_with(L".exe")) result.name.resize(result.name.size() - 4);
        result.description = result.product = name;
        result.company = company;
        result.package = package;
        result.console = traits & Console;
        result.showedWindow = traits & Window;
        result.hadHiddenWindow = traits & Hidden;
        result.headless = traits & Headless;
        ClassifyPanelProcess(result, folders);
        AddPanelProcess(table, std::move(process), starter, [=] { return consoleHost; });
        return result;
    }
    const PanelGroup Group(uint32_t pid) {
        for (auto& group : GroupPanelProcesses(table)) {
            for (auto* member : group.members) {
                if (member->pid == pid && !member->finished) return group;
            }
        }
        return {};
    }
    void Want(uint32_t pid, const wchar_t* name, const char* what) {
        auto group = Group(pid);
        if (group.name != name) {
            std::wcout << L"got \"" << group.name << L"\" [" << group.key << L"]\n";
        }
        Check(group.name == name, what);
    }
    void Finish(uint32_t pid) {
        table.byPid.at(pid)->finished = true;
        GroupPanelProcesses(table);
        DropFinishedPanelProcesses(table);
    }
};
constexpr const wchar_t* kMicrosoft = L"Microsoft Corporation";

void AddPanelWindows(PanelFixture& pc) {
    pc.Add(4, 0, 0, L"System", L"", L"");
    pc.Add(10, 9, 1, L"C:\\Windows\\explorer.exe", L"Windows Explorer", kMicrosoft, PanelFixture::Hidden);
    pc.Add(11, 9, 1, L"C:\\Windows\\System32\\services.exe", L"Services and Controller app", kMicrosoft);
    pc.Add(12, 11, 1, L"C:\\Windows\\System32\\svchost.exe", L"Host Process for Windows Services", kMicrosoft);
}

void PanelGrouping() {
    using enum PanelFixture::Traits;
    PanelFixture pc;
    AddPanelWindows(pc);
    const wchar_t* browser = L"C:\\Program Files\\Orbit\\Browser\\Application\\browser.exe";
    const wchar_t* node = L"C:\\Program Files\\Runner\\runner.exe";
    const wchar_t* agent = L"Vendor.Helper_abc";
    pc.Add(20, 10, 2, L"C:\\Users\\u\\AppData\\Roaming\\Chatter\\Chatter.exe", L"Chatter", L"Chatter LLC", Window | Hidden);
    pc.Add(21, 20, 3, browser, L"Orbit Browser", L"Orbit Inc.", Window | Hidden);
    pc.Add(22, 21, 4, browser, L"Orbit Browser", L"Orbit Inc.");
    pc.Add(30, 10, 2, L"C:\\Program Files (x86)\\Launcher\\launcher.exe", L"Launcher", L"Pipe Corporation", Window | Hidden);
    pc.Add(31, 30, 3, L"D:\\Games\\Night Town\\bin\\x64\\NightTown.exe", L"Night Town", L"Night Studio", Window);
    pc.Add(32, 30, 3, L"C:\\Program Files (x86)\\Launcher\\bin\\webhelper.exe", L"Launcher Web Helper", L"Pipe Corporation", Hidden);
    pc.Add(33, 30, 3, L"C:\\Program Files (x86)\\Launcher\\steamapps\\common\\Space Race\\bin\\race.exe", L"Space Race", L"Pipe Corporation", Window);
    pc.Add(40, 12, 2, L"C:\\Program Files\\WindowsApps\\Vendor.Helper_1_x64__abc\\app\\helper.exe", L"Helper", L"Vendor", Window | Hidden, agent).appName = L"Helper";
    pc.Add(41, 40, 3, L"C:\\Users\\u\\AppData\\Roaming\\Helper\\agent.exe", L"Helper Agent", L"Vendor PBC", Console);
    pc.Add(42, 41, 4, L"C:\\Program Files\\Git\\bin\\bash.exe", L"Git", L"Git Community", Console);
    pc.Add(43, 42, 5, L"C:\\Program Files\\Boxes\\Boxes\\Boxes.exe", L"Boxes", L"Boxes Inc.", Hidden);
    pc.Add(44, 42, 5, node, L"Runner", L"Runner", Console);
    pc.Add(45, 44, 6, browser, L"Orbit Browser", L"Orbit Inc.", Hidden | Headless);
    pc.Add(46, 45, 7, browser, L"Orbit Browser", L"Orbit Inc.");
    pc.Add(47, 44, 6, browser, L"Orbit Browser", L"Orbit Inc.", Window | Hidden);
    pc.Add(48, 42, 5, L"C:\\Program Files\\Editor\\Editor.exe", L"Editor", kMicrosoft, Window | Hidden);
    pc.Add(49, 12, 3, L"C:\\Windows\\System32\\RuntimeBroker.exe", L"Runtime Broker", kMicrosoft, 0, agent);
    pc.Add(50, 20, 90, L"C:\\Program Files\\Finder\\Finder.exe", L"Finder", L"Finder Tools", Hidden);
    pc.Add(51, 50, 80, node, L"Runner", L"Runner", Console);
    pc.Add(60, 10, 2, L"C:\\Windows\\System32\\cmd.exe", L"Windows Command Processor", kMicrosoft, Console | Window);
    pc.Add(61, 60, 3, node, L"Runner", L"Runner", Console);
    pc.Add(70, 10, 2, L"C:\\Program Files\\Suite\\root\\MAIL.EXE", L"Suite Mail", kMicrosoft, Window | Hidden);
    pc.Add(71, 70, 3, L"C:\\Program Files\\Suite\\root\\TEXT.EXE", L"Suite Text", kMicrosoft, Window | Hidden);
    pc.Add(73, 70, 3, L"C:\\Program Files (x86)\\Microsoft\\EdgeWebView\\Application\\1\\msedgewebview2.exe", L"Microsoft Edge WebView2", kMicrosoft, Hidden);
    pc.Want(20, L"Chatter", "an app opened from the desktop");
    pc.Want(21, L"Orbit Browser", "a browser opened from a link in a messenger is not the messenger");
    pc.Want(22, L"Orbit Browser", "a tab belongs to its browser");
    pc.Want(31, L"Night Town", "a game installed elsewhere is not its launcher");
    pc.Want(32, L"Launcher", "the launcher keeps its own web helper");
    pc.Want(33, L"Space Race", "a game inside the launcher's folder is not the launcher");
    pc.Want(41, L"Helper", "a console agent belongs to the app that runs it");
    pc.Want(43, L"Boxes", "a tray app started from a shell is its own row");
    pc.Want(45, L"Helper", "a browser without windows belongs to the script behind it");
    pc.Want(46, L"Helper", "so does its tab");
    pc.Want(47, L"Orbit Browser", "a browser with a window is the browser, whoever started it");
    pc.Want(48, L"Editor", "an editor opened by an agent");
    pc.Want(49, L"Helper", "the broker of a packaged app belongs to that app");
    pc.Want(51, L"Runner", "an id that a younger process has now is not a starter");
    pc.Want(60, L"Windows Command Processor", "a console that the user opened");
    pc.Want(61, L"Windows Command Processor", "what runs in the user's console");
    pc.Want(71, L"Suite Text", "a document opened from the mail");
    pc.Want(73, L"Suite Mail", "a web view belongs to the app that shows it");
    Check(pc.Group(43).key != pc.Group(41).key && pc.Group(40).key == L"pkg:Vendor.Helper_abc" &&
              pc.Group(40).icon.ends_with(L"helper.exe"), "a packaged app has a key and an icon of its own");

    // The starter goes away. Rows must not fall apart.
    pc.Finish(41);
    pc.Want(42, L"Helper", "what a finished agent left behind stays with the app");
    pc.Finish(42);
    pc.Finish(44);
    pc.Want(45, L"Helper", "even through several finished programs");
    pc.Want(43, L"Boxes", "and a tray app is still its own row");
    Check(!pc.table.byPid.contains(41) && !pc.table.Find(41, 100), "finished programs leave the table");
    pc.Add(41, 10, 200, node, L"Runner", L"Runner", Console);
    pc.Want(45, L"Helper", "an id taken by a new program changes nothing");

    // A row does not carry the name of a program that is long gone.
    PanelFixture old;
    AddPanelWindows(old);
    old.Add(20, 10, 2, L"C:\\Users\\u\\Downloads\\setup.exe", L"Agent Setup", L"Setup Tools", Window);
    old.Add(21, 20, 3, L"C:\\Program Files\\Agent\\agent.exe", L"Agent", L"Agent Works");
    old.Add(22, 21, 4, L"C:\\Program Files\\Agent\\worker.exe", L"Agent Worker", L"Agent Works", Console);
    old.Add(30, 10, 2, L"C:\\Program Files\\Term\\term.exe", L"Term", L"Term Makers", Window);
    old.Add(31, 30, 3, L"C:\\Windows\\System32\\cmd.exe", L"Windows Command Processor", kMicrosoft, Console);
    old.Add(32, 31, 4, node, L"Runner", L"Runner", Console);
    old.Add(23, 21, 4, node, L"Runner", L"Runner", Console);
    old.Add(24, 21, 4, L"C:\\Windows\\System32\\cmd.exe", L"Windows Command Processor", kMicrosoft, Console);
    old.Add(25, 24, 5, L"C:\\Windows\\System32\\cmd.exe", L"Windows Command Processor", kMicrosoft, Console);
    old.Add(26, 25, 6, L"D:\\Tools\\builder.exe", L"Builder", L"Builder Makers", Console);
    old.Add(27, 20, 3, L"D:\\Other\\updater.exe", L"Updater", L"Updater Makers");
    auto ended = SampleTime::clock::now();
    for (uint32_t pid : {25u, 24u, 20u, 31u}) {
        old.table.byPid.at(pid)->finishedAt = ended;
        old.Finish(pid);
    }
    ForgetOldPanelStarters(old.table, ended + std::chrono::seconds(60));
    old.Want(21, L"Agent Setup", "for a minute it stays with the program that started it");
    ForgetOldPanelStarters(old.table, ended + std::chrono::seconds(61));
    old.Want(21, L"Agent", "then it goes by its own name");
    old.Want(22, L"Agent", "together with what it started");
    old.Want(23, L"Agent", "also from another folder");
    old.Want(26, L"Agent", "and through programs that ended");
    old.Want(27, L"Updater", "but not with the rest of what the first one started");
    auto agentRow = old.Group(26).key;
    old.Finish(21);
    Check(old.Group(26).key == agentRow && old.Group(22).key == agentRow && old.Group(23).key == agentRow,
          "they stay one row when it ends");
    old.Want(32, L"Term", "a program between them that ended does not matter while the app runs");

    // Windows, services and Linux.
    pc.Add(80, 11, 2, L"C:\\ProgramData\\Microsoft\\Windows Defender\\Platform\\1\\MsMpEng.exe", L"Antimalware Service", kMicrosoft);
    pc.Add(81, 9, 2, L"C:\\Windows\\System32\\dwm.exe", L"Desktop Window Manager", kMicrosoft);
    pc.Add(82, 11, 2, L"C:\\Windows\\System32\\SearchIndexer.exe", L"Search Indexer", kMicrosoft);
    pc.Add(83, 11, 2, L"C:\\Windows\\System32\\svchost.exe", L"Host Process", kMicrosoft).updatesWindows = true;
    pc.Add(84, 12, 2, L"C:\\Windows\\SystemApps\\Shell_cw5n1h2txyewy\\ShellHost.exe", L"", L"", Hidden, L"Shell_cw5n1h2txyewy");
    pc.Add(85, 11, 2, L"vmmemWSL", L"", L"");
    pc.Add(86, 40, 3, L"C:\\Program Files\\WSL\\wslhost.exe", L"Windows Subsystem for Linux", kMicrosoft);
    pc.Add(87, 11, 2, L"C:\\Program Files\\Boxes\\Boxes\\service.exe", L"Boxes Service", L"Boxes Inc.");
    pc.Add(88, 11, 2, L"C:\\Windows\\System32\\DriverStore\\sound.exe", L"Sound Driver", L"Sound Vendor");
    pc.Add(89, 777, 2, L"C:\\Windows\\System32\\cmd.exe", L"Windows Command Processor", kMicrosoft, Console);
    pc.Add(90, 89, 3, L"C:\\Windows\\System32\\ping.exe", L"Ping", kMicrosoft, Console);
    pc.Add(91, 89, 3, L"C:\\db\\server\\bin\\database.exe", L"Database Server", L"Database", Console);
    pc.Add(92, 12, 3, browser, L"Orbit Browser", L"Orbit Inc.", Headless);
    for (auto [pid, key] : {std::pair{4u, L"win:system"}, {10u, L"win:explorer"}, {12u, L"win:system"},
                            {80u, L"win:defender"}, {81u, L"win:dwm"}, {82u, L"win:search"}, {83u, L"win:update"},
                            {84u, L"win:system"}, {85u, L"wsl"}, {86u, L"wsl"}, {89u, L"tools"}, {90u, L"tools"}, {92u, L"tools"}}) {
        Check(pc.Group(pid).key == key, "Windows, Linux and leftover tools have fixed keys");
    }
    pc.Want(87, L"Boxes", "a service joins the running app from the same folder");
    pc.Want(88, L"Sound Driver", "a driver's program is not Windows");
    pc.Want(91, L"Database Server", "a server behind a shell without an owner has its own name");

    // The starter was gone from the beginning; the console still knows.
    pc.Add(100, 40, 5, L"C:\\Windows\\System32\\conhost.exe", L"Console Window Host", kMicrosoft);
    pc.Add(101, 778, 6, node, L"Runner", L"Runner", Console, L"", 100);
    pc.Want(101, L"Helper", "a live console names the owner of a program with a dead starter");
    pc.Add(102, 778, 4, node, L"Runner", L"Runner", Console, L"", 100);
    pc.Want(102, L"Runner", "a console younger than the program proves nothing");

    // Same exe twice, once from the desktop and once from a link.
    pc.Add(110, 10, 9, browser, L"Orbit Browser", L"Orbit Inc.", Window);
    Check(pc.Group(110).key == pc.Group(21).key && pc.Group(21).members.size() == 4,
          "copies of one program are one row");
    // A program on a network has no folder of its own to share.
    pc.Add(120, 10, 9, L"\\Device\\Mup\\server\\tools\\one.exe", L"One", L"A", Window);
    pc.Add(121, 10, 9, L"\\Device\\Mup\\server\\other\\two.exe", L"Two", L"B");
    pc.Want(121, L"Two", "programs on a network share are not one app");
}

// A folder that many programs share is not a sign of one app.
void PanelFolderRules() {
    using enum PanelFixture::Traits;
    PanelFixture pc;
    auto folder = [&](const wchar_t* path, const wchar_t* company, const wchar_t* vendor) {
        return PanelInstallFolder(path, company, vendor, pc.folders.roots);
    };
    for (auto [path, wanted] : {
             std::pair{L"c:\\program files\\mouse\\bin\\agent.exe", L"c:\\program files\\mouse"},
             {L"c:\\program files\\orbit\\browser\\app\\browser.exe", L"c:\\program files\\orbit\\browser"},
             {L"c:\\program files\\orbit software\\mail\\mail.exe", L"c:\\program files\\orbit software\\mail"},
             {L"c:\\program files\\orbit\\one.exe", L"c:\\program files\\orbit"},
             {L"c:\\program files\\orbital\\bin\\one.exe", L"c:\\program files\\orbital"},
             {L"c:\\users\\u\\scoop\\apps\\one\\1.0\\one.exe", L"c:\\users\\u\\scoop\\apps\\one"},
             {L"c:\\users\\u\\appdata\\local\\temp\\setup\\one.exe", L"c:\\users\\u\\appdata\\local\\temp\\setup"},
             {L"c:\\users\\u\\appdata\\local\\temp\\one.exe", L""},
             {L"c:\\tools\\one.exe", L""},
             {L"d:\\soft\\one\\bin\\one.exe", L"d:\\soft\\one"},
             {L"c:\\orbit games\\race\\race.exe", L"c:\\orbit games\\race"},
             {L"d:\\library\\steamapps\\common\\race\\bin\\race.exe", L"d:\\library\\steamapps\\common\\race"},
             {L"d:\\one.exe", L""}}) {
        auto result = folder(path, L"orbit software inc.", L"orbit");
        if (result != wanted) std::wcout << path << L" -> " << result << L"\n";
        Check(result == wanted, "the folder of one program");
    }

    AddPanelWindows(pc);
    pc.Add(20, 10, 2, L"C:\\tools\\viewer.exe", L"Viewer", L"One Company", Window);
    pc.Add(21, 11, 2, L"C:\\tools\\monitor.exe", L"Monitor", L"Two Company");
    pc.Want(21, L"Monitor", "programs side by side in one folder are not one app");
    pc.Add(22, 10, 2, L"C:\\Program Files\\Bundle\\editor.exe", L"Editor", L"One Company", Window);
    pc.Add(23, 11, 2, L"C:\\Program Files\\Bundle\\driver\\agent.exe", L"Driver Agent", L"Two Company");
    pc.Add(24, 11, 2, L"C:\\Program Files\\Bundle\\unsigned.exe", L"Unsigned", L"");
    pc.Want(23, L"Driver Agent", "a program of another company is not a part of the app");
    pc.Want(24, L"Unsigned", "nor is one of an unknown company");
    pc.Add(25, 11, 2, L"C:\\Program Files\\Bundle\\update.exe", L"Update", L"One Company");
    pc.Want(25, L"Editor", "one of the same company is");
    pc.Add(26, 10, 2, L"C:\\Orbit Games\\Launcher\\launcher.exe", L"Launcher", L"Orbit Games", Window);
    pc.Add(27, 11, 2, L"C:\\Orbit Games\\Night Town\\service.exe", L"Night Town", L"Orbit Games");
    pc.Want(27, L"Night Town", "a game in the company's folder is not its launcher");

    // The parts of a browser that a finished script left behind.
    const wchar_t* browser = L"C:\\Program Files\\Orbit\\Browser\\browser.exe";
    pc.Add(30, 779, 3, L"C:\\Windows\\System32\\cmd.exe", L"Windows Command Processor", kMicrosoft, Console);
    pc.Add(31, 30, 4, browser, L"Orbit Browser", L"Orbit Inc.", Headless);
    pc.Add(32, 31, 5, browser, L"Orbit Browser", L"Orbit Inc.");
    Check(pc.Group(31).key == L"tools" && pc.Group(32).key == L"tools", "a browser without windows stays in one row");

    for (auto [command, headless] : {
             std::pair{L"browser.exe --headless", true}, {L"\"C:\\a b\\browser.exe\" --x=1 --headless=new --y", true},
             {L"browser.exe -headless", true}, {L"browser.exe https://a.test/?q=x--headless", false},
             {L"browser.exe \"https://a.test/a --headless b\"", false}, {L"browser.exe -- --headless", false},
             {L"browser.exe --single-argument https://a.test/ --headless", false},
             {L"browser.exe --headless-mode", false}, {L"", false}, {L"\"browser.exe", false}})
        Check(PanelSwitchIsHeadless(command) == headless, "only a switch makes a browser headless");
}

void PanelNames() {
    Check(CleanPanelName(L" Core(TM) Tool\u00AE (x64) ") == L"Core Tool", "marks are not part of a name");
    Check(CleanPanelName(L"Racer 64") == L"Racer 64" && CleanPanelName(L"  ").empty(), "a number can be part of a name");
    Check(PanelProcessorName(L"AMD Ryzen 5 3600 6-Core Processor             ") == L"AMD Ryzen 5 3600" &&
              PanelProcessorName(L"Intel(R) Core(TM) i7-9700K CPU @ 3.60GHz") == L"Intel Core i7-9700K" &&
              PanelProcessorName(L"13th Gen Intel(R) Core(TM) i5-13600K") == L"13th Gen Intel Core i5-13600K",
          "short processor names");
    Check(PanelProcessorName(L"Intel(R) Xeon(R) CPU E5-2670 v3 @ 2.30GHz") == L"Intel Xeon E5-2670 v3" &&
              PanelProcessorName(L"Intel(R) Core(TM) i7 CPU         920  @ 2.67GHz") == L"Intel Core i7 920" &&
              PanelProcessorName(L"AMD Ryzen 7 5800H with Radeon Graphics         ") == L"AMD Ryzen 7 5800H" &&
              PanelProcessorName(L"AMD Ryzen AI 9 HX 370 w/ Radeon 890M") == L"AMD Ryzen AI 9 HX 370",
          "the model stays wherever it stands");

    auto named = [](const wchar_t* description, const wchar_t* product) {
        PanelProcess process;
        process.path = L"C:\\Program Files\\Tool\\tool.exe";
        process.file = L"tool.exe";
        process.name = L"tool";
        process.description = description;
        process.product = product;
        ClassifyPanelProcess(process, {L"c:\\windows\\", {L"c:\\program files\\"}});
        return process.name;
    };
    Check(named(L"Tool Main Window", L"Tool Pro") == L"Tool Pro" && named(L"Tool", L"Tool for everybody") == L"Tool",
          "the shorter of the two names");
    Check(named(L"tool.exe", L"") == L"tool" && named(L"", L"") == L"tool" && named(L"UI", L"Tool Pro") == L"Tool Pro" &&
              named(L"SHA1:0x1", L"") == L"tool" && named(L"Tool", L"Microsoft Office") == L"Tool",
          "a name that says nothing is not used");

    PanelFixture pc;
    AddPanelWindows(pc);
    auto add = [&](uint32_t pid, const wchar_t* file, const wchar_t* name, int traits = 0) {
        pc.Add(pid, 11, pid, (std::wstring(L"C:\\Program Files\\Mouse\\") + file).c_str(), name, L"Mouse Co", traits);
    };
    add(200, L"agent.exe", L"Mouse Options Agent");
    add(201, L"updater.exe", L"Mouse Options Updater");
    pc.Want(200, L"Mouse Options", "the words that all background parts share");
    Check(pc.Group(200).members.size() == 2, "background parts of one company and folder are one row");
    add(202, L"options.exe", L"Settings", PanelFixture::Window);
    pc.Want(201, L"Settings", "the program with a window names the row");
    const wchar_t* package = L"Vendor.Notes_abc";
    pc.Add(210, 12, 5, L"C:\\Program Files\\WindowsApps\\Vendor.Notes_1\\sync.exe", L"Sync", L"Vendor", 0, package).appName = L"Notes Sync";
    pc.Add(211, 12, 6, L"C:\\Program Files\\WindowsApps\\Vendor.Notes_1\\notes.exe", L"Notes", L"Vendor", PanelFixture::Window, package).appName = L"Notes";
    pc.Want(210, L"Notes", "a package goes by its app with a window, not by a helper");
}

void PanelHistoryGaps() {
    PanelHistories histories;
    PanelApp app;
    app.key = L"One";
    PanelTick tick;
    tick.apps[L"One"].cpu = 7;
    auto start = SampleTime::clock::now();
    auto refresh = [&](int second, bool running) {
        ExtendPanelHistories(histories, running ? std::vector{app} : std::vector<PanelApp>{}, tick,
                             start + std::chrono::seconds(second));
    };
    for (int second : {0, 1}) refresh(second, true);
    for (int second : {2, 3, 4}) refresh(second, false);
    refresh(5, true);
    auto& samples = histories.at(L"One");
    Check(samples.size() == 4 && samples[1].second == 7 && std::isnan(samples[2].second) && samples[3].second == 7,
          "the time without the app is one gap in its graph");
    refresh(200, false);
    Check(histories.at(L"One").size() == 1, "old samples leave");
    refresh(300, false);
    Check(histories.empty(), "and an app that is gone is forgotten");
}

void PanelLoads() {
    PanelFixture pc;
    AddPanelWindows(pc);
    pc.Add(20, 10, 2, L"C:\\Program Files\\Studio\\studio.exe", L"Studio", L"Studio", PanelFixture::Window).cpu = 10;
    pc.Add(21, 20, 3, L"C:\\Program Files\\Runner\\runner.exe", L"Runner", L"Runner", PanelFixture::Console).cpu = 3;
    pc.Add(22, 20, 3, L"C:\\Program Files\\Runner\\runner.exe", L"Runner", L"Runner", PanelFixture::Console).cpu = 1;
    pc.Add(23, 11, 3, L"C:\\Windows\\System32\\svchost.exe", L"Host", kMicrosoft).service = L"Print Spooler";
    pc.Add(24, 9, 3, L"C:\\Windows\\System32\\dwm.exe", L"Desktop Window Manager", kMicrosoft).cpu = 2;
    for (auto& process : pc.table.processes) process->memoryMb = 100;

    PanelGpuSample gpu;
    gpu.engines = {{20, 0, 30}, {21, 0, 25}, {21, 1, 40}, {24, 0, 5}, {999, 0, 50}};
    gpu.memoryMb = {{20, 500}, {22, 50}, {24, 4000}};
    std::deque<PanelTick> ticks;
    auto refresh = [&] {
        PanelTick tick;
        tick.cpu = 25;
        tick.gpu = ticks.empty() ? 60 : 90;
        tick.interrupts = 1;
        PanelData data;
        data.apps = BuildPanelApps(pc.table, gpu, tick);
        ticks.push_back(std::move(tick));
        if (ticks.size() > kPanelMeanTicks) ticks.pop_front();
        AveragePanelLoads(data, ticks);
        double cpu = data.finishedCpu + data.interruptsCpu;
        for (auto& app : data.apps) {
            double parts = 0, memory = 0;
            uint32_t processes = 0, programs = 0;
            for (auto& part : app.parts) {
                parts += part.cpu; memory += part.memoryMb;
                processes += part.processes; programs += part.processes > 0;
            }
            Check(Near(parts, app.cpu) && Near(memory, app.memoryMb), "the parts add up to their app");
            Check(processes == app.processes && programs == app.programs, "the counts match the parts");
            cpu += app.cpu;
        }
        Check(Near(cpu, data.cpu), "apps, finished programs and interrupts add up to the total");
        Check(std::all_of(data.apps.begin(), data.apps.end(), [&](auto& app) { return app.gpu <= data.gpu; }),
              "no app uses the graphics card more than all of them");
        return data;
    };
    auto find = [](const PanelData& data, const wchar_t* key) -> const PanelApp& {
        for (auto& app : data.apps) if (app.key == key) return app;
        throw std::runtime_error("the row is missing");
    };
    constexpr auto studioKey = L"app:c:\\program files\\studio\\studio.exe";
    auto data = refresh();
    const PanelApp& studio = find(data, studioKey);
    Check(data.apps[0].key == studioKey && Near(studio.cpu, 14) && Near(studio.memoryMb, 300) &&
              studio.processes == 3 && studio.programs == 2 && !studio.isWindows, "an app with everything it runs");
    Check(studio.parts.size() == 2 && studio.parts[0].name == L"Studio" && studio.parts[1].name == L"Runner" &&
              studio.parts[1].processes == 2 && Near(studio.parts[1].cpu, 4), "parts by load, several copies are one part");
    Check(Near(studio.gpu, 55) && Near(*studio.vramMb, 550), "the busiest engine, not the sum of all");
    Check(!find(data, L"win:dwm").vramMb && find(data, L"win:dwm").isWindows, "the window manager's memory is not its own");
    Check(Near(*find(data, L"win:explorer").vramMb, 0), "a program without GPU memory uses none");
    Check(Near(data.finishedCpu, 25 - 1 - 16) && Near(data.interruptsCpu, 1), "the rest belongs to finished programs");
    auto& windows = find(data, L"win:system");
    Check(windows.programs == 4 && std::any_of(windows.parts.begin(), windows.parts.end(),
              [](auto& part) { return part.name == L"Print Spooler"; }), "a service host goes by the name of its service");

    // One copy finishes with work that its handle still reported.
    pc.table.byPid.at(21)->finished = true;
    pc.table.byPid.at(21)->memoryMb = 0;
    data = refresh();
    Check(Near(find(data, studioKey).cpu, 14) && find(data, studioKey).processes == 2 && Near(find(data, studioKey).memoryMb, 200),
          "the last work of a finished program counts, the program does not");
    DropFinishedPanelProcesses(pc.table);
    pc.table.byPid.at(22)->finished = true;
    pc.table.byPid.at(22)->memoryMb = 0;
    data = refresh();
    Check(Near(find(data, studioKey).cpu, (14 + 14 + 11) / 3.0) && Near(data.gpu, (60 + 90 + 90) / 3.0),
          "loads are the mean of three refreshes");
    Check(find(data, studioKey).programs == 1 && find(data, studioKey).parts.size() == 2 &&
              find(data, studioKey).parts[1].processes == 0, "a finished part stays while its work is in the mean");
    DropFinishedPanelProcesses(pc.table);
    pc.table.byPid.at(20)->finished = true;
    data = refresh();
    Check(std::none_of(data.apps.begin(), data.apps.end(), [&](auto& app) { return app.key == studioKey; }) &&
              data.finishedCpu > 15, "the work of a closed app moves to finished programs");
    gpu = {};
    Check(!find(refresh(), L"win:explorer").vramMb, "unknown GPU memory is not zero");

    // Rounding between two sources must not make a negative rest.
    ticks = {};
    pc.table.byPid.at(24)->cpu = 40;
    data = refresh();
    Check(Near(data.finishedCpu, 0) && Near(data.cpu, 41), "the total is never less than the apps");
}

void PanelDiskLeader() {
    PanelData data;
    for (auto name : {L"One", L"Two", L"Three"}) {
        PanelApp app;
        app.key = app.name = name;
        data.apps.push_back(app);
    }
    auto leader = [&](double one, double two, double moved, double unreadable) {
        PanelTick tick;
        tick.apps[L"One"].diskWork = one;
        tick.apps[L"One"].transferred = moved;
        tick.apps[L"Two"].diskWork = two;
        tick.unreadable = unreadable;
        return PickPanelDiskLeader(data, {tick});
    };
    Check(leader(90, 10, 1000, 0) == L"One" && leader(90, 10, 1000, 900) == L"One", "one app far ahead");
    Check(leader(60, 40, 1000, 0).empty() && leader(10, 11, 1000, 0).empty(), "two similar apps have no leader");
    Check(leader(90, 10, 1000, 2000).empty(), "a program that cannot be read may be the real one");
    Check(leader(0, 0, 0, 0).empty() && PickPanelDiskLeader(data, {}).empty(), "no work, no leader");
}

ModSettings PanelSettings() {
    ModSettings settings;
    settings.detailsPanel = true;
    settings.panelBackground = false;
    return settings;
}

void WaitForPanelDrives() {
    if (g_panelDrives.thread) WaitForSingleObject(g_panelDrives.thread.get(), 5000);
}

void PanelTotalsFeed() {
    ResetPdh();
    MetricsSnapshot snapshot;
    snapshot.capturedAt = SampleTime::clock::now();
    snapshot.cpu = 10; snapshot.cpuAvailable = true;
    snapshot.gpuTemp = 55;
    RecordPanelSample(snapshot, ModSettings{});
    Check(PanelTotalsHistory().empty() && !g_panelDrives.thread, "nothing is collected while the setting is off");

    ModSettings settings = PanelSettings();
    for (int second = 0; second < 70; second++) {
        RecordPanelSample(snapshot, settings);
        WaitForPanelDrives();
        snapshot.capturedAt += std::chrono::seconds(1);
    }
    auto history = PanelTotalsHistory();
    Check(history.size() == 61 && history.back().at - history.front().at == std::chrono::seconds(60),
          "totals cover the last minute");
    const PanelTotals& last = history.back();
    Check(Near(*last.cpu, 10) && !last.ram && !last.gpu && !last.cpuTemp && Near(*last.gpuTemp, 55),
          "what is unknown stays empty");
    Check(Near(*last.disk, 25) && Near(*last.diskTemp, 41), "activity and temperature of the system drive");
    Check(fake::driveQuestions <= 8, "a drive is asked for its temperature every ten seconds at most");
    Check(g_panelSources.disks.empty() && !g_processVramCounter, "the rest waits for an open panel");

    g_panelOpen = true;
    for (double shown : {40.0, 35.0, 30.0, 20.0}) {
        // 40, 30, 20 and 10 percent: the mean of up to three since the opening.
        snapshot.cpu = 40 - 10.0 * g_panelSources.samples;
        RecordPanelSample(snapshot, settings);
        Check(Near(snapshot.cpu, shown), "the widget shows the mean that the apps add up to");
        WaitForPanelDrives();
        snapshot.capturedAt += std::chrono::seconds(1);
    }
    Check(Near(*PanelTotalsHistory().back().cpu, 10), "the graphs keep every sample as it was");
    snapshot.capturedAt += std::chrono::hours(1);
    RecordPanelSample(snapshot, settings);
    Check(Near(snapshot.cpu, 20) && PanelTotalsHistory().size() == 1, "after a sleep only new samples count");
    WaitForPanelDrives();
    snapshot.capturedAt += std::chrono::seconds(1);
    RecordPanelSample(snapshot, settings);
    g_panelPeriod = 2;
    Check(MetricsInterval(settings) == std::chrono::seconds(2), "the totals keep pace with slower refreshes of the apps");
    g_panelPeriod = 1;
    snapshot.cpu = 10;
    g_panelOpen = false;
    Check(g_panelSources.disks.size() == 1 && g_panelSources.gpuName == L"Test GPU", "an open panel describes the hardware");
    const PanelDisk& disk = g_panelSources.disks[0];
    Check(disk.model == L"Test Drive" && disk.ssd == true && disk.system && disk.totalGb > 0 && Contains(disk.volumes, L":") &&
              Near(disk.readMb, 3) && Near(disk.writeMb, 5) && Near(disk.active.value(), 25), "a drive with its volumes and speed");

    // The usual number counts turbo speed; the apps can't add up to it.
    ResetPdh();
    MetricsSnapshot usual = snapshot, timed = snapshot;
    for (int i = 0; i < 2; i++) ReadPdhMetrics(usual, ModSettings{});
    Check(Near(usual.cpu, 25) && !g_cpuPerformanceCounter, "the setting is off: the same number as before");
    g_nextCpuPdhCounterRetry = {};  // As after every change of the settings.
    for (int i = 0; i < 2; i++) ReadPdhMetrics(timed, settings);
    Check(Near(timed.cpu, 10) && g_cpuPerformanceCounter, "the setting is on: the share of busy time");
    ReadPdhMetrics(usual, ModSettings{});
    Check(Near(usual.cpu, 25) && !g_cpuPerformanceCounter, "and back");
    Check(MetricsInterval(settings) == std::chrono::seconds(settings.updateInterval), "a closed panel keeps the interval");
    RecordPanelSample(snapshot, ModSettings{});
    Check(PanelTotalsHistory().empty(), "turning the setting off forgets the totals");
}

void PanelGpuProcesses() {
    ResetPdh();
    auto instance = std::exchange(fake::instance, L"pid_321_luid_0x00000000_0x00000042_phys_0_eng_3_engtype_3D");
    ModSettings settings = PanelSettings();
    MetricsSnapshot snapshot;
    snapshot.capturedAt = SampleTime::clock::now();
    g_panelOpen = true;
    for (int i = 0; i < 2; i++) ReadPdhMetrics(snapshot, settings);
    RecordPanelSample(snapshot, settings);
    PanelGpuSample gpu = g_panelSources.gpu;
    Check(gpu.engines.size() == 1 && gpu.engines[0].pid == 321 && Near(gpu.engines[0].percent, 14),
          "engine use of each process comes from the counter that the widget reads");
    Check(!gpu.memoryMb && g_processVramCounter, "memory needs one more sample");
    RecordPanelSample(snapshot, settings);
    gpu = g_panelSources.gpu;
    Check(gpu.memoryMb && Near(gpu.memoryMb->at(321), 256), "GPU memory of each process");
    Check(Near(g_panelSources.cpuPerformance, 25), "processor speed as a share of the nominal one");
    fake::instance = L"pid_321_luid_0x00000000_0x00000099_phys_0_eng_3_engtype_3D";
    RecordPanelSample(snapshot, settings);
    Check(g_panelSources.gpu.engines.empty() && g_panelSources.gpu.memoryMb->empty(), "another card is not counted");
    g_panelOpen = false;
    RecordPanelSample(snapshot, settings);
    Check(!g_processVramCounter && g_panelSources.gpu.engines.empty(), "a closed panel needs none of this");
    fake::instance = instance;
    WaitForPanelDrives();
    CloseMetricSources();
}

void PanelStuckDrive() {
    ResetPdh();
    ModSettings settings = PanelSettings();
    MetricsSnapshot snapshot;
    snapshot.capturedAt = SampleTime::clock::now();
    auto next = [&](int seconds) {
        snapshot.capturedAt += std::chrono::seconds(seconds);
        auto started = SampleTime::clock::now();
        RecordPanelSample(snapshot, settings);
        Check(SampleTime::clock::now() - started < std::chrono::milliseconds(500), "a silent drive holds up nothing");
        return PanelTotalsHistory().back();
    };
    next(0);
    WaitForPanelDrives();
    next(1);
    Check(next(1).disk && next(1).diskTemp, "the drive answers");
    fake::driveStuck = true;
    int asked = fake::driveQuestions;
    next(10);
    for (int i = 0; i < 100 && fake::driveQuestions == asked; i++) Sleep(10);
    Check(fake::driveQuestions == asked + 1, "the next question gets no answer");
    Check(next(5).diskTemp.has_value(), "the last temperature is still recent");
    auto late = next(30);
    Check(!late.diskTemp && !late.disk && fake::driveQuestions == asked + 1,
          "then it is unknown and nobody asks again");
    HANDLE thread = nullptr;
    DuplicateHandle(GetCurrentProcess(), g_panelDrives.thread.get(), GetCurrentProcess(), &thread, 0, FALSE,
                    DUPLICATE_SAME_ACCESS);
    auto started = SampleTime::clock::now();
    CloseMetricSources();
    Check(SampleTime::clock::now() - started < std::chrono::seconds(1) && PanelTotalsHistory().empty(),
          "stopping does not wait for the drive");
    Check(WaitForSingleObject(thread, 0) == WAIT_TIMEOUT, "the question is still open");
    fake::driveStuck = false;
    SetEvent(fake::driveAnswers);
    Check(WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0, "a late answer ends the thread and touches nothing");
    CloseHandle(thread);
    next(1);
    WaitForPanelDrives();
    next(1);
    Check(next(1).diskTemp.has_value(), "a new start asks again");
    CloseMetricSources();
}

template <class Condition>
bool PanelUntil(Condition condition) {
    for (int i = 0; i < 1000 && !condition(); i++) Sleep(10);
    return condition();
}

// The apps are read while no panel is open.
void PanelBackground() {
    ResetPdh();
    auto before = g_settings;
    auto instance = std::exchange(fake::instance, L"pid_321_luid_0x00000000_0x00000042_phys_0_eng_3_engtype_3D");
    Check(ModSettings{}.panelBackground, "it is on by default");
    ModSettings settings = PanelSettings();
    settings.panelBackground = true;
    g_settings = std::make_shared<const ModSettings>(settings);
    MetricsSnapshot snapshot;
    snapshot.cpuAvailable = true;
    snapshot.capturedAt = SampleTime::clock::now();
    auto sample = [&](double cpu) {
        snapshot.cpu = cpu;
        ReadPdhMetrics(snapshot, settings);
        snapshot.cpu = cpu;
        RecordPanelSample(snapshot, settings);
        WaitForPanelDrives();
        snapshot.capturedAt += std::chrono::seconds(1);
        return snapshot.cpu;
    };
    auto ready = [] { auto data = LatestPanelData(); return data && data->appsReady; };

    ModSettings off = settings;
    off.detailsPanel = false;
    RecordPanelSample(snapshot, off);
    Check(!g_panelKept && !g_panelRun, "without the details panel nothing is read");
    g_unloading = true;
    RecordPanelSample(snapshot, settings);
    Check(!g_panelKept && !g_panelRun && !g_panelSampler, "nothing starts during an unload");
    g_unloading = false;

    sample(40);
    uint32_t run = g_panelRun;
    Check(g_panelKept && run && !g_panelOpen, "the first sample starts the reader");
    Check(PanelUntil(ready), "the apps are known before a panel opens");
    Check(Near(sample(10), 10) && Near(sample(70), 70), "the widget of a closed panel shows every sample as it is");
    Check(g_panelRun == run && g_panelSources.gpu.engines.size() == 1 && g_panelSources.gpuName == L"Test GPU",
          "graphics card use of each process is there too");
    Check(g_panelSources.disks.empty() && !g_panelDrives.everything, "other drives are left alone and can sleep");

    settings.updateInterval = 5;
    g_panelPeriod = 1;
    Check(PanelInterval(settings) == std::chrono::seconds(5), "as often as the widget changes");
    g_panelPeriod = 2;
    settings.updateInterval = 1;
    Check(PanelInterval(settings) == std::chrono::seconds(2), "but less often where it takes long");
    g_panelPeriod = 1;

    auto known = LatestPanelData();
    Check(StartPanelSampler() && g_panelOpen && g_panelRun == run && LatestPanelData() && LatestPanelData()->appsReady,
          "an opened panel has its list at once");
    settings.updateInterval = 5;
    Check(PanelInterval(settings) == std::chrono::seconds(1), "and is refreshed every second");
    settings.updateInterval = 1;
    Check(Near(sample(10), 30), "the totals are means over the same readings as the apps");
    StopPanelSampler();
    Check(!g_panelOpen && g_panelRun == run && LatestPanelData(), "closing it changes nothing for the reader");
    Check(PanelUntil([&] { return LatestPanelData()->at > known->at; }), "which goes on");

    // Turning the setting off under an open panel leaves that panel its data.
    StartPanelSampler();
    settings.panelBackground = false;
    sample(20);
    Check(!g_panelKept && g_panelRun == run && LatestPanelData(), "an open panel keeps its reader");
    StopPanelSampler();
    Check(!g_panelRun && !LatestPanelData(), "it ends with the panel");
    settings.panelBackground = true;
    sample(20);
    Check(g_panelKept && g_panelRun && g_panelRun != run, "it starts again");
    settings.detailsPanel = false;
    RecordPanelSample(snapshot, settings);
    Check(!g_panelKept && !g_panelRun && !LatestPanelData() && PanelTotalsHistory().empty(),
          "without the details panel nothing is left");
    settings.detailsPanel = true;
    sample(20);
    CloseMetricSources();
    Check(!g_panelKept && !g_panelRun, "it ends with the metrics");
    sample(20);
    g_unloading = true;
    JoinPanelSampler();
    sample(20);
    Check(!g_panelKept && !g_panelRun && !g_panelSampler && !g_panelSamplerWakeEvent, "a late sample starts nothing after an unload");
    g_unloading = false;
    CloseMetricSources();

    // A changed setting does not wait for the next sample, ten seconds away.
    auto apply = [&](bool keep, int seconds = 10) {
        auto next = std::make_shared<ModSettings>(settings);
        next->updateInterval = seconds;
        next->panelBackground = keep;
        std::lock_guard lock(g_settingsMutex);
        g_settings = next;
    };
    apply(true);
    Check(StartMetricsWorker() && PanelUntil([] { return g_panelKept && g_panelRun; }), "the metrics thread starts the reader");
    for (bool keep : {false, true}) {
        apply(keep);
        auto changed = SampleTime::clock::now();
        WakeMetricsWorker();
        Check(PanelUntil([&] { return g_panelKept == keep && (g_panelRun != 0) == keep; }) &&
                  SampleTime::clock::now() - changed < std::chrono::seconds(3), "a changed setting works at once");
    }
    Check(PanelUntil([] { return LatestPanelData() != nullptr; }), "the apps are read again");
    Sleep(500);  // The reader waits for its next turn.
    auto slow = LatestPanelData()->at;
    apply(true, 1);
    auto changed = SampleTime::clock::now();
    WakeMetricsWorker();
    Check(PanelUntil([&] { return LatestPanelData()->at > slow; }) &&
              SampleTime::clock::now() - changed < std::chrono::seconds(4), "so does a shorter interval");
    StopMetricsWorker();
    JoinPanelSampler();
    fake::instance = instance;
    g_settings = before;
}

void PanelSamplerLifecycle() {
    auto quick = [](auto action) {
        auto started = SampleTime::clock::now();
        action();
        return SampleTime::clock::now() - started < std::chrono::milliseconds(100);
    };
    auto ended = [] {
        std::lock_guard lock(g_panelSamplerMutex);
        return g_panelSamplerDone;
    };
    Check(!LatestPanelData(), "no data before the first opening");
    g_unloading = true;
    Check(!StartPanelSampler() && !g_panelSampler && !g_panelOpen, "nothing starts during an unload");
    g_unloading = false;
    for (int delay : {0, 0, 50}) {
        Check(StartPanelSampler() && StartPanelSampler() && g_panelOpen, "a second start changes nothing");
        Check(MetricsInterval(ModSettings{}) == std::chrono::seconds(1), "an open panel is refreshed every second");
        Sleep(delay);
        StopPanelSampler();
        Check(!LatestPanelData() && !g_panelOpen, "a stop leaves no data");
    }
    StopPanelSampler();
    Check(PanelUntil(ended), "the thread of a closed panel ends by itself");

    // The thread of the taskbar never waits for a slow file.
    fake::fileStuck = true;
    Check(StartPanelSampler() && !ended(), "it starts again");
    Check(PanelUntil([] { return fake::fileQuestions > 0; }), "a program is on a slow drive");
    Check(quick([] { StopPanelSampler(); }), "closing does not wait for the drive");
    Check(quick([] { StartPanelSampler(); }) && !LatestPanelData(), "nor does the next opening");
    fake::fileStuck = false;
    SetEvent(fake::fileAnswers);
    Check(PanelUntil([] { auto data = LatestPanelData(); return data && data->appsReady; }),
          "the same thread goes on with the open panel");

    ResetEvent(fake::fileAnswers);
    WidgetPanel panel;
    panel.iconJob = std::make_unique<PanelIconJob>();
    panel.iconJob->thread = std::thread([job = panel.iconJob.get()] {
        WaitForSingleObject(fake::fileAnswers, INFINITE);
        job->done = true;
    });
    Check(quick([&] { LeavePanelIcons(panel); }) && !panel.iconJob && g_oldPanelIcons,
          "a removed panel does not wait for its icons");
    SetEvent(fake::fileAnswers);
    Check(PanelUntil([] { return g_oldPanelIcons->done.load(); }), "the icons arrive late");
    LeavePanelIcons(panel);
    Check(!g_oldPanelIcons, "the next panel that goes takes them along");
    JoinPanelIcons();
    JoinPanelSampler();
    Check(!g_oldPanelIcons && !g_panelSampler && !g_panelSamplerWakeEvent && !g_panelOpen && !LatestPanelData(),
          "an unload leaves nothing");
    JoinPanelSampler();
}
