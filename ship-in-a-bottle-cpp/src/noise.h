// noise.h - 8 octaves of gradient noise at once (AVX2), with analytic gradient
#pragma once
#include "base.h"
FI __m256i vhash(__m256i x){
  x=_mm256_xor_si256(x,_mm256_srli_epi32(x,15)); x=_mm256_mullo_epi32(x,_mm256_set1_epi32(0x2c1b3c6d));
  x=_mm256_xor_si256(x,_mm256_srli_epi32(x,12)); x=_mm256_mullo_epi32(x,_mm256_set1_epi32(0x297a2d39));
  x=_mm256_xor_si256(x,_mm256_srli_epi32(x,15)); return x; }
// returns noise in about [-1,1]; dx,dy,dz = gradient wrt input coordinates
FI __m256 gnoise8(__m256 x,__m256 y,__m256 z,__m256i seed,__m256*gx=nullptr,__m256*gy=nullptr,__m256*gz=nullptr){
  __m256 fx=_mm256_floor_ps(x),fy=_mm256_floor_ps(y),fz=_mm256_floor_ps(z);
  __m256i ix=_mm256_cvtps_epi32(fx),iy=_mm256_cvtps_epi32(fy),iz=_mm256_cvtps_epi32(fz);
  x=_mm256_sub_ps(x,fx);y=_mm256_sub_ps(y,fy);z=_mm256_sub_ps(z,fz);
  const __m256i PX=_mm256_set1_epi32(0x1B873593),PY=_mm256_set1_epi32(0x19D699A5),PZ=_mm256_set1_epi32(0x0D8163BD);
  __m256i hx0=_mm256_mullo_epi32(ix,PX),hy0=_mm256_mullo_epi32(iy,PY),hz0=_mm256_xor_si256(_mm256_mullo_epi32(iz,PZ),seed);
  __m256i hz1=_mm256_xor_si256(_mm256_add_epi32(_mm256_mullo_epi32(iz,PZ),PZ),seed);
  __m256i hx1=_mm256_add_epi32(hx0,PX),hy1=_mm256_add_epi32(hy0,PY);
  const __m256 one=_mm256_set1_ps(1);
  auto grad=[&](__m256i h,__m256 dx,__m256 dy,__m256 dz,__m256&g0,__m256&g1,__m256&g2){
    h=vhash(h); const __m256i m=_mm256_set1_epi32(0x3ff); const __m256 k=_mm256_set1_ps(1.f/511.5f);
    g0=_mm256_fmsub_ps(_mm256_cvtepi32_ps(_mm256_and_si256(h,m)),k,one);
    g1=_mm256_fmsub_ps(_mm256_cvtepi32_ps(_mm256_and_si256(_mm256_srli_epi32(h,10),m)),k,one);
    g2=_mm256_fmsub_ps(_mm256_cvtepi32_ps(_mm256_and_si256(_mm256_srli_epi32(h,20),m)),k,one);
    return _mm256_fmadd_ps(g0,dx,_mm256_fmadd_ps(g1,dy,_mm256_mul_ps(g2,dz))); };
  __m256 x1=_mm256_sub_ps(x,one),y1=_mm256_sub_ps(y,one),z1=_mm256_sub_ps(z,one);
  auto H=[&](__m256i a,__m256i b,__m256i c){return _mm256_xor_si256(_mm256_add_epi32(a,b),c);};
  __m256 g[8][3];
  __m256 n000=grad(H(hx0,hy0,hz0),x,y,z,g[0][0],g[0][1],g[0][2]);
  __m256 n100=grad(H(hx1,hy0,hz0),x1,y,z,g[1][0],g[1][1],g[1][2]);
  __m256 n010=grad(H(hx0,hy1,hz0),x,y1,z,g[2][0],g[2][1],g[2][2]);
  __m256 n110=grad(H(hx1,hy1,hz0),x1,y1,z,g[3][0],g[3][1],g[3][2]);
  __m256 n001=grad(H(hx0,hy0,hz1),x,y,z1,g[4][0],g[4][1],g[4][2]);
  __m256 n101=grad(H(hx1,hy0,hz1),x1,y,z1,g[5][0],g[5][1],g[5][2]);
  __m256 n011=grad(H(hx0,hy1,hz1),x,y1,z1,g[6][0],g[6][1],g[6][2]);
  __m256 n111=grad(H(hx1,hy1,hz1),x1,y1,z1,g[7][0],g[7][1],g[7][2]);
  auto fade=[&](__m256 t){return _mm256_mul_ps(_mm256_mul_ps(_mm256_mul_ps(t,t),t),_mm256_fmadd_ps(t,_mm256_fmsub_ps(t,_mm256_set1_ps(6),_mm256_set1_ps(15)),_mm256_set1_ps(10)));};
  __m256 u=fade(x),v=fade(y),w=fade(z);
  auto L=[&](__m256 a,__m256 b,__m256 t){return _mm256_fmadd_ps(_mm256_sub_ps(b,a),t,a);};
  __m256 x00=L(n000,n100,u),x10=L(n010,n110,u),x01=L(n001,n101,u),x11=L(n011,n111,u);
  __m256 y0=L(x00,x10,v),y1_=L(x01,x11,v); __m256 r=L(y0,y1_,w);
  if(gx){
    auto dfade=[&](__m256 t){__m256 q=_mm256_mul_ps(t,_mm256_sub_ps(t,one));return _mm256_mul_ps(_mm256_set1_ps(30),_mm256_mul_ps(q,q));};
    __m256 du=dfade(x),dv=dfade(y),dw=dfade(z);
    auto T=[&](int c){ __m256 a=L(g[0][c],g[1][c],u),b=L(g[2][c],g[3][c],u),d=L(g[4][c],g[5][c],u),e=L(g[6][c],g[7][c],u); return L(L(a,b,v),L(d,e,v),w); };
    __m256 dxv=L(L(_mm256_sub_ps(n100,n000),_mm256_sub_ps(n110,n010),v),L(_mm256_sub_ps(n101,n001),_mm256_sub_ps(n111,n011),v),w);
    __m256 dyv=L(_mm256_sub_ps(x10,x00),_mm256_sub_ps(x11,x01),w); __m256 dzv=_mm256_sub_ps(y1_,y0);
    *gx=_mm256_fmadd_ps(du,dxv,T(0)); *gy=_mm256_fmadd_ps(dv,dyv,T(1)); *gz=_mm256_fmadd_ps(dw,dzv,T(2)); }
  return r; }
