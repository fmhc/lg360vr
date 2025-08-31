# LG 360 VR Ubuntu Driver Development Project

## Projektübersicht
Entwicklung eines Linux-Treibers für das LG 360 VR Headset (USB-ID: 1004:6374) unter Ubuntu.

## Gerätespezifikationen
- **Modell**: LG 360 VR (LGR100)
- **USB-ID**: 1004:6374 (LG Electronics, Inc. LGE Custom Human Interface)
- **Display**: 2x 1,88" IPS LCD, 920x720 pro Auge, 639 ppi
- **Sichtfeld**: 80° horizontal
- **Sensoren**: 6-Achsen (Gyroskop + Beschleunigungssensor), Näherungssensor
- **Anschlüsse**: USB 2.0/USB-C, 3,5mm Audio
- **Gewicht**: 113-118g
- **Akku**: 1.200 mAh

## Entwicklungsplan

### Phase 1: Analyse und Reverse Engineering
1. **Geräteanalyse**
   - USB-Kommunikation aufzeichnen
   - Protokoll-Reverse-Engineering
   - Datenstrukturen identifizieren

2. **Tools Setup**
   - Wireshark für USB-Monitoring
   - libusb für direkte USB-Kommunikation
   - Entwicklungsumgebung einrichten

### Phase 2: Prototyp-Entwicklung
1. **Userspace-Treiber**
   - Grundlegende USB-Kommunikation
   - Sensor-Daten auslesen
   - Display-Initialisierung

2. **Display-Ausgabe**
   - Framebuffer-Integration
   - Stereoskopische Darstellung
   - Verzerrungskorrektur

### Phase 3: Kernel-Integration
1. **Kernel-Modul**
   - HID-Treiber Entwicklung
   - Device-Tree Integration
   - udev-Regeln

2. **System-Integration**
   - OpenHMD-Kompatibilität
   - SteamVR-Support (optional)

## Projektstruktur
```
lg360vr/
├── docs/           # Dokumentation
├── tools/          # Analyse-Tools
├── src/            # Quellcode
│   ├── userspace/  # Userspace-Treiber
│   └── kernel/     # Kernel-Modul
├── tests/          # Test-Programme
└── scripts/        # Build/Install-Skripte
```

## Status
- [x] Projektplanung
- [ ] Entwicklungsumgebung Setup
- [ ] USB-Protokoll Analyse
- [ ] Prototyp-Entwicklung
- [ ] Kernel-Treiber
- [ ] Testing & Integration
