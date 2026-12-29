// The brick wall: tilt the board to slide the paddle, and break through to the wild
// Pokemon behind it. Steered like surfing (mgSteer), with a finger if there is no tilt.
// Same rules as minigames2.cpp: time, never frames; and draw in rows.
#include "minigames.h"
#include "mgkit.h"
#include "mgstate.h"
#include "mgtext.h"
#include <Arduino.h>
#include "audio.h"
#include "dex.h"
#include "species.h"
using namespace mk;
extern UiCanvas *gfx;

#define BRK_CY 240             // the round court
#define BRK_R 212
#define BRK_BALL 8
#define BRK_WIDE_MS 12000
MgBrickState mgBrick;

int mgBrickX(int c) { return 62 + c * 38; }
int mgBrickY(int r) { return 98 + r * 22; }
static float half() { return max(33.0f, 47 - mgBrick.level * 1.5f) + (mgBrick.wide > 0 ? 20 : 0); }
static float reach() {                 // how far from the middle the paddle can go
  float d = MGB_PADDLE - BRK_CY;
  return sqrtf(BRK_R * BRK_R - d * d) - half() + 6;
}

static void ballRest() {
  MgBrickState &b = mgBrick;
  b.held = 1300;
  b.vx = b.vy = 0;
  b.giftOn = false;
}
static void buildWall() {
  MgBrickState &b = mgBrick;
  b.left = 0;
  b.dex = 1 + random(DEX_COUNT < 151 ? DEX_COUNT : 151);
  int plan = b.level % 5, rows = min(MGB_ROWS, 4 + b.level / 3);
  for (int r = 0; r < MGB_ROWS; r++)
    for (int c = 0; c < MGB_COLS; c++) {
      uint8_t k = MGB_NONE;
      bool in = true;                  // only where the whole brick is on the court
      for (int q = 0; q < 4; q++) {
        float dx = mgBrickX(c) + (q & 1) * MGB_W - C, dy = mgBrickY(r) + (q >> 1) * MGB_H - BRK_CY;
        in = in && hypotf(dx, dy) < BRK_R - 8;
      }
      bool there = plan == 0 ? true : plan == 1 ? (r + c) % 2 == 0 : plan == 2 ? c % 3 != 1
                 : plan == 3 ? abs(c - 4) + abs(r - 2) != 2 : (r + abs(c - 4)) % 4 != 3;
      if (in && there && r < rows) {
        int luck = random(100);
        k = luck < 7 ? MGB_GIFT : luck < 13 && b.level ? MGB_BOOM
          : luck < 13 + min(40, b.level * 9) ? MGB_HARD : MGB_PLAIN;
        b.left++;
      }
      b.wall[r][c] = k;
    }
  b.lonely = 0;
  ballRest();
}
static void brkStart() {
  mgBrick = MgBrickState();
  mgBrick.x = mgBrick.tx = C;
  mgFresh(3, 1);
  buildWall();
}

static float pace() { return min(0.5f, 0.235f + mgBrick.level * 0.024f + mgBrick.hits * 0.0012f); }
// Keeps the ball at its speed, and never flat: it would cross the court for ever.
static void steady() {
  MgBrickState &b = mgBrick;
  float v = pace(), l = hypotf(b.vx, b.vy);
  if (l < 0.001f) { b.vx = 0; b.vy = -v; return; }
  b.vx *= v / l;
  b.vy *= v / l;
  if (fabsf(b.vy) < v * 0.28f) {
    b.vy = (b.vy < 0 ? -1 : 1) * v * 0.28f;
    b.vx = (b.vx < 0 ? -1 : 1) * v * 0.96f;
  }
}
static void aim() {                    // straight at one of the bricks that are left
  MgBrickState &b = mgBrick;
  int n = random(max(1, b.left));
  for (int r = 0; r < MGB_ROWS; r++)
    for (int c = 0; c < MGB_COLS; c++) {
      if (!b.wall[r][c] || n--) continue;
      b.vx = mgBrickX(c) + MGB_W / 2 - b.bx;
      b.vy = mgBrickY(r) + MGB_H / 2 - b.by;
    }
  // Not steady(): that turns a flat shot upwards, and past the brick it was meant for
  float l = hypotf(b.vx, b.vy);
  if (l < 1) { b.vx = 0; b.vy = l = 1; }
  b.vx *= pace() / l;
  b.vy *= pace() / l;
}
static void launch() {
  mgBrick.held = 0;
  mgBrick.vx = (random(2) ? 1 : -1) * (0.05f + random(60) / 1000.0f);
  mgBrick.vy = -pace();
  steady();
  if (mgBrick.lonely > 8000) aim();
  sfxPlay(SFX_JUMP);
}

