#include "mic.h"
#include "audio.h"
#include <Arduino.h>
#include <Wire.h>
#include "i2clock.h"   // the touch task shares this bus

// The two microphones, through the ES7210 converter: set up over I2C, heard over the
// same I2S port that feeds the speaker. Register numbers and values are the ones in
// Espressif's es7210 driver (esp-bsp, Apache-2.0) for 16 kHz, 16 bits and a 4.096 MHz
// clock, which is what audioBegin() starts. That the chip is on this board, and that
// microphones 1 and 2 are the two on the front, is from Waveshare's own examples.
//
// NOT heard on a board yet.
#define ES7210_ADDR 0x40
#define MIC_GAIN 0x0A         // 3 dB a step: 30 dB. Turn it down if shouting reads flat
#define MIC_SETTLE 25         // blocks thrown away first: old sound, and the chip waking up

Mic mic;

static volatile bool gListen = false;
static volatile uint32_t gTurn = 0;     // counts micBegin(), so that old blocks are not kept
static TaskHandle_t gTask = nullptr;
static QueueHandle_t gHeard = nullptr;

static bool es7W(uint8_t reg, uint8_t val) {
  I2cGuard bus;
  Wire.beginTransmission(ES7210_ADDR);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

struct RegVal { uint8_t reg, val; };
static const RegVal ES7_ON[] = {
  { 0x00, 0xFF }, { 0x00, 0x32 },                   // reset
  { 0x09, 0x30 }, { 0x0A, 0x30 },                   // how long it takes to start
  { 0x23, 0x2A }, { 0x22, 0x0A }, { 0x21, 0x2A }, { 0x20, 0x0A },   // high-pass filters
  { 0x11, 0x60 }, { 0x12, 0x00 },                   // plain I2S, 16 bits
  { 0x40, 0xC3 },                                   // analog power
  { 0x41, 0x70 }, { 0x42, 0x70 },                   // microphone bias 2.87 V
  { 0x43, MIC_GAIN | 0x10 }, { 0x44, MIC_GAIN | 0x10 },
  { 0x45, MIC_GAIN | 0x10 }, { 0x46, MIC_GAIN | 0x10 },
  { 0x47, 0x08 }, { 0x48, 0x08 }, { 0x49, 0x08 }, { 0x4A, 0x08 },   // microphones on
  { 0x07, 0x20 }, { 0x02, 0xC1 }, { 0x04, 0x01 }, { 0x05, 0x00 },   // 4.096 MHz / 16 kHz
  { 0x06, 0x04 },
  { 0x4B, 0x0F }, { 0x4C, 0x0F },                   // converters and amplifiers on
  { 0x00, 0x71 }, { 0x00, 0x41 },                   // go
};
// Everything written here is written again by ES7_ON, so it always wakes the same way.
static const RegVal ES7_OFF[] = {
  { 0x47, 0xFF }, { 0x48, 0xFF }, { 0x49, 0xFF }, { 0x4A, 0xFF },
  { 0x4B, 0xFF }, { 0x4C, 0xFF }, { 0x40, 0xC0 }, { 0x06, 0x07 },
};

float micLoud(const int16_t *s, int frames) {
  int32_t sum[2] = { 0, 0 };
  for (int i = 0; i < frames * 2; i++) sum[i & 1] += s[i];
  float sq = 0;
  for (int i = 0; i < frames * 2; i++) {
    float d = s[i] - (float)sum[i & 1] / frames;
    sq += d * d;
  }
  return sqrtf(sq / (frames * 2)) / 32768.0f;
}

// Turns sound into one number for each 16 ms and forgets it. -1: the speaker was on.
static void micTask(void *) {
  static int16_t buf[MIC_BLOCK * 2];
  uint32_t turn = 0;
  int skip = 0;
  for (;;) {
    if (!gListen) { ulTaskNotifyTake(pdTRUE, portMAX_DELAY); continue; }
    if (turn != gTurn) { turn = gTurn; skip = MIC_SETTLE; }
    if (!audioMicRead(buf, MIC_BLOCK)) { vTaskDelay(pdMS_TO_TICKS(20)); continue; }
    if (skip) { skip--; continue; }
    float r = audioEcho() ? -1.0f : micLoud(buf, MIC_BLOCK);
    if (gListen && turn == gTurn) xQueueSend(gHeard, &r, 0);
  }
}

bool micBegin(bool hush) {
  if (gListen) micEnd();
  bool ok = true;
  for (const RegVal &w : ES7_ON) ok = ok && es7W(w.reg, w.val);
  if (ok && !gHeard) gHeard = xQueueCreate(64, sizeof(float));      // a second of it
  if (ok && gHeard && !gTask)
    xTaskCreatePinnedToCore(micTask, "mic", 3072, nullptr, 2, &gTask, 0);
  if (!ok || !gHeard || !gTask) { Serial.println("ES7210 not answering: no microphone"); return false; }
  xQueueReset(gHeard);
  audioHush(hush);
  mic.drift = false;
  gTurn = gTurn + 1;
  gListen = true;
  xTaskNotifyGive(gTask);
  return true;
}

void micEnd() {
  if (!gListen) return;
  gListen = false;
  audioHush(false);
  for (const RegVal &w : ES7_OFF) es7W(w.reg, w.val);
  mic.level = 0;
}

bool micOn() { return gListen; }

void micPoll() {
  float r;
  if (!gHeard) return;
  while (xQueueReceive(gHeard, &r, 0) == pdTRUE) {
    if (!gListen) continue;
    if (r < 0) mic.deafen();
    else mic.feed(r);
  }
}
