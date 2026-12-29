#include "walk.h"
#include <Arduino.h>
#include "audio.h"
#include "i18n.h"
#include "pet.h"
#include "species.h"
#include "uitouch.h"
#include "visit.h"

// ---- from the sketch
extern UiCanvas *gfx;
extern Pet pet;
extern bool gNight;
void drawMap(const char *const *map, int n, int x, int y, int s, bool silhouette);
bool startFoundBattle();

static const int CX = 233;
static bool menu = false;
static uint32_t goalUntil = 0;

static void center(const char *s, int y, int size, uint16_t c) {
  gfx->setTextColor(c);
  gfx->setTextSize(size);
  gfx->setCursor(CX - (int)strlen(s) * 3 * size, y);
  gfx->print(s);
}

bool walkButtonShown() {
  return (pet.finds[0] || pet.finds[1]) && !pet.isEgg() && !pet.sleeping && !pet.ceremony &&
         !pet.evolving() && !visitFighting();
}
bool walkMenuOpen() { return menu; }
void walkMenuClose() { menu = false; }

// Which find each row of the panel is: berries first, only what there is
static int rowKind(int row) {
  if (row == 0) return pet.finds[0] ? 0 : 1;
  return pet.finds[0] && pet.finds[1] ? 1 : -1;
}

void walkDrawOver() {
  if (pet.goalNews) {
    pet.goalNews = false;
    goalUntil = millis() + 4000;
  }
  if (!walkButtonShown()) menu = false;
  else if (!menu) {
    const int x = FIND_BTN_X, y = FIND_BTN_Y;
    gfx->fillRoundRect(x - 26, y - 26, 52, 52, 26, UI_WHITE);
    gfx->drawRoundRect(x - 26, y - 26, 52, 52, 26, UI_INK);
    if (pet.finds[0]) drawMap(SPR_ICON_BERRY_G, 16, x - 16, y - 16, 2, false);
    else {                                          // rustling in the grass
      gfx->setTextColor(UI_BAR_BAD);
      gfx->setTextSize(4);
      gfx->setCursor(x - 10, y - 14);
      gfx->print("!");
    }
    char n[4];
    snprintf(n, sizeof(n), "%u", pet.finds[0] + pet.finds[1]);
    gfx->fillCircle(x - 19, y + 19, 11, UI_BAR_BAD);
    gfx->setTextColor(UI_WHITE);
    gfx->setTextSize(2);
    gfx->setCursor(x - 24, y + 12);
    gfx->print(n);
  }

  if (goalUntil && (int32_t)(millis() - goalUntil) > 0) goalUntil = 0;
  if (goalUntil && !menu) {
    NoPress banner(gfx);
    gfx->fillRoundRect(73, 150, 320, 96, 16, UI_BAR_WARN);
    gfx->drawRoundRect(73, 150, 320, 96, 16, UI_INK);
    center(T(S_ST_GOAL), 176, 3, UI_INK);
    center(T(S_ST_DRINK), 212, 2, UI_INK);
  }
  if (!menu) return;

  gfx->clearButtons();                              // modal
  for (int y = 0; y < 466; y += 2) gfx->drawFastHLine(0, y, 466, gNight ? 0x0000 : 0x2104);
  const int rows = rowKind(1) >= 0 ? 2 : 1;
  const int h = FIND_PANEL_Y(rows - 1) + FIND_PANEL_H + 18 - 144;
  gfx->fillRoundRect(73, 144, 320, h, 16, UI_WHITE);
  gfx->drawRoundRect(73, 144, 320, h, 16, UI_INK);
  center(T(S_ST_FOUND), 164, 2, UI_INK);
  for (int i = 0; i < rows; i++) {
    const int k = rowKind(i);
    char l[32];
    snprintf(l, sizeof(l), T(k ? S_ST_WILD_FMT : S_ST_BERRY_FMT), pet.finds[k]);
    gfx->fillRoundRect(FIND_PANEL_X, FIND_PANEL_Y(i), FIND_PANEL_W, FIND_PANEL_H, 12,
                       k ? UI_BAR_WARN : UI_BAR_OK);
    center(l, FIND_PANEL_Y(i) + 20, 2, k ? UI_INK : UI_WHITE);
  }
}

void walkMenuTap(int16_t x, int16_t y) {
  if (x < FIND_PANEL_X || x > FIND_PANEL_X + FIND_PANEL_W) { menu = false; return; }
  for (int i = 0; i < 2; i++) {
    if (y < FIND_PANEL_Y(i) - 4 || y > FIND_PANEL_Y(i) + FIND_PANEL_H + 4) continue;
    const int k = rowKind(i);
    menu = false;
    if (k == 0) sfxPlay(pet.eatFind() ? SFX_EAT : SFX_DENY);
    else if (k == 1 && !startFoundBattle()) sfxPlay(SFX_DENY);
    return;
  }
  menu = false;
}

bool walkTap(int16_t x, int16_t y) {
  if (!walkButtonShown()) return false;
  int dx = x - FIND_BTN_X, dy = y - FIND_BTN_Y;
  if (dx * dx + dy * dy > 32 * 32) return false;    // it ends where the heart's begins
  menu = true;
  sfxPlay(SFX_TAP);
  return true;
}
