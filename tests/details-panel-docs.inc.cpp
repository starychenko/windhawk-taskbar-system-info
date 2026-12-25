// The pictures and the recording of the details panel in the README. The panel
// and the widget are the real ones; the apps and their loads are made up.
#include <fstream>

struct Picture {
    int width = 0, height = 0;
    std::vector<uint32_t> pixels;  // Premultiplied BGRA.
    Picture() = default;
    Picture(int w, int h, uint32_t color) : width(w), height(h), pixels(size_t(w) * h, color) {}
};
Picture TakePicture(FrameworkElement element) {
    Windows::UI::Xaml::Media::Imaging::RenderTargetBitmap bitmap;
    Finish(bitmap.RenderAsync(element));
    Picture result(bitmap.PixelWidth(), bitmap.PixelHeight(), 0);
    auto buffer = Finish(bitmap.GetPixelsAsync());
    PanelCheck(buffer.Length() == result.pixels.size() * 4 && buffer.Length(), "an empty picture");
    std::memcpy(result.pixels.data(), buffer.data(), buffer.Length());
    return result;
}
// Enlarges the content, not a finished bitmap: its text and lines stay sharp.
// The scale is in pixels, whatever the scale of the display is.
// Only while the action runs, because the panel measures itself in its own size.
template <class Action>
void Enlarged(FrameworkElement box, FrameworkElement content, double scale, Action action) {
    scale /= box.XamlRoot().RasterizationScale();
    std::vector<std::pair<FrameworkElement, Size>> limits;
    for (DependencyObject at = box; at; at = VisualTreeHelper::GetParent(at)) {
        auto parent = at.try_as<FrameworkElement>();
        if (!parent) continue;
        limits.emplace_back(parent, Size{float(parent.MaxWidth()), float(parent.MaxHeight())});
        parent.MaxWidth(std::numeric_limits<double>::infinity());
        parent.MaxHeight(std::numeric_limits<double>::infinity());
    }
    double width = box.Width(), height = box.Height();
    auto across = content.HorizontalAlignment();
    auto down = content.VerticalAlignment();
    auto size = Size{float(box.ActualWidth()), float(box.ActualHeight())};
    content.HorizontalAlignment(HorizontalAlignment::Left);
    content.VerticalAlignment(VerticalAlignment::Top);
    ScaleTransform transform;
    transform.ScaleX(scale); transform.ScaleY(scale);
    content.RenderTransform(transform);
    box.Width(size.Width * scale); box.Height(size.Height * scale);
    box.UpdateLayout();
    action();
    content.RenderTransform(nullptr);
    content.HorizontalAlignment(across); content.VerticalAlignment(down);
    box.Width(width); box.Height(height);
    for (auto& [parent, limit] : limits) { parent.MaxWidth(limit.Width); parent.MaxHeight(limit.Height); }
    box.UpdateLayout();
}
// The panel with its solid fallback color, because a bitmap has no acrylic.
// Enlarged rounded shapes leave stray pixels, so the corners are cut afterwards.
Picture TakePanelPicture(WidgetPanel& p, double scale) {
    auto presenter = VisualTreeHelper::GetParent(p.content).as<ContentPresenter>();
    auto material = p.content.Resources().Lookup(box_value(L"Material")).as<AcrylicBrush>();
    presenter.Background(SolidColorBrush(material.FallbackColor()));
    presenter.CornerRadius({});
    auto apps = p.content.Children().GetAt(1).as<Border>();
    auto corners = apps.CornerRadius();
    apps.CornerRadius({});
    p.content.UpdateLayout();
    Picture picture;
    Enlarged(presenter, p.content, scale, [&] { picture = TakePicture(presenter); });
    apps.CornerRadius(corners);
    double radius = 8 * scale;
    for (int y = 0; y < picture.height; ++y) {
        for (int x = 0; x < picture.width; ++x) {
            double across = radius - std::min(x + .5, picture.width - x - .5);
            double down = radius - std::min(y + .5, picture.height - y - .5);
            if (across <= 0 || down <= 0) continue;
            double part = std::clamp(radius + .5 - std::hypot(across, down), 0.0, 1.0);
            auto& pixel = picture.pixels[size_t(y) * picture.width + x];
            uint32_t cut = 0;
            for (int shift = 24; shift >= 0; shift -= 8) cut = cut << 8 | uint32_t((pixel >> shift & 255) * part + .5);
            pixel = cut;
        }
    }
    return picture;
}
void SavePicture(Picture& picture, const std::wstring& path) {
    static constexpr CLSID kPng{0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e}};
    Gdiplus::Bitmap bitmap(picture.width, picture.height, picture.width * 4, PixelFormat32bppPARGB,
                           reinterpret_cast<BYTE*>(picture.pixels.data()));
    PanelCheck(bitmap.Save(path.c_str(), &kPng, nullptr) == Gdiplus::Ok, "a picture was not written");
}
void Blend(Picture& canvas, const Picture& image, int x, int y, int bottom) {
    for (int row = 0; row < image.height && y + row < bottom; ++row) {
        for (int column = 0; column < image.width && x + column < canvas.width; ++column) {
            auto& to = canvas.pixels[size_t(y + row) * canvas.width + x + column];
            uint32_t from = image.pixels[size_t(row) * image.width + column], alpha = from >> 24, mixed = 0xFF;
            for (int shift = 16; shift >= 0; shift -= 8)
                mixed = mixed << 8 | std::min(255u, (from >> shift & 255) + ((to >> shift & 255) * (255 - alpha) + 127) / 255);
            to = mixed;
        }
    }
}

