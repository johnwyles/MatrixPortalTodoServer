#ifndef STORAGE_MANAGER_H
#define STORAGE_MANAGER_H

#include <Adafruit_SPIFlash.h>
#include <SdFat.h>
#include <ArduinoJson.h>
#include "config.h"
#include "todo_manager.h"

class StorageManager {
private:
  Adafruit_FlashTransport_QSPI flashTransport;
  Adafruit_SPIFlash flash;
  FatFileSystem fatfs;
  bool initialized;
  
public:
  StorageManager();
  
  // Initialization
  bool begin();
  bool format();
  
  // File operations
  bool saveFile(const char* filename, const String& content);
  String loadFile(const char* filename);
  bool deleteFile(const char* filename);
  bool fileExists(const char* filename);
  
  // TODO specific operations
  bool saveTodos(TodoManager& manager);
  bool loadTodos(TodoManager& manager);
  bool backupTodos(TodoManager& manager);
  bool restoreTodos(TodoManager& manager);
  
  // Configuration storage
  bool saveConfig(const char* key, const String& value);
  String loadConfig(const char* key);
  
  // JSON configuration loading
  bool loadRuntimeConfig(RuntimeConfig& config);
  bool loadSecretsFile(RuntimeConfig& config);
  bool loadConfigFile(RuntimeConfig& config);
  
  // Storage info
  uint32_t getSize();
  uint32_t getFreeSpace();
  void printInfo();
};

// Implementation
StorageManager::StorageManager() : flash(&flashTransport), initialized(false) {
}

bool StorageManager::begin() {
  if (DEBUG_SERIAL) {
    Serial.println("Initializing QSPI flash...");
  }
  
  if (!flash.begin()) {
    if (DEBUG_SERIAL) {
      Serial.println("Failed to initialize flash chip!");
    }
    return false;
  }
  
  if (DEBUG_SERIAL) {
    Serial.print("Flash chip JEDEC ID: 0x");
    Serial.println(flash.getJEDECID(), HEX);
    Serial.print("Flash size: ");
    Serial.print(flash.size() / 1024);
    Serial.println(" KB");
  }
  
  // Mount filesystem
  if (!fatfs.begin(&flash)) {
    if (DEBUG_SERIAL) {
      Serial.println("Failed to mount filesystem!");
      Serial.println("Attempting to format...");
    }
    
    if (!format()) {
      return false;
    }
  }
  
  initialized = true;
  
  if (DEBUG_SERIAL) {
    Serial.println("Flash storage ready!");
    printInfo();
  }
  
  return true;
}

bool StorageManager::format() {
  if (DEBUG_SERIAL) {
    Serial.println("Formatting flash...");
  }
  
  if (!flash.eraseChip()) {
    if (DEBUG_SERIAL) {
      Serial.println("Failed to erase chip!");
    }
    return false;
  }
  
  delay(100);
  
  if (!fatfs.begin(&flash)) {
    if (DEBUG_SERIAL) {
      Serial.println("Failed to mount after format!");
    }
    return false;
  }
  
  if (DEBUG_SERIAL) {
    Serial.println("Format complete!");
  }
  
  return true;
}

bool StorageManager::saveFile(const char* filename, const String& content) {
  if (!initialized) return false;
  
  // Delete old file if it exists
  if (fatfs.exists(filename)) {
    fatfs.remove(filename);
  }
  
  // Write new file
  File file = fatfs.open(filename, FILE_WRITE);
  if (!file) {
    if (DEBUG_SERIAL) {
      Serial.print("Failed to open file for writing: ");
      Serial.println(filename);
    }
    return false;
  }
  
  file.print(content);
  file.close();
  
  if (DEBUG_SERIAL) {
    Serial.print("Saved ");
    Serial.print(content.length());
    Serial.print(" bytes to ");
    Serial.println(filename);
  }
  
  return true;
}

