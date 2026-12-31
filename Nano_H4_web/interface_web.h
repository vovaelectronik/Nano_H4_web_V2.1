//##### INTERFACE_WEB.H #####
#ifndef   INTERFACE_WEB_H
#define   INTERFACE_WEB_H

#include <Arduino.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <WiFi.h>
#include "types.h" 

// Web Interface
extern CircleBuffer inBuffer;
extern CircleBuffer outBuffer;
extern String wifiStatus;
extern unsigned long wifiStatusMillis;
extern WebServer server;
extern WebSocketsServer webSocket;

// --- Circle Buffer Utility Functions ---
bool bufferAvailable(CircleBuffer* b);
bool writeBuffer(CircleBuffer* b, char c);
bool writeBuffer(CircleBuffer* b, const char* str);
bool writeBuffer(CircleBuffer* b, const String& str);
bool writeBuffer(CircleBuffer* b, float f, int precision);
char shiftBuffer(CircleBuffer* b);
void initBuffer(CircleBuffer* b, size_t size);
void clearBuffer(CircleBuffer* b);

// --- Web Handler Function Declarations ---
// These are the functions called by the WebServer object.
void handleWebSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length);
void handleClientRequests();
void handleStatus();
void setWiFiStatus(const String& status);

// --- Main Web Interface Task ---
void taskWiFi(void *param);


#endif
//##### INTERFACE_WEB.H #####
