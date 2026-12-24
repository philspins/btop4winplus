## Unreleased

- `build.ps1` now builds the LibreHardwareMonitor wrapper against LibreHardwareMonitorLib 0.9.6 (PawnIO driver) so Windows Defender no longer flags the WinRing0 driver.

- New `mem_fine_blocks` option: draw the `combined` memory graph with eighth-block characters for smoother edges (needs a font that has them).

- New `mem_view` option (Options menu) to make memory graphs easier to read: `default`, `tall` (no separators, taller graphs), `block` (solid block graphs), `bar` (solid bar above each history graph) and `combined` (one stacked used/cached graph with a legend).
* Changed: Spare terminal height is now split 4:3:2 between the cpu/gpu row, the net row and other rows (mem/disk) instead of equally.
* Fixed: Cpu clock and temperature missing on processors Libre Hardware Monitor cannot read. The clock falls back to the Windows performance counters and the temperature to the ACPI thermal zone.
* Changed: menu, preset, cpu cores and refresh interval controls moved to their own title bar row at the very top (rows layout). The layout needs one extra row of terminal height.
* Changed: Overall cpu clock speed and temperature moved to the upper right of the cpu box, matching the gpu box.
* Added: Memory items (Total, Used, Available, Cached, Commit) can be individually hidden from the options menu (`mem_show_*`).
* Changed: GPU clock and temperature moved to the upper right of the gpu box title row; the gpu stats box is now a single row.
* Changed: In the roomy memory layout the separator line now sits above each item instead of running through its label.
* Added: `net_invert_lower` and `disk_invert_lower` options to control the orientation of the lower net and disk graphs.
* Added: Clickable `x cores` button in the cpu box title and a `cpu_core_view` entry in the options menu.
* Added: `x` cycles the cpu core list between auto (hidden when it would squash the graph), show and hide; config `cpu_core_view`.
* Changed: CPU and GPU detail boxes now sit beneath their graphs and show as many cores as fit the panel.
* Fixed: GPU clock and temperature for Intel Arc/Xe graphics, read through the Intel driver (IGCL, `ControlLib.dll`). Integrated GPUs without a sensor fall back to the CPU package or ACPI thermal zone temperature.
* Changed: Disk panel shows read/write graphs in the style of the net box, with a details box (speed, top, total).
* Added: `v` / `shift + v` rotates the disk panel through "All" and each drive. "All" places usage and I/O graphs side by side.
* Fixed: Disk read/write rates are now bytes per second regardless of the update interval.

## v1.0.5
* Updated: LibreHardwareMonitor to latest version (0.9.4)
* Added: Better detection of GPU total memory
* Added: Add option for narrow and wide cpu views, @samiksome92
* Fixed: Addressed potential race condition in exit handler, by @bot984397

## v1.0.4

* Fixed: Gpu total memory will now default to highest recorded usage if not detected.
* Added: Config option to override gpu total memory.
* Added: New theme paper, by @s6muel

## v1.0.3

* Fixed: Config not saving when quittting by closing with window controls
* Changed: Ignore warning for WMI CoInitializeSecurity() when it's already have been called
* Fixed: Core mapping for cpu temps
* Fixed: `io_graph_speeds` config setting

## v1.0.2

* Fixed: Tools::hostname() and Tools::username()
* Fixed: Net graphs sync rescaling
* Fixed: Memory values not clearing properly when not in graph mode in mem box
* Changed: Stalls only force quit if over 1 minute, (disks waking up seems to be causing short stalls)
* Fixed: Cpu clock for Ryzen Mobile

## v1.0.1

* Changed: Switched from using OpenHardwareMonitor to LibreHardwareMonitor DLL import
* Fixed: CPU/GPU temps for Ryzen mobile CPUs
* Fixed: More fixes for Ryzen mobile

## v1.0.0

* First release
