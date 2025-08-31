/*
 * LG 360 VR USB Communication Library
 * 
 * Basic USB communication functions for the LG 360 VR headset
 * USB ID: 1004:6374 (LG Electronics, Inc. LGE Custom Human Interface)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <libusb-1.0/libusb.h>
#include <errno.h>
#include <stdint.h>

#include "lg360vr_usb.h"

// LG 360 VR USB-IDs
#define LG_VENDOR_ID  0x1004
#define LG_PRODUCT_ID 0x6374

// USB-Konfiguration
#define USB_TIMEOUT 1000
#define MAX_PACKET_SIZE 64

// Debug-Makros
#define DEBUG 1
#if DEBUG
#define DBG(fmt, ...) printf("[DEBUG] " fmt "\n", ##__VA_ARGS__)
#else
#define DBG(fmt, ...)
#endif

#define ERR(fmt, ...) fprintf(stderr, "[ERROR] " fmt "\n", ##__VA_ARGS__)
#define INFO(fmt, ...) printf("[INFO] " fmt "\n", ##__VA_ARGS__)

/**
 * Initialisiert die USB-Kommunikation mit dem LG 360 VR
 */
int lg360vr_init(lg360vr_device_t *dev) {
    int ret;
    
    if (!dev) {
        ERR("Invalid device pointer");
        return -EINVAL;
    }
    
    memset(dev, 0, sizeof(lg360vr_device_t));
    
    // libusb initialisieren
    ret = libusb_init(&dev->ctx);
    if (ret < 0) {
        ERR("Failed to initialize libusb: %s", libusb_error_name(ret));
        return ret;
    }
    
    // Debug-Level setzen
    libusb_set_option(dev->ctx, LIBUSB_OPTION_LOG_LEVEL, LIBUSB_LOG_LEVEL_WARNING);
    
    // Gerät finden
    dev->handle = libusb_open_device_with_vid_pid(dev->ctx, LG_VENDOR_ID, LG_PRODUCT_ID);
    if (!dev->handle) {
        ERR("LG 360 VR device not found (VID:PID = %04x:%04x)", LG_VENDOR_ID, LG_PRODUCT_ID);
        libusb_exit(dev->ctx);
        return -ENODEV;
    }
    
    INFO("LG 360 VR device found and opened");
    
    // Kernel-Treiber trennen falls aktiv
    if (libusb_kernel_driver_active(dev->handle, 0) == 1) {
        INFO("Detaching kernel driver");
        ret = libusb_detach_kernel_driver(dev->handle, 0);
        if (ret != 0) {
            ERR("Failed to detach kernel driver: %s", libusb_error_name(ret));
            // Trotzdem weitermachen, könnte funktionieren
        }
        dev->kernel_driver_detached = 1;
    }
    
    // Konfiguration setzen
    ret = libusb_set_configuration(dev->handle, 1);
    if (ret != 0) {
        ERR("Failed to set configuration: %s", libusb_error_name(ret));
        lg360vr_close(dev);
        return ret;
    }
    
    // Interface claimen
    ret = libusb_claim_interface(dev->handle, 0);
    if (ret != 0) {
        ERR("Failed to claim interface: %s", libusb_error_name(ret));
        lg360vr_close(dev);
        return ret;
    }
    
    dev->interface_claimed = 1;
    INFO("Device initialized successfully");
    
    return 0;
}

/**
 * Schließt die USB-Verbindung
 */
void lg360vr_close(lg360vr_device_t *dev) {
    if (!dev) return;
    
    if (dev->handle) {
        if (dev->interface_claimed) {
            libusb_release_interface(dev->handle, 0);
        }
        
        if (dev->kernel_driver_detached) {
            libusb_attach_kernel_driver(dev->handle, 0);
        }
        
        libusb_close(dev->handle);
    }
    
    if (dev->ctx) {
        libusb_exit(dev->ctx);
    }
    
    memset(dev, 0, sizeof(lg360vr_device_t));
    INFO("Device closed");
}

/**
 * Liest Geräteinformationen aus
 */
int lg360vr_get_device_info(lg360vr_device_t *dev, lg360vr_device_info_t *info) {
    if (!dev || !dev->handle || !info) {
        return -EINVAL;
    }
    
    struct libusb_device_descriptor desc;
    libusb_device *device = libusb_get_device(dev->handle);
    
    int ret = libusb_get_device_descriptor(device, &desc);
    if (ret != 0) {
        ERR("Failed to get device descriptor: %s", libusb_error_name(ret));
        return ret;
    }
    
    info->vendor_id = desc.idVendor;
    info->product_id = desc.idProduct;
    info->device_version = desc.bcdDevice;
    info->usb_version = desc.bcdUSB;
    
    // Strings lesen
    if (desc.iManufacturer) {
        ret = libusb_get_string_descriptor_ascii(dev->handle, desc.iManufacturer,
                                               (unsigned char*)info->manufacturer,
                                               sizeof(info->manufacturer));
        if (ret < 0) {
            strcpy(info->manufacturer, "Unknown");
        }
    }
    
    if (desc.iProduct) {
        ret = libusb_get_string_descriptor_ascii(dev->handle, desc.iProduct,
                                               (unsigned char*)info->product,
                                               sizeof(info->product));
        if (ret < 0) {
            strcpy(info->product, "Unknown");
        }
    }
    
    if (desc.iSerialNumber) {
        ret = libusb_get_string_descriptor_ascii(dev->handle, desc.iSerialNumber,
                                               (unsigned char*)info->serial,
                                               sizeof(info->serial));
        if (ret < 0) {
            strcpy(info->serial, "Unknown");
        }
    }
    
    return 0;
}

/**
 * Sendet einen Control-Transfer
 */
