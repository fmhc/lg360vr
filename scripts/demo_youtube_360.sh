#!/bin/bash

# Demo YouTube 360° Player for LG 360 VR
# Works without VR headset for testing and development

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
DEMO_PLAYER="$PROJECT_DIR/lg360vr_video_player_optimized"  # Use optimized player for demo

# Ensure PATH includes /usr/local/bin for latest yt-dlp
export PATH="/usr/local/bin:$PATH"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
NC='\033[0m' # No Color

print_status() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

print_banner() {
    echo -e "${CYAN}"
    echo "╔══════════════════════════════════════════════════════════════╗"
    echo "║              Demo LG 360 VR YouTube Player                  ║"
    echo "║         Works without VR headset for testing                ║"
    echo "╚══════════════════════════════════════════════════════════════╝"
    echo -e "${NC}"
}

# Check prerequisites
check_prerequisites() {
    print_status "Checking prerequisites..."
    
    # Check demo video player
    if [ ! -f "$DEMO_PLAYER" ]; then
        print_error "Demo video player not found: $DEMO_PLAYER"
        print_error "Please compile it first"
        exit 1
    fi
    
    # Check yt-dlp
    if ! command -v yt-dlp &> /dev/null; then
        print_error "yt-dlp not found. Installing..."
        sudo curl -L https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp -o /usr/local/bin/yt-dlp
        sudo chmod a+rx /usr/local/bin/yt-dlp
        print_success "yt-dlp installed"
    fi
    
    print_success "Prerequisites check passed"
}

# Check VR hardware status
check_vr_status() {
    print_status "Checking VR hardware status..."
    
    # Check for LG 360 VR
    if lsusb | grep "1004:6374" &> /dev/null; then
        print_success "LG 360 VR hardware detected - will use head tracking"
        VR_CONNECTED=1
    else
        print_warning "LG 360 VR hardware not detected"
        print_warning "Demo will run without head tracking"
        VR_CONNECTED=0
    fi
    
    # Check displays
    local display_count=$(xrandr | grep " connected" | wc -l)
    print_status "Detected $display_count display(s)"
    
    if [ $display_count -gt 1 ]; then
        print_success "Multiple displays detected - VR headset may be connected"
    else
        print_warning "Only one display detected - using laptop screen for demo"
    fi
}

# Download YouTube video
download_video() {
    local url="$1"
    local quality="${2:-1080p}"
    
    print_status "Downloading YouTube video..."
    print_status "URL: $url"
    print_status "Quality: $quality"
    
    # Create temp directory
    local temp_dir="/tmp/lg360vr_demo"
    mkdir -p "$temp_dir"
    
    # Get video info
    local video_info
    video_info=$(yt-dlp --dump-json "$url" 2>/dev/null)
    
    if [ $? -ne 0 ]; then
        print_error "Failed to get video information"
        return 1
    fi
    
    local title=$(echo "$video_info" | jq -r '.title // "Unknown"')
    local video_id=$(echo "$video_info" | jq -r '.id // "unknown"')
    local projection=$(echo "$video_info" | jq -r '.projection // "rectangular"')
    local duration=$(echo "$video_info" | jq -r '.duration // 0')
    
    print_success "Video: $title"
    print_success "Video ID: $video_id"
    print_success "Duration: $(($duration / 60))m $(($duration % 60))s"
    
    if [ "$projection" = "equirectangular" ]; then
        print_success "✓ True 360° video detected!"
    else
        print_warning "⚠ Not a true 360° video (projection: $projection)"
        print_warning "  Video will still play but without full 360° experience"
    fi
    
    # Download video
    local output_file="$temp_dir/demo_${video_id}.%(ext)s"
    
    yt-dlp \
        --format "bestvideo[height<=${quality%p}][ext=mp4]+bestaudio[ext=m4a]/best[height<=${quality%p}][ext=mp4]/best" \
        --output "$output_file" \
        --no-playlist \
        --progress \
        "$url"
    
    if [ $? -ne 0 ]; then
        print_error "Failed to download video"
        return 1
    fi
    
    # Find downloaded file
    local downloaded_file=$(find "$temp_dir" -name "demo_${video_id}.*" -type f | head -1)
    
    if [ ! -f "$downloaded_file" ]; then
        print_error "Downloaded file not found"
        return 1
    fi
    
    print_success "Video downloaded: $(basename "$downloaded_file")"
    print_success "File size: $(du -h "$downloaded_file" | cut -f1)"
    
    echo "$downloaded_file"
    return 0
}

