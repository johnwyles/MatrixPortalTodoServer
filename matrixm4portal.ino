/*
 * MatrixPortal M4 TODO Server
 * Professional modular architecture
 */

#include <SPI.h>
#include <WiFiNINA.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_LIS3DH.h>
#include <Adafruit_Sensor.h>

// Include modular components
#include "src/arduino_secrets.h"

// Compile-time error checking for required credentials
#ifndef WIFI_SSID
  #error "WIFI_SSID not defined! Please copy src/arduino_secrets.h.example to src/arduino_secrets.h and add your WiFi credentials"
#endif

#ifndef WIFI_PASSWORD
  #error "WIFI_PASSWORD not defined! Please copy src/arduino_secrets.h.example to src/arduino_secrets.h and add your WiFi credentials"
#endif

#include "src/config.h"
#include "src/todo_manager.h"
#include "src/simple_display.h"
#include "src/wifi_manager.h"
#include "src/storage_manager.h"
#include "src/http_server.h"
#include "src/web_content.h"
#include "src/orientation_manager.h"

// Global configuration
RuntimeConfig runtimeConfig;

// Global objects
TodoManager todoManager;
SimpleDisplay display;  // New simple display
WiFiManager wifiManager;
StorageManager storage;
HTTPServer* httpServer = nullptr;  // Will be created after config is loaded
OrientationManager orientationManager;

// Timing
unsigned long lastDisplayUpdate = 0;
unsigned long lastOrientationCheck = 0;

void setup() {
  // Initialize display
  if (!display.begin()) {
    // Continue anyway - server can work without display
  } else {
    display.showBootMessage("Booting");
    delay(1000);  // Show boot message briefly
  }
  
  // Initialize accelerometer for orientation detection
  if (!orientationManager.begin()) {
    // Accelerometer failed - continue without orientation detection
    // Display will stay in default landscape mode
  }
  
  // Initialize storage
  int activeTodoCount = 0;
  if (!storage.begin()) {
    // Fatal error - need storage for config files
    display.showError("Storage Error!");
    while(1) delay(1000);  // Halt
  }
  
  // Use compiled-in secrets from src/arduino_secrets.h
  strncpy(runtimeConfig.wifi_ssid, WIFI_SSID, sizeof(runtimeConfig.wifi_ssid) - 1);
  strncpy(runtimeConfig.wifi_password, WIFI_PASSWORD, sizeof(runtimeConfig.wifi_password) - 1);
  
  // Load other config from file if available
  storage.loadConfigFile(runtimeConfig);
  
  // Create HTTP server with loaded port
  httpServer = new HTTPServer(runtimeConfig.server_port);
  
  // Load TODOs from disk (user TODOs first, then example)
  if (!storage.loadTodos(todoManager)) {
    // Try loading example if no user TODOs exist
    String exampleJson = storage.loadFile("/todos.json.example");
    if (exampleJson.length() > 0) {
      todoManager.loadFromJSON(exampleJson);
      // Save as user TODOs so they can be modified
      storage.saveTodos(todoManager);
    }
  }
  
  // Count active TODOs
  Todo* todos = todoManager.getTodos();
  for (int i = 0; i < MAX_TODOS; i++) {
    if (todos[i].active && !todos[i].done) {
      activeTodoCount++;
    }
  }
  
  // Show WiFi initialization
  display.showWiFiInit();
  delay(1000);
  
  // Connect to WiFi using loaded credentials
  display.showWiFiConnecting(runtimeConfig.wifi_ssid);
  
  if (!wifiManager.connect(runtimeConfig.wifi_ssid, runtimeConfig.wifi_password)) {
    // WiFi failed - show message
    display.showBootMessage("WiFi Failed!");
    delay(3000);
  } else {
    // Show connected status
    display.showWiFiConnected();
    delay(1500);
    
    // Start HTTP server
    httpServer->begin(todoManager, storage);
    
    // Show server ready with TODO count (100% complete)
    display.showBootStatus(true, true, true, true, true, activeTodoCount, runtimeConfig.wifi_ssid, 100);
    delay(2000);
    
    // Show IP address
    IPAddress ip = WiFi.localIP();
    display.showIP(ip);
  }
}

void loop() {
  // Handle WiFi auto-reconnection with loaded credentials
  wifiManager.handleConnection(runtimeConfig.wifi_ssid, runtimeConfig.wifi_password);
  
  // Process HTTP requests
  if (wifiManager.isConnected() && httpServer != nullptr) {
    httpServer->handleClients();
  }
  
  // Update display
  unsigned long currentTime = millis();
  
  // Check orientation every 50ms
  if (currentTime - lastOrientationCheck > 50) {
    lastOrientationCheck = currentTime;
    orientationManager.update();
    
    // If orientation changed, reconfigure the display
    if (orientationManager.hasChanged()) {
      display.reconfigureForOrientation(orientationManager.getOrientation());
      orientationManager.acknowledgeChange();
    }
  }
  
  // Check if we should switch to TODO display (after 10 seconds of showing IP)
  if (!display.isShowingTodos() && wifiManager.isConnected()) {
    IPAddress ip = WiFi.localIP();
    display.showIP(ip);  // This handles the 10-second timer internally
  }
  
  // Update TODO display every 100ms
  if (currentTime - lastDisplayUpdate > 100) {
    lastDisplayUpdate = currentTime;
    display.displayTodos(todoManager);
    display.updateScrolling();
  }
}
