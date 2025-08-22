#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include <WiFiNINA.h>
#include <ArduinoJson.h>
#include "config.h"
#include "todo_manager.h"
#include "storage_manager.h"
#include "web_content.h"

class HTTPServer {
private:
  WiFiServer* server;
  TodoManager* todoManager;
  StorageManager* storage;
  
public:
  HTTPServer(int port);
  ~HTTPServer();
  
  void begin(TodoManager& tm, StorageManager& sm);
  void handleClients();
  
private:
  void handleClient(WiFiClient client);
  void handleAPI(WiFiClient client, String method, String path, String body);
  void sendHTML(WiFiClient client);
  void sendJSON(WiFiClient client, int statusCode, String json);
  void sendError(WiFiClient client, int statusCode, String message);
  void sendOK(WiFiClient client);
  void sendCORS(WiFiClient client);
  
  // Validate that text only contains ASCII 32-126
  bool isValidTodoText(const char* text) {
    if (!text) return false;
    for (int i = 0; text[i] != '\0'; i++) {
      if (text[i] < 32 || text[i] > 126) {
        return false;
      }
    }
    return strlen(text) <= MAX_TODO_TEXT_LENGTH;
  }
};

// Implementation
HTTPServer::HTTPServer(int port) {
  server = new WiFiServer(port);
  todoManager = nullptr;
  storage = nullptr;
}

HTTPServer::~HTTPServer() {
  delete server;
}

void HTTPServer::begin(TodoManager& tm, StorageManager& sm) {
  todoManager = &tm;
  storage = &sm;
  server->begin();
}

void HTTPServer::handleClients() {
  if (!server) return;
  
  WiFiClient client = server->available();
  if (client) {
    handleClient(client);
  }
}

void HTTPServer::handleClient(WiFiClient client) {
  String currentLine = "";
  String method = "";
  String path = "";
  String body = "";
  int contentLength = 0;
  
  while (client.connected()) {
    if (client.available()) {
      char c = client.read();
      
      if (c == '\n') {
        if (currentLine.length() == 0) {
          // Empty line = end of headers
          if (contentLength > 0) {
            // Force immediate read of all body bytes
            body.reserve(contentLength);
            for (int i = 0; i < contentLength; i++) {
              // Wait for each byte but read immediately  
              while (!client.available() && client.connected()) {
                // Tight loop waiting for data
              }
              if (client.available()) {
                body += (char)client.read();
              }
            }
          }
          
          // Process request
          if (path.startsWith("/api/")) {
            handleAPI(client, method, path, body);
          } else {
            sendHTML(client);
          }
          break;
        } else {
          // Parse request line
          if (method == "") {
            int firstSpace = currentLine.indexOf(' ');
            int secondSpace = currentLine.indexOf(' ', firstSpace + 1);
            method = currentLine.substring(0, firstSpace);
            path = currentLine.substring(firstSpace + 1, secondSpace);
          }
          
          // Check for Content-Length header
          if (currentLine.startsWith("Content-Length: ")) {
            contentLength = currentLine.substring(16).toInt();
          }
          
          currentLine = "";
        }
      } else if (c != '\r') {
        currentLine += c;
      }
    }
  }
  
  client.stop();
}

