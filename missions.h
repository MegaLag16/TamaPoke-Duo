#pragma once
#include <Arduino.h>

class Pet;

// Three small tasks a day: one of care, one of play, one of battle. They belong to
// the player, not to the creature, so swapping does not start them over. The same
// day always gives the same three, and a kind is never dealt two days running.
#define MISSIONS 3
#define MISSION_XP 20          // each
#define MISSION_XP_ALL 40      // on top, for the third
// What somebody whose level cannot rise is paid instead, in training points
#define MISSION_TRAIN 3
#define MISSION_TRAIN_ALL 6

// What can happen. Pet::did() reports it, from wherever it happens.
enum MissionEvent : uint8_t {
  ME_FEED = 0, ME_LOVED, ME_PET,
  ME_MINI,                     // arg: which game
  ME_TRAIN,                    // arg: 0 ATK, 1 DEF, 2 SPE
  ME_WILD, ME_GYM,             // won
  ME_SPAR,                     // a training battle with the friend, won or lost
};

// The kinds of mission. Saved by number: add at the end only.
enum MissionKind : uint8_t {
  MK_FEED = 0, MK_LOVED, MK_PET, MK_BARS,
  MK_MINI, MK_DIFF, MK_TRAIN, MK_ALLROUND,
  MK_WILD, MK_WILD2, MK_WINS, MK_GYM, MK_SPAR,
  MK_COUNT, MK_NONE = 255
};
uint8_t missionGoal(uint8_t kind);

struct MissionSave {
  uint32_t day = 0;
  uint32_t seen[MISSIONS] = { 0, 0, 0 };   // which games or stats, for "different" ones
  uint8_t kind[MISSIONS] = { MK_NONE, MK_NONE, MK_NONE };
  uint8_t have[MISSIONS] = { 0, 0, 0 };
  uint8_t owed = 0;                        // finished and not yet paid
  uint8_t owedAll = 0;                     // ...and the extra for all three
};

struct MissionPrize {
  uint8_t count = 0;           // missions this pays for, 0 = nothing to pay
  bool all = false;
  uint8_t xp = 0, level = 0;   // level: the one it reached, 0 if none
  uint8_t gain = 0, stat = 0;  // training instead: 0 ATK, 1 DEF, 2 SPE
  uint8_t mastery = 0;
};

class Missions {
public:
  MissionSave s;

  void begin();
  bool save();
  void flush() { if (dirty) save(); }
  void shiftDays(int32_t days) { if (s.day) { s.day += days; dirty = true; } }
  void newDay(uint32_t day, const Pet &p);
  bool event(uint8_t ev, uint8_t arg);     // true if it moved something on
  bool bars(const Pet &p);                 // looks at the four bars; same answer
  bool ready() const { return s.kind[0] != MK_NONE; }
  bool done(uint8_t i) const { return ready() && s.have[i] >= missionGoal(s.kind[i]); }
  uint8_t doneCount() const;
  bool owes() const { return s.owed || s.owedAll; }
  // Pays what is owed to whoever is out. Not from inside a game's own result: it uses
  // the same "last XP" fields.
  MissionPrize pay(Pet &p);

private:
  bool opened = false, dirty = false;
  bool step(uint8_t i, uint8_t n = 1);
};
extern Missions missions;
