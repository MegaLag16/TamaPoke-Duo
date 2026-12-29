// Host versions of the three hardware modules. The sprite loader is the real
// TPK2/TPTH parser, just reading from a directory instead of the SD card.
#include "Arduino.h"
#include "sdmon.h"
#include "rtcbat.h"
#include "audio.h"
#include "linknow.h"
#include <cstdio>
#include <string>

// Baked in by build.sh from the repo location; --sprites <dir> overrides it.
#ifndef SPRITE_DIR
#define SPRITE_DIR "../sdcard/mons"
#endif
static std::string g_spriteDir = SPRITE_DIR;
void emuSetSpriteDir(const char *d) { g_spriteDir = d; }

bool sdReady = true;
bool sdDirty = false;
// The firmware rescans region art when a pack lands over PUT. There is no card
// here and no PUT path, so the flag never sets and the scan is a no-op -- but both
// symbols are referenced from loop(), so they have to exist to link.
bool sdArtDirty = false;
void sdScanRegionArt(bool) {}
SdThumbs thumbs;

static uint8_t *slurp(const std::string &path, uint32_t *size) {
  FILE *f = fopen(path.c_str(), "rb");
  if (!f) return nullptr;
  fseek(f, 0, SEEK_END);
  long n = ftell(f);
  fseek(f, 0, SEEK_SET);
  if (n <= 0) { fclose(f); return nullptr; }
  uint8_t *b = (uint8_t *)malloc(n);
  if (!b || fread(b, 1, n, f) != (size_t)n) { free(b); fclose(f); return nullptr; }
  fclose(f);
  *size = (uint32_t)n;
  return b;
}

bool PmdMon::load(int16_t dexNum, bool shiny) {
  if (dexNum < 1 || dexNum > 999) return false;
  unload();
  char p[64];
  snprintf(p, sizeof(p), "%s/p%s%03u.bin", g_spriteDir.c_str(), shiny ? "s" : "", (unsigned)dexNum);
  uint32_t size = 0;
  blob = slurp(p, &size);
  if (!blob) {
    snprintf(p, sizeof(p), "%s/p%03u.bin", g_spriteDir.c_str(), (unsigned)dexNum);
    blob = slurp(p, &size);
  }
  if (!blob) return false;
  if (size < 7 || memcmp(blob, "TPK2", 4) != 0) { unload(); return false; }

  uint8_t nActs = blob[4];
  memcpy(&palCount, blob + 5, 2);
  if (palCount > 256 || (uint32_t)7 + palCount * 2 > size) { unload(); return false; }
  memcpy(pal, blob + 7, palCount * 2);

  const uint8_t *q = blob + 7 + palCount * 2, *end = blob + size;
  for (uint8_t i = 0; i < nActs && q + 4 <= end; i++) {
    uint8_t id = q[0], w = q[1], h = q[2], nf = q[3];
    q += 4;
    if (id >= PMD_NACTS || nf > 24) { unload(); return false; }
    uint32_t bytes = (uint32_t)nf * 2 + (uint32_t)w * h * nf;
    if (w == 0 || h == 0 || nf == 0 || q + bytes > end) { unload(); return false; }
    PmdAct &a = acts[id];
    a.w = w; a.h = h; a.frames = nf;
    for (uint8_t k = 0; k < nf; k++) { a.ms[k] = q[0] | (q[1] << 8); q += 2; }
    a.data = q;
    q += (uint32_t)w * h * nf;
    uint8_t base = 1;
    for (uint8_t f = 0; f < nf; f++) {
      const uint8_t *fr = a.data + (uint32_t)f * w * h;
      for (int r = h - 1; r >= 0; r--) {
        bool any = false;
        for (int c = 0; c < w && !any; c++) if (fr[r * w + c] != 0xFF) any = true;
        if (any) { if (r + 1 > base) base = r + 1; break; }
      }
    }
    a.base = base;
  }
  dex = dexNum;
  loaded = true;
  return true;
}

void PmdMon::unload() {
  if (blob) { free(blob); blob = nullptr; }
  for (auto &a : acts) { a.w = a.h = a.frames = a.base = 0; a.data = nullptr; }
  loaded = false;
}

bool SdThumbs::load() {
  uint32_t size = 0;
  data = slurp(g_spriteDir + "/thumbs.bin", &size);
  if (!data) { Serial.println("emu: no thumbs.bin"); return false; }
  if (memcmp(data, "TPTH", 4) != 0) { free(data); data = nullptr; return false; }
  memcpy(&count, data + 4, 2);
  loaded = true;
  Serial.printf("emu: thumbnails loaded: %u\n", count);
  return true;
}

const uint8_t *SdThumbs::get(int16_t dex) const {
  if (!loaded || dex < 1 || dex > count) return nullptr;
  uint32_t off;
  memcpy(&off, data + 6 + 4 * (dex - 1), 4);
  return data + off;
}

bool SdMon::load(int16_t, bool) { return false; }   // legacy TPK1 path unused
void SdMon::unload() { if (data) { free(data); data = nullptr; } loaded = false; }
bool sdBegin() {
  Serial.printf("emu: sprites from %s\n", g_spriteDir.c_str());
  return true;
}
bool sdSerialCommand(const String &) { return false; }

