// ocean.h - the sea: spectrum, own FFT, choppy waves baked to a height grid, foam history, ray intersection
#pragma once
#include "base.h"
#include "noise.h"
#include <omp.h>
constexpr float LOOP=15.f; constexpr int FPS=30, NFR=450;

struct FFT2{ // N x N complex, split arrays; inverse transform (sign +) without scaling
  int N,lg; std::vector<float> tr,ti; std::vector<int> br;
  FFT2(int n=0){ if(n) init(n);} void init(int n){ N=n;lg=0;while((1<<lg)<n)lg++; tr.resize(n/2);ti.resize(n/2);br.resize(n); for(int i=0;i<n/2;i++){tr[i]=std::cos(TAU*i/n);ti[i]=std::sin(TAU*i/n);} for(int i=0;i<n;i++){int r=0;for(int b=0;b<lg;b++)if(i>>b&1)r|=1<<(lg-1-b);br[i]=r;} }
  void cols(float*re,float*im,int th){ constexpr int B=16; const int N=this->N;
    #pragma omp parallel for schedule(static) num_threads(th)
    for(int x0=0;x0<N;x0+=B){ std::vector<float> wr((size_t)N*B),wi((size_t)N*B); for(int y=0;y<N;y++){ memcpy(&wr[(size_t)br[y]*B],re+(size_t)y*N+x0,B*4); memcpy(&wi[(size_t)br[y]*B],im+(size_t)y*N+x0,B*4);} 
      for(int s=1;s<=lg;s++){ int m=1<<s,h=m/2,st=N/m; for(int k=0;k<N;k+=m)for(int j=0;j<h;j++){ const float c=tr[j*st],d=ti[j*st]; float*ar=&wr[(size_t)(k+j)*B],*ai=&wi[(size_t)(k+j)*B],*br_=&wr[(size_t)(k+j+h)*B],*bi=&wi[(size_t)(k+j+h)*B];
        for(int q=0;q<B;q++){ float xr=br_[q]*c-bi[q]*d,xi=br_[q]*d+bi[q]*c; br_[q]=ar[q]-xr;bi[q]=ai[q]-xi;ar[q]+=xr;ai[q]+=xi; } } }
      for(int y=0;y<N;y++){ memcpy(re+(size_t)y*N+x0,&wr[(size_t)y*B],B*4); memcpy(im+(size_t)y*N+x0,&wi[(size_t)y*B],B*4);} } }
  void transp(float*a,int th){ constexpr int B=16; const int N=this->N;
    #pragma omp parallel for schedule(dynamic) num_threads(th)
    for(int i=0;i<N;i+=B)for(int j=i;j<N;j+=B)for(int y=i;y<i+B;y++)for(int x=(i==j?y+1:j);x<j+B;x++)std::swap(a[(size_t)y*N+x],a[(size_t)x*N+y]); }
  void run(float*re,float*im,int th){ cols(re,im,th);transp(re,th);transp(im,th);cols(re,im,th);transp(re,th);transp(im,th); } };

struct Cascade{ int N; float L; std::vector<float> h0r,h0i; std::vector<float> om; // quantised frequency
  std::vector<float> h,dx,dz; };

