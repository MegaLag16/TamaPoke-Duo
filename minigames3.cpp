// The microphone games: Zubat cave, ember, board break, mgTug of war, hot potato, roar
// contest and rockslide, and the screen that listens to the room before each of them.
// They only ever read `mic` (mic.h): how loud it is, and whether somebody clapped.
// Same rules as minigames2.cpp: time, never frames; and draw in rows.
#include "minigames.h"
#include "mgkit.h"
#include "mgstate.h"
#include "mgtext.h"
#include "mic.h"
#include <Arduino.h>
#include "audio.h"
#include "species.h"
extern const char *const IC_BAT[16], *const IC_PLANK[16],
                                         *const IC_ROPE[16], *const IC_BOOM[16], *const IC_ROARI[16],
                                                                                     *const IC_BOULD[16],
                                                                                         *const IC_FLAMEI[16];
using namespace mk;
extern UiCanvas *gfx;
static uint32_t heard = 0;
static bool clapped() {
  bool c = mic.claps != heard;
  heard = mic.claps;
  return c;
}
static void head(int32_t whole, uint16_t c) {
  cnum(mg.score, 30, 4, c);
  hearts(mg.lives, 78);
  bar(96, (float)mg.left / whole);
}

// ---------- Zubat cave ----------
#define CAV_MS 75000
static const uint16_t DARK = RGB(0x0b0914), FLOOR1 = RGB(0x6d6388), FLOOR2 = RGB(0x625a7c),
                      ROCKC = RGB(0x3a3050), ROCKT = RGB(0x8f84ad), DOOR = RGB(0xffe9a0);

