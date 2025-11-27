#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <mmsystem.h>
#include <stdbool.h>

#pragma comment(lib, "winmm.lib")

// Global variables for cleanup
HMIDIIN hMidiIn = NULL;
int running = 1;
bool cc_only = false;
DWORD startTime = 0;

// Get current timestamp in seconds
double get_timestamp() {
    DWORD currentTime = timeGetTime();
    if (startTime == 0) {
        startTime = currentTime;
        return 0.0;
    }
    return (currentTime - startTime) / 1000.0;
}

// Function to display MIDI message with detailed information
void display_message(unsigned char *data, int length) {
    if (length == 0) return;
    
    unsigned char status = data[0];
    unsigned char channel = (status & 0x0F) + 1;
    unsigned char message_type = status & 0xF0;
    
    // Check if we should filter for CC messages only
    if (cc_only && message_type != 0xB0) {
        return;
    }
    
    // Print timestamp
    printf("[%.3f] ", get_timestamp());
    
    // Parse and display different message types
    switch (message_type) {
        case 0x80: // Note Off
            if (length >= 3) {
                printf("Note Off    Ch%d: Note %d, Velocity %d", 
                       channel, data[1], data[2]);
            }
            break;
            
        case 0x90: // Note On
            if (length >= 3) {
                printf("Note On     Ch%d: Note %d, Velocity %d", 
                       channel, data[1], data[2]);
            }
            break;
            
        case 0xA0: // Aftertouch
            if (length >= 3) {
                printf("Aftertouch  Ch%d: Note %d, Pressure %d", 
                       channel, data[1], data[2]);
            }
            break;
            
        case 0xB0: // Control Change (CC)
            if (length >= 3) {
                printf("CC          Ch%d: CC %d, Value %d", 
                       channel, data[1], data[2]);
            }
            break;
            
        case 0xC0: // Program Change
            if (length >= 2) {
                printf("Program Chg Ch%d: Program %d", 
                       channel, data[1]);
            }
            break;
            
        case 0xD0: // Channel Pressure
            if (length >= 2) {
                printf("Chan Press  Ch%d: Pressure %d", 
                       channel, data[1]);
            }
            break;
            
        case 0xE0: // Pitch Bend
            if (length >= 3) {
                printf("Pitch Bend  Ch%d: Value %d", 
                       channel, data[1] | (data[2] << 7));
            }
            break;
            
        case 0xF0: // System messages
            if (status == 0xF0) {
                printf("SysEx       ");
            } else if (status == 0xF1) {
                printf("MTC Quarter Frame");
            } else if (status == 0xF2) {
                printf("Song Position");
            } else if (status == 0xF3) {
                printf("Song Select");
            } else if (status == 0xF6) {
                printf("Tune Request");
            } else if (status == 0xF8) {
                printf("Timing Clock");
            } else if (status == 0xFA) {
                printf("Start");
            } else if (status == 0xFB) {
                printf("Continue");
            } else if (status == 0xFC) {
                printf("Stop");
            } else if (status == 0xFE) {
                printf("Active Sensing");
            } else if (status == 0xFF) {
                printf("Reset");
            } else {
                printf("System      0x%02X", status);
            }
            break;
            
        default:
            printf("Unknown     Ch%d: 0x%02X", channel, status);
            break;
    }
    
    // Print raw bytes
    printf(" [");
    for (int i = 0; i < length; i++) {
        printf("%02X", data[i]);
        if (i < length - 1) printf(" ");
    }
    printf("]\n");
}

// MIDI input callback
void CALLBACK MidiInProc(HMIDIIN hMidiIn, UINT wMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2) {
    (void)hMidiIn;
    (void)dwInstance;
    (void)dwParam2;
    
    if (wMsg == MIM_DATA) {
        DWORD message = (DWORD)dwParam1;
        unsigned char data[3];
        int length = 0;
        
        unsigned char status = (unsigned char)(message & 0xFF);
        unsigned char byte1 = (unsigned char)((message >> 8) & 0xFF);
        unsigned char byte2 = (unsigned char)((message >> 16) & 0xFF);
        
        // Determine message length based on status byte
        if ((status & 0xF0) == 0xC0 || (status & 0xF0) == 0xD0) {
            // Program Change or Channel Pressure (2 bytes)
            data[0] = status;
            data[1] = byte1;
            length = 2;
        } else if ((status & 0xF0) >= 0x80 && (status & 0xF0) <= 0xE0) {
            // Most other messages (3 bytes)
            data[0] = status;
            data[1] = byte1;
            data[2] = byte2;
            length = 3;
        } else if (status == 0xF0) {
            // SysEx - handled separately
            return;
        } else {
            // System messages (1 byte)
            data[0] = status;
            length = 1;
        }
        
        if (length > 0) {
            display_message(data, length);
        }
    } else if (wMsg == MIM_LONGDATA) {
        // Handle SysEx messages
        MIDIHDR *hdr = (MIDIHDR *)dwParam1;
        if (hdr && hdr->lpData && hdr->dwBytesRecorded > 0) {
            display_message((unsigned char *)hdr->lpData, hdr->dwBytesRecorded);
        }
    }
}

