// Seven more mini games: fishing, pairs, surfing, rock smashing, ball
// tossing, slots and whack-a-Diglett. The rules at the top of minigames.cpp hold
// here too: time, never frames; and draw in rows. minigames.cpp owns the picker,
// the results and the clock, and calls these through MG_MORE.
#include "minigames.h"
#include "mgkit.h"
#include <Arduino.h>
#include "audio.h"
#include "dex.h"
#include "i18n.h"
#include "species.h"

using namespace mk;
extern UiCanvas *gfx;

MgFishing mgFis;
MgMatch mgMat;
MgSurf mgSur;
MgRock mgRok;
MgToss mgTos;
MgSlots mgSlo;
MgWhack mgWha;

static const uint16_t SEA = RGB(0x4f9fc8), SEA_DEEP = RGB(0x2f6f9c), FOAM = RGB(0xe6f4fa),
                      WOOD = RGB(0xb07a45), WOOD_DARK = RGB(0x7e5530);

static const char *const IC_FISHY[16] = {
  "................",
  "................",
  "................",
  "................",
  ".....bbbbb......",
  "...bbbbbbbbb..B.",
  "..bbbbbbbbbbbBB.",
  ".bbkbbbbBbbbbBB.",
  ".bbbbbbbBBbbbBB.",
  "..wwwwbbBbbbbBB.",
  "...wwwwwwbbb..B.",
  ".....wwww.......",
  "................",
  "................",
  "................",
  "................",
};
static const char *const IC_FOSSIL[16] = {
  "................",
  ".....yyyyyy.....",
  "...yyYYYYYYyy...",
  "..yYYyyyyyyYYy..",
  "..yYyyYYYYyyYy..",
  ".yYyyYyyyyYyyYy.",
  ".yYyYyyYYyyYyYy.",
  ".yYyYyYyyYyYyYy.",
  ".yYyYyYyyyyYyYy.",
  ".yYyyYyYYYYyyYy.",
  "..yYyyyyyyyyYy..",
  "..yYYyyyyyyYYy..",
  "...yyYYYYYYyy...",
  ".....yyyyyy.....",
  "................",
  "................",
};
static const char *const IC_GEM[16] = {
  "................",
  "................",
  "...pppppppppp...",
  "..pwwprrrrprrp..",
  ".pwwprrrrrrprrp.",
  ".ppppppppppppppp",
  "..prrprrrrprrR..",
  "...prrprrprrR...",
  "....prrpprrR....",
  ".....prrrrR.....",
  "......prrR......",
  ".......pR.......",
  "................",
  "................",
  "................",
  "................",
};
static const char *const IC_NUGGET[16] = {
  "................",
  "................",
  "................",
  ".....YYYYY......",
  "...YYffffYY.....",
  "..YffwwfffYYY...",
  "..YfwwffffffYY..",
  ".YffwffffffffY..",
  ".YfffffffYfffYY.",
  ".YYfffffYYffffY.",
  "..YYffffffffYYY.",
  "...YYYfffffYY...",
  ".....YYYYYYY....",
  "................",
  "................",
  "................",
};
static const char *const IC_SEVEN[16] = {
  "................",
  "..RRRRRRRRRRRR..",
  "..RrrrrrrrrrrR..",
  "..RrwwrrrrrrrR..",
  "..RRRRRRRrrrRR..",
  "........RrrrR...",
  ".......RrrrR....",
  ".......RrrrR....",
  "......RrrrR.....",
  "......RrrrR.....",
  ".....RrrrR......",
  ".....RrrrR......",
  ".....RrrrR......",
  ".....RRRRR......",
  "................",
  "................",
};
static const char *const IC_ZAP[16] = {
  "................",
  "........YYYY....",
  ".......YffY.....",
  "......YffY......",
  ".....YffY.......",
  "....YffYYYYY....",
  "...YffffffY.....",
  "...YYYYffY......",
  "......YfY.......",
  ".....YfY........",
  ".....YY.........",
  "....YY..........",
  "....Y...........",
  "................",
  "................",
  "................",
};
static const char *const IC_LEAFY[16] = {
  "................",
  "..........GGGG..",
  ".......GGGgggG..",
  ".....GGgggggGG..",
  "....GgggggGggG..",
  "...GggggGGgggG..",
  "...GgggGggggG...",
  "..GgggGggggG....",
  "..GggGgggGG.....",
  "..GgGggGG.......",
  "..GGGGG.........",
  ".GG.............",
  ".G..............",
  "................",
  "................",
  "................",
};
static const char *const IC_WATER[16] = {
  "................",
  ".......N........",
  "......NbN.......",
  "......NbN.......",
  ".....NbbbN......",
  "....NbbbbbN.....",
  "....NbbbbbN.....",
  "...NbwbbbbbN....",
  "...NbwbbbbbN....",
  "...NbwwbbbbN....",
  "....NbbbbbN.....",
  ".....NNNNN......",
  "................",
  "................",
  "................",
  "................",
};

