# Functions

Called in a measure or meter as `[MeasureName:Function(args)]`.

| Function | Description |
| --- | --- |
| `AvailableMonitors` | `;`-separated list of monitors, each `left\|top\|width\|height\|id`. |
| `RectValue(edge)` | Assigned AppBar rectangle value: `left`, `top`, `right` or `bottom` (case-insensitive), or `0`-`3` in that order. Returns `0` without an argument or for an invalid value (error logged). |
| `MonitorScale` | Scale of the used monitor if `DPIAware=1`, otherwise `1.0`. |
