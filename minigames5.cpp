// Five more touch games: Scyther slice, Butterfree flight, find the Ditto, shell
// shuffle, Rotom's wires. Same rules as minigames2.cpp.
#include "minigames.h"
#include "mgkit.h"
#include "mgstate.h"
#include "mgtext.h"
#include <Arduino.h>
#include "audio.h"
#include "species.h"
extern const char *const IC_SLICE[16], *const IC_FLY[16], *const IC_DITTO[16], *const IC_SHELL[16],
                                                                                   *const IC_WIRE[16];
using namespace mk;
extern UiCanvas *gfx;
// ---------- Scyther slice ----------
#define SLC_MS 45000

MgSliceState mgSlice;
static const char *const *berryPic(int k) {
  return k == 0 ? SPR_ICON_FOOD : k == 1 ? SPR_ICON_BERRY_B : k == 2 ? SPR_ICON_BERRY_G : SPR_ICON_CANDY;
}
static void slcStart() {
  memset(&mgSlice, 0, sizeof mgSlice);
  mgFresh(3, SLC_MS);
  mgSlice.next = 500;
}
static void toss(int kind) {
  for (MgFruit &f : mgSlice.f)
    if (!f.on) {
      f = MgFruit();
      f.on = true;
      f.kind = kind;
      f.x = 110 + random(246);
      f.y = 490;
      f.vy = -(0.60f + random(100) / 800.0f);
      f.vx = (C - f.x) / 1500.0f + (random(100) - 50) / 900.0f;
      return;
    }
}
static void slcStep(int dt) {
  stepShow(dt);
  if (mgSlice.boom > 0) mgSlice.boom -= dt;
  if (mgSlice.cut > 0) mgSlice.cut -= dt;
  if (!ticked(dt)) return;
  if ((mgSlice.next -= dt) <= 0) {
    float k = 1 - (float)mg.left / SLC_MS;
    int n = 1 + random(2 + (int)(k * 3.5f));
    for (int i = 0; i < n; i++) toss(random(4));
    if (mg.left < SLC_MS - 5000 && random(100) < 30 + (int)(k * 30)) toss(4);
    mgSlice.next = 1500 - (int)(k * 550) + random(300);
  }
  for (MgFruit &f : mgSlice.f)
    if (f.on) {
      f.t += dt;
      f.vy += 0.00055f * dt;
      f.x += f.vx * dt;
      f.y += f.vy * dt;
      if (f.y > 500 && f.vy > 0) f.on = false;
    }
}
static void sliceLine(float ax, float ay, float bx, float by) {
  float dx = bx - ax, dy = by - ay, l = dx * dx + dy * dy;
  if (l < 30) return;
  for (MgFruit &f : mgSlice.f)
    if (f.on && !f.cut) {
      float t = clampf(((f.x - ax) * dx + (f.y - ay) * dy) / l, 0, 1),
            d = hypotf(f.x - ax - dx * t, f.y - ay - dy * t);
      if (d > 29) continue;
      if (f.kind == 4) {
        f.on = false;
        mgSlice.boom = 420;
        mgSlice.combo = 0;
        burst((int)f.x, (int)f.y, 20, ORANGE, UI_TRACK);
        say(mgT(MT_KABOOM), UI_BAR_BAD);
        loseLife();
        if (mg.over) return;
        continue;
      }
      static const uint16_t J[4] = { RGB(0xe0523f), RGB(0x4f8fe0), RGB(0x6cc060), PINK };
      f.cut = true;
      f.t = 0;
      f.vy = min(f.vy, -0.12f);
      mg.score++;
      mgSlice.combo++;
      mgSlice.cut = 160;
      burst((int)f.x, (int)f.y, 5, J[f.kind], UI_WHITE);
      sfxPlay(SFX_TAP);
    }
}
static void slcTouch(const TouchEv &e) {
  if (e.kind == TouchEv::LAND) return;
  if (e.kind == TouchEv::DOWN) {
    mgSlice.n = 0;
    mgSlice.down = true;
    mgSlice.combo = 0;
  } else if (mgSlice.down && mgSlice.n)
    sliceLine(mgSlice.tx[mgSlice.n - 1], mgSlice.ty[mgSlice.n - 1], e.x, e.y);
  if (mgSlice.n == 9) {
    for (int i = 0; i < 8; i++) {
      mgSlice.tx[i] = mgSlice.tx[i + 1];
      mgSlice.ty[i] = mgSlice.ty[i + 1];
      mgSlice.tt[i] = mgSlice.tt[i + 1];
    }
    mgSlice.n = 8;
  }
  mgSlice.tx[mgSlice.n] = e.x;
  mgSlice.ty[mgSlice.n] = e.y;
  mgSlice.tt[mgSlice.n++] = millis();
  if (e.kind == TouchEv::UP) {
    mgSlice.down = false;
    if (mgSlice.combo >= 3) {
      mg.score += mgSlice.combo;
      static char b[24];
      snprintf(b, sizeof b, mgT(MT_SLICE_COMBO), mgSlice.combo);
      say(b, GOLD);
      sfxPlay(SFX_MEDAL);
    }
    mgSlice.combo = 0;
  }
}
static void halfIcon(const char *const *m, int x, int y, int z, bool right) {
  static char b[16][17];
  static const char *p[16];
  for (int j = 0; j < 16; j++) {
    for (int i = 0; i < 16; i++) b[j][i] = (i >= 8) == right ? m[j][i] : '.';
    b[j][16] = 0;
    p[j] = b[j];
  }
  icon(p, x, y, z);
}
static void slcDraw(uint32_t now) {
  sky(RGB(0x9fd3a8), RGB(0xe4f0c8), 360);
  for (int i = 0; i < 9; i++) {
    int x = i * 58 - 6;
    rect(x, 0, 16, 400, RGB(0x6fae74));
    rect(x + 3, 0, 4, 400, RGB(0x93cc90));
    for (int k = 0; k < 6; k++) rect(x - 1, 30 + k * 74 + i * 31 % 60, 18, 4, RGB(0x4f8c58));
  }
  rect(0, 360, W, 106, RGB(0x5b9a5c));
  drawThumb(123, C, 452, 96, 88, 3);
  for (const MgFruit &f : mgSlice.f)
    if (f.on) {
      int x = (int)f.x, y = (int)f.y;
      if (f.kind == 4) {
        drawThumb(100, x, y + 26, 52, 52, 3);
        ring(x, y, 31, 3, now / 120 & 1 ? UI_BAR_BAD : GOLD);
      } else if (!f.cut)
        icon(berryPic(f.kind), x - 24, y - 24, 3);
      else {
        int d = (int)(f.t / 9);
        halfIcon(berryPic(f.kind), x - 24 - d, y - 24 + d / 3, 3, false);
        halfIcon(berryPic(f.kind), x - 24 + d, y - 24, 3, true);
      }
    }
  for (int i = 1; i < mgSlice.n; i++) {
    int age = now - mgSlice.tt[i];
    if (age > 170) continue;
    int r = max(1, 6 - age / 30);
    float ax = mgSlice.tx[i - 1], ay = mgSlice.ty[i - 1], dx = mgSlice.tx[i] - ax, dy = mgSlice.ty[i] - ay;
    int n = (int)(hypotf(dx, dy) / 5) + 1;
    for (int k = 0; k <= n; k++) circ((int)(ax + dx * k / n), (int)(ay + dy * k / n), r, UI_WHITE);
  }
  if (mgSlice.boom > 0) {
    int r = (420 - mgSlice.boom) / 3 + 20;
    ring(C, 240, r * 2, 8, ORANGE);
  }
  cnum(mg.score, 30, 4, UI_INK);
  hearts(mg.lives, 78);
  bar(96, (float)mg.left / SLC_MS);
  if (mg.left > SLC_MS - 4000) ctext(mgT(MT_SLICE_HOW), 200, 2, UI_INK);
  drawBits();
  drawWord(150);
}