struct SeaCell{ i32 pad; };
struct Ocean{
  // tunables
  float L1=256,L2=32,L3=8; float chop=1.05f; float Hs=6.2f; float lamP=54.f; v3 wdir=norm(v3(-0.93f,0,0.36f)); float ox=0,oz=0; float tshift=0; // tile offset and time shift chosen by search
  int threads=4; u32 seed=11;
  Cascade c1,c2,c3; FFT2 f1024,f512,f256;
  static constexpr int G=2048; static constexpr float CS=0.125f; // baked grid 256 m
  std::vector<float> H; struct S4{int16_t sx,sz,dx,dz;}; std::vector<S4> S; std::vector<u8> foam; // G*G
  std::vector<int16_t> mx[12],mn[12]; int nl=0; float hmax=8,hmin=-8;
  struct SM{int16_t sx,sz,v;}; std::vector<SM> sm[12]; // slope mips of the baked grid (level 1..)
  std::vector<SM> r3[10]; // ripple slopes mips (512,256,...)
  static constexpr int LN=1024; // foam net texture, 16 m tile
  std::vector<u8> foamMovie; // 450 x 512 x 512 (param space), loaded frame only
  std::vector<u8> foamFr; int foamN=512;
  // ---- spectrum ----
  static float spec(float k,float kp){ if(k<1e-5f) return 0; float r=kp/k; float pm=std::exp(-1.25f*r*r)/(k*k*k*k); float w=std::sqrt(k/kp); float sg=w<1?0.07f:0.09f; float pk=std::pow(2.6f,std::exp(-sq(w-1)/(2*sg*sg))); return pm*pk; }
  void initC(Cascade&c,int N,float L,float kmin,float kmax,float kp,float spread,u32 sd,float scale){
    c.N=N;c.L=L;c.h0r.assign((size_t)N*N,0);c.h0i.assign((size_t)N*N,0);c.om.assign((size_t)N*N,0); float wa=std::atan2(wdir.z,wdir.x);
    for(int j=0;j<N;j++)for(int i=0;i<N;i++){ int m=i<N/2?i:i-N,n=j<N/2?j:j-N; float kx=TAU*m/L,kz=TAU*n/L,k=std::sqrt(kx*kx+kz*kz); size_t q=(size_t)j*N+i; float w=std::sqrt(9.81f*k*(1+sq(k/370.f))); float w0=TAU/LOOP; c.om[q]=std::max(1.f,std::round(w/w0))*w0; if(k<kmin||k>=kmax||m==-N/2||n==-N/2) continue;
      float th=std::atan2(kz,kx)-wa; th=std::atan2(std::sin(th),std::cos(th)); float sp=spread/(1+0.6f*std::max(0.f,std::log2(k/kp))); float D=std::pow(std::max(0.f,std::cos(th*0.5f)),2*sp)*std::sqrt(sp+0.5f); D+=0.012f;
      Rng r(hash2(hash2((u32)(m+5000),(u32)(n+5000)),sd)); float A=std::sqrt(spec(k,kp)*D)*scale*(TAU/L); c.h0r[q]=r.gauss()*A*0.7071f;c.h0i[q]=r.gauss()*A*0.7071f; } }
  void evalC(Cascade&c,FFT2&f,float t,int th){ int N=c.N; size_t M=(size_t)N*N; std::vector<float> ar(M),ai(M),br(M),bi(M);
    #pragma omp parallel for schedule(static) num_threads(th)
    for(int j=0;j<N;j++)for(int i=0;i<N;i++){ size_t q=(size_t)j*N+i,p=(size_t)((N-j)%N)*N+(N-i)%N; int m=i<N/2?i:i-N,n=j<N/2?j:j-N; float kx=(float)m,kz=(float)n,k=std::sqrt(kx*kx+kz*kz); if(k<0.5f){ar[q]=ai[q]=br[q]=bi[q]=0;continue;} kx/=k;kz/=k;
      float a=c.om[q]*t,cs=std::cos(a),sn=std::sin(a); float hr=c.h0r[q]*cs+c.h0i[q]*sn + c.h0r[p]*cs+c.h0i[p]*sn*1.f, hi=c.h0i[q]*cs-c.h0r[q]*sn - (c.h0i[p]*cs-c.h0r[p]*sn);
      ar[q]=hr*(1-kx);ai[q]=hi*(1-kx); br[q]=-hi*kz;bi[q]=hr*kz; }
    f.run(ar.data(),ai.data(),th);f.run(br.data(),bi.data(),th); c.h.swap(ar);c.dx.swap(ai);c.dz.swap(br); }
  // h(k,t)=h0(k)e^{-iwt}+conj(h0(-k))e^{iwt}
  FI static float bil(const std::vector<float>&a,int N,float x,float y){ float fx=std::floor(x),fy=std::floor(y); int i=(int)fx&(N-1),j=(int)fy&(N-1),i1=(i+1)&(N-1),j1=(j+1)&(N-1); x-=fx;y-=fy; const float*r0=&a[(size_t)j*N],*r1=&a[(size_t)j1*N]; return (r0[i]*(1-x)+r0[i1]*x)*(1-y)+(r1[i]*(1-x)+r1[i1]*x)*y; }
  void init(){ f1024.init(1024);f512.init(512);f256.init(256); float kp=TAU/lamP; float kc=TAU/3.2f; // split wavelength 3.2 m
    initC(c1,1024,L1,0,kc,kp,9,seed,1); evalC(c1,f1024,0,threads); double s=0; for(float x:c1.h)s+=x*x; float sd=(float)std::sqrt(s/c1.h.size()); float sc=Hs/4/sd; for(auto&x:c1.h0r)x*=sc; for(auto&x:c1.h0i)x*=sc;
    initC(c2,512,L2,kc,TAU/0.28f,kp,3,seed+1,sc*1.15f); initC(c3,512,L3,TAU/0.28f,TAU/0.035f,kp,2,seed+2,sc*1.05f); makeLace(); }
  std::vector<float> lc[3]; static constexpr int LP[3]={13,19,25}; static constexpr float TL[3]={16.f,8.f,4.f}; // cells per tile, tile size in metres
  void makeLace(){ for(int o=0;o<3;o++){ auto&L=lc[o]; L.resize((size_t)LN*LN);
    #pragma omp parallel for schedule(dynamic,8) num_threads(threads)
    for(int j=0;j<LN;j++)for(int i=0;i<LN;i++){ float u=(float)i/LN,v=(float)j/LN; auto pn=[&](float f,u32 s){ float a=TAU*u,b=TAU*v; return fbm(v3(std::cos(a)*f+s*3.1f,std::sin(a)*f+std::cos(b)*f*0.77f,std::sin(b)*f),4,2.1f,0.55f,0,s); };
      float k=1.f; float wx=u+k*(0.022f*pn(2.3f,1)+0.012f*pn(8.f,2)),wy=v+k*(0.022f*pn(2.3f,3)+0.012f*pn(8.f,4)); float f2; float d=worley2(wx*LP[o],wy*LP[o],&f2,nullptr,LP[o],o*7+3); float e=(f2-d)*(0.85f+0.5f*pn(5.f,7+o)); L[(size_t)j*LN+i]=e; }
    std::vector<std::pair<float,u32>> q(L.size()); for(size_t i=0;i<q.size();i++)q[i]={L[i],(u32)i}; std::sort(q.begin(),q.end()); for(size_t i=0;i<q.size();i++)L[q[i].second]=(float)i/q.size(); } }
  // foam cover for the amount f at water parcel (x,z); fw = footprint; every scale turns into its mean when it gets smaller than a pixel
  float foamC(float x,float z,float f,float fw)const{ if(f<0.02f) return 0; { float s1=fsin(x*1.9f+0.7f*fsin(z*1.3f)),s2=fsin(z*2.3f+0.9f*fsin(x*1.1f+2)),s3=fsin(x*5.7f+z*3.1f+1.5f*s2),s4=fsin(z*6.3f-x*2.7f+1.5f*s1); x+=0.085f*s2+0.030f*s4; z+=0.085f*s1+0.030f*s3; } float a=(x*wdir.x+z*wdir.z)*0.95f,b=(-x*wdir.z+z*wdir.x)*1.55f; const float hh[3]={sat(1.22f*std::pow(f,0.85f)-0.03f),sat(1.30f*f+0.13f),sat(1.35f*f+0.30f)}; float c=1; for(int o=0;o<3;o++){ float cell=TL[o]/LP[o]*0.70f; float k=smooth(0.18f,0.75f,fw/cell); float m=hh[o]; if(k<1){ float e=bil(lc[o],LN,a*(LN/TL[o]),b*(LN/TL[o])); float sf=0.10f+2.3f*fw/cell; float q=sat((hh[o]-e)/sf+0.5f*std::min(1.f,hh[o]*8)); q=q*q*(3-2*q); m=mix(q,m,k);} c*=m; } return c*sat(f*12.f-0.25f); }
  float foamR(float x,float z,float fw)const{ float a=(x*wdir.x+z*wdir.z)*0.80f,b=(-x*wdir.z+z*wdir.x)*0.98f; float r=0; const float w[3]={0.50f,0.32f,0.18f}; for(int o=0;o<3;o++){ float cell=TL[o]/LP[o]; float k=1-smooth(0.2f,0.7f,fw/cell); if(k>0){ float e=bil(lc[o],LN,(a+5.3f)*(LN/TL[o]),(b+2.1f)*(LN/TL[o])); r+=w[o]*k*(0.5f-e); } } return r; }
  // displaced surface of cascade 1 seen in world space: find parameter point
  template<class F> static void invert(float x,float z,F&&D,float&px,float&pz){ px=x;pz=z; float dx,dz; for(int i=0;i<7;i++){ D(px,pz,dx,dz); float nx=x-dx,nz=z-dz; float k=i<2?1.f:0.7f; px+= (nx-px)*k; pz+=(nz-pz)*k; } }
  // hull footprint: lets the baker press the water down under the ship
  std::function<float(float,float,float)> hullDrop; // (x,z,height) -> height with the hull taken out
  std::function<float(float,float,float)> extraFoam; // (x,z,h)
  std::vector<float> R1,RX,RZ; std::vector<u8> fold; // height and parameter point of the top layer; places where the surface folds over
  void raster(int th){ const int N=c1.N; const float cp=L1/N; const size_t M=(size_t)G*G; R1.assign(M,-1e9f);RX.resize(M);RZ.resize(M);fold.assign(M,0); float md=0; for(size_t i=0;i<c1.dz.size();i++) md=std::max(md,std::fabs(c1.dz[i])); md=md*chop+1.f; const int ratio=G/N; const float fabsA=(cp/CS)*(cp/CS),fsgn=1.f; int bands=std::max(1,th*2);
    #pragma omp parallel for schedule(dynamic,1) num_threads(th)
    for(int bd=0;bd<bands;bd++){ int wy0=(int)((long long)G*bd/bands),wy1=(int)((long long)G*(bd+1)/bands); int pj0=(int)std::floor((wy0*CS-md)/cp)-1,pj1=(int)std::ceil((wy1*CS+md)/cp)+1;
      for(int pj=pj0;pj<pj1;pj++){ int j0=((pj%N)+N)%N,j1=(j0+1)%N; for(int pi=0;pi<N;pi++){ int i1=(pi+1)%N; size_t q[4]={(size_t)j0*N+pi,(size_t)j0*N+i1,(size_t)j1*N+pi,(size_t)j1*N+i1}; float X[4],Z[4],Hh[4],PX[4],PZ[4]; for(int k=0;k<4;k++){ PX[k]=(pi+(k&1))*cp;PZ[k]=(pj+(k>>1))*cp; X[k]=(PX[k]+chop*c1.dx[q[k]])/CS;Z[k]=(PZ[k]+chop*c1.dz[q[k]])/CS;Hh[k]=c1.h[q[k]]; }
          static const int T[2][3]={{0,1,3},{0,3,2}}; for(auto&t:T){ float x0=X[t[0]],z0=Z[t[0]],x1=X[t[1]],z1=Z[t[1]],x2=X[t[2]],z2=Z[t[2]]; float A=(x1-x0)*(z2-z0)-(x2-x0)*(z1-z0); if(std::fabs(A)<1e-9f) continue; bool fl=A*fsgn<0.10f*fabsA; float ia=1/A; int a0=(int)std::ceil(std::min(x0,std::min(x1,x2))-1e-4f),a1=(int)std::floor(std::max(x0,std::max(x1,x2))+1e-4f),b0=std::max(wy0,(int)std::ceil(std::min(z0,std::min(z1,z2))-1e-4f)),b1=std::min(wy1-1,(int)std::floor(std::max(z0,std::max(z1,z2))+1e-4f)); for(int y=b0;y<=b1;y++)for(int x=a0;x<=a1;x++){ float u=((x-x0)*(z2-z0)-(x2-x0)*(y-z0))*ia,v=((x1-x0)*(y-z0)-(x-x0)*(z1-z0))*ia; if(u<-1e-4f||v<-1e-4f||u+v>1.0002f) continue; float w=1-u-v; float h=Hh[t[0]]*w+Hh[t[1]]*u+Hh[t[2]]*v; size_t id=(size_t)y*G+(x&(G-1)); if(fl)fold[id]=1; if(h>R1[id]){R1[id]=h; RX[id]=PX[t[0]]*w+PX[t[1]]*u+PX[t[2]]*v-x*CS; RZ[id]=PZ[t[0]]*w+PZ[t[1]]*u+PZ[t[2]]*v-y*CS;} } } } } } (void)ratio; }
  void bake(float t,int th){ t+=tshift; evalC(c1,f1024,t,th);evalC(c2,f512,t,th);evalC(c3,f512,t,th); H.resize((size_t)G*G);S.resize(H.size());foam.resize(H.size()); raster(th);
    const int N2=c2.N; const float s2=N2/L2; int six=(int)std::lround(ox/CS),siz=(int)std::lround(oz/CS);
    #pragma omp parallel for schedule(dynamic,8) num_threads(th)
    for(int j=0;j<G;j++){ for(int i=0;i<G;i++){ int gi=(i+six)&(G-1),gj=(j+siz)&(G-1); size_t g=(size_t)gj*G+gi; float x=i*CS+ox,z=j*CS+oz; float h=R1[g],px=x+RX[g],pz=z+RZ[g]; if(h<-1e8f){ h=R1[(size_t)gj*G+((gi+1)&(G-1))]; px=x;pz=z; if(h<-1e8f)h=0; }
        float dx2=chop*bil(c2.dx,N2,px*s2,pz*s2),dz2=chop*bil(c2.dz,N2,px*s2,pz*s2); float qx=px-dx2,qz=pz-dz2; dx2=chop*bil(c2.dx,N2,qx*s2,qz*s2);dz2=chop*bil(c2.dz,N2,qx*s2,qz*s2);qx=px-dx2;qz=pz-dz2; h+=bil(c2.h,N2,qx*s2,qz*s2);
        size_t q=(size_t)j*G+i; H[q]=h; S[q].dx=(int16_t)clampf((qx-x)*2048.f,-32000,32000);S[q].dz=(int16_t)clampf((qz-z)*2048.f,-32000,32000);
        float f=0; if(!foamFr.empty()){ float u=qx*foamN/L1,v=qz*foamN/L1; float fx=std::floor(u),fy=std::floor(v); int a=(int)fx&(foamN-1),b=(int)fy&(foamN-1),a1=(a+1)&(foamN-1),b1=(b+1)&(foamN-1); u-=fx;v-=fy; f=((foamFr[(size_t)b*foamN+a]*(1-u)+foamFr[(size_t)b*foamN+a1]*u)*(1-v)+(foamFr[(size_t)b1*foamN+a]*(1-u)+foamFr[(size_t)b1*foamN+a1]*u)*v)/255.f; } foam[q]=(u8)(sat(f)*255+0.5f); } }
    { // no stairs on breaking crests: one gentle pass everywhere, several where the surface folds
      std::vector<float> T(H.size()); std::vector<float> M(H.size(),0.f);
      #pragma omp parallel for schedule(static) num_threads(th)
      for(int j=0;j<G;j++)for(int i=0;i<G;i++){ float m=0; for(int b=-3;b<=3&&m<1;b++)for(int a=-3;a<=3;a++){ int gi=(i+six+a)&(G-1),gj=(j+siz+b)&(G-1); if(fold[(size_t)gj*G+gi]){ float d=std::max(std::abs(a),std::abs(b)); m=std::max(m,d<=2?1.f:0.5f); } } M[(size_t)j*G+i]=m; }
      for(int it=0;it<6;it++){
      #pragma omp parallel for schedule(static) num_threads(th)
      for(int j=0;j<G;j++){ const float*a=&H[(size_t)((j-1)&(G-1))*G],*b=&H[(size_t)j*G],*c=&H[(size_t)((j+1)&(G-1))*G],*m=&M[(size_t)j*G]; float*o=&T[(size_t)j*G]; for(int i=0;i<G;i++){ float k=it?m[i]:1.f; if(k<=0){o[i]=b[i];continue;} int l=(i-1)&(G-1),r=(i+1)&(G-1); float v=(a[l]+a[r]+c[l]+c[r]+2*(a[i]+c[i]+b[l]+b[r])+4*b[i])*(1/16.f); o[i]=mix(b[i],v,k); } } H.swap(T); } }
    // ship: press down, add foam around the hull (world coordinates centred on the tile origin)
    if(hullDrop){
      #pragma omp parallel for schedule(dynamic,8) num_threads(th)
      for(int j=-320;j<=320;j++)for(int i=-320;i<=320;i++){ float x=i*CS,z=j*CS; size_t q=(size_t)(j&(G-1))*G+(i&(G-1)); if(extraFoam){float f=foam[q]/255.f; float e=extraFoam(x,z,H[q]); foam[q]=(u8)(sat(std::max(f,e))*255+0.5f);} H[q]=hullDrop(x,z,H[q]); } }
    #pragma omp parallel for schedule(static) num_threads(th)
    for(int j=0;j<G;j++)for(int i=0;i<G;i++){ size_t q=(size_t)j*G+i; float sx=(H[(size_t)j*G+((i+1)&(G-1))]-H[(size_t)j*G+((i-1)&(G-1))])/(2*CS),sz=(H[(size_t)((j+1)&(G-1))*G+i]-H[(size_t)((j-1)&(G-1))*G+i])/(2*CS); S[q].sx=(int16_t)clampf(sx*8192,-32000,32000);S[q].sz=(int16_t)clampf(sz*8192,-32000,32000); }
    pyramid(th); ripples(th); }
  void pyramid(int th){ nl=0; int n=G; for(int l=0;n>=8;l++,n>>=1){ mx[l].resize((size_t)n*n);mn[l].resize((size_t)n*n); nl=l+1;
      if(l==0){
        #pragma omp parallel for schedule(static) num_threads(th)
        for(int j=0;j<G;j++)for(int i=0;i<G;i++){ int i1=(i+1)&(G-1),j1=(j+1)&(G-1); float a=H[(size_t)j*G+i],b=H[(size_t)j*G+i1],c=H[(size_t)j1*G+i],d=H[(size_t)j1*G+i1]; mx[0][(size_t)j*G+i]=(int16_t)std::ceil(std::max(std::max(a,b),std::max(c,d))*1024+0.5f); mn[0][(size_t)j*G+i]=(int16_t)std::floor(std::min(std::min(a,b),std::min(c,d))*1024-0.5f); } }
      else {
        #pragma omp parallel for schedule(static) num_threads(th)
        for(int j=0;j<n;j++)for(int i=0;i<n;i++){ size_t a=(size_t)(2*j)*(2*n)+2*i,b=a+1,c=a+2*n,d=c+1; mx[l][(size_t)j*n+i]=std::max(std::max(mx[l-1][a],mx[l-1][b]),std::max(mx[l-1][c],mx[l-1][d])); mn[l][(size_t)j*n+i]=std::min(std::min(mn[l-1][a],mn[l-1][b]),std::min(mn[l-1][c],mn[l-1][d])); } } }
    hmax=-1e9;hmin=1e9; for(auto x:mx[nl-1])hmax=std::max(hmax,x/1024.f); for(auto x:mn[nl-1])hmin=std::min(hmin,x/1024.f);
    n=G/2; for(int l=1;l<8;l++,n>>=1){ sm[l].resize((size_t)n*n);
      #pragma omp parallel for schedule(static) num_threads(th)
      for(int j=0;j<n;j++)for(int i=0;i<n;i++){ float a=0,b=0,v=0; for(int k=0;k<4;k++){ size_t q=(size_t)(2*j+(k>>1))*(2*n)+2*i+(k&1); float x,y,w; if(l==1){x=S[q].sx/8192.f;y=S[q].sz/8192.f;w=0;} else {x=sm[l-1][q].sx/8192.f;y=sm[l-1][q].sz/8192.f;w=sm[l-1][q].v/8192.f;} a+=x;b+=y;v+=x*x+y*y+w; } a*=0.25f;b*=0.25f;v=v*0.25f-a*a-b*b; sm[l][(size_t)j*n+i]={(int16_t)(a*8192),(int16_t)(b*8192),(int16_t)clampf(v*8192,0,32000)}; } } }
  void ripples(int th){ int N=c3.N; r3[0].resize((size_t)N*N); float k=N/L3*0.5f;
    #pragma omp parallel for schedule(static) num_threads(th)
    for(int j=0;j<N;j++)for(int i=0;i<N;i++){ auto&h=c3.h; float sx=(h[(size_t)j*N+((i+1)&(N-1))]-h[(size_t)j*N+((i-1)&(N-1))])*k,sz=(h[(size_t)((j+1)&(N-1))*N+i]-h[(size_t)((j-1)&(N-1))*N+i])*k; r3[0][(size_t)j*N+i]={(int16_t)clampf(sx*8192,-32000,32000),(int16_t)clampf(sz*8192,-32000,32000),0}; }
    int n=N/2; for(int l=1;l<8;l++,n>>=1){ r3[l].resize((size_t)n*n); for(int j=0;j<n;j++)for(int i=0;i<n;i++){ float a=0,b=0,v=0; for(int q=0;q<4;q++){auto&e=r3[l-1][(size_t)(2*j+(q>>1))*(2*n)+2*i+(q&1)];float x=e.sx/8192.f,y=e.sz/8192.f;a+=x;b+=y;v+=x*x+y*y+e.v/8192.f;} a*=0.25f;b*=0.25f;v=v*0.25f-a*a-b*b; r3[l][(size_t)j*n+i]={(int16_t)(a*8192),(int16_t)(b*8192),(int16_t)clampf(v*8192,0,32000)}; } } }
  // ---- queries on the baked grid ----
  FI float height(float x,float z)const{ return bil(H,G,x*(1/CS),z*(1/CS)); }
  struct Q{ float sx,sz,var,foam,px,pz; };
  Q query(float x,float z,float fw)const{ Q r; float u=x*(1/CS),v=z*(1/CS); float fx=std::floor(u),fz=std::floor(v); int i=(int)fx&(G-1),j=(int)fz&(G-1),i1=(i+1)&(G-1),j1=(j+1)&(G-1); float a=u-fx,b=v-fz; float w00=(1-a)*(1-b),w10=a*(1-b),w01=(1-a)*b,w11=a*b; size_t q00=(size_t)j*G+i,q10=(size_t)j*G+i1,q01=(size_t)j1*G+i,q11=(size_t)j1*G+i1;
    const S4&A=S[q00],&B=S[q10],&C=S[q01],&D=S[q11]; r.foam=(foam[q00]*w00+foam[q10]*w10+foam[q01]*w01+foam[q11]*w11)*(1/255.f); r.px=x+(A.dx*w00+B.dx*w10+C.dx*w01+D.dx*w11)*(1/2048.f); r.pz=z+(A.dz*w00+B.dz*w10+C.dz*w01+D.dz*w11)*(1/2048.f);
    float lod=std::log2(std::max(fw/CS,1e-3f)); int l=(int)std::floor(lod+0.5f); if(l<=0){ r.sx=(A.sx*w00+B.sx*w10+C.sx*w01+D.sx*w11)*(1/8192.f);r.sz=(A.sz*w00+B.sz*w10+C.sz*w01+D.sz*w11)*(1/8192.f);r.var=0; }
    else { l=std::min(l,7); int n=G>>l; float k=1.f/(CS*(1<<l)); float U=x*k-0.5f,V=z*k-0.5f,FX=std::floor(U),FZ=std::floor(V); int I=(int)FX&(n-1),J=(int)FZ&(n-1),I1=(I+1)&(n-1),J1=(J+1)&(n-1); U-=FX;V-=FZ; const SM&a0=sm[l][(size_t)J*n+I],&a1=sm[l][(size_t)J*n+I1],&a2=sm[l][(size_t)J1*n+I],&a3=sm[l][(size_t)J1*n+I1]; float w0=(1-U)*(1-V),w1=U*(1-V),w2=(1-U)*V,w3=U*V; r.sx=(a0.sx*w0+a1.sx*w1+a2.sx*w2+a3.sx*w3)/8192.f;r.sz=(a0.sz*w0+a1.sz*w1+a2.sz*w2+a3.sz*w3)/8192.f;r.var=(a0.v*w0+a1.v*w1+a2.v*w2+a3.v*w3)/8192.f; }
    // ripples follow the water parcel
    { float lo=std::log2(std::max(fw/(L3/512),1e-3f)); int m=std::clamp((int)std::floor(lo+0.5f),0,7); int n=512>>m; float k=n/L3; float U=r.px*k-0.5f,V=r.pz*k-0.5f,FX=std::floor(U),FZ=std::floor(V); int I=(int)FX&(n-1),J=(int)FZ&(n-1),I1=(I+1)&(n-1),J1=(J+1)&(n-1); U-=FX;V-=FZ; const auto&T=r3[m]; const SM&a0=T[(size_t)J*n+I],&a1=T[(size_t)J*n+I1],&a2=T[(size_t)J1*n+I],&a3=T[(size_t)J1*n+I1]; float w0=(1-U)*(1-V),w1=U*(1-V),w2=(1-U)*V,w3=U*V; r.sx+=(a0.sx*w0+a1.sx*w1+a2.sx*w2+a3.sx*w3)/8192.f;r.sz+=(a0.sz*w0+a1.sz*w1+a2.sz*w2+a3.sz*w3)/8192.f;r.var+=(a0.v*w0+a1.v*w1+a2.v*w2+a3.v*w3)/8192.f; }
    return r; }
  // first crossing; below=false: from above down into the water, below=true: from inside the water up to the air
  bool hit(v3 o,v3 d,float tmin,float tmax,float&th,bool below=false)const{
    if(!below){ if(d.y>=0){ if(o.y+d.y*tmin>hmax) return false; float te=(hmax-o.y)/std::max(d.y,1e-9f); tmax=std::min(tmax,te);} else { float te=(hmax-o.y)/d.y; tmin=std::max(tmin,te);} }
    else { if(d.y<=0){ if(o.y+d.y*tmin<hmin) return false; float te=(hmin-o.y)/std::min(d.y,-1e-9f); tmax=std::min(tmax,te);} else { float te=(hmin-o.y)/d.y; tmin=std::max(tmin,te);} }
    if(tmin>=tmax) return false; float t=tmin; int l=std::min(5,nl-1); float ix=1.f/(std::fabs(d.x)<1e-9f?1e-9f:d.x),iz=1.f/(std::fabs(d.z)<1e-9f?1e-9f:d.z); 
    for(int it=0;it<700;it++){ float x=o.x+d.x*t,z=o.z+d.z*t; float cs=CS*(1<<l); int n=G>>l; float cx=std::floor(x/cs),cz=std::floor(z/cs); float bx=(d.x>0?cx+1:cx)*cs,bz=(d.z>0?cz+1:cz)*cs; float te=std::min((bx-o.x)*ix,(bz-o.z)*iz); te=std::max(te,t)+1e-4f*cs+t*2e-7f; if(te>tmax)te=tmax; size_t q=(size_t)((int)cz&(n-1))*n+((int)cx&(n-1)); float y0=o.y+d.y*t,y1=o.y+d.y*te;
      bool skip= below? std::max(y0,y1)<mn[l][q]*(1/1024.f) : std::min(y0,y1)>mx[l][q]*(1/1024.f);
      if(skip){ t=te; if(t>=tmax) return false; if(l<nl-2)l++; continue; }
      if(l>0){ l--; continue; }
      float f0=y0-height(x,z),f1=y1-height(o.x+d.x*te,o.z+d.z*te); if(below){f0=-f0;f1=-f1;}
      if(f0<=0){ th=t; return true; } if(f1<0){ float a=t,b=te; for(int k=0;k<3;k++){ float m=a+(b-a)*f0/(f0-f1); float fm=o.y+d.y*m-height(o.x+d.x*m,o.z+d.z*m); if(below)fm=-fm; if(fm>0){a=m;f0=fm;} else {b=m;f1=fm;} } th=a+(b-a)*f0/(f0-f1); return true; }
      t=te; if(t>=tmax) return false; }
    return false; }
  FI bool shadow(v3 o,v3 d,float tmax)const{ float t; return hit(o,d,0.02f,tmax,t,false); }
};