MgCaveState mgCave;
float mgCaveAt(int g, int o) {
  return o + (g + 0.5f) * mgCave.cell * 6;
}
static void cavePos(float &x, float &y) {
  x = mgCaveAt(mgCave.gx, MGV_X) + (mgCave.nx - mgCave.gx) * mgCave.k * mgCave.cell * 6;
  y = mgCaveAt(mgCave.gy, MGV_Y) + (mgCave.ny - mgCave.gy) * mgCave.k * mgCave.cell * 6;
}
bool mgCaveGo(int x, int y, int dx, int dy) {
  int X = x + dx, Y = y + dy;
  if (X < 0 || Y < 0 || X >= mgCave.n || Y >= mgCave.n) return false;
  return dx > 0 ? mgCave.e[y][x] : dx < 0 ? mgCave.e[y][X] : dy > 0 ? mgCave.s[y][x] : mgCave.s[Y][x];
}
static void caveMake() {
  int n = mgCave.n = mgCave.level < 2 ? 4 : mgCave.level < 4 ? 6 : 8;
  mgCave.cell = MGV_N / n;
  memset(mgCave.e, 0, sizeof mgCave.e);
  memset(mgCave.s, 0, sizeof mgCave.s);
  bool seen[8][8] = {};
  uint8_t st[64], sp = 0;
  int x = 0, y = n - 1;
  seen[y][x] = true;
  st[sp++] = y * 8 + x;
  static const int8_t D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
  while (sp) {
    x = st[sp - 1] % 8;
    y = st[sp - 1] / 8;
    int o[4], c = 0;
    for (int d = 0; d < 4; d++) {
      int X = x + D[d][0], Y = y + D[d][1];
      if (X >= 0 && Y >= 0 && X < n && Y < n && !seen[Y][X]) o[c++] = d;
    }
    if (!c) {
      sp--;
      continue;
    }
    int d = o[random(c)], X = x + D[d][0], Y = y + D[d][1];
    if (d == 0)
      mgCave.e[y][x] = true;
    else if (d == 1)
      mgCave.e[y][X] = true;
    else if (d == 2)
      mgCave.s[y][x] = true;
    else
      mgCave.s[Y][x] = true;
    seen[Y][X] = true;
    st[sp++] = Y * 8 + X;
  }
  for (int i = 0; i < n; i++) { // a few ways round
    int X = random(n - 1), Y = random(n - 1);
    if (random(2))
      mgCave.e[Y][X] = true;
    else
      mgCave.s[Y][X] = true;
  }
  for (int r = 0; r < MGV_N; r++)
    for (int c = 0; c < MGV_N; c++) {
      int q = mgCave.cell, gx = c / q, gy = r / q, a = c % q, b = r % q;
      bool l = a == 0, rr = a == q - 1, t = b == 0, bb = b == q - 1, w = false;
      if ((l || rr) && (t || bb))
        w = true;
      else if (l)
        w = !mgCaveGo(gx, gy, -1, 0);
      else if (rr)
        w = !mgCaveGo(gx, gy, 1, 0);
      else if (t)
        w = !mgCaveGo(gx, gy, 0, -1);
      else if (bb)
        w = !mgCaveGo(gx, gy, 0, 1);
      mgCave.map[r][c] = w;
    }
  mgCave.gx = mgCave.nx = 0;
  mgCave.gy = mgCave.ny = n - 1;
  mgCave.k = 0;
  mgCave.moving = false;
  mgCave.ex = n - 1;
  mgCave.ey = random(n / 2);
  for (auto &b : mgCave.berry) {
    do {
      b.x = random(n);
      b.y = random(n);
    } while ((b.x == 0 && b.y == n - 1) || (b.x == mgCave.ex && b.y == mgCave.ey));
    b.on = true;
  }
  mgCave.bats = min(mgCave.level < 1 ? 1 : 1 + mgCave.level / 2 + 1, 4);
  for (int i = 0; i < mgCave.bats; i++) {
    int X, Y;
    do {
      X = random(n);
      Y = random(n);
    } while (X + (n - 1 - Y) < 2);
    MgBat &b = mgCave.bat[i];
    b = MgBat();
    b.x = b.hx = mgCaveAt(X, MGV_X);
    b.y = b.hy = mgCaveAt(Y, MGV_Y);
  }
  mgCave.echo = -1;
  mgCave.won = 0;
}
static void cavStart() {
  memset(&mgCave, 0, sizeof mgCave);
  mgFresh(3, CAV_MS);
  heard = mic.claps;
  caveMake();
}
static void cavStep(int dt) {
  stepShow(dt);
  if (!ticked(dt)) return;
  if (mgCave.won) {
    if ((mgCave.won -= dt) <= 0) {
      mgCave.level++;
      caveMake();
    }
    return;
  }
  float x, y;
  cavePos(x, y);
  if (mgCave.echo >= 0) mgCave.echo += dt;
  if (mgCave.safe > 0) mgCave.safe -= dt;
  if (clapped()) {
    mgCave.ox = x;
    mgCave.oy = y;
    mgCave.echo = 0;
    mgCave.claps++;
    int best = -1;
    float bd = 1e9; // the nearest sleeper wakes
    for (int i = 0; i < mgCave.bats; i++) {
      MgBat &b = mgCave.bat[i];
      float d = hypotf(b.x - x, b.y - y);
      if (b.st == 1) {
        b.tx = x;
        b.ty = y;
      } else if (d < bd) {
        bd = d;
        best = i;
      }
    }
    if (best >= 0 && mgCave.claps > 1) {
      MgBat &b = mgCave.bat[best];
      b.st = 1;
      b.t = 0;
      b.tx = x;
      b.ty = y;
    }
  }
  if (!mgCave.moving && mgCave.held) { // towards the finger, cell by cell
    float dx = mgCave.fx - x, dy = mgCave.fy - y;
    if (fabsf(dx) > 14 || fabsf(dy) > 14) {
      int hx = dx > 0 ? 1 : -1, vy = dy > 0 ? 1 : -1;
      bool h = fabsf(dx) > fabsf(dy);
      for (int k = 0; k < 2 && !mgCave.moving; k++, h = !h) {
        if (fabsf(h ? dx : dy) < 12) continue;
        int ax = h ? hx : 0, ay = h ? 0 : vy;
        if (mgCaveGo(mgCave.gx, mgCave.gy, ax, ay)) {
          mgCave.nx = mgCave.gx + ax;
          mgCave.ny = mgCave.gy + ay;
          mgCave.k = 0;
          mgCave.moving = true;
          if (ax) mgCave.dir = ax;
        }
      }
    }
  }
  if (mgCave.moving && (mgCave.k += dt * 0.13f / (mgCave.cell * 6)) >= 1) {
    mgCave.gx = mgCave.nx;
    mgCave.gy = mgCave.ny;
    mgCave.k = 0;
    mgCave.moving = false;
  }
  cavePos(x, y);
  for (auto &b : mgCave.berry)
    if (b.on && b.x == mgCave.gx && b.y == mgCave.gy) {
      b.on = false;
      mg.score++;
      pop((int)x, (int)y - 30, 1);
      sfxPlay(SFX_EAT);
    }
  if (mgCave.gx == mgCave.ex && mgCave.gy == mgCave.ey) {
    mg.score += 3;
    mgCave.won = 700;
    say(mgT(MT_CAVE_OUT), GOLD);
    sfxPlay(SFX_LEVEL);
    return;
  }
  for (int i = 0; i < mgCave.bats; i++) {
    MgBat &b = mgCave.bat[i];
    if (!b.st) {
      if (hypotf(b.x - x, b.y - y) < 14 && mgCave.safe <= 0) goto bite;
      continue;
    }
    {
      float gx = b.st == 1 ? b.tx : b.hx, gy = b.st == 1 ? b.ty : b.hy, d = hypotf(gx - b.x, gy - b.y),
            v = 0.085f * dt;
      b.t += dt;
      if (d > v) {
        b.x += (gx - b.x) / d * v;
        b.y += (gy - b.y) / d * v;
      } else if (b.st == 2) {
        b.st = 0;
        b.x = b.hx;
        b.y = b.hy;
      } else {
        b.st = 2;
        b.t = 0;
      }
      if (b.st == 1 && hypotf(b.x - x, b.y - y) < 17 && mgCave.safe <= 0) goto bite;
    }
    continue;
  bite:
    mgCave.safe = 1800;
    if (mgCave.bat[i].st) mgCave.bat[i].st = 2;
    say(mgT(MT_OUCH), UI_BAR_BAD);
    loseLife();
  }
}
static float lit(float x, float y, float px, float py) {
  float d = hypotf(x - px, y - py), l = d < 40 ? 0.75f - d * 0.014f : 0;
  if (mgCave.won) return 1;
  if (mgCave.echo >= 0) {
    float age = mgCave.echo - hypotf(x - mgCave.ox, y - mgCave.oy) / 0.62f;
    if (age > 0) l = fmaxf(l, age < 60 ? 1.15f : 1 - (age - 60) / 2300);
  }
  return l < 0 ? 0 : l;
}
static void cavDraw(uint32_t now) {
  float x, y;
  cavePos(x, y);
  sky(DARK, DARK, W);
  for (int r = 0; r < MGV_N; r++)
    for (int c = 0; c < MGV_N; c++) {
      int X = MGV_X + c * 6, Y = MGV_Y + r * 6;
      float l = lit(X + 3, Y + 3, x, y);
      if (l < 0.04f) continue;
      bool w = mgCave.map[r][c];
      uint16_t col;
      if (w)
        col = r + 1 < MGV_N && !mgCave.map[r + 1][c] ? ROCKC : ROCKT;
      else
        col = ((r * 7 + c * 13 + r * c) & 7) < 2 ? FLOOR2 : FLOOR1;
      if (!w && c / mgCave.cell == mgCave.ex && r / mgCave.cell == mgCave.ey) col = DOOR;
      rect(X, Y, 6, 6, l > 1 ? mix(col, UI_WHITE, 0.5f) : mix(DARK, col, l));
    }
  for (auto &b : mgCave.berry) {
    float bx = mgCaveAt(b.x, MGV_X), by = mgCaveAt(b.y, MGV_Y);
    if (b.on && lit(bx, by, x, y) > 0.3f) icon(SPR_ICON_BERRY_B, (int)bx - 8, (int)by - 8, 1);
  }
  if (mgCave.safe <= 0 || (now / 90) % 2) {
    int z = mgCave.cell > 8 ? 2 : 1;
    drawMe(mgCave.moving ? mgCave.dir < 0 ? PMD_WALKL : PMD_WALKR : PMD_IDLE, (int)x,
           (int)y + (z > 1 ? 24 : 13), now, z > 1 ? 54 : 34, z > 1 ? 46 : 28, z);
  }
  for (int i = 0; i < mgCave.bats; i++) {
    MgBat &b = mgCave.bat[i];
    float l = lit(b.x, b.y, x, y);
    int X = (int)b.x, Y = (int)b.y + (b.st ? (int)(sinf(now / 70.0f + i) * 5) : 0);
    if (l > 0.25f || b.st)
      drawThumb(41, X, Y + 15, 36, 30, 1);
    else if ((now / 1400 + i) % 4) {
      rect(X - 5, Y - 2, 3, 3, UI_BAR_BAD);
      rect(X + 3, Y - 2, 3, 3, UI_BAR_BAD);
    }
  }
  if (mgCave.echo >= 0 && mgCave.echo < 420)
    for (int k = 0; k < 2; k++)
      ring((int)mgCave.ox, (int)mgCave.oy, (int)(mgCave.echo * 0.62f) - k * 14 + 14, 3,
           mix(DARK, GOLD, 1 - mgCave.echo / 420.0f));
  head(CAV_MS, UI_WHITE);
  if (mg.left > CAV_MS - 5000 && !mgCave.claps)
    ctext(mgT(MT_CAVE_CLAP), 412, 2, GOLD);
  else if (mg.left > CAV_MS - 14000 && !mgCave.moving && mgCave.claps == 1)
    ctext(mgT(MT_CAVE_DRAG), 412, 2, GOLD);
  drawWord(214);
  drawPops(UI_WHITE);
}
static void cavTouch(const TouchEv &e) {
  mgCave.held = e.kind != TouchEv::UP;
  mgCave.fx = e.x;
  mgCave.fy = e.y;
}

// ---------- shouting and clapping, as the five games below hear them ----------
#define VOI_MS 60000
static bool voiced;
static bool shouted() { // the moment a voice (or a clap) starts
  bool was = voiced;
  voiced = mic.level > (was ? 0.18f : 0.34f);
  return voiced && !was;
}
static void voiceStart(int32_t ms) {
  mgFresh(3, ms);
  heard = mic.claps;
  voiced = true;
}

