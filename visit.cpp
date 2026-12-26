#include "visit.h"
#include <Arduino.h>
#include "audio.h"
#include "dex.h"
#include "friends.h"
#include "i18n.h"
#include "pet.h"
#include "sdmon.h"
#include "species.h"
#include "types.h"
#include "uitouch.h"

// ---- from the sketch
extern UiCanvas *gfx;
extern Pet pet;
extern PmdMon pmd;
extern bool gNight;
extern float frameMs;
extern uint32_t bathUntil;
void drawPmdActM(PmdMon &m, uint8_t act, int cx, int groundY, uint32_t t, bool loop,
                 bool sil, uint8_t maxS);
void drawMap(const char *const *map, int n, int x, int y, int s, bool silhouette);
uint32_t pmdActTotalMs(const PmdAct &a);
uint16_t inkColor();
float petX();
void petPut(float x);                  // hands the pet back to its own routine
bool mainQuiet();                      // main screen, lit, nobody touching, no dialog

static const int CX = 233, GROUND = 304;

struct Actor {
  PmdMon *m;
  float x, y;                          // y: how far off the ground
  uint8_t act;
  uint32_t t0;
  bool loop;
};
static PmdMon guest;
static Actor A = { &pmd, CX, 0, PMD_IDLE, 0, true };
static Actor B = { &guest, 520, 0, PMD_IDLE, 0, true };

static struct {
  int8_t slot = -1;                    // whose sprite is loaded
  bool booted = false, shown = false, shiny = false, menu = false;
  uint8_t sc = VS_NONE, ph = 0, n = 0;
  uint32_t t = 0, pt = 0, zAt = 0;     // the clock; when this phase began
  uint32_t came = 0;
  uint32_t minutes = 0;
  bool asleep = false;
  char name[12] = "";
} v;

static struct {
  FriendDuel d;
  TurnLog log;
  int8_t who = -1;
  uint16_t want[2] = { 0, 0 };         // where each bar is heading
  float show[2] = { 0, 0 };
  uint32_t lunge[2], hit[2];
  bool ranged = false, bars = false, landed = false;
  char msg[48] = "";
} du;

static struct {
  uint32_t until = 0;                  // on the visit's own clock
  char line[3][40];
  uint16_t col[3];
  uint8_t n = 0;
} note;

// ---------- small things that float about ----------
enum : uint8_t { FX_NONE = 0, FX_HEART, FX_Z, FX_NOTE, FX_SHOT };
struct Fx { uint8_t k; float x, y, tx; uint16_t c; uint8_t i; uint32_t t; uint16_t life; };
static Fx fx[18];

static void addFx(uint8_t k, float x, float y, uint16_t life, float tx = 0, uint16_t c = 0,
                  uint8_t i = 0, uint32_t wait = 0) {
  for (auto &f : fx)
    if (!f.k) { f = { k, x, y, tx, c, i, v.t + wait, life }; return; }
}
static void heart(const Actor &o) { addFx(FX_HEART, o.x - 16, GROUND - 146, 1500); }

static void drawFx() {
  for (auto &f : fx) {
    if (!f.k || (int32_t)(v.t - f.t) < 0) continue;
    uint32_t age = v.t - f.t;
    if (age >= f.life) { f.k = FX_NONE; continue; }
    float u = (float)age / f.life;
    if (f.k == FX_HEART) {
      drawMap(SPR_HEART, 32, (int)f.x, (int)(f.y - u * 22), 1, false);
    } else if (f.k == FX_Z) {
      gfx->setTextColor(gNight ? UI_INK_NIGHT : UI_WHITE);
      gfx->setTextSize(u < 0.5f ? 2 : 3);
      gfx->setCursor((int)(f.x + u * 16), (int)(f.y - u * 44));
      gfx->print("Z");
    } else if (f.k == FX_NOTE) {
      int x = (int)f.x, y = (int)(f.y - u * 20);
      gfx->fillRect(x, y, 4, 22, UI_WHITE);
      gfx->fillRect(x - 7, y + 16, 10, 8, UI_WHITE);
      gfx->fillRect(x, y, 12, 5, UI_WHITE);
    } else {
      int s = 9 + f.i % 3 * 4;
      gfx->fillRect((int)(f.x + (f.tx - f.x) * u) - s / 2,
                    (int)(f.y + sinf(u * 9 + f.i) * 7) - s / 2, s, s, f.c);
    }
  }
}

