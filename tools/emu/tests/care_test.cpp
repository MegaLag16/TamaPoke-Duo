// The care, levels and mastery rules: how long the bars last, that playing adds
// levels without touching age, and that training goes on after the maximum.
//
// The one that matters most is the save: two boards already hold creatures, so a
// save from before any of this has to load as exactly the creature it was.
#include "Arduino.h"
#include "Preferences.h"
#include "pet.h"
#include "party.h"
#include "save.h"
#include <cstdio>
#include <cstring>
uint32_t g_seed=5; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0; volatile bool g_touchDown=false; bool wasPressed=false;
uint32_t millis(){return 0;} void FakeESP::restart(){exit(0);}
int FakeSerial::available(){return 0;} String FakeSerial::readStringUntil(char){return String("");}
void sfxPlay(uint8_t){}
static int bad=0;
static void ck(bool ok,const char*w){printf("%s  %s\n",ok?"PASS":"FAIL",w); if(!ok)bad++;}
#define DAY(n) (20000UL * 86400 + (n) * 86400UL + 13 * 3600)

static void fresh(Pet &p, int16_t dex=6){
  p.begin(); p.dbgHatchAs(dex,false);
  p.sleeping=false; p.sleepAuto=SLEEP_NONE; p.lastSeenEpoch=DAY(0);
  p.ageMinutes=0; p.fullness=p.joy=p.energy=p.hygiene=100; p.poops=0; p.weight=0;
  p.careMistakes=0; p.frozen=false;      // every Pet here shares one save
}