FI float hsum(__m256 v){ __m128 a=_mm_add_ps(_mm256_castps256_ps128(v),_mm256_extractf128_ps(v,1)); a=_mm_add_ps(a,_mm_movehl_ps(a,a)); a=_mm_add_ss(a,_mm_shuffle_ps(a,a,1)); return _mm_cvtss_f32(a); }
struct OctTab{ alignas(32) float f[8],a[8]; };
// octave tables: frequency lac^i, amplitude gain^i ; fw = footprint in units of the base wavelength (fades octaves away)
FI OctTab octs(int n,float lac,float gain,float fw){ OctTab o; float f=1,a=1; for(int i=0;i<8;i++){ float k=i<n?a:0; float ff=f*fw; k*= ff<0.35f?1.f:(ff>0.9f?0.f:(0.9f-ff)/0.55f); o.f[i]=f;o.a[i]=k; f*=lac;a*=gain; } return o; }
alignas(32) inline const float kOX[8]={0.f,17.13f,5.71f,31.7f,11.9f,47.3f,23.1f,3.77f};
alignas(32) inline const float kOY[8]={0.f,3.31f,29.7f,13.3f,41.1f,7.93f,19.7f,37.9f};
alignas(32) inline const float kOZ[8]={0.f,23.7f,11.3f,2.19f,33.9f,15.1f,43.3f,8.83f};
FI float fbm(v3 p,int n=6,float lac=2.03f,float gain=0.5f,float fw=0,u32 seed=0){
  OctTab o=octs(n,lac,gain,fw); __m256 f=_mm256_load_ps(o.f);
  __m256 r=gnoise8(_mm256_fmadd_ps(_mm256_set1_ps(p.x),f,_mm256_load_ps(kOX)),_mm256_fmadd_ps(_mm256_set1_ps(p.y),f,_mm256_load_ps(kOY)),_mm256_fmadd_ps(_mm256_set1_ps(p.z),f,_mm256_load_ps(kOZ)),_mm256_set1_epi32((int)hash32(seed+77)));
  return hsum(_mm256_mul_ps(r,_mm256_load_ps(o.a))); }
