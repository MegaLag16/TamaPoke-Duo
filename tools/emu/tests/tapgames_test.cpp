// The games where every tap counts: which finger, how fast, and WHEN it counts.
// Also the question RUN asks. The board is played at the 44 ms a frame it was
// measured at, on the emulator's own clock.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "TouchDrvCSTXXX.hpp"
#include "pet.h"
#include "party.h"
#include "battle.h"
#include "minigames.h"
#include "pin_config.h"
#include "uitouch.h"
#include "backs.h"
#include "home.h"
void drawScene(uint8_t,uint32_t,bool); void drawPicture2x(const uint8_t*,int,int,const uint16_t*,int);
uint32_t g_seed=7; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0; volatile bool g_touchDown=false;
void FakeESP::restart(){exit(0);}
int FakeSerial::available(){return 0;}
String FakeSerial::readStringUntil(char){return String("");}
void emuSkip(uint32_t);
void setup(); void loop(); void render(); void touchSample(); uint32_t touchPollMs();
void startSack(); void startGame(); void startSpeedGame(); void battleTap(int16_t,int16_t); void startBattle(int16_t,uint8_t);
extern UiCanvas*gfx; extern Pet pet; extern TouchQueue touchQ; extern volatile bool gTouchIrq;
extern bool sackOpen,gameOpen,spdOpen,battleOpen,menuOpen,trainOpen,cardOpen,playerOpen,partyOpen;
extern uint16_t sackHits,spdHits,gameScore; extern uint32_t sackUntil,spdUntil,spdBorn,gameUntil,lastRender;
extern int spdX,spdY; extern float ballX,ballY,ballVX,ballVY; extern uint8_t btlMenu,btlMsgCount; extern char btlMsg[6][40];
static int bad=0;
static void ck(bool ok,const char*w){printf("%s  %s\n",ok?"PASS":"FAIL",w);if(!ok)bad++;}
static int T0=0;
// one millisecond of board: the touch task on its own beat, the loop on its own
static void tick(){emuSkip(1);T0++; if(T0%touchPollMs()==0)touchSample(); if(T0%44==0)loop();}
static void run(int ms){while(ms--)tick();}
static void home(){sackOpen=gameOpen=spdOpen=battleOpen=menuOpen=trainOpen=cardOpen=playerOpen=partyOpen=false;
  g_touchDown=g_touchDown2=false; run(300);}
static void press(int x,int y,int hold){g_touchX=x;g_touchY=y;g_touchDown=true;gTouchIrq=true;run(hold);g_touchDown=false;}
static int drain(TouchEv::Kind k){int n=0;TouchEv e;while(touchQ.pop(e))n+=e.kind==k;return n;}

