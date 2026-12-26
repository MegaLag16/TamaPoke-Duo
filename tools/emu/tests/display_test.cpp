// The fast flush, against a pretend panel: whatever order the pieces go in, the
// glass must end up showing the framebuffer, and a slide must show both screens
// in the right place. The SPI calls themselves need a board.
#include "display.h"
#include <cstdio>
#include <vector>
#include <cstdlib>
static int bad=0;
static void ck(bool ok,const char*w){printf("%s  %s\n",ok?"PASS":"FAIL",w);if(!ok)bad++;}
struct Panel {
  std::vector<uint16_t> g; uint16_t b[2][PANEL_CHUNK]; int at=0;
  int wx=0,wy=0,ww=0,wh=0,pos=0,open=0; long sent=0; bool ok=true;
  // The piece "on the wire" is only copied when the NEXT call would have waited
  // for it, so preparing over a buffer still being sent shows up as garbage.
  int fly=-1,flyN=0;
  Panel():g(PANEL_N*PANEL_N,0xDEAD){}
  void land(){ if(fly<0)return; for(int i=0;i<flyN;i++){ if(pos>=ww*wh){ok=false;break;}
      uint16_t v=b[fly][i]; g[(wy+pos/ww)*PANEL_N+wx+pos%ww]=(uint16_t)(v<<8|v>>8); pos++; }
    fly=-1; }
  void window(int x,int y,int w,int h){ if(open||x&1||w&1||y&1||h&1||x<0||x+w>PANEL_N||y+h>PANEL_N)ok=false;
    wx=x;wy=y;ww=w;wh=h;pos=0;open=1; }
  uint16_t*buffer(){return b[at];}
  void submit(int n){ land(); fly=at;flyN=n;at^=1;sent+=n; if(n<1||n>PANEL_CHUNK)ok=false; }
  void finish(){ land(); if(pos!=ww*wh)ok=false; open=0; }
};
static bool vis(int x,int y){float a=x-232.5f,b=y-232.5f;return a*a+b*b<=233.5f*233.5f;}
int main(){
  std::vector<uint16_t> A(PANEL_N*PANEL_N),B(A.size());
  for(auto&v:A)v=(uint16_t)rand(); for(auto&v:B)v=(uint16_t)rand();
  { Panel p; panelSend(p,A.data(),(const uint16_t*)nullptr,0,0,true);
    ck(p.ok&&p.g==A,"the first frame covers every pixel, corners too"); }
  { Panel p; panelSend(p,A.data()); int miss=0;
    for(int y=0;y<PANEL_N;y++)for(int x=0;x<PANEL_N;x++) if(vis(x,y)&&p.g[y*PANEL_N+x]!=A[y*PANEL_N+x])miss++;
    ck(p.ok,"windows are even, filled exactly, and closed");
    ck(!miss,"after that everything behind the glass still arrives");
    printf("     %ld of %d pixels sent (%.0f%%)\n",p.sent,PANEL_N*PANEL_N,100.0*p.sent/(PANEL_N*PANEL_N));
    ck(p.sent<PANEL_N*PANEL_N*0.86,"and the hidden corners do not"); }
  int wrong=0; bool ok=true;
  for(int k=0;k<4;k++) for(int o: {466,465,300,101,2,1}) {
    int ox=k==0?-o:k==1?o:0, oy=k==2?-o:k==3?o:0;
    Panel p; panelSend(p,A.data(),B.data(),ox,oy); ok&=p.ok;
    for(int y=0;y<PANEL_N;y++)for(int x=0;x<PANEL_N;x++){ if(!vis(x,y))continue;
      int tx=x+ox,ty=y+oy; uint16_t want;
      if(tx>=0&&tx<PANEL_N&&ty>=0&&ty<PANEL_N) want=A[ty*PANEL_N+tx];
      else want=B[((ty+PANEL_N)%PANEL_N)*PANEL_N+(tx+PANEL_N)%PANEL_N];
      if(p.g[y*PANEL_N+x]!=want)wrong++; } }
  ck(ok&&!wrong,"a slide shows both screens joined, in all four directions");
  printf("%s\n",bad?"FAILURES":"all good"); return bad?1:0;
}
