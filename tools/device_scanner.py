#!/usr/bin/env python3
"""
LG 360 VR Device Scanner
Scannt nach dem LG 360 VR Gerät und zeigt detaillierte USB-Informationen an.
"""

import usb.core
import usb.util
import sys
import struct

# LG 360 VR USB-IDs
LG_VENDOR_ID = 0x1004
LG_PRODUCT_ID = 0x6374

def scan_for_device():
    """Sucht nach dem LG 360 VR Gerät"""
    print("Scanning for LG 360 VR device...")
    
    # Alle USB-Geräte durchsuchen
    devices = usb.core.find(find_all=True)
    lg_devices = []
    
    for device in devices:
        if device.idVendor == LG_VENDOR_ID:
            lg_devices.append(device)
            if device.idProduct == LG_PRODUCT_ID:
                print(f"✓ LG 360 VR found: {device.idVendor:04x}:{device.idProduct:04x}")
                return device
    
    if lg_devices:
        print("LG devices found, but not 360 VR:")
        for dev in lg_devices:
            print(f"  - {dev.idVendor:04x}:{dev.idProduct:04x}")
    else:
        print("No LG devices found")
    
    return None

def analyze_device(device):
    """Analysiert das gefundene Gerät detailliert"""
    print(f"\n=== Device Analysis ===")
    print(f"Vendor ID: 0x{device.idVendor:04x}")
    print(f"Product ID: 0x{device.idProduct:04x}")
    print(f"Device Class: 0x{device.bDeviceClass:02x}")
    print(f"Device Subclass: 0x{device.bDeviceSubClass:02x}")
    print(f"Device Protocol: 0x{device.bDeviceProtocol:02x}")
    print(f"Max Packet Size: {device.bMaxPacketSize0}")
    print(f"USB Version: {device.bcdUSB}")
    print(f"Device Version: {device.bcdDevice}")
    
    try:
        # Versuche Strings zu lesen
        if device.iManufacturer:
            manufacturer = usb.util.get_string(device, device.iManufacturer)
            print(f"Manufacturer: {manufacturer}")
        
        if device.iProduct:
            product = usb.util.get_string(device, device.iProduct)
            print(f"Product: {product}")
            
        if device.iSerialNumber:
            serial = usb.util.get_string(device, device.iSerialNumber)
            print(f"Serial: {serial}")
    except Exception as e:
        print(f"Could not read device strings: {e}")
    
    # Konfigurationen analysieren
    print(f"\n=== Configurations ===")
    for cfg_idx, cfg in enumerate(device):
        print(f"Configuration {cfg_idx}: {cfg.bConfigurationValue}")
        print(f"  Max Power: {cfg.bMaxPower * 2}mA")
        print(f"  Attributes: 0x{cfg.bmAttributes:02x}")
        
        # Interfaces analysieren
        for intf_idx, intf in enumerate(cfg):
            print(f"  Interface {intf_idx}: {intf.bInterfaceNumber}")
            print(f"    Class: 0x{intf.bInterfaceClass:02x}")
            print(f"    Subclass: 0x{intf.bInterfaceSubClass:02x}")
            print(f"    Protocol: 0x{intf.bInterfaceProtocol:02x}")
            
            # Interface-Klassen interpretieren
            interface_classes = {
                0x03: "HID (Human Interface Device)",
                0x09: "Hub",
                0x0A: "CDC Data",
                0x0E: "Video",
                0xFF: "Vendor Specific"
            }
            
            if intf.bInterfaceClass in interface_classes:
                print(f"    Type: {interface_classes[intf.bInterfaceClass]}")
            
            # Endpoints analysieren
            for ep_idx, ep in enumerate(intf):
                direction = "IN" if ep.bEndpointAddress & 0x80 else "OUT"
                ep_type = ["Control", "Isochronous", "Bulk", "Interrupt"][ep.bmAttributes & 0x03]
                print(f"    Endpoint {ep_idx}: 0x{ep.bEndpointAddress:02x} ({direction})")
                print(f"      Type: {ep_type}")
                print(f"      Max Packet Size: {ep.wMaxPacketSize}")
                print(f"      Interval: {ep.bInterval}")

def try_communication(device):
    """Versucht grundlegende Kommunikation mit dem Gerät"""
    print(f"\n=== Communication Test ===")
    
    try:
        # Gerät für Kommunikation vorbereiten
        if device.is_kernel_driver_active(0):
            print("Kernel driver is active, trying to detach...")
            device.detach_kernel_driver(0)
        
        # Konfiguration setzen
        device.set_configuration()
        print("Device configured successfully")
        
        # Versuche HID-Deskriptor zu lesen (falls HID-Gerät)
        cfg = device.get_active_configuration()
        intf = cfg[(0, 0)]
        
        if intf.bInterfaceClass == 0x03:  # HID
            print("Device appears to be HID, trying to read descriptor...")
            try:
                # HID-Deskriptor anfordern
                desc = device.ctrl_transfer(
                    bmRequestType=0x81,  # Device to Host, Standard, Interface
                    bRequest=0x06,       # GET_DESCRIPTOR
                    wValue=0x2200,       # HID Report Descriptor
                    wIndex=0,
                    data_or_wLength=1024
                )
                print(f"HID Descriptor ({len(desc)} bytes):")
                print(" ".join(f"{b:02x}" for b in desc[:64]))
                if len(desc) > 64:
                    print("...")
                    
            except Exception as e:
                print(f"Could not read HID descriptor: {e}")
        
        # Versuche Interrupt-Transfer
        endpoints = []
        for ep in intf:
            if (ep.bmAttributes & 0x03) == 0x03:  # Interrupt
                endpoints.append(ep)
        
        if endpoints:
            ep = endpoints[0]
            print(f"Trying to read from interrupt endpoint 0x{ep.bEndpointAddress:02x}...")
            try:
                data = device.read(ep.bEndpointAddress, ep.wMaxPacketSize, timeout=1000)
                print(f"Received {len(data)} bytes:")
                print(" ".join(f"{b:02x}" for b in data))
            except usb.core.USBTimeoutError:
                print("Timeout - no data received")
            except Exception as e:
                print(f"Read error: {e}")
        
    except Exception as e:
        print(f"Communication test failed: {e}")
    finally:
        try:
            usb.util.dispose_resources(device)
        except:
            pass

def main():
    print("LG 360 VR Device Scanner")
    print("=" * 40)
    
    # Nach Gerät suchen
    device = scan_for_device()
    
    if device is None:
        print("\nLG 360 VR not found. Please:")
        print("1. Connect the device")
        print("2. Check USB cable")
        print("3. Try different USB port")
        print("4. Run with sudo if permission issues")
        return 1
    
    # Gerät analysieren
    analyze_device(device)
    
    # Kommunikation testen
    try_communication(device)
    
    print("\n=== Next Steps ===")
    print("1. Use Wireshark to capture USB traffic")
    print("2. Analyze communication patterns")
    print("3. Implement basic driver functions")
    
    return 0

if __name__ == "__main__":
    sys.exit(main())
