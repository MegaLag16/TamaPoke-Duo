#include "audio.h"
// Saving must still work AFTER a battle.
//
// buildSquad() takes a copy of the live Pet so a gym can cap its level. The copy
// carried the save file's handle with it, and closed it on the way out: from the
// first battle after power-on, no save of the creature reached flash again, in
// silence. Nothing looked wrong until the board restarted -- which an update
// does. The clock then caught the age up to the present, so the creature came
// back at the RIGHT level in its OLD form: a level 19 CHARMELEON went into the
// update and a level 19 CHARMANDER came out.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "party.h"
#include "battle.h"
#include <cstdio>
uint32_t g_seed=5; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0; volatile bool g_touchDown=false;
void FakeESP::restart(){exit(0);}
int FakeSerial::available(){return 0;}
String FakeSerial::readStringUntil(char){return String("");}
void setup(); void render();
bool startWildBattle(); void startTrainerBattle(uint8_t,bool); void startBattle(int16_t,uint8_t);
extern Pet pet; extern bool battleOpen, btlPetIn;
static int bad=0;
static void ck(bool ok,const char*w){printf("%s  %s\n",ok?"PASS":"FAIL",w); if(!ok)bad++;}
static void well(){ pet.fullness=pet.joy=pet.energy=pet.hygiene=90; }

int main(){
  setup(); render();
  const uint32_t T0=1767225600UL;
  const char *kind[]={"a wild battle","an easy gym","a hard gym","a one-off battle"};
  for (int k=0;k<4;k++){
    char m[120];
    pet.dbgHatchAs(4,false);
    pet.ageMinutes=60UL*18+5; well();               // CHARMANDER, level 19
    pet.setClock(T0);                               // saved, and the clock noted
    battleOpen=false;
    if (k==0) startWildBattle();
    else if (k==3) startBattle(16,5);
    else startTrainerBattle(0,k==2);
    snprintf(m,sizeof(m),"%s starts, with the live creature in it",kind[k]);
    ck(battleOpen && btlPetIn, m);
    battleOpen=false;
    well(); pet.evolve();
    ck(pet.speciesId==5, "  it evolves afterwards");
    pet.trAtk=33; pet.rename("BLAZE"); pet.winBadge(0,2,false);
    uint32_t seenAge=pet.ageMinutes;
    // the update: the board restarts ten minutes later
    Pet q; q.begin(); q.syncClock(T0+600);
    snprintf(m,sizeof(m),"  after an update it is still CHARMELEON (%d)",q.speciesId);
    ck(q.speciesId==5, m);
    ck(q.level()==19 && q.ageMinutes==seenAge+10, "  at level 19");
    ck(q.trAtk==33 && !strcmp(q.nick,"BLAZE") && q.hasBadge(0,2,false),
       "  with its training, its name and the badge");
    ck(q.isRegistered(5), "  and CHARMELEON in the Pokedex");
  }

  // the rule itself, for the next copy somebody makes
  well(); pet.ageMinutes=60UL*30; pet.saveNow();
  { Pet tmp=pet; tmp.ageMinutes=0; tmp.saveNow(); }
  { Pet q; q.begin(); ck(q.level()==31, "a copy of the pet cannot write over the real one"); }
  { Pet other; other=pet; pet=other; }
  pet.ageMinutes=60UL*40; pet.saveNow();
  { Pet q; q.begin(); ck(q.level()==41, "and copying it, either way, leaves the real one able to save"); }
  printf("%s\n", bad?"FAILURES":"all good");
  return bad?1:0;
}
