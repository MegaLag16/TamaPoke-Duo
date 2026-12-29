// The screens behind the care changes, driven by taps: BACK on the starter list,
// the energy drink in the food tray, and NEW GAME, which must never erase a save
// unless both questions are answered. SHOTS=dir saves a picture of each.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "party.h"
#include "i18n.h"
#include "uitouch.h"
#include "minigames.h"
#include <cstdio>
#include <cstdlib>
uint32_t g_seed=9; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0; volatile bool g_touchDown=false;
static bool restarted=false;
void FakeESP::restart(){restarted=true;}
int FakeSerial::available(){return 0;} String FakeSerial::readStringUntil(char){return String("");}
void setup(); void render(); void loop(); void onTap(int16_t,int16_t); void openClock(); void ensureMon();
extern UiCanvas *gfx; extern Pet pet; extern uint32_t feedMenuUntil, sackOverUntil, spdOverUntil, gameOverUntil;
extern bool clockOpen, trainOpen, cardOpen, sackOpen, spdOpen, gameOpen; extern uint8_t newGameAsk, cardPage, sackGain, spdGain, ballGain;
extern bool battleOpen, btlHard, btlPetIn; extern int8_t btlTrainer; extern uint32_t btlWinUntil; extern uint8_t btlTrainGain;
extern uint16_t sackHits, spdHits;
static int bad=0;
static void ck(bool ok,const char*w){printf("%s  %s\n",ok?"PASS":"FAIL",w);if(!ok)bad++;}
static void shot(const char*n){
  render(); render();
  const char*d=getenv("SHOTS"); if(!d) return;
  char p[300]; snprintf(p,sizeof(p),"%s/%s.ppm",d,n); FILE*f=fopen(p,"wb"); if(!f) return;
  fprintf(f,"P6\n466 466\n255\n"); const uint16_t*b=gfx->buffer();
  for(int i=0;i<466*466;i++){int x=i%466-233,y=i/466-233; uint16_t c=x*x+y*y>233*233?0:b[i];
    fputc((c>>11)<<3,f);fputc(((c>>5)&63)<<2,f);fputc((c&31)<<3,f);}
  fclose(f);
}
static bool saved(){Preferences p; p.begin("tamapoke",true); return p.isKey("dexn");}

