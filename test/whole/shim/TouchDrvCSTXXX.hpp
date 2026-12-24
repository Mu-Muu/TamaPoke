#pragma once
#include "Wire.h"
struct TouchDrvCST92xx {
  bool begin(TwoWire &, int, int, int) { return true; }
  void setPins(int, int) {}
  void reset() {}
  void setMirrorXY(bool, bool) {}
  void setMaxCoordinates(int, int) {}
  uint8_t getPoint(int16_t *x, int16_t *y, uint8_t);  // cuantos dedos
};
