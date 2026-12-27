#include <android_native_app_glue.h>
#include <android/asset_manager.h>
#include <android/log.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <jni.h>
#define XR_USE_PLATFORM_ANDROID
#define XR_USE_GRAPHICS_API_OPENGL_ES
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include <vector>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <zlib.h>
#include <algorithm>
#include <GLES2/gl2ext.h>
#include <cstdio>
#include "illusion.h"
#include "audio.h"
#include "game.h"
#include "mirror.h"
#include "egg.h"
#include "shop.h"
#include "settings.h"
#include "locomotion.h"
#define CHECK(x) do{XrResult r_=(x);if(XR_FAILED(r_)){__android_log_print(ANDROID_LOG_ERROR,"manor","%s: %d",#x,(int)r_);abort();}}while(0)

struct M{float m[16];};
static M operator*(const M&a,const M&b){M r{};for(int c=0;c<4;c++)for(int w=0;w<4;w++)for(int k=0;k<4;k++)r.m[c*4+w]+=a.m[k*4+w]*b.m[c*4+k];return r;}
static M ident(){return {{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1}};}
static M tr(float x,float y,float z){M r=ident();r.m[12]=x;r.m[13]=y;r.m[14]=z;return r;}
static M rot(int ax,float a){M r=ident();int i=(ax+1)%3,j=(ax+2)%3;float c=cosf(a),s=sinf(a);r.m[i*4+i]=c;r.m[i*4+j]=s;r.m[j*4+i]=-s;r.m[j*4+j]=c;return r;}
static M view(XrQuaternionf q,float px,float py,float pz){
 float x=q.x,y=q.y,z=q.z,w=q.w;
 M v={{1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w),0, 2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w),0, 2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y),0, 0,0,0,1}};
 return v*tr(-px,-py,-pz);}
static M proj(XrFovf f){float l=tanf(f.angleLeft),r=tanf(f.angleRight),u=tanf(f.angleUp),d=tanf(f.angleDown),n=.05f,z=400;
 M p{};p.m[0]=2/(r-l);p.m[5]=2/(u-d);p.m[8]=(r+l)/(r-l);p.m[9]=(u+d)/(u-d);p.m[10]=-(z+n)/(z-n);p.m[11]=-1;p.m[14]=-2*z*n/(z-n);return p;}

struct V{float x,y,z;};
static V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
static V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static V operator*(V a,float k){return {a.x*k,a.y*k,a.z*k};}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static float len(V a){return sqrtf(dot(a,a));}
static V norm(V a){float l=len(a);return l>1e-5f?a*(1/l):V{0,1,0};}
static V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static V rotY(V v,float a){float c=cosf(a),s=sinf(a);return {c*v.x+s*v.z,v.y,-s*v.x+c*v.z};}
static M scl(float x,float y,float z){M r=ident();r.m[0]=x;r.m[5]=y;r.m[10]=z;return r;}
static M seg(V a,V b,float r){V d=b-a,y=norm(d),x=norm(cross(y,fabsf(y.y)<.9f?V{0,1,0}:V{1,0,0})),z=cross(x,y);
 return {{x.x*r,x.y*r,x.z*r,0, d.x,d.y,d.z,0, z.x*r,z.y*r,z.z*r,0, a.x,a.y,a.z,1}};}
struct Mesh{int tex,group,n;float p[10];const char*data;GLuint vao;};
struct Eye{XrSwapchain sc;int w,h;std::vector<XrSwapchainImageOpenGLESKHR> img;GLuint depth;};

static const char*VS=R"(#version 300 es
precision highp float;uniform mat4 vp,m;uniform vec3 eye;uniform float warp,gl,tm;
layout(location=0)in vec3 p;layout(location=1)in vec2 t;layout(location=2)in vec3 c;out vec2 uv;out vec3 col,wp;
void main(){vec3 C=vec3(-40,0,-35),w=(m*vec4(p,1.)).xyz,r=w-C;
 float n=(1.-smoothstep(6.,22.,length(r.xz)))*smoothstep(1.5,5.,length(w.xz-eye.xz));
 if(n>0.){float f=warp*n,a=sin(tm*.8)*1.1*f,u=sin(r.y*.8+r.x*.35),v=cos(r.z*.5+r.y*.45);
  r.x=r.x*cos(a)-u*3.*sin(a);r.z=r.z*cos(a*1.3)-v*3.*sin(a*1.3);
  float q=f*sin(tm*.6+r.y*.4)*.9;r.xz=mat2(cos(q),sin(q),-sin(q),cos(q))*r.xz;
  float g=gl*n;r+=g*.45*sin(dot(w,vec3(2.9,2.1,2.6))+tm*7.)*normalize(r+.01);
  r.x+=g*.9*step(.75,fract(sin(floor(w.y*3.)+floor(tm*9.))*437.5))*sin(tm*31.);w=C+r;}
 uv=t;col=c;wp=w;gl_Position=vp*vec4(w,1.);})";
static const char*FS=R"(#version 300 es
precision highp float;uniform sampler2D s;uniform vec3 eye,tint,sky;uniform float fog,flash,fade,lit,warp,gl,tm,dark,mt,assembly;uniform vec3 look;
in vec2 uv;in vec3 col,wp;out vec4 o;
float h(vec2 p){return fract(sin(dot(p,vec2(12.99,78.23)))*43758.5);}
float nz(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h(i),h(i+vec2(1,0)),f.x),mix(h(i+vec2(0,1)),h(i+1.),f.x),f.y);}
void main(){vec4 t=texture(s,uv);if(t.a<.5)discard;
 if(assembly>=0.){vec2 cell=floor(uv*9.);float id=mod(cell.y*9.+cell.x,79.);if(mod(id*37.,79.)>=assembly*79.)discard;}
 vec3 c=t.rgb*col*tint;
 if(lit>0.){vec3 n=normalize(cross(dFdx(wp),dFdy(wp)));c*=.55+1.1*max(dot(n,normalize(vec3(.4,.8,.3))),0.);
  if(n.y>.9&&wp.y<.05){c*=.4+.8*nz(wp.xz*1.7)+.6*nz(wp.xz*.23);c=c*vec3(1.9,.8,1.5)+vec3(.035,.004,.022);
   c=mix(c,vec3(.17,0,.015),smoothstep(.7,.73,.7*nz(wp.xz*.6)+.3*nz(wp.xz*2.6)));}
  else if(abs(n.y)<.3&&abs(wp.x)<12.&&abs(wp.z)<14.){float u=(wp.x+wp.z)*4.,q=abs(fract(u)-.5),l=3.2-2.4*h(vec2(floor(u),3.));c=mix(c,c.r*vec3(1.6,.7,1.2),.5);
   if(wp.y<3.3&&wp.y>l+q*q&&q<.3)c=vec3(.2,0,.02);}}
 if(mt>0.||lit>0.){vec3 n=normalize(cross(dFdx(wp),dFdy(wp))),v=normalize(eye-wp);if(dot(n,v)<0.)n=-n;
  float rim=pow(1.-max(dot(n,v),0.),3.),sp=max(dot(reflect(-normalize(vec3(.5,.7,.4)),n),v),0.);
  if(mt<.5)c+=rim*vec3(.025,.012,.05);
  else if(mt<1.5){c*=.72+.5*nz(wp.zy*vec2(2.,16.))+.2*step(.96,fract(wp.z*3.));c+=pow(sp,20.)*.3+rim*vec3(.03,.1,.4);}
  else if(mt<2.5){c*=.75+.45*nz(vec2(wp.x+wp.z,wp.y)*90.);c+=rim*c*1.5;}
  else if(mt<3.5){c*=.75+.4*nz((wp.xz+wp.y)*9.);c+=pow(sp,30.)*.6*nz(wp.xz*14.+wp.y*14.)+rim*vec3(.2,.08,.1);}
  else{c*=mix(.45,1.15,mod(floor(wp.x*2.5)+floor(wp.z*2.5),2.));c+=pow(sp,12.)*.08;}}
 float d=length(wp-eye);c*=mix(vec3(1),vec3(.26,.14,.22)+2.*smoothstep(.82,.97,dot((wp-eye)/d,look))*exp(-d*.05)+.6*exp(-d*1.1),dark);
 float near=1.-smoothstep(4.,22.,length(wp.xz-vec2(-40,-35)));
 c=mix(c,c.brg*1.5,near*gl*step(.55,nz(vec2(wp.y*2.+floor(tm*6.),0.))));
 c=mix(c,c*(1.+.8*sin(vec3(0,2.1,4.2)+wp.y+tm*1.5)),near*warp);
 c=mix(sky,c,exp(-pow(length(wp-eye)*fog,2.)));
 o=vec4(mix(mix(c,vec3(1),flash),vec3(0),fade),1.);})";

static bool running=false,quit=false;

