// The microphone driver (micin.cpp) against an imaginary ES7210, and what mic.h makes
// of claps, voices, breath and a room that is not quite silent.
//
// The sounds are made up here. What a real room does to MIC_CLAP_* is for a board to say.
#include "Arduino.h"
#include "Wire.h"
#include "audio.h"
#include "mic.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>
#include <vector>
uint32_t g_seed = 1; FakeSerial Serial;
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }
static int bad = 0;
static void ck(bool ok, const char *w) { printf("%s  %s\n", ok ? "PASS" : "FAIL", w); if (!ok) bad++; }

struct Chip {
  uint8_t r[256] = {}, buf[4]; int n = 0, writes = 0; bool ok = false, gone = false;
  void beginTransmission(uint8_t a) { n = 0; ok = a == 0x40 && !gone; }
  void write(uint8_t b) { if (n < 4) buf[n++] = b; }
  uint8_t endTransmission(bool = true) { if (!ok) return 2; if (n == 2) r[buf[0]] = buf[1]; writes++; return 0; }
} chip;

// just enough of FreeRTOS: the task's body is called by hand, and thrown out of its
// endless loop when the sound runs out
struct Stop {};
typedef std::deque<float> *QueueHandle_t;
typedef void *TaskHandle_t;
static std::vector<std::vector<int16_t>> sound;      // blocks still to be heard
static size_t at = 0;
static bool busy = false, hushed = false;
static void (*body)(void *) = nullptr;
#undef pdTRUE
#undef portMAX_DELAY
#undef pdMS_TO_TICKS
#define pdTRUE 1
#define portMAX_DELAY 0xFFFFFFFFu
#define pdMS_TO_TICKS(x) (x)
#define ulTaskNotifyTake(a, b) throw Stop()
#define vTaskDelay(t) throw Stop()
#define xTaskNotifyGive(t) ((void)(t))
#define xQueueCreate(n, s) (new std::deque<float>)
#define xQueueReset(q) (q)->clear()
#define xTaskCreatePinnedToCore(f, a, b, c, d, h, e) (body = f, *(h) = (void *)1)
static int xQueueSend(QueueHandle_t q, const float *v, int) { if (q->size() >= 64) return 0; q->push_back(*v); return 1; }
static int xQueueReceive(QueueHandle_t q, float *v, int) { if (q->empty()) return 0; *v = q->front(); q->pop_front(); return 1; }
bool audioMicRead(int16_t *s, size_t frames) {
  micPoll();                           // the loop, which empties the queue all the time
  if (at >= sound.size()) return false;
  memcpy(s, sound[at++].data(), frames * 4);
  return true;
}
bool audioEcho() { return busy; }
void audioHush(bool on) { hushed = on; }
#define Wire chip
#include "../../../micin.cpp"

static float rnd() { return random(20001) / 10000.0f - 1; }
static void play(float amp, int blocks, int offset = 0) {   // hiss of a given strength
  for (int b = 0; b < blocks; b++) {
    std::vector<int16_t> v(MIC_BLOCK * 2);
    for (int i = 0; i < MIC_BLOCK * 2; i++) v[i] = (int16_t)(rnd() * amp * 32767 + (i & 1 ? offset : -offset));
    sound.push_back(v);
  }
}
static void clapSound() { play(0.5f, 1); play(0.25f, 1); play(0.05f, 1); play(0.012f, 2); }
// Each call starts the task afresh, so it throws away the first blocks: these are loud.
static void hearAll() {
  std::vector<std::vector<int16_t>> all; all.swap(sound);
  play(0.9f, MIC_SETTLE);
  sound.insert(sound.end(), all.begin(), all.end());
  at = 0;
  try { body(nullptr); } catch (Stop &) {}
  micPoll();
  sound.clear();
}

int main() {
  chip.gone = true;
  ck(!micBegin(true) && !micOn() && !hushed, "no chip: it says so, and sound stays on");
  chip.gone = false;
  ck(micBegin(true) && micOn() && hushed, "it starts, and the game goes quiet");
  ck(chip.r[0x00] == 0x41 && chip.r[0x02] == 0xC1 && chip.r[0x11] == 0x60 && chip.r[0x43] == 0x1A && chip.r[0x4B] == 0x0F,
     "the chip is set up for 16 kHz and 16 bits");

  mic.learnQuiet();
  play(0.003f, MIC_LEARN); hearAll();
  ck(mic.learnDone() && !mic.dead && mic.floorDb < -50 && mic.floorDb > -65, "it learns the room, not the pop of starting");

  uint32_t c = mic.claps;
  play(0.003f, 20); hearAll(); ck(mic.claps == c && mic.level == 0, "a quiet room is nothing");
  for (int i = 0; i < 5; i++) { clapSound(); play(0.003f, 25); }
  hearAll(); ck(mic.claps == c + 5, "five claps are five");
  c = mic.claps; clapSound(); play(0.003f, 10); clapSound(); play(0.003f, 25); hearAll();
  ck(mic.claps == c + 2, "two quick ones are two");
  c = mic.claps; play(0.2f, 60); hearAll();
  ck(mic.claps == c && mic.level > 0.6f, "a long shout is loud, and no clap");
  play(0.003f, 40); hearAll(); ck(mic.level < 0.05f, "and silence is silence again");
  play(0.02f, 40); hearAll(); ck(mic.level > 0.05f && mic.level < 0.6f && mic.claps == c, "blowing gently is in between");
  play(0.003f, 40); hearAll();

  busy = true; clapSound(); play(0.003f, 5); hearAll(); busy = false; play(0.003f, 5); hearAll();
  ck(mic.claps == c, "the speaker's own sound does not count");
  play(0.003f, 25); hearAll(); mic.deafen(); clapSound(); play(0.003f, 25); hearAll();
  ck(mic.claps == c, "nor does a finger tapping the glass");

  int16_t s[MIC_BLOCK * 2];
  for (int i = 0; i < MIC_BLOCK * 2; i++) s[i] = i & 1 ? 9000 : -9000;
  ck(micLoud(s, MIC_BLOCK) < 1e-4f, "a steady offset is not loudness");

  micEnd();
  ck(!micOn() && !hushed && chip.r[0x4B] == 0xFF && chip.r[0x06] == 0x07, "it is switched off, and sound comes back");
  int w = chip.writes; micEnd(); ck(chip.writes == w, "twice does nothing");

  ck(micBegin(false) && !hushed, "it can listen without a hush, and starts again");
  mic.learnQuiet();
  play(0, MIC_LEARN); hearAll();
  ck(mic.learnDone() && mic.dead, "a chip that hears nothing at all is noticed");
  micEnd();
  printf(bad ? "FAILURES\n" : "ALL PASS\n");
  return bad != 0;
}
