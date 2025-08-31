#!/bin/bash

# VR Performance Benchmark Script for LG 360 VR
# Tests various aspects of the VR video playback system

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

print_header() {
    echo -e "${BLUE}========================================${NC}"
    echo -e "${BLUE} LG 360 VR Performance Benchmark${NC}"
    echo -e "${BLUE}========================================${NC}"
}

print_section() {
    echo -e "\n${YELLOW}$1${NC}"
    echo "----------------------------------------"
}

print_result() {
    echo -e "${GREEN}✓${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}⚠${NC} $1"
}

print_error() {
    echo -e "${RED}✗${NC} $1"
}

check_system_performance() {
    print_section "System Performance Check"
    
    # CPU info
    CPU_MODEL=$(lscpu | grep "Model name" | cut -d: -f2 | xargs)
    CPU_CORES=$(nproc)
    print_result "CPU: $CPU_MODEL ($CPU_CORES cores)"
    
    # Memory info
    MEM_TOTAL=$(free -h | grep "Mem:" | awk '{print $2}')
    MEM_AVAIL=$(free -h | grep "Mem:" | awk '{print $7}')
    print_result "Memory: $MEM_AVAIL available of $MEM_TOTAL total"
    
    # GPU info
    if command -v nvidia-smi &> /dev/null; then
        GPU_INFO=$(nvidia-smi --query-gpu=name --format=csv,noheader,nounits | head -1)
        print_result "GPU: $GPU_INFO (NVIDIA)"
    elif lspci | grep -i "vga\|3d\|display" | grep -i intel &> /dev/null; then
        GPU_INFO=$(lspci | grep -i "vga\|3d\|display" | head -1 | cut -d: -f3 | xargs)
        print_result "GPU: $GPU_INFO"
    else
        print_warning "GPU information not available"
    fi
    
    # OpenGL info
    if command -v glxinfo &> /dev/null; then
        GL_VERSION=$(glxinfo | grep "OpenGL version" | cut -d: -f2 | xargs)
        GL_RENDERER=$(glxinfo | grep "OpenGL renderer" | cut -d: -f2 | xargs)
        print_result "OpenGL: $GL_VERSION"
        print_result "Renderer: $GL_RENDERER"
    else
        print_warning "OpenGL info not available (install mesa-utils)"
    fi
}

check_vr_hardware() {
    print_section "VR Hardware Detection"
    
    # Check for LG 360 VR
    if lsusb | grep "1004:6374" &> /dev/null; then
        print_result "LG 360 VR detected (USB ID: 1004:6374)"
    else
        print_error "LG 360 VR not detected"
    fi
    
    # Check OpenHMD
    if [ -f "$PROJECT_DIR/test_lg360vr_full" ]; then
        print_result "OpenHMD test program available"
        
        # Run quick OpenHMD test
        timeout 3s "$PROJECT_DIR/test_lg360vr_full" 2>/dev/null | head -5 || true
    else
        print_warning "OpenHMD test program not found"
    fi
    
    # Check DisplayPort connection
    if xrandr | grep "DP-1 connected" &> /dev/null; then
        DP_MODE=$(xrandr | grep "DP-1" | grep -o "[0-9]*x[0-9]*")
        print_result "DisplayPort Alt Mode active: $DP_MODE"
    else
        print_warning "DisplayPort Alt Mode not detected"
    fi
}

check_video_capabilities() {
    print_section "Video Decoding Capabilities"
    
    # Check FFmpeg
    if command -v ffmpeg &> /dev/null; then
        FFMPEG_VERSION=$(ffmpeg -version | head -1 | cut -d' ' -f3)
        print_result "FFmpeg version: $FFMPEG_VERSION"
        
        # Check hardware acceleration
        if ffmpeg -hwaccels 2>/dev/null | grep -q "vaapi\|nvdec\|qsv"; then
            HW_ACCELS=$(ffmpeg -hwaccels 2>/dev/null | tail -n +2 | tr '\n' ' ')
            print_result "Hardware acceleration: $HW_ACCELS"
        else
            print_warning "No hardware acceleration detected"
        fi
    else
        print_error "FFmpeg not found"
    fi
    
    # Check video codecs
    if command -v ffmpeg &> /dev/null; then
        if ffmpeg -codecs 2>/dev/null | grep -q "h264"; then
            print_result "H.264 codec available"
        fi
        if ffmpeg -codecs 2>/dev/null | grep -q "hevc"; then
            print_result "H.265/HEVC codec available"
        fi
        if ffmpeg -codecs 2>/dev/null | grep -q "vp9"; then
            print_result "VP9 codec available"
        fi
    fi
}

