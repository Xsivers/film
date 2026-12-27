// materials.h - procedural surfaces: colour, roughness, relief. tc = texture space in metres (u along the grain)
#pragma once
#include "render.h"
struct Surf{ v3 alb{0.5f,0.5f,0.5f}; v3 f0{0.04f,0.04f,0.04f}; float rough=0.5f; float metal=0; float trans=0; float sheen=0; v3 emis; v3 bump; v3 bumpP; float coat=0; }; // bump: gradient of height in texture space, bumpP: in position space
struct HitS{ v3 p,ng,n,tc; u16 mat; u16 seed; float edge; v3 t1,t2,a1,a2; }; // t1,t2: tc-frame ; a1,a2: position-frame
static inline v3 so(u16 s,float k=10){ return v3(rnd1(s*3u+1)*k,rnd1(s*3u+2)*k,rnd1(s*3u+3)*k); }
struct Wood{ v3 dark,mid,light; float ring,ringAmp,fib,poreA,gloss,cx; };
static void wood(const HitS&h,const Wood&w,float fw,bool detail,Surf&s){ v3 o=so(h.seed,7.f); v3 q=h.tc+o; float rs=rnd1(h.seed*11u+5);
  float n1=fbm(v3(q.x*0.9f,q.y*5.f,q.z*5.f),3,2.1f,0.5f,fw*5); float cy=(rnd1(h.seed*7u+3)-0.5f)*0.30f*w.cx,cz=0.05f+0.18f*rnd1(h.seed*7u+4); float yy=h.tc.y+cy+0.020f*n1,zz=h.tc.z+cz+0.016f*n1; float r=std::sqrt(yy*yy+zz*zz); r+=0.0035f*fbm(v3(q.x*2.6f,q.y*22.f,q.z*22.f),2,2.1f,0.5f,fw*22); float x=r*w.ring; float f=fract(x); float ringFade=1-smooth(0.25f,0.8f,fw*w.ring); float late=smooth(0.15f,0.86f,f)*(1-smooth(0.90f,1.0f,f)); late=mix(0.42f,late,ringFade); float yr=0.7f+0.6f*rnd1((u32)std::floor(x)*131u+h.seed);
  float fib=0,por=0; v3 g; if(detail){ fib=fbmd(v3(q.x*9.f,q.y*330.f,q.z*330.f),g,3,2.3f,0.6f,fw*330); float pn=fbm(v3(q.x*26.f,q.y*760.f,q.z*760.f),2,2.f,0.5f,fw*760); por=smooth(0.12f,0.42f,pn)*(0.4f+0.6f*(1-late)); s.bump=v3(g.x*9.f,g.y*330.f,g.z*330.f)*(0.0000165f*w.fib); }
  float big=fbm(v3(q.x*1.7f,q.y*6.f,q.z*6.f+3),4,2.1f,0.55f,fw*6); float d=sat(0.44f+w.ringAmp*(late*yr-0.42f)+0.16f*fib+0.34f*big+(rs-0.5f)*0.34f); s.alb= d<0.5f? mix(w.light,w.mid,d*2):mix(w.mid,w.dark,d*2-1); s.alb*=1-w.poreA*por; s.rough=clampf(w.gloss+0.10f*fib+0.14f*big+0.12f*por,0.08f,0.95f); }
