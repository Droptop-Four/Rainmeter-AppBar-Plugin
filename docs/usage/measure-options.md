# Measure options

| Option | Default | Description |
| --- | --- | --- |
| `WatchOnly` | `0` | `1` = do not register the skin as an AppBar; bang commands are then rejected with a warning. |
| `Edge` | `top` | `left`, `top`, `right` or `bottom` (case-insensitive; anything else is `top`, with a warning in the log). |
| `RequiredSpace` | `10` | Space requested for the AppBar. Kept even when a taskbar or another AppBar shares the edge. |
| `PriorityList` | empty | `;`-separated list of monitor IDs, in order of preference. Spaces around the IDs are ignored. |
| `UsePrimaryMonitorByDefault` | `0` | `1` = fall back to the primary monitor. Treated as `1` when `PriorityList` is empty. |
| `DPIAware` | `0` | `1` = `MonitorScale` returns the monitor scale; otherwise `1.0`. |
| `DisplaySettingsUpdatedAction` | empty | Bang run when the monitor information is refreshed (about 100 ms after a display, work-area or DPI change, and once after load). |
| `AppBarPosSetAction` | empty | Bang run when the AppBar position is set; `$left$`, `$top$`, `$right$`, `$bottom$` are replaced with the assigned rectangle, `$width$` and `$height$` with its size (smaller than the monitor when a taskbar or another AppBar sits on a side edge). |
| `FullScreenActivateAction` | empty | Bang run when a fullscreen app activates. |
| `FullScreenDeactivateAction` | empty | Bang run when the fullscreen app deactivates. |
| `MonitorDetectedAction` | empty | Bang run when a target monitor is found. |
| `MonitorNotDetectedAction` | empty | Bang run when no target monitor is found. |

The measure's numeric value is the number of the monitor in use (`n` of its `\\.\DISPLAYn` device name, `0` if none is valid).