// ---------- moving them ----------
static bool has(const Actor &o, uint8_t act) { return o.m->has(act); }
static void set(Actor &o, uint8_t act, bool loop = true) {
  if (!has(o, act)) { act = PMD_IDLE; loop = true; }
  if (o.act != act || !loop) { o.act = act; o.t0 = v.t; }
  o.loop = loop;
}
static void face(Actor &o, const Actor &to) { set(o, to.x > o.x ? PMD_WALKR : PMD_WALKL); }
static void faceOff() { face(A, B); face(B, A); }
static bool step(Actor &o, float x, float speed) {     // speed: pixels a millisecond
  float d = x - o.x, s = speed * frameMs;
  if (fabsf(d) <= s) { o.x = x; set(o, PMD_IDLE); return true; }
  o.x += d > 0 ? s : -s;
  set(o, d > 0 ? PMD_WALKR : PMD_WALKL);
  return false;
}
static bool go(float xa, float xb, float speed) {
  bool a = step(A, xa, speed), b = step(B, xb, speed);
  return a && b;
}
static uint32_t age() { return v.t - v.pt; }
static void ph(uint8_t p) { v.ph = p; v.pt = v.t; }
static bool waited(uint32_t ms) { return age() >= ms; }
static float hop(float u, int h) { return u <= 0 || u >= 1 ? 0 : sinf(u * 3.1416f) * h; }
static void cheer() { heart(A); heart(B); set(A, PMD_POSE, false); set(B, PMD_POSE, false); }
static void snore(const Actor &o) { addFx(FX_Z, o.x + 22, GROUND - 80, 1800); }

static const char *called(const PartyMon &m) { return m.nick[0] ? m.nick : DEX_TBL[m.dex].name; }

void visitPlay(uint8_t sc) {
  v.sc = sc;
  v.ph = v.n = 0;
  v.pt = v.zAt = v.t;
  A.y = B.y = 0;
  du.bars = false;
}

static uint8_t togetherScene() {
  uint8_t b = friends.bondNow();
  uint8_t can[5], n = 0;
  can[n++] = VS_CHASE;
  if (b >= FR_PLAY) { can[n++] = VS_BALL; can[n++] = VS_BERRY; }
  if (b >= FR_CLOSE) can[n++] = VS_NAP;
  if (b >= FR_BEST) can[n++] = VS_DANCE;
  return can[random(n)];
}

static void startDuel(bool grudge) {
  PartyMon *m = friends.guest();
  if (!m || pet.isEgg() || pet.sleeping) return;
  visitPlay(VS_DUEL);
  du.d.start(pet, *m, grudge);
  for (int i = 0; i < 2; i++) {
    du.show[i] = du.want[i] = du.d.c[i].hp;
    du.lunge[i] = du.hit[i] = v.t - 100000;
  }
  du.who = -1;
  du.msg[0] = 0;
  note.until = 0;
}

void visitSpar() { startDuel(friends.wantsFight()); }

static void nextScene() {
  if (pet.mood() == MOOD_SAD) { visitPlay(random(100) < 40 ? VS_WALK : VS_REST); return; }
  if (friends.bondNow() < FR_RIVAL) {
    visitPlay(friends.wantsFight() && mainQuiet() ? VS_CHALLENGE
              : random(100) < 50 ? VS_WALK : VS_REST);
    return;
  }
  // Once a day they start one by themselves, but not under your finger
  if (!friends.s.selfStart && friends.sparsLeft() && random(100) < 6 && mainQuiet()) {
    friends.s.selfStart = 1;
    startDuel(false);
    return;
  }
  int r = random(100);
  visitPlay(r < 35 ? togetherScene() : r < 70 ? VS_WALK : VS_REST);
}

// ---------- the battle ----------
static void duMsg(const char *fmt, const char *a = "", const char *b = "") {
  snprintf(du.msg, sizeof(du.msg), fmt, a, b);
}

static void duelSfx(const TurnLog &l) {
  if (l.inflicted) sfxPlay(SFX_STATUS);
  else if (l.damage && l.effPct > 100) sfxPlay(SFX_SUPER);
  else if (l.damage) sfxPlay(du.ranged ? SFX_BEAM : SFX_HIT);
  else if (l.move && !l.missed && !l.immune) sfxPlay(SFX_STATUS);
}

static void addLine(uint16_t col, const char *fmt, const char *s, unsigned n = 0) {
  if (note.n >= 3) return;
  snprintf(note.line[note.n], sizeof(note.line[0]), fmt, s, n);
  note.col[note.n++] = col;
}

