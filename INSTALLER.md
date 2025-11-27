# MIDI Monitor Installer

## Installation

1. Double-click `MIDIMonitor.pkg` to open the installer
2. Follow the installation wizard
3. The `midime` command will be installed to `/usr/local/bin`
4. You can now run `midime` from any terminal

## Building the Installer

To create a new installer package:

```bash
make clean
make package
```

This will:
- Build the `midime` executable
- Sign it with your Developer ID certificate
- Create a signed installer package (`MIDIMonitor.pkg`)

## Notes

- The binary is signed with Developer ID Application certificate
- The package installer is unsigned (requires Developer ID Installer certificate for full signing)
- The installed binary will be available system-wide as `midime`

## Uninstallation

To remove the installed binary:

```bash
sudo rm /usr/local/bin/midime
```