// ---------- Butterfree flight ----------

MgFlyState mgFly;
static void flyStart() {
  memset(&mgFly, 0, sizeof mgFly);
  mgFresh(3, 1);
  mgFly.y = 230;
  mgFly.next = 520;
  mgFly.flap = 999;
}
static float flySpeed() {
  return min(0.29f, 0.135f + mg.score * 0.0014f);
}
static void flyStep(int dt) {
  stepShow(dt);
  mgFly.flap += dt;
  if (!mgFly.go) return;
  if (mgFly.safe > 0) mgFly.safe -= dt;
  mgFly.v += 0.00125f * dt;
  mgFly.y += mgFly.v * dt;
  if (mgFly.y < 124) {
    mgFly.y = 124;
    mgFly.v = max(mgFly.v, 0.0f);
  }
  float mv = flySpeed() * dt;
  mgFly.dist += mv;
  mgFly.next -= mv;
  if (mgFly.next < 520)
    for (MgGate &g : mgFly.g)
      if (!g.on) {
        g = MgGate();
        g.on = true;
        g.x = mgFly.next;
        g.gap = max(106, 164 - (int)mg.score * 2 / 3);
        g.y = 205 + random(130);
        g.berry = random(3) == 0;
        mgFly.next += 205 + random(40);
        break;
      }
  bool bump = mgFly.y > 404;
  for (MgGate &g : mgFly.g)
    if (g.on) {
      g.x -= mv;
      float d = g.x - 150;
      if (fabsf(d) < 38 && fabsf(mgFly.y - g.y) > g.gap / 2 - 15) bump = true;
      if (g.berry && !g.ate && fabsf(d) < 26 && fabsf(mgFly.y - g.y) < 34) {
        g.ate = true;
        mg.score++;
        pop(170, (int)mgFly.y - 40, 1);
        sfxPlay(SFX_EAT);
      }
      if (!g.done && d < -38) {
        g.done = true;
        mg.score++;
        sfxPlay(SFX_TAP);
      }
      if (g.x < -50) g.on = false;
    }
  if (bump && mgFly.safe <= 0) {
    mgFly.safe = 1700;
    mgFly.v = -0.3f;
    say(mgT(MT_OUCH), UI_BAR_BAD);
    burst(150, (int)mgFly.y, 8, UI_WHITE, RGB(0xb8a0e0));
    loseLife();
  }
  if (mgFly.y > 404) {
    mgFly.y = 404;
    mgFly.v = -0.36f;
  }
}
static void flyTouch(const TouchEv &e) {
  if (landed(e)) {
    mgFly.go = true;
    mgFly.v = -0.36f;
    mgFly.flap = 0;
    sfxPlay(SFX_JUMP);
  }
}
static void trunk(int x, int top, int bot, bool down) {
  rect(x - 24, top, 48, bot - top, RGB(0x7a5638));
  rect(x - 18, top, 8, bot - top, RGB(0x9b7350));
  rect(x + 14, top, 5, bot - top, RGB(0x5c3f28));
  int y = down ? bot : top;
  for (int i = -1; i < 2; i++) {
    circ(x + i * 20, y + (down ? -6 : 6), 17, RGB(0x3f8f58));
    circ(x + i * 20 - 4, y + (down ? -10 : 2), 10, RGB(0x5bb070));
  }
}
static void flyDraw(uint32_t now) {
  int day = mg.score / 25 % 3;
  static const uint16_t T[3] = { DAY_TOP, RGB(0x6a4f9c), RGB(0x101a3c) },
                        B[3] = { RGB(0xe8f4d0), RGB(0xffb27a), RGB(0x3c5a8c) };
  sky(T[day], B[day], 420);
  int o = (int)(mgFly.dist * 0.4f);
  for (int i = 0; i < 7; i++) {
    int x = i * 90 - o % 90;
    circ(x, 420, 62, mix(RGB(0x8fc99a), B[day], 0.35f));
  }
  for (const MgGate &g : mgFly.g)
    if (g.on) {
      int x = (int)g.x;
      trunk(x, 0, g.y - g.gap / 2, true);
      trunk(x, g.y + g.gap / 2, 424, false);
      if (g.berry && !g.ate) icon(SPR_ICON_BERRY_B, x - 16, g.y - 16, 2);
    }
  rect(0, 420, W, 46, GRASS);
  rect(0, 420, W, 4, RGB(0x5b9a5c));
  int q = (int)mgFly.dist % 48;
  for (int i = 0; i < 11; i++) rect(i * 48 - q, 434, 14, 4, RGB(0x5b9a5c));
  if (mgFly.safe <= 0 || now / 90 & 1) {
    int s = mgFly.flap < 160 ? -5 : 0;
    drawThumb(12, 150, (int)mgFly.y + 30 + s, 62, 58 + (now / 110 & 1) * 6, 2);
  }
  uint16_t ink = day ? UI_WHITE : UI_INK;
  cnum(mg.score, 30, 4, ink);
  hearts(mg.lives, 78);
  if (!mgFly.go) {
    outlined(mgT(MT_FLY_HOW), 200, 3, UI_WHITE, 262);
  }
  drawBits();
  drawPops(ink);
  drawWord(130);
}

