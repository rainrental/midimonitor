#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <CoreMIDI/CoreMIDI.h>
#include <mach/mach_time.h>

// Global variables for cleanup
MIDIClientRef midiClient = 0;
MIDIPortRef inputPort = 0;
MIDIEndpointRef sourceEndpoint = 0;
int running = 1;
bool cc_only = false;
double startTime = 0;

// Convert mach time to seconds
double machTimeToSeconds(uint64_t machTime) {
    mach_timebase_info_data_t timebase;
    mach_timebase_info(&timebase);
    return (double)machTime * (double)timebase.numer / (double)timebase.denom / 1e9;
}

// Function to display MIDI message with detailed information
void display_message(const MIDIPacketList *pktlist, void *refCon __attribute__((unused))) {
    const MIDIPacket *packet = &pktlist->packet[0];
    
    for (UInt32 i = 0; i < pktlist->numPackets; i++) {
        if (packet->length == 0) {
            packet = MIDIPacketNext(packet);
            continue;
        }
        
        // Calculate timestamp
        double timestamp = machTimeToSeconds(packet->timeStamp - startTime);
        if (startTime == 0) {
            startTime = packet->timeStamp;
            timestamp = 0.0;
        }
        
        unsigned char status = packet->data[0];
        unsigned char channel = (status & 0x0F) + 1;
        unsigned char message_type = status & 0xF0;
        
        // Check if we should filter for CC messages only
        if (cc_only && message_type != 0xB0) {
            packet = MIDIPacketNext(packet);
            continue;
        }
        
        // Print timestamp
        printf("[%.3f] ", timestamp);
        
        // Parse and display different message types
        switch (message_type) {
            case 0x80: // Note Off
                if (packet->length >= 3) {
                    printf("Note Off    Ch%d: Note %d, Velocity %d", 
                           channel, packet->data[1], packet->data[2]);
                }
                break;
                
            case 0x90: // Note On
                if (packet->length >= 3) {
                    printf("Note On     Ch%d: Note %d, Velocity %d", 
                           channel, packet->data[1], packet->data[2]);
                }
                break;
                
            case 0xA0: // Aftertouch
                if (packet->length >= 3) {
                    printf("Aftertouch  Ch%d: Note %d, Pressure %d", 
                           channel, packet->data[1], packet->data[2]);
                }
                break;
                
            case 0xB0: // Control Change (CC)
                if (packet->length >= 3) {
                    printf("CC          Ch%d: CC %d, Value %d", 
                           channel, packet->data[1], packet->data[2]);
                }
                break;
                
            case 0xC0: // Program Change
                if (packet->length >= 2) {
                    printf("Program Chg Ch%d: Program %d", 
                           channel, packet->data[1]);
                }
                break;
                
            case 0xD0: // Channel Pressure
                if (packet->length >= 2) {
                    printf("Chan Press  Ch%d: Pressure %d", 
                           channel, packet->data[1]);
                }
                break;
                
            case 0xE0: // Pitch Bend
                if (packet->length >= 3) {
                    printf("Pitch Bend  Ch%d: Value %d", 
                           channel, packet->data[1] | (packet->data[2] << 7));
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
        for (UInt16 j = 0; j < packet->length; j++) {
            printf("%02X", packet->data[j]);
            if (j < packet->length - 1) printf(" ");
        }
        printf("]\n");
        
        packet = MIDIPacketNext(packet);
    }
}

// MIDI read proc callback
void midiReadProc(const MIDIPacketList *pktlist, void *readProcRefCon __attribute__((unused)), void *srcConnRefCon __attribute__((unused))) {
    display_message(pktlist, readProcRefCon);
}

// Signal handler for graceful shutdown
void signal_handler(int sig __attribute__((unused))) {
    printf("\nShutting down...\n");
    running = 0;
}

// Function to list available MIDI input ports
void list_ports() {
    ItemCount sourceCount = MIDIGetNumberOfSources();
    
    if (sourceCount == 0) {
        printf("No MIDI input ports available.\n");
        return;
    }
    
    printf("Available MIDI input ports:\n");
    for (ItemCount i = 0; i < sourceCount; i++) {
        MIDIEndpointRef source = MIDIGetSource(i);
        CFStringRef name = NULL;
        char nameBuffer[256];
        
        if (MIDIObjectGetStringProperty(source, kMIDIPropertyName, &name) == noErr) {
            if (CFStringGetCString(name, nameBuffer, sizeof(nameBuffer), kCFStringEncodingUTF8)) {
                printf("  %lu: %s\n", (unsigned long)i, nameBuffer);
            }
            CFRelease(name);
        } else {
            printf("  %lu: (unnamed)\n", (unsigned long)i);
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

int main(int argc, char *argv[]) {
    int port = 0;
    bool list_ports_flag = false;
    OSStatus status;
    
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
    
    // Set up signal handlers for graceful shutdown
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    // Create MIDI client
    status = MIDIClientCreate(CFSTR("MIDI Monitor"), NULL, NULL, &midiClient);
    if (status != noErr) {
        printf("Error: Failed to create MIDI client (error %d)\n", (int)status);
        return 1;
    }
    
    // List ports if requested
    if (list_ports_flag) {
        list_ports();
        MIDIClientDispose(midiClient);
        return 0;
    }
    
    // Check available ports and poll if none available
    ItemCount sourceCount = MIDIGetNumberOfSources();
    while (sourceCount == 0 && running) {
        printf("No MIDI input ports available. Waiting for device... (Press Ctrl+C to quit)\n");
        usleep(2000000); // Wait 2 seconds before checking again
        sourceCount = MIDIGetNumberOfSources();
    }
    
    if (!running) {
        MIDIClientDispose(midiClient);
        return 0;
    }
    
    // Validate port number
    while ((port < 0 || (ItemCount)port >= sourceCount) && running) {
        printf("Port %d is not available. Available ports: 0-%lu\n", 
               port, (unsigned long)(sourceCount - 1));
        list_ports();
        printf("Waiting for port %d to become available... (Press Ctrl+C to quit)\n", port);
        usleep(2000000); // Wait 2 seconds before checking again
        sourceCount = MIDIGetNumberOfSources();
    }
    
    if (!running) {
        MIDIClientDispose(midiClient);
        return 0;
    }
    
    // Get the source endpoint
    sourceEndpoint = MIDIGetSource(port);
    
    // Get source name
    CFStringRef sourceName = NULL;
    char nameBuffer[256];
    const char *sourceNameStr = "(unnamed)";
    if (MIDIObjectGetStringProperty(sourceEndpoint, kMIDIPropertyName, &sourceName) == noErr) {
        if (CFStringGetCString(sourceName, nameBuffer, sizeof(nameBuffer), kCFStringEncodingUTF8)) {
            sourceNameStr = nameBuffer;
        }
        CFRelease(sourceName);
    }
    
    // Create input port
    status = MIDIInputPortCreate(midiClient, CFSTR("Input Port"), midiReadProc, NULL, &inputPort);
    if (status != noErr) {
        printf("Error: Failed to create MIDI input port (error %d)\n", (int)status);
        MIDIClientDispose(midiClient);
        return 1;
    }
    
    // Connect the source to the input port
    status = MIDIPortConnectSource(inputPort, sourceEndpoint, NULL);
    if (status != noErr) {
        printf("Error: Failed to connect MIDI source (error %d)\n", (int)status);
        MIDIClientDispose(midiClient);
        return 1;
    }
    
    printf("Hutchinson Creative 2025\n");
    printf("Opened MIDI input port %d: %s\n", port, sourceNameStr);
    printf("\nListening for MIDI messages...\n");
    if (cc_only) {
        printf("Filtering: Control Change messages only\n");
    } else {
        printf("Filtering: All message types\n");
    }
    printf("Press Ctrl+C to exit.\n\n");
    
    // Initialize start time
    startTime = mach_absolute_time();
    
    // Keep the program running
    while (running) {
        usleep(100000); // 100ms delay to prevent busy waiting
    }
    
    // Cleanup
    if (inputPort) {
        if (sourceEndpoint) {
            MIDIPortDisconnectSource(inputPort, sourceEndpoint);
        }
        MIDIPortDispose(inputPort);
    }
    if (midiClient) {
        MIDIClientDispose(midiClient);
    }
    
    printf("\nHutchinson Creative, 2025\n");
    return 0;
}
