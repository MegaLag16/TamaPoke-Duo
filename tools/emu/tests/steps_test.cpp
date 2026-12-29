// What counts as a step. The walks are made up here, but the numbers in steps.h were
// set on real ones: 27 people of the PhysioNet set "accelerometry-walk-climb-drive",
// hip sensor, 25 readings a second. Against their ankles it found 97 to 106 of every
// 100 steps, and some 22 false ones an hour in a moving car.
#include "steps.h"
#include <cstdio>
#include <cstdlib>
static int bad = 0;
static void ck(bool ok, const char *w) { printf("%s  %s\n", ok ? "PASS" : "FAIL", w); if (!ok) bad++; }
static float noise(float a) { return a * (rand() % 2001 - 1000) / 1000; }

struct Walker {
  StepDetector d; uint32_t t = 1000; double ph = 0; int real = 0;
  // `hz` steps a second for `n` steps; `amp` in g; readings every `every` ms, late by up to `late`
  int go(float hz, int n, float amp, int every = 40, int late = 0, int tilt = 0) {
    int got = 0; double end = ph + n;
    while (ph < end) {
      int dt = every + (late ? rand() % late : 0); t += dt; ph += dt * hz / 1000.0;
      float a = 1 + amp * sin(ph * 6.2832) + amp * 0.35f * sin(ph * 12.566 + 1) + noise(0.02f);
      float x = tilt == 1 ? a : noise(0.02f), y = tilt == 2 ? a * 0.7071f : noise(0.02f), z = tilt == 0 ? a : tilt == 2 ? -a * 0.7071f : noise(0.02f);
      got += d.feed(x, y, z, t);
    }
    return got;
  }
  int still(int ms, float n = 0.01f) { int g = 0; for (int e = t + ms; (int)t < e;) { t += 40; g += d.feed(noise(n), noise(n), 1 + noise(n), t); } return g; }
};
static bool near(int got, int want, int off) { if (abs(got - want) > off) printf("  got %d, walked %d\n", got, want); return abs(got - want) <= off; }

int main() {
  { Walker w; ck(near(w.go(1.8f, 100, 0.25f), 100, 3), "100 steps at a normal pace"); }
  { Walker w; ck(near(w.go(1.3f, 100, 0.12f), 100, 4), "a slow stroll"); }
  { Walker w; ck(near(w.go(2.8f, 200, 0.7f), 200, 5), "a run"); }
  { bool ok = true; for (int k = 0; k < 3; k++) { Walker w; ok &= near(w.go(1.8f, 100, 0.25f, 40, 0, k), 100, 3); } ck(ok, "whichever way round it is in the pocket"); }
  { Walker w; ck(near(w.go(1.8f, 200, 0.25f, 36, 40), 200, 6), "with readings that come late"); }
  { Walker w; int g = w.go(1.8f, 50, 0.25f); g += w.still(4000); g += w.go(1.8f, 50, 0.25f); ck(near(g, 100, 6), "a stop at a crossing loses nothing"); }
  { Walker w; ck(!w.still(600000), "ten minutes on a table are no steps"); }
  { Walker w; int g = 0; for (int i = 0; i < 60; i++) { g += w.go(1.8f, 3, 0.25f); g += w.still(3000); } ck(!g, "nor is picking it up and putting it down"); }
  { Walker w; ck(w.go(6, 300, 0.6f) == 0, "nor is shaking it"); }
  { Walker w; w.go(1.8f, 40, 0.25f); w.t += 5000; ck(w.go(1.8f, 5, 0.25f) == 0, "after a long gap a walk has to prove itself again"); }
  printf("%s\n", bad ? "FAILURES" : "steps are steps"); return bad;
}