void android_main(android_app*app){
 JNIEnv*env;app->activity->vm->AttachCurrentThread(&env,nullptr);
 PFN_xrInitializeLoaderKHR initLoader=nullptr;
 CHECK(xrGetInstanceProcAddr(XR_NULL_HANDLE,"xrInitializeLoaderKHR",(PFN_xrVoidFunction*)&initLoader));
 XrLoaderInitInfoAndroidKHR li{XR_TYPE_LOADER_INIT_INFO_ANDROID_KHR};li.applicationVM=app->activity->vm;li.applicationContext=app->activity->clazz;
 CHECK(initLoader((XrLoaderInitInfoBaseHeaderKHR*)&li));
 const char*ext[]={XR_KHR_ANDROID_CREATE_INSTANCE_EXTENSION_NAME,XR_KHR_OPENGL_ES_ENABLE_EXTENSION_NAME};
 XrInstanceCreateInfoAndroidKHR ai{XR_TYPE_INSTANCE_CREATE_INFO_ANDROID_KHR};ai.applicationVM=app->activity->vm;ai.applicationActivity=app->activity->clazz;
 XrInstanceCreateInfo ic{XR_TYPE_INSTANCE_CREATE_INFO};ic.next=&ai;ic.enabledExtensionCount=2;ic.enabledExtensionNames=ext;
 strcpy(ic.applicationInfo.applicationName,"Kawaii Manor");ic.applicationInfo.apiVersion=XR_API_VERSION_1_0;
 XrInstance inst;CHECK(xrCreateInstance(&ic,&inst));
 XrSystemGetInfo sg{XR_TYPE_SYSTEM_GET_INFO};sg.formFactor=XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;XrSystemId sys;CHECK(xrGetSystem(inst,&sg,&sys));
 PFN_xrGetOpenGLESGraphicsRequirementsKHR req=nullptr;
 CHECK(xrGetInstanceProcAddr(inst,"xrGetOpenGLESGraphicsRequirementsKHR",(PFN_xrVoidFunction*)&req));
 XrGraphicsRequirementsOpenGLESKHR gr{XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_ES_KHR};CHECK(req(inst,sys,&gr));

 EGLDisplay dpy=eglGetDisplay(EGL_DEFAULT_DISPLAY);eglInitialize(dpy,nullptr,nullptr);
 const EGLint ca[]={EGL_RENDERABLE_TYPE,0x40,EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_NONE};
 EGLConfig cfg;EGLint num;eglChooseConfig(dpy,ca,&cfg,1,&num);
 const EGLint xa[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE},pa[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE};
 EGLContext ctx=eglCreateContext(dpy,cfg,EGL_NO_CONTEXT,xa);EGLSurface surf=eglCreatePbufferSurface(dpy,cfg,pa);eglMakeCurrent(dpy,surf,surf,ctx);

 XrGraphicsBindingOpenGLESAndroidKHR gb{XR_TYPE_GRAPHICS_BINDING_OPENGL_ES_ANDROID_KHR};gb.display=dpy;gb.config=cfg;gb.context=ctx;
 XrSessionCreateInfo si{XR_TYPE_SESSION_CREATE_INFO};si.next=&gb;si.systemId=sys;XrSession ses;CHECK(xrCreateSession(inst,&si,&ses));
 XrReferenceSpaceCreateInfo rs{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};rs.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_LOCAL;rs.poseInReferenceSpace.orientation.w=1;
 XrSpace local;CHECK(xrCreateReferenceSpace(ses,&rs,&local));

 XrActionSetCreateInfo as{XR_TYPE_ACTION_SET_CREATE_INFO};strcpy(as.actionSetName,"play");strcpy(as.localizedActionSetName,"Play");
 XrActionSet set;CHECK(xrCreateActionSet(inst,&as,&set));
 XrPath hp[2],gp[2],prof;xrStringToPath(inst,"/user/hand/left",&hp[0]);xrStringToPath(inst,"/user/hand/right",&hp[1]);
 xrStringToPath(inst,"/user/hand/left/input/grip/pose",&gp[0]);xrStringToPath(inst,"/user/hand/right/input/grip/pose",&gp[1]);
 XrActionCreateInfo ac{XR_TYPE_ACTION_CREATE_INFO};strcpy(ac.actionName,"hand");strcpy(ac.localizedActionName,"Hand");ac.actionType=XR_ACTION_TYPE_POSE_INPUT;ac.countSubactionPaths=2;ac.subactionPaths=hp;
 XrAction act;CHECK(xrCreateAction(set,&ac,&act));
 auto mk=[&](const char*name,XrActionType type){XrActionCreateInfo c{XR_TYPE_ACTION_CREATE_INFO};strcpy(c.actionName,name);strcpy(c.localizedActionName,name);c.actionType=type;c.countSubactionPaths=2;c.subactionPaths=hp;XrAction a;CHECK(xrCreateAction(set,&c,&a));return a;};
 XrAction stickA=mk("stick",XR_ACTION_TYPE_VECTOR2F_INPUT),gripA=mk("squeeze",XR_ACTION_TYPE_FLOAT_INPUT),trigA=mk("trigger",XR_ACTION_TYPE_FLOAT_INPUT),buzzA=mk("buzz",XR_ACTION_TYPE_VIBRATION_OUTPUT),camA=mk("camera",XR_ACTION_TYPE_BOOLEAN_INPUT),settingsA=mk("settings",XR_ACTION_TYPE_BOOLEAN_INPUT);
 std::vector<XrActionSuggestedBinding> sb={{act,gp[0]},{act,gp[1]}};
 const char*in[4]={"input/thumbstick","input/squeeze/value","input/trigger/value","output/haptic"};XrAction ia[4]={stickA,gripA,trigA,buzzA};
 for(int a=0;a<4;a++)for(int h=0;h<2;h++){char b[80];snprintf(b,80,"/user/hand/%s/%s",h?"right":"left",in[a]);XrPath path;xrStringToPath(inst,b,&path);sb.push_back({ia[a],path});}
 {XrPath a,x,b,y;xrStringToPath(inst,"/user/hand/right/input/a/click",&a);xrStringToPath(inst,"/user/hand/left/input/x/click",&x);
  xrStringToPath(inst,"/user/hand/right/input/b/click",&b);xrStringToPath(inst,"/user/hand/left/input/y/click",&y);
  sb.push_back({camA,a});sb.push_back({camA,x});sb.push_back({settingsA,b});sb.push_back({settingsA,y});}
 xrStringToPath(inst,"/interaction_profiles/oculus/touch_controller",&prof);
 XrInteractionProfileSuggestedBinding ps{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};ps.interactionProfile=prof;ps.countSuggestedBindings=(uint32_t)sb.size();ps.suggestedBindings=sb.data();
 CHECK(xrSuggestInteractionProfileBindings(inst,&ps));
 XrSessionActionSetsAttachInfo at{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};at.countActionSets=1;at.actionSets=&set;CHECK(xrAttachSessionActionSets(ses,&at));
 XrSpace hs[2];for(int i=0;i<2;i++){XrActionSpaceCreateInfo s{XR_TYPE_ACTION_SPACE_CREATE_INFO};s.action=act;s.subactionPath=hp[i];s.poseInActionSpace.orientation.w=1;CHECK(xrCreateActionSpace(ses,&s,&hs[i]));}

 XrViewConfigurationView vc[2]={{XR_TYPE_VIEW_CONFIGURATION_VIEW},{XR_TYPE_VIEW_CONFIGURATION_VIEW}};uint32_t nv;
 CHECK(xrEnumerateViewConfigurationViews(inst,sys,XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,2,&nv,vc));
 Eye eye[2];
 auto rbms=(PFNGLRENDERBUFFERSTORAGEMULTISAMPLEEXTPROC)eglGetProcAddress("glRenderbufferStorageMultisampleEXT");
 auto fbms=(PFNGLFRAMEBUFFERTEXTURE2DMULTISAMPLEEXTPROC)eglGetProcAddress("glFramebufferTexture2DMultisampleEXT");
 bool msaa=rbms&&fbms;
 for(int i=0;i<2;i++){Eye&e=eye[i];e.w=vc[i].recommendedImageRectWidth;e.h=vc[i].recommendedImageRectHeight;
  XrSwapchainCreateInfo c{XR_TYPE_SWAPCHAIN_CREATE_INFO};c.usageFlags=XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT;c.format=GL_SRGB8_ALPHA8;c.sampleCount=c.faceCount=c.arraySize=c.mipCount=1;c.width=e.w;c.height=e.h;
  CHECK(xrCreateSwapchain(ses,&c,&e.sc));uint32_t n;CHECK(xrEnumerateSwapchainImages(e.sc,0,&n,nullptr));e.img.assign(n,{XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR});
  CHECK(xrEnumerateSwapchainImages(e.sc,n,&n,(XrSwapchainImageBaseHeader*)e.img.data()));
  glGenRenderbuffers(1,&e.depth);glBindRenderbuffer(GL_RENDERBUFFER,e.depth);if(msaa)rbms(GL_RENDERBUFFER,4,GL_DEPTH24_STENCIL8,e.w,e.h);else glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,e.w,e.h);}
 GLuint fbo,prog=glCreateProgram();glGenFramebuffers(1,&fbo);
 for(int i=0;i<2;i++){GLuint s=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);glShaderSource(s,1,i?&FS:&VS,nullptr);glCompileShader(s);GLint ok;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char log[1024];glGetShaderInfoLog(s,1024,nullptr,log);__android_log_print(ANDROID_LOG_ERROR,"manor","shader: %s",log);abort();}glAttachShader(prog,s);}
 glLinkProgram(prog);
 auto U=[&](const char*n){return glGetUniformLocation(prog,n);};
 GLint uvp=U("vp"),um=U("m"),ueye=U("eye"),utint=U("tint"),usky=U("sky"),uf=U("fog"),ufl=U("flash"),ufade=U("fade"),ulit=U("lit"),uw=U("warp"),ug=U("gl"),utm=U("tm"),udark=U("dark"),ulook=U("look"),umt=U("mt"),uassembly=U("assembly");

 // assets
 AAsset*asset=AAssetManager_open(app->activity->assetManager,"scene.z",AASSET_MODE_BUFFER);if(!asset)abort();
 const unsigned char*z=(const unsigned char*)AAsset_getBuffer(asset);uint32_t rawSize;memcpy(&rawSize,z,4);
 std::vector<unsigned char> raw(rawSize);uLongf got=rawSize;
 if(uncompress(raw.data(),&got,z+4,AAsset_getLength(asset)-4)!=Z_OK)abort();
 const char*p=(const char*)raw.data();
 auto rd=[&](void*d,size_t n){memcpy(d,p,n);p+=n;};
 int nt;rd(&nt,4);std::vector<GLuint> tex(nt);glGenTextures(nt,tex.data());
 for(int i=0;i<nt;i++){int w,h;rd(&w,4);rd(&h,4);glBindTexture(GL_TEXTURE_2D,tex[i]);
  glTexImage2D(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,p);p+=(size_t)w*h*4;
  glGenerateMipmap(GL_TEXTURE_2D);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_MIRRORED_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);}
 int nm;rd(&nm,4);std::vector<Mesh> ms(nm);
 for(auto&m:ms){rd(&m.tex,4);rd(&m.group,4);rd(&m.n,4);rd(m.p,40);m.data=p;m.vao=0;p+=(size_t)m.n*32;}
 int ntree;rd(&ntree,4);std::vector<V> trees(ntree);rd(trees.data(),ntree*12); // x, z, scale
 trees.erase(std::remove_if(trees.begin(),trees.end(),[](V v){return hypotf(v.x+9,v.y-28.5f)<7;}),trees.end()); // room for the shop
 int settingsTex=(int)tex.size();
 {AAsset*a=AAssetManager_open(app->activity->assetManager,"settings.z",AASSET_MODE_BUFFER);if(!a)abort();
  const unsigned char*d=(const unsigned char*)AAsset_getBuffer(a);uint32_t size;memcpy(&size,d,4);std::vector<unsigned char>b(size);uLongf n=size;
  if(uncompress(b.data(),&n,d+4,AAsset_getLength(a)-4)!=Z_OK)abort();AAsset_close(a);
  size_t o=0;int count;memcpy(&count,&b[o],4);o+=4;
  for(int i=0;i<count;i++){int w,h;memcpy(&w,&b[o],4);memcpy(&h,&b[o+4],4);o+=8;GLuint id;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
   glTexImage2D(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,&b[o]);glGenerateMipmap(GL_TEXTURE_2D);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);tex.push_back(id);o+=(size_t)w*h*4;}}
 Mesh*by[17]={};for(auto&m:ms)by[m.group]=&m;
 int uploaded=0;
 auto upload=[&](Mesh&m){GLuint b;glGenVertexArrays(1,&m.vao);glBindVertexArray(m.vao);glGenBuffers(1,&b);glBindBuffer(GL_ARRAY_BUFFER,b);
  glBufferData(GL_ARRAY_BUFFER,(size_t)m.n*32,m.data,GL_STATIC_DRAW);
  const int size[3]={3,2,3},off[3]={0,12,20};for(int a=0;a<3;a++){glEnableVertexAttribArray(a);glVertexAttribPointer(a,size[a],GL_FLOAT,GL_FALSE,32,(void*)(intptr_t)off[a]);}uploaded++;};
 auto isIntro=[](int g){return g==0||g==2||g==3;};
 for(auto&m:ms)if(isIntro(m.group)||m.group==5)upload(m);
 if(by[9]&&!by[9]->vao)upload(*by[9]);
 if(by[11]&&!by[11]->vao)upload(*by[11]);

 bool playing=false,handOk[2]={},had[2]={},focused=false,turned=false,fading=false;
 float t=0,prg=0,flash=0,fade=0,yaw=0;V rig={0,0,25},stickV={},armV={},prev[2]={},hand[2]={};XrTime last=0;
 Illusion ill;Game game;Settings settings;V hud={0,1.6f,23};
 if(!settings.load(app->activity->internalDataPath))__android_log_print(ANDROID_LOG_ERROR,"manor","could not load settings");
 bool inVoid=false,camOn=false;float seq=-1,voidT=0,spd=0;V camPos={};std::vector<float> lines;int frame=0;
 GLuint lv,lb,camTex,camFbo,camDepth;glGenVertexArrays(1,&lv);glGenBuffers(1,&lb);glBindVertexArray(lv);glBindBuffer(GL_ARRAY_BUFFER,lb);
 for(int a=0;a<3;a++){glEnableVertexAttribArray(a);glVertexAttribPointer(a,a==1?2:3,GL_FLOAT,GL_FALSE,32,(void*)(intptr_t)(a==0?0:a==1?12:20));}glBindVertexArray(0);
 glGenTextures(1,&camTex);glBindTexture(GL_TEXTURE_2D,camTex);glTexImage2D(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,512,288,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glGenRenderbuffers(1,&camDepth);glBindRenderbuffer(GL_RENDERBUFFER,camDepth);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,512,288);
 glGenFramebuffers(1,&camFbo);glBindFramebuffer(GL_FRAMEBUFFER,camFbo);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,camTex,0);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,camDepth);
 int camTextureIndex=(int)tex.size();tex.push_back(camTex);static Audio audio;audio.music=settings.music;audio.start();
 Egg egg;V eh[2]={},ehl={};V boom={};float boomT=9;int posterTex=(int)tex.size();
 {AAsset*a=AAssetManager_open(app->activity->assetManager,"poster.z",AASSET_MODE_BUFFER);if(!a)abort();
  std::vector<unsigned char> px(1024*1536*4);uLongf n=px.size();
  if(uncompress(px.data(),&n,(const Bytef*)AAsset_getBuffer(a),AAsset_getLength(a))!=Z_OK)abort();AAsset_close(a);
  GLuint id;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);glTexImage2D(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,1024,1536,0,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
  glGenerateMipmap(GL_TEXTURE_2D);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);tex.push_back(id);}
 Shop shop;shop.load(app->activity->internalDataPath);int ST=(int)tex.size();
 {AAsset*a=AAssetManager_open(app->activity->assetManager,"shop.z",AASSET_MODE_BUFFER);if(!a)abort();
  const unsigned char*d=(const unsigned char*)AAsset_getBuffer(a);uint32_t sz;memcpy(&sz,d,4);std::vector<unsigned char> b(sz);uLongf n=sz;
  if(uncompress(b.data(),&n,d+4,AAsset_getLength(a)-4)!=Z_OK)abort();AAsset_close(a);
  for(size_t o=0;o<sz;){int w,h;memcpy(&w,&b[o],4);memcpy(&h,&b[o+4],4);o+=8;GLuint id;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
   glTexImage2D(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,&b[o]);glGenerateMipmap(GL_TEXTURE_2D);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);tex.push_back(id);o+=(size_t)w*h*4;}}
 int loadingTex=(int)tex.size();
 {AAsset*a=AAssetManager_open(app->activity->assetManager,"loading.z",AASSET_MODE_BUFFER);if(!a)abort();
  const unsigned char*d=(const unsigned char*)AAsset_getBuffer(a);uint32_t rawSize;memcpy(&rawSize,d,4);
  std::vector<unsigned char>raw(rawSize);uLongf n=rawSize;
  if(uncompress(raw.data(),&n,d+4,AAsset_getLength(a)-4)!=Z_OK||n!=rawSize||rawSize<8){AAsset_close(a);abort();}
  AAsset_close(a);int w,h;memcpy(&w,raw.data(),4);memcpy(&h,raw.data()+4,4);
  if(w!=79||h!=79||rawSize!=8u+(size_t)w*h*4)abort();
  GLuint id;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);glTexImage2D(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,raw.data()+8);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);tex.push_back(id);}
 while(!app->destroyRequested){
  int ev;android_poll_source*src;
  while(ALooper_pollOnce(running?0:50,nullptr,&ev,(void**)&src)>=0){if(src)src->process(app,src);if(app->destroyRequested)break;}
  XrEventDataBuffer e{XR_TYPE_EVENT_DATA_BUFFER};
  while(xrPollEvent(inst,&e)==XR_SUCCESS){
   if(e.type==XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED){auto st=((XrEventDataSessionStateChanged*)&e)->state;focused=st==XR_SESSION_STATE_FOCUSED;if(!focused){audio.heat=0;audio.glitch=0;audio.dread=0;}
    if(st==XR_SESSION_STATE_READY){XrSessionBeginInfo b{XR_TYPE_SESSION_BEGIN_INFO};b.primaryViewConfigurationType=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;CHECK(xrBeginSession(ses,&b));running=true;}
    if(st==XR_SESSION_STATE_STOPPING){CHECK(xrEndSession(ses));running=false;}
    if((st==XR_SESSION_STATE_EXITING||st==XR_SESSION_STATE_LOSS_PENDING)&&!quit){quit=true;ANativeActivity_finish(app->activity);}}
   e={XR_TYPE_EVENT_DATA_BUFFER};}
  if(!running||app->destroyRequested)continue;
  XrFrameState fs{XR_TYPE_FRAME_STATE};CHECK(xrWaitFrame(ses,nullptr,&fs));CHECK(xrBeginFrame(ses,nullptr));
  XrCompositionLayerProjectionView pv[2]={{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW},{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}};
  bool drawn=false;
  if(fs.shouldRender){
   float dt=last?std::min((fs.predictedDisplayTime-last)*1e-9f,.05f):.013f;last=fs.predictedDisplayTime;if(dt<=0)dt=.001f;t+=dt;
   XrActiveActionSet aa{set,XR_NULL_PATH};XrActionsSyncInfo sy{XR_TYPE_ACTIONS_SYNC_INFO};sy.countActiveActionSets=1;sy.activeActionSets=&aa;xrSyncActions(ses,&sy);
   for(int i=0;i<2;i++){XrSpaceLocation l{XR_TYPE_SPACE_LOCATION};handOk[i]=XR_SUCCEEDED(xrLocateSpace(hs[i],local,fs.predictedDisplayTime,&l))&&(l.locationFlags&XR_SPACE_LOCATION_POSITION_VALID_BIT);
    if(handOk[i])hand[i]={l.pose.position.x,l.pose.position.y,l.pose.position.z};}
   XrViewLocateInfo vl{XR_TYPE_VIEW_LOCATE_INFO};vl.viewConfigurationType=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;vl.displayTime=fs.predictedDisplayTime;vl.space=local;
   XrViewState vs{XR_TYPE_VIEW_STATE};XrView views[2]={{XR_TYPE_VIEW},{XR_TYPE_VIEW}};CHECK(xrLocateViews(ses,&vl,&vs,2,&nv,views));
   XrVector3f a0=views[0].pose.position,a1=views[1].pose.position;V hl={(a0.x+a1.x)/2,(a0.y+a1.y)/2,(a0.z+a1.z)/2};
   XrQuaternionf q=views[0].pose.orientation;
   V look=norm(rotY({-2*(q.x*q.z+q.w*q.y),-2*(q.y*q.z-q.w*q.x),-(1-2*(q.x*q.x+q.y*q.y))},yaw));
   V fwd=norm(rotY({-2*(q.x*q.z+q.w*q.y),0,-(1-2*(q.x*q.x+q.y*q.y))},yaw)),right={-fwd.z,0,fwd.x};
   const V up={0,1.65f,0};
   if(!playing){
    for(auto&m:ms)if(!m.vao){upload(m);break;}
    float want=std::min((float)uploaded/nm,t/6);prg=std::min(want,prg+dt/3);
    if(prg>=1){playing=true;flash=1;}
   }else{
    flash=std::max(0.f,flash-dt/1.2f);
    XrVector2f stick[2]={};float grip[2]={},trig[2]={};bool settingsPressed=false;
    for(int i=0;i<2;i++){XrActionStateGetInfo gi{XR_TYPE_ACTION_STATE_GET_INFO};gi.subactionPath=hp[i];
     XrActionStateVector2f v{XR_TYPE_ACTION_STATE_VECTOR2F};gi.action=stickA;if(XR_SUCCEEDED(xrGetActionStateVector2f(ses,&gi,&v))&&v.isActive)stick[i]=v.currentState;
     XrActionStateFloat f{XR_TYPE_ACTION_STATE_FLOAT};gi.action=gripA;if(XR_SUCCEEDED(xrGetActionStateFloat(ses,&gi,&f))&&f.isActive)grip[i]=f.currentState;
     gi.action=trigA;f={XR_TYPE_ACTION_STATE_FLOAT};if(XR_SUCCEEDED(xrGetActionStateFloat(ses,&gi,&f))&&f.isActive)trig[i]=f.currentState;
     gi.action=settingsA;XrActionStateBoolean button{XR_TYPE_ACTION_STATE_BOOLEAN};
     if(XR_SUCCEEDED(xrGetActionStateBoolean(ses,&gi,&button))&&button.isActive&&button.currentState&&button.changedSinceLastSync)settingsPressed=true;}
    if(settingsPressed){settings.open=!settings.open;turned=false;}
    static bool menuAxis=false,menuTrigger=false;
    if(settings.open){
     if(!menuAxis&&fabsf(stick[0].y)>.65f){settings.selected=1-settings.selected;menuAxis=true;}
     if(fabsf(stick[0].y)<.3f)menuAxis=false;
     bool pressed=trig[0]>.7f||trig[1]>.7f;
     if(pressed&&!menuTrigger){if(settings.selected==0)settings.casual=!settings.casual;else settings.music=!settings.music;
      if(!settings.save(app->activity->internalDataPath))__android_log_print(ANDROID_LOG_ERROR,"manor","could not save settings");}
     menuTrigger=pressed;
    }else menuTrigger=false;
    audio.music=focused&&settings.music;
    // right stick: 45 degree snap turn around your head
    if(!turned&&fabsf(stick[1].x)>.7f){V a=rotY(hl,yaw);yaw+=stick[1].x>0?-.7853982f:.7853982f;V b=rotY(hl,yaw);rig.x+=a.x-b.x;rig.z+=a.z-b.z;turned=true;}
    if(fabsf(stick[1].x)<.3f)turned=false;
    // left stick: walk (6 m/s), hold left trigger to sprint (12 m/s)
    float sx=settings.open?0:stick[0].x,sy=settings.open?0:stick[0].y;if(hypotf(sx,sy)<.15f)sx=sy=0;
    V target=(fwd*sy+right*sx)*(trig[0]>.5f?12.f:6.f);stickV=stickV+(target-stickV)*std::min(1.f,dt*12);
    // Gorilla Tag style: arm swings always push you; grip amplifies + enables climb
    V pull={};float climbY=0;int n=0;
    for(int i=0;i<2;i++){
     if(handOk[i]&&had[i]){
      V d=hand[i]-prev[i];
      float mult=Locomotion::swingMultiplier(hand[i].y,hl.y,grip[i]>.45f);
      pull=pull-rotY(d,yaw)*mult;
      // climb: gripping with hand raised pulls body upward
      if(Locomotion::canClimb(hand[i].y,hl.y,grip[i]>.5f))climbY+=-d.y*4.2f;
      n++;
     }
     had[i]=handOk[i];prev[i]=hand[i];}
    pull.y=0;V want=n?pull*(2.8f/(n*dt)):V{};
    if(Locomotion::swingActive(len(want))){armV=armV+(want-armV)*std::min(1.f,dt*16);if(len(armV)>14)armV=norm(armV)*14;}else armV=armV*expf(-2.6f*dt);
    // small vertical from climb / upward swings
    if(climbY>0.4f)armV.y+=std::min(climbY,6.f);
    armV.y*=expf(-4.f*dt); // damp vertical so you don't float forever
    if(settings.open)stickV=armV=V{};else rig=rig+(stickV+armV)*dt;
    if(rig.y<0){rig.y=0;armV.y=0;} // keep origin on ground plane

    // solid tree trunks and map edge
    V off=rotY(hl,yaw);
    auto solid=[&](float x,float z){float dx=rig.x+off.x-x,dz=rig.z+off.z-z,d=hypotf(dx,dz);if(d<.8f&&d>.001f){rig.x+=dx*(.8f-d)/d;rig.z+=dz*(.8f-d)/d;}};
    for(auto&tree:trees)solid(tree.x,tree.y);
    solid(ill.X,ill.Z);
    rig.x=std::min(110.f,std::max(-110.f,rig.x));if(rig.z<300)rig.z=std::min(110.f,std::max(-110.f,rig.z));
    // the door is now a shortcut near the hidden tree (it no longer closes the game)
    if(!fading&&game.bows<5&&hypotf(rig.x+off.x-6,rig.z+off.z-17)<1.1f)fading=true;
    if(fading){fade+=dt*2;if(fade>=1){fade=1;fading=false;yaw=0;rig={ill.X-hl.x,0,ill.Z+22-hl.z};stickV=armV=V{};}}
    else fade=std::max(0.f,fade-dt*1.5f);
    V me=rig+up+rotY(hl,yaw);
    int ev=inVoid||egg.in||settings.open?0:game.update(me.x,me.y,me.z,look.x,look.y,look.z,(trig[0]>.7f||trig[1]>.7f)&&!(!egg.in&&hypotf(me.x-Shop::X,me.z-28.5f)<4.5f),hypotf(me.x-6,me.z-17)<1.5f,dt,settings.casual);
    auto buzz=[&](float amp,float sec){for(int i=0;i<2;i++){XrHapticVibration v{XR_TYPE_HAPTIC_VIBRATION};v.duration=(XrDuration)(sec*1e9);v.frequency=XR_FREQUENCY_UNSPECIFIED;v.amplitude=amp;
     XrHapticActionInfo hi{XR_TYPE_HAPTIC_ACTION_INFO};hi.action=buzzA;hi.subactionPath=hp[i];xrApplyHapticFeedback(ses,&hi,(XrHapticBaseHeader*)&v);}};
    if(ev&9){audio.chime=true;buzz(.5f,.15f);}
    if(ev&2){audio.scare=true;buzz(1,1.6f);}
    if(ev&4){rig={-hl.x,0,25-hl.z};yaw=0;stickV=armV=V{};}
    audio.beat=focused&&!settings.open&&!settings.casual&&game.state==Game::PLAY&&game.timer>8?std::max(0.f,1-game.dist/22):0.f;
    if(inVoid)audio.beat=.35f;
    // egg anomaly: green door right of the start. Hold both grips + both triggers 2s to leave.
    if(!egg.in&&!inVoid&&seq<0&&hypotf(me.x-Egg::DX,me.z-Egg::DZ)<1.2f){egg.enter();rig={-hl.x,0,Egg::Z-hl.z};yaw=0;stickV=armV=V{};flash=1;ehl=hl;}
    else if(egg.in){
     bool busy=false;for(int i=0;i<2;i++){if(handOk[i]&&len(hand[i]-eh[i])>.9f*dt)busy=true;}
     bool moving=len(stickV+armV)>1||hypotf(hl.x-ehl.x,hl.z-ehl.z)>.35f*dt;
     V at=rig+rotY(hl,yaw);int e=egg.update(fwd.x,fwd.z,at.x,at.z,moving,busy,dt);
     if(e&1){audio.scare=true;buzz(.6f,.4f);}
     if(e&2){audio.smash=true;flash=.7f;buzz(1,.8f);}
     audio.beat=egg.calm?0:.2f+.8f*egg.squeeze;
     egg.leave=grip[0]>.7f&&grip[1]>.7f&&trig[0]>.7f&&trig[1]>.7f?egg.leave+dt:0;
     if(egg.leave>2){egg.in=egg.drama=egg.calm=egg.live=false;rig={-hl.x,0,25-hl.z};yaw=0;stickV=armV=V{};flash=1;}
    }
    for(int i=0;i<2;i++)eh[i]=hand[i];ehl=hl;
    audio.dread=focused&&egg.in&&egg.drama?1.f:0.f;
    // tokens: bows, escaping, surviving 30s, and finding new maps
    if(ev&1)shop.earn(10);
    if(ev&8)shop.earn(100);
    if(game.state==Game::PLAY&&!inVoid&&!egg.in&&(shop.survive+=dt)>30){shop.survive=0;shop.earn(5);}
    if((egg.in&&shop.discover(0))|(inVoid&&shop.discover(1))|(ill.found&&shop.discover(2)))audio.chime=true;
    bool held=false;
    for(int i=0;i<2;i++)if(handOk[i]&&!inVoid&&!egg.in){V h=rig+up+rotY(hand[i],yaw);bool g=grip[i]>.6f;
     int r=shop.touch(i,h.x,h.y,h.z,g);if(r==1){audio.chime=true;buzz(.5f,.15f);boom=h;boomT=0;}if(r==2)buzz(1,.5f);
     if(g&&h.y<2.7f&&hypotf(h.x-Shop::GX,h.z-Shop::GZ)<.95f)held=true;}
    if(held&&!shop.held){audio.squeak=true;buzz(.4f,.1f);}
    shop.held=held;shop.squish=held?std::min(1.f,shop.squish+dt*6):shop.squish*expf(-4*dt);shop.show-=dt;boomT+=dt;
    V body_=rig+rotY(hl,yaw);
    if(shop.hop(inVoid||egg.in?99.f:hypotf(body_.x-Shop::GX,body_.z-Shop::GZ),rig.y,dt)){shop.squish=1;audio.squeak=true;buzz(.6f,.15f);boom={Shop::GX,.2f,Shop::GZ};boomT=0;}
    XrActionStateGetInfo ci{XR_TYPE_ACTION_STATE_GET_INFO};ci.action=camA;XrActionStateBoolean cb{XR_TYPE_ACTION_STATE_BOOLEAN};
    if(XR_SUCCEEDED(xrGetActionStateBoolean(ses,&ci,&cb))&&cb.isActive&&cb.changedSinceLastSync&&cb.currentState){camOn=!camOn;camPos=me+fwd*1.8f+V{0,-.15f,0};}
    spd=len(stickV+armV);
    // the mirror: step close, it shatters, your view zooms while your reflection pulls away, then the void
    if(!inVoid){float md=hypotf(me.x+7,me.z-19);
     if(seq<0&&md<2.2f&&me.z>19){seq=0;audio.smash=true;buzz(.8f,.5f);}
     if(seq>=0){seq+=dt;if(md>4.5f)seq=-1;else if(seq>3){inVoid=true;voidT=0;seq=-1;rig={-hl.x,0,600-hl.z};yaw=0;stickV=armV=V{};flash=1;}}
    }else{voidT+=dt;if(voidT>40||(me.z<593.3f&&fabsf(me.x)<1.2f)){inVoid=false;rig={-hl.x,0,23-hl.z};yaw=0;flash=1;stickV=armV=V{};}}
   }
   V base=playing?rig+up:up;float turn=playing?yaw:0;
   V head=base+rotY(hl,turn);
   if(playing){ill.update(head.x,head.z,dt,t);
    audio.heat=focused?ill.heat:0;audio.glitch=focused?(seq>=0?1:ill.glitch):0;
    audio.pan=dot(right,norm(V{ill.X-head.x,0,ill.Z-head.z}));}
   if(vs.viewStateFlags&XR_VIEW_STATE_ORIENTATION_VALID_BIT){drawn=true;
    hud=hud+(head+fwd*2-hud)*std::min(1.f,dt*4);
    cube8D(lines,t*.8f,.25f);glBindBuffer(GL_ARRAY_BUFFER,lb);glBufferData(GL_ARRAY_BUFFER,lines.size()*4,lines.data(),GL_STREAM_DRAW);
    int first=camOn&&(++frame&1)?-1:0;
    for(int i=first;i<2;i++){bool rec=i<0;Eye&ey=eye[rec?0:i];uint32_t idx=0;
     if(!rec){CHECK(xrAcquireSwapchainImage(ey.sc,nullptr,&idx));XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};wi.timeout=XR_INFINITE_DURATION;CHECK(xrWaitSwapchainImage(ey.sc,&wi));}
     glBindFramebuffer(GL_FRAMEBUFFER,rec?camFbo:fbo);
     if(!rec){if(msaa)fbms(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,ey.img[idx].image,0,4);else glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,ey.img[idx].image,0);
     glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,ey.depth);}
     glViewport(0,0,rec?512:ey.w,rec?288:ey.h);glEnable(GL_DEPTH_TEST);
     V sky=egg.in?V{.05f+(egg.drama?.03f+.03f*sinf(t*8):0.f),.004f,.012f}:inVoid?V{.05f,.035f,.09f}:playing?V{.11f+.01f*game.bows,.022f,.085f}:V{.041f,.018f,.058f};
     glClearColor(sky.x+flash-fade,sky.y+flash-fade,sky.z+flash-fade,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
     V cam;M vp;
     if(rec){cam=camPos;V d=head+V{0,-.35f,0}-camPos;XrFovf cf{-.775f,.775f,.503f,-.503f};
      vp=proj(cf)*rot(0,-atan2f(d.y,hypotf(d.x,d.z)))*rot(1,-atan2f(-d.x,-d.z))*tr(-camPos.x,-camPos.y,-camPos.z);}
     else{XrVector3f ep=views[i].pose.position;cam=base+rotY({ep.x,ep.y,ep.z},turn);
      float zm=seq>0?1+.7f*std::min(1.f,seq/2.5f):1;XrFovf f=views[i].fov;
      for(float*a:{&f.angleLeft,&f.angleRight,&f.angleUp,&f.angleDown})*a=atanf(tanf(*a)/zm);
      vp=proj(f)*view(views[i].pose.orientation,ep.x,ep.y,ep.z)*rot(1,-turn)*tr(-base.x,-base.y,-base.z);}
     glUseProgram(prog);glUniformMatrix4fv(uvp,1,GL_FALSE,vp.m);glUniform3f(ueye,cam.x,cam.y,cam.z);glUniform3f(usky,sky.x,sky.y,sky.z);glUniform1f(uassembly,-1.f);
     float dk=playing&&!inVoid&&!egg.in&&!rec?1:0;glUniform1f(uf,playing?(inVoid||egg.in?.02f:.03f):0);glUniform1f(udark,dk);glUniform3f(ulook,look.x,look.y,look.z);glUniform1f(ufl,flash);glUniform1f(ufade,fade);
     glUniform1f(uw,playing?ill.warp:0);glUniform1f(ug,playing?ill.glitch:0);glUniform1f(utm,ill.fxTime);
     M pre=ident();auto draw=[&](Mesh&m,const M&model,float lit,V tint,int tx=-1){if(!m.vao)return;glBindTexture(GL_TEXTURE_2D,tex[tx<0?m.tex:tx]);glBindVertexArray(m.vao);
      glUniformMatrix4fv(um,1,GL_FALSE,(pre*model).m);glUniform1f(ulit,lit);glUniform3f(utint,tint.x,tint.y,tint.z);glDrawArrays(GL_TRIANGLES,0,m.n);};
     const V white={1,1,1};
     auto mat=[&](float v){glUniform1f(umt,v);};
     float bodyYaw=atan2f(-fwd.x,-fwd.z);
     // your animated chimp: breathes, hops and leans as you move
     auto chimp=[&](V at,float a){float br=1+.03f*sinf(t*2.5f),bob=fabsf(sinf(t*8))*.06f*std::min(1.f,spd/3);
      for(auto&m:ms)if(m.group==14)draw(m,tr(at.x,at.y+bob,at.z)*rot(1,a)*rot(0,-std::min(.25f,spd*.03f))*scl(1,br,1),1,white);};
      int P=nt-10;bool hunting=game.state==Game::PLAY&&!settings.casual&&!settings.open&&!inVoid&&!egg.in;
      auto face=[&](V at){return atan2f(cam.x-at.x,cam.z-at.z);};
      auto number=[&](int n,V at,float h,float a){char s[8];int l=snprintf(s,8,"%d",n);for(int i=0;i<l;i++){V p=at+V{cosf(a),0,-sinf(a)}*((i-(l-1)*.5f)*h*.65f);
       draw(*by[9],tr(p.x,p.y,p.z)*rot(1,a)*scl(h*.67f,h,1),0,{1,1,1},ST+8+s[i]-'0');}};
      V her={game.x,-.05f,game.z};
     for(auto&m:ms){
      if(m.group==5||m.group>=8||isIntro(m.group)==playing)continue;
      if(m.group==2){float k=std::min(1.f,std::max(0.f,(prg-m.p[9])/.65f));k=k*k*(3-2*k);float q=1-k;
       draw(m,tr(m.p[3]+(m.p[0]-m.p[3])*k,m.p[4]+(m.p[1]-m.p[4])*k+sinf(t*3+m.p[9]*20)*.04f*q,m.p[5]+(m.p[2]-m.p[5])*k)*rot(0,m.p[6]*q)*rot(1,m.p[7]*q)*rot(2,m.p[8]*q),0,white);}
      else if(m.group==3)draw(m,tr(-.6f,.86f,-1.995f)*scl(std::max(prg,.001f),1,1),0,white);
      else if(m.group==6)draw(m,tr(0,sinf(t*.2f)*.4f,0),0,white);
      else draw(m,ident(),playing?1:0,white);
     }
     if(!playing){V at=head+fwd*2.3f;float a=atan2f(cam.x-at.x,cam.z-at.z);
      glUniform1f(uassembly,prg);draw(*by[9],tr(at.x,at.y,at.z)*rot(1,a)*scl(1.55f,1.55f,1),0,white,loadingTex);glUniform1f(uassembly,-1.f);
      for(int edge=-1;edge<=1;edge+=2){V x=at+V{cosf(a)*edge*1.62f,0,-sinf(a)*edge*1.62f};
       draw(*by[11],seg(x+V{0,-1.62f,0},x+V{0,1.62f,0},.025f),0,{1,.22f,.58f});}
      for(int edge=-1;edge<=1;edge+=2){V x=at+V{0,edge*1.62f,0};
       draw(*by[11],seg(x+V{-cosf(a)*1.62f,0,sinf(a)*1.62f},x+V{cosf(a)*1.62f,0,-sinf(a)*1.62f},.025f),0,{1,.22f,.58f});}
     }
     if(playing){
      auto photo=[&](float x,float z,float h){draw(*by[9],tr(x,-.2f,z)*rot(1,atan2f(cam.x-x,cam.z-z))*scl(h*.75f,h,1),0,white);};
      for(auto&tree:trees){
       if(hypotf(tree.x-cam.x,tree.y-cam.z)>100)continue;
       if(ill.reveal>.01f&&hypotf(tree.x-ill.X,tree.y-ill.Z)<22)photo(tree.x,tree.y,5.5f*tree.z*ill.reveal);
       else draw(*by[8],tr(tree.x,-.2f,tree.y)*rot(1,tree.x)*scl(tree.z,tree.z,tree.z),1,white);}
      if(ill.reveal>.01f)photo(ill.X,ill.Z,4.5f*ill.reveal);
      else{float k=1+.35f*sinf(t*2);draw(*by[8],tr(ill.X,-.2f,ill.Z)*scl(1.5f,1.5f,1.5f),1,{1+k,.8f,1+k});}
      draw(*by[10],tr(6,0,17),1,white);
      const V red={1,.3f,0},pinkT={1,1,10},blueT={.02f,1,20};
      auto knife=[&](V p,V d,V s){V nr=cross(s,d),q=p+d*.17f;draw(*by[11],seg(p-d*.07f,p+d*.07f,.025f),0,{.15f,1,.1f});
       M bl={{s.x*.3f,s.y*.3f,s.z*.3f,0, d.x*1.2f,d.y*1.2f,d.z*1.2f,0, nr.x,nr.y,nr.z,0, q.x,q.y,q.z,1}};draw(*by[16],bl,0,{1.3f,1.2f,1});};
      auto worn=[&]{int w=shop.s.wear;V chest=head-fwd*.24f+V{0,-.38f,0};float a=atan2f(fwd.x,fwd.z);
       mat(2);if(w&(1<<Shop::SHIRT)){draw(*by[11],seg(chest+V{0,.02f,0},chest+V{0,-.36f,0},.155f),1,red);
        for(float k:{-1.f,1.f}){V sh=head+right*(.2f*k)+V{0,-.25f,0}-fwd*.1f;draw(*by[11],seg(sh,sh+right*(.07f*k)+V{0,-.1f,0},.075f),1,red);}}
       if(w&(1<<Shop::TAG)){V p=chest+fwd*.17f+V{0,-.12f,0};draw(*by[9],tr(p.x,p.y,p.z)*rot(1,a)*scl(.16f,.1f,1),0,{1,1,1},ST+6);}
       if((w&3)&&(rec||pre.m[10]<0)){V p=head+fwd*.05f+V{0,.25f,0};draw(*by[13],tr(p.x,p.y,p.z)*rot(1,a)*scl(.3f,.3f,.3f),0,(w&1)?pinkT:blueT);}
       mat(3);if((w&(1<<Shop::KNIFE))&&handOk[1]){V d=norm(fwd*.6f+V{0,1,0});knife(base+rotY(hand[1],turn),d,norm(cross(d,right)));}mat(0);};
      // rigged arms (two-bone IK) and a body that sits behind your view
      auto body=[&]{for(int h=0;h<2;h++){if(!handOk[h])continue;
       V hd=base+rotY(hand[h],turn),sh=head+right*(h?.2f:-.2f)+V{0,-.25f,0}-fwd*.1f,d=hd-sh,dn=norm(d);
       float l=len(d),bone=std::max(.34f,l*.51f);
       V pole=right*(h?.6f:-.6f)+V{0,-1,0}-fwd*.4f;pole=norm(pole-dn*dot(pole,dn));
       V el=sh+d*.5f+pole*sqrtf(std::max(0.f,bone*bone-l*l/4));
       draw(*by[11],seg(sh,el,.05f),1,white);draw(*by[11],seg(el,hd,.04f),1,white);
       draw(*by[5],tr(hd.x,hd.y,hd.z)*scl(1.3f,1.3f,1.3f),1,white);}
      V chest=head-fwd*.24f+V{0,-.38f,0};draw(*by[11],seg(chest,chest+V{0,-.35f,0},.13f),1,white);worn();};body();
      if(rec)chimp(head+V{0,.17f,0},bodyYaw);
      if(hunting)draw(*by[9],tr(her.x,her.y,her.z)*rot(1,face(her))*scl(2.25f,3,1),0,white,P-1);
      auto cube=[&](const M&m){glBindTexture(GL_TEXTURE_2D,tex[0]);glBindVertexArray(lv);glLineWidth(3);glUniformMatrix4fv(um,1,GL_FALSE,m.m);
       glUniform1f(ulit,0);glUniform3f(utint,1,1,1);glDrawArrays(GL_LINES,0,(int)lines.size()/8);};
      auto frameAt=[&](float x,float z){V a={x-1.25f,0,z},b={x-1.25f,3.25f,z},c={x+1.25f,3.25f,z},d={x+1.25f,0,z};
       draw(*by[11],seg(a,b,.07f),0,white);draw(*by[11],seg(b,c,.07f),0,white);draw(*by[11],seg(c,d,.07f),0,white);};
      float md=hypotf(head.x+7,head.z-19);
      if(!inVoid&&md<30){
       M glass=tr(-7,0,19)*scl(2.4f,3.2f,1);V silver={.07f,.08f,.13f};
       if(cam.z>19){ // stencil window: a reflected you, and her standing behind you
        glEnable(GL_STENCIL_TEST);glStencilFunc(GL_ALWAYS,1,255);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);draw(*by[9],glass,0,silver,0);
        glStencilFunc(GL_EQUAL,1,255);glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);glDepthFunc(GL_ALWAYS);glDepthRangef(1,1);draw(*by[9],glass,0,silver,0);glDepthRangef(0,1);glDepthFunc(GL_LESS);
        glUniform1f(udark,0);pre=tr(0,0,38-(seq>0?seq*2.5f:0))*scl(1,1,-1);
        chimp(head+V{0,.17f,0},bodyYaw);body();
        if(md<4.5f){V g=head-fwd*1.1f;draw(*by[9],tr(g.x,0,g.z)*rot(1,atan2f(cam.x-g.x,38-cam.z-g.z))*scl(1.5f,2,1),0,white,P-1);}
        pre=ident();glDisable(GL_STENCIL_TEST);glUniform1f(udark,dk);
       }else draw(*by[9],glass,0,silver,0);
       frameAt(-7,19);glUniform1f(udark,0);
       float crack=seq>=0?1:std::min(1.f,std::max(0.f,(4.5f-md)/2));
       if(crack>0)for(int k=0;k<11;k++){float a=k*.57f,l=(.55f+.3f*(k%3))*crack;V c={-7,1.7f,19.03f},m=c+V{cosf(a)*l*.5f,sinf(a+.25f)*l*.5f,0};
        draw(*by[12],seg(c,m,.008f),0,white);draw(*by[12],seg(m,c+V{cosf(a)*l,sinf(a)*l,0},.005f),0,white);}
       if(seq>=0)for(int k=0;k<36;k++){float x=(k%6)*.4f-1,y=.25f+(k/6)*.5f;
        draw(*by[16],tr(-7+x*(1+seq*.6f),y+(y-1.7f)*seq*.6f-seq*seq*.2f,19.05f+seq*(.2f+.12f*(k%4)))*rot(0,seq*(1+k%3))*rot(1,seq*(k%5)),0,white);}
       if(md<8)cube(tr(-7,1.7f,18.2f));
      }
      if(!egg.in&&!inVoid){glUniform1f(udark,0);const float Q=1.5708f;V bt={.1f,2.5f,1.8f};
       auto wall=[&](float x,float y,float z,float w,float h,V c,int id){draw(*by[9],tr(x,y,z)*rot(1,Q)*scl(w,h,1),0,c,id);};
       mat(1);wall(-10,0,28.5f,7,3.2f,{.02f,.06f,.35f},0);wall(Shop::X-.1f,0,27.4f,3.8f,.8f,{.04f,.15f,.8f},0);
       for(float z:{25.f,32.f}){draw(*by[11],seg({-10,0,z},{-10,3.3f,z},.14f),0,bt);draw(*by[11],seg({-8,0,z},{-8,3.3f,z},.14f),0,bt);draw(*by[11],seg({-10,3.3f,z},{-8,3.3f,z},.12f),0,bt);}
       draw(*by[11],seg({-8,3.3f,25},{-8,3.3f,32},.16f),0,bt);draw(*by[11],seg({Shop::X,.82f,25.5f},{Shop::X,.82f,29.3f},.09f),0,bt);
       mat(0);wall(-9.95f,2.05f,28.5f,3.6f,.9f,{1,1,1},ST+7);number(shop.s.tokens,{-9.9f,1.65f,28.5f},.35f,Q);
       for(int k=0;k<Shop::N;k++){float z=Shop::itemZ(k);V p={Shop::X,Shop::IY,z};
        wall(Shop::X,.35f,z,.66f,.33f,{1,1,1},ST+1+k);
        mat(k==Shop::KNIFE?3:k==Shop::TAG?0:2);if(k<2)draw(*by[13],tr(p.x,p.y+.05f,z)*rot(1,Q)*scl(.45f,.45f,.45f),0,k?blueT:pinkT);
        if(k==Shop::TAG)wall(p.x,p.y-.14f,z,.45f,.28f,{1,1,1},ST+6);
        if(k==Shop::SHIRT){draw(*by[11],seg(p+V{0,-.2f,0},p+V{0,.18f,0},.15f),1,red);for(float e:{-1.f,1.f})draw(*by[11],seg(p+V{0,.13f,e*.1f},p+V{0,0,e*.28f},.06f),1,red);}
        if(k==Shop::KNIFE)knife(p+V{0,-.05f,0},{0,1,0},{0,0,1});
        mat(0);if(shop.s.own>>k&1)draw(*by[11],seg({p.x,.74f,z-.12f},{p.x,.74f,z+.12f},.035f),0,(shop.s.wear>>k&1)?V{.1f,10,.4f}:V{1,9,1.6f});}
       float q=shop.squish*(shop.held?1:cosf(t*16));V g={Shop::GX,0,Shop::GZ};
       draw(*by[9],tr(g.x,0,g.z)*rot(1,face(g))*scl(1.9f*(1+.35f*q),2.55f*(1-.25f*q),1),0,{1,1,1},ST);
       auto flat=[&](float x,float y,float z,float w,float d,float a,int id){draw(*by[9],tr(x,y,z)*rot(1,a)*rot(0,-Q)*scl(w,d,1),0,{1,1,1},id);};
       // tiled floor, counter top, then blood
       mat(4);flat(-8,.052f,28.5f,7.4f,2.2f,Q,0);
       mat(1);draw(*by[9],tr(-8.3f,.83f,27.4f)*rot(1,Q)*rot(0,-Q)*scl(3.8f,.35f,1),0,{.05f,.2f,.9f},0);
       mat(3);flat(-8.3f,.836f,26.3f,.7f,.34f,Q,ST+18);flat(-8.3f,.838f,28.4f,.5f,.34f,Q,ST+18);
       wall(-8.485f,.18f,26.4f,1.3f,.66f,{1,1,1},ST+19);wall(-8.484f,.32f,28.6f,1,.52f,{1,1,1},ST+19);
       glUniform1f(udark,.35f);
       for(int k=0;k<14;k++){float x=-8.1f+2.6f*(k%5)/4+sinf(k*7.f)*.3f,z=24.8f+fmodf(k*2.23f,7.5f),w=.5f+(k%4)*.3f;flat(x,.066f+k*.0006f,z,w,w,k*2.1f,ST+18);}
       for(int k=0;k<6;k++)flat(-6.6f+k*1.05f,.058f,27.6f-k*.45f,.45f-k*.04f,.45f-k*.04f,k*1.7f,ST+18); // trail to the start
       mat(0);glUniform1f(udark,0);
       for(int k=0;k<6;k++){float p=fmodf(t*.6f+k*.37f,1);draw(*by[5],tr(-8.29f,.8f-.73f*p*p,25.8f+k*.64f)*scl(.25f,.5f,.25f),0,{1.6f,0,0});}
       // neon frame, rising sparkles, buy/bounce bursts, drifting motes
       {float k=1+.6f*sinf(t*4);V n={k*.6f,k*.4f,k*1.6f},a={-9.9f,2,26.6f},b={-9.9f,3,26.6f},c={-9.9f,3,30.4f},d={-9.9f,2,30.4f};
        draw(*by[12],seg(a,b,.03f),0,n);draw(*by[12],seg(b,c,.03f),0,n);draw(*by[12],seg(c,d,.03f),0,n);draw(*by[12],seg(d,a,.03f),0,n);
        draw(*by[12],seg({-7.82f,3.3f,25},{-7.82f,3.3f,32},.025f),0,n);}
       for(int k=0;k<36;k++){V p={-9.6f+(k%5)*.4f,fmodf(t*.35f+k*.29f,3.2f),25+fmodf(k*1.37f,7)};draw(*by[12],seg(p,p+V{0,.04f,0},.012f),0,{1,1,2});}
       if(boomT<1)for(int k=0;k<30;k++){float a=k*2.4f,r=boomT*(.5f+(k%4)*.25f);V p=boom+V{cosf(a)*r,boomT*(1.6f-boomT*1.8f)*(.5f+(k%3)*.4f),sinf(a)*r};
        draw(*by[16],tr(p.x,p.y,p.z)*rot(1,a+t*6)*rot(0,t*9+k)*scl(.35f,.35f,.35f),0,k&1?V{2,.4f,2}:V{.4f,2,2});}
       auto wrap=[](float v){return v-16*floorf((v+8)/16);};
       for(int k=0;k<40;k++){V p={head.x+wrap(k*3.7f+sinf(t*.3f+k)-head.x),.3f+fmodf(k*.41f+t*.08f,3),head.z+wrap(k*6.1f+cosf(t*.23f+k)-head.z)};
        draw(*by[12],seg(p,p+V{0,.02f,0},.008f),0,{3,.2f,.6f});}
       // store sign, melting drops
       glUniform1f(udark,0);draw(*by[9],tr(-7.85f,3.25f,28.5f)*rot(1,Q)*scl(5,2.19f,1),0,{1,1,1},ST+20);
       for(int k=0;k<9;k++){float p=fmodf(t*.4f+k*.29f,1);draw(*by[5],tr(-7.84f,3.55f-3.45f*p*p,26.3f+k*.55f)*scl(.25f,.6f,.25f),0,k&1?V{1.6f,0,0}:V{3,1,2});}
       // cute gore across the map: bows and drips on trees, puddles, hearts, party lights
       glUniform1f(udark,.35f);
       for(size_t i=0;i<trees.size();i++){V q=trees[i];float dx=head.x-q.x,dz=head.z-q.y,dd=hypotf(dx,dz);if(dd>35||dd<1)continue;float an=atan2f(dx,dz),f=.5f*q.z/dd;
        draw(*by[9],tr(q.x+dx*f,1.1f,q.y+dz*f)*rot(1,an)*scl(.6f,1,1),0,{1,1,1},ST+19);
        draw(*by[13],tr(q.x+dx*f*1.15f,2,q.y+dz*f*1.15f)*rot(1,an)*scl(.7f,.7f,.7f),0,pinkT);
        if(i&1)flat(q.x,.06f,q.y+1,2,2,(float)i,ST+18);}
       auto heart=[&](V p,float sz){draw(*by[9],tr(p.x,p.y,p.z)*rot(1,face(p))*scl(sz,sz,1),0,{1,1,1},ST+21);};
       for(int k=0;k<32;k++){float an=k*2.39f,r=14+(k*7)%40;heart({cosf(an)*r,3+(k%5)+sinf(t+k)*.3f,15+sinf(an)*r},.7f+(k%3)*.4f);}
       for(int k=0;k<8;k++)heart({k&1?3.6f:-3.6f,.05f+.05f*sinf(t*3+k),23-(k/2)*3.f},.6f);
       for(float z:{21.f,15.f}){V last{};for(int j=0;j<=12;j++){float u=j/12.f;V p={-4+8*u,3.6f-sinf(u*3.1416f)*.6f,z};
         if(j)draw(*by[11],seg(last,p,.012f),0,white);last=p;draw(*by[5],tr(p.x,p.y-.08f,p.z)*scl(.6f,.8f,.6f),0,j&1?V{4,1,2}:V{3,3,3});
         if(j%4==2)draw(*by[13],tr(p.x,p.y,p.z)*scl(.4f,.4f,.4f),0,pinkT);}}
       glUniform1f(udark,dk);}
      if(!egg.in){V g={.1f,8,.5f},a={Egg::DX-1,0,Egg::DZ},b={Egg::DX-1,2.8f,Egg::DZ},c={Egg::DX+1,2.8f,Egg::DZ},d={Egg::DX+1,0,Egg::DZ};
       draw(*by[11],seg(a,b,.1f),0,g);draw(*by[11],seg(b,c,.1f),0,g);draw(*by[11],seg(c,d,.1f),0,g);
       V last{};for(int j=0;j<=16;j++){float u=j*.3927f;V q={Egg::DX+sinf(u)*(.5f-.1f*cosf(u)),1.4f+cosf(u)*.75f,Egg::DZ};if(j)draw(*by[11],seg(last,q,.04f),0,g);last=q;}}
      else{glUniform1f(udark,0);float R=3.6f-2.85f*egg.squeeze,top=head.y+.35f+2*(1-egg.squeeze),shake=egg.drama?.04f:.015f;
       V vine=egg.calm?V{.3f,3,1}:V{.55f,.6f,.3f};
       for(int k=0;k<18;k++){V last{};for(int j=0;j<=7;j++){float u=j/7.f,a=k*.349f+u*(k&1?1.6f:-1.6f)+sinf(t*.7f+k)*.1f,v=2*u-1;
         float r=R*sqrtf(1-.96f*v*v)+shake*sinf(t*(egg.drama?37:3)+k*5+j);V q={egg.cx+cosf(a)*r,u*top,egg.cz+sinf(a)*r};
         if(j)draw(*by[11],seg(last,q,.025f+.035f*egg.squeeze),0,vine);last=q;}}
       for(int k=0;k<60;k++){float a=k*2.4f,r=3+k%9;draw(*by[16],tr(cosf(a)*r,.3f+(k%11)*.45f,Egg::Z+sinf(a)*r)*rot(1,t*.3f+k)*rot(0,k),0,{1.6f,.3f,.1f});}
       if(egg.live){float d=25*std::max(0.f,1-egg.spike/Egg::FLIGHT)+.3f;V dir={-egg.sx,0,-egg.sz},at=head-dir*(d+1.6f)+V{0,-.12f,0};
        M blade={{-dir.z*1.4f,0,dir.x*1.4f,0, dir.x*9,0,dir.z*9,0, 0,1,0,0, at.x,at.y,at.z,1}};draw(*by[16],blade,0,{.9f,.8f,.6f});}
      }
      if(inVoid){glUniform1f(udark,0);V o={0,0,600},off={head.x,0,head.z-600};
       for(int k=0;k<10;k++){float a=k*.6283f+.31f,r=k&1?4.f:6.5f;V w=o+V{cosf(a)*r,0,sinf(a)*r}+rotY(off,a*2);chimp({w.x,head.y+.17f,w.z},atan2f(w.x-o.x,w.z-o.z));}
       for(int k=0;k<60;k++){float a=k*2.4f+t*.1f,r=3+k%9;draw(*by[16],tr(cosf(a)*r,.3f+(k%11)*.55f,600+sinf(a)*r)*rot(0,t+k)*rot(1,t*.7f+k),0,white);}
       cube(tr(0,3,600)*scl(3,3,3));draw(*by[9],tr(0,0,593)*scl(2.4f,3.2f,1),0,white,0);frameAt(0,593);}
      if(camOn&&!rec){float a=atan2f(head.x-camPos.x,head.z-camPos.z);M at=tr(camPos.x,camPos.y,camPos.z)*rot(1,a);
       glUniform1f(udark,0);draw(*by[15],at,1,white);
       draw(*by[9],at*tr(0,.61f,0)*scl(.8f,-.45f,1),0,white,camTextureIndex); // live screen (flipped upright)
       if(fmodf(t,1.2f)<.7f){V d=camPos+rotY({.12f,.075f,.1f},a);draw(*by[5],tr(d.x,d.y,d.z)*scl(.4f,.4f,.4f),0,{4,0,0});}}
      glUniform1f(udark,0);
      if(ill.warp>.02f)Illusion::penteract(ill.fxTime,[&](const float*a,const float*b){V c={ill.X,4.5f,ill.Z};
       draw(*by[12],seg(c+V{a[0],a[1],a[2]}*ill.warp,c+V{b[0],b[1],b[2]}*ill.warp,.035f),0,white);});
      if(ill.glitch>.02f)for(int b=0;b<40;b++){float a=b*2.399f,r=1.5f+(b%7)*.7f,y=fmodf(ill.fxTime*(.5f+(b%5)*.2f)+b*.37f,5),k=ill.glitch*(2+b%4);
       draw(*by[5],tr(ill.X+cosf(a)*r,y,ill.Z+sinf(a)*r)*scl(k,k,k),1,{.4f,1.5f,2});}
     }
     if(playing){
      // things that glow: her eyes, the bows, then text and the jump scare on top
      glUniform1f(uf,0);
      auto eyes=[&](V at,float a){for(float ex:{-.027f,.3f}){V e=at+rotY({ex,2.25f,.04f},a);draw(*by[5],tr(e.x,e.y,e.z)*scl(.7f,.9f,.3f),0,{4,0,0});}};
      if(hunting){eyes(her,face(her));
       for(int b=0;b<5;b++)if(!game.got[b])draw(*by[13],tr(Game::BX[b],1.3f+.15f*sinf(t*2+b),Game::BZ[b])*rot(1,t*1.5f),0,white);}
      glDisable(GL_DEPTH_TEST);
      if(game.state==Game::DEAD&&game.timer<2.5f){
       V at=head+fwd*.8f-right*.137f+V{(rand()%61-30)*.001f,-2.25f+(rand()%61-30)*.001f,0};float a=atan2f(-fwd.x,-fwd.z);
       draw(*by[9],tr(at.x,at.y,at.z)*rot(1,a)*scl(2.25f,3,1),0,white,P-1);eyes(at,a);}
      auto text=[&](int id,float y,float w){if(rec)return;V at={hud.x,hud.y+y,hud.z};draw(*by[9],tr(at.x,at.y,at.z)*rot(1,face(at))*scl(w,w*.375f,1),0,white,P+id);};
      if(game.state==Game::TITLE&&!egg.in)text(0,-.35f,1.7f);
      if(hunting){text(1+game.bows,-.75f,.8f);if(game.stare>1)text(7,.15f,1.2f);}
      if(game.state==Game::DEAD&&game.timer>2.5f)text(8,-.3f,1.7f);
      if(game.state==Game::WIN)text(9,-.3f,1.7f);
      if(!rec&&game.state==Game::TITLE&&!egg.in&&!settings.open){V at=hud+V{0,.68f,0};draw(*by[9],tr(at.x,at.y,at.z)*rot(1,face(at))*scl(.95f,.36f,1),0,white,settingsTex+4);}
      if(settings.open&&!rec){V at=head+fwd*2.2f;float a=face(at);int image=settingsTex+(settings.casual?2:0)+(settings.music?1:0);
       draw(*by[9],tr(at.x,at.y,at.z)*rot(1,a)*scl(3.f,1.125f,1),0,white,image);
       V side={cosf(a),0,-sinf(a)};float y=settings.selected==0?.13f:-.13f;
       draw(*by[11],seg(at+side*(-1.15f)+V{0,y,.015f},at+side*1.15f+V{0,y,.015f},.012f),0,{1,.18f,.55f});}
      if(egg.in&&egg.calm&&!rec){V at=head+fwd*1.7f;draw(*by[9],tr(at.x,head.y-.8f,at.z)*rot(1,face(at))*scl(1,1.5f,1),0,white,posterTex);}
      if(shop.show>0&&!rec){V at=hud+V{0,.3f,0};number(shop.s.tokens,at,.14f,face(at));}
     }
     if(!rec){CHECK(xrReleaseSwapchainImage(ey.sc,nullptr));
     pv[i].pose=views[i].pose;pv[i].fov=views[i].fov;pv[i].subImage.swapchain=ey.sc;pv[i].subImage.imageRect.extent={ey.w,ey.h};}
    }
   }
  }
  XrCompositionLayerProjection layer{XR_TYPE_COMPOSITION_LAYER_PROJECTION};layer.space=local;layer.viewCount=2;layer.views=pv;
  const XrCompositionLayerBaseHeader*layers[]={(XrCompositionLayerBaseHeader*)&layer};
  XrFrameEndInfo fe{XR_TYPE_FRAME_END_INFO};fe.displayTime=fs.predictedDisplayTime;fe.environmentBlendMode=XR_ENVIRONMENT_BLEND_MODE_OPAQUE;fe.layerCount=drawn?1:0;fe.layers=layers;
  CHECK(xrEndFrame(ses,&fe));
 }
 audio.stop();AAsset_close(asset);xrDestroySession(ses);xrDestroyInstance(inst);eglDestroyContext(dpy,ctx);eglDestroySurface(dpy,surf);
 running=quit=false;app->activity->vm->DetachCurrentThread();
}
