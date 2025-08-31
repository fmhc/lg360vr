#!/bin/bash
# Build and Test Script for LG 360 VR Driver

set -e

# Farben für Output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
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

print_step() {
    echo -e "${BLUE}[STEP]${NC} $1"
}

# Zum Projektverzeichnis wechseln
cd "$(dirname "$0")/.."

print_step "Building LG 360 VR Driver Components"

# Abhängigkeiten prüfen
print_status "Checking dependencies..."
if ! pkg-config --exists libusb-1.0; then
    print_error "libusb-1.0 not found!"
    echo "Install with: sudo apt install libusb-1.0-0-dev"
    exit 1
fi

if ! command -v gcc &> /dev/null; then
    print_error "gcc not found!"
    echo "Install with: sudo apt install build-essential"
    exit 1
fi

print_status "Dependencies OK"

# Userspace-Bibliothek bauen
print_step "Building userspace library..."
cd src/userspace

# Clean previous build
if [ -d "obj" ] || [ -d "bin" ]; then
    print_status "Cleaning previous build..."
    make clean
fi

# Check dependencies
make check-deps

# Build library and tests
print_status "Compiling library and tests..."
make all

if [ $? -eq 0 ]; then
    print_status "Build successful!"
else
    print_error "Build failed!"
    exit 1
fi

# Zurück zum Hauptverzeichnis
cd ../..

# Gerät-Status prüfen
print_step "Checking device status..."

if lsusb | grep -q "1004:6374"; then
    print_status "LG 360 VR device detected!"
    lsusb | grep "1004:6374"
else
    print_warning "LG 360 VR device not found"
    echo "Please connect your LG 360 VR device and try again"
fi

# Berechtigungen prüfen
print_step "Checking permissions..."

if [ -r /dev/bus/usb ]; then
    print_status "USB access permissions OK"
else
    print_warning "USB access may require sudo"
fi

# Tests anbieten
print_step "Available tests:"
echo "1. Device Detection Test    - ./src/userspace/bin/test_device"
echo "2. Communication Test       - ./src/userspace/bin/test_communication"
echo "3. Python Device Scanner    - ./tools/device_scanner.py"
echo "4. USB Monitor              - ./tools/usb_monitor.py"

echo
read -p "Run device detection test now? (y/N): " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    print_step "Running device detection test..."
    
    if [ -x "src/userspace/bin/test_device" ]; then
        ./src/userspace/bin/test_device
    else
        print_error "Test program not found or not executable"
        exit 1
    fi
fi

echo
read -p "Run Python device scanner? (y/N): " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    print_step "Running Python device scanner..."
    
    if command -v python3 &> /dev/null; then
        if python3 -c "import usb.core" 2>/dev/null; then
            python3 tools/device_scanner.py
        else
            print_error "PyUSB not installed"
            echo "Install with: pip3 install pyusb"
        fi
    else
        print_error "Python3 not found"
    fi
fi

print_step "Build and test complete!"
echo
echo "Next steps:"
echo "1. If device was detected, analyze the output"
echo "2. Use Wireshark to capture USB traffic"
echo "3. Run communication tests to understand protocol"
echo "4. Implement protocol-specific functions"
echo
echo "Useful commands:"
echo "  lsusb -v -d 1004:6374                    # Detailed device info"
echo "  sudo dmesg | tail                        # Check kernel messages"
echo "  python3 tools/usb_monitor.py             # Monitor USB activity"
echo "  ./src/userspace/bin/test_communication   # Test communication patterns"
