#pragma once
#include <stdint.h>

// What the visiting friend looks like on the main screen: the two of them walking
// about, playing, napping and fighting by themselves. The rules are in friends.h.
//
// Everything here runs on its own clock, which only moves while the main screen is
// being drawn. Open the menu in the middle of a battle and it waits for you.
enum VisitScene : uint8_t {
  VS_NONE = 0, VS_GREET, VS_WALK, VS_REST, VS_CHASE, VS_BALL, VS_BERRY, VS_NAP,
  VS_DANCE, VS_TAP_PET, VS_TAP_FRIEND, VS_BYE, VS_BED, VS_CHALLENGE, VS_DUEL, VS_MAKEUP
};

void visitLoop();                      // every loop(): minutes, bedtime, sprites
bool visitInvite(int slot);            // false: it cannot come out right now
void visitSendHome();
void visitPlay(uint8_t scene);
void visitSpar();                      // the training battle

bool visitShown();                     // draw visitDraw() in place of drawPet()
bool visitLeaving();
bool visitFighting();                  // nothing answers a tap until it is over
void visitDraw();                      // the two of them
void visitDrawOver();                  // heart button, results, panel: last of all
const char *visitSays(bool idle);      // status line, or nullptr

bool visitMenuOpen();
void visitMenuClose();
void visitMenuTap(int16_t x, int16_t y);
bool visitTap(int16_t x, int16_t y);   // the button or one of the two; false: neither
bool visitOnPet(int16_t x, int16_t y); // the pet itself, not the friend

uint8_t visitScene();
float visitX(int who);                 // 0 the pet, 1 the friend

#define VISIT_BTN_X 415
#define VISIT_BTN_Y (visitBtnY())
int visitBtnY();
#define VISIT_MENU_X 93
#define VISIT_MENU_W 280
#define VISIT_MENU_H 52
#define VISIT_MENU_Y(i) (178 + (i) * 60)
