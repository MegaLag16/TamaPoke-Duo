#pragma once
#include <math.h>
#include <stdint.h>
// What the game knows about sound: how loud it is, and whether somebody just clapped.
// Fed with the strength (0..1) of each 16 ms of sound. Nothing is recorded: a block of
// sound becomes one number, and the block is overwritten by the next.
//
// The numbers here come from sounds made up on a computer. They have not met a real
// room yet, so this is where to turn if a board hears claps that nobody made.
#define MIC_BLOCK 256         // samples in 16 ms, at 16 kHz
#define MIC_LEARN 60          // blocks that say how quiet the room is: about a second
#define MIC_CLAP_RISE 13      // dB above the moment before...
#define MIC_CLAP_OVER 17      // ...and above the quiet room, to be the start of a clap
#define MIC_CLAP_FALL 9       // dB it must drop again...
#define MIC_CLAP_LAST 10      // ...within this many blocks, or it is a voice

struct Mic {
  float floorDb = -60, topDb = -24;     // the quiet room; as loud as this player gets
  float db = -90, slow = -90, level = 0, past[4] = { -90, -90, -90, -90 };
  float peak = -90, best = -90;
  int pend = 0, hush = 0;
  uint32_t claps = 0;
  float qSum = 0; int qN = 0; bool learning = false, dead = false;
  bool drift = false;                   // follow the room as it changes (the main screen)

  void learnQuiet() { learning = true; drift = false; qSum = 0; qN = 0; pend = 0; }
  bool learnDone() {                    // after a second of listening
    if (!learning || qN < MIC_LEARN) return false;
    learning = false;
    dead = qSum / qN < -99;             // not even a hiss: it answers, but does not hear
    floorDb = fmaxf(-75, fminf(-30, qSum / qN));
    topDb = floorDb + 36;
    best = -90; pend = 0;
    return true;
  }
  // Something touched the glass, or the speaker spoke: that was not a clap.
  void deafen(int blocks = 12) { pend = 0; if (hush < blocks) hush = blocks; }
  void feed(float rms) {
    db = 20 * log10f(rms + 1e-5f);
    if (learning) { qSum += db; qN++; }
    if (drift) {                        // down at once, up over ten seconds or so
      floorDb += (db - floorDb) * (db < floorDb ? 0.05f : 0.002f);
      floorDb = fmaxf(-75, fminf(-30, floorDb));
      topDb = floorDb + 36;
    }
    slow += (db - slow) * 0.25f;
    if (slow > best) best = slow;
    float l = (slow - floorDb - 8) / (topDb - floorDb - 8);
    level = l < 0 ? 0 : l > 1 ? 1 : l;
    // a clap jumps up at once and is gone again within a tenth of a second or so
    float before = (past[0] + past[1] + past[2] + past[3]) / 4;
    if (hush > 0) hush--;
    if (pend) {
      if (db > peak) peak = db;
      if (db < peak - MIC_CLAP_FALL) { claps++; pend = 0; hush = 5; }
      else if (++pend > MIC_CLAP_LAST) { pend = 0; hush = 8; }        // it goes on: a voice
    } else if (!hush && db - before > MIC_CLAP_RISE && db > floorDb + MIC_CLAP_OVER) { pend = 1; peak = db; }
    for (int i = 0; i < 3; i++) past[i] = past[i + 1];
    past[3] = db;
  }
  void fit() { if (best > topDb) topDb = fminf(best - 1, floorDb + 60); }   // a loud player gets a longer scale
};
extern Mic mic;

// ---- the microphones (micin.cpp on the board, a stand-in on the host)
bool micBegin(bool hush);     // false: none answers. `hush` keeps the game itself silent
void micEnd();
bool micOn();
void micPoll();               // hands `mic` what was heard since; every pass of the loop

// The strength of one block, the hum of the electronics (a steady offset) taken out.
float micLoud(const int16_t *stereo, int frames);
