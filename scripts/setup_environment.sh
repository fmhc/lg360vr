#!/bin/bash
# LG 360 VR Driver Development Environment Setup

set -e

echo "Setting up LG 360 VR development environment..."

# Farben für Output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

print_status() {
    echo -e "${GREEN}[INFO]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Prüfen ob als root ausgeführt
if [[ $EUID -eq 0 ]]; then
   print_error "This script should not be run as root"
   exit 1
fi

# System-Updates
print_status "Updating package lists..."
sudo apt update

# Basis-Entwicklungstools installieren
print_status "Installing development tools..."
sudo apt install -y \
    build-essential \
    linux-headers-$(uname -r) \
    git \
    cmake \
    pkg-config \
    curl \
    wget

# USB-Entwicklung
print_status "Installing USB development libraries..."
sudo apt install -y \
    libusb-1.0-0-dev \
    libudev-dev \
    usbutils

# Python-Entwicklung
print_status "Installing Python development tools..."
sudo apt install -y \
    python3-dev \
    python3-pip \
    python3-venv

# Monitoring-Tools
print_status "Installing monitoring tools..."
sudo apt install -y \
    wireshark \
    tcpdump \
    usbmon

# Python-Pakete installieren
print_status "Installing Python packages..."
pip3 install --user \
    pyusb \
    numpy \
    opencv-python \
    matplotlib \
    pyserial

# Benutzerberechtigungen konfigurieren
print_status "Configuring user permissions..."

# Wireshark-Gruppe
if ! groups $USER | grep -q wireshark; then
    sudo usermod -aG wireshark $USER
    print_status "Added user to wireshark group"
fi

# Dialout-Gruppe für serielle Geräte
if ! groups $USER | grep -q dialout; then
    sudo usermod -aG dialout $USER
    print_status "Added user to dialout group"
fi

# Plugdev-Gruppe für USB-Geräte
if ! groups $USER | grep -q plugdev; then
    sudo usermod -aG plugdev $USER
    print_status "Added user to plugdev group"
fi

# udev-Regeln für LG 360 VR erstellen
print_status "Creating udev rules for LG 360 VR..."
sudo tee /etc/udev/rules.d/99-lg360vr.rules > /dev/null << 'EOF'
# LG 360 VR USB Device Rules
# Vendor ID: 1004 (LG Electronics)
# Product ID: 6374 (LG 360 VR)

SUBSYSTEM=="usb", ATTRS{idVendor}=="1004", ATTRS{idProduct}=="6374", \
    MODE="0666", GROUP="plugdev", TAG+="uaccess", \
    SYMLINK+="lg360vr%n"

SUBSYSTEM=="hidraw", ATTRS{idVendor}=="1004", ATTRS{idProduct}=="6374", \
    MODE="0666", GROUP="plugdev", TAG+="uaccess"

# HID-Gerät
KERNEL=="hiddev*", ATTRS{idVendor}=="1004", ATTRS{idProduct}=="6374", \
    MODE="0666", GROUP="plugdev"
EOF

# udev-Regeln neu laden
sudo udevadm control --reload-rules
sudo udevadm trigger

# USB-Monitoring-Module laden
print_status "Loading USB monitoring modules..."
sudo modprobe usbmon || print_warning "Could not load usbmon module"

# Kernel-Entwicklung vorbereiten
print_status "Preparing kernel development..."
KERNEL_VERSION=$(uname -r)
if [ ! -d "/lib/modules/$KERNEL_VERSION/build" ]; then
    print_warning "Kernel headers not found for $KERNEL_VERSION"
    print_warning "Please install: sudo apt install linux-headers-$KERNEL_VERSION"
fi

# Projektverzeichnis-Berechtigungen
print_status "Setting up project permissions..."
chmod +x tools/*.py
chmod +x scripts/*.sh

# Git-Konfiguration (falls noch nicht konfiguriert)
if ! git config --global user.name > /dev/null 2>&1; then
    print_warning "Git user.name not configured"
    echo "Please run: git config --global user.name 'Your Name'"
fi

if ! git config --global user.email > /dev/null 2>&1; then
    print_warning "Git user.email not configured"
    echo "Please run: git config --global user.email 'your.email@example.com'"
fi

# Entwicklungsumgebung testen
print_status "Testing development environment..."

# Python-Module testen
python3 -c "import usb.core; print('PyUSB: OK')" 2>/dev/null || print_warning "PyUSB not working"
python3 -c "import numpy; print('NumPy: OK')" 2>/dev/null || print_warning "NumPy not working"

# USB-Tools testen
lsusb > /dev/null && print_status "lsusb: OK" || print_warning "lsusb not working"

# Wireshark-Berechtigungen testen
if [ -r /dev/usbmon1 ]; then
    print_status "USB monitoring: OK"
else
    print_warning "USB monitoring may require sudo"
fi

print_status "Environment setup completed!"
echo
echo "Next steps:"
echo "1. Log out and log back in (for group changes to take effect)"
echo "2. Connect your LG 360 VR device"
echo "3. Run: python3 tools/device_scanner.py"
echo "4. Run: python3 tools/usb_monitor.py"
echo
print_warning "You may need to reboot for all changes to take effect"
