#include "rtcbat.h"
#include "pin_config.h"  // define XPOWERS_CHIP_AXP2101
#include <Wire.h>
#include <time.h>
#include <SensorPCF85063.hpp>
#include <XPowersLib.h>
#include "i2clock.h"   // the touch task shares this bus

static SensorPCF85063 rtc;
static XPowersPMU pmu;
static bool rtcOk = false;
static bool pmuOk = false;
static bool pwrWasHeld = false;

bool rtcBegin() {
  I2cGuard bus;
  rtcOk = rtc.begin(Wire, IIC_SDA, IIC_SCL);
  if (!rtcOk) Serial.println("PCF85063 no detectado");
  return rtcOk;
}

// Straight from the registers, because the library hides both what matters here: a
// read that failed gives whatever was in memory, and the chip's own flag for "I
// stopped since you set me" is masked off.
#define RTC_ADDR 0x51
#define RTC_SECONDS 0x04
static bool rtcRegs(uint8_t r[7]) {
  Wire.beginTransmission(RTC_ADDR);
  Wire.write(RTC_SECONDS);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom(RTC_ADDR, 7) != 7) return false;
  for (int i = 0; i < 7; i++) r[i] = Wire.read();
  return true;
}

RtcState rtcRead(uint32_t *e) {
  I2cGuard bus;
  uint8_t r[7];
  if (!rtcOk || !rtcRegs(r)) return RTC_GONE;
  if (r[0] & 0x80) return RTC_STOPPED;
  auto bcd = [](uint8_t v) { return (v >> 4) * 10 + (v & 15); };
  struct tm t = {};
  t.tm_sec = bcd(r[0] & 0x7F);
  t.tm_min = bcd(r[1] & 0x7F);
  t.tm_hour = bcd(r[2] & 0x3F);
  t.tm_mday = bcd(r[3] & 0x3F);
  t.tm_mon = bcd(r[5] & 0x1F) - 1;
  t.tm_year = bcd(r[6]) + 100;
  if (t.tm_sec > 59 || t.tm_min > 59 || t.tm_hour > 23 || t.tm_mday < 1 || t.tm_mday > 31 ||
      t.tm_mon < 0 || t.tm_mon > 11 || t.tm_year > 199) return RTC_GONE;
  if (t.tm_year < 125) return RTC_STOPPED;       // it starts from 2000 by itself
  time_t s = mktime(&t);   // TZ por defecto = UTC, consistente con gmtime_r
  if (s <= 0) return RTC_GONE;
  *e = (uint32_t)s;
  return RTC_RUNNING;
}

uint32_t rtcEpoch() {
  uint32_t e = 0;
  return rtcRead(&e) == RTC_RUNNING ? e : 0;
}

void rtcSetEpoch(uint32_t e) {
  I2cGuard bus;
  if (!rtcOk) return;
  time_t tt = e;
  struct tm tmv;
  gmtime_r(&tt, &tmv);
  rtc.setDateTime(RTC_DateTime(tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
                               tmv.tm_hour, tmv.tm_min, tmv.tm_sec));
}

bool batBegin() {
  I2cGuard bus;
  pmuOk = pmu.begin(Wire, AXP2101_SLAVE_ADDRESS, IIC_SDA, IIC_SCL);
  if (!pmuOk) Serial.println("AXP2101 no detectado");
  return pmuOk;
}

// Enciende la alimentacion de la AMOLED. En la Waveshare 1.75 el panel (OLED VDD)
// cuelga del rail BLDO1 a 3.3V del AXP2101. El firmware daba por hecho que estaba
// encendido; si el PMU se resetea (drenaje total), BLDO1 queda OFF y la pantalla
// se ve negra aunque el resto funcione. Hay que llamarla ANTES de gfx->begin().
void pmuEnablePanel() {
  if (!pmu.begin(Wire, AXP2101_SLAVE_ADDRESS, IIC_SDA, IIC_SCL)) {
    Serial.println("AXP2101 no detectado (pmuEnablePanel)");
    return;
  }
  pmu.setBLDO1Voltage(3300);   // OLED VDD
  pmu.enableBLDO1();
}

// el estado de energia (I2C) se cachea ~2 s: leerlo en cada frame del loop
// metia trafico I2C inutil y podia oscilar (parpadeo de brillo)
static uint32_t powerCacheT = 0;
static int cachedPct = -1;
static bool cachedCharging = false, cachedUsb = true;

static void refreshPower() {
  I2cGuard bus;
  uint32_t now = millis();
  if (powerCacheT && now - powerCacheT < 2000) return;
  powerCacheT = now ? now : 1;
  if (!pmuOk) { cachedPct = -1; cachedCharging = false; cachedUsb = true; return; }
  cachedPct = pmu.isBatteryConnect() ? pmu.getBatteryPercent() : -1;
  cachedCharging = pmu.isCharging();
  cachedUsb = pmu.isVbusIn();
}

int batPercent() { refreshPower(); return cachedPct; }
bool batCharging() { refreshPower(); return cachedCharging; }
bool usbPresent() { refreshPower(); return cachedUsb; }

void pwrSetup() {
  I2cGuard bus;
  if (!pmuOk) return;
  pmu.setPowerKeyPressOffTime(XPOWERS_POWEROFF_4S);
  pmu.disableIRQ(XPOWERS_AXP2101_ALL_IRQ);
  pmu.setIrqLevelTime(XPOWERS_AXP2101_IRQ_TIME_1S5);
  pmu.enableIRQ(XPOWERS_AXP2101_PKEY_SHORT_IRQ | XPOWERS_AXP2101_PKEY_LONG_IRQ);
  pmu.clearIrqStatus();
}

bool pwrShortPressed() {
  I2cGuard bus;
  if (!pmuOk) return false;
  pmu.getIrqStatus();
  bool hit = pmu.isPekeyShortPressIrq();
  bool held = pmu.isPekeyLongPressIrq();
  if (held) pwrWasHeld = true;
  if (hit || held) pmu.clearIrqStatus();
  return hit;
}

bool pwrHeld() {
  bool h = pwrWasHeld;
  pwrWasHeld = false;
  return h;
}
