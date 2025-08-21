#ifndef SIMPLE_DISPLAY_H
#define SIMPLE_DISPLAY_H

#include <Adafruit_Protomatter.h>
#include "Font5x5Fixed.h"
#include <WiFiNINA.h>
#include "config.h"
#include "todo_manager.h"

class SimpleDisplay {
private:
  Adafruit_Protomatter* matrix;
  
  // Boot sequence state
  enum BootStage {
    BOOT_START,
    WIFI_INIT,
    WIFI_CONNECTING,
    WIFI_CONNECTED,
    SHOW_IP,
    SHOW_TODOS
  };
  BootStage bootStage;
  unsigned long stageStartTime;
  unsigned long ipDisplayTime;
  bool hasShownIP;
  
  // Animation
  unsigned long lastAnimTime;
  int animFrame;
  
  // Scrolling for each line (max 6 lines on 32px height with 5px per line, no spacing)
  String lineText[6];
  int scrollPos[6];
  uint16_t lineColor[6];
  bool needsScroll[6];
  unsigned long lastScrollTime;
  
  // For scrolling single messages during boot
  String currentMessage;
  int currentMessageScroll;
  bool messageNeedsScroll;
  
  // RGB pins for MatrixPortal M4
  uint8_t rgbPins[6] = {7, 8, 9, 10, 11, 12};
  uint8_t addrPins[5] = {17, 18, 19, 20, 21};
  uint8_t clockPin = 14;
  uint8_t latchPin = 15;
  uint8_t oePin = 16;
  
public:
  SimpleDisplay();
  bool begin();
  void clear();
  void show();
  
  // Boot sequence
  void showBootMessage(const char* message);
  void showBootStatus(bool bootDone, bool wifiDone, bool connectDone, bool serverDone, bool todosDone, int todoCount, const char* ssid);
  void showWiFiInit();
  void showWiFiConnecting(const char* ssid);
  void showWiFiConnected();
  void showIP(IPAddress ip);
  
  // TODO display
  void displayTodos(TodoManager& manager);
  void updateScrolling();
  
  // Utility
  uint16_t color565(uint8_t r, uint8_t g, uint8_t b);
  void drawSpinner(int x, int y);
  void drawCheckmark(int x, int y);
  void drawBox(int x, int y);
  void drawBoxWithCheckmark(int x, int y);
  
  // Get boot stage
  bool isShowingTodos() { return bootStage == SHOW_TODOS; }
  void switchToTodos() { bootStage = SHOW_TODOS; }
};

// Implementation
SimpleDisplay::SimpleDisplay() {
  matrix = nullptr;
  bootStage = BOOT_START;
  stageStartTime = millis();
  ipDisplayTime = 0;
  hasShownIP = false;
  lastAnimTime = 0;
  animFrame = 0;
  lastScrollTime = 0;
  
  // Initialize line data
  for (int i = 0; i < 6; i++) {
    lineText[i] = "";
    scrollPos[i] = 0;
    needsScroll[i] = false;
  }
  
  // Set up colors for each line
  lineColor[0] = 0xF800;  // Red
  lineColor[1] = 0x07E0;  // Green
  lineColor[2] = 0x001F;  // Blue
  lineColor[3] = 0xFFE0;  // Yellow
  lineColor[4] = 0x07FF;  // Cyan
  lineColor[5] = 0xF81F;  // Magenta
  
  currentMessage = "";
  currentMessageScroll = 0;
  messageNeedsScroll = false;
}

bool SimpleDisplay::begin() {
  // Create the Protomatter object
  matrix = new Adafruit_Protomatter(
    64,  // Width
    4,   // Bit depth
    1,   // Number of parallel chains
    rgbPins,
    4,
    addrPins,
    clockPin,
    latchPin,
    oePin,
    true  // Enable double buffering to prevent tearing
  );
  
  // Initialize the matrix
  ProtomatterStatus status = matrix->begin();
  
  if (status != PROTOMATTER_OK) {
    return false;
  }
  
  // Use native orientation (64w x 32h)
  // No rotation needed
  
  // Set text properties
  matrix->setFont(&Font5x5Fixed);  // Use 5x5 font without descenders
  matrix->setTextWrap(false);
  matrix->setTextSize(1);
  
  clear();
  show();
  
  return true;
}

void SimpleDisplay::clear() {
  if (matrix) {
    matrix->fillScreen(0);
  }
}

void SimpleDisplay::show() {
  if (matrix) {
    matrix->show();
  }
}

uint16_t SimpleDisplay::color565(uint8_t r, uint8_t g, uint8_t b) {
  if (matrix) {
    return matrix->color565(r, g, b);
  }
  return 0;
}

void SimpleDisplay::showBootMessage(const char* message) {
  // Show all statuses with empty boxes at start
  showBootStatus(false, false, false, false, false, 0, WIFI_SSID);
  
  bootStage = BOOT_START;
  stageStartTime = millis();
}

