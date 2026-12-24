// Shim minimo de Arduino.h para ejecutar la logica del firmware en el host.
// Solo cubre lo que usan pet.cpp / i18n.cpp. El reloj es falso y controlable
// para que los tests sean deterministas.
#pragma once
#include <math.h>  // el Arduino.h de verdad lo trae: con GCC en Linux nadie mas lo mete
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

// ---- reloj falso -----------------------------------------------------------
uint32_t millis();
void mockSetMillis(uint32_t ms);
void mockAdvanceMillis(uint32_t ms);
inline uint32_t micros() { return millis() * 1000; }
extern uint32_t gMockDelay;  // lo que se ha pedido esperar, en total
extern void (*gMockOnDelay)(uint32_t);  // lo que pasa mientras tanto (test/whole); sin el, solo se apunta y el reloj no se mueve
inline void delay(uint32_t ms) { gMockDelay += ms; if (gMockOnDelay) gMockOnDelay(ms); }

// ---- random determinista (misma semantica que Arduino: [0, howbig) ) -------
long random(long howbig);
long random(long howsmall, long howbig);
void randomSeed(unsigned long seed);
// fuerza el siguiente/los siguientes random() a un valor fijo (para tests)
void mockForceRandom(long value);   // todos los random() devuelven value
void mockClearForcedRandom();

// ---- String ----------------------------------------------------------------
class String : public std::string {
public:
  using std::string::string;
  String() {}
  String(const std::string &s) : std::string(s) {}
  explicit String(uint32_t v) : std::string(std::to_string(v)) {}
  explicit String(int v) : std::string(std::to_string(v)) {}
  explicit String(char c) : std::string(1, c) {}
  bool startsWith(const char *s) const { return rfind(s, 0) == 0; }
  bool endsWith(const char *s) const { size_t n = strlen(s); return size() >= n && !compare(size() - n, n, s); }
  int indexOf(char c, int a = 0) const { size_t i = find(c, a); return i == npos ? -1 : (int)i; }
  int indexOf(const char *s) const { size_t i = find(s); return i == npos ? -1 : (int)i; }
  int lastIndexOf(char c) const { size_t i = rfind(c); return i == npos ? -1 : (int)i; }
  String substring(int a, int b = -1) const { return String(substr(a, b < 0 ? npos : b - a)); }
  void concat(const char *s, size_t n) { append(s, n); }
  bool concat(const char *s) { append(s); return true; }
  size_t write(uint8_t c) { push_back((char)c); return 1; }  // para ArduinoJson
  size_t write(const uint8_t *s, size_t n) { append((const char *)s, n); return n; }
  void trim() { erase(find_last_not_of(" \t\r\n") + 1); erase(0, find_first_not_of(" \t\r\n")); }
  void replace(const std::string &a, const std::string &b) {
    for (size_t i = 0; !a.empty() && (i = find(a, i)) != npos; i += b.size()) std::string::replace(i, a.size(), b);
  }
  float toFloat() const { return strtof(c_str(), nullptr); }
  long toInt() const {  // en la placa long es de 32 bits, y se queda en el tope
    long v = strtol(c_str(), nullptr, 10);
    return v > INT32_MAX ? INT32_MAX : v < INT32_MIN ? INT32_MIN : v;
  }
};

// ---- Serial ----------------------------------------------------------------
struct MockSerial {
  int printf(const char *fmt, ...);
  void print(const char *s);
  void println(const char *s = "");
  void print(const std::string &s) { print(s.c_str()); }
  void println(const std::string &s) { println(s.c_str()); }
  int available();
  std::string readStringUntil(char fin);  // hasta esa letra (que se la queda)
  size_t write(const uint8_t *src, size_t n);
  void flush() {}
  void setTxTimeoutMs(uint32_t) {}
  void setRxBufferSize(size_t) {}
  void begin(unsigned long);
  size_t readBytes(uint8_t *dst, size_t n);  // lo que haya; si no llega, pasa el tiempo de espera
  void setTimeout(unsigned long ms);
};
extern MockSerial Serial;
void mockSerialSilence(bool quiet);
void mockSerialInput(const std::string &bytes);  // lo que mandara el ordenador (tira lo que quedara de antes)
size_t mockSerialPending();                      // lo que aun no se ha leido
uint32_t mockSerialTimeout();
extern uint32_t gMockSerialLineMs;  // lo que tarda en leerse una orden (la placa no la lee en 0 ms)
void mockSerialCapture(bool on);  // guarda lo que se escribe (empieza de cero)
std::string mockSerialOutput();   // y lo devuelve

// ---- memoria ---------------------------------------------------------------
void *ps_malloc(size_t n);
void mockPsFailAt(int n);  // la n-esima reserva desde ahora falla (0: ninguna)
struct MockEsp {
  uint32_t getFreeHeap() { return 0; }
  uint32_t getMinFreeHeap() { return 0; }
  uint32_t getMinFreePsram() { return 0; }
  [[noreturn]] void restart();  // lanza MockReboot (la recoge test/whole)
  uint32_t getMaxAllocHeap() { return 0; }
  uint32_t getFreePsram() { return 0; }
  uint32_t getMaxAllocPsram() { return 0; }
};
extern MockEsp ESP;
struct MockReboot {};
const char *mockSerialLast();  // lo ultimo de printf, aunque este callado

// ---- cerrojos (en la placa tambien vienen con Arduino.h) ---------------------
typedef void *SemaphoreHandle_t;
#define portMAX_DELAY 0xFFFFFFFFu
extern int gMockTaken;  // cuantos hay cogidos
SemaphoreHandle_t xSemaphoreCreateMutex();
// abort(), porque la placa se podria quedar colgada: coger dos veces el mismo, o dos en un orden y otra vez al reves
int xSemaphoreTake(SemaphoreHandle_t m, uint32_t ms);
void xSemaphoreGive(SemaphoreHandle_t m);
extern int (*gMockTake)(SemaphoreHandle_t m, uint32_t ms);  // con dos tareas (test/whole), los lleva quien las turna
extern void (*gMockGive)(SemaphoreHandle_t m);

// ---- utilidades ------------------------------------------------------------
template <class T> static inline T min(T a, T b) { return a < b ? a : b; }
template <class T> static inline T max(T a, T b) { return a > b ? a : b; }
