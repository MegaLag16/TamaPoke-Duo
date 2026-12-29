#include "minigames.h"
#include "mgkit.h"
#include "mgstate.h"
#include "mgtext.h"
#include "mic.h"
#include "pin_config.h"
#include <Arduino.h>
#include <Preferences.h>
#include "audio.h"
#include "dex.h"
#include "i18n.h"
#include "pet.h"
#include "species.h"

// The first six mini games, as approved from the mockups, and what all
// thirteen share: the picker, the tilt set-up, the results.
//
// Three rules hold for every one:
//  - Things move by elapsed time, never by frame, in steps of STEP_MS at most, so
//    a slow frame makes the picture jump but never changes who wins.
//  - Drawing goes straight into the canvas's memory, in rows. The library's circles
//    go down in columns, which is the slow direction for PSRAM.
//  - A background that is worked out pixel by pixel is worked out ONCE, into `bg`.

extern UiCanvas *gfx;
extern Pet pet;
extern PmdMon pmd;
extern bool trainOpen;
extern bool gNight;
const char *const *petFlashSprite();   // the sketch: a built-in sprite, or nullptr

using namespace mk;

MgCommon mg = {};
MgPattern mgPat;
MgBerry mgBer;
MgWho mgWho;
MgRhythm mgRhy;
MgMaze mgMaz;
MgRun mgRun;
Tilt mgTilt;
MgSteer mgSteer;

static const int STEP_MS = 16;
static uint16_t *bg = nullptr;         // a prepared background, only while in use
static PmdMon whoMon;                  // the creature being guessed

// ---------- icons ----------
static const char *const IC_FIRE[16] = {
  ".......r........",
  "......rr........",
  "......rrr.......",
  ".....rrrr..r....",
  "....rrrrr.rr....",
  "...rrrorrrrr....",
  "...rroorrorrr...",
  "..rrrooroorrr...",
  "..rroooooorrr...",
  "..rroofffoorr...",
  "..rroffffoorr...",
  "...rrffffoor....",
  "....rrfffrr.....",
  "......rrr.......",
  "................",
  "................",
};
static const char *const IC_DROP[16] = {
  ".......b........",
  ".......b........",
  "......bbb.......",
  "......bbb.......",
  ".....bbbbb......",
  "....bbbbbbb.....",
  "....bwbbbbb.....",
  "...bbwbbbbbb....",
  "...bwbbbbbbb....",
  "...bwbbbbbbb....",
  "...bbwbbbbbb....",
  "....bbbbbbb.....",
  ".....bbbbb......",
  "................",
  "................",
  "................",
};
static const char *const IC_LEAF[16] = {
  "..........ggg...",
  ".......gggggg...",
  ".....ggggggGg...",
  "....gggggGGgg...",
  "...ggggGGgggg...",
  "...gggGggggg....",
  "..ggGGggggg.....",
  "..gGgggggg......",
  "..Ggggggg.......",
  ".GG.ggg.........",
  ".G..............",
  "G...............",
  "................",
  "................",
  "................",
  "................",
};
static const char *const IC_BOLT[16] = {
  ".......fff......",
  "......fff.......",
  ".....fff........",
  "....ffff........",
  "...ffffffff.....",
  "......ffff......",
  ".....ffff.......",
  "....ffff........",
  "....fff.........",
  "...fff..........",
  "...ff...........",
  "...f............",
  "................",
  "................",
  "................",
  "................",
};
static const char *const IC_PADS[16] = {
  "................",
  ".rrrrrr.bbbbbb..",
  ".rrrrrr.bbbbbb..",
  ".rrrrrr.bbbbbb..",
  ".rrrrrr.bbbbbb..",
  ".rrrrr...bbbbb..",
  ".rrrr.....bbbb..",
  "................",
  ".gggg.....ffff..",
  ".ggggg...fffff..",
  ".gggggg.ffffff..",
  ".gggggg.ffffff..",
  ".gggggg.ffffff..",
  ".gggggg.ffffff..",
  "................",
  "................",
};
static const char *const IC_WHO[16] = {
  "................",
  ".....kkkkkk.....",
  "....kkkkkkkk....",
  "...kkk....kkk...",
  "...kkk....kkk...",
  "..........kkk...",
  ".........kkk....",
  ".......kkkk.....",
  "......kkkk......",
  "......kkk.......",
  "......kkk.......",
  "................",
  "......kkk.......",
  "......kkk.......",
  "................",
  "................",
};
static const char *const IC_NOTE[16] = {
  "......NNNNNNN...",
  "......NNNNNNN...",
  "......N.....N...",
  "......N.....N...",
  "......N.....N...",
  "......N.....N...",
  "......N.....N...",
  "......N.....N...",
  "...NNNN..NNNN...",
  "..NNNNN.NNNNN...",
  "..NNNNN.NNNNN...",
  "..NNNN..NNNN....",
  "................",
  "................",
  "................",
  "................",
};
static const char *const IC_MAZE[16] = {
  "NNNNNNNNNNNNNN..",
  "N............N..",
  "N.NNNNNNNNNN.N..",
  "N.N........N.N..",
  "N.N.NNNNNN.N.N..",
  "N.N.N....N.N.N..",
  "N.N.N.rr.N.N.N..",
  "N.N.N.ww.N.N.N..",
  "N.N.N....N...N..",
  "N.N.NNNN.NNNNN..",
  "N.N..........N..",
  "N.NNNNNNNNNN.N..",
  "N............N..",
  "NNNN.NNNNNNNNN..",
  "................",
  "................",
};
static const char *const IC_HURDLE[16] = {
  "................",
  "................",
  ".rrrrwwwwrrrrr..",
  ".rrrrwwwwrrrrr..",
  ".rrrrwwwwrrrrr..",
  "...k........k...",
  "...k........k...",
  "...k........k...",
  "...k........k...",
  "...k........k...",
  "...k........k...",
  "...k........k...",
  ".kkkkk....kkkkk.",
  "................",
  "................",
  "................",
};

