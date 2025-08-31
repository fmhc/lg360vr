/*
 * OpenHMD Test for LG 360 VR
 * 
 * Tests if OpenHMD can detect and work with the LG 360 VR
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include <openhmd.h>

void print_device_info(ohmd_context* ctx, int device_index) {
    printf("\n=== Device %d Information ===\n", device_index);
    
    const char* vendor = ohmd_list_gets(ctx, device_index, OHMD_VENDOR);
    const char* product = ohmd_list_gets(ctx, device_index, OHMD_PRODUCT);
    const char* path = ohmd_list_gets(ctx, device_index, OHMD_PATH);
    
    printf("Vendor:  %s\n", vendor ? vendor : "Unknown");
    printf("Product: %s\n", product ? product : "Unknown");
    printf("Path:    %s\n", path ? path : "Unknown");
    
    // Try to get device class
    int device_class;
    const char* class_name = "Unknown";
    
    if (ohmd_list_geti(ctx, device_index, OHMD_DEVICE_CLASS, &device_class) == OHMD_S_OK) {
        switch(device_class) {
            case OHMD_DEVICE_CLASS_HMD:
                class_name = "Head Mounted Display";
                break;
            case OHMD_DEVICE_CLASS_CONTROLLER:
                class_name = "Controller";
                break;
            case OHMD_DEVICE_CLASS_GENERIC_TRACKER:
                class_name = "Generic Tracker";
                break;
            default:
                class_name = "Unknown Device Class";
                break;
        }
        printf("Class:   %s (%d)\n", class_name, device_class);
    } else {
        printf("Class:   Unable to determine\n");
    }
    
    // Try to get device flags
    int device_flags;
    if (ohmd_list_geti(ctx, device_index, OHMD_DEVICE_FLAGS, &device_flags) == OHMD_S_OK) {
        printf("Flags:   0x%08x\n", device_flags);
    
        if (device_flags & OHMD_DEVICE_FLAGS_ROTATIONAL_TRACKING) {
            printf("  - Rotational tracking supported\n");
        }
        if (device_flags & OHMD_DEVICE_FLAGS_POSITIONAL_TRACKING) {
            printf("  - Positional tracking supported\n");
        }
        if (device_flags & OHMD_DEVICE_FLAGS_LEFT_CONTROLLER) {
            printf("  - Left controller\n");
        }
        if (device_flags & OHMD_DEVICE_FLAGS_RIGHT_CONTROLLER) {
            printf("  - Right controller\n");
        }
    } else {
        printf("Flags:   Unable to determine\n");
    }
}

void test_device_functionality(ohmd_context* ctx, int device_index) {
    printf("\n=== Testing Device Functionality ===\n");
    
    // Try to open the device
    ohmd_device* device = ohmd_list_open_device(ctx, device_index);
    if (!device) {
        printf("Failed to open device: %s\n", ohmd_ctx_get_error(ctx));
        return;
    }
    
    printf("Device opened successfully!\n");
    
    // Get device properties
    float ipd;
    if (ohmd_device_getf(device, OHMD_EYE_IPD, &ipd) == OHMD_S_OK) {
        printf("IPD (Inter-Pupillary Distance): %.2f mm\n", ipd * 1000);
    }
    
    float screen_horizontal_size, screen_vertical_size;
    if (ohmd_device_getf(device, OHMD_SCREEN_HORIZONTAL_SIZE, &screen_horizontal_size) == OHMD_S_OK &&
        ohmd_device_getf(device, OHMD_SCREEN_VERTICAL_SIZE, &screen_vertical_size) == OHMD_S_OK) {
        printf("Screen size: %.2f x %.2f mm\n", 
               screen_horizontal_size * 1000, screen_vertical_size * 1000);
    }
    
    int screen_horizontal_resolution, screen_vertical_resolution;
    if (ohmd_device_geti(device, OHMD_SCREEN_HORIZONTAL_RESOLUTION, &screen_horizontal_resolution) == OHMD_S_OK &&
        ohmd_device_geti(device, OHMD_SCREEN_VERTICAL_RESOLUTION, &screen_vertical_resolution) == OHMD_S_OK) {
        printf("Screen resolution: %d x %d pixels\n", 
               screen_horizontal_resolution, screen_vertical_resolution);
    }
    
    float lens_horizontal_separation, lens_vertical_position;
    if (ohmd_device_getf(device, OHMD_LENS_HORIZONTAL_SEPARATION, &lens_horizontal_separation) == OHMD_S_OK &&
        ohmd_device_getf(device, OHMD_LENS_VERTICAL_POSITION, &lens_vertical_position) == OHMD_S_OK) {
        printf("Lens separation: %.2f mm, vertical position: %.2f mm\n",
               lens_horizontal_separation * 1000, lens_vertical_position * 1000);
    }
    
    // Test tracking
    printf("\nTesting tracking (move the headset)...\n");
    for (int i = 0; i < 10; i++) {
        ohmd_ctx_update(ctx);
        
        float rotation[4]; // quaternion
        if (ohmd_device_getf(device, OHMD_ROTATION_QUAT, rotation) == OHMD_S_OK) {
            printf("Rotation quaternion: [%.3f, %.3f, %.3f, %.3f]\n",
                   rotation[0], rotation[1], rotation[2], rotation[3]);
        }
        
        float position[3];
        if (ohmd_device_getf(device, OHMD_POSITION_VECTOR, position) == OHMD_S_OK) {
            printf("Position: [%.3f, %.3f, %.3f]\n",
                   position[0], position[1], position[2]);
        }
        
        usleep(500000); // 500ms
    }
    
    // Get projection matrices
    printf("\nGetting projection matrices...\n");
    float left_proj[16], right_proj[16];
    if (ohmd_device_getf(device, OHMD_LEFT_EYE_GL_PROJECTION_MATRIX, left_proj) == OHMD_S_OK) {
        printf("Left eye projection matrix available\n");
    }
    if (ohmd_device_getf(device, OHMD_RIGHT_EYE_GL_PROJECTION_MATRIX, right_proj) == OHMD_S_OK) {
        printf("Right eye projection matrix available\n");
    }
    
    // Get view matrices
    float left_view[16], right_view[16];
    if (ohmd_device_getf(device, OHMD_LEFT_EYE_GL_MODELVIEW_MATRIX, left_view) == OHMD_S_OK) {
        printf("Left eye view matrix available\n");
    }
    if (ohmd_device_getf(device, OHMD_RIGHT_EYE_GL_MODELVIEW_MATRIX, right_view) == OHMD_S_OK) {
        printf("Right eye view matrix available\n");
    }
    
    ohmd_close_device(device);
    printf("Device closed.\n");
}

int main() {
    printf("OpenHMD Test for LG 360 VR\n");
    printf("===========================\n");
    
    // Initialize OpenHMD
    ohmd_context* ctx = ohmd_ctx_create();
    if (!ctx) {
        printf("Failed to create OpenHMD context\n");
        return 1;
    }
    
    printf("OpenHMD context created successfully\n");
    
    // Probe for devices
    printf("Probing for VR devices...\n");
    int device_count = ohmd_ctx_probe(ctx);
    
    printf("Found %d VR device(s)\n", device_count);
    
    if (device_count == 0) {
        printf("\nNo VR devices detected by OpenHMD\n");
        printf("This could mean:\n");
        printf("1. The LG 360 VR is not supported by this OpenHMD version\n");
        printf("2. The device is not properly connected\n");
        printf("3. Additional drivers or permissions are needed\n");
        printf("4. The device needs to be in a specific mode\n");
        
        ohmd_ctx_destroy(ctx);
        return 1;
    }
    
    // List all detected devices
    for (int i = 0; i < device_count; i++) {
        print_device_info(ctx, i);
        
        // Check if this might be our LG 360 VR
        const char* vendor = ohmd_list_gets(ctx, i, OHMD_VENDOR);
        const char* product = ohmd_list_gets(ctx, i, OHMD_PRODUCT);
        
        if ((vendor && (strstr(vendor, "LG") || strstr(vendor, "lg"))) ||
            (product && (strstr(product, "360") || strstr(product, "VR")))) {
            printf("*** This might be the LG 360 VR! ***\n");
            
            // Test this device
            test_device_functionality(ctx, i);
        }
    }
    
    // If no LG device found, test the first device anyway
    if (device_count > 0) {
        printf("\nTesting first available device...\n");
        test_device_functionality(ctx, 0);
    }
    
    printf("\n=== OpenHMD Test Complete ===\n");
    
    const char* error = ohmd_ctx_get_error(ctx);
    if (error) {
        printf("OpenHMD error: %s\n", error);
    }
    
    ohmd_ctx_destroy(ctx);
    
    printf("\nNext steps:\n");
    printf("1. If the LG 360 VR was detected, great! OpenHMD has some support.\n");
    printf("2. If not detected, we may need to add support to OpenHMD.\n");
    printf("3. Check OpenHMD source code for LG 360 VR driver implementation.\n");
    printf("4. Consider contributing our findings to the OpenHMD project.\n");
    
    return 0;
}