int main(){
  // ---- the bars, averaged over many creatures because messes are random
  {
    long food=0,joy=0,hyg=0,ene=0,mess=0; const int N=300;
    for(int k=0;k<N;k++){
      Pet p; fresh(p); int f=0,h=0,e=0; int m=0;
      for(int i=1;i<=700;i++){
        uint8_t was=p.poops; p.dbgTick(); if(p.poops>was) m++;
        if(!f&&!p.fullness) f=i; if(!h&&!p.hygiene) h=i; if(!e&&!p.energy) e=i;
      }
      food+=f; hyg+=h; ene+=e;
      Pet q; fresh(q); int j=0;            // joy, on a creature that is otherwise cared for
      for(int i=1;i<=700&&!j;i++){ q.fullness=q.hygiene=90; q.dbgTick(); if(!q.joy) j=i; }
      joy+=j;
      Pet r; fresh(r);                     // messes a day, cleaned as they come
      for(int i=0;i<900;i++){ r.fullness=90; r.dbgTick(); if(r.poops){ mess++; r.poops=0; } }
    }
    printf("      a full bar: food %ld min, joy %ld, energy %ld, hygiene %ld; a mess every %ld\n",
           food/N,joy/N,ene/N,hyg/N,900L*N/mess);
    ck(food/N==FOOD_BAR_MIN, "food lasts three hours");
    ck(joy/N==JOY_BAR_MIN, "joy lasts five");
    ck(hyg/N>=165&&hyg/N<=200, "hygiene about three, messes included");
    ck(ene/N==100, "energy is as it always was");
    ck(900L*N/mess>=40&&900L*N/mess<=50, "a mess about every 45 minutes");
  }
  // ---- screen off
  {
    Pet p; fresh(p); p.setScreenOff(true);
    for(int i=0;i<90;i++) p.dbgTick();
    ck(p.fullness==75&&p.energy==55, "screen off: half speed");
    for(int i=0;i<900;i++) p.dbgTick();
    ck(p.lowestStat()==SCREEN_OFF_FLOOR&&p.fullness==20&&p.joy==20&&p.energy==20&&p.hygiene==20,
       "and everything stops at 20");
    ck(p.careMistakes==0&&!p.canRunawayNow(), "no slip-ups and no running away");
    p.fullness=5; p.dbgTick();
    ck(p.fullness==5, "what was already lower is left alone");
    Pet q; fresh(q); q.fullness=q.joy=q.energy=q.hygiene=0;
    for(int i=0;i<30;i++) q.dbgTick();
    q.setScreenOff(true); for(int i=0;i<300;i++) q.dbgTick();
    ck(!q.canRunawayNow(), "the neglect hour does not run on with the screen off");
  }
  // ---- switched off
  {
    Pet p; fresh(p); p.dbgSetSeen(DAY(0)); p.syncClock(DAY(0)+90*60);
    ck(p.fullness==75&&p.ageMinutes==90, "switched off drains like screen off, and still ages");
    p.syncClock(DAY(0)+90*60+2*86400);
    ck(p.lowestStat()==SCREEN_OFF_FLOOR, "with the same floor");
  }
  // ---- drink and berry
  {
    Pet p; fresh(p);
    ck(!p.feedDrink()&&p.drinksLeft()==3, "not wasted on a full bar");
    p.energy=0; for(int i=0;i<3;i++) ck(p.feedDrink(), "a drink");
    ck(p.energy==90&&!p.feedDrink()&&p.energy==90, "+30 each, three a day");
    p.flushSave(); { Pet q; q.begin(); q.lastSeenEpoch=DAY(0); ck(q.drinksLeft()==0, "a restart gives no more"); }
    p.lastSeenEpoch=DAY(1); ck(p.drinksLeft()==3, "tomorrow there are");
    p.energy=50; p.feedBerry(p.speciesId%3); ck(p.energy==55, "its favourite berry gives +5 energy");
    p.feedBerry((p.speciesId+1)%3); ck(p.energy==55, "and the others none");
    p.sleeping=true; ck(!p.feedDrink(), "asleep it drinks nothing");
  }
  // ---- experience
  {
    Pet p; fresh(p); p.ageMinutes=30;
    p.addXp(40); ck(p.level()==2&&p.lastXpLevel==2&&p.ageMinutes==30, "XP adds a level and leaves age alone");
    int n=1; while(p.addXp(40)) n++;
    ck(p.xp==XP_DAY&&p.level()==11&&p.lastXpFull, "ten levels a day at most");
    p.lastSeenEpoch=DAY(1); ck(p.addXp(20)==20&&p.xpUsedToday()==20, "and again the next day");
    Pet q; fresh(q); q.trAtk=q.trMaxAtk(); q.trainStrength(40);
    ck(q.lastXp==15&&q.lastMastery==10, "training a maxed stat still earns XP");
    q.trainStrength(0); ck(!q.lastXp, "doing nothing does not");
    q.playMini(0,3,5); ck(q.lastXp>5, "a joy game does"); q.playMini(0,3,0); ck(!q.lastXp, "not at zero");
    q.setLevel(100); q.addXp(20); ck(q.level()==100&&!q.xp, "level 100 is the end");
    q.setLevel(99); q.lastSeenEpoch=DAY(2); q.addXp(60); ck(q.level()==100, "and can be reached with it");
  }
  // ---- the farewell goes by age
  {
    Pet p; fresh(p,6);
    for(int d=0;d<3;d++){ p.lastSeenEpoch=DAY(d); while(p.addXp(60)); }
    ck(p.level()==31&&!p.canFarewellNow(), "thirty bought levels bring the farewell no closer");
    p.ageMinutes=FAREWELL_AGE_MIN-1; ck(!p.canFarewellNow(), "one minute short");
    ck(p.level()==100, "level 100 comes at about three days");
    p.ageMinutes++; ck(p.canFarewellNow(), "and at three days it is time");
  }
  // ---- mastery and stars
  {
    Pet p; fresh(p); p.ivAtk=8; p.trAtk=0; int rounds=0;
    while(p.trAtk<p.trMaxAtk()&&rounds<99){ p.trainStrength(72); rounds++; }
    ck(rounds==6, "18 a round, the last twenty points at half speed");
    int more=0; while(p.trAtk<100&&more<99){ p.trainStrength(72); more++; }
    printf("      IV 8: %d rounds to its first maximum, %d more to 100\n",rounds,more);
    ck(p.ivAtk==31&&more>=25&&more<=30, "mastery lifts the poorest talent to a perfect one");
    int st=0; while(!p.maxedOut(0)&&st<99){ p.trainStrength(72); st++; }
    ck(p.stars[0]==5&&st>=26&&st<=30, "then five stars, a hundred points each");
    p.xp=p.xpToday=0; uint16_t a=p.atkStat(); p.trainStrength(72);
    ck(p.stars[0]==5&&p.trAtk==100&&p.ivAtk==31&&p.atkStat()==a&&!p.lastMastery&&p.lastXp, "and there it ends");
    p.stars[0]=0; ck(p.atkStat()==a, "stars change no stat");
    p.stars[0]=5; p.stars[1]=2; p.stars[2]=4; p.medals=0xFF; p.xp=120; p.ageMinutes=FAREWELL_AGE_MIN;
    p.mastery[1]=7; uint8_t lv=p.level(); p.saveNow();
    { Pet q; q.begin(); ck(q.stars[2]==4&&q.mastery[1]==7&&q.xp==120&&q.level()==lv, "all of it is saved"); }
    // through the party and back
    PartyMon m; m.dex=6; m.level=lv; m.setMedals(p.medals,p.stars); m.ivAtk=31;
    ck(m.starsOf(0)==5&&m.starsOf(1)==2&&m.starsOf(2)==4&&(m.medals&0xFF)==0xFF, "stars fit beside the medals");
    Pet r; r.begin(); r.reviveFrom(m);
    ck(r.level()==lv&&r.stars[0]==5&&r.stars[1]==2&&r.stars[2]==4&&r.medals==0xFF, "and come back with it");
    r.lastSeenEpoch=DAY(9); ck(!r.addXp(20)&&r.level()==lv, "a companion's level stays where it was");
    r.dbgHatchAs(25,false); ck(!r.stars[0]&&!r.xp&&!r.mastery[1], "a new one starts from nothing");
  }
  // ---- a save from before all this
  {
    Pet p; fresh(p,6); p.ivAtk=20; p.trAtk=p.trMaxAtk(); p.ageMinutes=70*60+15; p.medals=0x47; p.saveNow();
    Preferences s; s.begin("tamapoke",false);
    for(const char*k:{"xp","xpt","xpd","mast","star","drk","drkd"}) s.remove(k);
    s.end();
    Pet q; q.begin();
    ck(q.level()==71&&q.ageMinutes==70*60+15&&q.trAtk==q.trMaxAtk()&&q.ivAtk==20&&q.speciesId==6&&q.medals==0x47,
       "an older save loads as the creature it was");
    ck(!q.xp&&!q.stars[0]&&!q.mastery[0]&&q.drinksLeft()==3, "with nothing earned and nothing used up");
    ck(!q.canFarewellNow()&&q.level()<73, "and its farewell where it was");
    q.lastSeenEpoch=DAY(0); q.addXp(60); ck(q.level()==72&&!q.canFarewellNow(), "playing on does not hurry it");
  }
  printf("%s\n", bad?"FAILURES":"all good");
  return bad?1:0;
}
