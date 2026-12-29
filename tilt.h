#pragma once
#include <math.h>
#include <stdint.h>

// Turning an accelerometer reading into "which way is the screen leaning".
//
// Nobody has written down which way round the QMI8658 sits on this board, and
// guessing wrong would send the ball uphill. So it is not guessed: the player
// tilts the board to the right ONCE and that gives the sensor's own direction
// for the right edge of the screen. The other axis follows from it, because the
// sensor's axes are right-handed. After that, "level" is simply however the
// board is being held when START is tapped.
//
// No Arduino dependency, so minigame_test can turn an imaginary board every way.
struct Vec3 { float x, y, z; };
static inline float v3dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline Vec3 v3cross(Vec3 a, Vec3 b) {
  return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
}
static inline bool v3norm(Vec3 &a) {
  float l = sqrtf(v3dot(a, a));
  if (!(l > 0.05f)) return false;
  a.x /= l; a.y /= l; a.z /= l;
  return true;
}

#define TILT_FULL 0.42f      // sine of the lean that counts as "all the way": 25 degrees
#define TILT_DEAD 0.04f      // ... and the wobble of a hand that counts as none
#define TILT_LEARN 0.31f     // lean needed to learn the right-hand side: 18 degrees

struct Tilt {
  Vec3 right = { 0, 0, 0 };  // sensor direction of the screen's right edge; kept in flash
  Vec3 rx = { 0, 0, 0 }, ry = { 0, 0, 0 };   // the same two axes, squared up to `level`
  Vec3 level = { 0, 0, 1 };  // "up" while the board is held the way the player likes

  bool known() const { return v3dot(right, right) > 0.5f; }

  // The board is being held level: remember it. False if the reading is nonsense.
  bool setLevel(Vec3 up) {
    if (!v3norm(up)) return false;
    level = up;
    return known() ? square() : true;
  }

  // How far the board has leaned away from level, as a sine.
  float lean(Vec3 up) const {
    if (!v3norm(up)) return 0;
    Vec3 c = v3cross(level, up);
    return sqrtf(v3dot(c, c));
  }

  // The board now leans to the right. At rest the sensor reads "up", and when the
  // right edge goes down, up moves AWAY from it -- hence the minus.
  bool learnRight(Vec3 up) {
    if (!v3norm(up)) return false;
    float k = v3dot(up, level);
    Vec3 r = { level.x * k - up.x, level.y * k - up.y, level.z * k - up.z };
    if (!v3norm(r)) return false;
    // Chips are soldered square to the board far more often than not, and a hand
    // never tilts exactly to the right: take the sensor's nearest axis if close.
    float *c = &r.x;
    for (int i = 0; i < 3; i++)
      if (fabsf(c[i]) > 0.95f) {
        float s = c[i] > 0 ? 1.0f : -1.0f;
        r = { 0, 0, 0 };
        c[i] = s;
        break;
      }
    right = r;
    return square();
  }

  // Screen axes, -1..1 each: x to the right, y down.
  void read(Vec3 up, float &x, float &y) const {
    x = y = 0;
    if (!known() || !v3norm(up)) return;
    x = -v3dot(up, rx) / TILT_FULL;
    y = -v3dot(up, ry) / TILT_FULL;
    float l = sqrtf(x * x + y * y);
    if (l < TILT_DEAD / TILT_FULL) { x = y = 0; return; }
    if (l > 1) { x /= l; y /= l; }
  }

 private:
  bool square() {
    float k = v3dot(right, level);
    Vec3 r = { right.x - level.x * k, right.y - level.y * k, right.z - level.z * k };
    if (!v3norm(r)) return false;       // standing on its side: cannot tell
    rx = r;
    Vec3 in = { -level.x, -level.y, -level.z };   // into the screen
    ry = v3cross(in, rx);               // right x down = into the screen
    return true;
  }
};

// The motion sensor itself (imu.cpp on the board, a stand-in on the host). It is
// powered only while a tilt game is open, or all the time once it counts steps.
bool imuBegin();
void imuEnd();
bool imuRead(Vec3 &up);

// Counting steps with it (steps.h decides what a step is).
void stepsBegin();              // from here on the sensor stays on
void stepsSample(bool count);   // takes a reading when one is due
uint16_t stepsTake();           // the new ones since last asked
bool stepsWorking();
