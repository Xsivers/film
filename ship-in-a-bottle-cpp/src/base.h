// base.h - vectors, matrices, small helpers. Everything here is written for this film.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <string>
#include <array>
#include <algorithm>
#include <functional>
#include <immintrin.h>
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t; using i32=int32_t;
constexpr float PI=3.14159265358979f, TAU=6.28318530717959f;
constexpr float INF=1e30f;
#define FI inline __attribute__((always_inline))

struct v3{
  float x,y,z;
  FI v3():x(0),y(0),z(0){}
  FI v3(float a,float b,float c):x(a),y(b),z(c){}
  FI explicit v3(float a):x(a),y(a),z(a){}
  FI float& operator[](int i){return (&x)[i];}
  FI float operator[](int i)const{return (&x)[i];}
};
FI v3 operator+(v3 a,v3 b){return{a.x+b.x,a.y+b.y,a.z+b.z};}
FI v3 operator-(v3 a,v3 b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
FI v3 operator*(v3 a,v3 b){return{a.x*b.x,a.y*b.y,a.z*b.z};}
FI v3 operator/(v3 a,v3 b){return{a.x/b.x,a.y/b.y,a.z/b.z};}
FI v3 operator*(v3 a,float s){return{a.x*s,a.y*s,a.z*s};}
FI v3 operator*(float s,v3 a){return{a.x*s,a.y*s,a.z*s};}
FI v3 operator/(v3 a,float s){float r=1.f/s;return{a.x*r,a.y*r,a.z*r};}
FI v3 operator-(v3 a){return{-a.x,-a.y,-a.z};}
FI v3& operator+=(v3&a,v3 b){a.x+=b.x;a.y+=b.y;a.z+=b.z;return a;}
FI v3& operator-=(v3&a,v3 b){a.x-=b.x;a.y-=b.y;a.z-=b.z;return a;}
FI v3& operator*=(v3&a,v3 b){a.x*=b.x;a.y*=b.y;a.z*=b.z;return a;}
FI v3& operator*=(v3&a,float s){a.x*=s;a.y*=s;a.z*=s;return a;}
FI float dot(v3 a,v3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
FI v3 cross(v3 a,v3 b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
FI float len2(v3 a){return dot(a,a);}
FI float len(v3 a){return std::sqrt(dot(a,a));}
FI v3 norm(v3 a){float l=dot(a,a);return l>1e-30f?a*(1.f/std::sqrt(l)):v3(0,1,0);}
FI float maxc(v3 a){return std::max(a.x,std::max(a.y,a.z));}
FI float minc(v3 a){return std::min(a.x,std::min(a.y,a.z));}
FI v3 vmin(v3 a,v3 b){return{std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};}
FI v3 vmax(v3 a,v3 b){return{std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};}
FI v3 vabs(v3 a){return{std::fabs(a.x),std::fabs(a.y),std::fabs(a.z)};}
FI float lum(v3 c){return 0.2126f*c.x+0.7152f*c.y+0.0722f*c.z;}
FI float mix(float a,float b,float t){return a+(b-a)*t;}
FI v3 mix(v3 a,v3 b,float t){return a+(b-a)*t;}
FI float clampf(float x,float a,float b){return x<a?a:(x>b?b:x);}
FI float sat(float x){return x<0?0:(x>1?1:x);}
FI float smooth(float a,float b,float x){float t=sat((x-a)/(b-a));return t*t*(3-2*t);}
FI float smoother(float a,float b,float x){float t=sat((x-a)/(b-a));return t*t*t*(t*(t*6-15)+10);}
FI float sq(float x){return x*x;}
FI float fract(float x){return x-std::floor(x);}
// own sine, exponent and arc tangent for float: the library of the compiler computes them in 80 bits, which was a quarter of a frame (seen in the profiler)
FI float fexp(float x){ x=x<-87.f?-87.f:(x>88.f?88.f:x); float y=x*1.44269504f; float k=std::floor(y+0.5f); float f=y-k; float p=1.f+f*(0.693147181f+f*(0.240226507f+f*(0.0555041087f+f*(0.00961812911f+f*(0.00133335581f+f*0.000154035304f))))); int e=((int)k+127)<<23; float m; std::memcpy(&m,&e,4); return p*m; }
FI float fsin(float x){ float k=std::floor(x*0.318309886f+0.5f); float r=((x-k*3.140625f)-k*9.67502593994140625e-4f)-k*1.509957990978376432e-7f; float q=r*r; float p=r+r*q*(-0.166666597f+q*(0.00833307858f+q*(-0.000198106907f+q*2.60831598e-06f))); return ((int)k&1)?-p:p; }
FI float fcos(float x){ return fsin(x+1.57079633f); }
FI float fatan(float x){ float a=std::fabs(x); bool inv=a>1; float z=inv?1/a:a; float q=z*z; float p=z*(0.99997726f+q*(-0.33262347f+q*(0.19354346f+q*(-0.11643287f+q*(0.05265332f+q*-0.01172120f))))); if(inv) p=1.57079633f-p; return x<0?-p:p; }
FI v3 vexp(v3 a){return{fexp(a.x),fexp(a.y),fexp(a.z)};}
FI v3 vpow(v3 a,float p){return{std::pow(std::max(a.x,0.f),p),std::pow(std::max(a.y,0.f),p),std::pow(std::max(a.z,0.f),p)};}
FI v3 reflect(v3 d,v3 n){return d-n*(2*dot(d,n));}
FI bool finite3(v3 a){ float s=a.x+a.y+a.z; u32 b; std::memcpy(&b,&s,4); return (b&0x7f800000u)!=0x7f800000u; }
// refract: d incoming (unit), n against d, eta = n1/n2
FI bool refract(v3 d,v3 n,float eta,v3&o){
  float c=-dot(d,n); float k=1-eta*eta*(1-c*c); if(k<0) return false;
  o=norm(d*eta+n*(eta*c-std::sqrt(k))); return true; }
FI float fresnelDiel(float ci,float n1,float n2){
  ci=std::min(std::fabs(ci),1.f); float e=n1/n2; float s2=e*e*(1-ci*ci); if(s2>=1) return 1;
  float ct=std::sqrt(1-s2);
  float a=(n1*ci-n2*ct)/(n1*ci+n2*ct), b=(n1*ct-n2*ci)/(n1*ct+n2*ci); return 0.5f*(a*a+b*b); }
FI void basis(v3 n,v3&t,v3&b){ // Duff et al.
  float s=std::copysign(1.f,n.z); float a=-1.f/(s+n.z); float c=n.x*n.y*a;
  t=v3(1+s*n.x*n.x*a,s*c,-s*n.x); b=v3(c,s+n.y*n.y*a,-n.y); }

struct m3{ v3 a,b,c; // columns
  m3():a(1,0,0),b(0,1,0),c(0,0,1){}
  m3(v3 A,v3 B,v3 C):a(A),b(B),c(C){} };
FI v3 operator*(const m3&m,v3 v){return m.a*v.x+m.b*v.y+m.c*v.z;}
FI v3 tmul(const m3&m,v3 v){return{dot(m.a,v),dot(m.b,v),dot(m.c,v)};} // transpose * v
FI m3 operator*(const m3&m,const m3&n){return m3(m*n.a,m*n.b,m*n.c);}
FI m3 transpose(const m3&m){return m3(v3(m.a.x,m.b.x,m.c.x),v3(m.a.y,m.b.y,m.c.y),v3(m.a.z,m.b.z,m.c.z));}
inline m3 rotAxis(v3 u,float ang){ u=norm(u); float c=std::cos(ang),s=std::sin(ang),k=1-c;
  return m3(v3(c+u.x*u.x*k,u.y*u.x*k+u.z*s,u.z*u.x*k-u.y*s),
            v3(u.x*u.y*k-u.z*s,c+u.y*u.y*k,u.z*u.y*k+u.x*s),
            v3(u.x*u.z*k+u.y*s,u.y*u.z*k-u.x*s,c+u.z*u.z*k)); }
inline m3 rotX(float a){return rotAxis({1,0,0},a);} inline m3 rotY(float a){return rotAxis({0,1,0},a);} inline m3 rotZ(float a){return rotAxis({0,0,1},a);}
inline m3 fromTo(v3 a,v3 b){ a=norm(a);b=norm(b); v3 c=cross(a,b); float s=len(c),d=dot(a,b);
  if(s<1e-6f){ if(d>0) return m3(); v3 t,q; basis(a,t,q); return rotAxis(t,PI);} return rotAxis(c,std::atan2(s,d)); }

struct quat{ float w=1,x=0,y=0,z=0; };
inline quat toQuat(const m3&m){ // columns a,b,c
  float m00=m.a.x,m10=m.a.y,m20=m.a.z,m01=m.b.x,m11=m.b.y,m21=m.b.z,m02=m.c.x,m12=m.c.y,m22=m.c.z; quat q; float tr=m00+m11+m22;
  if(tr>0){float s=std::sqrt(tr+1)*2;q={0.25f*s,(m21-m12)/s,(m02-m20)/s,(m10-m01)/s};}
  else if(m00>m11&&m00>m22){float s=std::sqrt(1+m00-m11-m22)*2;q={(m21-m12)/s,0.25f*s,(m01+m10)/s,(m02+m20)/s};}
  else if(m11>m22){float s=std::sqrt(1+m11-m00-m22)*2;q={(m02-m20)/s,(m01+m10)/s,0.25f*s,(m12+m21)/s};}
  else{float s=std::sqrt(1+m22-m00-m11)*2;q={(m10-m01)/s,(m02+m20)/s,(m12+m21)/s,0.25f*s};}
  return q; }
inline m3 toMat(quat q){ float n=1/std::sqrt(q.w*q.w+q.x*q.x+q.y*q.y+q.z*q.z); q.w*=n;q.x*=n;q.y*=n;q.z*=n;
  float x=q.x,y=q.y,z=q.z,w=q.w;
  return m3(v3(1-2*(y*y+z*z),2*(x*y+z*w),2*(x*z-y*w)),v3(2*(x*y-z*w),1-2*(x*x+z*z),2*(y*z+x*w)),v3(2*(x*z+y*w),2*(y*z-x*w),1-2*(x*x+y*y))); }
inline quat slerp(quat a,quat b,float t){ float d=a.w*b.w+a.x*b.x+a.y*b.y+a.z*b.z; if(d<0){b={-b.w,-b.x,-b.y,-b.z};d=-d;}
  float ka,kb; if(d>0.9995f){ka=1-t;kb=t;} else {float th=std::acos(d),s=std::sin(th);ka=std::sin((1-t)*th)/s;kb=std::sin(t*th)/s;}
  return {a.w*ka+b.w*kb,a.x*ka+b.x*kb,a.y*ka+b.y*kb,a.z*ka+b.z*kb}; }

// similarity transform: p' = s*R*p + t
struct xf{ m3 R; v3 t; float s=1;
  FI v3 pt(v3 p)const{return (R*p)*s+t;}
  FI v3 dir(v3 d)const{return R*d;}
  FI v3 ipt(v3 p)const{return tmul(R,p-t)*(1.f/s);}
  FI v3 idir(v3 d)const{return tmul(R,d);} };
inline xf operator*(const xf&a,const xf&b){ xf r; r.R=a.R*b.R; r.s=a.s*b.s; r.t=a.pt(b.t); return r; } // a after b
inline xf mkxf(m3 R,v3 t,float s=1){xf r;r.R=R;r.t=t;r.s=s;return r;}

struct box3{ v3 lo{INF,INF,INF},hi{-INF,-INF,-INF};
  FI void add(v3 p){lo=vmin(lo,p);hi=vmax(hi,p);} FI void add(const box3&b){lo=vmin(lo,b.lo);hi=vmax(hi,b.hi);}
  FI float area()const{v3 d=hi-lo; if(d.x<0) return 0; return 2*(d.x*d.y+d.y*d.z+d.z*d.x);} };
FI bool hitBox(const box3&b,v3 o,v3 id,float tmax,float&t0,float&t1){
  v3 a=(b.lo-o)*id,c=(b.hi-o)*id; v3 mn=vmin(a,c),mx=vmax(a,c); t0=std::max(maxc(mn),0.f); t1=std::min(minc(mx),tmax); return t0<=t1; }
FI v3 safeInv(v3 d){ auto f=[](float x){return 1.f/(std::fabs(x)<1e-12f?std::copysign(1e-12f,x):x);}; return{f(d.x),f(d.y),f(d.z)}; }

// ---- hashing / random ----
FI u32 hash32(u32 x){ x^=x>>16; x*=0x7feb352dU; x^=x>>15; x*=0x846ca68bU; x^=x>>16; return x; }
FI u32 hash2(u32 a,u32 b){return hash32(a*0x9E3779B1u ^ hash32(b+0x85ebca6bu));}
FI float u2f(u32 x){return (x>>8)*(1.f/16777216.f);}
FI float rnd1(u32 seed){return u2f(hash32(seed));}
struct Rng{ u32 s; Rng(u32 seed=1):s(hash32(seed)|1){} FI u32 next(){ s=s*747796405u+2891336453u; u32 w=((s>>((s>>28)+4))^s)*277803737u; return (w>>22)^w; } FI float f(){return u2f(next());} FI float f(float a,float b){return a+(b-a)*f();}
  float gauss(){ float u=std::max(f(),1e-7f),v=f(); return std::sqrt(-2*std::log(u))*std::cos(TAU*v);} };