// ---------- board break ----------
static const uint16_t WOODL = RGB(0xd9a566), WOODD = RGB(0x9a6536), MAT = RGB(0x7f9f6a), MATD = RGB(0x5d7c50);
MgBoardState mgBoard;
static float swing() {
  return sinf(mgBoard.ph);
} // -1..1, the middle is the peak
static void boardNext() {
  mgBoard.n = min(9, 1 + mgBoard.round);
  mgBoard.st = 0;
  mgBoard.t = 0;
  mgBoard.broke = 0;
  mgBoard.ph = random(2) ? 1.57f : -1.57f;
}
static void boaStart() {
  memset(&mgBoard, 0, sizeof mgBoard);
  voiceStart(VOI_MS);
  boardNext();
}
static void boaStep(int dt) {
  stepShow(dt);
  mgBoard.t += dt;
  bool now = shouted();
  if (mgBoard.st) {
    if (mgBoard.t >= 170 && mgBoard.t - dt < 170) { // the hand comes down
      float off = fabsf(mgBoard.at), need = fmaxf(0.2f, 0.42f - mgBoard.round * 0.02f);
      mgBoard.broke = off < need ? mgBoard.n : (int)(mgBoard.n * (1 - off) * 0.8f);
      if (off < need) {
        bool top = off < 0.12f;
        mg.score += top ? 3 : 2;
        if (top)
          sayPts("HIYA!", 3);
        else
          sayPts(mgT(MT_BOARD_SMASH), 2);
        sfxPlay(top ? SFX_MEDAL : SFX_HIT);
      } else {
        say(mgT(MT_OUCH), UI_BAR_BAD);
        loseLife();
      }
      burst(272, 330 - mgBoard.n * 12, 6 + mgBoard.broke * 2, WOODL, WOODD);
    }
    if (mgBoard.t > 1250 && !mg.over) {
      if (mgBoard.broke == mgBoard.n) mgBoard.round++;
      boardNext();
    }
    return;
  }
  if (!ticked(dt)) return;
  mgBoard.ph += dt * (0.0021f + 0.00016f * min(mgBoard.round, 12));
  if (now && mgBoard.t > 350) {
    mgBoard.st = 1;
    mgBoard.t = 0;
    mgBoard.at = sinf(mgBoard.ph - 0.05f / 1);
  }
}
static void boaDraw(uint32_t now) {
  sky(RGB(0xe8d9b8), RGB(0xf3e8cf), 300);
  for (int i = 0; i < 6; i++) rect(i * 92 - 2, 0, 8, 300, RGB(0xa9835a));
  rect(0, 150, W, 7, RGB(0xa9835a));
  rect(0, 292, W, 10, RGB(0x8a6843));
  rect(0, 302, W, 164, MAT);
  for (int i = 0; i < 5; i++) rect(i * 116 + 20, 302, 4, 164, MATD);
  drawThumb(67, 384, 346, 104, 116, 3);
  int top = 336 - mgBoard.n * 13;
  rect(214, 336, 24, 34, RGB(0x8b8f99));
  rect(308, 336, 24, 34, RGB(0x8b8f99));
  for (int i = 0; i < mgBoard.n; i++) {
    int y = 336 - (i + 1) * 13;
    bool snapped = mgBoard.st && mgBoard.t > 170 && i >= mgBoard.n - mgBoard.broke;
    if (!snapped) {
      rect(204, y, 138, 11, WOODL);
      rect(204, y + 8, 138, 3, WOODD);
      continue;
    }
    int d = min(30, (int)(mgBoard.t - 170) / 8); // both halves drop inwards
    for (int k = 0; k < 11; k++) {
      rect(204 + k * 6, y + d * k / 11 + d / 2, 6, 11, WOODL);
      rect(336 - k * 6, y + d * k / 11 + d / 2, 6, 11, WOODL);
    }
  }
  int x = 140, g = 370;
  if (mgBoard.st) {
    float k = mgBoard.t < 170   ? mgBoard.t / 170.0f
              : mgBoard.t < 420 ? 1
                                : fmaxf(0, 1 - (mgBoard.t - 420) / 250.0f);
    x += (int)(104 * k);
    g -= (int)((mgBoard.t < 170 ? sinf(k * 1.57f) : k) * (370 - top));
    g -= mgBoard.t < 170 ? (int)(sinf(k * 3.14f) * 60) : 0;
  }
  drawMe(mgBoard.st && mgBoard.broke < mgBoard.n && mgBoard.t > 420 ? PMD_HURT : PMD_WALKR, x, g,
         mgBoard.st ? 0 : now / 2, 104, 100, 3);
  if (mgBoard.st && mgBoard.t < 700) bubble("HIYA!", 134, 176, 3);
  int X = 93, V = 280, Y = 384;
  float need = fmaxf(0.2f, 0.42f - mgBoard.round * 0.02f), p = mgBoard.st ? mgBoard.at : swing();
  rect(X - 5, Y - 5, V + 10, 32, UI_INK);
  rect(X, Y, V, 22, UI_BAR_BAD);
  int w1 = (int)(V / 2 * fminf(1, need + 0.25f)), w2 = (int)(V / 2 * need), w3 = (int)(V / 2 * 0.12f);
  rect(C - w1, Y, w1 * 2, 22, UI_BAR_WARN);
  rect(C - w2, Y, w2 * 2, 22, UI_BAR_OK);
  rect(C - w3, Y, w3 * 2, 22, GOLD);
  rect(C + (int)(p * V / 2) - 4, Y - 11, 8, 44, UI_WHITE);
  gfx->drawRect(C + (int)(p * V / 2) - 5, Y - 12, 10, 46, UI_INK);
  ctext(mgT(MT_BOARD_HOW), 420, 2, UI_WHITE);
  drawBits();
  head(VOI_MS, UI_INK);
  drawWord(128, 4);
}