namespace mk {
// ---------- drawing ----------
uint16_t *fb = nullptr;

uint16_t mix(uint16_t a, uint16_t b, float t) {
  int r = (a >> 11) + (int)(((b >> 11) - (a >> 11)) * t);
  int g = (a >> 5 & 63) + (int)(((b >> 5 & 63) - (a >> 5 & 63)) * t);
  int l = (a & 31) + (int)(((b & 31) - (a & 31)) * t);
  return (uint16_t)(r << 11 | g << 5 | l);
}
int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

void rect(int x, int y, int w, int h, uint16_t c) {
  int x1 = x + w, y1 = y + h;
  if (x < 0) x = 0;
  if (y < 0) y = 0;
  if (x1 > W) x1 = W;
  if (y1 > W) y1 = W;
  if (x1 <= x) return;
  for (; y < y1; y++) {
    uint16_t *p = fb + y * W + x, *e = fb + y * W + x1;
    while (p < e) *p++ = c;
  }
}
void circ(int cx, int cy, int r, uint16_t c) {
  for (int j = -r; j <= r; j++) {
    int k = (int)sqrtf((float)(r * r + r - j * j));
    rect(cx - k, cy + j, 2 * k + 1, 1, c);
  }
}
void ring(int cx, int cy, int r, int t, uint16_t c) {
  int i = r - t;
  for (int j = -r; j <= r; j++) {
    int k = (int)sqrtf((float)(r * r + r - j * j));
    if (i <= 0 || abs(j) > i) { rect(cx - k, cy + j, 2 * k + 1, 1, c); continue; }
    int m = (int)sqrtf((float)(i * i + i - j * j));
    rect(cx - k, cy + j, k - m, 1, c);
    rect(cx + m + 1, cy + j, k - m, 1, c);
  }
}
void sky(uint16_t top, uint16_t bot, int h) {
  for (int y = 0; y < h; y += 8) rect(0, y, W, y + 8 > h ? h - y : 8, mix(top, bot, (float)y / h));
}
void icon(const char *const *m, int x, int y, int z, bool rotten) {
  for (int j = 0; j < 16; j++)
    for (int i = 0; i < 16; i++) {
      char ch = m[j][i];
      if (ch == '.') continue;
      if (rotten) {            // the red berry, gone grey, with spots
        ch = ch == 'r' ? 'S' : ch == 'R' ? 'N' : ch == 'w' ? 's' : ch;
        if ((j == 7 && (i == 5 || i == 9)) || (j == 8 && (i == 6 || i == 8)) ||
            (j == 9 && (i == 5 || i == 9))) ch = 'k';
      }
      rect(x + i * z, y + j * z, z, z, spriteColor(ch));
    }
}
void ctext(const char *s, int y, int z, uint16_t c, int cx) {
  gfx->setTextColor(c);
  gfx->setTextSize(z);
  gfx->setCursor(cx - (int)strlen(s) * 3 * z, y);
  gfx->print(s);
}
void cnum(unsigned n, int y, int z, uint16_t c, int cx) {
  char b[12];
  snprintf(b, sizeof(b), "%u", n);
  ctext(b, y, z, c, cx);
}
void bar(int y, float frac, int w) {
  NoPress no(gfx);
  gfx->fillRoundRect(C - w / 2, y, w, 10, 4, UI_TRACK);
  int f = (int)(w * clampf(frac, 0, 1));
  if (f > 8) gfx->fillRoundRect(C - w / 2, y, f, 10, 4, frac < 0.25f ? UI_BAR_WARN : UI_BAR_OK);
}
void hearts(int n, int y) {
  for (int i = 0; i < 3; i++)
    if (i < n) circ(205 + i * 28, y, 6, UI_BAR_BAD);
    else ring(205 + i * 28, y, 6, 1, UI_TRACK);
}
void button(const char *s, int x, int y, int w, int h, uint16_t fill) {
  gfx->fillRoundRect(x, y, w, h, 14, fill);
  gfx->drawRoundRect(x, y, w, h, 14, UI_INK);
  ctext(s, y + h / 2 - 7, 2, UI_INK, x + w / 2);
}
bool inBox(int x, int y, int bx, int by, int w, int h) {
  return x >= bx && x < bx + w && y >= by && y < by + h;
}

// ---------- creatures ----------
// The box a creature really fills in its first idle frame. Canvases carry a lot of
// empty margin and very different amounts of it, so sizing by the canvas would make
// some creatures tiny.
Fit petFit, whoFit;

void measure(PmdMon &m, Fit &f) {
  if (f.of == m.blob) return;
  f = Fit();
  f.of = m.blob;
  if (!m.has(PMD_IDLE)) return;
  const PmdAct &a = m.acts[PMD_IDLE];
  int x0 = a.w, x1 = -1, y0 = a.h, y1 = -1;
  for (int j = 0; j < a.h; j++)
    for (int i = 0; i < a.w; i++)
      if (a.data[j * a.w + i] != 0xFF) {
        if (i < x0) x0 = i;
        if (i > x1) x1 = i;
        if (j < y0) y0 = j;
        if (j > y1) y1 = j;
      }
  if (x1 < 0) return;
  f.w = x1 - x0 + 1;
  f.h = y1 - y0 + 1;
  f.foot = y1 + 1;
  f.mid = (int8_t)((x0 + x1 + 1 - a.w) / 2);
}
// In HALF pixels, so 2 is life size. Whole sizes only, except that one and a half
// beats life size for the big ones, which would otherwise look lost.
int zoom(const Fit &f, int maxW, int maxH, int maxZ) {
  int z = min(maxW / f.w, maxH / f.h);
  if (z <= 1 && maxZ > 1) return f.w * 3 <= maxW * 2 && f.h * 3 <= maxH * 2 ? 3 : 2;
  return clampi(z, 1, maxZ) * 2;
}
void blit(PmdMon &m, uint8_t act, int cx, int ground, uint32_t t, int z, bool sil = false) {
  if (!m.has(act)) act = PMD_IDLE;
  if (!m.has(act)) return;
  const PmdAct &a = m.acts[act];
  uint32_t total = 0;
  for (int i = 0; i < a.frames; i++) total += a.ms[i];
  int f = 0;
  if (total) {
    t %= total;
    while (t >= a.ms[f]) t -= a.ms[f++];
  }
  const uint8_t *d = a.data + (uint32_t)f * a.w * a.h;
  int x = cx - a.w * z / 4, y = ground - (a.base ? a.base : a.h) * z / 2;
  for (int j = 0; j < a.h; j++) {
    int y0 = j * z / 2, h = (j + 1) * z / 2 - y0;
    for (int i = 0; i < a.w; i++, d++) {
      if (*d == 0xFF) continue;
      int x0 = i * z / 2;
      rect(x + x0, y + y0, (i + 1) * z / 2 - x0, h, sil ? INKBLACK : m.pal[*d]);
    }
  }
}
// The still picture from the Pokedex, by what is drawn in it and not by its box,
// which is mostly margin. In half pixels, like the others. False if the card does
// not have it.
bool drawThumb(int16_t dex, int cx, int ground, int maxW, int maxH, int maxZ) {
  const uint8_t *b = thumbs.get(dex);
  if (!b || !b[0] || !b[1]) return false;
  int w = b[0], h = b[1], x0 = w, x1 = -1, y0 = h, y1 = -1;
  const uint8_t *pal = b + 3, *d = pal + b[2] * 2;
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++)
      if (d[j * w + i] != 0xFF) {
        if (i < x0) x0 = i;
        if (i > x1) x1 = i;
        if (j < y0) y0 = j;
        y1 = j;
      }
  if (x1 < 0) return false;
  int fw = x1 - x0 + 1, fh = y1 - y0 + 1;
  int z = clampi(min(maxW * 2 / fw, maxH * 2 / fh), 1, maxZ * 2);
  int left = cx - fw * z / 4, top = ground - fh * z / 2;
  for (int j = y0; j <= y1; j++) {
    int t = (j - y0) * z / 2, u = (j - y0 + 1) * z / 2;
    for (int i = x0; i <= x1; i++) {
      uint8_t c = d[j * w + i];
      if (c == 0xFF) continue;
      int l = (i - x0) * z / 2;
      rect(left + l, top + t, (i - x0 + 1) * z / 2 - l, u - t, (uint16_t)(pal[c * 2] | pal[c * 2 + 1] << 8));
    }
  }
  return true;
}
// The player's own creature, no bigger than maxW x maxH, feet on `ground`. With no
// animated sprite it is the Pokedex picture, a built-in one, or at worst a ball.
void drawMe(uint8_t act, int cx, int ground, uint32_t t, int maxW, int maxH, int maxZ) {
  if (pmd.has(PMD_IDLE)) {
    measure(pmd, petFit);
    blit(pmd, act, cx, ground, t, zoom(petFit, maxW, maxH, maxZ));
    return;
  }
  if (drawThumb(pet.speciesId, cx, ground, maxW, maxH, maxZ)) return;
  const char *const *s = petFlashSprite();
  if (s) {
    int z = clampi(min(maxW, maxH) / 32, 1, maxZ);
    for (int j = 0; j < 32; j++)
      for (int i = 0; i < 32; i++)
        if (s[j][i] != '.')
          rect(cx - 16 * z + i * z, ground - 32 * z + j * z, z, z, spriteColor(s[j][i]));
    return;
  }
  icon(SPR_ICON_PLAY, cx - 24, ground - 48, 3);
}

// ---------- floating words ----------
MgPop pops[6];
void pop(int x, int y, int8_t what) {
  static uint8_t at = 0;
  at = (at + 1) % 6;
  pops[at] = { (int16_t)clampi(x, 80, 386), (int16_t)y, 0, what, true };
}
void stepPops(int dt) {
  for (MgPop &p : pops)
    if (p.on && (p.t += dt) > 580) p.on = false;
}
void drawPops(uint16_t good) {
  for (const MgPop &p : pops) {
    if (!p.on) continue;
    char b[8];
    const char *s = b;
    if (p.what > 0 && p.what < POP_PERFECT) snprintf(b, sizeof(b), "+%d", p.what);
    else s = T(p.what == POP_PERFECT ? S_MG_PERFECT : p.what == POP_GOOD ? S_MG_GOOD
               : p.what == POP_MISS ? S_MG_MISS : S_MG_YUCK);
    uint16_t c = p.what == POP_MISS || p.what == POP_YUCK ? UI_BAR_BAD : good;
    uint16_t edge = c == GOLD || c == UI_WHITE ? UI_INK : UI_WHITE;     // to read over anything
    int y = p.y - p.t / 14;
    for (int k = 0; k < 4; k++) ctext(s, y + (k < 2 ? 0 : k * 4 - 10), 3, edge, p.x + (k < 2 ? k * 4 - 2 : 0));
    ctext(s, y, 3, c, p.x);
  }
}
}  // namespace mk

