# LG 360 VR YouTube 360° Video Guide

## 🎥 Watch YouTube 360° Videos on Your LG 360 VR!

This guide shows you how to watch YouTube 360° videos on your LG 360 VR headset using Ubuntu Linux.

## 🚀 Quick Start

### Method 1: Custom VR Player (Recommended)
```bash
# Play a YouTube 360° video
./play_youtube_360.sh 'https://www.youtube.com/watch?v=VIDEO_ID'

# Play a local 360° video file
./lg360vr_video_player video360.mp4
```

### Method 2: VLC Player (Alternative)
```bash
# Play with VLC (simpler but less VR-optimized)
./vlc_360_player.sh 'https://www.youtube.com/watch?v=VIDEO_ID'
```

## 📋 Prerequisites

### Hardware Requirements
- **LG 360 VR headset** connected via USB-C
- **USB-C port with DisplayPort Alt Mode** support
- **Ubuntu Linux** system

### Software Requirements
All of these are already installed if you followed the setup:
- ✅ OpenHMD with LG 360 VR support
- ✅ yt-dlp for YouTube downloading
- ✅ VLC media player
- ✅ FFmpeg libraries
- ✅ OpenGL development libraries

## 🎯 Finding 360° Content

### Popular YouTube 360° Channels
- **National Geographic VR** - Nature documentaries
- **Discovery VR** - Science and exploration
- **Felix & Paul Studios** - High-quality VR experiences
- **Within** - VR storytelling
- **Google Spotlight Stories** - Animated VR content

### Search Tips
- Search for: `"360 video"`, `"VR video"`, `"360 degree"`
- Look for videos with the 360° icon in the thumbnail
- Filter by "360°" in YouTube's filter options

### Recommended Test Videos
```bash
# Nature documentary (short)
./play_youtube_360.sh 'https://www.youtube.com/watch?v=WxfZkMm3wcg'

# Space exploration
./play_youtube_360.sh 'https://www.youtube.com/watch?v=P9C25Un7xaM'

# Underwater experience
./play_youtube_360.sh 'https://www.youtube.com/watch?v=u3V5KDHRQvk'
```

## 🎮 Controls & Usage

### Head Tracking
- **Move your head** to look around in the 360° environment
- **Tracking is automatic** - no additional setup needed
- **Smooth rotation** provided by OpenHMD integration

### Video Controls
- **Ctrl+C**: Exit the player
- **Space**: Pause/resume (in VLC mode)
- **F**: Fullscreen toggle (in VLC mode)

### Display Setup
The video player automatically:
- Detects your LG 360 VR headset
- Configures stereoscopic rendering
- Sets up proper field of view
- Handles lens distortion correction

## 🔧 Technical Details

### Video Processing Pipeline
1. **Download**: yt-dlp downloads YouTube videos
2. **Decode**: FFmpeg decodes video frames
3. **Render**: OpenGL renders 360° sphere with stereoscopic projection
4. **Track**: OpenHMD provides head tracking data
5. **Display**: Output optimized for LG 360 VR screens

### Supported Formats
- **360° Equirectangular** (most common)
- **Side-by-side stereoscopic** 3D
- **MP4, WebM, MKV** containers
- **H.264, VP9** codecs
- **Up to 1080p** resolution (recommended for performance)

### Performance Optimization
- Videos are automatically limited to 1080p for smooth playback
- 30 FPS target for stable performance
- Hardware acceleration when available
- Efficient sphere geometry rendering

## 🛠️ Troubleshooting

### "No VR devices found"
```bash
# Check if LG 360 VR is detected
lsusb | grep 1004:6374

# Test OpenHMD detection
./test_lg360vr_full
```

### "Failed to download video"
```bash
# Update yt-dlp
sudo apt update && sudo apt upgrade yt-dlp

# Test yt-dlp directly
yt-dlp --list-formats 'https://www.youtube.com/watch?v=VIDEO_ID'
```

### Display Issues
- Ensure USB-C port supports DisplayPort Alt Mode
- Try different USB-C ports
- Check that the headset is properly connected
- Verify the headset displays are working

### Performance Issues
- Close other applications
- Use lower resolution videos (720p)
- Check system resources with `htop`

## 📁 File Structure

```
lg360vr/
├── lg360vr_video_player      # Custom VR video player
├── play_youtube_360.sh       # YouTube player script
├── vlc_360_player.sh         # VLC-based alternative
├── test_lg360vr_full         # HMD testing tool
└── YOUTUBE_360_GUIDE.md      # This guide
```

## 🎨 Advanced Usage

### Custom Video Files
```bash
# Play local 360° video
./lg360vr_video_player /path/to/your/360video.mp4

# Play with specific settings
VLC_OPTS="--viewpoint-fov=120" ./vlc_360_player.sh video.mp4
```

### Batch Processing
```bash
# Download multiple videos
for url in "URL1" "URL2" "URL3"; do
    yt-dlp -f 'best[height<=1080]' "$url"
done
```

### Integration with Other Apps
The OpenHMD integration means the LG 360 VR will work with:
- **SteamVR** (with SteamVR-OpenHMD)
- **Blender VR** viewport
- **Other OpenHMD-compatible** applications

## 🎉 Enjoy Your VR Experience!

You now have a complete solution for watching YouTube 360° videos on your LG 360 VR headset. The head tracking provides an immersive experience, and the high-quality video playback makes it feel like you're really there!

### Next Steps
- Explore different types of 360° content
- Try VR games that support OpenHMD
- Create your own 360° videos
- Share your experience with the community

Happy VR viewing! 🥽✨