// "Score, hearts, clock" as every timed game shows them.
static void head(bool lives, int32_t whole, uint16_t c = UI_INK) {
  cnum(mg.score, 30, 4, c);
  if (lives) hearts(mg.lives, 78);
  bar(lives ? 96 : 72, (float)mg.left / whole);
}
// ---------- fishing ----------
#define FIS_MS 60000
#define FIS_BITE_MS 850
// what is in the water, and what it is worth
static const struct { int16_t dex; uint8_t worth; } CATCH[] = {
  {129, 1}, {118, 1}, {60, 1}, {98, 1}, {72, 1}, {129, 1},
  {116, 2}, {120, 2}, {90, 2}, {86, 2}, {54, 2},
  {131, 3}, {147, 3}, {130, 3},
};
void mgFishZone(float &lo, float &hi) {
  static const float HALF[4] = { 0.24f, 0.24f, 0.19f, 0.15f };
  lo = 0.55f - HALF[mgFis.worth];
  hi = 0.55f + HALF[mgFis.worth];
}
static void fisCast() {
  mgFis.phase = MGF_WAIT;
  mgFis.t = -600;                     // the line is still in the air
  mgFis.wait = 1300 + random(2600);
  mgFis.nib = 500 + random(700);
}
static void fisStart() {
  mgFis = MgFishing();
  mg.left = FIS_MS;
  fisCast();
}
static void fisLose(bool soon) {
  mgFis.phase = MGF_LOST;
  mgFis.soon = soon;
  mgFis.t = 0;
  sfxPlay(SFX_DENY);
}
static void fisStep(int dt) {
  MgFishing &f = mgFis;
  if (!ticked(dt)) return;
  f.t += dt;
  switch (f.phase) {
    case MGF_WAIT:
      if (f.t >= f.wait) {
        auto &c = CATCH[random(sizeof(CATCH) / sizeof(CATCH[0]))];
        f.dex = c.dex;
        f.worth = c.worth;
        f.phase = MGF_BITE;
        f.t = 0;
        sfxPlay(SFX_PAD4);
      } else if (f.t > f.nib + 200) f.nib = f.t + 500 + random(900);
      break;
    case MGF_BITE:
      if (f.t > FIS_BITE_MS) fisLose(false);
      break;
    case MGF_REEL: {
      if ((f.pullMs -= dt) <= 0) {    // the fish changes its mind
        f.pullMs = 450 + random(500);
        f.pull = (random(201) - 100) * 0.0000018f * (1 + f.worth);
      }
      f.ten = clampf(f.ten + ((f.hold ? 0.00062f : -0.00058f) + f.pull) * dt, 0, 1);
      float lo, hi;
      mgFishZone(lo, hi);
      bool in = f.ten >= lo && f.ten <= hi;
      f.prog = clampf(f.prog + (in ? dt / (1500.0f + 600 * f.worth) : -dt / 7000.0f), 0, 1);
      // at either end the line gives, but not at once
      f.strain = f.ten > 0.97f || f.ten < 0.03f ? f.strain + dt : 0;
      if (f.prog >= 1) {
        f.phase = MGF_CAUGHT;
        f.t = 0;
        mg.score += f.worth;
        pop(C, 188, f.worth);
        sfxPlay(f.worth > 2 ? SFX_MEDAL : SFX_LEVEL);
      } else if (f.strain > 700) fisLose(false);
      break;
    }
    case MGF_CAUGHT: if (f.t > 1300) fisCast(); break;
    case MGF_LOST: if (f.t > 1000) fisCast(); break;
  }
}
static void fisTouch(const TouchEv &e) {
  MgFishing &f = mgFis;
  if (e.kind == TouchEv::UP) { f.hold = false; return; }
  if (e.kind == TouchEv::LAND) return;
  if (e.kind == TouchEv::DOWN) {
    if (f.phase == MGF_WAIT && f.t > 0) fisLose(true);
    else if (f.phase == MGF_BITE) {
      f.phase = MGF_REEL;
      f.t = 0;
      f.ten = 0.4f;
      f.prog = f.pull = 0;
      f.pullMs = 500;
      f.strain = 0;
      sfxPlay(SFX_JUMP);
    }
  }
  f.hold = true;
}
static void line(int x0, int y0, int x1, int y1, int w, uint16_t c) {
  int n = max(abs(x1 - x0), abs(y1 - y0));
  for (int i = 0; i <= n; i++) rect(x0 + (x1 - x0) * i / max(n, 1), y0 + (y1 - y0) * i / max(n, 1), w, w, c);
}
static void fisDraw(uint32_t now) {
  MgFishing &f = mgFis;
  sky(DAY_TOP, DAY_BOT, 214);
  // far shore, then the water
  for (int i = 0; i < 9; i++) circ(20 + i * 56, 214, 20 + (i * 7) % 13, RGB(0x8fc39a));
  for (int y = 214; y < W; y += 12) rect(0, y, W, 12, mix(SEA, SEA_DEEP, (y - 214) / 252.0f));
  for (int i = 0; i < 16; i++) {
    int x = (int)((now / (30 + i % 5 * 8) + i * 97) % 560) - 50;
    rect(x, 228 + i * 13, 26 + i % 4 * 9, 3, RGB(0x8fc8e2));
  }
  // the jetty, with the angler on it
  for (int x : { 34, 104 }) rect(x, 262, 12, 60, WOOD_DARK);
  rect(0, 248, 150, 16, WOOD);
  rect(0, 262, 150, 4, WOOD_DARK);
  for (int x : { 30, 74, 118 }) rect(x, 248, 2, 14, WOOD_DARK);
  bool reel = f.phase == MGF_REEL;
  drawMe(f.phase == MGF_CAUGHT ? PMD_POSE : f.phase == MGF_LOST ? PMD_HURT : PMD_IDLE, 86, 254, now, 104, 96, 3);
  int bx = 300, by = 292 + (int)(sinf(now / 380.0f) * 3);
  if (reel) {
    bx = 320 - (int)(f.prog * 130) + (int)(sinf(now / 110.0f) * 7);
    by = 296;
  } else if (f.phase == MGF_WAIT && f.t < 0) {
    float k = 1 + f.t / 600.0f;
    bx = 176 + (int)(124 * k);
    by = 170 + (int)(122 * k * k);
  }
  int tipX = 176, tipY = reel ? 172 + (int)(f.ten * 26) : 158;
  line(116, 226, tipX, tipY, 4, WOOD_DARK);
  if (f.phase != MGF_CAUGHT) {
    bool snapped = f.phase == MGF_LOST && !f.soon;
    line(tipX + 2, tipY + 2, snapped ? tipX + 16 : bx, snapped ? tipY + 50 : by - 8, 2,
         reel && f.strain ? UI_BAR_BAD : UI_WHITE);
  }
  if (reel) {
    // a shadow under the splashing
    for (int j = -10; j <= 10; j++) rect(bx - 30 + j * j / 5, by + 18 + j, 60 - 2 * (j * j / 5), 1, SEA_DEEP);
    for (int k = 0; k < 5; k++)
      circ(bx - 24 + k * 12, by - (int)((now / 5 + k * 23) % 26), 4, FOAM);
  } else if (f.phase == MGF_WAIT || f.phase == MGF_BITE) {
    int dip = f.phase == MGF_BITE ? 14 : f.t > f.nib && f.t < f.nib + 180 ? 4 : 0;
    if (f.t > 0) {
      int r = (int)(now / 30 % 26);
      for (int s = -1; s < 2; s += 2) rect(bx + s * (12 + r) - 6, by + 8, 12, 2, FOAM);
    }
    circ(bx, by + dip, 11, UI_WHITE);
    for (int j = -11; j < 0; j++) {
      int k = (int)sqrtf(132.0f - j * j);
      rect(bx - k, by + dip + j, 2 * k + 1, 1, UI_BAR_BAD);
    }
    rect(bx - 2, by + dip - 18, 4, 9, UI_INK);
    if (f.t > 0) rect(bx - 16, by + 9, 33, 14, mix(SEA, SEA_DEEP, 0.36f));   // the water in front of it
    if (f.phase == MGF_BITE) {
      circ(bx, by - 62, 28, UI_WHITE);
      ctext("!", by - 76, 4, UI_BAR_BAD, bx + 2);
    }
  }
  if (f.phase == MGF_CAUGHT) {
    circ(C, 280, 78, UI_WHITE);
    ring(C, 280, 78, 4, f.worth > 2 ? GOLD : BLUE);
    if (!drawThumb(f.dex, C, 332, 110, 100, 3)) icon(IC_FISHY, C - 40, 240, 5);
    ctext(DEX_TBL[f.dex].name, 372, 2, UI_WHITE);
  } else if (reel) {
    float lo, hi;
    mgFishZone(lo, hi);
    const int X = 113, Y = 366, L = 240;
    rect(X - 4, Y - 4, L + 8, 28, UI_INK);
    rect(X, Y, L, 20, RGB(0xe9a08e));
    rect(X + (int)(lo * L), Y, (int)((hi - lo) * L), 20, UI_BAR_OK);
    rect(X + (int)(f.ten * (L - 8)), Y - 8, 8, 36, UI_WHITE);
    rect(X + (int)(f.ten * (L - 8)) + 2, Y - 6, 4, 32, UI_INK);
    bar(402, f.prog, 160);
    if (f.t < 1800 || !f.hold) ctext(T(S_MG_REEL), 336, 2, UI_WHITE);
  } else if (f.phase == MGF_LOST) ctext(T(f.soon ? S_MG_SOON : S_MG_AWAY), 356, 3, UI_WHITE);
  else if (mg.score < 3) ctext(T(S_MG_HOOK), 362, 2, UI_WHITE);
  head(false, FIS_MS);
  drawPops(UI_INK);
}

