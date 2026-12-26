#pragma once
// Sending the framebuffer to the panel, faster than the library does.
//
// The library prepares a piece, sends it, and waits for it before preparing the
// next, so half of every flush is the SPI port sitting idle. Here the next piece
// is prepared WHILE the last one goes out. It also leaves out the corners the
// round glass hides, about a fifth of the pixels.
//
// Same bytes as the library otherwise: same commands, clock and byte order.
// FAST_FLUSH 0 goes back to the library's own flush.
#include <stdint.h>
#include <math.h>

#ifndef FAST_FLUSH
#define FAST_FLUSH 1
#endif

#define PANEL_N 466
#define PANEL_BAND 16          // rows per window; even, as the CO5300 requires
#define PANEL_CHUNK 2048       // pixels per transfer

// The even-aligned columns that show anything in rows y0 .. y0+h-1. One pixel
// of slack beyond the glass, so rounding can never leave a dark edge.
inline void panelSpan(int y0, int h, int &x, int &w) {
  float d0 = fabsf(y0 - 232.5f), d1 = fabsf(y0 + h - 1 - 232.5f);
  float dy = (y0 <= 232 && y0 + h - 1 >= 233) ? 0 : (d0 < d1 ? d0 : d1);
  float s = 234.5f * 234.5f - dy * dy;
  int hw = s > 0 ? (int)ceilf(sqrtf(s)) : 2;
  x = 233 - hw;
  if (x < 0) x = 0;
  x &= ~1;
  w = PANEL_N - 2 * x;
}

// Copies pixels in panel byte order, two at a time. This runs for every pixel of
// every frame, so it asks for O3 itself: the sketch is built for size, and a
// pragma after the #include of this file does not reach it.
inline void __attribute__((optimize("O3")))
panelCopy(uint16_t *d, const uint16_t *s, int n) {
  if ((((uintptr_t)d ^ (uintptr_t)s) & 2) == 0) {
    if (((uintptr_t)s & 2) && n) { *d++ = (uint16_t)((*s << 8) | (*s >> 8)); s++; n--; }
    const uint32_t *q = (const uint32_t *)s;
    uint32_t *o = (uint32_t *)d;
    const uint32_t m = 0x00FF00FF;
#define PANEL_2PX(i) { uint32_t v = q[i]; o[i] = ((v & m) << 8) | ((v >> 8) & m); }
    for (; n >= 8; n -= 8, q += 4, o += 4) { PANEL_2PX(0) PANEL_2PX(1) PANEL_2PX(2) PANEL_2PX(3) }
    for (; n >= 2; n -= 2, q++, o++) PANEL_2PX(0)
#undef PANEL_2PX
    s = (const uint16_t *)q;
    d = (uint16_t *)o;
  }
  for (; n > 0; n--, s++) *d++ = (uint16_t)((*s << 8) | (*s >> 8));
}

// Walks the visible picture and hands it over in panel byte order.
//   Port: window(x, y, w, h); uint16_t *buffer(); submit(n); finish()
// `to` is the picture. With `from`, a slide in progress: `to` has come in part way
// and `from` is leaving: glass pixel c shows `to` at c + offX, or `from`
// where that is off the edge. offX -466..0 comes in from the right, 466..0 from the
// left; offY the same from below and from above.
template <class Port>
void panelSend(Port &p, const uint16_t *to, const uint16_t *from = nullptr,
               int offX = 0, int offY = 0, bool whole = false) {
  for (int y0 = 0; y0 < PANEL_N; y0 += PANEL_BAND) {
    int h = PANEL_N - y0 < PANEL_BAND ? PANEL_N - y0 : PANEL_BAND;
    int x, w;
    panelSpan(y0, h, x, w);
    if (whole) { x = 0; w = PANEL_N; }
    p.window(x, y0, w, h);
    uint16_t *d = p.buffer();
    int n = 0;
    for (int y = y0; y < y0 + h; y++) {
      for (int c = x; c < x + w;) {
        // where this pixel of the glass comes from, and how far that run goes
        const uint16_t *src = to;
        int sx = c, sy = y, run = x + w - c;
        if (from) {
          int tx = c + offX, ty = y + offY;       // in `to` coordinates...
          sx = tx; sy = ty;
          if (tx >= PANEL_N || tx < 0) {          // ...or off its edge: still the old one
            src = from; sx = tx < 0 ? tx + PANEL_N : tx - PANEL_N;
          } else if (ty >= PANEL_N || ty < 0) {
            src = from; sy = ty < 0 ? ty + PANEL_N : ty - PANEL_N;
          }
          if (run > PANEL_N - sx) run = PANEL_N - sx;
        }
        if (run > PANEL_CHUNK - n) run = PANEL_CHUNK - n;
        const uint16_t *s = src + (uint32_t)sy * PANEL_N + sx;
        panelCopy(d + n, s, run);
        n += run;
        c += run;
        if (n == PANEL_CHUNK) { p.submit(n); d = p.buffer(); n = 0; }
      }
    }
    if (n) p.submit(n);
    p.finish();
  }
}

class Arduino_TFT;
bool panelBegin(Arduino_TFT *panel, int hz);      // false = use the library's flush
bool panelReady();
void panelFrame(const uint16_t *fb);
void panelSlide(const uint16_t *to, const uint16_t *from, int offX, int offY);
