// El chip de la bateria (AXP2101): lo que diga la prueba en gPmu
#pragma once
#include "Wire.h"
enum { AXP2101_SLAVE_ADDRESS = 0x34, XPOWERS_POWEROFF_4S = 0, XPOWERS_AXP2101_INTSTS2 = 0x49 };
enum : uint32_t { XPOWERS_AXP2101_ALL_IRQ = 0xFFFFFF, XPOWERS_AXP2101_PKEY_SHORT_IRQ = 1u << 11 };
struct MockPmu { bool bat = true, usb = true, chg = false, corta = false, apagada = false; int pct = 80, mv = 4000; };
extern MockPmu gPmu;
struct XPowersPMU {
  bool begin(TwoWire &, int, int, int) { return true; }
  void enableBattVoltageMeasure() {}
  void enableVbusVoltageMeasure() {}
  void setSysPowerDownVoltage(int) {}
  void setBLDO1Voltage(int) {}
  void enableBLDO1() {}
  bool isBatteryConnect() { return gPmu.bat; }
  bool isCharging() { return gPmu.chg; }
  bool isVbusIn() { return gPmu.usb; }
  int getBattVoltage() { return gPmu.bat ? gPmu.mv : 0; }
  int getBatteryPercent() { return gPmu.bat ? gPmu.pct : -1; }
  int getVbusVoltage() { return gPmu.usb ? 5000 : 0; }
  int getChargerStatus() { return gPmu.chg ? 2 : 5; }
  int getChargerConstantCurr() { return 9; }
  int getVbusCurrentLimit() { return 1; }
  int getPowerOnSource() { return 1; }
  int getPowerOffSource() { return 0; }
  void shutdown();
  void setPowerKeyPressOffTime(int) {}
  void disableIRQ(uint32_t) {}
  void enableIRQ(uint32_t) {}
  void clearIrqStatus() { gPmu.corta = false; }
  int readRegister(int) { return gPmu.corta ? XPOWERS_AXP2101_PKEY_SHORT_IRQ >> 8 : 0; }
};
