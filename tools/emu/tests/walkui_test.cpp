// What walking pays, what it shows, and the screen going off to save the battery,
// all through setup() and loop(). SHOTS=dir saves a picture of each screen.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "party.h"
#include "i18n.h"
#include "uitouch.h"
#include "walk.h"
#include "power.h"
#include <cstdio>
#include <cstdlib>
uint32_t g_seed=9; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0; volatile bool g_touchDown=false;
void FakeESP::restart(){}
int FakeSerial::available(){return 0;} String FakeSerial::readStringUntil(char){return String("");}
void setup(); void render(); void loop(); void onTap(int16_t,int16_t); void ensureMon(); void setScreen(bool); void startSack(); void emuSkip(uint32_t);
extern UiCanvas *gfx; extern Arduino_CO5300 *panel; extern Pet pet;
extern bool screenOff, screenDark, cardOpen, battleOpen, btlWild, sackOpen, g_emuUsb, g_emuPwr, g_emuDark, g_emuBusy, g_emuNapTouch, g_emuQuiet;
extern uint8_t cardPage; extern uint32_t g_emuNaps, lastInteract, lastRender; extern uint16_t g_emuSteps;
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
static void run(uint32_t ms){uint32_t t=millis(); while(millis()-t<ms){loop(); emuSkip(3);}}
static void tapDark(){g_touchX=g_touchY=233; g_touchDown=true; extern volatile bool gTouchIrq; gTouchIrq=true; run(90); g_touchDown=false; run(120);}

