# Building for Raspberry Pi

## Quick Answer

**The repository does NOT currently have a pre-compiled Linux binary.** You need to compile it on your Raspberry Pi.

## Steps to Build on Raspberry Pi

1. **Clone or copy the repository to your Raspberry Pi**

2. **Install build dependencies:**
   ```bash
   sudo apt-get update
   sudo apt-get install build-essential libasound2-dev
   ```

3. **Build the binary:**
   ```bash
   # Option 1: Use the build script
   ./build_raspberrypi.sh
   
   # Option 2: Build manually
   g++ -Wall -Wextra -O2 -std=c++11 -o mml midi_monitor_linux.cpp -lasound -lpthread
   ```

4. **The binary will be created as `mml`**

5. **Optional: Install system-wide:**
   ```bash
   sudo cp mml /usr/local/bin/
   sudo chmod 755 /usr/local/bin/mml
   ```

## What You Need

- Raspberry Pi (any model)
- Raspberry Pi OS (or any Debian-based Linux)
- Internet connection (for installing dependencies)
- USB MIDI device (to test)

## Files Needed on Raspberry Pi

You only need these files:
- `midi_monitor_linux.cpp` - The source code
- `build_raspberrypi.sh` - The build script (optional)

## Git Status

**Current branch:** `feature/midime-improvements`  
**Status:** Not merged to main yet

To get the latest code:
```bash
git checkout feature/midime-improvements
```

Or if you want the main branch (older version):
```bash
git checkout main
```

## Architecture Notes

- **Raspberry Pi 4/5 with 64-bit OS**: Uses ARM64 (aarch64)
- **Raspberry Pi 2/3 with 32-bit OS**: Uses ARM32 (armv7l/armv6l)
- The build script auto-detects your architecture

## Troubleshooting

If you get "alsa/asoundlib.h: No such file":
```bash
sudo apt-get install libasound2-dev
```

If you get permission errors when running:
```bash
sudo usermod -a -G audio $USER
# Then log out and back in
```

