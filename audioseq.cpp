#include "audioseq.h"
#include "music.h"

struct SfxNote { uint16_t f, ms; };

static const SfxNote N_TAP[]    = {{880, 35}};
static const SfxNote N_EAT[]    = {{660, 45}, {0, 12}, {660, 45}};
static const SfxNote N_PLAY[]   = {{784, 45}, {988, 60}};
static const SfxNote N_HEART[]  = {{1047, 55}, {1319, 90}};
static const SfxNote N_HATCH[]  = {{523, 80}, {659, 80}, {784, 110}, {1047, 170}};
static const SfxNote N_EVOLVE[] = {{523, 80}, {659, 80}, {784, 80}, {1047, 90}, {1319, 230}};
static const SfxNote N_MEDAL[]  = {{784, 70}, {0, 25}, {784, 70}, {0, 25}, {1047, 200}};
static const SfxNote N_DENY[]   = {{300, 110}, {200, 170}};
static const SfxNote N_BYE[]    = {{784, 150}, {659, 150}, {523, 280}};
static const SfxNote N_LEVEL[]  = {{784, 70}, {1047, 130}};

struct SfxDef { const SfxNote *n; uint8_t len; };
// battle cues, deliberately short: they land between turns, not over them
static const SfxNote N_HIT[]    = { {180, 40}, {120, 50} };
static const SfxNote N_BEAM[]   = { {880, 30}, {1180, 30}, {1560, 60} };
static const SfxNote N_STATUS[] = { {440, 60}, {370, 60}, {330, 90} };
static const SfxNote N_SUPER[]  = { {1200, 40}, {1600, 40}, {2000, 80} };
static const SfxNote N_FAINT[]  = { {520, 90}, {400, 110}, {300, 140}, {200, 200} };
static const SfxNote N_VICTORY[] = { {784, 120}, {784, 120}, {784, 120}, {1047, 320},
                                  {880, 140}, {1047, 420} };

static const SfxNote N_PAD1[]   = {{262, 200}};
static const SfxNote N_PAD2[]   = {{330, 200}};
static const SfxNote N_PAD3[]   = {{392, 200}};
static const SfxNote N_PAD4[]   = {{523, 200}};
static const SfxNote N_JUMP[]   = {{440, 30}, {660, 40}};

static const SfxDef SFX[SFX_COUNT] = {
  {N_TAP, 1}, {N_EAT, 3}, {N_PLAY, 2}, {N_HEART, 2}, {N_HATCH, 4},
  {N_EVOLVE, 5}, {N_MEDAL, 5}, {N_DENY, 2}, {N_BYE, 3}, {N_LEVEL, 2},
  {N_HIT, 2}, {N_BEAM, 3}, {N_STATUS, 3}, {N_SUPER, 3}, {N_FAINT, 4},
  {N_VICTORY, 6},
  {N_PAD1, 1}, {N_PAD2, 1}, {N_PAD3, 1}, {N_PAD4, 1}, {N_JUMP, 2},
};