// Function to list available MIDI input ports
void list_ports() {
    int numDevices = midiInGetNumDevs();
    
    if (numDevices == 0) {
        printf("No MIDI input ports available.\n");
        return;
    }
    
    printf("Available MIDI input ports:\n");
    for (int i = 0; i < numDevices; i++) {
        MIDIINCAPS caps;
        if (midiInGetDevCaps(i, &caps, sizeof(caps)) == MMSYSERR_NOERROR) {
            printf("  %d: %s\n", i, caps.szPname);
        }
    }
}

// Function to print usage information
void print_usage(const char *program_name) {
    printf("Usage: %s [options]\n", program_name);
    printf("Options:\n");
    printf("  -p, --port <num>     Select MIDI input port (default: 0)\n");
    printf("  -c, --cc-only        Show only Control Change (CC) messages\n");
    printf("  -l, --list           List available MIDI input ports\n");
    printf("  -h, --help           Show this help message\n");
    printf("\nExamples:\n");
    printf("  %s                   # Monitor all MIDI messages on port 0\n", program_name);
    printf("  %s -c                # Show only CC messages\n", program_name);
    printf("  %s -p 1              # Use MIDI port 1\n", program_name);
    printf("  %s -l                # List available ports\n", program_name);
}

// Console control handler for graceful shutdown
BOOL WINAPI ConsoleCtrlHandler(DWORD dwCtrlType) {
    (void)dwCtrlType;
    printf("\nShutting down...\n");
    running = 0;
    return TRUE;
}

int main(int argc, char *argv[]) {
    int port = 0;
    bool list_ports_flag = false;
    MMRESULT result;
    MIDIINCAPS caps;
    
    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "-l") == 0 || strcmp(argv[i], "--list") == 0) {
            list_ports_flag = true;
        } else if (strcmp(argv[i], "-c") == 0 || strcmp(argv[i], "--cc-only") == 0) {
            cc_only = true;
        } else if (strcmp(argv[i], "-p") == 0 || strcmp(argv[i], "--port") == 0) {
            if (i + 1 < argc) {
                port = atoi(argv[++i]);
            } else {
                printf("Error: -p/--port requires a port number\n");
                return 1;
            }
        } else {
            printf("Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }
    
    // Set up console control handler for graceful shutdown
    SetConsoleCtrlHandler(ConsoleCtrlHandler, TRUE);
    
    // Initialize time
    timeBeginPeriod(1); // 1ms resolution
    
    // List ports if requested
    if (list_ports_flag) {
        list_ports();
        return 0;
    }
    
    // Check available ports and poll if none available
    int numDevices = midiInGetNumDevs();
    while (numDevices == 0 && running) {
        printf("No MIDI input ports available. Waiting for device... (Press Ctrl+C to quit)\n");
        Sleep(2000); // Wait 2 seconds before checking again
        numDevices = midiInGetNumDevs();
    }
    
    if (!running) {
        timeEndPeriod(1);
        return 0;
    }
    
    // Validate port number and poll if not available
    while ((port < 0 || port >= numDevices) && running) {
        printf("Port %d is not available. Available ports: 0-%d\n", 
               port, numDevices - 1);
        list_ports();
        printf("Waiting for port %d to become available... (Press Ctrl+C to quit)\n", port);
        Sleep(2000); // Wait 2 seconds before checking again
        numDevices = midiInGetNumDevs();
    }
    
    if (!running) {
        timeEndPeriod(1);
        return 0;
    }
    
    // Get device capabilities
    result = midiInGetDevCaps(port, &caps, sizeof(caps));
    if (result != MMSYSERR_NOERROR) {
        printf("Error: Cannot get device capabilities (error %d)\n", result);
        timeEndPeriod(1);
        return 1;
    }
    
    // Open MIDI input device
    result = midiInOpen(&hMidiIn, port, (DWORD_PTR)MidiInProc, 0, CALLBACK_FUNCTION);
    if (result != MMSYSERR_NOERROR) {
        printf("Error: Cannot open MIDI input device (error %d)\n", result);
        timeEndPeriod(1);
        return 1;
    }
    
    // Start MIDI input
    result = midiInStart(hMidiIn);
    if (result != MMSYSERR_NOERROR) {
        printf("Error: Cannot start MIDI input (error %d)\n", result);
        midiInClose(hMidiIn);
        timeEndPeriod(1);
        return 1;
    }
    
    printf("Hutchinson Creative 2025\n");
    printf("Opened MIDI input port %d: %s\n", port, caps.szPname);
    printf("\nListening for MIDI messages...\n");
    if (cc_only) {
        printf("Filtering: Control Change messages only\n");
    } else {
        printf("Filtering: All message types\n");
    }
    printf("Press Ctrl+C to exit.\n\n");
    
    // Initialize start time
    startTime = timeGetTime();
    
    // Main loop
    while (running) {
        Sleep(10); // Small delay to prevent busy waiting
    }
    
    // Cleanup
    if (hMidiIn) {
        midiInStop(hMidiIn);
        midiInClose(hMidiIn);
    }
    timeEndPeriod(1);
    
    printf("\nHutchinson Creative, 2025\n");
    return 0;
}


