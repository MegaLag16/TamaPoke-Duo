// Four touch games: pinball, Voltorb Flip, Snorlax stack, photo safari.
// Same rules as minigames2.cpp: time, never frames; and draw in rows.
#include "minigames.h"
#include "mgkit.h"
#include "mgstate.h"
#include "mgtext.h"
#include <Arduino.h>
#include "audio.h"
#include "species.h"
extern const char *const IC_PIN[16], *const IC_FLIP[16], *const IC_STACK[16], *const IC_CAM[16];
using namespace mk;
extern UiCanvas *gfx;
// ---------- pinball ----------
#define PR 212
#define PY0 240
static const float FX[2] = { 142, 324 }, FY = 386, FL = 68;
MgPinState mgPin;
static const int BX[3] = { 164, 302, 233 }, BY[3] = { 172, 172, 232 };
static const int RX_[3] = { 124, 233, 342 }, RY_[3] = { 100, 74, 100 };
static void ballNew() {
  mgPin.x = C + random(60) - 30;
  mgPin.y = 122;
  mgPin.vx = (random(100) - 50) / 300.0f;
  mgPin.vy = 0;
  mgPin.wait = 700;
  mgPin.slow = 0;
}
static void pinStart() {
  memset(&mgPin, 0, sizeof mgPin);
  mgFresh(3, 1);
  mgPin.a[0] = mgPin.a[1] = 0.45f;
  mgPin.foe = -1;
  ballNew();
}
static void bounce(float nx, float ny, float e, float sx = 0, float sy = 0) {
  float v = (mgPin.vx - sx) * nx + (mgPin.vy - sy) * ny;
  if (v < 0) {
    mgPin.vx -= (1 + e) * v * nx;
    mgPin.vy -= (1 + e) * v * ny;
  }
}
static bool segment(float ax, float ay, float bx, float by, float r, float e, float w = 0) {
  float dx = bx - ax, dy = by - ay,
        t = clampf(((mgPin.x - ax) * dx + (mgPin.y - ay) * dy) / (dx * dx + dy * dy), 0, 1), px = ax + dx * t,
        py = ay + dy * t, nx = mgPin.x - px, ny = mgPin.y - py, d = hypotf(nx, ny);
  if (d >= r || d < 0.01f) return false;
  nx /= d;
  ny /= d;
  mgPin.x = px + nx * r;
  mgPin.y = py + ny * r;
  bounce(nx, ny, e, -w * (py - ay), w * (px - ax));
  return true;
}
static void pinStep(int dt) {
  stepShow(dt);
  for (int32_t &h : mgPin.hitMs) h -= dt;
  if (mgPin.foe > 0) {
    mgPin.foeMs += dt;
    mgPin.foeX = C + sinf(mgPin.foeMs / 900.0f) * 74;
  }
  for (int s = 0; s < dt; s += 4) {
    for (int i = 0; i < 2; i++) {
      mgPin.up[i] -= 4;
      bool u = mgPin.up[i] > 0;
      float want = u ? -0.52f : 0.45f, v = u ? 0.017f : 0.008f, d = clampf(want - mgPin.a[i], -v * 4, v * 4);
      mgPin.a[i] += d;
      mgPin.w[i] = (i ? -d : d) / 4;
    }
    if (mgPin.wait > 0) {
      mgPin.wait -= 4;
      continue;
    }
    mgPin.vy += 0.00085f * 4;
    float sp = hypotf(mgPin.vx, mgPin.vy);
    if (sp > 0.92f) {
      mgPin.vx *= 0.92f / sp;
      mgPin.vy *= 0.92f / sp;
    }
    mgPin.x += mgPin.vx * 4;
    mgPin.y += mgPin.vy * 4;
    float dx = mgPin.x - C, dy = mgPin.y - PY0, d = hypotf(dx, dy);
    if (d > PR - 10) {
      dx /= d;
      dy /= d;
      mgPin.x = C + dx * (PR - 10);
      mgPin.y = PY0 + dy * (PR - 10);
      bounce(-dx, -dy, 0.55f);
    }
    segment(44, 322, FX[0], FY, 13, 0.25f);
    segment(422, 322, FX[1], FY, 13, 0.25f);
    for (int i = 0; i < 2; i++) {
      float s = i ? -1 : 1;
      segment(FX[i], FY, FX[i] + s * cosf(mgPin.a[i]) * FL, FY + sinf(mgPin.a[i]) * FL, 17, 0.35f,
              mgPin.w[i]);
    }
    for (int i = 0; i < 3; i++) {
      float nx = mgPin.x - BX[i], ny = mgPin.y - BY[i], q = hypotf(nx, ny);
      if (q > 34 || q < 0.1f) continue;
      nx /= q;
      ny /= q;
      mgPin.x = BX[i] + nx * 34;
      mgPin.y = BY[i] + ny * 34;
      bounce(nx, ny, 0.6f);
      float o = mgPin.vx * nx + mgPin.vy * ny;
      if (o < 0.45f) {
        mgPin.vx += nx * (0.45f - o);
        mgPin.vy += ny * (0.45f - o);
      }
      if (mgPin.hitMs[i] < 60) {
        mg.score++;
        sfxPlay(SFX_TAP);
      }
      mgPin.hitMs[i] = 160;
    }
    for (int i = 0; i < 3; i++)
      if (!mgPin.star[i] && hypotf(mgPin.x - RX_[i], mgPin.y - RY_[i]) < 28) {
        mgPin.star[i] = true;
        mg.score += 2;
        pop(RX_[i], RY_[i] + 10, 2);
        sfxPlay(SFX_MEDAL);
        if (mgPin.star[0] && mgPin.star[1] && mgPin.star[2] && mgPin.foe < 0) {
          mgPin.foe = 1 + random(150);
          mgPin.foeMs = 0;
          say(mgT(MT_PIN_WILD), GOLD);
        }
      }
    if (mgPin.foe > 0 && mgPin.foeMs > 400 && hypotf(mgPin.x - mgPin.foeX, mgPin.y - 306) < 34) {
      mg.score += 10;
      mgPin.caught++;
      sayPts(mgT(MT_PIN_CAUGHT), 10);
      burst((int)mgPin.foeX, 300, 14, GOLD, UI_WHITE);
      sfxPlay(SFX_LEVEL);
      mgPin.foe = -1;
      mgPin.star[0] = mgPin.star[1] = mgPin.star[2] = false;
      mgPin.vy = -0.5f;
    }
    mgPin.slow = hypotf(mgPin.vx, mgPin.vy) < 0.03f ? mgPin.slow + 4 : 0;
    if (mgPin.slow > 1500) {
      mgPin.vy = -0.5f;
      mgPin.vx = (random(100) - 50) / 200.0f;
      mgPin.slow = 0;
    }
    if (mgPin.y > 432) {
      say(mg.lives > 1 ? mgT(MT_BALL_LOST) : mgT(MT_GAME_OVER), UI_WHITE);
      loseLife();
      ballNew();
      mgPin.wait = 1100;
      if (mg.over) return;
    }
  }
}
static void pinTouch(const TouchEv &e) {
  if (landed(e)) mgPin.up[e.x < C ? 0 : 1] = 190;
}
static void thick(float ax, float ay, float bx, float by, int r, uint16_t c) {
  int n = (int)(hypotf(bx - ax, by - ay) / 5) + 1;
  for (int i = 0; i <= n; i++) circ((int)(ax + (bx - ax) * i / n), (int)(ay + (by - ay) * i / n), r, c);
}
static void pinDraw(uint32_t now) {
  sky(INKBLACK, INKBLACK, W);
  circ(C, PY0, PR + 6, RGB(0xd9b24a));
  circ(C, PY0, PR, RGB(0x1f4f6e));
  for (int i = 0; i < 3; i++) ring(C, PY0 + 10, 70 + i * 48, 2, RGB(0x2b6488));
  cnum(mg.score, 286, 5, RGB(0x3f86ad));
  for (int i = 0; i < 3; i++) {
    circ(RX_[i], RY_[i], 15, mgPin.star[i] ? GOLD : RGB(0x173b52));
    ring(RX_[i], RY_[i], 17, 3, GOLD);
  }
  static const int16_t BD[3] = { 100, 101, 54 };
  for (int i = 0; i < 3; i++) {
    bool h = mgPin.hitMs[i] > 0;
    circ(BX[i], BY[i], h ? 29 : 25, h ? UI_WHITE : ORANGE);
    circ(BX[i], BY[i], h ? 24 : 21, h ? GOLD : RGB(0xffe0a8));
    drawThumb(BD[i], BX[i], BY[i] + 16, 36, 32, 1);
  }
  if (mgPin.foe > 0) {
    ring((int)mgPin.foeX, 306, 32, 3, now / 160 & 1 ? GOLD : UI_WHITE);
    drawThumb(mgPin.foe, (int)mgPin.foeX, 330, 52, 48, 2);
  }
  for (int i = 0; i < 2; i++) {
    float s = i ? -1 : 1;
    thick(i ? 422 : 44, 322, FX[i], FY, 4, RGB(0xd9b24a));
    thick(FX[i], FY, FX[i] + s * cosf(mgPin.a[i]) * FL, FY + sinf(mgPin.a[i]) * FL, 8, INKBLACK);
    thick(FX[i], FY, FX[i] + s * cosf(mgPin.a[i]) * FL, FY + sinf(mgPin.a[i]) * FL, 6, UI_BAR_BAD);
    circ((int)FX[i], (int)FY, 4, UI_WHITE);
  }
  ballPic((int)mgPin.x, (int)mgPin.y, 11);
  hearts(mg.lives, 440);
  if (now - mg.t0 < 4500) ctext(mgT(MT_PIN_HOW), 408, 2, UI_WHITE);
  drawBits();
  drawPops(GOLD);
  drawWord(196);
}

