// Touch stub: the SDL layer writes the mouse position/state into these globals
// and the sketch reads them through the same API as the real CST9217.
#pragma once
#include "Arduino.h"

extern volatile int g_touchX, g_touchY;
extern volatile bool g_touchDown;
// a second finger, for tests; g_touchFirst false = the chip reports it first
inline int g_touchX2 = 0, g_touchY2 = 0;
inline bool g_touchDown2 = false, g_touchFirst = true;

class TouchDrvCST92xx {
public:
  void setPins(int, int) {}
  bool begin(class FakeWire &, uint8_t, int, int) { return true; }
  void reset() {}
  void setMaxCoordinates(int, int) {}
  void setMirrorXY(bool, bool) {}
  uint8_t getPoint(int16_t *x, int16_t *y, uint8_t max) {
    uint8_t n = 0;
    for (int k = 0; k < 2; k++) {
      bool one = (k == 0) == g_touchFirst;
      if (!(one ? g_touchDown : g_touchDown2)) continue;
      if (n < max) { x[n] = one ? g_touchX : g_touchX2; y[n] = one ? g_touchY : g_touchY2; }
      n++;
    }
    return n;
  }
};
