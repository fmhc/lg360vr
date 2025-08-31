# Safe VR Usage Guide for LG 360 VR

## Important Information About Display Behavior

Based on your feedback, we now understand the LG 360 VR display behavior:

### Display Characteristics
- **Side-by-side stereoscopic display**: The headset shows content split between left and right screens
- **Rotated views**: Left screen rotated left, right screen rotated right
- **This is NORMAL behavior** for VR headsets - each eye sees a different perspective

### Problem with Previous Versions
The earlier video players were affecting your laptop screen because they weren't properly targeting only the VR headset display. This has been fixed.

## Safe Usage Instructions

### 1. Connect the LG 360 VR
```bash
# Check if headset is detected
lsusb | grep "1004:6374"

# Check DisplayPort Alt Mode
xrandr | grep "DP-1 connected"
```

### 2. Use the Safe Video Player

#### For YouTube 360° Videos (Recommended)
```bash
# Safe YouTube player - only affects VR headset
./scripts/safe_youtube_360.sh "https://www.youtube.com/watch?v=5rC9fz5LkkA"

# With specific quality
./scripts/safe_youtube_360.sh "https://www.youtube.com/watch?v=5rC9fz5LkkA" 720p
```

#### For Local Video Files
```bash
# Safe video player - only affects VR headset
./lg360vr_video_player_safe /path/to/video.mp4
```

### 3. Display Management Tools

#### Check VR Display Status
```bash
# Detect VR headset display
./scripts/safe_vr_display.sh detect

# Full VR display setup
./scripts/safe_vr_display.sh setup
```

#### Backup and Restore Display Settings
```bash
# Backup current display configuration
./scripts/safe_vr_display.sh backup

# Restore original display configuration
./scripts/safe_vr_display.sh restore
```

## Safety Features

### Automatic Protection
- **Display Detection**: Only runs if VR headset is properly detected
- **Monitor Targeting**: Creates fullscreen window only on VR display
- **Backup/Restore**: Automatically backs up and restores display settings
- **Error Handling**: Restores display config if anything goes wrong

### Manual Safety
- **Safe Scripts**: Use `safe_youtube_360.sh` instead of regular scripts
- **Safe Player**: Use `lg360vr_video_player_safe` instead of regular player
- **Display Check**: Always verify VR headset is connected first

## Understanding VR Display Output

### What You Should See
- **On VR Headset**: Split-screen 360° video with head tracking
- **On Laptop Screen**: Normal desktop, unaffected
- **Rotated Views**: Each eye sees a rotated perspective (this is correct!)

### What Indicates Problems
- **Desktop on VR Headset**: Means display mirroring instead of proper VR output
- **VR Content on Laptop**: Means targeting wrong display (use safe versions)
- **Distorted Laptop Screen**: Means display configuration was corrupted

## Troubleshooting

### If Display Gets Messed Up
```bash
# Restore display configuration
./scripts/safe_vr_display.sh restore

# Or use xrandr directly
xrandr --auto
```

### If VR Headset Not Detected
1. Check USB-C connection
2. Ensure DisplayPort Alt Mode is supported
3. Try different USB-C port
4. Check with: `lsusb` and `xrandr`

### If Video Doesn't Play
1. Use safe scripts: `./scripts/safe_youtube_360.sh`
2. Check prerequisites: `./scripts/benchmark_vr_performance.sh`
3. Verify video format compatibility

## Performance Optimization

### Recommended Settings
- **Quality**: 1080p for good balance of quality and performance
- **Format**: MP4 with H.264 codec
- **Frame Rate**: Target 60-90 FPS for smooth VR experience

### System Requirements
- **CPU**: Multi-core processor for video decoding
- **GPU**: OpenGL 3.3+ support
- **RAM**: 4GB+ available
- **USB**: USB-C with DisplayPort Alt Mode

## Available Tools

### Video Players
- `lg360vr_video_player_safe` - Safe VR video player
- `lg360vr_video_player_optimized` - High-performance version (use with caution)

### Scripts
- `safe_youtube_360.sh` - Safe YouTube 360° player
- `safe_vr_display.sh` - Display management
- `benchmark_vr_performance.sh` - Performance testing
- `youtube_360_demo.sh` - Interactive demo (use with caution)

### Test Programs
- `test_lg360vr_full` - OpenHMD head tracking test
- `lg360vr_demo` - Interactive VR demo

## Best Practices

1. **Always use safe versions** for regular usage
2. **Backup display config** before experimenting
3. **Test with short videos** first
4. **Check headset connection** before starting
5. **Use appropriate video quality** for your system
6. **Keep escape routes ready** (Ctrl+C, ESC key)

## Emergency Recovery

If something goes wrong:
```bash
# Kill all VR processes
pkill -f lg360vr

# Restore display
./scripts/safe_vr_display.sh restore

# Reset to auto configuration
xrandr --auto

# Reboot if necessary
sudo reboot
```

Remember: The split/rotated display on the VR headset is **normal and correct** - that's how stereoscopic VR works!
