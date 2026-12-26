## Unreleased

* Changed: `btop.conf` and `btop.log` now live in `%APPDATA%\btop4win` (override with the `BTOP4WIN_CONFIG_DIR` environment variable) so settings survive reinstalls and upgrades. An existing `btop.conf` next to the exe is copied there on first start. Your own themes can go in `%APPDATA%\btop4win\themes`.

## v1.1.1

* Fixed: The GPU build failed with "CPPdll.dll was not found" (and could not find its themes and config) when started through the winget command alias, because Windows resolves DLLs next to the symlink. `CPPdll.dll` is now delay-loaded and the exe restarts itself from its real location when launched through a link.

## v1.1.0

* Added: winget manifests for both packages in `packaging/winget`.
* Added: Line ending lint (`scripts/check-line-endings.ps1`, run in CI): files are LF in git and CRLF in the working tree (`.gitattributes`, `.editorconfig`). Source files that had drifted to LF were converted back to CRLF.
* Fixed: The page file (`show_page`) is now sized and drawn reliably in every memory view; toggling it or opening the box before the first sample no longer hides the Page section.
* Changed: The `combined` memory graph is a single stack of used, cached and page file on one scale, with no gaps between them.
* Changed: The `mem_view` setting is now the first entry on the mem tab of the options menu.
* Added: `=` (the unshifted `+` key) also raises the refresh rate.
* Removed: The `cpu_bottom`, `cpu_wide` and `mem_below_net` options-menu entries, use the layouts tab instead (the config keys still work).
* Changed: Cpu clock and temperature are also shown in narrow cpu boxes, the clock is dropped first.
* Fixed: Only the Default and TTY themes were available in local builds, the build now copies the `themes` folder next to the exe (release zips already included it).
* Changed: Disk settings moved from the mem tab to their own **disk** tab in the options menu. The tabs are now ordered general, cpu, gpu, mem, disk, net, proc, layouts (keys `1` to `8`).
* Added: `graph_symbol_disk` option (options menu) to choose braille, block or tty for the disk read/write graphs; they previously always followed the net box setting.
* Changed: The `combined` memory graph now follows the memory graph symbol setting (braille, tty or block) instead of always using blocks.
* Added: GitHub Actions workflow that builds the standard and GPU configurations, and publishes both as release zips (with SHA256 files) when a `v*` tag is pushed. `scripts/package.ps1` creates the same zips locally.
* Changed: The `-LHM` build configurations are now called `Release-GPU` and `Debug-GPU` (output in `x64\Release-GPU`).
* Removed: `.github/FUNDING.yml`, it pointed to the original author's accounts.
* Changed: Project rebranded from btop4win++ to btop4win+++, a continuation of the abandoned btop4win. Logo, startup banner, console title and docs updated; the executable and config names are unchanged. Removed the original author's donate/sponsor links.
* Added: Clock and battery moved onto the title bar row, clock at the far right with the battery just to its left.
* Changed: CPU and GPU boxes split their row 50/50 (minimum width of each is now 50) so they line up with the mem/disk row.
* Removed: The duplicate overall cpu temperature in the cpu meter row, it is only shown in the cpu title.
* Added: Compact startup screen with a one line title for terminals smaller than 22 rows or 50 columns.
* Fixed: Ctrl+C now quits the app.
* Fixed: The "Terminal size too small" screen highlighted width and height with each other's limits.
* Changed: Graph "block" symbols no longer use the quadrant characters that some fonts do not have.
* Changed: Spare rows in the memory box are handed to the first items as extra graph rows, and in bar view the page file is drawn like the other items (`Page+Virt:`).
* Changed: `build.ps1` now builds the LibreHardwareMonitor wrapper against LibreHardwareMonitorLib 0.9.6 (PawnIO driver) so Windows Defender no longer flags the WinRing0 driver.
* Added: `mem_fine_blocks` option: draw the `combined` memory graph with eighth-block characters for smoother edges (needs a font that has them).
* Added: `mem_view` option (Options menu) to make memory graphs easier to read: `default`, `tall` (no separators, taller graphs), `block` (solid block graphs), `bar` (solid bar above each history graph) and `combined` (one stacked used/cached graph with a legend).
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
