#pragma once
// Tap feel: the queue between the touch reader and the UI, and the canvas that
// knows which button is under the finger.
#include <atomic>
#include "Arduino_GFX_Library.h"
#include "display.h"
#include "pin_config.h"

// ---- switches. Each can be turned off on its own if it misbehaves on a board.
#define TAP_REDRAW 1        // redraw at once after a tap instead of on the next tick
#define PRESS_HIGHLIGHT 1   // darken the button under the finger
#define SLIDE_MS 160        // a swipe slides the next screen in; 0 = just show it
// (DEFER_SAVES lives in pet.h, next to the code it changes)

#define TAP_SLOP 40         // drift allowed for a tap anywhere
#define TAP_SLOP_BTN 60     // ...and when the finger is still on the same button
#define TOUCH_POLL_MS 20
#define BAG_POLL_MS 10      // ...while hammering the bag: shorter gaps between taps count
#define TOUCH_FINGERS 2     // what the chip can tell apart
#define TOUCH_JUMP 130      // further than this in one read is a different finger
#define TOUCH_RELEASE_READS 2   // empty reads in a row before believing a lift

struct TouchEv {
  // LAND: another finger came down while the first was busy. Only the tapping
  // games want it; gestures follow DOWN .. UP alone.
  enum Kind : uint8_t { DOWN, MOVE, UP, LAND } kind;
  int16_t x, y;
  uint32_t t;               // when it HAPPENED, not when the loop got to it
};

// One writer (the touch task), one reader (the loop), no lock.
class TouchQueue {
public:
  static const uint8_t N = 32;
  // MOVE gives way early so that a finger dragging through a long stall can
  // never use up the room its own UP needs.
  bool push(const TouchEv &e) {
    uint8_t h = head.load(std::memory_order_relaxed);
    uint8_t used = (uint8_t)(h - tail.load(std::memory_order_acquire));
    if (used >= (e.kind == TouchEv::MOVE ? N - 8 : N)) return false;
    q[h % N] = e;
    head.store((uint8_t)(h + 1), std::memory_order_release);
    return true;
  }
  bool pop(TouchEv &e) {
    uint8_t t = tail.load(std::memory_order_relaxed);
    if (t == head.load(std::memory_order_acquire)) return false;
    e = q[t % N];
    tail.store((uint8_t)(t + 1), std::memory_order_release);
    return true;
  }
  bool empty() const { return head.load() == tail.load(); }
private:
  TouchEv q[N];
  std::atomic<uint8_t> head{0}, tail{0};
};

void drawVolumeBar();       // over every screen; in the sketch
void drawSpeedReadout();
inline int gSlidesAsked = 0;   // for the tests

// Every button in this UI is a fillRoundRect, so the canvas remembers the ones
// drawn this frame rather than each screen keeping a second copy of its layout.
// Topmost wins, so a dialog hides the buttons it covers. Round rects that are
// NOT buttons are drawn inside a NoPress scope.
class UiCanvas : public Arduino_Canvas {
public:
  struct Rect { int16_t x, y, w, h, r; bool button; };
  using Arduino_Canvas::Arduino_Canvas;

  void fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c) {
    note(x, y, w, h, r);
    Arduino_Canvas::fillRoundRect(x, y, w, h, r, c);
  }
  void drawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c) {
    note(x, y, w, h, r);     // the main buttons are outline-only at night
    Arduino_Canvas::drawRoundRect(x, y, w, h, r, c);
  }
  void fillScreen(uint16_t c) { clearButtons(); Arduino_Canvas::fillScreen(c); }
  // A page: a round sheet on black. Paints only the black the sheet leaves, since
  // filling the whole screen first cost as much again as the sheet.
  void page(int16_t x, int16_t y, int16_t r, uint16_t c) {
    clearButtons();
    int hw = 0;
    for (int dy = r; dy >= 0; dy--) {
      while (hw < r && (hw + 1) * (hw + 1) + dy * dy <= r * r + r) hw++;
      pageRow(y - dy, x - hw, 2 * hw + 1, c);
      if (dy) pageRow(y + dy, x - hw, 2 * hw + 1, c);
    }
    if (y - r > 0) fillRect(0, 0, LCD_WIDTH, y - r, RGB565_BLACK);
    if (y + r + 1 < LCD_HEIGHT) fillRect(0, y + r + 1, LCD_WIDTH, LCD_HEIGHT - y - r - 1, RGB565_BLACK);
  }
  // The library fills a circle in columns, which walks PSRAM a row at a time and
  // is the slowest way through it. The big ones here are whole screens.
  void fillCircle(int16_t x, int16_t y, int16_t r, uint16_t c) {
    if (r < 40) { Arduino_Canvas::fillCircle(x, y, r, c); return; }
    int hw = 0;                 // half width, growing towards the middle row
    for (int dy = r; dy >= 0; dy--) {
      while (hw < r && (hw + 1) * (hw + 1) + dy * dy <= r * r + r) hw++;
      fillRect(x - hw, y - dy, 2 * hw + 1, 1, c);
      if (dy) fillRect(x - hw, y + dy, 2 * hw + 1, 1, c);
    }
  }
