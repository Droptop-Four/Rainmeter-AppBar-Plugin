# Functions

Called in a measure or meter as `[MeasureName:Function(args)]`.

| Function | Description |
| --- | --- |
| `AvailableMonitors` | `;`-separated list of monitors, each `left\|top\|width\|height\|id\|workLeft\|workTop\|workWidth\|workHeight\|scale\|primary`: the monitor rectangle and id, the work area (the monitor minus taskbars and AppBars), the DPI scale and `1` for the primary monitor (`0` otherwise). |
| `RectValue(edge)` | Assigned AppBar rectangle value: `left`, `top`, `right` or `bottom` (case-insensitive), or `0`-`3` in that order. Returns `0` without an argument or for an invalid value (error logged). |
| `MonitorScale` | DPI scale of the monitor in use (e.g. `1.500000` at 150%), whatever `DPIAware` is. |
