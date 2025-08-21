#ifndef MATRIX_DISPLAY_H
#define MATRIX_DISPLAY_H

#include <Adafruit_Protomatter.h>
#include <WiFiNINA.h>
#include "config.h"
#include "todo_manager.h"

class MatrixDisplay {
public:
  Adafruit_Protomatter* matrix;  // Made public for DisplayController access
  
private:
  
  // Multi-line scrolling system (8 lines for vertical display)
  static const int MAX_LINES = 8;
  String scrollTexts[MAX_LINES];
  int scrollPositions[MAX_LINES];
  uint16_t lineColors[MAX_LINES];
  bool isLineScrolling[MAX_LINES];
  unsigned long lastScrollTime;
  
  // Available colors for TODOs
  static const int NUM_COLORS = 8;
  uint16_t availableColors[NUM_COLORS];
  
  // Startup timing
  unsigned long startupTime;
  bool hasAutoSwitched;
  
  // Display rotation
  int currentRotation;  // 0-3 for 0°, 90°, 180°, 270°
  int displayWidth;
  int displayHeight;
  
  // Animation variables
  unsigned long animationStartTime;
  int animationType;
  bool animationActive;
  
  // Display modes
  enum DisplayMode {
    MODE_STATUS,
    MODE_SCROLLING_TODO,
    MODE_POMODORO,
    MODE_WEATHER,
    MODE_STATS
  };
  DisplayMode currentMode;
  int currentTodoIndex;
  
public:
  MatrixDisplay();
  bool begin();
  void clear();
  void show();
  
  // Basic display functions
  void showIP(IPAddress ip);
  void showTodoCount(int active, int total);
  void showMessage(const char* message, uint16_t color = COLOR_WHITE);
  void showBoot();
  void showWiFiConnecting();
  void showWiFiFailed();
  void showNoWiFi();
  
  // Enhanced display functions
  void showTodoStatus(TodoManager& manager);
  void startScrollingText(const char* text);
  void updateScrollingText();
  void stopScrolling();
  
  // Animation functions
  void startCompletionAnimation();
  void startDeleteAnimation();
  void startAddAnimation();
  void updateAnimation();
  void stopAnimation();
  
  // Display helpers
  void showCurrentTodo(TodoManager& manager);
  void showHorizontalTodos(TodoManager& manager);
  uint16_t getColorForLine(int lineIndex);
  
  // Mode management
  void setMode(DisplayMode mode);
  void cycleMode();
  void update(TodoManager& manager);
  void cycleRotation();
  void updateDimensions();
  
  // Utility functions
  uint16_t color565(uint8_t r, uint8_t g, uint8_t b);
  void drawProgressBar(int x, int y, int width, int height, float progress, uint16_t color);
  void drawIcon(int x, int y, const uint8_t* icon, uint16_t color);
};

// Icon definitions (5x5 pixels)
const uint8_t ICON_CHECK[] = {
  0b00000,
  0b00001,
  0b00010,
  0b10100,
  0b01000
};

const uint8_t ICON_STAR[] = {
  0b00100,
  0b01110,
  0b11111,
  0b01110,
  0b10001
};

const uint8_t ICON_ALERT[] = {
  0b00100,
  0b00100,
  0b00100,
  0b00000,
  0b00100
};

// Implementation
MatrixDisplay::MatrixDisplay() {
  matrix = nullptr;
  lastScrollTime = 0;
  animationActive = false;
  currentMode = MODE_STATUS;
  currentTodoIndex = 0;
  startupTime = millis();
  hasAutoSwitched = false;
  currentRotation = 0;  // Horizontal display (64x32)
  displayWidth = MATRIX_WIDTH;   // 64
  displayHeight = MATRIX_HEIGHT;  // 32
  
  // Initialize scrolling arrays
  for (int i = 0; i < MAX_LINES; i++) {
    scrollTexts[i] = "";
    scrollPositions[i] = 0;
    isLineScrolling[i] = false;
    lineColors[i] = COLOR_WHITE;
  }
  
  // Color palette will be initialized in begin() after matrix is created
}

