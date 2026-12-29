// The microphone games, the touch games after them and the brick wall, played by small
// robots through the real code, plus calling the pet from the main screen.
//
// The same worries as minigame_test: a round that never ends, a reward paid twice, a
// maze with no way out. And two new ones: a clap that is missed or made up, and a
// microphone that is left listening.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "minigames.h"
#include "mgstate.h"
#include "mgtext.h"
#include "mic.h"
#include "i18n.h"
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <vector>
uint32_t g_seed = 7; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX = 0, g_touchY = 0; volatile bool g_touchDown = false;
void FakeESP::restart() { exit(0); }
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }
void setup(); void loop(); void render(); void onTap(int16_t, int16_t); void clockTap(int16_t, int16_t);
extern UiCanvas *gfx; extern Pet pet;
extern bool g_micThere, g_micHush, g_imuThere, sdReady, callOn, menuOpen;
extern Vec3 g_imuUp;
extern uint32_t lastInteract;
int callState(); void setCall(bool);

static int bad = 0;
static void ck(bool ok, const char *w) { printf("%s  %s\n", ok ? "PASS" : "FAIL", w); if (!ok) bad++; }
static float rnd() { return random(1000) / 1000.0f; }

// ---- a room: a hiss, a voice as loud as `voice` says, and claps
static float voice = 0;
static int clapAt = -1;
static void hear(int ms) {
  static int owed = 0;
  for (owed += ms; owed >= 16; owed -= 16) {
    float r = 0.001f * (0.8f + rnd() * 0.4f);
    if (voice > 0) r = powf(10, (-54 + 36 * voice + rnd() * 3) / 20);
    if (clapAt >= 0) {
      static const float E[6] = { .5f, .3f, .08f, .03f, .01f, .004f };
      r = fmaxf(r, E[clapAt]);
      if (++clapAt > 5) clapAt = -1;
    }
    if (micOn()) mic.feed(r);
  }
}
static int ms = 45;
static void touch(TouchEv::Kind k, float x, float y) { TouchEv e = { k, (int16_t)x, (int16_t)y, millis() }; mgTouch(e); }
static void hit(float x, float y) { touch(TouchEv::DOWN, x, y); touch(TouchEv::UP, x, y); }
static void snap() {                   // MG_SNAP=dir keeps a picture every few seconds
  static const char *dir = getenv("MG_SNAP");
  static int n = 0; static uint32_t last = 0;
  if (!dir || millis() - last < 1500) return;
  last = millis();
  char f[200]; snprintf(f, sizeof(f), "%s/n%02d_%d_%05d.ppm", dir, mg.game, gLang, n++);
  FILE *o = fopen(f, "wb"); if (!o) return;
  fprintf(o, "P6 466 466 255\n");
  for (int i = 0; i < 466 * 466; i++) {
    uint16_t c = gfx->getFramebuffer()[i]; int x = i % 466 - 233, y = i / 466 - 233;
    if (x * x + y * y > 233 * 233) c = 0x8410;
    fputc(c >> 11 << 3, o); fputc((c >> 5 & 63) << 2, o); fputc((c & 31) << 3, o);
  }
  fclose(o);
}
static void frame() { emuSkip(ms); hear(ms); mgRender(); }
static void fresh() {
  pet.energy = pet.fullness = 90; pet.joy = 20; pet.sleeping = false; voice = 0; clapAt = -1;
  pet.trAtk = pet.trDef = pet.trSpe = 10; memset(pet.miniHi, 0, sizeof(pet.miniHi));
}

