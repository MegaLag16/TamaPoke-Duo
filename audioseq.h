#pragma once
#include <stdint.h>
#include <stddef.h>
#include "audio.h"
#include "gbsynth.h"

// Decides WHAT sounds and WHEN; gbsynth decides what it sounds like, and
// audio.cpp only carries the samples to the codec.
//
// Music and effects share one sample clock. An effect used to block the audio
// task until it finished, so every tap and every hit stopped the tune dead.
// Now it borrows the first pulse voice (or the noise voice) while the tune
// keeps counting underneath, as on a Game Boy.
//
// No Arduino dependency, so audioseq_test can check it without a board.
class AudioSeq {
 public:
  void music(uint8_t id);            // a Music id; starts over only if it changed
  void effect(uint8_t id);           // an Sfx id; call when !effectBusy()
  void stop();                       // silence, and forget the tune
  bool effectBusy() const { return fx != nullptr; }
  bool active() const { return fx || tune || syn.busy(); }
  void render(int16_t *out, size_t n, uint8_t volume);

 private:
  struct Chan { uint16_t at = 0; uint32_t left = 0; bool done = false; };
  void startNotes();
  void startEffectNote();
  GbSynth syn;
  const struct MusicTrack *tune = nullptr;
  uint8_t tuneId = MUS_NONE;
  Chan ch[3];                        // pulse 1, pulse 2, wave
  const struct SfxNote *fx = nullptr;
  uint8_t fxLen = 0, fxAt = 0;
  bool fxNoise = false;
  uint32_t fxLeft = 0;               // samples until the effect's next note
};
