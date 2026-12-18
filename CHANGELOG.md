# Changelog

## 2026-12-09

- Mario Kart World **1.8.0** (title version 917504): build line and module list in the profile; title, menus and a full race tested (60 fps on an M4 Pro). One profile builds 1.0.0 and 1.8.0: `modules` is the union, a subsdk the dump lacks is skipped by `build` and by the host.
- Run-time shaders: 198 rows for 1.8.0's re-laid-out Drive shader archive; the 20 shaders new in 1.8.0 are saved by the app on first use (then `refresh`).
- `build` runs the shader translator on .NET 11 when .NET 10 is missing (`DOTNET_ROLL_FORWARD=Major`).
- The app's version string comes from the matched `build` line.
- `DM_PROBE_BT=0`: probes without a backtrace per hit, for busy probe points.
- README: on an Xbox pad, B confirms and A goes back (the Switch layout by position).

## 2026-11-03

- README: the requirements now say **macOS 26.6 or later**. Apps built with switch2mac do not open on older versions (reported on macOS 26.5.1).

## 2026-11-02: first release

- Native Mac builds of Switch 2 games, built on nxnative. First game: Mario Kart World 1.0.0 (~58 fps in races on an M1 Max).
- Complete first launch: run-time shaders taken from your dump.
- Shared pipeline list: a one-time preparing screen instead of stutter in recorded places (idea from MacNativeGames).
- Porting guide (docs/porting.md) and notes for AI coding assistants (AGENTS.md).
