# LG 360 VR DisplayPort Alt Mode Diagnosis

## Current Status: ❌ DisplayPort Alt Mode Not Working

Based on our testing, the LG 360 VR is **not being detected as a DisplayPort device**. Here's what we found:

### ✅ What's Working
- **USB Connection**: LG 360 VR detected as USB device (1004:6374)
- **Head Tracking**: OpenHMD successfully reads sensor data
- **USB Commands**: Device responds to activation commands
- **Data Transfer**: Can send data via USB interrupt transfers

### ❌ What's Not Working
- **DisplayPort Detection**: No DisplayPort Alt Mode negotiation
- **Display Output**: Screens remain black
- **xrandr Detection**: No new display devices appear

## Root Cause Analysis

The LG 360 VR requires **DisplayPort Alt Mode over USB-C** to display images. Our diagnosis shows:

### Hardware Requirements
1. **USB-C Port with DisplayPort Alt Mode** ✅ (You have this)
2. **DisplayPort Alt Mode Cable** ❓ (Needs verification)
3. **BIOS/UEFI Settings** ❓ (May need configuration)
4. **Graphics Driver Support** ✅ (Intel + NVIDIA detected)

### Current System Status
```
Graphics Cards:
- Intel CometLake-H GT2 [UHD Graphics] (card1)
- NVIDIA Quadro RTX 5000 Mobile (card2)

USB-C Ports:
- port0: Host mode, Source power
- port1: Host mode, Source/Sink power (LG 360 VR connected)

DisplayPort Outputs:
- DP-1, DP-2, DP-3 (Intel) - All disconnected
- DP-4, DP-5, DP-6 (NVIDIA) - All disconnected
```

## Solutions to Try

### 1. Hardware Troubleshooting

#### Check USB-C Cable
The LG 360 VR's USB-C cable **must support DisplayPort Alt Mode**:
- Look for DisplayPort symbol on cable/connector
- Try a different USB-C cable if available
- Ensure cable is fully inserted

#### Check USB-C Port
Your laptop may have multiple USB-C ports with different capabilities:
- Try **different USB-C ports** on your laptop
- Look for DisplayPort symbol next to USB-C ports
- Some ports may be Thunderbolt-only or power-only

#### Physical Connection
- Ensure LG 360 VR is properly seated
- Check that headset displays turn on (should show some light)
- Try unplugging and reconnecting

### 2. BIOS/UEFI Configuration

Many laptops require BIOS settings for USB-C DisplayPort:

1. **Reboot and enter BIOS/UEFI** (usually F2, F12, or Del during boot)
2. Look for these settings:
   - **USB-C Configuration**
   - **DisplayPort Alt Mode**
   - **Thunderbolt Settings**
   - **External Display Support**
3. **Enable** any USB-C DisplayPort options
4. **Save and reboot**

### 3. Driver Solutions

#### Update Graphics Drivers
```bash
# Update Intel graphics drivers
sudo apt update && sudo apt upgrade

# Check current driver versions
glxinfo | grep "OpenGL version"
```

#### Force Graphics Card Selection
```bash
# Try Intel graphics for DisplayPort
sudo xrandr --setprovideroutputsource 1 0

# Try NVIDIA graphics for DisplayPort  
sudo xrandr --setprovideroutputsource 2 0
```

### 4. Alternative Display Methods

If DisplayPort Alt Mode cannot be established, try:

#### A. Screen Mirroring
```bash
# Mirror your main display (what you see on screen = what's in headset)
xrandr --output eDP-1 --mode 1440x960
```

#### B. Virtual Display
```bash
# Create a virtual display for the headset
xrandr --newmode "1440x960_60.00" 106.50 1440 1528 1672 1904 960 963 973 994 -hsync +vsync
xrandr --addmode VIRTUAL1 1440x960_60.00
```

#### C. Framebuffer Direct Access
Use our direct USB display method (already tested - sends data but may need different format)

### 5. LG 360 VR Specific Solutions

#### Windows Comparison
The LG 360 VR works with Windows because:
- Windows has better USB-C DisplayPort Alt Mode support
- LG provided Windows-specific drivers
- Different DisplayPort negotiation protocol

#### Linux Workarounds
```bash
# Force DisplayPort Alt Mode kernel module
sudo modprobe -r typec_displayport
sudo modprobe typec_displayport

# Try different USB modes
echo "host" | sudo tee /sys/class/typec/port1/data_role
echo "sink" | sudo tee /sys/class/typec/port1/power_role
```

## Immediate Action Plan

### Step 1: Hardware Check ⏰ **DO THIS FIRST**
1. **Check your USB-C cable** - does it have DisplayPort Alt Mode support?
2. **Try different USB-C ports** on your laptop
3. **Check BIOS settings** for USB-C/DisplayPort configuration

### Step 2: If Hardware is OK
```bash
# Run our comprehensive test
./activate_displayport_altmode.sh

# Try manual DisplayPort forcing
sudo xrandr --output DP-1 --mode 1920x1080 --right-of eDP-1
sudo xrandr --output DP-2 --mode 1920x1080 --right-of eDP-1
```

### Step 3: Alternative Solutions
If DisplayPort Alt Mode still doesn't work:
```bash
# Try screen mirroring approach
xrandr --output eDP-1 --mode 1440x960
./lg360vr_fullscreen_demo
```

## Expected Results

### ✅ Success Indicators
- `xrandr` shows a connected DisplayPort (DP-1, DP-2, etc.)
- You can set display modes: `xrandr --output DP-X --mode 1440x960`
- Content appears on both your screen AND in the headset
- Head tracking works with visual feedback

### ❌ Still Not Working?
If none of these solutions work, the issue may be:
- **Cable incompatibility** - LG 360 VR cable doesn't support DisplayPort Alt Mode
- **Laptop limitation** - USB-C ports don't support DisplayPort Alt Mode
- **Driver incompatibility** - Linux DisplayPort Alt Mode support varies by hardware

## Current Workaround

While we work on DisplayPort Alt Mode, you can still:
1. **Test head tracking** - `./lg360vr_demo` (works perfectly!)
2. **Download 360° videos** - `./play_youtube_360.sh URL` (downloads successfully)
3. **Use screen mirroring** - Run apps fullscreen and manually position the headset

The **head tracking is 100% functional**, so once we solve the display output, you'll have a fully working VR setup!

---

**Next Step**: Please check your USB-C cable and try different USB-C ports, then let me know the results!
