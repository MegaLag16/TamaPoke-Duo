#include "audio.h"
#include "audioseq.h"
#include "pin_config.h"
#include <Arduino.h>
#include <Wire.h>
#include <ESP_I2S.h>
#include <Preferences.h>

// ---------------------------------------------------------------------------
// Audio del TamaPoke: códec ES8311 (DAC -> amplificador PA -> altavoz) por I2S.
// Init del ES8311 portado del driver oficial de Espressif (esp-bsp), fijado a
// MCLK=4.096MHz (256*fs), 16kHz, 16-bit, esclavo I2S. Los efectos son tonos
// cuadrados (estilo Game Boy) sintetizados en una tarea aparte para no
// bloquear el loop de juego.
// ---------------------------------------------------------------------------

#define ES8311_ADDR 0x18
#define SAMPLE_RATE 16000

static I2SClass i2s;
static bool gReady = false;
static bool gOn = true;
static QueueHandle_t gQ = nullptr;

// ---- I2C del códec ----
static bool esW(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(ES8311_ADDR);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}
static uint8_t esR(uint8_t reg) {
  Wire.beginTransmission(ES8311_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(ES8311_ADDR, 1);
  return Wire.available() ? Wire.read() : 0;
}

// Secuencia de init VERIFICADA EN ESTA PLACA (proyecto PlaneRadar2.0, misma
// Waveshare 1.75). Clave: reloj DERIVADO DEL BCLK (reg01=0xBF, sin MCLK externo)
// y referencia interna que alimenta el DAC (reg44=0x58); sin esos dos el codec
// respondia por I2C pero no salia audio. 16kHz, 16-bit, esclavo I2S.
static bool es8311Init() {
  Wire.beginTransmission(ES8311_ADDR);
  if (Wire.endTransmission() != 0) return false;

  // open()
  esW(0x0D, 0xFA); esW(0x44, 0x08); esW(0x44, 0x08);  // power up + quirk de 1a escritura
  esW(0x01, 0x30); esW(0x02, 0x00); esW(0x03, 0x10); esW(0x16, 0x24);
  esW(0x04, 0x10); esW(0x05, 0x00); esW(0x0B, 0x00); esW(0x0C, 0x00);
  esW(0x10, 0x1F); esW(0x11, 0x7F);
  esW(0x00, 0x80); esW(0x00, 0x80);                   // reset clock, esclavo
  esW(0x01, 0xBF);                                    // clk src = BCLK (sin MCLK externo)
  { uint8_t r = esR(0x06); r &= ~0x20; esW(0x06, r); }  // SCLK no invertido
  esW(0x13, 0x10); esW(0x1B, 0x0A); esW(0x1C, 0x6A);
  esW(0x44, 0x58);                                    // referencia interna -> alimenta el DAC

  // config_sample(): BCLK*8 = DIG_MCLK
  esW(0x02, 0x18); esW(0x05, 0x00); esW(0x03, 0x10); esW(0x04, 0x20);
  { uint8_t r = esR(0x07); r &= 0xC0; esW(0x07, r); }
  esW(0x08, 0xFF);
  { uint8_t r = esR(0x06); r &= 0xE0; r |= 0x03; esW(0x06, r); }  // bclk_div=4

  // formato I2S 16-bit
  esW(0x09, 0x0C); esW(0x0A, 0x0C);

  // start() DAC esclavo
  esW(0x00, 0x80); esW(0x01, 0xBF); esW(0x09, 0x0C); esW(0x0A, 0x0C);
  esW(0x17, 0xBF); esW(0x0E, 0x02); esW(0x12, 0x00); esW(0x14, 0x1A);
  esW(0x0D, 0x01); esW(0x15, 0x40); esW(0x37, 0x08); esW(0x45, 0x00);

  // volumen + unmute
  esW(0x32, 0xBF);                                    // volumen DAC ~0 dB
  { uint8_t r = esR(0x31); r &= 0x9F; esW(0x31, r); }  // unmute
  return true;
}

static volatile uint8_t gMusic = MUS_NONE;
static volatile uint8_t gVol = 7;
static volatile uint32_t gGaps = 0;
static volatile bool gQuiet = false;
static volatile bool gAmp = false;
static volatile bool gHush = false;      // the microphones are being played with
static volatile uint32_t gLoudAt = 0;    // when the speaker last had something to say

#define CHUNK 256             // samples per write: 16 ms
#define DMA_MS 90             // what the I2S driver holds: 6 buffers of 240 frames
#define AMP_TAIL_MS 200       // silence sent before the amplifier goes off

static int16_t buf[CHUNK * 2];  // estéreo intercalado (L=R)
static int16_t mono[CHUNK];
static AudioSeq gSeq;

static void audioTask(void *) {
  uint8_t id;
  bool ampOn = false;
  uint32_t tail = 0;          // ms of silence sent since the last sound
  uint32_t lastWrite = 0;

  for (;;) {
    if (gOn && !gHush) {
      gSeq.music(gQuiet ? (uint8_t)MUS_NONE : gMusic);
    } else {
      gSeq.stop();
      xQueueReset(gQ);
    }
    // Asleep until an effect arrives, or just long enough to notice new music.
    if (!gSeq.effectBusy() &&
        xQueueReceive(gQ, &id, (gSeq.active() || ampOn) ? 0 : pdMS_TO_TICKS(40)) == pdTRUE)
      gSeq.effect(id);

    if (gSeq.active()) {
      tail = 0;
      if (!ampOn) { digitalWrite(PA, HIGH); delay(6); ampOn = gAmp = true; lastWrite = millis(); }
    } else if (!ampOn) {
      continue;
    } else if (tail >= AMP_TAIL_MS) {
      // Only now: what was written last is still leaving the DMA buffers for
      // DMA_MS after the write returns, and cutting the amp clipped it.
      digitalWrite(PA, LOW);
      ampOn = gAmp = false;
      continue;
    } else {
      tail += CHUNK * 1000 / GB_RATE;
    }

    gSeq.render(mono, CHUNK, gVol);
    for (size_t i = 0; i < CHUNK; i++) { buf[i * 2] = mono[i]; buf[i * 2 + 1] = mono[i]; }
    if (millis() - lastWrite > DMA_MS) gGaps = gGaps + 1;   // the speaker ran dry
    i2s.write((uint8_t *)buf, sizeof(buf));
    lastWrite = millis();
    if (!tail) gLoudAt = lastWrite ? lastWrite : 1;
  }
}

uint32_t audioGaps() { return gGaps; }
void audioQuiet(bool on) { gQuiet = on; }
bool audioBusy() { return gAmp || (gQ && uxQueueMessagesWaiting(gQ)); }

void audioHush(bool on) { gHush = on; }
// What was written last is still being played for DMA_MS, and rings in the room.
bool audioEcho() { return gLoudAt && millis() - gLoudAt < DMA_MS + 120; }
bool audioMicRead(int16_t *stereo, size_t frames) {
  size_t want = frames * 2 * sizeof(int16_t);
  return gReady && i2s.readBytes((char *)stereo, want) == want;
}

void audioMusic(uint8_t id) { gMusic = (id < MUS_COUNT) ? id : MUS_NONE; }

void audioSetVolume(uint8_t v, bool store) {
  gVol = v > 10 ? 10 : v;
  if (!store) return;
  Preferences p;
  p.begin("tamapoke", false);
  p.putUChar("vol", gVol);
  p.end();
}
uint8_t audioVolume() { return gVol; }

void audioBegin() {
  // I2S primero: arranca el MCLK que necesita el códec para engancharse
  pinMode(PA, OUTPUT);
  digitalWrite(PA, LOW);   // amp apagado; la tarea lo enciende al reproducir

  i2s.setPins(I2S_BCK_IO, I2S_WS_IO, I2S_DO_IO, I2S_DI_IO, I2S_MCK_IO);
  if (!i2s.begin(I2S_MODE_STD, SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT,
                 I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH)) {
    Serial.println("I2S begin fallo");
    return;
  }
  if (!es8311Init()) { Serial.println("ES8311 no responde (audio off)"); return; }

  Preferences p;
  p.begin("tamapoke", true);
  gOn = p.getBool("snd", true);
  gVol = p.getUChar("vol", 7);
  if (gVol > 10) gVol = 7;
  p.end();

  gReady = true;
  gQ = xQueueCreate(8, sizeof(uint8_t));
  // Above the touch task (2): it needs very little time, but needs it every 90 ms.
  xTaskCreatePinnedToCore(audioTask, "audio", 4096, nullptr, 3, nullptr, 0);
  sfxPlay(SFX_HATCH);  // jingle de arranque (confirma que suena)
}

void sfxPlay(uint8_t id) {
  if (gReady && gOn && gQ) xQueueSend(gQ, &id, 0);  // descarta si la cola esta llena
}

void audioSetEnabled(bool on) {
  gOn = on;
  Preferences p;
  p.begin("tamapoke", false);
  p.putBool("snd", on);
  p.end();
}
bool audioEnabled() { return gOn; }
