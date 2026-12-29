// The visiting friend: the rules in friends.cpp, and the main screen with two on it.
//
// What must never break: a visit costs no energy, joy from it runs out, a friend
// cannot be neglected or lost, and a friendship stays with the creature it belongs to
// however the party and the box are shuffled.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "friends.h"
#include "pet.h"
#include "sdmon.h"
#include "uitouch.h"
#include "visit.h"
#include <cstdio>
#include <cstring>
#include <string>
uint32_t g_seed = 1234; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX = 0, g_touchY = 0; volatile bool g_touchDown = false;
void FakeESP::restart() { exit(0); }
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }
void setup(); void loop(); void render(); void onTap(int16_t, int16_t); void onSwipe(int);
void ensureMon(); uint32_t framePeriod();
extern Pet pet; extern PmdMon pmd; extern float frameMs; extern UiCanvas *gfx;
extern bool partyOpen, boxOpen, trainOpen, menuOpen;
extern uint8_t partyDetail, boxDetail;
extern uint32_t lastInteract;

static int bad = 0;
static void ck(bool ok, const char *w) { printf("%s  %s\n", ok ? "PASS" : "FAIL", w); if (!ok) bad++; }

static PartyMon mon(int16_t dex, int lvl) {
  Pet t; t.dbgHatchAs(dex, false);
  t.ageMinutes = (lvl - 1) * MINUTES_PER_LEVEL; t.relearnFromLevel();
  PartyMon m; m.dex = dex; m.level = lvl; m.ivAtk = m.ivDef = m.ivSpe = m.ivHp = 20;
  for (int i = 0; i < MOVE_SLOTS; i++) m.moves[i] = t.moves[i];
  return m;
}
static void well() { pet.fullness = pet.hygiene = pet.energy = 100; pet.poops = 0; pet.weight = 0; }
static void draw(int n) { frameMs = 33; for (int i = 0; i < n; i++) { ensureMon(); visitLoop(); render(); } }

// Draws until `sc` has come and gone, or a minute of it has passed
static int length(uint8_t sc) {
  int n = 0;
  while (visitScene() == sc && n < 3000) { draw(1); n++; }
  return n * 33;
}

