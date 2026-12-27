// denoise.h - own denoiser: non-local means on light without surface colour, guided by albedo, normal, depth and measured variance,
// several strides; bright values are averaged in a compressed range so that single fireflies cannot spread
#pragma once
#include "render.h"
struct Den{
  int w,h; std::vector<float> c[3],o[3],var,vo,n[3],z,a[3],vz,fv; // planes; fv: noise of the features (blurred places)
  static FI float fexp(float d){ float t=1-d*0.125f; t=t>0?t:0; t*=t;t*=t;t*=t; return t; } // about exp(-d)
  void pass(int stride,int R,float kc,float kf,int th){ const int B=48; int nx=(w+B-1)/B,ny=(h+B-1)/B; for(int k=0;k<3;k++)o[k].resize(c[k].size()); vo.resize(var.size());
    #pragma omp parallel for schedule(dynamic,1) num_threads(th)
    for(int b=0;b<nx*ny;b++){ int x0=(b%nx)*B,y0=(b/nx)*B,x1=std::min(w,x0+B),y1=std::min(h,y0+B); int W=x1-x0,H=y1-y0; const int P=1; int TW=W+2*P,TH=H+2*P; std::vector<float> d(TW*TH),t(TW*TH),sw(W*H,0),sv(W*H,0),s0(W*H,0),s1(W*H,0),s2(W*H,0),wm(W*H,0);
      for(int oy=-R;oy<=R;oy++)for(int ox=-R;ox<=R;ox++){ if(!ox&&!oy) continue; int dx=ox*stride,dy=oy*stride;
        for(int j=0;j<TH;j++){ int y=std::clamp(y0-P+j,0,h-1),yq=y+dy; if(yq<0)yq=-yq; if(yq>=h)yq=2*h-2-yq; yq=std::clamp(yq,0,h-1); size_t rp=(size_t)y*w,rq=(size_t)yq*w; float*D=&d[j*TW]; int xa=x0-P; int lo=std::max(0,std::max(0,-dx)-xa),hi=std::min(TW,std::min(w,w-dx)-xa); for(int i=0;i<TW;i++)D[i]=1e3f; const float*c0=&c[0][rp],*c1=&c[1][rp],*c2=&c[2][rp],*V=&var[rp],*q0=&c[0][rq]+dx,*q1=&c[1][rq]+dx,*q2=&c[2][rq]+dx,*VQ=&var[rq]+dx;
          for(int i=lo;i<hi;i++){ int x=xa+i; float a0=c0[x]-q0[x],a1=c1[x]-q1[x],a2=c2[x]-q2[x]; float vp=V[x],vq=VQ[x]; float mv=vp<vq?vp:vq; float e=(a0*a0+a1*a1+a2*a2)*0.3333f-(vp+mv); D[i]=e/(1.0e-5f+kc*(vp+vq)); } }
        // patch average 3x3
        for(int j=0;j<TH;j++){ float*D=&d[j*TW],*T=&t[j*TW]; T[0]=D[0];T[TW-1]=D[TW-1]; for(int i=1;i<TW-1;i++)T[i]=D[i-1]+D[i]+D[i+1]; }
        for(int j=0;j<H;j++){ int y=y0+j,yq=y+dy; if(yq<0||yq>=h) continue; size_t rp=(size_t)y*w,rq=(size_t)yq*w; const float*T0=&t[j*TW+P],*T1=&t[(j+1)*TW+P],*T2=&t[(j+2)*TW+P]; int lo=std::max(0,-dx-x0),hi=std::min(W,w-dx-x0); float*Sw=&sw[j*W],*Sv=&sv[j*W],*S0=&s0[j*W],*S1=&s1[j*W],*S2=&s2[j*W],*Wm=&wm[j*W]; const float*N0=&n[0][rp+x0],*N1=&n[1][rp+x0],*N2=&n[2][rp+x0],*M0=&n[0][rq+x0]+dx,*M1=&n[1][rq+x0]+dx,*M2=&n[2][rq+x0]+dx,*A0=&a[0][rp+x0],*A1=&a[1][rp+x0],*A2=&a[2][rp+x0],*B0=&a[0][rq+x0]+dx,*B1=&a[1][rq+x0]+dx,*B2=&a[2][rq+x0]+dx,*Z=&z[rp+x0],*Y=&z[rq+x0]+dx,*G=&vz[rp+x0],*U=&fv[rp+x0],*Uq=&fv[rq+x0]+dx; const float*q0=&c[0][rq+x0]+dx,*q1=&c[1][rq+x0]+dx,*q2=&c[2][rq+x0]+dx,*VQ=&var[rq+x0]+dx; float ds=std::sqrt((float)(dx*dx+dy*dy));
          for(int i=lo;i<hi;i++){ float dc=(T0[i]+T1[i]+T2[i])*(1/9.f); dc=dc>0?dc:0; float e0=N0[i]-M0[i],e1=N1[i]-M1[i],e2=N2[i]-M2[i],f0=A0[i]-B0[i],f1=A1[i]-B1[i],f2=A2[i]-B2[i]; float fz=Z[i]-Y[i]; fz=fz<0?-fz:fz; float un=U[i]+Uq[i]; float dn=(e0*e0+e1*e1+e2*e2)*34.f+(f0*f0+f1*f1+f2*f2)*160.f-1.5f*un; dn=dn>0?dn:0; dn=(dn+fz/(G[i]*ds*2.5f+0.004f*Z[i]+1e-6f))*kf/(1+1.5f*un); float q=1-(dc+dn)*0.125f; q=q>0?q:0; q*=q;q*=q;q*=q; Sw[i]+=q;S0[i]+=q*q0[i];S1[i]+=q*q1[i];S2[i]+=q*q2[i];Sv[i]+=q*q*VQ[i]; Wm[i]=q>Wm[i]?q:Wm[i]; } } }
      for(int j=0;j<H;j++)for(int i=0;i<W;i++){ size_t p=(size_t)(y0+j)*w+x0+i; int k=j*W+i; float wc=std::max(wm[k],0.02f); float s=sw[k]+wc,r=1/s; o[0][p]=(s0[k]+wc*c[0][p])*r;o[1][p]=(s1[k]+wc*c[1][p])*r;o[2][p]=(s2[k]+wc*c[2][p])*r; vo[p]=(sv[k]+wc*wc*var[p])*r*r; } }
    for(int k=0;k<3;k++)c[k].swap(o[k]); var.swap(vo); }
  void run(Frame&F,int spp,int th){ w=F.w;h=F.h; size_t M=(size_t)w*h; for(int k=0;k<3;k++){c[k].resize(M);n[k].resize(M);a[k].resize(M);} var.resize(M);z.resize(M);vz.resize(M);fv.resize(M); for(size_t i=0;i<M;i++)fv[i]=std::min(F.fv[i],30.f); { std::vector<float> t(M);
      #pragma omp parallel for schedule(static) num_threads(th)
      for(int y=0;y<h;y++)for(int x=0;x<w;x++){ float s=0; for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)s+=fv[(size_t)std::clamp(y+j,0,h-1)*w+std::clamp(x+i,0,w-1)]; t[(size_t)y*w+x]=s/9; } fv.swap(t); } std::vector<v3> dem(M);
    // out of focus or in fast motion the surface colour is as noisy as the light: there it is averaged too, only among such places
    { std::vector<v3> al(M); const float sg=0.6f+1.1f*w/1080.f; const int R=w>800?3:2; float g[4]; for(int i=0;i<4;i++)g[i]=fexp(-i*i/(2*sg*sg)); auto un=[&](size_t i){ return sat((fv[i]-0.03f)*7.f); };
      #pragma omp parallel for schedule(dynamic,8) num_threads(th)
      for(int y=0;y<h;y++)for(int x=0;x<w;x++){ size_t i=(size_t)y*w+x; float u=un(i); if(u<=0){ al[i]=F.alb[i]; continue; } v3 s; float k=0; for(int b=-R;b<=R;b++)for(int a=-R;a<=R;a++){ int X=x+a,Y=y+b; if(X<0||Y<0||X>=w||Y>=h) continue; size_t j=(size_t)Y*w+X; float q=g[std::abs(a)]*g[std::abs(b)]*(0.015f+un(j)); s+=F.alb[j]*q; k+=q; } al[i]=mix(F.alb[i],s/k,u); }
      F.alb.swap(al); }
    // fireflies: a pixel much brighter than all its neighbours is pulled down
    { std::vector<v3> f=F.col;
      #pragma omp parallel for schedule(static) num_threads(th)
      for(int y=0;y<h;y++)for(int x=0;x<w;x++){ float m1=0,m2=0,d1=1e9f,d2=1e9f; for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){ if(!i&&!j)continue; int X=std::clamp(x+i,0,w-1),Y=std::clamp(y+j,0,h-1); float l=lum(F.col[(size_t)Y*w+X]); if(l>m1){m2=m1;m1=l;} else if(l>m2)m2=l; if(l<d1){d2=d1;d1=l;} else if(l<d2)d2=l; } float l=lum(F.col[(size_t)y*w+x]); float lim=m2*1.35f+0.004f; if(l>lim) f[(size_t)y*w+x]=F.col[(size_t)y*w+x]*(lim/l); else if(l<d2*0.70f){ v3 q; for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)if(i||j)q+=F.col[(size_t)std::clamp(y+j,0,h-1)*w+std::clamp(x+i,0,w-1)]*0.125f; f[(size_t)y*w+x]=q*(d2/std::max(1e-6f,lum(q))); } } F.col.swap(f); }
    // black dots in bright light (all samples of a pixel missed): lifted to the darker quarter of the like surface around them; a real thin line stays
    { std::vector<v3> f=F.col;
      #pragma omp parallel for schedule(static) num_threads(th)
      for(int y=2;y<h-2;y++)for(int x=2;x<w-2;x++){ size_t i=(size_t)y*w+x; float l=lum(F.col[i]); if(l>0.55f*std::max(lum(F.col[i-2]),std::max(lum(F.col[i+2]),std::max(lum(F.col[i-2*w]),lum(F.col[i+2*w]))))) continue; float v[25]; int n=0; v3 s; float k=0; for(int b=-2;b<=2;b++)for(int a=-2;a<=2;a++){ if(!a&&!b) continue; size_t j=i+(long long)b*w+a; if(len2(F.alb[j]-F.alb[i])>0.0025f||len2(F.nrm[j]-F.nrm[i])>0.06f) continue; v[n++]=lum(F.col[j]); s+=F.col[j]; k+=1; } if(n<14) continue; std::nth_element(v,v+n*3/10,v+n); float q=v[n*3/10]; if(l<q*0.62f){ s=s/k; f[i]=s*(q/std::max(1e-6f,lum(s))); } } F.col.swap(f); }
    #pragma omp parallel for schedule(static) num_threads(th)
    for(size_t i=0;i<M;i++){ v3 al=F.alb[i]+v3(0.02f); dem[i]=al; v3 q=F.col[i]/al; float l=lum(q),s=1/(1+l*0.8f); q=q*s; c[0][i]=q.x;c[1][i]=q.y;c[2][i]=q.z; float la=lum(al); float d=s*s/la; float v=F.var[i]*d*d; v3 b=F.colB[i]/al*(s*s); float vb=(b.x*b.x+b.y*b.y+b.z*b.z)/3; var[i]=0.6f*v+0.4f*vb; n[0][i]=F.nrm[i].x;n[1][i]=F.nrm[i].y;n[2][i]=F.nrm[i].z; a[0][i]=F.alb[i].x;a[1][i]=F.alb[i].y;a[2][i]=F.alb[i].z; z[i]=F.dep[i]; }
    #pragma omp parallel for schedule(static) num_threads(th)
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){ size_t i=(size_t)y*w+x; float dx=std::min(std::fabs(z[i]-z[(size_t)y*w+std::max(0,x-1)]),std::fabs(z[i]-z[(size_t)y*w+std::min(w-1,x+1)])),dy=std::min(std::fabs(z[i]-z[(size_t)std::max(0,y-1)*w+x]),std::fabs(z[i]-z[(size_t)std::min(h-1,y+1)*w+x])); vz[i]=dx+dy; }
    auto smoothVar=[&](int r){ std::vector<float> t(M);
      #pragma omp parallel for schedule(static) num_threads(th)
      for(int y=0;y<h;y++)for(int x=0;x<w;x++){ float s=0,k=0; for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++){int X=std::clamp(x+i,0,w-1),Y=std::clamp(y+j,0,h-1);float g=1.f/(1+i*i+j*j);s+=g*var[(size_t)Y*w+X];k+=g;} t[(size_t)y*w+x]=s/k; } var.swap(t); };
    (void)spp; smoothVar(2); pass(1,3,1.1f,1.f,th); smoothVar(1); pass(2,2,1.4f,1.2f,th); smoothVar(1); pass(5,2,1.6f,1.5f,th); if(h>1200){ smoothVar(1); pass(10,1,1.8f,1.8f,th); }
    #pragma omp parallel for schedule(static) num_threads(th)
    for(size_t i=0;i<M;i++){ v3 q(c[0][i],c[1][i],c[2][i]); float l=lum(q); float s=1/std::max(0.02f,1-l*0.8f); F.col[i]=q*s*dem[i]; } }
};
