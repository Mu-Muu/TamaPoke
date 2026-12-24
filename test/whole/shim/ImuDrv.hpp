// Solo la puesta en marcha: las muestras se leen por Wire (console.ino)
#pragma once
#include "Wire.h"
#define QMI8658_L_SLAVE_ADDRESS 0x6B
#define QMI8658_H_SLAVE_ADDRESS 0x6A
enum class AccelFullScaleRange { FS_8G };
struct SensorQMI8658 {
  enum class LpfMode { MODE_3 };
  enum class FifoMode { STREAM };
  enum class FifoSamples { SAMPLES_128 };
  bool begin(TwoWire &, int addr, int, int) { return addr == QMI8658_L_SLAVE_ADDRESS; }
  void configAccel(AccelFullScaleRange, float, LpfMode) {}
  void enableAccel() {}
  bool configFifo(FifoMode, FifoSamples) { return true; }
};