FI float fbmd(v3 p,v3&g,int n=6,float lac=2.03f,float gain=0.5f,float fw=0,u32 seed=0){
  OctTab o=octs(n,lac,gain,fw); __m256 f=_mm256_load_ps(o.f),a=_mm256_load_ps(o.a),gx,gy,gz;
  __m256 r=gnoise8(_mm256_fmadd_ps(_mm256_set1_ps(p.x),f,_mm256_load_ps(kOX)),_mm256_fmadd_ps(_mm256_set1_ps(p.y),f,_mm256_load_ps(kOY)),_mm256_fmadd_ps(_mm256_set1_ps(p.z),f,_mm256_load_ps(kOZ)),_mm256_set1_epi32((int)hash32(seed+77)),&gx,&gy,&gz);
  __m256 af=_mm256_mul_ps(a,f); g=v3(hsum(_mm256_mul_ps(gx,af)),hsum(_mm256_mul_ps(gy,af)),hsum(_mm256_mul_ps(gz,af)));
  return hsum(_mm256_mul_ps(r,a)); }
FI float noise1(v3 p,u32 seed=0){ return fbm(p,1,2,1,0,seed); }
FI float ridged(v3 p,int n=6,float lac=2.03f,float gain=0.5f,float fw=0,u32 seed=0){ // sum of 1-|n|
  OctTab o=octs(n,lac,gain,fw); __m256 f=_mm256_load_ps(o.f);
  __m256 r=gnoise8(_mm256_fmadd_ps(_mm256_set1_ps(p.x),f,_mm256_load_ps(kOX)),_mm256_fmadd_ps(_mm256_set1_ps(p.y),f,_mm256_load_ps(kOY)),_mm256_fmadd_ps(_mm256_set1_ps(p.z),f,_mm256_load_ps(kOZ)),_mm256_set1_epi32((int)hash32(seed+77)));
  r=_mm256_sub_ps(_mm256_set1_ps(1),_mm256_min_ps(_mm256_set1_ps(1),_mm256_mul_ps(_mm256_set1_ps(2.2f),_mm256_andnot_ps(_mm256_set1_ps(-0.f),r))));
  return hsum(_mm256_mul_ps(r,_mm256_load_ps(o.a))); }
// cellular noise: distance to nearest / second feature point, id of nearest
inline float worley(v3 p,float*f2=nullptr,u32*id=nullptr,int per=0){
  int ix=(int)std::floor(p.x),iy=(int)std::floor(p.y),iz=(int)std::floor(p.z); float b=9,b2=9; u32 bi=0;
  auto w=[&](int a){return per?((a%per)+per)%per:a;};
  for(int k=-1;k<=1;k++)for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){ int X=ix+i,Y=iy+j,Z=iz+k; u32 h=hash32((u32)w(X)*73856093u^(u32)w(Y)*19349663u^(u32)w(Z)*83492791u);
    v3 q(X+u2f(h),Y+u2f(hash32(h+1)),Z+u2f(hash32(h+2))); float d=len2(q-p); if(d<b){b2=b;b=d;bi=h;} else if(d<b2) b2=d; }
  if(f2)*f2=std::sqrt(b2); if(id)*id=bi; return std::sqrt(b); }
inline float worley2(float px,float py,float*f2=nullptr,u32*id=nullptr,int per=0,u32 seed=0,v3*cen=nullptr){
  int ix=(int)std::floor(px),iy=(int)std::floor(py); float b=9,b2=9; u32 bi=0; v3 bc;
  auto w=[&](int a){return per?((a%per)+per)%per:a;};
  for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){ int X=ix+i,Y=iy+j; u32 h=hash32((u32)w(X)*73856093u^(u32)w(Y)*19349663u^seed*83492791u);
    float qx=X+u2f(h),qy=Y+u2f(hash32(h+1)); float d=sq(qx-px)+sq(qy-py); if(d<b){b2=b;b=d;bi=h;bc=v3(qx,qy,0);} else if(d<b2) b2=d; }
  if(f2)*f2=std::sqrt(b2); if(id)*id=bi; if(cen)*cen=bc; return std::sqrt(b); }
