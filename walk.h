#pragma once
#include <stdint.h>

// What walking shows on the main screen: a button when the Pokemon has found
// something, the panel behind it, and the banner for the daily goal. The rules are
// in Pet::walk(), and what counts as a step in steps.h.
#define FIND_BTN_X 415         // above the friend's heart; the left edge is spoken for
#define FIND_BTN_Y 138
#define FIND_PANEL_X 93
#define FIND_PANEL_W 280
#define FIND_PANEL_H 56
#define FIND_PANEL_Y(i) (196 + (i) * 66)

bool walkButtonShown();
void walkDrawOver();                       // button, panel and banner
bool walkMenuOpen();
void walkMenuClose();
void walkMenuTap(int16_t x, int16_t y);
bool walkTap(int16_t x, int16_t y);        // true if it was the button
