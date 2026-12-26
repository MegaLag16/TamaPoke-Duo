// Music and effects together, by measuring the samples the board would play.
//
// Two bugs reached real boards here: the songs ran 2.5 times too slow, so every
// note died away before the next, and each effect stopped the tune while it
// played. Neither can be seen in a screenshot, but both can be counted.
#include "audioseq.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

static int bad = 0;
static void ck(bool ok, const char *w) { printf("%s  %s\n", ok ? "PASS" : "FAIL", w); if (!ok) bad++; }

typedef std::vector<int16_t> Wav;
struct Cue { double at; uint8_t id; };

// Renders in the same 256-sample chunks as the board's task.
static Wav play(uint8_t mus, double secs, std::vector<Cue> cues = {}) {
  AudioSeq s;
  Wav w;
  int16_t b[256];
  size_t c = 0;
  while (w.size() < secs * GB_RATE) {
    s.music(mus);
    if (c < cues.size() && !s.effectBusy() && w.size() >= cues[c].at * GB_RATE)
      s.effect(cues[c++].id);
    s.render(b, 256, 7);
    w.insert(w.end(), b, b + 256);
  }
  return w;
}
static double longestGap(const Wav &w) {
  size_t run = 0, best = 0;
  for (int16_t v : w) { run = v ? 0 : run + 1; if (run > best) best = run; }
  return (double)best / GB_RATE;
}
static double lastSound(const Wav &w) {
  size_t i = w.size();
  while (i && !w[i - 1]) i--;
  return (double)i / GB_RATE;
}

int main() {
  const uint8_t loops[] = { MUS_BATTLE, MUS_WILD };
  for (uint8_t m : loops) {
    double gap = longestGap(play(m, 60));
    printf("      theme %d: longest silence %.3f s\n", m, gap);
    ck(gap < 0.1, "a battle theme has no holes in it");
  }

  // The rhythm game counts on 560 ms beats, so its tune has to: all three voices the
  // same length, 32 beats, and never silent for long.
  {
    Wav w = play(MUS_RHYTHM, 40);
    ck(longestGap(w) < 0.3, "the rhythm tune keeps going");
    size_t loop = (size_t)(0.560 * 32 * GB_RATE);
    double a = 0, b = 0;
    for (size_t i = 0; i < loop; i++) { a += abs(w[i + loop]); b += abs(w[i + loop] - w[i]); }
    printf("      second time round differs by %.1f%%\n", 100 * b / a);
    ck(b < a * 0.05, "and comes round exactly every 32 beats");
  }

  // Effects over the tune: a tap, a hit, a super effective one, and a faint.
  Wav plain = play(MUS_BATTLE, 40);
  Wav busy = play(MUS_BATTLE, 40, { {3, SFX_TAP}, {5, SFX_HIT}, {5, SFX_SUPER},
                                    {9, SFX_FAINT}, {12, SFX_STATUS}, {20, SFX_MEDAL} });
  size_t diff = 0, after = 0;
  for (size_t i = 0; i < plain.size(); i++)
    if (plain[i] != busy[i]) { diff++; if (i > 25 * GB_RATE) after++; }
  ck(diff > 1000, "the effects can be heard");
  ck(after == 0, "and the tune has not lost a single sample of its place");
  ck(longestGap(busy) < 0.1, "nor gone quiet around them");

  // Everything at once at full volume must round off, not clip.
  {
    AudioSeq s; int16_t b[256]; int top = 0;
    for (int i = 0; i < 3600; i++) {
      s.music(MUS_BATTLE);
      if (i % 40 == 0 && !s.effectBusy()) s.effect(i % 80 ? SFX_HIT : SFX_SUPER);
      s.render(b, 256, 10);
      for (int16_t v : b) if (abs(v) > top) top = abs(v);
    }
    printf("      loudest sample: %d\n", top);
    ck(top > 18000 && top < 32767, "loud at full volume, and not clipped");
  }

  // The three voices go round together: one loop later it is the same music.
  Wav lng = play(MUS_WILD, 150);
  size_t from = 20 * GB_RATE, period = 0;
  for (size_t p = 25 * GB_RATE; p < 40 * GB_RATE && !period; p++) {
    size_t i = 0;
    while (i < 30000 && lng[from + i] == lng[from + p + i]) i++;
    if (i == 30000) period = p;
  }
  printf("      the wild theme loops every %.2f s\n", (double)period / GB_RATE);
  bool same = period != 0;
  for (size_t i = from; same && i + period < lng.size(); i++) same = lng[i] == lng[i + period];
  ck(same, "the voices are still together after several loops");

  Wav win = play(MUS_VICTORY, 60);
  double end = lastSound(win);
  printf("      the victory tune lasts %.2f s\n", end);
  ck(end > 3 && end < 7, "the victory tune plays once and stops");

  {
    AudioSeq s; int16_t b[256];
    s.music(MUS_VICTORY);
    for (int i = 0; i < 700; i++) { s.music(MUS_VICTORY); s.render(b, 256, 7); }
    ck(!s.active(), "a finished tune lets the amplifier switch off");
    s.effect(SFX_TAP); ck(s.active(), "an effect on its own wakes it");
    for (int i = 0; i < 10; i++) s.render(b, 256, 7);
    ck(!s.active() && !s.effectBusy(), "and ends by itself");
    s.music(MUS_BATTLE); s.render(b, 256, 7); s.stop(); s.render(b, 256, 7);
    bool quiet = true; for (int16_t v : b) if (v) quiet = false;
    ck(quiet && !s.active(), "switching the sound off is silence at once");
  }
  printf("%s\n", bad ? "FAILURES" : "all good");
  return bad ? 1 : 0;
}
