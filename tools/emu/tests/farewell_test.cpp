// The farewell says what will happen: the button, the dialog and what STAY TOGETHER
// does, in every language; an early retire keeps its own warning.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "i18n.h"
#include "pet.h"
#include "party.h"
#include "uitouch.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
uint32_t g_seed = 5; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX = 0, g_touchY = 0; volatile bool g_touchDown = false;
void FakeESP::restart() { exit(0); }
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }
void emuSkip(uint32_t);
void setup(); void render(); void onTap(int16_t, int16_t); void ensureMon();
int printWrapped(const char *, int, int);
extern Pet pet; extern UiCanvas *gfx; extern uint8_t choiceKind; extern bool menuOpen; extern uint32_t choiceUntil;
static int bad = 0;
static void ck(bool ok, const char *w) { printf("%s  %s\n", ok ? "PASS" : "FAIL", w); if (!ok) bad++; }
static void shot(const char *n) {
  render(); render();
  const char *d = getenv("SHOTS"); if (!d) return;
  char p[300]; snprintf(p, sizeof(p), "%s/%s.ppm", d, n); FILE *f = fopen(p, "wb"); if (!f) return;
  fprintf(f, "P6\n466 466\n255\n"); const uint16_t *b = gfx->buffer();
  for (int i = 0; i < 466 * 466; i++) { int x = i % 466 - 233, y = i / 466 - 233;
    uint16_t c = x * x + y * y > 233 * 233 ? 0 : b[i];
    fputc((c >> 11) << 3, f); fputc(((c >> 5) & 63) << 2, f); fputc((c & 31) << 3, f); }
  fclose(f);
}
int main() {
  setup(); pet.chooseStarter(4); pet.dbgHatchAs(6, false);
  pet.ageMinutes = FAREWELL_AGE_MIN; pet.checkLearnGates(); while (pet.hasLearnOffer()) pet.declineLearn();
  pet.lastSeenEpoch = 20450UL * 86400 + 13 * 3600;
  pet.fullness = pet.joy = pet.energy = pet.hygiene = 90; ensureMon();
  emuSkip(6000);
  shot("far_button");
  onTap(233, 200); ck(choiceKind == 2, "the button opens the dialog"); shot("far_dialog");
  onTap(233, 290); ck(!choiceKind && !pet.wantFarewellButton() && !pet.ceremony, "STAY TOGETHER: nothing ends, and it stops asking");
  menuOpen = true; onTap(233, 67 + 14 + 5 * 44 + 20); ck(choiceKind == 2, "RETIRE, once it is earned, is the same goodbye");
  onTap(233, 290); pet.ageMinutes = 600; menuOpen = true; onTap(233, 67 + 14 + 5 * 44 + 20);
  ck(choiceKind == 3, "before that it asks its own question"); choiceUntil = millis() + 9000; shot("retire_early"); choiceKind = 0;
  pet.ageMinutes = FAREWELL_AGE_MIN + 1440;
  static const char *NM[] = { "es", "en", "fr", "de", "it", "pt" };
  for (int l = 0; l < LANG_COUNT; l++) {
    gLang = (Lang)l; choiceKind = 2; choiceUntil = millis() + 9000;
    char n[30]; snprintf(n, sizeof(n), "far_%s", NM[l]); shot(n);
    bool ok = printWrapped(T(S_FAR_WHY), 141, 25) <= 3 && printWrapped(T(S_FAR_LATER), 329, 25) <= 2 &&
              strlen(T(S_FAR_GO)) <= 23 && strlen(T(S_FAR_STAY)) <= 23;
    ck(ok, NM[l]); choiceKind = 0;
  }
  gLang = LANG_EN;
  onTap(233, 200); onTap(233, 230); ck(pet.ceremony == CER_FAREWELL, "GOODBYE starts the farewell");
  printf("%s\n", bad ? "FAILURES" : "all good");
  return bad ? 1 : 0;
}
