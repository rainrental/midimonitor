# Makefile for MIDI Monitor
# Uses macOS native Core MIDI framework (no external dependencies)

CC = clang++
CFLAGS = -Wall -Wextra -O2 -std=c++11
LIBS = -framework CoreMIDI -framework CoreFoundation
TARGET = midime
SOURCE = midi_monitor.cpp
PACKAGE_NAME = MIDIMonitor
VERSION = 1.1.1
DEVELOPER_ID = "Developer ID Application: Hutchinson Creative Ltd (PDWWG58F54)"
DEVELOPER_ID_HASH = 546EFBB8BB2BAADA22272DCD67F3BB63678FFBAB
INSTALL_DIR = /usr/local/bin

# Default target
all: $(TARGET)

# Build the program
$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCE) $(LIBS)
	@echo "Code signing binary..."
	@codesign --force --sign $(DEVELOPER_ID_HASH) --options runtime --timestamp $(TARGET) || echo "Warning: Code signing failed, continuing without signature"

# Clean build artifacts
clean:
	rm -f $(TARGET)
	rm -rf build pkg $(PACKAGE_NAME).pkg

# Check if Core MIDI framework is available (macOS only)
check-deps:
	@echo "Checking for Core MIDI framework..."
	@if [ "$$(uname)" = "Darwin" ]; then \
		echo "Core MIDI framework available (macOS native)"; \
	else \
		echo "Error: This program requires macOS with Core MIDI framework"; \
		exit 1; \
	fi

# Run the program with default settings
run: $(TARGET)
	./$(TARGET)

# Run with CC filter
run-cc: $(TARGET)
	./$(TARGET) -c

# List available MIDI ports
list: $(TARGET)
	./$(TARGET) -l

# Show help
help: $(TARGET)
	./$(TARGET) -h

# Create installer package
package: $(TARGET)
	@echo "Creating installer package..."
	@mkdir -p build/root$(INSTALL_DIR)
	@mkdir -p pkg
	@cp $(TARGET) build/root$(INSTALL_DIR)/
	@chmod 755 build/root$(INSTALL_DIR)/$(TARGET)
	@echo "Code signing binary in package..."
	@codesign --force --sign $(DEVELOPER_ID_HASH) --options runtime --timestamp build/root$(INSTALL_DIR)/$(TARGET) || echo "Warning: Code signing failed, continuing without signature"
	@echo "Building component package..."
	@pkgbuild --root build/root \
		--identifier com.hutchinsoncreative.midimonitor \
		--version $(VERSION) \
		--install-location / \
		--scripts scripts \
		pkg/$(PACKAGE_NAME)-component.pkg
	@echo "Building distribution package..."
	@if security find-identity -v -p codesigning | grep -q "Developer ID Installer"; then \
		INSTALLER_ID=$$(security find-identity -v -p codesigning | grep "Developer ID Installer" | head -1 | sed 's/.*"\(.*\)".*/\1/'); \
		productbuild --package pkg/$(PACKAGE_NAME)-component.pkg --sign "$$INSTALLER_ID" $(PACKAGE_NAME).pkg; \
	elif security find-identity -v -p codesigning | grep -q "Developer ID Application.*Hutchinson Creative"; then \
		echo "Note: Using Developer ID Application certificate for package signing..."; \
		APP_ID=$$(security find-identity -v -p codesigning | grep "Developer ID Application.*Hutchinson Creative" | head -1 | sed 's/.*"\(.*\)".*/\1/'); \
		productbuild --package pkg/$(PACKAGE_NAME)-component.pkg --sign "$$APP_ID" $(PACKAGE_NAME).pkg || productbuild --package pkg/$(PACKAGE_NAME)-component.pkg $(PACKAGE_NAME).pkg; \
	else \
		echo "Warning: No Developer ID certificate found. Creating unsigned package."; \
		productbuild --package pkg/$(PACKAGE_NAME)-component.pkg $(PACKAGE_NAME).pkg; \
	fi
	@echo "Installer package created: $(PACKAGE_NAME).pkg"
	@rm -rf build pkg

# Create signed DMG
dmg: package
	@echo "Creating DMG..."
	@mkdir -p build/dmg
	@cp $(PACKAGE_NAME).pkg build/dmg/
	@hdiutil create -volname "$(PACKAGE_NAME)" -srcfolder build/dmg -ov -format UDZO $(PACKAGE_NAME).dmg
	@echo "Signing DMG..."
	@codesign --force --sign $(DEVELOPER_ID_HASH) --options runtime --timestamp $(PACKAGE_NAME).dmg || echo "Warning: DMG signing failed"
	@rm -rf build/dmg
	@echo "DMG created: $(PACKAGE_NAME).dmg"

# Phony targets
.PHONY: all clean check-deps run run-cc list help package dmg
