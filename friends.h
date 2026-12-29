#pragma once
#include <Arduino.h>
#include "battle.h"
#include "party.h"

class Pet;

// The visiting friend: one Pokemon from the party or the box that comes out on
// the main screen. This file is the RULES and the save; visit.cpp is what you see.
//
// It has no needs, it costs no energy, and it cannot be lost. What it does:
//  - joy rises instead of falling, up to FR_JOY_DAY a day and never past
//    FR_JOY_TOP; after that joy still falls, at half the speed
//  - a higher level friend adds 1 to 3 points to anything you train
//  - friendship grows while it is out, and unlocks things to do together
//
// All of it is stored in ONE new key, "frnd". PartyMon is not touched: its layout
// is what the party's migration rests on.
#define FR_SLOTS (PARTY_SLOTS + BOX_SLOTS)      // 0-5 the party, 6-23 the box
#define FR_START 30            // friendship with somebody who never visited
#define FR_RIVAL 15            // under this they do not get on
#define FR_PLAY 40             // ball, berry
#define FR_CLOSE 60            // naps, and it stays for the night
#define FR_BEST 100            // the dance
#define FR_JOY_DAY 30
#define FR_JOY_TOP 80
#define FR_DAY 10              // most friendship a day...
#define FR_DAY_KIN 15          // ...with the same type or the same family
#define FR_SPARS 3             // training battles a day that pay
#define FR_CLEARED 20          // where a low friendship battle leaves things
#define FR_DUEL_ROUNDS 10      // then whoever is in better shape wins

// Everything that is saved. Add at the end only.
struct FriendSave {
  uint32_t day = 0;            // the day the counters below belong to
  int8_t visit = -1;           // who is out, -1 nobody
  uint8_t joy = 0;             // joy given today
  uint8_t spars = 0;           // training battles paid today
  uint8_t selfStart = 0;       // they already started one themselves today
  int16_t dex[FR_SLOTS];       // who each number belongs to, checked on loading
  uint8_t bond[FR_SLOTS];
  uint8_t today[FR_SLOTS];     // friendship gained today
  uint8_t fought[FR_SLOTS];    // the low friendship battle of today is done
  FriendSave();
};

struct DuelPrize {
  bool won = false;
  int8_t stat = -1;            // 0 STR, 1 DEF, 2 SPD, -1 none
  uint8_t gain = 0;            // points on that stat
  uint8_t bond = 0;            // friendship gained (training)
  bool joyLost = false;
  bool spent = false;          // no reward left today
};

class Friends {
public:
  FriendSave s;

  void begin();                              // Party::begin() calls this
  bool save();
  bool saveChecked();                        // read back; true if really stored
  void flush() { if (dirty) save(); }        // beside pet.flushSave()

  static PartyMon *at(int slot);             // nullptr: no such slot, or empty
  PartyMon *guest() const { return at(s.visit); }
  bool out() const { return s.visit >= 0; }

  void shiftDays(int32_t days) { if (s.day) { s.day += days; dirty = true; } }
  void newDay(uint32_t day);                 // starts the daily counters over
  bool invite(const Pet &p, int slot);
  void home();
  void bedtime();                            // goes home unless it sleeps over
  // One minute of the game, straight after the pet's own.
  void minute(Pet &p);

  uint8_t bond(int slot) const { return slot >= 0 && slot < FR_SLOTS ? s.bond[slot] : 0; }
  uint8_t bondNow() const { return bond(s.visit); }
  static uint8_t rank(uint8_t bond);         // 0 rivals .. 4 best friends
  static bool kin(int16_t a, int16_t b);     // same type or same family
  uint8_t bonus(const Pet &p) const;         // what it adds to training
  uint8_t sparsLeft() const { return s.spars >= FR_SPARS ? 0 : FR_SPARS - s.spars; }
  bool wantsFight() const { return out() && bondNow() < FR_RIVAL && !s.fought[s.visit]; }

  DuelPrize settle(Pet &p, bool grudge, bool won);

  // The party keeps these in step
  void cleared(int slot);                    // somebody else, or nobody, is there now
  void swapped(int a, int b);
  // The pet and whoever was in this slot have changed places. What they had is
  // between the two of them, so it stays, and so does a visit.
  void traded(int slot);

private:
  bool opened = false, dirty = false;
  uint8_t mins = 0;                          // of this visit, for "every other"
  uint8_t lost = 0;                          // joy lost and not yet half given back
};
extern Friends friends;

// Two that fight by themselves, with the real battle rules, one action at a time.
struct FriendDuel {
  Combatant c[2];              // 0 the pet, 1 the friend, both at the pet's level
  bool grudge = false, over = false, won = false;
  uint8_t round = 0;

  void start(const Pet &p, const PartyMon &m, bool grudge);
  int act(TurnLog &log);       // the next action: who did it, -1 when it is over

private:
  uint8_t mv[2] = { 0, 0 };
  uint8_t step = 0, first = 0;
};
