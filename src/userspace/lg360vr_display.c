/*
 * LG 360 VR Display Test
 * 
 * Attempts to send display data to the LG 360 VR
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>

#include "lg360vr_usb.h"

// Display constants based on LG 360 VR specs
#define DISPLAY_WIDTH  920
#define DISPLAY_HEIGHT 720
#define BYTES_PER_PIXEL 3  // RGB

void create_test_pattern(uint8_t *buffer, int width, int height, int pattern_type) {
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int offset = (y * width + x) * BYTES_PER_PIXEL;
            
            switch (pattern_type) {
                case 0: // Red gradient
                    buffer[offset + 0] = (x * 255) / width;  // R
                    buffer[offset + 1] = 0;                   // G
                    buffer[offset + 2] = 0;                   // B
                    break;
                    
                case 1: // Green gradient
                    buffer[offset + 0] = 0;                   // R
                    buffer[offset + 1] = (x * 255) / width;  // G
                    buffer[offset + 2] = 0;                   // B
                    break;
                    
                case 2: // Blue gradient
                    buffer[offset + 0] = 0;                   // R
                    buffer[offset + 1] = 0;                   // G
                    buffer[offset + 2] = (x * 255) / width;  // B
                    break;
                    
                case 3: // Checkerboard
                    if ((x / 32 + y / 32) % 2) {
                        buffer[offset + 0] = 255;  // R
                        buffer[offset + 1] = 255;  // G
                        buffer[offset + 2] = 255;  // B
                    } else {
                        buffer[offset + 0] = 0;    // R
                        buffer[offset + 1] = 0;    // G
                        buffer[offset + 2] = 0;    // B
                    }
                    break;
                    
                case 4: // Color bars
                    int bar_width = width / 8;
                    int bar = x / bar_width;
                    uint8_t colors[8][3] = {
                        {255, 255, 255}, // White
                        {255, 255, 0},   // Yellow
                        {0, 255, 255},   // Cyan
                        {0, 255, 0},     // Green
                        {255, 0, 255},   // Magenta
                        {255, 0, 0},     // Red
                        {0, 0, 255},     // Blue
                        {0, 0, 0}        // Black
                    };
                    if (bar < 8) {
                        buffer[offset + 0] = colors[bar][0];
                        buffer[offset + 1] = colors[bar][1];
                        buffer[offset + 2] = colors[bar][2];
                    }
                    break;
                    
                default: // Solid white
                    buffer[offset + 0] = 255;  // R
                    buffer[offset + 1] = 255;  // G
                    buffer[offset + 2] = 255;  // B
                    break;
            }
        }
    }
}

int try_display_init_sequence(lg360vr_device_t *dev) {
    printf("Trying display initialization sequences...\n");
    
    // Various initialization sequences to try
    unsigned char init_sequences[][32] = {
        // Sequence 1: Simple power on
        {0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
        
        // Sequence 2: Display mode
        {0x02, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
        
        // Sequence 3: Resolution setup
        {0x03, 0x98, 0x03, 0xD0, 0x02, 0x00, 0x00, 0x00}, // 920x720
        
        // Sequence 4: Color format
        {0x04, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // 24-bit RGB
        
        // Sequence 5: Display enable
        {0x05, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
        
        // Sequence 6: Backlight on
        {0x06, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
        
        // Sequence 7: Start display
        {0x10, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
        
        // Sequence 8: Custom command
        {0x20, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06},
    };
    
    int num_sequences = sizeof(init_sequences) / sizeof(init_sequences[0]);
    
    for (int i = 0; i < num_sequences; i++) {
        printf("Sending init sequence %d: ", i + 1);
        for (int j = 0; j < 8; j++) {
            printf("%02x ", init_sequences[i][j]);
        }
        printf("\n");
        
        int ret = lg360vr_interrupt_write(dev, 0x01, init_sequences[i], 8, 1000);
        if (ret > 0) {
            printf("  -> Sent successfully\n");
            
            // Check for response
            unsigned char response[64];
            ret = lg360vr_interrupt_read(dev, 0x81, response, sizeof(response), 500);
            if (ret > 0) {
                printf("  -> Response: ");
                for (int j = 0; j < ret && j < 16; j++) {
                    printf("%02x ", response[j]);
                }
                printf("\n");
            }
        } else {
            printf("  -> Send failed: %d\n", ret);
        }
        
        usleep(200000); // 200ms delay
    }
    
    return 0;
}

int try_send_frame_data(lg360vr_device_t *dev, uint8_t *frame_data, int width, int height) {
    printf("Attempting to send frame data (%dx%d)...\n", width, height);
    
    int total_bytes = width * height * BYTES_PER_PIXEL;
    int chunk_size = 32; // Max packet size for interrupt endpoint
    int chunks = (total_bytes + chunk_size - 1) / chunk_size;
    
    printf("Total bytes: %d, Chunks: %d\n", total_bytes, chunks);
    
    // Try different approaches
    
    // Approach 1: Send frame header first
    unsigned char frame_header[8] = {
        0x30,                    // Frame command
        (width >> 8) & 0xFF,     // Width high byte
        width & 0xFF,            // Width low byte
        (height >> 8) & 0xFF,    // Height high byte
        height & 0xFF,           // Height low byte
        BYTES_PER_PIXEL,         // Bytes per pixel
        0x00,                    // Reserved
        0x01                     // Start frame
    };
    
    printf("Sending frame header...\n");
    int ret = lg360vr_interrupt_write(dev, 0x01, frame_header, 8, 1000);
    if (ret <= 0) {
        printf("Failed to send frame header: %d\n", ret);
        return -1;
    }
    
    // Approach 2: Send data in chunks
    printf("Sending frame data in %d chunks...\n", chunks);
    for (int i = 0; i < chunks && i < 100; i++) { // Limit to first 100 chunks for testing
        int offset = i * chunk_size;
        int remaining = total_bytes - offset;
        int send_size = (remaining < chunk_size) ? remaining : chunk_size;
        
        unsigned char packet[32];
        packet[0] = 0x31; // Data packet command
        packet[1] = i & 0xFF; // Chunk number low
        packet[2] = (i >> 8) & 0xFF; // Chunk number high
        
        // Copy frame data
        memcpy(&packet[3], &frame_data[offset], send_size - 3);
        
        ret = lg360vr_interrupt_write(dev, 0x01, packet, chunk_size, 100);
        if (ret <= 0) {
            printf("Failed to send chunk %d: %d\n", i, ret);
            break;
        }
        
        if (i % 50 == 0) {
            printf("Sent chunk %d/%d\n", i, chunks);
        }
        
        // Small delay to avoid overwhelming the device
        usleep(1000); // 1ms
    }
    
    // Send end frame
    unsigned char frame_end[8] = {0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    printf("Sending frame end...\n");
    ret = lg360vr_interrupt_write(dev, 0x01, frame_end, 8, 1000);
    
    return 0;
}

int try_control_transfers(lg360vr_device_t *dev) {
    printf("Trying control transfers for display setup...\n");
    
    // Try various control transfer approaches
    unsigned char buffer[256];
    
    // Try to set configuration
    int ret = lg360vr_control_transfer(dev,
                                     0x21, // Host to device, Class, Interface
                                     0x09, // SET_CONFIGURATION
                                     0x0001,
                                     0x0000,
                                     NULL, 0, 1000);
    printf("SET_CONFIGURATION: %d\n", ret);
    
    // Try HID SET_REPORT for display control
    buffer[0] = 0x10; // Report ID for display?
    buffer[1] = 0x01; // Enable display
    buffer[2] = 0x00;
    buffer[3] = 0x00;
    
    ret = lg360vr_control_transfer(dev,
                                 0x21, // Host to device, Class, Interface
                                 0x09, // SET_REPORT
                                 0x0210, // Output report, ID 0x10
                                 0x0000,
                                 buffer, 4, 1000);
    printf("SET_REPORT (display enable): %d\n", ret);
    
    // Try different report IDs
    for (int report_id = 0x10; report_id <= 0x20; report_id++) {
        buffer[0] = report_id;
        buffer[1] = 0x01; // Command
        buffer[2] = 0x02; // Parameter
        buffer[3] = 0x03;
        
        ret = lg360vr_control_transfer(dev,
                                     0x21, // Host to device, Class, Interface
                                     0x09, // SET_REPORT
                                     (0x0200 | report_id), // Output report
                                     0x0000,
                                     buffer, 4, 1000);
        if (ret >= 0) {
            printf("SET_REPORT (ID 0x%02x): Success (%d)\n", report_id, ret);
        }
    }
    
    return 0;
}

int main() {
    printf("LG 360 VR Display Test\n");
    printf("======================\n");
    
    lg360vr_device_t device;
    int ret;
    
    // Initialize device
    printf("Initializing device...\n");
    ret = lg360vr_init(&device);
    if (ret != 0) {
        printf("Failed to initialize device: %d\n", ret);
        return 1;
    }
    
    printf("Device initialized successfully!\n\n");
    
    // Try different display approaches
    printf("=== Approach 1: Control Transfers ===\n");
    try_control_transfers(&device);
    
    printf("\n=== Approach 2: Interrupt Transfers ===\n");
    try_display_init_sequence(&device);
    
    printf("\n=== Approach 3: Frame Data Transfer ===\n");
    
    // Create a small test image
    int test_width = 64;
    int test_height = 64;
    uint8_t *test_frame = malloc(test_width * test_height * BYTES_PER_PIXEL);
    
    if (test_frame) {
        // Test different patterns
        for (int pattern = 0; pattern < 5; pattern++) {
            printf("\nTesting pattern %d...\n", pattern);
            create_test_pattern(test_frame, test_width, test_height, pattern);
            try_send_frame_data(&device, test_frame, test_width, test_height);
            
            printf("Pattern sent. Check device for any visual changes.\n");
            printf("Press Enter to continue to next pattern...");
            getchar();
        }
        
        free(test_frame);
    }
    
    printf("\n=== Display Test Complete ===\n");
    printf("Check if any visual changes occurred on the device.\n");
    printf("If not, the display protocol may be different or require\n");
    printf("specific initialization sequences we haven't discovered yet.\n");
    
    lg360vr_close(&device);
    printf("Device closed.\n");
    
    return 0;
}