// An animated GIF that stores only what changed since the previous frame.
class GifRecorder {
    struct Frame { int x, y, width, height, delay; std::vector<uint32_t> pixels; };  // 0: unchanged.
    std::vector<Frame> frames;
    Picture last;

    // The large even areas keep their exact colors; the rest shares a median cut.
    std::vector<uint32_t> Palette(const std::unordered_map<uint32_t, uint32_t>& counts) {
        using Color = std::pair<uint32_t, double>;
        auto part = [](const Color& c, int channel) { return int(c.first >> channel * 8 & 255); };
        struct Box { std::vector<Color> colors; int channel = 0; double score = 0; };
        auto measure = [&](Box& box) {
            double weight = 0;
            int widest = 0;
            for (auto& c : box.colors) weight += c.second;
            for (int channel = 0; channel < 3; ++channel) {
                auto [low, high] = std::minmax_element(box.colors.begin(), box.colors.end(),
                    [&](auto& a, auto& b) { return part(a, channel) < part(b, channel); });
                if (part(*high, channel) - part(*low, channel) > widest) {
                    widest = part(*high, channel) - part(*low, channel);
                    box.channel = channel;
                }
            }
            box.score = widest * widest * std::sqrt(weight);
        };
        std::vector<Color> colors(counts.begin(), counts.end());
        std::sort(colors.begin(), colors.end(), [](auto& a, auto& b) {
            return std::pair(b.second, b.first) < std::pair(a.second, a.first); });
        std::vector<uint32_t> palette;
        for (size_t i = 0; i < colors.size() && palette.size() < 80; ++i)
            if (std::none_of(palette.begin(), palette.end(), [&](uint32_t known) {
                    int apart = 0;
                    for (int channel = 0; channel < 3; ++channel)
                        apart = std::max(apart, std::abs(part(colors[i], channel) - part({known, 0}, channel)));
                    return apart < 3;
                }))
                palette.push_back(colors[i].first);
        std::vector<Box> boxes(1);
        for (auto& [color, count] : colors) boxes[0].colors.emplace_back(color, std::sqrt(count));
        measure(boxes[0]);
        while (boxes.size() + palette.size() < 255) {
            auto box = std::max_element(boxes.begin(), boxes.end(), [](auto& a, auto& b) { return a.score < b.score; });
            if (box->score == 0) break;
            auto& mine = box->colors;
            std::sort(mine.begin(), mine.end(), [&](auto& a, auto& b) {
                return std::pair(part(a, box->channel), a.first) < std::pair(part(b, box->channel), b.first); });
            double half = 0, sum = 0;
            for (auto& c : mine) half += c.second / 2;
            size_t cut = 0;
            while (cut + 1 < mine.size() && (sum += mine[cut].second) < half) ++cut;
            cut = std::clamp<size_t>(cut, 1, mine.size() - 1);
            Box second;
            second.colors.assign(mine.begin() + cut, mine.end());
            mine.resize(cut);
            measure(*box);
            measure(second);
            boxes.push_back(std::move(second));
        }
        for (auto& box : boxes) {
            double sums[3]{}, weight = 0;
            for (auto& c : box.colors) {
                weight += c.second;
                for (int channel = 0; channel < 3; ++channel) sums[channel] += part(c, channel) * c.second;
            }
            uint32_t color = 0;
            for (int channel = 2; channel >= 0; --channel) color = color << 8 | uint32_t(sums[channel] / weight + .5);
            palette.push_back(color);
        }
        return palette;
    }
    static void Compress(std::vector<uint8_t>& out, const std::vector<uint8_t>& indexes) {
        std::vector<uint8_t> data;
        uint32_t bits = 0;
        int count = 0, size = 9, next = 258;
        auto write = [&](int code) {
            bits |= uint32_t(code) << count;
            for (count += size; count >= 8; count -= 8, bits >>= 8) data.push_back(uint8_t(bits));
        };
        std::vector<uint16_t> table(4096 * 256);
        write(256);
        int prefix = indexes[0];
        for (size_t i = 1; i < indexes.size(); ++i) {
            auto& known = table[size_t(prefix) * 256 + indexes[i]];
            if (known) { prefix = known; continue; }
            write(prefix);
            if (next < 4096) {
                if (next == 1 << size) ++size;
                known = uint16_t(next++);
            } else {
                write(256);
                std::fill(table.begin(), table.end(), uint16_t(0));
                size = 9; next = 258;
            }
            prefix = indexes[i];
        }
        write(prefix);
        if (next == 1 << size && size < 12) ++size;
        write(257);
        if (count) data.push_back(uint8_t(bits));
        out.push_back(8);
        for (size_t at = 0; at < data.size(); at += 255) {
            size_t length = std::min<size_t>(255, data.size() - at);
            out.push_back(uint8_t(length));
            out.insert(out.end(), data.begin() + at, data.begin() + at + length);
        }
        out.push_back(0);
    }
public:
    int Milliseconds() const {
        int total = 0;
        for (auto& frame : frames) total += frame.delay;
        return total * 10;
    }
    void Add(const Picture& canvas, int milliseconds) {
        int delay = milliseconds / 10, left = canvas.width, top = canvas.height, right = -1, bottom = -1;
        for (int y = 0; y < canvas.height; ++y) {
            for (int x = 0; x < canvas.width; ++x) {
                size_t i = size_t(y) * canvas.width + x;
                if (!last.pixels.empty() && last.pixels[i] == canvas.pixels[i]) continue;
                left = std::min(left, x); right = std::max(right, x);
                top = std::min(top, y); bottom = y;
            }
        }
        if (right < 0) { frames.back().delay += delay; return; }
        Frame frame{left, top, right - left + 1, bottom - top + 1, delay};
        for (int y = top; y <= bottom; ++y) {
            for (int x = left; x <= right; ++x) {
                size_t i = size_t(y) * canvas.width + x;
                bool same = !last.pixels.empty() && last.pixels[i] == canvas.pixels[i];
                frame.pixels.push_back(same ? 0 : canvas.pixels[i] | 0xFF000000);
            }
        }
        frames.push_back(std::move(frame));
        last = canvas;
    }
    void Save(const std::wstring& path) {
        std::unordered_map<uint32_t, uint32_t> counts, indexes;
        for (auto& frame : frames)
            for (auto color : frame.pixels)
                if (color) ++counts[color & 0xFFFFFF];
        auto palette = Palette(counts);
        for (auto& [color, count] : counts) {
            int best = INT_MAX;
            for (size_t i = 0; i < palette.size(); ++i) {
                int distance = 0;
                for (int shift = 0; shift < 24; shift += 8) {
                    int step = int(color >> shift & 255) - int(palette[i] >> shift & 255);
                    distance += step * step;
                }
                if (distance < best) { best = distance; indexes[color] = uint32_t(i); }
            }
        }
        std::vector<uint8_t> out{'G', 'I', 'F', '8', '9', 'a'};
        auto word = [&](int value) { out.push_back(uint8_t(value)); out.push_back(uint8_t(value >> 8)); };
        word(last.width); word(last.height);
        out.insert(out.end(), {0xF7, 0, 0});
        palette.resize(256);
        for (auto color : palette)
            for (int shift = 16; shift >= 0; shift -= 8) out.push_back(uint8_t(color >> shift));
        for (uint8_t byte : {0x21, 0xFF, 11}) out.push_back(byte);
        for (char letter : std::string("NETSCAPE2.0")) out.push_back(uint8_t(letter));
        out.insert(out.end(), {3, 1, 0, 0, 0});  // Repeat forever.
        for (auto& frame : frames) {
            out.insert(out.end(), {0x21, 0xF9, 4, 5});
            word(frame.delay);
            out.insert(out.end(), {255, 0, 0x2C});
            word(frame.x); word(frame.y); word(frame.width); word(frame.height);
            out.push_back(0);
            std::vector<uint8_t> pixels;
            pixels.reserve(frame.pixels.size());
            for (auto color : frame.pixels) pixels.push_back(color ? uint8_t(indexes[color & 0xFFFFFF]) : 255);
            Compress(out, pixels);
        }
        out.push_back(0x3B);
        std::ofstream file(std::filesystem::path(path), std::ios::binary);
        file.write(reinterpret_cast<const char*>(out.data()), static_cast<std::streamsize>(out.size()));
        PanelCheck(file.good(), "the recording was not written");
        std::printf("Recording: %zu frames, %d ms, %zu colors, %zu KB\n", frames.size(), Milliseconds(), counts.size(), out.size() / 1024);
    }
};

