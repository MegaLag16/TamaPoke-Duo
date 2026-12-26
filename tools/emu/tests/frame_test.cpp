// The frame rate must change how things LOOK, never how fast they go. Everything
// that used to move once per frame is run at the old rate and at the new one.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "party.h"
#include "battle.h"
#include "pin_config.h"
#include "uitouch.h"
uint32_t g_seed=7; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0; volatile bool g_touchDown=false;
void FakeESP::restart(){exit(0);}
int FakeSerial::available(){return 0;}
String FakeSerial::readStringUntil(char){return String("");}
void emuSkip(uint32_t);
void setup(); void loop(); void render(); void startGame(); void stepGame(); void startSack(); void sackTap();
void startBattle(int16_t,uint8_t); uint32_t framePeriod(); void onTap(int16_t,int16_t); void openClock();
extern UiCanvas*gfx; extern Pet pet; extern TouchQueue touchQ; extern float frameMs;
extern float ballX,ballY,ballVX,ballVY,gamePetX,sackShake; extern uint32_t gameUntil;
extern bool gameOpen,sackOpen,battleOpen,btlOver,cardOpen,playerOpen,partyOpen,gymOpen,menuOpen,trainOpen,clockOpen,speedReadout;
extern uint8_t cardPage; extern uint8_t dimStage; extern uint32_t lastRender;
extern uint16_t btlHpShown[2]; extern Combatant btlYou,btlFoe; extern uint8_t btlMsgCount;
static int bad=0;
static void ck(bool ok,const char*w){printf("%s  %s\n",ok?"PASS":"FAIL",w);if(!ok)bad++;}
static void home(){cardOpen=playerOpen=partyOpen=gymOpen=menuOpen=trainOpen=clockOpen=battleOpen=gameOpen=sackOpen=false;
  emuSkip(200);loop();emuSkip(200);loop();}
static void swipe(int dx,int dy){uint32_t t=millis();
  touchQ.push({TouchEv::DOWN,233,233,t});touchQ.push({TouchEv::MOVE,(int16_t)(233+dx),(int16_t)(233+dy),t});
  touchQ.push({TouchEv::UP,(int16_t)(233+dx),(int16_t)(233+dy),t});}

int main(){
  setup();
  if(pet.awaitingStarter())pet.chooseStarter(4);
  if(pet.isEgg())pet.dbgHatchAs(6,false);
  while(pet.hasLearnOffer())pet.declineLearn();
  pet.lastSeenEpoch=1767225600UL+13*3600; home();

  // ---- the ball: the old game, written out as it was, against the new one
  for(float ms: {85.0f,33.0f,50.0f}){
    startGame(); gameUntil=millis()+600000;
    float x=200,y=150,vx=2.5f,vy=-6.6f,pet0=233;
    ballX=x;ballY=y;ballVX=vx;ballVY=vy;gamePetX=pet0;
    int steps=26; float worst=0,done=0,worstPet=0;
    for(int i=1;i<=steps;i++){
      vy+=0.40f; x+=vx; y+=vy; float c=(x-pet0)*0.12f; c=c>7?7:c<-7?-7:c; pet0+=c;
      while(done<i*85.0f-0.01f){frameMs=min(ms,i*85.0f-done);stepGame();done+=frameMs;}
      worst=max(worst,max(fabsf(ballX-x),fabsf(ballY-y))); worstPet=max(worstPet,fabsf(gamePetX-pet0));
    }
    char w[90];snprintf(w,sizeof w,"at %.0f ms a frame the ball flies as it always did (%.2f px, pet %.2f)",ms,worst,worstPet);
    ck(worst<0.6f&&worstPet<4,w); gameOpen=false;
  }

  // ---- the bag settles in the same time
  float left[2]; int k=0;
  for(float ms: {85.0f,17.0f}){startSack();sackTap();sackShake=16;frameMs=ms;for(float t=0;t<849;t+=ms)render();left[k++]=sackShake;sackOpen=false;}
  ck(fabsf(left[0]-left[1])<0.05f,"the bag stops swinging at the same moment");

  // ---- health bars
  int took[2]; k=0;
  for(float ms: {100.0f,33.0f}){ startBattle(9,50); btlMsgCount=0; btlFoe.hp=btlFoe.maxHp/3; frameMs=ms; float t=0;
    while(btlHpShown[1]!=btlFoe.hp&&t<9000){render();t+=ms;} took[k++]=(int)t; battleOpen=false; }
  printf("     bar: %d ms at 10 fps, %d ms at 30 fps\n",took[0],took[1]);
  ck(took[1]<9000&&abs(took[0]-took[1])<=300,"a health bar drains in the same time");

  // ---- who gets the fast rate
  home();
  ck(framePeriod()==33,"the main screen runs fast");
  menuOpen=true; ck(framePeriod()==100,"a menu does not need to"); menuOpen=false;
  dimStage=1; ck(framePeriod()==100,"nor does a dimmed screen"); dimStage=0;
  gameOpen=true; ck(framePeriod()==33,"the older games do"); gameOpen=false;

  // ---- slides
  int s0=gSlidesAsked;
  cardOpen=true;cardPage=0;home();cardOpen=true;cardPage=0;loop();
  swipe(-150,0);loop();
  ck(cardPage==1&&gSlidesAsked==s0+1,"swiping to the next page slides");
  emuSkip(200);loop(); cardPage=3; swipe(-150,0);loop();
  ck(cardPage==3&&gSlidesAsked==s0+1,"a swipe with no next page does not");
  home(); menuOpen=true; emuSkip(200);loop(); swipe(-150,0);loop();
  ck(!menuOpen&&gSlidesAsked==s0+1,"a panel over the game closes in place");
  home(); swipe(0,150);loop();
  ck(playerOpen&&gSlidesAsked==s0+2,"swiping down brings the player card");

  // ---- the readout
  home(); clockOpen=true; onTap(233,440);
  ck(speedReadout&&clockOpen,"tapping the version line turns the readout on");
  emuSkip(200);loop(); bool white=false;
  for(int x=150;x<316;x++) if(gfx->buffer()[451*466+x]==0xFFFF)white=true;
  ck(white,"and it is drawn");
  onTap(233,440); ck(!speedReadout,"tapping again turns it off");
  printf("%s\n",bad?"FAILURES":"all good"); return bad?1:0;
}
