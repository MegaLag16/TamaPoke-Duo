// How a tap FEELS: that it is never lost, that the panel answers at once, and
// that the save it causes waits until nobody is touching the screen.
//
// loop() reads the finger itself in this build. On the board a task does it, so
// events are also pushed straight into the queue here, which is what the loop
// sees after a long frame.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "party.h"
#include "pin_config.h"
#include "uitouch.h"
#include <chrono>
#include <thread>
uint32_t g_seed=7; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0; volatile bool g_touchDown=false;
void FakeESP::restart(){exit(0);}
int FakeSerial::available(){return 0;}
String FakeSerial::readStringUntil(char){return String("");}
void setup(); void loop(); void render();
extern UiCanvas *gfx; extern Pet pet; extern TouchQueue touchQ;
extern bool partyOpen, gymOpen, galleryOpen, menuOpen, trainOpen, cardOpen, sackOpen, wasPressed, screenOff, clockOpen;
extern uint32_t feedMenuUntil, lastRender;
extern uint16_t sackHits;
static int bad=0;
static void ck(bool ok,const char*w){printf("%s  %s\n",ok?"PASS":"FAIL",w);if(!ok)bad++;}
static void ms(int n){std::this_thread::sleep_for(std::chrono::milliseconds(n));}
static void ev(TouchEv::Kind k,int x,int y,uint32_t t){touchQ.push({k,(int16_t)x,(int16_t)y,t});}
static void tapQ(int x,int y,int x2=-1,int y2=-1){
  uint32_t t=millis();
  ev(TouchEv::DOWN,x,y,t);
  if(x2>=0) ev(TouchEv::MOVE,x2,y2,t+20); else {x2=x;y2=y;}
  ev(TouchEv::UP,x2,y2,t+40);
}
static void settle(){for(int i=0;i<6;i++){ms(25);loop();}}
static void home(){partyOpen=gymOpen=galleryOpen=menuOpen=trainOpen=cardOpen=clockOpen=false;feedMenuUntil=0;settle();}
static uint8_t stored(const char*k){Preferences p; p.begin("tamapoke",true); return p.getUChar(k,255);}

int main(){
  setup();
  if(pet.awaitingStarter()) pet.chooseStarter(4);
  if(pet.isEgg()) pet.dbgHatchAs(6,false);
  while(pet.hasLearnOffer()) pet.declineLearn();
  pet.lastSeenEpoch=1767225600UL+13*3600;      // one in the afternoon
  home();

  // ---- lost taps
  tapQ(233,60);                    // began AND ended while the loop was busy
  gfx->frameReady=false; lastRender=millis();   // no frame is due for 100 ms
  loop();
  ck(menuOpen,"a tap that fits inside one frame is not lost");
  ck(gfx->frameReady,"and the panel is redrawn at once, not on the next tick");

  // ---- the highlight
  render();
  UiCanvas::Rect r;
  ck(gfx->buttonAt(233,104,&r)&&r.h<60,"the menu row under the finger is known");
  ck(!gfx->buttonAt(134,428),"what the menu covers is not a button any more");
  int px=r.x+14, py=r.y+r.h/2;
  uint16_t was=gfx->buffer()[py*466+px];
  ev(TouchEv::DOWN,233,104,millis()); loop();
  uint16_t now=gfx->buffer()[py*466+px];
  ck(now<was,"it darkens while pressed");
  ck(gfx->buffer()[r.y*466+r.x]!=((was>>1)&0x7BEF)+((was>>2)&0x39E7),"without touching the corner outside it");
  ev(TouchEv::MOVE,233,104+90,millis()); loop();
  ck(gfx->buffer()[py*466+px]==was,"and lets go when the finger leaves it");
  ev(TouchEv::UP,233,194,millis()+2000); loop();
  ck(menuOpen&&!cardOpen,"leaving the button cancels the tap");

  // ---- sloppy taps
  home(); menuOpen=true; settle();
  tapQ(233,104,233+52,109); loop();
  ck(cardOpen,"a 52 px slide along one button is still a tap");
  home(); menuOpen=true; settle();
  tapQ(233,104,233+5,104+52); loop();
  ck(menuOpen&&!cardOpen,"the same slide onto the next row is not");
  home();
  tapQ(233,200,233+120,205); loop();
  ck(!menuOpen&&!trainOpen&&(partyOpen||gymOpen),"a swipe is still a swipe");

  // ---- the impatient second tap
  home();
  uint32_t t=millis();
  ev(TouchEv::DOWN,233,60,t); ev(TouchEv::UP,233,60,t+30);   // opens the menu
  ev(TouchEv::DOWN,233,104,t+60>millis()?millis():t+60); ev(TouchEv::UP,233,104,t+90);
  ms(5); loop();
  ck(menuOpen&&!cardOpen,"the first tap opens the menu");
  loop(); loop();
  ck(menuOpen&&!cardOpen,"a tap aimed at the old screen does not press the new one");
  settle(); tapQ(233,104); loop();
  ck(cardOpen,"one made after seeing it does");

  // ---- the bag counts every hit, however they are bunched
  home(); void startSack(); startSack(); loop();
  uint16_t h0=sackHits; for(int i=0;i<5;i++) tapQ(233,250);
  loop();
  ck(sackHits==h0+5,"five hits in one frame count as five");
  void leaveSack(); leaveSack(); settle();

  // ---- queue under pressure
  { TouchQueue q; TouchEv o; int n=0;
    q.push({TouchEv::DOWN,0,0,0});
    for(int i=0;i<200;i++) q.push({TouchEv::MOVE,(int16_t)i,0,0});
    ck(q.push({TouchEv::UP,0,0,0}),"a long drag never crowds out its own release");
    TouchEv last{}; while(q.pop(o)){last=o;n++;}
    ck(last.kind==TouchEv::UP&&n==25,"and it comes out last"); }

  // ---- saves
#if DEFER_SAVES
  home(); pet.saveNow(); pet.fullness=20; pet.weight=0;
  pet.feedBerry(0);
  uint8_t want=pet.fullness;
  ck(pet.savePending()&&stored("full")!=want,"feeding does not write on the spot");
  { extern uint32_t lastInteract; bool saveMoment(uint32_t);
    lastInteract=millis()+3;
    ck(!saveMoment(lastInteract-3),"a tap stamped later than the loop's clock is not 49 days of quiet"); }
  uint32_t t0=millis();
  while(millis()-t0<1500){ms(20);loop();}
  ck(stored("full")!=want,"nor while the finger may still be coming back");
  while(pet.savePending()&&millis()-t0<9000){ms(20);loop();}
  ck(stored("full")==want,"it is written once the screen has been left alone");
  pet.weight=33; pet.toggleLight(); 
  ck(pet.savePending(),"another change waits");
  screenOff=true; loop();
  ck(!pet.savePending()&&stored("wgt")==33,"and turning the screen off writes it at once");
  screenOff=false; if(pet.sleeping) pet.toggleLight();
  pet.saveNow(); uint8_t b=pet.fullness; pet.dbgHatchAs(9,false);
  ck(!pet.savePending(),"hatching still saves immediately");
  { Pet scratch; scratch.saveSoon(); ck(!scratch.savePending(),"a scratch pet never asks"); }
  (void)b;
#endif
  printf("%s\n",bad?"FAILURES":"all good"); return bad?1:0;
}
