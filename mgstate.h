#pragma once
#include "minigames.h"
// Where the newer games keep a round, open so that newgames_test can play them.
#define MG_PHOTO 84
#define MGFL_S 50
#define MGFL_Y 86
#define MGFL_X 83
#define MGV_Y 112
#define MGV_X 89
#define MGV_N 48                       // blocks of 6 pixels
struct MgBat { float x, y, hx, hy, tx, ty; uint8_t st; int32_t t; };
struct MgBoulder { float x; int8_t dir; bool on; };       // dir 1: it comes from the left
struct MgCaveState {
  uint8_t map[MGV_N][MGV_N]; bool e[8][8], s[8][8];       // open to the east, to the south
  int n, cell, level; int gx, gy, nx, ny; float k;  // from this cell to that one
  float fx, fy; bool held; int8_t dir; bool moving; int ex, ey;
  float ox, oy; int32_t echo; MgBat bat[4]; int bats; struct { int x, y; bool on; } berry[2];
  int32_t safe, claps, won;
};
struct MgBoardState { float ph, at; int round, n, broke; uint8_t st; int32_t t; };
struct MgTugState { float pos, show; int round, combo; int16_t foe; int32_t beat, per, heave, done, foeT; uint8_t good; bool used, won; };
struct MgBombState { int16_t foe; float k, T; bool mine; int rally, last, round; int32_t fuse, swing, boom, wait; bool atMe; };
// 0 it roars, 1 your turn, 2 won, 3 lost
struct MgRoarState { int round; uint8_t st; int32_t t, over; float goal, best, his; };
struct MgSlideState { MgBoulder b[4]; int32_t next, first, punch, hurt; int8_t side; uint8_t n; int seen; bool hit; };
struct MgEmberState { float s, b, lo, hi; int fires; int32_t done, out, warn; };
struct MgWild { float x, y, v; int16_t dex; int32_t t, stay, poseAt; uint8_t kind; bool on, rare, shot; };   // 0 behind a bush, 1 running, 2 flying
struct MgPinState { float x, y, vx, vy, a[2], w[2]; int32_t up[2], wait, slow, lit[4], hitMs[3], foeMs, held; bool star[3]; int16_t foe; int caught; float foeX; };
struct MgFlipState { uint8_t v[5][5]; bool up[5][5], mark[5][5]; int coins, level, board, left; uint8_t st; int32_t t, hold; int cx, cy; bool down, marked; };
struct MgStackState { float off[200]; int n; float ph, x, y, vy, cam; uint8_t st; int32_t t, squash; float fvx; int combo; };
struct MgSafariState { MgWild w[4]; int32_t next, flash, showMs; int film, stars; uint16_t *pic; bool want, have; int tx, ty; int16_t seenDex; };
struct MgFruit { float x, y, vx, vy; uint8_t kind; bool on, cut; int32_t t; };        // kind 4: a Voltorb
struct MgGate { float x; int y, gap; bool on, done, berry, ate; };
enum : uint8_t { SH_SHOW, SH_MIX, SH_PICK, SH_OPEN };
struct MgSliceState { MgFruit f[12]; int32_t next, boom; int16_t tx[9], ty[9]; uint32_t tt[9]; int n; bool down; int combo; int32_t cut; };
struct MgFlyState { MgGate g[4]; float y, v, next, dist; int32_t safe; bool go; int32_t flap; };
struct MgDittoState { int n, cols, who, level; int16_t dex; bool flip; float tint; uint8_t st; int32_t t; int bad; int32_t badMs; };
// slot[i]: where shell i stands
struct MgShellState { int n, ball, swaps, a, b, level, pick; float at[4]; uint8_t slot[4], st; int32_t t, one; float open; };
// bits: 1 up, 2 right, 4 down, 8 left
struct MgWireState { uint8_t w[5][5]; bool lit[5][5]; int16_t turn[5][5]; int n, level, src, on; uint8_t st; int32_t t; };
enum : uint8_t { MGB_NONE, MGB_PLAIN, MGB_HARD, MGB_CRACKED, MGB_BOOM, MGB_GIFT };
#define MGB_ROWS 6
#define MGB_COLS 9
#define MGB_W 36
#define MGB_H 20
#define MGB_PADDLE 376         // the top of the paddle
struct MgBrickState {
  uint8_t wall[MGB_ROWS][MGB_COLS]; int left, level, hits; int16_t dex;
  float x, tx, v;              // the paddle, where the finger wants it, and its speed
  float bx, by, vx, vy; int32_t held, lonely, bump, wide, won;
  float gx, gy; bool giftOn, heart;
};
extern MgCaveState mgCave;
extern MgBoardState mgBoard;
extern MgTugState mgTug;
extern MgBombState mgBomb;
extern MgRoarState mgRoar;
extern MgSlideState mgSlide;
extern MgEmberState mgEmber;
extern MgPinState mgPin;
extern MgFlipState mgFlip;
extern MgStackState mgStack;
extern MgSafariState mgSafari;
extern MgSliceState mgSlice;
extern MgFlyState mgFly;
extern MgDittoState mgDitto;
extern MgShellState mgShell;
extern MgWireState mgWire;
extern MgBrickState mgBrick;
// ...and what a player can see for themselves
bool mgCaveGo(int x, int y, int dx, int dy);            // is there a way on from this cell
float mgCaveAt(int g, int o);                           // the middle of a cell, from MGV_X or MGV_Y
bool mgWildPose(const MgWild &w);
void mgWildAt(const MgWild &w, int &x, int &y);
float mgTowerX(int i, uint32_t now);
float mgShellX(int slot);
void mgDittoAt(int i, int &x, int &y);
int mgWireCell();
uint8_t mgWireSpin(uint8_t v);
void mgWireFlow();
int mgBrickX(int c);
int mgBrickY(int r);