static void wear(const HitS&h,float amt,v3 col,Surf&s){ if(h.edge>0.12f){ float n=fbm(h.p*34.f,4)*0.6f+0.5f*fbm(h.p*6.f,2); float k=sat(amt*(0.55f+1.7f*n)); s.alb=mix(s.alb,col,k); s.rough=mix(s.rough,0.55f,k*0.6f);} }
static const v3 cBrass(0.86f,0.60f,0.27f),cGold(1.0f,0.71f,0.29f),cCopper(0.93f,0.55f,0.38f);
static void metalS(const HitS&h,v3 f0,float r0,float tarn,Surf&s,float fw,bool detail){ s.metal=1; float n=fbm(h.p*38.f+so(h.seed,3),5,2.1f,0.55f,fw*38); float m=fbm(h.p*7.f+so(h.seed,3),3); float k=sat(tarn*(0.5f+1.5f*n+0.9f*m)); s.f0=mix(f0,f0*v3(0.42f,0.34f,0.26f),k); s.rough=clampf(r0+0.20f*k+0.06f*n,0.07f,0.9f); if(detail){ v3 g; fbmd(h.p*210.f,g,3,2.2f,0.6f,fw*210); s.bumpP=g*0.0022f; } s.alb=v3(0,0,0); if(h.edge>0.12f){s.f0=mix(s.f0,f0,0.5f);s.rough*=0.8f;} }
static void matEval(const HitS&h,float fw,bool detail,Surf&s,const Scene&S,float time){ s=Surf(); v3 p=h.p; (void)time;
  static const Wood wDesk{{0.040f,0.0165f,0.0072f},{0.105f,0.043f,0.0165f},{0.205f,0.092f,0.036f},190,0.62f,0.55f,0.42f,0.20f,1.f};
  static const Wood wPanel{{0.034f,0.0165f,0.0080f},{0.092f,0.046f,0.021f},{0.170f,0.090f,0.042f},130,0.62f,1.0f,0.5f,0.42f,1.f};
  static const Wood wBeam{{0.030f,0.0150f,0.0080f},{0.078f,0.040f,0.020f},{0.135f,0.074f,0.038f},95,0.55f,1.6f,0.6f,0.60f,1.f};
  static const Wood wFloor{{0.050f,0.028f,0.015f},{0.125f,0.074f,0.040f},{0.215f,0.135f,0.075f},120,0.6f,1.5f,0.6f,0.55f,1.f};
  static const Wood wStand{{0.034f,0.0125f,0.0055f},{0.082f,0.029f,0.0115f},{0.135f,0.052f,0.020f},150,0.34f,0.55f,0.35f,0.20f,1.f};
  static const Wood wHull{{0.0150f,0.0110f,0.0085f},{0.036f,0.027f,0.020f},{0.068f,0.052f,0.038f},60,0.4f,3.f,0.5f,0.34f,1.f};
  static const Wood wDeck{{0.090f,0.070f,0.050f},{0.170f,0.135f,0.098f},{0.250f,0.205f,0.150f},90,0.5f,2.f,0.5f,0.35f,1.f};
  switch(h.mat){
    case M_DESK: { wood(h,wDesk,fw,detail,s); s.coat=1; float sc=fbm(v3(p.x*3.f,p.z*3.f,1.f),4); float ring=0; for(int k=0;k<3;k++){ v3 c(k==0?0.27f:(k==1?-0.05f:0.42f),0,k==0?0.235f:(k==1?-0.42f:-0.30f)); float r=std::hypot(p.x-c.x,p.z-c.z)-0.036f; ring=std::max(ring,(1-smooth(0.0010f,0.0032f,std::fabs(r)))*(0.4f+0.6f*sat(0.5f+1.6f*fbm(p*30.f,2)))); } s.alb=mix(s.alb,s.alb*0.45f,ring*0.7f); s.rough+=0.10f*sc+0.12f*ring; float scr=fbm(v3(p.x*24+p.z*9,p.z*520-p.x*160,2),2,2,0.5f,fw*520); if(detail&&scr>0.42f)s.rough+=0.16f; s.rough=clampf(s.rough,0.10f,0.7f); wear(h,0.55f,v3(0.27f,0.135f,0.060f),s); break; }
    case M_STAND: wood(h,wStand,fw,detail,s); s.coat=1; wear(h,0.35f,v3(0.33f,0.12f,0.045f),s); break;
    case M_OAK: case M_FRAMEW: wood(h,wPanel,fw,detail,s); s.coat=0.6f; s.rough*=0.85f; wear(h,0.5f,v3(0.23f,0.125f,0.06f),s); break;
    case M_PANEL: wood(h,wPanel,fw,detail,s); wear(h,0.35f,v3(0.19f,0.105f,0.05f),s); break;
    case M_BEAM: wood(h,wBeam,fw,detail,s); wear(h,0.5f,v3(0.17f,0.095f,0.05f),s); break;
    case M_FLOOR: wood(h,wFloor,fw,detail,s); wear(h,0.4f,v3(0.24f,0.155f,0.09f),s); break;
    case M_CHART: { float u=h.tc.x,v=h.tc.y; float X=(1-v),Y=u; v3 base(0.60f,0.465f,0.285f); float n=fbm(v3(X*5,Y*5,1),5),n2=fbm(v3(X*46,Y*46,4),4,2.1f,0.55f,fw*90); float ed=std::min(std::min(X,1-X),std::min(Y,1-Y)); float age=smooth(0.12f,0.0f,ed+0.05f*n); base=mix(base,v3(0.36f,0.225f,0.105f),0.75f*age); base*=1+0.16f*n+0.09f*n2; for(int k=1;k<3;k++){ float d=std::fabs(X-k/3.f+0.0012f*fbm(v3(Y*20,k*3.f,0),2)); base*=1-0.22f*fexp(-sq(d/0.0024f)); } { float d=std::fabs(Y-0.5f); base*=1-0.22f*fexp(-sq(d/0.0026f)); } float st=std::hypot(X-0.26f,(Y-0.80f)*0.84f)-0.052f; base*=1-0.30f*(1-smooth(0.0008f,0.0045f,std::fabs(st+0.003f*fbm(v3(X*30,Y*30,0),2))))-0.05f*(st<0);
        const ChartTex&T=gChart; if(T.w){ float x=X*T.w-0.5f,y=Y*T.h-0.5f; float ink=0,red=0; int R=std::max(0,(int)(fw*T.w/0.64f*0.5f)); if(R<1){ int i=(int)std::floor(x),j=(int)std::floor(y); float a=x-i,b=y-j; for(int k=0;k<4;k++){int ii=std::clamp(i+(k&1),0,T.w-1),jj=std::clamp(j+(k>>1),0,T.h-1);float w=((k&1)?a:1-a)*((k>>1)?b:1-b);ink+=w*T.ink[(size_t)jj*T.w+ii];red+=w*T.col[(size_t)jj*T.w+ii];} } else { R=std::min(R,4); float ws=0; for(int b=-R;b<=R;b++)for(int a=-R;a<=R;a++){int ii=std::clamp((int)x+a,0,T.w-1),jj=std::clamp((int)y+b,0,T.h-1);ink+=T.ink[(size_t)jj*T.w+ii];red+=T.col[(size_t)jj*T.w+ii];ws++;} ink/=ws;red/=ws; } ink/=255;red/=255; ink*=0.72f+0.5f*sat(0.5f+n2); v3 ic=mix(v3(0.055f,0.026f,0.012f),v3(0.36f,0.030f,0.015f),sat(red*1.5f)); base=mix(base,ic,sat(ink)); }
        s.alb=base; s.rough=0.62f; s.trans=0.12f; if(detail){ v3 g; fbmd(v3(p.x*160,p.z*160,p.y*50),g,4,2.1f,0.55f,fw*160); s.bumpP=v3(g.x,0,g.y)*0.016f; } break; }
    case M_PAPER: { float l=fbm(v3(p.y*900,p.x*3,p.z*3),2,2,0.5f,fw*900); s.alb=v3(0.52f,0.42f,0.27f)*(0.85f+0.4f*l); s.rough=0.8f; break; }
    case M_CARD: { float r=std::hypot(h.tc.z,0.f); (void)r; s.alb=v3(0.66f,0.58f,0.42f); s.rough=0.6f; break; }
    case M_BRASS: metalS(h,cBrass,0.17f,0.40f,s,fw,detail); break;
    case M_DARKBRASS: metalS(h,cBrass*0.7f,0.30f,0.8f,s,fw,detail); break;
    case M_COPPER: metalS(h,cCopper,0.22f,0.6f,s,fw,detail); break;
    case M_GOLD: metalS(h,cGold,0.20f,0.25f,s,fw,detail); break;
    case M_IRON: metalS(h,v3(0.32f,0.31f,0.30f),0.34f,0.6f,s,fw,detail); break;
    case M_WAX: { s.alb=v3(0.78f,0.66f,0.44f); s.rough=0.34f; s.trans=0.35f; float d=(CANDLE.y-0.0145f+0.0445f-0.045f)-p.y; (void)d; float dy=std::max(0.f,(DESKY+0.0475f)-p.y); s.emis=v3(1.0f,0.42f,0.11f)*(0.95f*fexp(-dy/0.0085f)+0.05f*fexp(-dy/0.03f)); break; }
    case M_CORK: s.alb=v3(0.34f,0.20f,0.10f)*(0.8f+0.6f*sat(0.5f+fbm(p*300.f,3))); s.rough=0.9f; break;
    case M_SEAL: { float n=fbm(p*60.f,4,2.1f,0.5f,fw*60); s.alb=v3(0.30f,0.022f,0.014f)*(0.9f+0.5f*n); s.rough=0.26f+0.12f*n; s.coat=1; break; }
    case M_LEATHER: { float f2; float d=worley(p*330.f,&f2); s.alb=v3(0.085f,0.034f,0.016f)*(0.7f+0.5f*sat((f2-d)*2)); s.rough=0.42f; break; }
    case M_VELVET: s.alb=v3(0.135f,0.012f,0.010f)*(1+0.3f*fbm(p*20.f,3)); s.rough=0.9f; s.sheen=0.6f; break;
    case M_BOOK: { static const v3 c[6]={{0.10f,0.026f,0.014f},{0.040f,0.050f,0.028f},{0.085f,0.050f,0.022f},{0.026f,0.032f,0.052f},{0.13f,0.075f,0.035f},{0.055f,0.018f,0.018f}}; s.alb=c[h.seed%6]*(0.85f+0.5f*fbm(p*70.f,4,2.1f,0.5f,fw*70)); s.rough=0.52f; wear(h,0.45f,v3(0.24f,0.14f,0.07f),s); break; }
    case M_TWINE: case M_ROPE: { float a=h.tc.x*(h.mat==M_TWINE?520.f:60.f)+h.tc.y*(h.mat==M_TWINE?700.f:80.f); float k=0.5f+0.5f*fsin(a*1.6f); s.alb=(h.mat==M_TWINE?v3(0.36f,0.245f,0.125f):v3(0.115f,0.088f,0.058f))*(0.55f+0.6f*k); s.rough=0.85f; break; }
    case M_INK: s.alb=v3(0.016f,0.012f,0.012f); s.rough=0.16f; s.coat=1; break;
    case M_BONE: s.alb=v3(0.62f,0.54f,0.40f); s.rough=0.4f; break;
    case M_FEATHER: s.alb=v3(0.62f,0.57f,0.48f)*(0.75f+0.35f*fsin(h.tc.x*900)); s.rough=0.8f; s.trans=0.35f; break;
    // ---- ship outside, wet
    case M_HULL: { wood(h,wHull,fw,detail,s); float y=h.tc.y*(1/0.235f); float fy=fract(y); float seam=std::min(fy,1-fy)*0.235f; float k=1-smooth(0.004f,0.013f+fw,seam); float row=std::floor(y); float jx=fract((h.tc.x+row*2.71f)/5.3f)*5.3f; float bj=1-smooth(0.004f,0.012f+fw,std::min(jx,5.3f-jx)); k=std::max(k,bj); float tint=0.72f+0.56f*rnd1((u32)(int)row*77u+(u32)(int)std::floor((h.tc.x+row*2.71f)/5.3f)*13u+h.seed); { float vis=1-smooth(0.022f,0.070f,fw); s.alb*=mix(1.f,tint,vis); k*=vis; } s.alb*=1-0.72f*k; float salt=sat(0.6f*fbm(v3(p.x*0.5f,p.y*2.2f,p.z*0.5f),5)-0.10f); s.alb=mix(s.alb,v3(0.16f,0.16f,0.15f),salt*0.35f); s.rough=clampf(s.rough+0.25f*k,0.16f,0.8f); break; }
    case M_TAR: { wood(h,wHull,fw,detail,s); s.alb*=0.75f; s.rough=0.38f; wear(h,0.35f,v3(0.10f,0.075f,0.05f),s); break; }
    case M_BAND: { wood(h,wHull,fw,detail,s); float n=fbm(p*1.7f,5); s.alb=mix(v3(0.36f,0.22f,0.075f),s.alb,sat(0.15f+0.9f*n)); s.rough=0.36f; break; }
    case M_PAINTED: { float n=fbm(p*2.3f,5); s.alb=mix(v3(0.12f,0.030f,0.020f),v3(0.05f,0.035f,0.025f),sat(0.3f+n)); s.rough=0.42f; break; }
    case M_STERNRED: { wood(h,wHull,fw,detail,s); float n=fbm(p*3.1f+so(h.seed,3),5,2.1f,0.55f,fw*3),n2=fbm(v3(p.x*9,p.y*2.2f,p.z*14.f),4,2.1f,0.5f,fw*14); float k=sat(0.80f-1.1f*std::max(0.f,n)-0.75f*std::max(0.f,n2)); v3 c=mix(v3(0.20f,0.030f,0.016f),v3(0.34f,0.075f,0.030f),sat(0.5f+n2)); s.alb=mix(s.alb*1.5f,c,k); s.rough=mix(0.42f,0.27f,k); wear(h,0.5f,v3(0.16f,0.10f,0.055f),s); break; }
    case M_GILD: { float n=fbm(p*9.f+so(h.seed,3),5,2.1f,0.55f,fw*9); s.metal=1; float k=sat(0.18f+1.5f*n); s.f0=mix(v3(1.0f,0.53f,0.185f),v3(0.13f,0.070f,0.032f),k); s.rough=0.30f+0.25f*k; s.alb=v3(0,0,0); break; }
    case M_DECK: { wood(h,wDeck,fw,detail,s); float y=h.tc.y/0.16f; float fy=fract(y); { float vis=1-smooth(0.012f,0.040f,fw); s.alb*=1-0.8f*vis*(1-smooth(0.004f,0.012f+fw,std::min(fy,1-fy)*0.16f))-0.10f*(1-vis); } s.rough=0.36f; break; }
    case M_MAST: { wood(h,wDeck,fw,detail,s); s.alb*=v3(0.62f,0.52f,0.42f); s.rough=0.36f; break; }
    case M_SAIL: { float n=fbm(v3(h.tc.x*0.7f,h.tc.y*0.35f,h.seed*0.1f),5); float seam=fract(h.tc.x/0.62f); float k=1-smooth(0.010f,0.022f+fw,std::min(seam,1-seam)*0.62f); s.alb=v3(0.44f,0.385f,0.295f)*(0.88f+0.75f*n)*(1-0.12f*k); float rf=h.tc.y; for(int q=0;q<2;q++){ float d=std::fabs(rf-(1.1f+1.0f*q)); s.alb*=1-0.14f*(1-smooth(0.03f,0.05f+fw,d)); } s.rough=0.75f; s.trans=0.62f*(1-0.6f*k); break; }
    case M_FLAG: { float x=h.tc.x,y=h.tc.y; float n=fbm(v3(x*3,y*3,1),4); s.alb=mix(v3(0.30f,0.022f,0.018f),v3(0.42f,0.36f,0.26f),smooth(0.02f,0.05f,std::fabs(fract(y*1.05f+0.02f)-0.5f)-0.20f)*0.0f)*(1+0.4f*n); s.rough=0.8f; s.trans=0.40f; break; }
    case M_BLACK: s.alb=v3(0.008f,0.008f,0.008f); s.rough=0.6f; break;
    case M_OILSKIN: s.alb=v3(0.085f,0.066f,0.030f)*(1+0.5f*fbm(p*8.f,3)); s.rough=0.24f; break;
    case M_SKIN: s.alb=v3(0.45f,0.28f,0.19f); break;
    case M_GLOWPANE: { float n=fbm(p*2.6f,3); s.alb=v3(0.1f,0.07f,0.04f); s.rough=0.12f; s.emis=v3(1.0f,0.50f,0.175f)*(0.42f+0.30f*n); break; }
    case M_LANTERN: s.alb=v3(0.3f,0.25f,0.2f); s.rough=0.2f; s.emis=v3(1.0f,0.52f,0.19f)*3.4f; break;
    case M_BOLT: s.alb=v3(0,0,0); s.emis=v3(0.72f,0.84f,1.0f); break;
    default: break; } (void)S; }
