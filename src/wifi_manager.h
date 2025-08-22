#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <WiFiNINA.h>
#include "config.h"

class WiFiManager {
private:
  int status;
  unsigned long lastReconnectAttempt;
  int reconnectAttempts;
  bool autoReconnect;
  
public:
  WiFiManager();
  
  // Connection management
  bool connect(const char* ssid, const char* password);
  void disconnect();
  bool isConnected();
  void handleConnection(const char* ssid = nullptr, const char* password = nullptr);  // Call in loop for auto-reconnect
  
  // Status functions
  IPAddress getIP();
  long getRSSI();
  String getSSID();
  
  // Configuration
  void setAutoReconnect(bool enable);
  bool getAutoReconnect() { return autoReconnect; }
};

// Implementation
WiFiManager::WiFiManager() {
  status = WL_IDLE_STATUS;
  lastReconnectAttempt = 0;
  reconnectAttempts = 0;
  autoReconnect = ENABLE_AUTO_RECONNECT;
}

bool WiFiManager::connect(const char* ssid, const char* password) {
  // Check for WiFi module
  if (WiFi.status() == WL_NO_MODULE) {
    return false;
  }
  
  // Try to connect
  int attempts = 0;
  while (status != WL_CONNECTED && attempts < WIFI_MAX_RETRIES) {
    status = WiFi.begin(ssid, password);
    
    // Wait for connection
    for (int i = 0; i < 10 && WiFi.status() != WL_CONNECTED; i++) {
      delay(WIFI_RETRY_DELAY);
    }
    
    attempts++;
  }
  
  if (status == WL_CONNECTED) {
    reconnectAttempts = 0;
    return true;
  } else {
    return false;
  }
}

void WiFiManager::disconnect() {
  WiFi.disconnect();
  status = WL_IDLE_STATUS;
}

bool WiFiManager::isConnected() {
  return WiFi.status() == WL_CONNECTED;
}

void WiFiManager::handleConnection(const char* ssid, const char* password) {
  if (!autoReconnect) return;
  
  // Check if we need to reconnect
  if (!isConnected()) {
    unsigned long currentTime = millis();
    
    // Attempt reconnection every 30 seconds
    if (currentTime - lastReconnectAttempt > 30000) {
      lastReconnectAttempt = currentTime;
      reconnectAttempts++;
      
      // Try to reconnect with provided credentials
      if (ssid && password && connect(ssid, password)) {
        reconnectAttempts = 0;
      } else {
        // After 10 failed attempts, reset the WiFi module
        if (reconnectAttempts >= 10) {
          
          WiFi.end();
          delay(5000);
          reconnectAttempts = 0;
        }
      }
    }
  }
}

IPAddress WiFiManager::getIP() {
  return WiFi.localIP();
}

long WiFiManager::getRSSI() {
  return WiFi.RSSI();
}

String WiFiManager::getSSID() {
  return WiFi.SSID();
}

void WiFiManager::setAutoReconnect(bool enable) {
  autoReconnect = enable;
}

#endif