int lg360vr_control_transfer(lg360vr_device_t *dev, uint8_t request_type, 
                           uint8_t request, uint16_t value, uint16_t index,
                           unsigned char *data, uint16_t length, int timeout) {
    if (!dev || !dev->handle) {
        return -EINVAL;
    }
    
    int ret = libusb_control_transfer(dev->handle, request_type, request, 
                                    value, index, data, length, 
                                    timeout ? timeout : USB_TIMEOUT);
    
    if (ret < 0) {
        DBG("Control transfer failed: %s", libusb_error_name(ret));
    } else {
        DBG("Control transfer successful: %d bytes", ret);
    }
    
    return ret;
}

/**
 * Liest Daten von einem Interrupt-Endpoint
 */
int lg360vr_interrupt_read(lg360vr_device_t *dev, uint8_t endpoint, 
                         unsigned char *data, int length, int timeout) {
    if (!dev || !dev->handle || !data) {
        return -EINVAL;
    }
    
    int transferred;
    int ret = libusb_interrupt_transfer(dev->handle, endpoint, data, length,
                                      &transferred, timeout ? timeout : USB_TIMEOUT);
    
    if (ret == 0) {
        DBG("Interrupt read successful: %d bytes from endpoint 0x%02x", transferred, endpoint);
        return transferred;
    } else if (ret == LIBUSB_ERROR_TIMEOUT) {
        DBG("Interrupt read timeout on endpoint 0x%02x", endpoint);
        return -ETIMEDOUT;
    } else {
        DBG("Interrupt read failed on endpoint 0x%02x: %s", endpoint, libusb_error_name(ret));
        return ret;
    }
}

/**
 * Schreibt Daten zu einem Interrupt-Endpoint
 */
int lg360vr_interrupt_write(lg360vr_device_t *dev, uint8_t endpoint,
                          unsigned char *data, int length, int timeout) {
    if (!dev || !dev->handle || !data) {
        return -EINVAL;
    }
    
    int transferred;
    int ret = libusb_interrupt_transfer(dev->handle, endpoint, data, length,
                                      &transferred, timeout ? timeout : USB_TIMEOUT);
    
    if (ret == 0) {
        DBG("Interrupt write successful: %d bytes to endpoint 0x%02x", transferred, endpoint);
        return transferred;
    } else {
        DBG("Interrupt write failed on endpoint 0x%02x: %s", endpoint, libusb_error_name(ret));
        return ret;
    }
}

/**
 * Versucht HID-Deskriptor zu lesen
 */
int lg360vr_get_hid_descriptor(lg360vr_device_t *dev, unsigned char *buffer, int buffer_size) {
    if (!dev || !dev->handle || !buffer) {
        return -EINVAL;
    }
    
    // HID-Deskriptor anfordern
    int ret = lg360vr_control_transfer(dev,
                                     LIBUSB_ENDPOINT_IN | LIBUSB_REQUEST_TYPE_STANDARD | LIBUSB_RECIPIENT_INTERFACE,
                                     LIBUSB_REQUEST_GET_DESCRIPTOR,
                                     0x2200,  // HID Report Descriptor
                                     0,       // Interface 0
                                     buffer,
                                     buffer_size,
                                     0);
    
    if (ret > 0) {
        INFO("HID descriptor read: %d bytes", ret);
    }
    
    return ret;
}

/**
 * Analysiert verfügbare Endpoints
 */
int lg360vr_analyze_endpoints(lg360vr_device_t *dev, lg360vr_endpoint_info_t *endpoints, int max_endpoints) {
    if (!dev || !dev->handle || !endpoints) {
        return -EINVAL;
    }
    
    libusb_device *device = libusb_get_device(dev->handle);
    struct libusb_config_descriptor *config;
    
    int ret = libusb_get_active_config_descriptor(device, &config);
    if (ret != 0) {
        ERR("Failed to get config descriptor: %s", libusb_error_name(ret));
        return ret;
    }
    
    int endpoint_count = 0;
    
    for (int i = 0; i < config->bNumInterfaces && endpoint_count < max_endpoints; i++) {
        const struct libusb_interface *interface = &config->interface[i];
        
        for (int j = 0; j < interface->num_altsetting; j++) {
            const struct libusb_interface_descriptor *altsetting = &interface->altsetting[j];
            
            INFO("Interface %d: Class=0x%02x, Subclass=0x%02x, Protocol=0x%02x",
                 altsetting->bInterfaceNumber,
                 altsetting->bInterfaceClass,
                 altsetting->bInterfaceSubClass,
                 altsetting->bInterfaceProtocol);
            
            for (int k = 0; k < altsetting->bNumEndpoints && endpoint_count < max_endpoints; k++) {
                const struct libusb_endpoint_descriptor *endpoint = &altsetting->endpoint[k];
                
                endpoints[endpoint_count].address = endpoint->bEndpointAddress;
                endpoints[endpoint_count].attributes = endpoint->bmAttributes;
                endpoints[endpoint_count].max_packet_size = endpoint->wMaxPacketSize;
                endpoints[endpoint_count].interval = endpoint->bInterval;
                endpoints[endpoint_count].interface = altsetting->bInterfaceNumber;
                
                const char *direction = (endpoint->bEndpointAddress & 0x80) ? "IN" : "OUT";
                const char *type_names[] = {"Control", "Isochronous", "Bulk", "Interrupt"};
                const char *type = type_names[endpoint->bmAttributes & 0x03];
                
                INFO("  Endpoint 0x%02x: %s %s, MaxPacket=%d, Interval=%d",
                     endpoint->bEndpointAddress, direction, type,
                     endpoint->wMaxPacketSize, endpoint->bInterval);
                
                endpoint_count++;
            }
        }
    }
    
    libusb_free_config_descriptor(config);
    return endpoint_count;
}