// The rhythm game's tune: eight bars at 560 ms a beat, written for this game. The bass
// lands on every beat, because that is what the circles close on (BEAT in minigames.cpp).
static const MusicNote RHY_LEADV[] = {
  {1797,2,11,-1,3,280}, {1849,2,11,-1,3,280}, {1881,2,11,-1,3,280}, {1849,2,11,-1,3,280},
  {1899,2,11,-1,3,280}, {1881,2,11,-1,3,280}, {1849,2,11,-1,3,280}, {0,2,0,-1,3,280},
  {1825,2,11,-1,3,280}, {1860,2,11,-1,3,280}, {1899,2,11,-1,3,280}, {1860,2,11,-1,3,280},
  {1881,2,11,-1,3,280}, {0,2,0,-1,3,280}, {1825,2,11,-1,3,280}, {0,2,0,-1,3,280},
  {1797,2,11,-1,3,280}, {1849,2,11,-1,3,280}, {1881,2,11,-1,3,280}, {1923,2,11,-1,3,280},
  {1915,2,11,-1,3,280}, {1881,2,11,-1,3,280}, {1849,2,11,-1,3,280}, {0,2,0,-1,3,280},
  {1825,2,11,-1,3,280}, {1849,2,11,-1,3,280}, {1860,2,11,-1,3,280}, {1825,2,11,-1,3,280},
  {1881,2,11,-1,3,280}, {0,2,0,-1,3,280}, {0,2,0,-1,3,280}, {0,2,0,-1,3,280},
  {1750,2,11,-1,3,280}, {1797,2,11,-1,3,280}, {1849,2,11,-1,3,280}, {1797,2,11,-1,3,280},
  {1860,2,11,-1,3,280}, {1849,2,11,-1,3,280}, {1797,2,11,-1,3,280}, {0,2,0,-1,3,280},
  {1714,2,11,-1,3,280}, {1783,2,11,-1,3,280}, {1825,2,11,-1,3,280}, {1783,2,11,-1,3,280},
  {1849,2,11,-1,3,280}, {1825,2,11,-1,3,280}, {1783,2,11,-1,3,280}, {0,2,0,-1,3,280},
  {1750,2,11,-1,3,280}, {1797,2,11,-1,3,280}, {1860,2,11,-1,3,280}, {1899,2,11,-1,3,280},
  {1881,2,11,-1,3,280}, {1849,2,11,-1,3,280}, {1825,2,11,-1,3,280}, {1849,2,11,-1,3,280},
  {1797,2,11,-1,3,280}, {0,2,0,-1,3,280}, {1714,2,11,-1,3,280}, {0,2,0,-1,3,280},
  {1797,2,11,-1,3,280}, {0,2,0,-1,3,280}, {0,2,0,-1,3,280}, {0,2,0,-1,3,280},
};
static const MusicNote RHY_CHORD[] = {
  {0,0,0,0,0,280}, {1650,1,6,-1,2,280}, {0,0,0,0,0,280}, {1714,1,6,-1,2,280},
  {0,0,0,0,0,280}, {1650,1,6,-1,2,280}, {0,0,0,0,0,280}, {1714,1,6,-1,2,280},
  {0,0,0,0,0,280}, {1673,1,6,-1,2,280}, {0,0,0,0,0,280}, {1750,1,6,-1,2,280},
  {0,0,0,0,0,280}, {1673,1,6,-1,2,280}, {0,0,0,0,0,280}, {1750,1,6,-1,2,280},
  {0,0,0,0,0,280}, {1650,1,6,-1,2,280}, {0,0,0,0,0,280}, {1714,1,6,-1,2,280},
  {0,0,0,0,0,280}, {1650,1,6,-1,2,280}, {0,0,0,0,0,280}, {1714,1,6,-1,2,280},
  {0,0,0,0,0,280}, {1673,1,6,-1,2,280}, {0,0,0,0,0,280}, {1783,1,6,-1,2,280},
  {0,0,0,0,0,280}, {1673,1,6,-1,2,280}, {0,0,0,0,0,280}, {1783,1,6,-1,2,280},
  {0,0,0,0,0,280}, {1650,1,6,-1,2,280}, {0,0,0,0,0,280}, {1750,1,6,-1,2,280},
  {0,0,0,0,0,280}, {1650,1,6,-1,2,280}, {0,0,0,0,0,280}, {1750,1,6,-1,2,280},
  {0,0,0,0,0,280}, {1602,1,6,-1,2,280}, {0,0,0,0,0,280}, {1714,1,6,-1,2,280},
  {0,0,0,0,0,280}, {1602,1,6,-1,2,280}, {0,0,0,0,0,280}, {1714,1,6,-1,2,280},
  {0,0,0,0,0,280}, {1673,1,6,-1,2,280}, {0,0,0,0,0,280}, {1750,1,6,-1,2,280},
  {0,0,0,0,0,280}, {1673,1,6,-1,2,280}, {0,0,0,0,0,280}, {1750,1,6,-1,2,280},
  {0,0,0,0,0,280}, {1650,1,6,-1,2,280}, {0,0,0,0,0,280}, {1714,1,6,-1,2,280},
  {0,0,0,0,0,280}, {1650,1,6,-1,2,280}, {0,0,0,0,0,280}, {1714,1,6,-1,2,280},
};
static const MusicNote RHY_BASS[] = {
  {1547,0,3,0,0,200}, {0,0,0,0,0,360}, {1547,0,3,0,0,200}, {0,0,0,0,0,360},
  {1379,0,3,0,0,200}, {0,0,0,0,0,360}, {1547,0,3,0,0,200}, {0,0,0,0,0,360},
  {1602,0,3,0,0,200}, {0,0,0,0,0,360}, {1602,0,3,0,0,200}, {0,0,0,0,0,360},
  {1452,0,3,0,0,200}, {0,0,0,0,0,360}, {1602,0,3,0,0,200}, {0,0,0,0,0,360},
  {1547,0,3,0,0,200}, {0,0,0,0,0,360}, {1547,0,3,0,0,200}, {0,0,0,0,0,360},
  {1379,0,3,0,0,200}, {0,0,0,0,0,360}, {1547,0,3,0,0,200}, {0,0,0,0,0,360},
  {1379,0,3,0,0,200}, {0,0,0,0,0,360}, {1379,0,3,0,0,200}, {0,0,0,0,0,360},
  {1602,0,3,0,0,200}, {0,0,0,0,0,360}, {1379,0,3,0,0,200}, {0,0,0,0,0,360},
  {1452,0,3,0,0,200}, {0,0,0,0,0,360}, {1452,0,3,0,0,200}, {0,0,0,0,0,360},
  {1650,0,3,0,0,200}, {0,0,0,0,0,360}, {1452,0,3,0,0,200}, {0,0,0,0,0,360},
  {1379,0,3,0,0,200}, {0,0,0,0,0,360}, {1379,0,3,0,0,200}, {0,0,0,0,0,360},
  {1602,0,3,0,0,200}, {0,0,0,0,0,360}, {1379,0,3,0,0,200}, {0,0,0,0,0,360},
  {1297,0,3,0,0,200}, {0,0,0,0,0,360}, {1297,0,3,0,0,200}, {0,0,0,0,0,360},
  {1547,0,3,0,0,200}, {0,0,0,0,0,360}, {1297,0,3,0,0,200}, {0,0,0,0,0,360},
  {1547,0,3,0,0,200}, {0,0,0,0,0,360}, {1547,0,3,0,0,200}, {0,0,0,0,0,360},
  {1379,0,3,0,0,200}, {0,0,0,0,0,360}, {1547,0,3,0,0,200}, {0,0,0,0,0,360},
};
static const MusicTrack RHYTHM = {
  { RHY_LEADV, RHY_CHORD, RHY_BASS }, { 64, 64, 64 }, { 0, 0, 0 }, "rhythm" };

