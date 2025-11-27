#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <alsa/asoundlib.h>
#include <time.h>
#include <stdbool.h>
#include <poll.h>

// Global variables for cleanup
snd_seq_t *seq_handle = NULL;
int port_in = -1;
int running = 1;
bool cc_only = false;
struct timespec start_time;

// Get current timestamp in seconds
double get_timestamp() {
    struct timespec current_time;
    clock_gettime(CLOCK_MONOTONIC, &current_time);
    double elapsed = (current_time.tv_sec - start_time.tv_sec) + 
                     (current_time.tv_nsec - start_time.tv_nsec) / 1e9;
    return elapsed;
}

// Signal handler for graceful shutdown
void signal_handler(int sig) {
    (void)sig;
    printf("\nShutting down...\n");
    running = 0;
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

// Function to list available MIDI input ports
void list_ports() {
    snd_seq_t *seq;
    snd_seq_client_info_t *cinfo;
    snd_seq_port_info_t *pinfo;
    
    if (snd_seq_open(&seq, "default", SND_SEQ_OPEN_INPUT, 0) < 0) {
        printf("Error: Cannot open ALSA sequencer\n");
        return;
    }
    
    snd_seq_client_info_alloca(&cinfo);
    snd_seq_port_info_alloca(&pinfo);
    
    snd_seq_client_info_set_client(cinfo, -1);
    int count = 0;
    
    while (snd_seq_query_next_client(seq, cinfo) >= 0) {
        int client = snd_seq_client_info_get_client(cinfo);
        snd_seq_port_info_set_client(pinfo, client);
        snd_seq_port_info_set_port(pinfo, -1);
        
        while (snd_seq_query_next_port(seq, pinfo) >= 0) {
            unsigned int caps = snd_seq_port_info_get_capability(pinfo);
            if (caps & SND_SEQ_PORT_CAP_READ && caps & SND_SEQ_PORT_CAP_SUBS_READ) {
                printf("  %d: %s:%s\n", count++,
                       snd_seq_client_info_get_name(cinfo),
                       snd_seq_port_info_get_name(pinfo));
            }
        }
    }
    
    if (count == 0) {
        printf("No MIDI input ports available.\n");
    }
    
    snd_seq_close(seq);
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
    int client, port_in_local;
    snd_seq_addr_t sender;
    snd_seq_event_t *ev;
    int npfd;
    struct pollfd *pfd;
    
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
    
    // Initialize start time
    clock_gettime(CLOCK_MONOTONIC, &start_time);
    
    // List ports if requested
    if (list_ports_flag) {
        list_ports();
        return 0;
    }
    
    // Open sequencer
    if (snd_seq_open(&seq_handle, "default", SND_SEQ_OPEN_INPUT, 0) < 0) {
        printf("Error: Cannot open ALSA sequencer\n");
        return 1;
    }
    
    snd_seq_set_client_name(seq_handle, "MIDI Monitor");
    client = snd_seq_client_id(seq_handle);
    
    // Create input port
    port_in_local = snd_seq_create_simple_port(seq_handle, "Input Port",
                                                SND_SEQ_PORT_CAP_WRITE | SND_SEQ_PORT_CAP_SUBS_WRITE,
                                                SND_SEQ_PORT_TYPE_MIDI_GENERIC);
    if (port_in_local < 0) {
        printf("Error: Cannot create input port\n");
        snd_seq_close(seq_handle);
        return 1;
    }
    
    port_in = port_in_local;
    
    // Enumerate and connect to the specified port, polling if not available
    snd_seq_client_info_t *cinfo;
    snd_seq_port_info_t *pinfo;
    snd_seq_client_info_alloca(&cinfo);
    snd_seq_port_info_alloca(&pinfo);
    
    bool found = false;
    while (!found && running) {
        snd_seq_client_info_set_client(cinfo, -1);
        int current_port = 0;
        snd_seq_addr_t source_addr;
        
        // Count available ports first
        int available_ports = 0;
        while (snd_seq_query_next_client(seq_handle, cinfo) >= 0) {
            int client_id = snd_seq_client_info_get_client(cinfo);
            snd_seq_port_info_set_client(pinfo, client_id);
            snd_seq_port_info_set_port(pinfo, -1);
            
            while (snd_seq_query_next_port(seq_handle, pinfo) >= 0) {
                unsigned int caps = snd_seq_port_info_get_capability(pinfo);
                if (caps & SND_SEQ_PORT_CAP_READ && caps & SND_SEQ_PORT_CAP_SUBS_READ) {
                    available_ports++;
                }
            }
        }
        
        if (available_ports == 0) {
            printf("No MIDI input ports available. Waiting for device... (Press Ctrl+C to quit)\n");
            usleep(2000000); // Wait 2 seconds before checking again
            continue;
        }
        
        if (port < 0 || port >= available_ports) {
            printf("Port %d is not available. Available ports: 0-%d\n", port, available_ports - 1);
            list_ports();
            printf("Waiting for port %d to become available... (Press Ctrl+C to quit)\n", port);
            usleep(2000000); // Wait 2 seconds before checking again
            continue;
        }
        
        // Try to find and connect to the specified port
        snd_seq_client_info_set_client(cinfo, -1);
        current_port = 0;
        while (snd_seq_query_next_client(seq_handle, cinfo) >= 0) {
            int client_id = snd_seq_client_info_get_client(cinfo);
            snd_seq_port_info_set_client(pinfo, client_id);
            snd_seq_port_info_set_port(pinfo, -1);
            
            while (snd_seq_query_next_port(seq_handle, pinfo) >= 0) {
                unsigned int caps = snd_seq_port_info_get_capability(pinfo);
                if (caps & SND_SEQ_PORT_CAP_READ && caps & SND_SEQ_PORT_CAP_SUBS_READ) {
                    if (current_port == port) {
                        source_addr = *snd_seq_port_info_get_addr(pinfo);
                        if (snd_seq_connect_from(seq_handle, port_in, source_addr.client, source_addr.port) < 0) {
                            printf("Error: Cannot connect to MIDI port %d\n", port);
                            usleep(2000000);
                            break;
                        }
                        found = true;
                        const char *client_name = snd_seq_client_info_get_name(cinfo);
                        const char *port_name = snd_seq_port_info_get_name(pinfo);
                        printf("Hutchinson Creative 2025\n");
                        printf("Opened MIDI input port %d: %s:%s\n", port, client_name, port_name);
                        break;
                    }
                    current_port++;
                }
            }
            if (found) break;
        }
    }
    
    if (!running) {
        if (port_in >= 0) {
            snd_seq_delete_simple_port(seq_handle, port_in);
        }
        snd_seq_close(seq_handle);
        return 0;
    }
    printf("\nListening for MIDI messages...\n");
    if (cc_only) {
        printf("Filtering: Control Change messages only\n");
    } else {
        printf("Filtering: All message types\n");
    }
    printf("Press Ctrl+C to exit.\n\n");
    
    // Get file descriptors for polling
    npfd = snd_seq_poll_descriptors_count(seq_handle, POLLIN);
    pfd = (struct pollfd *)alloca(npfd * sizeof(struct pollfd));
    snd_seq_poll_descriptors(seq_handle, pfd, npfd, POLLIN);
    
    // Main event loop
    while (running) {
        if (poll(pfd, npfd, 100) > 0) {
            do {
                snd_seq_event_input(seq_handle, &ev);
                
                if (ev->type == SND_SEQ_EVENT_NOTEON ||
                    ev->type == SND_SEQ_EVENT_NOTEOFF ||
                    ev->type == SND_SEQ_EVENT_KEYPRESS ||
                    ev->type == SND_SEQ_EVENT_CONTROLLER ||
                    ev->type == SND_SEQ_EVENT_PGMCHANGE ||
                    ev->type == SND_SEQ_EVENT_CHANPRESS ||
                    ev->type == SND_SEQ_EVENT_PITCHBEND ||
                    ev->type == SND_SEQ_EVENT_SYSEX) {
                    
                    unsigned char data[3];
                    int length = 0;
                    
                    // Convert ALSA event to MIDI bytes
                    if (ev->type == SND_SEQ_EVENT_NOTEON) {
                        data[0] = 0x90 | (ev->data.note.channel & 0x0F);
                        data[1] = ev->data.note.note;
                        data[2] = ev->data.note.velocity;
                        length = 3;
                    } else if (ev->type == SND_SEQ_EVENT_NOTEOFF) {
                        data[0] = 0x80 | (ev->data.note.channel & 0x0F);
                        data[1] = ev->data.note.note;
                        data[2] = ev->data.note.velocity;
                        length = 3;
                    } else if (ev->type == SND_SEQ_EVENT_KEYPRESS) {
                        data[0] = 0xA0 | (ev->data.note.channel & 0x0F);
                        data[1] = ev->data.note.note;
                        data[2] = ev->data.note.velocity;
                        length = 3;
                    } else if (ev->type == SND_SEQ_EVENT_CONTROLLER) {
                        data[0] = 0xB0 | (ev->data.control.channel & 0x0F);
                        data[1] = ev->data.control.param;
                        data[2] = ev->data.control.value;
                        length = 3;
                    } else if (ev->type == SND_SEQ_EVENT_PGMCHANGE) {
                        data[0] = 0xC0 | (ev->data.control.channel & 0x0F);
                        data[1] = ev->data.control.value;
                        length = 2;
                    } else if (ev->type == SND_SEQ_EVENT_CHANPRESS) {
                        data[0] = 0xD0 | (ev->data.control.channel & 0x0F);
                        data[1] = ev->data.control.value;
                        length = 2;
                    } else if (ev->type == SND_SEQ_EVENT_PITCHBEND) {
                        data[0] = 0xE0 | (ev->data.control.channel & 0x0F);
                        int value = ev->data.control.value + 8192; // Convert to 0-16383
                        data[1] = value & 0x7F;
                        data[2] = (value >> 7) & 0x7F;
                        length = 3;
                    } else if (ev->type == SND_SEQ_EVENT_SYSEX) {
                        // Handle SYSEX
                        display_message(ev->data.ext.ptr, ev->data.ext.len);
                        snd_seq_free_event(ev);
                        continue;
                    }
                    
                    if (length > 0) {
                        display_message(data, length);
                    }
                }
                
                snd_seq_free_event(ev);
            } while (snd_seq_event_input_pending(seq_handle, 0) > 0);
        }
    }
    
    // Cleanup
    if (port_in >= 0) {
        snd_seq_delete_simple_port(seq_handle, port_in);
    }
    if (seq_handle) {
        snd_seq_close(seq_handle);
    }
    
    printf("\nHutchinson Creative, 2025\n");
    return 0;
}

