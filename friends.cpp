#include "friends.h"
#include <Preferences.h>
#include <string.h>
#include "dex.h"
#include "pet.h"
#include "save.h"

Friends friends;

FriendSave::FriendSave() {
  for (int i = 0; i < FR_SLOTS; i++) {
    dex[i] = 0;
    bond[i] = FR_START;
    today[i] = fought[i] = 0;
  }
}

PartyMon *Friends::at(int slot) {
  if (slot < 0 || slot >= FR_SLOTS) return nullptr;
  PartyMon &m = slot < PARTY_SLOTS ? party.slots[slot] : party.box[slot - PARTY_SLOTS];
  return m.empty() ? nullptr : &m;
}

void Friends::begin() {
  s = FriendSave();
  mins = 0;
  opened = true;
  dirty = false;
  Preferences p;
  if (p.begin("tamapoke", true)) {
    if (p.getBytesLength("frnd") == sizeof(s)) p.getBytes("frnd", &s, sizeof(s));
    p.end();
  }
  // Each number remembers whose it is, so a party that changed behind our back (an
  // older firmware, a power cut between two writes) starts afresh and never hands
  // one creature's friendship to another.
  for (int i = 0; i < FR_SLOTS; i++) {
    PartyMon *m = at(i);
    int16_t d = m ? m->dex : 0;
    if (s.dex[i] != d) {
      if (s.visit == i) s.visit = -1;
      s.dex[i] = d;
      s.bond[i] = FR_START;
      s.today[i] = s.fought[i] = 0;
    }
    if (s.bond[i] > 100) s.bond[i] = 100;
  }
  if (!at(s.visit)) s.visit = -1;
}

bool Friends::save() {
  if (!opened) return false;
  dirty = false;
  SaveTxn txn;
  Preferences p;
  if (!p.begin("tamapoke", false)) return false;
  bool ok = p.putBytes("frnd", &s, sizeof(s)) == sizeof(s);
  p.end();
  return ok;
}

bool Friends::saveChecked() {
  if (!save()) return false;
  FriendSave b;
  Preferences p;
  if (!p.begin("tamapoke", true)) return false;
  bool ok = p.getBytesLength("frnd") == sizeof(b) &&
            p.getBytes("frnd", &b, sizeof(b)) == sizeof(b) && !memcmp(&b, &s, sizeof(b));
  p.end();
  return ok;
}

void Friends::newDay(uint32_t day) {
  if (!day || day == s.day) return;
  // Not on the very first call: there is no yesterday to end.
  if (s.day && out() && bondNow() < FR_CLOSE) s.visit = -1;
  s.day = day;
  s.joy = s.spars = s.selfStart = 0;
  for (int i = 0; i < FR_SLOTS; i++) s.today[i] = s.fought[i] = 0;
  dirty = true;
}

bool Friends::invite(const Pet &p, int slot) {
  if (!at(slot) || p.isEgg() || p.sleeping || p.ceremony != CER_NONE) return false;
  s.visit = (int8_t)slot;
  s.dex[slot] = at(slot)->dex;
  mins = 0;
  dirty = true;
  return true;
}

void Friends::home() {
  if (!out()) return;
  s.visit = -1;
  dirty = true;
}

void Friends::bedtime() {
  if (out() && bondNow() < FR_CLOSE) home();
}

void Friends::minute(Pet &p) {
  if (!out()) return;
  if (!guest() || p.isEgg() || p.ceremony != CER_NONE) { home(); return; }
  if (p.sleeping) return;
  mins++;
  bool bad = p.fullness < 30 || p.hygiene < 30;

  // The pet's own minute has just taken p.joyLost off; most minutes that is nothing.
  if (!bad && p.joy + p.joyLost < FR_JOY_TOP && s.joy < FR_JOY_DAY) {
    p.joy += p.joyLost + 1;
    s.joy++;
  } else {
    for (lost += p.joyLost; lost >= 2; lost -= 2)     // half of it back
      if (p.joy < 100) p.joy++;
  }

  uint8_t &b = s.bond[s.visit], &t = s.today[s.visit];
  bool close = kin(p.speciesId, guest()->dex);
  if (bad) {
    if (mins % 2 == 0 && b) b--;
  } else if (mins % (close ? 2 : 3) == 0 && b < 100 && t < (close ? FR_DAY_KIN : FR_DAY)) {
    b++;
    t++;
  }
  dirty = true;
}

uint8_t Friends::rank(uint8_t b) {
  return b >= FR_BEST ? 4 : b >= FR_CLOSE ? 3 : b >= FR_PLAY ? 2 : b >= FR_RIVAL ? 1 : 0;
}

// EEVEE's table entry names only one of its branches, so they are matched by hand.
static int16_t familyOf(int16_t d) {
  for (int hop = 0; hop < 3; hop++) {
    int16_t from = 0;
    for (int16_t i = 1; i <= DEX_COUNT && !from; i++)
      if (DEX_TBL[i].evolvesTo == d) from = i;
    if (!from) break;
    d = from;
  }
  for (int16_t e : EEVEE_EVOS)
    if (e == d) return 133;
  return d;
}