// ---------- find the Ditto ----------
#define DIT_MS 60000
MgDittoState mgDitto;
// A picture from the card, turned round or tinted: what Ditto gets wrong.
static bool oddThumb(int16_t dex, int cx, int ground, int maxS, bool flip, float tint, float squash = 1) {
  const uint8_t *b = thumbs.get(dex);
  if (!b || !b[0] || !b[1]) return false;
  int w = b[0], h = b[1], x0 = w, x1 = -1, y0 = h, y1 = -1;
  const uint8_t *pal = b + 3, *d = pal + b[2] * 2;
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++)
      if (d[j * w + i] != 0xFF) {
        x0 = min(x0, i);
        x1 = max(x1, i);
        y0 = min(y0, j);
        y1 = j;
      }
  if (x1 < 0) return false;
  int fw = x1 - x0 + 1, fh = y1 - y0 + 1, z = clampi(min(maxS * 2 / fw, maxS * 2 / fh), 1, 8);
  float zy = z * squash;
  for (int j = 0; j < fh; j++) {
    int t = ground - (int)((fh - j) * zy / 2), u = ground - (int)((fh - j - 1) * zy / 2);
    for (int i = 0; i < fw; i++) {
      uint8_t c = d[(y0 + j) * w + (flip ? x1 - i : x0 + i)];
      if (c == 0xFF) continue;
      uint16_t p = pal[c * 2] | pal[c * 2 + 1] << 8;
      if (tint > 0 && p > 0x2104) p = mix(p, RGB(0xc77ee0), tint);
      int l = i * z / 2;
      rect(cx - fw * z / 4 + l, t, (i + 1) * z / 2 - l, u - t, p);
    }
  }
  return true;
}
static float lopsided(int16_t dex) { // how much of it changes when it is turned round
  const uint8_t *b = thumbs.get(dex);
  if (!b || !b[0]) return 0;
  int w = b[0], h = b[1], x0 = w, x1 = -1, all = 0, odd = 0;
  const uint8_t *d = b + 3 + b[2] * 2;
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++)
      if (d[j * w + i] != 0xFF) {
        x0 = min(x0, i);
        x1 = max(x1, i);
      }
  for (int j = 0; j < h; j++)
    for (int i = x0; i <= x1; i++) {
      bool a = d[j * w + i] != 0xFF, c = d[j * w + x0 + x1 - i] != 0xFF;
      all += a;
      odd += a != c;
    }
  return all ? (float)odd / all : 0;
}
void mgDittoAt(int i, int &x, int &y) {
  int c = mgDitto.cols, rows = (mgDitto.n + c - 1) / c, s = c >= 4 ? 80 : c == 3 ? 100 : 124;
  x = C - (c - 1) * s / 2 + i % c * s;
  y = 264 - (rows - 1) * s / 2 + i / c * s;
}
static void dittoDeal() {
  static const uint8_t N[6] = { 4, 6, 9, 9, 16, 16 }, K[6] = { 2, 3, 3, 3, 4, 4 };
  int l = min(mgDitto.level, 5);
  mgDitto.n = N[l];
  mgDitto.cols = K[l];
  mgDitto.who = random(mgDitto.n);
  mgDitto.flip = mgDitto.level > 1 && random(2);
  mgDitto.tint = mgDitto.flip ? 0 : fmaxf(0.16f, 0.5f - mgDitto.level * 0.045f);
  for (int k = 0; k < 60; k++) {
    mgDitto.dex = 1 + random(150);
    if (mgDitto.dex == 132 || (!mgDitto.flip && mgDitto.level > 2 ? false : false)) continue;
    if (!mgDitto.flip || lopsided(mgDitto.dex) > 0.3f) break;
  }
  mgDitto.st = 0;
  mgDitto.t = 0;
  mgDitto.bad = -1;
}
static void ditStart() {
  memset(&mgDitto, 0, sizeof mgDitto);
  mgFresh(3, DIT_MS);
  dittoDeal();
}
static void ditStep(int dt) {
  stepShow(dt);
  mgDitto.t += dt;
  if (mgDitto.badMs > 0) mgDitto.badMs -= dt;
  if (mgDitto.st) {
    if (mgDitto.t > 1100) {
      mgDitto.level++;
      dittoDeal();
    }
    return;
  }
  ticked(dt);
}
static void ditTouch(const TouchEv &e) {
  if (!landed(e) || mgDitto.st || mgDitto.t < 250) return;
  int s = mgDitto.cols >= 4 ? 40 : 50;
  for (int i = 0; i < mgDitto.n; i++) {
    int x, y;
    mgDittoAt(i, x, y);
    if (abs(e.x - x) > s || abs(e.y - y) > s) continue;
    if (i == mgDitto.who) {
      int p = mgDitto.t < 2500 ? 3 : 2;
      mg.score += p;
      mgDitto.st = 1;
      mgDitto.t = 0;
      sayPts(mgT(p == 3 ? MT_DITTO_QUICK : MT_DITTO_FOUND), p);
      burst(x, y, 10, RGB(0xc77ee0), UI_WHITE);
      sfxPlay(SFX_MEDAL);
    } else {
      mgDitto.bad = i;
      mgDitto.badMs = 500;
      say(mgT(MT_DITTO_NO), UI_WHITE);
      loseLife();
    }
    return;
  }
}
static void ditDraw(uint32_t now) {
  sky(RGB(0x6f86b8), RGB(0xb9c8e6), W);
  int s = mgDitto.cols >= 4 ? 34 : mgDitto.cols == 3 ? 43 : 54;
  for (int i = 0; i < mgDitto.n; i++) {
    int x, y;
    mgDittoAt(i, x, y);
    bool it = i == mgDitto.who, bad = i == mgDitto.bad && mgDitto.badMs > 0;
    gfx->fillRoundRect(x - s, y - s, 2 * s, 2 * s, 12,
                       bad                ? UI_BAR_BAD
                       : it && mgDitto.st ? GOLD
                                          : UI_BG_DAY);
    gfx->drawRoundRect(x - s, y - s, 2 * s, 2 * s, 12, UI_INK);
    float br = 1 + sinf(now / 260.0f + i) * 0.03f;
    int ph = (int)((mgDitto.t + 1500) % 4200);
    if (it && mgDitto.st && mgDitto.t > 180)
      drawThumb(132, x, y + s - 6, 2 * s - 14, 2 * s - 14, 3);
    else {
      if (it && !mgDitto.st && ph < 260) br -= sinf(ph / 260.0f * 3.14f) * 0.16f;
      oddThumb(mgDitto.dex, x, y + s - 6, 2 * s - 14, it && mgDitto.flip, it ? mgDitto.tint : 0, br);
    } // now and then it sags a little
  }
  cnum(mg.score, 22, 4, UI_WHITE);
  hearts(mg.lives, 64);
  bar(80, (float)mg.left / DIT_MS);
  if (mgDitto.level < 2 && !mgDitto.st) ctext(mgT(MT_DITTO_HOW), 412, 2, UI_INK);
  drawBits();
  drawWord(414);
}

