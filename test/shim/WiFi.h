// Shim de la red para probar mailbox.cpp sin radio: todo compila y nunca hay conexion.
#pragma once
#include "Arduino.h"
#include <functional>
#include <string>

struct WiFiClient {
  int available() { return 0; }
  bool connected() { return false; }
  int read(uint8_t *, int) { return 0; }
};
struct WiFiClientSecure : WiFiClient { void setInsecure() {} };
// lo que contesta la red (metodo, url); sin poner, no hay
inline std::function<int(const std::string &, const std::string &)> gMockHttp;
struct HTTPClient {
  std::string url;
  void setTimeout(int) {}
  void setUserAgent(const char *) {}
  void useHTTP10(bool) {}
  bool begin(WiFiClient &, const String &u) { url = u.c_str(); return (bool)gMockHttp; }
  void addHeader(const char *, const char *) {}
  int POST(const String &) { return gMockHttp("POST", url); }
  int GET() { return gMockHttp("GET", url); }
  int sendRequest(const char *m, uint8_t *, size_t) { return gMockHttp(m, url); }
  int getSize() { return 0; }
  WiFiClient *getStreamPtr() { return nullptr; }
  void end() {}
};
enum { WL_CONNECTED = 3 };
struct MockWiFi {
  int status() { return gMockHttp ? WL_CONNECTED : 0; }
  void setSleep(bool) {}
  void mode(int) {}
  void disconnect(bool, bool) {}
  void macAddress(uint8_t *m) { memset(m, 2, 6); }
};
static MockWiFi WiFi;

inline uint32_t esp_random() { static uint32_t v = 1; return v = v * 1664525u + 1013904223u; }