bool Friends::kin(int16_t a, int16_t b) {
  if (a < 1 || b < 1 || a > DEX_COUNT || b > DEX_COUNT) return false;
  const DexEntry &x = DEX_TBL[a], &y = DEX_TBL[b];
  if (x.type1 == y.type1 || x.type1 == y.type2) return true;
  if (x.type2 != T_NONE && (x.type2 == y.type1 || x.type2 == y.type2)) return true;
  return familyOf(a) == familyOf(b);
}

uint8_t Friends::bonus(const Pet &p) const {
  PartyMon *m = guest();
  if (!m || p.isEgg()) return 0;
  int d = (int)m->level - p.level();
  return d <= 0 ? 0 : d >= 30 ? 3 : d >= 15 ? 2 : 1;
}

DuelPrize Friends::settle(Pet &p, bool grudge, bool won) {
  DuelPrize r;
  r.won = won;
  if (!out()) return r;
  uint8_t &b = s.bond[s.visit], &t = s.today[s.visit];
  uint8_t pts = 0;
  if (grudge) {
    s.fought[s.visit] = 1;
    if (b < FR_CLEARED) b = FR_CLEARED;
    if (won) pts = 3;
    else {
      p.joy = p.joy > 10 ? p.joy - 10 : 0;
      r.joyLost = true;
    }
  } else if (sparsLeft()) {
    s.spars++;
    pts = won ? 3 : 1;
    int room = min((kin(p.speciesId, guest()->dex) ? FR_DAY_KIN : FR_DAY) - (int)t, 100 - (int)b);
    r.bond = room < 0 ? 0 : room > 2 ? 2 : room;
    b += r.bond;
    t += r.bond;
  } else {
    r.spent = true;
  }
  if (pts) {
    uint8_t which = 0;
    r.gain = p.rewardTraining(pts, which);
    if (r.gain) r.stat = (int8_t)which;
  }
  dirty = true;
  if (!grudge) p.did(ME_SPAR);
  p.saveSoon();
  return r;
}

void Friends::cleared(int slot) {
  if (!opened || slot < 0 || slot >= FR_SLOTS) return;
  if (s.visit == slot) s.visit = -1;
  s.dex[slot] = at(slot) ? at(slot)->dex : 0;
  s.bond[slot] = FR_START;
  s.today[slot] = s.fought[slot] = 0;
  save();
}

void Friends::swapped(int a, int b) {
  if (!opened || a < 0 || b < 0 || a >= FR_SLOTS || b >= FR_SLOTS) return;
  auto sw = [](uint8_t &x, uint8_t &y) { uint8_t t = x; x = y; y = t; };
  sw(s.bond[a], s.bond[b]);
  sw(s.today[a], s.today[b]);
  sw(s.fought[a], s.fought[b]);
  for (int i : { a, b }) s.dex[i] = at(i) ? at(i)->dex : 0;
  if (s.visit == a) s.visit = (int8_t)b;
  else if (s.visit == b) s.visit = (int8_t)a;
  save();
}

void Friends::traded(int slot) {
  if (!opened || slot < 0 || slot >= FR_SLOTS) return;
  s.dex[slot] = at(slot) ? at(slot)->dex : 0;
  mins = 0;
  save();
}

// ---------- the battle they fight by themselves ----------

void FriendDuel::start(const Pet &p, const PartyMon &who, bool g) {
  grudge = g;
  over = won = false;
  round = step = 0;
  PartyMon m = who;              // a copy: the friend keeps its own level
  m.level = p.level();
  combatantFromPet(c[0], p);
  combatantFromParty(c[1], m);
  // Somebody banked before moves were stored knows none. Give it a plain hit
  // rather than have it stand there.
  for (Combatant &x : c) {
    bool any = false;
    for (uint8_t k : x.moves) any |= k != 0;
    for (int i = 1; i < MOVE_COUNT && !any; i++)
      if (MOVE_TBL[i].cat == MC_PHYS && MOVE_TBL[i].type == T_NORMAL &&
          MOVE_TBL[i].power == 40 && MOVE_TBL[i].effect == EF_NONE) {
        x.moves[0] = i;
        any = true;
      }
  }
}

int FriendDuel::act(TurnLog &log) {
  log = TurnLog();
  if (over) return -1;
  if (step == 0) {
    // Mostly sensible, sometimes not: always playing the best move makes every
    // fight between the same two go the same way.
    mv[0] = aiChooseMove(c[0], c[1], random(100) < 70);
    mv[1] = aiChooseMove(c[1], c[0], random(100) < 70);
    first = battleMovesFirst(c[0], mv[0], c[1], mv[1]) ? 0 : 1;
  }
  int who = step == 0 ? first : 1 - first;
  battleAct(c[who], c[1 - who], mv[who], log);
  bool down = c[0].fainted() || c[1].fainted();
  if (!down && step == 1) {
    TurnLog chip;                // burn and poison
    battleEndTurn(c[first], chip);
    if (!c[first].fainted()) battleEndTurn(c[1 - first], chip);
    down = c[0].fainted() || c[1].fainted();
    round++;
  }
  step ^= 1;
  if (down) {
    over = true;
    won = !c[0].fainted();
  } else if (round >= FR_DUEL_ROUNDS) {
    over = true;
    won = (uint32_t)c[0].hp * c[1].maxHp >= (uint32_t)c[1].hp * c[0].maxHp;
  }
  return who;
}
