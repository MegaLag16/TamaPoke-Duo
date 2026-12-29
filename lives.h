#pragma once
#include <Arduino.h>
#include "friends.h"
#include "party.h"

class Pet;

// Trading places with a party Pokemon, at any time.
//
// Whoever steps back RESTS: it does not age, needs nothing and cannot be lost, and
// it takes up its life exactly where it left off when it is called again. So the
// farewell counts only the days a creature has spent OUT.
//
// PartyMon has no room for any of that and must not grow (the party's migration
// reads old saves by its size), so what is missing sits beside it, by slot, in one
// new key: "life". A slot without a record is a creature that ended its life by a
// farewell or a release. It comes back as it always has: grown up, its level final.
struct Life {
  uint32_t age = 0;            // minutes; with xp, where its level comes from
  uint32_t xp = 0;
  int16_t dex = 0;             // whose record this is, 0 = none
  uint16_t xpDay = 0, xpToday = 0;
  uint16_t careDay = 0;        // the day bondToday belongs to
  uint8_t full = 80, joy = 80, energy = 80, hygiene = 100, weight = 0;
  uint8_t farWait = 0;         // STAY TOGETHER: when to ask again, in units of 6 minutes
  uint8_t bond = 0, bondToday = 0;
  uint8_t mistakes = 0, evoPen = 0, learnLv = 0, neglect = 0;
  uint8_t mastery[3] = { 0, 0, 0 };
  uint8_t flags = 0;
};
// its level is final; favourite berry known; from bit 2 on, messes on the floor (0-3)
enum : uint8_t { LF_GROWN = 1, LF_BERRY = 2, LF_MESS = 2 };
static_assert(sizeof(Life) == 32, "Life is saved as it is: 24 of them are the most a backup field holds");

class Lives {
public:
  Life s[FR_SLOTS];            // 0-5 the party, 6-23 the box, as in friends.h

  void begin();                // Party::begin() calls this
  bool save();
  // The record of whoever is in this slot now, or nullptr
  const Life *of(int slot) const;
  bool growing(int slot) const { const Life *l = of(slot); return l && !(l->flags & LF_GROWN); }

  // The party keeps these in step, like the friendships
  void cleared(int slot);
  void swapped(int a, int b);
  // The date was corrected: what they did today is still today
  void shiftDays(int32_t days);

private:
  bool opened = false;
};
extern Lives lives;

bool canSwap(const Pet &p, int slot);     // slot: 0-5, somebody in it, both of them free
bool swapWithParty(Pet &p, int slot);
// Finishes a swap the power was cut in the middle of, on a board without the
// ring of spare saves (save.h). Call once, after both have loaded.
void swapResume(Pet &p);
