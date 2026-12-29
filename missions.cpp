#include "missions.h"
#include <Preferences.h>
#include "party.h"
#include "pet.h"
#include "save.h"

Missions missions;

static const uint8_t GOAL[MK_COUNT] = {
  3, 1, 5, 1,        // meals, its favourite, strokes, all bars at 80
  3, 3, 2, 3,        // mini games, different ones, trainings, all three stats
  1, 2, 2, 1, 1,     // wild win, two of them, two wins, a gym leader, a friendly battle
};
#define BARS_AT 80

uint8_t missionGoal(uint8_t k) { return k < MK_COUNT ? GOAL[k] : 1; }

void Missions::begin() {
  s = MissionSave();
  opened = true;
  dirty = false;
  Preferences p;
  if (!p.begin("tamapoke", true)) return;
  if (p.getBytesLength("misn") == sizeof(s)) p.getBytes("misn", &s, sizeof(s));
  p.end();
  // Dealt by a firmware that knows more kinds than this one: deal again
  bool any = false, all = true;
  for (uint8_t k : s.kind) { any |= k != MK_NONE; all &= k < MK_COUNT; }
  if (any && !all) s = MissionSave();
}

bool Missions::save() {
  if (!opened) return false;
  dirty = false;
  SaveTxn txn;
  Preferences p;
  if (!p.begin("tamapoke", false)) return false;
  bool ok = p.putBytes("misn", &s, sizeof(s)) == sizeof(s);
  p.end();
  return ok;
}

// Only what can be done today: a gym leader needs one already beaten (they can be
// fought again), a friendly battle somebody to have it with.
static bool possible(uint8_t k, const Pet &p) {
  if (k == MK_GYM) return p.badgeCount(false) > 0;
  if (k == MK_SPAR) return party.count() + party.boxCount() > 0;
  return true;
}

void Missions::newDay(uint32_t day, const Pet &p) {
  if (!day || (day == s.day && ready())) return;
  static const uint8_t FROM[MISSIONS + 1] = { MK_FEED, MK_MINI, MK_WILD, MK_COUNT };
  for (uint8_t i = 0; i < MISSIONS; i++) {
    uint32_t h = (day * 2654435761u) ^ (i * 40503u);       // the same all day long
    h ^= h >> 15;
    h *= 2246822519u;
    h ^= h >> 13;
    const uint8_t n = FROM[i + 1] - FROM[i], was = s.kind[i];
    uint8_t at = h % n;
    for (uint8_t tries = 0; tries < n; tries++, at = (at + 1) % n)
      if (FROM[i] + at != was && possible(FROM[i] + at, p)) break;
    s.kind[i] = FROM[i] + at;
    s.have[i] = 0;
    s.seen[i] = 0;
  }
  s.day = day;               // what is owed from yesterday is still paid
  dirty = true;
}

bool Missions::step(uint8_t i, uint8_t n) {
  const uint8_t goal = missionGoal(s.kind[i]);
  if (s.have[i] >= goal) return false;
  s.have[i] = min<int>(goal, s.have[i] + n);
  if (s.have[i] >= goal) {
    s.owed++;
    if (doneCount() == MISSIONS) s.owedAll = 1;
  }
  dirty = true;
  return true;
}

uint8_t Missions::doneCount() const {
  uint8_t n = 0;
  for (uint8_t i = 0; i < MISSIONS; i++) n += done(i);
  return n;
}

bool Missions::event(uint8_t ev, uint8_t arg) {
  if (!opened || !ready()) return false;
  bool moved = false;
  for (uint8_t i = 0; i < MISSIONS; i++) {
    bool hit = false;
    switch (s.kind[i]) {
      case MK_FEED:  hit = ev == ME_FEED; break;
      case MK_LOVED: hit = ev == ME_LOVED; break;
      case MK_PET:   hit = ev == ME_PET; break;
      case MK_MINI:  hit = ev == ME_MINI; break;
      case MK_TRAIN: hit = ev == ME_TRAIN; break;
      case MK_WILD: case MK_WILD2: hit = ev == ME_WILD; break;
      case MK_WINS:  hit = ev == ME_WILD || ev == ME_GYM; break;
      case MK_GYM:   hit = ev == ME_GYM; break;
      case MK_SPAR:  hit = ev == ME_SPAR; break;
      case MK_DIFF: case MK_ALLROUND: {
        const uint32_t bit = 1UL << (arg & 31);
        if (ev != (s.kind[i] == MK_DIFF ? ME_MINI : ME_TRAIN) || (s.seen[i] & bit)) break;
        s.seen[i] |= bit;
        hit = true;
        break;
      }
    }
    if (hit) moved |= step(i);
  }
  return moved;
}

bool Missions::bars(const Pet &p) {
  if (!opened || !ready() || p.isEgg()) return false;
  bool moved = false;
  for (uint8_t i = 0; i < MISSIONS; i++)
    if (s.kind[i] == MK_BARS && !done(i) && p.lowestStat() >= BARS_AT) moved |= step(i);
  return moved;
}

MissionPrize Missions::pay(Pet &p) {
  MissionPrize r;
  if (!owes() || p.isEgg() || p.ceremony != CER_NONE) return r;
  r.count = s.owed;
  r.all = s.owedAll;
  r.xp = p.addXp(min<int>(255, s.owed * MISSION_XP + (s.owedAll ? MISSION_XP_ALL : 0)));
  r.level = p.lastXpLevel;
  if (!r.xp) {
    r.gain = p.rewardTraining(s.owed * MISSION_TRAIN + (s.owedAll ? MISSION_TRAIN_ALL : 0), r.stat);
    r.mastery = p.lastMastery;
  }
  s.owed = s.owedAll = 0;
  dirty = true;
  p.saveSoon();
  return r;
}