// ---- playing reasonably well
static int cool = 0;
static float slip = 0;
static void robot() {
  cool -= ms;
  switch (mg.game) {
    case MG_CAVE: {
      if (cool <= 0) { clapAt = 0; cool = 2600; }
      int from[64]; for (int &p : from) p = -1;
      int q[64], a = 0, b = 0, s = mgCave.ey * 8 + mgCave.ex; q[b++] = s; from[s] = s;
      static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
      while (a < b) { int c = q[a++]; for (auto &d : D) if (mgCaveGo(c % 8, c / 8, d[0], d[1])) { int z = c + d[0] + d[1] * 8; if (from[z] < 0) { from[z] = c; q[b++] = z; } } }
      int t = from[mgCave.gy * 8 + mgCave.gx];
      if (t < 0) { ck(false, "every cave has a way out"); mg.over = true; break; }
      touch(TouchEv::MOVE, mgCaveAt(t % 8, MGV_X), mgCaveAt(t / 8, MGV_Y));
      break;
    }
    case MG_EMBER: {
      static int t = 0; t = (t + ms) % 2600;
      voice = t < 1700 && mgEmber.done <= 0 && mgEmber.out <= 0 ? 0.78f * (mgEmber.lo + mgEmber.hi) / 2 + (rnd() - 0.5f) * 0.1f : 0;
      break;
    }
    case MG_BOARD:
      if (voice > 0) { if (cool <= 0) voice = 0; }
      else if (!mgBoard.st && mgBoard.t > 500 && fabsf(sinf(mgBoard.ph + 0.18f)) < 0.13f) { voice = 0.7f; cool = 250; }
      break;
    case MG_TUG: {
      int o = mgTug.beat; if (o > mgTug.per / 2) o -= mgTug.per;
      if (voice > 0) { if (cool <= 0) voice = 0; }
      else if (!mgTug.done && !mgTug.used && abs(o + 20) < 45) { voice = 0.7f; cool = 200; }
      break;
    }
    case MG_BOMB:
      if (!mgBomb.mine && !mgBomb.boom && mgBomb.swing > 300 && clapAt < 0 && (1 - mgBomb.k) * mgBomb.T < 130) clapAt = 0;
      break;
    case MG_ROAR: voice = mgRoar.st == 1 && mgRoar.t > 400 ? fminf(0.8f, (mgRoar.goal + 0.08f) * 0.78f) : 0; break;
    case MG_SLIDE: {
      static int two = 0;
      if (two > 0 && (two -= ms) <= 0) { clapAt = 0; cool = 550; }
      if (cool > 0 || two > 0) break;
      for (MgBoulder &b : mgSlide.b) if (b.on && fabsf(b.x - 233) < 130) { clapAt = 0; if (b.dir < 0) two = 280; else cool = 750; break; }
      break;
    }
    case MG_PIN:
      for (int i = 0; i < 2; i++) {
        static uint32_t at[2]; float fx = i ? 324 : 142, dx = fabsf(mgPin.x - fx);
        bool side = i ? mgPin.x > 229 : mgPin.x < 237;
        if (side && dx > 14 && dx < 78 && mgPin.vy > -0.1f && mgPin.y > 366 && mgPin.y < 420 && millis() - at[i] > 350) { at[i] = millis(); hit(i ? 350 : 100, 300); }
      }
      break;
    case MG_FLIP: {
      if (mgFlip.st || cool > 0) break;
      cool = 700;
      float best = 9; int bx = 0, by = 0;
      for (int y = 0; y < 5; y++) for (int x = 0; x < 5; x++) {
        if (mgFlip.up[y][x]) continue;
        int b1 = 0, u1 = 0, b2 = 0, u2 = 0;
        for (int k = 0; k < 5; k++) { if (!mgFlip.up[y][k]) { b1 += !mgFlip.v[y][k]; u1++; } if (!mgFlip.up[k][x]) { b2 += !mgFlip.v[k][x]; u2++; } }
        float r = (float)b1 / u1 * b2 / u2 * 2; if (r < best) { best = r; bx = x; by = y; }
      }
      if (best > 0.4f && mgFlip.coins > 3) touch(TouchEv::DOWN, 233, 410);
      else hit(MGFL_X + bx * MGFL_S + 25, MGFL_Y + by * MGFL_S + 25);
      break;
    }
    case MG_STACK: {
      float off = mgStack.x - (mgStack.n ? mgTowerX(mgStack.n - 1, millis()) : 233);
      if (!mgStack.st && mgStack.t > 500 && cool <= 0 && fabsf(off + slip) < 12) { hit(233, 300); slip = (rnd() + rnd() - 1) * 50; cool = 500; }
      break;
    }
    case MG_SAFARI:
      if (cool > 0) break;
      for (MgWild &w : mgSafari.w)
        if (w.on && !w.shot && mgWildPose(w) && w.t > w.poseAt + 200 && w.x > 50 && w.x < 416) { int x, y; mgWildAt(w, x, y); hit(x, y); cool = 900; break; }
      break;
    case MG_SLICE: {
      static int more = 0;
      if (mgSlice.down) {
        for (MgFruit &f : mgSlice.f) if (f.on && !f.cut && f.kind != 4 && f.y < 420) {
          bool near = false; for (MgFruit &v : mgSlice.f) if (v.on && v.kind == 4 && hypotf(v.x - f.x, v.y - f.y) < 80) near = true;
          if (!near) { touch(TouchEv::MOVE, f.x, f.y); break; }
        }
        if (--more <= 0) { touch(TouchEv::UP, mgSlice.tx[mgSlice.n - 1], mgSlice.ty[mgSlice.n - 1]); cool = 250; }
      } else if (cool <= 0) for (MgFruit &f : mgSlice.f) if (f.on && !f.cut && f.kind != 4 && f.y < 330) { touch(TouchEv::DOWN, f.x - 40, f.y - 20); more = 6; break; }
      break;
    }
    case MG_FLY: {
      float ty = 240; MgGate *q = nullptr;
      for (MgGate &a : mgFly.g) if (a.on && a.x > 108 && (!q || a.x < q->x)) q = &a;
      if (q) ty = q->y + 14 + (rnd() - 0.5f) * 70;
      if ((!mgFly.go || mgFly.y > ty) && cool <= 0) { hit(200, 200); cool = 130; }
      break;
    }
    case MG_DITTO:
      if (!mgDitto.st && mgDitto.t > 900 + mgDitto.n * 160) { int x, y; mgDittoAt(random(20) ? mgDitto.who : 0, x, y); touch(TouchEv::DOWN, x, y); }
      break;
    case MG_SHELL:
      if (mgShell.st == SH_PICK && mgShell.t > 400) touch(TouchEv::DOWN, mgShellX(mgShell.slot[(int)random(100) < mgShell.level * 4 ? random(mgShell.n) : mgShell.ball]), 300);
      break;
    case MG_WIRE: {                    // turns whatever lights the most
      if (cool > 0 || mgWire.st) break;
      cool = 330;
      int most = mgWire.on, bx = random(mgWire.n), by = random(mgWire.n), s = mgWireCell();
      for (int y = 0; y < mgWire.n; y++) for (int x = 0; x < mgWire.n; x++) {
        uint8_t was = mgWire.w[y][x];
        for (int k = 0; k < 3; k++) { mgWire.w[y][x] = mgWireSpin(mgWire.w[y][x]); mgWireFlow(); if (mgWire.on > most) { most = mgWire.on; bx = x; by = y; } }
        mgWire.w[y][x] = was;
      }
      mgWireFlow();
      touch(TouchEv::DOWN, 233 - mgWire.n * s / 2 + bx * s + s / 2, 262 - mgWire.n * s / 2 + by * s + s / 2);
      break;
    }
    case MG_BRICK: {                   // where the ball will come down, give or take
      static uint32_t at = 0; static float want = 233;
      if (millis() - at > 250) {
        at = millis();
        float x = mgBrick.giftOn && mgBrick.vy < 0 ? mgBrick.gx : mgBrick.bx;
        want = x + (rnd() - 0.5f) * 70;
        if (mgBrick.vy > 0 && mgBrick.by > 260) want = mgBrick.bx + mgBrick.vx / mgBrick.vy * (MGB_PADDLE - mgBrick.by) + (rnd() + rnd() - 1) * 110;
      }
      touch(TouchEv::MOVE, std::max(0.0f, std::min(465.0f, want)), 420);
      break;
    }
  }
}
static bool playOut(bool play, int most = 700000) {
  for (int i = 0; i < most / ms; i++) {
    if (mg.phase == MGP_RESULT || mg.phase == MGP_PICK) return true;
    if (play && !mg.over) robot();
    frame();
    if (play) snap();
  }
  return false;
}
// From the picker, or AGAIN, to the first moment of the game.
static void getReady() {
  if (mg.phase == MGP_READY) onTap(MG_START_X + 20, MG_START_Y + 20);
  if (mg.phase != MGP_HEAR) return;
  for (int i = 0; i < 1400 / ms; i++) frame();
  voice = 0.6f; for (int i = 0; i < 400 / ms; i++) frame();
  snap();
  voice = 0; for (int i = 0; i < 500 / ms; i++) frame();
  onTap(233, 350);
}
static void tile(int g) { int x, y, h; while (mgPageNow() != MG_PAGE_OF(g)) mgSwipe(-1); mgTile(g, x, y, h); onTap(x + 50, y + h / 2); }

