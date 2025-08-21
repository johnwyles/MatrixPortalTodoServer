#ifndef DISPLAY_CONTROLLER_H
#define DISPLAY_CONTROLLER_H

#include "matrix_display.h"
#include "todo_manager.h"
#include "config.h"

class DisplayController {
private:
  MatrixDisplay* display;
  unsigned long lastUpdate;
  unsigned long startupTime;
  bool hasAutoSwitched;
  
  // Display modes
  enum DisplayMode {
    MODE_STATUS,
    MODE_SCROLLING_TODO,
    MODE_STATS
  };
  DisplayMode currentMode;
  
public:
  DisplayController(MatrixDisplay& disp);
  void update(TodoManager& manager);
  void cycleMode();
  
private:
  void showTodoList(TodoManager& manager);
  void showStats(TodoManager& manager);
};

// Implementation
DisplayController::DisplayController(MatrixDisplay& disp) {
  display = &disp;
  lastUpdate = 0;
  startupTime = millis();
  hasAutoSwitched = false;
  currentMode = MODE_STATUS;
}

void DisplayController::update(TodoManager& manager) {
  unsigned long currentTime = millis();
  
  // Auto-switch to scrolling mode after 10 seconds
  if (!hasAutoSwitched && (currentTime - startupTime > 10000)) {
    hasAutoSwitched = true;
    currentMode = MODE_SCROLLING_TODO;
  }
  
  // Update display immediately for better responsiveness
  // (scrolling is handled separately with its own timing)
  
  // Update based on current mode
  switch (currentMode) {
    case MODE_STATUS:
    case MODE_SCROLLING_TODO:
      showTodoList(manager);
      break;
      
    case MODE_STATS:
      showStats(manager);
      break;
      
    default:
      showTodoList(manager);
      break;
  }
  
  // Display update is already handled above, no need to call update again
}

void DisplayController::cycleMode() {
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
  
  // Clear any ongoing animations
  display->stopAnimation();
  display->stopScrolling();
}

void DisplayController::showTodoList(TodoManager& manager) {
  // Display handles the actual rendering
  display->showTodoStatus(manager);
}

void DisplayController::showStats(TodoManager& manager) {
  display->clear();
  
  // Title
  display->matrix->setCursor(0, 0);
  display->matrix->setTextColor(display->color565(0, 150, 255)); // Blue
  display->matrix->print("STATS");
  
  // Active count
  display->matrix->setCursor(0, 16);
  display->matrix->setTextColor(display->color565(255, 255, 0)); // Yellow
  display->matrix->print("Active:");
  display->matrix->print(manager.getActiveCount());
  
  // Done count
  display->matrix->setCursor(0, 32);
  display->matrix->setTextColor(display->color565(0, 255, 0)); // Green
  display->matrix->print("Done:");
  display->matrix->print(manager.getDoneCount());
  
  // Completion percentage
  display->matrix->setCursor(0, 48);
  display->matrix->setTextColor(display->color565(255, 255, 255)); // White
  if (manager.getCount() > 0) {
    int percentage = (manager.getDoneCount() * 100) / manager.getCount();
    display->matrix->print(percentage);
    display->matrix->print("%");
  } else {
    display->matrix->print("N/A");
  }
  
  display->show();
}

#endif