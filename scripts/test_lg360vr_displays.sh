#!/bin/bash

# LG 360 VR Display Test Script
# Comprehensive test to get the displays working

echo "LG 360 VR Display Test"
echo "======================"

# Check if device is connected
echo "1. Checking device connection..."
if lsusb | grep -q "1004:6374"; then
    echo "✓ LG 360 VR detected via USB"
else
    echo "✗ LG 360 VR not found! Make sure it's connected via USB-C"
    exit 1
fi

# Activate the device
echo ""
echo "2. Activating LG 360 VR..."
if [ -f "./activate_lg360vr_display" ]; then
    sudo ./activate_lg360vr_display
else
    echo "✗ Display activator not found. Please compile it first."
    exit 1
fi

echo ""
echo "3. Checking for display detection..."
sleep 2
xrandr | grep -E "(connected|disconnected)" | head -5

echo ""
echo "4. Checking USB-C DisplayPort capability..."
# Check if USB-C supports DisplayPort Alt Mode
if lspci | grep -i display; then
    echo "✓ Display controllers found"
else
    echo "? Display controller check"
fi

echo ""
echo "5. Testing direct framebuffer access..."
# Try to find framebuffer devices
ls -la /dev/fb* 2>/dev/null || echo "No framebuffer devices found"

echo ""
echo "6. Checking for additional display devices..."
# Look for any new display devices
for device in /sys/class/drm/card*/status; do
    if [ -f "$device" ]; then
        card=$(basename $(dirname "$device"))
        status=$(cat "$device")
        echo "$card: $status"
    fi
done

echo ""
echo "7. Testing with different display modes..."

# Try to force detection of USB-C display
echo "Attempting to force USB-C display detection..."
sudo xrandr --auto 2>/dev/null || echo "Auto detection failed"

# Check for any new displays
echo ""
echo "Current display status:"
xrandr --query | grep -E "^[A-Z]" | head -10

echo ""
echo "8. Manual display configuration test..."
echo "If you see a new display above, try:"
echo "  xrandr --output <DISPLAY_NAME> --mode 1440x960 --right-of eDP-1"
echo ""
echo "Common LG 360 VR display names to try:"
echo "  - DP-1, DP-2, DP-3"
echo "  - HDMI-1, HDMI-2"
echo "  - USB-C-1, USB-C-2"

echo ""
echo "9. Alternative: Mirror display test..."
echo "If no separate display is detected, we'll mirror the main display"
echo "This should show content on both your screen and the headset"

# Create a test pattern that should be visible
echo ""
echo "10. Creating test pattern..."
if command -v feh >/dev/null 2>&1; then
    echo "Using feh to display test pattern..."
else
    echo "Installing feh for image display..."
    sudo apt install -y feh
fi

# Create a simple test image
cat > /tmp/lg360vr_test.ppm << 'EOF'
P3
1440 960
255
EOF

# Generate a test pattern (side-by-side for stereo)
python3 << 'EOF'
import sys

# Create a simple test pattern for LG 360 VR (1440x960, side-by-side stereo)
width, height = 1440, 960
eye_width = width // 2

print("P3")
print(f"{width} {height}")
print("255")

for y in range(height):
    for x in range(width):
        # Determine which eye (left or right)
        eye = 0 if x < eye_width else 1
        local_x = x % eye_width
        
        # Create different patterns for each eye
        if eye == 0:  # Left eye - red/green pattern
            r = int(255 * (local_x / eye_width))
            g = int(255 * (y / height))
            b = 50
        else:  # Right eye - blue/green pattern  
            r = 50
            g = int(255 * (y / height))
            b = int(255 * (local_x / eye_width))
        
        # Add some geometric patterns
        if (local_x // 50 + y // 50) % 2 == 0:
            r = min(255, r + 50)
            g = min(255, g + 50)
            b = min(255, b + 50)
        
        print(f"{r} {g} {b}")
EOF > /tmp/lg360vr_test.ppm

echo "✓ Test pattern created: /tmp/lg360vr_test.ppm"

echo ""
echo "11. Displaying test pattern..."
echo "This should show a colorful pattern on your screen."
echo "If the LG 360 VR displays are working, you should see the same pattern in the headset."
echo ""
echo "Left eye should show red/green patterns"
echo "Right eye should show blue/green patterns"
echo ""
echo "Press any key to display the test pattern..."
read -n 1

# Display the test pattern fullscreen
feh --fullscreen --auto-zoom /tmp/lg360vr_test.ppm &
FEH_PID=$!

echo ""
echo "Test pattern is now displayed!"
echo "Put on your LG 360 VR headset and check if you can see:"
echo "- Colorful geometric patterns"
echo "- Different colors in left eye (red/green) vs right eye (blue/green)"
echo ""
echo "Press any key to stop the test..."
read -n 1

# Kill the image viewer
kill $FEH_PID 2>/dev/null

echo ""
echo "12. Results and next steps..."
echo ""
echo "Did you see the test pattern in the LG 360 VR headset?"
echo "1. YES - Great! The displays are working. You can now run VR applications."
echo "2. NO - The displays may need additional configuration."
echo ""
echo "If you didn't see anything in the headset:"
echo "- Make sure the USB-C port supports DisplayPort Alt Mode"
echo "- Try different USB-C ports"
echo "- Check that the headset is properly seated"
echo "- Verify the headset displays are powered on"
echo ""
echo "Next steps:"
echo "- Run: ./play_youtube_360.sh 'YOUTUBE_URL' for 360° videos"
echo "- Run: ./lg360vr_demo for interactive head tracking demo"
echo ""
echo "Test completed!"