bool MatrixDisplay::begin() {
  matrix = new Adafruit_Protomatter(
    MATRIX_WIDTH,
    MATRIX_COLOR_DEPTH,
    1,
    rgbPins,
    sizeof(addrPins) / sizeof(addrPins[0]),
    addrPins,
    clockPin,
    latchPin,
    oePin,
    false
  );
  
  ProtomatterStatus status = matrix->begin();
  
  if (status != PROTOMATTER_OK) {
    if (DEBUG_SERIAL) {
      Serial.print("Matrix init failed with status: ");
      Serial.println(status);
    }
    return false;
  }
  
  // No rotation for horizontal display
  matrix->setRotation(0);
  displayWidth = MATRIX_WIDTH;   // 64
  displayHeight = MATRIX_HEIGHT;  // 32
  
  // Initialize color palette after matrix is created
  availableColors[0] = color565(255, 0, 0);    // Red
  availableColors[1] = color565(0, 255, 0);    // Green  
  availableColors[2] = color565(0, 100, 255);  // Blue
  availableColors[3] = color565(255, 255, 0);  // Yellow
  availableColors[4] = color565(0, 255, 255);  // Cyan
  availableColors[5] = color565(255, 0, 255);  // Magenta
  availableColors[6] = color565(255, 128, 0);  // Orange
  availableColors[7] = color565(255, 100, 150); // Pink
  
  clear();
  return true;
}

void MatrixDisplay::clear() {
  if (matrix) {
    matrix->fillScreen(0);
  }
}

void MatrixDisplay::show() {
  if (matrix) {
    matrix->show();
  }
}

uint16_t MatrixDisplay::color565(uint8_t r, uint8_t g, uint8_t b) {
  if (matrix) {
    return matrix->color565(r, g, b);
  }
  return 0;
}

void MatrixDisplay::updateDimensions() {
  // Update dimensions based on rotation
  if (currentRotation % 2 == 0) {
    // 0° or 180° - normal orientation
    displayWidth = MATRIX_WIDTH;
    displayHeight = MATRIX_HEIGHT;
  } else {
    // 90° or 270° - rotated orientation
    displayWidth = MATRIX_HEIGHT;
    displayHeight = MATRIX_WIDTH;
  }
}

void MatrixDisplay::cycleRotation() {
  currentRotation = (currentRotation + 1) % 4;
  matrix->setRotation(currentRotation);
  updateDimensions();
  clear();
}

void MatrixDisplay::showBoot() {
  clear();
  matrix->setCursor(0, 0);  // Top-left
  matrix->setTextColor(color565(255, 255, 0));
  matrix->print("BOOT");
  show();
}

void MatrixDisplay::showWiFiConnecting() {
  clear();
  matrix->setCursor(0, 0);  // Top-left
  matrix->setTextColor(color565(255, 255, 0));
  if (displayWidth < 40) {
    matrix->print("WiFi");  // Short version for narrow display
  } else {
    matrix->print("WiFi...");
  }
  show();
}

void MatrixDisplay::showWiFiFailed() {
  clear();
  matrix->setCursor(0, 0);  // Top-left
  matrix->setTextColor(color565(255, 0, 0));
  matrix->print("WIFI FAIL");
  show();
}

void MatrixDisplay::showNoWiFi() {
  clear();
  matrix->setCursor(0, 0);  // Top-left
  matrix->setTextColor(color565(255, 0, 0));
  matrix->print("NO WIFI");
  show();
}

void MatrixDisplay::showIP(IPAddress ip) {
  matrix->setCursor(0, 0);  // Top line
  matrix->setTextColor(COLOR_INFO);
  matrix->setTextSize(1);
  matrix->print(ip);  // Show full IP
}

void MatrixDisplay::showTodoCount(int active, int total) {
  matrix->setCursor(0, 8);  // Second line
  
  uint16_t color;
  if (active == 0 && total > 0) {
    color = color565(0, 255, 0);  // Green if all done
  } else if (active > 0) {
    color = color565(255, 255, 0);  // Yellow if work to do
  } else {
    color = color565(255, 255, 255);  // White if empty
  }
  
  matrix->setTextColor(color);
  matrix->print("TODO: ");
  matrix->print(active);
  matrix->print("/");
  matrix->print(total);
}

