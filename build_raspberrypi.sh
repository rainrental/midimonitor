#!/bin/bash
# Build script for Raspberry Pi
# Run this on your Raspberry Pi

echo "Building midime for Raspberry Pi..."

# Detect architecture
ARCH=$(uname -m)
echo "Detected architecture: $ARCH"

if [ "$ARCH" = "aarch64" ] || [ "$ARCH" = "arm64" ]; then
    # ARM64 (Raspberry Pi 4/5, 64-bit OS)
    echo "Compiling for ARM64..."
    g++ -Wall -Wextra -O2 -std=c++11 -o mml midi_monitor_linux.cpp -lasound -lpthread
elif [ "$ARCH" = "armv7l" ] || [ "$ARCH" = "armv6l" ]; then
    # ARM32 (Raspberry Pi 2/3, 32-bit OS)
    echo "Compiling for ARM32..."
    g++ -Wall -Wextra -O2 -std=c++11 -o mml midi_monitor_linux.cpp -lasound -lpthread
else
    echo "Unknown architecture: $ARCH"
    echo "Attempting to compile anyway..."
    g++ -Wall -Wextra -O2 -std=c++11 -o mml midi_monitor_linux.cpp -lasound -lpthread
fi

if [ -f "mml" ]; then
    chmod +x mml
    echo "Build successful! Binary created: mml"
    file mml
    echo ""
    echo "To install system-wide:"
    echo "  sudo cp mml /usr/local/bin/"
    echo "  sudo chmod 755 /usr/local/bin/mml"
else
    echo "Build failed!"
    exit 1
fi