// ---------- shell shuffle ----------
MgShellState mgShell;
float mgShellX(int s) {
  return C + (s - (mgShell.n - 1) / 2.0f) * (mgShell.n == 4 ? 96 : 118);
}
static void shellDeal() {
  mgShell.n = mgShell.level < 5 ? 3 : 4;
  for (int i = 0; i < 4; i++) mgShell.slot[i] = i;
  mgShell.ball = random(mgShell.n);
  mgShell.swaps = min(14, 3 + mgShell.level);
  mgShell.one = max(190, 520 - mgShell.level * 38);
  mgShell.st = SH_SHOW;
  mgShell.t = 0;
  mgShell.pick = -1;
  mgShell.a = -1;
}
static void shlStart() {
  memset(&mgShell, 0, sizeof mgShell);
  mgFresh(3, 1);
  shellDeal();
}
static void nextSwap() {
  mgShell.a = random(mgShell.n);
  do mgShell.b = random(mgShell.n);
  while (mgShell.b == mgShell.a);
  mgShell.t = 0;
  sfxPlay(SFX_TAP);
}
static void shlStep(int dt) {
  stepShow(dt);
  mgShell.t += dt;
  if (mgShell.st == SH_SHOW && mgShell.t > 1700) {
    mgShell.st = SH_MIX;
    nextSwap();
  } else if (mgShell.st == SH_MIX && mgShell.t >= mgShell.one) {
    uint8_t q = mgShell.slot[mgShell.a];
    mgShell.slot[mgShell.a] = mgShell.slot[mgShell.b];
    mgShell.slot[mgShell.b] = q;
    if (--mgShell.swaps > 0)
      nextSwap();
    else {
      mgShell.a = -1;
      mgShell.st = SH_PICK;
      mgShell.t = 0;
    }
  } else if (mgShell.st == SH_OPEN && mgShell.t > 1700 && !mg.over) {
    if (mgShell.pick == mgShell.ball) mgShell.level++;
    shellDeal();
  }
}
static void shellAt(int i, float &x, float &y) {
  x = mgShellX(mgShell.slot[i]);
  y = 300;
  if (mgShell.st != SH_MIX || (i != mgShell.a && i != mgShell.b)) return;
  float k = clampf((float)mgShell.t / mgShell.one, 0, 1);
  k = k * k * (3 - 2 * k);
  int o = i == mgShell.a ? mgShell.b : mgShell.a;
  float x2 = mgShellX(mgShell.slot[o]);
  x += (x2 - x) * k;
  y += sinf(k * 3.14f) * (i == mgShell.a ? 46 : -46);
}
static void shlTouch(const TouchEv &e) {
  if (!landed(e) || mgShell.st != SH_PICK) return;
  for (int i = 0; i < mgShell.n; i++)
    if (fabsf(e.x - mgShellX(mgShell.slot[i])) < 48 && abs(e.y - 290) < 80) {
      mgShell.pick = i;
      mgShell.st = SH_OPEN;
      mgShell.t = 0;
      if (i == mgShell.ball) {
        int p = 2 + (mgShell.n == 4);
        mg.score += p;
        sayPts(mgT(MT_SHELL_YES), p);
        burst(e.x, 300, 10, GOLD, UI_WHITE);
        sfxPlay(SFX_MEDAL);
      } else {
        say(mgT(MT_SHELL_NO), UI_BAR_BAD);
        loseLife();
      }
      return;
    }
}
static void shlDraw(uint32_t now) {
  sky(RGB(0x5fb4dc), RGB(0xbfe6ee), 220);
  rect(0, 196, W, 30, RGB(0x3f8fc0));
  for (int i = 0; i < 10; i++) rect((i * 60 + now / 40) % 520 - 40, 204 + i % 3 * 7, 30, 3, UI_WHITE);
  rect(0, 224, W, 242, RGB(0xf0dcae));
  rect(0, 224, W, 6, UI_WHITE);
  for (int i = 0; i < 26; i++) rect(i * 83 % W, 240 + i * 47 % 210, 4, 3, RGB(0xd8bf88));
  int ord[4] = { 0, 1, 2, 3 };
  float X[4], Y[4];
  for (int i = 0; i < mgShell.n; i++) shellAt(i, X[i], Y[i]);
  for (int i = 0; i < mgShell.n; i++)
    for (int j = i + 1; j < mgShell.n; j++)
      if (Y[ord[j]] < Y[ord[i]]) {
        int q = ord[i];
        ord[i] = ord[j];
        ord[j] = q;
      }
  for (int q = 0; q < mgShell.n; q++) {
    int i = ord[q], x = (int)X[i], y = (int)Y[i], up = 0;
    if (mgShell.st == SH_SHOW) {
      if (i == mgShell.ball) up = mgShell.t < 1200 ? 64 : max(0, 64 - (int)(mgShell.t - 1200) / 4);
    } else if (mgShell.st == SH_OPEN && (i == mgShell.pick || (mgShell.t > 500 && i == mgShell.ball)))
      up = min(64, (int)(i == mgShell.pick ? mgShell.t : mgShell.t - 500) / 3);
    for (int k = 0; k < 6; k++) rect(x - 34 + k * 2, y + 36 + k, 68 - k * 4, 1, RGB(0xc9b07a));
    if (i == mgShell.ball && up > 6) ballPic(x, y + 18, 19);
    drawThumb(90, x, y + 40 - up, 84, 76, 3);
  }
  char b[24];
  snprintf(b, sizeof b, mgT(MT_ROUND_N), mgShell.level + 1);
  ctext(b, 398, 2, UI_INK);
  ctext(mgShell.st == SH_SHOW   ? mgT(MT_SHELL_WATCH)
        : mgShell.st == SH_MIX  ? "..."
        : mgShell.st == SH_PICK ? mgT(MT_SHELL_WHERE)
                                : "",
        420 - 48, 2, UI_INK);
  cnum(mg.score, 30, 4, UI_INK);
  hearts(mg.lives, 78);
  drawBits();
  drawWord(132);
}