// --- RTC / battery / PMU ---
static uint32_t g_epoch = 0;
bool g_rtcStopped = false;       // a test: the clock chip lost its power
RtcState rtcRead(uint32_t *e) {
  if (g_rtcStopped) return RTC_STOPPED;
  if (!g_epoch) rtcSetEpoch(1767225600UL);
  *e = rtcEpoch();
  return RTC_RUNNING;
}
bool rtcBegin() { return true; }
uint32_t rtcEpoch() { return g_epoch + millis() / 1000; }
void rtcSetEpoch(uint32_t e) { g_rtcStopped = false; g_epoch = e - millis() / 1000; }
bool batBegin() { return true; }
void pmuEnablePanel() {}
int batPercent() { return 87; }
bool batCharging() { return false; }
extern bool g_emuUsb, g_emuPwr;
bool usbPresent() { return g_emuUsb; }
void pwrSetup() {}
bool pwrShortPressed() { bool p = g_emuPwr; g_emuPwr = false; return p; }
bool g_pwrHeld = false;
bool pwrHeld() { bool h = g_pwrHeld; g_pwrHeld = false; return h; }

// --- audio (silent) ---
void audioBegin() {}
uint32_t audioGaps() { return 0; }
void sfxPlay(uint8_t) {}
// no radio here; the protocol itself is exercised by tests/link_test.cpp
struct Link;
// No radio here at all, which is why lossy_test drives Link directly instead
// of going through this.
bool linkNowBegin(Link *) { return false; }
void linkNowEnd() {}
bool linkNowUp() { return false; }
void linkNowPoll() {}
static LinkNowStats gNoStats;
const LinkNowStats &linkNowStats() { return gNoStats; }
int8_t linkNowRssi() { return 0; }
// audio is silent here, but the sketch calls these, so they have to exist
uint8_t g_emuVol = 7, g_emuMusic = 0;
void audioMusic(uint8_t id) { g_emuMusic = id; }
uint8_t g_emuVolStored = 7;            // what a reboot would come back with
void audioSetVolume(uint8_t v, bool store) {
  g_emuVol = v > 10 ? 10 : v;
  if (store) g_emuVolStored = g_emuVol;
}
uint8_t audioVolume() { return g_emuVol; }
static bool g_emuSnd = true;
void audioSetEnabled(bool on) { g_emuSnd = on; }
bool audioEnabled() { return g_emuSnd; }

// Why the last run ended. The tests link this file but not main_sdl.cpp, so the
// state lives here and the GUI sets it after reading a simulated crash.
static int g_resetReason = ESP_RST_POWERON;
esp_reset_reason_t emuResetReason() { return g_resetReason; }
void emuSetResetReason(int r) { g_resetReason = r; }

// ---- motion sensor: absent unless a test says which way is up
#include "tilt.h"
bool g_imuThere = false;
Vec3 g_imuUp = { 0, 0, 1 };
static bool imuOn = false;
bool imuBegin() { imuOn = g_imuThere; return imuOn; }
void imuEnd() { imuOn = false; }
bool imuRead(Vec3 &up) { if (!imuOn) return false; up = g_imuUp; return true; }

// ---- the card and the spare saves: in memory, for the tests
#include "backup.h"
#include "save.h"
#include <map>
std::map<std::string, std::string> g_card;
uint32_t g_board = 0xA1B2C3;
size_t cardRead(const char *path, uint8_t *buf, size_t cap) {
  auto i = g_card.find(path);
  if (i == g_card.end() || i->second.size() > cap) return 0;
  memcpy(buf, i->second.data(), i->second.size());
  return i->second.size();
}
bool cardWrite(const char *path, const uint8_t *buf, size_t n) {
  g_card[path] = std::string((const char *)buf, n);
  return true;
}
void cardRemove(const char *path) { g_card.erase(path); }
void cardList(const char *dir, void (*each)(const char *)) {
  std::string d = std::string(dir) + "/";
  for (auto &f : std::map<std::string, std::string>(g_card))
    if (!f.first.compare(0, d.size(), d)) each(f.first.c_str() + d.size());
}
uint32_t boardNumber() { return g_board; }
const SaveFlash *g_saveFlash = nullptr;        // off unless a test gives it one
const SaveFlash *saveFlashPartition() { return g_saveFlash; }
// ---- steps and naps: a test says how many were walked, and counts the naps
uint16_t g_emuSteps = 0;
void stepsBegin() {}
void stepsSample(bool) {}
uint16_t stepsTake() { uint16_t n = g_emuSteps; g_emuSteps = 0; return n; }
bool stepsWorking() { return true; }
#include "power.h"
bool g_emuDark = false, g_emuNapTouch = false;
uint32_t g_emuNaps = 0;
void powerDark(bool d) { g_emuDark = d; }
void emuSkip(uint32_t ms) __attribute__((weak));   // clock.cpp is not in every test
bool powerNap(uint32_t ms) { g_emuNaps++; if (emuSkip) emuSkip(ms); bool t = g_emuNapTouch; g_emuNapTouch = false; return t; }
bool g_emuUsb = true, g_emuPwr = false, g_emuBusy = false, g_emuQuiet = false;
void audioQuiet(bool on) { g_emuQuiet = on; }
bool audioBusy() { return g_emuBusy; }
// ---- the microphones: absent unless a test says otherwise. A test makes its own
// sounds and feeds them to `mic`; here is only whether anybody is listening.
#include "mic.h"
Mic mic;
bool g_micThere = false, g_micHush = false;
static bool micIsOn = false;
bool micBegin(bool hush) { micIsOn = g_micThere; g_micHush = micIsOn && hush; mic.drift = false; return micIsOn; }
void micEnd() { micIsOn = g_micHush = false; mic.level = 0; }
bool micOn() { return micIsOn; }
void micPoll() {}
