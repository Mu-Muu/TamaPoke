// Shim minimo de Arduino.h para ejecutar la logica del firmware en el host.
// Solo cubre lo que usan pet.cpp / i18n.cpp. El reloj es falso y controlable
// para que los tests sean deterministas.
#pragma once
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
extern uint32_t gMockDelay;  // lo que se ha pedido esperar, en total (el reloj no se mueve)
inline void delay(uint32_t ms) { gMockDelay += ms; }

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
  bool startsWith(const char *s) const { return rfind(s, 0) == 0; }
  bool endsWith(const char *s) const { size_t n = strlen(s); return size() >= n && !compare(size() - n, n, s); }
  int indexOf(char c, int a = 0) const { size_t i = find(c, a); return i == npos ? -1 : (int)i; }
  int indexOf(const char *s) const { size_t i = find(s); return i == npos ? -1 : (int)i; }
  int lastIndexOf(char c) const { size_t i = rfind(c); return i == npos ? -1 : (int)i; }
  String substring(int a, int b = -1) const { return String(substr(a, b < 0 ? npos : b - a)); }
  void concat(const char *s, size_t n) { append(s, n); }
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
  void begin(unsigned long);
  size_t readBytes(uint8_t *dst, size_t n);  // lo que haya; si no llega, pasa el tiempo de espera
  void setTimeout(unsigned long ms);
};
extern MockSerial Serial;
void mockSerialSilence(bool quiet);
void mockSerialInput(const std::string &bytes);  // lo que mandara el ordenador (tira lo que quedara de antes)
size_t mockSerialPending();                      // lo que aun no se ha leido
uint32_t mockSerialTimeout();
void mockSerialCapture(bool on);  // guarda lo que se escribe (empieza de cero)
std::string mockSerialOutput();   // y lo devuelve

// ---- memoria ---------------------------------------------------------------
void *ps_malloc(size_t n);
void mockPsFailAt(int n);  // la n-esima reserva desde ahora falla (0: ninguna)
struct MockEsp {
  uint32_t getFreeHeap() { return 0; }
  uint32_t getMaxAllocHeap() { return 0; }
  uint32_t getFreePsram() { return 0; }
  uint32_t getMaxAllocPsram() { return 0; }
};
extern MockEsp ESP;
const char *mockSerialLast();  // lo ultimo de printf, aunque este callado

// ---- cerrojos (en la placa tambien vienen con Arduino.h) ---------------------
typedef void *SemaphoreHandle_t;
#define portMAX_DELAY 0
extern int gMockTaken;  // cuantos hay cogidos
SemaphoreHandle_t xSemaphoreCreateMutex();
// abort(), porque la placa se podria quedar colgada: coger dos veces el mismo, o dos en un orden y otra vez al reves
void xSemaphoreTake(SemaphoreHandle_t m, int);
void xSemaphoreGive(SemaphoreHandle_t m);

// ---- utilidades ------------------------------------------------------------
template <class T> static inline T min(T a, T b) { return a < b ? a : b; }
template <class T> static inline T max(T a, T b) { return a > b ? a : b; }
