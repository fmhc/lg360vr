#!/bin/bash

# Comprehensive YouTube 360° Demo for LG 360 VR
# Interactive demo with multiple video options and performance monitoring

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
VIDEO_PLAYER="$PROJECT_DIR/lg360vr_video_player_optimized"

# Ensure PATH includes /usr/local/bin for latest yt-dlp
export PATH="/usr/local/bin:$PATH"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
MAGENTA='\033[0;35m'
NC='\033[0m' # No Color

print_banner() {
    clear
    echo -e "${CYAN}"
    echo "╔══════════════════════════════════════════════════════════════╗"
    echo "║                    LG 360 VR YouTube Demo                   ║"
    echo "║                  Optimized 360° Experience                  ║"
    echo "╚══════════════════════════════════════════════════════════════╝"
    echo -e "${NC}"
}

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

print_menu_item() {
    echo -e "${MAGENTA}$1)${NC} $2"
}

# Curated list of 360° YouTube videos
declare -A DEMO_VIDEOS
DEMO_VIDEOS[1]="https://www.youtube.com/watch?v=5rC9fz5LkkA|Rollei 360° Camera Test|Test video with good quality"
DEMO_VIDEOS[2]="https://www.youtube.com/watch?v=BzgxKUqWNT8|360° Nature Documentary|Beautiful nature scenes"
DEMO_VIDEOS[3]="https://www.youtube.com/watch?v=1La4QzGeaaQ|360° Space Experience|NASA space footage"
DEMO_VIDEOS[4]="https://www.youtube.com/watch?v=sLprVF6d7Ug|360° Underwater|Ocean exploration"
DEMO_VIDEOS[5]="https://www.youtube.com/watch?v=2OzlksZBTiA|360° City Tour|Urban exploration"

check_prerequisites() {
    print_status "Checking system prerequisites..."
    
    local errors=0
    
    # Check video player
    if [ ! -f "$VIDEO_PLAYER" ]; then
        print_error "Optimized video player not found: $VIDEO_PLAYER"
        ((errors++))
    else
        print_success "Video player found"
    fi
    
    # Check yt-dlp
    if ! command -v yt-dlp &> /dev/null; then
        print_error "yt-dlp not found. Installing..."
        sudo curl -L https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp -o /usr/local/bin/yt-dlp
        sudo chmod a+rx /usr/local/bin/yt-dlp
        print_success "yt-dlp installed"
    else
        print_success "yt-dlp available"
    fi
    
    # Check LG 360 VR hardware
    if lsusb | grep "1004:6374" &> /dev/null; then
        print_success "LG 360 VR hardware detected"
    else
        print_warning "LG 360 VR hardware not detected - demo will work without head tracking"
    fi
    
    # Check DisplayPort
    if xrandr | grep "DP-1 connected" &> /dev/null; then
        print_success "DisplayPort Alt Mode active"
    else
        print_warning "DisplayPort Alt Mode not active - configuring..."
        xrandr --output DP-1 --mode 1440x960 --right-of eDP-1 2>/dev/null || true
    fi
    
    if [ $errors -gt 0 ]; then
        print_error "Prerequisites check failed. Please fix the issues above."
        exit 1
    fi
    
    print_success "All prerequisites met!"
}

show_video_menu() {
    echo ""
    echo -e "${YELLOW}Select a 360° YouTube video to play:${NC}"
    echo ""
    
    for key in $(echo "${!DEMO_VIDEOS[@]}" | tr ' ' '\n' | sort -n); do
        IFS='|' read -r url title description <<< "${DEMO_VIDEOS[$key]}"
        print_menu_item "$key" "$title - $description"
    done
    
    echo ""
    print_menu_item "c" "Enter custom YouTube URL"
    print_menu_item "b" "Run performance benchmark"
    print_menu_item "q" "Quit"
    echo ""
}

get_video_info() {
    local url="$1"
    
    print_status "Getting video information..."
    
    local video_info
    video_info=$(yt-dlp --dump-json "$url" 2>/dev/null)
    
    if [ $? -ne 0 ]; then
        print_error "Failed to get video information"
        return 1
    fi
    
    local title=$(echo "$video_info" | jq -r '.title // "Unknown"')
    local duration=$(echo "$video_info" | jq -r '.duration // 0')
    local view_count=$(echo "$video_info" | jq -r '.view_count // 0')
    local projection=$(echo "$video_info" | jq -r '.projection // "rectangular"')
    
    echo ""
    print_success "Video: $title"
    print_success "Duration: $(($duration / 60))m $(($duration % 60))s"
    print_success "Views: $(numfmt --to=si $view_count 2>/dev/null || echo $view_count)"
    
    if [ "$projection" = "equirectangular" ]; then
        print_success "✓ True 360° video detected!"
    else
        print_warning "⚠ Not a true 360° video (projection: $projection)"
        print_warning "  Video will still play but without full 360° experience"
    fi
    
    return 0
}