benchmark_video_performance() {
    print_section "Video Performance Benchmark"
    
    # Test video file
    TEST_VIDEO="/tmp/lg360vr_videos/lg360vr_5rC9fz5LkkA.mp4"
    
    if [ ! -f "$TEST_VIDEO" ]; then
        print_warning "Test video not found, skipping performance test"
        return
    fi
    
    print_result "Test video: $(basename "$TEST_VIDEO") ($(du -h "$TEST_VIDEO" | cut -f1))"
    
    # Get video info
    if command -v ffprobe &> /dev/null; then
        VIDEO_INFO=$(ffprobe -v quiet -print_format json -show_format -show_streams "$TEST_VIDEO" 2>/dev/null)
        
        if [ $? -eq 0 ]; then
            RESOLUTION=$(echo "$VIDEO_INFO" | jq -r '.streams[0] | "\(.width)x\(.height)"' 2>/dev/null || echo "Unknown")
            CODEC=$(echo "$VIDEO_INFO" | jq -r '.streams[0].codec_name' 2>/dev/null || echo "Unknown")
            BITRATE=$(echo "$VIDEO_INFO" | jq -r '.format.bit_rate' 2>/dev/null || echo "Unknown")
            DURATION=$(echo "$VIDEO_INFO" | jq -r '.format.duration' 2>/dev/null || echo "Unknown")
            
            print_result "Resolution: $RESOLUTION"
            print_result "Codec: $CODEC"
            print_result "Bitrate: $BITRATE bps"
            print_result "Duration: $DURATION seconds"
        fi
    fi
    
    # Test decoding performance
    print_result "Testing video decoding performance..."
    
    DECODE_START=$(date +%s.%N)
    timeout 10s ffmpeg -i "$TEST_VIDEO" -f null - -v quiet 2>/dev/null || true
    DECODE_END=$(date +%s.%N)
    
    DECODE_TIME=$(echo "$DECODE_END - $DECODE_START" | bc -l 2>/dev/null || echo "0")
    if [ $(echo "$DECODE_TIME > 0" | bc -l 2>/dev/null || echo "0") -eq 1 ]; then
        print_result "Decode test completed in ${DECODE_TIME}s"
    fi
}

run_performance_test() {
    print_section "VR Player Performance Test"
    
    if [ ! -f "$PROJECT_DIR/lg360vr_video_player_optimized" ]; then
        print_error "Optimized video player not found"
        return
    fi
    
    print_result "Optimized video player available"
    
    # Test with short duration
    TEST_VIDEO="/tmp/lg360vr_videos/lg360vr_5rC9fz5LkkA.mp4"
    
    if [ -f "$TEST_VIDEO" ]; then
        print_result "Running 5-second performance test..."
        
        # Run player for 5 seconds and capture output
        timeout 5s "$PROJECT_DIR/lg360vr_video_player_optimized" "$TEST_VIDEO" 2>&1 | head -20 || true
        
        print_result "Performance test completed"
    else
        print_warning "Test video not available for performance test"
    fi
}

generate_report() {
    print_section "Performance Report Summary"
    
    echo "System ready for VR video playback:"
    
    # Check critical components
    SCORE=0
    TOTAL=6
    
    if lsusb | grep "1004:6374" &> /dev/null; then
        print_result "✓ LG 360 VR hardware detected"
        ((SCORE++))
    else
        print_error "✗ LG 360 VR hardware not detected"
    fi
    
    if xrandr | grep "DP-1 connected" &> /dev/null; then
        print_result "✓ DisplayPort Alt Mode active"
        ((SCORE++))
    else
        print_warning "⚠ DisplayPort Alt Mode not active"
    fi
    
    if [ -f "$PROJECT_DIR/lg360vr_video_player_optimized" ]; then
        print_result "✓ Optimized video player available"
        ((SCORE++))
    else
        print_error "✗ Optimized video player not found"
    fi
    
    if command -v ffmpeg &> /dev/null; then
        print_result "✓ FFmpeg available for video decoding"
        ((SCORE++))
    else
        print_error "✗ FFmpeg not available"
    fi
    
    if [ -f "$PROJECT_DIR/test_lg360vr_full" ]; then
        print_result "✓ OpenHMD integration available"
        ((SCORE++))
    else
        print_warning "⚠ OpenHMD test not available"
    fi
    
    if command -v yt-dlp &> /dev/null; then
        print_result "✓ YouTube video download capability"
        ((SCORE++))
    else
        print_warning "⚠ yt-dlp not available for YouTube videos"
    fi
    
    echo ""
    echo -e "Overall readiness: ${GREEN}$SCORE/$TOTAL${NC} components ready"
    
    if [ $SCORE -ge 4 ]; then
        print_result "System is ready for VR video playback!"
    elif [ $SCORE -ge 2 ]; then
        print_warning "System partially ready - some optimizations needed"
    else
        print_error "System needs significant setup for VR playback"
    fi
}

# Main execution
main() {
    print_header
    
    check_system_performance
    check_vr_hardware
    check_video_capabilities
    benchmark_video_performance
    run_performance_test
    generate_report
    
    echo ""
    echo -e "${BLUE}Benchmark completed!${NC}"
    echo "Use './scripts/play_youtube_360.sh <url>' to play YouTube 360° videos"
    echo "Use './lg360vr_video_player_optimized <file>' for local video files"
}

# Check for required tools
if ! command -v bc &> /dev/null; then
    echo "Installing bc for calculations..."
    sudo apt update && sudo apt install -y bc
fi

if ! command -v jq &> /dev/null; then
    echo "Installing jq for JSON parsing..."
    sudo apt update && sudo apt install -y jq
fi

main "$@"