void SimpleDisplay::showBootStatus(bool bootDone, bool wifiDone, bool connectDone, bool serverDone, bool todosDone, int todoCount, const char* ssid) {
  clear();
  
  // Boot status
  matrix->setCursor(0, 4);
  matrix->setTextColor(bootDone ? color565(0, 255, 0) : color565(255, 255, 0));
  matrix->print("Boot");
  if (bootDone) {
    drawBoxWithCheckmark(56, 1);
  } else {
    drawBox(56, 1);
  }
  
  // WiFi status
  matrix->setCursor(0, 10);
  matrix->setTextColor(wifiDone ? color565(0, 255, 0) : color565(255, 255, 0));
  matrix->print("WiFi");
  if (wifiDone) {
    drawBoxWithCheckmark(56, 7);
  } else {
    drawBox(56, 7);
  }
  
  // SSID connection status
  matrix->setCursor(0, 16);
  matrix->setTextColor(connectDone ? color565(0, 255, 0) : color565(255, 255, 0));
  String ssidStr = String(ssid);
  // Box is at x=56, each char is ~5px wide, so we can fit about 11 chars (56/5)
  if (ssidStr.length() > 11) {
    ssidStr = ssidStr.substring(0, 11);  // Truncate to fit before box
  }
  matrix->print(ssidStr);
  if (connectDone) {
    drawBoxWithCheckmark(56, 13);
  } else {
    drawBox(56, 13);
  }
  
  // Server status
  matrix->setCursor(0, 22);
  matrix->setTextColor(serverDone ? color565(0, 255, 0) : color565(255, 255, 0));
  matrix->print("Server");
  if (serverDone) {
    drawBoxWithCheckmark(56, 19);
  } else {
    drawBox(56, 19);
  }
  
  // TODOs status
  matrix->setCursor(0, 28);
  matrix->setTextColor(todosDone ? color565(0, 255, 0) : color565(255, 255, 0));
  String todoStr = "TODOs: ";
  if (todosDone) {
    todoStr += String(todoCount);
  } else {
    todoStr += "..";
  }
  matrix->print(todoStr);
  if (todosDone) {
    drawBoxWithCheckmark(56, 25);
  } else {
    drawBox(56, 25);
  }
  
  show();
}

void SimpleDisplay::showWiFiInit() {
  // Boot is done, WiFi starting
  showBootStatus(true, false, false, false, false, 0, WIFI_SSID);
  
  if (bootStage == BOOT_START) {
    bootStage = WIFI_INIT;
    stageStartTime = millis();
  }
}

void SimpleDisplay::showWiFiConnecting(const char* ssid) {
  // Boot done, WiFi done, now connecting to SSID
  showBootStatus(true, true, false, false, false, 0, ssid);
  
  bootStage = WIFI_CONNECTING;
  stageStartTime = millis();
}

void SimpleDisplay::showWiFiConnected() {
  // Boot done, WiFi done, SSID connected, server starting
  showBootStatus(true, true, true, false, false, 0, WIFI_SSID);
  
  bootStage = WIFI_CONNECTED;
  stageStartTime = millis();
}

void SimpleDisplay::showIP(IPAddress ip) {
  clear();
  
  // Display IP address - no scrolling
  String ipStr = "IP: " + String(ip[0]) + "." + String(ip[1]) + "." + String(ip[2]) + "." + String(ip[3]);
  
  matrix->setCursor(0, 5);  // Move down to avoid clipping top pixel
  matrix->setTextColor(color565(0, 255, 255));  // Cyan
  
  if (ipStr.length() > 20) {
    ipStr = ipStr.substring(0, 20);  // Truncate if too long
  }
  matrix->print(ipStr);
  
  show();
  
  if (!hasShownIP) {
    ipDisplayTime = millis();
    hasShownIP = true;
    bootStage = SHOW_IP;
  }
  
  // After 10 seconds, switch to TODO display
  if (millis() - ipDisplayTime > 10000) {
    bootStage = SHOW_TODOS;
  }
}

