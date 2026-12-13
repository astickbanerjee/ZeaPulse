<div align="center">
  <img src="assets/zeapulse.png" alt="ZeaPulse Icon" width="96" height="96" />
  <h1>ZeaPulse</h1>
  <p>A lightweight, native Windows network bandwidth &amp; session monitor written in C using the Win32 API and IP Helper (<code>iphlpapi</code>).</p>
  <p><strong>Latest Release:</strong> <a href="RELEASES.md">v2.1.0</a> &bull; <a href="RELEASES.md">Release Notes</a></p>
</div>

## Features

- **Real-Time Speed**: Live download and upload speeds (`B/s`, `KB/s`, `MB/s`, `GB/s`) sampled every second.
- **Session Tracking**: Tracks session download, session upload, total session usage, and elapsed **Session Time** (`HH:MM:SS`).
- **Hardware Interface Filtering**: Uses `GetIfTable2` to measure active (`IfOperStatusUp`) hardware interfaces only, excluding loopback/virtual noise.
- **Dark & Light Themes**: One-click theme toggle (`☀` / `☽`) with DWM dark title bar support.
- **4K / High-DPI Ready**: Per-Monitor DPI Awareness (v2) with dynamic scaling (`WM_DPICHANGED`) for crisp rendering on 4K and multi-monitor setups.
- **Zero External Dependencies**: Compiles to a single standalone `.exe` (~75 KB) with an embedded multi-resolution icon.

## Installation

### Option 1: Portable Download (Recommended)
No installation or runtime libraries are required.

1. Download `ZeaPulse.exe` (GUI) or `ZeaPulse-CLI.exe` (Terminal) from the **Releases** page.
2. Double-click `ZeaPulse.exe` to launch.

#### Optional: Run on Windows Startup
1. Press `Win + R`, type `shell:startup`, and press **Enter**.
2. Create a shortcut to `ZeaPulse.exe` inside the Startup folder.

### Option 2: Build from Source
Clone the repository and follow the [Building from Source](#building-from-source) steps below:

```sh
git clone https://github.com/<your-username>/ZeaPulse.git
cd ZeaPulse
build.bat
```

## Project Structure

```text
├── assets/
│   ├── zeapulse.ico            # Multi-resolution Windows app icon (16px–256px)
│   ├── zeapulse.png            # 256×256 PNG icon
│   └── zeapulse.svg            # Vector source icon
├── src/
│   ├── network_monitor_gui.c   # Native Win32 GUI application (ZeaPulse)
│   ├── network_monitor_cli.c   # Terminal/CLI monitor using ANSI colors
│   └── resource.rc             # Windows resource script (icon + version info)
├── legacy/
│   └── network_monitor.py      # Original Python (CustomTkinter + psutil) prototype
├── build.bat                   # Windows batch build script (MinGW-w64 / GCC)
├── Makefile                    # GNU Make build script
├── version.ps1                 # PowerShell version manager (view / bump / set)
├── VERSION                     # Current semantic version
├── RELEASES.md                 # Release history & changelog
├── LICENSE                     # MIT License
└── .gitignore
```

## Building from Source

### Prerequisites
- Windows 10 / 11
- MinGW-w64 (`gcc` and `windres`)

### Quick Build

Run the batch script:

```bat
build.bat
```

Or using `make`:

```sh
make
```

Compiled binaries are placed in `build/`:
- `build\ZeaPulse.exe`
- `build\ZeaPulse-CLI.exe`

### Manual Compilation

**GUI (`gcc` + `windres`):**
```sh
windres src\resource.rc -O coff -o build\resource.o
gcc -Wall -Wextra -O2 src\network_monitor_gui.c build\resource.o -o build\ZeaPulse.exe -mwindows -liphlpapi -lws2_32 -ldwmapi -lgdi32 -luser32
```

**CLI (`gcc`):**
```sh
gcc -Wall -Wextra -O2 src\network_monitor_cli.c -o build\ZeaPulse-CLI.exe -liphlpapi -lws2_32
```

## Releases & Version Manager

See [RELEASES.md](RELEASES.md) for the full release history and changelog.

Use `version.ps1` to view or bump the version across `VERSION`, `src/resource.rc` (Windows file properties), `src/network_monitor_gui.c`, and `RELEASES.md`:

```powershell
# Show current version
.\version.ps1

# Bump patch / minor / major and rebuild
.\version.ps1 bump patch -Note "Bug fixes" -Build
.\version.ps1 bump minor -Note "New feature" -Build

# Set an explicit version
.\version.ps1 set 2.2.0 -Note "Release description" -Build
```

## Legacy Python Prototype

To run the original Python prototype in `legacy/network_monitor.py`:

```sh
pip install customtkinter psutil
python legacy/network_monitor.py
```

## License

This project is licensed under the [MIT License](LICENSE).
