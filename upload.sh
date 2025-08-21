#!/bin/bash

# MatrixPortal M4 Upload Helper Script
# Handles uploading Arduino sketches with automatic retry

ARDUINO_CLI="./bin/arduino-cli"
BOARD="adafruit:samd:adafruit_matrixportal_m4"
PORT="/dev/ttyACM0"
SKETCH_DIR="$1"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Default to matrixportal_todo_server if no argument
if [ -z "$SKETCH_DIR" ]; then
    SKETCH_DIR="matrixportal_todo_server"
fi

echo -e "${GREEN}MatrixPortal M4 Upload Script${NC}"
echo "================================"
echo "Sketch: $SKETCH_DIR"
echo "Board: $BOARD"
echo "Port: $PORT"
echo ""

# Check if sketch exists
if [ ! -d "$SKETCH_DIR" ]; then
    echo -e "${RED}Error: Sketch directory '$SKETCH_DIR' not found${NC}"
    exit 1
fi

# Check if arduino-cli exists
if [ ! -f "$ARDUINO_CLI" ]; then
    echo -e "${RED}Error: arduino-cli not found at $ARDUINO_CLI${NC}"
    exit 1
fi

# Function to check if device is present
check_device() {
    if [ -e "$PORT" ]; then
        return 0
    else
        return 1
    fi
}

# Function to attempt upload
try_upload() {
    echo -e "${YELLOW}Attempting upload...${NC}"
    $ARDUINO_CLI upload -p $PORT --fqbn $BOARD $SKETCH_DIR 2>&1
    return $?
}

# First, compile the sketch
echo -e "${YELLOW}Compiling sketch...${NC}"
$ARDUINO_CLI compile --fqbn $BOARD $SKETCH_DIR
if [ $? -ne 0 ]; then
    echo -e "${RED}Compilation failed!${NC}"
    exit 1
fi
echo -e "${GREEN}Compilation successful!${NC}"
echo ""

# Check if device is connected
if ! check_device; then
    echo -e "${RED}Device not found on $PORT${NC}"
    echo "Please check your USB connection"
    exit 1
fi

# Try normal upload first
echo "Attempting normal upload..."
if try_upload; then
    echo -e "${GREEN}Upload successful!${NC}"
    echo ""
    echo "To monitor serial output, run:"
    echo "  ./monitor_serial.sh"
    exit 0
fi

# If normal upload failed, try with bootloader
echo ""
echo -e "${YELLOW}Normal upload failed. Trying bootloader mode...${NC}"
echo ""
echo "INSTRUCTIONS:"
echo "1. Double-click the RESET button on your MatrixPortal"
echo "2. The onboard LED should turn GREEN"
echo "3. The script will automatically retry in 3 seconds"
echo ""

# Wait for user to enter bootloader mode
for i in 3 2 1; do
    echo -n "$i... "
    sleep 1
done
echo ""

# Try upload again (board should be in bootloader now)
if try_upload; then
    echo -e "${GREEN}Upload successful!${NC}"
    echo ""
    echo "To monitor serial output, run:"
    echo "  ./monitor_serial.sh"
    exit 0
fi

# Final attempt with explicit bootloader port
echo ""
echo -e "${YELLOW}Checking for bootloader port...${NC}"

# Sometimes bootloader appears on different port
BOOTLOADER_PORT=$(ls /dev/ttyACM* 2>/dev/null | head -1)
if [ -n "$BOOTLOADER_PORT" ] && [ "$BOOTLOADER_PORT" != "$PORT" ]; then
    echo "Found potential bootloader on $BOOTLOADER_PORT"
    echo "Attempting upload to $BOOTLOADER_PORT..."
    
    $ARDUINO_CLI upload -p $BOOTLOADER_PORT --fqbn $BOARD $SKETCH_DIR 2>&1
    if [ $? -eq 0 ]; then
        echo -e "${GREEN}Upload successful!${NC}"
        echo ""
        echo "To monitor serial output, run:"
        echo "  ./monitor_serial.sh"
        exit 0
    fi
fi

# If all attempts failed
echo ""
echo -e "${RED}Upload failed after all attempts${NC}"
echo ""
echo "Troubleshooting tips:"
echo "1. Make sure the USB cable supports data (not charge-only)"
echo "2. Try a different USB port"
echo "3. Check that you're in the 'dialout' group: groups | grep dialout"
echo "4. Try running with sudo (not recommended): sudo $0 $SKETCH_DIR"
echo "5. Check dmesg for USB errors: dmesg | tail -20"
echo ""
echo "Manual upload command:"
echo "  $ARDUINO_CLI upload -p $PORT --fqbn $BOARD $SKETCH_DIR"

exit 1