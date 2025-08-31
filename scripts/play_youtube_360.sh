#!/bin/bash

# LG 360 VR YouTube Player Script
# Easy way to play YouTube 360° videos on the LG 360 VR

if [ $# -eq 0 ]; then
    echo "LG 360 VR YouTube Player"
    echo "========================"
    echo "Usage: $0 <youtube_url>"
    echo ""
    echo "Examples:"
    echo "  $0 'https://www.youtube.com/watch?v=dQw4w9WgXcQ'"
    echo "  $0 'https://youtu.be/dQw4w9WgXcQ'"
    echo ""
    echo "Popular 360° YouTube channels:"
    echo "  - National Geographic VR"
    echo "  - Discovery VR"
    echo "  - Felix & Paul Studios"
    echo "  - Within"
    echo ""
    echo "Search for '360 video' on YouTube to find content!"
    exit 1
fi

URL="$1"

echo "LG 360 VR YouTube Player"
echo "========================"
echo "URL: $URL"
echo ""

# Check if LG 360 VR is connected
echo "Checking for LG 360 VR..."
if ! lsusb | grep -q "1004:6374"; then
    echo "WARNING: LG 360 VR not detected!"
    echo "Make sure the device is connected via USB-C"
    echo ""
fi

# Check if yt-dlp is available
if ! command -v yt-dlp &> /dev/null; then
    echo "ERROR: yt-dlp not found!"
    echo "Install it with: sudo apt install yt-dlp"
    exit 1
fi

# Use the latest yt-dlp version
export PATH="/usr/local/bin:$PATH"

# Check if the video player exists
if [ ! -f "./lg360vr_video_player" ]; then
    echo "ERROR: lg360vr_video_player not found!"
    echo "Make sure you've compiled it first."
    exit 1
fi

echo "Starting video player..."
echo "Move your head to look around in the 360° video!"
echo "Press Ctrl+C to exit"
echo ""

# Run the video player
./lg360vr_video_player "$URL"