// ---------- pattern memory ----------
static int patStep() { return max(260, 620 - mgPat.len * 30); }
static void patNext() {
  if (mgPat.len < sizeof(mgPat.seq)) mgPat.seq[mgPat.len++] = random(4);
  mgPat.phase = 0;
  mgPat.pos = 0;
  mgPat.t = -500;
  mgPat.lit = -1;
}
static void patStart() {
  mgPat = MgPattern();
  mgPat.seq[0] = random(4);
  mgPat.seq[1] = random(4);
  mgPat.len = 2;
  patNext();
}
int mgPadAt(int16_t x, int16_t y) {
  int dx = x - C, dy = y - C, r2 = dx * dx + dy * dy;
  if (r2 <= 92 * 92 || r2 > 233 * 233) return -1;
  return (dx > 0 ? 1 : 0) + (dy > 0 ? 2 : 0);
}
static void patLight(int q, int ms) {
  mgPat.lit = q;
  mgPat.litMs = ms;
  sfxPlay(SFX_PAD1 + q);
}
static void patTouch(int16_t x, int16_t y) {
  MgPattern &p = mgPat;
  int q = mgPadAt(x, y);
  if (q < 0 || p.phase != 1) return;
  if (q == p.seq[p.pos]) {
    patLight(q, 260);
    if (++p.pos == p.len) { mg.score = p.len; p.phase = 2; p.t = 0; }
  } else {
    p.lit = q;
    p.litMs = 260;
    sfxPlay(SFX_DENY);
    p.phase = 3;
    p.t = 0;
  }
}
static void patUpdate(int dt) {
  MgPattern &p = mgPat;
  p.t += dt;
  if (p.lit >= 0 && (p.litMs -= dt) <= 0) p.lit = -1;
  if (p.phase == 0 && p.t >= 0) {
    int st = patStep(), i = p.t / st;
    if (i >= p.len) { p.phase = 1; p.pos = 0; p.t = 0; }
    else if (i >= p.pos) { p.pos = i + 1; patLight(p.seq[i], st * 65 / 100); }
  } else if (p.phase == 1 && p.t > 12000 + p.len * 1000) {
    p.phase = 3;               // walked away
    p.t = 0;
    sfxPlay(SFX_DENY);
  } else if (p.phase == 2 && p.t > 900) {
    if (p.len >= sizeof(p.seq)) mg.over = true;
    else patNext();
  } else if (p.phase == 3 && p.t > 1100) mg.over = true;
}
static void patDraw(uint32_t now) {
  static const uint16_t LIT[4] = { RGB(0xff7a5c), RGB(0x8fd4ff), RGB(0x7be08a), RGB(0xffe678) };
  static const uint16_t DIM[4] = { RGB(0xa83624), RGB(0x2f6c9c), RGB(0x2f7a40), RGB(0xb98a24) };
  static const char *const *const IC[4] = { IC_FIRE, IC_DROP, IC_LEAF, IC_BOLT };
  static const int16_t AT[4][2] = { {116, 122}, {302, 122}, {116, 302}, {302, 302} };
  MgPattern &p = mgPat;
  rect(0, 0, W, W, UI_BG_NIGHT);
  for (int y = 0; y < W; y++) {
    int dy = y - C;
    if (abs(dy) <= 5 || abs(dy) >= 224) continue;
    int o = (int)sqrtf((float)(224 * 224 - dy * dy));
    int i = abs(dy) < 92 ? (int)sqrtf((float)(92 * 92 - dy * dy)) : 5;
    if (i < 5) i = 5;
    int row = dy > 0 ? 2 : 0;
    rect(C - o, y, o - i, 1, p.lit == row ? LIT[row] : DIM[row]);
    rect(C + i + 1, y, o - i, 1, p.lit == row + 1 ? LIT[row + 1] : DIM[row + 1]);
  }
  for (int i = 0; i < 4; i++) {
    circ(AT[i][0] + 24, AT[i][1] + 22, 34, p.lit == i ? UI_WHITE : mix(DIM[i], 0, 0.35f));
    icon(IC[i], AT[i][0] + (i == 3 ? 6 : 0), AT[i][1], 3);
  }
  circ(C, C, 88, UI_BG_DAY);
  static const StrId MSG[4] = { S_MG_WATCH, S_MG_YOURTURN, S_MG_NICE, S_MG_OOPS };
  ctext(T(MSG[p.phase]), 164, 2, p.phase == 1 ? UI_BAR_BAD : UI_INK);
  drawMe(p.phase == 2 ? PMD_POSE : p.phase == 3 ? PMD_HURT : PMD_IDLE, C, 266, now, 104, 84, 3);
  int n = min((int)p.len, 9), done = p.phase == 2 ? n : p.phase == 1 ? p.pos : 0;
  for (int i = 0; i < n; i++) {
    int x = C - n * 7 + 7 + i * 14;
    if (i < done) circ(x, 288, 4, UI_BAR_OK);
    else ring(x, 288, 4, 1, UI_INK);
  }
}

// ---------- berry catch ----------
#define BERRY_MS 25000
enum : uint8_t { BK_RED = 0, BK_BLUE, BK_GREEN, BK_CANDY, BK_ROTTEN };
static void berStart() {
  mgBer = MgBerry();
  mgBer.px = mgBer.tx = C;
  mg.left = BERRY_MS;
  mg.lives = 3;
}
static void berUpdate(int dt) {
  MgBerry &b = mgBer;
  if ((mg.left -= dt) <= 0) { mg.over = true; return; }
  float lv = 1 - (float)mg.left / BERRY_MS;
  if ((b.spawn -= dt) <= 0) {
    int r = random(100);
    for (MgItem &i : b.it) {
      if (i.on) continue;
      i = { (float)(90 + random(286)), 118, 0.13f + lv * 0.09f + random(30) / 1000.0f,
            (uint8_t)(r < 26 ? BK_ROTTEN : r < 33 ? BK_CANDY : random(3)), true };
      break;
    }
    b.spawn = 760 - (int)(lv * 330);
  }
  float d = clampf(b.tx - b.px, -0.42f * dt, 0.42f * dt);
  b.px += d;
  b.dir = fabsf(b.tx - b.px) < 2 ? 0 : d;
  b.moodMs -= dt;
  for (MgItem &i : b.it) {
    if (!i.on) continue;
    i.y += i.v * dt;
    if (i.y >= 384) i.on = false;
    if (i.y <= 316 || i.y >= 372 || fabsf(i.x - b.px) >= 46) continue;
    i.on = false;
    if (i.kind == BK_ROTTEN) {
      b.mood = PMD_HURT;
      b.moodMs = 700;
      sfxPlay(SFX_DENY);
      pop((int)i.x, 300, POP_YUCK);
      if (mg.lives && --mg.lives == 0) mg.over = true;
    } else {
      int v = i.kind == BK_CANDY ? 3 : 1;
      mg.score += v;
      b.mood = PMD_EAT;
      b.moodMs = 330;
      sfxPlay(v > 1 ? SFX_PLAY : SFX_TAP);
      pop((int)i.x, 300, v);
    }
  }
}
static void clouds(uint32_t t) {
  for (int k = 0; k < 2; k++) {
    int x = (int)((t / 50 + k * 250) % 560) - 40, y = 170 + k * 34;
    circ(x, y, 16, UI_WHITE);
    circ(x + 18, y + 3, 13, UI_WHITE);
    circ(x - 15, y + 4, 12, UI_WHITE);
  }
}
static void berDraw(uint32_t now) {
  static const char *const *const IC[5] = { SPR_ICON_FOOD, SPR_ICON_BERRY_B, SPR_ICON_BERRY_G,
                                            SPR_ICON_CANDY, SPR_ICON_FOOD };
  MgBerry &b = mgBer;
  sky(DAY_TOP, DAY_BOT, 376);
  clouds(now);
  rect(0, 376, W, 90, GRASS);
  for (int x : { 80, 175, 300, 395 })
    for (int k = -1; k < 2; k++) rect(x + k * 5, 392, 2, k ? 8 : 12, RGB(0x4f7a55));
  for (MgItem &i : b.it)
    if (i.on) icon(IC[i.kind], (int)i.x - 24, (int)i.y - 24, 3, i.kind == BK_ROTTEN);
  drawMe(b.moodMs > 0 ? b.mood : b.dir > 0 ? PMD_WALKR : b.dir < 0 ? PMD_WALKL : PMD_IDLE,
         (int)b.px, 394, now, 110, 90, 3);
  for (MgPop &p : pops) {
    if (!p.on) continue;
    char s[4];
    snprintf(s, sizeof(s), "+%d", p.what);
    ctext(p.what > 0 ? s : T(S_MG_YUCK), p.y - p.t / 14, 3, p.what > 0 ? UI_INK : UI_BAR_BAD, p.x);
  }
  cnum(mg.score, 30, 4, UI_INK);
  hearts(mg.lives, 78);
  bar(96, (float)mg.left / BERRY_MS);
}

