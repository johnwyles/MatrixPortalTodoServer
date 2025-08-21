#ifndef CONFIG_H
#define CONFIG_H

// WiFi Configuration
const char* WIFI_SSID = "extropy-2.4";
const char* WIFI_PASSWORD = "r0ut3r67";
const int WIFI_RETRY_DELAY = 1000;
const int WIFI_MAX_RETRIES = 10;

// Server Configuration
const int SERVER_PORT = 80;

// TODO Storage Configuration
const int MAX_TODOS = 20;
const int MAX_TODO_TEXT_LENGTH = 50;
const char* TODOS_FILE = "/todos.json";

// Matrix Display Configuration
const int MATRIX_WIDTH = 64;
const int MATRIX_HEIGHT = 32;
const int MATRIX_COLOR_DEPTH = 4;
const int MATRIX_BRIGHTNESS = 50;

// Matrix Pin Configuration
uint8_t rgbPins[]  = {7, 8, 9, 10, 11, 12};
uint8_t addrPins[] = {17, 18, 19, 20, 21};
const uint8_t clockPin = 14;
const uint8_t latchPin = 15;
const uint8_t oePin = 16;

// Display Update Intervals (milliseconds)
const unsigned long MATRIX_UPDATE_INTERVAL = 5000;
const unsigned long SCROLL_SPEED = 150;
const unsigned long ANIMATION_SPEED = 50;

// Display Colors (RGB565 format will be converted)
const uint16_t COLOR_ACTIVE = 0xFFE0;    // Yellow for active TODOs
const uint16_t COLOR_DONE = 0x8410;      // Gray for completed
const uint16_t COLOR_INFO = 0x07FF;      // Cyan for info
const uint16_t COLOR_WHITE = 0xFFFF;     // White
const uint16_t COLOR_SUCCESS = 0x07E0;   // Green for success

// Feature Flags
#define ENABLE_SCROLLING_TEXT true
#define ENABLE_ANIMATIONS true
#define ENABLE_AUTO_RECONNECT true
#define ENABLE_POMODORO false  // Will enable when implemented
#define ENABLE_WEATHER false   // Will enable when implemented

// Debug Configuration (removed - no serial debugging)
#define DEBUG_SERIAL false  // Kept for compatibility, but always false

#endif