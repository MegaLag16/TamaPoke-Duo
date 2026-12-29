// The spare saves on the card, bringing one back, and the clock that lost its
// power: the real setup(), loop(), console and taps. SHOTS=dir saves pictures.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "party.h"
#include "friends.h"
#include "lives.h"
#include "missions.h"
#include "backup.h"
#include "i18n.h"
#include "uitouch.h"
#include "rtcbat.h"
#include "fakeflash.h"
#include <cstdio>
#include <map>
#include <string>
#include <vector>
#include <unistd.h>
uint32_t g_seed=9; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0; volatile bool g_touchDown=false;
static bool restarted=false; void FakeESP::restart(){restarted=true;}
static std::vector<std::string> gIn; static size_t gAt=0;
int FakeSerial::available(){return gAt<gIn.size();}
String FakeSerial::readStringUntil(char){return gAt<gIn.size()?String(gIn[gAt++].c_str()):String("");}
void setup(); void render(); void loop(); void onTap(int16_t,int16_t); void onSwipeV(int); void handleSerial(); void saveByHand();
extern UiCanvas *gfx; extern Pet pet; extern bool clockOpen, clockAsk, clockAskShown, starterRegionDone, screenOff; extern int clockH, clockM;
extern uint32_t gClockAsk; extern BackupInfo restoreOffer;
extern bool g_rtcStopped, g_pwrHeld; extern std::map<std::string,std::string> g_card; extern uint32_t g_board;
extern const SaveFlash *g_saveFlash;
static int bad=0;
static void ck(bool ok,const char*w){printf("%s  %s\n",ok?"PASS":"FAIL",w);if(!ok)bad++;}
static void shot(const char*n){
  render(); render(); const char*d=getenv("SHOTS"); if(!d) return;
  char p[300]; snprintf(p,sizeof(p),"%s/%s.ppm",d,n); FILE*f=fopen(p,"wb"); if(!f) return;
  fprintf(f,"P6\n466 466\n255\n"); const uint16_t*b=gfx->buffer();
  for(int i=0;i<466*466;i++){int x=i%466-233,y=i/466-233; uint16_t c=x*x+y*y>233*233?0:b[i];
    fputc((c>>11)<<3,f);fputc(((c>>5)&63)<<2,f);fputc((c&31)<<3,f);}
  fclose(f);
}
static std::string con(std::vector<std::string> l){
  gIn=l; gAt=0; char p[]="/tmp/spareXXXXXX"; int fd=mkstemp(p); fflush(stdout); int s=dup(1); dup2(fd,1);
  while(gAt<gIn.size()) handleSerial(); fflush(stdout); dup2(s,1); close(s); lseek(fd,0,SEEK_SET);
  std::string o; char b[4096]; ssize_t n; while((n=read(fd,b,sizeof(b)))>0) o.append(b,n); close(fd); remove(p); return o; }
static bool has(const std::string&s,const char*w){return s.find(w)!=std::string::npos;}
// Switched on again. RAM starts from nothing, as far as a test can do that.
static void start(){ restarted=false; clockOpen=clockAsk=clockAskShown=false; starterRegionDone=false; restoreOffer=BackupInfo(); pet=Pet(); friends=Friends(); setup(); }
static void run(int n){ for(int i=0;i<n;i++){ emuSkip(40); loop(); } }
#define DAY 86400UL
static const uint32_t T0=1766880000UL/DAY*DAY+400*DAY+15*3600;     // some day, 15:00