// A build started in the terminal half a minute ago. second grows by one with
// every sample, so the graphs move exactly as they do on a real taskbar. Apps are
// measured only after the panel was opened, and the first loads need a second.
void PublishDocumentationPanel(int second, bool hot = false, int opened = -1000) {
    auto now = SampleTime::clock::now();
    auto noise = [](int at, double size) { return size * (.6 * std::sin(at * 1.7) + .4 * std::sin(at * .61 + 1)); };
    auto terminal = [&](int at) {
        return std::max(.4, std::min(hot ? 74.0 : 31.0, (at + (hot ? 48 : 34)) * (hot ? 9.0 : 6.0)) + noise(at, 2.2));
    };
    auto edge = [&](int at) { return 5.4 + noise(at + 3, 1.6); };
    auto defender = [&](int at) { return at < -34 ? .3 : 3.2 + noise(at + 9, .7); };
    constexpr double kOther = 4.4;  // Everything below, the finished programs and the interrupts.
    auto cpu = [&](int at) { return terminal(at) + edge(at) + defender(at) + kOther; };
    auto gpu = [&](int at) { return 7.2 + noise(at + 5, 2); };
    auto disk = [&](int at) { return at < -34 ? 1.5 : 24 + noise(at * 2, 16); };
    auto cpuTemp = [&](int at) {
        return std::round(std::clamp(50 + (at + 34) * (hot ? 1.6 : .7), 50.0, hot ? 88.0 : 71.0) + noise(at / 3, .9));
    };

    auto data = std::make_shared<PanelData>();
    data->at = now;
    data->appsReady = second > opened;
    data->cpuName = L"AMD Ryzen 9 5900X";
    data->cpuGhz = 4.5;
    data->gpuName = L"AMD Radeon RX 7900 XTX";
    data->gpuFanRpm = 610;
    data->finishedCpu = .5;
    data->interruptsCpu = .6;
    data->diskLeader = L"Terminal";
    data->disks = {{L"C:", L"NVMe SSD", true, true, 412, 931, disk(second), 61 + noise(second, 30), 84 + noise(second + 4, 40), 46.0},
                   {L"D:", L"NVMe SSD", true, false, 1290, 1863, 0, 0, 0, 34.0},
                   {L"E:", L"Hard disk", false, false, 2210, 3726, 0, 0, 0, std::nullopt}};
    auto file = [](PCWSTR path) {
        wchar_t full[MAX_PATH]{};
        ExpandEnvironmentStringsW(path, full, MAX_PATH);
        return std::wstring(full);
    };
    auto app = [&](PCWSTR name, uint32_t processes, uint32_t programs, double load, double mb, double graphics,
                   double vram, std::wstring icon = {}) -> PanelApp& {
        PanelApp item;
        item.key = item.name = name;
        item.processes = processes; item.programs = programs;
        item.cpu = load; item.memoryMb = mb; item.gpu = graphics; item.vramMb = vram;
        item.iconSource = std::move(icon);
        data->apps.push_back(std::move(item));
        return data->apps.back();
    };
    data->apps.reserve(64);
    {
        auto& build = app(L"Terminal", 15, 4, terminal(second), 4870, 0, 38, file(L"%SystemRoot%\\System32\\cmd.exe"));
        build.parts = {{L"C++ compiler", 9, build.cpu * .89, 3990}, {L"Node.js", 3, build.cpu * .085, 640},
                       {L"PowerShell", 2, build.cpu * .015, 152}, {L"Terminal", 1, build.cpu * .01, 88}};
        app(L"Microsoft Edge", 24, 1, edge(second), 3290, gpu(second) - 2.1, 812,
            file(L"%ProgramFiles(x86)%\\Microsoft\\Edge\\Application\\msedge.exe"));
        for (int i = std::min(60, second - opened - 1); i >= 0; --i) {
            auto at = now - std::chrono::seconds(i);
            build.cpuHistory.emplace_back(at, static_cast<float>(terminal(second - i)));
            data->apps[1].cpuHistory.emplace_back(at, static_cast<float>(edge(second - i)));
        }
    }
    app(L"Microsoft Defender", 3, 2, defender(second), 418, 0, 0, file(L"%SystemRoot%\\System32\\SecurityHealthSystray.exe"));
    auto& windows = app(L"Windows", 131, 58, 1.7, 2140, .4, 214);
    windows.key = L"win:system";
    windows.isWindows = true;
    auto& compositor = app(L"Desktop Window Manager", 1, 1, .6, 164, 2.1, 402);
    compositor.key = L"win:dwm";
    compositor.isWindows = true;
    app(L"OneDrive", 2, 1, .5, 236, 0, 0, file(L"%ProgramFiles%\\Microsoft OneDrive\\OneDrive.exe"));
    app(L"Remote Desktop", 1, 1, .3, 187, .2, 96, file(L"%SystemRoot%\\System32\\mstsc.exe"));
    app(L"Notepad", 1, 1, .2, 74, 0, 21, file(L"%SystemRoot%\\System32\\notepad.exe"));
    while (data->apps.size() < 46)
        app((L"Background app " + std::to_wstring(data->apps.size())).c_str(), 1, 1, 0, 9.0 + data->apps.size(), 0, 0);
    data->cpu = data->finishedCpu + data->interruptsCpu;
    double apps = 0;
    for (auto& item : data->apps) { data->cpu += item.cpu; apps += item.memoryMb; }
    data->gpu = gpu(second);
    PanelCheck(std::abs(data->cpu - cpu(second)) < 1e-6, "the made-up loads do not add up");

    MetricsSnapshot sample;
    sample.cpuAvailable = sample.gpuAvailable = sample.ramAvailable = sample.vramAvailable = sample.netAvailable = true;
    sample.ramTotalGb = 63.9; sample.vramTotalGb = 23.9;
    sample.ramUsedGb = 23.6 + second * .01; sample.vramUsedGb = 2.6;
    sample.ram = sample.ramUsedGb / sample.ramTotalGb * 100;
    sample.vram = sample.vramUsedGb / sample.vramTotalGb * 100;
    sample.netDownBytes = 1.4e6; sample.netUpBytes = 88e3;
    data->systemMemoryMb = sample.ramUsedGb * 1024 - apps;

    panelTest::data = data;
    panelTest::totals.clear();
    g_cpuHistory.clear(); g_gpuHistory.clear();
    { std::lock_guard lock(g_metricsMutex); g_publishedMetrics.clear(); }
    for (int i = 60; i >= 0; --i) {
        int at = second - i;
        sample.capturedAt = now - std::chrono::seconds(i);
        sample.cpu = cpu(at); sample.gpu = gpu(at);
        sample.cpuTemp = cpuTemp(at); sample.gpuTemp = 44;
        PublishMetrics(sample);
        panelTest::totals.push_back({sample.capturedAt, sample.cpu, sample.ram - i * .012, sample.gpu, disk(at),
                                     sample.cpuTemp, 44.0, 46.0});
    }
    UpdateWidgetText(true);
}