static void settleDuel() {
  DuelPrize r = friends.settle(pet, du.d.grudge, du.d.won);
  note.n = 0;
  note.until = v.t + 3600;
  addLine(UI_INK, T(S_FR_GIVEUP), du.d.c[r.won ? 1 : 0].name);
  char n[8];
  static const StrId STAT[] = { S_STAT_ATK, S_STAT_DEF, S_STAT_SPE };
  if (r.stat >= 0) addLine(UI_BAR_OK, "%s +%u", T(STAT[r.stat]), r.gain);
  if (r.joyLost) addLine(UI_BAR_BAD, "%s -10", T(S_BAR_JOY));
  if (r.spent) addLine(UI_INK, "%s", T(S_FR_SPENT));
  if (du.d.grudge) snprintf(n, sizeof(n), "%u", friends.bondNow());
  else snprintf(n, sizeof(n), "+%u", r.bond);
  if (du.d.grudge || r.bond) addLine(UI_BAR_OK, T(S_FR_BOND_FMT), n);
  du.msg[0] = 0;
  sfxPlay(r.won ? SFX_MEDAL : SFX_FAINT);
}

static void runDuel() {
  const uint16_t WIND = 450, TURN = 1350;
  switch (v.ph) {
    case 0:
      if (go(135, 331, 0.12f)) { faceOff(); du.bars = true; ph(1); }
      break;
    case 1:
      if (waited(700)) ph(2);
      break;
    case 2: {                                  // somebody moves
      du.who = du.d.act(du.log);
      if (du.who < 0) { ph(4); break; }
      const TurnLog &l = du.log;
      const char *nm = du.d.c[du.who].name;
      const MoveEntry &m = MOVE_TBL[l.move];
      du.landed = false;
      du.ranged = l.move && m.cat == MC_SPEC;
      if (l.hurtSelf) duMsg("%s", T(S_BTL_HURTSELF));
      else if (l.move && !l.skipped) duMsg(T(S_BTL_USED), nm, m.name);
      else duMsg("%s...", nm);
      if (!l.skipped && !l.hurtSelf) {
        du.lunge[du.who] = v.t;
        if (du.ranged && !l.charged) {
          const Actor &o = du.who ? B : A, &q = du.who ? A : B;
          for (int i = 0; i < 6; i++)
            addFx(FX_SHOT, o.x, GROUND - 46 + (i % 3 - 1) * 9, 420, q.x, typeColor(m.type), i, i * 45);
        }
      }
      ph(3);
      break;
    }
    case 3:
      if (!du.landed && waited(WIND)) {        // ...and it arrives
        du.landed = true;
        const TurnLog &l = du.log;
        du.want[0] = du.d.c[0].hp;
        du.want[1] = du.d.c[1].hp;
        int hurt = l.hurtSelf ? du.who : 1 - du.who;
        if (l.damage || l.hurtSelf) du.hit[hurt] = v.t;
        duelSfx(l);
        if (l.missed) duMsg(T(S_BTL_MISS), du.d.c[du.who].name);
        else if (l.immune) duMsg("%s", T(S_BTL_IMMUNE));
        else if (l.crit) duMsg("%s", T(S_BTL_CRIT));
        else if (l.damage && l.effPct > 100) duMsg("%s", T(S_BTL_SUPER));
        else if (l.damage && l.effPct < 100) duMsg("%s", T(S_BTL_WEAK));
      }
      if (waited(TURN)) ph(du.d.over ? 4 : 2);
      break;
    case 4:
      if (waited(500)) { settleDuel(); ph(5); }
      break;
    default:
      if (waited(3600)) visitPlay(VS_MAKEUP);
  }
  for (int i = 0; i < 2; i++) {                // the bars slide, they do not jump
    float s = du.d.c[i].maxHp * 0.0011f * frameMs, d = du.want[i] - du.show[i];
    du.show[i] = fabsf(d) <= s ? du.want[i] : du.show[i] + (d > 0 ? s : -s);
  }
}

// ---------- the scenes ----------
static float ballX, ballY;
static bool ballOn, berryOn;

