#!/bin/bash

# Quick test script for the optimized video player

echo "Testing LG 360 VR Optimized Video Player"
echo "========================================"

# Ensure DisplayPort is active
echo "Configuring display output..."
xrandr --output DP-1 --mode 1440x960 --right-of eDP-1 2>/dev/null || true

# Check if video file exists
VIDEO_FILE="/tmp/lg360vr_videos/lg360vr_5rC9fz5LkkA.mp4"
if [ ! -f "$VIDEO_FILE" ]; then
    echo "Error: Video file not found at $VIDEO_FILE"
    exit 1
fi

echo "Video file found: $(du -h "$VIDEO_FILE" | cut -f1)"
echo "Starting optimized video player..."
echo "Controls: SPACE=pause, ESC/Q=quit"
echo "Press Ctrl+C to stop if needed"

# Run the optimized player
DISPLAY=:1 ./lg360vr_video_player_optimized "$VIDEO_FILE"

echo "Video player finished."