// A missing program must not leave an empty icon in the pictures.
void LoadPanelIcons(PanelFixture& fixture, WidgetPanel& p) {
    PanelCheck(fixture.Until([&] {
        UpdatePanelIcons(p);
        if (p.iconJob) return false;
        return !p.renderedData || p.page == PanelPage::Disk ||
               std::all_of(p.renderedData->apps.begin(), p.renderedData->apps.end(), [&](const auto& app) {
                   bool shown = std::any_of(p.rows.begin(), p.rows.end(), [&](const auto& row) { return row->key == app.key; });
                   auto icon = p.icons.find(app.iconSource);
                   return !shown || app.iconSource.empty() || (icon != p.icons.end() && icon->second);
               });
    }), "the icon of an app is missing");
    UpdatePanel(p);
}

// A taskbar with the widget, the panel above it and a mouse that uses both.
struct PanelRecording {
    static constexpr double kScale = 1.5, kWidth = 640, kHeight = 620, kBar = 48, kSide = 20, kPanelTop = 20;
    PanelFixture& fixture;
    WidgetPanel& p;
    GifRecorder gif;
    Picture panel, widget;
    ContentPresenter presenter{nullptr};
    Control hovered{nullptr};
    int clock = 0, second = 0, opened = -1000;
    double x = 520, y = 330, ring = 0, rise = 0;