// ---------- who's that pokemon? ----------
#define WHO_Q 8
#define WHO_MS 8000
// Any species whose region is on the card. Only the picture that is actually needed
// gets opened, so a missing file is found out by trying.
static int16_t whoRandom() {
  for (int i = 0; i < 400; i++) {
    int16_t d = 1 + random(DEX_COUNT);
    if (speciesHasArt(d) && regionAvailable(regionOfDex(d))) return d;
  }
  return 0;
}
static bool whoLoad() {
  MgWho &w = mgWho;
  for (int tries = 0; tries < 12; tries++) {
    int16_t d = whoRandom();
    bool seen = false;
    for (int i = 0; i < w.n; i++) seen |= w.asked[i] == d;
    if (!d || seen) continue;
    whoFit.of = nullptr;
    if (!whoMon.load(d) || !whoMon.has(PMD_IDLE)) continue;
    measure(whoMon, whoFit);
    w.asked[w.n] = d;
    w.right = random(4);
    w.opt[w.right] = d;
    for (int i = 0; i < 4; i++) {
      if (i == w.right) continue;
      int16_t o;
      bool dup;
      int guard = 0;
      do {
        o = whoRandom();
        dup = !o || o == d;
        for (int k = 0; k < i; k++) dup |= w.opt[k] == o;
      } while (dup && ++guard < 50);
      w.opt[i] = o;
    }
    w.show = false;
    w.picked = -1;
    w.t = 0;
    return true;
  }
  return false;
}
static bool whoStart() {
  mgWho = MgWho();
  if (!whoLoad()) return false;
  for (int y = 0; y < 272; y++)       // the sunburst, once: it needs an angle per pixel
    for (int x = 0; x < W; x++) {
      float a = (atan2f((float)(y - 186), (float)(x - C)) + (float)PI) * (10.0f / (float)PI);
      bg[y * W + x] = ((int)a & 1) ? RGB(0xf5863d) : RGB(0xe8503a);
    }
  return true;
}
static void whoAnswer(int i) {
  MgWho &w = mgWho;
  if (w.show) return;
  w.picked = i;
  w.show = true;
  w.t = 0;
  if (i == w.right) { mg.score++; sfxPlay(SFX_PLAY); }
  else sfxPlay(SFX_DENY);
}
static void whoUpdate(int dt) {
  MgWho &w = mgWho;
  w.t += dt;
  if (!w.show && w.t > WHO_MS) whoAnswer(-1);
  else if (w.show && w.t > 1900) {
    if (++w.n >= WHO_Q || !whoLoad()) { w.n = min((int)w.n, WHO_Q - 1); mg.over = true; }
  }
}
static void whoDraw() {
  MgWho &w = mgWho;
  memcpy(fb, bg, 272 * W * 2);
  rect(0, 272, W, W - 272, UI_BG_DAY);
  rect(0, 270, W, 3, UI_INK);
  circ(C, 184, 84, w.show ? RGB(0xfff1c8) : RGB(0xffd98a));
  if (whoMon.has(PMD_IDLE)) {
    int z = zoom(whoFit, 220, 150, 6);
    const PmdAct &a = whoMon.acts[PMD_IDLE];
    // frame 0, centred on what is drawn rather than on its canvas
    blit(whoMon, PMD_IDLE, C - whoFit.mid * z / 2,
         184 + whoFit.h * z / 4 + ((a.base ? a.base : a.h) - whoFit.foot) * z / 2, 0, z, !w.show);
  }
  char s[40];
  if (w.show) snprintf(s, sizeof(s), T(S_MG_ITS_FMT), DEX_TBL[w.opt[w.right]].name);
  else snprintf(s, sizeof(s), "%s", T(S_MG_WHOSTHAT));
  ctext(s, 46, 2, UI_WHITE);
  snprintf(s, sizeof(s), "%u/%u", w.n + 1, WHO_Q);
  ctext(s, 24, 2, UI_WHITE);
  if (!w.show) bar(72, 1 - (float)w.t / WHO_MS, 180);
  for (int i = 0; i < 4; i++) {
    bool ok = w.show && i == w.right, no = w.show && i == w.picked && !ok;
    gfx->fillRoundRect(MGW_X(i), MGW_Y(i), MGW_W, MGW_H, 12, ok ? UI_BAR_OK : no ? UI_BAR_BAD : UI_WHITE);
    gfx->drawRoundRect(MGW_X(i), MGW_Y(i), MGW_W, MGW_H, 12, UI_INK);
    ctext(DEX_TBL[w.opt[i]].name, MGW_Y(i) + 17, 2, no ? UI_WHITE : UI_INK, MGW_X(i) + MGW_W / 2);
  }
  snprintf(s, sizeof(s), T(S_SCORE_FMT), mg.score);
  ctext(s, 412, 2, UI_INK);
}

// ---------- rhythm tap ----------
#define BEAT 560              // the tune (RHYTHM in audioseq.cpp) is written to it
#define RHY_LEAD 1250
#define RHY_MS 21000
#define RHY_LATE 110          // the speaker lags what the loop asks for by about this
static void rhyStart(uint32_t now) {
  MgRhythm &r = mgRhy;
  r = MgRhythm();
  static const uint8_t HOP[4] = { 1, 1, 2, 5 };
  int a = random(6);
  for (int k = 3; k * BEAT < RHY_MS - 1200 && r.notes < 40; k++) {
    if (k % 8 == 7) continue;
    a += HOP[random(4)];
    float q = (a % 7) * 0.72f - 0.6f;   // along the lower arc, clear of the score
    r.note[r.notes++] = { (uint16_t)(k * BEAT), (int16_t)(C + cosf(q) * 146),
                          (int16_t)(256 + sinf(q) * 112), (uint8_t)(k % 4 + 1), (bool)(k >> 2 & 1), false };
  }
  audioMusic(MUS_RHYTHM);
  mg.t0 = now + RHY_LATE;
  r.t = -RHY_LATE;
}
static void rhyTouch(int16_t x, int16_t y, uint32_t when) {
  MgRhythm &r = mgRhy;
  int32_t t = (int32_t)(when - mg.t0);
  for (int i = 0; i < r.notes; i++) {
    MgNote &n = r.note[i];
    if (n.done || (int32_t)n.at - t > 420) continue;
    int dx = x - n.x, dy = y - n.y;
    if (dx * dx + dy * dy > 62 * 62) continue;
    int32_t off = abs((int32_t)n.at - t);
    n.done = true;
    if (off > 210) {                      // far too early, or already gone
      r.combo = 0;
      pop(n.x, n.y, POP_MISS);
      return;
    }
    bool best = off < 110;
    mg.score += best ? 20 : 10;
    r.combo++;
    r.hitMs = 260;
    pop(n.x, n.y, best ? POP_PERFECT : POP_GOOD);
    sfxPlay(SFX_TAP);
    return;
  }
}
static void rhyUpdate(uint32_t now, int dt) {
  MgRhythm &r = mgRhy;
  r.t = (int32_t)(now - mg.t0);          // the clock itself, not a sum of frames
  r.hitMs -= dt;
  mg.left = RHY_MS - r.t;
  for (int i = 0; i < r.notes; i++) {
    MgNote &n = r.note[i];
    // a little slack: a tap made in time may still be waiting in the queue
    if (n.done || r.t - (int32_t)n.at <= 260) continue;
    n.done = true;
    r.combo = 0;
    pop(n.x, n.y, POP_MISS);
  }
  if (r.t > RHY_MS) mg.over = true;
}
static void rhyDraw(uint32_t now) {
  MgRhythm &r = mgRhy;
  int32_t t = max((int32_t)0, r.t);
  float ph = (float)(t % BEAT) / BEAT;
  sky(RGB(0x1c1a3a), RGB(0x5a3a78), W);
  circ(C, 256, 92 + (int)((1 - ph) * 10), RGB(0x4a3468));
  circ(C, 256, 82, RGB(0x6a4a8c));
  for (int i = 0; i < 15; i++) {
    int h = 10 + (int)(fabsf(sinf(i * 1.7f + (t / BEAT) * 2.1f)) * 44 * (1 - ph * 0.6f));
    rect(62 + i * 23, 440 - h, 17, h, i & 1 ? BLUE : PINK);
  }
  drawMe(r.hitMs > 0 ? PMD_POSE : PMD_IDLE, C, 306 - (ph < 0.3f ? 6 : 0), now, 130, 108, 3);
  for (int i = r.notes - 1; i >= 0; i--) {     // the next one due ends up on top
    MgNote &n = r.note[i];
    int32_t d = (int32_t)n.at - r.t;
    if (n.done || d > RHY_LEAD) continue;
    circ(n.x, n.y, 36, UI_WHITE);
    circ(n.x, n.y, 32, n.alt ? BLUE : ORANGE);
    cnum(n.n, n.y - 13, 4, INKBLACK, n.x + 2);
    ring(n.x, n.y, 36 + (d > 0 ? d * 62 / RHY_LEAD : 0), 4, UI_WHITE);
  }
  for (MgPop &p : pops) {
    if (!p.on) continue;
    ctext(T(p.what == POP_PERFECT ? S_MG_PERFECT : p.what == POP_GOOD ? S_MG_GOOD : S_MG_MISS),
          p.y - 10 - p.t / 18, 2, p.what == POP_PERFECT ? GOLD : p.what == POP_GOOD ? UI_WHITE : CORAL, p.x);
  }
  cnum(mg.score, 24, 4, UI_WHITE);
  if (r.combo > 1) {
    char s[20];
    snprintf(s, sizeof(s), T(S_MG_COMBO_FMT), r.combo);
    ctext(s, 60, 2, GOLD);
  }
  bar(80, 1 - (float)t / RHY_MS, 160);
}

// ---------- tilt maze ----------
#define MAZE_MS 45000
#define BALL_R 12
static const int16_t MRING[4] = { 222, 176, 130, 84 };          // the ring walls
static const float MGAP[4] = { 0, 0.16f, 0.22f, 0.36f };     // half of each opening
static Vec3 mzUp;                  // the sensor, smoothed
static uint8_t mzBad = 0;
static int32_t mzHold = 0;

