#!/bin/bash

# LG 360 VR DisplayPort Alt Mode Activator
# Forces DisplayPort Alt Mode detection and configuration

echo "LG 360 VR DisplayPort Alt Mode Activator"
echo "========================================"

# Check if running as root
if [ "$EUID" -ne 0 ]; then
    echo "This script needs root privileges. Running with sudo..."
    exec sudo "$0" "$@"
fi

echo "1. Current DisplayPort status:"
for dp in /sys/class/drm/card*-DP-*; do
    if [ -f "$dp/status" ]; then
        echo "  $(basename $dp): $(cat $dp/status)"
    fi
done

echo ""
echo "2. Checking USB-C Type-C ports:"
for port in /sys/class/typec/port*; do
    if [ -d "$port" ]; then
        echo "  $(basename $port):"
        echo "    Data role: $(cat $port/data_role 2>/dev/null || echo 'N/A')"
        echo "    Power role: $(cat $port/power_role 2>/dev/null || echo 'N/A')"
    fi
done

echo ""
echo "3. Activating LG 360 VR device first..."
if [ -f "./activate_lg360vr_display" ]; then
    ./activate_lg360vr_display
else
    echo "Warning: LG 360 VR activator not found"
fi

echo ""
echo "4. Forcing DisplayPort detection..."

# Try to force detection on all DisplayPort outputs
for dp in /sys/class/drm/card*-DP-*; do
    if [ -f "$dp/status" ]; then
        dp_name=$(basename $dp)
        echo "  Forcing detection on $dp_name..."
        
        # Force detection by writing to the detect file
        if [ -f "$dp/detect" ]; then
            echo 1 > "$dp/detect" 2>/dev/null || echo "    Failed to force detect"
        fi
        
        # Try to enable the output
        if [ -f "$dp/enabled" ]; then
            echo enabled > "$dp/enabled" 2>/dev/null || echo "    Failed to enable"
        fi
        
        # Check new status
        new_status=$(cat "$dp/status" 2>/dev/null || echo "unknown")
        echo "    New status: $new_status"
    fi
done

echo ""
echo "5. Reloading DisplayPort drivers..."
modprobe -r typec_displayport 2>/dev/null
modprobe typec_displayport 2>/dev/null
echo "  DisplayPort drivers reloaded"

echo ""
echo "6. Triggering USB-C port reconfiguration..."
for port in /sys/class/typec/port*; do
    if [ -d "$port" ] && [ -f "$port/uevent" ]; then
        echo change > "$port/uevent" 2>/dev/null || echo "  Failed to trigger $port"
    fi
done

echo ""
echo "7. Waiting for detection..."
sleep 3

echo ""
echo "8. Checking updated DisplayPort status:"
for dp in /sys/class/drm/card*-DP-*; do
    if [ -f "$dp/status" ]; then
        status=$(cat "$dp/status")
        echo "  $(basename $dp): $status"
        
        if [ "$status" = "connected" ]; then
            echo "    *** CONNECTED! ***"
            
            # Get available modes
            if [ -f "$dp/modes" ]; then
                echo "    Available modes:"
                cat "$dp/modes" | head -5 | sed 's/^/      /'
            fi
        fi
    fi
done

echo ""
echo "9. Running xrandr to check for new displays..."
xrandr --query | grep -E "^[A-Z].*connected"

echo ""
echo "10. Attempting to configure LG 360 VR display..."

# Look for any newly connected DisplayPort
for dp_output in DP-1 DP-2 DP-3 DP-4 DP-5 DP-6; do
    if xrandr | grep -q "$dp_output connected"; then
        echo "Found connected DisplayPort: $dp_output"
        echo "Attempting to configure for LG 360 VR (1440x960)..."
        
        # Try to set the LG 360 VR resolution
        xrandr --output $dp_output --mode 1440x960 --right-of eDP-1 2>/dev/null && {
            echo "Successfully configured $dp_output for LG 360 VR!"
            echo ""
            echo "The LG 360 VR should now be working as a display."
            echo "Try running: ./lg360vr_fullscreen_demo"
            exit 0
        } || {
            echo "Failed to set 1440x960 mode, trying other resolutions..."
            
            # Try other common resolutions
            for res in 1920x1080 1280x720 1024x768; do
                xrandr --output $dp_output --mode $res --right-of eDP-1 2>/dev/null && {
                    echo "Configured $dp_output with $res resolution"
                    echo "You may need to adjust the resolution for optimal LG 360 VR display"
                    exit 0
                }
            done
        }
    fi
done

echo ""
echo "11. Alternative: Manual DisplayPort configuration"
echo "If no DisplayPort was automatically detected, try:"
echo ""
echo "a) Check your USB-C port supports DisplayPort Alt Mode:"
echo "   - Look for a DisplayPort symbol next to the USB-C port"
echo "   - Try different USB-C ports on your laptop"
echo ""
echo "b) Force DisplayPort detection manually:"
echo "   sudo xrandr --output DP-1 --auto"
echo "   sudo xrandr --output DP-2 --auto"
echo "   sudo xrandr --output DP-3 --auto"
echo ""
echo "c) Check if the LG 360 VR appears in xrandr:"
echo "   xrandr --listproviders"
echo "   xrandr --verbose"
echo ""
echo "d) Try connecting to different graphics card outputs:"
echo "   # Intel graphics (card1)"
echo "   sudo xrandr --setprovideroutputsource 1 0"
echo "   # NVIDIA graphics (card2)"  
echo "   sudo xrandr --setprovideroutputsource 2 0"

echo ""
echo "12. Hardware troubleshooting:"
echo "- Ensure the USB-C cable supports DisplayPort Alt Mode"
echo "- Try a different USB-C cable if available"
echo "- Check that the LG 360 VR is properly seated and powered"
echo "- Some laptops require BIOS settings for USB-C DisplayPort"

echo ""
echo "DisplayPort Alt Mode activation completed."
echo "Check the output above for any connected DisplayPort devices."
