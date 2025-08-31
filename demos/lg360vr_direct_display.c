/*
 * LG 360 VR Direct Display Test
 * Attempts to send display data directly to the LG 360 VR via USB
 * Based on reverse engineering of the device protocol
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include <libusb-1.0/libusb.h>
#include <openhmd.h>

#define LG_VENDOR_ID  0x1004
#define LG_PRODUCT_ID 0x6374

// Display dimensions
#define DISPLAY_WIDTH  720   // Per eye
#define DISPLAY_HEIGHT 960
#define TOTAL_WIDTH    1440  // Both eyes
#define BYTES_PER_PIXEL 3    // RGB

// USB endpoints
#define EP_OUT 0x01
#define EP_IN  0x81

// Global state
static libusb_device_handle* usb_handle = NULL;
static ohmd_context* hmd_ctx = NULL;
static ohmd_device* hmd_device = NULL;

// Display buffer
static unsigned char display_buffer[TOTAL_WIDTH * DISPLAY_HEIGHT * BYTES_PER_PIXEL];

libusb_device_handle* find_lg360vr() {
    libusb_device **devices;
    libusb_device_handle *handle = NULL;
    ssize_t count;
    
    count = libusb_get_device_list(NULL, &devices);
    if (count < 0) {
        fprintf(stderr, "Failed to get device list\n");
        return NULL;
    }
    
    for (ssize_t i = 0; i < count; i++) {
        struct libusb_device_descriptor desc;
        int ret = libusb_get_device_descriptor(devices[i], &desc);
        if (ret < 0) continue;
        
        if (desc.idVendor == LG_VENDOR_ID && desc.idProduct == LG_PRODUCT_ID) {
            ret = libusb_open(devices[i], &handle);
            if (ret == 0) {
                printf("Found LG 360 VR device\n");
                break;
            }
        }
    }
    
    libusb_free_device_list(devices, 1);
    return handle;
}

int send_usb_command(const unsigned char* cmd, int len) {
    int ret;
    int transferred;
    
    ret = libusb_interrupt_transfer(usb_handle, EP_OUT, (unsigned char*)cmd, len, &transferred, 1000);
    if (ret == 0) {
        printf("Sent %d bytes via interrupt transfer\n", transferred);
        return 0;
    }
    
    // Try control transfer
    ret = libusb_control_transfer(usb_handle,
                                 LIBUSB_REQUEST_TYPE_CLASS | LIBUSB_RECIPIENT_INTERFACE,
                                 0x09, // SET_REPORT
                                 0x0300, // Report Type: Feature
                                 0, // Interface
                                 (unsigned char*)cmd, len,
                                 1000);
    
    if (ret >= 0) {
        printf("Sent %d bytes via control transfer\n", ret);
        return 0;
    }
    
    printf("Failed to send command: %s\n", libusb_strerror(ret));
    return -1;
}

void generate_test_pattern(float time, float head_rotation[3]) {
    for (int y = 0; y < DISPLAY_HEIGHT; y++) {
        for (int x = 0; x < TOTAL_WIDTH; x++) {
            int pixel_index = (y * TOTAL_WIDTH + x) * BYTES_PER_PIXEL;
            
            // Determine which eye (left or right)
            int eye = (x < DISPLAY_WIDTH) ? 0 : 1;
            int local_x = x % DISPLAY_WIDTH;
            
            // Base colors
            unsigned char r, g, b;
            
            if (eye == 0) {
                // Left eye - red/green with head tracking
                r = (unsigned char)(128 + 127 * sin(time + head_rotation[0]));
                g = (unsigned char)(128 + 127 * sin(time * 0.7 + head_rotation[1]));
                b = 50;
            } else {
                // Right eye - blue/green with head tracking
                r = 50;
                g = (unsigned char)(128 + 127 * sin(time * 0.7 + head_rotation[1]));
                b = (unsigned char)(128 + 127 * sin(time + head_rotation[2]));
            }
            
            // Add geometric patterns
            float fx = (float)local_x / DISPLAY_WIDTH;
            float fy = (float)y / DISPLAY_HEIGHT;
            
            // Circular patterns
            float center_x = 0.5f + 0.2f * sin(head_rotation[2]);
            float center_y = 0.5f + 0.2f * cos(head_rotation[0]);
            float dist = sqrt((fx - center_x) * (fx - center_x) + (fy - center_y) * (fy - center_y));
            
            if (dist < 0.1f) {
                r = 255; g = 255; b = 255; // White center
            } else if (dist < 0.2f) {
                // Pulsing ring
                float pulse = sin(time * 5.0f + dist * 20.0f);
                r = (unsigned char)(r * (0.5f + 0.5f * pulse));
                g = (unsigned char)(g * (0.5f + 0.5f * pulse));
                b = (unsigned char)(b * (0.5f + 0.5f * pulse));
            }
            
            // Grid pattern
            if (((local_x / 50) % 2) == ((y / 50) % 2)) {
                r = (unsigned char)(r * 0.8f);
                g = (unsigned char)(g * 0.8f);
                b = (unsigned char)(b * 0.8f);
            }
            
            display_buffer[pixel_index + 0] = r;
            display_buffer[pixel_index + 1] = g;
            display_buffer[pixel_index + 2] = b;
        }
    }
}

int send_display_data() {
    // Try different approaches to send display data
    
    // Approach 1: Send as large chunks
    printf("Attempting to send display data...\n");
    
    int chunk_size = 32; // USB interrupt endpoint max packet size
    int total_bytes = TOTAL_WIDTH * DISPLAY_HEIGHT * BYTES_PER_PIXEL;
    int chunks = (total_bytes + chunk_size - 1) / chunk_size;
    
    printf("Sending %d bytes in %d chunks of %d bytes each\n", total_bytes, chunks, chunk_size);
    
    // Send display start command
    unsigned char start_cmd[] = {0x03, 0x0D, 'D', 'i', 's', 'p', 'l', 'a', 'y', ' ', 'S', 't', 'a', 'r', 't'};
    send_usb_command(start_cmd, sizeof(start_cmd));
    usleep(10000);
    
    // Send frame header
    unsigned char frame_header[] = {0x04, 0x08, 'F', 'r', 'a', 'm', 'e', ' ', 'D', 'a', 't', 'a'};
    send_usb_command(frame_header, sizeof(frame_header));
    usleep(10000);
    
    // Send display data in chunks
    int sent_chunks = 0;
    for (int i = 0; i < chunks && sent_chunks < 100; i++) { // Limit to first 100 chunks for testing
        int offset = i * chunk_size;
        int remaining = total_bytes - offset;
        int current_chunk_size = (remaining < chunk_size) ? remaining : chunk_size;
        
        int transferred;
        int ret = libusb_interrupt_transfer(usb_handle, EP_OUT, 
                                          &display_buffer[offset], 
                                          current_chunk_size, 
                                          &transferred, 100);
        
        if (ret == 0) {
            sent_chunks++;
            if (sent_chunks % 10 == 0) {
                printf("Sent chunk %d/%d\n", sent_chunks, chunks);
            }
        } else {
            printf("Failed to send chunk %d: %s\n", i, libusb_strerror(ret));
            break;
        }
        
        usleep(1000); // Small delay between chunks
    }
    
    // Send frame end command
    unsigned char frame_end[] = {0x04, 0x07, 'F', 'r', 'a', 'm', 'e', ' ', 'E', 'n', 'd'};
    send_usb_command(frame_end, sizeof(frame_end));
    
    printf("Sent %d chunks of display data\n", sent_chunks);
    return sent_chunks;
}

int init_hmd() {
    hmd_ctx = ohmd_ctx_create();
    if (!hmd_ctx) return 0;
    
    int device_count = ohmd_ctx_probe(hmd_ctx);
    if (device_count == 0) return 0;
    
    hmd_device = ohmd_list_open_device(hmd_ctx, 0);
    return (hmd_device != NULL);
}

void get_head_rotation(float rotation[3]) {
    if (!hmd_device) {
        rotation[0] = rotation[1] = rotation[2] = 0.0f;
        return;
    }
    
    ohmd_ctx_update(hmd_ctx);
    
    float quat[4];
    if (ohmd_device_getf(hmd_device, OHMD_ROTATION_QUAT, quat) == OHMD_S_OK) {
        // Convert quaternion to Euler angles
        float w = quat[3], x = quat[0], y = quat[1], z = quat[2];
        
        rotation[0] = atan2(2 * (w * x + y * z), 1 - 2 * (x * x + y * y));
        
        float sinp = 2 * (w * y - z * x);
        rotation[1] = (fabs(sinp) >= 1) ? copysign(M_PI / 2, sinp) : asin(sinp);
        
        rotation[2] = atan2(2 * (w * z + x * y), 1 - 2 * (y * y + z * z));
    } else {
        rotation[0] = rotation[1] = rotation[2] = 0.0f;
    }
}

int main() {
    printf("LG 360 VR Direct Display Test\n");
    printf("==============================\n");
    
    // Initialize libusb
    int ret = libusb_init(NULL);
    if (ret < 0) {
        fprintf(stderr, "Failed to initialize libusb: %s\n", libusb_strerror(ret));
        return 1;
    }
    
    // Find and open LG 360 VR
    usb_handle = find_lg360vr();
    if (!usb_handle) {
        fprintf(stderr, "LG 360 VR not found\n");
        libusb_exit(NULL);
        return 1;
    }
    
    // Claim interface
    ret = libusb_claim_interface(usb_handle, 0);
    if (ret < 0) {
        fprintf(stderr, "Failed to claim interface: %s\n", libusb_strerror(ret));
        libusb_close(usb_handle);
        libusb_exit(NULL);
        return 1;
    }
    
    // Initialize HMD for head tracking
    if (init_hmd()) {
        printf("Head tracking initialized\n");
    } else {
        printf("Head tracking not available\n");
    }
    
    printf("\nThis test will attempt to send display data directly to the LG 360 VR.\n");
    printf("Put on the headset and look for:\n");
    printf("- Colorful patterns\n");
    printf("- Different colors in each eye\n");
    printf("- Moving/pulsing effects\n");
    printf("- Patterns that respond to head movement\n\n");
    
    printf("Starting display test...\n");
    
    // Send activation commands
    unsigned char start_device[] = {0x03, 0x0C,'V','R',' ','A','p','p',' ','S','t','a','r','t'};
    unsigned char keep_alive[] = {0x03, 0x0D,'S','l','e','e','p',' ','D','i','s','a','b','l','e'};
    
    send_usb_command(start_device, sizeof(start_device));
    usleep(100000);
    send_usb_command(keep_alive, sizeof(keep_alive));
    usleep(100000);
    
    // Main display loop
    for (int frame = 0; frame < 30; frame++) { // 30 frames test
        float time = frame * 0.1f;
        float head_rotation[3];
        
        get_head_rotation(head_rotation);
        
        printf("\nFrame %d: Head rotation: %.1f° %.1f° %.1f°\n", 
               frame, 
               head_rotation[0] * 180.0f / M_PI,
               head_rotation[1] * 180.0f / M_PI,
               head_rotation[2] * 180.0f / M_PI);
        
        // Generate test pattern
        generate_test_pattern(time, head_rotation);
        
        // Send to display
        int sent = send_display_data();
        if (sent == 0) {
            printf("Failed to send display data\n");
            break;
        }
        
        printf("Do you see anything in the headset? (y/n/q to quit): ");
        fflush(stdout);
        
        // Non-blocking input check
        usleep(500000); // Wait 0.5 seconds
        
        // Send keep-alive
        send_usb_command(keep_alive, sizeof(keep_alive));
    }
    
    printf("\nDisplay test completed.\n");
    printf("If you saw patterns in the headset, the direct display method works!\n");
    printf("If not, the LG 360 VR may require a different display protocol.\n");
    
    // Cleanup
    if (hmd_device) ohmd_close_device(hmd_device);
    if (hmd_ctx) ohmd_ctx_destroy(hmd_ctx);
    
    libusb_release_interface(usb_handle, 0);
    libusb_close(usb_handle);
    libusb_exit(NULL);
    
    return 0;
}
