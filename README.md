# WheelZoom – Notepad++ plugin

Prevents accidental font size changes in Notepad++: if Ctrl is still held down (e.g. right after Ctrl+C / Ctrl+V) while turning the mouse wheel, the editor no longer zooms. **Ctrl+Mouse wheel** simply scrolls, zooming moves to **Alt+Mouse wheel**.

- **Ctrl+Mouse wheel** scrolls normally (no accidental zoom).
- **Alt+Mouse wheel** zooms in/out. Releasing Alt afterwards does not open the menu bar.
- Both behaviours can be switched on/off under **Plugins → WheelZoom**; the setting is remembered.
- Restore the default zoom with **Ctrl+Num /** (View → Zoom → Restore Default Zoom).
- Menu and about box are in German when Notepad++ runs in German, otherwise English.

## Installation

Via **Plugins → Plugins Admin** (once listed), or manually: copy `WheelZoom.dll` from the release ZIP
matching your Notepad++ (x64, x86 or arm64) to `<Notepad++>\plugins\WheelZoom\WheelZoom.dll` and restart Notepad++.

## Building

[![Build](https://github.com/mindworker/NppWheelZoom/actions/workflows/build.yml/badge.svg)](https://github.com/mindworker/NppWheelZoom/actions/workflows/build.yml)

Requires Visual Studio 2022 or newer (C++ desktop workload; for arm64 also the "MSVC ARM64 build tools").
Run `build.bat` (all architectures) or e.g. `build.bat x64 arm64`; the DLLs land in `build\<arch>\`,
the release ZIPs in `dist\`. GitHub Actions builds x64, x86 and arm64 on every push; pushing a `v*` tag creates a release with all ZIPs.

## License

MIT – see [LICENSE](LICENSE).