// The SFX tables are written in Hz; the synth speaks the Game Boy's frequency
// register. Converting here means the cues did not have to be rewritten.
static uint16_t hzToGb(uint16_t hz) {
  if (!hz) return 0;
  int32_t f = 2048 - (int32_t)(131072u / hz);
  return (f < 0 || f > 2047) ? 0 : (uint16_t)f;
}

#define MS_SAMPLES(ms) ((uint32_t)(ms) * (GB_RATE / 1000))

void AudioSeq::music(uint8_t id) {
  if (id == tuneId) return;
  tuneId = id;
  for (Chan &k : ch) k = Chan();
  if (!fx || fxNoise) syn.silence(0);
  syn.silence(1);
  syn.silence(3);
  // MUS_RHYTHM is our own; the rest come from music.h:
  // 0 = the gym leader battle, 2 = the wild battle, 3 = the victory fanfare
  tune = (id == MUS_BATTLE) ? &MUSIC_TBL[0]
       : (id == MUS_WILD) ? &MUSIC_TBL[2]
       : (id == MUS_VICTORY) ? &MUSIC_TBL[3]
       : (id == MUS_RHYTHM) ? &RHYTHM : nullptr;
}

void AudioSeq::effect(uint8_t id) {
  if (id >= SFX_COUNT) return;
  fx = SFX[id].n;
  fxLen = SFX[id].len;
  fxAt = 0;
  // percussion for the impact cues, a pulse for everything else
  fxNoise = (id == SFX_HIT || id == SFX_FAINT);
  startEffectNote();
}

void AudioSeq::stop() {
  syn.allOff();
  fx = nullptr;
  tune = nullptr;
  tuneId = MUS_NONE;
}

void AudioSeq::startEffectNote() {
  const SfxNote &n = fx[fxAt];
  fxLeft = MS_SAMPLES(n.ms);
  if (fxNoise) syn.noise(13, -1, 2, n.ms, (uint16_t)(4 + fxAt * 4));
  else if (n.f) syn.note(0, hzToGb(n.f), 1, 14, -1, 4, n.ms);
  else syn.silence(0);
}

// Starts whatever is due on this exact sample.
void AudioSeq::startNotes() {
  if (fx && !fxLeft) {
    if (++fxAt < fxLen) startEffectNote();
    else fx = nullptr;
  }
  if (!tune) return;
  for (uint8_t c = 0; c < 3; c++) {
    Chan &k = ch[c];
    if (k.done || k.left) continue;
    uint16_t count = tune->count[c], loop = tune->loop[c];
    if (k.at >= count) {
      if (loop >= count) { k.done = true; continue; }   // plays once
      k.at = loop;                                      // the intro is not repeated
    }
    const MusicNote &n = tune->notes[c][k.at++];
    k.left = MS_SAMPLES(n.ms);
    if (c == 0 && fx && !fxNoise) continue;   // lent out; the tune counts on
    if (c == 2) {
      if (n.freq) syn.wave(n.freq, n.duty, n.vol, n.ms);
      else syn.silence(3);
    } else if (n.freq) syn.note(c, n.freq, n.duty, n.vol, n.envDir, n.envPeriod, n.ms);
    else syn.silence(c);
  }
  if (ch[0].done && ch[1].done && ch[2].done) tune = nullptr;   // tuneId stays: do not restart it
}

void AudioSeq::render(int16_t *out, size_t n, uint8_t volume) {
  while (n) {
    startNotes();
    uint32_t step = n;
    if (fx && fxLeft < step) step = fxLeft;
    if (tune)
      for (const Chan &k : ch)
        if (!k.done && k.left < step) step = k.left;
    syn.render(out, step, volume);
    out += step;
    n -= step;
    if (fx) fxLeft -= step;
    if (tune)
      for (Chan &k : ch)
        if (!k.done) k.left -= step;
  }
}
