#pragma once
#include <cstdio>
#include <cerrno>
#include <string>

struct Settings{
 bool casual=false,music=true,open=false;
 int selected=0;
 bool load(const char*dir){
  std::string path=std::string(dir)+"/settings.cfg";
  FILE*f=fopen(path.c_str(),"r");
  if(!f)return errno==ENOENT;
  int c,m;bool ok=fscanf(f,"%d %d",&c,&m)==2&&(c==0||c==1)&&(m==0||m==1);
  if(fclose(f)!=0)ok=false;
  if(ok){casual=c!=0;music=m!=0;}
  return ok;
 }
 bool save(const char*dir)const{
  std::string path=std::string(dir)+"/settings.cfg";
  FILE*f=fopen(path.c_str(),"w");
  if(!f)return false;
  bool ok=fprintf(f,"%d %d\n",casual?1:0,music?1:0)>0;
  if(fclose(f)!=0)ok=false;
  return ok;
 }
};