String StorageManager::loadFile(const char* filename) {
  if (!initialized) return "";
  
  File file = fatfs.open(filename, FILE_READ);
  if (!file) {
    if (DEBUG_SERIAL) {
      Serial.print("File not found: ");
      Serial.println(filename);
    }
    return "";
  }
  
  String content = "";
  while (file.available()) {
    content += (char)file.read();
  }
  file.close();
  
  if (DEBUG_SERIAL) {
    Serial.print("Loaded ");
    Serial.print(content.length());
    Serial.print(" bytes from ");
    Serial.println(filename);
  }
  
  return content;
}

bool StorageManager::deleteFile(const char* filename) {
  if (!initialized) return false;
  
  if (fatfs.exists(filename)) {
    bool result = fatfs.remove(filename);
    
    if (DEBUG_SERIAL) {
      if (result) {
        Serial.print("Deleted file: ");
        Serial.println(filename);
      } else {
        Serial.print("Failed to delete file: ");
        Serial.println(filename);
      }
    }
    
    return result;
  }
  
  return false;
}

bool StorageManager::fileExists(const char* filename) {
  if (!initialized) return false;
  return fatfs.exists(filename);
}

bool StorageManager::saveTodos(TodoManager& manager) {
  String json = manager.getTodosJSON();
  bool result = saveFile(TODOS_FILE, json);
  
  if (result && DEBUG_SERIAL) {
    Serial.println("TODOs saved successfully");
  }
  
  return result;
}

bool StorageManager::loadTodos(TodoManager& manager) {
  String json = loadFile(TODOS_FILE);
  
  if (json.length() == 0) {
    if (DEBUG_SERIAL) {
      Serial.println("No saved TODOs found");
    }
    return false;
  }
  
  bool result = manager.loadFromJSON(json);
  
  if (result && DEBUG_SERIAL) {
    Serial.print("Loaded ");
    Serial.print(manager.getCount());
    Serial.println(" TODOs from storage");
  }
  
  return result;
}

bool StorageManager::backupTodos(TodoManager& manager) {
  // Create backup with timestamp
  String backupFile = "/todos_backup.json";
  String json = manager.getTodosJSON();
  
  bool result = saveFile(backupFile.c_str(), json);
  
  if (result && DEBUG_SERIAL) {
    Serial.println("TODOs backed up successfully");
  }
  
  return result;
}

bool StorageManager::restoreTodos(TodoManager& manager) {
  String backupFile = "/todos_backup.json";
  
  if (!fileExists(backupFile.c_str())) {
    if (DEBUG_SERIAL) {
      Serial.println("No backup found");
    }
    return false;
  }
  
  String json = loadFile(backupFile.c_str());
  bool result = manager.loadFromJSON(json);
  
  if (result) {
    // Save restored TODOs to main file
    saveTodos(manager);
    
    if (DEBUG_SERIAL) {
      Serial.println("TODOs restored from backup");
    }
  }
  
  return result;
}

bool StorageManager::saveConfig(const char* key, const String& value) {
  String filename = String("/config_") + key + ".txt";
  return saveFile(filename.c_str(), value);
}

String StorageManager::loadConfig(const char* key) {
  String filename = String("/config_") + key + ".txt";
  return loadFile(filename.c_str());
}

uint32_t StorageManager::getSize() {
  if (!initialized) return 0;
  return flash.size();
}

uint32_t StorageManager::getFreeSpace() {
  if (!initialized) return 0;
  
  // This is an approximation
  // Real free space calculation would require filesystem analysis
  return flash.size() / 2;  // Rough estimate
}

void StorageManager::printInfo() {
  if (!DEBUG_SERIAL || !initialized) return;
  
  Serial.println("=== Storage Info ===");
  Serial.print("Total size: ");
  Serial.print(getSize() / 1024);
  Serial.println(" KB");
  
  Serial.print("Estimated free: ");
  Serial.print(getFreeSpace() / 1024);
  Serial.println(" KB");
  
  // List files
  Serial.println("Files:");
  File root = fatfs.open("/");
  if (root) {
    File file = root.openNextFile();
    while (file) {
      Serial.print("  - ");
      Serial.print(file.name());
      Serial.print(" (");
      Serial.print(file.size());
      Serial.println(" bytes)");
      file.close();
      file = root.openNextFile();
    }
    root.close();
  }
  
  Serial.println("==================");
}

