// The power goes out at EVERY flash write of everything that saves, one run for
// each, and the game must start again with the state from before or from after:
// never a mix, never less than there was.
#include "Arduino.h"
#include "pet.h"
#include "party.h"
#include "friends.h"
#include "lives.h"
#include "missions.h"
#include "fakeflash.h"
#include <cstdio>
#include <functional>
#include <string>
uint32_t g_seed=7; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0; volatile bool g_touchDown=false; bool wasPressed=false;
static uint32_t gNow=0; uint32_t millis(){return gNow;} void FakeESP::restart(){}
int FakeSerial::available(){return 0;} String FakeSerial::readStringUntil(char){return String("");}
void sfxPlay(uint8_t){}
static int bad=0;
static void ck(bool ok,const char*w){printf("%s  %s\n",ok?"PASS":"FAIL",w); if(!ok)bad++;}

static const SaveFlash *F;
static Pet *P;
static SaveBoot boot(){            // what setup() does
  g_power=-1; delete P; P=new Pet; party=Party(); friends=Friends();
  SaveBoot b=saveRingBegin(F); party.begin(); P->begin(); swapResume(*P); missions.begin(); return b;
}
static std::string blob(){ static uint8_t b[SAVE_MAX_BYTES]; size_t n=saveExport(b,sizeof(b)); return std::string((char*)b,n); }
static PartyMon mon(int dex){ PartyMon m; m.dex=dex; m.level=30; m.ivAtk=9; return m; }

struct Snap { NvsStore kv; std::vector<uint8_t> flash; };
static Snap keep(){ return { nvs(), g_flash }; }
static void back(const Snap&s){ nvs()=s.kv; g_flash=s.flash; }

// Runs `act` with the power cut after 0,1,2... writes until one run gets through
static void every(const char *what, std::function<void()> act, std::function<void()> half=nullptr){
  boot();
  Snap s=keep(); std::string before=blob();
  act(); std::string after=blob();
  std::string mid=after;             // an act of two saves may also stop between them
  if (half) { back(s); boot(); half(); mid=blob(); }
  int cuts=0,wrong=0,stuck=0,twice=0; long n=0;
  for(;;n++){
    back(s); boot(); g_power=n; act();
    bool through=g_power>0; 
    // and again during the repair itself, at a few places
    for (long again : { -1L, 0L, 1L, 3L, 9L, 40L }) {
      Snap dead=keep();
      if (again>=0) { g_power=again; delete P; P=nullptr; saveRingBegin(F); }
      SaveBoot b=boot(); std::string now=blob();
      if (b==SB_STUCK) stuck++;
      if (now!=before && now!=after && now!=mid) wrong++;
      if (boot()!=SB_FINE || blob()!=now) twice++;
      back(dead);
    }
    cuts++;
    if (through||n>4000) break;
  }
  char l[160]; snprintf(l,sizeof(l),"%s: %d cuts, %d mixed, %d stuck, %d unstable",what,cuts,wrong,stuck,twice);
  ck(!wrong&&!stuck&&!twice&&cuts>5&&n<4000&&before!=after,l);
}

