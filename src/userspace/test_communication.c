/*
 * LG 360 VR Communication Test Program
 * 
 * Tests various communication patterns and protocols
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>

#include "lg360vr_usb.h"

static volatile int running = 1;

void signal_handler(int sig) {
    (void)sig;
    running = 0;
    printf("\nStopping...\n");
}

void test_continuous_reading(lg360vr_device_t *dev) {
    printf("\n=== Continuous Reading Test ===\n");
    printf("Reading data for 10 seconds... Press Ctrl+C to stop early\n");
    
    // Finde Interrupt-IN-Endpoints
    lg360vr_endpoint_info_t endpoints[16];
    int endpoint_count = lg360vr_analyze_endpoints(dev, endpoints, 16);
    
    uint8_t interrupt_endpoints[8];
    int interrupt_count = 0;
    
    for (int i = 0; i < endpoint_count && interrupt_count < 8; i++) {
        if ((endpoints[i].attributes & 0x03) == 0x03 && // Interrupt
            (endpoints[i].address & 0x80)) {             // IN
            interrupt_endpoints[interrupt_count++] = endpoints[i].address;
        }
    }
    
    if (interrupt_count == 0) {
        printf("No interrupt IN endpoints found\n");
        return;
    }
    
    printf("Found %d interrupt IN endpoints\n", interrupt_count);
    
    signal(SIGINT, signal_handler);
    
    time_t start_time = time(NULL);
    int total_packets = 0;
    int packets_per_endpoint[8] = {0};
    
    while (running && (time(NULL) - start_time) < 10) {
        for (int i = 0; i < interrupt_count && running; i++) {
            unsigned char buffer[64];
            int ret = lg360vr_interrupt_read(dev, interrupt_endpoints[i], buffer, sizeof(buffer), 100);
            
            if (ret > 0) {
                total_packets++;
                packets_per_endpoint[i]++;
                
                printf("EP 0x%02x [%3d]: ", interrupt_endpoints[i], ret);
                for (int j = 0; j < ret && j < 8; j++) {
                    printf("%02x ", buffer[j]);
                }
                if (ret > 8) printf("...");
                printf("\n");
                
                // Analysiere Daten-Muster
                if (ret >= 6) {
                    // Mögliche IMU-Daten?
                    int16_t *data16 = (int16_t*)buffer;
                    printf("    As int16: ");
                    for (int j = 0; j < ret/2 && j < 4; j++) {
                        printf("%6d ", data16[j]);
                    }
                    printf("\n");
                }
            }
        }
        
        usleep(10000); // 10ms pause
    }
    
    signal(SIGINT, SIG_DFL);
    
    printf("\n--- Reading Statistics ---\n");
    printf("Total packets: %d\n", total_packets);
    printf("Duration: %ld seconds\n", time(NULL) - start_time);
    for (int i = 0; i < interrupt_count; i++) {
        printf("Endpoint 0x%02x: %d packets\n", interrupt_endpoints[i], packets_per_endpoint[i]);
    }
}

void test_control_commands(lg360vr_device_t *dev) {
    printf("\n=== Control Command Test ===\n");
    
    // Standard HID-Requests testen
    struct {
        const char *name;
        uint8_t request_type;
        uint8_t request;
        uint16_t value;
        uint16_t index;
    } test_commands[] = {
        {"GET_STATUS", 0x80, 0x00, 0x0000, 0x0000},
        {"GET_DESCRIPTOR (Device)", 0x80, 0x06, 0x0100, 0x0000},
        {"GET_DESCRIPTOR (Config)", 0x80, 0x06, 0x0200, 0x0000},
        {"GET_INTERFACE", 0x81, 0x0A, 0x0000, 0x0000},
        {"HID GET_REPORT", 0xA1, 0x01, 0x0100, 0x0000},
        {"HID GET_IDLE", 0xA1, 0x02, 0x0000, 0x0000},
        {"HID GET_PROTOCOL", 0xA1, 0x03, 0x0000, 0x0000},
    };
    
    int num_commands = sizeof(test_commands) / sizeof(test_commands[0]);
    
    for (int i = 0; i < num_commands; i++) {
        printf("Testing %s...\n", test_commands[i].name);
        
        unsigned char buffer[256];
        int ret = lg360vr_control_transfer(dev,
                                         test_commands[i].request_type,
                                         test_commands[i].request,
                                         test_commands[i].value,
                                         test_commands[i].index,
                                         buffer,
                                         sizeof(buffer),
                                         1000);
        
        if (ret > 0) {
            printf("  Success: %d bytes received\n", ret);
            printf("  Data: ");
            for (int j = 0; j < ret && j < 16; j++) {
                printf("%02x ", buffer[j]);
            }
            if (ret > 16) printf("...");
            printf("\n");
        } else if (ret == 0) {
            printf("  Success: No data\n");
        } else {
            printf("  Failed: %d\n", ret);
        }
    }
}

void test_feature_reports(lg360vr_device_t *dev) {
    printf("\n=== Feature Report Test ===\n");
    
    // Verschiedene Feature-Report-IDs testen
    uint8_t report_ids[] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x10, 0x20, 0x30, 0x40, 0x50};
    int num_reports = sizeof(report_ids) / sizeof(report_ids[0]);
    
    for (int i = 0; i < num_reports; i++) {
        printf("Testing Feature Report ID 0x%02x...\n", report_ids[i]);
        
        unsigned char buffer[64];
        buffer[0] = report_ids[i]; // Report ID
        
        int ret = lg360vr_control_transfer(dev,
                                         0xA1, // HID GET_REPORT
                                         0x01, // GET_REPORT
                                         0x0300 | report_ids[i], // Feature Report
                                         0x0000,
                                         buffer,
                                         sizeof(buffer),
                                         1000);
        
        if (ret > 0) {
            printf("  Success: %d bytes\n", ret);
            printf("  Data: ");
            for (int j = 0; j < ret && j < 16; j++) {
                printf("%02x ", buffer[j]);
            }
            if (ret > 16) printf("...");
            printf("\n");
        } else {
            printf("  No data or failed: %d\n", ret);
        }
    }
}

void test_output_reports(lg360vr_device_t *dev) {
    printf("\n=== Output Report Test ===\n");
    printf("WARNING: This test sends data to the device!\n");
    printf("Press Enter to continue or Ctrl+C to skip...\n");
    getchar();
    
    // Finde Interrupt-OUT-Endpoints
    lg360vr_endpoint_info_t endpoints[16];
    int endpoint_count = lg360vr_analyze_endpoints(dev, endpoints, 16);
    
    for (int i = 0; i < endpoint_count; i++) {
        if ((endpoints[i].attributes & 0x03) == 0x03 && // Interrupt
            !(endpoints[i].address & 0x80)) {            // OUT
            
            printf("Testing Interrupt OUT endpoint 0x%02x...\n", endpoints[i].address);
            
            // Verschiedene Test-Patterns senden
            unsigned char test_patterns[][8] = {
                {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // All zeros
                {0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // Simple command
                {0x02, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // Another command
                {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}, // All ones
            };
            
            int num_patterns = sizeof(test_patterns) / sizeof(test_patterns[0]);
            
            for (int j = 0; j < num_patterns; j++) {
                printf("  Sending pattern %d: ", j);
                for (int k = 0; k < 8; k++) {
                    printf("%02x ", test_patterns[j][k]);
                }
                printf("\n");
                
                int ret = lg360vr_interrupt_write(dev, endpoints[i].address,
                                                test_patterns[j], 8, 1000);
                
                if (ret > 0) {
                    printf("    Success: %d bytes sent\n", ret);
                } else {
                    printf("    Failed: %d\n", ret);
                }
                
                usleep(100000); // 100ms pause
            }
        }
    }
}

int main() {
    printf("LG 360 VR Communication Test\n");
    printf("============================\n");
    
    lg360vr_device_t device;
    int ret;
    
    // Gerät initialisieren
    printf("Initializing device...\n");
    ret = lg360vr_init(&device);
    if (ret != 0) {
        printf("Failed to initialize device: %d\n", ret);
        return 1;
    }
    
    printf("Device initialized successfully!\n");
    
    // Tests durchführen
    test_control_commands(&device);
    test_feature_reports(&device);
    test_continuous_reading(&device);
    test_output_reports(&device);
    
    printf("\n=== Test Complete ===\n");
    printf("Check the output above for communication patterns.\n");
    printf("Use this information to reverse-engineer the protocol.\n");
    
    // Gerät schließen
    lg360vr_close(&device);
    printf("Device closed.\n");
    
    return 0;
}
