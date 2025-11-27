# MIDI Monitor Installer

## Installation

1. Double-click `MIDIMonitor.pkg` to open the installer
2. Follow the installation wizard
3. The `mm` command will be installed to `/usr/local/bin`
4. You can now run `mm` from any terminal

## Building the Installer

To create a new installer package:

```bash
make clean
make package
```

This will:
- Build the `mm` executable
- Sign it with your Developer ID certificate
- Create a signed installer package (`MIDIMonitor.pkg`)

## Notes

- The binary is signed with Developer ID Application certificate
- The package installer is unsigned (requires Developer ID Installer certificate for full signing)
- The installed binary will be available system-wide as `mm`

## Uninstallation

To remove the installed binary:

```bash
sudo rm /usr/local/bin/mm
```

