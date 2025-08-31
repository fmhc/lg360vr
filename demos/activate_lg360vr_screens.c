/*
 * LG 360 VR Screen Activator
 * Sends specific commands to activate the internal LCD screens
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <libusb-1.0/libusb.h>

#define LG_VENDOR_ID  0x1004
#define LG_PRODUCT_ID 0x6374

// Commands from OpenHMD lgr100.h
static const unsigned char start_device[14] = {0x03, 0x0C,'V','R',' ','A','p','p',' ','S','t','a','r','t'};
static const unsigned char keep_alive[15] = {0x03, 0x0D,'S','l','e','e','p',' ','D','i','s','a','b','l','e'};
static const unsigned char start_accel[10] = {0x03, 0x08,'A','c','c','e','l',' ','O','n'};
static const unsigned char start_gyro[9] = {0x03, 0x07,'G','y','r','o',' ','O','n'};

// Display-related commands (reconstructed from comments)
static const unsigned char is_display_ready[16] = {0x03, 0x0E,'i','s','D','i','s','p','l','a','y','R','e','a','d','y'};
static const unsigned char set_brightness[16] = {0x03, 0x0E,'S','e','t',' ','B','r','i','g','h','t','n','e','s','s'};
static const unsigned char set_mode[10] = {0x03, 0x08,'S','e','t',' ','M','o','d','e'};
static const unsigned char set_backlight[23] = {0x03, 0x15,'S','e','t',' ','B','a','c','k','l','i','g','h','t',' ','C','o','n','t','r','o','l'};
static const unsigned char lcd_pattern_test[22] = {0x03, 0x14,'S','e','t',' ','L','C','D',' ','P','a','t','t','e','r','n',' ','T','e','s','t'};

int send_command(libusb_device_handle *handle, const unsigned char *cmd, int size, const char *description) {
    int result = libusb_control_transfer(handle, 
                                       LIBUSB_REQUEST_TYPE_CLASS | LIBUSB_RECIPIENT_INTERFACE,
                                       0x09, // HID Set_Report
                                       0x0300, // Report Type: Feature (0x03), Report ID: 0
                                       0, // Interface
                                       (unsigned char*)cmd, size, 1000);
    
    if (result >= 0) {
        printf("✓ %s: Sent %d bytes\n", description, result);
        return 1;
    } else {
        printf("✗ %s: Failed (%s)\n", description, libusb_error_name(result));
        return 0;
    }
}

int main() {
    libusb_context *ctx = NULL;
    libusb_device_handle *handle = NULL;
    
    printf("LG 360 VR Screen Activator\n");
    printf("==========================\n");
    
    // Initialize libusb
    int result = libusb_init(&ctx);
    if (result < 0) {
        fprintf(stderr, "Failed to initialize libusb: %s\n", libusb_error_name(result));
        return 1;
    }
    
    // Find and open the LG 360 VR device
    handle = libusb_open_device_with_vid_pid(ctx, LG_VENDOR_ID, LG_PRODUCT_ID);
    if (!handle) {
        fprintf(stderr, "LG 360 VR device not found\n");
        libusb_exit(ctx);
        return 1;
    }
    
    printf("Found LG 360 VR device\n");
    
    // Detach kernel driver if active
    if (libusb_kernel_driver_active(handle, 0) == 1) {
        if (libusb_detach_kernel_driver(handle, 0) == 0) {
            printf("Detached kernel driver\n");
        }
    }
    
    // Claim interface
    result = libusb_claim_interface(handle, 0);
    if (result < 0) {
        fprintf(stderr, "Failed to claim interface: %s\n", libusb_error_name(result));
        libusb_close(handle);
        libusb_exit(ctx);
        return 1;
    }
    
    printf("\nActivating LG 360 VR screens...\n");
    
    // Step 1: Basic device activation
    send_command(handle, start_device, sizeof(start_device), "1. VR App Start");
    usleep(100000); // 100ms delay
    
    send_command(handle, keep_alive, sizeof(keep_alive), "2. Sleep Disable");
    usleep(100000);
    
    send_command(handle, start_accel, sizeof(start_accel), "3. Accelerometer On");
    usleep(100000);
    
    send_command(handle, start_gyro, sizeof(start_gyro), "4. Gyroscope On");
    usleep(100000);
    
    // Step 2: Display-specific activation
    printf("\nActivating display subsystem...\n");
    
    send_command(handle, is_display_ready, sizeof(is_display_ready), "5. Check Display Ready");
    usleep(200000); // 200ms delay
    
    send_command(handle, set_mode, sizeof(set_mode), "6. Set Display Mode");
    usleep(200000);
    
    send_command(handle, set_backlight, sizeof(set_backlight), "7. Set Backlight Control");
    usleep(200000);
    
    send_command(handle, set_brightness, sizeof(set_brightness), "8. Set Brightness");
    usleep(200000);
    
    // Step 3: Test pattern (this should make screens visible)
    printf("\nTesting LCD screens...\n");
    send_command(handle, lcd_pattern_test, sizeof(lcd_pattern_test), "9. LCD Pattern Test");
    
    printf("\nScreen activation completed!\n");
    printf("The LG 360 VR screens should now be active.\n");
    printf("If you see test patterns on the screens, the activation worked.\n");
    
    // Keep device active for 30 seconds
    printf("\nKeeping device active for 30 seconds...\n");
    for (int i = 0; i < 30; i++) {
        send_command(handle, keep_alive, sizeof(keep_alive), "Keep Alive");
        printf(".");
        fflush(stdout);
        sleep(1);
    }
    printf("\n");
    
    // Cleanup
    libusb_release_interface(handle, 0);
    libusb_close(handle);
    libusb_exit(ctx);
    
    printf("Screen activator finished.\n");
    return 0;
}
