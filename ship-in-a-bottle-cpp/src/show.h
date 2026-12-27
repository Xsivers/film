// show.h - everything that depends on time: ship motion, lamp, lightning, size of the world in the bottle, camera
#pragma once
#include "base.h"
#include "ocean.h"
#include "bottle.h"
constexpr float KSC=500.f;            // one metre in the cabin = 500 m of the sea in its bottle
constexpr float YAX=4.0f;             // bottle axis above sea level (at W=1), metres of the sea
constexpr float BETA=230.f*PI/180;    // rotation between bottle and sea
const v3 HC(-15.7f,3.47f,0);          // place of the bottle in hull coordinates (hull origin: midship, waterline)
const v3 HOOK(-0.60f,1.13f,0.02f);    // lamp hook, ship frame (origin = bottle)
constexpr float LAMPL=0.70f;          // hook to flame
struct Cam{ v3 p; m3 R; float th; float foc; float ap; }; // R columns: right, up, back ; th = tan(half horizontal fov)
struct BoltSeg{ v3 a,b; float w; int lev; }; extern std::vector<std::vector<BoltSeg>> gBoltSeg;
struct Show{
  static constexpr int NS=NFR*8; // time steps for series
  std::vector<float> heave,pitch,roll,yaw,surge; std::vector<v3> lamp; Ocean*sea=nullptr;
  static float wrap(float t){ t=std::fmod(t,LOOP); return t<0?t+LOOP:t; }
  FI static float samp(const std::vector<float>&a,float t){ float x=wrap(t)/LOOP*a.size(); int i=(int)x; x-=i; int n=(int)a.size(); auto g=[&](int k){return a[((k%n)+n)%n];}; float A=g(i-1),B=g(i),C=g(i+1),D=g(i+2); return B+0.5f*x*(C-A+x*(2*A-5*B+4*C-D+x*(3*(B-C)+D-A))); }
  FI static v3 sampv(const std::vector<v3>&a,float t){ float x=wrap(t)/LOOP*a.size(); int i=(int)x; x-=i; int n=(int)a.size(); return mix(a[i%n],a[(i+1)%n],x); }
  m3 shipR(float t)const{ return rotY(samp(yaw,t))*rotZ(samp(pitch,t))*rotX(samp(roll,t)); }
  xf ship(float t)const{ m3 R=shipR(t); return mkxf(R,R*HC+v3(samp(surge,t),samp(heave,t),0)); } // ship frame -> world
  v3 lampDir(float t)const{ return norm(sampv(lamp,t)); } // unit vector hook -> flame, ship frame
  xf lampX(float t)const{ v3 u=lampDir(t); return mkxf(fromTo(v3(0,-1,0),u),HOOK); }
  v3 flame(float t)const{ return HOOK+lampDir(t)*LAMPL; }
  void solveLamp(){ int n=NS; lamp.assign(n,v3(0,-1,0)); float dt=LOOP/n; v3 u(0,-1,0),w(0,0,0); std::vector<v3> hw(n); for(int i=0;i<n;i++)hw[i]=ship(i*dt).pt(HOOK);
    for(int rep=0;rep<5;rep++)for(int i=0;i<n;i++){ v3 acc=(hw[(i+8)%n]-hw[i]*2.f+hw[(i+n-8)%n])/(64*dt*dt); v3 g=tmul(shipR(i*dt),v3(0,-9.81f,0)-acc*0.45f); v3 f=(g-u*dot(g,u))/LAMPL-w*0.75f-u*dot(w,w); w+=f*dt; u=norm(u+w*dt); w=w-u*dot(w,u); lamp[i]=u; } }
  // ---- lightning: strokes with fast attack, never more than three in one second; position and shape in W-units (metres at W=1)
  struct Bolt{ float t0; v3 p; float amp; u32 seed; int kind; float top,tau,amb=1,blaze=1; }; std::vector<Bolt> bolts; // kind: rhythm of the strokes; top: where the channel leaves the cloud; tau: how fast a stroke dies
  static float pulse(float x,int k,float tau){ if(x<0) return 0; static const int nn[4]={3,2,2,2}; static const float tt[4][3]={{0,0.133f,0.300f},{0,0.100f,0},{0,0.200f,0},{0,0.100f,0}}; static const float aa[4][3]={{1,0.45f,0.80f},{1,0.75f,0},{0.80f,1,0},{0.75f,1,0}}; float v=0; for(int i=0;i<nn[k];i++){float d=x-tt[k][i]; if(d>=0)v+=aa[k][i]*std::exp(-d/tau);} return v; }
  float flash(int i,float t)const{ float x=wrap(t-bolts[i].t0); return bolts[i].amp*pulse(x,bolts[i].kind,bolts[i].tau); }
  // ---- size of the space in the bottle in front of the camera (level 1), 1 = as big as the bottle
  float T1=4.30f,T2=11.40f; // through the bottle glass, through the window
  float Wcur(float t)const{ float a=smooth(1.5f,T1,t),b=smooth(T1-0.1f,T1+1.7f,t); return std::exp(mix(0.f,std::log(2.4f),a)+mix(0.f,std::log(8.f/2.4f),b)); }
  float W(int level,float t)const{ if(level==1) return Wcur(t); if(level<1) return 8; return 1; }
  static xf nest(float W){ return mkxf(rotY(BETA),v3(0,YAX*W,0),KSC*W); } // bottle frame -> sea inside it
  // ---- camera ----
  float lam0=0.27f,lam1=1.42f; double Lam(double t)const{ // integral of the zoom rate
    auto rate=[&](double x){return lam0+(lam1-lam0)*smooth(1.3f,3.1f,(float)x);}; if(t<=0) return lam0*t; double s=0; int n=64; for(int i=0;i<n;i++)s+=rate((i+0.5)*t/n); return s*t/n; }
  v3 P0{0.560f,0.108f,-0.050f}, E{0.0636f,0.0002f,0.004f}; float del=0.f;
  void init(){ // choose the depth of the target point so that the glass is crossed at T1
    double e=std::exp(-Lam(T1)); // (P0.x-Q.x)*e = E.x-Q.x
    float qx=(float)((E.x-P0.x*e)/(1-e)); Q=v3(qx,E.y-0.0012f,E.z); }
  v3 Q; v3 posA(float t)const{ double e=std::exp(-Lam(t)); return Q+(P0-Q)*(float)e; }
  static v3 spl(const std::vector<std::pair<float,v3>>&k,float t){ int n=(int)k.size(); int i=0; while(i<n-2&&t>k[i+1].first)i++; float t0=k[i].first,t1=k[i+1].first,h=t1-t0,x=(t-t0)/h; auto m=[&](int j){ if(j==0) return (k[1].second-k[0].second)/(k[1].first-k[0].first); if(j==n-1) return (k[n-1].second-k[n-2].second)/(k[n-1].first-k[n-2].first); return (k[j+1].second-k[j-1].second)/(k[j+1].first-k[j-1].first); }; if(x<0) return k[0].second+m(0)*(t-t0); if(x>1) return k[n-1].second+m(n-1)*(t-t1); float x2=x*x,x3=x2*x; return k[i].second*(2*x3-3*x2+1)+m(i)*(h*(x3-2*x2+x))+k[i+1].second*(-2*x3+3*x2)+m(i+1)*(h*(x3-x2)); }
  std::vector<std::pair<float,v3>> kB,kGB,kC,kGC; // position and gaze keys: world, ship
  std::vector<float> camY; // height of the flight over the real water, one value per film frame
  // the camera in the frame it lives in. frame: 0 ship frame (bottle at origin) of the cabin before the dive, 1 sea, 2 ship frame of the cabin after the window
  Cam cam(float t,int&frame)const{ t=wrap(t); Cam c; v3 up; v3 gaze; float fov; 
    xf N=nest(Wcur(t)); xf S=ship(t); v3 pA=posA(t); v3 dA; float fr=0.35f; // share of the ship's roll that the camera keeps
    auto shipUp=[&](float k){ return norm(mix(tmul(S.R,v3(0,1,0)),v3(0,1,0),k)); };
    if(t<T1){ frame=0; v3 tg(0,0.056f,-0.044f); v3 d0=norm(tg-P0); v3 look=N.ipt(v3(2,8.5f,0)); v3 d1=norm(look-pA); float k=smooth(0.2f,T1-0.6f,t); dA=norm(mix(d0,d1,k)); // gaze slides from the still life to the ship
      c.p=pA; gaze=dA; up=shipUp(mix(fr,1.f,smooth(1.0f,3.6f,t))); fov=mix(39.f,50.f,smooth(1.0f,T1,t)); c.foc=len(pA-v3(0,0,0))-0.02f*smooth(0.5f,2.5f,t); c.ap=mix(0.0052f,0.0f,smooth(0,3.4f,t)); if(t>3.0f){c.foc=std::max(c.foc,0.06f);} }
    else if(t<T2){ frame=1; v3 pB=spl(kB,t); if(!camY.empty()){ float yw=samp(camY,t); pB.y=mix(pB.y,yw,smooth(T1,T1+1.25f,t)); } v3 gB=spl(kGB,t); // sea; blend from the end of the dive and into the ship frame
      const float D=1.25f; if(t<T1+D){ const float h=1.f/120; v3 e1=nest(Wcur(T1)).pt(posA(T1)),e0=nest(Wcur(T1-h)).pt(posA(T1-h)); v3 dp=e1-spl(kB,T1),dv=(e1-e0)/h-(spl(kB,T1+h)-spl(kB,T1))/h; float x=(t-T1)/D,x2=x*x,x3=x2*x; pB+=dp*(2*x3-3*x2+1)+dv*(D*(x3-2*x2+x)); gB=mix(v3(2,8.5f,0),gB,smooth(T1,T1+D,t)); } // place and speed of the dive go on behind the glass
      float kc=smooth(8.7f,10.5f,t); v3 pC=S.pt(spl(kC,t)),gC=S.pt(spl(kGC,t)); c.p=mix(pB,pC,kc); gaze=norm(mix(gB,gC,smooth(8.9f,10.4f,t))-c.p); up=norm(mix(v3(0,1,0),S.R*shipUp(fr),kc)); fov=mix(50.f,47.f,smooth(T1,6.5f,t)); fov=mix(fov,46.f,smooth(9,T2,t)); c.foc=60; c.ap=0; }
    else { frame=2; v3 p=spl(kC,t),g=spl(kGC,t); float ka=smooth(13.3f,14.7f,t); v3 pa=posA(t-LOOP); v3 tg(0,0.056f,-0.044f); v3 d0=norm(tg-P0); c.p=mix(p,pa,ka); v3 dc=norm(g-c.p); gaze=norm(mix(dc,d0,ka)); up=shipUp(fr); fov=mix(46.f,39.f,smooth(T2,14.6f,t)); c.foc=len(c.p-mix(g,v3(0,0,0),smooth(12.f,14.f,t))); c.ap=mix(0.0008f,0.0052f,smooth(T2+0.2f,14.2f,t)); }
    v3 b=-gaze; v3 r=norm(cross(gaze,up)); v3 u=cross(r,gaze); float bank=0; if(t>T1&&t<T2) bank=0.10f*std::sin(PI*smooth(T1,T2,t))*0.6f; 
    if(bank!=0){ v3 r2=r*std::cos(bank)+u*std::sin(bank); u=u*std::cos(bank)-r*std::sin(bank); r=r2; } c.R=m3(r,u,b); c.th=std::tan(fov*PI/360); return c; }
};
