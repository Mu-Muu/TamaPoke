// El Arduino.h de las pruebas (test/shim) y lo que ademas piden los .ino y la libreria de la pantalla
#pragma once
#include <math.h>
#include <stdarg.h>
#include <algorithm>
#include <type_traits>
#include "../../shim/Arduino.h"

#define PROGMEM
#define IRAM_ATTR
#define F(s) s
#define HIGH 1
#define LOW 0
#define INPUT 1
#define OUTPUT 3
#define INPUT_PULLUP 5
#define FALLING 2
#define PI 3.1415926535897932384626433832795
#define pgm_read_byte(p) (*(const uint8_t *)(p))
#define pgm_read_word(p) (*(const uint16_t *)(p))
#define pgm_read_dword(p) (*(const uint32_t *)(p))
#define pgm_read_pointer(p) (*(p))
class __FlashStringHelper;
typedef uint8_t byte;

template <class A, class B> auto min(A a, B b) { return a < b ? a : b; }
template <class A, class B> auto max(A a, B b) { return a > b ? a : b; }
template <class T, class A, class B> auto constrain(T v, A a, B b) { return v < a ? a : v > b ? b : v; }
inline long map(long x, long a, long b, long c, long d) { return (x - a) * (d - c) / (b - a) + c; }
inline void delayMicroseconds(uint32_t) {}
inline void yield() {}
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
int digitalRead(int pin);
inline int digitalPinToInterrupt(int pin) { return pin; }
void attachInterrupt(int pin, void (*isr)(), int modo);
uint32_t esp_random();
inline unsigned uxTaskGetStackHighWaterMark(void *) { return 4096; }
