#ifndef ORIENTATION_MANAGER_H
#define ORIENTATION_MANAGER_H

#include <Adafruit_LIS3DH.h>
#include <Adafruit_Sensor.h>

enum DisplayOrientation {
  ORIENTATION_0 = 0,     // Normal landscape (64x32)
  ORIENTATION_90 = 90,   // Portrait right (32x64)
  ORIENTATION_180 = 180, // Inverted landscape (64x32)
  ORIENTATION_270 = 270  // Portrait left (32x64)
};

class OrientationManager {
private:
  Adafruit_LIS3DH* accel;
  DisplayOrientation currentOrientation;
  DisplayOrientation lastOrientation;
  
  // Smoothing/debouncing
  unsigned long lastOrientationChange;
  static const unsigned long ORIENTATION_DEBOUNCE_MS = 500;
  
  // Threshold for detecting orientation (in m/s^2)
  // Lower threshold for better detection (gravity is ~9.8 m/s^2)
  static constexpr float GRAVITY_THRESHOLD = 5.0;
  
public:
  OrientationManager();
  bool begin();
  void update();
  DisplayOrientation getOrientation() const { return currentOrientation; }
  bool hasChanged() const { return currentOrientation != lastOrientation; }
  void acknowledgeChange() { lastOrientation = currentOrientation; }
  
  // Get display dimensions for current orientation
  int getDisplayWidth() const {
    return (currentOrientation == ORIENTATION_0 || currentOrientation == ORIENTATION_180) ? 64 : 32;
  }
  
  int getDisplayHeight() const {
    return (currentOrientation == ORIENTATION_0 || currentOrientation == ORIENTATION_180) ? 32 : 64;
  }
  
private:
  DisplayOrientation calculateOrientation(float x, float y, float z);
};

// Implementation
OrientationManager::OrientationManager() {
  accel = nullptr;
  currentOrientation = ORIENTATION_0;
  lastOrientation = ORIENTATION_0;
  lastOrientationChange = 0;
}

bool OrientationManager::begin() {
  // Create accelerometer object
  accel = new Adafruit_LIS3DH();
  
  // Initialize with MatrixPortal's specific I2C address
  if (!accel->begin(0x19)) {
    delete accel;
    accel = nullptr;
    return false;
  }
  
  // Set to 2G range for better orientation detection
  accel->setRange(LIS3DH_RANGE_2_G);
  
  // Initial reading to set orientation
  update();
  lastOrientation = currentOrientation;
  
  return true;
}

void OrientationManager::update() {
  if (accel == nullptr) return;
  
  // Get acceleration values
  sensors_event_t event;
  accel->getEvent(&event);
  
  // Debug: Try different axis mappings
  // The accelerometer might be mounted differently than expected
  // Try: (-y, x, z) or (y, -x, z) or other combinations
  
  // Calculate new orientation based on gravity vector
  // Note: Might need to swap or negate axes based on physical mounting
  DisplayOrientation newOrientation = calculateOrientation(
    -event.acceleration.y,  // Try swapping/negating axes
    event.acceleration.x, 
    event.acceleration.z
  );
  
  // Only change if stable for debounce period
  if (newOrientation != currentOrientation) {
    unsigned long now = millis();
    if (now - lastOrientationChange > ORIENTATION_DEBOUNCE_MS) {
      currentOrientation = newOrientation;
      lastOrientationChange = now;
    }
  }
}

DisplayOrientation OrientationManager::calculateOrientation(float x, float y, float z) {
  // Find which axis has the strongest gravity component
  float absX = abs(x);
  float absY = abs(y);
  float absZ = abs(z);
  
  // The MatrixPortal is normally flat with Z pointing up/down
  // When rotated around the X axis, Y will have the gravity component
  
  if (absZ > GRAVITY_THRESHOLD) {
    // Display is flat (normal or inverted)
    if (z > 0) {
      return ORIENTATION_0;   // Normal landscape
    } else {
      return ORIENTATION_180; // Inverted landscape
    }
  } else if (absY > GRAVITY_THRESHOLD) {
    // Display is rotated around X axis (portrait mode)
    if (y > 0) {
      return ORIENTATION_90;  // Portrait right
    } else {
      return ORIENTATION_270; // Portrait left
    }
  } else if (absX > GRAVITY_THRESHOLD) {
    // Display is rotated around Y axis (less common)
    // Keep current orientation for now
    return currentOrientation;
  }
  
  // No clear orientation detected, keep current
  return currentOrientation;
}

#endif // ORIENTATION_MANAGER_H