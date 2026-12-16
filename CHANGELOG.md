# Changelog

## Unreleased

### Added

- **`Debug=1` option.** Writes the plugin's trace lines (rectangles asked and granted, AppBar notifications, display updates, `ABM_REMOVE` results) to the log as notices, without switching Rainmeter to debug mode.
- **`AvailableMonitors` reports more per monitor:** the work area, the DPI scale and whether it is the primary monitor, after the existing `left|top|width|height|id` fields (readers that take only the first five fields are unaffected).
- **`RectValue` takes edge names:** `RectValue(top)` works; before, any name was read as `0` and returned the left value.

### Fixed

- **`PriorityList` with spaces.** `123; 456` never matched ` 456`, because trimming did nothing. Characters such as U+0120 were also treated as spaces.
- **`$` in `AppBarPosSetAction`.** Every `$` was dropped (`a$b` became `ab`); now only `$left$`, `$top$`, `$right$`, `$bottom$`, `$width$` and `$height$` are replaced.
- **Monitor number for `DISPLAY10` and above.** The measure value used the last digit only (DISPLAY12 gave 2).
- **`WatchOnly=1` measures** returned 0 as value and `1.0` from `MonitorScale`; they now track the monitor. A warning tells that `FullScreen*Action` needs a registered AppBar.
- **Action options and `DynamicVariables=1`.** The actions were read only when the skin loaded; they are now read again on every reload.
- **Window arrange (cascade/tile).** Showing the skin again activated it and could show a skin hidden with `!Hide`; it now restores only a skin it hid, without activating it.
- **Windows 7 and 8.0.** The DLL linked `shcore.lib` and did not load there; `GetDpiForMonitor` is now looked up at run time, with a system-DPI fallback.
- `UpdatePosition` ignores surrounding spaces.

### Changed

- `MonitorScale` returns the real scale of the monitor in use whatever `DPIAware` is; `DPIAware=1` now only scales `RequiredSpace`.
- "Primary measure changed" is logged at debug level (or with `Debug=1`) instead of as a notice.
- Code: builds clean with `/permissive-`, header and dead-code cleanup, no global mutex (everything runs on Rainmeter's UI thread), window messages registered on first use instead of inside `DllMain`.

## 1.2.0.0

### Added

- **`$width$` and `$height$` in `AppBarPosSetAction`.** They give the size of the assigned rectangle, so a skin can fit a taskbar or another AppBar on a side edge (Windows 11 can move the taskbar to the left, right or top) without computing `$right$-$left$` itself.

## 1.1.0.0

Rebuilt on the Rainmeter v5 SDK headers (still loads on Rainmeter 4.5 and later). Version is above the 1.0.1.1 DLL Droptop shipped before, so it wins any version check.

### Fixed

- **Crash on monitors without a usable device id.** Short or missing ids (RDP, virtual or indirect displays, hot-plug) threw inside the monitor enumeration and killed Rainmeter. The parser now falls back to the GDI device name. Ids of normal monitors are unchanged, so existing `PriorityList` values keep matching.
- **Phantom monitor.** When the primary monitor id was missing, a zero-size entry was inserted and the bar was reserved at 0,0. The plugin now falls back to the monitor flagged primary, or reports "not detected".
- **`Edge` option.** `left`, `right` and `bottom` never worked; the value was always `top`. A warning is logged for unknown values.
- **Requested thickness.** The reservation was thinner than `RequiredSpace` when a taskbar or another AppBar sat on the same edge.
- **`UpdatePosition` and runtime option changes.** The bang did nothing unless the monitor changed, and changes to `RequiredSpace`, `Edge` or `DPIAware` were not applied. Taskbar or AppBar moves, resizes and autohide changes now trigger a re-query.
- **Freeze on unhook.** A hook that could not be removed made Unhook loop forever and froze Rainmeter's UI thread. It is now tried once and the error is logged.
- **Re-entrant display updates.** Work-area changes caused by the plugin itself ran bangs during `Initialize` and `Finalize` and iterated the live measure list. Updates are now coalesced on a 100 ms timer and run from the message loop on a snapshot of the measures.
- **Explorer restart.** The `TaskbarCreated` message is handled, so the AppBar registers again when `explorer.exe` restarts instead of staying lost until the skin is refreshed.

### Changed

- `DisplaySettingsUpdatedAction` of the first AppBar measure now runs about 100 ms after load instead of inside `Initialize`, so it can reach sections defined after the measure.
- `AvailableMonitors` no longer ends with a trailing `;`.
- Build: default platform toolset (v145), UTF-16 `AppBarPlugin.rc` with version fields, `scripts/build.ps1`, CI workflow and issue templates from the RM-CPP-Plugin-Template.
