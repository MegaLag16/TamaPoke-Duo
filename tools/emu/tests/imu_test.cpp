// The motion sensor driver (imu.cpp) against an imaginary QMI8658.
//
// The owner's board: the tilt set-up saw nothing move, the ball would not roll, and
// only switching the power off cured it. The chip was answering all along, with the
// same sample every time. So this chip can do that: it keeps acknowledging while it
// measures nothing, and only what the data sheet says starts it.
#include "Arduino.h"
#include "Wire.h"
#include "tilt.h"
#include <cstdio>
#include <cstring>
uint32_t g_seed = 1; FakeSerial Serial;
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }
static int bad = 0;
static void ck(bool ok, const char *w) { printf("%s  %s\n", ok ? "PASS" : "FAIL", w); if (!ok) bad++; }

static uint32_t now = 1000;
static uint32_t chipMillis() { return now; }
struct Chip {
  uint8_t r[256]; uint8_t reg = 0, n = 0, at = 0; uint32_t busy = 0, last = 0;
  bool resetWaits = false, stuck = false, dead = false, gone = false; int resets = 0;
  uint8_t buf[8]; int16_t push = 0; int reads = 0;
  void power() { memset(r, 0, sizeof(r)); r[0] = 5; r[2] = 0x20; resetWaits = stuck = false; busy = now + 15; }
  void step() {
    if (resetWaits && !(r[2] & 1)) { resetWaits = false; resets++; bool d = dead; power(); dead = d; }
    if (now < busy || (r[2] & 1) || !(r[8] & 1) || stuck || dead || now - last < 8) return;
    last = now;
    int16_t v[3] = { (int16_t)(100 + now % 7), (int16_t)(-200 - now % 5), (int16_t)(16000 + push) };
    memcpy(r + 0x35, v, 6);
  }
  void beginTransmission(uint8_t a) { step(); n = 0; ok = a == 0x6B && !gone && now >= busy; }
  bool ok = false;
  void write(uint8_t b) { if (n < 8) buf[n++] = b; }
  uint8_t endTransmission(bool = true) {
    if (!ok) return 2;
    reg = buf[0];
    if (n > 1) { if (reg == 0x60 && buf[1] == 0xB0) resetWaits = true; else r[reg] = buf[1]; step(); }
    return 0;
  }
  uint8_t requestFrom(uint8_t, uint8_t k) { at = 0; if (k == 6) reads++; return ok ? k : 0; }
  uint8_t read() { return r[reg + ((r[2] & 0x40) ? at++ : 0)]; }
} chip;
static void chipDelay(uint32_t ms) { while (ms--) { now++; chip.step(); } }
#define Wire chip
#define delay chipDelay
#define millis chipMillis
#include "../../../imu.cpp"

// does what is read keep changing?
static bool live(int ms) {
  Vec3 v = {}, w = {}; int changes = 0;
  for (int t = 0; t < ms; t += 40) { chipDelay(40); if (imuRead(v) && memcmp(&v, &w, sizeof(v))) changes++; w = v; }
  return changes > ms / 40 / 3;
}

int main() {
  chip.power(); chipDelay(50);
  ck(imuBegin() && live(1000), "from power on, it measures");
  bool ok = true;
  for (int i = 0; i < 20; i++) { imuEnd(); chipDelay(500); ok &= imuBegin() && live(400); }
  ck(ok, "and again after every game, twenty times over");
  imuEnd(); ck(!(chip.r[8] & 1), "between games it is not measuring");

  chip.r[2] = 0x41; chip.r[8] = 0; chipDelay(100);
  ck(imuBegin() && live(1000), "a chip left powered down by an earlier build is woken");

  chip.stuck = true;
  ck(live(2000) && chip.resets, "one that stops in the middle of a game is restarted");
  chip.stuck = true; imuEnd();
  ck(imuBegin() && live(1000), "so is one that had stopped before the game began");

  chip.dead = true; Vec3 v; int no = 0; uint32_t t0 = now;
  for (int i = 0; i < 100; i++) { chipDelay(40); if (!imuRead(v)) no++; }
  int row = 0; for (int i = 0; i < 45; i++) { chipDelay(40); if (!imuRead(v)) row++; }
  ck(row == 45, "if it never comes back, that is said, and the finger takes over");
  imuEnd(); ck(!imuBegin(), "and the next game starts with the finger");
  chip.dead = false; ck(imuBegin() && live(1000), "until it works again");
  imuEnd(); chip.gone = true; ck(!imuBegin(), "no sensor at all is still no sensor");

  // ---- counting steps: it stays on, and the tilt games share it
  chip.gone = false; chip.power(); chipDelay(50); stepsBegin(); ck(stepsWorking(), "for the steps it is on from the start");
  chip.reads = 0; for (int i = 0; i < 2000; i++) { chipDelay(5); stepsSample(true); } ck(chip.reads >= 230 && chip.reads <= 260, "read 25 times a second, however often it is asked");
  int rs = chip.resets; ck(imuBegin() && live(400), "a tilt game joins in"); imuEnd(); ck(chip.r[8] & 1 && chip.resets == rs, "and leaves it running");
  auto walk = [&](int n, bool count) { for (int i = 0; i < n * 14; i++) { chipDelay(40); chip.push = (int16_t)(4000 * sin(i * 6.2832 / 14)); stepsSample(count); } chip.push = 0; };
  stepsTake(); walk(50, true); int got = stepsTake(); ck(got >= 47 && got <= 52, "fifty steps through the whole driver"); ck(!stepsTake(), "handed over once");
  walk(50, false); ck(!stepsTake(), "not while a tapping game shakes it");
  chip.stuck = true; for (int i = 0; i < 100; i++) { chipDelay(40); stepsSample(true); } ck(stepsWorking() && chip.resets > rs, "a sensor that stops is restarted");
  chip.dead = true; for (int i = 0; i < 100; i++) { chipDelay(40); stepsSample(true); } ck(!stepsWorking(), "one that will not is given up on");
  chip.dead = false; for (int i = 0; i < 16000; i++) { chipDelay(40); stepsSample(true); } ck(stepsWorking(), "but tried again later");
  printf("%s\n", bad ? "FAILURES" : "the tilt sensor always comes back"); return bad;
}