// ---------- mgTug of war ----------
MgTugState mgTug;
static void tugNext() {
  static const int16_t FOE[] = { 56, 74, 66, 111, 67, 143, 68, 149 };
  mgTug.foe = FOE[min(mgTug.round, 7)];
  mgTug.pos = 0;
  mgTug.per = max(620, 1000 - mgTug.round * 55);
  mgTug.beat = 0;
  mgTug.used = false;
  mgTug.done = 0;
  mgTug.combo = 0;
}
static void tugStart() {
  memset(&mgTug, 0, sizeof mgTug);
  voiceStart(75000);
  tugNext();
  mgTug.heave = 9999;
}
static void tugStep(int dt) {
  stepShow(dt);
  mgTug.heave += dt;
  bool now = shouted();
  mgTug.show += (mgTug.pos - mgTug.show) * min(1.0f, dt / 90.0f);
  if (mgTug.done > 0) {
    if ((mgTug.done -= dt) <= 0 && !mg.over) {
      if (mgTug.won) mgTug.round++;
      tugNext();
    }
    return;
  }
  if (!ticked(dt)) return;
  mgTug.beat += dt;
  if (mgTug.beat >= mgTug.per) {
    mgTug.beat -= mgTug.per;
    sfxPlay(SFX_TAP);
  }
  if (mgTug.beat > mgTug.per / 2 && mgTug.beat - dt <= mgTug.per / 2) mgTug.used = false; // one heave a beat
  mgTug.pos += dt / 1000.0f * (0.075f + 0.013f * min(mgTug.round, 9));
  if (now && !mgTug.used) {
    int off = mgTug.beat - 50;
    if (off > mgTug.per / 2) off -= mgTug.per;
    off = abs(off); // hearing takes a moment
    mgTug.used = true;
    mgTug.heave = 0;
    mgTug.good = off < 85 ? 2 : off < 170 ? 1 : 0;
    mgTug.combo = mgTug.good ? mgTug.combo + 1 : 0;
    mgTug.pos -= mgTug.good == 2 ? 0.27f : mgTug.good ? 0.19f : 0.05f;
    say(mgTug.good == 2 ? mgT(MT_TUG_HEAVE)
        : mgTug.good    ? mgT(MT_TUG_GOOD)
                        : mgT(MT_TUG_OFF),
        mgTug.good ? GOLD : UI_WHITE);
    if (mgTug.good) burst(150, 356, 4, RGB(0xe7d3a4), RGB(0xc9ae78), 0.6f);
  }
  if (mgTug.pos <= -1) {
    mgTug.won = true;
    mgTug.done = 1500;
    mg.score += 4;
    sayPts(mgT(MT_TUG_WIN), 4);
    sfxPlay(SFX_LEVEL);
  } else if (mgTug.pos >= 1) {
    mgTug.won = false;
    mgTug.done = 1500;
    say(mgT(MT_TUG_LOSE), UI_BAR_BAD);
    loseLife();
  }
}
static void tugDraw(uint32_t now) {
  sky(DAY_TOP, DAY_BOT, 270);
  for (int i = 0; i < 5; i++) circ(i * 120 - 10, 292, 62, RGB(0x8fcf9a));
  rect(0, 270, W, 196, GRASS);
  rect(0, 338, W, 40, RGB(0xe3c996));
  rect(0, 338, W, 4, RGB(0xc9ae78));
  int off = (int)(mgTug.show * 56),
      kick = mgTug.heave < 220 ? (int)(sinf(mgTug.heave / 220.0f * 3.14f) * 14) : 0;
  int px = 118 + off - kick, fx = 350 + off - kick / 2;
  rect(C - 3, 330, 6, 54, UI_WHITE);
  for (int x = px + 18; x < fx - 16; x += 8) {
    rect(x, 318 + (x / 8 & 1), 8, 6, RGB(0xb98a52));
    rect(x + 5, 318, 2, 7, RGB(0x8a6236));
  }
  int f = C + off - kick;
  rect(f - 3, 314, 6, 34, UI_BAR_BAD);
  for (int i = 0; i < 12; i++) rect(f + 3, 330 + i, 22 - abs(i - 6) * 3, 1, UI_BAR_BAD);
  bool fell = mgTug.done > 0;
  drawThumb(mgTug.foe, fx, 366 - (fell && mgTug.won ? min(14, (int)(1500 - mgTug.done) / 20) : 0), 104, 96,
            3);
  drawMe(fell ? mgTug.won ? PMD_POSE : PMD_HURT : PMD_WALKL, px, 366,
         fell                ? now
         : mgTug.heave < 260 ? mgTug.heave * 2
                             : 0,
         104, 92, 3);
  if (mgTug.heave < 500 && !fell) bubble(mgTug.good ? "HRAAH!" : "HUH?", px + 8, 222, 2);
  float k = (float)mgTug.beat / mgTug.per;
  int near = min(mgTug.beat, mgTug.per - mgTug.beat); // the drum: the ring closes on the beat
  int dy = 178, R = 30 + (int)((1 - k) * 52);
  bool hit = mgTug.beat < 130;
  if (!fell) {
    circ(C, dy, hit ? 33 : 29, UI_INK);
    circ(C, dy, hit ? 29 : 25, near < 130 ? GOLD : UI_WHITE);
    circ(C, dy, 11, UI_BAR_BAD);
    ring(C, dy, R, 4, near < 170 ? UI_BAR_OK : NAVY);
    ctext(mgT(MT_TUG_HOW), 398, 2, UI_INK);
  }
  char b[24];
  snprintf(b, sizeof b, mgT(MT_RIVAL_N), mgTug.round + 1);
  ctext(b, 418, 2, UI_INK);
  drawBits();
  head(75000, UI_INK);
  drawWord(fell ? 150 : 270, 3);
}

