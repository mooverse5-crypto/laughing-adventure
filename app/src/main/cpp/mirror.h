// 8D cube: 256 corners, 1024 edges, emitted as GL_LINES vertices (pos, uv, rgb)
#pragma once
#include <cmath>
#include <vector>
static void cube8D(std::vector<float>&out,float t,float size){
 float p[256][8];
 for(int i=0;i<256;i++){float*v=p[i];for(int k=0;k<8;k++)v[k]=(i>>k&1)?1.f:-1.f;
  for(int r=0;r<7;r++){int b=(r+3)%8;float a=t*(.13f+.05f*r),c=cosf(a),s=sinf(a),x=v[r],y=v[b];v[r]=x*c-y*s;v[b]=x*s+y*c;}
  for(int d=7;d>=3;d--){float f=4/(4-v[d]*.35f);for(int k=0;k<d;k++)v[k]*=f;}}
 out.clear();
 for(int i=0;i<256;i++)for(int k=0;k<8;k++)if(!(i>>k&1))for(int e:{i,i|1<<k})out.insert(out.end(),{p[e][0]*size,p[e][1]*size,p[e][2]*size,0,0,1,.1f+k*.1f,.5f+k*.06f});
}
