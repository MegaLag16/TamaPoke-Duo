// The BOOT button as a volume control, driven the way the board drives it: pin
// level plus interrupt, with the clock passed in so nothing here has to wait.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "audio.h"
#include <cstdio>
#include <vector>
uint32_t g_seed=5; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0; volatile bool g_touchDown=false;
void FakeESP::restart(){exit(0);}
int FakeSerial::available(){return 0;}
String FakeSerial::readStringUntil(char){return String("");}
void setup(); void render(); void handleVolumeButton(uint32_t now);
extern Pet pet; extern Arduino_Canvas *gfx;
extern bool screenOff, galleryOpen, galleryPick, galleryDirty;
extern uint32_t volShowUntil;
extern uint8_t g_emuVolStored;
static int bad=0;
static void ck(bool ok,const char*w){printf("%s  %s\n",ok?"PASS":"FAIL",w); if(!ok)bad++;}
static uint32_t T=100000;
static void hold(uint32_t ms){ emuBoot(true); for(uint32_t t=0;t<ms;t+=20){ handleVolumeButton(T); T+=20; }
  emuBoot(false); handleVolumeButton(T); T+=200; handleVolumeButton(T); }

int main(){
  setup(); render();
  if (pet.awaitingStarter()) pet.chooseStarter(4);
  if (pet.isEgg()) pet.dbgHatchAs(6,false);
  T = millis() + 100000;

  audioSetVolume(5); handleVolumeButton(T);
  hold(100);
  ck(audioVolume()==6, "a short press is one step up");
  ck(volShowUntil!=0, "and shows the bar");
  // the tap that a long redraw hides completely: pressed and released between polls
  emuBoot(true); emuBoot(false); handleVolumeButton(T); T+=200; handleVolumeButton(T);
  ck(audioVolume()==7, "a tap that fell between two polls still counts, once");
  // contact bounce right after the release
  emuBoot(true); handleVolumeButton(T); T+=80; emuBoot(false); handleVolumeButton(T);
  T+=5; emuBoot(true); emuBoot(false); handleVolumeButton(T); T+=200; handleVolumeButton(T);
  ck(audioVolume()==8, "bounce is not a second press");

  hold(500 + 220*2 + 60);
  ck(audioVolume()==5, "holding goes down a step at a time, and releasing adds nothing");
  hold(6000);
  ck(audioVolume()==0, "and stops at silence");
  for (int i=0;i<14;i++) hold(80);
  ck(audioVolume()==10, "and up stops at ten");

  audioSetVolume(5); hold(80);
  ck(audioVolume()==6 && g_emuVolStored==5, "no flash write while the player is still pressing");
  T+=5000; handleVolumeButton(T);
  ck(g_emuVolStored==6, "but it is stored once they stop");
  ck(volShowUntil==0, "and the bar goes away");

  T += 10000;
  screenOff=true; hold(100); hold(1500);
  ck(audioVolume()==6, "with the screen off the button does nothing");
  screenOff=false; T+=200; handleVolumeButton(T);
  ck(audioVolume()==6, "and nothing is left over when it comes back on");

  audioSetEnabled(false); hold(80);
  ck(audioEnabled() && audioVolume()==6, "louder while muted turns the sound back on");

  // the bar must really reach the panel, on a screen that does not redraw itself
  T+=20000; handleVolumeButton(T);
  galleryOpen=true; galleryPick=false; galleryDirty=true; render();
  std::vector<uint16_t> before(gfx->buffer(), gfx->buffer()+466*466);
  hold(80); render();
  int diff=0; for(int i=0;i<466*466;i++) diff += before[i]!=gfx->buffer()[i];
  ck(diff>1000, "the bar is drawn over the Pokedex grid");
  T+=40000; handleVolumeButton(T); render();
  diff=0; for(int i=0;i<466*466;i++) diff += before[i]!=gfx->buffer()[i];
  ck(diff==0, "and leaves no trace of itself");
  printf(bad ? "FAILURES\n" : "ALL OK\n"); return bad?1:0;
}