// ---------- Rotom's wires ----------
#define WIR_MS 90000
MgWireState mgWire;
static const int8_t DX[4] = { 0, 1, 0, -1 }, DY[4] = { -1, 0, 1, 0 };
int mgWireCell() {
  return mgWire.n == 3 ? 82 : mgWire.n == 4 ? 66 : 56;
}
void mgWireFlow() {
  memset(mgWire.lit, 0, sizeof mgWire.lit);
  mgWire.on = 0;
  uint8_t q[25];
  int a = 0, b = 0;
  int s = mgWire.src * 5;
  mgWire.lit[mgWire.src][0] = true;
  q[b++] = s;
  while (a < b) {
    int c = q[a++], x = c % 5, y = c / 5;
    mgWire.on++;
    for (int d = 0; d < 4; d++) {
      int X = x + DX[d], Y = y + DY[d];
      if (X < 0 || Y < 0 || X >= mgWire.n || Y >= mgWire.n || mgWire.lit[Y][X]) continue;
      if (mgWire.w[y][x] >> d & 1 && mgWire.w[Y][X] >> ((d + 2) & 3) & 1) {
        mgWire.lit[Y][X] = true;
        q[b++] = Y * 5 + X;
      }
    }
  }
}
uint8_t mgWireSpin(uint8_t v) {
  return (v << 1 | v >> 3) & 15;
}
static void wireDeal() {
  mgWire.n = mgWire.level < 2 ? 3 : mgWire.level < 5 ? 4 : 5;
  int n = mgWire.n;
  memset(mgWire.w, 0, sizeof mgWire.w);
  memset(mgWire.turn, 0, sizeof mgWire.turn);
  bool in[5][5] = {};
  mgWire.src = n / 2;
  in[mgWire.src][0] = true;
  for (int c = 1; c < n * n;) {
    int x = random(n), y = random(n), d = random(4), X = x + DX[d], Y = y + DY[d];
    if (!in[y][x] || X < 0 || Y < 0 || X >= n || Y >= n || in[Y][X]) continue;
    int k = 0;
    for (int i = 0; i < 4; i++) k += mgWire.w[y][x] >> i & 1;
    if (k > 2) continue;
    mgWire.w[y][x] |= 1 << d;
    mgWire.w[Y][X] |= 1 << ((d + 2) & 3);
    in[Y][X] = true;
    c++;
  }
  do {
    for (int y = 0; y < n; y++)
      for (int x = 0; x < n; x++)
        for (int k = random(4); k > 0; k--) mgWire.w[y][x] = mgWireSpin(mgWire.w[y][x]);
    mgWireFlow();
  } while (mgWire.on > n * n / 2);
  mgWire.st = 0;
  mgWire.t = 0;
}
static void wirStart() {
  memset(&mgWire, 0, sizeof mgWire);
  mgFresh(0, WIR_MS);
  wireDeal();
}
static void wirStep(int dt) {
  stepShow(dt);
  mgWire.t += dt;
  for (auto &r : mgWire.turn)
    for (int16_t &v : r)
      if (v > 0) v = max(0, v - dt);
  if (mgWire.st) {
    if (mgWire.t > 1300) {
      mgWire.level++;
      wireDeal();
    }
    return;
  }
  ticked(dt);
}
static void wirTouch(const TouchEv &e) {
  if (!landed(e) || mgWire.st) return;
  int s = mgWireCell(), x0 = C - mgWire.n * s / 2, y0 = 262 - mgWire.n * s / 2;
  if (e.x < x0 || e.y < y0) return;
  int x = (e.x - x0) / s, y = (e.y - y0) / s;
  if (x >= mgWire.n || y >= mgWire.n) return;
  mgWire.w[y][x] = mgWireSpin(mgWire.w[y][x]);
  mgWire.turn[y][x] = 110;
  sfxPlay(SFX_TAP);
  mgWireFlow();
  if (mgWire.on == mgWire.n * mgWire.n) {
    static const uint8_t P[3] = { 3, 5, 8 };
    mg.score += P[mgWire.n - 3];
    sayPts(mgT(MT_WIRE_ON), P[mgWire.n - 3]);
    mgWire.st = 1;
    mgWire.t = 0;
    sfxPlay(SFX_LEVEL);
    burst(C, 262, 24, GOLD, UI_WHITE);
  }
}
static void limb(int x, int y, float a, int l, int r, uint16_t c) {
  for (int k = 0; k <= l; k += 4) circ(x + (int)(sinf(a) * k), y - (int)(cosf(a) * k), r, c);
}
static void wirDraw(uint32_t now) {
  sky(RGB(0x2a2440), RGB(0x453a62), W);
  int s = mgWireCell(), n = mgWire.n, x0 = C - n * s / 2, y0 = 262 - n * s / 2;
  gfx->fillRoundRect(x0 - 8, y0 - 8, n * s + 16, n * s + 16, 14, RGB(0x1b1730));
  rect(x0 - 26, y0 + mgWire.src * s + s / 2 - 4, 30, 8, GOLD);
  drawThumb(479, x0 - 38, y0 + mgWire.src * s + s / 2 + 26 + (int)(sinf(now / 200.0f) * 3), 56, 54, 2);
  for (int y = 0; y < n; y++)
    for (int x = 0; x < n; x++) {
      int X = x0 + x * s + s / 2, Y = y0 + y * s + s / 2, h = s / 2;
      bool l = mgWire.lit[y][x];
      uint16_t c = l ? (now / 100 + x + y) % 7 ? GOLD : UI_WHITE : RGB(0x7a7498);
      gfx->fillRoundRect(X - h + 2, Y - h + 2, s - 4, s - 4, 8, l ? RGB(0x4b4270) : RGB(0x332c50));
      float a = -mgWire.turn[y][x] / 110.0f * 1.571f;
      int k = 0;
      for (int d = 0; d < 4; d++)
        if (mgWire.w[y][x] >> d & 1) {
          limb(X, Y, a + d * 1.5708f, h - 5, s > 60 ? 5 : 4, c);
          k++;
        }
      if (k == 1) {
        circ(X, Y, s / 5, INKBLACK);
        circ(X, Y, s / 5 - 2, l ? UI_WHITE : RGB(0x5d5780));
        if (l) ring(X, Y, s / 5 + 3, 2, GOLD);
      } // a lamp at every end
    }
  cnum(mg.score, 30, 4, UI_WHITE);
  bar(74, (float)mg.left / WIR_MS);
  char b[28];
  snprintf(b, sizeof b, mgT(MT_WIRE_LIT), mgWire.on, n * n);
  ctext(b, 418, 2, UI_WHITE);
  if (mg.left > WIR_MS - 5000) ctext(mgT(MT_WIRE_HOW), 92, 2, GOLD);
  drawBits();
  drawWord(250);
}
extern const MgGame TOU_SLICE = { slcStart, slcStep, slcDraw, slcTouch },
                    TOU_FLY = { flyStart, flyStep, flyDraw, flyTouch },
                    TOU_DITTO = { ditStart, ditStep, ditDraw, ditTouch },
                    TOU_SHELL = { shlStart, shlStep, shlDraw, shlTouch },
                    TOU_WIRE = { wirStart, wirStep, wirDraw, wirTouch };
