# Building MIDI Monitor

This document provides detailed instructions for building MIDI Monitor on each platform.

## macOS

### Prerequisites
- Xcode Command Line Tools (install with `xcode-select --install`)
- No external libraries needed - uses CoreMIDI framework

### Build
```bash
make
```

### Create Installer
```bash
make package
```

This creates `MIDIMonitor.pkg` which can be double-clicked to install.

## Linux / Raspberry Pi

### Prerequisites
- g++ compiler
- ALSA development headers (for compilation only - runtime library is usually pre-installed)

Install development headers:
```bash
# Ubuntu/Debian/Raspberry Pi OS
sudo apt-get install build-essential libasound2-dev

# Fedora/RHEL
sudo dnf install gcc-c++ alsa-lib-devel

# Arch Linux
sudo pacman -S base-devel alsa-lib
```

### Build
```bash
make -f Makefile.linux
```

### Install to System
```bash
sudo make -f Makefile.linux install
```

### Create Debian Package
```bash
make -f Makefile.linux deb
```

This creates a `.deb` file that can be installed with:
```bash
sudo dpkg -i midimonitor_1.0.0_*.deb
```

### Create RPM Package
```bash
make -f Makefile.linux rpm
```

This creates an RPM package in `build/rpm/RPMS/` that can be installed with:
```bash
sudo rpm -i build/rpm/RPMS/*/midimonitor-*.rpm
```

## Windows

### Prerequisites
- C++ compiler (choose one):
  - **MinGW/MSYS2**: Install from https://www.msys2.org/
  - **Visual Studio**: Install Visual Studio with C++ support
  - **Clang**: Install LLVM for Windows

### Build with MinGW/MSYS2
```bash
# Using Makefile
make -f Makefile.windows

# Or using batch script
build_windows.bat

# Or manually
g++ -Wall -Wextra -O2 -std=c++11 -o midime.exe midi_monitor_windows.cpp -lwinmm
```

### Build with Visual Studio
1. Open Visual Studio
2. Create a new C++ Console Application project
3. Add `midi_monitor_windows.cpp` to the project
4. In Project Properties:
   - Linker → Input → Additional Dependencies: add `winmm.lib`
5. Build the project

### Create Installer (NSIS)
1. Install NSIS from https://nsis.sourceforge.io/
2. Build the executable first
3. Run:
```bash
make -f Makefile.windows installer
makensis build/installer.nsi
```

This creates `MIDIMonitor_1.0.0_installer.exe`

## Cross-Compilation

### Linux to Raspberry Pi
On a Linux machine, you can cross-compile for Raspberry Pi:

```bash
# Install cross-compiler
sudo apt-get install gcc-arm-linux-gnueabihf g++-arm-linux-gnueabihf

# Build
arm-linux-gnueabihf-g++ -Wall -Wextra -O2 -std=c++11 -o midime midi_monitor_linux.cpp -lasound -lpthread
```

### Windows to Linux (WSL)
If you have Windows Subsystem for Linux:
```bash
# In WSL
make -f Makefile.linux
```

## Troubleshooting

### macOS: "framework not found"
- Install Xcode Command Line Tools: `xcode-select --install`

### Linux: "alsa/asoundlib.h: No such file"
- Install ALSA development headers (see Prerequisites above)

### Linux: "Permission denied" when running
- Add your user to the audio group: `sudo usermod -a -G audio $USER`
- Log out and back in

### Windows: "winmm.lib not found"
- This shouldn't happen - winmm.lib is part of Windows SDK
- If using MinGW, ensure you have the full MinGW installation
- If using Visual Studio, ensure Windows SDK is installed

### Windows: "g++: command not found"
- Install MinGW/MSYS2 or add it to your PATH
- Or use Visual Studio instead


