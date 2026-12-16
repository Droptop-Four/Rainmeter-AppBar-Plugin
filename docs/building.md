# Building

Requires Visual Studio or Build Tools with the C++ desktop workload. Output goes to `build\Release\32-bit\AppBar.dll` and `build\Release\64-bit\AppBar.dll`.

```powershell
pwsh -File scripts/build.ps1 -SolutionPath "<repo>\AppBarPlugin.sln" -PluginVersion 1.1.0.0
```

The script writes the version into `src/AppBarPlugin.rc`, builds Release for Win32 and x64, and zips both DLLs into `build\`.

## Documentation

The docs are built with [Zensical](https://zensical.org/) and managed with [uv](https://docs.astral.sh/uv/).

```bash
uv sync
uv run zensical serve          # preview at http://127.0.0.1:8000
uv run zensical build --strict # same check as CI
```