    static int Pixels(double value) { return static_cast<int>(std::lround(value * kScale)); }
    void Refresh() {
        fixture.root.UpdateLayout();
        Enlarged(fixture.frame, fixture.root, kScale, [&] { widget = TakePicture(fixture.frame); });
        if (!p.open) { presenter = nullptr; return; }
        presenter = VisualTreeHelper::GetParent(p.content).as<ContentPresenter>();
        panel = TakePanelPicture(p, kScale);
    }
    void Frame(int milliseconds) {
        Picture canvas(Pixels(kWidth), Pixels(kHeight), 0xFF24435C);
        int bar = Pixels(kHeight - kBar);
        if (presenter) Blend(canvas, panel, Pixels(kSide), Pixels(kPanelTop + rise), bar);
        std::fill(canvas.pixels.begin() + size_t(bar) * canvas.width, canvas.pixels.end(), 0xFF1C1F23);
        Blend(canvas, widget, Pixels(kSide), bar + (Pixels(kBar) - widget.height) / 2, canvas.height);
        {
            using namespace Gdiplus;
            Bitmap bitmap(canvas.width, canvas.height, canvas.width * 4, PixelFormat32bppPARGB,
                          reinterpret_cast<BYTE*>(canvas.pixels.data()));
            Graphics graphics(&bitmap);
            graphics.SetSmoothingMode(SmoothingModeAntiAlias);
            graphics.SetPixelOffsetMode(PixelOffsetModeHalf);
            graphics.ScaleTransform(float(kScale), float(kScale));
            SolidBrush app(Gdiplus::Color(255, 58, 63, 70)), white(Gdiplus::Color(255, 255, 255, 255));
            for (int i = 0; i < 4; ++i)  // Other apps on the taskbar.
                graphics.FillRectangle(&app, float(kSide + 456 + i * 40), float(kHeight - kBar + 14), 20.f, 20.f);
            if (ring > 0) {
                Gdiplus::Pen pen(Gdiplus::Color(255, 96, 205, 255), 2.5f);
                graphics.DrawEllipse(&pen, float(x - ring), float(y - ring), float(ring * 2), float(ring * 2));
            }
            const PointF shape[] = {{0, 0}, {0, 17}, {3.9f, 13.2f}, {6.6f, 19.3f}, {9.2f, 18.2f}, {6.6f, 12.2f}, {12, 12}};
            graphics.TranslateTransform(float(x), float(y));
            Gdiplus::Pen outline(Gdiplus::Color(255, 0, 0, 0), 1.2f);
            graphics.FillPolygon(&white, shape, 7);
            graphics.DrawPolygon(&outline, shape, 7);
        }
        gif.Add(canvas, milliseconds);
        // A new sample arrives every second.
        clock += milliseconds;
        if (clock / 1000 > second) {
            PublishDocumentationPanel(second = clock / 1000, false, opened);
            if (p.open) { UpdatePanel(p); LoadPanelIcons(fixture, p); }
            Refresh();
        }
    }
    void Hold(int milliseconds) {
        for (int end = clock + milliseconds; clock < end;) Frame(std::min(end - clock, 1000 - clock % 1000));
    }
    // The place of an element in the recording.
    Rect Place(FrameworkElement element) {
        Rect size{0, 0, float(element.ActualWidth()), float(element.ActualHeight())};
        if (element == g_widgetPanel->button.as<FrameworkElement>())
            return {float(kSide), float(kHeight - kBar), size.Width, float(kBar)};
        auto place = element.TransformToVisual(presenter).TransformBounds(size);
        place.X += float(kSide); place.Y += float(kPanelTop);
        return place;
    }
    void Point(Control target, double across, double down = .55, int milliseconds = 640) {
        auto place = Place(target);
        double fromX = x, fromY = y, toX = place.X + place.Width * across, toY = place.Y + place.Height * down;
        for (int done = 40; done <= milliseconds; done += 40) {
            double part = double(done) / milliseconds, eased = part * part * (3 - 2 * part);
            x = fromX + (toX - fromX) * eased;
            y = fromY + (toY - fromY) * eased;
            Control over{nullptr};
            std::vector<Control> places{target};
            if (hovered) places.push_back(hovered);
            for (auto& control : places) {
                auto r = Place(control);
                if (x >= r.X && x < r.X + r.Width && y >= r.Y && y < r.Y + r.Height) over = control;
            }
            if (over != hovered) {
                if (hovered) VisualStateManager::GoToState(hovered, L"Normal", false);
                if (over) VisualStateManager::GoToState(over, L"PointerOver", false);
                hovered = over;
                Refresh();
            }
            Frame(40);
        }
    }
    template <class Action>
    void Click(Action action) {
        for (double size : {6.0, 10.0, 14.0}) { ring = size; Frame(60); }
        ring = 0;
        action();
    }
    void Slide(bool opening) {
        double height = kHeight - kBar - kPanelTop;
        for (double part : {.45, .2, .07, .0}) {
            rise = height * (opening ? part : (.45 - part) * 2);
            if (rise < height) Frame(50);
        }
        rise = 0;
    }
};

