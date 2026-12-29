#pragma once
#include <stdint.h>
#include "sdmon.h"
#include "tilt.h"
#include "uitouch.h"

// The mini games behind the MINI GAMES button. The first six live in minigames.cpp,
// with the picker and the results; the seven after them in minigames2.cpp; the ones
// played with the microphone in minigames3.cpp; and the touch and tilt games since in
// minigames4.cpp to minigames6.cpp (their state is in mgstate.h). The sketch opens the
// picker, passes touches on and asks for a frame.
enum MiniGame : uint8_t {
  MG_PATTERN = 0, MG_BERRY, MG_WHO, MG_RHYTHM, MG_MAZE, MG_HURDLES,
  MG_FISH, MG_MATCH, MG_SURF, MG_ROCK, MG_TOSS, MG_SLOT, MG_WHACK,
  MG_CAVE, MG_EMBER, MG_BOARD, MG_TUG, MG_BOMB, MG_ROAR, MG_SLIDE,     // by microphone
  MG_PIN, MG_FLIP, MG_STACK, MG_SAFARI, MG_SLICE, MG_FLY, MG_DITTO, MG_SHELL, MG_WIRE,
  MG_BRICK, MG_COUNT
};
enum MiniPhase : uint8_t {
  MGP_OFF = 0,
  MGP_PICK,     // the tiles, a page at a time
  MGP_READY,    // tilt games: how to hold it, and START
  MGP_LEARN,    // tilt games, first time: tilt it to the right
  MGP_HEAR,     // microphone games: the room, then a try
  MGP_PLAY,
  MGP_RESULT,
};

// As fast as the panel takes it: pushing a frame out blocks until it is sent, so
// a frame cannot overlap the one before. Raise it if a board shows black flashes.
#define MG_FRAME_MS 33

void mgOpenPicker();
bool mgStart(uint8_t game);            // false: this one cannot run right now
void mgClose();                        // from anywhere, all the way out
void mgRender();
void mgTouch(const TouchEv &e);        // while mgPlaying(): acts as the finger lands
void mgTap(int16_t x, int16_t y);      // the other phases: ordinary taps
void mgSwipe(int dx);                   // sideways turns the page; 0 = up or down, which leaves
uint8_t mgPageNow();
uint8_t mgPhase();
static inline bool mgOpen() { return mgPhase() != MGP_OFF; }
static inline bool mgPlaying() { return mgPhase() == MGP_PLAY; }

// Layout shared with the tests
// The first page is two rows of three; the full ones after it are two, three and two,
// which is how seven sit best in a circle; the last has what is left, in a row.
// mgTile() knows which is which.
#define MG_TILE_W 118
#define MG_PAGES 5
#define MG_PAGE_OF(game) ((game) < MG_FISH ? 0 : (game) < MG_CAVE ? 1 : (game) < MG_PIN ? 2 : (game) < MG_SHELL ? 3 : 4)
void mgTile(int game, int &x, int &y, int &h);
#define MG_ARROW_L 122         // the page arrows, either side of BACK
#define MG_ARROW_R 292
#define MG_ARROW_Y 388
#define MG_ARROW_W 52
#define MG_ARROW_H 44
#define MG_BTN_Y 388
#define MG_BTN_H 46
#define MG_BTN_W 112
#define MG_AGAIN_X 119
#define MG_BACK_X 237
#define MG_START_X 143
#define MG_START_Y 296
#define MG_START_W 180
#define MG_START_H 54

// ---- state, open so that minigame_test can play them
struct MgCommon {
  uint8_t phase, game;
  uint32_t t0, last;         // when the round began; the previous frame
  int32_t left;              // ms on the clock
  uint16_t score;
  uint8_t lives, gain;
  bool over, newHi;
  uint32_t overAt;
  uint16_t frames;
};
struct MgPattern { uint8_t seq[64], len, pos, phase; int32_t t; int8_t lit; int32_t litMs; };
struct MgItem { float x, y, v; uint8_t kind; bool on; };
struct MgPop { int16_t x, y; int32_t t; int8_t what; bool on; };
struct MgBerry { float px, tx, dir; int32_t spawn, moodMs; uint8_t mood; MgItem it[12]; };
struct MgWho { int16_t asked[8], opt[4]; uint8_t n, right; int8_t picked; bool show; int32_t t; };
struct MgNote { uint16_t at; int16_t x, y; uint8_t n; bool alt, done; };
struct MgRhythm { MgNote note[40]; uint8_t notes; uint16_t combo; int32_t t, hitMs; };
struct MgMaze {
  float bx, by, vx, vy; float gap[4], bar[3]; float sx, sy;
  int32_t won;
};
struct MgSteer { float tx, ty; bool tilting; };    // maze and surfing: -1..1, and from where
struct MgHurdle { float x; bool on, done, hit, tall; };
struct MgRun { float x, v, y, vy, next; int32_t stun; MgHurdle h[6]; float dustX; int32_t dustMs;
  bool held; int32_t cheer; uint16_t lastHeart; float heart; bool heartOn; };