// ---------- hot potato ----------
MgBombState mgBomb;
static void potServe() {
  static const int16_t FOE[] = { 94, 65, 122, 97, 112, 106, 57, 128 };
  mgBomb.foe = FOE[mgBomb.round % 8];
  mgBomb.rally = 0;
  mgBomb.last = 4 + min(mgBomb.round, 5) + random(3);
  mgBomb.k = 0;
  mgBomb.mine = false;
  mgBomb.T = 1500;
  mgBomb.swing = 9999;
  mgBomb.boom = 0;
  mgBomb.wait = 700;
}
static void potStart() {
  memset(&mgBomb, 0, sizeof mgBomb);
  voiceStart(VOI_MS + 15000);
  potServe();
}
static float potPace() {
  return fmaxf(620, 1450 - mgBomb.rally * 90 - mgBomb.round * 70);
}
static void potStep(int dt) {
  stepShow(dt);
  mgBomb.swing += dt;
  bool c = clapped();
  if (mgBomb.boom > 0) {
    if ((mgBomb.boom -= dt) <= 0 && !mg.over) {
      if (!mgBomb.atMe) mgBomb.round++;
      potServe();
    }
    return;
  }
  if (!ticked(dt)) return;
  if (mgBomb.wait > 0) {
    mgBomb.wait -= dt;
    return;
  }
  mgBomb.k += dt / mgBomb.T;
  if (!mgBomb.mine) { // on its way to you; hearing the clap takes a moment, so be kind
    if (c && mgBomb.swing > 260) {
      mgBomb.swing = 0;
      if (mgBomb.k > 1 - 330 / mgBomb.T) {
        mgBomb.mine = true;
        mgBomb.k = 0;
        mgBomb.rally++;
        mg.score++;
        mgBomb.T = potPace();
        sfxPlay(SFX_HIT);
        burst(128, 300, 4, GOLD, UI_WHITE, 0.7f);
        pop(130, 230, 1);
      } else
        say(mgT(MT_BOMB_SOON), UI_WHITE);
    }
    if (mgBomb.k > 1 + 170 / mgBomb.T) {
      mgBomb.atMe = true;
      mgBomb.boom = 1500;
      say(mgT(MT_KABOOM), UI_BAR_BAD);
      burst(116, 300, 22, ORANGE, UI_TRACK, 1.6f);
      loseLife();
    }
  } else if (mgBomb.k >= 1) {
    if (mgBomb.rally >= mgBomb.last) {
      mgBomb.atMe = false;
      mgBomb.boom = 1500;
      mg.score += 3;
      sayPts(mgT(MT_BOMB_GOT), 3);
      sfxPlay(SFX_LEVEL);
      burst(350, 300, 22, ORANGE, UI_TRACK, 1.6f);
    } else {
      mgBomb.mine = false;
      mgBomb.k = 0;
      mgBomb.T = potPace();
      sfxPlay(SFX_TAP);
    }
  }
}
static void potDraw(uint32_t now) {
  sky(RGB(0x3c3f63), RGB(0x6f5d86), 300);
  for (int i = 0; i < 7; i++) {
    rect(20 + i * 66, 150 + i * 29 % 40, 46, 150, RGB(0x34365a));
    for (int k = 0; k < 6; k++)
      if ((i * 5 + k * 3) % 4) rect(28 + i * 66 + k % 2 * 18, 168 + i * 29 % 40 + k / 2 * 34, 10, 14, GOLD);
  }
  rect(0, 300, W, 166, RGB(0x59607e));
  rect(0, 300, W, 5, RGB(0x8b93b3));
  rect(C - 3, 306, 6, 160, RGB(0x8b93b3));
  bool foeOut = mgBomb.boom > 0 && !mgBomb.atMe, meOut = mgBomb.boom > 0 && mgBomb.atMe;
  int sw = mgBomb.swing < 200 ? (int)(sinf(mgBomb.swing / 200.0f * 3.14f) * 18) : 0;
  ring(128, 312, 46, 3,
       !mgBomb.mine && mgBomb.k > 1 - 330 / mgBomb.T && !mgBomb.boom ? UI_BAR_OK : RGB(0x7d86a8));
  drawThumb(mgBomb.foe, 366 + (foeOut ? (int)(sinf(now / 25.0f) * 5) : 0), 356, 104, 100, 3);
  drawMe(meOut    ? PMD_HURT
         : foeOut ? PMD_POSE
                  : PMD_WALKR,
         92 + sw, 356, meOut || foeOut ? now : 0, 104, 96, 3);
  if (mgBomb.boom <= 0) {
    float k = mgBomb.mine ? mgBomb.k : 1 - mgBomb.k;
    k = clampf(k, 0, 1);
    int x = 128 + (int)(k * 212), y = 306 - (int)(sinf(k * 3.14f) * 116);
    int hot = mgBomb.rally * 100 / mgBomb.last;
    bool red = (now / max(50, 260 - hot * 2)) & 1;
    drawThumb(100, x, y + 26, 50, 50, 2);
    if (red) ring(x, y + 2, 28, 4, hot > 60 ? UI_BAR_BAD : UI_BAR_WARN);
    rect(x + 12, y - 32, 4, 12, UI_WHITE);
    circ(x + 14, y - 34, red ? 7 : 4, red ? GOLD : ORANGE);
  } else if (mgBomb.boom > 1050) {
    int r = (1500 - mgBomb.boom) / 5 + 14, x = mgBomb.atMe ? 116 : 350;
    circ(x, 304, r, ORANGE);
    circ(x, 304, r * 2 / 3, GOLD);
    circ(x, 304, r / 3, UI_WHITE);
  }
  ctext(!mgBomb.mine && mgBomb.k > 1 - 330 / mgBomb.T && !mgBomb.boom ? mgT(MT_CLAP) : mgT(MT_BOMB_HOW), 392,
        2, UI_WHITE);
  drawBits();
  head(VOI_MS + 15000, UI_WHITE);
  drawPops(GOLD);
  drawWord(126, 3);
}

// ---------- roar contest ----------
static const int16_t ROARER[8] = { 58, 52, 34, 128, 59, 130, 149, 295 };
MgRoarState mgRoar;
static float roaGoal(int r) {
  return min(0.88f, 0.42f + r * 0.065f);
}
static int roaHold(int r) {
  return min(900, 150 + r * 90);
}
static void roarNext() {
  mgRoar.st = 0;
  mgRoar.t = 0;
  mgRoar.best = 0;
  mgRoar.over = 0;
  mgRoar.goal = roaGoal(mgRoar.round);
  mgRoar.his = 0;
}
static void roaStart() {
  memset(&mgRoar, 0, sizeof mgRoar);
  voiceStart(1);
  roarNext();
}
static void roaStep(int dt) {
  stepShow(dt);
  mgRoar.t += dt;
  if (mgRoar.st == 0) {
    mgRoar.his = mgRoar.t < 400 ? 0 : clampf((mgRoar.t - 400) / 500.0f, 0, 1) * mgRoar.goal;
    if (mgRoar.t > 1700) {
      mgRoar.st = 1;
      mgRoar.t = 0;
    }
    return;
  }
  if (mgRoar.st == 1) {
    float l = mic.level;
    if (l > mgRoar.best) mgRoar.best = l;
    if (l >= mgRoar.goal) mgRoar.over += dt;
    if (mgRoar.over >= roaHold(mgRoar.round)) {
      mgRoar.st = 2;
      mgRoar.t = 0;
      mg.score += 3;
      sayPts(mgT(MT_ROAR_WON), 3);
      sfxPlay(SFX_LEVEL);
      burst(330, 330, 12, RGB(0xe7d3a4), UI_WHITE);
    } else if (mgRoar.t > 3600 + roaHold(mgRoar.round)) {
      mgRoar.st = 3;
      mgRoar.t = 0;
      say(mgRoar.best >= mgRoar.goal ? mgT(MT_ROAR_HOLD) : mgT(MT_ROAR_WEAK), UI_WHITE);
      loseLife();
    }
    return;
  }
  if (mgRoar.t > 1500 && !mg.over) {
    if (mgRoar.st == 2 && ++mgRoar.round >= 10) {
      mg.over = true;
      return;
    }
    roarNext();
  }
}
static void waves(int x, int y, int dir, float power, uint32_t now, uint16_t c) {
  for (int k = 0; k < 4; k++) {
    int d = (int)(now / 4 + k * 32) % 128;
    float s = (14 + d * 0.42f) * (0.5f + power);
    for (int i = -6; i <= 6; i++) {
      float a = i * 0.13f;
      rect(x + dir * (int)(cosf(a) * (20 + d)) - 2, y + (int)(sinf(a) * s * 2.2f), 5, 7, c);
    }
  }
}
static void roaBar(int x, float v, float goal, uint16_t c, const char *t) {
  rect(x - 3, 196, 24, 166, INKBLACK);
  rect(x, 199, 18, 160, RGB(0x5a4b52));
  int h = (int)(160 * clampf(v, 0, 1));
  rect(x, 359 - h, 18, h, c);
  if (goal > 0) rect(x - 8, 359 - (int)(160 * goal) - 2, 34, 4, GOLD);
  ctext(t, 370, 2, UI_WHITE, x + 9);
}
static void roaDraw(uint32_t now) {
  sky(RGB(0xd77a4a), RGB(0xf6c884), 290);
  for (int i = 0; i < 5; i++) {
    int h = 60 + i * 41 % 46;
    for (int y = 0; y < h; y += 6) rect(i * 108 - 26 + y / 5, 290 - y, 84 - y * 2 / 5, 6, RGB(0xb35d3c));
  }
  rect(0, 290, W, 176, RGB(0x9c5236));
  rect(0, 290, W, 5, RGB(0xc97a50));
  int f = ROARER[min(mgRoar.round, 7)],
      z = mgRoar.st == 0 && mgRoar.t > 400 ? (int)(sinf(now / 16.0f) * 4) : 0,
      back = mgRoar.st == 2 ? min(70, (int)mgRoar.t / 8) : 0;
  drawThumb(f, 322 + z + back, 352, 116, 124, 3);
  bool me = mgRoar.st == 1 && mic.level > 0.12f;
  int mz = me ? (int)(sinf(now / 16.0f) * mic.level * 6) : 0,
      mb = mgRoar.st == 3 ? min(26, (int)mgRoar.t / 12) : 0;
  drawMe(mgRoar.st == 2   ? PMD_POSE
         : mgRoar.st == 3 ? PMD_HURT
                          : PMD_WALKR,
         142 + mz - mb, 352, mgRoar.st > 1 ? now : 0, 104, 100, 3);
  if (mgRoar.st == 0 && mgRoar.t > 400) {
    waves(280, 300, -1, mgRoar.goal, now, UI_WHITE);
    bubble("ROOOAR!", 318, 172, 3);
  }
  if (me) waves(186, 312, 1, mic.level, now, GOLD);
  roaBar(62,
         mgRoar.st == 1  ? mic.level
         : mgRoar.st > 1 ? mgRoar.best
                         : 0,
         mgRoar.goal, mgRoar.st == 1 && mic.level >= mgRoar.goal ? UI_BAR_OK : UI_BAR_WARN, mgT(MT_ROAR_YOU));
  roaBar(386, mgRoar.st == 0 ? mgRoar.his : mgRoar.goal, 0, UI_BAR_BAD, mgT(MT_ROAR_IT));
  if (mgRoar.st == 1) {
    outlined(mgT(MT_ROAR_GO), 128, 3, GOLD);
    rect(153, 392, 160, 14, INKBLACK);
    rect(155, 394, 156 * min(mgRoar.over, (int32_t)roaHold(mgRoar.round)) / roaHold(mgRoar.round), 10,
         UI_BAR_OK);
    ctext(mgT(MT_ROAR_LINE), 414, 2, UI_WHITE);
  } else if (mgRoar.st == 0)
    outlined(mgT(MT_ROAR_LISTEN), 128, 3, UI_WHITE);
  cnum(mg.score, 30, 4, UI_INK);
  hearts(mg.lives, 78);
  char b[24];
  snprintf(b, sizeof b, mgT(MT_RIVAL_N), mgRoar.round + 1);
  ctext(b, 94, 2, UI_INK);
  drawBits();
  if (mgRoar.st > 1) drawWord(128);
}

