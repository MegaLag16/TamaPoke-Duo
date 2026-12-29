// The thirteen mini games, played by small robots through the real code.
//
// What could go wrong here that nobody would see in a screenshot: a game that never
// ends, a maze with no way through, a ball that leaves it, a reward paid twice, a
// tilt that sends the ball uphill on a board whose sensor is soldered another way.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "minigames.h"
#include "i18n.h"
#include "dex.h"
#include "audio.h"
#include <cstdio>
#include <cstring>
#include <vector>
uint32_t g_seed = 7; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX = 0, g_touchY = 0; volatile bool g_touchDown = false;
void FakeESP::restart() { exit(0); }
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }
void setup(); void loop(); void render(); void onTap(int16_t, int16_t);
uint8_t uiCurrentScreen();
extern const char *const SCREEN_NAME[];
extern UiCanvas *gfx;
extern Pet pet;
extern bool trainOpen, spdOpen, sackOpen, gameOpen, wasPressed;
extern bool g_imuThere, sdReady; extern Vec3 g_imuUp;

static int bad = 0;
static void ck(bool ok, const char *w) { printf("%s  %s\n", ok ? "PASS" : "FAIL", w); if (!ok) bad++; }
static void touch(TouchEv::Kind k, int x, int y) { TouchEv e = { k, (int16_t)x, (int16_t)y, millis() }; mgTouch(e); }
static void hit(int x, int y) { touch(TouchEv::DOWN, x, y); touch(TouchEv::UP, x, y); }
static void frame(int ms) { emuSkip(ms); mgRender(); }
static void fresh() { pet.energy = pet.fullness = 90; pet.joy = 20; pet.sleeping = false; }

