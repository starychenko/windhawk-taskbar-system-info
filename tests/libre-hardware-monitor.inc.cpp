// Included inside regression.cpp's test namespace.

// CpuTemperatureScore exactly as released in 1.9.1 (same text at ebe3976).
int ReleasedCpuTemperatureScore(const std::wstring& sensorName,
                        const std::wstring& label,
                        const std::wstring& preferred) {
    std::wstring sensor = ToLower(sensorName);
    std::wstring reading = ToLower(label);
    std::wstring combined = sensor + L" " + reading;
    std::wstring preferredLower = ToLower(preferred);

    if (!preferredLower.empty()) {
        return Contains(combined, preferredLower) ? 10000 : -1;
    }

    bool gpuSensor = Contains(sensor, L"gpu") || Contains(sensor, L"nvidia") ||
                     Contains(sensor, L"radeon");
    bool platformSensor = Contains(sensor, L"pch") ||
                          Contains(sensor, L"chipset");
    bool cpuSensor =
        Contains(sensor, L"cpu") || Contains(sensor, L"processor") ||
        Contains(sensor, L"ryzen") || Contains(sensor, L"threadripper") ||
        Contains(sensor, L"epyc") || Contains(sensor, L"xeon") ||
        (Contains(sensor, L"intel") && Contains(sensor, L"core") &&
         !gpuSensor);
    if (!cpuSensor || platformSensor) {
        return -1;
    }

    if (Contains(reading, L"vrm") || Contains(reading, L"ccd") ||
        Contains(reading, L"iod") || Contains(reading, L"soc") ||
        Contains(reading, L"l3 cache")) {
        return -1;
    }

    if (Contains(reading, L"tctl/tdie")) {
        return 1000;
    }
    if (Contains(reading, L"cpu die (average)")) {
        return 950;
    }
    if (Contains(reading, L"cpu package")) {
        return 900;
    }
    if (Contains(reading, L"package temperature")) {
        return 850;
    }
    if (Contains(reading, L"cpu temperature")) {
        return 800;
    }
    if (Contains(reading, L"core temperatures")) {
        return 700;
    }
    if (Contains(reading, L"temperature")) {
        return 400;
    }
    return 100;
}

void CpuTemperatureScores() {
    const std::vector<std::vector<std::pair<const wchar_t*, const wchar_t*>>> machines = {
        {{L"CPU [#0]: AMD Ryzen 9 5900X: Enhanced", L"CPU (Tctl/Tdie)"}, {L"CPU [#0]: AMD Ryzen 9 5900X: Enhanced", L"CPU Die (average)"},
         {L"CPU [#0]: AMD Ryzen 9 5900X: Enhanced", L"CPU CCD1 (Tdie)"}, {L"CPU [#0]: AMD Ryzen 9 5900X: Enhanced", L"CPU CCD2 (Tdie)"},
         {L"CPU [#0]: AMD Ryzen 9 5900X: Enhanced", L"Core0 (CCD1)"}, {L"CPU [#0]: AMD Ryzen 9 5900X: Enhanced", L"L3 Cache (CCD1)"},
         {L"CPU [#0]: AMD Ryzen 9 5900X: Enhanced", L"CPU IOD Hotspot"}, {L"ASUS ROG STRIX B550-F (Nuvoton NCT6798D)", L"CPU"},
         {L"AMD Radeon RX 7900 XTX", L"GPU Temperature"}, {L"Chipset: AMD B550", L"Chipset"}},
        {{L"CPU [#0]: Intel Core i7-13700K: DTS", L"P-core 0"}, {L"CPU [#0]: Intel Core i7-13700K: DTS", L"P-core 0 Distance to TjMAX"},
         {L"CPU [#0]: Intel Core i7-13700K: DTS", L"Core Max"}, {L"CPU [#0]: Intel Core i7-13700K: DTS", L"Core Temperatures"},
         {L"CPU [#0]: Intel Core i7-13700K: Enhanced", L"CPU Package"}, {L"CPU [#0]: Intel Core i7-13700K: Enhanced", L"CPU IA Cores"},
         {L"Intel PCH", L"PCH Temperature"}},
        {{L"CPU [#0]: Intel Core i5-7200U: DTS", L"Core 0"}, {L"CPU [#0]: Intel Core i5-7200U: DTS", L"Core 1"}},
        // Without "CPU Package": not every processor has it, and in the Gadget
        // tab the user ticks single readings.
        {{L"CPU [#0]: Intel Core i7-13700K: DTS", L"Core Temperatures"}, {L"CPU [#0]: Intel Core i7-13700K: DTS", L"Core Max"}},
        {{L"CPU [#0]: Intel Core i7-13700K: DTS", L"P-core 0"}, {L"CPU [#0]: Intel Core i7-13700K: DTS", L"Core Max"}},
        {{L"CPU [#0]: Intel Core2 Quad Q9550: DTS", L"Core 0"}, {L"CPU [#0]: Intel Core2 Quad Q9550: DTS", L"Core 1"},
         {L"CPU [#0]: Intel Core2 Quad Q9550: DTS", L"Core 0 Distance to TjMAX"}, {L"CPU [#0]: Intel Core2 Quad Q9550: DTS", L"Core 1 Distance to TjMAX"},
         {L"CPU [#0]: Intel Core2 Quad Q9550: DTS", L"Core Max"}, {L"CPU [#0]: Intel Core2 Quad Q9550: DTS", L"Core Average"}},
        {{L"CPU [#0]: Intel Core i7-13700K: DTS", L"Core Max"}, {L"CPU [#0]: Intel Core i7-13700K: DTS", L"P-core 0"}},
        {{L"CPU", L"\u0422\u0435\u043c\u043f\u0435\u0440\u0430\u0442\u0443\u0440\u0430 \u0426\u041f"}, {L"CPU", L"CPU VRM"}},
        {{L"AMD EPYC 7763", L"Package Temperature"}, {L"Xeon E5-2690", L"CPU Temperature"}},
    };
    auto choose = [](const auto& readings, auto score) {
        int best = -1; const wchar_t* chosen = nullptr;
        for (auto [sensor, label] : readings) {
            if (int value = score(sensor, label); value > best) { best = value; chosen = label; }
        }
        return chosen;
    };
    auto current = [](const wchar_t* sensor, const wchar_t* label) { return CpuTemperatureScore(sensor, label, L""); };
    auto released = [](const wchar_t* sensor, const wchar_t* label) { return ReleasedCpuTemperatureScore(sensor, label, L""); };
    std::vector<const wchar_t*> sensors, labels{L"CPU (Tctl)", L"Core Average", L"CPU GT Cores (Graphics)", L"CPU Ring", L"CPU Hot Spot", L""};
    for (const auto& machine : machines) {
        Check(choose(machine, current) == choose(machine, released), "the HWiNFO sensor chosen today stays chosen");
        for (auto [sensor, label] : machine) { sensors.push_back(sensor); labels.push_back(label); }
    }
    for (auto sensor : sensors)
        for (auto label : labels)
            for (auto filter : {L"", L"core max", L"ccd", L"cpu [#0]"})
                Check(CpuTemperatureScore(sensor, label, filter) == ReleasedCpuTemperatureScore(sensor, label, filter),
                      "no HWiNFO reading changes its rank");
    for (bool tctlFirst : {true, false}) {
        std::vector<std::pair<const wchar_t*, const wchar_t*>> older{
            {L"CPU [#0]: AMD Ryzen 7 1800X", L"CPU (Tctl)"}, {L"CPU [#0]: AMD Ryzen 7 1800X", L"CPU (Tdie)"}};
        if (!tctlFirst) std::swap(older[0], older[1]);
        Check(std::wstring_view(choose(older, current)) == L"CPU (Tdie)",
              "a separate Tdie wins over the offset Tctl in any order");
    }
}