int main(){
  F=fakeFlash();
  // --- a board updated from Duo 1.0: a save, and a ring that is still empty
  { Pet p; p.begin(); p.dbgHatchAs(4,false); p.ageMinutes=19*60; p.saveNow(); }
  std::string old=blob();
  ck(boot()==SB_NOTHING && blob()==old, "the first start after the update changes nothing");
  ck(boot()==SB_FINE && blob()==old, "and it leaves a spare copy");
  for (int i=0;i<PARTY_SLOTS;i++) party.replaceAt(i,mon(10+i));
  for (int i=0;i<5;i++) party.boxAdd(mon(30+i));
  boot();

  every("an ordinary save",[]{ P->ageMinutes+=60; P->joy=31; P->fullness=12; P->dexReg[9]|=16; P->saveNow(); });
  every("evolving",[]{ P->speciesId=5; P->ageMinutes+=60; P->relearnFromLevel(); P->saveNow(); });
  every("party and box change places",[]{ party.swapPartyBox(2,3); });
  every("releasing",[]{ party.releaseAt(1); });
  every("bringing one back",[]{ SaveTxn t; P->reviveFrom(party.slots[0]); party.releaseAt(0); });
  every("trading places",[]{ swapWithParty(*P,2); });
  back([]{ boot(); P->ageMinutes=30*60; P->xp=70; P->saveNow(); swapWithParty(*P,2); return keep(); }());
  every("and back, with a life to go on with",[]{ swapWithParty(*P,2); });
  boot();
  ck(P->ageMinutes==30*60&&P->xp==70&&!nvs().count("swpj"),"which it did");
  every("a mission paid",[]{ SaveTxn t; missions.s.day=20000; missions.s.owed=1; P->addXp(20); P->saveNow(); missions.save(); });
  every("a restore",[]{ static uint8_t b[SAVE_MAX_BYTES]; size_t n;
    { NvsStore was=nvs(); long pw=g_power; g_power=-1; Preferences q; q.begin("tamapoke",false);
      q.putUShort("strk",44); q.putUChar("joy",3); n=saveExport(b,sizeof(b)); q.end(); nvs()=was; g_power=pw; }
    saveImport(b,n); });

  // --- the farewell with nowhere to go: it waits, and used to wait in RAM only
  boot();
  for (int i=0;i<PARTY_SLOTS;i++) party.replaceAt(i,mon(10+i));
  for (int i=0;i<BOX_SLOTS;i++) { party.box[i]=mon(40+i); } party.boxSave();
  P->dbgHatchAs(6,true); P->ageMinutes=80*60; P->rename("SCORCH"); P->saveNow();
  every("the farewell",[]{ g_seed=5; P->startFarewell(); gNow+=60000; P->update(gNow); }, []{ g_seed=5; P->startFarewell(); });
  P->startFarewell(); gNow+=60000; P->update(gNow);
  ck(P->endedKind==CER_FAREWELL, "a farewell with a full party and box waits");
  boot();
  ck(P->endedKind==CER_FAREWELL&&P->endedMon.dex==6&&P->endedMon.shiny&&!strcmp(P->endedMon.nick,"SCORCH"),
     "and it still waits after switching off");
  every("giving it a slot",[]{ SaveTxn t; party.replaceAt(3,P->endedMon); P->endedDone(); });
  boot(); ck(P->endedKind==CER_NONE&&party.slots[3].dex==6,"and then no longer");

  // --- the whole save gone: the core erases a broken NVS by itself
  std::string now=blob(); nvs().clear();
  ck(boot()==SB_BROUGHT_BACK && blob()==now, "a save that vanished comes back");

  // --- starting over is meant, so nothing may come back
  {
    boot(); Snap s=keep(); int wrong=0,n=0;
    for(;;n++){ back(s); boot(); g_power=n; P->factoryReset(); bool thr=g_power>0;
      g_power=-1; saveRingBegin(F); Preferences q; bool has=q.begin("tamapoke",true)&&q.isKey("init"); q.end();
      if (has ? blob()!=now : blob().size()>12) wrong++;
      if (thr||n>4000){ ck(!has,"NEW GAME, not cut short, leaves nothing"); break; } }
    char l[90]; snprintf(l,sizeof(l),"NEW GAME: %d cuts, all or nothing (%d wrong)",n+1,wrong); ck(!wrong&&n>40,l);
  }
  // --- the ring goes round
  F=fakeFlash(); nvs().clear(); boot(); P->dbgHatchAs(4,false);
  for (int i=0;i<200;i++){ P->joy=i%100; P->saveNow(); }
  now=blob(); ck(boot()==SB_FINE&&blob()==now,"200 saves in 32 places"); nvs().clear();
  ck(boot()==SB_BROUGHT_BACK&&blob()==now,"and the latest is the one that comes back");
  // --- flash that will not take a write must not undo the save
  g_flashBad=true; P->joy=55; P->saveNow(); g_flashBad=false; now=blob();
  ck(boot()==SB_FINE&&blob()==now&&P->joy==55,"a ring that fails does not take the save with it");
  // --- no partition at all: as before
  F=nullptr; P->joy=66; ck(boot()==SB_NOTHING,"without the partition there is no ring");
  P->joy=66; P->saveNow(); boot(); ck(P->joy==66,"and saving works as it always did");
  // --- and the cuts above are real: without the ring the same ones do mix it up
  party.replaceAt(1,mon(20)); party.boxAdd(mon(60)); std::string a=blob(); Snap s=keep();
  party.swapPartyBox(1,0); std::string b=blob(); int mixed=0;
  for (int n=0;n<4;n++){ back(s); boot(); g_power=n; party.swapPartyBox(1,0); boot(); if (blob()!=a&&blob()!=b) mixed++; }
  ck(mixed>0,"without the ring, a cut in the middle of a swap does lose something");
  // --- room to grow
  printf("      a full save is %u of %u bytes\n",(unsigned)now.size(),SAVE_MAX_BYTES);
  printf("%s\n",bad?"FAILURES":"all good"); return bad?1:0;
}
