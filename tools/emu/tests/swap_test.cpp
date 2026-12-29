// Trading places with a party Pokemon, and the daily missions.
//
// What must never break: nobody is lost or doubled, whatever moment the power goes;
// each one goes on where it left off; resting stops the clock, so the farewell goes by
// the days spent out; and somebody who ended its life still comes back grown up.
// SHOTS=dir saves a picture of each new screen.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "friends.h"
#include "i18n.h"
#include "link.h"
#include "lives.h"
#include "missions.h"
#include "pet.h"
#include "save.h"
#include "sdmon.h"
#include "uitouch.h"
#include "visit.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
uint32_t g_seed = 77; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX = 0, g_touchY = 0; volatile bool g_touchDown = false;
void FakeESP::restart() { exit(0); }
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }
void setup(); void render(); void onTap(int16_t, int16_t); void onSwipe(int); void ensureMon();
void emuSkip(uint32_t);
void missionLoop(); uint8_t learnableFor(int16_t, uint8_t, uint8_t *, uint8_t);
extern Pet pet; extern UiCanvas *gfx; extern PmdMon pmd;
extern bool partyOpen, missionsOpen, menuOpen; extern uint8_t partyDetail;
extern uint32_t bannerUntil; extern char bannerLine[2][40];

static int bad = 0;
static void ck(bool ok, const char *w) { printf("%s  %s\n", ok ? "PASS" : "FAIL", w); if (!ok) bad++; }
static void shot(const char *n) {
  render(); render();
  const char *d = getenv("SHOTS"); if (!d) return;
  char p[300]; snprintf(p, sizeof(p), "%s/%s.ppm", d, n); FILE *f = fopen(p, "wb"); if (!f) return;
  fprintf(f, "P6\n466 466\n255\n"); const uint16_t *b = gfx->buffer();
  for (int i = 0; i < 466 * 466; i++) { int x = i % 466 - 233, y = i / 466 - 233;
    uint16_t c = x * x + y * y > 233 * 233 ? 0 : b[i];
    fputc((c >> 11) << 3, f); fputc(((c >> 5) & 63) << 2, f); fputc((c & 31) << 3, f); }
  fclose(f);
}
static void answer() { while (pet.hasLearnOffer()) pet.declineLearn(); }
static PartyMon mon(int16_t dex, int lvl) {
  PartyMon m; m.dex = dex; m.level = lvl; m.ivAtk = m.ivDef = m.ivSpe = m.ivHp = 20; m.moves[0] = 1;
  return m;
}
// Everything about the live one that has to come back unchanged
static std::string who(const Pet &p) {
  char b[300];
  snprintf(b, sizeof(b), "%d lv%u age%lu xp%lu %u/%u bars%u,%u,%u,%u mess%u w%u bond%u sl%u pen%u iv%u,%u,%u,%u "
    "tr%u,%u,%u m%u,%u,%u s%u,%u,%u med%u b%d sh%d fr%d mv%u,%u,%u,%u %s", p.speciesId, p.level(),
    (unsigned long)p.ageMinutes, (unsigned long)p.xp, p.xpToday, (unsigned)p.xpDay, p.fullness, p.joy, p.energy,
    p.hygiene, p.poops, p.weight, p.bond, p.careMistakes, p.evoPenalty(), p.ivAtk, p.ivDef, p.ivSpe, p.ivHp,
    p.trAtk, p.trDef, p.trSpe, p.mastery[0], p.mastery[1], p.mastery[2], p.stars[0], p.stars[1], p.stars[2],
    p.medals, p.berryKnown, p.shiny, p.frozen, p.moves[0], p.moves[1], p.moves[2], p.moves[3], p.nick);
  return b;
}
static void reload() { party.begin(); pet.begin(); swapResume(pet); missions.begin(); answer(); }