const char *const IC_SLICE[16] = {
  "................", ".............ww.", "............ww..", "...GG......ww...",
  ".....G....ww....", "...RRRR..ww.....", "..RrrrR.ww......", ".RrwrrRww.rR....",
  ".RrrrRww.rrrR...", ".RrrRww.rrrrR...", ".RRRww.rrrrrR...", "...ww.RrrrrR....",
  "..ww...RRRR.....", ".ww.............", "................", "................",
};
const char *const IC_FLY[16] = {
  "................", ".kkkk......kkkk.", "kwwwwk.kk.kwwwwk", "kwwkwwkkkkwwkwwk",
  "kwwwwwkbbkwwwwwk", ".kwwwkbbbbkwwwk.", "..kkkkRbbRkkkk..", ".kwwwkbbbbkwwwk.",
  ".kwwk.kbbk.kwwk.", "..kk..kbbk..kk..", ".......kk.......", "................",
  "................", "................", "................", "................",
};
const char *const IC_DITTO[16] = {
  "................", "................", "....kkk..kkk....", "...kpppkkpppk...",
  "..kpppppppppppk.", ".kppppppppppppk.", ".kppkppppkppppk.", ".kppppppppppppk.",
  "..kppkkkkppppk..", ".kpppppppppppppk", ".kpppppppppppppk", "kppppppppppppppk",
  "kkkppppkkppppkkk", "...kkkk..kkkk...", "................", "................",
};
const char *const IC_SHELL[16] = {
  "................", ".....kkkkkk.....", "...kkbNbbNbkk...", "..kbbNbbbbNbbk..",
  ".kbNbbNbbNbbNbk.", ".kbNbbNbbNbbNbk.", ".kbbNbNbbNbNbbk.", "..kbbNNbbNNbbk..",
  "...kkkkkkkkkk...", ".....kRRRRk.....", "....kRRwRRRk....", "....kkkwwkkk....",
  "....kwwwwwwk....", ".....kkkkkk.....", "................", "................",
};
const char *const IC_WIRE[16] = {
  "................", ".....YY.........", ".....YY.........", ".....YY.........",
  ".....YYYYYYY....", "......YYYYYY....", "..........YY....", "...kkkk...YY....",
  "..kfffffk.YY....", ".kffwwffk.YY....", ".kfwwfffkYYY....", ".kffffffkYY.....",
  "..kffffk........", "...kSSk.........", "...kSSk.........", "................",
};