int main(){
  setup();
  if(pet.awaitingStarter())pet.chooseStarter(4);
  if(pet.isEgg())pet.dbgHatchAs(6,false);
  while(pet.hasLearnOffer())pet.declineLearn();
  pet.lastSeenEpoch=1767225600UL+13*3600; home();
  char w[120];

  // ---- the bag, one finger
  for(int gap: {30,40,60}){ int made=0,got=0;
    for(int hold: {50,63,77}){ startSack(); run(100); sackUntil=millis()+600000; int b=sackHits;
      for(int i=0;i<40;i++){press(233,200,hold);run(gap);made++;} run(100); got+=sackHits-b; home(); }
    snprintf(w,sizeof w,"bag, one finger, up %d ms between taps: %d of %d count",gap,got,made);
    ck(gap<40?got>=made*85/100&&got<=made:got==made,w); }

  // ---- two thumbs that overlap, and two that swap within one read
  for(int over: {30,0,-15}) for(int order=0;order<2;order++){
    startSack(); run(100); sackUntil=millis()+600000; int b=sackHits,made=0; int off[2]={0,0};
    g_touchX=150;g_touchY=230;g_touchX2=330;g_touchY2=240; g_touchFirst=order==0;
    for(int t=0;t<6000;t++){ int half=90,p=t%(2*half);
      bool a=p<half+over&&p>=0, c=(p>=half&&p<2*half)||(p<over&&t>=2*half); if(over<0){a=p<half+over;c=p>=half&&p<2*half+over;}
      if(a&&!g_touchDown){made++;gTouchIrq=true;} if(c&&!g_touchDown2){made++;gTouchIrq=true;}
      g_touchDown=a;g_touchDown2=c;tick(); }
    g_touchDown=g_touchDown2=false;run(100); int got=sackHits-b;
    snprintf(w,sizeof w,"bag, two thumbs overlapping %d ms, order %d: %d of %d count",over,order,got,made);
    ck(abs(got-made)<=1,w); home(); }
  g_touchFirst=true;

  // ---- a finger held still is one tap, and a resting one does not deafen the other
  startSack();run(100);sackUntil=millis()+600000;{int b=sackHits;press(233,200,900);run(100);ck(sackHits-b==1,"a long press on the bag is one hit");
    b=sackHits;g_touchX2=330;g_touchY2=300;g_touchDown2=true;gTouchIrq=true;run(100);
    for(int i=0;i<5;i++){press(150,200,70);run(60);} ck(sackHits-b==6,"a resting thumb does not deafen the other"); g_touchDown2=false;} home();

  // ---- the target: a landing on it counts, however long the finger stays
  { int ok=0,n=0; for(int hold: {60,100,150}) for(int land=200;land<440;land+=13){
      startSpeedGame();run(60);spdHits=20;spdBorn=millis();run(land-20);
      press(spdX,spdY,hold);run(60);n++;ok+=spdHits>20;home();}
    snprintf(w,sizeof w,"late, fast targets: %d of %d taps on them count",ok,n); ck(ok==n,w); }
  startSpeedGame();run(60);{int h=spdHits;press(spdX,spdY,70);run(60);ck(spdHits==h+1,"one tap is one hit");}
  g_touchX=200;g_touchY=400;g_touchDown=true;gTouchIrq=true;run(50);for(int y=400;y>200;y-=20){g_touchY=y;run(10);}g_touchDown=false;run(100);
  ck(!spdOpen,"a swipe still leaves the target game"); home();

  // ---- the ball answers the landing
  startGame();run(60);gameUntil=millis()+600000;ballX=233;ballY=230;ballVX=0;ballVY=2;{int s=gameScore;
    g_touchX=233;g_touchY=230;g_touchDown=true;gTouchIrq=true;run(70);ck(gameScore==s+1&&ballVY<0,"the ball goes up while the finger is still down");
    run(60);g_touchDown=false;run(100);ck(gameScore==s+1,"and its lift is not a second hit");}
  ballX=233;ballY=330;ballVX=ballVY=0;press(233,40,60);run(80);ck(!gameOpen,"a tap on the header still leaves"); home();

  // ---- gestures elsewhere follow one finger, as before
  { startSack(); sackOpen=false; run(60); drain(TouchEv::DOWN);
    g_touchX=400;g_touchY=233;g_touchDown=true;gTouchIrq=true;touchSample();
    g_touchX=200;touchSample();g_touchX=60;touchSample(); g_touchDown=false;emuSkip(20);touchSample();emuSkip(20);touchSample();
    int d=0,u=0,l=0;TouchEv e;while(touchQ.pop(e)){d+=e.kind==TouchEv::DOWN;u+=e.kind==TouchEv::UP;l+=e.kind==TouchEv::LAND;}
    ck(d==1&&u==1&&l==0,"a very fast swipe is still one gesture"); }
  home();

  // ---- RUN asks
  auto fight=[&]{startBattle(9,50);btlMsgCount=0;btlMenu=0;render();};
  const int RX=317,RY=348;
  fight(); battleTap(RX,RY); ck(battleOpen&&btlMenu==3,"RUN asks before it leaves");
  render(); UiCanvas::Rect r; ck(gfx->buttonAt(RX,RY,&r)==false||r.h>90,"the spot under the finger is KEEP FIGHTING");
  battleTap(RX,RY); ck(battleOpen&&btlMenu==0,"tapping RUN twice stays in the fight");
  battleTap(RX,RY); battleTap(20,233); ck(battleOpen&&btlMenu==0,"outside the box stays in too");
  battleTap(RX,RY); battleTap(233,210); ck(!battleOpen,"RUN in the box leaves");
  fight(); battleTap(RX,RY); btlMsgCount=1; strcpy(btlMsg[0],"x"); render(); ck(btlMenu==0,"news from the rival closes the question");
  battleOpen=false; btlMsgCount=0; home();
  // by finger, a nervous double tap
  fight(); run(100); press(RX,RY,50);run(60);press(RX,RY,50);run(200); ck(battleOpen,"a double tap on RUN does not end the fight"); battleOpen=false;

  // ---- a page paints what the two fills painted
  { static uint16_t a[466*466]; uint16_t*f=gfx->getFramebuffer(); gfx->fillScreen(0);gfx->fillCircle(233,233,231,0xABCD);memcpy(a,f,sizeof a);
    gfx->fillScreen(0x1234);gfx->page(233,233,231,0xABCD); ck(!memcmp(a,f,sizeof a),"a page is the same picture as before"); }
  // ---- and a scene is the same picture as its runs were
  { static uint16_t a[466*466]; uint16_t*f=gfx->getFramebuffer(); int wrong=0;
    for(int bi=0;bi<BACK_BIOMES;bi++)for(int n=0;n<2;n++){ const BackScene&b=BACKS[bi][n];
      gfx->fillScreen(0); int x0=233-b.w;
      for(int r=0;r<b.h;r++)for(int c=0;c<b.w;c++)gfx->fillRect(x0+c*2,30+r*2,2,2,b.pal[b.idx[r*b.w+c]]);
      memcpy(a,f,sizeof a); gfx->fillScreen(0); drawPicture2x(b.idx,b.w,b.h,b.pal,30); wrong+=!!memcmp(a,f,sizeof a); }
    ck(!wrong,"battle scenes are drawn as before");
    wrong=0; pet.ceremony=0; for(int bi=0;bi<6;bi++)for(int t=0;t<4;t++){ const HomeArt&h=HOME_ART[bi][t];
      pet.lastSeenEpoch=1767225600UL+(t==0?7:t==1?13:t==2?19:22)*3600;
      drawScene(bi,0,t==3); int off=0;
      for(int r=0;r<HOME_H;r++)for(int x=0;x<466;x++)off+=f[(r*2)*466+x]!=h.pal[h.idx[r*HOME_W+(x+7)/2]]||f[(r*2+1)*466+x]!=h.pal[h.idx[r*HOME_W+(x+7)/2]];
      wrong+=off>466*312*(bi==5?6:12)/100; }      // clouds, glints and snow are on top
    ck(!wrong,"so is every place at every hour"); }
  printf(bad?"%d FAILED\n":"all good\n",bad); return bad?1:0;
}