static void runScene() {
  ballOn = berryOn = false;
  switch (v.sc) {
    case VS_GREET:
      if (v.ph == 0) { if (go(170, 300, 0.10f)) { faceOff(); ph(1); } }
      else if (v.ph == 1) { if (waited(400)) { cheer(); ph(2); } }
      else if (waited(1300)) nextScene();
      break;

    case VS_WALK: {
      static float xa, xb;
      if (v.ph == 0) {
        // Each keeps to its own side, so they never stand in the same place
        bool left = A.x < B.x;
        int near = 80 + random(left ? 140 : 250);
        int a = left ? near : 190 + random(170);
        xa = a;
        xb = left ? a + 115 + random(max(1, 360 - a - 115)) : 80 + random(max(1, a - 115 - 80));
        ph(1);
      }
      if (go(xa, xb, 0.04f)) nextScene();
      break;
    }

    case VS_REST:
      if (v.ph == 0) {
        set(A, PMD_IDLE);
        set(B, PMD_IDLE);
        static const uint8_t FLAIR[] = { PMD_POSE, PMD_NOD, PMD_BREATH };
        if (random(100) < 50) set(random(2) ? A : B, FLAIR[random(3)], false);
        ph(1);
      } else if (v.ph == 1) {
        if (!waited(1800)) break;
        if (random(100) < 50) { faceOff(); ph(2); } else nextScene();
      } else if (waited(1200)) nextScene();
      break;

    case VS_CHASE: {
      static const int16_t LEG[3][2] = { { 380, 1 }, { 80, -1 }, { 370, 1 } };
      if (v.ph == 0) { if (go(150, 250, 0.09f)) ph(1); }
      else if (v.ph == 1) {
        bool b = step(B, LEG[v.n][0], 0.24f);
        bool a = step(A, LEG[v.n][0] - LEG[v.n][1] * 95, 0.22f);
        if (a && b) ph(2);
      } else if (v.ph == 2) {
        if (waited(120)) { if (++v.n < 3) ph(1); else { faceOff(); ph(3); } }
      } else if (v.ph == 3) { if (waited(300)) { cheer(); ph(4); } }
      else if (waited(1300)) nextScene();
      break;
    }

    case VS_BALL:
      if (v.ph == 0) { if (go(120, 346, 0.09f)) { faceOff(); ph(1); } }
      else if (v.ph == 1) {
        float u = age() / 900.0f;
        Actor &f = v.n % 2 ? B : A, &to = v.n % 2 ? A : B;
        if (u >= 1) {
          A.y = B.y = 0;
          if (++v.n >= 6) { cheer(); ph(2); } else ph(1);
          break;
        }
        ballOn = true;
        ballX = f.x + (to.x - f.x) * u;
        ballY = GROUND - 80 - sinf(u * 3.1416f) * 60;
        f.y = hop(u / 0.35f, 20);
        to.y = u > 0.8f ? sinf((u - 0.8f) / 0.2f * 1.57f) * 20 : 0;
      } else if (waited(1300)) nextScene();
      break;

    case VS_BERRY:
      if (v.ph == 0) { if (go(130, 336, 0.09f)) ph(1); }
      else if (v.ph < 4) {
        berryOn = v.ph < 3 || age() < 2200;
        ballX = CX;
        ballY = GROUND - 34;
        if (v.ph == 1) {
          float y = 120 + age() * 0.28f;
          if (y >= ballY) ph(2); else ballY = y;
        } else if (v.ph == 2) {
          if (go(165, 301, 0.09f)) {
            for (Actor *o : { &A, &B }) {
              if (has(*o, PMD_EAT)) set(*o, PMD_EAT); else face(*o, o == &A ? B : A);
            }
            sfxPlay(SFX_EAT);
            ph(3);
          }
        } else if (waited(2600)) {
          heart(A); heart(B);
          set(A, PMD_NOD, false); set(B, PMD_NOD, false);
          ph(4);
        }
      } else if (waited(1000)) nextScene();
      break;

    case VS_NAP:
      if (v.ph == 0) { if (go(178, 288, 0.07f)) { set(A, PMD_SLEEP); set(B, PMD_SLEEP); ph(1); } }
      else if (v.ph == 1) {
        if (v.t - v.zAt > 1100) { v.zAt = v.t; snore(++v.n % 2 ? A : B); }
        if (waited(7000)) { set(A, PMD_POSE, false); set(B, PMD_POSE, false); ph(2); }
      } else if (waited(1200)) nextScene();
      break;

    case VS_DANCE:
      if (v.ph == 0) { if (go(165, 301, 0.09f)) ph(1); }
      else if (v.ph == 1) {
        if (age() == 0 || v.zAt != v.pt) {
          v.zAt = v.pt;                        // once at the start of each step
          set(A, PMD_POSE, false);
          set(B, PMD_POSE, false);
          addFx(FX_NOTE, 120 + v.n * 70, GROUND - 160, 1500);
          if (v.n % 2) heart(v.n == 1 ? A : B);
        }
        float u = min(1.0f, age() / 900.0f);
        A.y = fabsf(sinf(u * 6.283f)) * 26;
        B.y = fabsf(sinf(u * 6.283f + 1.57f)) * 26 * hop(u, 1);
        float dx = (v.n % 2 ? -0.03f : 0.03f) * frameMs;
        A.x += dx;
        B.x += dx;
        if (u >= 1) {
          A.y = B.y = 0;
          if (++v.n >= 4) { cheer(); ph(2); } else ph(1);
        }
      } else if (waited(1300)) nextScene();
      break;

    case VS_TAP_PET:
      if (v.ph == 0) { set(A, PMD_POSE, false); face(B, A); ph(1); }
      else if (waited(1200)) nextScene();
      break;

    case VS_TAP_FRIEND:
      if (v.ph == 0) { set(B, PMD_IDLE); heart(B); face(A, B); ph(1); }
      B.y = waited(900) ? 0 : fabsf(sinf(age() / 900.0f * 6.283f)) * 24;
      if (waited(1500)) nextScene();
      break;

    case VS_BYE:
      if (v.ph == 0) { set(A, pet.sleeping ? PMD_SLEEP : PMD_IDLE); face(B, A); ph(1); }
      else if (v.ph == 1) { if (waited(500)) { set(B, PMD_NOD, false); ph(2); } }
      else if (v.ph == 2) { if (waited(800)) ph(3); }
      else if (step(B, 540, 0.12f)) {
        v.shown = false;
        guest.unload();
        petPut(A.x);
      }
      break;

    case VS_BED:
      if (v.ph == 0) { if (go(178, 288, 0.07f)) { set(A, PMD_SLEEP); set(B, PMD_SLEEP); ph(1); } }
      else if (v.t - v.zAt > 1300) { v.zAt = v.t; snore(++v.n % 2 ? A : B); }
      break;

    case VS_CHALLENGE:
      if (v.ph == 0) { if (go(130, 336, 0.09f)) { faceOff(); sfxPlay(SFX_DENY); ph(1); } }
      else if (v.ph == 1) { if (waited(700)) ph(2); }
      else {
        B.y = hop((age() % 440) / 320.0f, 14);
        if (waited(1320)) { B.y = 0; startDuel(true); }
      }
      break;

    case VS_DUEL: runDuel(); break;

    case VS_MAKEUP: {
      Actor &sore = du.d.won ? B : A, &other = du.d.won ? A : B;
      if (v.ph == 0) { faceOff(); set(sore, PMD_HURT); ph(1); }
      else if (v.ph == 1) { if (waited(1100)) { face(sore, other); ph(2); } }
      else if (v.ph == 2) {
        if (waited(500)) {
          heart(A); heart(B);
          set(A, PMD_NOD, false); set(B, PMD_NOD, false);
          ph(3);
        }
      } else if (waited(1000)) nextScene();
      break;
    }

    default: nextScene();
  }
}

