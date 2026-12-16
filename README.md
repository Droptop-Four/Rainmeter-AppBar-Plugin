# AppBar Plugin for Rainmeter

A Rainmeter plugin (`AppBar.dll`) that registers a skin window as a Windows AppBar (like the taskbar), so other windows reserve space for it. It also reports the available monitors and runs configurable bangs on monitor, display and fullscreen changes.

Based on [deathcrafter/PluginAppBar](https://github.com/deathcrafter/PluginAppBar) by **deathcrafter** (GPL-3.0). Repository layout and build tooling follow the RM-CPP-Plugin-Template.

## Installation

1. Build the plugin (see [Building](#building)) or use a zip produced by `scripts/build.ps1`, which contains `x86\AppBar.dll` and `x64\AppBar.dll`.
2. Put the DLL matching your Rainmeter architecture in the Rainmeter `Plugins` folder (see the [Rainmeter plugin docs](https://docs.rainmeter.net/developers/plugin/cpp/)) and restart Rainmeter.

## Documentation

The docs live in `docs/` and are built with [Zensical](https://zensical.org/) through [uv](https://docs.astral.sh/uv/): `uv sync`, then `uv run zensical serve`. The reference below matches the docs.

Rainmeter C++ plugin API: [Overview](https://docs.rainmeter.net/developers/plugin/cpp/) / [API](https://docs.rainmeter.net/developers/plugin/cpp/api/).

### Measure options

Use `Measure=Plugin` and `Plugin=AppBar`.

| Option | Default | Description |
| --- | --- | --- |
| `WatchOnly` | `0` | `1` = do not register the skin as an AppBar. The measure still tracks the monitor (its value, `MonitorScale`), but bang commands are rejected with a warning and the `FullScreen*Action` options never run (Windows sends fullscreen notices only to registered AppBars; a warning is logged when they are set). |
| `Edge` | `top` | `left`, `top`, `right` or `bottom` (case-insensitive; anything else is `top`, with a warning in the log). |
| `RequiredSpace` | `10` | Space requested for the AppBar. Kept even when a taskbar or another AppBar shares the edge. |
| `PriorityList` | empty | `;`-separated list of monitor IDs, in order of preference. Spaces around the IDs are ignored. |
| `UsePrimaryMonitorByDefault` | `0` | `1` = fall back to the primary monitor. Treated as `1` when `PriorityList` is empty. |
| `DPIAware` | `0` | `1` = multiply `RequiredSpace` by the scale of the monitor in use. |
| `DisplaySettingsUpdatedAction` | empty | Bang run when the monitor information is refreshed (about 100 ms after a display, work-area or DPI change, and once after load). |
| `AppBarPosSetAction` | empty | Bang run when the AppBar position is set; `$left$`, `$top$`, `$right$`, `$bottom$` are replaced with the assigned rectangle, `$width$` and `$height$` with its size (smaller than the monitor when a taskbar or another AppBar sits on a side edge). Any other `$` is kept as written. |
| `FullScreenActivateAction` | empty | Bang run when a fullscreen app activates. |
| `FullScreenDeactivateAction` | empty | Bang run when the fullscreen app deactivates. |
| `MonitorDetectedAction` | empty | Bang run when a target monitor is found. |
| `MonitorNotDetectedAction` | empty | Bang run when no target monitor is found. |
| `Debug` | `0` | `1` = write the plugin's trace lines (rectangles asked and granted, AppBar notifications, display updates) to the log as notices; otherwise they appear only in Rainmeter's debug mode. |

The measure's numeric value is the number of the monitor in use (`n` of its `\\.\DISPLAYn` device name, `0` if none is valid).

### Bangs (`!CommandMeasure`)

| Argument | Description |
| --- | --- |
| `UpdatePosition` | Re-reads the options (`Edge`, `RequiredSpace`, `DPIAware`, ...) and recomputes the AppBar position. Case-insensitive, surrounding spaces ignored. Any other argument logs an error. |

### Functions (`[MeasureName:Function(args)]`)

| Function | Description |
| --- | --- |
| `AvailableMonitors` | `;`-separated list of monitors, each `left\|top\|width\|height\|id\|workLeft\|workTop\|workWidth\|workHeight\|scale\|primary`: the monitor rectangle and id, the work area (the monitor minus taskbars and AppBars), the DPI scale and `1` for the primary monitor (`0` otherwise). |
| `RectValue(edge)` | Assigned AppBar rectangle value: `left`, `top`, `right` or `bottom` (case-insensitive), or `0`-`3` in that order. Returns `0` without an argument or for an invalid value (error logged). |
| `MonitorScale` | DPI scale of the monitor in use (e.g. `1.500000` at 150%), whatever `DPIAware` is. |

## Basic Usage

```ini
[mAppBar]
Measure=Plugin
Plugin=AppBar
Edge=top
RequiredSpace=40
UsePrimaryMonitorByDefault=1
AppBarPosSetAction=[!Log "Assigned: $left$ $top$ $right$ $bottom$"]
```

## Features

- Registers the skin window as a Windows AppBar on a chosen edge.
- Monitor selection through a priority list with primary-monitor fallback.
- Monitor list and per-monitor DPI scale exposed to skins.
- Bang hooks for display changes, fullscreen apps and monitor detected / not detected.
- Re-registers the AppBar when `explorer.exe` restarts, and repositions when other AppBars or the taskbar move or change autohide.
- Falls back to the primary monitor, or to the not-detected bang, instead of crashing when a monitor has no usable device id (RDP, virtual displays).

## Building

Requires Visual Studio or Build Tools with the C++ desktop workload. Output goes to `build\Release\32-bit\AppBar.dll` and `build\Release\64-bit\AppBar.dll`.

```powershell
pwsh -File scripts/build.ps1 -SolutionPath "<repo>\AppBarPlugin.sln" -PluginVersion 1.1.0.0
```

The script writes the version into `src/AppBarPlugin.rc`, builds Release for Win32 and x64, and zips both DLLs into `build\`. CI (`.github/workflows/build.yml`) builds both platforms on every push and pull request.

## Changelog

See [CHANGELOG.md](CHANGELOG.md).

## Contributing

If you want to help you are encouraged to fork the repo and do your changes, then open a pull request! **Any help is appreciated!**

If you want to suggest a feature or report a bug, please open an issue!

## License

This project is licensed under the GPL-3.0 License - see the [LICENSE](LICENSE.txt) file for details. Original work by [deathcrafter](https://github.com/deathcrafter/PluginAppBar).
