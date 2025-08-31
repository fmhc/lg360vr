#!/bin/bash

# Safe VR Display Management for LG 360 VR
# Ensures VR content only runs on the headset display, not laptop screen

set -e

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

# Backup current display configuration
backup_display_config() {
    print_status "Backing up current display configuration..."
    xrandr --verbose > /tmp/lg360vr_display_backup.txt
    print_success "Display config backed up to /tmp/lg360vr_display_backup.txt"
}

# Restore display configuration
restore_display_config() {
    print_status "Restoring display configuration..."
    
    # Reset all displays to auto configuration
    xrandr --auto
    
    # Disable any additional displays that might have been enabled
    for output in $(xrandr | grep " connected" | grep -v "primary" | awk '{print $1}'); do
        if [ "$output" != "eDP-1" ] && [ "$output" != "HDMI-1" ]; then
            xrandr --output "$output" --off 2>/dev/null || true
        fi
    done
    
    print_success "Display configuration restored"
}

# Detect VR headset display
detect_vr_display() {
    print_status "Detecting VR headset display..."
    
    # Check for LG 360 VR hardware first
    if ! lsusb | grep "1004:6374" &> /dev/null; then
        print_warning "LG 360 VR hardware not detected via USB"
        print_warning "Available USB devices:"
        lsusb | grep -E "(1004:|LG)" || print_warning "No LG devices found"
        print_warning "Please connect the LG 360 VR headset via USB-C"
        
        # Check if we should continue in demo mode
        if [ "${DEMO_MODE:-0}" = "1" ]; then
            print_warning "Continuing in demo mode without VR hardware"
        else
            return 1
        fi
    else
        print_success "LG 360 VR hardware detected"
    fi
    
    # Look for DisplayPort connection
    local vr_display=""
    local vr_mode=""
    
    # Check various DisplayPort outputs
    for dp_output in DP-1 DP-2 DP-3 DP-1-1 DP-1-2 DP-2-1 DP-2-2; do
        if xrandr | grep "^${dp_output} connected" &> /dev/null; then
            print_status "Found connected DisplayPort: $dp_output"
            
            # Get the current mode or first available mode
            local current_mode=$(xrandr | grep "^${dp_output} connected" | grep -o '[0-9]*x[0-9]*+[0-9]*+[0-9]*' | cut -d'+' -f1)
            
            if [ -n "$current_mode" ]; then
                vr_display="$dp_output"
                vr_mode="$current_mode"
                print_status "Using current mode: $vr_mode"
                break
            else
                # Check available modes for VR-like resolutions
                local available_modes=$(xrandr | grep -A 20 "^${dp_output} connected" | grep -E "1440x960|1920x960|2880x1700" | head -1)
                if [ -n "$available_modes" ]; then
                    vr_display="$dp_output"
                    vr_mode=$(echo "$available_modes" | awk '{print $1}')
                    print_status "Found VR resolution: $vr_mode"
                    break
                fi
            fi
        fi
    done
    
    if [ -z "$vr_display" ]; then
        print_warning "VR headset display not detected"
        print_warning "Available displays:"
        xrandr | grep " connected" | while read line; do
            echo "  $line"
        done
        
        # In demo mode, use the primary display as fallback
        if [ "${DEMO_MODE:-0}" = "1" ]; then
            print_warning "Demo mode: Using primary display as fallback"
            vr_display=$(xrandr | grep " connected primary" | awk '{print $1}')
            if [ -z "$vr_display" ]; then
                vr_display="eDP-1"  # Default laptop display
            fi
            vr_mode="1920x1080"  # Default resolution
            print_warning "Demo display: $vr_display with mode $vr_mode"
        else
            print_error "Make sure the LG 360 VR is connected via USB-C with DisplayPort Alt Mode"
            return 1
        fi
    fi
    
    print_success "VR display detected: $vr_display with mode $vr_mode"
    echo "$vr_display:$vr_mode"
    return 0
}

# Configure VR display safely
configure_vr_display() {
    local vr_info="$1"
    IFS=':' read -r vr_display vr_mode <<< "$vr_info"
    
    print_status "Configuring VR display: $vr_display at $vr_mode"
    
    # First, ensure the primary display (laptop screen) stays as primary
    local primary_display=$(xrandr | grep " connected primary" | awk '{print $1}')
    if [ -z "$primary_display" ]; then
        primary_display="eDP-1"  # Default laptop display
    fi
    
    print_status "Primary display: $primary_display"
    
    # Configure VR display as secondary, positioned to the right
    xrandr --output "$vr_display" --mode "$vr_mode" --right-of "$primary_display"
    
    if [ $? -eq 0 ]; then
        print_success "VR display configured successfully"
        
        # Verify configuration
        if xrandr | grep "^${vr_display} connected.*${vr_mode}" &> /dev/null; then
            print_success "VR display verification passed"
            echo "$vr_display"
            return 0
        else
            print_error "VR display verification failed"
            return 1
        fi
    else
        print_error "Failed to configure VR display"
        return 1
    fi
}

# Get display information for applications
get_vr_display_info() {
    local vr_display="$1"
    
    # Get display geometry
    local geometry=$(xrandr | grep "^${vr_display} connected" | grep -o '[0-9]*x[0-9]*+[0-9]*+[0-9]*')
    
    if [ -n "$geometry" ]; then
        local resolution=$(echo "$geometry" | cut -d'+' -f1)
        local x_offset=$(echo "$geometry" | cut -d'+' -f2)
        local y_offset=$(echo "$geometry" | cut -d'+' -f3)
        
        echo "DISPLAY_NAME=$vr_display"
        echo "DISPLAY_RESOLUTION=$resolution"
        echo "DISPLAY_X_OFFSET=$x_offset"
        echo "DISPLAY_Y_OFFSET=$y_offset"
        echo "DISPLAY_GEOMETRY=$geometry"
        
        return 0
    else
        print_error "Could not get VR display geometry"
        return 1
    fi
}

# Main function
main() {
    case "${1:-detect}" in
        "backup")
            backup_display_config
            ;;
        "restore")
            restore_display_config
            ;;
        "detect")
            detect_vr_display
            ;;
        "configure")
            if [ -n "$2" ]; then
                configure_vr_display "$2"
            else
                print_error "Usage: $0 configure <display:mode>"
            fi
            ;;
        "info")
            if [ -n "$2" ]; then
                get_vr_display_info "$2"
            else
                print_error "Usage: $0 info <display>"
            fi
            ;;
        "setup")
            backup_display_config
            vr_info=$(detect_vr_display)
            if [ $? -eq 0 ]; then
                vr_display=$(configure_vr_display "$vr_info")
                if [ $? -eq 0 ]; then
                    print_success "VR display setup complete!"
                    get_vr_display_info "$vr_display"
                else
                    print_error "VR display setup failed"
                    restore_display_config
                    exit 1
                fi
            else
                print_error "VR display detection failed"
                exit 1
            fi
            ;;
        *)
            echo "Usage: $0 {backup|restore|detect|configure|info|setup}"
            echo ""
            echo "Commands:"
            echo "  backup   - Backup current display configuration"
            echo "  restore  - Restore display configuration"
            echo "  detect   - Detect VR headset display"
            echo "  configure <display:mode> - Configure VR display"
            echo "  info <display> - Get VR display information"
            echo "  setup    - Complete VR display setup"
            exit 1
            ;;
    esac
}

main "$@"
