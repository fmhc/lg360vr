#!/usr/bin/env python3
"""
USB Traffic Monitor für LG 360 VR
Überwacht und analysiert USB-Kommunikation mit dem LG 360 VR Gerät.
"""

import subprocess
import sys
import time
import threading
import queue
import re
from datetime import datetime

class USBMonitor:
    def __init__(self, vendor_id=0x1004, product_id=0x6374):
        self.vendor_id = vendor_id
        self.product_id = product_id
        self.running = False
        self.data_queue = queue.Queue()
        
    def find_usb_bus_device(self):
        """Findet Bus und Device-Nummer für das LG 360 VR"""
        try:
            result = subprocess.run(['lsusb'], capture_output=True, text=True)
            for line in result.stdout.split('\n'):
                if f"{self.vendor_id:04x}:{self.product_id:04x}" in line:
                    # Format: Bus 001 Device 005: ID 1004:6374 LG Electronics, Inc.
                    match = re.search(r'Bus (\d+) Device (\d+)', line)
                    if match:
                        bus = int(match.group(1))
                        device = int(match.group(2))
                        return bus, device
        except Exception as e:
            print(f"Error finding USB device: {e}")
        return None, None
    
    def start_monitoring(self):
        """Startet USB-Monitoring mit usbmon"""
        bus, device = self.find_usb_bus_device()
        if bus is None:
            print("LG 360 VR device not found!")
            return False
        
        print(f"Found LG 360 VR on Bus {bus:03d} Device {device:03d}")
        print("Starting USB monitoring...")
        print("Press Ctrl+C to stop")
        print("-" * 60)
        
        self.running = True
        
        # usbmon für den spezifischen Bus starten
        try:
            # Prüfen ob usbmon-Modul geladen ist
            subprocess.run(['sudo', 'modprobe', 'usbmon'], check=False)
            
            # tcpdump für USB-Monitoring starten
            cmd = [
                'sudo', 'tcpdump', 
                '-i', f'usbmon{bus}',
                '-w', '-',  # Write to stdout
                '-s', '0',  # Capture full packets
                f'host {bus}.{device}'
            ]
            
            process = subprocess.Popen(
                cmd,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                bufsize=0
            )
            
            # Monitoring-Thread starten
            monitor_thread = threading.Thread(
                target=self._monitor_process,
                args=(process, bus, device)
            )
            monitor_thread.daemon = True
            monitor_thread.start()
            
            # Datenverarbeitung
            self._process_data()
            
        except KeyboardInterrupt:
            print("\nStopping monitor...")
            self.running = False
        except Exception as e:
            print(f"Monitoring error: {e}")
            return False
        
        return True
    
    def _monitor_process(self, process, bus, device):
        """Überwacht den tcpdump-Prozess"""
        try:
            while self.running and process.poll() is None:
                # Hier würden wir normalerweise die tcpdump-Ausgabe parsen
                # Für Einfachheit verwenden wir eine alternative Methode
                time.sleep(0.1)
        except Exception as e:
            print(f"Monitor process error: {e}")
    
    def start_simple_monitoring(self):
        """Einfaches Monitoring mit dmesg und lsusb"""
        print("Starting simple USB monitoring...")
        print("Connect/disconnect the LG 360 VR to see events")
        print("Press Ctrl+C to stop")
        print("-" * 60)
        
        last_dmesg_lines = self._get_dmesg_lines()
        
        try:
            while True:
                time.sleep(1)
                
                # Neue dmesg-Zeilen prüfen
                current_dmesg_lines = self._get_dmesg_lines()
                new_lines = current_dmesg_lines[len(last_dmesg_lines):]
                
                for line in new_lines:
                    if any(keyword in line.lower() for keyword in ['usb', 'hid', '1004', '6374']):
                        timestamp = datetime.now().strftime("%H:%M:%S")
                        print(f"[{timestamp}] {line}")
                
                last_dmesg_lines = current_dmesg_lines
                
                # USB-Geräte-Status prüfen
                if self._check_device_presence():
                    if not hasattr(self, '_device_present'):
                        print(f"[{datetime.now().strftime('%H:%M:%S')}] Device connected")
                        self._device_present = True
                        self._analyze_current_state()
                else:
                    if hasattr(self, '_device_present') and self._device_present:
                        print(f"[{datetime.now().strftime('%H:%M:%S')}] Device disconnected")
                        self._device_present = False
                        
        except KeyboardInterrupt:
            print("\nMonitoring stopped.")
    
    def _get_dmesg_lines(self):
        """Holt aktuelle dmesg-Zeilen"""
        try:
            result = subprocess.run(['dmesg'], capture_output=True, text=True)
            return result.stdout.strip().split('\n')
        except:
            return []
    
    def _check_device_presence(self):
        """Prüft ob das Gerät angeschlossen ist"""
        try:
            result = subprocess.run(['lsusb'], capture_output=True, text=True)
            return f"{self.vendor_id:04x}:{self.product_id:04x}" in result.stdout
        except:
            return False
    
    def _analyze_current_state(self):
        """Analysiert den aktuellen Gerätezustand"""
        print("  Analyzing device state...")
        
        # lsusb -v für detaillierte Infos
        try:
            result = subprocess.run([
                'lsusb', '-v', '-d', f"{self.vendor_id:04x}:{self.product_id:04x}"
            ], capture_output=True, text=True, timeout=5)
            
            if result.stdout:
                # Wichtige Informationen extrahieren
                lines = result.stdout.split('\n')
                for line in lines:
                    line = line.strip()
                    if any(keyword in line for keyword in [
                        'bInterfaceClass', 'bInterfaceSubClass', 'bInterfaceProtocol',
                        'wMaxPacketSize', 'bEndpointAddress', 'bmAttributes'
                    ]):
                        print(f"    {line}")
        except subprocess.TimeoutExpired:
            print("    lsusb timeout - device may be busy")
        except Exception as e:
            print(f"    Analysis error: {e}")

def main():
    print("LG 360 VR USB Monitor")
    print("=" * 40)
    
    monitor = USBMonitor()
    
    # Prüfen ob Gerät angeschlossen ist
    if not monitor._check_device_presence():
        print("LG 360 VR not found. Please connect the device.")
        print("Monitor will wait for device connection...")
    
    # Einfaches Monitoring starten
    monitor.start_simple_monitoring()

if __name__ == "__main__":
    main()
