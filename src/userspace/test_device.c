/*
 * LG 360 VR Device Test Program
 * 
 * Tests basic device detection and information retrieval
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "lg360vr_usb.h"

void print_device_info(lg360vr_device_info_t *info) {
    printf("\n=== Device Information ===\n");
    printf("Vendor ID:       0x%04x\n", info->vendor_id);
    printf("Product ID:      0x%04x\n", info->product_id);
    printf("Device Version:  0x%04x\n", info->device_version);
    printf("USB Version:     0x%04x\n", info->usb_version);
    printf("Manufacturer:    %s\n", info->manufacturer);
    printf("Product:         %s\n", info->product);
    printf("Serial:          %s\n", info->serial);
}

void print_endpoints(lg360vr_endpoint_info_t *endpoints, int count) {
    printf("\n=== Endpoint Analysis ===\n");
    printf("Found %d endpoints:\n", count);
    
    for (int i = 0; i < count; i++) {
        const char *direction = (endpoints[i].address & 0x80) ? "IN" : "OUT";
        const char *type_names[] = {"Control", "Isochronous", "Bulk", "Interrupt"};
        const char *type = type_names[endpoints[i].attributes & 0x03];
        
        printf("  Endpoint %d:\n", i);
        printf("    Address:     0x%02x (%s)\n", endpoints[i].address, direction);
        printf("    Type:        %s\n", type);
        printf("    Max Packet:  %d bytes\n", endpoints[i].max_packet_size);
        printf("    Interval:    %d\n", endpoints[i].interval);
        printf("    Interface:   %d\n", endpoints[i].interface);
    }
}

void test_hid_descriptor(lg360vr_device_t *dev) {
    printf("\n=== HID Descriptor Test ===\n");
    
    unsigned char buffer[1024];
    int ret = lg360vr_get_hid_descriptor(dev, buffer, sizeof(buffer));
    
    if (ret > 0) {
        printf("HID Descriptor (%d bytes):\n", ret);
        
        // Hex-Dump der ersten 64 Bytes
        int display_bytes = ret > 64 ? 64 : ret;
        for (int i = 0; i < display_bytes; i++) {
            if (i % 16 == 0) printf("  %04x: ", i);
            printf("%02x ", buffer[i]);
            if (i % 16 == 15) printf("\n");
        }
        if (display_bytes % 16 != 0) printf("\n");
        
        if (ret > 64) {
            printf("  ... (%d more bytes)\n", ret - 64);
        }
        
        // Versuche HID-Deskriptor zu parsen
        printf("\nHID Descriptor Analysis:\n");
        if (ret >= 6) {
            printf("  bLength:         %d\n", buffer[0]);
            printf("  bDescriptorType: 0x%02x\n", buffer[1]);
            if (buffer[1] == 0x21) { // HID Descriptor
                printf("  bcdHID:          0x%02x%02x\n", buffer[3], buffer[2]);
                printf("  bCountryCode:    %d\n", buffer[4]);
                printf("  bNumDescriptors: %d\n", buffer[5]);
            }
        }
    } else if (ret == 0) {
        printf("No HID descriptor available\n");
    } else {
        printf("Failed to read HID descriptor: %d\n", ret);
    }
}

void test_basic_communication(lg360vr_device_t *dev, lg360vr_endpoint_info_t *endpoints, int endpoint_count) {
    printf("\n=== Basic Communication Test ===\n");
    
    // Suche nach Interrupt-IN-Endpoints
    for (int i = 0; i < endpoint_count; i++) {
        if ((endpoints[i].attributes & 0x03) == 0x03 && // Interrupt
            (endpoints[i].address & 0x80)) {             // IN
            
            printf("Testing Interrupt IN endpoint 0x%02x...\n", endpoints[i].address);
            
            unsigned char buffer[64];
            int ret = lg360vr_interrupt_read(dev, endpoints[i].address, buffer, sizeof(buffer), 2000);
            
            if (ret > 0) {
                printf("  Received %d bytes: ", ret);
                for (int j = 0; j < ret && j < 16; j++) {
                    printf("%02x ", buffer[j]);
                }
                if (ret > 16) printf("...");
                printf("\n");
                
                // Analysiere Daten-Pattern
                int all_zero = 1, all_ff = 1;
                for (int j = 0; j < ret; j++) {
                    if (buffer[j] != 0x00) all_zero = 0;
                    if (buffer[j] != 0xff) all_ff = 0;
                }
                
                if (all_zero) {
                    printf("  -> All zeros (device may be inactive)\n");
                } else if (all_ff) {
                    printf("  -> All 0xFF (possible error condition)\n");
                } else {
                    printf("  -> Contains data (possible sensor readings)\n");
                }
            } else if (ret == -110) { // ETIMEDOUT
                printf("  Timeout - no data available\n");
            } else {
                printf("  Read failed: %d\n", ret);
            }
        }
    }
}

int main() {
    printf("LG 360 VR Device Test\n");
    printf("====================\n");
    
    lg360vr_device_t device;
    int ret;
    
    // Gerät initialisieren
    printf("Initializing device...\n");
    ret = lg360vr_init(&device);
    if (ret != 0) {
        printf("Failed to initialize device: %d\n", ret);
        printf("\nTroubleshooting:\n");
        printf("1. Make sure the LG 360 VR is connected\n");
        printf("2. Check USB cable and port\n");
        printf("3. Try running with sudo\n");
        printf("4. Check if device is recognized: lsusb | grep 1004:6374\n");
        return 1;
    }
    
    printf("Device initialized successfully!\n");
    
    // Geräteinformationen abrufen
    lg360vr_device_info_t info;
    ret = lg360vr_get_device_info(&device, &info);
    if (ret == 0) {
        print_device_info(&info);
    } else {
        printf("Failed to get device info: %d\n", ret);
    }
    
    // Endpoints analysieren
    lg360vr_endpoint_info_t endpoints[16];
    int endpoint_count = lg360vr_analyze_endpoints(&device, endpoints, 16);
    if (endpoint_count > 0) {
        print_endpoints(endpoints, endpoint_count);
    } else {
        printf("Failed to analyze endpoints: %d\n", endpoint_count);
    }
    
    // HID-Deskriptor testen
    test_hid_descriptor(&device);
    
    // Grundlegende Kommunikation testen
    if (endpoint_count > 0) {
        test_basic_communication(&device, endpoints, endpoint_count);
    }
    
    printf("\n=== Test Summary ===\n");
    printf("Device detection:    %s\n", "SUCCESS");
    printf("Device info:         %s\n", ret == 0 ? "SUCCESS" : "FAILED");
    printf("Endpoint analysis:   %s\n", endpoint_count > 0 ? "SUCCESS" : "FAILED");
    printf("Communication test:  %s\n", "COMPLETED");
    
    printf("\n=== Next Steps ===\n");
    printf("1. Use Wireshark to capture USB traffic while using original software\n");
    printf("2. Analyze communication patterns\n");
    printf("3. Implement protocol-specific functions\n");
    printf("4. Test sensor data reading\n");
    printf("5. Implement display output\n");
    
    // Gerät schließen
    lg360vr_close(&device);
    printf("\nDevice closed.\n");
    
    return 0;
}
