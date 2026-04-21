// Panel stub: every flush becomes a frame for the page.
#pragma once
#include "Arduino.h"

class TFT_eSPI
{
 public:
  void begin() {}
  void setSwapBytes(bool) {}
  bool initDMA() { return true; }
  void startWrite() {}
  void dmaWait() {}
  void setAddrWindow(int x, int y, int w, int h);
  void pushPixelsDMA(uint16_t* pixels, uint32_t count);
};