#ifdef ESP32
  // Everything solid ends up here. Two pixels a write instead of one.
  void __attribute__((optimize("O3")))
  writeFillRectPreclipped(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) override {
    if (!_framebuffer) return;
    const uint32_t two = color | ((uint32_t)color << 16);
    uint16_t *row = _framebuffer + (uint32_t)y * LCD_WIDTH + x;
    for (; h > 0; h--, row += LCD_WIDTH) {
      uint16_t *p = row;
      int n = w;
      if (((uintptr_t)p & 2) && n > 0) { *p++ = color; n--; }
      uint32_t *q = (uint32_t *)p;
      for (; n >= 2; n -= 2) *q++ = two;
      if (n) *(uint16_t *)q = color;
    }
  }
#endif
  void clearButtons() { n = 0; }
  // for a control that is not a round rect of its own
  void addButton(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r) { note(x, y, w, h, r); }

  // The button under a point, as last drawn.
  bool buttonAt(int16_t x, int16_t y, Rect *out = nullptr) const {
    for (int i = n - 1; i >= 0; i--) {
      if (!inside(rc[i], x, y)) continue;
      if (rc[i].button && out) *out = rc[i];
      return rc[i].button;
    }
    return false;
  }
  static bool inside(const Rect &r, int16_t x, int16_t y) {
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
  }

  void press(int16_t x, int16_t y) { px0 = x; py0 = y; pressed = true; }
  void unpress() { pressed = false; }
  bool isPressed() const { return pressed; }

  void flush(bool force = false) override {
    Rect r;
    if (PRESS_HIGHLIGHT && pressed && buttonAt(px0, py0, &r)) darken(r);
    drawVolumeBar();
    drawSpeedReadout();
    uint32_t t0 = millis();
    drawMs = t0 - frameStart;
#ifdef ESP32
    if (panelReady()) {
      if (slideX || slideY) slide();
      panelFrame(_framebuffer);
    } else
#endif
    Arduino_Canvas::flush(force);
    slideX = slideY = 0;
    sendMs = millis() - t0;
  }

  // ---- timing, for the readout
  void frameBegins() { frameStart = millis(); }
  uint32_t drawMs = 0, sendMs = 0;

  // ---- sliding from one screen to the next
  // Call BEFORE the new screen is drawn: it keeps a copy of what is showing, and
  // the next flush() slides over it. x/y: +1 = the finger moved right / down.
  void slideFrom(int x, int y) {
    if (!SLIDE_MS || !panelReadyHere()) return;
    if (!kept) kept = (uint16_t *)ps_malloc(PANEL_N * PANEL_N * 2);
    if (!kept) return;                         // no memory: it just appears
    memcpy(kept, getFramebuffer(), PANEL_N * PANEL_N * 2);
    gSlidesAsked++;
    slideX = x;
    slideY = y;
  }
  void slideCancel() { slideX = slideY = 0; }
  bool sliding() const { return slideX || slideY; }

  uint8_t noPress = 0;

private:
  uint32_t frameStart = 0;
  uint16_t *kept = nullptr;
  int8_t slideX = 0, slideY = 0;
#ifdef ESP32
  static bool panelReadyHere() { return panelReady(); }
  // Paced by the clock, so a slow board shows fewer steps, not a longer slide.
  void slide() {
    uint32_t t0 = millis(), t;
    while ((t = millis() - t0) < SLIDE_MS) {
      float left = 1.0f - (float)(t + 10) / SLIDE_MS;
      if (left <= 0) break;
      int off = (int)(PANEL_N * left * left);      // fast, then settling
      panelSlide(_framebuffer, kept, slideX * off, slideY * off);
    }
  }
#else
  static bool panelReadyHere() { return true; }    // so tests can see it asked for
#endif
  void pageRow(int y, int x, int w, uint16_t c) {
    if (x > 0) fillRect(0, y, x, 1, RGB565_BLACK);
    fillRect(x, y, w, 1, c);
    if (x + w < LCD_WIDTH) fillRect(x + w, y, LCD_WIDTH - x - w, 1, RGB565_BLACK);
  }
  static const int MAXR = 64;
  Rect rc[MAXR];
  int n = 0;
  int16_t px0 = 0, py0 = 0;
  bool pressed = false;

  void note(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r) {
    if (w < 40 || h < 24) return;               // bars and chips
    if (n && rc[n - 1].x == x && rc[n - 1].y == y && rc[n - 1].w == w && rc[n - 1].h == h)
      return;                                   // the outline of the one just filled
    if (n >= MAXR) return;
    rc[n++] = { x, y, w, h, r, !noPress && h <= 80 && w <= 420 };
  }

  void darken(const Rect &b) {
    uint16_t *fb = getFramebuffer();
    if (!fb) return;
    for (int j = 0; j < b.h; j++) {
      int yy = b.y + j;
      if (yy < 0 || yy >= LCD_HEIGHT) continue;
      // follow the rounded corners, or the background behind them darkens too
      int in = 0, ry = j < b.r ? b.r - j : (j >= b.h - b.r ? j - (b.h - b.r) + 1 : 0);
      while (ry && in < b.r && (b.r - in) * (b.r - in) + ry * ry > b.r * b.r) in++;
      for (int xx = b.x + in; xx < b.x + b.w - in; xx++) {
        if (xx < 0 || xx >= LCD_WIDTH) continue;
        uint16_t &p = fb[(uint32_t)yy * LCD_WIDTH + xx];
        p = ((p >> 1) & 0x7BEF) + ((p >> 2) & 0x39E7);   // 3/4 brightness
      }
    }
  }
};

struct NoPress {
  UiCanvas *c;
  explicit NoPress(UiCanvas *g) : c(g) { c->noPress++; }
  ~NoPress() { c->noPress--; }
};