// ---------- pairs ----------
#define MAT_MS 60000
#define MAT_TURN 130
static const uint8_t MAT_COLS[4] = { 3, 4, 4, 4 }, MAT_ROWS[4] = { 2, 2, 3, 4 };
static const uint8_t MAT_W[4] = { 92, 78, 74, 66 }, MAT_H[4] = { 108, 104, 84, 66 };
void mgCard(int i, int &x, int &y, int &w, int &h) {
  int l = mgMat.level, g = l > 2 ? 6 : 8, c = MAT_COLS[l], r = MAT_ROWS[l];
  w = MAT_W[l];
  h = MAT_H[l];
  x = C - (c * (w + g) - g) / 2 + i % c * (w + g);
  y = 254 - (r * (h + g) - g) / 2 + i / c * (h + g);
}
static void matDeal(int level) {
  MgMatch &m = mgMat;
  m.level = level > 3 ? 3 : level;
  m.n = MAT_COLS[m.level] * MAT_ROWS[m.level];
  m.a = m.b = -1;
  m.left = m.n / 2;
  m.t = -(900 + m.n * 90);            // face up for a moment first
  for (int i = 0; i < m.left; i++) {
    bool again = true;
    while (again) {
      m.dex[i] = 1 + random(151);
      again = m.pics && !thumbs.get(m.dex[i]);
      for (int k = 0; k < i; k++) again |= m.dex[k] == m.dex[i];
    }
    m.face[i * 2] = m.face[i * 2 + 1] = i;
  }
  for (int i = m.n - 1; i > 0; i--) {
    int k = random(i + 1);
    uint8_t s = m.face[i];
    m.face[i] = m.face[k];
    m.face[k] = s;
  }
  for (int i = 0; i < 16; i++) { m.st[i] = MGC_DOWN; m.turn[i] = MAT_TURN; }
}
static void matStart() {
  mgMat = MgMatch();
  int have = 0;
  for (int d = 1; d <= 151; d++) have += thumbs.get(d) != nullptr;
  mgMat.pics = have >= 12;            // else the cards show icons
  matDeal(0);
  mg.left = MAT_MS;
}
static void matFlip(int i, uint8_t to) {
  mgMat.st[i] = to;
  mgMat.turn[i] = 0;
}
static void matBack() {               // two that did not match
  matFlip(mgMat.a, MGC_DOWN);
  matFlip(mgMat.b, MGC_DOWN);
  mgMat.a = mgMat.b = -1;
}
static void matStep(int dt) {
  MgMatch &m = mgMat;
  if (m.t < 0) {                      // looking is free; the clock waits
    if ((m.t += dt) >= 0) for (int i = 0; i < m.n; i++) m.turn[i] = 0;
    return;
  }
  if (!ticked(dt)) return;
  m.t += dt;
  for (int i = 0; i < m.n; i++) if (m.turn[i] < MAT_TURN) m.turn[i] += dt;
  if (m.b >= 0 && m.t > 750) matBack();
  if (!m.left && m.t > 800) matDeal(m.level + 1);
}
static void matTouch(const TouchEv &e) {
  MgMatch &m = mgMat;
  if (!landed(e) || m.t < 0 || !m.left) return;
  for (int i = 0; i < m.n; i++) {
    int x, y, w, h;
    mgCard(i, x, y, w, h);
    if (!inBox(e.x, e.y, x - 3, y - 3, w + 6, h + 6)) continue;
    if (m.st[i] != MGC_DOWN) return;
    if (m.b >= 0) matBack();          // no need to wait for them to turn back
    if (m.st[i] != MGC_DOWN) return;
    matFlip(i, MGC_UP);
    if (m.a < 0) { m.a = i; sfxPlay(SFX_TAP); return; }
    m.t = 0;
    if (m.face[m.a] != m.face[i]) { m.b = i; sfxPlay(SFX_PAD1); return; }
    m.st[m.a] = m.st[i] = MGC_GONE;
    m.a = -1;
    mg.score++;
    m.left--;
    pop(x + w / 2, y + 10, 1);
    sfxPlay(m.left ? SFX_PLAY : SFX_LEVEL);
    return;
  }
}
static void matDraw(uint32_t now) {
  static const char *const *const PIC[8] = { SPR_ICON_FOOD, SPR_ICON_BERRY_B, SPR_ICON_CANDY, IC_ZAP,
                                             IC_LEAFY, IC_GEM, IC_FOSSIL, IC_WATER };
  MgMatch &m = mgMat;
  gfx->page(C, C, 231, RGB(0x4f8f74));
  for (int i = 0; i < m.n; i++) {
    int x, y, w, h;
    mgCard(i, x, y, w, h);
    bool up = m.t < 0 || m.st[i] != MGC_DOWN, gone = m.st[i] == MGC_GONE;
    int turn = m.turn[i];
    if (turn < MAT_TURN) {            // edge on halfway round
      if (turn < MAT_TURN / 2) up = !up || gone;
      int v = max(6, w * abs(turn * 2 - MAT_TURN) / MAT_TURN);
      x += (w - v) / 2;
      w = v;
    }
    if (gone && m.left && turn >= MAT_TURN) {   // matched: just a faint print
      rect(x + 4, y + 4, w - 8, h - 8, RGB(0x47836a));
      continue;
    }
    rect(x + 3, y, w - 6, h, UI_INK);
    rect(x, y + 3, w, h - 6, UI_INK);
    rect(x + 3, y + 3, w - 6, h - 6, up ? UI_BG_DAY : UI_BAR_BAD);
    if (w < 50) continue;
    int cx = x + w / 2, cy = y + h / 2;
    if (!up) {
      rect(x + 7, y + 7, w - 14, h - 14, RGB(0xc8402c));
      circ(cx, cy, 18, UI_INK);
      circ(cx, cy, 15, UI_WHITE);
      rect(cx - 15, cy - 2, 31, 4, UI_INK);
      circ(cx, cy, 5, UI_INK);
      circ(cx, cy, 3, UI_WHITE);
    } else if (!m.pics || !drawThumb(m.dex[m.face[i]], cx, cy + min(w, h) / 2 - 7, w - 14, min(w, h) - 14, 3))
      icon(PIC[m.face[i]], cx - 24, cy - 24, 3);
  }
  ctext(m.t < 0 ? T(S_MG_WATCH) : !m.left ? T(S_MG_NICE) : "", 92 - (m.level > 2 ? 8 : 0), 2, GOLD);
  head(false, MAT_MS, UI_WHITE);
  drawPops(GOLD);
}