// One frame's worth of playing well.
static void robot() {
  switch (mg.game) {
    case MG_PATTERN: {
      static const int P[4][2] = { {120, 120}, {346, 120}, {120, 346}, {346, 346} };
      if (mgPat.phase == 1 && mgPat.len < 9) { auto &p = P[mgPat.seq[mgPat.pos]]; hit(p[0], p[1]); }
      else if (mgPat.phase == 1) { auto &p = P[(mgPat.seq[mgPat.pos] + 1) % 4]; hit(p[0], p[1]); }
      break;
    }
    case MG_BERRY: {
      MgItem *b = nullptr;
      for (MgItem &i : mgBer.it) if (i.on && i.kind != 4 && i.y > 140 && (!b || i.y > b->y)) b = &i;
      float x = b ? b->x : mgBer.tx;
      for (MgItem &i : mgBer.it) if (i.on && i.kind == 4 && i.y > 250 && fabsf(i.x - x) < 60) x = i.x + (i.x > 233 ? -80 : 80);
      touch(TouchEv::MOVE, (int)x, 390);
      break;
    }
    case MG_WHO: if (!mgWho.show && mgWho.t > 400) hit(MGW_X(mgWho.right) + 80, MGW_Y(mgWho.right) + 20); break;
    case MG_RHYTHM:
      for (int i = 0; i < mgRhy.notes; i++) {
        MgNote &n = mgRhy.note[i];
        if (!n.done && abs((int32_t)(millis() - mg.t0) - (int32_t)n.at) < 60) { hit(n.x, n.y); break; }
      }
      break;
    case MG_HURDLES:
      for (MgHurdle &h : mgRun.h) {
        float d = h.x - mgRun.x - 142;
        if (h.on && !h.done && d > 0 && d < mgRun.v * 250 + 20 && mgRun.y <= 0) { hit(233, 300); break; }
      }
      break;
    case MG_FISH: {
      static bool held = false;
      float lo, hi; mgFishZone(lo, hi);
      bool want = mgFis.phase == MGF_REEL && mgFis.ten < (lo + hi) / 2;
      if (mgFis.phase == MGF_BITE && mgFis.t > 200) { if (held) touch(TouchEv::UP, 233, 300); touch(TouchEv::DOWN, 233, 300); held = true; }
      else if (mgFis.phase == MGF_REEL && want != held) { touch(want ? TouchEv::DOWN : TouchEv::UP, 233, 300); held = want; }
      break;
    }
    case MG_MATCH: {                                   // a perfect memory, half a second a card
      static uint32_t last = 0;
      if (mgMat.t < 0 || !mgMat.left || millis() - last < 500) break;
      last = millis();
      for (int i = 0; i < mgMat.n; i++) {
        if (mgMat.st[i] != MGC_DOWN || (mgMat.a >= 0 && mgMat.face[i] != mgMat.face[mgMat.a])) continue;
        int x, y, w, h; mgCard(i, x, y, w, h); hit(x + w / 2, y + h / 2); break;
      }
      break;
    }
    case MG_SURF: {
      // steer for the middle of the emptiest place in the next row
      float best = -1, bx = mgSur.x;
      for (int x = 80; x <= 386; x += 6) {
        float room = 200;
        for (MgSea &o : mgSur.o) if (o.on && !o.done && o.kind != MGS_WAVE && o.at - mgSur.dist < 210) room = min(room, fabsf(o.x - x));
        room = min(room, 75.0f) - fabsf(x - mgSur.x) * 0.05f;
        if (room > best) { best = room; bx = x; }
      }
      touch(TouchEv::MOVE, (int)bx, 380);
      break;
    }
    case MG_ROCK: {                                    // scrubbing to and fro over what is hidden
      static int n = 0; n++;
      for (int g = 0; g < mgRok.gems; g++) if (!mgRok.gem[g].got) {
        int x = 113 + mgRok.gem[g].x * 12 + 24, y = 112 + mgRok.gem[g].y * 12 + 24;
        touch(TouchEv::MOVE, x + (n & 1 ? 26 : -26), y + (n % 5 - 2) * 11);
        break;
      }
      break;
    }
    case MG_TOSS:
      if (mgTos.phase == MGT_REST) {                   // aims where it will be, near enough
        float at = 233 + sinf(mgTos.swing + 480 * (0.0009f + (12 - mgTos.balls) * 0.00011f)) * (60 + min(60, (12 - mgTos.balls) * 9));
        int x = 233, y = 396; float k = (at - x + (int)random(41) - 20) / 200;
        TouchEv e = { TouchEv::DOWN, (int16_t)x, (int16_t)y, millis() }; mgTouch(e);
        for (int i = 1; i <= 4; i++) { e.kind = TouchEv::MOVE; e.t += 20; e.x = (int16_t)(x + k * i * 25); e.y = y - i * 25; mgTouch(e); }
        e.kind = TouchEv::UP; e.t += 20; mgTouch(e);
      }
      break;
    case MG_SLOT: if (mgSlo.phase != MGL_PAID && random(6) == 0) hit(233, 250); break;
    case MG_WHACK:
      for (int i = 0; i < 9; i++) {
        MgHole &h = mgWha.hole[i];
        if (h.kind == MGW_DIG && !h.hit && h.t > 300) { touch(TouchEv::LAND, MGH_X(i), MGH_Y(i) - 25); break; }
      }
      break;
  }
}
// Plays until the results are up. False if it never ends.
static void snap() {                    // MG_SNAP=dir keeps a picture every few seconds
  static const char *dir = getenv("MG_SNAP");
  static int n = 0; static uint32_t last = 0;
  if (!dir || millis() - last < 1700) return;
  last = millis();
  char f[200]; snprintf(f, sizeof(f), "%s/g%02d_%04d.ppm", dir, mg.game, n++);
  FILE *o = fopen(f, "wb"); if (!o) return;
  fprintf(o, "P6 466 466 255\n");
  for (int i = 0; i < 466 * 466; i++) { uint16_t c = gfx->getFramebuffer()[i]; fputc(c >> 11 << 3, o); fputc((c >> 5 & 63) << 2, o); fputc((c & 31) << 3, o); }
  fclose(o);
}
static bool playOut(int ms, bool good) {
  for (int i = 0; i < 200000 / ms; i++) {
    if (mg.phase == MGP_RESULT) return true;
    if (good && !mg.over) robot();
    frame(ms);
    if (good) snap();
  }
  return false;
}

static bool insideRound(int x, int y, int w, int h) {
  for (int i = 0; i < 4; i++) {
    int dx = x + (i & 1) * w - 233, dy = y + (i >> 1) * h - 233;
    if (dx * dx + dy * dy > 233 * 233) return false;
  }
  return true;
}
static bool fits(int id, int y, int z, const char *arg = nullptr) {
  char b[64];
  snprintf(b, sizeof(b), T((StrId)id), arg ? arg : "");
  int w = strlen(b) * 6 * z;
  bool ok = insideRound(233 - w / 2, y, w, 8 * z);
  if (!ok) printf("      too wide: \"%s\"\n", b);
  return ok;
}

