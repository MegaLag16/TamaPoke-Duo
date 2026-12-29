// NOR flash as the board has it: erasing sets every bit, writing only clears
// them, and a power cut stops a write half way through.
#pragma once
#include "Preferences.h"
#include "save.h"
#include <cstring>
#include <vector>
inline std::vector<uint8_t> g_flash;
inline bool g_flashBad = false;          // refuses every write
inline bool ffRead(uint32_t at, void *d, size_t n) {
  if (at + n > g_flash.size()) return false;
  memcpy(d, &g_flash[at], n);
  return true;
}
inline void ffPut(uint32_t at, const uint8_t *s, size_t n) {
  for (size_t i = 0; i < n; i++) g_flash[at + i] &= s[i];
}
inline bool ffWrite(uint32_t at, const void *s, size_t n) {
  if (at + n > g_flash.size() || g_flashBad) return false;
  if (powerOp()) ffPut(at, (const uint8_t *)s, powerOp() ? n : n / 2);
  return true;
}
inline bool ffErase(uint32_t at, size_t n) {
  if (at % 4096 || n % 4096 || at + n > g_flash.size() || g_flashBad) return false;
  for (size_t i = 0; i < n; i += 4096)
    if (powerOp()) memset(&g_flash[at + i], 0xFF, powerOp() ? 4096 : 1000);
  return true;
}
inline const SaveFlash *fakeFlash(uint32_t size = 0x40000) {
  static SaveFlash f = { 0, ffRead, ffWrite, ffErase };
  g_flash.assign(size, 0xFF);
  f.size = size;
  return &f;
}
