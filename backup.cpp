#include "backup.h"
#include <Arduino.h>
#include <string.h>
#include "pet.h"
#include "save.h"
#include "sdmon.h"

#define BACKUP_EVERY_MS 3600000UL

static void pathOf(char *out, size_t n, const char *name) {
  snprintf(out, n, "/saves/%s.sav", name);
}
static void nameOf(char *out, const char *what) {
  snprintf(out, BACKUP_NAME, "%06X-%s", (unsigned)boardNumber(), what);
}

static uint8_t *buffer() {
  static uint8_t *b = nullptr;
  if (!b) b = (uint8_t *)ps_malloc(SAVE_MAX_BYTES);
  return b;
}

static bool info(const uint8_t *b, size_t n, const char *name, BackupInfo &o) {
  uint8_t started = 1;
  if (savePeek(b, n, "stpk", &started, 1) == 1 && started) return false;   // no game yet
  o = BackupInfo();
  snprintf(o.name, sizeof(o.name), "%s", name);
  uint32_t age = 0, xp = 0;
  if (savePeek(b, n, "age", &age, 4) != 4) return false;
  savePeek(b, n, "xp", &xp, 4);
  savePeek(b, n, "seen", &o.seen, 4);
  savePeek(b, n, "dexn", &o.dex, 2);
  if (o.dex < 1 || o.dex > DEX_COUNT) o.dex = -1;
  o.level = Pet::levelFor(age, xp);
  savePeek(b, n, "nick", o.nick, sizeof(o.nick) - 1);
  savePeek(b, n, "tnam", o.trainer, sizeof(o.trainer) - 1);
  return true;
}

size_t backupRead(const char *name, uint8_t *buf) {
  if (!sdReady || !name[0] || strlen(name) >= BACKUP_NAME || strpbrk(name, "/\\.")) return 0;
  char p[40];
  pathOf(p, sizeof(p), name);
  size_t n = cardRead(p, buf, SAVE_MAX_BYTES);
  BackupInfo i;
  return n && info(buf, n, name, i) ? n : 0;
}

static bool put(const char *what, const uint8_t *b, size_t n) {
  char name[BACKUP_NAME], p[40];
  nameOf(name, what);
  pathOf(p, sizeof(p), name);
  return cardWrite(p, b, n);
}

void backupTick(uint32_t ms, uint32_t epoch, bool now) {
  static uint32_t last = 0;
  static bool done = false;
  if (!sdReady || !epoch || (!now && done && ms - last < BACKUP_EVERY_MS)) return;
  uint8_t *b = buffer();
  size_t n = b ? saveExport(b, SAVE_MAX_BYTES) : 0;
  BackupInfo i;
  if (!n || !info(b, n, "", i)) return;
  done = true;
  last = ms;
  char what[4] = { 'h', (char)('0' + epoch / 3600 % 3), 0 };
  bool ok = put(what, b, n);
  // The day's copy is written once, from the first save of the day: something
  // to go back to when the last hours are what went wrong.
  what[0] = 'd';
  what[1] = (char)('0' + epoch / 86400 % 7);
  char name[BACKUP_NAME];
  nameOf(name, what);
  static uint8_t *old = nullptr;
  if (!old) old = (uint8_t *)ps_malloc(SAVE_MAX_BYTES);
  size_t m = old ? backupRead(name, old) : 0;
  uint32_t seen = 0;
  if (m) savePeek(old, m, "seen", &seen, 4);
  if (!m || seen / 86400 != epoch / 86400) ok &= put(what, b, n);
  Serial.println(ok ? "card: save copied" : "card: copy FAILED");
}

bool backupKeepOld() {
  uint8_t *b = sdReady ? buffer() : nullptr;
  size_t n = b ? saveExport(b, SAVE_MAX_BYTES) : 0;
  BackupInfo i;
  return n && info(b, n, "", i) && put("old", b, n);
}

void backupSetAside() {
  if (!backupKeepOld()) return;       // then the others are all there is
  static const char *const REST[] = { "h0", "h1", "h2", "d0", "d1", "d2", "d3", "d4", "d5", "d6" };
  for (const char *w : REST) {
    char name[BACKUP_NAME], p[40];
    nameOf(name, w);
    pathOf(p, sizeof(p), name);
    cardRemove(p);
  }
}

static void (*gEach)(const BackupInfo &);
static int gFound;
static void listed(const char *file) {
  size_t n = strlen(file);
  if (n < 5 || n - 4 >= BACKUP_NAME || strcmp(file + n - 4, ".sav")) return;
  char name[BACKUP_NAME] = "";
  memcpy(name, file, n - 4);
  uint8_t *b = buffer();
  size_t m = b ? backupRead(name, b) : 0;
  BackupInfo i;
  if (!m || !info(b, m, name, i)) return;
  gFound++;
  gEach(i);
}

int backupList(void (*each)(const BackupInfo &)) {
  if (!sdReady) return 0;
  gEach = each;
  gFound = 0;
  cardList("/saves", listed);
  return gFound;
}

static BackupInfo gBest;
bool backupLatest(BackupInfo &out) {
  gBest = BackupInfo();
  backupList([](const BackupInfo &i) {
    char mine[BACKUP_NAME];
    nameOf(mine, "");
    if (strncmp(i.name, mine, strlen(mine)) || !strcmp(i.name + strlen(mine), "old")) return;
    if (!gBest.name[0] || i.seen > gBest.seen) gBest = i;
  });
  out = gBest;
  return gBest.name[0] != 0;
}
