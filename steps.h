#pragma once
#include <math.h>
#include <stdint.h>

// Telling steps from everything else a pocket does.
//
// Written for this board from scratch. It looks only at HOW HARD the sensor is
// being pushed, never in which direction, so it does not matter which way round
// the board sits in the pocket. Every reading carries its own time, so it does not
// matter much either if some come late: what it needs is about 25 a second.
//
// A step is one rise and fall of that push. One swing proves nothing, so the first
// STEP_PROOF of them are held back until they turn out to come at a steady pace,
// and then they are all counted together.
//
// No Arduino dependency: steps_test walks it up and down without a board.
#define STEP_MS 40             // a reading this often
#define STEP_MIN_MS 270        // quicker than this is shaking, not walking
#define STEP_MAX_MS 1300       // slower than this and the walk is over
#define STEP_SWING 0.055f      // smallest rise and fall that counts, in g
#define STEP_PROOF 8           // steps in a row before any of them is believed

class StepDetector {
public:
  // One reading, in g, and when it was taken. Returns the steps it settled: mostly
  // 0 or 1, and STEP_PROOF at the moment a walk is recognised.
  uint8_t feed(float x, float y, float z, uint32_t ms) {
    float m = sqrtf(x * x + y * y + z * z);
    float dt = (float)(ms - last);
    last = ms;
    if (!primed || dt > 400) {                 // the first one, or a long gap
      restart(m, ms);
      return 0;
    }
    if (dt <= 0) return 0;
    // two low-passes: `fast` loses the jolts inside a step, `slow` is gravity
    fast1 += (m - fast1) * dt / (55 + dt);
    fast += (fast1 - fast) * dt / (55 + dt);
    slow += (m - slow) * dt / (900 + dt);
    float v = fast - slow;

    if (rising) {
      if (v > top) { top = v; topAt = ms; }
      else if (top - v > need()) return turned(v);
    } else {
      if (v < low) low = v;
      else if (v - low > need()) { rising = true; top = v; topAt = ms; }
    }
    if (run && ms - stepAt > STEP_MAX_MS) run = 0;
    return 0;
  }
  bool walking() const { return run >= STEP_PROOF; }

private:
  bool primed = false, rising = false;
  float fast1 = 0, fast = 0, slow = 1, top = 0, low = 0;
  float size = 0;              // how big this person's steps are, averaged
  float pace = 0;              // ...and how far apart, in ms
  uint32_t last = 0, topAt = 0, stepAt = 0;
  uint8_t run = 0;             // steps in a row at a steady pace

  // A swing worth looking at: not noise, and not the little bounce between two
  // proper steps either.
  float need() const {
    float n = size * 0.38f;
    return n > STEP_SWING ? n : STEP_SWING;
  }
  void restart(float m, uint32_t ms) {
    fast1 = fast = m;
    slow = 1;
    top = low = m - slow;
    rising = false;
    size = 0;
    run = 0;
    stepAt = ms;
    primed = true;
  }
  // The push has peaked and is on its way down: that was a step, if it fits.
  uint8_t turned(float v) {
    float swing = top - low;
    rising = false;
    low = v;
    uint32_t gap = topAt - stepAt;
    if (run && gap < STEP_MIN_MS) {
      // Too soon. One is a double bounce; one after another is somebody shaking it.
      if ((hasty += 2) >= 5) { run = 0; hasty = 0; stepAt = topAt; }
      return 0;
    }
    stepAt = topAt;
    size = run ? size + (swing - size) * 0.2f : swing;
    if (!run) { run = 1; pace = 0; hasty = 0; return 0; }
    // A steady pace, before it is a walk: nobody's first eight steps vary by half.
    if (run < STEP_PROOF && pace && (gap > pace * 1.5f || gap < pace * 0.62f)) {
      run = 1;
      pace = 0;
      return 0;
    }
    pace = pace ? pace + (gap - pace) * 0.3f : gap;
    hasty = hasty ? hasty - 1 : 0;
    if (run >= STEP_PROOF) return 1;
    return ++run == STEP_PROOF ? STEP_PROOF : 0;
  }
  uint8_t hasty = 0;
};
