#ifndef TODO_MANAGER_H
#define TODO_MANAGER_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include "config.h"

struct Todo {
  int id;
  char text[MAX_TODO_TEXT_LENGTH];
  bool done;
  bool active;
  int position;  // Order position (0 = first)
};

class TodoManager {
private:
  Todo todos[MAX_TODOS];
  int nextId;
  int todoCount;
  
  void compactPositions();  // Ensure positions are contiguous
  
  // Sanitize text to only contain displayable characters
  void sanitizeText(char* text) {
    if (!text) return;
    bool hadInvalid = false;
    for (int i = 0; text[i] != '\0'; i++) {
      if (text[i] < 32 || text[i] > 126) {
        text[i] = '?';  // Replace invalid chars with ?
        hadInvalid = true;
      }
    }
    if (hadInvalid && DEBUG_SERIAL) {
      Serial.println("Warning: Invalid characters replaced with '?'");
    }
  }
  
public:
  TodoManager();
  
  // CRUD Operations
  int addTodo(const char* text);
  bool deleteTodo(int id);
  bool toggleTodo(int id);
  bool updateTodo(int id, const char* text);
  bool reorderTodo(int id, int newPosition);
  
  // Query Operations
  Todo* getTodo(int id);
  Todo* getTodos() { return todos; }
  Todo* getTodoByPosition(int position);
  int getCount() { return todoCount; }
  int getActiveCount();
  int getDoneCount();
  
  // JSON Operations
  String getTodosJSON();
  bool loadFromJSON(const String& json);
  
  // Utility Functions
  void clear();
  void sortByPosition();
};

// Implementation
TodoManager::TodoManager() : nextId(1), todoCount(0) {
  clear();
}

void TodoManager::clear() {
  for (int i = 0; i < MAX_TODOS; i++) {
    todos[i].active = false;
    todos[i].done = false;
    todos[i].id = 0;
    todos[i].position = -1;
    todos[i].text[0] = '\0';
  }
  todoCount = 0;
  nextId = 1;
}

int TodoManager::addTodo(const char* text) {
  if (todoCount >= MAX_TODOS) return 0;
  
  // Find next available slot
  for (int i = 0; i < MAX_TODOS; i++) {
    if (!todos[i].active) {
      todos[i].id = nextId++;
      strncpy(todos[i].text, text, MAX_TODO_TEXT_LENGTH - 1);
      todos[i].text[MAX_TODO_TEXT_LENGTH - 1] = '\0';
      sanitizeText(todos[i].text);  // Sanitize after copying
      todos[i].done = false;
      todos[i].active = true;
      todos[i].position = todoCount;  // Add at end
      todoCount++;
      
      if (DEBUG_SERIAL) {
        Serial.print("Added TODO: ");
        Serial.print(text);
        Serial.print(" at position ");
        Serial.println(todos[i].position);
      }
      
      return todos[i].id;
    }
  }
  return 0;
}

bool TodoManager::deleteTodo(int id) {
  for (int i = 0; i < MAX_TODOS; i++) {
    if (todos[i].active && todos[i].id == id) {
      int deletedPosition = todos[i].position;
      todos[i].active = false;
      todoCount--;
      
      // Shift positions of items after deleted one
      for (int j = 0; j < MAX_TODOS; j++) {
        if (todos[j].active && todos[j].position > deletedPosition) {
          todos[j].position--;
        }
      }
      
      if (DEBUG_SERIAL) {
        Serial.print("Deleted TODO: ");
        Serial.println(id);
      }
      
      return true;
    }
  }
  return false;
}

bool TodoManager::toggleTodo(int id) {
  for (int i = 0; i < MAX_TODOS; i++) {
    if (todos[i].active && todos[i].id == id) {
      todos[i].done = !todos[i].done;
      
      if (DEBUG_SERIAL) {
        Serial.print("Toggled TODO: ");
        Serial.print(id);
        Serial.print(" - ");
        Serial.println(todos[i].done ? "DONE" : "ACTIVE");
      }
      
      return true;
    }
  }
  return false;
}

bool TodoManager::updateTodo(int id, const char* text) {
  for (int i = 0; i < MAX_TODOS; i++) {
    if (todos[i].active && todos[i].id == id) {
      strncpy(todos[i].text, text, MAX_TODO_TEXT_LENGTH - 1);
      todos[i].text[MAX_TODO_TEXT_LENGTH - 1] = '\0';
      sanitizeText(todos[i].text);  // Sanitize after copying
      
      if (DEBUG_SERIAL) {
        Serial.print("Updated TODO: ");
        Serial.print(id);
        Serial.print(" to: ");
        Serial.println(text);
      }
      
      return true;
    }
  }
  return false;
}

