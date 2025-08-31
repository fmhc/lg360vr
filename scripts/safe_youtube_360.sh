#!/bin/bash

# Safe YouTube 360° Player for LG 360 VR
# Only displays on VR headset, protects laptop screen

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
SAFE_PLAYER="$PROJECT_DIR/lg360vr_video_player_safe"
DISPLAY_SCRIPT="$SCRIPT_DIR/safe_vr_display.sh"

# Ensure PATH includes /usr/local/bin for latest yt-dlp
export PATH="/usr/local/bin:$PATH"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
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
    echo -e "${BLUE}"
    echo "╔══════════════════════════════════════════════════════════════╗"
    echo "║              Safe LG 360 VR YouTube Player                  ║"
    echo "║          Protects your laptop screen from VR content        ║"
    echo "╚══════════════════════════════════════════════════════════════╝"
    echo -e "${NC}"
}

# Check prerequisites
check_prerequisites() {
    print_status "Checking prerequisites..."
    
    # Check safe video player
    if [ ! -f "$SAFE_PLAYER" ]; then
        print_error "Safe video player not found: $SAFE_PLAYER"
        print_error "Please compile it first: gcc -o lg360vr_video_player_safe lg360vr_video_player_safe.c ..."
        exit 1
    fi
    
    # Check display script
    if [ ! -f "$DISPLAY_SCRIPT" ]; then
        print_error "Display management script not found: $DISPLAY_SCRIPT"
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

# Safe VR display setup
setup_vr_display() {
    print_status "Setting up VR display safely..."
    
    # Backup current display configuration
    "$DISPLAY_SCRIPT" backup
    
    # Detect and configure VR display
    if ! "$DISPLAY_SCRIPT" setup; then
        print_error "VR display setup failed"
        print_error "Restoring original display configuration..."
        "$DISPLAY_SCRIPT" restore
        exit 1
    fi
    
    print_success "VR display configured safely"
}

# Restore display configuration
restore_display() {
    print_status "Restoring display configuration..."
    "$DISPLAY_SCRIPT" restore
    print_success "Display configuration restored"
}

# Download YouTube video
download_video() {
    local url="$1"
    local quality="${2:-1080p}"
    
    print_status "Downloading YouTube video..."
    print_status "URL: $url"
    print_status "Quality: $quality"
    
    # Create temp directory
    local temp_dir="/tmp/lg360vr_safe"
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
    
    print_success "Video: $title"
    print_success "Video ID: $video_id"
    
    if [ "$projection" = "equirectangular" ]; then
        print_success "✓ True 360° video detected!"
    else
        print_warning "⚠ Not a true 360° video (projection: $projection)"
        print_warning "  Video will still play but without full 360° experience"
    fi
    
    # Download video
    local output_file="$temp_dir/safe_${video_id}.%(ext)s"
    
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
    local downloaded_file=$(find "$temp_dir" -name "safe_${video_id}.*" -type f | head -1)
    
    if [ ! -f "$downloaded_file" ]; then
        print_error "Downloaded file not found"
        return 1
    fi
    
    print_success "Video downloaded: $(basename "$downloaded_file")"
    print_success "File size: $(du -h "$downloaded_file" | cut -f1)"
    
    echo "$downloaded_file"
    return 0
}

# Play video safely on VR headset
play_video_safe() {
    local video_file="$1"
    
    print_status "Starting safe VR playback..."
    print_status "Video will ONLY display on the VR headset"
    print_status "Your laptop screen is protected"
    
    echo ""
    echo -e "${BLUE}Controls:${NC}"
    echo "  • Move your head to look around (if headset connected)"
    echo "  • SPACE - Pause/Resume"
    echo "  • ESC or Q - Quit"
    echo ""
    echo -e "${YELLOW}IMPORTANT: The video will only appear on the VR headset!${NC}"
    echo -e "${YELLOW}Your laptop screen will remain normal.${NC}"
    echo ""
    
    read -p "Press Enter to start VR playback..." -r
    
    # Run the safe video player
    "$SAFE_PLAYER" "$video_file"
    local player_exit_code=$?
    
    echo ""
    if [ $player_exit_code -eq 0 ]; then
        print_success "VR video playback completed successfully"
    else
        print_warning "VR video player exited with code: $player_exit_code"
    fi
    
    return $player_exit_code
}

# Cleanup function
cleanup() {
    print_status "Cleaning up..."
    
    # Restore display configuration
    restore_display
    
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
        echo "This script ensures VR content ONLY displays on the headset,"
        echo "protecting your laptop screen from interference."
        exit 1
    fi
    
    local youtube_url="$1"
    local quality="${2:-1080p}"
    
    print_banner
    
    # Check prerequisites
    check_prerequisites
    
    # Setup VR display safely
    setup_vr_display
    
    # Download video
    VIDEO_FILE=$(download_video "$youtube_url" "$quality")
    if [ $? -ne 0 ]; then
        print_error "Video download failed"
        exit 1
    fi
    
    # Play video safely
    play_video_safe "$VIDEO_FILE"
    
    print_success "Safe VR playback session completed"
}

# Check for required tools
for tool in jq; do
    if ! command -v $tool &> /dev/null; then
        print_status "Installing $tool..."
        sudo apt update && sudo apt install -y $tool
    fi
done

# Run main function
main "$@"
