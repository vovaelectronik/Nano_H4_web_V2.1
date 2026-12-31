//##### INTERFACE_WEB.CPP #####
#include "interface_web.h"
#include "interface_LCD.h"
#include "config_setup.h"
#include "globals.h"
#include "gcode.h"
#include "indexhtml.h"
#include <FS.h>
#include <LittleFS.h>

CircleBuffer inBuffer;
CircleBuffer outBuffer;
WebServer server(80);
WebSocketsServer webSocket(81);
String wifiStatus = "No WiFi";
unsigned long wifiStatusMillis = 0;

// --- Circle Buffer Utility Functions ---
void initBuffer(CircleBuffer* b, size_t size) {
  b->size = size;
  b->buffer = (char*)malloc(size);
  b->head = 0;
  b->tail = 0;
}

void clearBuffer(CircleBuffer* b) {
  b->head = 0;
  b->tail = 0;
}

bool bufferAvailable(CircleBuffer* b) {
  return b->head != b->tail;
}

bool writeBuffer(CircleBuffer* b, char c) {
  if ((b->head + 1) % b->size == b->tail) return false;
  b->buffer[b->head] = c;
  b->head = (b->head + 1) % b->size;
  return true;
}

bool writeBuffer(CircleBuffer* b, const char* str) {
  while (*str) {
    if (!writeBuffer(b, *str++)) return false;
  }
  return true;
}

bool writeBuffer(CircleBuffer* b, const String& str) {
  return writeBuffer(b, str.c_str());
}

bool writeBuffer(CircleBuffer* b, float f, int precision) {
  char buffer[16];
  dtostrf(f, 0, precision, buffer);
  return writeBuffer(b, buffer);
}

char shiftBuffer(CircleBuffer* b) {
  if (b->head == b->tail) return 0;
  char c = b->buffer[b->tail];
  b->tail = (b->tail + 1) % b->size;
  return c;
}

// --- Web Handler Functions ---
void handleWebSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  if (type == WStype_TEXT) {
    for (size_t i = 0; i < length; i++) {
      writeBuffer(&inBuffer, payload[i]);
    }
  }
}

void handleClientRequests() {
  server.send(200, "text/html", indexhtml);
}

void handleStatus() {
  server.send(200, "text/plain", "LittleFS.freeSpace=" + String(LittleFS.totalBytes() - LittleFS.usedBytes()) + "\n");
}

void setWiFiStatus(const String& status) {
  wifiStatus = status;
  wifiStatusMillis = millis();
}

// --- Main Web Interface Task ---
void taskWiFi(void *param) {
  // --- НАЧАЛО ОБНОВЛЕННОЙ ЗАМЕНЫ ---
  WiFi.disconnect(true);
  vTaskDelay(pdMS_TO_TICKS(100));

  // 1. Активируем ГИБРИДНЫЙ режим
  WiFi.mode(WIFI_AP_STA);

  // 2. Задаем СВОИ СТАТИЧНЫЕ данные для точки доступа станка
  // Измените эти строчки на те, что вам нравятся (пароль от 8 символов)
  const char* AP_SSID = "BELING_&_LUBKE"; 
  const char* AP_PASS = "08081975";         

  // Поднимаем собственную сеть станка со своими уникальными логином и паролем
  WiFi.softAP(AP_SSID, AP_PASS);

  // 3. ПАРАЛЛЕЛЬНО пытаемся подключиться к домашнему роутеру
  // Данные роутера будут браться из меню экрана (wifiSSID и wifiPassword)
  WiFi.begin(wifiSSID.c_str(), wifiPassword.c_str());
  setWiFiStatus("Connecting...");

  // Ждем подключения к роутеру не более 12 секунд
  for (int i = 0; i < 12; i++) {
    if (WiFi.status() == WL_CONNECTED) break;
    vTaskDelay(pdMS_TO_TICKS(1000));
  }

  // 4. Проверяем статус подключения к домашней сети
  if (WiFi.status() == WL_CONNECTED) {
    // Если подключился к роутеру, пишем на экране его IP
    setWiFiStatus("IP: " + WiFi.localIP().toString());
    lcdHashLine1 = lcdHashLine3 = LCD_HASH_INITIAL;
  } else {
    // Если роутер не найден, пишем стандартный IP точки доступа станка
    setWiFiStatus("AP: 192.168.4.1");
    lcdHashLine1 = lcdHashLine3 = LCD_HASH_INITIAL;
  }
// --- КОНЕЦ ОБНОВЛЕННОЙ ЗАМЕНЫ ---

  initBuffer(&inBuffer, 1024);
  initBuffer(&outBuffer, 1024);

  server.on("/", handleClientRequests);
  server.on("/gcode/add", HTTP_POST, handleGcodeAdd);
  server.on("/gcode/list", HTTP_GET, handleGcodeList);
  server.on("/gcode/get", HTTP_GET, handleGcodeGet);
  server.on("/gcode/remove", HTTP_POST, handleGcodeRemove);
  server.on("/status", HTTP_GET, handleStatus);
  server.begin();

  webSocket.begin();
  webSocket.onEvent(handleWebSocketEvent);

  while (emergencyStop == ESTOP_NONE) {
    if (!optionWifiEnable) {
      server.close();      
      WiFi.disconnect(true); 
      WiFi.mode(WIFI_OFF);   
      setWiFiStatus("WiFi Off");
      
      // Вместо убийства задачи, уводим её в бесконечный цикл ожидания
      while(!optionWifiEnable) {
        vTaskDelay(pdMS_TO_TICKS(1000)); // Спим по 1 секунде и проверяем флаг включения
      }
      
      // Если пользователь снова включил Wi-Fi кнопкой Step — перезапускаем контроллер программно, 
      // либо пишем код инициализации заново. Но проще и надежнее дать плате перезагрузиться именно при ВКЛЮЧЕНИИ.
      ESP.restart(); 
    }

    server.handleClient();
    webSocket.loop();

    if (bufferAvailable(&outBuffer)) {
      String outData = "";
      while (bufferAvailable(&outBuffer)) {
        outData += shiftBuffer(&outBuffer);
      }
      webSocket.broadcastTXT(outData);
    }
    taskYIELD();
  }
  vTaskDelete(NULL);
}


//##### INTERFACE_WEB.CPP #####