// ---------- surfing ----------
#define SUR_MS 45000
#define SUR_Y 344
static int surLane(int l) { return 93 + l * 70; }
static void surStart() {
  mgSur = MgSurf();
  mgSur.x = mgSur.tx = C;
  mgSur.v = 0.17f;
  mgSur.next = 420;
  mgSur.lane = 2;
  mg.left = SUR_MS;
  mg.lives = 3;
}
static void surRow() {
  MgSurf &s = mgSur;
  float at = s.next;
  s.next += 190 + s.v * 150;
  auto put = [&](float x, uint8_t kind, bool scores) {
    for (MgSea &o : s.o) if (!o.on) { o = { x, at, kind, true, false, scores }; return; }
  };
  if (++s.rows % 4 == 0) {            // a wave to ride over
    put(surLane(random(4)) + 35, MGS_WAVE, false);
    return;
  }
  // two lanes are always open, never far from the last two
  s.lane = clampi(s.lane + random(5) - 2, 0, 3);
  bool any = false;
  for (int l = 0; l < 5; l++) {
    if (l == s.lane || l == s.lane + 1) continue;
    if (random(100) < 45 + min(30, (int)s.rows) || (!any && l >= 3)) {
      put(surLane(l) + random(17) - 8, random(2) ? MGS_ROCK : MGS_ROCK2, !any);
      any = true;
    }
  }
}
static void surStep(int dt) {
  MgSurf &s = mgSur;
  if (!ticked(dt)) return;
  s.stun -= dt;
  s.v = min(0.34f, s.v + dt * 0.0000042f);
  s.dist += s.v * dt;
  if (mgSteer.tilting) {
    s.vx += (mgSteer.tx * 0.44f - s.vx) * min(1.0f, dt * 0.009f);
    s.x += s.vx * dt;
  } else {
    float d = clampf(s.tx - s.x, -0.46f * dt, 0.46f * dt);
    s.x += d;
    s.vx = d / dt;
  }
  if (s.x < 72 || s.x > 394) { s.x = clampf(s.x, 72, 394); s.vx = 0; }
  if (s.y > 0 || s.vy > 0) {
    s.y += s.vy * dt;
    s.vy -= 0.0019f * dt;
    if (s.y <= 0) s.y = s.vy = 0;
  }
  if (s.dist + 460 > s.next) surRow();
  for (MgSea &o : s.o) {
    if (!o.on) continue;
    float y = SUR_Y - (o.at - s.dist), dx = fabsf(o.x - s.x);
    if (!o.done && y > SUR_Y - 26) {
      if (o.kind == MGS_WAVE) {
        if (y > SUR_Y - 6) {
          o.done = true;
          if (dx < 62) {
            mg.score += 2;
            pop((int)s.x, SUR_Y - 90, 2);
            s.vy = 0.5f;
            sfxPlay(SFX_JUMP);
          }
        }
      } else if (dx < 44 && y < SUR_Y + 24 && s.y < 20 && s.stun <= 0) {
        o.done = true;
        s.stun = 1100;
        for (MgSea &q : s.o) if (q.on && q.at == o.at) q.scores = false;   // that row is not earned
        loseLife();
      } else if (y > SUR_Y + 26) {
        o.done = true;
        if (o.scores) { mg.score++; sfxPlay(SFX_TAP); }
      }
    }
    if (y > W + 40) o.on = false;
  }
}
static void surTouch(const TouchEv &e) {
  if (e.kind != TouchEv::LAND && e.kind != TouchEv::UP) mgSur.tx = clampi(e.x, 72, 394);
}
static void surDraw(uint32_t now) {
  MgSurf &s = mgSur;
  for (int y = 0; y < W; y += 14) rect(0, y, W, 14, mix(RGB(0x2f7fb4), RGB(0x5cc4d4), (float)y / W));
  for (int i = 0; i < 26; i++) {      // foam running down the swell
    int y = (int)(s.dist + i * 73) % 520 - 30, x = (i * 137) % 470 - 20;
    rect(x, y, 34 + i % 3 * 14, 3, RGB(0x8fdce4));
    rect(x + 10, y + 5, 16, 2, RGB(0x8fdce4));
  }
  auto me = [&] {
    int x = (int)s.x, y = SUR_Y - (int)s.y;
    for (int k = 1; k < 5; k++)       // the wake opens out behind
      for (int q = -1; q < 2; q += 2)
        circ(x + q * (12 + k * 9) - (int)(s.vx * k * 34), SUR_Y + 14 + k * 18, 7 - k, FOAM);
    if (s.y > 2) for (int j = -8; j <= 8; j++) rect(x - 34 + j * j / 3, SUR_Y + 22 + j, 68 - 2 * (j * j / 3), 1, SEA_DEEP);
    int lean = (int)(s.vx * 26);
    for (int i = -46; i <= 46; i++) {
      int h = (int)(11 * sqrtf(1 - i * i / 2209.0f));
      rect(x + i, y + 20 - h + i * lean / 46, 1, 2 * h, i > -8 && i < 8 ? GOLD : CORAL);
    }
    if (s.stun <= 0 || now / 90 % 2)
      drawMe(s.stun > 500 ? PMD_HURT : s.vx > 0.08f ? PMD_WALKR : s.vx < -0.08f ? PMD_WALKL : PMD_IDLE,
             x, y + 22, s.y > 0 ? 190 : now, 90, 76, 3);
  };
  bool drawn = false;
  // far to near, so that a rock behind the surfer is behind the surfer
  for (int pass = 0; pass < 2; pass++) {
    for (const MgSea &o : s.o) {
      if (!o.on) continue;
      int y = (int)(SUR_Y - (o.at - s.dist)), x = (int)o.x;
      if ((y > SUR_Y) != (pass == 1) || y < -40) continue;
      if (o.kind == MGS_WAVE) {
        for (int i = -66; i <= 66; i++) {
          int h = 22 - i * i / 260 + (int)(sinf(now / 120.0f + i * 0.2f) * 2);
          rect(x + i, y - h, 1, h + 8, RGB(0xa8e6ee));
          rect(x + i, y - h, 1, 7, UI_WHITE);
        }
        continue;
      }
      int w = (int)(sinf(now / 300.0f + x) * 2);
      for (int j = -7; j <= 7; j++) rect(x - 36 - w + j * j / 4, y + 16 + j, 72 + 2 * w - 2 * (j * j / 4), 1, FOAM);
      circ(x - 8, y, 22, RGB(0x5a6070));
      circ(x + 11, y + 5, 17, RGB(0x4c5262));
      circ(x - 11, y - 6, 12, RGB(0x7d8494));
      if (o.kind == MGS_ROCK2) circ(x + 6, y - 12, 13, RGB(0x6a7080));
      rect(x - 34, y + 19, 68, 4, FOAM);
    }
    if (!drawn) { me(); drawn = true; }
  }
  head(true, SUR_MS, UI_WHITE);
  drawPops(UI_WHITE);
}