static void breakBrick(int r, int c, bool blast) {
  MgBrickState &b = mgBrick;
  uint8_t &k = b.wall[r][c];
  if (!k) return;
  int x = mgBrickX(c) + MGB_W / 2, y = mgBrickY(r) + MGB_H / 2;
  if (k == MGB_HARD && !blast) {       // the first knock only cracks it
    k = MGB_CRACKED;
    burst(x, y, 2, UI_WHITE, UI_TRACK, 0.6f);
    sfxPlay(SFX_TAP);
    return;
  }
  uint8_t was = k;
  k = MGB_NONE;
  b.left--;
  mg.score++;
  burst(x, y, 4, GOLD, ORANGE, 0.7f);
  sfxPlay(was == MGB_BOOM ? SFX_HIT : SFX_TAP);
  if (was == MGB_GIFT && !b.giftOn) { b.giftOn = true; b.gx = x; b.gy = y; b.heart = mg.lives < 3 && random(2); }
  if (was == MGB_BOOM) {
    burst(x, y, 12, ORANGE, UI_WHITE, 1.4f);
    for (int i = max(0, r - 1); i <= min(MGB_ROWS - 1, r + 1); i++)
      for (int j = max(0, c - 1); j <= min(MGB_COLS - 1, c + 1); j++) breakBrick(i, j, true);
  }
}
static void hitWall() {
  MgBrickState &b = mgBrick;
  for (int r = 0; r < MGB_ROWS; r++)
    for (int c = 0; c < MGB_COLS; c++) {
      if (!b.wall[r][c]) continue;
      float x = mgBrickX(c), y = mgBrickY(r), w = MGB_W, h = MGB_H;
      float dx = b.bx - clampf(b.bx, x, x + w), dy = b.by - clampf(b.by, y, y + h);
      if (dx * dx + dy * dy > BRK_BALL * BRK_BALL) continue;
      // off the side it is further out of, for its size
      float ox = (b.bx - x - w / 2) / (w / 2 + BRK_BALL), oy = (b.by - y - h / 2) / (h / 2 + BRK_BALL);
      if (fabsf(ox) > fabsf(oy)) b.vx = ox > 0 ? fabsf(b.vx) : -fabsf(b.vx);
      else b.vy = oy > 0 ? fabsf(b.vy) : -fabsf(b.vy);
      b.hits++;
      b.lonely = 0;
      steady();
      breakBrick(r, c, false);
      return;                          // one at a time; the next is 4 ms away
    }
}

static void brkStep(int dt) {
  MgBrickState &b = mgBrick;
  stepShow(dt);
  if (b.wide > 0) b.wide -= dt;
  if (mgSteer.tilting) {
    b.v += (mgSteer.tx * 0.6f - b.v) * min(1.0f, dt * 0.012f);
    b.x += b.v * dt;
  } else b.x += clampf(b.tx - b.x, -0.95f * dt, 0.95f * dt);
  float to = reach();
  if (b.x < C - to || b.x > C + to) { b.x = clampf(b.x, C - to, C + to); b.v = 0; }
  if (b.won > 0) {
    if ((b.won -= dt) <= 0) { b.level++; b.hits = 0; buildWall(); }
    return;
  }
  if (b.giftOn) {
    b.gy += 0.13f * dt;
    if (b.gy > MGB_PADDLE - 10 && b.gy < MGB_PADDLE + 26 && fabsf(b.gx - b.x) < half() + 14) {
      b.giftOn = false;
      if (b.heart && mg.lives < 3) { mg.lives++; sfxPlay(SFX_LEVEL); }
      else { b.wide = BRK_WIDE_MS; say(mgT(MT_BRICK_WIDE), GOLD); sfxPlay(SFX_EAT); }
    } else if (b.gy > W) b.giftOn = false;
  }
  if (b.held > 0) {
    b.bx = b.x;
    b.by = MGB_PADDLE - BRK_BALL - 1;
    if ((b.held -= dt) <= 0) launch();
    return;
  }
  b.lonely += dt;
  if (b.lonely > 9000 && b.lonely % 3000 < dt) {      // round and round the edge: turn it in
    aim();
  }
  for (int s = 0; s < dt; s += 4) {
    b.bx += b.vx * 4;
    b.by += b.vy * 4;
    float dx = b.bx - C, dy = b.by - BRK_CY, d = hypotf(dx, dy);
    if (d > BRK_R - BRK_BALL && b.by < MGB_PADDLE + 20) {
      dx /= d; dy /= d;
      b.bx = C + dx * (BRK_R - BRK_BALL);
      b.by = BRK_CY + dy * (BRK_R - BRK_BALL);
      float o = b.vx * dx + b.vy * dy;
      if (o > 0) { b.vx -= 2 * o * dx; b.vy -= 2 * o * dy; steady(); }
    }
    if (b.vy > 0 && b.by > MGB_PADDLE - BRK_BALL && b.by < MGB_PADDLE + 8 && fabsf(b.bx - b.x) < half() + BRK_BALL - 2) {
      // where it lands on the paddle says where it goes
      float a = clampf((b.bx - b.x) / half(), -1, 1) * 1.05f, v = pace();
      b.vx = sinf(a) * v;
      b.vy = -cosf(a) * v;
      b.by = MGB_PADDLE - BRK_BALL;
      steady();
      if (b.lonely > 8000) aim();      // the last few are hard to hit: help
      b.bump = 140;
      sfxPlay(SFX_PLAY);
    }
    hitWall();
    if (!b.left) {
      mg.score += 5;
      sayPts(mgT(MT_BRICK_FREE), 5);
      burst(C, 160, 20, GOLD, UI_WHITE, 1.3f);
      sfxPlay(SFX_LEVEL);
      b.won = 1700;
      b.giftOn = false;
      return;
    }
    if (b.by > 442) {
      say(mgT(mg.lives > 1 ? MT_BALL_LOST : MT_GAME_OVER), UI_WHITE);
      loseLife();
      b.wide = 0;
      ballRest();
      return;
    }
  }
  if (b.bump > 0) b.bump -= dt;
}
static void brkTouch(const TouchEv &e) {
  if (e.kind == TouchEv::LAND) return;           // a second finger must not pull
  if (e.kind != TouchEv::UP) mgBrick.tx = e.x;
  if (e.kind == TouchEv::DOWN && mgBrick.held > 0 && mgBrick.held < 1000) launch();
}

