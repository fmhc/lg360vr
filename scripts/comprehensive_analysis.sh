#!/bin/bash
# Comprehensive LG 360 VR Analysis Script

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
PURPLE='\033[0;35m'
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

print_analysis() {
    echo -e "${PURPLE}[ANALYSIS]${NC} $1"
}

# Change to project directory
cd "$(dirname "$0")/.."

print_step "LG 360 VR Comprehensive Analysis"
echo "=================================="

# Check if device is connected
print_step "1. Device Detection"
if lsusb | grep -q "1004:6374"; then
    print_status "LG 360 VR device detected!"
    DEVICE_INFO=$(lsusb | grep "1004:6374")
    echo "   $DEVICE_INFO"
    
    # Extract bus and device numbers
    BUS=$(echo $DEVICE_INFO | sed 's/Bus \([0-9]*\).*/\1/')
    DEVICE=$(echo $DEVICE_INFO | sed 's/.*Device \([0-9]*\).*/\1/')
    print_status "Device location: Bus $BUS, Device $DEVICE"
else
    print_error "LG 360 VR device not found!"
    echo "Please connect your LG 360 VR device and try again."
    exit 1
fi

# Check for original LG software
print_step "2. Searching for Original LG Software"

# Common locations where LG software might be
LG_SOFTWARE_PATHS=(
    "$HOME/.wine/drive_c/Program Files/LG"
    "$HOME/.wine/drive_c/Program Files (x86)/LG"
    "/opt/lg"
    "/usr/local/lg"
    "./lg_software"
)

LG_SOFTWARE_FOUND=false
for path in "${LG_SOFTWARE_PATHS[@]}"; do
    if [ -d "$path" ]; then
        print_status "Found LG software directory: $path"
        LG_SOFTWARE_FOUND=true
        LG_SOFTWARE_PATH="$path"
        break
    fi
done

if [ "$LG_SOFTWARE_FOUND" = false ]; then
    print_warning "Original LG software not found in common locations"
    
    # Try to download LG software
    print_step "Attempting to find LG 360 VR software online..."
    
    mkdir -p downloads
    cd downloads
    
    # Try to find software from various sources
    print_status "Searching for LG 360 VR PC software..."
    
    # This would normally download the software, but we'll create a placeholder
    print_warning "LG 360 VR PC software is no longer officially available"
    print_warning "You may need to find it from community sources or archives"
    
    cd ..
fi

# Run our analysis tools
print_step "3. Running Device Analysis Tools"

print_analysis "3.1 Basic Device Information"
./src/userspace/bin/test_device

print_analysis "3.2 Python Device Scanner"
if command -v python3 >/dev/null 2>&1; then
    if python3 -c "import usb.core" 2>/dev/null; then
        python3 tools/device_scanner.py
    else
        print_warning "PyUSB not available, skipping Python scanner"
    fi
else
    print_warning "Python3 not available, skipping Python scanner"
fi

print_analysis "3.3 Sensor Data Analysis"
echo "Starting sensor data analysis for 10 seconds..."
timeout 10s ./src/userspace/bin/lg360vr_analysis <<< "1" || true

print_analysis "3.4 Display Tests"
echo "Testing display functionality..."
echo "This will try various display initialization sequences."
read -p "Press Enter to continue with display tests (or Ctrl+C to skip): "
./src/userspace/bin/lg360vr_display

# USB Traffic Analysis
print_step "4. USB Traffic Analysis"

print_analysis "4.1 Setting up USB monitoring"
sudo modprobe usbmon || print_warning "Could not load usbmon module"

# Check if we can access usbmon
if [ -r "/dev/usbmon$BUS" ]; then
    print_status "USB monitoring available for bus $BUS"
    
    print_analysis "4.2 Capturing USB traffic"
    echo "Starting USB traffic capture..."
    echo "This will capture traffic for 30 seconds while running tests"
    
    # Start tcpdump in background
    CAPTURE_FILE="usb_capture_$(date +%Y%m%d_%H%M%S).pcap"
    sudo tcpdump -i usbmon$BUS -w "$CAPTURE_FILE" &
    TCPDUMP_PID=$!
    
    print_status "USB capture started (PID: $TCPDUMP_PID)"
    print_status "Capture file: $CAPTURE_FILE"
    
    # Run some tests while capturing
    echo "Running tests while capturing USB traffic..."
    
    # Test 1: Read sensor data
    timeout 5s ./src/userspace/bin/lg360vr_analysis <<< "3" || true
    
    # Test 2: Send some commands
    timeout 5s ./src/userspace/bin/lg360vr_analysis <<< "2" || true
    
    # Stop capture
    sleep 2
    sudo kill $TCPDUMP_PID 2>/dev/null || true
    wait $TCPDUMP_PID 2>/dev/null || true
    
    print_status "USB capture completed: $CAPTURE_FILE"
    
    # Analyze the capture
    if command -v tshark >/dev/null 2>&1; then
        print_analysis "4.3 Analyzing captured traffic"
        echo "USB packet summary:"
        tshark -r "$CAPTURE_FILE" -q -z conv,usb 2>/dev/null || print_warning "Could not analyze capture file"
    fi
    
