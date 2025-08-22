#!/bin/bash

# MatrixPortal TODO Server - Setup Script
# This script installs all dependencies and prepares your environment

set -e  # Exit on error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

echo -e "${BLUE}==================================================${NC}"
echo -e "${BLUE}   MatrixPortal TODO Server - Setup Script${NC}"
echo -e "${BLUE}==================================================${NC}"
echo

# Detect OS
OS="unknown"
if [[ "$OSTYPE" == "linux-gnu"* ]]; then
    OS="linux"
    ARDUINO_CLI_URL="https://downloads.arduino.cc/arduino-cli/arduino-cli_latest_Linux_64bit.tar.gz"
elif [[ "$OSTYPE" == "darwin"* ]]; then
    OS="mac"
    ARDUINO_CLI_URL="https://downloads.arduino.cc/arduino-cli/arduino-cli_latest_macOS_64bit.tar.gz"
else
    echo -e "${RED}Unsupported OS: $OSTYPE${NC}"
    echo "Please install arduino-cli manually from: https://arduino.github.io/arduino-cli/installation/"
    exit 1
fi

echo -e "${GREEN}✓ Detected OS: $OS${NC}"

# Step 1: Install arduino-cli if not present
echo -e "\n${BLUE}Step 1: Checking Arduino CLI...${NC}"

if [ ! -f "bin/arduino-cli" ]; then
    echo "Installing Arduino CLI..."
    mkdir -p bin
    cd bin
    curl -fsSL $ARDUINO_CLI_URL | tar xz
    cd ..
    echo -e "${GREEN}✓ Arduino CLI installed${NC}"
else
    echo -e "${GREEN}✓ Arduino CLI already installed${NC}"
fi

# Make arduino-cli executable
chmod +x bin/arduino-cli

# Step 2: Initialize Arduino CLI config
echo -e "\n${BLUE}Step 2: Initializing Arduino CLI...${NC}"
./bin/arduino-cli config init 2>/dev/null || true
echo -e "${GREEN}✓ Arduino CLI initialized${NC}"

# Step 3: Update board index
echo -e "\n${BLUE}Step 3: Updating board indexes...${NC}"
./bin/arduino-cli core update-index

# Add Adafruit board package URL if not already added
if ! ./bin/arduino-cli config get board_manager.additional_urls | grep -q "adafruit"; then
    echo "Adding Adafruit board package..."
    ./bin/arduino-cli config add board_manager.additional_urls https://adafruit.github.io/arduino-board-index/package_adafruit_index.json
fi
echo -e "${GREEN}✓ Board indexes updated${NC}"

# Step 4: Install board support
echo -e "\n${BLUE}Step 4: Installing board support...${NC}"
if ! ./bin/arduino-cli core list | grep -q "adafruit:samd"; then
    echo "Installing Adafruit SAMD board support (this may take a minute)..."
    ./bin/arduino-cli core install adafruit:samd
    echo -e "${GREEN}✓ Board support installed${NC}"
else
    echo -e "${GREEN}✓ Board support already installed${NC}"
fi

# Step 5: Install required libraries
echo -e "\n${BLUE}Step 5: Installing libraries...${NC}"

LIBRARIES=(
    "WiFiNINA"
    "ArduinoJson"
    "Adafruit Protomatter"
    "Adafruit SPIFlash"
    "SdFat - Adafruit Fork"
    "Adafruit LIS3DH"
    "Adafruit Unified Sensor"
    "Adafruit BusIO"
)

for lib in "${LIBRARIES[@]}"; do
    echo -n "Installing $lib... "
    if ./bin/arduino-cli lib list | grep -q "$lib"; then
        echo -e "${GREEN}already installed${NC}"
    else
        ./bin/arduino-cli lib install "$lib" >/dev/null 2>&1
        echo -e "${GREEN}installed${NC}"
    fi
done

echo -e "${GREEN}✓ All libraries installed${NC}"

# Step 6: Set up configuration files
echo -e "\n${BLUE}Step 6: Setting up configuration files...${NC}"

# Create arduino_secrets.h from example if it doesn't exist
if [ ! -f "src/arduino_secrets.h" ]; then
    if [ -f "src/arduino_secrets.h.example" ]; then
        echo "Creating arduino_secrets.h from example..."
        cp src/arduino_secrets.h.example src/arduino_secrets.h
        echo -e "${YELLOW}⚠ Please edit src/arduino_secrets.h with your WiFi credentials${NC}"
    else
        echo -e "${RED}Warning: arduino_secrets.h.example not found${NC}"
    fi
else
    echo -e "${GREEN}✓ arduino_secrets.h already exists${NC}"
fi

# Create data directory if it doesn't exist
mkdir -p data

# Step 7: Make scripts executable
echo -e "\n${BLUE}Step 7: Setting up scripts...${NC}"
chmod +x sync.sh 2>/dev/null || true
chmod +x setup.sh 2>/dev/null || true
echo -e "${GREEN}✓ Scripts are executable${NC}"

# Step 8: Test compilation
echo -e "\n${BLUE}Step 8: Testing compilation...${NC}"
echo "Attempting test compile..."
if ./bin/arduino-cli compile --fqbn adafruit:samd:adafruit_matrixportal_m4 . >/dev/null 2>&1; then
    echo -e "${GREEN}✓ Test compilation successful!${NC}"
else
    echo -e "${YELLOW}⚠ Compilation failed - this is normal if you haven't set your WiFi credentials yet${NC}"
fi

# Final instructions
echo
echo -e "${GREEN}==================================================${NC}"
echo -e "${GREEN}           Setup Complete!${NC}"
echo -e "${GREEN}==================================================${NC}"
echo
echo -e "${BLUE}Next steps:${NC}"
echo -e "1. Edit ${YELLOW}src/arduino_secrets.h${NC} with your WiFi credentials"
echo -e "2. Connect your MatrixPortal M4 via USB"
echo -e "3. Run ${YELLOW}./sync.sh${NC} to upload the code"
echo
echo -e "${BLUE}Optional:${NC}"
echo -e "- Edit ${YELLOW}data/config.json${NC} to customize settings"
echo -e "- Edit ${YELLOW}data/todos.json.example${NC} to set default TODOs"
echo
echo -e "${GREEN}Happy hacking! 🚀${NC}"