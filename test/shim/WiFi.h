// Shim de la red para probar mailbox.cpp sin radio: todo compila y nunca hay conexion.
#pragma once
#include <string>
#include "Arduino.h"

struct String : std::string {
  using std::string::string;
  String() {}
  String(const std::string &s) : std::string(s) {}
  explicit String(uint32_t v) : std::string(std::to_string(v)) {}
  bool startsWith(const char *s) const { return rfind(s, 0) == 0; }
  bool endsWith(const char *s) const { size_t n = strlen(s); return size() >= n && !compare(size() - n, n, s); }
  int indexOf(char c, int a = 0) const { size_t i = find(c, a); return i == npos ? -1 : (int)i; }
  int lastIndexOf(char c) const { size_t i = rfind(c); return i == npos ? -1 : (int)i; }
  String substring(int a, int b = -1) const { return String(substr(a, b < 0 ? npos : b - a)); }
  void concat(const char *s, size_t n) { append(s, n); }
};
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
  int getSize() { return 0; }
  WiFiClient *getStreamPtr() { return nullptr; }
  void end() {}
};
enum { WL_CONNECTED = 3 };
struct MockWiFi { int status() { return 0; } };
static MockWiFi WiFi;

typedef void *SemaphoreHandle_t;
#define portMAX_DELAY 0
inline SemaphoreHandle_t xSemaphoreCreateMutex() { return nullptr; }
inline void xSemaphoreTake(SemaphoreHandle_t, int) {}
inline void xSemaphoreGive(SemaphoreHandle_t) {}
inline void delay(uint32_t) {}
inline uint32_t esp_random() { static uint32_t v = 1; return v = v * 1664525u + 1013904223u; }