play_video() {
    local url="$1"
    local quality="${2:-1080p}"
    
    # Create temp directory
    local temp_dir="/tmp/lg360vr_demo"
    mkdir -p "$temp_dir"
    
    print_status "Downloading video (Quality: $quality)..."
    
    # Download with progress
    local video_id=$(echo "$url" | grep -oP '(?<=v=)[^&]*' || echo "unknown")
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
    
    # Configure display
    print_status "Configuring VR display..."
    export DISPLAY=${DISPLAY:-:1}
    xrandr --output DP-1 --mode 1440x960 --right-of eDP-1 2>/dev/null || true
    
    echo ""
    print_status "Starting VR playback..."
    echo -e "${CYAN}Controls:${NC}"
    echo "  • Move your head to look around (if headset connected)"
    echo "  • SPACE - Pause/Resume"
    echo "  • ESC or Q - Quit"
    echo "  • F - Toggle fullscreen"
    echo ""
    
    # Start performance monitoring in background
    (
        sleep 2
        while pgrep -f "lg360vr_video_player_optimized" > /dev/null; do
            local cpu_usage=$(ps -p $(pgrep -f "lg360vr_video_player_optimized") -o %cpu --no-headers 2>/dev/null | head -1 | xargs)
            local mem_usage=$(ps -p $(pgrep -f "lg360vr_video_player_optimized") -o %mem --no-headers 2>/dev/null | head -1 | xargs)
            if [ -n "$cpu_usage" ] && [ -n "$mem_usage" ]; then
                echo -e "\r${BLUE}Performance: CPU ${cpu_usage}% | Memory ${mem_usage}%${NC}" >&2
            fi
            sleep 5
        done
    ) &
    local monitor_pid=$!
    
    # Play video
    "$VIDEO_PLAYER" "$downloaded_file"
    local player_exit_code=$?
    
    # Stop performance monitoring
    kill $monitor_pid 2>/dev/null || true
    
    echo ""
    if [ $player_exit_code -eq 0 ]; then
        print_success "Video playback completed successfully"
    else
        print_warning "Video player exited with code: $player_exit_code"
    fi
    
    # Cleanup option
    echo ""
    read -p "Delete downloaded video file? [y/N]: " -n 1 -r
    echo
    if [[ $REPLY =~ ^[Yy]$ ]]; then
        rm -f "$downloaded_file"
        print_success "Video file deleted"
    else
        print_status "Video file kept at: $downloaded_file"
    fi
    
    return 0
}

run_benchmark() {
    print_status "Running VR performance benchmark..."
    
    if [ -f "$PROJECT_DIR/scripts/benchmark_vr_performance.sh" ]; then
        "$PROJECT_DIR/scripts/benchmark_vr_performance.sh"
    else
        print_error "Benchmark script not found"
    fi
    
    echo ""
    read -p "Press Enter to continue..." -r
}

select_quality() {
    echo ""
    echo -e "${YELLOW}Select video quality:${NC}"
    echo ""
    print_menu_item "1" "2160p (4K) - Best quality, requires powerful hardware"
    print_menu_item "2" "1440p (2K) - High quality, good for VR"
    print_menu_item "3" "1080p (FHD) - Good quality, recommended"
    print_menu_item "4" "720p (HD) - Lower quality, better performance"
    print_menu_item "5" "480p (SD) - Lowest quality, best performance"
    echo ""
    
    while true; do
        read -p "Enter choice (1-5) [default: 3]: " quality_choice
        quality_choice=${quality_choice:-3}
        
        case $quality_choice in
            1) echo "2160p"; return ;;
            2) echo "1440p"; return ;;
            3) echo "1080p"; return ;;
            4) echo "720p"; return ;;
            5) echo "480p"; return ;;
            *) print_error "Invalid choice. Please enter 1-5." ;;
        esac
    done
}

main_loop() {
    while true; do
        print_banner
        check_prerequisites
        show_video_menu
        
        read -p "Enter your choice: " choice
        
        case $choice in
            [1-5])
                if [ -n "${DEMO_VIDEOS[$choice]}" ]; then
                    IFS='|' read -r url title description <<< "${DEMO_VIDEOS[$choice]}"
                    
                    echo ""
                    print_status "Selected: $title"
                    print_status "Description: $description"
                    
                    if get_video_info "$url"; then
                        local quality=$(select_quality)
                        play_video "$url" "$quality"
                    fi
                else
                    print_error "Invalid video selection"
                fi
                ;;
            c|C)
                echo ""
                read -p "Enter YouTube URL: " custom_url
                if [ -n "$custom_url" ]; then
                    if get_video_info "$custom_url"; then
                        local quality=$(select_quality)
                        play_video "$custom_url" "$quality"
                    fi
                else
                    print_error "No URL provided"
                fi
                ;;
            b|B)
                run_benchmark
                ;;
            q|Q)
                print_success "Thanks for using LG 360 VR YouTube Demo!"
                exit 0
                ;;
            *)
                print_error "Invalid choice. Please try again."
                sleep 2
                ;;
        esac
        
        echo ""
        read -p "Press Enter to return to main menu..." -r
    done
}

# Check for required tools
for tool in jq numfmt bc; do
    if ! command -v $tool &> /dev/null; then
        print_status "Installing $tool..."
        sudo apt update && sudo apt install -y $tool
    fi
done

# Start the demo
main_loop
