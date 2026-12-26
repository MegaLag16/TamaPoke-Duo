#include "audio.h"
// Wild encounters: who can turn up, what a fight costs and pays, and that it
// never behaves like a gym or like catching.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "party.h"
#include "battle.h"
#include "dex.h"
#include "noart.h"
#include "i18n.h"
#include <cstdio>
#include <set>
uint32_t g_seed=5; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0; volatile bool g_touchDown=false;
void FakeESP::restart(){exit(0);}
int FakeSerial::available(){return 0;}
String FakeSerial::readStringUntil(char){return String("");}
void setup(); void render(); void battleTap(int16_t,int16_t); void onTap(int16_t,int16_t);
bool startWildBattle(); void startTrainerBattle(uint8_t,bool); void startBattle(int16_t,uint8_t);
extern Pet pet; extern Combatant btlYou, btlFoe;
extern bool battleOpen, btlOver, btlWon, btlWild, btlLink, menuOpen, btlPetIn;
extern int8_t btlTrainer; extern uint8_t btlMsgCount, btlMenu, btlSquadN; extern char btlMsg[6][40];
extern uint32_t btlWinUntil; extern uint8_t g_emuMusic;
static int bad=0;
static void ck(bool ok,const char*w){printf("%s  %s\n",ok?"PASS":"FAIL",w); if(!ok)bad++;}
static int comesFrom(int16_t d){ for(int16_t p=1;p<=DEX_COUNT;p++) if(DEX_TBL[p].evolvesTo==d) return p; return 0; }
static void fight(int turns){ for(int k=0;k<turns && battleOpen;k++){
  if (btlMsgCount) { battleTap(233,300); continue; }
  if (btlMenu==0) { battleTap(233,290); continue; }
  battleTap(100,290); } }

int main(){
  setup(); render();
  if (pet.awaitingStarter()) pet.chooseStarter(4);
  ck(!startWildBattle() && !battleOpen, "an egg cannot go looking for a fight");
  pet.dbgHatchAs(6,false);

  // ---- the pool
  int noart=0, early=0, region=0, stale=0, leg=0, legEarly=0; std::set<int> seen;
  const uint8_t lv[]={1,5,12,20,35,49,50,75,100};
  for (uint8_t r=0;r<REGION_COUNT;r++) for (uint8_t l: lv) for(int i=0;i<300;i++){
    int16_t d=pickWildSpecies(r,l); seen.insert(d);
    if (d<REGIONS[r].lo||d>REGIONS[r].hi) region++;
    if (!speciesHasArt(d)) noart++;
    int p=comesFrom(d); if (p && DEX_TBL[p].evolveLevel>l) early++;
    if (DEX_TBL[d].evolvesTo && l>DEX_TBL[d].evolveLevel+12) stale++;
    if (DEX_TBL[d].rarity==R_LEGENDARIO){ leg++; if(l<50) legEarly++; } }
  ck(region==0, "always from the region that was asked for");
  ck(noart==0, "never a species that cannot be drawn");
  ck(early==0, "never evolved before the level it evolves at");
  ck(stale==0, "nor a basic form long after it");
  ck(legEarly==0 && leg>0 && leg<200, "legendaries turn up, rarely, and not before 50");
  ck(seen.size()>400, "and there is real variety");
  uint16_t art=gRegionArt; gRegionArt=1u<<1;    // only Johto's pack on the card
  int wrong=0; for(int i=0;i<500;i++){ int16_t d=pickWildSpecies(i%REGION_COUNT,30); if(d<152||d>251) wrong++; }
  gRegionArt=art;
  ck(wrong==0, "a region with no sprite pack never supplies one");

  // ---- the menu row is what starts it
  pet.ageMinutes=29*60; pet.relearnFromLevel(); pet.energy=80;
  uint8_t e0=pet.energy; uint16_t reg0=pet.registeredCount();
  while (pet.hasLearnOffer()) pet.declineLearn();
  menuOpen=true; onTap(233, 67+14+2*51+23);
  ck(battleOpen && btlWild && !btlLink && btlTrainer<0, "the WILD row starts an encounter");
  ck(e0-pet.energy==WILD_ENERGY_COST, "which costs energy");
  ck(btlFoe.level>=pet.level()-3 && btlFoe.level<=pet.level()+1, "against something near your level");
  ck(btlMsgCount==1 && strstr(btlMsg[0],btlFoe.name), "and introduces it");

  // ---- winning
  pet.trAtk=pet.trDef=pet.trSpe=0; int tr0=0;
  battleTap(233,300);
  btlFoe.hp=1; btlYou.base[SI_SPE]=999;
  for(int i=0;i<200 && !btlOver;i++){ btlYou.hp=btlYou.maxHp; if(btlFoe.hp) btlFoe.hp=1; fight(1); }
  ck(btlOver && btlWon, "it can be won");
  bool win=false; for(int i=0;i<btlMsgCount&&i<4;i++) if(!strcmp(btlMsg[i],T(S_BTL_WIN))) win=true;
  ck(win && !btlWinUntil, "and says so on a line that is actually drawn, with no badge screen");
  ck(pet.trAtk+pet.trDef+pet.trSpe-tr0==1, "worth exactly one point of training");
  ck(pet.registeredCount()==reg0, "and registers nothing in the Pokedex");
  ck(g_emuMusic==MUS_VICTORY, "the victory tune plays");
  battleTap(233,300);
  ck(!battleOpen, "one tap and you are home");
  ck(g_emuMusic==MUS_NONE, "and the victory tune does not follow you there");

  // ---- losing
  pet.energy=80; startWildBattle(); battleTap(233,300);
  extern Combatant btlSquad[]; for(int i=0;i<btlSquadN;i++) btlSquad[i].hp=0;
  int t1=pet.trAtk+pet.trDef+pet.trSpe;
  for(int i=0;i<300 && !btlOver;i++){ if(btlYou.hp) btlYou.hp=1; btlFoe.hp=btlFoe.maxHp; fight(1); }
  bool lose=false; for(int i=0;i<btlMsgCount&&i<4;i++) if(!strcmp(btlMsg[i],T(S_BTL_LOSE))) lose=true;
  ck(btlOver && !btlWon && lose, "it can be lost");
  ck(pet.trAtk+pet.trDef+pet.trSpe==t1, "which pays nothing");
  battleTap(233,300);

  // ---- a gym fight just before must not leak into it
  startTrainerBattle(0,false); battleOpen=false; pet.energy=80;
  startWildBattle();
  ck(btlTrainer<0, "a wild foe is not the last leader's");
  battleTap(233,300); battleTap(317, 348); battleTap(233, 210);   // RUN, and yes
  ck(!battleOpen && !btlOver, "and you can run from it");

  pet.energy=WILD_ENERGY_MIN-1;
  ck(!startWildBattle() && !battleOpen, "a worn out pet stays home");
  pet.energy=80; pet.sleeping=true;
  ck(!startWildBattle(), "and so does a sleeping one");
  printf(bad ? "FAILURES\n" : "ALL OK\n"); return bad?1:0;
}
