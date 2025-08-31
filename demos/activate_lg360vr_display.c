/*
 * LG 360 VR Display Activator
 * Sends the proper USB commands to activate the display on the LG 360 VR
 * Based on the OpenHMD LG R100 driver commands
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <libusb-1.0/libusb.h>

#define LG_VENDOR_ID  0x1004
#define LG_PRODUCT_ID 0x6374

// Commands from OpenHMD LG R100 driver
static const unsigned char start_device[14] = {0x03, 0x0C,'V','R',' ','A','p','p',' ','S','t','a','r','t'};
static const unsigned char start_accel[10] = {0x03, 0x08,'A','c','c','e','l',' ','O','n'};
static const unsigned char start_gyro[9] = {0x03, 0x07,'G','y','r','o',' ','O','n'};
static const unsigned char keep_alive[15] = {0x03, 0x0D,'S','l','e','e','p',' ','D','i','s','a','b','l','e'};

// Display activation commands (experimental)
static const unsigned char display_on[12] = {0x03, 0x0A,'D','i','s','p','l','a','y',' ','O','n'};
static const unsigned char hdmi_enable[16] = {0x03, 0x0E,'H','D','M','I',' ','E','n','a','b','l','e'};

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

int send_command(libusb_device_handle* handle, const unsigned char* cmd, int len) {
    int ret;
    
    // Try control transfer first
    ret = libusb_control_transfer(handle,
                                 LIBUSB_REQUEST_TYPE_CLASS | LIBUSB_RECIPIENT_INTERFACE,
                                 0x09, // SET_REPORT
                                 0x0300, // Report Type: Feature, Report ID: 0
                                 0, // Interface
                                 (unsigned char*)cmd, len,
                                 1000); // timeout
    
    if (ret >= 0) {
        printf("Control transfer sent %d bytes\n", ret);
        return 0;
    }
    
    // Try interrupt transfer
    int transferred;
    ret = libusb_interrupt_transfer(handle, 0x01, (unsigned char*)cmd, len, &transferred, 1000);
    if (ret == 0) {
        printf("Interrupt transfer sent %d bytes\n", transferred);
        return 0;
    }
    
    printf("Failed to send command: %s\n", libusb_strerror(ret));
    return -1;
}

int main() {
    printf("LG 360 VR Display Activator\n");
    printf("===========================\n");
    
    int ret = libusb_init(NULL);
    if (ret < 0) {
        fprintf(stderr, "Failed to initialize libusb: %s\n", libusb_strerror(ret));
        return 1;
    }
    
    libusb_device_handle* handle = find_lg360vr();
    if (!handle) {
        fprintf(stderr, "LG 360 VR not found. Make sure it's connected.\n");
        libusb_exit(NULL);
        return 1;
    }
    
    // Claim interface
    ret = libusb_claim_interface(handle, 0);
    if (ret < 0) {
        fprintf(stderr, "Failed to claim interface: %s\n", libusb_strerror(ret));
        libusb_close(handle);
        libusb_exit(NULL);
        return 1;
    }
    
    printf("Activating LG 360 VR display...\n");
    
    // Send activation sequence
    printf("1. Starting VR App...\n");
    send_command(handle, start_device, sizeof(start_device));
    usleep(100000);
    
    printf("2. Enabling accelerometer...\n");
    send_command(handle, start_accel, sizeof(start_accel));
    usleep(100000);
    
    printf("3. Enabling gyroscope...\n");
    send_command(handle, start_gyro, sizeof(start_gyro));
    usleep(100000);
    
    printf("4. Disabling sleep mode...\n");
    send_command(handle, keep_alive, sizeof(keep_alive));
    usleep(100000);
    
    printf("5. Attempting display activation...\n");
    send_command(handle, display_on, sizeof(display_on));
    usleep(100000);
    
    printf("6. Attempting HDMI enable...\n");
    send_command(handle, hdmi_enable, sizeof(hdmi_enable));
    usleep(100000);
    
    // Try some additional display commands
    printf("7. Sending additional display commands...\n");
    
    // Try various display-related commands
    unsigned char brightness_cmd[] = {0x03, 0x0F,'S','e','t',' ','B','r','i','g','h','t','n','e','s','s'};
    send_command(handle, brightness_cmd, sizeof(brightness_cmd));
    usleep(100000);
    
    unsigned char mode_cmd[] = {0x03, 0x09,'S','e','t',' ','M','o','d','e'};
    send_command(handle, mode_cmd, sizeof(mode_cmd));
    usleep(100000);
    
    unsigned char ready_cmd[] = {0x03, 0x0F,'i','s','D','i','s','p','l','a','y','R','e','a','d','y'};
    send_command(handle, ready_cmd, sizeof(ready_cmd));
    usleep(500000);
    
    printf("\nDisplay activation sequence completed!\n");
    printf("Now check if the LG 360 VR appears as a display:\n");
    printf("  xrandr\n");
    printf("\nIf it appears, you can extend your desktop to it:\n");
    printf("  xrandr --output <LG_DISPLAY> --mode 1440x960 --right-of eDP-1\n");
    
    // Keep device active for a while
    printf("\nKeeping device active for 10 seconds...\n");
    for (int i = 0; i < 10; i++) {
        send_command(handle, keep_alive, sizeof(keep_alive));
        printf(".");
        fflush(stdout);
        sleep(1);
    }
    printf("\n");
    
    libusb_release_interface(handle, 0);
    libusb_close(handle);
    libusb_exit(NULL);
    
    printf("Done! The LG 360 VR should now be active.\n");
    return 0;
}
