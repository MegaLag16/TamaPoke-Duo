#pragma once
#include <stddef.h>
#include <stdint.h>

// Efectos de sonido del juego (cola, no bloqueante). El orden coincide con la
// tabla SFX de audio.cpp.
enum Sfx : uint8_t {
  SFX_TAP = 0,  // tocar / boton
  SFX_EAT,      // comer
  SFX_PLAY,     // punto del minijuego / golpe
  SFX_HEART,    // le gusta / mimo
  SFX_HATCH,    // eclosion
  SFX_EVOLVE,   // evolucion
  SFX_MEDAL,    // medalla / hito
  SFX_DENY,     // accion no permitida
  SFX_BYE,      // despedida
  SFX_LEVEL,    // sube de nivel
  // battle cues: a fight in silence is what made it feel flat
  SFX_HIT,      // a physical move landing
  SFX_BEAM,     // a special move
  SFX_STATUS,   // a status move or an ailment taking hold
  SFX_SUPER,    // super effective
  SFX_FAINT,    // something goes down
  SFX_VICTORY,  // the fight is won
  // mini games: the four pads of the pattern game (in order), and a jump
  SFX_PAD1, SFX_PAD2, SFX_PAD3, SFX_PAD4,
  SFX_JUMP,
  SFX_COUNT
};

// Background music. It keeps playing under the effects: see audioseq.h.
// MUS_VICTORY plays once and stops; the battle themes loop.
enum Music : uint8_t { MUS_NONE = 0, MUS_BATTLE, MUS_VICTORY, MUS_WILD, MUS_RHYTHM, MUS_COUNT };
void audioMusic(uint8_t id);

// 0..10. Stored, and applied as the square wave's amplitude; 0 is silence
// without disabling the system, which is what a mute expects to do.
// `store` false changes it without the flash write, for a button being held.
void audioSetVolume(uint8_t v, bool store = true);
uint8_t audioVolume();

void audioBegin();          // init ES8311 + I2S + amplificador + tarea de audio
void sfxPlay(uint8_t id);   // encola un efecto (no bloquea el loop)
void audioSetEnabled(bool on);
bool audioEnabled();
void audioQuiet(bool on);   // no music while the screen is off; effects still sound
bool audioBusy();           // sound is still leaving the speaker
// For the microphones (micin.cpp), which share the I2S port with the speaker.
void audioHush(bool on);    // keeps the game silent for as long as it is listening
bool audioEcho();           // the speaker is making a sound, or was a moment ago
bool audioMicRead(int16_t *stereo, size_t frames);   // waits for them; false: none came
uint32_t audioGaps();       // times the speaker ran out of samples (HEALTH)