// ---------- rockslide ----------
#define SLI_WAIT 430

MgSlideState mgSlide;
static void sliStart() {
  memset(&mgSlide, 0, sizeof mgSlide);
  voiceStart(VOI_MS);
  mgSlide.next = 500;
  mgSlide.punch = 9999;
}
static float sliSpeed() {
  return 0.075f + 0.0016f * min((int)mg.score, 45);
}
static void sliPunch(int side) { // -1 left, 1 right
  mgSlide.side = side;
  mgSlide.punch = 0;
  mgSlide.hit = false;
  MgBoulder *q = nullptr;
  for (MgBoulder &b : mgSlide.b)
    if (b.on && b.dir == -side && (!q || fabsf(b.x - C) < fabsf(q->x - C))) q = &b;
  if (q && fabsf(q->x - C) < 158) {
    q->on = false;
    mgSlide.hit = true;
    mg.score++;
    sfxPlay(SFX_HIT);
    burst((int)q->x, 322, 12, RGB(0x9b8b7a), RGB(0x6e6156), 1.2f);
    pop((int)q->x, 250, 1);
  } else
    say(mgT(MT_SLIDE_MISS), UI_WHITE);
}
static void sliStep(int dt) {
  stepShow(dt);
  mgSlide.punch += dt;
  if (mgSlide.hurt > 0) mgSlide.hurt -= dt;
  bool c = clapped();
  if (!ticked(dt)) return;
  if (mgSlide.n) mgSlide.first += dt;
  if (c) {
    if (!mgSlide.n) {
      mgSlide.n = 1;
      mgSlide.first = 0;
    } else {
      mgSlide.n = 0;
      sliPunch(1);
    }
  } // the second clap needs no more waiting
  if (mgSlide.n && mgSlide.first > SLI_WAIT) {
    mgSlide.n = 0;
    sliPunch(-1);
  }
  if ((mgSlide.next -= dt) <= 0) {
    for (MgBoulder &b : mgSlide.b)
      if (!b.on) {
        b.dir = random(2) ? 1 : -1;
        b.x = b.dir > 0 ? -40 : W + 40;
        b.on = true;
        break;
      }
    mgSlide.next = max(1050, 2500 - (int)mg.score * 45) + random(400);
  }
  for (MgBoulder &b : mgSlide.b)
    if (b.on) {
      b.x += b.dir * sliSpeed() * dt;
      if (fabsf(b.x - C) < 40) {
        b.on = false;
        mgSlide.hurt = 900;
        say(mgT(MT_OUCH), UI_BAR_BAD);
        burst(C, 300, 10, RGB(0x9b8b7a), RGB(0x6e6156));
        loseLife();
      }
    }
}
static void sliDraw(uint32_t now) {
  sky(RGB(0x9fc4d8), RGB(0xe9dcc3), 350);
  for (int s = 0; s < 2; s++)
    for (int y = 0; y < 230; y += 6) {
      int w = 34 + y * 2 / 5 + (y / 18 * 7) % 11;
      rect(s ? W - w : 0, 120 + y, w, 6, y / 18 & 1 ? RGB(0x9a7f66) : RGB(0xa98d72));
    }
  rect(0, 350, W, 116, RGB(0x7d6650));
  rect(0, 350, W, 6, RGB(0xb59676));
  rect(C - 158, 352, 316, 4, GOLD); // close enough to punch
  for (const MgBoulder &b : mgSlide.b)
    if (b.on) {
      int x = (int)b.x, y = 322;
      circ(x, y, 31, RGB(0x4f443b));
      circ(x, y, 28, RGB(0x8c7d6d));
      circ(x - 7, y - 8, 14, RGB(0xa99a88));
      float a = b.x / 31;
      for (int k = 0; k < 3; k++)
        circ(x + (int)(cosf(a + k * 2.1f) * 17), y + (int)(sinf(a + k * 2.1f) * 17), 4, RGB(0x5f5348));
    }
  bool p = mgSlide.punch < 260;
  int lean = p ? (int)(sinf(mgSlide.punch / 260.0f * 3.14f) * 34) * mgSlide.side : 0;
  drawMe(mgSlide.hurt > 0 ? PMD_HURT
         : p              ? mgSlide.side < 0 ? PMD_WALKL : PMD_WALKR
                          : PMD_IDLE,
         C + lean, 356, p ? 0 : now, 110, 104, 3);
  if (p)
    for (int k = 0; k < 3; k++)
      rect(C + mgSlide.side * (74 + k * 16) - 6, 296 + k * 9, 20 - k * 4, 5, UI_WHITE);
  for (int s = 0; s < 2; s++) { // one hand pair left, two right
    int x = s ? 313 : 153;
    bool want = false;
    for (const MgBoulder &b : mgSlide.b)
      if (b.on && (b.dir < 0) == (s == 1) && fabsf(b.x - C) < 200) want = true;
    gfx->fillRoundRect(x - 56, 384, 112, 34, 12, want ? GOLD : UI_WHITE);
    gfx->drawRoundRect(x - 56, 384, 112, 34, 12, UI_INK);
    ctext(s ? mgT(MT_SLIDE_2) : mgT(MT_SLIDE_1), 394, 2, UI_INK, x);
  }
  if (mgSlide.n) {
    bubble("1...", C, 196, 3);
  }
  drawBits();
  head(VOI_MS, UI_INK);
  drawPops(UI_INK);
  drawWord(130, 3);
}
static void noTouch(const TouchEv &) {}

