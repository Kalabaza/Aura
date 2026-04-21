#pragma once
#include "Arduino.h"

struct TS_Point
{
  int x, y, z;
};
class XPT2046_Touchscreen
{
 public:
  XPT2046_Touchscreen(int, int) {}
  void begin(SPIClass&) {}
  void setRotation(int) {}
  bool tirqTouched() { return true; }
  bool touched();
  TS_Point getPoint();
};