bool mgMazeWall(int x, int y) {
  return x < 0 || y < 0 || x >= W || y >= W || !bg || bg[y * W + x] == NAVY;
}
static void mazeBuild() {
  MgMaze &m = mgMaz;
  float cur = (float)PI * 1.5f;
  float mid = (MRING[0] + MRING[1]) / 2.0f;
  m.sx = C + cosf(cur) * mid;
  m.sy = C + sinf(cur) * mid;
  static const float BACK[3] = { 0.55f, 0.6f, 0.75f };
  for (int i = 1; i < 4; i++) {
    // a bar just behind where the ball comes in, so there is only one way round
    float dir = random(2) ? 1 : -1, sweep = 1.5f + random(260) / 100.0f;
    m.bar[i - 1] = cur - dir * BACK[i - 1];
    cur += dir * sweep;
    m.gap[i] = cur;
  }
  float gc[4], gs[4], gk[4], bc[3], bs[3];
  for (int i = 1; i < 4; i++) {
    gc[i] = cosf(m.gap[i]);
    gs[i] = sinf(m.gap[i]);
    gk[i] = cosf(MGAP[i]);
    bc[i - 1] = cosf(m.bar[i - 1]);
    bs[i - 1] = sinf(m.bar[i - 1]);
  }
  const uint16_t F1 = RGB(0xf2e2b8), F2 = RGB(0xe6d29c);
  for (int y = 0; y < W; y++)
    for (int x = 0; x < W; x++) {
      int dx = x - C, dy = y - C, r2 = dx * dx + dy * dy;
      bool wall = r2 > MRING[0] * MRING[0];
      for (int i = 1; i < 4 && !wall; i++) {
        if (r2 > (MRING[i] - 4) * (MRING[i] - 4) && r2 < (MRING[i] + 4) * (MRING[i] + 4))
          wall = dx * gc[i] + dy * gs[i] < gk[i] * sqrtf((float)r2);
        else if (r2 < MRING[i - 1] * MRING[i - 1] && r2 > MRING[i] * MRING[i])
          wall = dx * bc[i - 1] + dy * bs[i - 1] > 0 && fabsf(dx * bs[i - 1] - dy * bc[i - 1]) < 4;
      }
      bg[y * W + x] = wall ? NAVY : ((x >> 4) + (y >> 4)) & 1 ? F1 : F2;
    }
  m.bx = m.sx;
  m.by = m.sy;
  m.vx = m.vy = 0;
  m.won = 0;
}
static void mazeStart() {
  mgMaz = MgMaze();
  mazeBuild();
  mg.left = MAZE_MS;
}
static void mazeSense() {
  Vec3 v;
  if (imuRead(v)) {
    mzBad = 0;
    mzUp = { mzUp.x + (v.x - mzUp.x) * 0.5f, mzUp.y + (v.y - mzUp.y) * 0.5f, mzUp.z + (v.z - mzUp.z) * 0.5f };
  } else if (++mzBad >= 40) {
    mgSteer.tilting = false;       // the sensor has gone: the finger takes over
    mgSteer.tx = mgSteer.ty = 0;
    if (mg.game == MG_SURF) mgSur.tx = mgSur.x;      // stay put until it lands
    if (mg.game == MG_BRICK) mgBrick.tx = mgBrick.x;
  }
}
static void mazeDrag(int16_t x, int16_t y) {
  if (mgSteer.tilting) return;
  float a = (x - C) / 150.0f, b = (y - C) / 150.0f, l = sqrtf(a * a + b * b);
  if (l > 1) { a /= l; b /= l; }
  mgSteer.tx = a;
  mgSteer.ty = b;
}
static void mazeRoll(float h) {
  static float px[24], py[24];
  if (!px[0]) for (int i = 0; i < 24; i++) { px[i] = cosf(i * (float)PI / 12); py[i] = sinf(i * (float)PI / 12); }
  MgMaze &m = mgMaz;
  // The drag settles the speed at 0.56 px/ms, under half a wall per step: it can
  // never pass through one.
  m.vx = (m.vx + mgSteer.tx * 0.0007f * h) * (1 - 0.00125f * h);
  m.vy = (m.vy + mgSteer.ty * 0.0007f * h) * (1 - 0.00125f * h);
  m.bx += m.vx * h;
  m.by += m.vy * h;
  for (int k = 0; k < 4; k++) {
    float nx = 0, ny = 0;
    for (int i = 0; i < 24; i++)
      if (mgMazeWall((int)lroundf(m.bx + px[i] * BALL_R), (int)lroundf(m.by + py[i] * BALL_R))) {
        nx -= px[i];
        ny -= py[i];
      }
    float l = sqrtf(nx * nx + ny * ny);
    if (l < 0.01f) break;
    nx /= l;
    ny /= l;
    m.bx += nx * 0.9f;
    m.by += ny * 0.9f;
    float d = m.vx * nx + m.vy * ny;
    if (d < 0) { m.vx -= 1.3f * d * nx; m.vy -= 1.3f * d * ny; }
  }
}
static void mazeUpdate(int dt) {
  MgMaze &m = mgMaz;
  if ((mg.left -= dt) <= 0) { mg.over = true; return; }
  if (m.won) {
    if ((m.won += dt) > 1300) mazeBuild();
    return;
  }
  for (int left = dt; left > 0; left -= 8) mazeRoll(left < 8 ? left : 8);
  float dx = m.bx - C, dy = m.by - C;
  if (dx * dx + dy * dy < 50 * 50) {
    m.won = 1;
    mg.score++;
    sfxPlay(SFX_MEDAL);
  }
}
static void mazeDraw(uint32_t now) {
  MgMaze &m = mgMaz;
  memcpy(fb, bg, W * W * 2);
  circ(C, C, 56, GRASS);
  drawMe(m.won ? PMD_POSE : PMD_IDLE, C, 262, now, 84, 64, 2);
  if (m.won) ctext(T(S_MG_FOUND), 184, 2, UI_INK);
  else {
    circ((int)(m.bx + mgSteer.tx * 4 + 2), (int)(m.by + mgSteer.ty * 4 + 3), BALL_R, RGB(0xb89a60));
    icon(SPR_ICON_PLAY, (int)m.bx - 16, (int)m.by - 16, 2);
  }
  for (int i = 0; i < 60; i++) {
    float q = i * (float)PI / 30 - (float)PI / 2;
    circ(C + (int)(cosf(q) * 228), C + (int)(sinf(q) * 228), 3,
         i * (MAZE_MS / 60) < mg.left ? (mg.left < 11000 ? UI_BAR_WARN : UI_BAR_OK) : NAVY);
  }
  float dx = m.bx - C, dy = m.by - C;
  if (!m.won && dx * dx + dy * dy >= 80 * 80) {
    char s[8];
    snprintf(s, sizeof(s), "%ds", (int)((mg.left + 999) / 1000));
    ctext(s, 268, 2, UI_INK);
  }
}

// Which way the sensor faces is a fact about the board, not about the player, so it
// lives outside the save: a backup restored onto the other board must not bring it.
static void tiltLoad() {
  Preferences p;
  p.begin("tamatilt", true);
  if (p.getBytesLength("right") == sizeof(Vec3)) p.getBytes("right", &mgTilt.right, sizeof(Vec3));
  p.end();
}
static void tiltStore() {
  Preferences p;
  p.begin("tamatilt", false);
  p.putBytes("right", &mgTilt.right, sizeof(Vec3));
  p.end();
}

// ---------- hurdles ----------
// No clock: it goes on, faster every ten hurdles, until the third heart is gone.
#define RUN_X 142
#define RUN_GY 356
const char *const mk::HEART[16] = {
  "................","................","...RRR....RRR...","..RrrrR..RrrrR..",".RrwwrrRRrrrrrR.",".RrwrrrrrrrrrrR.",".RrrrrrrrrrrrrR.","..RrrrrrrrrrrR..",
  "...RrrrrrrrrR...","....RrrrrrrR....",".....RrrrrR.....","......RrrR......",".......RR.......","................","................","................" };