// ---------- Voltorb Flip ----------
MgFlipState mgFlip;
static const uint16_t LINE[5] = { RGB(0xe07a5f), RGB(0x58b868), RGB(0xe8a63c), RGB(0x4f8fd0), RGB(0xa873c8) };
static void flipDeal() {
  static const uint8_t L[6][3] = { { 6, 3, 1 }, { 7, 1, 3 },  { 8, 3, 2 },
                                   { 8, 1, 4 }, { 10, 4, 2 }, { 10, 3, 3 } };
  uint8_t f[25];
  int n = 0;
  const uint8_t *l = L[min(mgFlip.level, 5)];
  for (int i = 0; i < l[0]; i++) f[n++] = 0;
  for (int i = 0; i < l[1]; i++) f[n++] = 2;
  for (int i = 0; i < l[2]; i++) f[n++] = 3;
  while (n < 25) f[n++] = 1;
  for (int i = 24; i > 0; i--) {
    int j = random(i + 1);
    uint8_t t = f[i];
    f[i] = f[j];
    f[j] = t;
  }
  for (int i = 0; i < 25; i++) {
    mgFlip.v[i / 5][i % 5] = f[i];
    mgFlip.up[i / 5][i % 5] = mgFlip.mark[i / 5][i % 5] = false;
  }
  mgFlip.left = l[1] + l[2];
  mgFlip.coins = 0;
  mgFlip.st = 0;
  mgFlip.t = 0;
  mgFlip.down = false;
}
static void flpStart() {
  memset(&mgFlip, 0, sizeof mgFlip);
  mgFresh(0, 1);
  flipDeal();
}
static void flipEnd(uint8_t st, const char *s, uint16_t c) {
  mgFlip.st = st;
  mgFlip.t = 0;
  say(s, c, 1500);
}
static void flpStep(int dt) {
  stepShow(dt);
  mgFlip.t += dt;
  if (mgFlip.st) {
    if (mgFlip.t > 2300) {
      if (++mgFlip.board >= 5) {
        mg.over = true;
        return;
      }
      mgFlip.level = mgFlip.st == 1   ? mgFlip.level + 1
                     : mgFlip.st == 2 ? max(0, mgFlip.level - 1)
                                      : mgFlip.level;
      flipDeal();
    }
    return;
  }
  if (mgFlip.down && !mgFlip.marked && (mgFlip.hold += dt) > 380 && !mgFlip.up[mgFlip.cy][mgFlip.cx]) {
    mgFlip.marked = true;
    mgFlip.mark[mgFlip.cy][mgFlip.cx] ^= true;
    sfxPlay(SFX_TAP);
  }
}
static void flpTouch(const TouchEv &e) {
  if (mgFlip.st) return;
  if (e.kind == TouchEv::DOWN) {
    if (inBox(e.x, e.y, 163, 392, 140, 50) && mgFlip.coins) {
      mg.score += mgFlip.coins;
      sfxPlay(SFX_MEDAL);
      flipEnd(3, mgT(MT_FLIP_KEPT), GOLD);
      return;
    }
    int x = (e.x - MGFL_X) / MGFL_S, y = (e.y - MGFL_Y) / MGFL_S;
    mgFlip.down = e.x >= MGFL_X && e.y >= MGFL_Y && x < 5 && y < 5;
    mgFlip.cx = x;
    mgFlip.cy = y;
    mgFlip.hold = 0;
    mgFlip.marked = false;
  } else if (e.kind == TouchEv::UP && mgFlip.down) {
    mgFlip.down = false;
    bool &u = mgFlip.up[mgFlip.cy][mgFlip.cx];
    if (mgFlip.marked || u) return;
    u = true;
    int v = mgFlip.v[mgFlip.cy][mgFlip.cx];
    if (!v) {
      burst(MGFL_X + mgFlip.cx * MGFL_S + 25, MGFL_Y + mgFlip.cy * MGFL_S + 25, 20, ORANGE, UI_TRACK);
      sfxPlay(SFX_HIT);
      flipEnd(2, mgT(MT_KABOOM), UI_BAR_BAD);
      return;
    }
    mgFlip.coins = mgFlip.coins ? mgFlip.coins * v : v;
    sfxPlay(v > 1 ? SFX_EAT : SFX_TAP);
    if (v > 1 && !--mgFlip.left) {
      mg.score += mgFlip.coins;
      sfxPlay(SFX_LEVEL);
      flipEnd(1, mgT(MT_CLEARED), GOLD);
    }
  }
}
static void num(int v, int x, int y, int z, uint16_t c) {
  char b[8];
  snprintf(b, sizeof b, "%d", v);
  ctext(b, y, z, c, x);
}
static void flpDraw(uint32_t now) {
  sky(RGB(0x2f6b52), RGB(0x2f6b52), W);
  for (int i = 0; i < 5; i++) {
    rect(MGFL_X + 20, MGFL_Y + i * MGFL_S + 20, 250, 8, LINE[i]);
    rect(MGFL_X + i * MGFL_S + 20, MGFL_Y + 20, 8, 250, LINE[i]);
  }
  for (int y = 0; y < 5; y++)
    for (int x = 0; x < 5; x++) {
      int X = MGFL_X + x * MGFL_S + 3, Y = MGFL_Y + y * MGFL_S + 3, m = MGFL_S - 6;
      bool up = mgFlip.up[y][x] || (mgFlip.st && mgFlip.t > 700);
      int v = mgFlip.v[y][x];
      if (!up) {
        rect(X, Y, m, m, RGB(0x1d4636));
        rect(X + 2, Y + 2, m - 4, m - 4, RGB(0x5cb28b));
        rect(X + 8, Y + 8, m - 16, m - 16, RGB(0x4a9c78));
        if (mgFlip.mark[y][x]) drawThumb(100, X + m / 2, Y + 36, 28, 28, 1);
        if (mgFlip.down && mgFlip.cx == x && mgFlip.cy == y)
          for (int k = 0; k < 2; k++) gfx->drawRect(X + k, Y + k, m - 2 * k, m - 2 * k, UI_WHITE);
      } else {
        bool mine = mgFlip.up[y][x];
        rect(X, Y, m, m, RGB(0x8c5a4a));
        rect(X + 2, Y + 2, m - 4, m - 4, mine ? RGB(0xf6d9c4) : RGB(0xc9a795));
        if (!v)
          drawThumb(100, X + m / 2, Y + 39, 34, 34, 2);
        else
          num(v, X + m / 2, Y + 9, 4, v == 1 ? RGB(0x8c5a4a) : v == 2 ? RGB(0x2f6fb0) : UI_BAR_BAD);
      }
    }
  for (int i = 0; i < 5; i++) { // the sum of the line, and how many Voltorb hide in it
    int a = 0, b = 0, c = 0, d = 0;
    for (int k = 0; k < 5; k++) {
      a += mgFlip.v[i][k];
      b += !mgFlip.v[i][k];
      c += mgFlip.v[k][i];
      d += !mgFlip.v[k][i];
    }
    for (int s = 0; s < 2; s++) {
      int X = s ? MGFL_X + i * MGFL_S + 3 : MGFL_X + 253, Y = s ? MGFL_Y + 253 : MGFL_Y + i * MGFL_S + 3;
      rect(X, Y, 44, 44, LINE[i]);
      num(s ? c : a, X + 22, Y + 4, 2, UI_WHITE);
      circ(X + 12, Y + 32, 7, INKBLACK);
      circ(X + 12, Y + 32, 5, UI_BAR_BAD);
      num(s ? d : b, X + 31, Y + 24, 2, UI_WHITE);
    }
  }
  char s[24];
  snprintf(s, sizeof s, mgT(MT_FLIP_BOARD), min(mgFlip.board + 1, 5));
  ctext(s, 34, 2, UI_WHITE);
  snprintf(s, sizeof s, T(S_SCORE_FMT), mg.score);
  ctext(s, 58, 2, GOLD);
  if (mgFlip.coins && !mgFlip.st) {
    snprintf(s, sizeof s, mgT(MT_FLIP_KEEP), mgFlip.coins);
    button(s, 163, 394, 140, 40, UI_BAR_WARN);
  } else if (!mgFlip.st) {
    ctext(mgT(MT_FLIP_TAP), 394, 2, UI_WHITE);
    ctext(mgT(MT_FLIP_HOLD), 416, 2, UI_WHITE);
  }
  drawBits();
  drawWord(196, 5);
}