// ---------- drawing ----------
static void drawActor(const Actor &o, uint8_t zoom) {
  uint8_t act = o.act;
  uint32_t t = v.t - o.t0;
  bool loop = o.loop;
  if (&o == &A && v.sc != VS_DUEL) {           // what it needs comes first
    PetMood m = pet.mood();
    if (m == MOOD_EATING && has(o, PMD_EAT)) { act = PMD_EAT; t = millis(); loop = true; }
    else if (m == MOOD_SAD && act == PMD_IDLE && has(o, PMD_HURT)) { act = PMD_HURT; loop = true; }
  }
  // A pose that has finished goes back to standing, it does not freeze
  if (!loop && act != PMD_IDLE && t >= pmdActTotalMs(o.m->acts[act])) { act = PMD_IDLE; loop = true; }
  drawPmdActM(*o.m, act, (int)o.x, GROUND - (int)o.y, t, loop, false, zoom);
}

static void drawFighter(int i) {
  const Actor &o = i ? B : A;
  int dir = i ? -1 : 1;
  uint32_t l = v.t - du.lunge[i], h = v.t - du.hit[i];
  float x = o.x, y = 0;
  uint8_t act = i ? PMD_WALKL : PMD_WALKR;
  uint32_t t = 0;
  bool loop = true;
  bool beaten = du.d.over && v.ph >= 4 && i == (du.d.won ? 1 : 0);
  if (beaten) { act = PMD_HURT; t = 60000; loop = false; }
  else if (l < 450) {
    float q = sinf(l / 450.0f * 3.1416f);
    bool body = du.log.move && MOVE_TBL[du.log.move].cat == MC_PHYS;
    x += dir * q * (body ? 95 : 14);
    if (body) y = q * 22;
    else if (du.ranged && has(o, PMD_ATTACK)) { act = PMD_ATTACK; t = l * 2; loop = false; }
    else if (has(o, PMD_POSE)) { act = PMD_POSE; t = l; loop = false; }
  } else if (h < 420) {
    x += (h / 50) % 2 ? 6 : -6;
    act = PMD_HURT;
    t = h;
    loop = false;
  }
  if (!has(o, act)) act = PMD_IDLE;
  if (h < 200)
    for (int k = 0; k < 4; k++) {
      float r = 0.8f + k * 1.57f, z = 20 + h / 5;
      gfx->fillRect((int)(o.x + cosf(r) * z) - 4, (int)(GROUND - 45 + sinf(r) * z) - 4, 8, 8, UI_BAR_WARN);
    }
  drawPmdActM(*o.m, act, (int)x, GROUND - (int)y, t, loop, false, 3);
}

