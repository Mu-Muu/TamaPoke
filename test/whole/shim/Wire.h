// El bus I2C: el tactil contesta y el acelerometro tiene los registros que lee console.ino (board.cpp)
#pragma once
#include <stdint.h>
struct TwoWire {
  bool begin(int, int) { return true; }
  void setTimeOut(int) {}
  void beginTransmission(int addr);
  void write(uint8_t v);
  int endTransmission(bool = true);
  int requestFrom(int addr, int n);
  int read();
};
extern TwoWire Wire;