// Documents as the web server of each LibreHardwareMonitor generation writes them.
std::string LhmNodeJson(const std::string& fields, const std::vector<std::string>& children = {}) {
    std::string result = R"({"id":7,)" + fields + R"(,"Min":"","Max":"","ImageURL":"images/x.png","Children":[)";
    for (size_t i = 0; i < children.size(); ++i) result += (i ? "," : "") + children[i];
    return result + "]}";
}
std::string LhmSensor(const std::string& id, const std::string& text, const std::string& value,
                      const std::string& type = "Temperature", const std::string& extra = {}) {
    return LhmNodeJson(R"("Text":")" + text + R"(","SensorId":")" + id + R"(","Type":")" + type +
                       R"(","Value":")" + value + '"' + extra);
}
std::string LhmHardware(const std::string& name, const std::string& hardwareId, const std::vector<std::string>& sensors,
                        const std::vector<std::string>& nested = {}) {
    auto children = nested;
    children.push_back(LhmNodeJson(R"("Text":"Temperatures","Value":"")", sensors));
    return LhmNodeJson(R"("Text":")" + name + R"(","Value":"")" +
                           (hardwareId.empty() ? "" : R"(,"HardwareId":")" + hardwareId + '"'), children);
}
std::string LhmDocument(const std::vector<std::string>& hardware) {
    return LhmNodeJson(R"("Text":"Sensor","Value":"Value")", {LhmNodeJson(R"("Text":"TEST-PC","Value":"")", hardware)});
}
constexpr char kDegree[] = "\xC2\xB0";
LhmRequest LhmFor(std::optional<std::wstring> adapter = L"", std::wstring cpu = {}, std::wstring gpu = {}) {
    return {kDefaultLhmPort, std::move(cpu), std::move(gpu), std::move(adapter)};
}
LhmSelection ChooseLhm(const std::vector<std::string>& hardware, const LhmRequest& request = LhmFor()) {
    auto sensors = ParseLhmTemperatures(LhmDocument(hardware));
    Check(sensors.has_value(), "a well-formed document is read");
    return SelectLhmTemperatures(*sensors, request);
}

void LhmDocuments() {
    using std::string;
    auto one = [](const string& value, const string& extra = {}) {
        return ChooseLhm({LhmHardware("CPU", "/amdcpu/0", {LhmSensor("/amdcpu/0/temperature/2", "Core (Tctl/Tdie)", value, "Temperature", extra)})}).cpu;
    };
    const string celsius = string(" ") + kDegree + "C", fahrenheit = string(" ") + kDegree + "F";
    Check(Near(*one("45.5" + celsius), 45.5) && Near(*one("45,5" + celsius), 45.5), "dot and comma decimals");
    Check(Near(*one("113.0" + fahrenheit), 45) && Near(*one("113,0" + fahrenheit), 45), "Fahrenheit display unit");
    Check(Near(*one(R"(45.5 \u00B0C)"), 45.5) && Near(*one(R"(45.5 \u00b0C)"), 45.5), "escaped degree sign");
    Check(Near(*one("113.0" + fahrenheit, R"(,"RawValue":45.25)"), 45.25), "a numeric raw value wins and is Celsius");
    Check(Near(*one("113.0" + fahrenheit, R"(,"RawValue":"45,25 \u00B0C")"), 45.25), "a text raw value is used");
    Check(Near(*one("45.5" + celsius, R"(,"RawValue":" \u00B0C")"), 45.5), "an empty raw value falls back to the shown one");
    for (string value : {string("-"), string(), string("NaN") + celsius, string(" ") + celsius, "0.0" + celsius,
                         "-3.0" + celsius, "999.0" + celsius, string("45.5"), string("45.5 V"), "Infinity" + celsius})
        Check(!one(value), "a missing, zero, impossible or unitless value is no reading");
    Check(!one("45.5" + celsius, R"(,"RawValue":0)") && !one("-", R"(,"RawValue":null)") && !one("-", R"(,"RawValue":"NaN")"),
          "a raw value that says nothing was measured is no reading");

    // Any key order, unknown fields of any shape, and spacing.
    auto shuffled = ParseLhmTemperatures(
        " { \"Children\" : [ { \"Future\":{\"a\":[1,2.5e-3,true,null,{\"b\":\"}]\"}]}, \"Children\":[ {\"Children\":[{\"Value\":\"51.0 \\u00B0C\","
        "\"Type\":\"Temperature\",\"SensorId\":\"/intelcpu/0/temperature/9\",\"Text\":\"CPU \\u0050ackage\",\"Children\":[]}],\"Text\":\"Temperatures\"}],"
        "\"HardwareId\":\"/intelcpu/0\", \"Text\":\"Intel Core\"} ],\r\n\t\"Text\":\"Sensor\" } ");
    Check(shuffled && shuffled->size() == 1 && shuffled->front().name == L"Intel Core" && shuffled->front().sensors.size() == 1 &&
              shuffled->front().sensors[0].label == L"CPU Package" && shuffled->front().sensors[0].celsius == 51,
          "keys may come in any order next to unknown fields");
    auto names = ParseLhmTemperatures(LhmDocument({LhmHardware(R"(A\"B\\C\/\u00e9 \uD83D\uDE00 \uD83D \u0000)", "/gpu-amd/0",
        {LhmSensor("/gpu-amd/0/temperature/0", "GPU Core \xD0\xA6", "50.0" + celsius)})}));
    Check(names && names->front().name == L"A\"B\\C/\u00e9 \U0001F600 \uFFFD \uFFFD" && names->front().sensors[0].label == L"GPU Core \u0426",
          "escapes, surrogate pairs and UTF-8 become text; broken ones a replacement character");
    // Without HardwareId the name is found next to the sensor's own group.
    auto olderNames = ParseLhmTemperatures(LhmDocument({LhmHardware("Board", "", {},
        {LhmHardware("Nuvoton NCT6798D", "", {LhmSensor("/lpc/nct6798d/0/temperature/1", "CPU", "39.0" + celsius)})})}));
    Check(olderNames && olderNames->size() == 1 && olderNames->front().name == L"Nuvoton NCT6798D" &&
              olderNames->front().id == L"/lpc/nct6798d/0", "nested hardware keeps its own name and identifier");

    auto refuses = [](const string& text) { return !ParseLhmTemperatures(text); };
    const string valid = LhmDocument({LhmHardware("CPU", "/amdcpu/0", {LhmSensor("/amdcpu/0/temperature/2", "Core", "45.0" + celsius)})});
    Check(!refuses(valid), "the reference document is valid");
    for (size_t length = 0; length < valid.size(); ++length)
        Check(refuses(valid.substr(0, length)), "a truncated document is refused at every length");
    Check(refuses(valid + "x") && refuses(valid + valid), "nothing may follow the document");
    for (const char* text : {"", " ", "null", "[]", "\"Temperature\"", "<html>Temperature</html>", "{\"Text\":}", "{\"Text\" \"a\"}",
                             "{\"Text\":\"a\",}", "{,}", "{\"a\":01}", "{\"a\":1.}", "{\"a\":.5}", "{\"a\":+1}", "{\"a\":1e}", "{\"a\":NaN}",
                             "{\"a\":tru}", "{\"a\":\"\\x\"}", "{\"a\":\"\\u12G4\"}", "{\"a\":\"\\u12\"}", "{\"a\":\"\n\"}", "{\"a\":[1 2]}",
                             "{\"a\":[1,]}", "{'a':1}", "{\"Children\":[1]}", "{a:1}"})
        Check(refuses(text), "malformed JSON is refused");
    auto nested = [](size_t levels) {
        string text = "{\"a\":"; for (size_t i = 0; i < levels; ++i) text += '['; for (size_t i = 0; i < levels; ++i) text += ']'; return text + "}";
    };
    Check(!refuses(nested(40)) && refuses(nested(100)) && refuses(nested(200000)) && refuses(string(200000, '[')),
          "deep nesting is refused without exhausting the stack");
    string deepNodes = "{}"; for (int i = 0; i < 5000; ++i) deepNodes = "{\"Children\":[" + deepNodes + "]}";
    Check(refuses(deepNodes), "deeply nested sensor nodes are refused");
    string wide = "{\"Children\":["; for (size_t i = 0; i < kLhmMaximumNodes; ++i) wide += i ? ",{}" : "{}"; wide += "]}";
    Check(refuses(wide), "the number of nodes is limited");
    auto manySensors = [&](size_t count) {
        std::vector<string> sensors(count, LhmSensor("/amdcpu/0/temperature/2", "Core", "45.0" + celsius));
        return LhmDocument({LhmHardware("CPU", "/amdcpu/0", sensors)});
    };
    Check(!refuses(manySensors(kLhmMaximumTemperatures)) && refuses(manySensors(kLhmMaximumTemperatures + 1)),
          "the number of temperatures is limited");
    for (string unit : {string("n"), string("\xD0\xA6"), string(R"(\u0426)"), string(R"(\uD83D\uDE00)")}) {
        string name; for (int i = 0; i < 100000; ++i) name += unit;
        auto cut = ParseLhmTemperatures(LhmDocument({LhmHardware(name, "/amdcpu/0", {LhmSensor("/amdcpu/0/temperature/2", "Core (Tctl/Tdie)", "45.0" + celsius)})}));
        Check(cut && cut->front().name.size() > 100 && cut->front().name.size() <= kLhmMaximumTextBytes &&
                  SelectLhmTemperatures(*cut, LhmFor()).cpu == 45, "an endless name is cut and its sensor stays usable");
    }
    std::mt19937 random(20261225);
    for (int i = 0; i < 20000; ++i) {
        string damaged = valid;
        for (int changes = 1 + random() % 3; changes > 0; --changes) damaged[random() % damaged.size()] = static_cast<char>(random());
        ParseLhmTemperatures(damaged);  // Must neither hang nor read out of bounds.
    }
}

void LhmSensorChoice() {
    using std::string;
    const string c = string(" ") + kDegree + "C";
    auto cpu = [&](const string& id, const std::vector<std::pair<string, string>>& readings, const string& name = "Processor") {
        std::vector<string> sensors;
        for (size_t i = 0; i < readings.size(); ++i)
            sensors.push_back(LhmSensor(id + "/temperature/" + std::to_string(i), readings[i].first, readings[i].second + c));
        return LhmHardware(name, id, sensors);
    };
    auto gpu = cpu;
    Check(ChooseLhm({cpu("/amdcpu/0", {{"Core (Tctl)", "72.0"}, {"Core (Tdie)", "52.0"}, {"CCD1 (Tdie)", "55.0"}, {"CCDs Max (Tdie)", "55.0"}})}).cpu == 52,
          "Tdie wins over Tctl, and dies of single chiplets are not the processor");
    Check(ChooseLhm({cpu("/amdcpu/0", {{"Core (Tdie)", "52.0"}, {"Core (Tctl)", "72.0"}, {"CPU Temperature Limit", "95.0"}, {"L3 (CCD1)", "60.0"}, {"IOD Hotspot", "70.0"}})}).cpu == 52,
          "limits, cache and hotspots are not the processor temperature");
    Check(ChooseLhm({cpu("/amdcpu/0", {{"Package", "61.0"}, {"Core (Tctl/Tdie)", "58.0"}})}).cpu == 58, "Tctl/Tdie is one reading");
    Check(ChooseLhm({cpu("/intelcpu/0", {{"CPU Core #1", "66.0"}, {"CPU Core #1 Distance to TjMax", "34.0"}, {"CPU Package", "64.0"}, {"Core Max", "66.0"}})}).cpu == 64,
          "Intel uses the package temperature");
    Check(ChooseLhm({cpu("/intelcpu/0", {{"CPU Core #1", "61.0"}, {"CPU Core #1 Distance to TjMax", "90.0"}, {"Core Average", "60.0"}, {"Core Max", "63.0"}})}).cpu == 63 &&
              ChooseLhm({cpu("/intelcpu/0", {{"CPU Core #1", "61.0"}, {"CPU Core #1 Distance to TjMax", "90.0"}, {"Core Average", "60.0"}})}).cpu == 60,
          "without a package temperature the summary of the cores is next, never a distance");
    Check(ChooseLhm({cpu("/amdcpu/0", {{"Core #1", "41.0"}, {"Core #2", "47.0"}, {"Core #3", "44.0"}})}).cpu == 47, "equal sensors give the hottest");
    Check(ChooseLhm({cpu("/intelcpu/0", {{"CPU Package", "51.0"}}), cpu("/intelcpu/1", {{"CPU Package", "57.0"}})}).cpu == 57, "the hottest of two processors");
    auto board = LhmHardware("Board", "/motherboard", {}, {cpu("/lpc/nct6798d/0", {{"CPU", "38.0"}, {"CPU Package", "39.0"}}, "Nuvoton CPU")});
    Check(!ChooseLhm({board}).cpu, "a motherboard sensor named CPU is not the processor");
    Check(ChooseLhm({board}, LhmFor(L"", L"nuvoton")).cpu == 38, "the CPU filter can still ask for it");
    Check(ChooseLhm({cpu("/amdcpu/0", {{"Core (Tctl/Tdie)", "58.0"}, {"CCD1 (Tdie)", "49.0"}, {"CCD2 (Tdie)", "53.0"}})}, LhmFor(L"", L"ccd")).cpu == 49,
          "a filter takes its first match");
    Check(!ChooseLhm({cpu("/amdcpu/0", {{"Core (Tctl/Tdie)", "58.0"}})}, LhmFor(L"", L"no such sensor")).cpu, "an unmatched filter gives no reading");

    const string nvidia = "NVIDIA GeForce RTX 4070", radeon = "AMD Radeon RX 7900 XTX", intel = "Intel(R) UHD Graphics 770";
    std::vector<string> mixed{gpu("/gpu-nvidia/0", {{"GPU Core", "48.0"}, {"GPU Hot Spot", "61.0"}, {"GPU Memory Junction", "70.0"}}, nvidia),
                              gpu("/gpu-amd/0", {{"GPU Hot Spot", "66.0"}, {"GPU Memory", "72.0"}, {"GPU VR SoC", "55.0"}, {"GPU VR Core", "56.0"}, {"GPU Liquid", "35.0"}, {"GPU PLX", "36.0"}, {"GPU Core", "52.0"}}, radeon),
                              gpu("/gpu-intel-integrated/a780", {{"GPU Core", "41.0"}}, intel)};
    Check(ChooseLhm(mixed, LhmFor(L"NVIDIA GeForce RTX 4070")).gpu == 48 && ChooseLhm(mixed, LhmFor(L"AMD Radeon RX 7900 XTX")).gpu == 52 &&
              ChooseLhm(mixed, LhmFor(L"Intel(R) UHD Graphics 770")).gpu == 41,
          "the hardware name selects the Windows adapter without any filter");
    Check(!ChooseLhm(mixed, LhmFor(L"NVIDIA GeForce GTX 1050")).gpu, "another card's temperature is never shown");
    Check(!ChooseLhm(mixed, LhmFor(std::nullopt)).gpu, "no GPU temperature while the Windows adapter is unknown");
    auto unknown = ChooseLhm(mixed, LhmFor(L""));
    Check(!unknown.gpu && unknown.gpuAmbiguous, "several cards and no adapter name cannot be told apart");
    auto single = ChooseLhm({mixed[0]}, LhmFor(L""));
    Check(single.gpu == 48 && !single.gpuAmbiguous, "a single card needs no adapter name");
    Check(!ChooseLhm({gpu("/gpu-amd/0", {{"GPU Hot Spot", "66.0"}, {"GPU Memory", "72.0"}, {"GPU VR Core", "55.0"}, {"GPU Liquid", "35.0"}}, radeon)}, LhmFor(L"AMD Radeon RX 7900 XTX")).gpu,
          "hot spot, memory and board parts never stand in for the GPU temperature");

    std::vector<string> twins{gpu("/gpu-nvidia/0", {{"GPU Core", "48.0"}}, nvidia), gpu("/gpu-nvidia/1", {{"GPU Core", "71.0"}}, nvidia)};
    auto ambiguous = ChooseLhm(twins, LhmFor(L"NVIDIA GeForce RTX 4070"));
    Check(!ambiguous.gpu && ambiguous.gpuAmbiguous, "identical cards are reported, not guessed");
    twins[1] = gpu("/gpu-nvidia/1", {{"GPU Core", "0.0"}}, nvidia);
    Check(!ChooseLhm(twins, LhmFor(L"NVIDIA GeForce RTX 4070")).gpu, "a sleeping twin does not make the other one certain");
    twins[1] = gpu("/gpu-nvidia/1", {{"GPU Core", "71.0"}}, nvidia);
    auto filtered = ChooseLhm(twins, LhmFor(L"NVIDIA GeForce RTX 4070", L"", L"gpu-nvidia/1"));
    Check(filtered.gpu == 71 && !filtered.gpuAmbiguous, "the sensor identifier in the filter selects a twin");
    auto withFilter = [&](const std::vector<string>& cards, const wchar_t* filter) { return ChooseLhm(cards, LhmFor(L"", L"", filter)).gpu; };
    twins[0] = gpu("/gpu-nvidia/0", {{"GPU Core", "0.0"}, {"GPU Hot Spot", "55.0"}, {"GPU Memory Junction", "80.0"}}, nvidia);
    Check(!withFilter(twins, L"gpu-nvidia/0") && withFilter(twins, L"gpu-nvidia/1") == 71,
          "a card chosen by identifier never shows its hot spot or memory instead");
    Check(!withFilter(twins, L"rtx 4070"), "a card chosen by name is not replaced by its twin");
    Check(withFilter(twins, L"hot spot") == 55 && withFilter(twins, L"memory junction") == 80 && withFilter(twins, L"gpu-nvidia/0/temperature/2") == 80,
          "hot spot and memory are shown when the filter names them");
    std::vector<string> reversed{cpu("/amdcpu/0", {{"Core (Tctl/Tdie)", "58.0"}}, "AMD Ryzen 7 7700"),
                                 gpu("/gpu-amd/0", {{"GPU Hot Spot", "66.0"}, {"GPU Memory", "72.0"}, {"GPU Core", "52.0"}}, radeon)};
    Check(withFilter(reversed, L"gpu-amd/0") == 52 && withFilter(reversed, L"amd") == 52, "the order of the sensors and a processor of the same brand do not matter");
    std::vector<string> family{gpu("/gpu-nvidia/0", {{"GPU Core", "50.0"}}, "NVIDIA GeForce RTX 4070 Ti"), gpu("/gpu-nvidia/1", {{"GPU Core", "45.0"}}, nvidia)};
    Check(ChooseLhm(family, LhmFor(L"NVIDIA GeForce RTX 4070")).gpu == 45 && ChooseLhm(family, LhmFor(L"NVIDIA GeForce RTX 4070 Ti")).gpu == 50,
          "an exact name wins over a longer name that contains it");
    Check(ChooseLhm(mixed, LhmFor(L"NVIDIA GeForce RTX 4070", L"", L"hot spot")).gpu == 61, "a GPU filter may ask for the hot spot");
    std::vector<string> older{gpu("", {}, "x"), LhmHardware(nvidia, "", {LhmSensor("/gpu-nvidia/0/temperature/0", "GPU Core", "47.0" + c)})};
    Check(ChooseLhm(older, LhmFor(L"NVIDIA GeForce RTX 4070")).gpu == 47, "versions without HardwareId are matched the same way");
}

// One long name over many sensors: a small answer that must stay cheap.
std::string LhmExpensiveMachine() {
    const std::string c = std::string(" ") + kDegree + "C";
    std::vector<std::string> sensors;
    for (size_t i = 1; i < kLhmMaximumTemperatures; ++i)
        sensors.push_back(LhmSensor("/gpu-nvidia/0/temperature/" + std::to_string(i), "GPU Core", "48.0" + c));
    return LhmDocument({LhmHardware("CPU", "/amdcpu/0", {LhmSensor("/amdcpu/0/temperature/2", "Core (Tctl/Tdie)", "58.0" + c)}),
                        LhmHardware(std::string(400000, 'N'), "/gpu-nvidia/0", sensors)});
}
void LhmBoundedWork() {
    auto measure = [](const std::string& document, const LhmRequest& request) {
        allocatedBytes = 0; observeAllocatedBytes = true;
        auto start = SampleTime::clock::now();
        if (auto hardware = ParseLhmTemperatures(document)) SelectLhmTemperatures(*hardware, request);
        double elapsed = std::chrono::duration<double, std::milli>(SampleTime::clock::now() - start).count();
        observeAllocatedBytes = false;
        return std::pair{allocatedBytes.load(), elapsed};
    };
    // The worst answers the limits let through: every kept field at its longest.
    std::string longest(kLhmMaximumTextBytes, 'x'), full;
    {
        std::vector<std::string> cards;
        for (size_t i = 0; i < kLhmMaximumTemperatures; ++i) {
            auto card = "/gpu-nvidia/" + std::to_string(i);
            cards.push_back(LhmHardware(longest, card, {LhmSensor(card + "/temperature/0", longest, "48.0" + longest)}));
        }
        full = LhmDocument(cards);
    }
    Check(full.size() < kLhmMaximumResponseBytes, "the reference answer fits the size limit");
    size_t most = 0; double slowest = 0;
    for (const auto& document : {LhmExpensiveMachine(), full})
        for (const auto& request : {LhmFor(L"NVIDIA GeForce RTX 4070"), LhmFor(L"", L"no such sensor", L"no such sensor")}) {
            auto [bytes, milliseconds] = measure(document, request);
            most = std::max(most, bytes); slowest = std::max(slowest, milliseconds);
        }
    std::cout << "      costliest LibreHardwareMonitor answer: " << most / 1048576 << " MiB allocated in total, " << slowest << " ms\n";
    Check(most < 64 * 1048576, "an answer costs memory in proportion to its size");
    Check(slowest < 500, "an answer is processed in a fraction of a second");
}

void LhmHttpAnswers() {
    using std::string;
    struct Outcome { bool valid; int status; string body; };
    // Feeding any split of the same bytes must give the same answer.
    auto decode = [](const string& bytes, size_t step, bool closes = true) {
        LhmHttpDecoder decoder;
        for (size_t i = 0; i < bytes.size() && !decoder.Complete(); i += step)
            if (!decoder.Feed(std::string_view(bytes).substr(i, step))) return Outcome{false, 0, {}};
        bool valid = decoder.Complete() || (closes && decoder.Close());
        return Outcome{valid, valid ? decoder.Status() : 0, valid ? decoder.Body() : string()};
    };
    auto accepts = [&](const string& bytes, int status, const string& body) {
        for (size_t step : {size_t{1}, size_t{2}, size_t{7}, bytes.size()}) {
            auto outcome = decode(bytes, step);
            if (!outcome.valid || outcome.status != status || outcome.body != body) return false;
        }
        return true;
    };
    auto refuses = [&](const string& bytes) {
        for (size_t step : {size_t{1}, size_t{3}, bytes.size()}) if (decode(bytes, step).valid) return false;
        return true;
    };
    Check(accepts("HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nhello", 200, "hello") &&
              accepts("HTTP/1.1 200\r\ncontent-LENGTH:5 \r\nX: y\r\n\r\nhello trailing", 200, "hello"),
          "Content-Length bodies, with header names in any case");
    Check(accepts("HTTP/1.1 200 OK\r\nTRANSFER-encoding: Chunked\r\n\r\n3\r\nhel\r\nA;x=1\r\nlo there..\r\n0\r\nT: v\r\n\r\n", 200, "hello there.."),
          "chunked bodies with extensions and trailers");
    Check(accepts("HTTP/1.0 200 OK\r\n\r\nhello", 200, "hello"), "a body that ends with the connection");
    Check(accepts("HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n", 200, ""), "an empty body");
    for (int status : {204, 301, 302, 401, 403, 404, 500, 503})
        Check(accepts("HTTP/1.1 " + std::to_string(status) + " X\r\nLocation: http://example.invalid/\r\nContent-Length: 9999\r\n\r\n", status, ""),
              "any other status is final without its body");
    for (const char* bytes : {"HTTP/1.1 200 OK\r\nContent-Length: 6\r\n\r\nhello", "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nhel",
                              "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nhello\r\n", "HTTP/1.1 200 OK\r\nContent-Le",
                              "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nhelloXX0\r\n\r\n", "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\nzz\r\n",
                              "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n-1\r\n", "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\nFFFFFFFFFFFFFFFFFF\r\n",
                              "HTTP/1.1 200 OK\r\nTransfer-Encoding: gzip, chunked\r\n\r\n0\r\n\r\n", "HTTP/1.1 200 OK\r\nContent-Encoding: gzip\r\nContent-Length: 1\r\n\r\nx",
                              "HTTP/1.1 200 OK\r\nContent-Length: -5\r\n\r\nhello", "HTTP/1.1 200 OK\r\nContent-Length: 5x\r\n\r\nhello", "HTTP/1.1 200 OK\r\nContent-Length: 99999999999999999999999\r\n\r\nhello",
                              "HTTP/1.1 200 OK\r\nContent-Length: 5\r\nContent-Length: 4\r\n\r\nhello", "HTTP/1.1 200 OK\r\nbroken\r\n\r\nhello",
                              "HTTP/2 200\r\n\r\n", "SSH-2.0-OpenSSH_9.5\r\n\r\n", "HTTP/1.1 2x0 OK\r\n\r\n", "HTTP/1.1 2000 OK\r\n\r\n", "", "garbage"})
        Check(refuses(bytes), "a truncated or malformed answer is refused");
    Check(refuses("HTTP/1.1 200 OK\r\nContent-Length: " + std::to_string(kLhmMaximumResponseBytes + 1) + "\r\n\r\n"), "an oversized body is refused before it is read");
    Check(refuses("HTTP/1.1 200 OK\r\nX: " + string(64 * 1024, 'x')), "an endless header is refused");
    LhmHttpDecoder endless;
    Check(endless.Feed("HTTP/1.1 200 OK\r\n\r\n"), "headers of an unbounded body");
    size_t fed = 0; string block(64 * 1024, 'x');
    while (fed <= 2 * kLhmMaximumResponseBytes && endless.Feed(block)) fed += block.size();
    Check(fed <= kLhmMaximumResponseBytes && endless.Body().size() <= kLhmMaximumResponseBytes, "an unbounded body stops at the limit");
}

// One loopback server on an ephemeral port. Each connection runs the script
// after the request headers have arrived.
class LoopbackServer {
  public:
    using Script = std::function<void(LoopbackServer&, SOCKET)>;
    explicit LoopbackServer(Script script, bool readRequest = true) : script_(std::move(script)), readRequest_(readRequest) {
        WSADATA data; WSAStartup(MAKEWORD(2, 2), &data);
        listener_ = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        sockaddr_in address{}; address.sin_family = AF_INET; address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        int length = sizeof(address);
        Check(listener_ != INVALID_SOCKET && bind(listener_, reinterpret_cast<sockaddr*>(&address), length) == 0 &&
                  listen(listener_, 8) == 0 && getsockname(listener_, reinterpret_cast<sockaddr*>(&address), &length) == 0,
              "the test server listens on an ephemeral loopback port");
        port_ = ntohs(address.sin_port);
        thread_ = std::thread([this] { Run(); });
    }
    ~LoopbackServer() {
        stopping = true;
        closesocket(listener_);
        thread_.join();
        WSACleanup();
    }
    int Port() const { return port_; }
    std::vector<std::string> Requests() { std::lock_guard lock(mutex_); return requests_; }
    static bool Send(SOCKET client, std::string_view bytes) {
        while (!bytes.empty()) {
            int sent = send(client, bytes.data(), static_cast<int>(std::min<size_t>(bytes.size(), 65536)), 0);
            if (sent <= 0) return false;
            bytes.remove_prefix(sent);
        }
        return true;
    }
    // Keeps the connection open without sending until the client goes away.
    void Hold(SOCKET client) {
        while (!stopping) {
            fd_set readable; FD_ZERO(&readable); FD_SET(client, &readable);
            timeval wait{0, 10000}; char byte;
            if (select(0, &readable, nullptr, nullptr, &wait) > 0 && recv(client, &byte, 1, 0) <= 0) return;
        }
    }
    std::atomic<bool> stopping{false};
    std::atomic<int> connections{0};

  private:
    void Run() {
        testThread = true;
        while (!stopping) {
            SOCKET client = accept(listener_, nullptr, nullptr);
            if (client == INVALID_SOCKET) return;
            ++connections;
            std::string request; char buffer[1024];
            while (readRequest_ && request.find("\r\n\r\n") == std::string::npos) {
                int received = recv(client, buffer, sizeof(buffer), 0);
                if (received <= 0) break;
                request.append(buffer, received);
            }
            { std::lock_guard lock(mutex_); requests_.push_back(request); }
            script_(*this, client);
            closesocket(client);
        }
    }
    Script script_;
    bool readRequest_;
    SOCKET listener_ = INVALID_SOCKET;
    int port_ = 0;
    std::mutex mutex_;
    std::vector<std::string> requests_;
    std::thread thread_;
};
int ClosedLoopbackPort() {
    LoopbackServer server([](LoopbackServer&, SOCKET) {});
    return server.Port();
}
LoopbackServer::Script Answers(std::string bytes) {
    return [bytes = std::move(bytes)](LoopbackServer&, SOCKET client) { LoopbackServer::Send(client, bytes); };
}
std::string HttpOk(const std::string& body) {
    return "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
}
std::string LhmMachine(const std::string& cpu = "58.0", const std::string& gpu = "44.0") {
    const std::string c = std::string(" ") + kDegree + "C";
    return LhmDocument({LhmHardware("AMD Ryzen 9 5900X", "/amdcpu/0", {LhmSensor("/amdcpu/0/temperature/2", "Core (Tctl/Tdie)", cpu + c)}),
                        LhmHardware("Test GPU", "/gpu-amd/0", {LhmSensor("/gpu-amd/0/temperature/0", "GPU Core", gpu + c)})});
}
double Milliseconds(SampleTime since) {
    return std::chrono::duration<double, std::milli>(SampleTime::clock::now() - since).count();
}
bool WaitUntil(const std::function<bool()>& condition, int milliseconds = 5000) {
    for (auto start = SampleTime::clock::now(); Milliseconds(start) < milliseconds; Sleep(5))
        if (condition()) return true;
    return condition();
}
// Generous next to the few milliseconds a stop takes, and far below every
// network time limit, so passing means that the wait itself was interrupted.
constexpr double kPromptMilliseconds = 500;

const LoopbackServer::Script kSilent = [](LoopbackServer& server, SOCKET client) { server.Hold(client); };
const LoopbackServer::Script kDripping = [](LoopbackServer& server, SOCKET client) {
    LoopbackServer::Send(client, "HTTP/1.1 200 OK\r\nContent-Length: 100000\r\n\r\n");
    while (!server.stopping && LoopbackServer::Send(client, " ")) Sleep(10);
};
const LoopbackServer::Script kDrippingHeader = [](LoopbackServer& server, SOCKET client) {
    LoopbackServer::Send(client, "HTTP/1.1 200 OK\r\nX: ");
    while (!server.stopping && LoopbackServer::Send(client, "x")) Sleep(10);
};
const LoopbackServer::Script kFlooding = [](LoopbackServer& server, SOCKET client) {
    LoopbackServer::Send(client, "HTTP/1.1 200 OK\r\n\r\n");
    std::string block(65536, ' ');
    while (!server.stopping && LoopbackServer::Send(client, block)) {}
};

void LhmSockets() {
    WSADATA data; WSAStartup(MAKEWORD(2, 2), &data);
    fake::socketsAllowed = true;
    HANDLE cancel = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    using namespace std::chrono_literals;
    auto fetch = [&](int port, std::chrono::milliseconds limit = 3000ms) { return FetchLhmData(port, limit, cancel); };
    auto answer = [&](LoopbackServer::Script script) { LoopbackServer server(std::move(script)); return fetch(server.Port()); };

    std::string body = LhmMachine();
    {
        LoopbackServer server(Answers(HttpOk(body)));
        auto response = fetch(server.Port());
        Check(response.status == LhmStatus::Connected && response.body == body, "a complete answer is returned");
        auto request = server.Requests().at(0), lower = request;
        std::transform(lower.begin(), lower.end(), lower.begin(), [](char ch) { return static_cast<char>(std::tolower(static_cast<unsigned char>(ch))); });
        Check(request.starts_with("GET /data.json HTTP/1.1\r\n") && request.ends_with("\r\n\r\n") &&
                  request.find("Host: 127.0.0.1:" + std::to_string(server.Port()) + "\r\n") != std::string::npos &&
                  lower.find("connection: close\r\n") != std::string::npos,
              "the request names the loopback host and closes the connection");
        for (const char* header : {"authorization", "accept-encoding", "cookie", "user-agent", "referer"})
            Check(lower.find(header) == std::string::npos, "the request carries no credentials and no optional information");
    }
    std::string chunked = "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n";
    for (size_t i = 0; i < body.size(); i += 100) {
        auto part = body.substr(i, 100); char size[16]; sprintf_s(size, "%zx\r\n", part.size());
        chunked += size + part + "\r\n";
    }
    Check(answer(Answers(chunked + "0\r\n\r\n")).body == body, "a chunked answer is joined");
    std::string large = body + std::string(3 * 1024 * 1024, ' ');
    Check(answer(Answers(HttpOk(large))).body == large, "a large answer below the limit is complete");

    // A challenge must end the exchange: one connection, one request.
    for (const char* offer : {"NTLM", "Negotiate", "Basic realm=\"LibreHardwareMonitor\""}) {
        LoopbackServer server(Answers("HTTP/1.1 401 Unauthorized\r\nWWW-Authenticate: " + std::string(offer) + "\r\nContent-Length: 0\r\n\r\n"));
        Check(fetch(server.Port()).status == LhmStatus::AuthenticationRequired, "an authentication request is reported");
        Sleep(50);
        Check(server.connections == 1 && server.Requests().size() == 1, "credentials are never sent");
    }
    {
        LoopbackServer elsewhere(Answers(HttpOk(body)));
        auto redirected = answer(Answers("HTTP/1.1 302 Found\r\nLocation: http://127.0.0.1:" + std::to_string(elsewhere.Port()) + "/data.json\r\nContent-Length: 0\r\n\r\n"));
        Check(redirected.status == LhmStatus::UnexpectedStatus && redirected.httpStatus == 302, "a redirect is reported");
        Sleep(50);
        Check(elsewhere.connections == 0, "a redirect is never followed");
    }
    Check(answer(Answers("HTTP/1.1 403 Forbidden\r\n\r\n")).httpStatus == 403 && answer(Answers("HTTP/1.1 503 Busy\r\n\r\n")).httpStatus == 503,
          "other statuses are reported");
    Check(answer(Answers(HttpOk(body).substr(0, 300))).status == LhmStatus::InvalidResponse, "a truncated answer is refused");
    Check(answer(Answers("garbage\r\n\r\n")).status == LhmStatus::InvalidResponse && answer(Answers("")).status == LhmStatus::InvalidResponse,
          "an answer that is not HTTP is refused");
    Check(answer(Answers("HTTP/1.1 200 OK\r\nContent-Length: 900000000\r\n\r\n")).status == LhmStatus::InvalidResponse, "a declared oversized answer is refused");
    Check(answer(kFlooding).status == LhmStatus::InvalidResponse, "an endless answer stops at the size limit");

    auto start = SampleTime::clock::now();
    Check(fetch(ClosedLoopbackPort()).status == LhmStatus::Unreachable && Milliseconds(start) < 3500, "a closed port is unreachable within the limit");
    for (const auto& script : {kSilent, kDripping, kDrippingHeader}) {
        LoopbackServer server(script);
        start = SampleTime::clock::now();
        auto status = fetch(server.Port(), 400ms).status;
        double elapsed = Milliseconds(start);
        Check(status == LhmStatus::TimedOut && elapsed > 350 && elapsed < 400 + kPromptMilliseconds, "one time limit covers the whole exchange");
    }

    // Cancellation, 100 ms into every kind of wait.
    int closed = ClosedLoopbackPort();
    for (int kind = 0; kind < 4; ++kind) {
        std::optional<LoopbackServer> server;
        if (kind) server.emplace(kind == 1 ? kSilent : kind == 2 ? kDripping : kDrippingHeader);
        SampleTime cancelled{};
        std::thread canceller([&] { Sleep(100); cancelled = SampleTime::clock::now(); SetEvent(cancel); });
        auto status = fetch(server ? server->Port() : closed).status;
        double delay = Milliseconds(cancelled);
        canceller.join();
        Check(status == LhmStatus::Cancelled && delay < kPromptMilliseconds, "a cancelled request returns at once");
    }
    SetEvent(cancel);
    Check(answer(kFlooding).status == LhmStatus::Cancelled, "a server that never pauses cannot hide a cancellation");
    CloseHandle(cancel);
    fake::socketsAllowed = false;
    WSACleanup();
}

void LhmWorkerLifecycle() {
    TemperatureBench bench;
    ModSettings settings;
    settings.temperatureSource = TemperatureSource::LibreHardwareMonitor;
    auto logged = [](const wchar_t* text) {
        std::lock_guard lock(fake::retryMutex);
        return std::count_if(fake::logLines.begin(), fake::logLines.end(),
                             [&](const std::wstring& line) { return line.find(text) != std::wstring::npos; });
    };
    double slowest = 0;
    auto sample = [&] {
        auto start = SampleTime::clock::now();
        auto snapshot = Temperatures(settings);
        slowest = std::max(slowest, Milliseconds(start));
        return snapshot;
    };
    auto stop = [] {
        auto start = SampleTime::clock::now();
        StopLhmWorker();
        double elapsed = Milliseconds(start);
        Check(!g_lhm.thread && !g_lhm.wakeEvent && !g_lhm.reading, "a stop releases everything");
        return elapsed;
    };

    // The default source never asks, even with every temperature missing and
    // the program running: no thread and no connection.
    fake::socketsAllowed = true; fake::socketsOpened = 0;
    {
        LoopbackServer server(Answers(HttpOk(LhmMachine())));
        ModSettings automatic;
        automatic.lhmPort = server.Port();
        Check(automatic.temperatureSource == TemperatureSource::Auto, "Automatic is the default source");
        PrepareTemperatures(automatic);
        for (int i = 0; i < 5; ++i) { Check(!Temperatures(automatic).cpuTemp, "Automatic has no temperature here"); Sleep(20); }
        Check(!g_lhm.thread && fake::socketsOpened == 0 && server.connections == 0, "Automatic never connects to LibreHardwareMonitor");
    }

    int port = 0;
    auto useServer = [&](int newPort) { port = newPort; settings.lhmPort = port; };
    {
        LoopbackServer server(Answers(HttpOk(LhmMachine())));
        useServer(server.Port());
        Check(!sample().cpuTemp, "the first sample does not wait for the network");
        Check(WaitUntil([&] { return sample().cpuTemp == 58; }), "the reading arrives with a later sample");
        auto snapshot = sample();
        Check(server.connections == 1, "one request supplies the first readings");
        Check(snapshot.gpuTemp == 44 && snapshot.cpuTempProvider == TemperatureProvider::LibreHardwareMonitor &&
                  snapshot.gpuTempProvider == TemperatureProvider::LibreHardwareMonitor,
              "CPU and GPU temperatures come from LibreHardwareMonitor");
        Check(WaitUntil([&] { sample(); return server.connections >= 3; }), "the reading is refreshed");
        Check(logged(L"LibreHardwareMonitor") == 1, "a steady connection is logged once");

        // Old readings expire even though the thread still holds one.
        {
            std::lock_guard lock(g_lhm.mutex);
            g_lhm.reading->capturedAt = SampleTime::clock::now() - std::chrono::seconds(6);
        }
        Check(!sample().cpuTemp || Milliseconds(g_lhm.reading->capturedAt) < 5000, "an old reading is never shown");

        // A change that does not concern the client keeps the shown value.
        WaitUntil([&] { return sample().cpuTemp == 58; });
        RetireLhmWorker();
        Check(sample().cpuTemp == 58, "changing another setting does not blank the temperature");
        int before = server.connections;
        Check(WaitUntil([&] { sample(); return server.connections > before; }), "the thread returns after a settings change");
        settings.cpuTempSensor = L"no such sensor";
        auto filtered = sample();
        Check(!filtered.cpuTemp && filtered.gpuTemp == 44, "a new CPU filter drops only the CPU reading");
        settings.cpuTempSensor.clear();
        Check(WaitUntil([&] { return sample().cpuTemp == 58; }), "the CPU reading returns with the filter removed");

        // Without demand the thread leaves by itself and the next demand starts it.
        {
            std::lock_guard lock(g_lhm.mutex);
            g_lhm.lastDemand = SampleTime::clock::now() - std::chrono::seconds(60);
        }
        SetEvent(g_lhm.wakeEvent);
        Check(WaitForSingleObject(g_lhm.thread->native_handle(), 3000) == WAIT_OBJECT_0, "an unneeded thread ends by itself");
        before = server.connections;
        Check(WaitUntil([&] { sample(); return server.connections > before; }), "new demand starts it again");
        Check(stop() < kPromptMilliseconds, "a stop between requests is immediate");
        fake::logLines.clear();
    }

    struct Case { const char* name; LoopbackServer::Script script; const wchar_t* log; };
    const Case cases[] = {
        {"silent", kSilent, nullptr},
        {"dripping", kDripping, nullptr},
        {"dripping header", kDrippingHeader, nullptr},
        {"authentication", Answers("HTTP/1.1 401 Unauthorized\r\nWWW-Authenticate: NTLM\r\n\r\n"), L"authentication"},
        {"redirect", Answers("HTTP/1.1 302 Found\r\nLocation: http://127.0.0.1/\r\n\r\n"), L"302"},
        {"not JSON", Answers(HttpOk("<html></html>")), L"not"},
        {"another address", Answers("HTTP/1.1 400 Bad Request\r\nConnection: close\r\n\r\n<h2>Bad Request - Invalid Hostname</h2>"), L"choose 0.0.0.0"},
        {"no sensors", Answers(HttpOk(LhmDocument({}))), L"PawnIO driver"},
    };
    for (const auto& item : cases) {
        LoopbackServer server(item.script);
        useServer(server.Port());
        sample();
        Check(WaitUntil([&] { return server.Requests().size() == 1; }), "the client connects");
        if (item.log) Check(WaitUntil([&] { return logged(item.log) == 1; }), "the reason is written to the log");
        for (int i = 0; i < 20; ++i) { Check(!sample().cpuTemp, "a failing server supplies nothing"); Sleep(5); }
        Check(server.connections == 1, "a failing server is not asked again at once");
        double elapsed = stop();
        if (elapsed >= kPromptMilliseconds) std::cerr << item.name << ": stop took " << elapsed << " ms\n";
        Check(elapsed < kPromptMilliseconds, "a stop is prompt in every state");
        fake::logLines.clear();
    }

    // The log names the reason for exactly those temperatures that are missing.
    {
        const std::string c = std::string(" ") + kDegree + "C", nvidia = "NVIDIA GeForce RTX 4070";
        auto processor = LhmHardware("CPU", "/amdcpu/0", {LhmSensor("/amdcpu/0/temperature/2", "Core (Tctl/Tdie)", "58.0" + c)});
        auto card = [&](int index, const std::string& name) {
            auto id = "/gpu-nvidia/" + std::to_string(index);
            return LhmHardware(name, id, {LhmSensor(id + "/temperature/0", "GPU Core", "44.0" + c)});
        };
        const wchar_t *noCpu = L"no CPU temperature", *noGpu = L"no GPU temperature", *several = L"several graphics cards match";
        auto explains = [&](const std::vector<std::string>& hardware, std::initializer_list<const wchar_t*> expected) {
            LoopbackServer server(Answers(HttpOk(LhmDocument(hardware))));
            useServer(server.Port());
            fake::logLines.clear();
            sample();
            bool matches = WaitUntil([&] { return logged(L"LibreHardwareMonitor answers") == 1; });
            for (auto text : {noCpu, noGpu, several})
                matches = matches && logged(text) == std::count(expected.begin(), expected.end(), text);
            stop();
            return matches;
        };
        Check(explains({processor, card(0, "Test GPU")}, {}), "nothing is explained when nothing is missing");
        Check(explains({processor, card(0, nvidia)}, {noGpu}) && logged(L"no GPU temperature for Test GPU, check") == 1,
              "a missing GPU temperature names the adapter that was looked for");
        Check(explains({card(0, "Test GPU")}, {noCpu}), "a missing CPU temperature alone is explained alone");
        Check(explains({card(0, "Test GPU"), card(1, "Test GPU")}, {noCpu, several}), "two equal cards are explained as such");
        settings.gpuTempSensor = L"no such sensor";
        Check(explains({processor, card(0, "Test GPU")}, {noGpu}), "a filter without a match is explained");
        settings.gpuTempSensor.clear();
        fake::logLines.clear();
    }

    // A stop while a costly answer is being processed.
    {
        LoopbackServer server(Answers(HttpOk(LhmExpensiveMachine())));
        useServer(server.Port());
        for (int i = 0; i < 5; ++i) {
            int before = server.connections;
            sample();
            Check(WaitUntil([&] { return server.connections > before; }), "the client asks for the costly answer");
            Sleep(i * 3);
            Check(stop() < kPromptMilliseconds, "a stop does not wait for a costly answer");
        }
        fake::logLines.clear();
    }

    // The first retry follows after two seconds and the next one after four more.
    {
        LoopbackServer server(Answers("HTTP/1.1 503 Busy\r\n\r\n"));
        useServer(server.Port());
        auto start = SampleTime::clock::now();
        while (Milliseconds(start) < 5000) { sample(); Sleep(20); }
        Check(server.connections == 2 && logged(L"503") == 1, "retries back off and repeat nothing in the log");
        Check(stop() < kPromptMilliseconds, "a stop during the pause is prompt");
        fake::logLines.clear();
    }

    // Running out of memory is a failed attempt like any other, whether the
    // answer or the request itself no longer fits.
    for (size_t limit : {size_t{100000}, size_t{0}}) {
        LoopbackServer server(Answers(HttpOk(LhmExpensiveMachine())));
        useServer(server.Port());
        settings.cpuTempSensor = L"a filter that is too long for the small string buffer";
        largestAllocation = limit;
        auto start = SampleTime::clock::now();
        while (Milliseconds(start) < 3500) { Check(!sample().cpuTemp, "a failed request supplies nothing"); Sleep(20); }
        Check(server.connections == (limit ? 2 : 0), "requests that run out of memory back off");
        Check(logged(L"LibreHardwareMonitor") == 1 && logged(L"lack of memory") == 1, "running out of memory is logged once");
        largestAllocation = SIZE_MAX;
        settings.cpuTempSensor.clear();
        useServer(server.Port());
        Check(WaitUntil([&] { return sample().cpuTemp == 58; }), "a new request works once there is memory");
        Check(stop() < kPromptMilliseconds, "a stop after failed requests is prompt");
        fake::logLines.clear();
    }

    // Nothing listens: the reason appears once, and a stop works during the
    // connection attempt too.
    useServer(ClosedLoopbackPort());
    sample(); Sleep(50);
    Check(stop() < kPromptMilliseconds, "a stop during a connection attempt is prompt");
    fake::socketsOpened = 0;
    auto start = SampleTime::clock::now();
    while (Milliseconds(start) < 4000) { sample(); Sleep(20); }
    Check(fake::socketsOpened >= 1 && fake::socketsOpened <= 2, "a closed port is not probed constantly");
    Check(logged(L"LibreHardwareMonitor") == 1, "an unreachable port is logged once");
    stop();
    Check(LhmRetryDelay(1) == std::chrono::seconds(2) && LhmRetryDelay(2) == std::chrono::seconds(4) &&
              LhmRetryDelay(5) == std::chrono::seconds(30) && LhmRetryDelay(1000) == std::chrono::seconds(30),
          "the pause doubles up to half a minute");

    // The real metrics thread: the first sample already has a reading, also
    // after a settings change, and no reading is an interval old.
    {
        LoopbackServer server(Answers(HttpOk(LhmMachine())));
        fake::logLines.clear();
        auto previous = CurrentSettings();
        auto live = std::make_shared<ModSettings>();
        live->temperatureSource = TemperatureSource::LibreHardwareMonitor;
        live->lhmPort = server.Port();
        live->updateInterval = 3;
        { std::lock_guard lock(g_settingsMutex); g_settings = live; }
        uint64_t sequence = 0;
        auto next = [&] {
            MetricsSnapshot latest;
            std::vector<MetricsSnapshot> samples;
            uint64_t last = sequence;
            Check(WaitUntil([&] { samples.clear(); return GetMetricsSince(last, latest, sequence, samples) && !samples.empty(); }), "the next sample arrives");
            return samples.front();
        };
        auto readingAge = [&](const MetricsSnapshot& shown) {
            std::lock_guard lock(g_lhm.mutex);
            return std::chrono::duration<double>(shown.capturedAt - g_lhm.reading->capturedAt).count();
        };
        Check(StartMetricsWorker(), "the metrics thread starts");
        Check(next().cpuTemp == 58, "the first sample already has the temperature");
        auto second = next();
        Check(second.cpuTemp == 58 && readingAge(second) > 0 && readingAge(second) < 1, "a sample shows a reading taken just before it");
        int before = server.connections;
        Check(before <= 3, "requests follow the samples");
        auto filtered = std::make_shared<ModSettings>(*live);
        filtered->cpuTempSensor = L"tctl";
        { std::lock_guard lock(g_settingsMutex); g_settings = filtered; }
        WakeMetricsWorker();
        Check(WaitUntil([&] { return server.connections > before; }, 1000), "a settings change asks at once, not at the next sample");
        auto changed = next();
        Check(changed.cpuTemp == 58 && readingAge(changed) < 1, "the first sample after a settings change has the temperature");
        Check(logged(L"LibreHardwareMonitor answers") == 2, "one log line for each start");
        // Back to the default source: the requests end with the settings change.
        auto automatic = std::make_shared<ModSettings>(*live);
        automatic->temperatureSource = TemperatureSource::Auto;
        automatic->updateInterval = 1;
        { std::lock_guard lock(g_settingsMutex); g_settings = automatic; }
        WakeMetricsWorker();
        Sleep(300);
        before = server.connections;
        next(); next();
        Check(next().cpuTempProvider != TemperatureProvider::LibreHardwareMonitor && server.connections == before,
              "Automatic ends the requests to LibreHardwareMonitor");
        StopMetricsWorker();
        { std::lock_guard lock(g_settingsMutex); g_settings = previous; }
        CacheAdapter();
    }

    // The real metrics thread without memory for its own work: samples pause,
    // Explorer lives on, and samples return with the memory.
    {
        SetMapping({Sensor(1, "CPU"), Sensor(2, "Test GPU")}, {Reading(0, 101, "CPU Package", 72), Reading(1, 102, "GPU Temperature", 55)});
        fake::logLines.clear();
        auto published = [] {
            MetricsSnapshot latest; uint64_t sequence = 0; std::vector<MetricsSnapshot> samples;
            GetMetricsSince(0, latest, sequence, samples);
            return samples;
        };
        Check(StartMetricsWorker(), "the metrics thread starts");
        Check(WaitUntil([&] { return !published().empty(); }), "samples arrive");
        largestAllocation = 0;
        Check(WaitUntil([&] { return logged(L"sample skipped") == 1; }), "a skipped sample is logged");
        WakeMetricsWorker();  // A panel opens. This step needs no memory.
        Sleep(1500);
        auto during = published().size();
        Sleep(2500);
        Check(published().size() == during, "without memory no sample is published");
        Check(logged(L"sample skipped") == 1, "skipped samples are logged once");
        largestAllocation = SIZE_MAX;
        Check(WaitUntil([&] { auto now = published(); return now.size() > during && now.back().cpuTemp == 72; }), "samples return with the memory");
        largestAllocation = 0;
        Sleep(1200);
        auto unload = SampleTime::clock::now();
        StopMetricsWorker();
        Check(Milliseconds(unload) < kPromptMilliseconds && fake::held == 0, "unloading works without memory and leaves nothing held");
        largestAllocation = SIZE_MAX;
        fake::mapping.clear();
        CacheAdapter();
    }

    // The real metrics thread next to a server that never answers: samples keep
    // their one-second rhythm and the module can be unloaded in the middle.
    {
        LoopbackServer server(kSilent);
        auto previous = CurrentSettings();
        auto live = std::make_shared<ModSettings>();
        live->temperatureSource = TemperatureSource::LibreHardwareMonitor;
        live->lhmPort = server.Port();
        { std::lock_guard lock(g_settingsMutex); g_settings = live; }
        Check(StartMetricsWorker(), "the metrics thread starts");
        Sleep(3600);
        MetricsSnapshot latest; uint64_t sequence = 0; std::vector<MetricsSnapshot> samples;
        GetMetricsSince(0, latest, sequence, samples);
        Check(samples.size() >= 3 && server.connections >= 1, "samples continue while the server is silent");
        for (size_t i = 1; i < samples.size(); ++i) {
            auto gap = std::chrono::duration<double>(samples[i].capturedAt - samples[i - 1].capturedAt).count();
            // Only delays count: a wait that ends a clock tick early makes the
            // metrics thread sample twice around one deadline.
            Check(gap < 1.3, "a silent server leaves no gap in the graphs");
        }
        auto unload = SampleTime::clock::now();
        StopMetricsWorker();
        Check(Milliseconds(unload) < kPromptMilliseconds && !g_lhm.thread, "unloading does not wait for the server");
        { std::lock_guard lock(g_settingsMutex); g_settings = previous; }
        CacheAdapter();
    }

    if (slowest >= 100) std::cerr << "slowest sample " << slowest << " ms\n";
    Check(slowest < 100, "no sample ever waits for LibreHardwareMonitor");
    std::cout << "      slowest temperature sample next to LibreHardwareMonitor: " << slowest << " ms\n";
    fake::socketsAllowed = false;
}

// Every source value next to every program, then Automatic as they disappear.
void TemperatureSourceMatrix() {
    using enum TemperatureProvider;
    ResetNativeTemperature();
    TemperatureBench::Reset();
    fake::socketsAllowed = true;
    std::optional<LoopbackServer> server;
    server.emplace(Answers(HttpOk(LhmMachine())));
    ModSettings settings;
    settings.lhmPort = server->Port();
    auto publishHwInfo = [] {
        SetMapping({Sensor(1, "CPU"), Sensor(2, "Test GPU")}, {Reading(0, 101, "CPU Package", 72), Reading(1, 102, "GPU Temperature", 55)});
    };
    auto publishGadget = [] {
        fake::registry = {{L"Sensor0", L"CPU"}, {L"Label0", L"CPU Package"}, {L"ValueRaw0", L"71"}, {L"Value0", L"71 \u00B0C"},
                          {L"Sensor1", L"Test GPU"}, {L"Label1", L"GPU Temperature"}, {L"ValueRaw1", L"54"}, {L"Value1", L"54 \u00B0C"}};
        fake::TouchRegistry();
    };
    auto publishCoreTemp = [] { fake::namedMappings = {{L"CoreTempMappingObjectEx", CoreTempBlock(2, 1, {61, 63}).Bytes()}}; };
    struct Expected { TemperatureProvider cpu; std::optional<double> cpuTemp; TemperatureProvider gpu; std::optional<double> gpuTemp; };
    auto shows = [&](const Expected& expected) {
        auto matches = [&] {
            auto snapshot = CollectMetrics(settings);
            return snapshot.cpuTempProvider == expected.cpu && snapshot.cpuTemp == expected.cpuTemp &&
                   snapshot.gpuTempProvider == expected.gpu && snapshot.gpuTemp == expected.gpuTemp;
        };
        if (WaitUntil(matches) && matches()) return true;
        auto snapshot = CollectMetrics(settings);
        std::wcerr << L"CPU " << TemperatureProviderName(snapshot.cpuTempProvider) << L" " << snapshot.cpuTemp.value_or(-1)
                   << L", GPU " << TemperatureProviderName(snapshot.gpuTempProvider) << L" " << snapshot.gpuTemp.value_or(-1) << L"\n";
        return false;
    };
    publishHwInfo(); publishGadget(); publishCoreTemp();
    using Source = TemperatureSource;
    const std::pair<const wchar_t*, Expected> sources[] = {
        {L"auto", {HwInfoSharedMemory, 72, HwInfoSharedMemory, 55}},
        {L"hwinfoAuto", {HwInfoSharedMemory, 72, HwInfoSharedMemory, 55}},
        {L"sharedMemory", {HwInfoSharedMemory, 72, HwInfoSharedMemory, 55}},
        {L"gadgetRegistry", {HwInfoGadgetRegistry, 71, HwInfoGadgetRegistry, 54}},
        {L"libreHardwareMonitor", {LibreHardwareMonitor, 58, LibreHardwareMonitor, 44}},
        {L"coreTemp", {CoreTempSharedMemory, 63, None, {}}},
        {L"windowsNative", {WindowsThermalZones, 50, WindowsD3dkmt, 53.5}},
        {L"disabled", {None, {}, None, {}}},
    };
    for (const auto& [key, expected] : sources) {
        settings.temperatureSource = ParseTemperatureSource(key);
        StopLhmWorker();
        g_nextCpuPdhCounterRetry = {};  // As the metrics thread does on a settings change.
        EnsureCpuPdhQuery(settings);
        fake::socketsOpened = 0; fake::openedMappings.clear();
        Check(shows(expected), "each source shows its own readings");
        bool usesLhm = settings.temperatureSource == Source::LibreHardwareMonitor;
        Check((fake::socketsOpened > 0) == usesLhm && g_lhm.thread.has_value() == usesLhm, "only its own source connects to LibreHardwareMonitor");
        Check(OpenedCoreTemp() == (settings.temperatureSource == Source::CoreTemp), "only its own source reads Core Temp");
    }
    Check(ParseTemperatureSource(L"") == Source::Auto && ParseTemperatureSource(L"unknown") == Source::Auto, "an unknown source means Automatic");

    // Nothing but the chosen program is ever used in its place.
    fake::mapping.clear(); fake::registry.clear(); fake::namedMappings.clear();
    kmtQueryStatus = kStatusNotSupported;
    settings.windowsThermalZoneFilter = L"no such zone";
    for (auto source : {Source::HwInfoAuto, Source::SharedMemory, Source::GadgetRegistry, Source::CoreTemp, Source::WindowsNative}) {
        // Only the chosen program is missing; every other one would answer.
        fake::mapping.clear(); fake::registry.clear(); fake::namedMappings.clear();
        if (source != Source::CoreTemp) publishCoreTemp();
        if (source != Source::HwInfoAuto && source != Source::GadgetRegistry) publishGadget();
        if (source != Source::HwInfoAuto && source != Source::SharedMemory) publishHwInfo();
        settings.temperatureSource = source;
        StopLhmWorker();
        g_gpuTemperatureRetry = {};
        fake::socketsOpened = 0; fake::openedMappings.clear();
        for (int i = 0; i < 3; ++i) {
            auto snapshot = CollectMetrics(settings);
            Check(!snapshot.cpuTemp && !snapshot.gpuTemp, "an explicit source without its program stays empty");
        }
        Check(fake::socketsOpened == 0 && !g_lhm.thread, "an explicit source never turns to LibreHardwareMonitor");
        Check(OpenedCoreTemp() == (source == Source::CoreTemp), "an explicit source never turns to Core Temp");
    }
    fake::mapping.clear(); fake::registry.clear(); fake::namedMappings.clear();
    kmtQueryStatus = 0; g_gpuTemperatureRetry = {};
    settings.windowsThermalZoneFilter.clear();

    settings.temperatureSource = Source::Auto;
    g_nextCpuPdhCounterRetry = {};
    EnsureCpuPdhQuery(settings);
    publishCoreTemp(); publishGadget();
    Check(shows({HwInfoGadgetRegistry, 71, HwInfoGadgetRegistry, 54}), "Automatic: HWiNFO Gadget after Shared Memory");
    fake::registry.erase(L"Sensor1");
    StopLhmWorker(); fake::socketsOpened = 0;
    Check(shows({HwInfoGadgetRegistry, 71, WindowsD3dkmt, 53.5}) && fake::socketsOpened == 0 && !g_lhm.thread,
          "Automatic: Windows supplies a missing GPU temperature without any connection");
    fake::registry.clear();
    Check(shows({CoreTempSharedMemory, 63, WindowsD3dkmt, 53.5}), "Automatic: Core Temp supplies the CPU, Windows the GPU");
    kmtQueryStatus = kStatusNotSupported; g_gpuTemperatureRetry = {};
    Check(shows({CoreTempSharedMemory, 63, None, {}}), "Automatic: a card Windows cannot read stays without a temperature");
    fake::namedMappings.clear();
    Check(shows({WindowsThermalZones, 50, None, {}}), "Automatic: thermal zones come last");
    Check(fake::socketsOpened == 0 && !g_lhm.thread, "Automatic never asks the running LibreHardwareMonitor");
    server.reset();
    publishHwInfo(); g_hwInfoSharedMemoryCache = {};
    Check(shows({HwInfoSharedMemory, 72, HwInfoSharedMemory, 55}), "Automatic: HWiNFO takes over again");

    Check(ParseLhmPort(8085) == 8085 && ParseLhmPort(1) == 1 && ParseLhmPort(65535) == 65535, "every real port is accepted");
    for (int invalid : {0, -1, 65536, std::numeric_limits<int>::min(), std::numeric_limits<int>::max()})
        Check(ParseLhmPort(invalid) == 8085, "an impossible port means the default");
    fake::socketsAllowed = false;
    TemperatureBench::Reset();
    g_d3dkmtEnumAdapters2 = nullptr;
    g_d3dkmtOpenAdapterFromLuid = nullptr;
    g_d3dkmtCloseAdapter = nullptr;
    g_d3dkmtQueryAdapterInfo = nullptr;
}