// ---------- Snorlax stack ----------
#define SH 46
MgStackState mgStack;
static void stkStart() {
  memset(&mgStack, 0, sizeof mgStack);
  mgFresh(3, 1);
}
float mgTowerX(int i, uint32_t now) {
  return C + mgStack.off[i] +
         sinf(now / 650.0f) * min(16.0f, mgStack.n * 0.7f) * (float)i / max(1, mgStack.n);
}
static void stkStep(int dt) {
  stepShow(dt);
  mgStack.t += dt;
  mgStack.squash += dt;
  float want = max(0, mgStack.n - 3) * (float)SH;
  mgStack.cam += (want - mgStack.cam) * min(1.0f, dt / 160.0f);
  if (mgStack.st == 0) {
    mgStack.ph += dt * (0.0019f + 0.00006f * min(mgStack.n, 28));
    mgStack.x = C + sinf(mgStack.ph) * 118;
    mgStack.y = 176;
    return;
  }
  if (mgStack.st == 1) {
    mgStack.vy += 0.0022f * dt;
    mgStack.y += mgStack.vy * dt;
    float floor = 392 - mgStack.n * SH + mgStack.cam;
    if (mgStack.y < floor) return;
    float under = mgStack.n ? mgTowerX(mgStack.n - 1, millis()) : C, d = mgStack.x - under;
    if (mgStack.n && fabsf(d) > 46) {
      mgStack.st = 2;
      mgStack.fvx = d > 0 ? 0.13f : -0.13f;
      mgStack.vy = -0.25f;
      mgStack.combo = 0;
      say(mgT(MT_STACK_FELL), UI_BAR_BAD);
      loseLife();
      return;
    }
    bool neat = mgStack.n && fabsf(d) < 9;
    mgStack.combo = neat ? mgStack.combo + 1 : 0;
    int prize = neat ? 2 : 1;
    mg.score += prize;
    if (neat) {
      say(mgStack.combo > 1 ? mgT(MT_STACK_AGAIN) : mgT(MT_PERFECT), GOLD);
      burst((int)mgStack.x, (int)floor, 8, GOLD, UI_WHITE);
    }
    pop((int)mgStack.x, (int)floor - 60, prize);
    sfxPlay(neat ? SFX_MEDAL : SFX_HIT);
    float base = mgStack.n ? mgStack.off[mgStack.n - 1] : 0;
    if (mgStack.n < 199) {
      mgStack.off[mgStack.n] = neat ? base : clampf(base + (mgStack.n ? d : mgStack.x - C), -110, 110);
      mgStack.n++;
    }
    mgStack.squash = 0;
    mgStack.st = 0;
  } else {
    mgStack.vy += 0.0018f * dt;
    mgStack.y += mgStack.vy * dt;
    mgStack.x += mgStack.fvx * dt;
    if (mgStack.y > 560 && !mg.over) mgStack.st = 0;
  }
}
static void stkTouch(const TouchEv &e) {
  if (landed(e) && !mgStack.st) {
    mgStack.st = 1;
    mgStack.vy = 0;
  }
}
static void stkDraw(uint32_t now) {
  float h = clampf(mgStack.cam / 1100, 0, 1),
        h2 = clampf((mgStack.cam - 1100) / 900, 0, 1); // from the meadow up to the stars
  sky(mix(mix(DAY_TOP, RGB(0x4a5fa8), h), RGB(0x070a1e), h2),
      mix(mix(DAY_BOT, RGB(0xf0a884), h), RGB(0x1b2350), h2), W);
  if (h2 > 0.2f)
    for (int i = 0; i < 24; i++)
      rect(30 + i * 89 % 410, (int)(i * 61 + mgStack.cam / 5) % 440, 3, 3, UI_WHITE);
  for (int i = 0; i < 5; i++) {
    int y = (int)(i * 170 - 260 + mgStack.cam * 0.6f);
    y = ((y % 850) + 850) % 850 - 120;
    int x = 50 + i * 97;
    if (h2 < 0.5f) {
      uint16_t c = mix(UI_WHITE, DAY_TOP, 0.15f);
      circ(x, y, 18, c);
      circ(x + 22, y - 6, 22, c);
      circ(x + 46, y, 17, c);
    }
  }
  int g = 392 + (int)mgStack.cam;
  if (g < W + 90) {
    for (int i = 0; i < 6; i++) circ(i * 96 - 8, g + 34, 54, RGB(0x9ad0a0));
    if (g < W) rect(0, g, W, W - g, GRASS);
    drawMe(PMD_POSE, 92, g + 24, now, 74, 66, 2);
  }
  for (int i = max(0, (int)(mgStack.cam / SH) - 2); i < mgStack.n; i++) {
    int y = 392 - i * SH + (int)mgStack.cam;
    if (y > W + 80) continue;
    int s = i == mgStack.n - 1 && mgStack.squash < 260 ? (int)(sinf(mgStack.squash / 260.0f * 3.14f) * 5) : 0;
    drawThumb(143, (int)mgTowerX(i, now), y + 6 + s, 104, 66, 3);
  }
  if (mgStack.st != 0 || !mg.over) {
    if (mgStack.st == 0) {
      rect((int)mgStack.x - 2, 0, 4, 116, INKBLACK);
      rect((int)mgStack.x - 26, 112, 52, 6, INKBLACK);
      rect((int)mgStack.x - 26, 112, 5, 16, INKBLACK);
      rect((int)mgStack.x + 21, 112, 5, 16, INKBLACK);
    }
    drawThumb(143, (int)mgStack.x, (int)mgStack.y + 6, 104, 66, 3);
  }
  uint16_t ink = h > 0.5f ? UI_WHITE : UI_INK;
  outlined("", 0, 1, ink);
  cnum(mg.score, 30, 4, ink);
  hearts(mg.lives, 78);
  if (now - mg.t0 < 4500) ctext(mgT(MT_STACK_HOW), 430, 2, UI_INK);
  drawBits();
  drawPops(ink);
  drawWord(232);
}