int main() {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  setup();
  pet.chooseStarter(4);
  pet.dbgHatchAs(4, true);
  pet.lastSeenEpoch = 20450UL * 86400 + 13 * 3600;
  pet.ageMinutes = 10 * 60 + 7; pet.xp = 95; pet.xpDay = 20450; pet.xpToday = 95;
  pet.checkLearnGates(); answer();
  pet.fullness = 61; pet.joy = 52; pet.energy = 43; pet.hygiene = 74; pet.poops = 2; pet.weight = 9;
  pet.bond = 33; pet.careMistakes = 1; pet.trAtk = 40; pet.mastery[1] = 7; pet.stars[2] = 2; pet.berryKnown = true;
  pet.rename("EMBER");
  party.replaceAt(2, mon(6, 73));
  for (int i = 0; i < 3; i++) friends.s.bond[2] = 64;
  const std::string a0 = who(pet);

  // ---- there and back
  ck(!canSwap(pet, 0) && canSwap(pet, 2), "only with a slot somebody is in");
  pet.sleeping = true; ck(!canSwap(pet, 2), "not while it sleeps"); pet.sleeping = false;
  ck(swapWithParty(pet, 2), "swap");
  ck(pet.speciesId == 6 && pet.level() == 73 && pet.frozen, "the grown up one is out, still grown up");
  ck(party.slots[2].dex == 4 && party.slots[2].level == 12 && lives.growing(2), "the other rests in its slot");
  ck(party.count() == 1 && !strcmp(party.slots[2].nick, "EMBER"), "one in, one out, with its name");
  ck(friends.bond(2) == 64, "their friendship stays between them");
  const std::string b0 = who(pet);
  uint32_t age = lives.s[2].age;
  for (int i = 0; i < 500; i++) pet.dbgTick();
  ck(lives.s[2].age == age && party.slots[2].level == 12, "resting stops the clock: no ageing, no hunger");
  ck(pet.level() == 73, "and the grown up one does not age either");
  reload();
  ck(pet.speciesId == 6 && lives.growing(2), "all of it survives a restart");
  answer();
  ck(swapWithParty(pet, 2) && who(pet) == a0, "back again, exactly as it was");
  if (who(pet) != a0) printf("  was %s\n  now %s\n", a0.c_str(), who(pet).c_str());
  ck(!lives.growing(2) && lives.of(2), "the grown up one rests, remembered as grown up");
  reload(); ck(who(pet) == a0, "and that survives a restart too");

  // ---- the farewell goes by days spent out
  pet.dbgHatchAs(6, false); pet.ageMinutes = FAREWELL_AGE_MIN - 5; pet.checkLearnGates(); answer();
  ck(!pet.canFarewellNow(), "five minutes short of the farewell");
  swapWithParty(pet, 2);
  pet.syncClock(pet.lastSeenEpoch + 5 * 86400UL);
  ck(pet.level() == 73, "a grown up one does not age switched off");
  swapWithParty(pet, 2); answer();
  ck(!pet.canFarewellNow() && pet.ageMinutes == FAREWELL_AGE_MIN - 5, "five days in the party did not bring it closer");
  pet.fullness = pet.joy = pet.energy = pet.hygiene = 90;
  for (int i = 0; i < 5; i++) pet.dbgTick();
  answer();
  ck(pet.wantFarewellButton(), "five more minutes out do");
  pet.declineFarewell(); pet.saveNow(); reload();
  ck(!pet.wantFarewellButton() && pet.canFarewellNow(), "STAY TOGETHER survives a restart");
  swapWithParty(pet, 2); swapWithParty(pet, 2); answer();
  ck(!pet.wantFarewellButton() && pet.canFarewellNow(), "and a rest");
  pet.ageMinutes += 1445; ck(pet.wantFarewellButton(), "and a day later it asks again");

  // ---- neglect waits; a move offer comes back
  pet.dbgRunawayReady(); swapWithParty(pet, 2); swapWithParty(pet, 2);
  ck(pet.canRunawayNow(), "resting does not forgive an hour of neglect");
  pet.fullness = pet.joy = pet.energy = pet.hygiene = 90; pet.dbgTick();
  pet.dbgHatchAs(4, false); pet.setLevel(60);
  for (int i = 0; i < 4; i++) pet.moves[i] = 1 + i;
  pet.checkLearnGates(); int q = pet.learnQCount; uint8_t mv = pet.learnOffer();
  swapWithParty(pet, 2); swapWithParty(pet, 2); pet.checkLearnGates();
  bool same = false; for (int i = 0; i < pet.learnQCount; i++) same |= pet.learnQueue[i] == mv;
  ck(q > 0 && same, "a move it was offering is offered again"); answer();

  // ---- the box, a farewell in the same slot, a stale record
  swapWithParty(pet, 2); party.swapPartyBox(2, 4);
  ck(lives.growing(PARTY_SLOTS + 4) && !lives.of(2), "the life follows it into the box");
  party.swapPartyBox(2, 4); ck(lives.growing(2), "and back");
  party.replaceAt(2, mon(4, 60)); ck(!lives.growing(2), "somebody new in the slot does not inherit it");
  lives.s[2].dex = 4; lives.s[2].age = 60; ck(!lives.of(2), "nor does a record whose level does not fit");
  party.replaceAt(2, mon(9, 80));

  // ---- the power goes at every single write of a swap
  {
    pet.frozen = false; pet.dbgHatchAs(25, false); pet.setLevel(20); pet.checkLearnGates(); answer(); pet.saveNow();
    auto before = nvs(); std::string in, out;
    swapWithParty(pet, 2); answer(); in = who(pet);
    auto after = nvs();
    // the keys in the order a swap writes them, each cut leaving the first n
    Preferences j; j.begin("tamapoke", false);
    std::vector<std::string> keys;
    for (auto &k : after) if (!before.count(k.first) || !(before[k.first] == k.second)) keys.push_back(k.first);
    bool ok = keys.size() > 5; int cuts = 0;
    // The journal: rebuilt by running the swap again and catching it before it closes
    extern bool gSwapCut; 
    for (size_t n = 0; n <= keys.size(); n++, cuts++) {
      nvs() = before; reload(); answer();
      gSwapCut = true; swapWithParty(pet, 2); gSwapCut = false;
      auto log = nvs()["swpj"];
      nvs() = before; nvs()["swpj"] = log;
      for (size_t i = 0; i < n; i++) nvs()[keys[(i * 7 + n) % keys.size()]] = after[keys[(i * 7 + n) % keys.size()]];
      reload();
      ok = ok && pet.speciesId == 9 && party.slots[2].dex == 25 && party.count() == 1 && lives.growing(2) &&
           !nvs().count("swpj");
    }
    printf("      %d cuts over %d keys\n", cuts, (int)keys.size());
    ck(ok, "cut anywhere, the next start finishes the swap: nobody lost, nobody twice");
  }

  // ---- with an egg waiting
  pet.newEgg(); partyOpen = true; partyDetail = 3; onTap(160, 360); answer();
  ck(pet.speciesId == 25 && !pet.frozen && pet.level() == 20 && party.count() == 0, "BRING BACK also goes on where it left off");

  // ---- battles: a resting one still fights, and the wire has not changed
  ck(LINK_PROTO == 3, "boards still speak the same battle language");

  // ---- the screens
  party.replaceAt(0, mon(6, 73)); party.replaceAt(1, mon(130, 40)); friends.s.bond[0] = 64;
  pet.fullness = pet.joy = pet.energy = pet.hygiene = 90; pet.poops = 0; ensureMon(); visitLoop();
  onSwipe(1); onTap(100, 110); ck(partyDetail == 1, "the sheet"); shot("sheet");
  onTap(110, 360); answer();
  ck(!partyOpen && pet.speciesId == 6 && party.slots[0].dex == 25, "SWAP on the sheet, and back to the main screen");
  ensureMon(); visitLoop(); shot("swapped"); bannerUntil = 0;
  onSwipe(1); onTap(100, 110); shot("sheet_growing"); onTap(216, 360);
  ck(friends.out() && !partyOpen, "INVITE beside it"); visitLoop();
  ck(swapWithParty(pet, 0), "swap with the visitor itself"); answer(); ensureMon(); visitLoop();
  ck(friends.out() && friends.guest()->dex == 6 && pet.speciesId == 25, "they change roles, and the visit goes on");
  if (pmd.loaded) ck(visitShown(), "and both are drawn");
  friends.home(); ensureMon(); for (int i = 0; i < 400; i++) { visitLoop(); render(); }

  // ---- missions
  {
    bool ok = true, rep = false; uint8_t was[3] = { MK_NONE, MK_NONE, MK_NONE }; int seen[MK_COUNT] = { 0 };
    for (uint32_t d = 1; d < 600; d++) {
      missions.newDay(d, pet);
      ok = ok && missions.s.kind[0] < MK_MINI && missions.s.kind[1] >= MK_MINI && missions.s.kind[1] < MK_WILD && missions.s.kind[2] >= MK_WILD && missions.s.kind[2] < MK_COUNT;
      for (int i = 0; i < 3; i++) { rep |= missions.s.kind[i] == was[i]; was[i] = missions.s.kind[i]; seen[was[i]]++; }
    }
    ck(ok && !rep, "one of care, one of play, one of battle, never the same two days running");
    pet.badges = 0; for (int k = 0; k < MK_COUNT; k++) ok = ok && (seen[k] > 20 || k == MK_GYM);
    ck(ok && !seen[MK_GYM], "every kind comes up, a gym leader only once you have beaten one");
  }
  auto deal = [](uint8_t a, uint8_t b, uint8_t c) {
    missions.s = MissionSave(); missions.s.day = 20455; missions.s.kind[0] = a; missions.s.kind[1] = b; missions.s.kind[2] = c;
    pet.lastSeenEpoch = 20455UL * 86400 + 13 * 3600; bannerUntil = 0;
  };
  deal(MK_FEED, MK_DIFF, MK_WILD2);
  pet.xpToday = 0; pet.xpDay = 0;
  pet.feedBerry(0); pet.feedCandy(); pet.feedBerry(1);
  ck(missions.s.have[0] == 2, "berries count, candy does not");
  pet.playMini(3, 0, 200); pet.playMini(3, 0, 200); pet.playMini(20 % MINI_GAMES, 0, 0); pet.playMini(5, 1, 9);
  ck(missions.s.have[1] == 2, "different games: the same one counts once, an empty round never");
  missions.save(); missions.begin(); ck(missions.s.have[1] == 2 && missions.s.day == 20455, "progress survives a restart");
  shot("main_button"); onTap(51, visitBtnY()); ck(missionsOpen, "the button opens the page"); shot("missions");
  onTap(233, 390); ck(!missionsOpen, "a tap leaves it");
  uint32_t xp = pet.xp; Pet scratch; scratch.dbgHatchAs(1, false); scratch.feedBerry(1);
  ck(missions.s.have[0] == 2, "a scratch pet counts for nothing");
  pet.feedBerry(0); ck(missions.s.owed == 1 && pet.xp == xp, "done, and not paid until it can be shown");
  missions.newDay(20456, pet); ck(missions.s.owed == 1 && !missions.doneCount(), "midnight deals new ones and forgets no pay");
  missions.s.owed = 0; deal(MK_FEED, MK_DIFF, MK_WILD2); missions.s.have[0] = 3; missions.s.have[1] = 3; missions.s.have[2] = 1;
  xp = pet.xp; pet.did(ME_WILD); emuSkip(6000);
  missionLoop();
  ck(pet.xp == xp + MISSION_XP + MISSION_XP_ALL && bannerUntil, "the third pays its own and the extra"); shot("alldone");
  bannerUntil = 0; xp = pet.xp; missionLoop(); pet.did(ME_WILD); missionLoop(); ck(pet.xp == xp, "once");
  onTap(51, visitBtnY()); shot("missions_done"); missionsOpen = false;
  deal(MK_BARS, MK_ALLROUND, MK_SPAR);
  pet.fullness = pet.joy = pet.hygiene = pet.energy = 85; answer(); missionLoop(); ck(missions.done(0), "all bars at 80");
  pet.trainStrength(40); pet.trainStrength(40); pet.trainSpeed(20); ck(missions.s.have[1] == 2, "all three stats, each once");
  pet.playResult(20); ck(missions.done(1), "...and the third");
  pet.frozen = true; pet.trAtk = pet.trDef = pet.trSpe = 10; missions.s.owed = 1; missions.s.owedAll = 0; xp = pet.xp;
  emuSkip(6000);
  bannerUntil = 0; missionLoop(); answer();
  ck(pet.xp == xp && pet.trAtk + pet.trDef + pet.trSpe == 30 + MISSION_TRAIN, "a grown up one is paid in training");
  onTap(51, visitBtnY()); shot("missions_grown"); missionsOpen = false; pet.frozen = false;

  // ---- backups hold all of it
  { static uint8_t buf[4096]; pet.saveNow(); missions.save(); 
    for (int i = 0; i < PARTY_SLOTS; i++) party.replaceAt(i, mon(6, 50)); for (int i = 0; i < BOX_SLOTS; i++) party.box[i] = mon(3, 9); party.boxSave(); lives.save();
    size_t n = saveExport(buf, sizeof(buf)); printf("      a full backup is %u bytes\n", (unsigned)n);
    ck(n && n <= SAVE_MAX_BYTES, "a full backup fits");
    auto keep = nvs(); ck(saveImport(buf, n) && nvs()["life"] == keep["life"] && nvs()["misn"] == keep["misn"], "and brings back the resting lives and the missions"); }

  for (int l = 0; l < LANG_COUNT; l++) {
    gLang = (Lang)l; char b[60]; bool ok = true;
    for (int k = 0; k < MK_COUNT; k++) ok = ok && strlen(T((StrId)(S_MS_K0 + k))) <= 24;
    for (StrId s : { S_MS_TITLE, S_MS_DONE, S_MS_ALLDONE }) ok = ok && strlen(T(s)) <= 25;
    snprintf(b, sizeof(b), T(S_SW_REST), "WWWWWWWWWWWW"); ok = ok && strlen(b) <= 26;
    snprintf(b, sizeof(b), T(S_FAREWELL_BTN), "WWWWWWWWWWWW"); ok = ok && strlen(b) <= 33;
    snprintf(b, sizeof(b), "%s fits", l == 0 ? "ES" : l == 1 ? "EN" : l == 2 ? "FR" : l == 3 ? "DE" : l == 4 ? "IT" : "PT"); ck(ok, b);
  }
  gLang = LANG_DE; pet.frozen = false; deal(MK_LOVED, MK_ALLROUND, MK_WILD); missionsOpen = true; shot("missions_de");
  printf("%s\n", bad ? "FAILURES" : "all good");
  return bad ? 1 : 0;
}