int main(){
  setup(); pet.region=0; pet.chooseStarter(4); pet.dbgHatchAs(6,false); while(pet.hasLearnOffer()) pet.declineLearn();
  pet.lastSeenEpoch=1767225600UL+13*3600; pet.setClock(pet.lastSeenEpoch); ensureMon();
  pet.setLevel(40); pet.checkLearnGates(); while(pet.hasLearnOffer()) pet.declineLearn();
  extern void rtcSetEpoch(uint32_t); rtcSetEpoch(pet.lastSeenEpoch);

  // ---- what it pays
  uint32_t xp=pet.xp; pet.joy=50; pet.xpToday=0;
  pet.walk(249); ck(pet.xp==xp&&pet.joy==50,"249 steps pay nothing yet");
  pet.lastXp=7; pet.walk(1); ck(pet.xp==xp+5&&pet.joy==52,"the 250th pays 5 XP and joy"); ck(pet.lastXp==7,"and leaves a result screen alone");
  for(int i=0;i<750;i++) pet.walk(1);
  ck(pet.xp==xp+20&&pet.finds[0]+pet.finds[1]==1,"one by one or in a lump, the same: a find at 1000");
  ck(pet.drinksLeft()==3,"no extra drink before the goal"); pet.walk(1999); ck(pet.drinksLeft()==3&&!pet.goalNews,"not even at 2999");
  pet.walk(1); ck(pet.drinksLeft()==4&&pet.goalNews,"3000 is the goal: a fourth drink");
  pet.walk(3000); ck(pet.drinksLeft()==4,"once a day"); pet.walk(9000); ck(pet.finds[0]==3&&pet.finds[1]==3,"finds wait, three of each at most");
  pet.xpToday=XP_DAY; xp=pet.xp; pet.walk(1000); ck(pet.xp==xp,"XP keeps to the day's limit");
  pet.energy=10; for(int i=0;i<3;i++){pet.energy=10;pet.feedDrink();} ck(pet.treats==1&&pet.drinksLeft()==1,"the daily drinks go first");
  pet.lastSeenEpoch+=86400; ck(pet.stepsToday()==0&&pet.drinksLeft()==4,"a new day starts at zero and keeps the earned drink"); pet.walk(5); ck(pet.steps==5,"and counts from there");
  pet.saveNow(); { Pet q; q.begin(); ck(q.steps==5&&q.treats==1&&q.finds[0]==3&&q.finds[1]==3,"all of it is saved"); }
  { uint32_t s=pet.steps; Pet e; e.speciesId=-1; e.walk(5000); ck(e.steps==5000&&e.xp==0,"an egg earns no XP"); (void)s; }

  // ---- what it shows
  pet.lastSeenEpoch-=86400; pet.steps=3000; pet.stepDay=pet.lastSeenEpoch/86400; pet.goalNews=true; pet.energy=80; pet.fullness=40;
  shot("goal"); emuSkip(5000); shot("button"); ck(walkButtonShown(),"the button is there");
  onTap(FIND_BTN_X,FIND_BTN_Y); shot("panel"); ck(walkMenuOpen(),"it opens the panel");
  onTap(20,233); ck(!walkMenuOpen()&&pet.finds[0]==3,"a tap outside closes it and uses nothing");
  onTap(FIND_BTN_X,FIND_BTN_Y); onTap(233,FIND_PANEL_Y(0)+20); ck(pet.finds[0]==2&&pet.fullness==75&&!pet.berryKnown,"the berry is eaten and keeps the secret");
  emuSkip(4000); pet.energy=3; onTap(FIND_BTN_X,FIND_BTN_Y); onTap(233,FIND_PANEL_Y(1)+20);
  ck(battleOpen&&btlWild&&pet.finds[1]==2&&pet.energy==3,"the wild one fights, even with a tired Pokemon, for no energy"); battleOpen=btlWild=false; 
  pet.finds[0]=0; onTap(FIND_BTN_X,FIND_BTN_Y); shot("panel_wild"); onTap(233,FIND_PANEL_Y(1)+20); ck(!battleOpen&&!walkMenuOpen(),"with one row there is no second");
  shot("button_wild"); pet.sleeping=true; ck(!walkButtonShown()&&!pet.canMeetFind(),"not while it sleeps"); pet.sleeping=false;
  cardOpen=true; cardPage=3; pet.steps=12345; shot("card"); pet.steps=812; pet.dbgHatchAs(4,false); while(pet.hasLearnOffer()) pet.declineLearn(); shot("card2"); cardOpen=false;
  g_emuSteps=7; { uint32_t s=pet.steps; loop(); ck(pet.steps==s+7,"what the sensor counted reaches the Pokemon"); }

  // ---- screen off
  run(200); lastInteract=millis(); g_emuUsb=false; g_emuPwr=true; run(400);
  ck(screenOff&&screenDark&&panel->asleep&&g_emuDark&&g_emuQuiet&&panel->brightness==0,"PWR: panel asleep, chip slowed, music off");
  run(DARK_SETTLE_MS+200); uint32_t n=g_emuNaps, drawn=lastRender; run(1000);
  printf("naps %u\n",g_emuNaps-n); ck(g_emuNaps-n>=20&&g_emuNaps-n<=28,"it naps about 25 times a second, once a reading"); ck(lastRender==drawn,"and draws nothing");
  g_emuSteps=300; { uint32_t s=pet.steps; run(100); ck(pet.steps==s+300,"steps go on counting"); }
  { uint32_t m=pet.liveMinutes; for(int i=0;i<5;i++){emuSkip(60000);loop();} ck(pet.liveMinutes==m+5,"and so does time"); }
  g_emuBusy=true; n=g_emuNaps; run(300); ck(g_emuNaps==n,"no naps while something sounds"); g_emuBusy=false;
  g_emuUsb=true; n=g_emuNaps; run(300); ck(g_emuNaps==n&&screenDark,"nor with a cable in"); g_emuUsb=false;
  tapDark(); ck(screenOff,"one tap in a pocket does not light it"); n=g_emuNaps; run(300); ck(g_emuNaps==n,"but it stays up for a second one");
  run(1500); ck(g_emuNaps>n,"then goes back to its naps"); tapDark(); ck(screenOff,"taps far apart are single ones");
  tapDark(); ck(!screenOff&&!screenDark&&!panel->asleep&&!g_emuDark&&!g_emuQuiet,"two taps light it"); run(100); ck(panel->brightness>0&&lastRender!=drawn,"with a fresh picture");
  g_emuPwr=true; run(400); ck(screenDark,"off again"); g_emuPwr=true; run(400); ck(!screenOff&&!screenDark,"and on with PWR");
  startSack(); ck(sackOpen,"a game against the clock"); g_emuPwr=true; run(400); ck(screenOff&&!screenDark,"is not left hanging in the dark"); sackOpen=false; run(100); ck(screenDark,"only once it is over");
  g_emuPwr=true; run(400); ck(!screenOff,"and it can be lit again");
  lastInteract=millis(); emuSkip(AUTO_OFF_MS-5000); loop(); ck(!screenOff,"left alone almost five minutes: still on"); emuSkip(6000); loop(); loop(); ck(screenOff&&pet.screenIsOff,"five: off by itself");
  g_emuPwr=true; run(400); g_emuUsb=true; run(100); lastInteract=millis(); emuSkip(AUTO_OFF_MS*2); loop(); loop(); ck(!screenOff,"never with a cable in");

  for(int l=0;l<LANG_COUNT;l++){ gLang=(Lang)l; char b[60]; bool ok=strlen(T(S_ST_FOUND))<=22&&strlen(T(S_ST_GOAL))<=16&&strlen(T(S_ST_DRINK))<=25;
    snprintf(b,60,T(S_ST_BERRY_FMT),3); ok&=strlen(b)<=22; snprintf(b,60,T(S_ST_WILD_FMT),3); ok&=strlen(b)<=22; snprintf(b,60,T(S_ST_TODAY_FMT),99999UL,3000UL); ok&=strlen(b)<=28; ck(ok,"the words fit"); }
  printf("%s\n",bad?"FAILURES":"all good"); return bad;
}