// ---------- photo safari ----------
#define SAF_MS 60000
#define FILM 12

MgSafariState mgSafari;
static const int HX[4] = { 108, 208, 322, 384 }, HY[4] = { 296, 236, 266, 334 };
static float rise(const MgWild &w) {
  float u = w.t < 260 ? w.t / 260.0f : w.t > w.stay - 260 ? (w.stay - w.t) / 260.0f : 1;
  return clampf(u, 0, 1);
}
bool mgWildPose(const MgWild &w) {
  return w.t > w.poseAt && w.t < w.poseAt + 620;
}
void mgWildAt(const MgWild &w, int &x, int &y) {
  x = (int)w.x;
  y = (int)w.y;
  if (w.kind == 0)
    y -= (int)(rise(w) * 62) - 34;
  else if (w.kind == 1)
    y -= 34 + abs((int)(sinf(w.t / 90.0f) * 10));
  else
    y += (int)(sinf(w.t / 240.0f) * 16);
  if (mgWildPose(w) && w.kind) y -= (int)(sinf((w.t - w.poseAt) / 620.0f * 3.14f) * 26);
}
static void safStart() {
  static uint16_t *print = nullptr; // the last photo: 14 KB, kept once asked for
  if (!print) print = (uint16_t *)ps_malloc(MG_PHOTO * MG_PHOTO * 2);
  mgSafari = MgSafariState();
  mgSafari.pic = print;
  mgFresh(0, SAF_MS);
  mgSafari.film = FILM;
  mgSafari.next = 500;
}
static void spawn() {
  static const int16_t LAND[] = { 1, 16, 19, 25, 35, 37, 39, 43, 52, 54, 58, 63, 77, 83, 104, 108, 113, 133 },
                       FLY[] = { 12, 15, 17, 41, 49, 22, 92, 109 },
                       RARE[] = { 144, 145, 146, 149, 150, 151, 147, 130 };
  for (MgWild &w : mgSafari.w)
    if (!w.on) {
      int slot = &w - mgSafari.w;
      w = MgWild();
      w.on = true;
      w.rare = random(100) < 13;
      w.kind = random(10) < 6 ? 0 : 1 + random(2);
      if (w.rare) w.kind = 2;
      w.dex = w.rare ? RARE[random(8)] : w.kind == 2 ? FLY[random(8)] : LAND[random(18)];
      float fast = 1 - 0.35f * (1 - (float)mg.left / SAF_MS);
      if (!w.kind) {
        w.x = HX[slot];
        w.y = HY[slot];
        w.stay = (int)((2100 + random(700)) * fast);
        w.poseAt = 420 + random(500);
      } else {
        bool l = random(2);
        w.x = l ? -40 : W + 40;
        w.v = (l ? 1 : -1) * (0.13f + random(50) / 1000.0f) / fast;
        w.y = w.kind == 1 ? 370 : 150 + random(40);
        w.stay = 99999;
        w.poseAt = 900 + random(700);
      }
      return;
    }
}
static void safStep(int dt) {
  stepShow(dt);
  if (mgSafari.flash > 0) mgSafari.flash -= dt;
  if (mgSafari.showMs > 0) mgSafari.showMs -= dt;
  if (!mgSafari.film) {
    if (mgSafari.showMs < 600) mg.over = true;
    return;
  }
  if ((mg.left -= dt) <= 0) {
    mg.over = true;
    return;
  }
  if ((mgSafari.next -= dt) <= 0) {
    spawn();
    mgSafari.next = 850 + random(650);
  }
  for (MgWild &w : mgSafari.w)
    if (w.on) {
      w.t += dt;
      if (!mgWildPose(w)) w.x += w.v * dt;
      if (w.t > w.stay || w.x < -60 || w.x > W + 60) w.on = false;
    }
}
static void safTouch(const TouchEv &e) {
  if (landed(e) && mgSafari.film && !mgSafari.want && mgSafari.flash <= 0) {
    mgSafari.want = true;
    mgSafari.tx = e.x;
    mgSafari.ty = e.y;
  }
}
static void star(int x, int y, bool on) {
  static const uint8_t R[9] = { 1, 3, 3, 13, 11, 9, 7, 9, 9 };
  for (int j = 0; j < 9; j++) {
    if (j < 7)
      rect(x - R[j] / 2, y + j, R[j], 1, on ? GOLD : UI_TRACK);
    else {
      rect(x - R[j] / 2, y + j, 3, 1, on ? GOLD : UI_TRACK);
      rect(x + R[j] / 2 - 2, y + j, 3, 1, on ? GOLD : UI_TRACK);
    }
  }
}
static void safScene(uint32_t now) {
  sky(DAY_TOP, DAY_BOT, 230);
  for (int i = 0; i < 5; i++) circ(i * 118 - 6, 256, 74, RGB(0x9ad0a0));
  rect(0, 226, W, 240, RGB(0x8fcb80));
  rect(0, 300, W, 166, GRASS);
  rect(0, 356, W, 26, RGB(0xe0c792));
  for (int i = 0; i < 18; i++) rect(20 + i * 71 % 430, 240 + i * 43 % 100, 4, 4, i % 3 ? GOLD : PINK);
  for (int lay = 0; lay < 4; lay++) { // back to front: 1, 2, 0, 3
    int i = lay == 0 ? 1 : lay == 1 ? 2 : lay == 2 ? 0 : 3;
    const MgWild &w = mgSafari.w[i];
    if (w.on && !w.kind) {
      int x, y;
      mgWildAt(w, x, y);
      drawThumb(w.dex, x, y + 34, 74, 68, 2);
      if (mgWildPose(w))
        for (int k = 0; k < 3; k++) rect(x - 30 + k * 28, y - 44 + (k & 1) * -8, 5, 5, GOLD);
    }
    static const uint16_t B1 = RGB(0x3f8f58), B2 = RGB(0x5bb070);
    int x = HX[i], y = HY[i];
    for (int k = 0; k < 4; k++) circ(x - 36 + k * 24, y + 36, 21, B1);
    for (int k = 0; k < 3; k++) circ(x - 24 + k * 24, y + 30, 13, B2);
    rect(x - 54, y + 40, 108, 18, B1);
  }
  for (const MgWild &w : mgSafari.w)
    if (w.on && w.kind) {
      int x, y;
      mgWildAt(w, x, y);
      if (w.rare)
        for (int k = 0; k < 5; k++) {
          float a = now / 300.0f + k * 1.26f;
          rect(x + (int)(cosf(a) * 46), y + (int)(sinf(a) * 40), 5, 5, GOLD);
        }
      drawThumb(w.dex, x, y + 34, 78, 70, 2);
      if (mgWildPose(w))
        for (int k = 0; k < 3; k++) rect(x - 30 + k * 28, y - 46 + (k & 1) * -8, 5, 5, UI_WHITE);
    }
}
static void snapNow() {
  mgSafari.want = false;
  mgSafari.film--;
  mgSafari.flash = 260;
  mgSafari.showMs = 1900;
  mgSafari.have = mgSafari.pic;
  int x0 = clampi(mgSafari.tx - MG_PHOTO / 2, 0, W - MG_PHOTO),
      y0 = clampi(mgSafari.ty - MG_PHOTO / 2, 0, W - MG_PHOTO);
  if (mgSafari.have)
    for (int y = 0; y < MG_PHOTO; y++)
      memcpy(mgSafari.pic + y * MG_PHOTO, fb + (y0 + y) * W + x0, MG_PHOTO * 2);
  MgWild *b = nullptr;
  float bd = 999;
  for (MgWild &w : mgSafari.w)
    if (w.on && !w.shot) {
      int x, y;
      mgWildAt(w, x, y);
      float d = hypotf(x - mgSafari.tx, y - mgSafari.ty);
      if ((w.kind || rise(w) > 0.35f) && d < bd) {
        bd = d;
        b = &w;
      }
    }
  mgSafari.stars = 0;
  if (b && bd < 58) {
    bool p = mgWildPose(*b);
    mgSafari.stars = 1 + (bd < 26) + p;
    int v = mgSafari.stars * (b->rare ? 3 : 1);
    mg.score += v;
    b->shot = true;
    b->t = max(b->t, b->kind ? b->t : b->stay - 420);
    sfxPlay(mgSafari.stars == 3 ? SFX_MEDAL : SFX_TAP);
    say(b->rare               ? mgT(MT_PHOTO_RARE)
        : mgSafari.stars == 3 ? mgT(MT_PHOTO_BEST)
        : p                   ? mgT(MT_PHOTO_POSE)
                              : mgT(MT_PHOTO_OK),
        GOLD);
  } else {
    sfxPlay(SFX_DENY);
    say(mgT(MT_PHOTO_NONE), UI_WHITE);
  }
}
static void safDraw(uint32_t now) {
  safScene(now);
  if (mgSafari.want) snapNow();
  if (mgSafari.flash > 0) {
    float k = mgSafari.flash / 260.0f;
    if (k > 0.55f) rect(0, 0, W, W, UI_WHITE);
    for (int c = 0; c < 4; c++) {
      int x = mgSafari.tx + (c & 1 ? 38 : -42), y = mgSafari.ty + (c & 2 ? 38 : -42);
      rect(c & 1 ? x - 14 : x, y, 18, 4, UI_WHITE);
      rect(x, c & 2 ? y - 14 : y, 4, 18, UI_WHITE);
    }
  }
  if (mgSafari.showMs > 0 && mgSafari.have && mgSafari.flash < 120) { // the print
    int X = C - MG_PHOTO / 2, Y = 354 + (mgSafari.showMs < 250 ? (250 - mgSafari.showMs) / 2 : 0) - 26;
    gfx->fillRect(X - 7, Y - 7, MG_PHOTO + 14, MG_PHOTO + 28, UI_WHITE);
    gfx->drawRect(X - 8, Y - 8, MG_PHOTO + 16, MG_PHOTO + 30, UI_INK);
    for (int y = 0; y < MG_PHOTO && Y + y < W; y++)
      memcpy(fb + (Y + y) * W + X, mgSafari.pic + y * MG_PHOTO, MG_PHOTO * 2);
    for (int i = 0; i < 3; i++) star(C - 22 + i * 22, Y + MG_PHOTO + 5, i < mgSafari.stars);
  }
  cnum(mg.score, 28, 4, UI_INK);
  bar(72, (float)mg.left / SAF_MS);
  char s[24];
  snprintf(s, sizeof s, mgT(MT_PHOTO_FILM), mgSafari.film);
  ctext(s, 88, 2, UI_INK);
  if (mg.left > SAF_MS - 4500 && mgSafari.showMs <= 0) ctext(mgT(MT_PHOTO_HOW), 400, 2, UI_INK);
  drawBits();
  drawWord(118, 3);
}
extern const MgGame TOU_PIN = { pinStart, pinStep, pinDraw, pinTouch },
                    TOU_FLIP = { flpStart, flpStep, flpDraw, flpTouch },
                    TOU_STACK = { stkStart, stkStep, stkDraw, stkTouch },
                    TOU_SAFARI = { safStart, safStep, safDraw, safTouch };
