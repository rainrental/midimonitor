#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <RtMidi.h>

// Global variables for cleanup
RtMidiIn *midiIn = NULL;
int running = 1;

// Signal handler for graceful shutdown
void signal_handler(int sig) {
    printf("\nShutting down...\n");
    running = 0;
    if (midiIn) {
        midiIn->closePort();
    }
}

// Function to display MIDI message with detailed information
void display_message(double deltatime, std::vector<unsigned char> *message, void *userData) {
    if (message->empty()) return;
    
    bool *filter_cc = (bool*)userData;
    unsigned char status = message->at(0);
    unsigned char channel = (status & 0x0F) + 1;
    unsigned char message_type = status & 0xF0;
    
    // Check if we should filter for CC messages only
    if (*filter_cc && message_type != 0xB0) {
        return;
    }
    
    // Print timestamp
    printf("[%.3f] ", deltatime);
    
    // Parse and display different message types
    switch (message_type) {
        case 0x80: // Note Off
            printf("Note Off    Ch%d: Note %d, Velocity %d", 
                   channel, message->at(1), message->at(2));
            break;
            
        case 0x90: // Note On
            printf("Note On     Ch%d: Note %d, Velocity %d", 
                   channel, message->at(1), message->at(2));
            break;
            
        case 0xA0: // Aftertouch
            printf("Aftertouch  Ch%d: Note %d, Pressure %d", 
                   channel, message->at(1), message->at(2));
            break;
            
        case 0xB0: // Control Change (CC)
            printf("CC          Ch%d: CC %d, Value %d", 
                   channel, message->at(1), message->at(2));
            break;
            
        case 0xC0: // Program Change
            printf("Program Chg Ch%d: Program %d", 
                   channel, message->at(1));
            break;
            
        case 0xD0: // Channel Pressure
            printf("Chan Press  Ch%d: Pressure %d", 
                   channel, message->at(1));
            break;
            
        case 0xE0: // Pitch Bend
            printf("Pitch Bend  Ch%d: Value %d", 
                   channel, message->at(1) | (message->at(2) << 7));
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
    for (size_t i = 0; i < message->size(); i++) {
        printf("%02X", message->at(i));
        if (i < message->size() - 1) printf(" ");
    }
    printf("]\n");
}

// Function to list available MIDI input ports
void list_ports(RtMidiIn *midiIn) {
    unsigned int nPorts = midiIn->getPortCount();
    
    if (nPorts == 0) {
        printf("No MIDI input ports available.\n");
        return;
    }
    
    printf("Available MIDI input ports:\n");
    for (unsigned int i = 0; i < nPorts; i++) {
        printf("  %d: %s\n", i, midiIn->getPortName(i).c_str());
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
    bool cc_only = false;
    bool list_ports_flag = false;
    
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
    
    try {
        // Create MIDI input object
        midiIn = new RtMidiIn();
        
        // Set up signal handlers for graceful shutdown
        signal(SIGINT, signal_handler);
        signal(SIGTERM, signal_handler);
        
        // List ports if requested
        if (list_ports_flag) {
            list_ports(midiIn);
            delete midiIn;
            return 0;
        }
        
        // Check available ports
        unsigned int nPorts = midiIn->getPortCount();
        if (nPorts == 0) {
            printf("No MIDI input ports available.\n");
            delete midiIn;
            return 1;
        }
        
        // Validate port number
        if (port < 0 || (unsigned int)port >= nPorts) {
            printf("Error: Port %d is not available. Available ports: 0-%d\n", 
                   port, nPorts - 1);
            list_ports(midiIn);
            delete midiIn;
            return 1;
        }
        
        // Open the specified port
        midiIn->openPort(port);
        printf("Opened MIDI input port %d: %s\n", 
               port, midiIn->getPortName(port).c_str());
        
        // Set the callback function
        midiIn->setCallback(&display_message, &cc_only);
        
        // Configure what messages to ignore
        midiIn->ignoreTypes(false, false, false);
        
        printf("\nListening for MIDI messages...\n");
        if (cc_only) {
            printf("Filtering: Control Change messages only\n");
        } else {
            printf("Filtering: All message types\n");
        }
        printf("Press Ctrl+C to exit.\n\n");
        
        // Keep the program running
        while (running) {
            usleep(1000); // Small delay to prevent busy waiting
        }
        
    } catch (RtMidiError &error) {
        error.printMessage();
        if (midiIn) delete midiIn;
        return 1;
    }
    
    // Cleanup
    if (midiIn) {
        midiIn->closePort();
        delete midiIn;
    }
    
    return 0;
}