int main() {
  setup();
  pet.chooseStarter(4);
  pet.dbgHatchAs(5, false);
  pet.ageMinutes = 18 * MINUTES_PER_LEVEL + 1;
  pet.ivAtk = pet.ivDef = pet.ivSpe = pet.ivHp = 20;
  pet.relearnFromLevel(); pet.checkLearnGates();
  while (pet.hasLearnOffer()) pet.declineLearn();
  well();
  party.replaceAt(0, mon(25, 36));     // PIKACHU: no kin
  party.replaceAt(1, mon(4, 15));      // CHARMANDER: family
  party.replaceAt(2, mon(143, 60));

  // ---- the rules
  friends.newDay(100);
  ck(friends.invite(pet, 0) && friends.out(), "somebody in the party can be invited");
  ck(!friends.invite(pet, 4), "an empty slot cannot");
  ck(friends.bonus(pet) == 2, "17 levels higher: +2 to training");
  pet.joy = 40; well();
  Pet alone = pet;
  for (int i = 0; i < 20; i++) { well(); pet.energy = 80; pet.dbgTick(); friends.minute(pet); }
  ck(pet.joy == 60 && friends.s.joy == 20, "twenty minutes of company: joy up by twenty");
  well(); pet.energy = 80; pet.dbgTick(); uint8_t e = pet.energy; friends.minute(pet);
  ck(pet.energy == e && e == 79, "the visit takes no energy");
  for (int i = 0; i < 60; i++) { well(); pet.joy = min<int>(pet.joy, 60); pet.dbgTick(); friends.minute(pet); }
  ck(friends.s.joy == FR_JOY_DAY, "and it stops at the day's limit");
  pet.joy = 60;
  for (int i = 0; i < JOY_BAR_MIN / 5; i++) { well(); pet.dbgTick(); friends.minute(pet); }
  ck(pet.joy == 50, "after which joy falls at half speed");   // a fifth of a bar, halved
  friends.newDay(101); pet.joy = 78;
  for (int i = 0; i < 10; i++) { well(); pet.dbgTick(); friends.minute(pet); }
  ck(pet.joy <= FR_JOY_TOP, "never past the top");

  friends.newDay(102); friends.s.bond[0] = 30; friends.invite(pet, 0);
  for (int i = 0; i < 200; i++) { well(); friends.minute(pet); }
  ck(friends.bond(0) == 30 + FR_DAY, "ten points of friendship a day, then no more");
  friends.invite(pet, 1);
  for (int i = 0; i < 200; i++) { well(); friends.minute(pet); }
  ck(friends.bond(1) == 30 + FR_DAY_KIN, "fifteen inside the family");
  pet.hygiene = 10;
  for (int i = 0; i < 20; i++) friends.minute(pet);
  ck(friends.bond(1) == 45 - 10, "it cools while the host is filthy");
  friends.home();
  uint8_t b1 = friends.bond(1);
  for (int i = 0; i < 100; i++) friends.minute(pet);
  ck(friends.bond(1) == b1, "but never while it is away");
  ck(Friends::kin(136, 133) && Friends::kin(196, 134) && Friends::kin(6, 4) && !Friends::kin(25, 7),
     "families, EEVEE's branches included");

  // training
  well(); friends.invite(pet, 2); pet.buddyBonus = friends.bonus(pet);
  ck(pet.buddyBonus == 3, "forty levels higher: +3");
  pet.trAtk = 0; ck(pet.trainStrength(40) == 13, "and the punching bag gives it");
  ck(pet.trainStrength(0) == 0, "but not for doing nothing");
  pet.trAtk = pet.trMaxAtk(); ck(pet.trainStrength(40) == 0, "nor past the IV ceiling");
  pet.buddyBonus = 0;

  // slots
  friends.s.bond[0] = 77; friends.invite(pet, 0);
  party.swapPartyBox(0, 3);
  ck(friends.bond(9) == 77 && friends.s.visit == 9 && friends.bond(0) == FR_START,
     "moving it to the box takes the friendship and the visit along");
  Friends again; again.begin();
  ck(again.bond(9) == 77 && again.s.visit == 9, "and a restart finds them there");
  party.boxReleaseAt(3);
  ck(!friends.out() && friends.bond(9) == FR_START, "releasing it ends the visit");
  party.replaceAt(0, mon(25, 36));
  friends.s.bond[0] = 90; friends.save();
  party.slots[0] = mon(7, 5); party.save();     // behind its back, as an old firmware would
  again.begin();
  ck(again.bond(0) == FR_START, "a stranger in the slot does not inherit it");
  party.replaceAt(0, mon(25, 36));

  // nights
  friends.s.bond[0] = 59; friends.invite(pet, 0); friends.bedtime();
  ck(!friends.out(), "goes home at bedtime");
  friends.s.bond[0] = 60; friends.invite(pet, 0); friends.bedtime();
  ck(friends.out(), "sleeps over from 60");
  friends.home();
  pet.sleeping = true; ck(!friends.invite(pet, 0), "nobody comes to a sleeping pet"); pet.sleeping = false;

  // ---- battles
  {
    friends.newDay(200);
    int rounds = 0, wins = 0, stuck = 0;
    for (int i = 0; i < 300; i++) {
      FriendDuel d; d.start(pet, party.slots[i % 3], false);
      TurnLog l; int n = 0;
      if (d.c[1].level != pet.level()) stuck++;
      while (d.act(l) >= 0 && n < 100) n++;
      if (n >= 100) stuck++;
      rounds += n; wins += d.won;
    }
    printf("      %.1f actions a battle, %d%% won\n", rounds / 300.0, wins / 3);
    ck(!stuck, "every battle ends, at the pet's level");
    ck(party.slots[2].level == 60, "and the friend keeps its own");
    PartyMon dumb = party.slots[0]; memset(dumb.moves, 0, sizeof(dumb.moves));
    FriendDuel d; d.start(pet, dumb, false);
    ck(d.c[1].moves[0] != 0, "one banked without moves still has something to do");

    friends.invite(pet, 0); friends.s.bond[0] = 30; pet.trAtk = pet.trDef = pet.trSpe = 0;
    e = pet.energy;
    DuelPrize r = friends.settle(pet, false, true);
    ck(r.gain == 3 && r.bond == 2 && friends.bond(0) == 32, "a training win: +3 and friendship +2");
    r = friends.settle(pet, false, false); ck(r.gain == 1, "a loss still teaches +1");
    friends.settle(pet, false, true);
    r = friends.settle(pet, false, true);
    ck(r.spent && !r.gain && !r.bond, "the fourth of the day is just for fun");
    friends.s.bond[0] = 5; pet.joy = 50;
    ck(friends.wantsFight(), "rivals want to fight");
    r = friends.settle(pet, true, false);
    ck(pet.joy == 40 && friends.bond(0) == FR_CLEARED && !friends.wantsFight(), "losing that costs joy, and clears the air");
    ck(pet.energy == e, "no battle takes energy");
    friends.home();
  }

  // ---- on the screen
  pet.ageMinutes = 18 * MINUTES_PER_LEVEL + 1; well(); pet.joy = 70;
  pet.lastSeenEpoch = 300 * 86400UL;
  draw(3);
  while (pet.hasLearnOffer()) pet.declineLearn();
  if (!pmd.loaded) { printf("SKIP  no sprites here, the screen half needs them\n"); return bad ? 1 : 0; }
  onSwipe(1); draw(1);
  ck(partyOpen, "swipe right: the party");
  onTap(100, 110); draw(1); ck(partyDetail == 1, "its sheet");
  onTap(216, 360);
  ck(visitShown() && !partyOpen && friends.s.visit == 0, "INVITE brings it out");
  ck(visitScene() == VS_GREET, "it walks in");
  int ms = length(VS_GREET); printf("      greeting %d ms\n", ms);
  ck(ms > 1000 && ms < 8000, "and the greeting ends");

  struct { uint8_t sc; const char *n; } ALL[] = {
    { VS_CHASE, "chase" }, { VS_BALL, "ball" }, { VS_BERRY, "berry" }, { VS_NAP, "nap" },
    { VS_DANCE, "dance" }, { VS_WALK, "walk" }, { VS_REST, "rest" }, { VS_TAP_PET, "pet tapped" },
    { VS_TAP_FRIEND, "friend tapped" } };
  friends.s.selfStart = 1;
  for (auto &a : ALL) {
    visitPlay(a.sc);
    int n = 0; bool inside = true;
    while (visitScene() == a.sc && n < 600) {
      draw(1); n++;
      if (visitX(0) < 60 || visitX(0) > 400 || visitX(1) < 60 || visitX(1) > 400) inside = false;
      if (n > 5 && a.sc == VS_WALK) break;
    }
    printf("      %s %d ms\n", a.n, n * 33);
    char w[80]; snprintf(w, sizeof(w), "%s ends, and both stay on the screen", a.n);
    ck(n < 600 && inside, w);
  }
  visitPlay(VS_REST); draw(2);
  uint8_t joy = pet.joy;
  onTap((int)visitX(1), 260); ck(visitScene() == VS_TAP_FRIEND && pet.joy == joy, "tapping the friend is a hello, no joy");
  onTap((int)visitX(0), 260); ck(pet.joy > joy, "tapping your own is still a caress");
  joy = pet.joy;
  onTap(VISIT_BTN_X, VISIT_BTN_Y); ck(visitMenuOpen(), "the heart opens the panel");
  draw(1); onTap(233, VISIT_MENU_Y(1) + 20);
  ck(visitFighting() && !visitMenuOpen(), "TRAINING BATTLE starts one");
  onTap(266, 405); onTap(233, 60); onSwipe(1);
  ck(!menuOpen && !partyOpen, "nothing answers while they fight");
  e = pet.energy; uint8_t left = friends.sparsLeft();
  ms = length(VS_DUEL); printf("      battle %d ms\n", ms);
  ck(ms < 40000 && visitScene() == VS_MAKEUP && friends.sparsLeft() == left - 1, "it ends by itself and they make up");
  ck(pet.energy == e, "no energy gone");
  length(VS_MAKEUP);

  friends.s.bond[0] = 5; friends.s.fought[0] = 0; lastInteract = millis() - 10000;
  bool dared = false;
  for (int i = 0; i < 1500 && !dared; i++) { draw(1); dared = visitScene() == VS_CHALLENGE; }
  ck(dared, "a rival picks a fight without being asked");
  for (int i = 0; i < 1500 && friends.bond(0) < FR_CLEARED; i++) draw(1);
  ck(friends.bond(0) == FR_CLEARED, "and it is settled");
  friends.s.selfStart = 0; friends.s.spars = 0; friends.s.bond[0] = 50; bool self = false;
  for (int i = 0; i < 30000 && !self; i++) { draw(1); self = visitScene() == VS_DUEL && friends.s.selfStart; }
  ck(self, "they start one training battle themselves");

  // asleep in the middle of it
  pet.sleeping = true; draw(2);
  ck(!visitFighting() && !friends.out(), "falling asleep stops the fight and it goes home");
  for (int i = 0; i < 400 && visitShown(); i++) draw(1);
  ck(!visitShown(), "it walks out of the picture");
  pet.sleeping = false; draw(3);
  friends.s.bond[0] = 80; ck(visitInvite(0), "invited again"); length(VS_GREET);
  pet.sleeping = true; draw(3); ck(visitScene() == VS_BED && friends.out(), "a good friend stays the night");
  pet.sleeping = false; draw(2); ck(visitScene() != VS_BED, "and gets up with it");
  onTap(VISIT_BTN_X, VISIT_BTN_Y); draw(1); onTap(233, VISIT_MENU_Y(2) + 20); draw(1);
  ck(visitLeaving() && !friends.out(), "SEND HOME");
  for (int i = 0; i < 400 && visitShown(); i++) draw(1);

  // from the box
  party.swapPartyBox(0, 0);
  partyOpen = boxOpen = true; boxDetail = 1; draw(1);
  onTap(216, 360); ck(friends.s.visit == PARTY_SLOTS && visitShown(), "INVITE from the box");
  pet.release(); draw(2);
  ck(!visitShown() && !friends.out(), "nobody visits a farewell");

  printf("%s\n", bad ? "SOME FAILED" : "ALL PASS");
  return bad ? 1 : 0;
}