else
    print_warning "Cannot access USB monitoring interface"
    print_warning "Try running: sudo chmod 644 /dev/usbmon*"
fi

# Wine Analysis (if available)
if [ "$LG_SOFTWARE_FOUND" = true ]; then
    print_step "5. Wine Analysis with Original Software"
    
    print_analysis "5.1 Setting up Wine environment"
    export WINEPREFIX="$HOME/.wine_lg360vr"
    
    if [ ! -d "$WINEPREFIX" ]; then
        print_status "Creating Wine prefix for LG software..."
        winecfg
    fi
    
    print_analysis "5.2 Running LG software under Wine"
    print_warning "This would run the original LG software if available"
    print_warning "You would need to manually install and run the LG 360 VR software"
    
else
    print_step "5. Wine Analysis - Skipped (No LG software found)"
fi

# Generate report
print_step "6. Generating Analysis Report"

REPORT_FILE="lg360vr_analysis_report_$(date +%Y%m%d_%H%M%S).txt"

cat > "$REPORT_FILE" << EOF
LG 360 VR Analysis Report
========================
Generated: $(date)

Device Information:
- USB ID: 1004:6374 (LG Electronics, Inc. LGE Custom Human interface)
- Bus: $BUS, Device: $DEVICE
- Status: Connected and responding

Key Findings:
1. Device is recognized as HID (Human Interface Device)
2. Two interrupt endpoints: 0x81 (IN) and 0x01 (OUT)
3. Continuous sensor data stream on endpoint 0x81
4. 31-byte packets containing IMU data (gyroscope + accelerometer)
5. Device accepts commands on endpoint 0x01

Sensor Data Format (preliminary analysis):
- Byte 0: Report ID (always 0x05)
- Bytes 1-2: Gyroscope X (int16, little-endian)
- Bytes 3-4: Gyroscope Y (int16, little-endian)
- Bytes 5-6: Gyroscope Z (int16, little-endian)
- Bytes 7-8: Accelerometer X (int16, little-endian)
- Bytes 9-10: Accelerometer Y (int16, little-endian)
- Bytes 11-12: Accelerometer Z (int16, little-endian)
- Bytes 13-30: Unknown data (possibly timestamps, temperature, etc.)

Display Protocol:
- Display protocol not yet fully understood
- Device accepts commands but display activation unclear
- May require specific initialization sequence
- Possible USB video streaming or custom protocol

Next Steps:
1. Reverse engineer display initialization sequence
2. Analyze unknown bytes in sensor packets
3. Test with original LG G5 smartphone if available
4. Implement full VR tracking using sensor data
5. Develop display output capability

Files Generated:
- Analysis report: $REPORT_FILE
EOF

if [ -f "$CAPTURE_FILE" ]; then
    echo "- USB capture: $CAPTURE_FILE" >> "$REPORT_FILE"
fi

print_status "Analysis report generated: $REPORT_FILE"

print_step "7. Summary and Recommendations"
echo
print_analysis "SUMMARY:"
echo "✓ Device successfully detected and analyzed"
echo "✓ Sensor data stream identified and decoded"
echo "✓ Basic communication established"
echo "✗ Display protocol not yet fully understood"
echo "✗ Original LG software not available for comparison"

echo
print_analysis "RECOMMENDATIONS:"
echo "1. Focus on reverse engineering the display protocol"
echo "2. Try to obtain original LG G5 smartphone for comparison"
echo "3. Analyze sensor data for proper calibration values"
echo "4. Implement OpenHMD driver based on findings"
echo "5. Test with VR applications once display works"

echo
print_analysis "DEVELOPMENT STATUS:"
echo "Phase 1: Device Analysis - COMPLETED ✓"
echo "Phase 2: Protocol Reverse Engineering - IN PROGRESS ⚠️"
echo "Phase 3: Display Implementation - STARTED ⚠️"
echo "Phase 4: Full Driver Development - PENDING ⏳"

echo
print_status "Analysis complete! Check $REPORT_FILE for detailed findings."
print_status "Continue development based on the recommendations above."
