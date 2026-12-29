#pragma once
#include <stdint.h>
#include <stddef.h>

// Spare copies of the save on the microSD card, for the day the board itself is
// erased or breaks. The ring in save.h looks after power cuts; this is older
// copies, off the board. No card, no copies, and nothing else changes.
//
// Files are /saves/<board>-<what>.sav, each a whole exported save:
//   h0..h2   the last three hours played, in turn
//   d0..d6   the first save of each day, a week round
//   old      what was there before NEW GAME or a restore
// <board> is the chip's own number, so two boards can share a card.

#define BACKUP_NAME 20

struct BackupInfo {
  char name[BACKUP_NAME] = "";   // without folder or .sav
  uint32_t seen = 0;             // the board's clock when it was saved
  int16_t dex = -1;              // -1: an egg
  uint8_t level = 1;
  char nick[12] = "";
  char trainer[12] = "";
};

// Once an hour of play; `now` jumps the queue (SAVE on the menu).
void backupTick(uint32_t ms, uint32_t epoch, bool now);
// Before starting over: keeps the game as "old" and drops the other copies of
// this board, so the next start does not offer to bring it back.
void backupSetAside();
bool backupKeepOld();            // before a restore: only the "old" copy
// Every readable copy, this board's and others'
int backupList(void (*each)(const BackupInfo &));
// The latest copy of THIS board's game, "old" left out
bool backupLatest(BackupInfo &out);
// 0 if it is not there or not whole. buf holds SAVE_MAX_BYTES.
size_t backupRead(const char *name, uint8_t *buf);

// The card itself: sdmon.cpp on the board, host_impl.cpp in the emulator
size_t cardRead(const char *path, uint8_t *buf, size_t cap);
bool cardWrite(const char *path, const uint8_t *buf, size_t n);   // whole or not at all
void cardRemove(const char *path);
void cardList(const char *dir, void (*each)(const char *file));
uint32_t boardNumber();          // 24 bits, from the chip's own address