// ---------- ember ----------
#define EMB_MS 60000
MgEmberState mgEmber;
static void emberNext() {
  mgEmber.s = 0.28f;
  float w = fmaxf(0.2f, 0.4f - mgEmber.fires * 0.03f), c = 0.45f + (mgEmber.fires % 3) * 0.08f;
  mgEmber.lo = c - w / 2;
  mgEmber.hi = c + w / 2;
}
static void embStart() {
  memset(&mgEmber, 0, sizeof mgEmber);
  mgFresh(3, EMB_MS);
  emberNext();
}
static void embStep(int dt) {
  stepShow(dt);
  mgEmber.b += (mic.level - mgEmber.b) * min(1.0f, dt / 90.0f);
  if (!ticked(dt)) return;
  if (mgEmber.done > 0) {
    if ((mgEmber.done -= dt) <= 0) {
      mgEmber.fires++;
      emberNext();
    }
    return;
  }
  if (mgEmber.out > 0) {
    if ((mgEmber.out -= dt) <= 0) emberNext();
    return;
  }
  float v = mgEmber.b < 0.08f         ? -0.045f
            : mgEmber.b < mgEmber.lo  ? 0.03f
            : mgEmber.b <= mgEmber.hi ? 0.30f
                                      : -0.25f - 1.1f * (mgEmber.b - mgEmber.hi);
  mgEmber.s += v * dt / 1000;
  if (mgEmber.s >= 1) {
    mgEmber.s = 1;
    mgEmber.done = 1100;
    mg.score += 3;
    sayPts(mgT(MT_EMBER_LIT), 3);
    sfxPlay(SFX_LEVEL);
  } else if (mgEmber.s <= 0.02f) {
    mgEmber.s = 0;
    mgEmber.out = 1200;
    say(mgT(MT_EMBER_OUT), UI_WHITE);
    loseLife();
  }
}
static void flame(int cx, int g, float s, float wind, uint32_t now) {
  int h = 26 + (int)(s * 160);
  for (int layer = 0; layer < 3; layer++) {
    static const uint16_t COL[3] = { ORANGE, GOLD, UI_WHITE };
    static const float K[3] = { 1, 0.66f, 0.3f };
    int H = (int)(h * K[layer]);
    for (int y = 0; y < H; y += 6) {
      float f = (float)y / H, w = (16 + s * 44) * K[layer] * sinf(1.0f + f * 2.14f) * (1.1f - f * 0.35f);
      w += sinf(now / 75.0f + y * 0.11f + layer) * 4 * f;
      float bend = f * f * wind * 110 + sinf(now / 130.0f + y * 0.05f) * 6 * f;
      if (w > 2) rect(((cx + (int)bend - (int)w) / 3) * 3, g - y - 6, (int)(w * 2), 6, COL[layer]);
    }
  }
}
static void embDraw(uint32_t now) {
  float glow = mgEmber.out > 0 ? 0 : mgEmber.s;
  sky(RGB(0x0f1430), mix(RGB(0x232a52), RGB(0xa04c38), glow * 0.7f), 330);
  for (int i = 0; i < 22; i++)
    rect(40 + i * 97 % 390, 60 + i * 53 % 180, 3, 3, (now / 500 + i) % 5 ? RGB(0x8f9bd0) : UI_WHITE);
  rect(0, 330, W, 136, mix(RGB(0x1d2a2c), RGB(0x6b5a35), glow * 0.8f));
  for (int i = 0; i < 6; i++) { // one torch for each fire
    int x = 98 + i * 54, y = i == 0 || i == 5 ? 226 : 206;
    rect(x - 3, y, 7, 330 - y, RGB(0x4b3427));
    if (i < mgEmber.fires + (mgEmber.done > 0)) {
      circ(x, y - 6, 10, ORANGE);
      circ(x, y - 4, 6, GOLD);
    }
  }
  for (int i = 0; i < 3; i++) {
    rect(212 + i * 20, 344 + i % 2 * 6, 64, 12, i % 2 ? RGB(0x7e5530) : RGB(0x5d3d24));
  }
  if (mgEmber.out <= 0)
    flame(262, 350, mgEmber.s, mgEmber.b > mgEmber.hi ? 1.2f : mgEmber.b * 0.45f, now);
  else
    for (int i = 0; i < 4; i++)
      circ(262 + (int)(sinf(now / 200.0f + i) * 9), 330 - (1200 - mgEmber.out) / 8 - i * 22, 9 + i * 3,
           RGB(0x5a5f78));
  drawMe(mgEmber.done > 0  ? PMD_POSE
         : mgEmber.out > 0 ? PMD_HURT
                           : PMD_WALKR,
         124, 358, mgEmber.done > 0 || mgEmber.out > 0 ? now : 0, 100, 90, 3);
  if (mgEmber.b > 0.1f)
    for (int i = 0; i < 5; i++) {
      int p = (now / 4 + i * 23) % 70;
      rect(166 + p, 306 + i * 9 % 32, 8 + (int)(mgEmber.b * 18), 3, RGB(0xc8d6ee));
    }
  int X = 93, V = 280, Y = 376; // how hard, and how hard is right
  rect(X - 5, Y - 5, V + 10, 32, INKBLACK);
  rect(X, Y, V, 22, RGB(0x46506e));
  rect(X + (int)(mgEmber.lo * V), Y, (int)((mgEmber.hi - mgEmber.lo) * V), 22, UI_BAR_OK);
  rect(X + (int)(mgEmber.hi * V), Y, V - (int)(mgEmber.hi * V), 22, UI_BAR_BAD);
  rect(X + (int)(clampf(mgEmber.b, 0, 1) * V) - 3, Y - 9, 7, 40, UI_WHITE);
  ctext(mgEmber.b > mgEmber.hi   ? mgT(MT_EMBER_HARD)
        : mgEmber.b < mgEmber.lo ? mgT(MT_EMBER_BLOW)
                                 : mgT(MT_EMBER_GOOD),
        414, 2, UI_WHITE);
  head(EMB_MS, UI_WHITE);
  drawWord(140);
}
extern const MgGame MIC_CAVE = { cavStart, cavStep, cavDraw, cavTouch },
                    MIC_EMBER = { embStart, embStep, embDraw, noTouch },
                    MIC_BOARD = { boaStart, boaStep, boaDraw, noTouch },
                    MIC_TUG = { tugStart, tugStep, tugDraw, noTouch },
                    MIC_BOMB = { potStart, potStep, potDraw, noTouch },
                    MIC_ROAR = { roaStart, roaStep, roaDraw, noTouch },
                    MIC_SLIDE = { sliStart, sliStep, sliDraw, noTouch };