static void runStart() {
  mgRun = MgRun();
  mgRun.v = 0.25f;
  mgRun.next = 520;
  mgRun.dustMs = 999;
  mg.lives = 3;
}
static void runTouch() {
  if (mgRun.y > 0 || mgRun.stun > 300) return;
  mgRun.vy = 0.72f;
  mgRun.held = true;
  sfxPlay(SFX_JUMP);
}
static void runUpdate(int dt) {
  MgRun &r = mgRun;
  if (r.cheer > 0) r.cheer -= dt;
  r.stun -= dt;
  r.dustMs += dt;
  int lv = mg.score / 10;
  float want = min(0.95f, 0.27f + lv * 0.045f);
  if (r.v < want) r.v = min(want, r.v + dt * 0.00003f);
  r.x += (r.stun > 0 ? r.v * 0.45f : r.v) * dt;
  if (r.y > 0 || r.vy > 0) {
    if (!r.held && r.y > 24 && r.vy > 0.36f) r.vy = 0.36f;    // let go early: a short hop
    r.y += r.vy * dt;
    r.vy -= 0.0021f * dt;
    if (r.y <= 0) { r.y = r.vy = 0; r.dustX = r.x + RUN_X; r.dustMs = 0; }
  }
  if (r.x + 420 > r.next) {
    int kind = mg.score > 14 && random(10) < 3 ? 2 : mg.score > 4 && random(10) < 3 ? 1 : 0;
    for (int k = 0; k < (kind == 2 ? 2 : 1); k++)         // 1 tall, 2 a pair
      for (MgHurdle &h : r.h) {
        if (h.on) continue;
        h = { r.next + 100 + k * 58, true, false, false, kind == 1 };
        break;
      }
    float gap = r.v * (max(740, 1130 - lv * 45) + random(480)) + (kind == 2 ? 58 : 0);
    // every twenty hurdles, a lost heart can be won back in mid-air
    if (mg.lives < 3 && !r.heartOn && mg.score >= r.lastHeart + 20) {
      r.heartOn = true; r.lastHeart = mg.score; gap = max(gap, r.v * 1900);
      r.heart = r.next + 100 + gap / 2;
    }
    r.next += gap;
  }
  if (r.heartOn) {
    float d = r.heart - r.x - RUN_X;
    if (fabsf(d) < 34 && r.y > 36) { r.heartOn = false; if (mg.lives < 3) mg.lives++; sfxPlay(SFX_LEVEL); }
    else if (d < -200) r.heartOn = false;
  }
  for (MgHurdle &h : r.h) {
    if (!h.on) continue;
    float d = h.x - r.x - RUN_X;
    if (!h.done && fabsf(d) < min(24.0f, r.v * 60) && r.y < (h.tall ? 76 : 40)) {
      h.done = h.hit = true;
      r.stun = 650;
      sfxPlay(SFX_HIT);
      if (mg.lives && --mg.lives == 0) mg.over = true;
    } else if (!h.done && d < -26) {
      h.done = true;
      mg.score++;
      if (mg.score % 10 == 0) { r.cheer = 1100; sfxPlay(SFX_LEVEL); }
      else sfxPlay(SFX_TAP);
    }
    if (h.x - r.x < -60) h.on = false;
  }
}
static void runHurdle(const MgHurdle &h) {
  int a = (int)(h.x - mgRun.x), H = h.tall ? 84 : 44;
  if (h.hit) {
    rect(a - 26, RUN_GY + 4, 60, 8, UI_WHITE);
    rect(a - 10, RUN_GY + 4, 14, 8, UI_BAR_BAD);
    return;
  }
  rect(a - 14, RUN_GY - H, 5, H + 14, UI_INK);
  rect(a + 12, RUN_GY - H - 10, 5, H + 14, UI_INK);
  for (int i = 0; i < 31; i++)
    rect(a - 14 + i, RUN_GY - H - i / 3, 1, 14, (i / 8) & 1 ? UI_WHITE : h.tall ? NAVY : UI_BAR_BAD);
}
static void runDraw(uint32_t now) {
  static const uint16_t SHIRT[6] = { PINK, RGB(0xffd95e), BLUE, RGB(0x8fd6b4), ORANGE, RGB(0xd8dcf0) };
  static const char CUP[] = "TAMAPOKE CUP";
  MgRun &r = mgRun;
  // morning, sunset, night, and round again: thirty hurdles each
  static const uint16_t TOP[3] = { DAY_TOP, RGB(0x5c4a8c), RGB(0x0f1536) }, BOT[3] = { DAY_BOT, RGB(0xffa56e), RGB(0x36427c) };
  int day = mg.score / 30 % 3;
  sky(TOP[day], BOT[day], 178);
  if (day == 2) for (int i = 0; i < 14; i++) rect(60 + i * 83 % 350, 40 + i * 47 % 120, 3, 3, UI_WHITE);
  rect(0, 178, W, 92, RGB(0x4f5a78));
  int o = (int)(r.x * 0.35f);
  for (int row = 0; row < 4; row++)
    for (int i = 0; i < 26; i++) {
      int k = i + o / 20, cx = i * 20 - o % 20 + (row & 1) * 10 - 10;
      int up = (now / 170 + k * 3 + row) % 4 < 1 ? 3 : 0;
      circ(cx, 194 + row * 20 - up, 7, SHIRT[(k * 7 + row * 5) % 6]);
    }
  rect(0, 262, W, 26, UI_WHITE);
  rect(0, 262, W, 3, UI_INK);
  int w = (int)(r.x * 0.9f);
  gfx->setTextSize(2);
  for (int i = 0; i < 4; i++) {
    gfx->setTextColor((i + w / 200) & 1 ? UI_BAR_BAD : NAVY);
    // letter by letter: the library would wrap one that runs off the edge
    for (int k = 0; CUP[k]; k++) {
      int x = i * 200 - w % 200 + k * 12;
      if (x < 0 || x > W - 13) continue;
      gfx->setCursor(x, 269);
      gfx->print(CUP[k]);
    }
  }
  rect(0, 288, W, 14, RGB(0x58b868));
  rect(0, 302, W, 164, RGB(0xc8603c));
  for (int y : { 306, 382, 424 }) rect(0, y, W, 3, RGB(0xf3d8c8));
  for (int i = 0; i < 9; i++) rect(i * 60 - (int)r.x % 60, 403, 24, 3, CLAY);
  for (const MgHurdle &h : r.h) if (h.on && h.x - r.x > RUN_X) runHurdle(h);
  circ(RUN_X, RUN_GY + 8, 24 - (int)min(12.0f, r.y / 8), CLAY);
  drawMe(r.stun > 0 ? PMD_HURT : PMD_WALKR, RUN_X, RUN_GY + 14 - (int)r.y,
         r.y > 0 ? 190 : now * 9 / 5, 110, 84, 3);
  for (const MgHurdle &h : r.h) if (h.on && h.x - r.x <= RUN_X) runHurdle(h);
  if (r.heartOn && r.heart - r.x < W) icon(mk::HEART, (int)(r.heart - r.x) - 16, RUN_GY - 118 + (int)(sinf(now / 200.0f) * 5), 2);
  if (r.dustMs < 350)
    for (int k = -1; k < 2; k += 2)
      circ((int)(r.dustX - r.x) + k * (14 + r.dustMs / 14), RUN_GY + 10, 5 - r.dustMs / 90, RGB(0xf3d8c8));
  uint16_t ink = day ? UI_WHITE : UI_INK;
  cnum(mg.score, 30, 4, ink);
  hearts(mg.lives, 78);
  bar(96, (mg.score % 10) / 10.0f);             // how close the next speed is
  if (r.cheer > 0) ctext(mgT(MT_FASTER), 132, 4, day ? GOLD : UI_BAR_BAD);
  else if (pet.miniHi[MG_HURDLES] && mg.score > pet.miniHi[MG_HURDLES] && mg.score < pet.miniHi[MG_HURDLES] + 4) ctext(T(S_NEW_RECORD), 136, 3, day ? GOLD : UI_BAR_BAD);
  if (now - mg.t0 < 5000) { ctext(mgT(MT_RUN_TAP), 392, 2, UI_WHITE); ctext(mgT(MT_RUN_HOLD), 414, 2, UI_WHITE); }
}

// ---------- opening, closing, scoring ----------
static const uint8_t KIND[MG_COUNT] = {        // STR, SPD, DEF, JOY
  3, 2, 3, 0, 2, 1,
  2, 3, 1, 0, 0, 3, 1,
  1, 2, 0, 0, 0, 0, 0,
  0, 3, 2, 3, 0, 1, 3, 2, 3,
  1,
};
static_assert(MG_COUNT == MINI_GAMES, "Pet keeps one record for each game");
static uint8_t page = 0;               // of the picker; it stays where the player left it
static const char *gameName(int g) {
  if (g >= MG_CAVE) return mgT((MgText)(MT_N_CAVE + g - MG_CAVE));
  return T((StrId)(g < MG_FISH ? S_MG_N0 + g : S_MG_N6 + g - MG_FISH));
}
static bool hears(uint8_t g) { return g >= MG_CAVE && g < MG_PIN; }
static bool tilts(uint8_t g) { return g == MG_MAZE || g == MG_SURF || g == MG_BRICK; }
// Those whose pieces are pictures on the card: without it there is nothing to play with.
static bool needsCard(uint8_t g) {
  return g == MG_WHO || g == MG_CAVE || g == MG_BOMB || g == MG_STACK || g == MG_SAFARI ||
         g == MG_FLY || g == MG_DITTO || g == MG_SHELL;
}
static const char *kindName(uint8_t k) {
  return T(k == 0 ? S_MG_STR : k == 1 ? S_STAT_SPE : k == 2 ? S_STAT_DEF : S_BAR_JOY);
}

uint8_t mgPhase() { return mg.phase; }

