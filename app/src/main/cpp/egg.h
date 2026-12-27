// EGG ANOMALY: moving tightens the vines, stopping launches a paper spike, turning back and moving calms it.
#pragma once
#include <algorithm>
struct Egg{
 static constexpr float Z=900,DX=11,DZ=23,FLIGHT=.4f;
 bool in=false,drama=false,calm=false,walked=false,live=false;
 float squeeze=0,still=9,move=0,spike=0,leave=0,cx=0,cz=Z,sx=0,sz=-1,kx=0,kz=1;
 void enter(){in=true;drama=calm=walked=live=false;squeeze=move=leave=spike=0;still=9;cx=0;cz=Z;}
 // f: facing, p: head. returns 1 spike launched, 2 spike hits
 int update(float fx,float fz,float px,float pz,bool moving,bool busy,float dt){
  int ev=0;still=moving?0:still+dt;bool walking=still<.45f;
  if(moving)move+=dt;if(move>.6f)walked=true;if(!walking)move=0;
  if(calm&&(!walking||fx*kx+fz*kz<.5f)){calm=false;drama=true;}            // turned or stopped again
  if(!calm&&drama&&moving&&fx*sx+fz*sz<-.5f){calm=true;drama=live=false;kx=fx;kz=fz;} // turned back and moving
  if(!calm&&!live&&walked&&!walking){walked=false;live=drama=true;spike=0;sx=fx;sz=fz;ev|=1;}
  if(live){float was=spike;spike+=dt;if(was<FLIGHT&&spike>=FLIGHT)ev|=2;if(spike>FLIGHT+.15f)live=false;}
  squeeze+=dt*(calm?-1.5f:(moving||busy)?.14f:-.02f);squeeze=std::min(1.f,std::max(0.f,squeeze));
  cx+=(px-cx)*std::min(1.f,dt*2.5f);cz+=(pz-cz)*std::min(1.f,dt*2.5f);
  return ev;
 }
};