extern MgCommon mg;
extern MgPattern mgPat;
extern MgBerry mgBer;
extern MgWho mgWho;
extern MgRhythm mgRhy;
extern MgMaze mgMaz;
extern MgRun mgRun;
extern MgSteer mgSteer;
extern Tilt mgTilt;

// ---- minigames2.cpp
enum : uint8_t { MGF_WAIT, MGF_BITE, MGF_REEL, MGF_CAUGHT, MGF_LOST };
struct MgFishing {
  uint8_t phase, worth; int16_t dex; int32_t t, wait, nib;
  float ten, prog, pull; int32_t pullMs, strain; bool hold, soon;
};
enum : uint8_t { MGC_DOWN, MGC_UP, MGC_GONE };
struct MgMatch {
  uint8_t level, n, left; int8_t a, b; bool pics; int32_t t;
  uint8_t face[16], st[16]; int16_t turn[16], dex[8];
};
enum : uint8_t { MGS_ROCK, MGS_ROCK2, MGS_WAVE };
struct MgSea { float x, at; uint8_t kind; bool on, done, scores; };
struct MgSurf {
  float x, tx, vx, v, dist, y, vy, next; int32_t stun; int8_t lane; uint16_t rows; MgSea o[14];
};
#define MGR_N 20               // the boulder, in cells of 12 pixels
#define MGR_GEMS 5
struct MgGem { uint8_t x, y, kind; bool got; };
struct MgRock {
  uint8_t hp[MGR_N][MGR_N]; bool rock[MGR_N][MGR_N]; MgGem gem[MGR_GEMS]; uint8_t gems, level;
  float lx, ly; int32_t won, rubMs; int16_t chipX, chipY; uint16_t stamps;
};
enum : uint8_t { MGT_REST, MGT_HELD, MGT_FLY, MGT_LANDED };
#define MGT_BALLS 12
#define MGT_TRACK 12
struct MgToss {
  uint8_t phase, balls, hit; float x, y, swing; float bx, by, x0, y0, x1, y1, stuckX, stuckY;
  int32_t t; uint16_t seen; struct { int16_t x, y; uint32_t t; } track[MGT_TRACK];
};
enum : uint8_t { MGL_IDLE, MGL_SPIN, MGL_PAID };
#define MGL_COINS 10           // play coins: every round starts with ten, and none are kept
#define MGL_STRIP 8
struct MgSlots { uint8_t phase, coins, win, run[3]; float pos[3]; int32_t t; };
enum : uint8_t { MGW_NONE, MGW_DIG, MGW_HAT };
struct MgHole { int32_t t, stay; uint8_t kind; bool hit; };
struct MgWhack { MgHole hole[9]; int32_t next; int8_t last; int16_t bopX, bopY; uint32_t bopAt; };
#define MGH_X(i) (123 + ((i) % 3) * 110)
#define MGH_Y(i) (206 + ((i) / 3) * 88)
extern MgFishing mgFis;
extern MgMatch mgMat;
extern MgSurf mgSur;
extern MgRock mgRok;
extern MgToss mgTos;
extern MgSlots mgSlo;
extern MgWhack mgWha;
void mgFishZone(float &lo, float &hi);                 // where the line neither snaps nor slips
void mgCard(int i, int &x, int &y, int &w, int &h);
uint8_t mgReel(int r);                                 // the symbol on the paying row
int mgPadAt(int16_t x, int16_t y);     // which quarter of the pattern ring, or -1
#define MGW_X(i) (((i) % 2) ? 238 : 60)
#define MGW_Y(i) (288 + ((i) / 2) * 56)
#define MGW_W 168
#define MGW_H 48
bool mgMazeWall(int x, int y);
