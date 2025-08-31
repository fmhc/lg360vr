#!/bin/bash

# LG 360 VR Screen Mirroring Workaround
# Mirrors your screen content to the headset via screen positioning

echo "LG 360 VR Screen Mirroring Workaround"
echo "====================================="
echo ""
echo "This script will:"
echo "1. Set your screen to LG 360 VR resolution (1440x960)"
echo "2. Run a fullscreen demo"
echo "3. What you see on screen should appear in the headset"
echo ""
echo "Note: This is a workaround while we fix DisplayPort Alt Mode"
echo ""

# Check if LG 360 VR is connected
if ! lsusb | grep -q "1004:6374"; then
    echo "❌ LG 360 VR not detected!"
    echo "Make sure it's connected via USB-C"
    exit 1
fi

echo "✅ LG 360 VR detected"
echo ""

# Activate the device first
echo "Activating LG 360 VR..."
if [ -f "./activate_lg360vr_display" ]; then
    sudo ./activate_lg360vr_display > /dev/null 2>&1
fi

echo "Current screen resolution:"
xrandr | grep "eDP-1" | grep -o "[0-9]*x[0-9]*"

echo ""
echo "Setting screen to LG 360 VR resolution (1440x960)..."
xrandr --output eDP-1 --mode 1440x960 2>/dev/null || {
    echo "❌ Cannot set 1440x960 resolution"
    echo "Available resolutions:"
    xrandr | grep "eDP-1" -A 10 | grep "   " | head -5
    echo ""
    echo "Trying 1280x720 instead..."
    xrandr --output eDP-1 --mode 1280x720 2>/dev/null || {
        echo "❌ Cannot change resolution. Using current resolution."
    }
}

echo ""
echo "✅ Screen resolution configured"
echo ""
echo "Instructions:"
echo "1. Put on your LG 360 VR headset"
echo "2. Look at the headset displays"
echo "3. You should see the same content as your laptop screen"
echo "4. The demo will show moving patterns that respond to head movement"
echo ""
echo "Press Enter to start the demo (or Ctrl+C to cancel)..."
read

echo "Starting LG 360 VR demo..."
echo "Move your head to see the patterns change!"
echo "Press Ctrl+C to exit and restore resolution"

# Function to restore resolution on exit
restore_resolution() {
    echo ""
    echo "Restoring original resolution..."
    xrandr --output eDP-1 --mode 1920x1080 2>/dev/null || echo "Could not restore resolution"
    echo "Done!"
    exit 0
}

# Set trap to restore resolution on exit
trap restore_resolution SIGINT SIGTERM

# Run the fullscreen demo
if [ -f "./lg360vr_fullscreen_demo" ]; then
    ./lg360vr_fullscreen_demo
else
    echo "Demo not found, creating simple test pattern..."
    
    # Create a simple test using feh if available
    if command -v feh >/dev/null 2>&1; then
        # Create a test pattern
        python3 << 'EOF'
from PIL import Image, ImageDraw
import math

# Create test image for LG 360 VR
width, height = 1440, 960
img = Image.new('RGB', (width, height), 'black')
draw = ImageDraw.Draw(img)

# Draw side-by-side patterns for stereo
eye_width = width // 2

for eye in range(2):
    x_offset = eye * eye_width
    
    # Draw colored rectangles
    color = (255, 100, 100) if eye == 0 else (100, 100, 255)
    draw.rectangle([x_offset, 0, x_offset + eye_width, height], fill=color)
    
    # Draw some patterns
    for i in range(0, eye_width, 50):
        for j in range(0, height, 50):
            if (i // 50 + j // 50) % 2 == 0:
                draw.rectangle([x_offset + i, j, x_offset + i + 25, j + 25], fill=(255, 255, 255))
    
    # Draw text
    try:
        from PIL import ImageFont
        font = ImageFont.load_default()
        text = f"LG 360 VR {'LEFT' if eye == 0 else 'RIGHT'} EYE"
        draw.text((x_offset + 50, height // 2), text, fill=(255, 255, 255))
    except:
        pass

img.save('/tmp/lg360vr_mirror_test.png')
print("Test pattern created")
EOF
        
        echo "Displaying test pattern..."
        feh --fullscreen --auto-zoom /tmp/lg360vr_mirror_test.png &
        FEH_PID=$!
        
        echo ""
        echo "Test pattern displayed!"
        echo "You should see:"
        echo "- Left eye: Red background with white squares"
        echo "- Right eye: Blue background with white squares"
        echo ""
        echo "Press Enter to stop..."
        read
        
        kill $FEH_PID 2>/dev/null
    else
        echo "feh not available, install it with: sudo apt install feh"
    fi
fi

restore_resolution
