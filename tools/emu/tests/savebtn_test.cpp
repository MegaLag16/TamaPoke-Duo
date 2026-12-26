#include "audio.h"
// SAVE on the menu: it writes at once, and it never claims a save it cannot
// read back.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "party.h"
#include "i18n.h"
#include <cstdio>
#include <cstdlib>
uint32_t g_seed=5; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0; volatile bool g_touchDown=false;
void FakeESP::restart(){exit(0);}
int FakeSerial::available(){return 0;}
String FakeSerial::readStringUntil(char){return String("");}
void setup(); void render(); void onTap(int16_t,int16_t);
extern Pet pet; extern bool menuOpen, clockOpen, battleOpen; extern uint8_t saveResult; extern uint32_t saveShownAt;
extern Arduino_Canvas *gfx;
static int bad=0;
static void ck(bool ok,const char*w){printf("%s  %s\n",ok?"PASS":"FAIL",w); if(!ok)bad++;}
static void shot(const char*n){ const char*d=getenv("SHOTS"); render(); if(!d) return;
  char p[300]; snprintf(p,sizeof(p),"%s/%s.ppm",d,n); FILE*f=fopen(p,"wb"); if(!f) return;
  fprintf(f,"P6\n466 466\n255\n"); for(int i=0;i<466*466;i++){ uint16_t c=gfx->buffer()[i];
    fputc((c>>11)<<3,f); fputc(((c>>5)&63)<<2,f); fputc((c&31)<<3,f);} fclose(f); }
static int rowY(int i){ return 67+14+i*44+20; }
enum { ROW_WILD=2, ROW_SAVE=3, ROW_SETTINGS=4, ROW_CLOSE=6 };

int main(){
  setup(); render();
  if (pet.awaitingStarter()) pet.chooseStarter(4);
  pet.dbgHatchAs(4,false); while(pet.hasLearnOffer()) pet.declineLearn();
  onTap(233,60); ck(menuOpen, "tapping the name opens the menu");
  shot("menu");
  pet.speciesId=5;
  onTap(233,rowY(ROW_SAVE));
  ck(menuOpen && saveResult==1, "SAVE stays on the menu and reports success");
  shot("saved");
  { Pet q; q.begin(); ck(q.speciesId==5, "and it really is in the save"); }
  ck(!pet.savePending(), "with nothing left waiting");

  g_nvsFull=true; pet.ageMinutes+=60;
  onTap(233,rowY(ROW_SAVE)); shot("failed");
  ck(menuOpen && saveResult==2, "flash that refuses the write is reported as NOT saved");
  g_nvsFull=false;
  onTap(233,rowY(ROW_SAVE));
  ck(saveResult==1, "and trying again works");

  // the party and the box count too
  PartyMon m; m.dex=25; m.level=30; party.slots[2]=m; party.box[7]=m;   // in RAM only
  onTap(233,rowY(ROW_SAVE));
  { Party r; r.begin(); ck(saveResult==1 && r.slots[2].dex==25 && r.box[7].dex==25, "the party and the box are saved with it"); }

  saveShownAt=millis()-3500; render();
  ck(saveResult==0, "the message goes away by itself");
  onTap(233,rowY(ROW_SAVE)); onTap(233,rowY(ROW_CLOSE)); ck(!menuOpen, "CLOSE still closes");
  onTap(233,60); ck(menuOpen && saveResult==0, "and the next menu starts fresh");
  onTap(233,rowY(ROW_SETTINGS)); ck(clockOpen && !menuOpen, "SETTINGS is where it is drawn"); clockOpen=false;

  // no copy of the pet may claim a save
  { Pet tmp=pet; ck(!tmp.saveChecked(), "a scratch copy never claims to have saved"); }
  int wide=0; for(int l=0;l<LANG_COUNT;l++){ setLang((Lang)l);
    for (StrId s : { S_SAVE, S_SAVED, S_SAVE_FAIL }) if (strlen(T(s))>23) wide++; }
  ck(!wide, "the row fits in all six languages");
  printf("%s\n", bad?"FAILURES":"all good");
  return bad?1:0;
}
