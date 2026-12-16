# Usage

Use `Measure=Plugin` and `Plugin=AppBar`.

```ini
[mAppBar]
Measure=Plugin
Plugin=AppBar
Edge=top
RequiredSpace=40
UsePrimaryMonitorByDefault=1
AppBarPosSetAction=[!Log "Assigned: $left$ $top$ $right$ $bottom$"]
```

The measure's numeric value is the number of the monitor in use (`n` of its `\\.\DISPLAYn` device name, `0` if none is valid).

- [Measure options](measure-options.md)
- [Bangs](bangs.md)
- [Functions](functions.md)