// ---------- rock smash ----------
#define ROK_MS 45000
#define ROK_X (C - MGR_N * 6)
#define ROK_Y 112
static const uint8_t ROK_WORTH[3] = { 1, 2, 3 };        // nugget, gem, fossil
static uint8_t rokFull;                                  // hp of the hardest cell, for the shading
static void rokNew() {
  MgRock &r = mgRok;
  r.won = 0;
  r.lx = -1;
  int base = 9 + min(4, (int)r.level) * 2, k1 = random(40), k2 = random(40);
  rokFull = base + 4;
  for (int j = 0; j < MGR_N; j++)
    for (int i = 0; i < MGR_N; i++) {
      float dx = i - MGR_N / 2 + 0.5f, dy = j - MGR_N / 2 + 0.5f, a = atan2f(dy, dx);
      float edge = MGR_N / 2 - 1.2f + sinf(a * 3 + k1) * 0.6f + sinf(a * 5 + k2) * 0.6f;
      r.rock[j][i] = dx * dx + dy * dy <= edge * edge;
      r.hp[j][i] = !r.rock[j][i] ? 0 : base + (sinf(i * 0.9f + k1) + sinf(j * 0.8f + k2) > 0.7f ? 4 : 0);
    }
  r.gems = min(MGR_GEMS, 3 + r.level / 2);
  for (int g = 0; g < r.gems; g++)
    for (int tries = 0; ; tries++) {
      int x = 2 + random(MGR_N - 7), y = 2 + random(MGR_N - 7);
      int dx = x + 2 - MGR_N / 2, dy = y + 2 - MGR_N / 2;
      bool ok = dx * dx + dy * dy <= 38;
      for (int k = 0; k < g; k++) ok &= abs(r.gem[k].x - x) >= 4 || abs(r.gem[k].y - y) >= 4;
      if (!ok && tries < 400) continue;
      r.gem[g] = { (uint8_t)x, (uint8_t)y, (uint8_t)(g == 0 ? 2 : random(3)), false };
      break;
    }
}
static void rokStart() {
  mgRok = MgRock();
  rokNew();
  mg.left = ROK_MS;
}
static void rokStamp(float x, float y) {
  MgRock &r = mgRok;
  bool hit = false;
  int ci = (int)((x - ROK_X) / 12), cj = (int)((y - ROK_Y) / 12);
  for (int j = max(0, cj - 2); j <= min(MGR_N - 1, cj + 2); j++)
    for (int i = max(0, ci - 2); i <= min(MGR_N - 1, ci + 2); i++) {
      float dx = ROK_X + i * 12 + 6 - x, dy = ROK_Y + j * 12 + 6 - y;
      if (dx * dx + dy * dy > 26 * 26 || !r.hp[j][i]) continue;
      r.hp[j][i]--;
      hit = true;
    }
  if (!hit) return;
  r.rubMs = 120;
  r.chipX = (int16_t)x;
  r.chipY = (int16_t)y;
  if (++r.stamps % 9 == 0) sfxPlay(SFX_TAP);
  for (int g = 0; g < r.gems; g++) {
    MgGem &m = r.gem[g];
    if (m.got) continue;
    int covered = 0;
    for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) covered += r.hp[m.y + j][m.x + i] > 0;
    if (covered > 1) continue;
    m.got = true;
    mg.score += ROK_WORTH[m.kind];
    pop(ROK_X + m.x * 12 + 24, ROK_Y + m.y * 12, ROK_WORTH[m.kind]);
    sfxPlay(m.kind == 2 ? SFX_LEVEL : SFX_PLAY);
    bool all = true;
    for (int k = 0; k < r.gems; k++) all &= r.gem[k].got;
    if (all) { r.won = 1; sfxPlay(SFX_MEDAL); return; }
  }
}
static void rokStep(int dt) {
  MgRock &r = mgRok;
  if (!ticked(dt)) return;
  r.rubMs -= dt;
  if (r.won && (r.won += dt) > 1000) { r.level++; rokNew(); }
}
static void rokTouch(const TouchEv &e) {
  MgRock &r = mgRok;
  if (e.kind == TouchEv::LAND) return;
  if (e.kind == TouchEv::UP || r.won) { r.lx = -1; return; }
  if (e.kind == TouchEv::DOWN || r.lx < 0) {
    r.lx = e.x;
    r.ly = e.y;
    rokStamp(r.lx, r.ly);
    return;
  }
  // one blow for every ten pixels of rubbing, however the reads divide it up
  for (int n = 0; n < 60 && !r.won; n++) {
    float dx = e.x - r.lx, dy = e.y - r.ly, l = sqrtf(dx * dx + dy * dy);
    if (l < 10) break;
    r.lx += dx / l * 10;
    r.ly += dy / l * 10;
    rokStamp(r.lx, r.ly);
  }
}
static void rokDraw(uint32_t now) {
  static const char *const *const PIC[3] = { IC_NUGGET, IC_GEM, IC_FOSSIL };
  MgRock &r = mgRok;
  for (int y = 0; y < 372; y += 12) rect(0, y, W, 12, mix(RGB(0x3c4468), RGB(0x7a6a80), y / 372.0f));
  for (int i = 0; i < 7; i++)         // the cave roof
    for (int k = 0; k < 40 + i * 17 % 30; k++) rect(i * 76 - 24 + k / 3, k, 50 - k * 2 / 3, 1, RGB(0x2c3252));
  rect(0, 372, W, 94, RGB(0x5e4c4c));
  rect(0, 372, W, 5, RGB(0x77625c));
  int sx = r.rubMs > 0 ? (int)(now / 40 % 3) - 1 : 0;
  for (int j = 0; j < MGR_N; j++)     // the hollow the rubbing uncovers
    for (int i = 0; i < MGR_N; i++) {
      if (r.rock[j][i] && !r.hp[j][i]) rect(ROK_X + i * 12, ROK_Y + j * 12, 12, 12, RGB(0x4a3a36));
    }
  for (int g = 0; g < r.gems; g++) {
    const MgGem &m = r.gem[g];
    if (!m.got) icon(PIC[m.kind], ROK_X + m.x * 12, ROK_Y + m.y * 12, 3);
  }
  static const uint16_t TONE[4] = { RGB(0xb8a48c), RGB(0xa08c78), RGB(0x8a7868), RGB(0x746458) };
  for (int j = 0; j < MGR_N; j++)
    for (int i = 0; i < MGR_N; i++) {
      int hp = r.hp[j][i];
      if (!hp) continue;
      int x = ROK_X + i * 12 + sx, y = ROK_Y + j * 12, t = min(3, hp * 4 / rokFull);
      rect(x, y, 12, 12, TONE[t]);
      if (!j || !r.hp[j - 1][i]) rect(x, y, 12, 3, RGB(0xd6c6b0));
      if (j == MGR_N - 1 || !r.hp[j + 1][i]) rect(x, y + 9, 12, 3, RGB(0x54463e));
      if (t < 3 && (i * 7 + j * 5) % 4 == 0) {      // cracks
        rect(x + 2, y + 5, 6, 2, RGB(0x54463e));
        rect(x + 6, y + 2, 2, 4, RGB(0x54463e));
      } else if ((i * 5 + j * 11) % 7 == 0) rect(x + 4, y + 4, 4, 4, TONE[t ? t - 1 : 1]);
    }
  if (r.rubMs > 0)
    for (int k = 0; k < 6; k++) {
      float a = k * 1.05f + r.stamps;
      int d = 14 + (int)((120 - r.rubMs) / 5) + k * 2;
      rect(r.chipX + (int)(cosf(a) * d) - 3, r.chipY + (int)(sinf(a) * d) - 3, 6, 6, TONE[k & 1]);
    }
  for (int g = 0; g < r.gems; g++) {   // what this boulder still hides
    int x = C - r.gems * 18 + g * 36 + 2;
    if (r.gem[g].got) icon(PIC[r.gem[g].kind], x, 80, 2);
    else ctext("?", 88, 2, RGB(0xb0a4b4), x + 17);
  }
  drawMe(r.won ? PMD_POSE : PMD_IDLE, C, 446, now, 100, 84, 3);
  if (r.won) ctext(T(S_MG_NICE), 212, 4, GOLD);
  else if (mg.score == 0 && r.stamps < 60) {
    const char *t = T(S_MG_RUB);
    int w = strlen(t) * 12 + 20;
    rect(C - w / 2, 220, w, 30, UI_INK);
    ctext(t, 228, 2, UI_WHITE);
  }
  head(false, ROK_MS, UI_WHITE);
  drawPops(GOLD);
}