int main() {
  setup();
  for (int i = 0; i < 4; i++) render();
  if (pet.awaitingStarter()) pet.chooseStarter(4);
  if (pet.isEgg()) pet.dbgHatchAs(25, false);
  pet.ageMinutes = 60UL * 30;
  while (pet.hasLearnOffer()) pet.declineLearn();
  pet.ivAtk = pet.ivDef = pet.ivSpe = 31;
  setLang(LANG_EN);
  if (getenv("MG_LANG")) setLang((Lang)atoi(getenv("MG_LANG")));
  g_micThere = true;
  for (int i = 0; i < 3; i++) loop();
  const char *only = getenv("GAME");

  // --- every game ends, pays what was agreed, and keeps its record
  static const uint8_t KINDS[] = { 1, 2, 0, 0, 0, 0, 0,   0, 3, 2, 3, 0, 1, 3, 2, 3,   1 };   // STR SPD DEF JOY
  static const int LEAST[] = { 6, 3, 8, 8, 10, 6, 10,   20, 5, 8, 12, 20, 12, 10, 6, 6,   25 };
  static const char *const NAME[] = { "cave", "ember", "boards", "tug", "potato", "roar", "rocks", "pinball", "flip", "stack", "safari", "slice", "flight", "ditto", "shells", "wires", "bricks" };
  for (int g = MG_CAVE; g < MG_COUNT; g++) {
    if (only && atoi(only) != g) continue;
    const int i = g - MG_CAVE; char w[90];
    for (int speed : { 33, 45, 110 }) {
      ms = speed;
      std::vector<int> all;
      for (int round = 0; round < 5; round++) {
        fresh(); mgOpenPicker(); tile(g); getReady(); cool = 600;
        if (mg.phase != MGP_PLAY || mg.game != g) { printf("FAIL  %s starts\n", NAME[i]); bad++; break; }
        if (g < MG_PIN && !(micOn() && g_micHush)) { printf("FAIL  %s listens, and is silent itself\n", NAME[i]); bad++; }
        bool ended = playOut(true); voice = 0; clapAt = -1;
        if (!ended) { snprintf(w, sizeof(w), "%s ends", NAME[i]); ck(false, w); break; }
        all.push_back(mg.score);
        int was = 10, now = KINDS[i] == 0 ? pet.trAtk : KINDS[i] == 1 ? pet.trSpe : pet.trDef, sum = pet.trAtk + pet.trDef + pet.trSpe;
        bool paid = !mg.score || (KINDS[i] == 3 ? mg.gain == std::min(30, 6 + mg.score) && pet.joy == 20 + mg.gain && sum == 30
                                                : mg.gain == Pet::miniWorth(KINDS[i], g, mg.score) && mg.gain <= 9 && now == was + mg.gain && sum == 30 + mg.gain);
        if (!paid || pet.miniHi[g] != mg.score) { printf("FAIL  %s pays once, as agreed (score %d, gain %d)\n", NAME[i], mg.score, mg.gain); bad++; }
        if (micOn()) { printf("FAIL  %s leaves the microphone on\n", NAME[i]); bad++; }
        if (!mg.score) mgClose();
      }
      if (all.empty()) continue;
      std::sort(all.begin(), all.end());
      printf("      %-8s at %3d ms a frame: scores %d to %d\n", NAME[i], speed, all.front(), all.back());
      snprintf(w, sizeof(w), "%s can be played well at %d ms a frame", NAME[i], speed); ck(all[all.size() / 2] >= LEAST[i], w);
    }
    ms = 45; fresh(); mgOpenPicker(); tile(g); getReady();
    snprintf(w, sizeof(w), "%s ends by itself if nobody plays", NAME[i]); ck(playOut(false), w);
    mgClose();
  }
  if (only) return bad;

  // --- the picker: every tile inside the glass, none on top of another
  { bool in = true, apart = true;
    for (int g = 0; g < MG_COUNT; g++) {
      int x, y, h; mgTile(g, x, y, h);
      for (int c = 0; c < 4; c++) in &= hypotf(x + (c & 1) * MG_TILE_W - 233, y + (c >> 1) * h - 233) < 233;
      for (int k = 0; k < g; k++) {
        int a, b, c; mgTile(k, a, b, c);
        if (MG_PAGE_OF(k) == MG_PAGE_OF(g) && abs(a - x) < MG_TILE_W && (b < y + h && y < b + c)) apart = false;
      }
    }
    ck(in, "every tile is inside the glass"); ck(apart, "and none covers another");
    ck(MG_PAGE_OF(MG_COUNT - 1) == MG_PAGES - 1, "the last game is on the last page");
    mgOpenPicker(); for (int l = 0; l < LANG_COUNT; l++) { setLang((Lang)l); for (int p = 0; p < MG_PAGES; p++) { mgSwipe(-1); emuSkip(1600); mgRender(); snap(); } } setLang(LANG_EN); }

  // --- no card, no microphone
  sdReady = false;
  ck(!mgStart(MG_DITTO) && !mgStart(MG_CAVE) && !mgStart(MG_SAFARI), "games made of pictures wait for the card");
  ck(mgStart(MG_EMBER) && mgStart(MG_PIN) && mgStart(MG_WIRE) && mgStart(MG_BRICK), "the others do not");
  sdReady = true; g_micThere = false; ms = 45;
  ck(mgStart(MG_EMBER) && mg.phase == MGP_HEAR, "with no microphone it opens to say so"); frame(); snap();
  onTap(233, 350); ck(mg.phase == MGP_PICK, "and a tap goes back");
  g_micThere = true;
  mgStart(MG_BOARD); mgSwipe(0); ck(mg.phase == MGP_PICK && !micOn(), "leaving while it listens turns the microphone off");
  mgStart(MG_TUG); { extern Mic mic; for (int i = 0; i < 90; i++) { mic.feed(0); emuSkip(16); } mgRender(); }
  onTap(233, 350); ck(mg.phase == MGP_PICK, "a microphone that hears nothing at all is reported too");
  mgClose();

  // --- bricks: by tilt as well, and nothing gets stuck
  g_imuThere = true; { extern Tilt mgTilt; mgTilt.right = { 1, 0, 0 }; }
  g_imuUp = { 0, 0, 1 }; mgStart(MG_BRICK); for (int i = 0; i < 20; i++) frame(); onTap(MG_START_X + 20, MG_START_Y + 20);
  ck(mg.phase == MGP_PLAY && mgSteer.tilting, "the brick wall is played by tilting");
  g_imuUp = { -0.3f, 0, 0.954f }; float x0 = mgBrick.x; for (int i = 0; i < 12; i++) frame();
  ck(mgBrick.x > x0 + 30, "tilting right moves the paddle right");
  g_imuUp = { 0, 0, 1 }; for (int i = 0; i < 20; i++) frame(); x0 = mgBrick.x; for (int i = 0; i < 10; i++) frame();
  ck(fabsf(mgBrick.x - x0) < 2, "held level it stays");
  g_imuThere = false; mgClose();
  { bool out = false, empty = false; float slow = 9, fast = 0; int longest = 0, quiet = 0;
    mgStart(MG_BRICK); onTap(MG_START_X + 20, MG_START_Y + 20);
    for (int i = 0; i < 40000; i++) {
      mg.lives = 3; mgBrick.tx = mgBrick.bx + sinf(i * 0.7f) * 40; int was = mg.score;
      frame();
      quiet = mgBrick.lonely; if (quiet > longest) longest = quiet;
      if (mgBrick.held <= 0 && mgBrick.won <= 0) {
        float v = hypotf(mgBrick.vx, mgBrick.vy); slow = fminf(slow, v); fast = fmaxf(fast, v);
        if (hypotf(mgBrick.bx - 233, mgBrick.by - 240) > 214 && mgBrick.by < 390) out = true;
      }
      if (!mgBrick.left && mgBrick.won <= 0) empty = true;
    }
    printf("      half an hour of bricks: wall %d, speed %.2f to %.2f, longest wait for a brick %d s\n", mgBrick.level, slow, fast, longest / 1000);
    ck(!out && !empty && slow > 0.2f && fast < 0.52f, "the ball stays on the court and at its speed");
    ck(mgBrick.level > 10 && longest < 15000, "every wall can be finished"); mgClose(); }

  // --- hurdles: no clock, faster and faster
  fresh(); mgStart(MG_HURDLES); for (int i = 0; i < 1200 && mg.phase == MGP_PLAY; i++) { mg.lives = 3; frame(); }
  ck(mg.phase == MGP_PLAY && mgRun.v > 0.25f, "hurdles goes on after half a minute"); mgClose();

  // --- calling it from the main screen
  auto idle = [](int n) { for (int i = 0; i < n; i++) { emuSkip(33); hear(33); while (pet.hasLearnOffer()) pet.declineLearn(); loop(); } };
  fresh(); voice = 0; lastInteract = millis(); idle(500);
  ck(micOn() && !g_micHush, "the main screen listens, and keeps its own sounds");
  uint32_t c = mic.claps; voice = 0.5f; idle(120); voice = 0; idle(60);
  ck(mic.claps == c && !callState(), "talking is not a clap");
  clapAt = 0; idle(20); ck(callState() == 1, "one clap: it looks up"); clapAt = 0; idle(20); ck(callState() == 2 || callState() == 3, "a second: it comes");
  idle(260); ck(callState() == 0, "and goes back to its own business");
  mic.deafen(); clapAt = 0; idle(8); ck(callState() == 0, "a finger on the glass is not a clap");
  menuOpen = true; idle(5); ck(!micOn(), "it does not listen behind a menu"); menuOpen = false;
  setCall(false); idle(400); ck(!micOn(), "nor when switched off"); 
  { Preferences p; p.begin("tamapoke", true); ck(!p.getBool("call", true), "which is remembered"); p.end(); }
  clockTap(400, 215); ck(callOn, "the button in SETTINGS switches it back on");
  pet.sleeping = true; idle(300); ck(!micOn(), "it does not listen while it sleeps"); fresh();

  printf("%s\n", bad ? "FAILURES" : "all the new games hold up"); return bad;
}
