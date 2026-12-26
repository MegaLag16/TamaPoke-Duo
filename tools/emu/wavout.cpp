// Renders the synth to a .wav so audio can be judged WITHOUT a board.
//
// Until now audio was the one thing nobody could check here: the emulator stubs
// sfxPlay() to silence, so the only way to hear a change was to flash a board
// and listen, which is a terrible loop for something you want to iterate on.
// This turns that into: run a command, double-click a file.
//
//   tools/emu/tamapoke-emu --wav out.wav --demo duty
//
// It drives the same GbSynth the firmware uses, so what comes out of the
// speaker should be what comes out of this file.
#include "../../audioseq.h"
#include "../../gbsynth.h"
#include "../../music.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>

static void put32(FILE *f, uint32_t v) { fwrite(&v, 4, 1, f); }
static void put16(FILE *f, uint16_t v) { fwrite(&v, 2, 1, f); }

static void writeWav(const char *path, const std::vector<int16_t> &s) {
  FILE *f = fopen(path, "wb");
  if (!f) { fprintf(stderr, "cannot write %s\n", path); return; }
  uint32_t bytes = (uint32_t)(s.size() * 2);
  fwrite("RIFF", 1, 4, f); put32(f, 36 + bytes); fwrite("WAVE", 1, 4, f);
  fwrite("fmt ", 1, 4, f); put32(f, 16); put16(f, 1); put16(f, 1);
  put32(f, GB_RATE); put32(f, GB_RATE * 2); put16(f, 2); put16(f, 16);
  fwrite("data", 1, 4, f); put32(f, bytes);
  fwrite(s.data(), 2, s.size(), f);
  fclose(f);
  printf("wrote %s (%.1f s, %zu samples)\n", path,
         (double)s.size() / GB_RATE, s.size());
}

// Renders whatever the synth currently has queued for `ms`, appending.
static void run(GbSynth &syn, std::vector<int16_t> &out, uint32_t ms) {
  size_t n = (size_t)((uint64_t)ms * GB_RATE / 1000);
  size_t at = out.size();
  out.resize(at + n);
  syn.render(out.data() + at, n, 8);
}

// A note in the Game Boy's own frequency units, so this reads like the data in
// the pret disassemblies rather than like Hz.
static uint16_t gbNote(int semitonesAboveC4) {
  // C4 is about 262 Hz; f = 2048 - 131072/hz
  double hz = 261.63 * pow(2.0, semitonesAboveC4 / 12.0);
  int f = (int)(2048.0 - 131072.0 / hz);
  if (f < 0) f = 0;
  if (f > 2047) f = 2047;
  return (uint16_t)f;
}

int wavMain(const char *path, const char *demo) {
  GbSynth syn;
  std::vector<int16_t> out;
  std::string d = demo ? demo : "tour";

  if (d == "duty") {
    // the four duty cycles on the same note, so the difference is obvious
    for (uint8_t dz = 0; dz < 4; dz++) {
      syn.note(0, gbNote(12), dz, 15, 0, 0, 400);
      run(syn, out, 450);
    }
  } else if (d == "env") {
    syn.note(0, gbNote(12), 2, 15, 0, 0, 600); run(syn, out, 650);   // flat
    syn.note(0, gbNote(12), 2, 15, -1, 2, 600); run(syn, out, 650);  // decays
    syn.note(0, gbNote(12), 1, 15, -1, 1, 600); run(syn, out, 650);  // fast decay
  } else if (d == "noise") {
    for (uint16_t p : {2, 4, 8, 16, 32}) {
      syn.noise(15, -1, 2, 300, p);
      run(syn, out, 350);
    }
  } else if (d == "two") {
    // a melody over a bass line: the thing one voice could never do
    static const int mel[] = {12, 14, 16, 19, 16, 14, 12, 7};
    static const int bass[] = {0, 0, 5, 5, 7, 7, 0, 0};
    for (int i = 0; i < 8; i++) {
      syn.note(0, gbNote(mel[i]), 1, 13, -1, 6, 260);
      syn.note(1, gbNote(bass[i] - 12), 2, 9, 0, 0, 260);
      run(syn, out, 270);
    }
  } else if (d == "fight") {
    // What the board plays: a fight with its effects, then the victory tune.
    static const struct { uint32_t ms; uint8_t id; } CUES[] = {
      {3000, SFX_TAP}, {3600, SFX_TAP}, {3700, SFX_HIT}, {4300, SFX_BEAM}, {6500, SFX_TAP},
      {7100, SFX_TAP}, {7200, SFX_SUPER}, {7800, SFX_STATUS}, {10000, SFX_TAP},
      {10600, SFX_TAP}, {10700, SFX_HIT}, {13500, SFX_FAINT},
    };
    AudioSeq seq;
    const size_t total = 21 * GB_RATE, over = 14 * GB_RATE;
    size_t c = 0;
    while (out.size() < total) {
      size_t at = out.size();
      seq.music(at < over ? MUS_BATTLE : MUS_VICTORY);
      if (c < sizeof(CUES) / sizeof(CUES[0]) && !seq.effectBusy() &&
          at >= (size_t)CUES[c].ms * GB_RATE / 1000)
        seq.effect(CUES[c++].id);
      out.resize(at + 256);
      seq.render(out.data() + at, 256, 8);
    }
  } else if (d == "gym" || d == "trainer" || d == "wild" || d == "win") {
    // A REAL battle theme, exactly as the data says.
    int k = (d == "gym") ? 0 : (d == "trainer") ? 1 : (d == "wild") ? 2 : 3;
    const MusicTrack &m = MUSIC_TBL[k];
    printf("playing %s\n", m.name);
    uint32_t left[3] = {0, 0, 0};
    uint16_t at[3] = {0, 0, 0};
    for (uint32_t clock = 0; clock < 30000; ) {      // 30 s is plenty to judge it
      uint32_t step = 0;
      for (int c = 0; c < 3; c++) {
        if (!left[c] && at[c] < m.count[c]) {
          const MusicNote &n = m.notes[c][at[c]++];
          left[c] = n.ms;
          if (!n.freq) syn.silence(c == 2 ? 3 : c);
          else if (c == 2) syn.wave(n.freq, n.duty, n.vol, n.ms);
          else syn.note(c, n.freq, n.duty, n.vol, n.envDir, n.envPeriod, n.ms);
        }
        if (left[c] && (!step || left[c] < step)) step = left[c];
      }
      if (!step) break;
      run(syn, out, step);
      for (uint32_t &l : left) if (l) l -= step;
      clock += step;
    }
  } else {
    // the tour: everything at once, in the order it was built
    for (uint8_t dz = 0; dz < 4; dz++) { syn.note(0, gbNote(12), dz, 15, 0, 0, 250); run(syn, out, 280); }
    syn.note(0, gbNote(12), 2, 15, -1, 2, 700); run(syn, out, 800);
    syn.noise(15, -1, 3, 400, 4); run(syn, out, 500);
    static const int mel[] = {12, 16, 19, 24, 19, 16};
    for (int i = 0; i < 6; i++) {
      syn.note(0, gbNote(mel[i]), 1, 13, -1, 8, 220);
      syn.note(1, gbNote(mel[i] - 19), 2, 8, 0, 0, 220);
      run(syn, out, 230);
    }
  }
  writeWav(path, out);
  return 0;
}