void MatrixDisplay::showMessage(const char* message, uint16_t color) {
  clear();
  matrix->setCursor(2, 10);
  matrix->setTextColor(color);
  matrix->print(message);
  show();
}

// Helper function to get a color that's different from neighbors
uint16_t MatrixDisplay::getColorForLine(int lineIndex) {
  // Simple color assignment ensuring no adjacent duplicates
  int colorIndex = lineIndex % NUM_COLORS;
  // Shift by 3 to ensure different from immediate neighbors
  if (lineIndex > 0 && colorIndex == ((lineIndex - 1) % NUM_COLORS)) {
    colorIndex = (colorIndex + 3) % NUM_COLORS;
  }
  return availableColors[colorIndex];
}

void MatrixDisplay::showHorizontalTodos(TodoManager& manager) {
  clear();
  
  // Get active TODOs
  manager.sortByPosition();
  Todo* todos = manager.getTodos();
  
  // Show up to 4 lines on 32px height display (8px per line)
  int maxDisplayLines = 4;
  
  int lineIndex = 0;
  for (int i = 0; i < MAX_TODOS && lineIndex < maxDisplayLines; i++) {
    if (todos[i].active && !todos[i].done) {
      String todoText = String(todos[i].text);
      int yPos = lineIndex * 8;
      
      // Assign color ensuring no adjacent same colors
      lineColors[lineIndex] = getColorForLine(lineIndex);
      
      // Check if text needs scrolling (64px width / 6px per char = ~10 chars)
      if (todoText.length() > 10) {
        // Set up scrolling for this line
        scrollTexts[lineIndex] = todoText;
        if (!isLineScrolling[lineIndex]) {
          scrollPositions[lineIndex] = MATRIX_WIDTH;  // Start from right edge
        }
        isLineScrolling[lineIndex] = true;
      } else {
        // Static text
        matrix->setCursor(0, yPos);
        matrix->setTextColor(lineColors[lineIndex]);
        matrix->print(todoText);
        isLineScrolling[lineIndex] = false;
      }
      
      lineIndex++;
    }
  }
  
  // If no active TODOs, show a message
  if (lineIndex == 0) {
    matrix->setCursor(16, 12);  // Center on 64x32
    matrix->setTextColor(color565(0, 255, 0));  // Green
    matrix->print("No TODOs");
  }
  
  // Clear unused lines
  for (int i = lineIndex; i < 4; i++) {  // Only 4 lines for horizontal
    isLineScrolling[i] = false;
    scrollTexts[i] = "";
  }
  
  show();
}

void MatrixDisplay::showTodoStatus(TodoManager& manager) {
  // Use horizontal display
  showHorizontalTodos(manager);
}

void MatrixDisplay::showCurrentTodo(TodoManager& manager) {
  // Show the first active TODO item
  manager.sortByPosition();
  Todo* todos = manager.getTodos();
  
  for (int i = 0; i < MAX_TODOS; i++) {
    if (todos[i].active && !todos[i].done) {
      // Display the TODO text
      matrix->setCursor(2, 24);
      matrix->setTextColor(COLOR_WHITE);
      
      // Truncate text if too long
      String text = String(todos[i].text);
      if (text.length() > 10) {
        text = text.substring(0, 9) + "...";
      }
      matrix->print(text);
      break;
    }
  }
}

void MatrixDisplay::startScrollingText(const char* text) {
  // Legacy function - now handled in showVerticalTodos
  // Kept for compatibility but doesn't do anything
}

void MatrixDisplay::updateScrollingText() {
  unsigned long currentTime = millis();
  if (currentTime - lastScrollTime < SCROLL_SPEED) return;
  lastScrollTime = currentTime;
  
  // Update all 8 lines independently
  for (int i = 0; i < MAX_LINES; i++) {
    if (isLineScrolling[i] && scrollTexts[i].length() > 0) {
      // Calculate Y position (8 pixels per line)
      int yPos = i * 8;
      
      // Clear this line (64px wide, 8px tall)
      matrix->fillRect(0, yPos, MATRIX_WIDTH, 8, 0);
      
      // Draw scrolling text with assigned color
      matrix->setCursor(scrollPositions[i], yPos);
      matrix->setTextColor(lineColors[i]);
      matrix->print(scrollTexts[i] + "  ");  // Add padding
      
      scrollPositions[i]--;
      
      // Reset position when text has fully scrolled
      int textWidth = (scrollTexts[i].length() + 2) * 6;
      if (scrollPositions[i] < -textWidth) {
        scrollPositions[i] = MATRIX_WIDTH;  // Reset to right edge (64px)
      }
    }
  }
}

