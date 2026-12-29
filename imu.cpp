#include "tilt.h"
#include <Arduino.h>
#include <Wire.h>
#include "i2clock.h"   // the touch task shares this bus
#include "steps.h"
#include <atomic>

// QMI8658 motion sensor, accelerometer only. Six register writes, so it is done
// here rather than through SensorLib's driver, whose begin() sets the pins of a
// bus the touch task is already using. Register numbers and values are the ones
// in SensorLib 0.5.2's SensorQMI8658.hpp.
#define QMI_WHOAMI 0x00      // reads 0x05
#define QMI_CTRL1  0x02      // bit 6: addresses advance by themselves; bit 0: oscillator off
#define QMI_CTRL2  0x03      // accelerometer range (bits 4-6) and rate (bits 0-3)
#define QMI_CTRL5  0x06      // low-pass filter
#define QMI_CTRL7  0x08      // bit 0: accelerometer on
#define QMI_AX_L   0x35      // x, y, z, 16 bits each, low byte first
#define QMI_RESET  0x60

#define IMU_STALE_MS 300     // no new reading for this long: it has stopped
#define IMU_TRIES 3          // restarts in a row before giving up on it
#define IMU_AGAIN_MS 600000  // ...and for the steps, how long until it is tried again

static uint8_t imuAddr = 0;  // 0 = off, or not there
static uint8_t imuLast[6];   // the latest reading, as it came
static uint32_t imuFresh;    // ...and when it last CHANGED
static uint8_t imuFails;
static bool imuKeep = false; // counting steps: it stays on between games

static bool imuW(uint8_t addr, uint8_t reg, uint8_t val) {
  I2cGuard bus;
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

static bool imuR(uint8_t addr, uint8_t reg, uint8_t *dst, uint8_t n) {
  I2cGuard bus;
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(addr, n) != n) return false;
  for (uint8_t i = 0; i < n; i++) dst[i] = Wire.read();
  return true;
}

// Answering is not the same as measuring. A stopped QMI8658 goes on acknowledging
// every read and hands back its last sample for ever: on the owner's board the ball
// sat still until a full power off. Even lying on a table the last bits of a live
// one move, so "is it running" is asked of the data itself.
static bool imuMoving(uint8_t a, uint32_t ms) {
  uint8_t first[6], b[6];
  bool have = false;
  for (uint32_t t0 = millis(); millis() - t0 < ms; delay(9)) {
    if (!imuR(a, QMI_AX_L, b, 6)) continue;
    if (!(b[0] | b[1] | b[2] | b[3] | b[4] | b[5])) continue;     // nothing measured yet
    if (have && memcmp(b, first, 6)) { memcpy(imuLast, b, 6); return true; }
    memcpy(first, b, 6);
    have = true;
  }
  return false;
}

static bool imuSetUp(uint8_t a) {
  return imuW(a, QMI_CTRL7, 0x00) &&
         imuW(a, QMI_CTRL2, 0x06) &&         // +-2 g, 125 readings a second
         imuW(a, QMI_CTRL5, 0x07) &&         // the lightest filter: about 17 Hz
         imuW(a, QMI_CTRL7, 0x01) && imuMoving(a, 120);
}

// The oscillator comes first and is given its 15 ms. With it off (bit 0 of CTRL1)
// nothing in the chip runs, a reset included; asking for the reset first, as
// earlier builds did, could leave it to happen later and undo the settings.
static bool imuStart(uint8_t a) {
  imuW(a, QMI_CTRL1, 0x40);
  delay(20);
  if (imuSetUp(a)) return true;
  imuW(a, QMI_RESET, 0xB0);
  delay(25);                                 // it answers nothing for up to 15 ms
  return imuW(a, QMI_CTRL1, 0x40) && imuSetUp(a);
}

bool imuBegin() {
  I2cGuard bus;              // the step counter uses it from the touch task
  if (imuAddr && !imuFails && millis() - imuFresh < IMU_STALE_MS) return true;   // already at it
  imuAddr = 0;
  imuFails = 0;
  const uint8_t addrs[2] = { 0x6B, 0x6A };
  bool there = false;
  for (uint8_t a : addrs) {
    uint8_t id = 0;
    if (!imuR(a, QMI_WHOAMI, &id, 1) || id != 0x05) continue;
    there = true;
    if (imuStart(a) || imuStart(a)) imuAddr = a;
    break;
  }
  imuFresh = millis();
  Serial.printf("QMI8658 %s\n", imuAddr ? "ready" : there ? "answers but does not measure" : "not detected");
  return imuAddr != 0;
}

// Off between games, unless it is counting steps. Only the accelerometer goes off. The chip is NOT powered down: waking it from
// that is what went wrong, and what is left running draws next to nothing.
void imuEnd() {
  if (!imuAddr || imuKeep) return;
  imuW(imuAddr, QMI_CTRL7, 0x00);
  imuAddr = 0;
}

// False when there is nothing new to say. Restarts the sensor by itself if it stops;
// after IMU_TRIES of those it stays false and the game goes over to the finger.
bool imuRead(Vec3 &up) {
  I2cGuard bus;
  uint8_t b[6];
  if (!imuAddr) return false;
  bool ok = imuR(imuAddr, QMI_AX_L, b, 6);
  if (ok && memcmp(b, imuLast, 6)) {
    memcpy(imuLast, b, 6);
    imuFresh = millis();
    imuFails = 0;
  } else if (millis() - imuFresh > IMU_STALE_MS) {
    if (imuFails >= IMU_TRIES) return false;
    imuFails++;
    bool back = imuStart(imuAddr);
    Serial.printf("QMI8658 stopped: restart %s\n", back ? "worked" : "failed");
    imuFresh = millis();
    if (!back) return false;
    memcpy(b, imuLast, 6);
  } else if (!ok) return false;
  up.x = (int16_t)(b[0] | b[1] << 8) / 16384.0f;
  up.y = (int16_t)(b[2] | b[3] << 8) / 16384.0f;
  up.z = (int16_t)(b[4] | b[5] << 8) / 16384.0f;
  return true;
}

// ---------- steps ----------
static StepDetector stepper;
static std::atomic<uint16_t> stepsNew{0};    // counted here, collected by loop()
static uint32_t stepAt = 0, stepRetry = 0;

void stepsBegin() {
  imuKeep = true;
  imuBegin();
  stepRetry = millis();
}

// Call it often: it takes a reading every STEP_MS by itself. The touch task does
// while the board is awake, and loop() between naps when it is not.
void stepsSample(bool count) {
  if (!imuKeep || millis() - stepAt < STEP_MS - 2) return;
  I2cGuard bus;
  uint32_t now = millis();
  if (now - stepAt < STEP_MS - 2) return;     // the other one got here first
  stepAt = now;
  if (!imuAddr || imuFails >= IMU_TRIES) {
    if (now - stepRetry < IMU_AGAIN_MS) return;
    stepRetry = now;
    if (!imuBegin()) return;
  }
  Vec3 v;
  if (!imuRead(v)) return;
  uint8_t n = stepper.feed(v.x, v.y, v.z, now);
  if (n && count) stepsNew += n;              // hammering the bag is not walking
}

uint16_t stepsTake() { return stepsNew.exchange(0); }
bool stepsWorking() { return imuKeep && imuAddr && imuFails < IMU_TRIES; }
