# Taskbar System Info

CPU, GPU, RAM and VRAM on the Windows 11 taskbar. Usage, temperatures and
history graphs stay in one widget. It adapts to the free space and taskbar
height, and you can drag it to another position or monitor. An optional panel
shows which apps load the PC.

![Dark theme with sample CPU, GPU, RAM and VRAM readings](assets/widget-dark.png)

The images on this page use the mod's actual XAML widget and native move renderer.
The readings match a workstation snapshot: Ryzen 9 5900X, 64 GB RAM and Radeon
RX 7900 XTX with 24 GB VRAM. Graph history is illustrative, and so are the apps
and loads in the details panel. These are isolated renders, not screenshots of a
live Explorer session.

The widget shows CPU and GPU usage, their temperatures, and a history graph for
each. RAM and VRAM show the percentage, used/total capacity and a thin usage bar.
Values stay in fixed columns as the readings change. CPU/GPU fields are compact,
with six logical pixels of padding on each side of the widget.

Choose **Preferred layout** for a full view, no graphs, or compact readings in
one or two rows. When space is limited, the widget fits a more compact layout
and restores your choice when space returns. See [Adaptive layouts](#adaptive-layouts).

Normal readings use the taskbar text color. Temperature and memory alerts add
color when a threshold is reached. Light, dark and Windows high-contrast themes
are supported. You can also set the fonts, colors, opacity and alert thresholds.

In normal use, clicks pass through to the taskbar. With the optional
[details panel](#details-panel), a click on the widget shows what loads the PC:

<img src="assets/details-panel-ready.gif" width="640" alt="Recording: a click on the widget opens the details panel, an app opens into its parts, then the memory, disk and GPU pages">

To move the widget, set **Move widget hotkey** to an unused combination and press
it, or choose **Move** in the details panel. The widget stays live, gets a hand
cursor and a translucent background only while dragging, and snaps to a usable
place. A red frame means the position cannot be saved. **Enter** saves it,
**Esc** cancels it.

## Quick start

1. Install and enable the mod. CPU, GPU, RAM and VRAM usually work without
   additional software. See [Install](#install) for the current source.
2. Leave **Temperature source** on **Automatic**. If a temperature stays at
   `--°C`, set up [HWiNFO](#setting-up-hwinfo-temperatures),
   [LibreHardwareMonitor](#setting-up-librehardwaremonitor-temperatures) or
   [Core Temp](#setting-up-core-temp-temperatures).
3. Set **Move widget hotkey** to an unused combination, press it, drag the widget
   along the taskbar, then press **Enter**.
   You can drag onto another monitor's taskbar too. **Esc** keeps the old position.
4. To see which apps load the PC, enable **Open the details panel by clicking
   the widget** and click the widget. See [Details panel](#details-panel).
5. If you want space before Start, enable **Reserve space before the Start button**.
   The mod only shifts the button group when the measured controls still fit.
6. Set **Taskbar monitor** and **Left offset** if you prefer to use settings.
   Monitor 1 is the primary display. Changing the monitor setting overrides the
   display selected by dragging.

## Screenshots

These examples use the same readings in each layout: CPU 4% at 47°C, GPU 0%
at 37°C, RAM about 23.3/64 GiB and VRAM about 2.3/24 GiB. The larger text
example uses font size 13 and a 200% move-preview scale. Windows contrast colors
are simulated in the high-contrast example.

| Light theme | Full layout at the minimum configured width, 330 logical pixels |
| --- | --- |
| ![Light theme](assets/widget-light.png) | ![Full widget at 330 logical pixels, with graphs and memory capacities](assets/widget-compact.png) |

| Moving the live widget | No readable space at the chosen position |
| --- | --- |
| ![Live readings during dragging](assets/widget-move.png) | ![Red frame for an invalid position](assets/widget-move-invalid.png) |

| Larger text at 200% scale | Windows high-contrast colors |
| --- | --- |
| ![Large text at 200 percent scale](assets/widget-large-text.png) | ![High-contrast move frame](assets/widget-high-contrast.png) |

The [details panel](#details-panel) with made-up apps and loads:

| An app opened into its parts | A CPU that is too hot, light theme |
| --- | --- |
| ![Processor page: Terminal uses 32 percent, most of it in the C++ compiler it started](assets/panel-cpu.png) | ![Light theme: a red Hot 88 °C mark and the time spent above the limit](assets/panel-hot-light.png) |

| Memory | Disks |
| --- | --- |
| ![Memory page: apps by memory, then Windows and shared memory](assets/panel-memory.png) | ![Disk page: free space and activity of every disk, and its temperature if the disk reports one](assets/panel-disk.png) |

Unavailable readings stay visible as `--`. A graph leaves a gap when there is
no valid sample.
If collection stops, readings become unavailable after five seconds or three
configured update intervals, whichever is longer. History continues to age out;
the next fresh sample restores the readings, including in move mode.

![Unavailable readings](assets/widget-unavailable.png)

Enable **Show network speed** for download/upload rates, and **Show on all
monitors** for a copy on each available taskbar. Copies share the readings and
use their own taskbar's theme and available space. These isolated renders show
the same sample on dark and light taskbars; network rates are illustrative.

| Main widget with network rates | Copy on another taskbar |
| --- | --- |
| ![Main widget with download and upload rates](assets/widget-network-primary.png) | ![Secondary widget with the same readings and its own light theme](assets/widget-network-secondary.png) |

## Adaptive layouts

**Preferred layout** sets the starting view for the main widget and every copy.
The default is **Full, two rows**, preserving the existing automatic behavior.
**Without graphs, two rows** retains memory capacities and bars. Both compact
choices retain percentages and enabled temperatures, without memory details.
A compact one-row preference can fall back to two rows when width is limited;
a two-row preference can use one row when the taskbar is too low.

**Show CPU graph** and **Show GPU graph** independently control history in the
Full layout. Percentages remain visible. CPU and GPU share a column in two-row
layouts, so hiding only one graph may not reduce the outer width. Hiding both
removes the graph area and its gap. Setting **Temperature source** to **Disabled**
removes both temperature fields and releases their width, including reserved
space before Start. A temporarily missing enabled sensor still shows `--°C`.

Automatic fitting never restores details that your settings hide. Each taskbar
adapts independently, and dragging uses these same preferences at the destination.
The mod measures the free gaps
between visible controls, the taskbar height and text in the configured font.
Opening more apps, changing Search or Widgets, changing the font, or moving to a
taskbar with different dimensions can change the result. Screen resolution alone
does not determine the layout.

| Layout | What stays visible | When it is used |
| --- | --- | --- |
| **Full, two rows** | CPU/GPU usage, temperatures and graphs; RAM/VRAM percentages, capacities and bars. | The full view fits, including readable shrinking or tighter row spacing. |
| **Without graphs, two rows** | All numeric readings and memory bars. | The full view cannot fit, but removing graphs leaves enough room for the numeric details. |
| **Compact, two rows** | CPU/GPU usage and temperatures; RAM/VRAM percentages. | Removing memory capacities and bars makes two rows fit. |
| **Compact, one row** | The same essential readings, ordered CPU, GPU, RAM, VRAM. | The panel is too low for readable two-row layouts and a wider single row fits. |

| Full, two rows | Without graphs, two rows |
| --- | --- |
| ![Full adaptive layout with graphs, memory capacities and bars](assets/widget-adaptive-full.png) | ![Adaptive two-row layout without graphs, retaining memory capacities and bars](assets/widget-adaptive-no-graphs.png) |

| Compact, two rows | Compact, one row |
| --- | --- |
| ![Compact two-row layout with CPU and GPU temperatures and RAM and VRAM percentages](assets/widget-adaptive-two-rows.png) | ![Compact single-row layout on a low taskbar](assets/widget-one-row.png) |

| Compact two rows in the light theme | Compact one row in the light theme |
| --- | --- |
| ![Light-theme compact two-row layout](assets/widget-adaptive-two-rows-light.png) | ![Light-theme compact single-row layout](assets/widget-one-row-light.png) |

The compact examples above use 30- and 20-logical-pixel taskbar heights. These
are example dimensions, not fixed switching thresholds. The single row needs
more horizontal space than the compact two-row layout. A narrow gap on a normal
height taskbar can therefore use two rows, while a low panel with a wider gap
can use one.

With the default preference, the normal full layout is tried first. It can
shrink to 85% of its size while
keeping the main font at least 9 logical pixels. If it cannot fit or its cells
are too small for the configured font, the mod tries a measured full layout,
then no graphs, compact two rows and compact one row at the configured font size.
Other preferences start at their selected layout and only try layouts with
the same or fewer details. Two-row layouts reduce vertical gaps before reducing
row height. If needed,
compact layouts can also shrink, keeping the main font at least 9 logical pixels.
If no readable layout fits, the normal widget hides. In move mode, the frame
turns red and the position cannot be saved.

Hidden details still update. Graphs keep collecting history while hidden and
return with its actual age. When room becomes available again, the mod restores
the selected view and preferred position. Adaptation does not overwrite **Widget
width**, **Left offset** or positions saved by dragging. **Widget width** is a
preference for the full view with all fields enabled. Disabled temperature
fields reduce that width; graph-free and compact layouts use their measured
content width, which can be below 330 logical pixels. This setting does not cap
the measured width of a layout that fits at the configured font size.

While dragging between taskbars, the preview uses the destination's free space,
height and DPI. It can change layout during the drag while keeping the grabbed
point under the cursor. **Enter** checks the current layout again before saving.

With the default font and the sample readings above, the isolated widget
measures 410 logical pixels in Full view, 370 with temperatures disabled,
219 without graphs, and 188 without either. Compact two-row readings without
temperatures measure 142. Actual widths depend on the font, capacities, network
column and available space; these are examples, not fixed thresholds.

| Temperatures disabled, graphs enabled | Temperatures and both graphs disabled |
| --- | --- |
| ![Full widget without temperature fields](assets/widget-no-temperatures.png) | ![Numeric readings and memory capacities without temperatures or graphs](assets/widget-numbers-only.png) |

Compact two-row readings with temperatures disabled:

![Compact CPU, GPU, RAM and VRAM percentages](assets/widget-compact-numbers.png)

## Moving and saved positions

Move mode is disabled by default. Set **Move widget hotkey** to an unused
combination in settings, then press it to enter move mode. **Move** in the
[details panel](#details-panel) needs no hotkey. Grab the widget with
the hand cursor and drag it where you need it. The readings and graphs keep
updating while you move.
The original widget is hidden during editing and returns when you cancel.
The normal widget has no glass background. Glass appears only while you hold the
mouse button and drag. After release, the background clears and a thin outline
marks the pending position until Enter or Esc. Hover alone does not add glass.

The frame snaps to a place that can fit the widget. Full size and readable text
take priority over distance. If there is no usable place, it turns red. Releasing
the mouse keeps the preview there, so you can check the position before saving it.

| Key | What it does |
| --- | --- |
| **Enter** | Checks the current taskbar layout again and saves a valid position. A red position cannot be applied. |
| **Esc** | Cancels editing and keeps the previous position. |
| **Home** | Prepares a return to **Taskbar monitor** and **Left offset**. Press Enter to confirm or Esc to cancel. |

Clicking another application, changing settings, changing the display setup or
work area, or unloading the mod also cancels editing. The widget and reserved button space
move only after confirmation. A failed move or storage write keeps the previous
saved position.

Choose a **Move widget hotkey** that does not conflict with other applications
or AltGr typing. It accepts Ctrl, Alt, Shift or Win with one letter, digit or
F1-F24. Leave it empty to disable the shortcut. An invalid
or already registered shortcut is not registered; the Windhawk log gives the
reason.

Positions are saved separately for each display in Windhawk's local mod storage.
The display is identified by its device path, so its Windows display number can
change without replacing the saved target. The horizontal position is stored
as a fraction of the current layout's available travel width.

Before the first confirmed drag, **Taskbar monitor** and **Left offset** choose
the target. Changing **Taskbar monitor** restores the display choice from settings.
Changing **Left offset** clears the dragged position for the current display.
Other settings keep the saved positions. **Home**, then **Enter**, clears all
positions saved by dragging and returns control to the monitor/offset settings.

If the selected display disconnects, the widget temporarily uses the primary
taskbar. Its saved profile stays intact. When the display returns, the widget
returns to it too.

## Details panel

Turn on **Open the details panel by clicking the widget** to see what loads the
PC. It is off by default. Click the widget to open the panel above it; click
again, click elsewhere or press **Esc** to close it. A right click still belongs
to the taskbar. With **Show on all monitors**, the panel opens at the copy you
clicked, and only one panel is open at a time.

On the left are the processor, memory, disk and GPU with their temperatures and
last minute. Choose one to see its graph and what uses it:

- **CPU** and **Memory** list the apps. An app includes the helper programs it
  started; a different program with its own window or tray icon usually has its
  own row. Click an app to see its parts. The row below the list holds the
  remaining apps. On the memory page **Windows and shared memory** holds what
  belongs to no single app. So the rows of both pages add up to the total.
- **GPU** lists the apps that use the graphics card. Their rows can exceed the
  total: it is the busiest part of the GPU, and apps may use different parts.
- **Disk** lists the drives with their free space, temperature and activity.

The order changes every five seconds and stays still while you point at the list
or have an app open. **Task Manager** opens the Windows tool, **Move** starts
move mode. Up, Down and Tab move through the panel, Enter opens an app.

While the setting is on, the CPU number in the widget changes its meaning too:
it is the share of time the processor is busy, because only then do the apps add
up to it. The usual number also counts turbo speed, so it is often higher. While
the panel is open, CPU and GPU loads are the mean of the last three readings,
usually three seconds, in the widget as well.

The apps are read all the time, so the list is complete right after a click and
the graph shows what loaded the PC during the last minute, before you opened the
panel. On a PC with a Ryzen 9 5900X and 460 processes this takes about 12 ms of
processor time per second, 0.05% of the processor. **Update interval** sets how
often it happens; where one reading takes long, it is every two seconds at most.
The list stays in memory and is never saved. Temperature, activity and free
space of drives other than the system drive are read only while the panel is
open, so they can sleep. The name of an app is read from its file once, when the
app is first seen. The command line is read only for web browsers, to recognize
one that another program runs without a window; nothing of it is kept.

Turn off **Keep the details panel ready** to read the apps only while the panel
is open. The names and the memory still appear at once, the loads after about a
second, and the app's part of the graph grows from the right edge.

What the panel cannot know:

- Windows shows the exact disk speed of each app only to an administrator. The
  panel names an app only when the disk is busy and one app clearly leads.
- Only NVMe drives tell their temperature without an administrator. Other disks
  show **none**.
- A missing reading is shown as `-`, **none** or **Sensor not found**, never as
  zero. The temperature of a disk comes from the drive itself, the others from
  the sources described below.

The panel only shows information. It cannot end a process and shows no file
paths. It follows the light, dark and high-contrast themes and speaks Ukrainian
when Windows does, English otherwise.

## Placement and spacing

Placement uses the visible hit areas of Start, Search, Task View, Widgets/weather,
app buttons, overflow, the tray and clock. An empty or stretched background
container does not count as occupied space. Other bounded XAML buttons can also
be included in the map.

The widget keeps at least six logical pixels clear of mapped controls and the
taskbar edges. It also has six logical pixels of inner side padding. These gaps
scale with the display, so the widget does not sit against the next button.

The nearest place for the full width is preferred. When shrinking is necessary,
the widest usable gap is preferred before distance. The widget chooses a readable
layout for that gap and the taskbar height; see [Adaptive layouts](#adaptive-layouts).
Compact cells reserve room for maximum readings and unavailable placeholders, so
changing values do not move the columns.

**Reserve space before the Start button** adds a placement option before the
Start/app group. Existing margins are kept. If the arranged buttons would
collide with another mapped element, the reservation is undone and the mod uses
a free gap. **Reserved space gap** defaults to 8 logical pixels, with an effective
minimum of 6. The mod does not reorder individual app buttons.

On an automatically sized dock, reservation can first grow the button group's
container. The widget appears only after the arranged controls confirm that it
fits; a rejected expansion restores the original margin. Root padding and
borders are excluded from the usable area. Taskbar Styler themes can target
`Grid#WindhawkTaskbarSystemInfo`; adaptive scaling uses an inner `Viewbox`.

When a theme assigns that Grid to a column, narrows its column span or changes
its alignment, the theme controls placement. The mod sizes the inner content
within that slot and keeps the theme's `Auto` dimensions, margin and padding.
Space reservation and the move editor do not override that placement. Removing
those styles restores automatic placement and saved position preferences.
Square borders using WindhawkBlur use a clipped native Border while keeping
the theme's brush, border thickness and zero corner radius.

Left and centered taskbar alignment use the same placement map. Separately drawn
items or windows from another taskbar mod may need manual positioning or a
compatibility fix. A particular Taskbar Styler preset still needs a live check.

## Metrics and alerts

- CPU usage comes from Windows Processor Utility when available, with
  `GetSystemTimes` as the fallback. With the [details panel](#details-panel) on,
  it is the share of time the processor is busy.
- GPU usage and memory usage come from Windows performance counters. Adapter
  identity and memory capacity come from D3DKMT, with DXGI as the fallback.
- RAM usage and capacity come from Windows memory status.
- Temperatures come from HWiNFO, LibreHardwareMonitor, Core Temp or the
  Windows/driver interfaces listed below.

CPU and GPU graphs use a fixed 0-100% scale. History defaults to 60 seconds and
can be set from 15 to 180 seconds. Readings default to a one-second interval;
the supported range is 1-10 seconds. Missing samples leave gaps instead of
joining unknown readings. Memory capacities use GiB, shown as `G` in the widget.
Used memory has one decimal place. A total gets one only when it differs
noticeably from a whole number. **Memory decimals** decides which totals do:

| Memory decimals | 12.4 of 31.8 GiB RAM | 2.3 of 15.67 GiB VRAM |
| --- | --- | --- |
| **Exact VRAM total, rounded RAM total** (default) | `12.4/32G` | `2.3/15.7G` |
| **Exact RAM and VRAM totals** | `12.4/31.8G` | `2.3/15.7G` |
| **Whole numbers only** | `12/32G` | `2/16G` |

Sizes under 4 GiB keep their decimals in every mode, because `0.4/0.5G` would
otherwise read as `0/1G`.

| Reading | Warning | Critical |
| --- | ---: | ---: |
| CPU temperature | 75°C | 85°C |
| GPU temperature | 80°C | 90°C |
| RAM and VRAM | 80% | 90% |

A small release margin stops alerts flickering around a threshold. CPU and GPU
usage stays in the normal text color, including short 100% spikes.

The GPU with the most dedicated VRAM is selected by default. Use **GPU adapter
filter** for another card. Usage, memory and native GPU temperature are matched
to the selected live adapter.

**GPU memory type** normally stays on **Automatic**. Integrated GPUs use the
Windows shared-memory limit; discrete GPUs use dedicated VRAM. Shared memory is
backed by system RAM and is not a fixed VRAM chip capacity. If a driver or an
older low-memory card is detected incorrectly, set the memory type explicitly.

The mod reads system information. It does not control clocks, fans, power limits
or GPU settings. Network rates come from local Windows interface counters,
summed over connected physical adapters; no traffic is inspected. Disk activity
and running apps are read only for the details panel when you turn it on. The mod
does not send telemetry or make internet requests.

LibreHardwareMonitor publishes its readings through a web server on your
computer. When the mod uses it, it asks `127.0.0.1` for the sensor list. That
request stays on the computer, carries no user name or password and never follows
a redirect. With **Automatic**, the mod sends it only while a temperature is
missing from the sources that come first. Without HWiNFO that is so on almost
every PC, also when LibreHardwareMonitor is not installed: the mod then asks
again every 30 seconds. To stop these requests, set **Temperature source** to
anything other than **Automatic** and **LibreHardwareMonitor**.

## Temperature providers

**Automatic** fills CPU and GPU temperatures separately and takes each one from
the first source that has it:

| Order | CPU temperature | GPU temperature |
| ---: | --- | --- |
| 1 | HWiNFO Shared Memory | HWiNFO Shared Memory |
| 2 | HWiNFO Gadget Registry | HWiNFO Gadget Registry |
| 3 | LibreHardwareMonitor | Windows display driver (D3DKMT) |
| 4 | Core Temp | LibreHardwareMonitor |
| 5 | Windows ACPI thermal zones | |

Every other choice reads only the source it names:

| Temperature source | What it reads |
| --- | --- |
| **Automatic** | The order above. |
| **HWiNFO automatic** | Shared Memory, then Gadget Registry. |
| **HWiNFO Shared Memory** | `Global\HWiNFO_SENS_SM2` only. The shared-memory interface targets HWiNFO 7.0 or newer. |
| **HWiNFO Gadget Registry** | `HKCU\Software\HWiNFO64\VSB` only. HWiNFO and Explorer must use the same Windows user. |
| **LibreHardwareMonitor** | CPU and GPU temperatures from its web server on this computer. |
| **Core Temp** | CPU temperature from its shared memory. Core Temp has no GPU temperature, so that field shows `--°C`. |
| **Windows native** | GPU temperature from the selected display driver through D3DKMT; CPU fallback from Windows ACPI thermal zones through PDH. |
| **Disabled** | Skips temperature collection and removes both temperature fields and their width. Usage, memory and enabled graphs keep working. |

Windows thermal zones can describe a motherboard, chassis, skin or
processor-related sensor. They are not always the CPU package temperature.
**Windows thermal zone filter** selects matching zone names. **Windows thermal
zone aggregation** uses their average by default, or the hottest zone if selected.
The Windows CPU fallback stays unavailable if the system exposes no thermal zones.

HWiNFO, LibreHardwareMonitor and Core Temp are optional and are not bundled with
the mod. Automatic CPU matching prefers `CPU (Tctl/Tdie)`, `CPU Die (average)` or
`CPU Package`. If LibreHardwareMonitor lists no package temperature, `Core Max`
is next. Some older Ryzen and Threadripper processors list `Tctl` and `Tdie`
separately, with `Tctl` 10-27°C higher; the mod then uses `Tdie`. GPU matching
prefers `GPU Temperature` for the selected adapter. On a multi-GPU system, use
the adapter and temperature filters if automatic matching picks the wrong
sensor. The temperature filters apply to HWiNFO and
LibreHardwareMonitor. If Windows has never supplied an adapter identity and no
adapter filter is set, HWiNFO uses its generic GPU-temperature match, and
LibreHardwareMonitor is used only if it lists a single graphics card.

An unavailable reading shows `--°C`. An old temperature is not kept as a current
reading. One missing provider does not stop the other metrics.
Shared Memory readings expire when HWiNFO's poll timestamp stops advancing or is
already too old. The limit allows three HWiNFO polling periods plus two seconds
of slack, with a five-second minimum. Automatic then tries the remaining sources.
Gadget Registry readings expire after 60 seconds without a key write. Registry
has no polling heartbeat, and HWiNFO skips writes when exported values do not
change, so an unchanged key may also expire while HWiNFO is running. Automatic
then tries the remaining sources; missing temperatures in HWiNFO-only modes
show `--°C`.
Use Shared Memory when constant temperatures must remain available. A new
Registry write restores readings, even if the selected temperature is unchanged.
LibreHardwareMonitor readings expire after five seconds or three update
intervals, whichever is longer. Core Temp publishes no timestamp, so the mod
stops using its data after a minute without any change in it.

## Setting up HWiNFO temperatures

Use HWiNFO when Windows cannot supply the temperature you want, or when you want
its CPU package sensor. Keep HWiNFO running. **Sensors-only** mode is enough.

### Shared Memory

1. Open HWiNFO **Settings**.
2. Under **General / User Interface**, enable **Shared Memory Support**.
3. Start or reopen the Sensors window.
4. Keep the mod on **Automatic**, or select **HWiNFO Shared Memory** to use only
   that interface.

The non-Pro HWiNFO64/ARM64 edition disables Shared Memory after 12 hours of
continuous use. Re-enable it manually, use Gadget Registry, allow the Windows
fallback, or use Pro. This limit belongs to HWiNFO; the mod does not bypass it.
See [HWiNFO's license comparison](https://www.hwinfo.com/licenses/).

### Gadget Registry

1. Open the Sensors window and **Sensor Settings**.
2. Open the **HWiNFO Gadget** tab and enable gadget reporting.
3. Mark the CPU and GPU temperature readings for **Report to Gadget** reporting
   (the sensor checkbox may be labelled **Report value in Gadget**).
4. Run HWiNFO and Explorer under the same Windows user.
5. Keep the mod on **Automatic**, or select **HWiNFO Gadget Registry**.

The [HWiNFO author's setup note](https://www.hwinfo.com/forum/threads/hwinfomonitor-version-confusion.9300/)
explains the Gadget tab and the registry location. If the wrong sensor is chosen,
set **CPU temperature sensor filter** or **GPU temperature sensor filter** to a
distinctive part of its HWiNFO name. Otherwise, leave the filters empty.

## Setting up LibreHardwareMonitor temperatures

[LibreHardwareMonitor](https://github.com/LibreHardwareMonitor/LibreHardwareMonitor)
is an open-source alternative without a 12-hour session limit. The mod reads it
through its web server, which is off until you turn it on. Use version 0.9.5 or
newer. Versions 0.9.3 and 0.9.4 also work, but they read CPU temperatures through
the WinRing0 driver, which
[Microsoft Defender reports as vulnerable](https://support.microsoft.com/windows/security/threat-malware-protection/microsoft-defender-antivirus-alert-vulnerabledriver-winnt-winring0)
and can block.

1. Run LibreHardwareMonitor. If it offers to install the PawnIO driver, accept:
   CPU temperatures need it.
2. Turn on **Options > Remote Web Server > Run**.
3. Keep the mod on **Automatic**, or select **LibreHardwareMonitor** to use only
   that program.
4. To start it with Windows, turn on **Run On Windows Startup**, **Start
   Minimized** and **Minimize To Tray** under **Options**.

To check the server, open `http://127.0.0.1:8085/data.json` in a browser on the
same computer. You should see text with the names of your sensors. If you don't:

- If you changed the port in LibreHardwareMonitor, enter the same number in
  **LibreHardwareMonitor port**.
- If the page says **Bad Request - Invalid Hostname**, the server is bound to an
  address of your local network. Open **Options > Remote Web Server > Interface /
  Port** and choose `127.0.0.1` if it is listed, otherwise `0.0.0.0`, which means
  every address of this computer and is the default. Version 0.9.4 lists neither
  of them, so update it.
- After changing the port or address, turn **Run** off and on again.
- Leave authentication off. The mod does not send a user name or password.

The mod matches a graphics card by its name. If LibreHardwareMonitor lists two
identical cards, their names do not tell which one Windows uses, so the mod shows
neither. Set **GPU temperature sensor filter** to the identifier of one of them,
for example `gpu-nvidia/1`. Identifiers are the `SensorId` values on the page
above.

## Setting up Core Temp temperatures

[Core Temp](https://www.alcpu.com/CoreTemp/) reads only the CPU. The mod shows its
hottest core.

1. Run Core Temp 1.21 or newer and keep it open. Earlier versions are affected
   by CVE-2026-109836.
2. Keep the mod on **Automatic**, or select **Core Temp** to use only that
   program.

The mod reads Core Temp's standard shared memory. It does not use the separate
**Enable global shared memory (SNMP)** option.

## Settings reference

### Layout and sampling

| Setting | What to change |
| --- | --- |
| **Widget width** | Preferred full-layout width with all fields enabled, including side padding. Range: 330-800 logical pixels; default: 410. Hidden temperatures reduce it; graph-free and compact layouts use measured content width. |
| **Preferred layout** | Full (default), Without graphs, Compact two rows, or Compact one row. Automatically fits a more compact view when needed and restores your choice when space returns. |
| **Show CPU graph** | On by default. Controls CPU history in Full layout; CPU percentage remains visible. |
| **Show GPU graph** | On by default. Controls GPU history in Full layout; GPU percentage remains visible. Disabling both graphs releases their shared column space. |
| **Left offset** | Preferred horizontal position before dragging. Nonnegative logical pixels; default: 10. |
| **Taskbar monitor** | Initial display, range 1-32. Monitor 1 is primary; the rest follow their position in the virtual desktop and may differ from Windows numbering. |
| **Show on all monitors** | Off by default. Adds a read-only copy of the widget to every other monitor's taskbar. Each copy uses its own taskbar theme and responds to layout changes independently of metric sampling, including on other UI threads. Copies use that monitor's saved position or Left offset and never reserve space before Start. |
| **Move widget hotkey** | Disabled by default. Set an unused combination to enter move mode. **Move** in the details panel works without it. |
| **Open the details panel by clicking the widget** | Off by default. A click shows which apps load the PC. While it is on, CPU usage is the share of time the processor is busy. |
| **Keep the details panel ready** | On by default. Reads the running apps all the time, so the panel is complete right after a click and shows the last minute. Off: the apps are read only while the panel is open. Has no effect without the details panel. |
| **Reserve space before the Start button** | Allows the button group to shift when a safe reservation fits. Off by default. |
| **Reserved space gap** | Gap after a reservation. Range: 0-100 logical pixels; default: 8; effective minimum: 6. |
| **Update interval** | Collection interval, 1-10 seconds; default: 1. |
| **Graph history** | CPU/GPU history, 15-180 seconds; default: 60. |
| **Show network speed** | Off by default. Adds download and upload rates after RAM/VRAM. The widget grows by this column's measured width, in addition to Widget width. |
| **Network speed unit** | Bytes per second (1024-based KB/s, MB/s, GB/s; default) or bits per second (1000-based Kbps, Mbps, Gbps). |

### Appearance

| Setting | What to change |
| --- | --- |
| **Font size** | Range: 9-13 logical pixels; default: 11. |
| **Font family** | Default: Segoe UI Variable Text. Keep a compact font or increase the widget width. |
| **Adapt colors to the taskbar theme** | On by default. Follows light, dark and Windows high-contrast colors. |
| **Text color** | Manual text color when adaptive colors are off. Empty uses the system color. |
| **Graph and bar color** | Manual color for CPU/GPU graphs and RAM/VRAM bars. |
| **Warning color** | Manual color for warning readings. |
| **Critical color** | Manual color for critical readings. |
| **Text opacity** | Default: 96%. Labels are slightly dimmer; high contrast keeps important content fully visible. |

### Alerts and sensors

| Setting | What to change |
| --- | --- |
| **CPU temperature warning** | Default: 75°C. |
| **CPU critical temperature** | Default: 85°C. |
| **GPU temperature warning** | Default: 80°C. |
| **GPU critical temperature** | Default: 90°C. |
| **Memory usage warning** | RAM/VRAM warning; default: 80%. |
| **Critical memory usage** | RAM/VRAM critical level; default: 90%. |
| **GPU adapter filter** | Partial Windows adapter name. Empty selects the GPU with the most dedicated VRAM. |
| **GPU memory type** | Automatic, Dedicated VRAM or Shared GPU memory. |
| **Memory decimals** | How RAM and VRAM sizes are rounded. By default VRAM totals are exact and RAM totals show the installed size. See Metrics and alerts. |
| **Temperature source** | The provider modes listed above; default: Automatic. |
| **LibreHardwareMonitor port** | Port of its web server, 1-65535; default: 8085. An invalid number means the default. |
| **Windows thermal zone filter** | Partial zone name for the Windows CPU fallback. |
| **Windows thermal zone aggregation** | Average or Hottest; default: Average. |
| **CPU temperature sensor filter** | Partial HWiNFO or LibreHardwareMonitor CPU sensor name. |
| **GPU temperature sensor filter** | Partial HWiNFO or LibreHardwareMonitor GPU sensor name, or a LibreHardwareMonitor identifier such as `gpu-nvidia/1`. |

Manual text, graph and alert colors apply when adaptive colors are off. A critical
threshold is kept above its warning threshold. Alerts only change the display.

## Troubleshooting

| What you see | What to check |
| --- | --- |
| Temperature stays at `--°C` | Windows may not expose that sensor. Set up HWiNFO, LibreHardwareMonitor or Core Temp and confirm it is running. Leave Automatic mode on. |
| LibreHardwareMonitor is running, but its temperatures are missing | Turn on Options > Remote Web Server > Run and open `http://127.0.0.1:8085/data.json`. Check the port and network address, and turn authentication off. If only the CPU temperature is missing, restart the program and accept the PawnIO driver. The Windhawk log names the reason. |
| HWiNFO stops after about 12 hours | Re-enable Shared Memory, use Gadget Registry, switch to LibreHardwareMonitor or Core Temp, or let Automatic use Windows readings. |
| GPU temperature belongs to another card | Set GPU adapter filter, then GPU temperature sensor filter if needed. |
| GPU or VRAM stays at `--` after a driver update | Allow up to one minute for adapter refresh or a fresh-counter probe, plus a few samples to establish a baseline. Check the Windhawk log; reload the mod if Windows still supplies no valid readings. |
| Integrated-GPU memory looks too large | Automatic shows the Windows shared-memory limit. Select Dedicated VRAM only if you want the reserved carve-out. |
| An old 512 MB discrete card is shown as shared | Set GPU memory type to Dedicated VRAM. Automatic detection can mistake an old low-memory card for an integrated GPU. |
| Graphs or memory capacities disappeared | Check Preferred layout and the graph switches. Otherwise the widget selected an adaptive layout; enabled details return when space allows. See Adaptive layouts. |
| The widget changed row count | Preferred layout sets the starting shape. A low taskbar can require one row; limited width can require two. Your preferred shape returns when it fits. |
| The widget is hidden | The available gap must fit the readability limits and side clearance. Check width, font and the Windhawk log. Try another position or Reserve space. |
| The widget is on the wrong display | Check Taskbar monitor or drag it to the required taskbar. Home, then Enter, clears positions saved by dragging. |
| The hotkey does nothing | Check Move widget hotkey and the log. Choose another combination if it is invalid or already registered. |
| The move frame turns red | The target has no ready taskbar or no readable space. Move to a usable area before pressing Enter. |
| Another taskbar mod overlaps it | Only discoverable XAML bounds are mapped. Custom drawing or separate windows may need a different position or a compatibility fix. |

The Windhawk log records provider changes, adapter selection, counter recovery,
placement errors, sensor mismatches and why LibreHardwareMonitor cannot be read.
It does not print every sample.

## Compatibility

The mod is built with Windhawk **1.7.3** for Windows 11, including build 26300
(26H2). The widget targets horizontal primary and secondary taskbars. x64 and
ARM64 builds pass; ARM64 hardware has not been checked.

Placement and editing pass isolated XAML/Win32 tests. Live secondary taskbar
creation/removal, top taskbars, mixed-DPI moves, physical unplug/reconnect,
restart persistence and most Taskbar Styler presets have not been checked in
Explorer. The [release notes](docs/releases) list what was checked for each version.

LibreHardwareMonitor and Core Temp support is covered by isolated tests with
sample data. It has not been checked with the running programs.

The normal widget uses native taskbar XAML. Move mode uses a temporary Win32
window. It does not use XAML Diagnostics. Display changes recheck the target even
when the number of monitors stays the same. Wider fonts need more free space and
can select a compact layout or hide the widget if no readable layout fits.

## Install

Search for **Taskbar System Info** in Windhawk and select **Install**.
To use this repository's source directly:

1. Open Windhawk and select **Create a new mod**.
2. Replace the generated source with [taskbar-system-info.wh.cpp](taskbar-system-info.wh.cpp).
3. Select **Compile Mod** and enable it.

## Development and verification

Run from PowerShell:

```powershell
python .\tests\validate-source.py
.\build.ps1
.\build.ps1 -Architecture aarch64 -OutputDirectory .\build-arm64
.\tests\run-metrics-smoke.ps1
.\tests\run-panel-smoke.ps1
.\tests\run-regression.ps1
.\tests\run-ui-smoke.ps1
```

The source validator uses the Python standard library. Builds use the compiler
and architecture-specific engine library bundled with Windhawk.
VS Code uses `.vscode/c_cpp_properties.json` for C++23 IntelliSense with Windhawk's
Clang compiler, headers and Windows/mod defines. It expects Windhawk under
`%ProgramFiles%\Windhawk`; adjust `compilerPath` and `includePath` for a custom
installation. Python validation supports strict type checking.

The regression suite includes the production module with fake provider APIs and
Windhawk storage. Its checks cover graph gaps, sampling deadlines, HWiNFO
reordering, sparse registry entries, locale-independent numbers, GPU-query
recovery, placement, spacing, hotkeys, saved profiles, cancellation and rollback.
The LibreHardwareMonitor client also runs against a small server on an ephemeral
loopback port that refuses, stays silent, drips, redirects, asks for credentials,
floods, or sends truncated and malformed data. Failed allocations in the worker
threads are simulated as well.
It includes 100,000 generated placement/serialization/confirmation cases and
invalid-engine recovery with a separate, delayed rate-counter probe.
Native callbacks run on private hidden windows.

The XAML smoke test renders the real widget into an isolated XAML Island. It
checks transformed and hidden controls, stretched containers, shrinking and
restoration, external margins, reservation rollback, stable layout and geometry
cache reuse. Move checks include real alpha upload to a hidden layered window,
live readings during dragging, glass only during an active drag, the transparent
normal widget, the hand cursor, red invalid feedback, compact
cells at font size 13, text alignment, opacity restoration and graphics cleanup.
It also checks all four adaptive layouts across 20/24/30/38/48-DIP heights,
different free widths and fonts 9/11/13, including maximum values, stable layout
reuse and matching native previews at 100-200% DPI. Adaptive PNGs include dark,
light and simulated Windows contrast palettes. Another 200,000 generated
geometries use measured XAML/GDI+ font metrics to verify confirmed placement.
A reserved compact placement is
applied, verified, persisted in process-local storage and reloaded without
changing its layout or position. Its PNGs are written to
`build-ui-smoke`; selected images are copied into `assets`. Files starting with
`documentation-` use the workstation readings shown above. The separate boundary
renders retain maximum test values, including 200°C and 1024 GiB; they are not
used in the screenshot gallery.

The panel smoke test reads the programs and drives of this computer for about a
minute and prints totals, refresh times and what the apps cost while no panel is
open.

The XAML smoke test also opens the details panel with synthetic apps. It checks updates in
place, sorting, keyboard use, both languages, themes and settings changes, a
second taskbar, and that nothing is left after 20 removals with the panel open.
The panel's window is kept off the screen and Task Manager is not started.
`.\tests\run-ui-smoke.ps1 -LivePanel <folder>` shows real apps in the panel
instead, checks that the shown rows add up to the shown totals, and saves
pictures to that folder.
`.\tests\run-ui-smoke.ps1 -PanelPictures <folder>` draws the panel's pictures and
the recording on this page. They show the real panel with made-up apps, so no
program of your computer gets into them. Give a changed picture a new file name:
the Windhawk catalog keeps the first file it sees at an address.

The test also closes a stand-in taskbar, its XAML and its thread in 21 orders,
each in a process of its own. The widget must let go in all of them, keep working
on a taskbar that stays, come back on a new one and leave nothing when the mod is
unloaded.

These isolated checks do not inject Explorer, change desktop DPI or prove a
physical move between monitors with different taskbar heights.

The Styler fixture checks columns 0/1/3 in a content-sized dock, bounded width,
`Auto` dimensions without competing width writes, zero column-width metadata,
resizing, stretched frames in an ancestor's Auto column, and theme removal.
It also restores Styler's captured numeric dimensions before reapplying a theme,
checks equal/weighted Star slots, fresh definitions and capped Pixel columns,
and checks that the inner Viewbox fits its allocated slot.
The border fixture uses a real composition backdrop effect and checks the
square border clip, render-only radius/brush transitions and callback teardown
on both primary and secondary hosts. Fault injection checks secondary revocation retry, partial-attach recovery,
stopped native callbacks after failed XAML cleanup, and owner-thread cleanup
after native window destruction. Coordinator checks cover timer consumption of
shared samples, no repeated discovery during stable updates, bounded readiness
retries, display-change recovery and XAML root replacement.
It does not establish
the final backdrop pixels in Explorer; that requires a live full-theme check.
See the [TaskbarTweaks verification record](docs/issue-6174-verification.md)
for the separate live observations and their limits.

The metrics smoke test reads live Windows counters and adapter interfaces. It
checks adapter selection, counter identity, ranges and available thermal zones.
It checks both the array status and each matching value's `CStatus`; injected
engine failures must exit with code 5. Missing engine instances count as idle
0% only when the selected adapter's memory counter supplies a valid reading.
It does not simulate a driver replacement or a physical monitor change.

LibreHardwareMonitor is read on a separate thread that exists only while its
readings are needed. It asks half a second before the sample that shows the
answer. One three-second limit covers the whole request, unloading interrupts it
at any point, and a sample only copies the last reading. Failed requests are
repeated after 2, 4, 8, 16 and then every 30 seconds.

Collection runs on a worker thread and the UI consumes completed snapshots. CPU
and GPU queries are separate, so GPU recovery does not reset CPU readings.
Graphs use timestamps; a bounded queue keeps the latest 256 samples when the UI
is busy. Sampling uses deadlines rather than adding collection time to every
interval. Theme, layout and display notifications update the widget; its fallback
UI timer follows the configured sampling interval.

The normal GPU adapter refresh interval is 60 seconds. A changed LUID or
three consecutive hard counter errors can rebuild the GPU query, with a recovery
cooldown. Missing memory readings also trigger a separate fresh-query check;
only a working fresh reading replaces a stale query. Three consecutive samples
with matching but invalid engine values and working memory start a fresh engine
probe. Its baseline and rate sample are collected on separate worker ticks,
at least one update interval apart; only a valid rate triggers recovery. Fresh
probes are limited to one per minute, and invalid values never count as idle.
A parked or unavailable GPU is not repeatedly reset. CPU and RAM stay visible while GPU counters establish
a new baseline. Missing engine and memory readings show `--%`; a valid memory
reading with no engine instances can show idle 0%.

Native GPU-temperature errors have their own retry path. Unsupported or invalid
temperature queries retry once per minute; other failures back off from 5 to 60
seconds. A fresh temperature handle allows recovery even if the adapter LUID
stays the same. A new LUID or settings reload clears the delay. HWiNFO caches
check sensor identities; reordered readings are reselected in the same sample.
Partial discovery retries briefly before returning to the normal 60-second
Shared Memory or 30-second Registry scan. Invalid layouts are rejected and
logged. Shared Memory freshness is checked before copying sensor tables;
expired publications skip the copy and discovery resumes when polling returns.
Registry write times are checked before and after reading to reject concurrent
changes. Numeric parsing and displayed decimals do not depend on Explorer's locale.

See [the 1.12.1 release notes](docs/releases/1.12.1.md),
[the 1.12.0 release notes](docs/releases/1.12.0.md),
[the 1.11.0 release notes](docs/releases/1.11.0.md),
[the 1.10.0 release notes](docs/releases/1.10.0.md),
[the 1.9.2 release notes](docs/releases/1.9.2.md),
[the 1.9.1 release notes](docs/releases/1.9.1.md),
[the 1.9.0 release notes](docs/releases/1.9.0.md),
[the layout preference verification record](docs/layout-preferences-verification-2026-10-21.md),
[the refreshed 1.8.1 release notes](docs/releases/1.8.1.md),
the [October 18 review corrections and live check](docs/review-resolution-2026-10-18.md),
the [1.7.1 upstream review fixes and remaining physical checks](docs/review-resolution-2026-10-04.md),
[the placement verification record](docs/placement-verification-2026-10-04.md)
for the checks and remaining Explorer scenarios, and
[the metrics review record](docs/review-resolution-2026-09-17.md) for provider
behavior and tradeoffs. Automated checks do not replace live hardware tests.

## Contributing and support

See [CONTRIBUTING.md](CONTRIBUTING.md) for development checks and pull requests,
[SUPPORT.md](SUPPORT.md) for setup questions and bug reports, and
[SECURITY.md](SECURITY.md) for reporting suspected vulnerabilities.

## Credits and license

Taskbar discovery and thread dispatch follow
[Multirow taskbar for Windows 11](https://github.com/ramensoftware/windhawk-mods/blob/main/mods/taskbar-multirow.wh.cpp)
by Michael Maltsev (`m417z`). Native GPU temperature collection follows his
[Taskbar Clock Customization implementation](https://github.com/m417z/my-windhawk-mods/commit/861920df6380f4c13abec5d9226362c4725e8362).
Secondary-taskbar discovery is adapted from
[Taskbar Fluent Media Player](https://github.com/Salyts/Taskbar-Fluent-Media-Player)
by Salyts.

[Cristian Figueiredo dos Santos](https://github.com/eusouocristian)
(`eusouocristian`) proposed LibreHardwareMonitor and Core Temp support and wrote
its first version.

Released under [GPL-3.0](LICENSE).
