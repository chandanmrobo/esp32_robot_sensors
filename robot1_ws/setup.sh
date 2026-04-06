#!/bin/bash
# ============================================================
# ROBOT 1 - ESP32 AUTOMATED SETUP SCRIPT
# ============================================================
# This script automates the setup and upload process
# Usage: chmod +x setup.sh && ./setup.sh
# ============================================================

set -e  # Exit on error

echo "╔════════════════════════════════════════╗"
echo "║   ROBOT 1 - ESP32 SETUP AUTOMATION    ║"
echo "╚════════════════════════════════════════╝"
echo ""

# ============================================================
# STEP 1: CHECK PLATFORMIO
# ============================================================
echo " [1/6] Checking PlatformIO installation..."
if ! command -v pio &> /dev/null; then
    echo " PlatformIO not found! Installing..."
    pip3 install platformio
    echo " PlatformIO installed"
else
    echo " PlatformIO found: $(pio --version)"
fi
echo ""

# ============================================================
# STEP 2: VERIFY PROJECT STRUCTURE
# ============================================================
echo " [2/6] Verifying project structure..."
if [ ! -f "platformio.ini" ]; then
    echo " ERROR: platformio.ini not found!"
    echo "   Please run this script from robot1_ws directory"
    exit 1
fi

if [ ! -d "src" ] || [ ! -d "include" ]; then
    echo " ERROR: src or include directory missing!"
    exit 1
fi

echo " Project structure valid"
echo ""

# ============================================================
# STEP 3: CHECK ROBOT 3 CONNECTION (Optional)
# ============================================================
echo " [3/6] Checking Robot 3 connection (optional)..."
ROBOT3_IP="10.187.228.206"

if ping -c 1 -W 2 $ROBOT3_IP &> /dev/null; then
    echo " Robot 3 ($ROBOT3_IP) is reachable"
else
    echo "  Robot 3 ($ROBOT3_IP) not reachable"
    echo "   You can still upload code, but micro-ROS won't connect"
    echo "   Make sure micro-ROS agent is running on Robot 3:"
    echo "   → ros2 run micro_ros_agent micro_ros_agent udp4 --port 8888"
fi
echo ""

# ============================================================
# STEP 4: INSTALL DEPENDENCIES
# ============================================================
echo " [4/6] Installing dependencies..."
pio pkg install
echo "Dependencies installed"
echo ""

# ============================================================
# STEP 5: BUILD FIRMWARE
# ============================================================
echo " [5/6] Building firmware..."
pio run
if [ $? -eq 0 ]; then
    echo " Build successful"
else
    echo " Build failed! Check errors above"
    exit 1
fi
echo ""

# ============================================================
# STEP 6: UPLOAD TO ESP32
# ============================================================
echo " [6/6] Uploading to ESP32..."
echo "  Make sure ESP32 is connected via USB!"
echo ""
read -p "Press ENTER to start upload (or Ctrl+C to cancel)..."

pio run --target upload

if [ $? -eq 0 ]; then
    echo ""
    echo "╔════════════════════════════════════════╗"
    echo "║      UPLOAD SUCCESSFUL!             ║"
    echo "╚════════════════════════════════════════╝"
    echo ""
    echo "Next steps:"
    echo "1. Monitor serial output:"
    echo "   → pio device monitor"
    echo ""
    echo "2. On Robot 3, check topics:"
    echo "   → ros2 topic list"
    echo "   → ros2 topic echo /robot1/dht11"
    echo ""
    echo "3. Test commands:"
    echo "   → ros2 topic pub --once /robot1/check_soil_moisture std_msgs/msg/String \"{data: 'check'}\""
    echo "   → ros2 topic pub --once /robot1/seed_cmd std_msgs/msg/String \"{data: 'dispense_once'}\""
    echo ""
    
    # Automatically start serial monitor
    read -p "Start serial monitor now? (y/n): " start_monitor
    if [ "$start_monitor" = "y" ] || [ "$start_monitor" = "Y" ]; then
        pio device monitor
    fi
else
    echo ""
    echo "╔════════════════════════════════════════╗"
    echo "║      UPLOAD FAILED!                 ║"
    echo "╚════════════════════════════════════════╝"
    echo ""
    echo "Troubleshooting:"
    echo "1. Check ESP32 is connected via USB"
    echo "2. Try different USB port"
    echo "3. Press BOOT button during upload"
    echo "4. Check USB cable quality"
    echo "5. Run: pio device list"
    exit 1
fi