// ---------- ball toss ----------
#define TOS_MS 60000
#define TOS_FLY 460
static void tosReady() {
  mgTos.phase = MGT_REST;
  mgTos.bx = C;
  mgTos.by = 396;
  mgTos.seen = 0;
}
static void tosStart() {
  mgTos = MgToss();
  mgTos.balls = MGT_BALLS;
  mgTos.x = C;
  mg.left = TOS_MS;
  tosReady();
}
static void tosTarget(int dt) {
  MgToss &s = mgTos;
  int thrown = MGT_BALLS - s.balls;
  s.swing += dt * (0.0009f + thrown * 0.00011f);
  s.x = C + sinf(s.swing) * (60 + min(60, thrown * 9));
  s.y = 196 + (thrown > 5 ? sinf(s.swing * 1.7f) * 22 : 0);
}
static void tosLand() {
  MgToss &s = mgTos;
  float dx = s.x1 - s.x, dy = s.y1 - s.y, d = sqrtf(dx * dx + dy * dy);
  int v = d < 18 ? 3 : d < 40 ? 2 : d < 64 ? 1 : 0;
  s.hit = v;
  if (v) {
    mg.score += v;
    pop((int)s.x1, (int)s.y1 - 40, v == 3 ? POP_PERFECT : v);
    if (v == 3) pop((int)s.x1, (int)s.y1 - 10, 3);
    sfxPlay(v == 3 ? SFX_MEDAL : SFX_PLAY);
  } else {
    pop((int)s.x1, (int)s.y1 - 20, POP_MISS);
    sfxPlay(SFX_DENY);
  }
  s.phase = MGT_LANDED;
  s.t = 0;
  s.stuckX = dx;
  s.stuckY = dy;
}
static void tosStep(int dt) {
  MgToss &s = mgTos;
  if (!ticked(dt)) return;
  tosTarget(dt);
  s.t += dt;
  if (s.phase == MGT_FLY && s.t >= TOS_FLY) tosLand();
  else if (s.phase == MGT_LANDED && s.t > 550) {
    if (!s.balls) mg.over = true;
    else tosReady();
  }
}
static void tosThrow() {
  MgToss &s = mgTos;
  // the last tenth of a second of the finger, by its own clock
  int n = min((int)s.seen, MGT_TRACK), last = (s.seen - 1) % MGT_TRACK, first = last;
  for (int k = 1; k < n; k++) {
    int i = (s.seen - 1 - k) % MGT_TRACK;
    if (s.track[last].t - s.track[i].t > 110) break;
    first = i;
  }
  float ms = s.track[last].t - s.track[first].t;
  float dx = s.track[last].x - s.track[first].x, dy = s.track[last].y - s.track[first].y;
  if (ms < 1 || -dy < 24 || -dy / ms < 0.25f) { tosReady(); return; }    // put down, not thrown
  float up = -dy / ms;
  s.x0 = s.bx;
  s.y0 = s.by;
  // Where it goes sideways is the player's; how far is mostly forgiven, because
  // the panel's timing is too coarse to judge a flick finely.
  s.y1 = up < 0.55f ? 290 : 196;
  s.x1 = clampf(s.x0 + dx / -dy * (s.y0 - s.y1), 20, 446);
  if (up >= 0.55f) s.y1 = s.y;
  s.balls--;
  s.phase = MGT_FLY;
  s.t = 0;
  sfxPlay(SFX_JUMP);
}
static void tosTouch(const TouchEv &e) {
  MgToss &s = mgTos;
  if (e.kind == TouchEv::LAND) return;
  if (e.kind == TouchEv::DOWN && s.phase == MGT_REST && e.y > 320 && abs(e.x - C) < 110) {
    s.phase = MGT_HELD;
    s.seen = 0;
  }
  if (s.phase != MGT_HELD) return;
  if (e.kind != TouchEv::UP) {
    s.track[s.seen++ % MGT_TRACK] = { e.x, e.y, e.t };
    s.bx = clampi(e.x, 60, 406);
    s.by = clampi(e.y, 250, 420);
    if (e.y > 230) return;            // well past the line: let go of it
  }
  tosThrow();
}
static void tosBall(float x, float y, int z) { icon(SPR_ICON_PLAY, (int)x - 8 * z, (int)y - 8 * z, z); }
static void tosDraw(uint32_t now) {
  MgToss &s = mgTos;
  sky(DAY_TOP, DAY_BOT, 300);
  for (int i = 0; i < 8; i++) circ(i * 66, 300, 30 + i * 11 % 17, RGB(0x6fb287));
  for (int y = 300; y < W; y += 14) rect(0, y, W, 14, (y / 14) & 1 ? GRASS : RGB(0x74b776));
  int x = (int)s.x, y = (int)s.y;
  rect(x - 4, y + 60, 8, max(0, 312 - y - 60), WOOD_DARK);       // its post
  for (int j = -7; j <= 7; j++) rect(x - 30 + j * j / 3, 314 + j, 60 - 2 * (j * j / 3), 1, RGB(0x5a9a60));
  circ(x, y, 66, UI_INK);
  circ(x, y, 63, UI_WHITE);
  circ(x, y, 40, UI_BAR_BAD);
  circ(x, y, 18, GOLD);
  ring(x, y, 18, 2, UI_INK);
  drawMe(s.phase == MGT_LANDED ? (s.hit ? PMD_POSE : PMD_HURT) : PMD_IDLE, 92, 374, now, 88, 76, 2);
  if (s.phase == MGT_FLY) {
    float k = clampf(s.t / (float)TOS_FLY, 0, 1);
    float bx = s.x0 + (s.x1 - s.x0) * k, by = s.y0 + (s.y1 - s.y0) * k - sinf(k * (float)PI) * 60;
    tosBall(bx, by, k < 0.3f ? 4 : k < 0.7f ? 3 : 2);
  } else if (s.phase == MGT_LANDED) {
    if (s.hit) tosBall(s.x + s.stuckX, s.y + s.stuckY, 2);
    else tosBall(s.x1, s.y1 + s.t * 0.25f, 2);
  } else {
    if (s.phase == MGT_REST) {
      int up = (int)(now / 12 % 40);
      for (int k = 0; k < 2; k++)
        for (int i = 0; i < 12; i++) {
          rect(C - i - 2, 352 - up - k * 16 + i, 4, 3, UI_WHITE);
          rect(C + i - 2, 352 - up - k * 16 + i, 4, 3, UI_WHITE);
        }
    }
    tosBall(s.bx, s.by, 4);
    if (s.balls > MGT_BALLS - 2) ctext(T(S_MG_FLICK), 428, 2, UI_INK);
  }
  for (int i = 0; i < MGT_BALLS; i++) {
    int px = C - MGT_BALLS * 7 + 7 + i * 14;
    if (i < s.balls) circ(px, 98, 5, UI_BAR_BAD);
    else ring(px, 98, 5, 1, UI_INK);
  }
  head(false, TOS_MS);
  drawPops(UI_INK);
}

