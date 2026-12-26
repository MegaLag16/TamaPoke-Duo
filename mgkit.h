#pragma once
// What the mini games draw with. Shared by minigames.cpp (which defines it) and
// minigames2.cpp; nothing else should need it.
#include "minigames.h"
#include "sdmon.h"

namespace mk {
const int W = 466, C = 233;
#define RGB(h) ((uint16_t)((((h) >> 19 & 31) << 11) | (((h) >> 10 & 63) << 5) | ((h) >> 3 & 31)))
static const uint16_t DAY_TOP = RGB(0x8fc8ea), DAY_BOT = RGB(0xdceee6),
                      GRASS = RGB(0x7ec07f), CORAL = RGB(0xff9a8a), GOLD = RGB(0xffe678),
                      BLUE = RGB(0x7cc4ea), ORANGE = RGB(0xf5863d), PINK = RGB(0xf08aa4),
                      NAVY = RGB(0x3a6fa0), CLAY = RGB(0xa84a2c), INKBLACK = 0x18C4;

extern uint16_t *fb;           // the canvas, set for each frame
uint16_t mix(uint16_t a, uint16_t b, float t);
int clampi(int v, int a, int b);
float clampf(float v, float a, float b);
void rect(int x, int y, int w, int h, uint16_t c);
void circ(int cx, int cy, int r, uint16_t c);
void ring(int cx, int cy, int r, int t, uint16_t c);
void sky(uint16_t top, uint16_t bot, int h);
void icon(const char *const *m, int x, int y, int z, bool rotten = false);
void ctext(const char *s, int y, int z, uint16_t c, int cx = C);
void cnum(unsigned n, int y, int z, uint16_t c, int cx = C);
void bar(int y, float frac, int w = 200);
void hearts(int n, int y);
void button(const char *s, int x, int y, int w, int h, uint16_t fill);
bool inBox(int x, int y, int bx, int by, int w, int h);

struct Fit { const uint8_t *of = nullptr; uint8_t w = 1, h = 1, foot = 1; int8_t mid = 0; };
bool drawThumb(int16_t dex, int cx, int ground, int maxW, int maxH, int maxZ);
void drawMe(uint8_t act, int cx, int ground, uint32_t t, int maxW, int maxH, int maxZ);

enum : int8_t { POP_YUCK = -1, POP_PERFECT = 100, POP_GOOD, POP_MISS };   // else "+n"
void pop(int x, int y, int8_t what);
void drawPops(uint16_t good);
}  // namespace mk

// ---- the games in minigames2.cpp, as minigames.cpp drives them
struct MgGame {
  void (*start)();
  void (*step)(int dt);                 // never more than 16 ms at a time
  void (*draw)(uint32_t now);
  void (*touch)(const TouchEv &e);
};
extern const MgGame MG_MORE[MG_COUNT - MG_FISH];
extern const char *const *const MG_MORE_ICON[MG_COUNT - MG_FISH];