static void brkDraw(uint32_t now) {
  static const uint16_t ROW[MGB_ROWS] = { RGB(0xe8685a), RGB(0xf0a04c), RGB(0xf2d35c), RGB(0x6cc07a), RGB(0x5aa4e0), RGB(0xa884dc) };
  MgBrickState &b = mgBrick;
  sky(INKBLACK, INKBLACK, W);
  circ(C, BRK_CY, BRK_R + 6, RGB(0x8f7fc4));
  circ(C, BRK_CY, BRK_R, RGB(0x2a2650));
  for (int i = 0; i < 26; i++) rect(60 + i * 89 % 346, 100 + i * 61 % 280, 3, 3, RGB(0x4a4480));
  int hop = b.won > 0 ? abs((int)(sinf(b.won / 90.0f) * 16)) : 0;
  drawThumb(b.dex, C, 222 - hop, 120, 112, 4);
  for (int r = 0; r < MGB_ROWS; r++)
    for (int c = 0; c < MGB_COLS; c++) {
      uint8_t k = b.wall[r][c];
      if (!k) continue;
      int x = mgBrickX(c), y = mgBrickY(r);
      uint16_t f = k == MGB_HARD || k == MGB_CRACKED ? RGB(0xa9b0c4) : k == MGB_BOOM ? RGB(0xd8433c) : ROW[r];
      rect(x, y, MGB_W, MGB_H, mix(f, INKBLACK, 0.45f));
      rect(x, y, MGB_W - 2, MGB_H - 3, f);
      rect(x, y, MGB_W - 2, 3, mix(f, UI_WHITE, 0.45f));
      if (k == MGB_CRACKED) for (int i = 0; i < 5; i++) rect(x + 9 + i * 4, y + 3 + (i & 1) * 5, 3, 6, INKBLACK);
      if (k == MGB_BOOM) { rect(x + 8, y + 6, 5, 4, UI_WHITE); rect(x + 22, y + 6, 5, 4, UI_WHITE); rect(x + 12, y + 12, 12, 3, UI_WHITE); }
      if (k == MGB_GIFT) { circ(x + MGB_W / 2 - 1, y + 9, 6, UI_WHITE); circ(x + MGB_W / 2 - 1, y + 9, 4, PINK); }
    }
  if (b.giftOn) {
    icon(b.heart ? HEART : SPR_ICON_BERRY_B, (int)b.gx - 16, (int)b.gy - 16, 2);
  }
  int h = (int)half(), x = (int)b.x, dip = b.bump > 0 ? 3 : 0;
  drawMe(b.won > 0 ? PMD_POSE : fabsf(b.v) > 0.05f || fabsf(b.tx - b.x) > 6 ? b.v + (b.tx - b.x) * !mgSteer.tilting < 0 ? PMD_WALKL : PMD_WALKR : PMD_IDLE,
         x, 438, now, 70, 48, 2);
  gfx->fillRoundRect(x - h, MGB_PADDLE + dip, 2 * h, 13, 6, UI_WHITE);
  gfx->fillRoundRect(x - h + 2, MGB_PADDLE + 2 + dip, 2 * h - 4, 9, 4, b.wide > 0 && (b.wide > 2500 || now / 150 & 1) ? GOLD : UI_BAR_BAD);
  if (b.won <= 0) ballPic((int)b.bx, (int)b.by, BRK_BALL + 1);
  cnum(mg.score, 38, 4, UI_WHITE);
  hearts(mg.lives, 74);
  drawBits();
  drawWord(256);
}
extern const MgGame TILT_BRICK = { brkStart, brkStep, brkDraw, brkTouch };

extern const char *const IC_BRICK[16];   // or it would be private to this file
const char *const IC_BRICK[16] = {
  "................",
  "................",
  ".rrrrR.yyyyY....",
  ".rrrrR.yyyyY....",
  "................",
  "....bbbbB.rrrrR.",
  "....bbbbB.rrrrR.",
  "................",
  ".......kk.......",
  "......kwwk......",
  "......kwwk......",
  ".......kk.......",
  "................",
  "...kkkkkkkkkk...",
  "...kRRRRRRRRk...",
  "...kkkkkkkkkk...",
};
