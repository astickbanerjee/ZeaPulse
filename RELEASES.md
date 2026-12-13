# ZeaPulse Releases

All notable releases of **ZeaPulse** are listed below, newest first.  
Download prebuilt binaries from the [GitHub Releases](../../releases) tab, or use `.\version.ps1` to manage versions when building from source.

<!-- RELEASES_START -->

## v2.1.1 `Latest` — 2026-12-14

- Bug fix: fixed Light Mode rendering by drawing rounded cards directly in WM_PAINT and redrawing all child controls on theme toggle.

---


## v2.1.0 — 2026-12-14

### What's New
- **ZeaPulse Branding & Icon**: Added a custom multi-resolution Windows icon (`assets/zeapulse.ico`, `16px`–`256px`) embedded into `ZeaPulse.exe`.
- **4K / High-DPI Support**: Added Per-Monitor DPI Awareness (v2) and `WM_DPICHANGED` dynamic scaling for crisp rendering on 4K and multi-monitor displays.
- **Session Time Tracker**: Added a 6th stat card displaying live elapsed session duration (`HH:MM:SS`).
- **Version Manager**: Added `VERSION`, Windows `VS_VERSION_INFO` resource metadata, and `version.ps1` for bumping/setting versions.

### Assets
- `ZeaPulse.exe` — Native Windows GUI application
- `ZeaPulse-CLI.exe` — Native Windows CLI monitor

---

## v2.0.0 — 2026-03-26

### What's New
- **Native Win32 GUI**: Rewrote the GUI in pure C (`src/network_monitor_gui.c`) with zero external runtime dependencies.
- **Modern Card UI**: Added rounded stat cards for Download Speed, Upload Speed, Session Download, Session Upload, and Total Session Usage.
- **Dark & Light Themes**: Added a one-click theme toggle (`☀` / `☽`) with DWM dark title bar support.
- **Hardware Interface Filtering**: Switched to `GetIfTable2` filtering active (`IfOperStatusUp`) hardware interfaces only.

---

## v1.1.0 — 2026-03-26

### What's New
- **Native C CLI Monitor**: Ported the bandwidth monitor to a lightweight Windows console application (`src/network_monitor_cli.c`) with ANSI color support.

---

## v1.0.0 — 2025-11-20

### What's New
- **Initial Prototype**: Created the original Python desktop monitor (`legacy/network_monitor.py`) using CustomTkinter and `psutil`.