bool TodoManager::reorderTodo(int id, int newPosition) {
  if (newPosition < 0 || newPosition >= todoCount) return false;
  
  Todo* todo = getTodo(id);
  if (!todo) return false;
  
  int oldPosition = todo->position;
  
  if (oldPosition == newPosition) return true;  // No change needed
  
  // Reorder: shift other items
  if (newPosition < oldPosition) {
    // Moving up - shift items down
    for (int i = 0; i < MAX_TODOS; i++) {
      if (todos[i].active && todos[i].position >= newPosition && todos[i].position < oldPosition) {
        todos[i].position++;
      }
    }
  } else {
    // Moving down - shift items up
    for (int i = 0; i < MAX_TODOS; i++) {
      if (todos[i].active && todos[i].position > oldPosition && todos[i].position <= newPosition) {
        todos[i].position--;
      }
    }
  }
  
  todo->position = newPosition;
  
  if (DEBUG_SERIAL) {
    Serial.print("Reordered TODO ");
    Serial.print(id);
    Serial.print(" from position ");
    Serial.print(oldPosition);
    Serial.print(" to ");
    Serial.println(newPosition);
  }
  
  return true;
}

Todo* TodoManager::getTodo(int id) {
  for (int i = 0; i < MAX_TODOS; i++) {
    if (todos[i].active && todos[i].id == id) {
      return &todos[i];
    }
  }
  return nullptr;
}

Todo* TodoManager::getTodoByPosition(int position) {
  for (int i = 0; i < MAX_TODOS; i++) {
    if (todos[i].active && todos[i].position == position) {
      return &todos[i];
    }
  }
  return nullptr;
}

int TodoManager::getActiveCount() {
  int count = 0;
  for (int i = 0; i < MAX_TODOS; i++) {
    if (todos[i].active && !todos[i].done) count++;
  }
  return count;
}

int TodoManager::getDoneCount() {
  int count = 0;
  for (int i = 0; i < MAX_TODOS; i++) {
    if (todos[i].active && todos[i].done) count++;
  }
  return count;
}

void TodoManager::sortByPosition() {
  // Bubble sort by position
  for (int i = 0; i < MAX_TODOS - 1; i++) {
    for (int j = 0; j < MAX_TODOS - i - 1; j++) {
      if (todos[j].active && todos[j + 1].active) {
        if (todos[j].position > todos[j + 1].position) {
          Todo temp = todos[j];
          todos[j] = todos[j + 1];
          todos[j + 1] = temp;
        }
      }
    }
  }
}

void TodoManager::compactPositions() {
  // Sort by position first
  sortByPosition();
  
  // Reassign positions to be contiguous
  int pos = 0;
  for (int i = 0; i < MAX_TODOS; i++) {
    if (todos[i].active) {
      todos[i].position = pos++;
    }
  }
}

String TodoManager::getTodosJSON() {
  JsonDocument doc;
  JsonArray todosArray = doc["todos"].to<JsonArray>();
  
  // Sort by position before returning
  sortByPosition();
  
  int active = 0;
  int done = 0;
  
  for (int i = 0; i < MAX_TODOS; i++) {
    if (todos[i].active) {
      JsonObject todo = todosArray.add<JsonObject>();
      todo["id"] = todos[i].id;
      todo["text"] = todos[i].text;
      todo["done"] = todos[i].done;
      todo["position"] = todos[i].position;
      
      if (todos[i].done) done++;
      else active++;
    }
  }
  
  JsonObject stats = doc["stats"].to<JsonObject>();
  stats["total"] = todoCount;
  stats["active"] = active;
  stats["done"] = done;
  
  String json;
  serializeJson(doc, json);
  return json;
}

bool TodoManager::loadFromJSON(const String& json) {
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, json);
  
  if (error) {
    if (DEBUG_SERIAL) {
      Serial.print("Failed to parse JSON: ");
      Serial.println(error.c_str());
    }
    return false;
  }
  
  clear();
  
  JsonArray todosArray = doc["todos"];
  for (JsonObject todo : todosArray) {
    int id = todo["id"];
    const char* text = todo["text"];
    bool done = todo["done"];
    int position = todo["position"] | todoCount;  // Default to end if not specified
    
    for (int i = 0; i < MAX_TODOS; i++) {
      if (!todos[i].active) {
        todos[i].id = id;
        strncpy(todos[i].text, text, MAX_TODO_TEXT_LENGTH - 1);
        todos[i].text[MAX_TODO_TEXT_LENGTH - 1] = '\0';
        sanitizeText(todos[i].text);  // Sanitize when loading from JSON
        todos[i].done = done;
        todos[i].active = true;
        todos[i].position = position;
        todoCount++;
        
        if (id >= nextId) {
          nextId = id + 1;
        }
        break;
      }
    }
  }
  
  // Ensure positions are valid
  compactPositions();
  
  if (DEBUG_SERIAL) {
    Serial.print("Loaded ");
    Serial.print(todoCount);
    Serial.println(" TODOs from JSON");
  }
  
  return true;
}

#endif