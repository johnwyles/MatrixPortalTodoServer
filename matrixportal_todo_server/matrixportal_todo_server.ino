/*
 * MatrixPortal M4 TODO Server
 * Professional modular architecture
 */

#include <SPI.h>
#include <WiFiNINA.h>
#include <ArduinoJson.h>

// Include modular components
#include "config.h"
#include "todo_manager.h"
#include "simple_display.h"  // New simple display
#include "wifi_manager.h"
#include "storage_manager.h"
#include "http_server.h"
#include "web_content.h"

// Global objects
TodoManager todoManager;
SimpleDisplay display;  // New simple display
WiFiManager wifiManager;
StorageManager storage;
HTTPServer httpServer(SERVER_PORT);

// Timing
unsigned long lastDisplayUpdate = 0;

void setup() {
  // Initialize display
  if (!display.begin()) {
    // Continue anyway - server can work without display
  } else {
    display.showBootMessage("Booting");
    delay(1000);  // Show boot message briefly
  }
  
  // Initialize storage
  int activeTodoCount = 0;
  if (!storage.begin()) {
    // Continue with memory-only mode
  } else {
    // Load saved TODOs
    if (!storage.loadTodos(todoManager)) {
      // Add default TODOs if none exist
      todoManager.addTodo("Welcome to TODO Server!");
      todoManager.addTodo("Drag items to reorder");
      todoManager.addTodo("Click to mark complete");
      todoManager.addTodo("Edit by clicking text");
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
  
  // Connect to WiFi
  display.showWiFiConnecting(WIFI_SSID);
  
  if (!wifiManager.connect(WIFI_SSID, WIFI_PASSWORD)) {
    // WiFi failed - show message
    display.showBootMessage("WiFi Failed!");
    delay(3000);
  } else {
    // Show connected status
    display.showWiFiConnected();
    delay(1500);
    
    // Start HTTP server
    httpServer.begin(todoManager, storage);
    
    // Show server ready with TODO count
    display.showBootStatus(true, true, true, true, true, activeTodoCount, WIFI_SSID);
    delay(2000);
    
    // Show IP address
    IPAddress ip = WiFi.localIP();
    display.showIP(ip);
  }
}

void loop() {
  // Handle WiFi auto-reconnection
  wifiManager.handleConnection();
  
  // Process HTTP requests
  if (wifiManager.isConnected()) {
    httpServer.handleClients();
  }
  
  // Update display
  unsigned long currentTime = millis();
  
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
