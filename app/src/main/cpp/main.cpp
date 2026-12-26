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
#include "mall_music.h"
#include "game.h"
#include "mirror.h"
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
#include "mall.h"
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
precision highp float;uniform sampler2D s;uniform vec3 eye,tint,sky;uniform float fog,flash,fade,lit,warp,gl,tm,dark,dirt;uniform vec3 look;
in vec2 uv;in vec3 col,wp;out vec4 o;
float h(vec2 p){return fract(sin(dot(p,vec2(12.99,78.23)))*43758.5);}
float nz(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h(i),h(i+vec2(1,0)),f.x),mix(h(i+vec2(0,1)),h(i+1.),f.x),f.y);}
void main(){vec4 t=texture(s,uv);if(t.a<.5)discard;vec3 c=t.rgb*col*tint;
 if(lit>0.){vec3 n=normalize(cross(dFdx(wp),dFdy(wp)));c*=.55+1.1*max(dot(n,normalize(vec3(.4,.8,.3))),0.);
  if(n.y>.9&&wp.y<.05)c*=.4+.8*nz(wp.xz*1.7)+.6*nz(wp.xz*.23);}
 float d=length(wp-eye);c*=mix(1.,.08+2.*smoothstep(.82,.97,dot((wp-eye)/d,look))*exp(-d*.05)+.6*exp(-d*1.1),dark);
 float near=1.-smoothstep(4.,22.,length(wp.xz-vec2(-40,-35)));
 c=mix(c,c.brg*1.5,near*gl*step(.55,nz(vec2(wp.y*2.+floor(tm*6.),0.))));
 c=mix(c,c*(1.+.8*sin(vec3(0,2.1,4.2)+wp.y+tm*1.5)),near*warp);
 if(dirt>0.){float grit=nz(gl_FragCoord.xy*.08+vec2(tm*.05));c=mix(c,c*vec3(.42,.32,.22),dirt*(.35+.35*grit));}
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
 XrAction stickA=mk("stick",XR_ACTION_TYPE_VECTOR2F_INPUT),gripA=mk("squeeze",XR_ACTION_TYPE_FLOAT_INPUT),trigA=mk("trigger",XR_ACTION_TYPE_FLOAT_INPUT),buzzA=mk("buzz",XR_ACTION_TYPE_VIBRATION_OUTPUT),camA=mk("camera",XR_ACTION_TYPE_BOOLEAN_INPUT);
 std::vector<XrActionSuggestedBinding> sb={{act,gp[0]},{act,gp[1]}};
 const char*in[4]={"input/thumbstick","input/squeeze/value","input/trigger/value","output/haptic"};XrAction ia[4]={stickA,gripA,trigA,buzzA};
 for(int a=0;a<4;a++)for(int h=0;h<2;h++){char b[80];snprintf(b,80,"/user/hand/%s/%s",h?"right":"left",in[a]);XrPath path;xrStringToPath(inst,b,&path);sb.push_back({ia[a],path});}
 {XrPath a,x;xrStringToPath(inst,"/user/hand/right/input/a/click",&a);xrStringToPath(inst,"/user/hand/left/input/x/click",&x);sb.push_back({camA,a});sb.push_back({camA,x});}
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
 GLint uvp=U("vp"),um=U("m"),ueye=U("eye"),utint=U("tint"),usky=U("sky"),uf=U("fog"),ufl=U("flash"),ufade=U("fade"),ulit=U("lit"),uw=U("warp"),ug=U("gl"),utm=U("tm"),udark=U("dark"),udirt=U("dirt"),ulook=U("look");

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
 Mesh*by[17]={};for(auto&m:ms)by[m.group]=&m;
 int uploaded=0;
 auto upload=[&](Mesh&m){GLuint b;glGenVertexArrays(1,&m.vao);glBindVertexArray(m.vao);glGenBuffers(1,&b);glBindBuffer(GL_ARRAY_BUFFER,b);
  glBufferData(GL_ARRAY_BUFFER,(size_t)m.n*32,m.data,GL_STATIC_DRAW);
  const int size[3]={3,2,3},off[3]={0,12,20};for(int a=0;a<3;a++){glEnableVertexAttribArray(a);glVertexAttribPointer(a,size[a],GL_FLOAT,GL_FALSE,32,(void*)(intptr_t)off[a]);}uploaded++;};
 auto isIntro=[](int g){return g==0||g==2||g==3;};
 for(auto&m:ms)if(isIntro(m.group)||m.group==5)upload(m);

 bool playing=false,handOk[2]={},had[2]={},focused=false,turned=false,fading=false;
 float t=0,prg=0,flash=0,fade=0,yaw=0;V rig={0,0,25},stickV={},armV={},prev[2]={},hand[2]={};XrTime last=0;
 bool casualMode=true,casualStarted=false;
 Illusion ill;Game game;V hud={0,1.6f,23};
 bool inVoid=false,camOn=false;float seq=-1,voidT=0,spd=0;V camPos={};std::vector<float> lines;int frame=0;
 enum class SlidePhase{IDLE,RIDE,SPIN,BLACKOUT,MALL,ESCAPE,DONE};
 SlidePhase slidePhase=SlidePhase::IDLE;
 float slideTime=0,spinSpeed=0,mallDepth=0,scareCooldown=0,scareFlash=0;
 V slideStart={},slideEnd={};bool mallFigures[8]={};
 GLuint lv,lb,camTex,camFbo,camDepth;glGenVertexArrays(1,&lv);glGenBuffers(1,&lb);glBindVertexArray(lv);glBindBuffer(GL_ARRAY_BUFFER,lb);
 for(int a=0;a<3;a++){glEnableVertexAttribArray(a);glVertexAttribPointer(a,a==1?2:3,GL_FLOAT,GL_FALSE,32,(void*)(intptr_t)(a==0?0:a==1?12:20));}glBindVertexArray(0);
 glGenTextures(1,&camTex);glBindTexture(GL_TEXTURE_2D,camTex);glTexImage2D(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,512,288,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glGenRenderbuffers(1,&camDepth);glBindRenderbuffer(GL_RENDERBUFFER,camDepth);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,512,288);
 glGenFramebuffers(1,&camFbo);glBindFramebuffer(GL_FRAMEBUFFER,camFbo);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,camTex,0);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,camDepth);
 tex.push_back(camTex);
 GLuint flatTex;glGenTextures(1,&flatTex);glBindTexture(GL_TEXTURE_2D,flatTex);const unsigned char whitePixel[4]={255,255,255,255};
 glTexImage2D(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,whitePixel);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 MallScene mallScene;mallScene.initialize();
 MallMusic mallMusic;if(!mallMusic.load(app,env))__android_log_print(ANDROID_LOG_ERROR,"manor","Mall music could not be initialized");
 static Audio audio;audio.start();
 while(!app->destroyRequested){
  int ev;android_poll_source*src;
  while(ALooper_pollOnce(running?0:50,nullptr,&ev,(void**)&src)>=0){if(src)src->process(app,src);if(app->destroyRequested)break;}
  XrEventDataBuffer e{XR_TYPE_EVENT_DATA_BUFFER};
  while(xrPollEvent(inst,&e)==XR_SUCCESS){
   if(e.type==XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED){auto st=((XrEventDataSessionStateChanged*)&e)->state;focused=st==XR_SESSION_STATE_FOCUSED;if(!focused){audio.heat=0;audio.glitch=0;}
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
    XrVector2f stick[2]={};float grip[2]={},trig[2]={};
    for(int i=0;i<2;i++){XrActionStateGetInfo gi{XR_TYPE_ACTION_STATE_GET_INFO};gi.subactionPath=hp[i];
     XrActionStateVector2f v{XR_TYPE_ACTION_STATE_VECTOR2F};gi.action=stickA;if(XR_SUCCEEDED(xrGetActionStateVector2f(ses,&gi,&v))&&v.isActive)stick[i]=v.currentState;
     XrActionStateFloat f{XR_TYPE_ACTION_STATE_FLOAT};gi.action=gripA;if(XR_SUCCEEDED(xrGetActionStateFloat(ses,&gi,&f))&&f.isActive)grip[i]=f.currentState;
     gi.action=trigA;f={XR_TYPE_ACTION_STATE_FLOAT};if(XR_SUCCEEDED(xrGetActionStateFloat(ses,&gi,&f))&&f.isActive)trig[i]=f.currentState;}
    // right stick: 45 degree snap turn around your head
    if(!turned&&fabsf(stick[1].x)>.7f){V a=rotY(hl,yaw);yaw+=stick[1].x>0?-.7853982f:.7853982f;V b=rotY(hl,yaw);rig.x+=a.x-b.x;rig.z+=a.z-b.z;turned=true;}
    if(fabsf(stick[1].x)<.3f)turned=false;
    // left stick: walk (6 m/s), hold left trigger to sprint (12 m/s)
    float sx=stick[0].x,sy=stick[0].y;if(hypotf(sx,sy)<.15f)sx=sy=0;
    V target=(fwd*sy+right*sx)*(trig[0]>.5f?12.f:6.f);stickV=stickV+(target-stickV)*std::min(1.f,dt*12);
    // Gorilla Tag style: arm swings always push you; grip amplifies + enables climb
    V pull={};float climbY=0;int n=0;
    for(int i=0;i<2;i++){
     if(handOk[i]&&had[i]){
      V d=hand[i]-prev[i];
      float mult=(grip[i]>.45f||hand[i].y+1.65f<.55f)?1.55f:0.55f; // strong when grip / low reach
      pull=pull-rotY(d,yaw)*mult;
      // climb: gripping with hand raised pulls body upward
      if(grip[i]>.5f&&hand[i].y>.25f)climbY+=-d.y*4.2f;
      n++;
     }
     had[i]=handOk[i];prev[i]=hand[i];}
    pull.y=0;V want=n?pull*(2.8f/(n*dt)):V{};
    if(len(want)>.25f){armV=armV+(want-armV)*std::min(1.f,dt*16);if(len(armV)>14)armV=norm(armV)*14;}else armV=armV*expf(-2.6f*dt);
    // small vertical from climb / upward swings
    if(climbY>0.4f)armV.y+=std::min(climbY,6.f);
    armV.y*=expf(-4.f*dt); // damp vertical so you don't float forever
    rig=rig+(stickV+armV)*dt;
    const bool alreadyInMall=slidePhase==SlidePhase::MALL||slidePhase==SlidePhase::ESCAPE;
    if(rig.y<0&&!alreadyInMall){rig.y=0;armV.y=0;} // keep origin on ground plane

    // solid tree trunks and map edge
    V off=rotY(hl,yaw);
    auto solid=[&](float x,float z){float dx=rig.x+off.x-x,dz=rig.z+off.z-z,d=hypotf(dx,dz);if(d<.8f&&d>.001f){rig.x+=dx*(.8f-d)/d;rig.z+=dz*(.8f-d)/d;}};
    if(!alreadyInMall)for(auto&tree:trees)solid(tree.x,tree.y);
    if(!casualMode&&!alreadyInMall)solid(ill.X,ill.Z);
    rig.x=std::min(110.f,std::max(-110.f,rig.x));if(rig.z<300)rig.z=std::min(110.f,std::max(-110.f,rig.z));
    // the door is now a shortcut near the hidden tree (it no longer closes the game)
    if(!alreadyInMall&&!casualMode&&!fading&&game.bows<5&&hypotf(rig.x+off.x-6,rig.z+off.z-17)<1.1f)fading=true;
    if(fading){fade+=dt*2;if(fade>=1){fade=1;fading=false;yaw=0;rig={ill.X-hl.x,0,ill.Z+22-hl.z};stickV=armV=V{};}}
    else fade=std::max(0.f,fade-dt*1.5f);
    V me=rig+up+rotY(hl,yaw);
    bool triggerPressed=trig[0]>.7f||trig[1]>.7f;
    int ev=0;
    if(casualMode){if(!casualStarted&&triggerPressed)casualStarted=true;}
    else if(!inVoid&&!alreadyInMall&&(slidePhase==SlidePhase::IDLE||slidePhase==SlidePhase::DONE))
     ev=game.update(me.x,me.y,me.z,look.x,look.y,look.z,triggerPressed,hypotf(me.x-6,me.z-17)<1.5f,dt);
    auto buzz=[&](float amp,float sec){for(int i=0;i<2;i++){XrHapticVibration v{XR_TYPE_HAPTIC_VIBRATION};v.duration=(XrDuration)(sec*1e9);v.frequency=XR_FREQUENCY_UNSPECIFIED;v.amplitude=amp;
     XrHapticActionInfo hi{XR_TYPE_HAPTIC_ACTION_INFO};hi.action=buzzA;hi.subactionPath=hp[i];xrApplyHapticFeedback(ses,&hi,(XrHapticBaseHeader*)&v);}};
    if(ev&9){audio.chime=true;buzz(.5f,.15f);}
    if(ev&2){audio.scare=true;buzz(1,1.6f);}
    if(ev&4){rig={-hl.x,0,25-hl.z};yaw=0;stickV=armV=V{};}
    audio.beat=!casualMode&&!alreadyInMall&&focused&&game.state==Game::PLAY&&game.timer>8?std::max(0.f,1-game.dist/22):0.f;
    if(inVoid&&!alreadyInMall)audio.beat=.35f;
    XrActionStateGetInfo ci{XR_TYPE_ACTION_STATE_GET_INFO};ci.action=camA;XrActionStateBoolean cb{XR_TYPE_ACTION_STATE_BOOLEAN};
    if(XR_SUCCEEDED(xrGetActionStateBoolean(ses,&ci,&cb))&&cb.isActive&&cb.changedSinceLastSync&&cb.currentState){
     if(game.state==Game::TITLE&&!casualStarted)casualMode=!casualMode;
     else{camOn=!camOn;camPos=me+fwd*1.8f+V{0,-.15f,0};}}
    spd=len(stickV+armV);
    if(slidePhase==SlidePhase::DONE){slideTime+=dt;if(slideTime>2)slidePhase=SlidePhase::IDLE;}
    if(slidePhase==SlidePhase::IDLE&&!inVoid&&(casualMode?casualStarted:game.state==Game::PLAY)&&
       hypotf(me.x-MallScene::slideX,me.z-MallScene::slideZ)<4.5f){
     slidePhase=SlidePhase::RIDE;slideTime=0;fade=0;flash=0;
     slideStart={MallScene::slideX,MallScene::slideY+.5f,MallScene::slideZ-1};
     slideEnd={MallScene::slideX,MallScene::slideY-17.f,MallScene::slideZ-24.f};
     stickV=armV=V{};
    }
    if(slidePhase==SlidePhase::RIDE){
     slideTime+=dt;float k=std::min(1.f,slideTime/4.5f);k*=k;
     V target=slideStart+(slideEnd-slideStart)*k;rig=target-up-rotY(hl,yaw);me=target;
     if(slideTime>=4.5f){slidePhase=SlidePhase::SPIN;slideTime=0;spinSpeed=0;}
    }else if(slidePhase==SlidePhase::SPIN){
     slideTime+=dt;spinSpeed=std::min(14.f,spinSpeed+dt*28.f);yaw+=spinSpeed*dt;
     V target=slideEnd+V{0,slideTime*2.5f,-slideTime*1.5f};
     rig=target-up-rotY(hl,yaw);me=target;
     if(slideTime>3.2f){slidePhase=SlidePhase::BLACKOUT;slideTime=0;yaw=0;fade=1;flash=0;}
    }else if(slidePhase==SlidePhase::BLACKOUT){
     fade=1;slideTime+=dt;
     if(slideTime>1.6f){
      yaw=3.1415927f;V target={0,1.65f,-50};rig=target-up-rotY(hl,yaw);
      stickV=armV=V{};mallDepth=0;scareCooldown=7;scareFlash=0;
      for(bool&shown:mallFigures)shown=false;
      mallMusic.play(env,.12f);slidePhase=SlidePhase::MALL;slideTime=0;
     }
    }else if(slidePhase==SlidePhase::MALL){
     rig.x=std::min(34.f,std::max(-34.f,rig.x));rig.z=std::min(60.f,std::max(-54.f,rig.z));
     me=rig+up+rotY(hl,yaw);mallDepth=std::max(mallDepth,me.z+50.f);
     mallDepth+=dt*(.8f+std::min(spd,8.f)*.18f);scareCooldown-=dt;scareFlash=std::max(0.f,scareFlash-dt*5.f);
     float pulse=.88f+.12f*sinf(slideTime*.7f);mallMusic.setVolume(env,(.12f+.34f*std::min(1.f,mallDepth/50.f))*pulse);
     for(int i=0;i<8;i++){
      const float figureZ=-40.f+i*12.f;
      if(!mallFigures[i]&&me.z>figureZ-6.f){
       mallFigures[i]=true;flash=.7f;scareFlash=.32f;audio.scare=true;buzz(.8f,.7f);scareCooldown=5.f+(rand()%50)*.1f;
      }
     }
     if(scareCooldown<=0&&mallDepth>12.f){
      flash=.8f;scareFlash=.28f;audio.scare=true;buzz(.9f,.8f);scareCooldown=5.f+(rand()%60)*.1f;
     }
     if(me.z>56.f&&fabsf(me.x)<6.f){slidePhase=SlidePhase::ESCAPE;slideTime=0;flash=0;fade=0;}
    }else if(slidePhase==SlidePhase::ESCAPE){
     slideTime+=dt;scareFlash=0;
     if(slideTime<1.4f)flash=std::min(1.f,slideTime/1.4f);
     else{flash=0;fade=std::min(1.f,(slideTime-1.4f)/1.2f);}
     mallMusic.setVolume(env,std::max(0.f,.35f*(1.f-slideTime/1.6f)));
     if(slideTime>3.2f){
      mallMusic.stop(env);yaw=0;V target={0,1.65f,25};rig=target-up;
      stickV=armV=V{};slidePhase=SlidePhase::DONE;slideTime=0;fade=0;flash=1;mallDepth=0;
     }
    }
    // the mirror: step close, it shatters, your view zooms while your reflection pulls away, then the void
    if(!casualMode&&(slidePhase==SlidePhase::IDLE||slidePhase==SlidePhase::DONE)){if(!inVoid){float md=hypotf(me.x+7,me.z-19);
     if(seq<0&&md<2.2f&&me.z>19){seq=0;audio.smash=true;buzz(.8f,.5f);}
     if(seq>=0){seq+=dt;if(md>4.5f)seq=-1;else if(seq>3){inVoid=true;voidT=0;seq=-1;rig={-hl.x,0,600-hl.z};yaw=0;stickV=armV=V{};flash=1;}}
    }else{voidT+=dt;if(voidT>40||(me.z<593.3f&&fabsf(me.x)<1.2f)){inVoid=false;rig={-hl.x,0,23-hl.z};yaw=0;flash=1;stickV=armV=V{};}}
    }
   }
   const bool inMall=slidePhase==SlidePhase::MALL||slidePhase==SlidePhase::ESCAPE;
   V base=playing?rig+up:up;float turn=playing?yaw:0;
   V head=base+rotY(hl,turn);
   if(playing&&!casualMode&&!inMall){ill.update(head.x,head.z,dt,t);
    audio.heat=focused?ill.heat:0;audio.glitch=focused?(seq>=0?1:ill.glitch):0;
    audio.pan=dot(right,norm(V{ill.X-head.x,0,ill.Z-head.z}));}
   else{audio.heat=0;audio.glitch=0;audio.beat=0;}
   if(inMall)mallScene.updateLights(t,mallDepth);
   if(vs.viewStateFlags&XR_VIEW_STATE_ORIENTATION_VALID_BIT){drawn=true;
    hud=hud+(head+fwd*2-hud)*std::min(1.f,dt*4);
    if(!inMall){cube8D(lines,t*.8f,.25f);glBindBuffer(GL_ARRAY_BUFFER,lb);glBufferData(GL_ARRAY_BUFFER,lines.size()*4,lines.data(),GL_STREAM_DRAW);}
    int first=camOn&&!inMall&&(++frame&1)?-1:0;
    for(int i=first;i<2;i++){bool rec=i<0;Eye&ey=eye[rec?0:i];uint32_t idx=0;
     if(!rec){CHECK(xrAcquireSwapchainImage(ey.sc,nullptr,&idx));XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};wi.timeout=XR_INFINITE_DURATION;CHECK(xrWaitSwapchainImage(ey.sc,&wi));}
     glBindFramebuffer(GL_FRAMEBUFFER,rec?camFbo:fbo);
     if(!rec){if(msaa)fbms(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,ey.img[idx].image,0,4);else glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,ey.img[idx].image,0);
     glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,ey.depth);}
     glViewport(0,0,rec?512:ey.w,rec?288:ey.h);glEnable(GL_DEPTH_TEST);
     V sky=inMall?V{0,0,0}:playing&&casualMode?V{.25f,.43f,.58f}:inVoid?V{.05f,.035f,.09f}:playing?V{.012f+.008f*game.bows,.003f,.014f}:V{.041f,.018f,.058f};
     glClearColor(sky.x+flash-fade,sky.y+flash-fade,sky.z+flash-fade,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
     V cam;M vp;
     if(rec){cam=camPos;V d=head+V{0,-.35f,0}-camPos;XrFovf cf{-.775f,.775f,.503f,-.503f};
      vp=proj(cf)*rot(0,-atan2f(d.y,hypotf(d.x,d.z)))*rot(1,-atan2f(-d.x,-d.z))*tr(-camPos.x,-camPos.y,-camPos.z);}
     else{XrVector3f ep=views[i].pose.position;cam=base+rotY({ep.x,ep.y,ep.z},turn);
      float zm=seq>0?1+.7f*std::min(1.f,seq/2.5f):1;XrFovf f=views[i].fov;float roll=0,pitch=0;
      if(slidePhase==SlidePhase::SPIN){float zoom=1.f+std::min(1.2f,slideTime*.4f);roll=sinf(slideTime*9.f)*.55f;pitch=cosf(slideTime*7.f)*.35f;
       for(float*a:{&f.angleLeft,&f.angleRight,&f.angleUp,&f.angleDown})*a=atanf(tanf(*a)*zoom);}
      else for(float*a:{&f.angleLeft,&f.angleRight,&f.angleUp,&f.angleDown})*a=atanf(tanf(*a)/zm);
      vp=proj(f)*rot(2,roll)*rot(0,pitch)*view(views[i].pose.orientation,ep.x,ep.y,ep.z)*rot(1,-turn)*tr(-base.x,-base.y,-base.z);}
     glUseProgram(prog);glUniformMatrix4fv(uvp,1,GL_FALSE,vp.m);glUniform3f(ueye,cam.x,cam.y,cam.z);glUniform3f(usky,sky.x,sky.y,sky.z);
     float dk=playing&&!casualMode&&!inVoid&&!inMall&&!rec?1:0;glUniform1f(uf,playing&&!casualMode&&!inMall?(inVoid?.02f:.03f):0);glUniform1f(udark,dk);glUniform3f(ulook,look.x,look.y,look.z);glUniform1f(ufl,std::max(flash,scareFlash));glUniform1f(ufade,fade);
     glUniform1f(uw,playing&&!casualMode&&!inMall?ill.warp:0);glUniform1f(ug,playing&&!casualMode&&!inMall?ill.glitch:0);glUniform1f(utm,inMall?t:ill.fxTime);glUniform1f(udirt,inMall?std::min(.72f,mallDepth/55.f):0);
     M pre=ident();auto draw=[&](Mesh&m,const M&model,float lit,V tint,int tx=-1){if(!m.vao)return;glBindTexture(GL_TEXTURE_2D,tex[tx<0?m.tex:tx]);glBindVertexArray(m.vao);
      glUniformMatrix4fv(um,1,GL_FALSE,(pre*model).m);glUniform1f(ulit,lit);glUniform3f(utint,tint.x,tint.y,tint.z);glDrawArrays(GL_TRIANGLES,0,m.n);};
     auto drawBatch=[&](const MallBatch&batch,const M&model){if(!batch.vao||!batch.vertices)return;glBindTexture(GL_TEXTURE_2D,flatTex);glBindVertexArray(batch.vao);
      glUniformMatrix4fv(um,1,GL_FALSE,model.m);glUniform1f(ulit,0);glUniform3f(utint,1,1,1);glDrawArrays(GL_TRIANGLES,0,batch.vertices);};
     const V white={1,1,1};
     if(!inMall)drawBatch(mallScene.slide,ident());
     float bodyYaw=atan2f(-fwd.x,-fwd.z);
     // your animated chimp: breathes, hops and leans as you move
     auto chimp=[&](V at,float a){float br=1+.03f*sinf(t*2.5f),bob=fabsf(sinf(t*8))*.06f*std::min(1.f,spd/3);
      for(auto&m:ms)if(m.group==14)draw(m,tr(at.x,at.y+bob,at.z)*rot(1,a)*rot(0,-std::min(.25f,spd*.03f))*scl(1,br,1),1,white);};
      int P=nt-10;bool hunting=game.state==Game::PLAY&&!inVoid;
      auto face=[&](V at){return atan2f(cam.x-at.x,cam.z-at.z);};
      V her={game.x,-.05f,game.z};
     if(!inMall)for(auto&m:ms){
      if(m.group==5||m.group>=8||isIntro(m.group)==playing)continue;
      if(m.group==2){float k=std::min(1.f,std::max(0.f,(prg-m.p[9])/.65f));k=k*k*(3-2*k);float q=1-k;
       draw(m,tr(m.p[3]+(m.p[0]-m.p[3])*k,m.p[4]+(m.p[1]-m.p[4])*k+sinf(t*3+m.p[9]*20)*.04f*q,m.p[5]+(m.p[2]-m.p[5])*k)*rot(0,m.p[6]*q)*rot(1,m.p[7]*q)*rot(2,m.p[8]*q),0,white);}
      else if(m.group==3)draw(m,tr(-.6f,.86f,-1.995f)*scl(std::max(prg,.001f),1,1),0,white);
      else if(m.group==6)draw(m,tr(0,sinf(t*.2f)*.4f,0),0,white);
      else draw(m,ident(),playing?1:0,white);
     }
     if(playing&&!inMall){
      auto photo=[&](float x,float z,float h){draw(*by[9],tr(x,-.2f,z)*rot(1,atan2f(cam.x-x,cam.z-z))*scl(h*.75f,h,1),0,white);};
      for(auto&tree:trees){
       if(hypotf(tree.x-cam.x,tree.y-cam.z)>100)continue;
       if(!casualMode&&ill.reveal>.01f&&hypotf(tree.x-ill.X,tree.y-ill.Z)<22)photo(tree.x,tree.y,5.5f*tree.z*ill.reveal);
       else draw(*by[8],tr(tree.x,-.2f,tree.y)*rot(1,tree.x)*scl(tree.z,tree.z,tree.z),1,white);}
       if(!casualMode&&ill.reveal>.01f)photo(ill.X,ill.Z,4.5f*ill.reveal);
       else if(!casualMode){float k=1+.35f*sinf(t*2);draw(*by[8],tr(ill.X,-.2f,ill.Z)*scl(1.5f,1.5f,1.5f),1,{1+k,.8f,1+k});}
      draw(*by[10],tr(6,0,17),1,white);
      // rigged arms (two-bone IK) and a body that sits behind your view
      auto body=[&]{for(int h=0;h<2;h++){if(!handOk[h])continue;
       V hd=base+rotY(hand[h],turn),sh=head+right*(h?.2f:-.2f)+V{0,-.25f,0}-fwd*.1f,d=hd-sh,dn=norm(d);
       float l=len(d),bone=std::max(.34f,l*.51f);
       V pole=right*(h?.6f:-.6f)+V{0,-1,0}-fwd*.4f;pole=norm(pole-dn*dot(pole,dn));
       V el=sh+d*.5f+pole*sqrtf(std::max(0.f,bone*bone-l*l/4));
       draw(*by[11],seg(sh,el,.05f),1,white);draw(*by[11],seg(el,hd,.04f),1,white);
       draw(*by[5],tr(hd.x,hd.y,hd.z)*scl(1.3f,1.3f,1.3f),1,white);}
      V chest=head-fwd*.24f+V{0,-.38f,0};draw(*by[11],seg(chest,chest+V{0,-.35f,0},.13f),1,white);};body();
      if(rec)chimp(head+V{0,.17f,0},bodyYaw);
      if(hunting)draw(*by[9],tr(her.x,her.y,her.z)*rot(1,face(her))*scl(2.25f,3,1),0,white,P-1);
      auto cube=[&](const M&m){glBindTexture(GL_TEXTURE_2D,tex[0]);glBindVertexArray(lv);glLineWidth(3);glUniformMatrix4fv(um,1,GL_FALSE,m.m);
       glUniform1f(ulit,0);glUniform3f(utint,1,1,1);glDrawArrays(GL_LINES,0,(int)lines.size()/8);};
      auto frameAt=[&](float x,float z){V a={x-1.25f,0,z},b={x-1.25f,3.25f,z},c={x+1.25f,3.25f,z},d={x+1.25f,0,z};
       draw(*by[11],seg(a,b,.07f),0,white);draw(*by[11],seg(b,c,.07f),0,white);draw(*by[11],seg(c,d,.07f),0,white);};
      float md=hypotf(head.x+7,head.z-19);
      if((casualMode||!inVoid)&&md<30){
       M glass=tr(-7,0,19)*scl(2.4f,3.2f,1);V silver=casualMode?V{.24f,.38f,.46f}:V{.07f,.08f,.13f};
       if(casualMode||cam.z>19){ // stencil the reflected player; story mode can also show the mirror encounter
        glEnable(GL_STENCIL_TEST);glStencilFunc(GL_ALWAYS,1,255);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);draw(*by[9],glass,0,silver,0);
        glStencilFunc(GL_EQUAL,1,255);glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);glDepthFunc(GL_ALWAYS);glDepthRangef(1,1);draw(*by[9],glass,0,silver,0);glDepthRangef(0,1);glDepthFunc(GL_LESS);
        glUniform1f(udark,0);pre=tr(0,0,38-(seq>0?seq*2.5f:0))*scl(1,1,-1);
        chimp(head+V{0,.17f,0},bodyYaw);body();
        if(!casualMode&&md<4.5f){V g=head-fwd*1.1f;draw(*by[9],tr(g.x,0,g.z)*rot(1,atan2f(cam.x-g.x,38-cam.z-g.z))*scl(1.5f,2,1),0,white,P-1);}
        pre=ident();glDisable(GL_STENCIL_TEST);glUniform1f(udark,dk);
       }else draw(*by[9],glass,0,silver,0);
       frameAt(-7,19);glUniform1f(udark,0);
       float crack=casualMode?0:seq>=0?1:std::min(1.f,std::max(0.f,(4.5f-md)/2));
       if(crack>0)for(int k=0;k<11;k++){float a=k*.57f,l=(.55f+.3f*(k%3))*crack;V c={-7,1.7f,19.03f},m=c+V{cosf(a)*l*.5f,sinf(a+.25f)*l*.5f,0};
        draw(*by[12],seg(c,m,.008f),0,white);draw(*by[12],seg(m,c+V{cosf(a)*l,sinf(a)*l,0},.005f),0,white);}
       if(seq>=0)for(int k=0;k<36;k++){float x=(k%6)*.4f-1,y=.25f+(k/6)*.5f;
        draw(*by[16],tr(-7+x*(1+seq*.6f),y+(y-1.7f)*seq*.6f-seq*seq*.2f,19.05f+seq*(.2f+.12f*(k%4)))*rot(0,seq*(1+k%3))*rot(1,seq*(k%5)),0,white);}
       if(!casualMode&&md<8)cube(tr(-7,1.7f,18.2f));
      }
      if(!casualMode&&inVoid){glUniform1f(udark,0);V o={0,0,600},off={head.x,0,head.z-600};
       for(int k=0;k<10;k++){float a=k*.6283f+.31f,r=k&1?4.f:6.5f;V w=o+V{cosf(a)*r,0,sinf(a)*r}+rotY(off,a*2);chimp({w.x,head.y+.17f,w.z},atan2f(w.x-o.x,w.z-o.z));}
       for(int k=0;k<60;k++){float a=k*2.4f+t*.1f,r=3+k%9;draw(*by[16],tr(cosf(a)*r,.3f+(k%11)*.55f,600+sinf(a)*r)*rot(0,t+k)*rot(1,t*.7f+k),0,white);}
       cube(tr(0,3,600)*scl(3,3,3));draw(*by[9],tr(0,0,593)*scl(2.4f,3.2f,1),0,white,0);frameAt(0,593);}
      if(camOn&&!rec){float a=atan2f(head.x-camPos.x,head.z-camPos.z);M at=tr(camPos.x,camPos.y,camPos.z)*rot(1,a);
       glUniform1f(udark,0);draw(*by[15],at,1,white);
       draw(*by[9],at*tr(0,.61f,0)*scl(.8f,-.45f,1),0,white,nt); // live screen (flipped upright)
       if(fmodf(t,1.2f)<.7f){V d=camPos+rotY({.12f,.075f,.1f},a);draw(*by[5],tr(d.x,d.y,d.z)*scl(.4f,.4f,.4f),0,{4,0,0});}}
      glUniform1f(udark,0);
      if(ill.warp>.02f)Illusion::penteract(ill.fxTime,[&](const float*a,const float*b){V c={ill.X,4.5f,ill.Z};
       draw(*by[12],seg(c+V{a[0],a[1],a[2]}*ill.warp,c+V{b[0],b[1],b[2]}*ill.warp,.035f),0,white);});
      if(ill.glitch>.02f)for(int b=0;b<40;b++){float a=b*2.399f,r=1.5f+(b%7)*.7f,y=fmodf(ill.fxTime*(.5f+(b%5)*.2f)+b*.37f,5),k=ill.glitch*(2+b%4);
       draw(*by[5],tr(ill.X+cosf(a)*r,y,ill.Z+sinf(a)*r)*scl(k,k,k),1,{.4f,1.5f,2});}
     }
     if(playing&&!inMall){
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
      if(casualMode?!casualStarted:game.state==Game::TITLE)text(casualMode?0:6,-.35f,1.7f);
      if(hunting){text(1+game.bows,-.75f,.8f);if(game.stare>1)text(7,.15f,1.2f);}
      if(game.state==Game::DEAD&&game.timer>2.5f)text(8,-.3f,1.7f);
      if(game.state==Game::WIN)text(9,-.3f,1.7f);
     }
     if(inMall){
      glUniform1f(udark,0);glUniform1f(uf,0);
      drawBatch(mallScene.mall,ident());drawBatch(mallScene.bulbs,ident());
      for(int n=0;n<8;n++)if(mallFigures[n]){
       const float x=(n%2==0?-1.f:1.f)*(12.f+(n%3)*4.f),z=-40.f+n*12.f-std::min(2.5f,mallDepth*.025f);
       V at={x,0,z};drawBatch(mallScene.figure,tr(at.x,at.y,at.z)*rot(1,atan2f(cam.x-at.x,cam.z-at.z)));
      }
      if(scareFlash>0){
       V at=head+fwd*1.2f+V{0,-1.25f,0};
       glDisable(GL_DEPTH_TEST);
       drawBatch(mallScene.figure,tr(at.x,at.y,at.z)*rot(1,atan2f(cam.x-at.x,cam.z-at.z))*scl(1.5f,1.25f,1.5f));
       glEnable(GL_DEPTH_TEST);
      }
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
 mallMusic.release(env);audio.stop();AAsset_close(asset);xrDestroySession(ses);xrDestroyInstance(inst);eglDestroyContext(dpy,ctx);eglDestroySurface(dpy,surf);
 running=quit=false;app->activity->vm->DetachCurrentThread();
}