# Play video in demo mode
play_video_demo() {
    local video_file="$1"
    
    print_status "Starting demo VR playback..."
    
    if [ $VR_CONNECTED -eq 1 ]; then
        print_success "VR headset detected - using head tracking"
        print_status "Video will display on available VR display"
    else
        print_warning "No VR headset - using mouse look simulation"
        print_status "Video will display on laptop screen for demo"
    fi
    
    echo ""
    echo -e "${BLUE}Demo Controls:${NC}"
    if [ $VR_CONNECTED -eq 1 ]; then
        echo "  • Move your head to look around"
    else
        echo "  • Use mouse to look around (if supported)"
    fi
    echo "  • SPACE - Pause/Resume"
    echo "  • ESC or Q - Quit"
    echo "  • F - Toggle fullscreen"
    echo ""
    
    if [ $VR_CONNECTED -eq 0 ]; then
        echo -e "${YELLOW}DEMO MODE: Running without VR headset${NC}"
        echo -e "${YELLOW}Connect LG 360 VR for full VR experience${NC}"
        echo ""
    fi
    
    read -p "Press Enter to start demo playback..." -r
    
    # Set display environment
    export DISPLAY=${DISPLAY:-:1}
    
    # Run the demo video player
    "$DEMO_PLAYER" "$video_file"
    local player_exit_code=$?
    
    echo ""
    if [ $player_exit_code -eq 0 ]; then
        print_success "Demo video playback completed successfully"
    else
        print_warning "Demo video player exited with code: $player_exit_code"
    fi
    
    return $player_exit_code
}

# Cleanup function
cleanup() {
    print_status "Cleaning up demo..."
    
    # Optional: cleanup video files
    if [ -n "$VIDEO_FILE" ] && [ -f "$VIDEO_FILE" ]; then
        echo ""
        read -p "Delete downloaded video file? [y/N]: " -n 1 -r
        echo
        if [[ $REPLY =~ ^[Yy]$ ]]; then
            rm -f "$VIDEO_FILE"
            print_success "Video file deleted"
        else
            print_status "Video file kept at: $VIDEO_FILE"
        fi
    fi
}

# Trap to ensure cleanup on exit
trap cleanup EXIT

# Main function
main() {
    if [ $# -lt 1 ]; then
        print_banner
        echo ""
        print_error "Usage: $0 <youtube_url> [quality]"
        echo ""
        echo "Examples:"
        echo "  $0 'https://www.youtube.com/watch?v=5rC9fz5LkkA'"
        echo "  $0 'https://www.youtube.com/watch?v=5rC9fz5LkkA' 720p"
        echo ""
        echo "Quality options: 2160p, 1440p, 1080p, 720p, 480p"
        echo ""
        echo "This demo version works with or without VR headset connected."
        echo "Connect LG 360 VR via USB-C for full VR experience."
        exit 1
    fi
    
    local youtube_url="$1"
    local quality="${2:-1080p}"
    
    print_banner
    
    # Check prerequisites
    check_prerequisites
    
    # Check VR hardware status
    check_vr_status
    
    # Download video
    VIDEO_FILE=$(download_video "$youtube_url" "$quality")
    if [ $? -ne 0 ]; then
        print_error "Video download failed"
        exit 1
    fi
    
    # Play video in demo mode
    play_video_demo "$VIDEO_FILE"
    
    print_success "Demo VR playback session completed"
    
    if [ $VR_CONNECTED -eq 0 ]; then
        echo ""
        print_status "To experience full VR:"
        print_status "1. Connect LG 360 VR via USB-C"
        print_status "2. Use ./scripts/safe_youtube_360.sh for safe VR playback"
    fi
}

# Check for required tools
for tool in jq; do
    if ! command -v $tool &> /dev/null; then
        print_status "Installing $tool..."
        sudo apt update && sudo apt install -y $tool
    fi
done

# Initialize variables
VR_CONNECTED=0
VIDEO_FILE=""

# Run main function
main "$@"
