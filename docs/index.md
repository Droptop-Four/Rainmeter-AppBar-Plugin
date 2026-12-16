---
description: Documentation for the AppBar plugin for Rainmeter.
---

# AppBar plugin for Rainmeter

`AppBar.dll` registers a skin window as a Windows AppBar, like the taskbar, so other windows reserve space for it. It also reports the available monitors and runs configurable bangs when monitors, the display or fullscreen apps change.

It is the plugin behind the [Droptop Four](https://droptopfour.com) bar, and works in any skin.

[Install](installation.md){ .md-button .md-button--primary }
[Usage](usage/index.md){ .md-button }

## Features

- Registers the skin window as an AppBar on a chosen edge.
- Monitor selection through a priority list, with a primary-monitor fallback.
- Monitor list and per-monitor DPI scale exposed to skins.
- Bang hooks for display changes, fullscreen apps and monitor detected / not detected.
- Re-registers the AppBar when `explorer.exe` restarts, and repositions when other AppBars or the taskbar move or change autohide.
- Falls back to the primary monitor, or to the not-detected bang, instead of crashing when a monitor has no usable device id (RDP, virtual displays).

## Credits

Based on [deathcrafter/PluginAppBar](https://github.com/deathcrafter/PluginAppBar) by **deathcrafter**, licensed under GPL-3.0.
