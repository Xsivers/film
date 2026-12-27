// bottle.h - the bottle: exact cylinder body, distance table for shoulder, neck and bottom, bubbles in the glass
#pragma once
#include "base.h"
#include "mesh.h"
struct Profile{ // closed curve r(a) as polyline, signed distance table in (a,r)
  static constexpr int NA=720,NR=200; static constexpr float A0=-0.115f,CELL=0.00045f; std::vector<float> d; std::vector<P2> pl; float cylA0=0,cylA1=0,cylR=0; float rmax=0,amin=0,amax=0;
  void build(const std::vector<P2>&ctrl,float ca0,float ca1,float cr){ pl=ctrl; cylA0=ca0;cylA1=ca1;cylR=cr; d.resize(NA*NR); rmax=0;amin=9;amax=-9; for(auto&p:pl){rmax=std::max(rmax,p.y);amin=std::min(amin,p.x);amax=std::max(amax,p.x);}
    #pragma omp parallel for schedule(dynamic,4) num_threads(4)
    for(int j=0;j<NR;j++)for(int i=0;i<NA;i++){ float a=A0+i*CELL,r=j*CELL-2*CELL; float best=1e9; bool in=false; for(size_t k=0;k+1<pl.size();k++){ P2 p=pl[k],q=pl[k+1]; float ex=q.x-p.x,ey=q.y-p.y,wx=a-p.x,wy=std::fabs(r)-p.y; float t=sat((wx*ex+wy*ey)/(ex*ex+ey*ey+1e-20f)); float dx=wx-ex*t,dy=wy-ey*t; best=std::min(best,dx*dx+dy*dy); float R=std::fabs(r); if((p.x>a)!=(q.x>a)&&R<p.y+(a-p.x)/(q.x-p.x)*(q.y-p.y))in=!in; } d[j*NA+i]=(in?-1.f:1.f)*std::sqrt(best); } }
  FI float sd(float a,float r)const{ float x=(a-A0)*(1/CELL),y=r*(1/CELL)+2; x=clampf(x,0,NA-1.001f);y=clampf(y,0,NR-1.001f); int i=(int)x,j=(int)y; x-=i;y-=j; const float*q=&d[j*NA+i]; return (q[0]*(1-x)+q[1]*x)*(1-y)+(q[NA]*(1-x)+q[NA+1]*x)*y; }
  FI static void w4(float t,float*w,float*g){ float t2=t*t,t3=t2*t; w[0]=-0.5f*t3+t2-0.5f*t;w[1]=1.5f*t3-2.5f*t2+1;w[2]=-1.5f*t3+2*t2+0.5f*t;w[3]=0.5f*t3-0.5f*t2; g[0]=-1.5f*t2+2*t-0.5f;g[1]=4.5f*t2-5*t;g[2]=-4.5f*t2+4*t+0.5f;g[3]=1.5f*t2-t; }
  float sdg(float a,float r,float&ga,float&gr)const{ float x=(a-A0)*(1/CELL),y=r*(1/CELL)+2; x=clampf(x,1,NA-2.01f);y=clampf(y,1,NR-2.01f); int i=(int)x,j=(int)y; float wx[4],gx[4],wy[4],gy[4]; w4(x-i,wx,gx);w4(y-j,wy,gy); float v=0;ga=gr=0; for(int b=0;b<4;b++){ const float*q=&d[(j-1+b)*NA+i-1]; float s=q[0]*wx[0]+q[1]*wx[1]+q[2]*wx[2]+q[3]*wx[3],g=q[0]*gx[0]+q[1]*gx[1]+q[2]*gx[2]+q[3]*gx[3]; v+=s*wy[b];ga+=g*wy[b];gr+=s*gy[b]; } ga/=CELL;gr/=CELL; return v; }
};
struct Bottle{ // local frame: axis = -z (neck towards -z), centre of the belly at the origin
  Profile out,in; static constexpr float Ro=0.068f,Ri=0.0636f,aCork=0.128f;
  void init(){
    auto arc=[](std::vector<P2>&o,P2 c,float r,float a0,float a1,int n){for(int i=0;i<=n;i++){float a=mix(a0,a1,(float)i/n);o.push_back({c.x+r*std::cos(a),c.y+r*std::sin(a)});}};
    { std::vector<P2> p; std::vector<P2> punt=crom2({{-0.068f,0.f},{-0.0685f,0.010f},{-0.072f,0.024f},{-0.080f,0.038f},{-0.0848f,0.046f}},24); p=punt; arc(p,{-0.0690f,0.0520f},0.016f,PI*1.0f+0.22f,PI*0.5f,60); p.push_back({0.056f,Ro}); 
      std::vector<P2> sh=crom2({{0.056f,Ro},{0.070f,0.0668f},{0.083f,0.0608f},{0.094f,0.0490f},{0.1025f,0.0350f},{0.112f,0.0245f},{0.126f,0.0190f},{0.144f,0.0172f},{0.168f,0.0168f}},40); p.insert(p.end(),sh.begin()+1,sh.end()); arc(p,{0.1735f,0.0178f},0.0036f,PI*1.1f,PI*0.5f,20); arc(p,{0.1855f,0.0178f},0.0036f,PI*0.5f,0,20); p.push_back({0.1891f,0.0f}); out.build(p,-0.069f,0.056f,Ro); }
    { std::vector<P2> p=crom2({{-0.0585f,0.f},{-0.0590f,0.010f},{-0.0625f,0.023f},{-0.0695f,0.035f},{-0.0745f,0.044f}},24); arc(p,{-0.0620f,0.0506f},0.013f,PI*1.0f+0.3f,PI*0.5f,60); p.push_back({0.054f,Ri}); std::vector<P2> sh=crom2({{0.054f,Ri},{0.068f,0.0626f},{0.080f,0.0570f},{0.0905f,0.0455f},{0.0990f,0.0315f},{0.109f,0.0205f},{0.124f,0.0148f},{0.140f,0.0134f},{0.160f,0.0132f}},40); p.insert(p.end(),sh.begin()+1,sh.end()); p.push_back({0.160f,0.f}); in.build(p,-0.062f,0.054f,Ri); } }
  FI static float A(v3 p){return -p.z;} FI static float Rr(v3 p){return std::sqrt(p.x*p.x+p.y*p.y);}
  // from outside (or from inside when inside=true) to the surface of pr
  static bool hit(const Profile&P,v3 o,v3 d,float tmin,float tmax,bool inside,float&th){
    float a=d.x*d.x+d.y*d.y,b=o.x*d.x+o.y*d.y; float R=P.cylR; float c=o.x*o.x+o.y*o.y-R*R; float t=tmin;
    if(!inside){ // must enter the infinite cylinder first
      if(o.x*o.x+o.y*o.y>P.rmax*P.rmax*1.00001f){ float cc=o.x*o.x+o.y*o.y-P.rmax*P.rmax; float dc=b*b-a*cc; if(dc<0||b>=0||a<1e-12f) return false; float tc=cc/(-b+std::sqrt(dc)); if(tc>tmax) return false; t=std::max(t,tc); float ax=-(o.z+d.z*t); if(ax>=P.cylA0&&ax<=P.cylA1&&t>=tmin){th=t;return true;} }
      // clip to the axial slab
      float z0=-P.amax,z1=-P.amin; if(std::fabs(d.z)>1e-9f){ float ta=(z0-o.z)/d.z,tb=(z1-o.z)/d.z; if(ta>tb)std::swap(ta,tb); t=std::max(t,ta); tmax=std::min(tmax,tb+1e-4f);} else if(o.z<z0||o.z>z1) return false; if(t>tmax) return false;
      for(int i=0;i<90;i++){ v3 p=o+d*t; float s=P.sd(A(p),Rr(p)); if(s<4e-7f){th=t;return true;} t+=std::max(s*0.98f,3e-7f); if(t>tmax) return false; } return false; }
    // inside: leave through the surface
    if(a>1e-12f){ float dc=b*b-a*c; if(dc>0){ float te=(-b+std::sqrt(dc))/a; float ax=-(o.z+d.z*te); float a0=-o.z; bool ok=ax>=P.cylA0&&ax<=P.cylA1&&a0>P.cylA0-0.02f; if(ok&&a0>=P.cylA0&&a0<=P.cylA1){ if(te<tmin) te=tmin; if(te>tmax) return false; th=te; return true; } } }
    for(int i=0;i<120;i++){ v3 p=o+d*t; float s=-P.sd(A(p),Rr(p)); if(s<4e-7f){th=t;return true;} t+=std::max(s*0.98f,3e-7f); if(t>tmax) return false; } th=t; return t<tmax; }
  static v3 normal(const Profile&P,v3 p){ float a=A(p),r=Rr(p); if(a>=P.cylA0&&a<=P.cylA1&&std::fabs(r-P.cylR)<2e-4f) return norm(v3(p.x,p.y,0)); float ga,gr; P.sdg(a,r,ga,gr); float ir=r>1e-9f?1/r:0; return norm(v3(p.x*ir*gr,p.y*ir*gr,-ga)); }
  FI float sdOut(v3 p)const{return out.sd(A(p),Rr(p));} FI float sdIn(v3 p)const{return in.sd(A(p),Rr(p));}
};
