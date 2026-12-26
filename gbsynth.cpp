#include "gbsynth.h"

// Duty patterns as a threshold on the phase: a pulse is high while the phase is
// below the threshold. 12.5 / 25 / 50 / 75 %, the Game Boy's four.
static const uint32_t DUTY[4] = {
  0x2000u,   // 12.5%  -- thin and reedy, the classic lead
  0x4000u,   // 25%
  0x8000u,   // 50%    -- the fat square
  0xC000u,   // 75%    (sounds like 25% inverted, as on hardware)
};

// The envelope ticks at 64 Hz on real hardware, so one step is this many
// samples. Keeping the real rate matters: it is why a decay sounds like a Game
// Boy decay rather than an arbitrary fade.
#define ENV_SAMPLES (GB_RATE / 64)

void GbSynth::note(uint8_t ch, uint16_t gbFreq, uint8_t duty, uint8_t vol,
                   int8_t envDir, uint8_t envPeriod, uint32_t ms) {
  if (ch >= 2) return;
  GbVoice &g = v[ch];
  uint32_t hz = gbFreqHz(gbFreq);
  g.noise = false;
  g.step = hz ? (uint32_t)((uint64_t)hz * 65536u / GB_RATE) : 0;
  g.duty = duty & 3;
  g.vol = vol > 15 ? 15 : vol;
  g.envDir = envDir;
  g.envPeriod = envPeriod;
  g.envCount = envPeriod ? (uint32_t)envPeriod * ENV_SAMPLES : 0;
  g.left = (uint32_t)((uint64_t)ms * GB_RATE / 1000);
  g.phase = 0;
}

void GbSynth::noise(uint8_t vol, int8_t envDir, uint8_t envPeriod, uint32_t ms,
                    uint16_t period) {
  GbVoice &g = v[2];
  g.noise = true;
  g.lfsr = 0x7FFF;
  // `period` is how many samples pass between clocks of the shift register:
  // small is a bright hiss, large is a low rumble.
  if (!period) period = 4;
  g.step = 65536u / period;
  g.vol = vol > 15 ? 15 : vol;
  g.envDir = envDir;
  g.envPeriod = envPeriod;
  g.envCount = envPeriod ? (uint32_t)envPeriod * ENV_SAMPLES : 0;
  g.left = (uint32_t)((uint64_t)ms * GB_RATE / 1000);
  g.phase = 0;
}

// audio/wave_samples.asm in pret/pokered, the five the battle music can use.
static const uint8_t WAVES[5][32] = {
  { 0, 2, 4, 6, 8,10,12,14,15,15,15,14,14,13,13,12,12,11,10, 9, 8, 7, 6, 5, 4, 4, 3, 3, 2, 2, 1, 1},
  { 0, 2, 4, 6, 8,10,12,14,14,15,15,15,15,14,14,14,13,13,12,11,10, 9, 8, 7, 6, 5, 4, 3, 2, 2, 1, 1},
  { 1, 3, 6, 9,11,13,14,14,14,14,15,15,15,15,14,13,13,14,15,15,15,15,14,14,14,14,13,11, 9, 6, 3, 1},
  { 0, 2, 4, 6, 8,10,12,13,14,15,15,14,13,14,15,15,14,14,13,12,11,10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0},
  { 0, 1, 2, 3, 4, 5, 6, 7, 8,10,12,13,14,14,15, 7, 7,15,14,14,13,12,10, 8, 7, 6, 5, 4, 3, 2, 1, 0},
};

void GbSynth::wave(uint16_t gbFreq, uint8_t instrument, uint8_t level, uint32_t ms) {
  GbVoice &g = v[3];
  g = GbVoice();
  if (gbFreq >= 2048 || !level) return;
  g.wave = WAVES[instrument < 5 ? instrument : 0];
  g.step = (uint32_t)(65536ull * 65536u / (2048u - gbFreq) / GB_RATE);
  g.vol = (uint8_t)(level > 3 ? 3 : level);
  g.left = (uint32_t)((uint64_t)ms * GB_RATE / 1000);
}

void GbSynth::silence(uint8_t ch) {
  if (ch < GB_VOICES) { v[ch].left = 0; v[ch].vol = 0; }
}

void GbSynth::allOff() {
  for (int i = 0; i < GB_VOICES; i++) silence((uint8_t)i);
}

bool GbSynth::busy() const {
  for (int i = 0; i < GB_VOICES; i++)
    if (v[i].left) return true;
  return false;
}

void GbSynth::render(int16_t *out, size_t n, uint8_t master) {
  if (master > 10) master = 10;
  // A single voice is comfortably audible at 150 per unit of master. The full
  // chord is too much for 16 bits at that scale, so the top is squeezed below.
  // The owner found level 1 of a straight 1..10 already loud: 10 is now what 5 was,
  // and each step below it takes off 2.5 dB, which sounds even all the way down.
  static const int16_t LEVEL[11] = { 0, 56, 75, 100, 133, 178, 237, 316, 422, 562, 750 };
  const int32_t scale = LEVEL[master];
  for (size_t i = 0; i < n; i++) {
    int32_t mix = 0;
    for (int c = 0; c < GB_VOICES; c++) {
      GbVoice &g = v[c];
      if (!g.left) continue;

      int32_t s;
      if (g.noise) {
        // 15-bit LFSR, exactly as the hardware does it: xor the bottom two bits
        // back into the top. This is the sound of every impact and every faint.
        g.phase += g.step;
        while (g.phase >= 0x10000u) {
          g.phase -= 0x10000u;
          uint16_t x = (uint16_t)((g.lfsr ^ (g.lfsr >> 1)) & 1);
          g.lfsr = (uint16_t)((g.lfsr >> 1) | (x << 14));
        }
        s = (g.lfsr & 1) ? 1 : -1;
      } else if (g.wave) {
        g.phase = (g.phase + g.step) & 0xFFFFu;
        mix += (2 * (int32_t)g.wave[g.phase >> 11] - 15) >> (g.vol - 1);
        g.left--;
        continue;
      } else if (g.step) {
        g.phase = (g.phase + g.step) & 0xFFFFu;
        s = (g.phase < DUTY[g.duty]) ? 1 : -1;
      } else {
        s = 0;
      }
      mix += s * (int32_t)g.vol;

      // envelope
      if (g.envPeriod && g.envDir) {
        if (g.envCount && --g.envCount == 0) {
          int nv = (int)g.vol + g.envDir;
          if (nv < 0) nv = 0;
          if (nv > 15) nv = 15;
          g.vol = (uint8_t)nv;
          g.envCount = (uint32_t)g.envPeriod * ENV_SAMPLES;
        }
      }
      g.left--;
    }
    int32_t o = mix * scale;
    // Above KNEE only a fifth gets through: loud passages stay loud, and four
    // voices at full (90000) come to 32400 instead of clipping.
    const int32_t KNEE = 18000;
    if (o > KNEE) o = KNEE + (o - KNEE) / 5;
    if (o < -KNEE) o = -KNEE + (o + KNEE) / 5;
    if (o > 32767) o = 32767;
    if (o < -32768) o = -32768;
    out[i] = (int16_t)o;
  }
}