// Can a ball of this size be rolled from the start to the middle?
static bool solvable() {
  static uint8_t seen[466 * 466];
  memset(seen, 0, sizeof(seen));
  auto open = [](int x, int y) {
    for (int a = 0; a < 24; a++)
      if (mgMazeWall((int)(x + cosf(a * 0.2618f) * 12), (int)(y + sinf(a * 0.2618f) * 12))) return false;
    return true;
  };
  std::vector<int> q = { (int)mgMaz.sy * 466 + (int)mgMaz.sx };
  seen[q[0]] = 1;
  for (size_t i = 0; i < q.size(); i++) {
    int x = q[i] % 466, y = q[i] / 466;
    if ((x - 233) * (x - 233) + (y - 233) * (y - 233) < 50 * 50) return true;
    static const int D[4][2] = { {2, 0}, {-2, 0}, {0, 2}, {0, -2} };
    for (auto &d : D) {
      int n = (y + d[1]) * 466 + x + d[0];
      if (seen[n]) continue;
      seen[n] = 1;
      if (open(x + d[0], y + d[1])) q.push_back(n);
    }
  }
  return false;
}

static float rnd() { return random(20001) / 10000.0f - 1; }

int main() {
  setup();
  for (int i = 0; i < 4; i++) render();
  if (pet.awaitingStarter()) pet.chooseStarter(4);
  if (pet.isEgg()) pet.dbgHatchAs(25, false);
  pet.ageMinutes = 60UL * 30;
  while (pet.hasLearnOffer()) pet.declineLearn();
  pet.ivAtk = pet.ivDef = pet.ivSpe = 31;
  setLang(LANG_EN);
  fresh();
  for (int i = 0; i < 3; i++) loop();

  // --- getting there and back, by tapping
  trainOpen = true;
  onTap(233, 148); ck(sackOpen, "STRENGTH still opens the bag"); sackOpen = false;
  trainOpen = true; onTap(233, 212); ck(spdOpen, "SPEED still opens the reaction test"); spdOpen = false;
  trainOpen = true; onTap(233, 276); ck(gameOpen, "DEFENCE still opens the ball game"); gameOpen = false;
  trainOpen = true; onTap(233, 382);
  ck(mgPhase() == MGP_PICK && !trainOpen, "MINI GAMES opens the picker");
  ck(!strcmp(SCREEN_NAME[uiCurrentScreen()], "minipick"), "a crash there would be named");
  onTap(233, 400);
  ck(!mgOpen() && trainOpen, "BACK returns to training");
  trainOpen = false;
  pet.sleeping = true; ck(!mgStart(MG_BERRY), "not while it sleeps"); fresh(); mgClose();

  // --- every game ends, pays what was agreed, and keeps its record
  const uint8_t kinds[13] = { 3, 2, 3, 0, 2, 1, 2, 3, 1, 0, 0, 3, 1 };
  auto tile = [](int g) { int x, y, h; while (mgPageNow() != MG_PAGE_OF(g)) mgSwipe(-1); mgTile(g, x, y, h); onTap(x + 50, y + h / 2); };
  for (int g = 0; g < 13; g++) {             // the rest: newgames_test
    if (g == MG_MAZE) continue;
    char w[80];
    for (int speed : { 45, 110 }) {
      fresh();
      pet.trAtk = pet.trDef = pet.trSpe = 10;
      memset(pet.miniHi, 0, sizeof(pet.miniHi));
      mgOpenPicker();
      tile(g);
      if (mg.phase == MGP_READY) onTap(MG_START_X + 20, MG_START_Y + 20);
      if (mg.phase != MGP_PLAY || mg.game != g) { printf("FAIL  tile %d starts its game\n", g); bad++; continue; }
      gfx->frameReady = false; render();
      if (!gfx->frameReady || strcmp(SCREEN_NAME[uiCurrentScreen()], "mini")) { printf("FAIL  game %d frame\n", g); bad++; }
      bool ended = playOut(speed, true);
      uint8_t was = 10, now = kinds[g] == 0 ? pet.trAtk : kinds[g] == 1 ? pet.trSpe : pet.trDef;
      printf("      game %d at %3d ms a frame: score %u, gain %u\n", g, speed, mg.score, mg.gain);
      snprintf(w, sizeof(w), "game %d ends", g); ck(ended, w);
      static const int LEAST[13] = { 8, 20, 8, 360, 0, 12, 10, 20, 30, 20, 15, 1, 25 };
      snprintf(w, sizeof(w), "game %d can be played well", g); ck(mg.score >= LEAST[g], w);
      snprintf(w, sizeof(w), "game %d pays once, as agreed", g);
      if (kinds[g] == 3) ck(mg.gain == min(30, 6 + (g < 6 ? 3 : 1) * mg.score) && pet.joy == 20 + mg.gain && pet.trAtk + pet.trDef + pet.trSpe == 30, w);
      else ck(mg.gain > 0 && mg.gain <= 9 && now == was + mg.gain && pet.trAtk + pet.trDef + pet.trSpe == 30 + mg.gain, w);
      ck(pet.miniHi[g] == mg.score && mg.newHi, "and the record is kept");
      uint16_t hi = pet.miniHi[g];
      uint8_t j = pet.joy;
      for (int i = 0; i < 30; i++) frame(45);
      ck(pet.joy == j && mg.phase == MGP_RESULT, "waiting on the results pays nothing more");
      onTap(MG_AGAIN_X + 50, MG_BTN_Y + 20);
      if (mg.phase == MGP_READY) onTap(MG_START_X + 20, MG_START_Y + 20);
      ck(mg.phase == MGP_PLAY && mg.game == g, "AGAIN plays again");
      ck(playOut(110, false), "and ends by itself if nobody plays");
      ck(pet.miniHi[g] == hi, "a worse round leaves the record alone");
      emuSkip(800); if (mg.phase == MGP_RESULT) onTap(MG_BACK_X + 50, MG_BTN_Y + 20);
      ck(mg.phase == MGP_PICK && mgPageNow() == MG_PAGE_OF(g), "BACK returns to the picker");
    }
  }

  // a full stat pays nothing, and says so rather than wrapping
  fresh(); pet.trDef = pet.trMaxDef();
  ck(pet.playMini(MG_BERRY, 2, 40) == 0 && pet.trDef == pet.trMaxDef(), "a stat at its ceiling stays there");
  ck(pet.playMini(MG_BERRY, 2, 0) == 0, "no score, no reward");
  {
    fresh(); pet.miniHi[2] = 7; pet.miniHi[5] = 41; pet.miniHi[12] = 33; pet.saveSoon(); pet.flushSave();
    Pet again; again.begin();
    ck(again.miniHi[2] == 7 && again.miniHi[5] == 41 && again.miniHi[12] == 33, "records survive a restart");
  }

  // --- leaving in the middle keeps what was earned
  fresh(); pet.trDef = 10; mgStart(MG_BERRY); mg.score = 20;
  touch(TouchEv::DOWN, 233, 330); emuSkip(100); touch(TouchEv::MOVE, 233, 200); touch(TouchEv::UP, 233, 180);
  frame(45);
  ck(mg.phase == MGP_RESULT && pet.trDef == 15, "a swipe ends it and pays for 20 berries");
  mgStart(MG_HURDLES);
  touch(TouchEv::DOWN, 233, 330); emuSkip(100); touch(TouchEv::UP, 233, 180); frame(45);
  ck(mg.phase == MGP_PICK, "a swipe before scoring just goes back");

  // --- who's that
  sdReady = false; mgOpenPicker(); mgRender(); sdReady = true;
  { bool ok = true;
    for (int r = 0; r < 12; r++) {
      if (!mgStart(MG_WHO)) { ok = false; break; }
      for (int a = 0; a < 4; a++) {
        if (mgWho.opt[a] < 1 || mgWho.opt[a] > DEX_COUNT || (int)strlen(DEX_TBL[mgWho.opt[a]].name) * 12 > MGW_W) ok = false;
        for (int b = 0; b < a; b++) if (mgWho.opt[a] == mgWho.opt[b]) ok = false;
      }
    }
    ck(ok, "four different names, and they fit their buttons"); }

  // --- the picker's pages
  mgOpenPicker(); while (mgPageNow()) mgSwipe(-1);
  mgSwipe(-1); ck(mgPageNow() == 1 && mgPhase() == MGP_PICK, "a swipe left brings the second page");
  mgSwipe(1); ck(mgPageNow() == 0, "and right goes back");
  onTap(MG_ARROW_R + 26, MG_ARROW_Y + 20); ck(mgPageNow() == 1, "so does the arrow");
  onTap(MG_ARROW_L + 26, MG_ARROW_Y + 20); ck(mgPageNow() == 0 && mgPhase() == MGP_PICK, "and the other one");
  mgSwipe(0); ck(!mgOpen(), "up or down leaves");

  // --- fishing
  auto wait = [](auto done) { for (int i = 0; i < 400 && !done(); i++) frame(33); return done(); };
  mgStart(MG_FISH); wait([] { return mgFis.t > 100; }); hit(233, 300);
  ck(mgFis.phase == MGF_LOST && mgFis.soon && !mg.score, "tapping before the bite scares it off");
  ck(wait([] { return mgFis.phase == MGF_BITE; }), "another one comes");
  ck(wait([] { return mgFis.phase == MGF_LOST; }) && !mg.score, "a bite nobody answers is lost");
  wait([] { return mgFis.phase == MGF_BITE; }); touch(TouchEv::DOWN, 233, 300);
  ck(mgFis.phase == MGF_REEL, "a tap in time hooks it");
  mgFis.worth = 1; ck(wait([] { return mgFis.phase == MGF_LOST; }) && !mg.score, "never letting go snaps the line");
  touch(TouchEv::UP, 233, 300);

  // --- pairs
  { bool ok = true;
    for (int r = 0; r < 30; r++) {
      mgStart(MG_MATCH);
      int n[8] = {}; for (int i = 0; i < mgMat.n; i++) n[mgMat.face[i]]++;
      for (int i = 0; i < mgMat.n / 2; i++) { ok &= n[i] == 2; for (int k = 0; k < i; k++) ok &= mgMat.dex[i] != mgMat.dex[k]; }
    }
    ck(ok, "every card has exactly one partner"); }
  int32_t full = mg.left; hit(150, 200); ck(mgMat.t < 0 && mg.left == full, "looking at the cards first costs no time");
  wait([] { return mgMat.t > 0; });
  { int o = 1; while (mgMat.face[o] == mgMat.face[0]) o++;
    auto tapc = [](int i) { int x, y, w, h; mgCard(i, x, y, w, h); hit(x + w / 2, y + h / 2); };
    tapc(0); tapc(0); ck(!mg.score && mgMat.a == 0 && mgMat.b < 0, "the same card twice is not a pair");
    tapc(o); ck(!mg.score && mgMat.b == o, "two that differ stay up a moment");
    int p = 1; while (p == o || mgMat.st[p] != MGC_DOWN) p++;
    tapc(p); ck(mgMat.st[0] == MGC_DOWN && mgMat.a == p, "the next tap does not have to wait for them"); }

  // --- surfing: always a way through, by tilt as well
  g_imuThere = false; mgStart(MG_SURF); onTap(MG_START_X + 20, MG_START_Y + 20);
  { bool ok = true; int rows = 0; float seen = 0;
    for (int i = 0; i < 9000; i++) {
      mg.left = 45000; mg.lives = 3; mgSur.stun = 999; frame(33);
      for (MgSea &a : mgSur.o) {
        if (!a.on || a.kind == MGS_WAVE || a.at <= seen) continue;
        seen = a.at; rows++;
        bool way = false;
        for (int x = 72; x <= 394 && !way; x++) {
          way = true;
          for (MgSea &b : mgSur.o) if (b.on && b.at == a.at && fabsf(b.x - x) < 48) way = false;
        }
        ok &= way;
      }
    }
    printf("      %d rows of rocks\n", rows);
    ck(ok && rows > 100, "every row of rocks has a gap"); }

  // --- rocks: rubbing is up and down, which must not leave the game
  mgStart(MG_ROCK);
  touch(TouchEv::DOWN, 233, 150); emuSkip(60); touch(TouchEv::MOVE, 233, 320); touch(TouchEv::UP, 233, 320);
  ck(!mg.over && mgRok.stamps > 5, "a hard rub downwards rubs, and does not leave");
  touch(TouchEv::DOWN, 233, 10); emuSkip(60); touch(TouchEv::UP, 233, 200);
  ck(mg.over, "from the very edge it does");
  { bool ok = true;
    for (int r = 0; r < 200; r++) {
      mgStart(MG_ROCK); 
      for (int l = 0; l < 6; l++) {
        for (int g = 0; g < mgRok.gems; g++) for (int k = 0; k < g; k++)
          ok &= abs(mgRok.gem[g].x - mgRok.gem[k].x) >= 4 || abs(mgRok.gem[g].y - mgRok.gem[k].y) >= 4;
        mgRok.won = 990; frame(33);
      }
    }
    ck(ok, "no treasure lies on top of another"); }

  // --- ball toss
  auto flick = [](int dx, int dy, int ms) {
    TouchEv e = { TouchEv::DOWN, 233, 396, millis() }; mgTouch(e);
    for (int i = 1; i <= 5; i++) { e.kind = TouchEv::MOVE; e.t += ms / 5; e.x = 233 + dx * i / 5; e.y = 396 + dy * i / 5; mgTouch(e); }
    e.kind = TouchEv::UP; mgTouch(e); };
  mgStart(MG_TOSS); flick(0, -140, 120);
  ck(mgTos.phase == MGT_FLY && mgTos.balls == 11 && !mg.over, "a flick up throws, and does not leave");
  ck(fabsf(mgTos.x1 - 233) < 3, "straight up goes straight");
  mgStart(MG_TOSS); flick(40, -120, 120); ck(mgTos.x1 > 280, "to the right goes right");
  mgStart(MG_TOSS); flick(0, -12, 400); ck(mgTos.phase == MGT_REST && mgTos.balls == 12, "putting it down is not a throw");
  mgStart(MG_TOSS); touch(TouchEv::DOWN, 233, 150); emuSkip(80); touch(TouchEv::UP, 233, 330); ck(mg.over, "sliding down leaves");

  // --- slots
  { long won = 0; bool ok = true; int trip = 0;
    for (int r = 0; r < 60; r++) {
      mgStart(MG_SLOT);
      for (int i = 0; i < 4000 && mg.phase == MGP_PLAY; i++) {
        if (mgSlo.phase != MGL_PAID && random(9) == 0) {
          hit(233, 250);
        }
        int was = mg.score; frame(33);
        if (mg.score != was && mg.phase == MGP_PLAY) {
          int a = mgReel(0), b = mgReel(1), c = mgReel(2); bool three = a == b && b == c;
          trip += three; ok &= three ? mg.score - was >= 8 : mg.score - was == 1 && (a == b || b == c || a == c);
        }
      }
      ok &= mg.phase == MGP_RESULT && mgSlo.coins == 0; won += mg.score;
    }
    printf("      slots, tapping at random: %.1f coins a round, %d threes in 600 spins\n", won / 60.0, trip);
    ck(ok, "ten spins, and each pays what its reels show"); }

  // --- whack-a-Diglett
  mgStart(MG_WHACK); mgWha.hole[4] = { 200, 1000, MGW_HAT, false }; hit(MGH_X(4), MGH_Y(4) - 30);
  ck(mg.lives == 2 && !mg.score, "bopping a hat costs a heart");
  hit(MGH_X(4), MGH_Y(4) - 30); ck(mg.lives == 2, "but only once");
  mgWha.hole[0] = { 200, 1000, MGW_DIG, false }; touch(TouchEv::LAND, MGH_X(0), MGH_Y(0) - 30); touch(TouchEv::LAND, MGH_X(0), MGH_Y(0) - 30);
  ck(mg.score == 1, "a Diglett counts once, whichever finger");
  mgClose(); fresh();

  // --- the maze
  g_imuThere = false;
  ck(mgStart(MG_MAZE) && mg.phase == MGP_READY && !mgSteer.tilting, "no sensor: the maze is played by finger");
  onTap(MG_START_X + 20, MG_START_Y + 20);
  ck(mg.phase == MGP_PLAY, "START starts it");
  { int no = 0;
    for (int i = 0; i < 60; i++) {
      if (!solvable()) no++;
      mgMaz.won = 1; mg.left = 45000;
      for (int k = 0; k < 13; k++) frame(110);         // on to the next maze
    }
    ck(!no, "60 mazes, every one with a way through"); }
  { bool out = false; int found = 0;
    for (int i = 0; i < 3000; i++) {                    // five minutes of wild steering
      if (i % 9 == 0) { mgSteer.tx = rnd(); mgSteer.ty = rnd(); }
      mg.left = 45000;
      int s = mg.score; frame(110); found += mg.score - s;
      float r = hypotf(mgMaz.bx - 233, mgMaz.by - 233);
      if (!mgMaz.won && (r > 212 || mgMazeWall((int)mgMaz.bx, (int)mgMaz.by))) out = true;
    }
    printf("      wild steering found the middle %d times\n", found);
    ck(!out, "the ball never gets into a wall or out of the maze"); }
  mg.score = 2; mg.left = 100; fresh(); pet.trDef = 10; playOut(45, false);
  ck(mg.gain == 6 && pet.trDef == 16, "two mazes are worth 6 DEFENCE");

  // --- tilt, with the sensor soldered every way round, and held at any angle
  { int wrong = 0;
    for (int i = 0; i < 500; i++) {
      Vec3 O = { rnd(), rnd(), rnd() }, q = { rnd(), rnd(), rnd() };
      if (i < 24) {                                     // square to the board
        float o[3] = {}, r[3] = {}; int a = i / 8;
        o[a] = i & 1 ? 1 : -1; r[(a + 1 + (i >> 1 & 1)) % 3] = i & 4 ? 1 : -1;
        O = { o[0], o[1], o[2] }; q = { r[0], r[1], r[2] };
      }
      if (!v3norm(O)) continue;
      float k = v3dot(q, O);
      Vec3 R = { q.x - O.x * k, q.y - O.y * k, q.z - O.z * k };
      if (!v3norm(R)) continue;
      Vec3 in = { -O.x, -O.y, -O.z }, D = v3cross(in, R);       // screen: right, down
      auto lean = [&](float r, float d) {                       // sines of the lean
        float u = sqrtf(1 - r * r - d * d);
        return Vec3{ O.x * u - R.x * r - D.x * d, O.y * u - R.y * r - D.y * d, O.z * u - R.z * r - D.z * d };
      };
      Tilt t; float x, y;
      t.setLevel(lean(0.02f, 0.03f));
      if (t.lean(lean(0.45f, 0.05f)) < TILT_LEARN || !t.learnRight(lean(0.45f, 0.05f))) { wrong++; continue; }
      t.setLevel(lean(0, 0.4f));                                // now held up towards the face
      t.read(lean(0, 0.4f), x, y); if (x || y) wrong++;
      t.read(lean(0.3f, 0.4f), x, y); if (x < 0.5f || fabsf(y) > 0.35f) wrong++;
      t.read(lean(-0.3f, 0.4f), x, y); if (x > -0.5f || fabsf(y) > 0.35f) wrong++;
      t.read(lean(0, 0.7f), x, y); if (y < 0.5f || fabsf(x) > 0.35f) wrong++;
      t.read(lean(0, 0.1f), x, y); if (y > -0.5f || fabsf(x) > 0.35f) wrong++;
    }
    printf("      %d wrong readings\n", wrong);
    ck(!wrong, "the ball rolls downhill however the sensor is mounted"); }

  // the whole first time through, with a sensor on its side
  g_imuThere = true; g_imuUp = { 0, 0, -1 };
  mgStart(MG_MAZE);
  ck(mgSteer.tilting && mg.phase == MGP_READY, "with a sensor it asks for a level board");
  for (int i = 0; i < 10; i++) frame(45);
  onTap(MG_START_X + 20, MG_START_Y + 20);
  ck(mg.phase == MGP_LEARN, "the first time, it asks for a tilt to the right");
  for (int i = 0; i < 20; i++) frame(45);
  ck(mg.phase == MGP_LEARN, "and waits for it");
  g_imuUp = { 0, 0.42f, -0.9f };                         // right edge = the sensor's -y
  for (int i = 0; i < 25; i++) frame(45);
  ck(mg.phase == MGP_LEARN && mgTilt.known(), "it learns, and waits for level again");
  g_imuUp = { 0, 0, -1 };
  for (int i = 0; i < 25; i++) frame(45);
  ck(mg.phase == MGP_PLAY && mgSteer.tx == 0, "then the ball is let go");
  g_imuUp = { 0, 0.3f, -0.95f };
  for (int i = 0; i < 12; i++) frame(45);
  ck(mgSteer.tx > 0.5f && fabsf(mgSteer.ty) < 0.05f, "leaning right rolls it right");
  mgTilt = Tilt(); mgClose(); g_imuUp = { 0, 0, -1 };
  mgStart(MG_MAZE); for (int i = 0; i < 6; i++) frame(45);
  onTap(MG_START_X + 20, MG_START_Y + 20);
  ck(mg.phase == MGP_PLAY, "the next time it already knows");
  g_imuUp = { 0, 0, -1 }; mgStart(MG_SURF); for (int i = 0; i < 6; i++) frame(45);
  ck(mgSteer.tilting && mg.phase == MGP_READY, "surfing uses the same tilt");
  onTap(MG_START_X + 20, MG_START_Y + 20); g_imuUp = { 0, 0.3f, -0.95f };
  for (int i = 0; i < 12; i++) frame(45);
  ck(mg.phase == MGP_PLAY && mgSur.x > 280, "leaning right surfs right");
  mgClose();
  ck(!nvs().empty(), "(it is remembered in flash)");

  // --- layout: reachable on a round panel, big enough, not on top of each other
  bool lay = MG_BTN_H >= 44 && MG_START_H >= 44 && MGW_H >= 44 && MG_AGAIN_X + MG_BTN_W < MG_BACK_X &&
             MG_START_Y + MG_START_H < MG_BTN_Y - 26 &&
             insideRound(MG_AGAIN_X, MG_BTN_Y, MG_BACK_X + MG_BTN_W - MG_AGAIN_X, MG_BTN_H);
  for (int i = 0; i < MG_COUNT; i++) {
    int x, y, h; mgTile(i, x, y, h);
    lay &= insideRound(x + 4, y + 4, MG_TILE_W - 8, h - 8) && h >= 44 && y + h < MG_ARROW_Y;
    for (int k = 0; k < i; k++) {
      int a, b, c; mgTile(k, a, b, c);
      if (MG_PAGE_OF(k) == MG_PAGE_OF(i)) lay &= abs(a - x) >= MG_TILE_W || abs(b - y) >= h;
    }
  }
  lay &= insideRound(MG_ARROW_L + 4, MG_ARROW_Y, MG_ARROW_R + MG_ARROW_W - MG_ARROW_L - 8, MG_ARROW_H - 4);
  for (int l = 0; l < 4; l++) {
    static const uint8_t N[4] = { 6, 8, 12, 16 };
    mgMat.level = l;
    for (int i = 0; i < N[l]; i++) { int x, y, w, h; mgCard(i, x, y, w, h); lay &= insideRound(x + 3, y + 3, w - 6, h - 6) && w >= 60; }
  }
  for (int i = 0; i < 4; i++) lay &= insideRound(MGW_X(i) + 3, MGW_Y(i) + 3, MGW_W - 6, MGW_H - 6);   // round corners
  ck(lay, "every button is on the panel, clear of the next, and finger sized");
  bool txt = true;
  for (int l = 0; l < LANG_COUNT; l++) {
    setLang((Lang)l);
    txt &= fits(S_MG_TITLE, 62, 3) & fits(S_MG_WHOSTHAT, 46, 2) & fits(S_MG_ITS_FMT, 46, 2, "CRABOMINABLE") &
           fits(S_MG_JUMP, 398, 2) & fits(S_MG_HOLD, 226, 2) & fits(S_MG_THENSTART, 252, 2) &
           fits(S_MG_DRAG, 226, 2) & fits(S_MG_TILTRIGHT, 226, 2) & fits(S_WIN_MAXED, 142, 2);
    for (int i = 0; i < 6; i++) txt &= strlen(T((StrId)(S_MG_N0 + i))) <= 9;
    for (int i = S_MG_N6; i <= S_MG_N12; i++) txt &= strlen(T((StrId)i)) <= 9 && strlen(T((StrId)i)) > 2;
    txt &= fits(S_MG_STEER, 226, 2) & fits(S_MG_HOOK, 362, 2) & fits(S_MG_REEL, 336, 2) & fits(S_MG_SOON, 356, 3) &
           fits(S_MG_AWAY, 356, 3) & fits(S_MG_RUB, 228, 2) & fits(S_MG_FLICK, 428, 2) & fits(S_MG_HATS, 416, 2) &
           fits(S_MG_SPIN, 378, 2) & fits(S_MG_STOP, 378, 2);
    for (int i = S_MG_WATCH; i <= S_MG_OOPS; i++) txt &= strlen(T((StrId)i)) <= 9;
    txt &= strlen(T(S_LAN_REMATCH)) <= 9 && strlen(T(S_MG_BACK)) <= 9 && strlen(T(S_MG_RESET)) <= 19 &&
           strlen(T(S_MG_TITLE)) * 12 <= 200;
    if (!txt) { printf("      in language %d\n", l); break; }
  }
  ck(txt, "the words fit in all six languages");

  // --- through the real touch path: the picker, a round, and a finger still down
  // when it ends must not press what appears underneath
  setLang(LANG_EN); fresh(); mgOpenPicker(); while (mgPageNow()) mgSwipe(-1); loop();
  auto press = [](bool d, int x, int y) { g_touchX = x; g_touchY = y; g_touchDown = d; emuFireInterrupt();
    for (int i = 0; i < 4; i++) { emuSkip(50); loop(); } };
  press(true, 233, 236); press(false, 233, 236);     // the clock jumped: wake the panel first
  int hx, hy, hh; mgTile(MG_HURDLES, hx, hy, hh);
  press(true, hx + 50, hy + 50); press(false, hx + 50, hy + 50);
  ck(mg.phase == MGP_PLAY && mg.game == MG_HURDLES, "a tap on HURDLES starts it");
  press(true, 233, 300);
  ck(mgRun.y > 0 || mgRun.vy > 0, "the jump comes as the finger lands");
  press(false, 233, 300);
  press(true, MG_BACK_X + 50, MG_BTN_Y + 20);
  mg.score = 3; mg.over = true;
  for (int i = 0; i < 40; i++) { emuSkip(50); loop(); }
  press(false, MG_BACK_X + 50, MG_BTN_Y + 20);
  ck(mg.phase == MGP_RESULT, "lifting the finger afterwards presses nothing");
  mgClose();

  printf("%s\n", bad ? "FAILURES" : "all thirteen games hold up");
  return bad ? 1 : 0;
}
