#pragma once
// What the mini games draw with. Shared by minigames.cpp (which defines it) and
// the files with the later games; nothing else should need it. mgkit.cpp has the
// second half.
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

// ---- mgkit.cpp: what the later games share
bool landed(const TouchEv &e);         // a finger has just come down, first or second
bool ticked(int dt);                   // runs the clock; false: time is up
void loseLife();
void mgFresh(int lives, int32_t ms);   // hearts, clock, and nothing left from the round before
void outlined(const char *s, int y, int z, uint16_t c, int cx = C);    // readable on anything
void bubble(const char *s, int x, int y, int z);                       // something somebody says
void say(const char *s, uint16_t c, int32_t ms = 900);  // one line, which must outlive its time on screen
void sayPts(const char *s, int pts);                    // "... +3", in gold
bool saying();
void drawWord(int y, int z = 3);
void burst(int x, int y, int n, uint16_t a, uint16_t b, float f = 1);  // bits that fly and fall
void stepShow(int dt);                 // moves the line and the bits on: once in every step
void drawBits();
void ballPic(int x, int y, int r);     // a Poke Ball
extern const char *const HEART[16];
}  // namespace mk

// ---- the games in minigames2.cpp, as minigames.cpp drives them
struct MgGame {
  void (*start)();
  void (*step)(int dt);                 // never more than 16 ms at a time
  void (*draw)(uint32_t now);
  void (*touch)(const TouchEv &e);
};
extern const MgGame MG_MORE[MG_COUNT - MG_FISH];
// ---- minigames3.cpp: the screen before a microphone game
void micReadyStart(bool there);
bool micReadyFailed();                 // there is no microphone: any tap goes back
bool micReadyTap(int x, int y);        // START
void micReadyDone();
void micReadyDraw(uint32_t now, const char *name, const char *const *ic, int game);
extern const char *const *const MG_MORE_ICON[MG_COUNT - MG_FISH];
