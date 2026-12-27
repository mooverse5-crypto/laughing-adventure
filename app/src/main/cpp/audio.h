// Everything is synthesised: radioactive (geiger) clicks, low hum, distant screams, bubbling.
#pragma once
#include <aaudio/AAudio.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
struct Audio{
 std::atomic<float> heat{0},glitch{0},pan{0},beat{0},dread{0};
 std::atomic<bool> music{true};
 std::atomic<bool> squeak{false};float qk=9,qp=0;
 float dm=0,sv[3]={},sl[3]={},sq[3]={},sf[3]={};std::atomic<bool> scare{false},chime{false},smash{false};
 float sm=9,gl1=0,musicClock=0,pianoPhase=0,pianoAge=1,pianoFreq=523.25f;int pianoStep=-1;
 float sc=9,ch=9,hbp=0,hb=0,lp=0,br=0,v1=0,v2=0,v3=0,v4=0,c1=0,c2=0;
 AAudioStream*st=nullptr;float echo[15600]={},click=0,h1=0,h2=0,u=1,base=800,ph=0,bub=0,bf=200,bp=0;int ei=0;uint32_t rs=1;
 float rnd(){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return rs*2.3283064e-10f;}
 static float osc(float&p,float f){p+=f/48000;p-=floorf(p);return sinf(6.2831853f*p);}
 void render(float*o,int n){float h=heat,g=glitch,pn=pan;
  float bt=beat,dr=dread;bool mu=music;if(squeak.exchange(false))qk=0;if(scare.exchange(false))sc=0;if(chime.exchange(false))ch=0;if(smash.exchange(false))sm=0;
  static const float notes[16]={523.25f,392.f,440.f,523.25f,659.25f,523.25f,440.f,392.f,349.23f,440.f,523.25f,587.33f,523.25f,440.f,392.f,349.23f};
  for(int i=0;i<n;i++){
   if(rnd()<(h*h*70+h*3)/48000)click=1;click*=.93f;
   float s=click*(rnd()-.5f)*.6f+h*h*.06f*(osc(h1,55)+osc(h2,58.5f));
   if(u>=1&&h>.2f&&rnd()<h*.35f/48000){u=0;base=600+rnd()*500;}
   float cry=0;
   if(u<1){u+=1/(48000*1.8f);float e=sinf(3.14159f*std::min(u,1.f));
    float w=6.2831853f*ph;ph+=base*(1+.45f*e-.3f*u)*(1+.04f*sinf(u*75))/48000;ph-=floorf(ph);
    cry=(sinf(w)+.5f*sinf(2*w)+.35f*sinf(3*w)+(rnd()-.5f)*.8f)*e*e*.04f*h;}
   float d=echo[ei];echo[ei]=cry+d*.5f;ei=(ei+1)%15600;s+=cry*.35f+d*.8f;
   if(rnd()<g*18/48000){bub=1;bf=120+rnd()*300;}
   bf*=1.00012f;bub*=.9992f;s+=osc(bp,bf)*bub*g*.18f;
   // heartbeat and breathing as she closes in, the scream when she gets you, a bell for each bow
   hbp+=(1.1f+1.8f*bt)/48000;hbp-=floorf(hbp);
   s+=osc(hb,50)*(expf(-hbp*28)+(hbp>.22f?.7f*expf(-(hbp-.22f)*28):0))*bt*.55f;
   lp+=(rnd()-.5f-lp)*.08f;s+=lp*bt*bt*.3f*(.5f+.5f*osc(br,.45f));
   if(sc<2){sc+=1.f/48000;float env=std::min(1.f,sc*50)*std::min(1.f,(2-sc)*1.5f),f=1150+450*osc(v1,11)+250*osc(v2,31);
    v3+=f/48000;v3-=floorf(v3);v4+=f*1.49f/48000;v4-=floorf(v4);s+=((v3+v4-1)*.55f+(rnd()-.5f)*.6f)*env;}
   if(ch<1){ch+=1.f/48000;s+=(osc(c1,1320)+osc(c2,1980))*.12f*expf(-ch*5);}
   if(sm<1.2f){sm+=1.f/48000;s+=((rnd()-.5f)*.8f+.25f*osc(gl1,3100+1500*rnd()))*expf(-sm*5);}
   if(qk<.25f){qk+=1.f/48000;float e=std::fabs(sinf(12.566f*qk));s+=osc(qp,500+900*e)*e*.3f;}
   if(mu){
    musicClock+=1.f/48000;if(musicClock>=8.f)musicClock-=8.f;
    int step=(int)(musicClock*2.f);if(step!=pianoStep){pianoStep=step;pianoAge=0;pianoFreq=notes[step&15];}
    pianoAge+=1.f/48000;float env=expf(-pianoAge*4.2f)*std::min(1.f,pianoAge*140.f);
    pianoPhase+=pianoFreq/48000.f;pianoPhase-=floorf(pianoPhase);
    float tone=sinf(6.2831853f*pianoPhase)+.2f*sinf(12.5663706f*pianoPhase)+.08f*sinf(18.8495559f*pianoPhase);
    s+=tone*env*.12f;
   }
   dm+=(dr-dm)*.0002f;
   if(dm>.001f){float y=0;for(int k=0;k<3;k++){float l=osc(sl[k],.55f+.23f*k),f=(700+260*k)*(1+.35f*l+.04f*osc(sq[k],6.f+k));
     sv[k]+=f/48000;sv[k]-=floorf(sv[k]);y+=(sv[k]-.5f+.25f*osc(sf[k],f*2.7f)+(rnd()-.5f)*.35f)*std::max(0.f,l+.4f);}s+=y*.2f*dm;}
   o[i*2]=std::max(-.8f,std::min(.8f,s*(1-.6f*pn)));o[i*2+1]=std::max(-.8f,std::min(.8f,s*(1+.6f*pn)));}
 }
 static aaudio_data_callback_result_t cb(AAudioStream*,void*me,void*out,int32_t n){((Audio*)me)->render((float*)out,n);return AAUDIO_CALLBACK_RESULT_CONTINUE;}
 void start(){AAudioStreamBuilder*b;if(AAudio_createStreamBuilder(&b)!=AAUDIO_OK)return;
  AAudioStreamBuilder_setFormat(b,AAUDIO_FORMAT_PCM_FLOAT);AAudioStreamBuilder_setChannelCount(b,2);AAudioStreamBuilder_setSampleRate(b,48000);
  AAudioStreamBuilder_setDataCallback(b,cb,this);
  if(AAudioStreamBuilder_openStream(b,&st)==AAUDIO_OK)AAudioStream_requestStart(st);else st=nullptr;
  AAudioStreamBuilder_delete(b);}
 void stop(){if(st){AAudioStream_requestStop(st);AAudioStream_close(st);st=nullptr;}}
};
