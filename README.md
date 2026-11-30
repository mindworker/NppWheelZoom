# WheelZoom – Notepad++ plugin

Stops **Ctrl+Mouse wheel** from changing the font size in Notepad++ and moves zooming to **Alt+Mouse wheel**.

- **Ctrl+Mouse wheel** scrolls normally (no accidental zoom).
- **Alt+Mouse wheel** zooms in/out. Releasing Alt afterwards does not open the menu bar.
- Both behaviours can be switched on/off under **Plugins → WheelZoom**; the setting is remembered.
- Restore the default zoom with **Ctrl+Num /** (View → Zoom → Restore Default Zoom).
- Menu and about box are in German when Notepad++ runs in German, otherwise English.

## Installation

Via **Plugins → Plugins Admin** (once listed), or manually: copy `WheelZoom.dll` from the release ZIP
matching your Notepad++ (x64 or x86) to `<Notepad++>\plugins\WheelZoom\WheelZoom.dll` and restart Notepad++.

## Building

Requires Visual Studio 2022 (C++ desktop workload). Run `build.bat`; the DLLs land in `build\<arch>\`,
the release ZIPs in `dist\`.

## License

MIT – see [LICENSE](LICENSE).