bool StorageManager::loadRuntimeConfig(RuntimeConfig& config) {
  // Initialize with defaults
  strcpy(config.wifi_ssid, "");
  strcpy(config.wifi_password, "");
  config.server_port = DEFAULT_SERVER_PORT;
  config.max_todos = DEFAULT_MAX_TODOS;
  config.max_todo_length = DEFAULT_MAX_TODO_TEXT_LENGTH;
  strcpy(config.todos_file, DEFAULT_TODOS_FILE);
  config.matrix_brightness = DEFAULT_MATRIX_BRIGHTNESS;
  config.scroll_speed = DEFAULT_SCROLL_SPEED;
  config.animation_speed = DEFAULT_ANIMATION_SPEED;
  config.wifi_retry_delay = DEFAULT_WIFI_RETRY_DELAY;
  config.wifi_max_retries = DEFAULT_WIFI_MAX_RETRIES;
  config.enable_scrolling = true;
  config.enable_animations = true;
  config.enable_auto_reconnect = true;
  
  // Load secrets
  bool secrets_loaded = loadSecretsFile(config);
  
  // Load config
  bool config_loaded = loadConfigFile(config);
  
  return secrets_loaded;  // Must have secrets to work
}

bool StorageManager::loadSecretsFile(RuntimeConfig& config) {
  if (!initialized) return false;
  
  String json = loadFile(SECRETS_FILE);
  if (json.length() == 0) {
    if (DEBUG_SERIAL) {
      Serial.println("ERROR: secrets.json not found!");
      Serial.println("Create secrets.json from secrets.json.example");
    }
    return false;
  }
  
  StaticJsonDocument<256> doc;
  DeserializationError error = deserializeJson(doc, json);
  
  if (error) {
    if (DEBUG_SERIAL) {
      Serial.print("Failed to parse secrets.json: ");
      Serial.println(error.c_str());
    }
    return false;
  }
  
  // Extract WiFi credentials
  if (doc.containsKey("wifi_ssid")) {
    strlcpy(config.wifi_ssid, doc["wifi_ssid"], sizeof(config.wifi_ssid));
  }
  if (doc.containsKey("wifi_password")) {
    strlcpy(config.wifi_password, doc["wifi_password"], sizeof(config.wifi_password));
  }
  
  return true;
}

bool StorageManager::loadConfigFile(RuntimeConfig& config) {
  if (!initialized) return false;
  
  String json = loadFile(CONFIG_FILE);
  if (json.length() == 0) {
    if (DEBUG_SERIAL) {
      Serial.println("config.json not found, using defaults");
    }
    return false;
  }
  
  StaticJsonDocument<512> doc;
  DeserializationError error = deserializeJson(doc, json);
  
  if (error) {
    if (DEBUG_SERIAL) {
      Serial.print("Failed to parse config.json: ");
      Serial.println(error.c_str());
    }
    return false;
  }
  
  // Load all configuration values
  if (doc.containsKey("server_port")) config.server_port = doc["server_port"];
  if (doc.containsKey("max_todos")) config.max_todos = doc["max_todos"];
  if (doc.containsKey("max_todo_length")) config.max_todo_length = doc["max_todo_length"];
  if (doc.containsKey("todos_file")) {
    strlcpy(config.todos_file, doc["todos_file"], sizeof(config.todos_file));
  }
  if (doc.containsKey("matrix_brightness")) config.matrix_brightness = doc["matrix_brightness"];
  if (doc.containsKey("scroll_speed")) config.scroll_speed = doc["scroll_speed"];
  if (doc.containsKey("animation_speed")) config.animation_speed = doc["animation_speed"];
  if (doc.containsKey("wifi_retry_delay")) config.wifi_retry_delay = doc["wifi_retry_delay"];
  if (doc.containsKey("wifi_max_retries")) config.wifi_max_retries = doc["wifi_max_retries"];
  if (doc.containsKey("enable_scrolling")) config.enable_scrolling = doc["enable_scrolling"];
  if (doc.containsKey("enable_animations")) config.enable_animations = doc["enable_animations"];
  if (doc.containsKey("enable_auto_reconnect")) config.enable_auto_reconnect = doc["enable_auto_reconnect"];
  
  return true;
}

#endif