int main(){
  setup(); render();
  onTap(233,138);                       // KANTO, by mistake
  shot("starter"); onTap(233,400); render();
  ck(pet.awaitingStarter(), "BACK chooses nobody");
  onTap(233,210); render(); onTap(233,145);
  ck(!pet.awaitingStarter()&&pet.region==1&&pet.eggPeek()==152, "and another region can be picked");
  pet.dbgHatchAs(6,false); while(pet.hasLearnOffer()) pet.declineLearn();
  pet.lastSeenEpoch=1767225600UL+13*3600; ensureMon();
  pet.setLevel(40); pet.checkLearnGates(); while(pet.hasLearnOffer()) pet.declineLearn();

  // ---- the food tray
  pet.energy=50; pet.fullness=40; feedMenuUntil=millis()+6000; shot("food");
  onTap(68+4*66+30,320); ck(pet.energy==80&&!feedMenuUntil, "the fifth cell is the energy drink");
  pet.energy=100; feedMenuUntil=millis()+6000; onTap(68+4*66+30,320);
  ck(feedMenuUntil&&pet.drinksLeft()==2, "refused on a full bar, and the tray stays open");
  onTap(68+30,320); ck(pet.fullness>=65, "the first cell is still the red berry");
  feedMenuUntil=0;

  // ---- training, results, progress
  pet.ivAtk=31; pet.trAtk=100; pet.stars[0]=3; pet.mastery[0]=60;
  pet.ivSpe=20; pet.trSpe=pet.trMaxSpe(); pet.mastery[2]=12; pet.ivDef=25; pet.trDef=40;
  trainOpen=true; shot("train"); trainOpen=false;
  sackOpen=true; sackHits=60; sackGain=pet.trainStrength(60); sackOverUntil=millis()+9000; shot("sack"); sackOpen=false;
  pet.mastery[2]=15; spdOpen=true; spdHits=30; spdGain=pet.trainSpeed(30); spdOverUntil=millis()+9000; shot("speed");
  ck(pet.ivSpe==21, "mastery raised the talent"); spdOpen=false;
  gameOpen=true; pet.xpToday=590; ballGain=pet.playResult(24); gameOverUntil=millis()+9000; shot("ball"); gameOpen=false;
  cardOpen=true; cardPage=1; shot("stats"); cardPage=3; shot("progress"); cardOpen=false;

  battleOpen=btlPetIn=true; btlTrainer=2; btlWinUntil=millis()+9000; btlTrainGain=0;
  pet.xpToday=0; pet.lastMastery=5; pet.lastTalentMax=0; pet.addXp(XP_GYM); shot("win"); battleOpen=false; btlWinUntil=0; btlTrainer=-1;

  mgOpenPicker(); mg.game=5; mg.score=18; mg.gain=pet.playMini(5,1,18); mg.newHi=false; mg.phase=MGP_RESULT; mg.t0=mg.last=millis();
  shot("mini"); mgClose();

  // ---- NEW GAME
  pet.saveNow(); openClock(); shot("settings");
  onTap(148,364); ck(newGameAsk==1&&clockOpen, "NEW GAME asks"); shot("new1");
  onTap(233,290); ck(!newGameAsk&&!restarted&&saved(), "KEEP PLAYING goes back");
  onTap(148,364); onTap(233,230); ck(newGameAsk==2&&!restarted&&saved(), "the first yes only asks again"); shot("new2");
  onTap(233,230); ck(!newGameAsk&&!restarted&&saved(), "the same spot tapped twice keeps the game");
  onTap(148,364); onTap(233,230); onTap(20,233); ck(!newGameAsk&&saved(), "so does a tap anywhere else");
  setLang(LANG_IT); onTap(148,364); shot("new1_it"); onTap(233,230); onTap(233,290);
  ck(restarted&&!saved(), "both answered: the save is gone and the board restarts");
  { Preferences p; p.begin("tamapoke",true); ck(p.getUChar("lang",99)==LANG_IT&&!p.isKey("party"), "the language stays, the party does not"); }
  Pet again; again.begin(); ck(again.awaitingStarter(), "and it starts by asking for a region");
  setLang(LANG_EN);

  // ---- every language fits its box
  for(int l=0;l<LANG_COUNT;l++){ gLang=(Lang)l; char b[60];
    bool ok=strlen(T(S_NEWG))<=12&&strlen(T(S_NEWG_KEEP))<=22&&strlen(T(S_NEWG_ERASE))<=22&&strlen(T(S_NEWG_Q))<=25&&strlen(T(S_NEWG_Q2))<=25;
    for(StrId s:{S_NEWG_SUB1,S_NEWG_SUB2,S_NEWG_SUB3}) ok=ok&&strlen(T(s))<=50;
    snprintf(b,sizeof(b),T(S_TALENT_FMT),100); ok=ok&&strlen(b)<=19; ok=ok&&strlen(T(S_NEW_STAR))<=19;
    snprintf(b,sizeof(b),T(S_MASTERY_FMT),21); ok=ok&&strlen(b)<=19;
    snprintf(b,sizeof(b),T(S_XP_TODAY_FMT),600,600); ok=ok&&strlen(b)<=24; ok=ok&&strlen(T(S_XP_DONE))<=26;
    snprintf(b,sizeof(b),"%s: the new texts fit",l==0?"ES":l==1?"EN":l==2?"FR":l==3?"DE":l==4?"IT":"PT"); ck(ok,b);
  }
  printf("%s\n", bad?"FAILURES":"all good");
  return bad?1:0;
}
