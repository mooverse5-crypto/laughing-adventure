// The hunt: take her 5 bows, then reach the door. She creeps up when you look away; stare too long and she charges.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>
struct Game{
 enum{TITLE,PLAY,DEAD,WIN};int state=TITLE,bows=0;bool got[5]={},armed=false,casualMode=false;
 float timer=0,stare=0,rage=0,dist=99,x=0,z=-20;
 static constexpr float BX[5]={-20,28,20,-30,0},BZ[5]={30,5,-35,-5,-25};
 void behind(float px,float pz,float fx,float fz,float r){x=px-fx*r+rand()%9-4;z=pz-fz*r+rand()%9-4;}
 // returns events: 1 bow taken, 2 caught, 4 started, 8 escaped
 int update(float px,float py,float pz,float lx,float ly,float lz,bool trig,bool door,float dt,bool casual=false){
  int ev=0;timer+=dt;if(!trig)armed=true;
  if(state!=PLAY){
   if((state==DEAD&&timer>5)||(state==WIN&&timer>7)){state=TITLE;armed=false;bows=0;}
   if(state==TITLE&&trig&&armed){state=PLAY;bows=0;timer=stare=rage=0;for(bool&g:got)g=false;x=0;z=-20;ev=4;}
   return ev;}
  float h=std::max(.001f,hypotf(lx,lz)),fx=lx/h,fz=lz/h;
  for(int i=0;i<5;i++)if(!got[i]&&hypotf(px-BX[i],pz-BZ[i])<1.6f){got[i]=true;bows++;ev|=1;behind(px,pz,fx,fz,14);}
  if(casual){casualMode=true;dist=99;if(bows==5&&door){state=WIN;timer=0;ev|=8;}return ev;}
  if(casualMode){casualMode=false;behind(px,pz,fx,fz,18);timer=stare=rage=0;return ev;}
  float vx=x-px,vz=z-pz,vy=2.1f-py;dist=hypotf(vx,vz);
  bool seen=dist<40&&(vx*lx+vy*ly+vz*lz)/std::max(.001f,sqrtf(vx*vx+vy*vy+vz*vz))>.78f;
  stare=seen?stare+dt:std::max(0.f,stare-dt);if(stare>3){rage=2.5f;stare=0;}rage-=dt;
  float speed=timer<8?0:rage>0?7.5f:seen?0:1.6f+.6f*bows;
  if(dist>.01f){float k=std::min(1.f,speed*dt/dist);x-=vx*k;z-=vz*k;}
  if(!seen&&rage<=0&&dist>35)behind(px,pz,fx,fz,18);
  if(timer>8&&hypotf(x-px,z-pz)<1.3f){state=DEAD;timer=0;ev|=2;}
  else if(bows==5&&door){state=WIN;timer=0;ev|=8;}
  return ev;
 }
};
