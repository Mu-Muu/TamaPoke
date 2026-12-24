// Shim de la red para probar mailbox.cpp sin radio: todo compila y nunca hay conexion.
#pragma once
#include "Arduino.h"

struct WiFiClient {
  int available() { return 0; }
  bool connected() { return false; }
  int read(uint8_t *, int) { return 0; }
};
struct WiFiClientSecure : WiFiClient { void setInsecure() {} };
struct HTTPClient {
  void setTimeout(int) {}
  void setUserAgent(const char *) {}
  void useHTTP10(bool) {}
  bool begin(WiFiClient &, const String &) { return false; }
  void addHeader(const char *, const char *) {}
  int POST(const String &) { return -1; }
  int GET() { return -1; }
  int sendRequest(const char *, uint8_t *, size_t) { return -1; }
  int getSize() { return 0; }
  WiFiClient *getStreamPtr() { return nullptr; }
  void end() {}
};
enum { WL_CONNECTED = 3 };
struct MockWiFi {
  int status() { return 0; }
  void setSleep(bool) {}
  void mode(int) {}
  void disconnect(bool, bool) {}
  void macAddress(uint8_t *m) { memset(m, 2, 6); }
};
static MockWiFi WiFi;

inline uint32_t esp_random() { static uint32_t v = 1; return v = v * 1664525u + 1013904223u; }
