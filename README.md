# ![btop4win+++](Img/logo.png)

![Windows](https://img.shields.io/badge/-Windows-red?logo=windows)
![Usage](https://img.shields.io/badge/Usage-System%20resource%20monitor-yellow)
![c++20](https://img.shields.io/badge/cpp-c%2B%2B20-green)
![latest_release](https://img.shields.io/github/v/release/philspins/btop4winplus?label=release)



## Index

* [News](#news)
* [Documents](#documents)
* [Description](#description)
* [Features](#features)
* [Themes](#themes)
* [Prerequisites](#prerequisites) (Read this if you are having issues!)
* [Screenshots](#screenshots)
* [Keybindings](#help-menu)
* [Installation](#installation)
* [Compilation](#compilation)
* [Configurability](#configurability)
* [License](#license)

## News

##### 24 December 2026 - btop4win+++

The original btop4win project has not been updated for over a year, so this fork continues it
under a new name: **btop4win+++**. It is still based on the work of
[aristocratos](https://github.com/aristocratos/btop4win) and keeps the original license and
credits. The executable, config file and theme folder keep their `btop4win` names, so
existing setups keep working.

##### 26 December 2026 (v1.1.2)

Release v1.1.2

Settings and the log are now stored in `%APPDATA%\btop4win` so they survive reinstalls and upgrades.

##### 26 December 2026

Release v1.1.1

Fixes the GPU build failing to start when launched through the winget command alias.

##### 25 December 2026

Release v1.1.0

First release of btop4win+++, available as a standard and a GPU zip (see Releases). winget manifests
are in `packaging/winget`.

##### 24 December 2026

Added a dedicated GPU panel with load history and a right-hand summary of clock speed,
temperature, load, and **VRAM** usage. GPU memory is no longer displayed in the memory
panel, and GPU monitoring settings now have their own options tab.

The default dashboard (preset `0`) places CPU and GPU on the top row, memory and a
separate disk panel on row 2, and network on row 3. Processes are hidden by default;
press `4` to toggle a full-height process sidebar on the right. Keys `5` and `6`
toggle the GPU and disk panels.

Added a **Layouts** options tab for creating persistent custom row-and-column layouts
and saving presets. Legacy presets remain supported. Existing configurations can
switch to the new dashboard by selecting preset `0`.

GPU monitoring still requires the Libre Hardware Monitor build. Native Windows/LHM
testing of these changes is pending.

Dashboard refinements: menu, preset, core-view and refresh controls plus the clock and battery
now live on their own row at the very top. CPU and GPU clock and temperature sit in the upper
right of their boxes, and the CPU and GPU boxes split the row 50/50 to line up with memory and
disk. The CPU core list can be set to auto, show or hide (`x`, `cpu_core_view`). The disk panel
shows read/write graphs per drive; `v` / `shift + v` rotates through "All" and each drive. The
memory box has per-item toggles and five styles (`mem_view`: default, tall, block, bar, combined).
When no sensor is available from Libre Hardware Monitor, GPU clock (Intel IGCL) and CPU/GPU
temperature and CPU clock (Windows performance counters and thermal zones) are used instead.
The build script now builds against LibreHardwareMonitorLib 0.9.6, which no longer triggers a
Windows Defender warning for the old WinRing0 driver.

##### 12 October 2025

Release v1.0.5

Updated LibreHardwareMonitor to latest version (0.9.4), ~~should fix issues with Windows 11 false positive virus detection on start~~ (Not fixed yet).

##### 29 August 2022

Release v1.0.1

Changed from using OpenHardwareMonitor to LibreHardwareMonitor and using an intermediary DLL to export functions directly into btop4win.

Made some fixes for detecting GPU memory on integrated GPU's and overall detection for Ryzen Mobile chips.

The 2 available packages are now:

* btop4win:

    Has no support for GPU monitoring, CPU temperature monitoring and does not have accurate CPU clock monitoring.
    
    Does not require admin rights to run. (But it's still higly recommended to run as admin, otherwise some process information will be missing.)

* btop4win-LHM

    Has full GPU monitoring, etc. using Libre Hardware Monitor, DLL's included in the package, ([source](https://github.com/aristocratos/LHM-CppExport)).

    Requires admin rights to run.

##### 28 August 2022

Release of btop4win v1.0.0

There are 2 packages to choose from in the releases: btop4win and btop4win-OHMR.

* btop4win:

    Has no support for GPU monitoring, CPU temperature monitoring and does not have accurate CPU clock monitoring. But it does not require admin rights to run.

* btop4win-OHMR:

    Has full GPU monitoring, etc. using a modified version of Open Hardware Monitor Report included in the package, ([source](https://github.com/aristocratos/openhardwaremonitor)).

    It does however requires admin rights to run.

    It currently works by messaging by a text file which isn't ideal.

    Ideas and code contributions for optimizing the communication between the C# code of Open Hardware Monitor Report and the C++ code of btop4win are very welcome!

##### 27 Mars 2022

Started working on btop4win...

<details>
<summary>More...</summary>

Nothing here...

</details>

## Documents

**[CHANGELOG.md](CHANGELOG.md)**

**[CONTRIBUTING.md](CONTRIBUTING.md)**

**[CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md)**

## Description

Resource monitor that shows usage and stats for processor, memory, disks, network, processes and services.

Windows version of [btop++](https://github.com/aristocratos/btop) which is the C++ version and continuation of [bashtop](https://github.com/aristocratos/bashtop) and [bpytop](https://github.com/aristocratos/bpytop).

Needs Windows 10 version 1607 (Anniversary Update) for ANSI escape sequences to work in the standard terminal (CMD).

Will run on Windows 7 or later but requires custom terminal software that supports ANSI escape sequences.

Notes:

The default symbols for graphs are set to TTY by default for best compatibility with Windows CMD fonts, for braille and block symbols get custom fonts.

See [Cascadia Code](https://github.com/microsoft/cascadia-code) for a font that includes the braille symbols.

A recommended terminal if you're not running Windows 11 (Where it's included by default): [Windows Terminal](https://github.com/microsoft/terminal)

## Features

* Easy to use, with a game inspired menu system.
* Full mouse support, all buttons with a highlighted key is clickable and mouse scroll works in process list and menu boxes.
* Fast and responsive UI with UP, DOWN keys process selection.
* Function for showing detailed stats for selected process/service.
* Ability to filter processes/services.
* Easy switching between sorting options.
* Tree view of processes.
* Terminate processes.
* Start/stop/pause/continue services
* Set start-type for services
* UI menu for changing all config file options.
* Auto scaling graph for network usage.
* Shows IO activity and speeds for disks
* Dedicated GPU panel and custom row/column dashboard layouts
* Per-drive disk read/write graphs, switch drives with `v`
* Memory box styles (`mem_view`) and per-item toggles
* Battery meter
* Selectable symbols for the graphs
* Custom presets
* And more...

## Themes

Btop4win+++ uses the same theme files as btop++, bpytop and bashtop (some color values missing in bashtop themes) .

See [themes](https://github.com/aristocratos/btop/tree/master/themes) folder for available themes.

Themes are located in the themes folder in the same location as btop4win.exe. Your own themes can go in
`%APPDATA%\btop4win\themes`, they are listed together with the bundled ones.

Let me know if you want to contribute with new themes.

## Prerequisites

For best experience, a terminal with support for:

* 24-bit truecolor
* 256-color terminals are supported through 24-bit to 256-color conversion when setting "truecolor" to False in the options or with "-lc/--low-color" arguments.
* 16 color TTY mode will be activated if a real tty device is detected. Can be forced with "-t/--tty_on" arguments.
* Wide characters (Are sometimes problematic in web-based terminals)

Also needs a UTF8 locale and a font that covers:

* Unicode Block “Braille Patterns” U+2800 - U+28FF (Not needed in TTY mode or with graphs set to type: block or tty.)
* Unicode Block “Geometric Shapes” U+25A0 - U+25FF
* Unicode Block "Box Drawing" and "Block Elements" U+2500 - U+259F

* Recommended: [The new Windows Terminal](https://github.com/microsoft/terminal)

### **Notice (Text rendering issues)**

* If you are having problems with the characters in the graphs not looking like they do in the screenshots, it's likely a problem with your font not having support for some characters used (braille characters etc.).

* See [Cascadia Code](https://github.com/microsoft/cascadia-code) or [Terminess Powerline](https://github.com/ryanoasis/nerd-fonts/tree/master/patched-fonts/Terminus/terminus-ttf-4.40.1) for examples of fonts that includes the needed symbols.

## Screenshots

#### Main UI showing details for a selected process, font: [Terminess Powerline](https://github.com/ryanoasis/nerd-fonts/tree/master/patched-fonts/Terminus/terminus-ttf-4.40.1)

![Screenshot 1](Img/normal.png)

#### Main UI showing details for a selected service, font [Input Mono Compressed](https://input.djr.com), theme OneDark

![Screenshot 2](Img/services.png)

#### Main UI with TTY graph symbols using CMD Raster fonts

![Screenshot 3](Img/tty.png)

#### Layouts and graph styles

Everything below is configurable from the options menu, the layout and graph style can be mixed freely.

##### Dashboard with TTY graph symbols

![Dashboard with TTY graphs](Img/dashboard-tty.png)

Default dashboard (`cpu,gpu/mem,disk/net`) with `graph_symbol = "tty"`, which only uses shading characters and works in
any font. The cpu core list is on `auto` (hidden when it would squash the graph) and the memory box uses the compact
`default` style with graphs, the Total line and the page file (`show_page`) enabled.

##### Dashboard with braille graphs

![Dashboard with braille graphs](Img/dashboard-braille.png)

The same dashboard with the default braille graph symbol and cpu cores on `auto`.

##### CPU core list with the combined memory view

![CPU cores and combined memory graph](Img/classic-cores-combined.png)

GPU and disk panels hidden (keys `5` and `6`), so the disks are shown inside the memory box. `cpu_core_view = "show"`
lists every core, the refresh rate is set to 100 ms and the memory box uses `mem_view = "combined"`: one stacked history of
used and cached memory (plus the page file when `show_page` is on) with a legend underneath.

##### GPU panel, split cpu graph and combined memory

![GPU panel with split cpu graph](Img/gpu-combined-mem.png)

GPU panel shown with the disk panel hidden. The cpu graph is split into an upper and a lower half (user above, kernel
below), `cpu_core_view = "hide"` gives the graphs the whole box, and memory uses `mem_view = "combined"` with braille symbols.

##### Block graphs with bar-style memory

![Block graphs with bar memory](Img/block-bar-mem.png)

`graph_symbol = "block"` for every box, the dedicated disk panel with per drive read/write graphs (`graph_symbol_disk`) and
`mem_view = "bar"`: each memory item (Used, Available, Cached, Commit) gets a solid bar for the current value above its
history graph. The Total line is shown.

##### Block graphs with a single memory item

![Block graphs with only Used memory](Img/block-used-only.png)

Same block style with the memory box reduced to a single item: `mem_show_total`, `mem_show_available`, `mem_show_cached` and
`mem_show_commit` are off, so the Used graph gets all the available height. The battery meter, remaining time and clock are
on the title row at the top.

##### Minimum size

![Minimum terminal size](Img/minimum-size.png)

The dashboard at roughly its minimum size (100 columns). The cpu and gpu boxes split the row 50/50 to line up with the memory
and disk row, `cpu_core_view = "hide"` gives the graphs the whole cpu box and the memory box shows only the Used item. The
disk panel is hidden, so the disks are shown inside the memory box. Refresh rate is 1400 ms.

##### Process sidebar without the GPU panel

![Process sidebar, no GPU](Img/process-sidebar.png)

Press `4` to show the process list as a full-height sidebar. The GPU panel is hidden (key `5`), so the cpu box uses the whole
row and, with `cpu_core_view = "auto"`, lists the cores that fit under its graph. Memory uses the default style with graphs for
Used, Available, Cached and Commit, the disks are shown inside the memory box and the refresh rate is 200 ms.

#### Options-menu

GPU monitoring settings are grouped under the GPU tab (press `3` in the options menu) and disk settings under the disk tab (`5`).
The GPU panel shows load history and a right-hand summary of clock, temperature, load,
and **VRAM** usage. GPU monitoring still requires the Libre Hardware Monitor build.

The default dashboard (preset `0`) places CPU and GPU on row 1, memory and disk on
row 2, and network on row 3. Processes are hidden by default; press `4` to toggle
a full-height right sidebar. Keys `5` and `6` toggle GPU and disk respectively
(`1`/`2`/`3` still toggle CPU/memory/network).

Use the **layouts** tab (`8` in options) to create a custom row-and-column layout.
Edit `layout_rows`: commas separate columns and `/` separates rows, for example
`cpu,gpu/mem,disk/net` or `gpu,cpu/net/mem,disk`. Changes are saved to the configuration.
Use `shown_boxes` to choose visible panels; hidden panels collapse and newly enabled
panels absent from the layout are appended as rows. `proc` is always a separate
right sidebar in row mode, not a row entry.

To save multiple layouts, edit `presets` in the layouts tab and separate layouts
with spaces, for example `cpu,gpu/mem,disk/net cpu/net`. Press `p`/`P` outside the menu
to cycle them. Legacy `box:P:G` presets remain supported; their positioning options
apply with `row_layout = False` and the GPU/disk panels hidden. Existing configurations
retain their `shown_boxes`; select preset `0` to switch to the new dashboard.

The dashboard requires at least 100 columns by 24 rows, or 144 columns with processes.
Custom layouts calculate their minimum terminal size from the selected panels.

![Screenshot 4](Img/options-menu.png)

#### Help-menu

![Screenshot 5](Img/help-menu.png)

## Installation

1. Make sure you have the latest MSVC Runtime Libraries installed: https://aka.ms/vs/17/release/vc_redist.x64.exe

2. Download the package of choice from the latest [release](https://github.com/philspins/btop4winplus/releases/latest):

    * `btop4winplus-gpu-<version>-x64.zip` (**GPU** build): GPU and CPU sensors (clock, temperature, load, VRAM) through
      Libre Hardware Monitor. Requires admin rights to run.
    * `btop4winplus-<version>-x64.zip` (standard build): no GPU monitoring or CPU temperature, does not require admin rights.

3. Extract the folder anywhere and run btop4win.exe. A `.sha256` file is published next to each zip.

### Package managers

#### Scoop

The Scoop packages below install the original, no longer maintained btop4win, not btop4win+++.

* [`btop`](https://scoop.sh/#/apps?q=btop&s=0&d=1&o=true)
  ```powershell
  scoop install btop
  ```
* [`btop-lhm`](https://scoop.sh/#/apps?q=btop-lhm&s=0&d=1&o=true)
  ```powershell
  scoop install btop-lhm
  ```

## Compilation

### Command line (recommended)

`build.ps1` builds the solution without opening Visual Studio, and downloads the LibreHardwareMonitor
dependencies for you.

Requirements: Visual Studio 2022 or newer, or its Build Tools, with the "Desktop development with C++" workload
including the **C++ ATL** component (needed for `atlstr.h`), plus Git if you use `-BuildLhmFromSource`.

```powershell
.\build.ps1                                  # Release-GPU, x64 (default)
.\build.ps1 -Configuration Release           # no LibreHardwareMonitor, nothing is downloaded
.\build.ps1 -Clean                           # rebuild from scratch
.\build.ps1 -ForceDownload                   # refresh the files in .\external
.\build.ps1 -BuildLhmFromSource              # build LHM-CppExport yourself instead of downloading a release
.\build.ps1 -InstallMissingComponents        # install the C++ ATL component if missing (run as Administrator)
```

What it does:

1. Finds MSBuild with `vswhere`, preferring a Visual Studio install that has the C++ ATL component, and picks the
   matching platform toolset automatically.
2. For `Release-GPU` and `Debug-GPU` (the GPU builds), clones LHM-CppExport, points it at a current LibreHardwareMonitorLib
   (`-LhmVersion`, default 0.9.6) and builds it, then places the resulting `.dll` and `.lib` files in `external`.
   Version 0.9.5 and later use the PawnIO driver instead of WinRing0, so Windows Defender no longer reports
   `VulnerableDriver:WinNT/Winring0` when the tool starts. Pass `-UseReleaseBinaries` to download the prebuilt
   (older, 0.9.4) release instead. Downloads are cached in `.build-cache` (ignored by git).
3. Builds `btop4win.sln` and prints the path of the resulting exe, for example `x64\Release-GPU\btop4win.exe`.

`-Configuration` accepts `Debug`, `Release`, `Debug-GPU` and `Release-GPU`, and `-Platform` accepts `x64` (default) or `Win32`.
The `-GPU` builds require administrator rights to run. If the build fails at the link step with "cannot open file",
close any running copy of btop4win first.

To run an `-GPU` build inside an existing (non-elevated) terminal such as the VS Code terminal, use Windows 11's built-in
`sudo` (enable it under Settings > System > For developers): `sudo .\x64\Release-GPU\btop4win.exe`.

GPU clock and temperature for Intel Arc/Xe graphics are read through the Intel driver (`ControlLib.dll`), so no extra
download is needed for them.

LibreHardwareMonitor 0.9.5 and later use the PawnIO driver for CPU sensor access (`winget install PawnIO` installs it).
Without it some CPU sensors may be missing; CPU clock and temperature then fall back to the Windows counters.

### Releases

The `build` workflow ([.github/workflows/build.yml](.github/workflows/build.yml)) builds both configurations on every push and
pull request and attaches the zips as workflow artifacts. Pushing a version tag publishes a GitHub release with both zips:

```
git tag v1.1.0
git push origin v1.1.0
```

To package locally: `.\build.ps1 -Configuration Release-GPU` followed by `.\scripts\package.ps1 -Configuration Release-GPU`
(zips and checksums end up in `dist`).

### Manual build

1. (Optional) For compiling with LibreHardwareMonitor support:

    * Either download latest release from https://github.com/aristocratos/LHM-CppExport and place the "external" folder in btop4win top folder, or:

    * 1. Clone https://github.com/aristocratos/LHM-CppExport and open the solution

    * 2. Build Release x64 configuration for CPPdll

    * 3. Copy all .dll and .lib files from "x64/Release" to "external" folder in top-level of btop4win

2. btop4win

    * 1. Clone the repository or download source package from latest release.

    * 2. Open solution with Visual Studio 2022.

    * 3. Choose between Debug, Release and Release-GPU configurations.

    * * (Release-GPU sets admin requirement on the binary, LHM_Enabled declaration and needs LHM-CppExport dll's and .lib in "external" folder).

    * 4. Build solution.

The platform-independent layout checks can be run with
`g++ -std=c++20 -Isrc tests/layout_test.cpp -o layout_test` followed by `./layout_test`.

## Configurability

All options changeable from within UI.
Config and log files are stored in `%APPDATA%\btop4win` (set the `BTOP4WIN_CONFIG_DIR` environment variable to use another
folder), so settings survive reinstalls and upgrades. A `btop.conf` next to btop4win.exe from an older version is copied
there on the first start.

#### btop.conf: (auto generated if not found)

```bash
#? Config file for btop4win v. 1.0.0

#* Name of a btop++/bpytop/bashtop formatted ".theme" file, "Default" and "TTY" for builtin themes.
#* Themes should be placed in "themes" folder in same folder as btop4win.exe
color_theme = "Default"

#* If the theme set background should be shown, set to False if you want terminal background transparency.
theme_background = True

#* Sets if 24-bit truecolor should be used, will convert 24-bit colors to 256 color (6x6x6 color cube) if false.
truecolor = True

#* Set to true to force tty mode regardless if a real tty has been detected or not.
#* Will force 16-color mode and TTY theme, set all graph symbols to "tty" and swap out other non tty friendly symbols.
force_tty = False

#* Define up to 9 layout presets. Preset 0 is the CPU/GPU dashboard (processes hidden).
#* Row format: commas separate columns, slashes separate rows.
#* Format: "box_name:P:G,box_name:P:G" P=(0 or 1) for alternate positions, G=graph symbol to use for box.
#* Use withespace " " as separator between different presets.
#* Example: "cpu:0:default,mem:0:tty,proc:1:default cpu:0:braille,proc:0:tty"
presets = "cpu:1:default,proc:0:default cpu:0:default,mem:0:default,net:0:default cpu:0:block,net:0:tty"

row_layout = True
layout_rows = "cpu,gpu/mem,disk/net"
graph_symbol_gpu = "default"

#* Set to True to enable "h,j,k,l,g,G" keys for directional control in lists.
#* Conflicting keys for h:"help" and k:"kill" is accessible while holding shift.
vim_keys = False

#* Enables monitoring of CPU temps, accurate CPU clock and GPU via Open Hardware Monitor Report.
#* Needs the btop modified fork (https://github.com/aristocratos/openhardwaremonitor) installed in OHMR folder where btop is installed.
enable_ohmr = True

#* Enable statistics in the GPU box. Needs Libre Hardware Monitor enabled.
show_gpu = True

#* Which GPU to display if multiple is detected.
selected_gpu = "Auto"

#* Rounded corners on boxes, is ignored if TTY mode is ON.
rounded_corners = False

#* Default symbols to use for graph creation, "braille", "block" or "tty".
#* "braille" offers the highest resolution but might not be included in all fonts.
#* "block" has half the resolution of braille but uses more common characters.
#* "tty" uses only 3 different symbols but will work with most fonts and should work in a real TTY.
#* Note that "tty" only has half the horizontal resolution of the other two, so will show a shorter historical view.
graph_symbol = "tty"

# Graph symbol to use for graphs in cpu box, "default", "braille", "block" or "tty".
graph_symbol_cpu = "default"

# Graph symbol to use for graphs in cpu box, "default", "braille", "block" or "tty".
graph_symbol_mem = "default"

# Graph symbol to use for graphs in cpu box, "default", "braille", "block" or "tty".
graph_symbol_net = "default"

# Graph symbol to use for graphs in cpu box, "default", "braille", "block" or "tty".
graph_symbol_proc = "default"

#* Visible boxes: cpu gpu mem disk net proc, separated with whitespace.
shown_boxes = "cpu gpu mem disk net"

#* Update time in milliseconds, recommended 2000 ms or above for better sample times for graphs.
update_ms = 1500

#* Processes sorting, "pid" "program" "arguments" "threads" "user" "memory" "cpu lazy" "cpu direct",
#* "cpu lazy" sorts top process over time (easier to follow), "cpu direct" updates top process directly.
proc_sorting = "cpu lazy"

#* Show services in the process box instead of processes.
proc_services = False

#* Services sorting, "service" "caption" "status" "memory" "cpu lazy" "cpu direct",
#* "cpu lazy" sorts top service over time (easier to follow), "cpu direct" updates top service directly.
services_sorting = "cpu lazy"

#* Reverse sorting order, True or False.
proc_reversed = False

#* Show processes as a tree.
proc_tree = False

#* Use the cpu graph colors in the process list.
proc_colors = True

#* Use a darkening gradient in the process list.
proc_gradient = True

#* If process cpu usage should be of the core it's running on or usage of the total available cpu power.
proc_per_core = False

#* Show process memory as bytes instead of percent.
proc_mem_bytes = True

#* Show proc box on left side of screen instead of right.
proc_left = False

#* Sets the CPU stat shown in upper half of the CPU graph, "total" is always available.
#* Select from a list of detected attributes from the options menu.
cpu_graph_upper = "total"

#* Sets the CPU stat shown in lower half of the CPU graph, "total" is always available.
#* Select from a list of detected attributes from the options menu.
cpu_graph_lower = "total"

#* Toggles if the lower CPU graph should be inverted.
cpu_invert_lower = True

#* Set to True to completely disable the lower CPU graph.
cpu_single_graph = False

#* Show cpu box at bottom of screen instead of top.
cpu_bottom = False

#* Shows the system uptime in the CPU box.
show_uptime = True

#* Show cpu temperature.
check_temp = True

#* Which sensor to use for cpu temperature, use options menu to select from list of available sensors.
cpu_sensor = 

#* Show temperatures for cpu cores also if check_temp is True and sensors has been found.
show_coretemp = True

#* Which temperature scale to use, available values: "celsius", "fahrenheit", "kelvin" and "rankine".
temp_scale = "celsius"

#* Use base 10 for bits/bytes sizes, KB = 1000 instead of KiB = 1024.
base_10_sizes = False

#* Draw a clock at top of screen, formatting according to strftime, empty string to disable.
#* Special formatting: /host = hostname | /user = username | /uptime = system uptime
clock_format = "%X"

#* Update main ui in background when menus are showing, set this to false if the menus is flickering too much for comfort.
background_update = True

#* Custom cpu model name, empty string to disable.
custom_cpu_name = ""

#* Optional filter for shown disks, should be full path of a mountpoint, separate multiple values with whitespace " ".
#* Begin line with "exclude=" to change to exclude filter, otherwise defaults to "most include" filter. Example: disks_filter="exclude=D:\ E:\".
disks_filter = ""

#* Show graphs instead of meters for memory values.
mem_graphs = True

#* Show mem box below net box instead of above.
mem_below_net = False

#* If page memory should be shown in memory box.
show_page = True

#* If mem box should be split to also show disks info.
show_disks = True

#* Filter out non physical disks. Set this to False to include network disks, RAM disks and similar.
only_physical = True

#* Set to true to show available disk space for privileged users.
disk_free_priv = False

#* Toggles if io activity % (disk busy time) should be shown in regular disk usage view.
show_io_stat = True

#* Toggles io mode for disks, showing big graphs for disk read/write speeds.
io_mode = False

#* Set to True to show combined read/write io graphs in io mode.
io_graph_combined = False

#* Set the top speed for the io graphs in MiB/s (100 by default), use format "mountpoint:speed" separate disks with whitespace " ".
#* Example: "/mnt/media:100 /:20 /boot:1".
io_graph_speeds = ""

#* Set fixed values for network graphs in Mebibits. Is only used if net_auto is also set to False.
net_download = 100

net_upload = 100

#* Use network graphs auto rescaling mode, ignores any values set above and rescales down to 10 Kibibytes at the lowest.
net_auto = True

#* Sync the auto scaling for download and upload to whichever currently has the highest scale.
net_sync = False

#* Starts with the Network Interface specified here.
net_iface = ""

#* Show battery stats in top right if battery is present.
show_battery = True

#* Set loglevel for "~/.config/btop/btop.log" levels are: "ERROR" "WARNING" "INFO" "DEBUG".
#* The level set includes all lower levels, i.e. "DEBUG" will show all logging info.
log_level = "WARNING"
```

#### Command line options

```text
usage: btop4win.exe [-h] [-v] [-/+t] [-p <id>] [--debug]

optional arguments:
  -h, --help            show this help message and exit
  -v, --version         show version info and exit
  -lc, --low-color      disable truecolor, converts 24-bit colors to 256-color
  -t, --tty_on          force (ON) tty mode, max 16 colors and tty friendly graph symbols
  +t, --tty_off         force (OFF) tty mode
  -p, --preset <id>     start with preset, integer value between 0-9
  --debug               start in DEBUG mode: shows microsecond timer for information collect
                        and screen draw functions and sets loglevel to DEBUG
```

## LICENSE

[Apache License 2.0](LICENSE)