// ---------- slots ----------
#define SLO_MS 90000
#define SLO_H 64
#define SLO_Y 226              // the middle of the row that pays
enum : uint8_t { SY_SEVEN, SY_BALL, SY_BOLT, SY_CANDY, SY_LEAF, SY_BERRY };
static const uint8_t STRIP[3][MGL_STRIP] = {
  { SY_SEVEN, SY_BERRY, SY_LEAF, SY_BALL, SY_CANDY, SY_BERRY, SY_BOLT, SY_LEAF },
  { SY_LEAF, SY_BALL, SY_BERRY, SY_SEVEN, SY_LEAF, SY_BOLT, SY_BERRY, SY_CANDY },
  { SY_BERRY, SY_BOLT, SY_CANDY, SY_LEAF, SY_SEVEN, SY_BERRY, SY_BALL, SY_LEAF },
};
static const uint8_t SLO_PAYS[6] = { 30, 20, 15, 12, 8, 8 };
static const float SLO_V[3] = { 0.42f, 0.48f, 0.54f };           // px a ms
uint8_t mgReel(int r) {        // what a reel shows on the paying row
  int i = (int)lroundf(mgSlo.pos[r] / SLO_H) % MGL_STRIP;
  return STRIP[r][i];
}
static void sloStart() {
  mgSlo = MgSlots();
  mgSlo.coins = MGL_COINS;
  for (float &p : mgSlo.pos) p = random(MGL_STRIP) * SLO_H;
  mg.left = SLO_MS;
}
static void sloPay() {
  MgSlots &s = mgSlo;
  uint8_t a = mgReel(0), b = mgReel(1), c = mgReel(2);
  s.win = a == b && b == c ? SLO_PAYS[a] : a == b || b == c || a == c ? 1 : 0;
  mg.score += s.win;
  if (s.win) pop(C, 150, s.win);
  sfxPlay(s.win > 1 ? SFX_MEDAL : s.win ? SFX_PLAY : SFX_DENY);
  s.phase = MGL_PAID;
  s.t = 0;
}
static void sloStep(int dt) {
  MgSlots &s = mgSlo;
  if (!ticked(dt)) return;
  s.t += dt;
  const float LOOP = MGL_STRIP * SLO_H;
  for (int r = 0; r < 3; r++) {
    if (s.run[r] == 0) continue;
    float step = SLO_V[r] * dt;
    if (s.run[r] == 2) {              // stopping: on to the next whole symbol
      float left = ceilf(s.pos[r] / SLO_H - 0.001f) * SLO_H - s.pos[r];
      if (left <= step) {
        s.pos[r] = fmodf(s.pos[r] + left, LOOP);
        s.run[r] = 0;
        sfxPlay(SFX_PAD1 + r);
        continue;
      }
    }
    s.pos[r] = fmodf(s.pos[r] + step, LOOP);
  }
  if (s.phase == MGL_SPIN && !s.run[0] && !s.run[1] && !s.run[2]) sloPay();
  else if (s.phase == MGL_PAID && s.t > (s.win > 1 ? 1300 : 500)) {
    if (!s.coins) mg.over = true;
    else s.phase = MGL_IDLE;
  }
}
static void sloTouch(const TouchEv &e) {
  MgSlots &s = mgSlo;
  if (!landed(e)) return;
  if (s.phase == MGL_IDLE) {
    s.coins--;
    s.phase = MGL_SPIN;
    s.win = 0;
    for (uint8_t &r : s.run) r = 1;
    sfxPlay(SFX_JUMP);
  } else if (s.phase == MGL_SPIN) {
    for (uint8_t &r : s.run) if (r == 1) { r = 2; return; }
  }
}
static void sloDraw(uint32_t now) {
  static const char *const *const PIC[6] = { IC_SEVEN, SPR_ICON_PLAY, IC_ZAP, SPR_ICON_CANDY, IC_LEAFY, SPR_ICON_BERRY_B };
  MgSlots &s = mgSlo;
  gfx->page(C, C, 231, RGB(0x2c2a55));
  for (int i = 0; i < 28; i++) {      // bulbs round the edge
    float a = i * (float)PI / 14;
    bool on = s.phase == MGL_PAID && s.win ? (now / 120 + i) % 2 : (now / 260 + i) % 4 == 0;
    circ(C + (int)(cosf(a) * 217), C + (int)(sinf(a) * 217), 6, on ? GOLD : RGB(0x6a5a50));
  }
  rect(86, 116, 294, 222, RGB(0xb53224));
  rect(78, 124, 310, 206, RGB(0xb53224));
  rect(90, 122, 286, 6, RGB(0xe8503a));
  const int TOP = SLO_Y - 90, END = SLO_Y + 90;
  for (int r = 0; r < 3; r++) {
    int x = 98 + r * 92;
    rect(x - 4, TOP - 4, 94 - 8, END - TOP + 8, UI_INK);
    rect(x, TOP, 78, END - TOP, UI_BG_DAY);
    // symbols come down past the row; only whole rows of pixels inside the window
    int first = (int)floorf(mgSlo.pos[r] / SLO_H);
    float off = mgSlo.pos[r] - first * SLO_H;
    for (int k = -2; k <= 2; k++) {
      int sym = STRIP[r][(first + k + 2 * MGL_STRIP) % MGL_STRIP];
      int y = SLO_Y - 24 - (int)(k * SLO_H - off);
      const char *const *m = PIC[sym];
      for (int j = 0; j < 16; j++) {
        int yy = y + j * 3, y0 = max(yy, TOP), y1 = min(yy + 3, END);
        if (y1 <= y0) continue;
        for (int i = 0; i < 16; i++)
          if (m[j][i] != '.') rect(x + 15 + i * 3, y0, 3, y1 - y0, spriteColor(m[j][i]));
      }
    }
    for (int k = 0; k < 14; k++) {    // the drum curves away
      rect(x, TOP + k, 78, 1, mix(UI_INK, UI_BG_DAY, k / 14.0f));
      rect(x, END - 1 - k, 78, 1, mix(UI_INK, UI_BG_DAY, k / 14.0f));
    }
  }
  uint16_t pay = s.phase == MGL_PAID && s.win && now / 110 % 2 ? UI_WHITE : GOLD;
  rect(86, SLO_Y - 32, 294, 4, pay);
  rect(86, SLO_Y + 28, 294, 4, pay);
  for (int i = 0; i < 12; i++) {
    rect(74 + i, SLO_Y - 12 + i, 2, 24 - 2 * i, pay);
    rect(390 - i, SLO_Y - 12 + i, 2, 24 - 2 * i, pay);
  }
  for (int i = 0; i < MGL_COINS; i++) {
    int x = C - MGL_COINS * 10 + 10 + i * 20;
    circ(x, 354, 8, i < s.coins ? RGB(0xb98a24) : RGB(0x45437a));
    if (i < s.coins) circ(x, 353, 6, GOLD);
  }
  ctext(T(s.phase == MGL_SPIN ? S_MG_STOP : S_MG_SPIN), 378, 2, s.phase == MGL_PAID ? RGB(0x6a68a0) : UI_WHITE);
  if (s.win > 1 && s.phase == MGL_PAID) drawMe(PMD_POSE, C, 112, now, 70, 40, 1);
  cnum(mg.score, 34, 4, GOLD);
  bar(72, (float)mg.left / SLO_MS, 140);
  drawPops(GOLD);
}

// ---------- whack-a-Diglett ----------
#define WHA_MS 40000
#define WHA_RISE 110
static void whaStart() {
  mgWha = MgWhack();
  mgWha.next = 500;
  mg.left = WHA_MS;
  mg.lives = 3;
}
static void whaStep(int dt) {
  if (!ticked(dt)) return;
  MgWhack &w = mgWha;
  float k = 1 - (float)mg.left / WHA_MS;
  if ((w.next -= dt) <= 0) {
    w.next = 640 - (int)(k * 300) + random(140);
    int i = random(9);
    if (w.hole[i].kind == MGW_NONE && i != w.last) {
      w.last = i;
      w.hole[i] = { 0, 1150 - (int)(k * 430), (uint8_t)(random(100) < 26 ? MGW_HAT : MGW_DIG), false };
    } else w.next = 60;                // taken: try another
  }
  for (MgHole &h : w.hole) {
    if (h.kind == MGW_NONE) continue;
    h.t += dt;
    if (h.t > (h.hit ? 420 : h.stay)) h.kind = MGW_NONE;
  }
}
static void whaTouch(const TouchEv &e) {
  if (!landed(e)) return;
  mgWha.bopX = e.x;
  mgWha.bopY = e.y;
  mgWha.bopAt = millis();
  for (int i = 0; i < 9; i++) {
    MgHole &h = mgWha.hole[i];
    if (h.kind == MGW_NONE || h.hit || !inBox(e.x, e.y, MGH_X(i) - 48, MGH_Y(i) - 74, 96, 92)) continue;
    h.hit = true;
    h.t = 0;
    if (h.kind == MGW_HAT) { pop(MGH_X(i), MGH_Y(i) - 80, POP_MISS); loseLife(); }
    else { mg.score++; pop(MGH_X(i), MGH_Y(i) - 80, 1); sfxPlay(SFX_PLAY); }
    return;
  }
}
static void whaDraw(uint32_t now) {
  static const uint16_t FUR = RGB(0xb07a55), FUR_LIT = RGB(0xc8956c), DIRT = RGB(0x8a6440), HOLE = RGB(0x3c2a22);
  sky(DAY_TOP, DAY_BOT, 118);
  for (int i = 0; i < 9; i++) circ(i * 60 - 4, 120, 22 + i * 13 % 11, RGB(0x6fb287));
  rect(0, 120, W, W - 120, RGB(0xd8b27c));
  for (int i = 0; i < 40; i++) rect((i * 131) % 460, 130 + (i * 53) % 320, 8, 4, RGB(0xc69c66));
  for (int i = 0; i < 9; i++) {
    const MgHole &h = mgWha.hole[i];
    int x = MGH_X(i), y = MGH_Y(i);
    auto oval = [](int cx, int cy, int a, int b, uint16_t c) {
      for (int j = -b; j <= b; j++) {
        int k = (int)(a * sqrtf(1 - (float)(j * j) / (b * b + 1)));
        rect(cx - k, cy + j, 2 * k, 1, c);
      }
    };
    oval(x, y + 4, 48, 18, DIRT);
    oval(x, y, 38, 11, HOLE);
    if (h.kind == MGW_NONE) continue;
    float up = h.hit ? 1 - h.t / 420.0f : min(1.0f, min(h.t, h.stay - h.t) / (float)WHA_RISE);
    int H = (int)(56 * clampf(up, 0, 1)), top = y + 4 - H;
    auto part = [&](int px, int py, int pw, int ph, uint16_t c) {     // nothing below the rim
      if (py + ph > y + 6) ph = y + 6 - py;
      if (ph > 0) rect(px, py, pw, ph, c);
    };
    for (int j = 0; j < H + 2; j++) {
      int k = j < 24 ? (int)sqrtf(576.0f - (24 - j) * (24 - j)) : 24;
      part(x - k, top + j, 2 * k, 1, FUR);
      if (k > 8) part(x - k + 4, top + j, 8, 1, FUR_LIT);
    }
    if (h.hit) {
      for (int q = -1; q < 2; q += 2)
        for (int d = -4; d <= 4; d++) {
          part(x + q * 9 + d, top + 18 + d, 3, 3, UI_INK);
          part(x + q * 9 + d, top + 18 - d, 3, 3, UI_INK);
        }
    } else
      for (int q = -1; q < 2; q += 2) {
        part(x + q * 9 - 2, top + 12, 5, 12, UI_INK);
        part(x + q * 9 - 1, top + 13, 2, 4, UI_WHITE);
      }
    part(x - 10, top + 26, 20, 10, RGB(0xe88a94));
    part(x - 7, top + 24, 14, 3, RGB(0xf4b0b6));
    if (h.kind == MGW_HAT) {           // a hard hat, which nobody could mistake
      part(x - 20, top - 10, 40, 14, GOLD);
      part(x - 14, top - 16, 28, 7, GOLD);
      part(x - 28, top + 3, 56, 6, RGB(0xe0a830));
      part(x - 4, top - 18, 8, 22, RGB(0xe0a830));
    }
    for (int j = 0; j < 12; j++) {     // the near lip of the hole, over its middle
      int k = (int)(48 * sqrtf(1 - (float)(j + 6) * (j + 6) / 325.0f));
      rect(x - k, y + 10 + j - 4, 2 * k, 1, DIRT);
    }
  }
  uint32_t bop = now - mgWha.bopAt;
  if (mgWha.bopAt && bop < 150) ring(mgWha.bopX, mgWha.bopY, 16 + bop / 6, 4, UI_WHITE);
  if (mg.left > WHA_MS - 4000) ctext(T(S_MG_HATS), 416, 2, UI_INK);
  head(true, WHA_MS);
  drawPops(UI_INK);
}