void DocumentPanel(Windows::UI::Xaml::Hosting::DesktopWindowXamlSource island, HWND child, const std::wstring& folder) {
    HHOOK cloak = SetWindowsHookExW(WH_CBT, CloakPanelPopup, nullptr, GetCurrentThreadId());
    PanelCheck(cloak, "the popup cannot be kept off the screen");
    PanelCheck(EnsureFontGraphics(), "GDI+ did not start");
    PanelFixture fixture;
    fixture.Attach(island, child);
    auto settings = PanelTestSettings();
    settings->detailsPanel = true;
    g_settings = settings;
    g_metricsWorker.emplace();  // No providers; only the made-up samples.
    PublishDocumentationPanel(0);
    PanelCheck(InjectWidget(fixture.frame), "the widget was not added");
    if (g_timer) g_timer.Stop();
    fixture.root.Background(nullptr);
    fixture.Wait(100);
    PublishDocumentationPanel(0);
    auto open = [&](double scale) -> WidgetPanel& {
        auto& p = fixture.Open();
        p.timer.Stop();
        p.icons.clear();
        p.iconScale = scale;
        LoadPanelIcons(fixture, p);
        fixture.Wait(700);
        return p;
    };

    // Twice the size, for sharp text on any screen.
    struct { PCWSTR name; bool light, hot; PanelPage page; bool expand; } pictures[] = {
        {L"panel-cpu", false, false, PanelPage::Cpu, true}, {L"panel-memory", false, false, PanelPage::Memory, false},
        {L"panel-disk", false, false, PanelPage::Disk, false}, {L"panel-gpu", false, false, PanelPage::Gpu, false},
        {L"panel-hot-light", true, true, PanelPage::Cpu, false}};
    for (auto& picture : pictures) {
        fixture.root.RequestedTheme(picture.light ? ElementTheme::Light : ElementTheme::Dark);
        PublishDocumentationPanel(0, picture.hot);
        auto& p = open(2);
        fixture.Page(p, picture.page);
        if (picture.expand) ClickPanelRow(p, L"Terminal");
        UpdatePanel(p);
        LoadPanelIcons(fixture, p);
        fixture.Wait(700);
        auto image = TakePanelPicture(p, 2);
        SavePicture(image, folder + L"\\" + picture.name + L".png");
        fixture.Close(p);
    }

    fixture.root.RequestedTheme(ElementTheme::Dark);
    fixture.Wait(200);  // The widget changes its colors a little later.
    PublishDocumentationPanel(0);
    PanelRecording r{fixture, *g_widgetPanel};
    auto& p = r.p;
    r.Refresh();
    r.Hold(700);
    r.Point(p.button, .32);
    r.Click([&] {
        PublishDocumentationPanel(r.second, false, r.opened = r.second);
        open(r.kScale);
        r.Refresh();
    });
    r.Slide(true);
    r.Hold(1700);
    r.Point(fixture.Row(p, L"Terminal"), .42);
    r.Click([&] { ClickPanelRow(p, L"Terminal"); fixture.Wait(400); r.Refresh(); });
    r.Hold(2300);
    auto page = [&](PanelPage next) {
        auto button = p.resources[static_cast<size_t>(next)].button;
        r.Point(button, .62);
        r.Click([&] { fixture.Page(p, next); LoadPanelIcons(fixture, p); fixture.Wait(300); r.Refresh(); });
        r.Hold(1900);
    };
    page(PanelPage::Memory);
    page(PanelPage::Disk);
    page(PanelPage::Gpu);
    r.Point(p.button, .32);
    r.Click([&] {});
    r.Slide(false);
    fixture.Close(p);
    r.Refresh();
    r.Hold(900);
    r.gif.Save(folder + L"\\details-panel.gif");

    PanelCheck(RemoveWidget(), "the widget was not removed");
    StopMetricsWorker();
    StopFontGraphics();
    island.Content(nullptr);
    UnhookWindowsHookEx(cloak);
    std::wcout << L"PASS: README pictures and recording of the details panel\n";
}
