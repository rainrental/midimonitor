# MIDI Monitor

A simple C++ program to monitor MIDI input from USB MIDI devices. Displays all incoming MIDI messages with detailed information, with optional filtering for Control Change (CC) messages.

**No external dependencies required!** This program uses native MIDI APIs for each platform:
- **macOS**: CoreMIDI framework (built-in system framework)
- **Linux/Raspberry Pi**: ALSA (Advanced Linux Sound Architecture - the standard Linux MIDI interface, typically pre-installed)
- **Windows**: WinMM API (built-in Windows multimedia API)

> **Note on ALSA**: While MIDI is fundamentally a serial protocol, modern USB MIDI devices require a driver layer. ALSA is the standard Linux MIDI interface (similar to how CoreMIDI is standard on macOS). It's typically pre-installed on all Linux distributions and provides device enumeration, USB MIDI class handling, and a unified API - making it the practical choice for Linux MIDI applications.

## Features

- Monitor all MIDI message types (Note On/Off, CC, Program Change, etc.)
- Filter to show only Control Change (CC) messages
- List available MIDI input ports
- Detailed message parsing with channel and parameter information
- Raw hex output for debugging
- Graceful shutdown with Ctrl+C
- **Zero external dependencies** - uses native platform APIs

## Prerequisites

### macOS
No prerequisites needed! CoreMIDI is built into macOS.

### Linux / Raspberry Pi
ALSA (the standard Linux MIDI interface) is typically pre-installed. You may need development headers for compilation:
```bash
# Ubuntu/Debian
sudo apt-get install libasound2-dev

# Fedora/RHEL
sudo dnf install alsa-lib-devel

# Arch Linux
sudo pacman -S alsa-lib

# Raspberry Pi OS
sudo apt-get install libasound2-dev
```

Note: The runtime library (`libasound2`) is usually already installed - you only need the development headers (`-dev` package) for compilation.

### Windows
No prerequisites needed! WinMM is built into Windows.

## Compilation

### macOS
```bash
make
```

### Linux / Raspberry Pi
```bash
make -f Makefile.linux
```

### Windows
```bash
# Using MinGW/MSYS2
make -f Makefile.windows

# Or using Visual Studio
# Open midi_monitor.sln in Visual Studio and build
```

## Usage

### Basic Usage
```bash
# Monitor all MIDI messages on port 0
./midi_monitor

# Show only Control Change messages
./midi_monitor -c

# List available MIDI ports
./midi_monitor -l

# Use a specific port
./midi_monitor -p 1
```

### Command Line Options
- `-p, --port <num>`: Select MIDI input port (default: 0)
- `-c, --cc-only`: Show only Control Change (CC) messages
- `-l, --list`: List available MIDI input ports
- `-h, --help`: Show help message

### Example Output

```
Opened MIDI input port 0: USB MIDI Device

Listening for MIDI messages...
Filtering: All message types
Press Ctrl+C to exit.

[0.000] Note On     Ch1: Note 60, Velocity 100 [90 3C 64]
[0.100] CC          Ch1: CC 1, Value 64 [B0 01 40]
[0.200] Note Off    Ch1: Note 60, Velocity 0 [80 3C 00]
```

## Message Types

The program recognizes and displays:

- **Note On/Off**: MIDI notes with velocity
- **Control Change (CC)**: MIDI controllers (knobs, sliders, etc.)
- **Program Change**: Patch/program selection
- **Aftertouch**: Key pressure after initial press
- **Channel Pressure**: Overall channel pressure
- **Pitch Bend**: Pitch wheel changes
- **System Messages**: Timing, sysex, etc.

## Installation

### macOS
```bash
make package
# Then double-click MIDIMonitor.pkg to install
```

### Linux / Raspberry Pi
```bash
# Debian/Ubuntu
make -f Makefile.linux deb

# Fedora/RHEL
make -f Makefile.linux rpm

# Or install manually
sudo make -f Makefile.linux install
```

### Windows
```bash
# Build installer
make -f Makefile.windows installer
# Then run the generated .exe installer
```

## Troubleshooting

### No MIDI ports found
- Ensure your USB MIDI device is connected
- Check that the device is recognized by your system
- Try running with `-l` to list available ports

### Compilation errors
- **macOS**: Ensure Xcode Command Line Tools are installed (`xcode-select --install`)
- **Linux**: Ensure ALSA development headers are installed (see Prerequisites)
- **Windows**: Ensure you have a C++ compiler (MinGW, MSYS2, or Visual Studio)

### Permission issues (Linux)
You may need to add your user to the audio group:
```bash
sudo usermod -a -G audio $USER
```
Then log out and back in.

## Makefile Targets

### macOS
- `make`: Build the program
- `make clean`: Remove build artifacts
- `make package`: Create installer package
- `make run`: Run with default settings
- `make run-cc`: Run with CC filter
- `make list`: List available MIDI ports

### Linux / Raspberry Pi
- `make -f Makefile.linux`: Build the program
- `make -f Makefile.linux clean`: Remove build artifacts
- `make -f Makefile.linux deb`: Create Debian package
- `make -f Makefile.linux rpm`: Create RPM package
- `make -f Makefile.linux install`: Install to system

### Windows
- `make -f Makefile.windows`: Build the program
- `make -f Makefile.windows clean`: Remove build artifacts
- `make -f Makefile.windows installer`: Create installer
