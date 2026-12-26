// ILLUSION: the hidden tree. far: clicks + faint screams > 5D warp > bubbling glitch > your photo.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>
struct Illusion{
 static constexpr float X=-40,Z=-35;
 float dist=999,heat=0,warp=0,glitch=0,reveal=0,fxTime=0,hold=0;bool found=false;
 static float ramp(float d,float from,float to){float k=std::min(1.f,std::max(0.f,(from-d)/(from-to)));return k*k*(3-2*k);}
 static float approach(float v,float to,float s){return v<to?std::min(to,v+s):std::max(to,v-s);}
 void update(float px,float pz,float dt,float t){
  dist=hypotf(px-X,pz-Z);
  if(dist<3.5f)found=true;else if(dist>30)found=false;
  heat=ramp(dist,36,4)*(found?.25f:1);
  warp=approach(warp,found?0:ramp(dist,18,10),dt*1.5f);
  glitch=approach(glitch,found?0:ramp(dist,10,5),dt*2);
  reveal=approach(reveal,found?1:0,dt*1.2f);
  // "throttling": only the effect clock stutters, never the head tracking
  hold-=dt;if(glitch<.3f||hold<=0){fxTime=t;hold=.07f+.2f*rand()/(float)RAND_MAX;}
 }
 // 5-dimensional cube: rotate in 5D, project 5D -> 4D -> 3D, call edge(a,b) 80 times
 template<class F>static void penteract(float t,F edge){
  float p[32][3];const int pl[4][2]={{0,3},{2,4},{1,3},{0,4}};const float sp[4]={.53f,.37f,.29f,.19f};
  for(int i=0;i<32;i++){float v[5];for(int k=0;k<5;k++)v[k]=(i>>k&1)?1.f:-1.f;
   for(int r=0;r<4;r++){float c=cosf(t*sp[r]),s=sinf(t*sp[r]),a=v[pl[r][0]],b=v[pl[r][1]];v[pl[r][0]]=a*c-b*s;v[pl[r][1]]=a*s+b*c;}
   float s5=4/(4-v[4]),s4=6/(6-v[3]*s5);for(int k=0;k<3;k++)p[i][k]=v[k]*s5*s4*.9f;}
  for(int i=0;i<32;i++)for(int k=0;k<5;k++)if(!(i>>k&1))edge(p[i],p[i|1<<k]);
 }
};
