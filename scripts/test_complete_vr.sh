#!/bin/bash

# Complete VR Test - Activate headset and test video playback

echo "Complete LG 360 VR Test"
echo "======================="

# Step 1: Activate the VR headset
echo "Step 1: Activating LG 360 VR headset..."
./activate_lg360vr_display

echo ""
echo "Step 2: Configuring display..."
xrandr --output DP-2 --mode 1440x960 --right-of eDP-1

echo ""
echo "Step 3: Testing simple color display..."
echo "You should see a CYAN screen on the VR headset for 5 seconds"
timeout 5s ./test_vr_windowed &
WINDOW_PID=$!

# Wait for window to appear
sleep 1

# Step 4: Test if mouse cursor extends to VR display
echo ""
echo "Step 4: Move your mouse to the far right of your laptop screen"
echo "Does the cursor appear on the VR headset? (This confirms extended display)"
read -p "Press Enter when you've tested the mouse cursor..."

# Kill the test window
kill $WINDOW_PID 2>/dev/null || true
wait $WINDOW_PID 2>/dev/null || true

echo ""
echo "Step 5: Testing video playback..."
echo "Playing 360° video for 15 seconds..."
echo "You should see the 360° video on the VR headset"
echo "Move your head to test head tracking"

timeout 15s ./lg360vr_video_player_working /tmp/lg360vr_videos/lg360vr_5rC9fz5LkkA.mp4

echo ""
echo "Test completed!"
echo ""
echo "Results:"
echo "- If you saw the cyan screen on VR headset: Display targeting works"
echo "- If mouse cursor extends to VR: Extended display works"  
echo "- If you saw 360° video on VR headset: Video player works"
echo ""
echo "If any of these failed, the VR headset may need different activation"