const char *const IC_PIN[16] = {
  "................", ".....kkkkk......", "...kkRRRRRkk....", "..kRRwRRRRRRk...",
  "..kRwRRRRRRRk...", ".kRRRRkkkRRRRk..", ".kkkkkkwkkkkkk..", ".kwwwwkkkwwwwk..",
  "..kwwwwwwwwwk...", "..kwwwwwwwwwk...", "...kkwwwwwkk....", ".....kkkkk......",
  ".RR..........RR.", ".RRRRR....RRRRR.", "....RRR..RRR....", "................",
};
const char *const IC_FLIP[16] = {
  "................", ".kkkkkk.kkkkkk..", ".kwwwwk.kggggk..", ".kwrrwk.kgGGgk..",
  ".kwwrwk.kgGGgk..", ".kwrwwk.kgGGgk..", ".kwrrwk.kggggk..", ".kkkkkk.kkkkkk..",
  "................", ".kkkkkk.kkkkkk..", ".kggggk.kwRRwk..", ".kgGGgk.kRRRRk..",
  ".kgGGgk.kwwwwk..", ".kggggk.kwwwwk..", ".kkkkkk.kkkkkk..", "................",
};
const char *const IC_STACK[16] = {
  "................", ".....kkkkkk.....", "....kNNffNNk....", "....kNffffNk....",
  ".....kkkkkk.....", "...kkkkkkkk.....", "..kNNffffNNk....", "..kNffffffNk....",
  "...kkkkkkkk.....", "....kkkkkkkk....", "...kNNffffNNk...", "...kNffffffNk...",
  "....kkkkkkkk....", ".GGGGGGGGGGGGGG.", ".GGGGGGGGGGGGGG.", "................",
};
const char *const IC_CAM[16] = {
  "................", "................", ".....kkkkk......", "....kSSSSSk.....",
  ".kkkkkkkkkkkkkk.", ".kSSSSkkkkSSYSk.", ".kSSSkbbbbkSSSk.", ".kSSkbbwwbbkSSk.",
  ".kSSkbwwbbbkSSk.", ".kSSkbbbbbbkSSk.", ".kSSSkbbbbkSSSk.", ".kSSSSkkkkSSSSk.",
  ".kkkkkkkkkkkkkk.", "................", "................", "................",
};