// ---------- getting ready: the room first, then the player ----------
#define TRY_Y 330 // START sits lower here, to make room for the loudness bars
enum : uint8_t { RDY_ROOM, RDY_TRY, RDY_NONE };
static uint8_t stage;
static uint32_t stageAt;
void micReadyStart(bool there) {
  stage = there ? RDY_ROOM : RDY_NONE;
  stageAt = millis();
  mic.learnQuiet();
}
bool micReadyFailed() {
  return stage == RDY_NONE;
}
bool micReadyTap(int x, int y) {
  return stage == RDY_TRY && inBox(x, y, MG_START_X, TRY_Y, MG_START_W, MG_START_H);
}
void micReadyDone() {
  mic.fit();
  Serial.printf("mic: room %d dB, player %d dB\n", (int)mic.floorDb, (int)mic.topDb);
  heard = mic.claps;
}
void micReadyDraw(uint32_t now, const char *name, const char *const *ic, int game) {
  static const MgText HOW[] = { MT_HOW_CAVE, MT_HOW_EMBER, MT_HOW_BOARD, MT_HOW_TUG,
                                MT_HOW_BOMB, MT_HOW_ROAR,  MT_HOW_SLIDE };
  if (stage == RDY_ROOM) {
    if (mic.learnDone())
      stage = mic.dead ? RDY_NONE : RDY_TRY;
    else if (now - stageAt > 5000)
      stage = RDY_NONE; // it answered, but no sound comes
  }
  gfx->page(C, C, 231, UI_BG_DAY);
  ctext(name, 56, 3, UI_INK);
  icon(ic, C - 40, 92, 5);
  if (stage == RDY_NONE) {
    ctext(mgT(MT_NO_MIC), 206, 3, UI_BAR_BAD);
    ctext(mgT(MT_NO_MIC2), 250, 2, UI_INK);
    button(T(S_MG_BACK), MG_START_X, TRY_Y, MG_START_W, MG_START_H, UI_WHITE);
    return;
  }
  if (stage == RDY_ROOM) {
    ctext(mgT(MT_SHH), 196, 4, UI_INK);
    ctext(mgT(MT_LISTENING), 246, 2, UI_INK);
    rect(133, 290, 200, 20, UI_TRACK);
    rect(133, 290, min(200, mic.qN * 200 / MIC_LEARN), 20, UI_BAR_OK);
    return;
  }
  ctext(mgT(HOW[game - MG_CAVE]), 196, 2, UI_INK);
  ctext(mgT(MT_TRY_IT), 232, 2, UI_INK);
  int n = (int)(mic.level * 14 + 0.5f);
  for (int i = 0; i < 14; i++) {
    int h = 14 + i * 2;
    rect(130 + i * 15, 300 - h, 10, h,
         i >= n   ? UI_TRACK
         : i < 9  ? UI_BAR_OK
         : i < 12 ? UI_BAR_WARN
                  : UI_BAR_BAD);
  }
  static uint32_t c = 0, at = 0;
  if (c != mic.claps) {
    c = mic.claps;
    at = now;
  }
  if (at && now - at < 600) ctext(mgT(MT_CLAP), 306, 2, UI_BAR_BAD);
  button(T(S_MG_START), MG_START_X, TRY_Y, MG_START_W, MG_START_H, UI_BAR_OK);
}

const char *const IC_BAT[16] = { "................", "................", ".N............N.",
                                 ".NN..N....N..NN.", ".NbN.NN..NN.NbN.", ".NbbNNbNNbNNbbN.",
                                 ".NbbbNbbbbNbbbN.", ".NbbbbbbbbbbbbN.", "..NbbbkbbkbbbN..",
                                 "..NbNbbbbbbNbN..", "...N.NbkkbN.N...", ".....NwkkwN.....",
                                 "......NbbN......", ".......NN.......", "................",
                                 "................" };
const char *const IC_PLANK[16] = {
  "................", "................", ".......k........", "......kfk.......",
  ".......k...f....", "..f.............", ".YYYYYk..kYYYYY.", ".CCCCCYk.kYCCCC.",
  ".YYYYYYk..kYYYY.", ".CCCCCCk.kCCCCC.", ".SSS........SSS.", ".SSS........SSS.",
  ".SSS........SSS.", "................", "................", "................",
};
const char *const IC_ROPE[16] = {
  "................", "................", "................", ".......RR.......",
  ".......RRRR.....", ".......RRRRRR...", ".......RRRR.....", "YYCYYCYRRCYYCYYC",
  "CYYCYYCRRYCYYCYY", ".......RR.......", ".......RR.......", ".......RR.......",
  "................", "................", "................", "................",
};
const char *const IC_BOOM[16] = {
  "................", "..........f.....", ".........f.f....", "........k..Y....",
  ".....RRRRR......", "...RRrrrrrRR....", "..RrwwrrrrrrR...", "..RrwrrrrrrrR...",
  ".RRkkrrrrrkkRR..", ".kwwkkkkkkkwwk..", ".kwwwwwwwwwwwk..", "..kwwwwwwwwwk...",
  "...kkwwwwwkk....", ".....kkkkk......", "................", "................",
};
const char *const IC_ROARI[16] = {
  "................", "..........N.....", ".kkkkkk....N....", "kppppppkk...N...",
  "kpkpppprrk.N.N..", "kpppprrrr...N.N.", "kppprrrr....N.N.", "kpprrrr.....N.N.",
  "kppprrrr....N.N.", "kpppprrrr...N.N.", "kpppppprrk.N.N..", "kppppppkk...N...",
  ".kkkkkk....N....", "..........N.....", "................", "................",
};
const char *const IC_BOULD[16] = {
  "................", "......kkkkk.....", "....kkSSSSSkk...", "...kSwwSSSSSSk..",
  "..kSwwSSSSkSSk..", "..kSwSSSSkkSSSk.", ".kSSSSSSSSkSSSk.", ".kSSkSSSSSSSSSk.",
  ".kSSkkSSSSSSSSk.", "..kSSkSSSSSSSk..", "..kSSSSSkSSSSk..", "...kSSSkkSSSk...",
  "....kkSSSSkk....", "......kkkk......", "................", "................",
};
const char *const IC_FLAMEI[16] = { "................", ".......R........", ".......RR.......",
                                    "......RrR.......", "......RrrR......", ".....RrrrR.R....",
                                    "...R.RrfrrRR....", "...RRrrfrrrR....", "...RrrfffrrrR...",
                                    "...RrrfffrrrR...", "...RrffwffrrR...", "...RrffwwfrrR...",
                                    "....RrfwwfrR....", ".....RRffRR.....", "................",
                                    "................" };
