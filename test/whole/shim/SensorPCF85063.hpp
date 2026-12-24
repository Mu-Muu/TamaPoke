// El reloj con pila: la hora de la placa (board.h)
#pragma once
#include <time.h>
#include "Wire.h"
extern int64_t boardWall();
extern void boardSetWall(int64_t e);
struct RTC_DateTime {
  struct tm t = {};
  RTC_DateTime() {}
  RTC_DateTime(int y, int mo, int d, int h, int mi, int s) { t.tm_year = y - 1900, t.tm_mon = mo - 1, t.tm_mday = d, t.tm_hour = h, t.tm_min = mi, t.tm_sec = s; }
  int getYear() { return t.tm_year + 1900; }
  int getMonth() { return t.tm_mon + 1; }
  int getDay() { return t.tm_mday; }
  int getHour() { return t.tm_hour; }
  int getMinute() { return t.tm_min; }
  int getSecond() { return t.tm_sec; }
};
struct SensorPCF85063 {
  bool begin(TwoWire &, int, int) { return true; }
  RTC_DateTime getDateTime() { RTC_DateTime d; time_t e = boardWall(); gmtime_r(&e, &d.t); return d; }
  void setDateTime(RTC_DateTime d) { boardSetWall(timegm(&d.t)); }
};
