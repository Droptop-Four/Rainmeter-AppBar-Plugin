# Changelog

## Unreleased

### Added

- **`RectValue` takes edge names:** `RectValue(top)` works; before, any name was read as `0` and returned the left value.

### Fixed

- **`PriorityList` with spaces.** `123; 456` never matched ` 456`, because trimming did nothing. Characters such as U+0120 were also treated as spaces.
- **`$` in `AppBarPosSetAction`.** Every `$` was dropped (`a$b` became `ab`); now only `$left$`, `$top$`, `$right$`, `$bottom$`, `$width$` and `$height$` are replaced.
- **Monitor number for `DISPLAY10` and above.** The measure value used the last digit only (DISPLAY12 gave 2).
- **Action options and `DynamicVariables=1`.** The actions were read only when the skin loaded; they are now read again on every reload.
- `UpdatePosition` ignores surrounding spaces.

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
