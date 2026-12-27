// SOS SHOP: tokens, cosmetics, and a squeezable, bouncy host.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
struct Shop{
 static constexpr float X=-8.4f,IY=1.15f,GX=-8.2f,GZ=31,SIT=1.3f;
 enum{PINK,BLUE,TAG,SHIRT,KNIFE,N};
 struct Save{int tokens=30,own=0,wear=0,maps=0;}s;
 std::string path;float survive=0,show=0,squish=0,vy=0;bool air=false,held=false,gripped[2]={};
 static int price(int i){const int p[N]={30,30,80,60,100};return p[i];}
 static float itemZ(int i){return 28.8f-.7f*i;}
 void load(const char*dir){path=std::string(dir)+"/save.bin";if(FILE*f=fopen(path.c_str(),"rb")){Save t;if(fread(&t,sizeof t,1,f)==1)s=t;fclose(f);}}
 void save(){if(FILE*f=fopen(path.c_str(),"wb")){fwrite(&s,sizeof s,1,f);fclose(f);}}
 void earn(int n){s.tokens=std::min(9999,s.tokens+n);show=2.5f;save();}
 bool discover(int m){if(s.maps>>m&1)return false;s.maps|=1<<m;earn(50);return true;}
 // returns 1 bought / put on / taken off, 2 not enough tokens
 int touch(int h,float x,float y,float z,bool grip){
  bool press=grip&&!gripped[h];gripped[h]=grip;if(!press)return 0;
  for(int k=0;k<N;k++)if(std::fabs(x-X)<.45f&&std::fabs(y-IY)<.35f&&std::fabs(z-itemZ(k))<.34f){int bit=1<<k;show=2.5f;
   if(!(s.own&bit)){if(s.tokens<price(k))return 2;s.tokens-=price(k);s.own|=bit;}
   s.wear^=bit;if(k<2&&(s.wear&bit))s.wear&=~(1<<(1-k));save();return 1;}
  return 0;
 }
 // jumping on him: d is your distance from him, y your height. true on each bounce
 bool hop(float d,float&y,float dt){
  if(!air){if(d<.8f&&y<.5f){air=true;vy=5.5f;return true;}return false;}
  vy-=9.8f*dt;y+=vy*dt;
  if(d<1.1f){if(y<SIT&&vy<0){y=SIT;bool b=vy<-2;vy=b?-vy*.6f:0;return b;}}
  else if(y<=0){y=0;air=false;vy=0;}
  return false;
 }
};
