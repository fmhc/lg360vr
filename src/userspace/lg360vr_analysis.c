/*
 * LG 360 VR Data Analysis Tool
 * 
 * Analyzes the sensor data patterns from the LG 360 VR
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include <time.h>
#include <signal.h>

#include "lg360vr_usb.h"

static volatile int running = 1;

void signal_handler(int sig) {
    (void)sig;
    running = 0;
    printf("\nStopping analysis...\n");
}

typedef struct {
    uint8_t report_id;      // Byte 0: Report ID (always 0x05)
    int16_t gyro_x;         // Bytes 1-2: Gyroscope X
    int16_t gyro_y;         // Bytes 3-4: Gyroscope Y  
    int16_t gyro_z;         // Bytes 5-6: Gyroscope Z
    int16_t accel_x;        // Bytes 7-8: Accelerometer X
    int16_t accel_y;        // Bytes 9-10: Accelerometer Y
    int16_t accel_z;        // Bytes 11-12: Accelerometer Z
    uint8_t unknown[18];    // Bytes 13-30: Unknown data
} __attribute__((packed)) lg360vr_sensor_packet_t;

void analyze_sensor_data(unsigned char *data, int length) {
    if (length < 31) return;
    
    lg360vr_sensor_packet_t *packet = (lg360vr_sensor_packet_t*)data;
    
    printf("Report ID: 0x%02x\n", packet->report_id);
    printf("Gyro:  X=%6d Y=%6d Z=%6d\n", packet->gyro_x, packet->gyro_y, packet->gyro_z);
    printf("Accel: X=%6d Y=%6d Z=%6d\n", packet->accel_x, packet->accel_y, packet->accel_z);
    
    // Convert to physical units (approximate)
    // These scale factors are estimates and need calibration
    float gyro_scale = 1.0f / 131.0f;  // degrees/sec per LSB (typical for MPU6050)
    float accel_scale = 1.0f / 16384.0f; // g per LSB
    
    float gyro_x_dps = packet->gyro_x * gyro_scale;
    float gyro_y_dps = packet->gyro_y * gyro_scale;
    float gyro_z_dps = packet->gyro_z * gyro_scale;
    
    float accel_x_g = packet->accel_x * accel_scale;
    float accel_y_g = packet->accel_y * accel_scale;
    float accel_z_g = packet->accel_z * accel_scale;
    
    printf("Gyro (°/s):  X=%7.2f Y=%7.2f Z=%7.2f\n", gyro_x_dps, gyro_y_dps, gyro_z_dps);
    printf("Accel (g):   X=%7.3f Y=%7.3f Z=%7.3f\n", accel_x_g, accel_y_g, accel_z_g);
    
    // Calculate magnitude
    float gyro_mag = sqrt(gyro_x_dps*gyro_x_dps + gyro_y_dps*gyro_y_dps + gyro_z_dps*gyro_z_dps);
    float accel_mag = sqrt(accel_x_g*accel_x_g + accel_y_g*accel_y_g + accel_z_g*accel_z_g);
    
    printf("Magnitude:   Gyro=%7.2f°/s Accel=%7.3fg\n", gyro_mag, accel_mag);
    
    // Show unknown data
    printf("Unknown data: ");
    for (int i = 0; i < 18; i++) {
        printf("%02x ", packet->unknown[i]);
        if (i == 8) printf("\n              ");
    }
    printf("\n");
    
    printf("----------------------------------------\n");
}

void continuous_analysis(lg360vr_device_t *dev) {
    printf("Starting continuous sensor analysis...\n");
    printf("Move the headset to see sensor changes\n");
    printf("Press Ctrl+C to stop\n\n");
    
    signal(SIGINT, signal_handler);
    
    int packet_count = 0;
    time_t start_time = time(NULL);
    
    while (running) {
        unsigned char buffer[64];
        int ret = lg360vr_interrupt_read(dev, 0x81, buffer, sizeof(buffer), 100);
        
        if (ret > 0) {
            packet_count++;
            
            printf("Packet #%d (time: %ld)\n", packet_count, time(NULL) - start_time);
            analyze_sensor_data(buffer, ret);
            
            // Limit output rate for readability
            usleep(200000); // 200ms delay
        } else if (ret != -110) { // Not timeout
            printf("Read error: %d\n", ret);
            break;
        }
    }
    
    signal(SIGINT, SIG_DFL);
    
    printf("\nAnalysis complete. Total packets: %d\n", packet_count);
    if (packet_count > 0) {
        time_t duration = time(NULL) - start_time;
        printf("Average rate: %.1f packets/second\n", (float)packet_count / duration);
    }
}

void test_output_commands(lg360vr_device_t *dev) {
    printf("\n=== Testing Output Commands ===\n");
    printf("Trying various commands to see if we can control the device...\n");
    
    // Test various command patterns
    unsigned char commands[][8] = {
        {0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // Power on?
        {0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // Display init?
        {0x03, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // Display on?
        {0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // Calibrate?
        {0x05, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}, // Test pattern
        {0x10, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07}, // Sequence
        {0x20, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00}, // Mode change?
        {0x30, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // Reset?
    };
    
    int num_commands = sizeof(commands) / sizeof(commands[0]);
    
    for (int i = 0; i < num_commands; i++) {
        printf("Sending command %d: ", i + 1);
        for (int j = 0; j < 8; j++) {
            printf("%02x ", commands[i][j]);
        }
        printf("\n");
        
        int ret = lg360vr_interrupt_write(dev, 0x01, commands[i], 8, 1000);
        if (ret > 0) {
            printf("  -> Sent successfully (%d bytes)\n", ret);
            
            // Try to read response
            unsigned char response[64];
            ret = lg360vr_interrupt_read(dev, 0x81, response, sizeof(response), 500);
            if (ret > 0) {
                printf("  -> Response: ");
                for (int j = 0; j < ret && j < 16; j++) {
                    printf("%02x ", response[j]);
                }
                if (ret > 16) printf("...");
                printf("\n");
            } else {
                printf("  -> No response\n");
            }
        } else {
            printf("  -> Send failed: %d\n", ret);
        }
        
        usleep(500000); // 500ms delay between commands
    }
}

int main() {
    printf("LG 360 VR Data Analysis Tool\n");
    printf("============================\n");
    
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
    
    // Menu
    while (1) {
        printf("Select analysis mode:\n");
        printf("1. Continuous sensor analysis\n");
        printf("2. Test output commands\n");
        printf("3. Single packet analysis\n");
        printf("4. Exit\n");
        printf("Choice: ");
        
        int choice;
        if (scanf("%d", &choice) != 1) {
            printf("Invalid input\n");
            continue;
        }
        
        switch (choice) {
            case 1:
                continuous_analysis(&device);
                break;
                
            case 2:
                test_output_commands(&device);
                break;
                
            case 3: {
                printf("Reading single packet...\n");
                unsigned char buffer[64];
                ret = lg360vr_interrupt_read(&device, 0x81, buffer, sizeof(buffer), 2000);
                if (ret > 0) {
                    analyze_sensor_data(buffer, ret);
                } else {
                    printf("Failed to read packet: %d\n", ret);
                }
                break;
            }
            
            case 4:
                goto cleanup;
                
            default:
                printf("Invalid choice\n");
                break;
        }
        
        printf("\n");
    }
    
cleanup:
    lg360vr_close(&device);
    printf("Device closed.\n");
    
    return 0;
}