extern const MgGame MIC_CAVE, MIC_EMBER, MIC_BOARD, MIC_TUG, MIC_BOMB, MIC_ROAR, MIC_SLIDE;
extern const MgGame TOU_PIN, TOU_FLIP, TOU_STACK, TOU_SAFARI, TOU_SLICE, TOU_FLY, TOU_DITTO, TOU_SHELL, TOU_WIRE;
extern const MgGame TILT_BRICK;
const MgGame MG_MORE[MG_COUNT - MG_FISH] = {
  { fisStart, fisStep, fisDraw, fisTouch },
  { matStart, matStep, matDraw, matTouch },
  { surStart, surStep, surDraw, surTouch },
  { rokStart, rokStep, rokDraw, rokTouch },
  { tosStart, tosStep, tosDraw, tosTouch },
  { sloStart, sloStep, sloDraw, sloTouch },
  { whaStart, whaStep, whaDraw, whaTouch },
  MIC_CAVE, MIC_EMBER, MIC_BOARD, MIC_TUG, MIC_BOMB, MIC_ROAR, MIC_SLIDE,
  TOU_PIN, TOU_FLIP, TOU_STACK, TOU_SAFARI, TOU_SLICE, TOU_FLY, TOU_DITTO, TOU_SHELL, TOU_WIRE,
  TILT_BRICK,
};

// ---------- their pictures in the picker ----------
static const char *const IC_CARDS[16] = {
  "................",
  ".kkkkkkkk.......",
  ".krrrrrrk.......",
  ".krrwwrrk.......",
  ".krwwwwkkkkkkkk.",
  ".krwwwwkwwwwwwk.",
  ".krrwwrkwwbbwwk.",
  ".krrrrrkwbbbbwk.",
  ".krrrrrkwbbbbwk.",
  ".kkkkkkkwwbbwwk.",
  ".......kwwwwwwk.",
  ".......kwwwwwwk.",
  ".......kkkkkkkk.",
  "................",
  "................",
  "................",
};
static const char *const IC_WAVE[16] = {
  "................",
  "......bbbbb.....",
  "....bbwwwwbb....",
  "...bwwbbbbwbb...",
  "..bwbbbbb..bb...",
  "..bwbbb.....b...",
  ".bwbbbb.........",
  ".bwbbbbb........",
  ".bbbbbbbb.......",
  "bbbbbbbbbbb..bb.",
  "bBBbbBBbbbbbbbbb",
  "BBBBBBBBBBBBBBBB",
  "BBBBBBBBBBBBBBBB",
  "................",
  "................",
  "................",
};
static const char *const IC_ROCK[16] = {
  "................",
  ".....SSSSS......",
  "...SSsssssSS....",
  "..SssssksssSSS..",
  "..SsssskkssssS..",
  ".SsssssskssssSS.",
  ".Sssssskkf.sssS.",
  ".SssssskfffsssS.",
  ".SSsssskffwfssS.",
  "..SSssskkffksSS.",
  "...SSSsssskssS..",
  ".....SSSSSSSS...",
  "................",
  "................",
  "................",
  "................",
};
static const char *const IC_AIM[16] = {
  "................",
  ".....kkkkkk.....",
  "...kkwwwwwwkk...",
  "..kwwwrrrrwwwk..",
  "..kwwrrrrrrwwk..",
  ".kwwrrrffrrrwwk.",
  ".kwwrrffffrrwwk.",
  ".kwwrrffffrrwwk.",
  ".kwwrrrffrrrwwk.",
  "..kwwrrrrrrwwk..",
  "..kwwwrrrrwwwk..",
  "...kkwwwwwwkk...",
  ".....kkkkkk.....",
  "................",
  "................",
  "................",
};
static const char *const IC_MOLE[16] = {
  "................",
  ".....cccccc.....",
  "....cccccccc....",
  "...cccccccccc...",
  "...cckcccckcc...",
  "...cckcccckcc...",
  "...cccccccccc...",
  "...cccppppccc...",
  "...cccppppccc...",
  "...cccccccccc...",
  "...cccccccccc...",
  ".CCCccccccccCCC.",
  "CCCCCCCCCCCCCCCC",
  ".CCCCCCCCCCCCCC.",
  "................",
  "................",
};
extern const char *const IC_BAT[16], *const IC_PLANK[16], *const IC_ROPE[16], *const IC_BOOM[16], *const IC_ROARI[16], *const IC_BOULD[16], *const IC_SLICE[16], *const IC_FLY[16], *const IC_DITTO[16], *const IC_SHELL[16], *const IC_WIRE[16], *const IC_PIN[16], *const IC_FLIP[16], *const IC_STACK[16], *const IC_CAM[16], *const IC_FLAMEI[16], *const IC_BRICK[16];
const char *const *const MG_MORE_ICON[MG_COUNT - MG_FISH] = {
  IC_FISHY, IC_CARDS, IC_WAVE, IC_ROCK, IC_AIM, IC_SEVEN, IC_MOLE, IC_BAT, IC_FLAMEI, IC_PLANK, IC_ROPE, IC_BOOM, IC_ROARI, IC_BOULD, IC_PIN, IC_FLIP, IC_STACK, IC_CAM, IC_SLICE, IC_FLY, IC_DITTO, IC_SHELL, IC_WIRE, IC_BRICK,
};
