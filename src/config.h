#ifndef CONFIG_H
#define CONFIG_H

// Runtime configuration variables (loaded from JSON files)
struct RuntimeConfig {
  // From secrets.json
  char wifi_ssid[32];
  char wifi_password[64];
  
  // From config.json
  int server_port;
  int max_todos;
  int max_todo_length;
  char todos_file[32];
  int matrix_brightness;
  unsigned long scroll_speed;
  unsigned long animation_speed;
  int wifi_retry_delay;
  int wifi_max_retries;
  bool enable_scrolling;
  bool enable_animations;
  bool enable_auto_reconnect;
};

// Global config instance
extern RuntimeConfig runtimeConfig;

// WiFi Configuration - loaded from secrets.json
// Default values if config files not found
const int DEFAULT_WIFI_RETRY_DELAY = 1000;
const int DEFAULT_WIFI_MAX_RETRIES = 10;
const int WIFI_RETRY_DELAY = 1000;  // For compatibility
const int WIFI_MAX_RETRIES = 10;    // For compatibility

// Server Configuration - loaded from config.json
const int DEFAULT_SERVER_PORT = 80;

// TODO Storage Configuration
// These must be compile-time constants for array allocation
const int MAX_TODOS = 20;  // Maximum supported (can use less via config)
const int MAX_TODO_TEXT_LENGTH = 50;  // Maximum text length per TODO
const int DEFAULT_MAX_TODOS = 20;
const int DEFAULT_MAX_TODO_TEXT_LENGTH = 50;
const char* DEFAULT_TODOS_FILE = "/todos.json";
const char* TODOS_FILE = "/todos.json";  // For compatibility

// Configuration files
const char* CONFIG_FILE = "/config.json";
const char* SECRETS_FILE = "/secrets.json";

// Matrix Display Configuration - hardware constants only
const int MATRIX_WIDTH = 64;
const int MATRIX_HEIGHT = 32;
const int MATRIX_COLOR_DEPTH = 4;
const int DEFAULT_MATRIX_BRIGHTNESS = 50;

// Matrix Pin Configuration
uint8_t rgbPins[]  = {7, 8, 9, 10, 11, 12};
uint8_t addrPins[] = {17, 18, 19, 20, 21};
const uint8_t clockPin = 14;
const uint8_t latchPin = 15;
const uint8_t oePin = 16;

// Display Update Intervals - defaults if config not loaded
const unsigned long DEFAULT_MATRIX_UPDATE_INTERVAL = 5000;
const unsigned long DEFAULT_SCROLL_SPEED = 150;
const unsigned long DEFAULT_ANIMATION_SPEED = 50;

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