void SimpleDisplay::displayTodos(TodoManager& manager) {
  // Don't update if we're not in TODO mode yet
  if (bootStage != SHOW_TODOS) {
    return;
  }
  
  clear();
  
  // Get active TODOs
  manager.sortByPosition();
  Todo* todos = manager.getTodos();
  
  // Display up to 6 TODOs (32px height / 5px per line with 5x5 font, no spacing) 
  int lineIndex = 0;
  for (int i = 0; i < MAX_TODOS && lineIndex < 6; i++) {
    if (todos[i].active && !todos[i].done) {
      int yPos = 4 + lineIndex * 5;  // Shift up by 1 pixel, 5px per line
      
      // Store text for scrolling
      lineText[lineIndex] = String(todos[i].text);
      
      // Check if needs scrolling (more than 12 chars with ~5px wide font)
      needsScroll[lineIndex] = (lineText[lineIndex].length() > 12);
      
      if (needsScroll[lineIndex]) {
        // Pixel-by-pixel scrolling
        String displayText = lineText[lineIndex] + "     ";  // Add padding
        int textPixelWidth = displayText.length() * 5;  // Approx 5 pixels per char
        
        // Set color for this line
        matrix->setTextColor(lineColor[lineIndex]);
        
        // Draw the text twice for seamless wrapping
        matrix->setCursor(-scrollPos[lineIndex], yPos);
        matrix->print(displayText);
        
        // Draw again for wrap-around
        matrix->setCursor(textPixelWidth - scrollPos[lineIndex], yPos);
        matrix->print(displayText);
        
        // Text will naturally clip at screen edges (0-63 pixels)
      } else {
        // Display static text
        matrix->setCursor(0, yPos);
        matrix->setTextColor(lineColor[lineIndex]);
        matrix->print(lineText[lineIndex]);
      }
      
      lineIndex++;
    }
  }
  
  // Clear unused lines
  for (int i = lineIndex; i < 6; i++) {
    lineText[i] = "";
    needsScroll[i] = false;
    scrollPos[i] = 0;
  }
  
  // If no TODOs
  if (lineIndex == 0) {
    matrix->setCursor(0, 15);
    matrix->setTextColor(color565(0, 255, 0));  // Green
    matrix->print("No TODOs");
  }
  
  show();
}

void SimpleDisplay::updateScrolling() {
  // Only update scrolling if we're showing TODOs
  if (bootStage != SHOW_TODOS) {
    return;
  }
  
  unsigned long currentTime = millis();
  
  // Update scroll positions every 50ms for smooth pixel scrolling
  if (currentTime - lastScrollTime > 50) {
    lastScrollTime = currentTime;
    
    for (int i = 0; i < 6; i++) {
      if (needsScroll[i]) {
        scrollPos[i]++;
        // Wrap around when we've scrolled the full text width
        // Estimate: each char is ~5 pixels, plus padding
        int wrapPoint = (lineText[i].length() + 5) * 5;
        if (scrollPos[i] >= wrapPoint) {
          scrollPos[i] = 0;
        }
      }
    }
    
    // Redisplay is handled by displayTodos
  }
}

void SimpleDisplay::drawSpinner(int x, int y) {
  unsigned long currentTime = millis();
  
  // Update animation frame
  if (currentTime - lastAnimTime > 100) {
    lastAnimTime = currentTime;
    animFrame = (animFrame + 1) % 8;
  }
  
  // Draw spinner based on frame
  uint16_t color = color565(255, 255, 0);  // Yellow
  
  // Simple rotating dot
  int dx = 0, dy = 0;
  switch (animFrame) {
    case 0: dx = 0; dy = -2; break;
    case 1: dx = 2; dy = -2; break;
    case 2: dx = 2; dy = 0; break;
    case 3: dx = 2; dy = 2; break;
    case 4: dx = 0; dy = 2; break;
    case 5: dx = -2; dy = 2; break;
    case 6: dx = -2; dy = 0; break;
    case 7: dx = -2; dy = -2; break;
  }
  
  matrix->drawPixel(x + dx, y + dy, color);
  matrix->drawPixel(x + dx + 1, y + dy, color);
  matrix->drawPixel(x + dx, y + dy + 1, color);
}

void SimpleDisplay::drawCheckmark(int x, int y) {
  uint16_t color = color565(0, 255, 0);  // Green
  
  // Draw checkmark
  matrix->drawPixel(x, y + 2, color);
  matrix->drawPixel(x + 1, y + 3, color);
  matrix->drawPixel(x + 2, y + 4, color);
  matrix->drawPixel(x + 3, y + 3, color);
  matrix->drawPixel(x + 4, y + 2, color);
  matrix->drawPixel(x + 5, y + 1, color);
  matrix->drawPixel(x + 6, y, color);
}

void SimpleDisplay::drawBox(int x, int y) {
  uint16_t color = color565(255, 255, 0);  // Yellow box
  
  // Draw 5x5 box outline
  for (int i = 0; i < 5; i++) {
    matrix->drawPixel(x + i, y, color);      // Top
    matrix->drawPixel(x + i, y + 4, color);  // Bottom
    matrix->drawPixel(x, y + i, color);      // Left
    matrix->drawPixel(x + 4, y + i, color);  // Right
  }
}

void SimpleDisplay::drawBoxWithCheckmark(int x, int y) {
  // First draw the box
  drawBox(x, y);
  
  // Then draw checkmark inside (scaled down and offset)
  uint16_t checkColor = color565(0, 255, 0);  // Green checkmark
  matrix->drawPixel(x + 1, y + 3, checkColor);
  matrix->drawPixel(x + 2, y + 3, checkColor);
  matrix->drawPixel(x + 3, y + 2, checkColor);
  matrix->drawPixel(x + 4, y + 1, checkColor);
}

#endif