#pragma once
#include <stdint.h>

// Saving the battery while the screen is off. The rules, which are the sketch's
// (powerLoop): nothing is drawn and the panel is put to sleep; the chip runs at a
// third of its speed; and on the battery it naps between one step reading and the
// next, which is where nearly all the saving comes from.
//
// A nap stops BOTH cores and the USB port, so there are none with a cable in, while
// the radio is up, or while anything is still sounding.
#ifndef PANEL_SLEEP
#define PANEL_SLEEP 1          // 0: only the brightness goes to zero, as in 1.0
#endif
#ifndef NAPS
#define NAPS 1                 // 0: it stays awake, slowed down
#endif
#define NAP_MS 36              // with what happens in between, one reading every 40 ms
#define DARK_SETTLE_MS 1000    // no naps right after the screen goes off...
#define TOUCH_AWAKE_MS 1500    // ...or after a touch: a second one may be coming
#define DOUBLE_TAP_MS 700      // two taps this close together light the screen
#define AUTO_OFF_MS 300000     // on the battery the screen goes off by itself

void powerDark(bool dark);     // the chip's speed
bool powerNap(uint32_t ms);    // true if a touch cut it short