static void drawHp(int i) {
  int x = (int)(i ? B.x : A.x) - 52, y = GROUND - 138;
  NoPress plain(gfx);
  gfx->fillRoundRect(x, y, 104, 18, 6, UI_BG_DAY);
  gfx->drawRoundRect(x, y, 104, 18, 6, UI_INK);
  gfx->fillRect(x + 4, y + 4, 96, 10, UI_TRACK);
  float f = du.show[i] / du.d.c[i].maxHp;
  int w = (int)(96 * f);
  if (w > 0) gfx->fillRect(x + 4, y + 4, w, 10, f > 0.5f ? UI_BAR_OK : f > 0.25f ? UI_BAR_WARN : UI_BAR_BAD);
}

void visitDraw() {
  // Eating and the bath are the pet's own; the rest of the scene waits for them.
  bool hold = (pet.eating() || bathUntil) && v.sc != VS_DUEL && v.sc != VS_BYE;
  if (!hold) {
    v.t += (uint32_t)frameMs;
    runScene();
    if (!v.shown) return;                      // it has just walked out of sight
  }
  // The pet is drawn large when alone and smaller in company; one step in between
  // so that it does not simply snap from one to the other.
  uint8_t zoom = v.t - v.came < 200 ? 4 : 3;
  if (v.sc == VS_DUEL && du.bars) {
    drawFighter(1);
    drawFighter(0);
    drawHp(0);
    drawHp(1);
  } else {
    drawActor(B, 3);
    drawActor(A, zoom);
  }
  if (berryOn) drawMap(SPR_ICON_BERRY_B, 16, (int)ballX - 24, (int)ballY - 24, 3, false);
  if (ballOn) {
    gfx->fillCircle((int)ballX, (int)ballY, 13, UI_BAR_BAD);
    gfx->fillRect((int)ballX - 12, (int)ballY, 25, 6, UI_WHITE);
    gfx->fillRect((int)ballX - 9, (int)ballY + 6, 19, 5, UI_WHITE);
    gfx->fillRect((int)ballX - 13, (int)ballY - 1, 27, 3, UI_INK);
    gfx->fillRect((int)ballX - 3, (int)ballY - 3, 7, 7, UI_INK);
    gfx->drawCircle((int)ballX, (int)ballY, 13, UI_INK);
  }
  if (v.sc == VS_CHALLENGE && v.ph) {
    int y = GROUND - 134 + (int)(sinf(v.t / 90.0f) * 2);
    gfx->fillRoundRect((int)B.x - 17, y, 34, 42, 10, UI_WHITE);
    gfx->drawRoundRect((int)B.x - 17, y, 34, 42, 10, UI_INK);
    gfx->setTextColor(UI_BAR_BAD);
    gfx->setTextSize(4);
    gfx->setCursor((int)B.x - 10, y + 7);
    gfx->print("!");
  }
  if (pet.showHeart()) drawMap(SPR_HEART, 32, (int)A.x + 14, GROUND - 146, 1, false);
  drawFx();
  petPut(A.x);                                 // so the bath lands on it
}

// The evolve and farewell buttons reach the edge of the glass higher up
int visitBtnY() { return pet.canRunawayNow() || pet.wantFarewellButton() ? 266 : 202; }

static bool buttonShown() {
  return visitShown() && friends.out() && v.sc != VS_BYE && v.sc != VS_DUEL && !pet.sleeping;
}

static void center(const char *s, int y, int size, uint16_t c) {
  gfx->setTextColor(c);
  gfx->setTextSize(size);
  gfx->setCursor(CX - (int)strlen(s) * 3 * size, y);
  gfx->print(s);
}

