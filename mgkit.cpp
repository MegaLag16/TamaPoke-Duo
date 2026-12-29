// Drawing and scoring that the later mini games share (see mgkit.h).
#include "mgkit.h"
#include "audio.h"
#include "species.h"
#include <Arduino.h>
extern UiCanvas *gfx;

namespace mk {
bool landed(const TouchEv &e) { return e.kind == TouchEv::DOWN || e.kind == TouchEv::LAND; }
bool ticked(int dt) {
  if ((mg.left -= dt) > 0) return true;
  mg.over = true;
  return false;
}
void loseLife() {
  sfxPlay(SFX_HIT);
  if (mg.lives && --mg.lives == 0) mg.over = true;
}

void outlined(const char *s, int y, int z, uint16_t c, int cx) {
  for (int k = -1; k < 2; k += 2) {
    ctext(s, y, z, INKBLACK, cx + k * 2);
    ctext(s, y + k * 2, z, INKBLACK, cx);
  }
  ctext(s, y, z, c, cx);
}
void bubble(const char *s, int x, int y, int z) {
  int w = strlen(s) * 6 * z + 18, h = 8 * z + 12;
  gfx->fillRoundRect(x - w / 2, y, w, h, 9, UI_WHITE);
  gfx->drawRoundRect(x - w / 2, y, w, h, 9, UI_INK);
  ctext(s, y + 7, z, UI_INK, x);
}

static struct { const char *s; uint16_t c; int32_t t; } line = { "", 0, 0 };
void say(const char *s, uint16_t c, int32_t ms) { line = { s, c, ms }; }
void sayPts(const char *s, int pts) {
  static char b[32];
  snprintf(b, sizeof(b), "%s +%d", s, pts);
  say(b, GOLD);
}
bool saying() { return line.t > 0; }
void drawWord(int y, int z) { if (line.t > 0) outlined(line.s, y, z, line.c); }

struct Bit { float x, y, vx, vy; uint16_t c; uint8_t r; bool on; };
static Bit bits[28];
void burst(int x, int y, int n, uint16_t a, uint16_t b, float f) {
  for (Bit &q : bits) {
    if (n <= 0) break;
    if (q.on) continue;
    n--;
    float d = random(628) / 100.0f, v = (0.08f + random(100) / 470.0f) * f;
    q = { (float)x, (float)y, cosf(d) * v, sinf(d) * v - 0.11f, n & 1 ? a : b,
          (uint8_t)(4 + random(7)), true };
  }
}
void stepShow(int dt) {
  if (line.t > 0) line.t -= dt;
  for (Bit &q : bits) {
    if (!q.on) continue;
    q.x += q.vx * dt;
    q.y += q.vy * dt;
    q.vy += 0.0007f * dt;
    if (q.y > W + 14) q.on = false;
  }
}
void drawBits() {
  for (const Bit &q : bits) if (q.on) rect((int)q.x - q.r / 2, (int)q.y - q.r / 2, q.r, q.r, q.c);
}
void mgFresh(int lives, int32_t ms) {
  mg.lives = lives;
  mg.left = ms;
  line.t = 0;
  for (Bit &q : bits) q.on = false;
}

void ballPic(int x, int y, int r) {
  circ(x, y, r, INKBLACK);
  circ(x, y, r - 1, UI_WHITE);
  for (int j = -r + 1; j < -1; j++) {
    int w = (int)sqrtf((float)((r - 1) * (r - 1) - j * j));
    rect(x - w, y + j, w * 2, 1, UI_BAR_BAD);
  }
  rect(x - r + 1, y - 1, 2 * r - 2, r > 12 ? 4 : 2, INKBLACK);
  circ(x, y, max(2, r / 3), INKBLACK);
  circ(x, y, max(1, r / 3 - 2), UI_WHITE);
}
}  // namespace mk
