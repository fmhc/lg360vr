/*
 * LG 360 VR USB Communication Library Header
 * 
 * Defines structures and functions for USB communication with LG 360 VR
 */

#ifndef LG360VR_USB_H
#define LG360VR_USB_H

#include <stdint.h>
#include <libusb-1.0/libusb.h>

#ifdef __cplusplus
extern "C" {
#endif

// Strukturen

/**
 * LG 360 VR Gerät-Handle
 */
typedef struct {
    libusb_context *ctx;
    libusb_device_handle *handle;
    int interface_claimed;
    int kernel_driver_detached;
} lg360vr_device_t;

/**
 * Geräteinformationen
 */
typedef struct {
    uint16_t vendor_id;
    uint16_t product_id;
    uint16_t device_version;
    uint16_t usb_version;
    char manufacturer[256];
    char product[256];
    char serial[256];
} lg360vr_device_info_t;

/**
 * Endpoint-Informationen
 */
typedef struct {
    uint8_t address;
    uint8_t attributes;
    uint16_t max_packet_size;
    uint8_t interval;
    uint8_t interface;
} lg360vr_endpoint_info_t;

/**
 * Sensor-Daten (IMU)
 */
typedef struct {
    float gyro[3];      // Gyroskop: X, Y, Z (rad/s)
    float accel[3];     // Beschleunigung: X, Y, Z (m/s²)
    uint32_t timestamp; // Zeitstempel
    uint8_t status;     // Status-Flags
} lg360vr_sensor_data_t;

/**
 * Display-Konfiguration
 */
typedef struct {
    uint16_t width;
    uint16_t height;
    uint8_t bits_per_pixel;
    uint8_t refresh_rate;
    uint8_t eye_separation;
} lg360vr_display_config_t;

// Funktions-Prototypen

/**
 * Initialisiert die USB-Kommunikation mit dem LG 360 VR
 * @param dev Zeiger auf Geräte-Struktur
 * @return 0 bei Erfolg, negativer Wert bei Fehler
 */
int lg360vr_init(lg360vr_device_t *dev);

/**
 * Schließt die USB-Verbindung
 * @param dev Zeiger auf Geräte-Struktur
 */
void lg360vr_close(lg360vr_device_t *dev);

/**
 * Liest Geräteinformationen aus
 * @param dev Zeiger auf Geräte-Struktur
 * @param info Zeiger auf Info-Struktur
 * @return 0 bei Erfolg, negativer Wert bei Fehler
 */
int lg360vr_get_device_info(lg360vr_device_t *dev, lg360vr_device_info_t *info);

/**
 * Sendet einen Control-Transfer
 * @param dev Geräte-Handle
 * @param request_type Request-Type
 * @param request Request
 * @param value Value
 * @param index Index
 * @param data Daten-Buffer
 * @param length Daten-Länge
 * @param timeout Timeout in ms (0 = Standard)
 * @return Anzahl übertragener Bytes oder negativer Fehlercode
 */
int lg360vr_control_transfer(lg360vr_device_t *dev, uint8_t request_type, 
                           uint8_t request, uint16_t value, uint16_t index,
                           unsigned char *data, uint16_t length, int timeout);

/**
 * Liest Daten von einem Interrupt-Endpoint
 * @param dev Geräte-Handle
 * @param endpoint Endpoint-Adresse
 * @param data Daten-Buffer
 * @param length Buffer-Größe
 * @param timeout Timeout in ms (0 = Standard)
 * @return Anzahl gelesener Bytes oder negativer Fehlercode
 */
int lg360vr_interrupt_read(lg360vr_device_t *dev, uint8_t endpoint, 
                         unsigned char *data, int length, int timeout);

/**
 * Schreibt Daten zu einem Interrupt-Endpoint
 * @param dev Geräte-Handle
 * @param endpoint Endpoint-Adresse
 * @param data Daten-Buffer
 * @param length Daten-Länge
 * @param timeout Timeout in ms (0 = Standard)
 * @return Anzahl geschriebener Bytes oder negativer Fehlercode
 */
int lg360vr_interrupt_write(lg360vr_device_t *dev, uint8_t endpoint,
                          unsigned char *data, int length, int timeout);

/**
 * Versucht HID-Deskriptor zu lesen
 * @param dev Geräte-Handle
 * @param buffer Buffer für Deskriptor
 * @param buffer_size Buffer-Größe
 * @return Anzahl gelesener Bytes oder negativer Fehlercode
 */
int lg360vr_get_hid_descriptor(lg360vr_device_t *dev, unsigned char *buffer, int buffer_size);

/**
 * Analysiert verfügbare Endpoints
 * @param dev Geräte-Handle
 * @param endpoints Array für Endpoint-Infos
 * @param max_endpoints Maximale Anzahl Endpoints
 * @return Anzahl gefundener Endpoints oder negativer Fehlercode
 */
int lg360vr_analyze_endpoints(lg360vr_device_t *dev, lg360vr_endpoint_info_t *endpoints, int max_endpoints);

// High-Level Funktionen (werden später implementiert)

/**
 * Liest Sensor-Daten (IMU)
 * @param dev Geräte-Handle
 * @param sensor_data Zeiger auf Sensor-Daten-Struktur
 * @return 0 bei Erfolg, negativer Wert bei Fehler
 */
int lg360vr_read_sensors(lg360vr_device_t *dev, lg360vr_sensor_data_t *sensor_data);

/**
 * Sendet Frame-Daten an das Display
 * @param dev Geräte-Handle
 * @param frame_data Frame-Daten (RGB)
 * @param width Bildbreite
 * @param height Bildhöhe
 * @return 0 bei Erfolg, negativer Wert bei Fehler
 */
int lg360vr_send_frame(lg360vr_device_t *dev, uint8_t *frame_data, int width, int height);

/**
 * Konfiguriert das Display
 * @param dev Geräte-Handle
 * @param config Display-Konfiguration
 * @return 0 bei Erfolg, negativer Wert bei Fehler
 */
int lg360vr_configure_display(lg360vr_device_t *dev, lg360vr_display_config_t *config);

/**
 * Initialisiert das Headset (Power-On, Kalibrierung)
 * @param dev Geräte-Handle
 * @return 0 bei Erfolg, negativer Wert bei Fehler
 */
int lg360vr_initialize_headset(lg360vr_device_t *dev);

// Konstanten
#define LG360VR_DISPLAY_WIDTH  920
#define LG360VR_DISPLAY_HEIGHT 720
#define LG360VR_REFRESH_RATE   60
#define LG360VR_FOV_HORIZONTAL 80

// Fehler-Codes
#define LG360VR_SUCCESS         0
#define LG360VR_ERROR_INIT     -1
#define LG360VR_ERROR_COMM     -2
#define LG360VR_ERROR_TIMEOUT  -3
#define LG360VR_ERROR_INVALID  -4
#define LG360VR_ERROR_NOT_FOUND -5

#ifdef __cplusplus
}
#endif

#endif // LG360VR_USB_H
