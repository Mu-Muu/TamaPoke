// La libreria de verdad, con el panel de verdad; solo el cable es de mentira (panel.cpp)
#pragma once
#include <Arduino_DataBus.h>
#include <Arduino_GFX.h>
#include "textspy.h"  // Arduino_Canvas, apuntando lo que se pinta
#include <display/Arduino_CO5300.h>

class Arduino_ESP32QSPI : public Arduino_DataBus {
public:
  Arduino_ESP32QSPI(int, int, int, int, int, int, bool) {}
  bool begin(int32_t, int8_t = GFX_NOT_DEFINED) override { return true; }
  void beginWrite() override {}
  void endWrite() override {}
  void writeCommand(uint8_t c) override;
  void writeCommand16(uint16_t c) override { writeCommand(c >> 8), writeCommand(c); }
  void writeCommandBytes(uint8_t *d, uint32_t n) override { while (n--) writeCommand(*d++); }
  void write(uint8_t d) override;
  void write16(uint16_t d) override { write(d >> 8), write(d); }
  void writeRepeat(uint16_t p, uint32_t n) override { while (n--) write16(p); }
  void writeBytes(uint8_t *d, uint32_t n) override { while (n--) write(*d++); }
  void writePixels(uint16_t *d, uint32_t n) override { while (n--) write16(*d++); }
};
