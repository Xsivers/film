// post.h - from light to picture: bloom, film curve, vignette, grain
#pragma once
#include "render.h"
#include "image.h"
static inline float filmc(float x){ // own filmic curve: toe, straight part, soft shoulder
  x=std::max(0.f,x); float a=x*(2.45f*x+0.045f),b=x*(2.38f*x+0.62f)+0.155f; return sat(a/b); }
static inline v3 tone(v3 c){ // mix channels a little before the curve so that very bright light goes to white, not to a flat colour
  float m=0.085f; v3 q(c.x*(1-2*m)+c.y*m+c.z*m,c.y*(1-2*m)+c.x*m+c.z*m,c.z*(1-2*m)+c.x*m+c.y*m); v3 t(filmc(q.x),filmc(q.y),filmc(q.z)); float k=0.070f; float d=1/(1-3*k); v3 r((t.x*(1-k)-k*(t.y+t.z))*d+0*t.x,(t.y*(1-k)-k*(t.x+t.z))*d,(t.z*(1-k)-k*(t.x+t.y))*d); float l=lum(t); r=mix(t,r,0.85f*(1-smooth(0.75f,1.f,l))); return v3(sat(r.x),sat(r.y),sat(r.z)); }
static inline float srgb(float x){ return x<=0.0031308f?12.92f*x:1.055f*std::pow(x,1/2.4f)-0.055f; }
static void blurH(std::vector<v3>&a,int w,int h,float s,int th){ int R=std::max(1,(int)std::ceil(s*2.6f)); std::vector<float> k(R+1); float sum=0; for(int i=0;i<=R;i++){k[i]=std::exp(-i*i/(2*s*s));sum+=i?2*k[i]:k[i];} for(auto&x:k)x/=sum;
  #pragma omp parallel for schedule(static) num_threads(th)
  for(int y=0;y<h;y++){ std::vector<v3> t(w); for(int x=0;x<w;x++){v3 c=a[(size_t)y*w+x]*k[0]; for(int i=1;i<=R;i++)c+=(a[(size_t)y*w+std::max(0,x-i)]+a[(size_t)y*w+std::min(w-1,x+i)])*k[i]; t[x]=c;} std::copy(t.begin(),t.end(),a.begin()+(size_t)y*w);} }
static void transposeV(std::vector<v3>&a,int w,int h){ std::vector<v3> b(a.size()); for(int y=0;y<h;y++)for(int x=0;x<w;x++)b[(size_t)x*h+y]=a[(size_t)y*w+x]; a.swap(b); }
static void bloom(std::vector<v3>&c,int w,int h,int th){ // energy spread over several octaves, computed on quarter pictures
  int W=(w+3)/4,H=(h+3)/4; std::vector<v3> s((size_t)W*H); for(int y=0;y<H;y++)for(int x=0;x<W;x++){v3 a;int n=0;for(int j=0;j<4;j++)for(int i=0;i<4;i++){int X=x*4+i,Y=y*4+j;if(X<w&&Y<h){a+=vmin(c[(size_t)Y*w+X],v3(40.f));n++;}}s[(size_t)y*W+x]=a/(float)std::max(1,n);} float u=W/270.f; float sg[4]={1.1f,3.6f,11.f,34.f},wt[4]={0.030f,0.020f,0.013f,0.009f}; std::vector<v3> acc((size_t)W*H); for(int k=0;k<4;k++){ std::vector<v3> t=s; blurH(t,W,H,sg[k]*u,th); transposeV(t,W,H); blurH(t,H,W,sg[k]*u,th); transposeV(t,H,W); v3 tint=mix(v3(1,1,1),v3(1.12f,0.98f,0.86f),k/3.f); for(size_t i=0;i<acc.size();i++)acc[i]+=t[i]*tint*wt[k]; }
  #pragma omp parallel for schedule(static) num_threads(th)
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){ float fx=(x+0.5f)/4-0.5f,fy=(y+0.5f)/4-0.5f; int i=(int)std::floor(fx),j=(int)std::floor(fy); fx-=i;fy-=j; auto G=[&](int a,int b){return acc[(size_t)std::clamp(b,0,H-1)*W+std::clamp(a,0,W-1)];}; v3 b=mix(mix(G(i,j),G(i+1,j),fx),mix(G(i,j+1),G(i+1,j+1),fx),fy); c[(size_t)y*w+x]=c[(size_t)y*w+x]*0.93f+b; } }
static inline u32 q3(int x,int y){return hash2((u32)x*3u+1,(u32)y*7u+3);}
static void finish(Frame&F,std::vector<u8>&out,float expo,int frame,int th){ int w=F.w,h=F.h; out.resize((size_t)w*h*3); bloom(F.col,w,h,th);
  #pragma omp parallel for schedule(static) num_threads(th)
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){ v3 c=F.col[(size_t)y*w+x]*expo; float dx=(x+0.5f)/w-0.5f,dy=((y+0.5f)/h-0.5f); float r=dx*dx*1.3f+dy*dy*1.0f; c*=1-0.62f*smooth(0.10f,0.62f,r); c=tone(c); float g=0; { u32 q=hash2(hash2(x,y),frame*977u+5); g=(u2f(q)+u2f(hash32(q+1))-1); } float l=lum(c); for(int k=0;k<3;k++){ float v=srgb(c[k])+g*(0.0125f*(0.45f+0.55f*(1-l)))+(u2f(hash2(q3(x,y),k+frame*3))-0.5f)/255.f; out[((size_t)y*w+x)*3+k]=(u8)(sat(v)*255+0.5f); } } }
