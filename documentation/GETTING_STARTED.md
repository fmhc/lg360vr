# LG 360 VR Driver Development - Getting Started

## Schnellstart

### 1. Entwicklungsumgebung einrichten

```bash
# Ins Projektverzeichnis wechseln
cd /path/to/lg360vr

# Entwicklungsumgebung automatisch einrichten
./scripts/setup_environment.sh

# Nach dem Setup neu anmelden (für Gruppenberechtigungen)
# oder System neustarten
```

### 2. Projekt bauen und testen

```bash
# Projekt bauen und ersten Test durchführen
./scripts/build_and_test.sh
```

### 3. Gerät anschließen und prüfen

```bash
# LG 360 VR anschließen und prüfen
lsusb | grep 1004:6374

# Detaillierte Geräteinformationen
lsusb -v -d 1004:6374

# Kernel-Nachrichten prüfen
sudo dmesg | tail -20
```

## Entwicklungsschritte

### Phase 1: Geräteanalyse (AKTUELL)

#### Schritt 1: Grundlegende Geräteerkennung
```bash
# Python-Scanner ausführen
python3 tools/device_scanner.py

# C-Testprogramm ausführen
./src/userspace/bin/test_device
```

**Erwartete Ausgabe:**
- Gerät wird erkannt (VID:PID = 1004:6374)
- Geräteinformationen werden angezeigt
- Endpoints werden analysiert
- HID-Deskriptor wird gelesen (falls verfügbar)

#### Schritt 2: USB-Kommunikation testen
```bash
# Kommunikationstest durchführen
./src/userspace/bin/test_communication
```

**Was zu beachten ist:**
- Welche Endpoints sind verfügbar?
- Reagiert das Gerät auf Standard-HID-Befehle?
- Werden Daten von Interrupt-Endpoints empfangen?
- Gibt es erkennbare Datenmuster?

#### Schritt 3: USB-Traffic aufzeichnen

**Mit Wireshark:**
```bash
# USB-Monitoring-Modul laden
sudo modprobe usbmon

# Wireshark starten (als normaler Benutzer)
wireshark

# In Wireshark:
# 1. Interface "usbmon1" oder entsprechenden Bus wählen
# 2. Filter setzen: usb.device_address == [DEVICE_ADDRESS]
# 3. Aufzeichnung starten
```

**Mit Python-Monitor:**
```bash
# Einfaches USB-Monitoring
python3 tools/usb_monitor.py
```

### Phase 2: Protokoll-Reverse-Engineering

#### Schritt 1: Original-Software analysieren
1. **Windows-VM einrichten** (VirtualBox + Extension Pack)
2. **LG 360 VR Software installieren** (falls verfügbar)
3. **USB-Traffic aufzeichnen** während Nutzung
4. **Kommunikationsmuster identifizieren**

#### Schritt 2: Datenstrukturen verstehen
```bash
# Kontinuierliche Datenaufzeichnung
./src/userspace/bin/test_communication

# Daten analysieren:
# - Sind es Sensor-Daten (IMU)?
# - Gibt es Kommando-/Antwort-Muster?
# - Welche Datenraten werden verwendet?
```

#### Schritt 3: Protokoll implementieren
```c
// Beispiel: Sensor-Daten lesen
int lg360vr_read_sensors(lg360vr_device_t *dev, lg360vr_sensor_data_t *data) {
    // Basierend auf Reverse Engineering implementieren
    unsigned char buffer[32];
    int ret = lg360vr_interrupt_read(dev, SENSOR_ENDPOINT, buffer, sizeof(buffer), 1000);
    
    if (ret > 0) {
        // Daten parsen und in Struktur umwandeln
        // ...
    }
    
    return ret;
}
```

### Phase 3: Display-Implementierung

#### Schritt 1: Display-Initialisierung verstehen
- Welche Befehle werden zur Display-Aktivierung gesendet?
- Gibt es Konfigurationsparameter?
- Wie wird die Auflösung eingestellt?

#### Schritt 2: Framebuffer-Übertragung
- Wie werden Bilddaten übertragen?
- Welches Format wird verwendet (RGB, YUV, komprimiert)?
- Gibt es separate Kanäle für linkes/rechtes Auge?

#### Schritt 3: Rendering-Pipeline
```c
// Beispiel: Frame senden
int lg360vr_send_frame(lg360vr_device_t *dev, uint8_t *frame_data, int width, int height) {
    // Frame-Daten vorbereiten
    // Kompression/Konvertierung falls nötig
    // USB-Übertragung
}
```

## Debugging und Troubleshooting

### Häufige Probleme

#### Gerät wird nicht erkannt
```bash
# Prüfen ob Gerät angeschlossen ist
lsusb

# USB-Berechtigungen prüfen
ls -la /dev/bus/usb/

# udev-Regeln prüfen
cat /etc/udev/rules.d/99-lg360vr.rules

# udev-Regeln neu laden
sudo udevadm control --reload-rules
sudo udevadm trigger
```

#### Berechtigungsfehler
```bash
# Benutzer zu Gruppen hinzufügen
sudo usermod -aG plugdev,dialout,wireshark $USER

# Neu anmelden oder System neustarten
```

#### Kommunikationsfehler
```bash
# Kernel-Treiber prüfen
lsmod | grep usbhid

# Kernel-Nachrichten prüfen
sudo dmesg | grep -i usb

# Gerät zurücksetzen
sudo usb_modeswitch -v 0x1004 -p 0x6374 --reset-usb
```

### Debug-Tools

#### USB-Analyse
```bash
# Detaillierte USB-Informationen
sudo lsusb -v -d 1004:6374

# USB-Descriptor Dump
sudo usbhid-dump -d 1004:6374

# USB-Device-Tree
lsusb -t
```

#### Kernel-Debugging
```bash
# USB-Debug-Modus aktivieren
echo 'module usbcore +p' | sudo tee /sys/kernel/debug/dynamic_debug/control

# dmesg kontinuierlich verfolgen
sudo dmesg -w | grep -i usb
```

## Nächste Schritte

### Sofort
1. **Setup-Skript ausführen**: `./scripts/setup_environment.sh`
2. **Projekt bauen**: `./scripts/build_and_test.sh`
3. **Gerät testen**: `./src/userspace/bin/test_device`

### Diese Woche
1. **USB-Traffic aufzeichnen** mit Wireshark
2. **Kommunikationsmuster analysieren**
3. **Erste Protokoll-Funktionen implementieren**

### Nächste Wochen
1. **Sensor-Daten dekodieren**
2. **Display-Protokoll verstehen**
3. **Vollständigen Treiber entwickeln**

## Hilfe und Ressourcen

### Dokumentation
- `README.md` - Projektübersicht
- `DEVELOPMENT_PLAN.md` - Detaillierter Entwicklungsplan
- `src/userspace/lg360vr_usb.h` - API-Dokumentation

### Community
- Linux USB-Entwicklung: https://www.kernel.org/doc/html/latest/driver-api/usb/
- libusb-Dokumentation: https://libusb.info/
- OpenHMD-Projekt: https://github.com/OpenHMD/OpenHMD

### Support
Bei Problemen oder Fragen:
1. Kernel-Logs prüfen (`dmesg`)
2. USB-Geräte-Status prüfen (`lsusb`)
3. Debug-Ausgaben aktivieren (siehe Debugging-Sektion)

---

**Viel Erfolg bei der Entwicklung des LG 360 VR Treibers!** 🚀