int main(){
  g_saveFlash=fakeFlash(); rtcSetEpoch(T0);
  start(); render();
  onTap(233,138); render(); onTap(233,145);
  pet.dbgHatchAs(5,false); while(pet.hasLearnOffer()) pet.declineLearn();
  pet.setLevel(19); pet.checkLearnGates(); while(pet.hasLearnOffer()) pet.declineLearn();
  pet.rename("SCORCH"); pet.renameTrainer("BOSS"); pet.streak=9; pet.lastCareDay=T0/DAY; pet.lastSeenEpoch=T0; pet.xpDay=T0/DAY; pet.xpToday=33;
  ck(!clockOpen&&!clockAsk, "a clock that runs asks for nothing");

  // ---- copies
  ck(g_card.empty(), "nothing on the card yet");
  saveByHand();
  ck(g_card.size()==2, "SAVE leaves the hour's copy and the day's");
  size_t was=g_card.size(); run(200); ck(g_card.size()==was, "and the hour is not over");
  std::string list=con({"COPIES"});
  ck(has(list,"COPY A1B2C3-h")&&has(list,"COPY A1B2C3-d")&&has(list," 19 CHARMELEON|SCORCH|BOSS")&&has(list,"DONE"), "the console lists them");
  for (int h=1;h<40;h++){ pet.lastSeenEpoch=T0+h*3600; pet.joy=h; pet.saveNow(); backupTick(h*3600000UL,pet.lastSeenEpoch,false); }
  ck(g_card.size()==6, "40 hours of play on three dates: three hours and three days, no more");
  { g_card["/saves/new.tmp"]="half"; g_card["/saves/A1B2C3-x9.sav"]="half a save"; int n=backupList([](const BackupInfo&){});
    ck(n==6, "files that are not whole saves are left out"); g_card.erase("/saves/new.tmp"); g_card.erase("/saves/A1B2C3-x9.sav"); }
  BackupInfo best; ck(backupLatest(best)&&best.seen==T0+39*3600, "the latest is the latest");
  { uint32_t mine=g_board; g_board=0x111111; ck(!backupLatest(best), "another board's game is not offered to this one"); g_board=mine; }
  ck(has(con({"COPYUSE ../x"}),"REJECTED")&&has(con({"COPYUSE A1B2C3-x6"}),"REJECTED")&&!restarted, "a name that is not there changes nothing");

  // ---- a copy from two days ago comes back as it was, not two days older
  rtcSetEpoch(T0+3*DAY); pet.lastSeenEpoch=T0+3*DAY; pet.speciesId=6; pet.setLevel(60); pet.streak=12; pet.saveNow();
  std::string day1; { char w[40]; snprintf(w,sizeof(w),"COPYUSE A1B2C3-d%u",(unsigned)(T0/DAY%7)); day1=con({w}); }
  ck(has(day1,"IMPORT OK")&&restarted, "a day's copy is brought back");
  start();
  ck(pet.speciesId==5&&pet.level()==19&&!strcmp(pet.nick,"SCORCH"), "Charmeleon, level 19, as it was saved");
  ck(pet.streak==9&&pet.lastCareDay==(T0+3*DAY)/DAY, "with its streak still running");
  ck(pet.xpUsedToday()==33&&rtcEpoch()/60==(T0+3*DAY)/60, "today's counts, and the clock right");
  ck(g_card.count("/saves/A1B2C3-old.sav")==1, "what it replaced is on the card as old");
  ck(has(con({"COPYUSE A1B2C3-old"}),"IMPORT OK"), "so that can be undone too"); start(); ck(pet.speciesId==6&&pet.level()==60, "and it is");

  // ---- the board erased by the installer: the card has the game
  pet.saveNow(); saveByHand(); nvs().clear(); g_flash.assign(g_flash.size(),0xFF); start();
  ck(pet.awaitingStarter()&&restoreOffer.name[0], "an erased board finds its game on the card"); shot("offer");
  onTap(100,140); render(); ck(!starterRegionDone&&restoreOffer.name[0], "the regions behind the question do not answer");
  onTap(233,230); ck(restarted, "BRING IT BACK"); start();
  ck(pet.speciesId==6&&!pet.awaitingStarter()&&!restoreOffer.name[0], "and it is back");
  nvs().clear(); g_flash.assign(g_flash.size(),0xFF); start(); onTap(233,290); render();
  ck(!restoreOffer.name[0]&&!restarted, "NEW GAME says no to the offer"); onTap(233,138); ck(starterRegionDone, "and the regions answer again");
  // ---- the clock was lost as well, as after a whole new start
  g_rtcStopped=true; gClockAsk=0; start(); ck(clockAsk&&restoreOffer.name[0], "with the clock stopped too");
  onTap(233,230); ck(restarted&&rtcEpoch()/3600==(T0+3*DAY)/3600, "the copy gives the clock its time"); start();
  ck(clockAsk&&pet.speciesId==6&&pet.streak==12, "and it is still asked for after the restart");
  run(3); ck(clockOpen, "on the first main screen"); onSwipeV(1); ck(!clockOpen&&!clockAsk, "a swipe is an answer"); run(5); ck(!clockOpen, "it asks once");

  // ---- NEW GAME on purpose: kept as old, not offered
  extern uint8_t newGameAsk; void openClock(); openClock(); onTap(148,364); onTap(233,230); onTap(233,290);
  ck(restarted, "NEW GAME, asked twice"); start();
  ck(pet.awaitingStarter()&&!restoreOffer.name[0], "starts over without offering the old game");
  ck(g_card.size()==1&&g_card.count("/saves/A1B2C3-old.sav"), "which is still on the card, as old");
  con({"COPYUSE A1B2C3-old"}); start(); ck(pet.speciesId==6, "for a change of mind");

  // ---- the clock lost its power
  uint32_t t=rtcEpoch(); pet.lastSeenEpoch=t; pet.streak=12; pet.lastCareDay=t/DAY; pet.saveNow(); uint32_t age=pet.ageMinutes;
  g_rtcStopped=true; start();
  ck(rtcEpoch()/60==t/60&&pet.lastSeenEpoch/60==t/60, "it goes on from the last save, not from 1 January");
  ck(pet.ageMinutes==age&&pet.streak==12, "nothing aged, the streak is safe");
  run(3); ck(clockOpen&&clockAskShown, "and it asks for the time"); shot("clock");
  clockH=8; clockM=5; onTap(318,364); ck(!clockOpen&&rtcEpoch()/60==(t/DAY*DAY+DAY+8*3600+300)/60, "08:05 after 15:00 is tomorrow morning");
  pet.caress(); ck(pet.streak==13, "and tomorrow goes on with the streak");
  run(5); ck(!clockOpen, "it does not ask again"); start(); run(3); ck(!clockOpen, "nor at the next start");
  t=rtcEpoch(); g_rtcStopped=true; start(); run(3); clockH=(t/3600%24); clockM=t/60%60; if (clockM>=5) clockM-=5; onTap(318,364);
  ck(rtcEpoch()/DAY==t/DAY, "putting it back five minutes is still today");
  rtcSetEpoch(rtcEpoch()-30*DAY); t=pet.savedClock(); start(); ck(clockAsk&&rtcEpoch()/60==t/60, "a clock that went back in time is a stopped one");
  // ---- the date over USB
  pet.lastCareDay=pet.lastSeenEpoch/DAY; int st=pet.streak; friends.s.day=pet.lastSeenEpoch/DAY; friends.s.joy=4;
  { PartyMon m; m.dex=25; m.level=1; party.replaceAt(1,m); Life &l=lives.s[1]; l=Life(); l.dex=25; l.xpDay=l.careDay=pet.lastSeenEpoch/DAY; l.xpToday=40; lives.save(); }
  run(2); pet.stepDay=pet.lastSeenEpoch/DAY; pet.steps=1234; missions.s.have[1]=1; const MissionSave ms=missions.s; pet.saveNow(); missions.save();
  std::string r=con({"TIME 1798500000"});
  ck(has(r,"DONE")&&rtcEpoch()/60==1798500000UL/60&&pet.lastCareDay==1798500000UL/DAY&&pet.streak==st&&friends.s.day==1798500000UL/DAY, "the real date keeps the streak and the day's counts");
  run(3); ck(pet.stepsToday()==1234&&missions.s.have[1]==1&&!memcmp(missions.s.kind,ms.kind,sizeof(ms.kind)), "today's steps and missions too");
  ck(lives.s[1].xpDay==1798500000UL/DAY&&lives.s[1].careDay==1798500000UL/DAY&&lives.s[1].xpToday==40, "and those of whoever is resting");
  { std::string e=con({"EXPORT"}); std::vector<std::string> l; size_t a=0,b; while((b=e.find('\n',a))!=std::string::npos){ if(!e.compare(a,6,"IMPORT")) l.push_back(e.substr(a,b-a)); a=b+1; }
    rtcSetEpoch(1798500000UL+2*DAY); std::string o=con(l); ck(has(o,"IMPORT OK"), "a save goes out and in over USB"); start();
    ck(pet.stepsToday()==1234&&missions.s.have[1]==1&&lives.s[1].xpToday==40&&lives.s[1].xpDay==1798500000UL/DAY+2, "with steps, missions and the resting life, two days on"); }
  ck(!clockAsk, "and answers the question"); ck(has(con({"TIME 5"}),"ERR"), "nonsense is refused"); ck(has(con({"VER"}),"saves clock"), "VER says what it can do");
  // ---- PWR held down
  pet.joy=7; pet.saveSoon(); g_pwrHeld=true; emuSkip(300); run(2); { Pet q; q.begin(); ck(q.joy==pet.joy&&!pet.savePending(), "holding PWR saves before it switches off"); }
  printf("%s\n",bad?"FAILURES":"all good"); return bad?1:0;
}