void visitDrawOver() {
  if (!visitShown()) { v.menu = false; return; }
  if (buttonShown()) {
    int y = VISIT_BTN_Y;
    gfx->fillRoundRect(VISIT_BTN_X - 26, y - 26, 52, 52, 26, UI_WHITE);
    gfx->drawRoundRect(VISIT_BTN_X - 26, y - 26, 52, 52, 26, UI_INK);
    drawMap(SPR_HEART, 32, VISIT_BTN_X - 16, y - 15, 1, false);
    int lit = (friends.bondNow() * 20 + 50) / 100;
    for (int i = 0; i < 20; i++) {             // friendship, round the edge
      float r = i * 0.31416f - 1.5708f;
      gfx->fillRect(VISIT_BTN_X + (int)(cosf(r) * 22) - 2, y + (int)(sinf(r) * 22) - 2, 4, 4,
                    i < lit ? UI_BAR_BAD : UI_TRACK);
    }
  } else {
    v.menu = false;
  }
  if (note.until && v.t < note.until && note.n) {
    NoPress plain(gfx);
    int h = 24 + note.n * 26;
    gfx->fillRoundRect(73, 122, 320, h, 16, UI_WHITE);
    gfx->drawRoundRect(73, 122, 320, h, 16, UI_INK);
    for (int i = 0; i < note.n; i++)
      center(note.line[i], 137 + i * 26, strlen(note.line[i]) > 25 ? 1 : 2, note.col[i]);
  }
  PartyMon *m = friends.guest();
  if (!v.menu || !m) return;

  gfx->clearButtons();                         // modal
  for (int y = 0; y < 466; y += 2) gfx->drawFastHLine(0, y, 466, gNight ? 0x0000 : 0x2104);
  gfx->fillRoundRect(73, 102, 320, 268, 16, UI_WHITE);
  gfx->drawRoundRect(73, 102, 320, 268, 16, UI_INK);
  char l[40];
  snprintf(l, sizeof(l), "%s Lv.%u", called(*m), (unsigned)m->level);
  center(l, 114, 2, DEX_TBL[m->dex].accent);
  snprintf(l, sizeof(l), "%s %u/100", T((StrId)(S_FR_R0 + Friends::rank(friends.bondNow()))),
           friends.bondNow());
  center(l, 138, 2, UI_INK);
  if (uint8_t b = friends.bonus(pet)) {
    snprintf(l, sizeof(l), T(S_FR_BONUS), b);
    center(l, 161, 1, UI_BAR_OK);
  }
  static const uint16_t BG[3] = { UI_BAR_OK, UI_BAR_WARN, UI_TRACK };
  for (int i = 0; i < 3; i++) {
    int y = VISIT_MENU_Y(i);
    if (i == 0) snprintf(l, sizeof(l), "%s", T(S_FR_PLAY));
    else if (i == 2) snprintf(l, sizeof(l), "%s", T(S_FR_HOME));
    else if (friends.sparsLeft()) snprintf(l, sizeof(l), T(S_FR_SPAR), friends.sparsLeft(), FR_SPARS);
    else snprintf(l, sizeof(l), "%s", T(S_FR_SPARFUN));
    gfx->fillRoundRect(VISIT_MENU_X, y, VISIT_MENU_W, VISIT_MENU_H, 12, BG[i]);
    center(l, y + 18, 2, i ? UI_INK : UI_WHITE);
  }
}

const char *visitSays(bool idle) {
  static char s[40];
  if (!visitShown()) return nullptr;
  if (idle) {
    if (v.sc == VS_BYE) return nullptr;
    snprintf(s, sizeof(s), T(S_FR_WITH), v.name);
    return s;
  }
  switch (v.sc) {
    case VS_DUEL: return du.bars ? du.msg : nullptr;
    case VS_GREET: snprintf(s, sizeof(s), T(S_FR_CAME), v.name); return s;
    case VS_BYE: snprintf(s, sizeof(s), T(S_FR_BYE), v.name); return s;
    case VS_CHALLENGE: snprintf(s, sizeof(s), T(S_FR_WANTS), v.name); return s;
  }
  return nullptr;
}

// ---------- who is here ----------
static void drop() {                           // gone at once, no goodbye
  v.shown = v.menu = false;
  v.sc = VS_NONE;
  v.slot = -1;
  note.until = 0;
  guest.unload();
  for (auto &f : fx) f.k = FX_NONE;
  petPut(A.x);
}

static bool fetch(int slot, bool greet) {
  PartyMon *m = Friends::at(slot);
  // Drawing one of them with sprites and not the other would look broken
  if (!m || !pmd.loaded || !guest.load(m->dex, m->shiny)) return false;
  if (!v.shown) A.x = petX();
  v.slot = (int8_t)slot;
  v.shiny = m->shiny;
  v.shown = true;
  v.came = v.t;
  note.until = 0;
  for (auto &f : fx) f.k = FX_NONE;
  B.x = greet ? 520 : 310;
  if (!greet) A.x = 160;
  visitPlay(greet ? VS_GREET : VS_REST);
  return true;
}