void MatrixDisplay::stopScrolling() {
  // Stop all lines from scrolling
  for (int i = 0; i < MAX_LINES; i++) {
    isLineScrolling[i] = false;
    scrollTexts[i] = "";
  }
}

void MatrixDisplay::startCompletionAnimation() {
  animationType = 0;  // Completion
  animationStartTime = millis();
  animationActive = true;
}

void MatrixDisplay::startDeleteAnimation() {
  animationType = 1;  // Deletion
  animationStartTime = millis();
  animationActive = true;
}

void MatrixDisplay::startAddAnimation() {
  animationType = 2;  // Addition
  animationStartTime = millis();
  animationActive = true;
}

void MatrixDisplay::updateAnimation() {
  if (!animationActive) return;
  
  unsigned long elapsed = millis() - animationStartTime;
  
  if (elapsed > 1000) {
    animationActive = false;
    return;
  }
  
  switch (animationType) {
    case 0:  // Completion - expanding green circle
      {
        int radius = (elapsed / 50) % 20;
        matrix->drawCircle(MATRIX_WIDTH / 2, MATRIX_HEIGHT / 2, radius, COLOR_SUCCESS);
      }
      break;
      
    case 1:  // Deletion - red X fade
      {
        uint8_t brightness = 255 - (elapsed / 4);
        uint16_t color = color565(brightness, 0, 0);
        matrix->drawLine(20, 10, 44, 22, color);
        matrix->drawLine(44, 10, 20, 22, color);
      }
      break;
      
    case 2:  // Addition - blue flash
      {
        if ((elapsed / 100) % 2 == 0) {
          matrix->fillRect(0, 0, MATRIX_WIDTH, 2, COLOR_INFO);
        }
      }
      break;
  }
}

void MatrixDisplay::stopAnimation() {
  animationActive = false;
}

void MatrixDisplay::drawProgressBar(int x, int y, int width, int height, float progress, uint16_t color) {
  // Draw outline
  matrix->drawRect(x, y, width, height, color);
  
  // Draw filled portion
  int fillWidth = (int)(width * progress);
  if (fillWidth > 0) {
    matrix->fillRect(x + 1, y + 1, fillWidth - 2, height - 2, color);
  }
}

void MatrixDisplay::drawIcon(int x, int y, const uint8_t* icon, uint16_t color) {
  for (int row = 0; row < 5; row++) {
    uint8_t rowData = icon[row];
    for (int col = 0; col < 5; col++) {
      if (rowData & (1 << (4 - col))) {
        matrix->drawPixel(x + col, y + row, color);
      }
    }
  }
}

void MatrixDisplay::setMode(DisplayMode mode) {
  currentMode = mode;
  stopScrolling();
  stopAnimation();
}

void MatrixDisplay::cycleMode() {
  // Only cycle through implemented modes
  switch(currentMode) {
    case MODE_STATUS:
      currentMode = MODE_SCROLLING_TODO;
      break;
    case MODE_SCROLLING_TODO:
      currentMode = MODE_STATS;
      break;
    case MODE_STATS:
    default:
      currentMode = MODE_STATUS;
      break;
  }
}

void MatrixDisplay::update(TodoManager& manager) {
  unsigned long currentTime = millis();
  
  // Update animations if active
  if (animationActive) {
    updateAnimation();
    show();
    return;
  }
  
  // Refresh the display with current TODOs
  showHorizontalTodos(manager);
  
  // Update scrolling text if any line is active
  bool anyScrolling = false;
  for (int i = 0; i < 4; i++) {  // Only check 4 lines for horizontal display
    if (isLineScrolling[i]) {
      anyScrolling = true;
      break;
    }
  }
  if (anyScrolling) {
    updateScrollingText();
    show();  // Show the scrolling updates
  }
        
}

#endif