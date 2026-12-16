# Functions

Called in a measure or meter as `[MeasureName:Function(args)]`.

| Function | Description |
| --- | --- |
| `AvailableMonitors` | `;`-separated list of monitors, each `left\|top\|width\|height\|id`. |
| `RectValue(n)` | Assigned AppBar rectangle value: `0` = left, `1` = top, `2` = right, `3` = bottom. Returns `0` without an argument or for an invalid value (error logged). |
| `MonitorScale` | Scale of the used monitor if `DPIAware=1`, otherwise `1.0`. |