// Puts away whatever the round was using.
static void tidy() {
  audioMusic(MUS_NONE);
  imuEnd();
  micEnd();
  whoMon.unload();
  whoFit.of = petFit.of = nullptr;
  if (bg) { free(bg); bg = nullptr; }
}
void mgOpenPicker() {
  tidy();
  mg = MgCommon();
  mg.phase = MGP_PICK;
}
uint8_t mgPageNow() { return page; }
void mgTile(int g, int &x, int &y, int &h) {
  if (g < MG_FISH) {
    x = 50 + g % 3 * 124;
    y = 108 + g / 3 * 132;
    h = 124;
    return;
  }
  if (g >= MG_SHELL) {
    x = 50 + (g - MG_SHELL) * 124;
    y = 172;
    h = 124;
    return;
  }
  int i = g - (g >= MG_PIN ? MG_PIN : g >= MG_CAVE ? MG_CAVE : MG_FISH), row = i < 2 ? 0 : i < 5 ? 1 : 2;
  x = row == 1 ? 50 + (i - 2) * 124 : 112 + (row ? i - 5 : i) * 124;
  y = 96 + row * 96;
  h = 90;
}
void mgClose() {
  tidy();
  mg = MgCommon();
}

// Four of the games have no clock and wait for the player. Playing keeps the screen
// lit, so a board put down in the middle of one has to stop by itself.
#define IDLE_MS 60000
static uint32_t touchedAt = 0;
static bool waits(uint8_t g) { return g == MG_FLIP || g == MG_STACK || g == MG_FLY || g == MG_SHELL; }

static void beginRound() {
  uint32_t now = millis();
  mg.score = mg.gain = 0;
  mg.over = mg.newHi = false;
  mg.frames = 0;
  mg.t0 = mg.last = touchedAt = now;
  for (MgPop &p : pops) p.on = false;
  switch (mg.game) {
    case MG_PATTERN: patStart(); break;
    case MG_BERRY: berStart(); break;
    case MG_RHYTHM: rhyStart(now); break;
    case MG_MAZE: mazeStart(); break;
    case MG_HURDLES: runStart(); break;
    case MG_WHO: break;                // set up already: it can refuse
    default: MG_MORE[mg.game - MG_FISH].start(); break;
  }
  mg.phase = MGP_PLAY;
}

bool mgStart(uint8_t game) {
  if (game >= MG_COUNT || pet.isEgg() || pet.sleeping || pet.ceremony) return false;
  tidy();
  mg = MgCommon();
  mg.game = game;
  page = MG_PAGE_OF(game);
  mg.phase = MGP_PICK;            // where a refusal leaves us
  if (needsCard(game) && !sdReady) return false;
  if (game == MG_WHO || game == MG_MAZE) {
    bg = (uint16_t *)ps_malloc((size_t)W * W * 2);
    if (!bg) { Serial.println("mini game: no memory"); return false; }
  }
  if (game == MG_WHO && !whoStart()) { tidy(); return false; }
  if (hears(game)) {
    micReadyStart(micBegin(true));       // with no microphone it opens to say so
    mg.phase = MGP_HEAR;
    mg.t0 = mg.last = millis();
    return true;
  }
  if (tilts(game)) {
    mgSteer = MgSteer();
    mgSteer.tilting = imuBegin();
    mzUp = { 0, 0, 0 };
    mzBad = 0;
    if (mgSteer.tilting) {
      if (!mgTilt.known()) tiltLoad();
      imuRead(mzUp);
    }
    mg.phase = MGP_READY;
    mg.t0 = mg.last = millis();
    return true;
  }
  beginRound();
  return true;
}

static void finish() {
  if (!mg.score && mg.overAt == 1) { mgOpenPicker(); return; }   // left before it began
  uint32_t ran = millis() - mg.t0;
  Serial.printf("minigame %u: score %u, %u frames, %u ms each\n", mg.game, mg.score,
                mg.frames, mg.frames ? (unsigned)(ran / mg.frames) : 0);
  mg.newHi = mg.score > pet.miniHi[mg.game];
  mg.gain = pet.playMini(mg.game, KIND[mg.game], mg.score);
  tidy();
  sfxPlay(mg.newHi ? SFX_MEDAL : SFX_PLAY);
  mg.phase = MGP_RESULT;
  mg.t0 = mg.last = millis();
}

// ---------- touches ----------
void mgTouch(const TouchEv &e) {
  static int16_t x0, y0;
  static uint32_t t0;
  static bool down = false;
  touchedAt = millis();
  if (e.kind == TouchEv::DOWN) { x0 = e.x; y0 = e.y; t0 = e.t; down = true; }
  bool drags = (mg.game == MG_MAZE && !mgSteer.tilting) || mg.game == MG_ROCK || mg.game == MG_CAVE || mg.game == MG_SLICE;
  if (e.kind == TouchEv::UP) {
    // Leaving early keeps what was earned. Steering the maze by finger and rubbing
    // a rock are made of vertical slides, so there it has to start at the very
    // edge; and a ball is thrown upwards, so there only a slide down leaves.
    if (mg.game == MG_TOSS && e.y < y0) down = false;
    if (down && abs(e.y - y0) > 100 && abs(e.x - x0) < 70 && e.t - t0 < 700 &&
        (!drags || y0 < 40 || y0 > 426)) mg.over = true, mg.overAt = 1;
    down = false;
    mgRun.held = false;
    if (mg.game == MG_MAZE && drags) mgSteer.tx = mgSteer.ty = 0;
    if (mg.game >= MG_FISH && !mg.over) MG_MORE[mg.game - MG_FISH].touch(e);
    return;
  }
  if (mg.over) return;
  bool hit = e.kind == TouchEv::DOWN || e.kind == TouchEv::LAND;
  // steering follows one finger; a second one resting on the glass must not pull
  if (e.kind == TouchEv::LAND && (mg.game == MG_BERRY || mg.game == MG_MAZE)) return;
  switch (mg.game) {
    case MG_PATTERN: if (hit) patTouch(e.x, e.y); break;
    case MG_BERRY: mgBer.tx = clampi(e.x, 70, 396); break;
    case MG_WHO:
      if (hit)
        for (int i = 0; i < 4; i++)
          if (inBox(e.x, e.y, MGW_X(i), MGW_Y(i), MGW_W, MGW_H)) whoAnswer(i);
      break;
    case MG_RHYTHM: if (hit) rhyTouch(e.x, e.y, e.t); break;
    case MG_MAZE: mazeDrag(e.x, e.y); break;
    case MG_HURDLES: if (hit) runTouch(); break;
    default: MG_MORE[mg.game - MG_FISH].touch(e); break;
  }
}

static void turnPage(int by) { page = (page + MG_PAGES + by) % MG_PAGES; }

void mgTap(int16_t x, int16_t y) {
  if (mg.phase == MGP_PICK) {
    for (int i = 0; i < MG_COUNT; i++) {
      int tx, ty, th;
      mgTile(i, tx, ty, th);
      if (MG_PAGE_OF(i) != page || !inBox(x, y, tx, ty, MG_TILE_W, th)) continue;
      sfxPlay(mgStart(i) ? SFX_TAP : SFX_DENY);
      return;
    }
    // wider than they look: the edge of the glass is hard to hit
    if (y > 380 && (x < 180 || x > 286)) { sfxPlay(SFX_TAP); turnPage(x < 180 ? -1 : 1); return; }
    if (y > 380 || y < 92) {            // BACK, or clear of the tiles
      sfxPlay(SFX_TAP);
      mgClose();
      trainOpen = true;
    }
  } else if (mg.phase == MGP_READY) {
    if (inBox(x, y, MG_START_X, MG_START_Y, MG_START_W, MG_START_H)) {
      sfxPlay(SFX_TAP);
      if (!mgSteer.tilting) { beginRound(); return; }
      if (!mgTilt.setLevel(mzUp)) {      // known, but edge-on to how it is held now
        mgTilt.right = { 0, 0, 0 };
        if (!mgTilt.setLevel(mzUp)) { sfxPlay(SFX_DENY); return; }
      }
      if (mgTilt.known()) beginRound();
      else { mg.phase = MGP_LEARN; mzHold = 0; }
    } else if (mgSteer.tilting && mgTilt.known() && inBox(x, y, 113, MG_BTN_Y - 26, 240, MG_BTN_H)) {
      sfxPlay(SFX_TAP);
      mgTilt.right = { 0, 0, 0 };        // learn it again
      if (mgTilt.setLevel(mzUp)) { mg.phase = MGP_LEARN; mzHold = 0; }
    }
  } else if (mg.phase == MGP_HEAR) {
    if (micReadyTap(x, y)) { micReadyDone(); beginRound(); }
    else if (micReadyFailed()) mgOpenPicker();
  } else if (mg.phase == MGP_RESULT) {
    if (millis() - mg.t0 < 700) return;  // still tapping along to the game
    if (inBox(x, y, MG_AGAIN_X, MG_BTN_Y - 6, MG_BTN_W, MG_BTN_H + 14)) {
      sfxPlay(SFX_TAP);
      if (!mgStart(mg.game)) sfxPlay(SFX_DENY);
    } else if (inBox(x, y, MG_BACK_X, MG_BTN_Y - 6, MG_BTN_W, MG_BTN_H + 14)) {
      sfxPlay(SFX_TAP);
      mgOpenPicker();
    }
  }
}

void mgSwipe(int dx) {
  if (mg.phase == MGP_PICK && dx) turnPage(dx > 0 ? -1 : 1);     // left brings the next one
  else if (mg.phase == MGP_PICK) mgClose();
  else mgOpenPicker();
}