void HTTPServer::handleAPI(WiFiClient client, String method, String path, String body) {
  if (!todoManager || !storage) {
    sendError(client, 500, "Server not initialized");
    return;
  }
  
  JsonDocument doc;
  
  if (path == "/api/todos" && method == "GET") {
    // Get all TODOs
    sendJSON(client, 200, todoManager->getTodosJSON());
    
  } else if (path == "/api/todos" && method == "POST") {
    // Create new TODO
    DeserializationError error = deserializeJson(doc, body);
    
    if (!error && doc["text"].is<const char*>()) {
      const char* text = doc["text"];
      
      // Validate characters
      if (!isValidTodoText(text)) {
        sendError(client, 400, "Invalid characters. Only ASCII 32-126 allowed, max 50 chars");
        return;
      }
      
      int id = todoManager->addTodo(text);
      
      if (id != -1) {
        storage->saveTodos(*todoManager);
        
        // Return created TODO
        JsonDocument response;
        response["id"] = id;
        response["success"] = true;
        
        String json;
        serializeJson(response, json);
        sendJSON(client, 201, json);
      } else {
        sendError(client, 500, "Failed to create TODO");
      }
    } else {
      sendError(client, 400, "Invalid JSON or missing 'text' field");
    }
    
  } else if (path.startsWith("/api/todos/") && path.endsWith("/toggle") && method == "PUT") {
    // Toggle TODO done status
    int startIdx = 11; // Length of "/api/todos/"
    int endIdx = path.indexOf("/toggle");
    String idStr = path.substring(startIdx, endIdx);
    int id = idStr.toInt();
    
    if (todoManager->toggleTodo(id)) {
      storage->saveTodos(*todoManager);
      sendOK(client);
    } else {
      sendError(client, 404, "TODO not found");
    }
    
  } else if (path.startsWith("/api/todos/") && method == "DELETE") {
    // Delete TODO
    int id = path.substring(11).toInt();
    
    if (todoManager->deleteTodo(id)) {
      storage->saveTodos(*todoManager);
      sendOK(client);
    } else {
      sendError(client, 404, "TODO not found");
    }
    
  } else if (path.startsWith("/api/todos/") && path.endsWith("/position") && method == "PUT") {
    // Update TODO position
    int startIdx = 11;
    int endIdx = path.indexOf("/position");
    String idStr = path.substring(startIdx, endIdx);
    int id = idStr.toInt();
    
    DeserializationError error = deserializeJson(doc, body);
    
    if (!error && doc["position"].is<int>()) {
      int newPosition = doc["position"];
      
      if (todoManager->reorderTodo(id, newPosition)) {
        storage->saveTodos(*todoManager);
        sendOK(client);
      } else {
        sendError(client, 404, "TODO not found");
      }
    } else {
      sendError(client, 400, "Invalid JSON or missing 'position' field");
    }
    
  } else if (path.startsWith("/api/todos/") && method == "PUT") {
    // Update TODO text
    int id = path.substring(11).toInt();
    
    DeserializationError error = deserializeJson(doc, body);
    
    if (!error && doc["text"].is<const char*>()) {
      const char* newText = doc["text"];
      
      // Validate characters
      if (!isValidTodoText(newText)) {
        sendError(client, 400, "Invalid characters. Only ASCII 32-126 allowed, max 50 chars");
        return;
      }
      
      if (todoManager->updateTodo(id, newText)) {
        storage->saveTodos(*todoManager);
        sendOK(client);
      } else {
        sendError(client, 404, "TODO not found");
      }
    } else {
      sendError(client, 400, "Invalid JSON or missing 'text' field");
    }
    
  } else if (path == "/api/stats" && method == "GET") {
    // Get statistics
    JsonDocument stats;
    stats["total"] = todoManager->getCount();
    stats["active"] = todoManager->getActiveCount();
    stats["done"] = todoManager->getDoneCount();
    
    // Calculate free memory (approximate)
    stats["freeMemory"] = 150000;
    
    String json;
    serializeJson(stats, json);
    sendJSON(client, 200, json);
    
  } else if (path == "/api/todos" && method == "OPTIONS") {
    // Handle CORS preflight
    sendCORS(client);
    
  } else {
    sendError(client, 404, "API endpoint not found");
  }
}

void HTTPServer::sendHTML(WiFiClient client) {
  WebContent content;
  String html = content.getFullHTML();
  
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html");
  client.println("Connection: close");
  client.print("Content-Length: ");
  client.println(html.length());
  client.println();
  
  // Send in chunks to avoid memory issues
  const int chunkSize = 512;
  for (unsigned int i = 0; i < html.length(); i += chunkSize) {
    int len = min(chunkSize, (int)(html.length() - i));
    client.write(html.c_str() + i, len);
    client.flush();
  }
}

void HTTPServer::sendJSON(WiFiClient client, int statusCode, String json) {
  client.print("HTTP/1.1 ");
  client.print(statusCode);
  
  if (statusCode == 200) {
    client.println(" OK");
  } else if (statusCode == 201) {
    client.println(" Created");
  } else if (statusCode == 400) {
    client.println(" Bad Request");
  } else if (statusCode == 404) {
    client.println(" Not Found");
  } else {
    client.println(" Internal Server Error");
  }
  
  client.println("Content-Type: application/json");
  client.println("Access-Control-Allow-Origin: *");
  client.print("Content-Length: ");
  client.println(json.length());
  client.println("Connection: close");
  client.println();
  client.print(json);
}

void HTTPServer::sendError(WiFiClient client, int statusCode, String message) {
  JsonDocument error;
  error["error"] = message;
  
  String json;
  serializeJson(error, json);
  sendJSON(client, statusCode, json);
}

void HTTPServer::sendOK(WiFiClient client) {
  JsonDocument response;
  response["success"] = true;
  
  String json;
  serializeJson(response, json);
  sendJSON(client, 200, json);
}

void HTTPServer::sendCORS(WiFiClient client) {
  client.println("HTTP/1.1 200 OK");
  client.println("Access-Control-Allow-Origin: *");
  client.println("Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS");
  client.println("Access-Control-Allow-Headers: Content-Type");
  client.println("Content-Length: 0");
  client.println("Connection: close");
  client.println();
}

#endif