bool visitInvite(int slot) {
  if (visitFighting() || !Friends::at(slot) || pet.isEgg() || pet.sleeping || pet.ceremony) return false;
  if (!fetch(slot, true)) {
    if (!guest.loaded && v.shown) { friends.home(); drop(); }
    return false;
  }
  snprintf(v.name, sizeof(v.name), "%s", called(*Friends::at(slot)));
  friends.invite(pet, slot);
  pet.saveSoon();
  return true;
}

void visitSendHome() {
  friends.home();
  pet.saveSoon();
}

void visitLoop() {
  if (!v.booted) v.minutes = pet.liveMinutes;  // the time it was off is not a visit
  friends.newDay(pet.lastSeenEpoch / 86400);
  for (; v.minutes != pet.liveMinutes; v.minutes++) friends.minute(pet);
  if (pet.isEgg() || pet.ceremony) {
    if (friends.out()) visitSendHome();
    if (v.shown) drop();
  }
  if (pet.sleeping && !v.asleep) friends.bedtime();
  v.asleep = pet.sleeping;
  pet.buddyBonus = friends.bonus(pet);

  PartyMon *m = friends.guest();
  if (m) {
    bool same = v.shown && v.sc != VS_BYE && guest.dex == m->dex && v.shiny == (m->shiny != 0);
    if (same) v.slot = friends.s.visit;        // it may have moved between party and box
    else if (pmd.loaded && !fetch(friends.s.visit, v.booted)) { visitSendHome(); drop(); }
    snprintf(v.name, sizeof(v.name), "%s", called(*m));
  } else if (v.shown && v.sc != VS_BYE) {
    visitPlay(VS_BYE);
    note.until = 0;
  }
  v.booted = true;

  if (!v.shown || v.sc == VS_BYE) return;
  if (pet.sleeping && v.sc != VS_BED) { note.until = 0; visitPlay(VS_BED); }   // a battle too
  else if (!pet.sleeping && v.sc == VS_BED) visitPlay(VS_REST);
}

bool visitShown() { return v.shown && pmd.loaded && guest.loaded; }
bool visitLeaving() { return v.shown && v.sc == VS_BYE; }
bool visitFighting() { return v.shown && v.sc == VS_DUEL; }
uint8_t visitScene() { return v.shown ? v.sc : VS_NONE; }
float visitX(int who) { return who ? B.x : A.x; }

// ---------- touch ----------
static bool on(const Actor &o, int16_t x, int16_t y) {
  return y > 130 && y < 312 && fabsf(x - o.x) < 65;
}
bool visitOnPet(int16_t x, int16_t y) {
  return on(A, x, y) && fabsf(x - A.x) <= fabsf(x - B.x);
}

bool visitMenuOpen() { return v.menu; }
void visitMenuClose() { v.menu = false; }

void visitMenuTap(int16_t x, int16_t y) {
  v.menu = false;
  sfxPlay(SFX_TAP);
  if (x < VISIT_MENU_X || x > VISIT_MENU_X + VISIT_MENU_W || pet.sleeping) return;
  for (int i = 0; i < 3; i++) {
    if (y < VISIT_MENU_Y(i) - 4 || y > VISIT_MENU_Y(i) + VISIT_MENU_H + 4) continue;
    if (i == 0) visitPlay(togetherScene());
    else if (i == 1) visitSpar();
    else visitSendHome();
    return;
  }
}

bool visitTap(int16_t x, int16_t y) {
  if (!visitShown()) return false;
  if (buttonShown()) {
    int dx = x - VISIT_BTN_X, dy = y - VISIT_BTN_Y;
    if (dx * dx + dy * dy <= 34 * 34) {
      v.menu = true;
      sfxPlay(SFX_TAP);
      return true;
    }
  }
  if (visitOnPet(x, y)) {
    pet.caress();
    if (!pet.sleeping) {
      sfxPlay(SFX_HEART);
      if (v.sc != VS_BYE && v.sc != VS_CHALLENGE) visitPlay(VS_TAP_PET);
    }
    return true;
  }
  if (on(B, x, y)) {                           // a hello: it is not yours to look after
    if (!pet.sleeping && v.sc != VS_BYE && v.sc != VS_CHALLENGE) {
      sfxPlay(SFX_HEART);
      visitPlay(VS_TAP_FRIEND);
    }
    return true;
  }
  return y > 95 && y < 310;                    // between them: nothing, not a caress
}