// ---------- the still screens ----------
static void drawPicker() {
  static const char *const *const IC[MG_FISH] = { IC_PADS, SPR_ICON_FOOD, IC_WHO, IC_NOTE, IC_MAZE, IC_HURDLE };
  static const uint16_t CHIP[4] = { ORANGE, RGB(0xffd95e), BLUE, PINK };
  gfx->page(C, C, 231, UI_BG_DAY);
  ctext(T(S_MG_TITLE), page ? 56 : 62, 3, UI_INK);
  for (int i = 0; i < MG_COUNT; i++) {
    if (MG_PAGE_OF(i) != page) continue;
    int x, y, h;
    mgTile(i, x, y, h);
    bool tall = h > 100;
    bool shut = needsCard(i) && !sdReady;
    gfx->fillRoundRect(x, y, MG_TILE_W, h, 14, shut ? UI_TRACK : UI_WHITE);
    gfx->drawRoundRect(x, y, MG_TILE_W, h, 14, UI_INK);
    if (tall) icon(i < MG_FISH ? IC[i] : MG_MORE_ICON[i - MG_FISH], x + 37, y + 12, 3);
    else icon(MG_MORE_ICON[i - MG_FISH], x + 43, y + 6, 2);
    ctext(gameName(i), y + (tall ? 68 : 42), 2, UI_INK, x + 60);
    const char *k = shut ? "SD" : kindName(KIND[i]);
    int ky = y + (tall ? 92 : 62);
    gfx->fillRoundRect(x + 29, ky, 60, 22, 8, shut ? UI_BAR_WARN : CHIP[KIND[i]]);
    ctext(k, ky + 4, 2, UI_INK, x + 60);
  }
  ctext(T(S_MG_BACK), 402, 2, UI_INK);
  for (int r = 0; r < 2; r++) {
    int x = r ? MG_ARROW_R : MG_ARROW_L, y = MG_ARROW_Y;
    gfx->fillRoundRect(x, y, MG_ARROW_W, MG_ARROW_H, 14, UI_WHITE);
    gfx->drawRoundRect(x, y, MG_ARROW_W, MG_ARROW_H, 14, UI_INK);
    for (int i = 0; i < 12; i++) rect(r ? x + 20 + i : x + 31 - i, y + 10 + i, 2, 24 - 2 * i, UI_INK);
  }
  for (int i = 0; i < MG_PAGES; i++)
    if (i == page) circ(C - 36 + i * 18, 432, 5, UI_INK);
    else ring(C - 36 + i * 18, 432, 5, 1, UI_INK);
}

static void drawReady() {
  gfx->page(C, C, 231, UI_BG_DAY);
  ctext(gameName(mg.game), 62, 3, UI_INK);
  icon(mg.game == MG_MAZE ? IC_MAZE : MG_MORE_ICON[mg.game - MG_FISH], C - 40, 110, 5);
  if (mg.phase == MGP_LEARN) {
    ctext(T(S_MG_TILTRIGHT), 226, 2, UI_INK);
    ctext(T(S_MG_ONCE), 256, 1, UI_INK);
    float k = clampf(mgTilt.lean(mzUp) / TILT_LEARN, 0, 1);
    rect(133, 300, 200, 20, UI_TRACK);
    rect(133, 300, (int)(200 * k), 20, k >= 1 ? UI_BAR_OK : UI_BAR_WARN);
    for (int i = 0; i < 14; i++) rect(346 + i, 296 + i, 2, 28 - 2 * i, UI_INK);   // arrow
    return;
  }
  ctext(T(mgSteer.tilting ? S_MG_HOLD : mg.game == MG_MAZE ? S_MG_DRAG : S_MG_STEER), 226, 2, UI_INK);
  if (mgSteer.tilting) ctext(T(S_MG_THENSTART), 252, 2, UI_INK);
  button(T(S_MG_START), MG_START_X, MG_START_Y, MG_START_W, MG_START_H, UI_BAR_OK);
  if (mgSteer.tilting && mgTilt.known())
    button(T(S_MG_RESET), 113, MG_BTN_Y - 26, 240, MG_BTN_H, UI_WHITE);
}

static void learnUpdate(int dt) {
  if (!mgSteer.tilting) { mg.phase = MGP_READY; return; }
  if (mzHold >= 0) {
    // held over, not just passing through
    mzHold = mgTilt.lean(mzUp) >= TILT_LEARN ? mzHold + dt : 0;
    if (mzHold < 500) return;
    if (!mgTilt.learnRight(mzUp)) { mzHold = 0; return; }
    tiltStore();
    sfxPlay(SFX_LEVEL);
    mzHold = -1;
  }
  // back to level before the ball is let go, but do not insist
  mzHold -= dt;
  if (mgTilt.lean(mzUp) < 0.12f || mzHold < -3000) beginRound();
}

static void drawResult(uint32_t now) {
  char s[40];
  sky(DAY_TOP, DAY_BOT, 376);
  rect(0, 376, W, 90, GRASS);
  snprintf(s, sizeof(s), T(S_SCORE_FMT), mg.score);
  ctext(s, 84, strlen(s) > 13 ? 3 : 4, UI_INK);
  if (pet.lastStar || pet.lastTalentMax || (!mg.gain && pet.lastMastery)) {
    pet.masteryText(s, sizeof(s));
    ctext(s, 136, 3, RGB(0xb53224));
  } else if (mg.gain) {
    snprintf(s, sizeof(s), T(S_WIN_TRAIN_FMT), kindName(KIND[mg.game]), mg.gain);
    ctext(s, 136, 3, RGB(0xb53224));
  } else if (Pet::miniWorth(KIND[mg.game], mg.game, mg.score)) ctext(T(S_WIN_MAXED), 142, 2, UI_INK);
  if (mg.newHi) snprintf(s, sizeof(s), "%s", T(S_NEW_RECORD));
  else snprintf(s, sizeof(s), T(S_RECORD_FMT), pet.miniHi[mg.game]);
  ctext(s, 170, 2, UI_INK);
  pet.xpText(s, sizeof(s));
  ctext(s, 194, 2, UI_INK);
  drawMe(PMD_POSE, C, 374, now, 190, 158, 4);
  button(T(S_LAN_REMATCH), MG_AGAIN_X, MG_BTN_Y, MG_BTN_W, MG_BTN_H, UI_BAR_WARN);
  button(T(S_MG_BACK), MG_BACK_X, MG_BTN_Y, MG_BTN_W, MG_BTN_H, UI_WHITE);
}

void mgRender() {
  fb = gfx->getFramebuffer();
  if (!fb) { mgClose(); return; }
  uint32_t now = millis();
  int dt = (int)min((uint32_t)120, now - mg.last);
  mg.last = now;
  if (mgSteer.tilting && mg.phase >= MGP_READY && mg.phase <= MGP_PLAY && tilts(mg.game)) {
    mazeSense();
    if (mg.phase == MGP_PLAY) mgTilt.read(mzUp, mgSteer.tx, mgSteer.ty);
  }
  if (mg.phase == MGP_LEARN) learnUpdate(dt);
  if (mg.phase == MGP_PLAY) {
    mg.frames++;
    if (waits(mg.game) && !mg.over && now - touchedAt > IDLE_MS) mg.over = true, mg.overAt = 1;
    stepPops(dt);
    if (mg.game == MG_RHYTHM && !mg.over) rhyUpdate(now, dt);
    else
      for (int left = dt; left > 0 && !mg.over; left -= STEP_MS) {
        int h = left < STEP_MS ? left : STEP_MS;
        switch (mg.game) {
          case MG_PATTERN: patUpdate(h); break;
          case MG_BERRY: berUpdate(h); break;
          case MG_WHO: whoUpdate(h); break;
          case MG_MAZE: mazeUpdate(h); break;
          case MG_HURDLES: runUpdate(h); break;
          default: MG_MORE[mg.game - MG_FISH].step(h); break;
        }
      }
    if (mg.over) {
      // a beat to see how it ended; none when the player is the one leaving
      if (!mg.overAt) mg.overAt = now ? now : 1;
      if (now - mg.overAt > 600) finish();
    }
  }
  if (mg.phase == MGP_PLAY) {
    switch (mg.game) {
      case MG_PATTERN: patDraw(now); break;
      case MG_BERRY: berDraw(now); break;
      case MG_WHO: whoDraw(); break;
      case MG_RHYTHM: rhyDraw(now); break;
      case MG_MAZE: mazeDraw(now); break;
      case MG_HURDLES: runDraw(now); break;
      default: MG_MORE[mg.game - MG_FISH].draw(now); break;
    }
  } else if (mg.phase == MGP_RESULT) drawResult(now);
  else if (mg.phase == MGP_PICK) drawPicker();
  else if (mg.phase == MGP_HEAR) micReadyDraw(now, gameName(mg.game), MG_MORE_ICON[mg.game - MG_FISH], mg.game);
  else drawReady();
  gfx->flush();
}
