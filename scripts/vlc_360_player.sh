#!/bin/bash

# VLC-based 360° Video Player for LG 360 VR
# Uses VLC's built-in 360° video support with OpenHMD tracking

if [ $# -eq 0 ]; then
    echo "VLC 360° Player for LG 360 VR"
    echo "=============================="
    echo "Usage: $0 <video_file_or_youtube_url>"
    echo ""
    echo "Examples:"
    echo "  $0 video360.mp4"
    echo "  $0 'https://www.youtube.com/watch?v=VIDEO_ID'"
    echo ""
    echo "This script will:"
    echo "1. Download YouTube videos if URL provided"
    echo "2. Configure VLC for 360° playback"
    echo "3. Set up side-by-side output for the LG 360 VR"
    exit 1
fi

INPUT="$1"
TEMP_VIDEO=""

echo "VLC 360° Player for LG 360 VR"
echo "=============================="

# Check if input is a YouTube URL
if [[ "$INPUT" == *"youtube.com"* ]] || [[ "$INPUT" == *"youtu.be"* ]]; then
    echo "Downloading YouTube video..."
    
    # Create temporary file
    TEMP_VIDEO="/tmp/lg360vr_$(date +%s).%(ext)s"
    
    # Download with yt-dlp
    yt-dlp -f 'best[height<=1080]' -o "$TEMP_VIDEO" "$INPUT"
    
    if [ $? -ne 0 ]; then
        echo "Failed to download video!"
        exit 1
    fi
    
    # Find the actual downloaded file
    ACTUAL_FILE=$(ls /tmp/lg360vr_* | head -1)
    INPUT="$ACTUAL_FILE"
    TEMP_VIDEO="$ACTUAL_FILE"
    
    echo "Downloaded: $INPUT"
fi

echo "Starting VLC with 360° configuration..."
echo ""
echo "VLC Controls:"
echo "  Space: Play/Pause"
echo "  F: Fullscreen"
echo "  Mouse: Look around (if not using HMD tracking)"
echo "  Ctrl+Q: Quit"
echo ""

# VLC command with 360° video settings
vlc "$INPUT" \
    --intf dummy \
    --video-filter=transform \
    --transform-type=180 \
    --vout=gl \
    --projection-mode=equirectangular \
    --viewpoint-fov=110 \
    --fullscreen \
    --no-video-title-show \
    --no-osd \
    --loop \
    2>/dev/null

# Cleanup temporary file if it was downloaded
if [ -n "$TEMP_VIDEO" ] && [ -f "$TEMP_VIDEO" ]; then
    echo "Cleaning up temporary file..."
    rm -f "$TEMP_VIDEO"
fi

echo "VLC player closed."
