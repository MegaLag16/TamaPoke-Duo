// A faint sends out whoever is still standing, wherever they sit in the squad.
// It used to look only at later slots, so switching first could lose a fight
// with healthy creatures on the bench.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "party.h"
#include "battle.h"
#include "link.h"
#include <cstdio>
uint32_t g_seed=5; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0; volatile bool g_touchDown=false;
void FakeESP::restart(){exit(0);}
int FakeSerial::available(){return 0;}
String FakeSerial::readStringUntil(char){return String("");}
void setup(); void render(); void battleTap(int16_t,int16_t); void startBattle(int16_t,uint8_t);
void startLinkBattle();
extern Pet pet; extern Link lan; extern Combatant btlYou, btlFoe, btlSquad[], btlFoeSquad[];
extern bool battleOpen, btlOver, btlWon, btlLinkHost;
extern uint8_t btlMsgCount, btlMenu, btlSquadN, btlSquadAt, btlFoeAt, btlFoeSquadN;
static int bad=0;
static void ck(bool ok,const char*w){printf("%s  %s\n",ok?"PASS":"FAIL",w); if(!ok)bad++;}
static void sink(void*,const uint8_t*,uint8_t){}
static void clearMsg(){ while(btlMsgCount && !btlOver) battleTap(233,300); }
// Fight until our creature goes down; the foe is unkillable and we have 1 HP.
static void fallOnce(){ for(int i=0;i<400 && !btlYou.fainted() && !btlOver;i++){
  clearMsg(); btlYou.hp=1; btlYou.moves[0]=1; btlFoe.moves[0]=btlFoe.moves[1]=btlFoe.moves[2]=btlFoe.moves[3]=1; btlFoe.hp=btlFoe.maxHp; battleTap(233,290); battleTap(100,290); } }
static LinkMon mon(int16_t dex){ Pet p; p.dbgHatchAs(dex,false); p.ageMinutes=49*MINUTES_PER_LEVEL;
  p.relearnFromLevel(); Combatant c; combatantFromPet(c,p); LinkMon m; linkMonFrom(m,c); return m; }

int main(){
  setup(); render();
  if (pet.awaitingStarter()) pet.chooseStarter(4);
  pet.dbgHatchAs(6,false); pet.ageMinutes=49*MINUTES_PER_LEVEL; pet.relearnFromLevel();
  while (pet.hasLearnOffer()) pet.declineLearn();
  for (int i=0;i<2;i++){ PartyMon m; m.dex=9+i*56; m.level=50; m.ivAtk=m.ivDef=m.ivSpe=m.ivHp=20; party.replaceAt(i,m); }

  startBattle(143,50);
  ck(btlSquadN==3 && btlSquadAt==0, "three of you, the first one out");
  clearMsg();
  battleTap(100,348); battleTap(100,348);             // POKEMON, then slot 2
  ck(btlSquadAt==2, "switched straight to the last one");
  btlYou.hp = btlYou.hp ? btlYou.hp : 1;
  fallOnce();
  ck(btlYou.fainted() && !btlOver, "the last slot fainting does not lose the fight");
  clearMsg();
  ck(btlSquadAt==0 && !btlYou.fainted(), "it wraps round to the front");
  fallOnce(); clearMsg();
  ck(btlSquadAt==1 && !btlYou.fainted(), "then to whoever is left");
  fallOnce();
  ck(btlOver && !btlWon, "and it is lost only when all three are down");
  battleTap(233,300);

  // the rival over LAN gets the same treatment from the host
  lan.begin(true,"H"); lan.send=sink; lan.addMon(mon(6)); 
  for(int i=0;i<3;i++) lan.theirs[i]=mon(9+i); lan.theirsN=3; lan.state=LINK_READY; lan.isHost=true;
  startLinkBattle();
  btlFoeAt=2; btlFoe=btlFoeSquad[2];
  int order[3], n=0; order[n++]=btlFoeAt;
  for(int i=0;i<600 && !btlOver;i++){
    uint8_t was=btlFoeAt; clearMsg(); if(btlOver) break;
    if(btlFoeAt!=was && n<3) order[n++]=btlFoeAt;
    btlYou.hp=btlYou.maxHp; btlFoe.hp=btlFoe.hp?1:0; lan.pendingAct=LINK_ACT_MOVE(0);
    battleTap(233,290); battleTap(100,290); }
  ck(n==3 && order[1]==0 && order[2]==1, "a linked rival brings out everyone it has");
  ck(btlOver && btlWon, "before the host is told it won");
  printf(bad ? "FAILURES\n" : "ALL OK\n"); return bad?1:0;
}
