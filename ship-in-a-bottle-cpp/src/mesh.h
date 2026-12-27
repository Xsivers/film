// mesh.h - procedural modelling: bevelled boxes, lathes, sweeps, sheets, extrusions
#pragma once
#include "base.h"
struct Vtx{ v3 p,n,t; };                 // position, normal, texture-space position (metres, u along the grain)
struct Tri{ u32 a,b,c; u16 mat; u16 seed; };
struct P2{ float x,y; };
struct Mesh{
  std::vector<Vtx> v; std::vector<Tri> t; xf M; u16 mat=0; u32 seedc=1; u16 seed=1; std::vector<xf> stk;
  void push(){stk.push_back(M);} void pop(){M=stk.back();stk.pop_back();}
  void move(v3 d){M=M*mkxf(m3(),d);} void rot(m3 r){M=M*mkxf(r,v3());} void scale(float s){M=M*mkxf(m3(),v3(),s);}
  void nseed(){ seed=(u16)(hash32(seedc++*7919u)&0xffff); }
  u32 add(v3 p,v3 n,v3 tc){ v.push_back({M.pt(p),norm(M.dir(n)),tc}); return (u32)v.size()-1; }
  void tri(u32 a,u32 b,u32 c){ t.push_back({a,b,c,mat,seed}); }
  void quad(u32 a,u32 b,u32 c,u32 d){ tri(a,b,c); tri(a,c,d); }
  // bevelled box; grain: 0,1,2 axis or -1 = longest. taper: scale of x/z at +y end
  void box(v3 c,v3 h,float bev=0.003f,int grain=-1,float taper=1.f){
    nseed(); bev=std::min(bev,minc(h)*0.9f); if(grain<0) grain=h.x>=h.y&&h.x>=h.z?0:(h.y>=h.z?1:2);
    u32 id[8][3]; auto tc=[&](v3 p){ return grain==0?v3(p.x,p.y,p.z):(grain==1?v3(p.y,p.z,p.x):v3(p.z,p.x,p.y)); };
    for(int k=0;k<8;k++){ v3 s(k&1?1:-1,k&2?1:-1,k&4?1:-1); float tp=s.y>0?taper:1.f; v3 hh(h.x*tp,h.y,h.z*tp);
      for(int a=0;a<3;a++){ v3 p=s*hh; for(int q=0;q<3;q++) if(q!=a) p[q]-=s[q]*bev; v3 n; n[a]=s[a]; id[k][a]=add(c+p,n,tc(p)); } }
    auto face=[&](int a,int sg){ int b=(a+1)%3,d=(a+2)%3; auto I=[&](int x,int y){return id[(sg<<a)|(x<<b)|(y<<d)][a];}; if(sg) quad(I(0,0),I(1,0),I(1,1),I(0,1)); else quad(I(0,0),I(0,1),I(1,1),I(1,0)); };
    for(int a=0;a<3;a++){face(a,0);face(a,1);}
    for(int a=0;a<3;a++){ int b=(a+1)%3,d=(a+2)%3; for(int x=0;x<2;x++)for(int y=0;y<2;y++){ int k0=(x<<b)|(y<<d),k1=k0|(1<<a); u32 A=id[k0][b],B=id[k1][b],C=id[k1][d],D=id[k0][d]; if((x^y)==0) quad(A,D,C,B); else quad(A,B,C,D); } }
    for(int k=0;k<8;k++){ int s=((k&1)+((k>>1)&1)+((k>>2)&1))&1; if(s) tri(id[k][0],id[k][1],id[k][2]); else tri(id[k][0],id[k][2],id[k][1]); } }
  // surface of revolution about local Y. profile (r,y). crease angle splits normals
  void lathe(const std::vector<P2>&pr,int seg=32,float crease=0.6f,float a0=0,float a1=TAU,v3 squash=v3(1,1,1)){
    nseed(); int n=(int)pr.size(); std::vector<P2> nn(n-1); std::vector<float> L(n,0); for(int i=0;i<n-1;i++){float dx=pr[i+1].x-pr[i].x,dy=pr[i+1].y-pr[i].y,l=std::sqrt(dx*dx+dy*dy)+1e-12f;nn[i]={dy/l,-dx/l};L[i+1]=L[i]+l;}
    struct R{P2 p,n;float l;}; std::vector<std::pair<R,R>> segs; float cc=std::cos(crease);
    for(int i=0;i<n-1;i++){ auto avg=[&](int j){P2 a=nn[i];if(j<0||j>=n-1)return a;P2 b=nn[j]; if(a.x*b.x+a.y*b.y<cc)return a; float x=a.x+b.x,y=a.y+b.y,l=std::sqrt(x*x+y*y)+1e-12f;return P2{x/l,y/l};}; segs.push_back({{pr[i],avg(i-1),L[i]},{pr[i+1],avg(i+1),L[i+1]}}); }
    bool full=std::fabs(a1-a0-TAU)<1e-4f;
    for(auto&s:segs){ u32 b0=(u32)v.size(); for(int j=0;j<=seg;j++){ float a=a0+(a1-a0)*j/seg,c=std::cos(a),sn=std::sin(a); for(int e=0;e<2;e++){ R&r=e?s.second:s.first; v3 p=v3(r.p.x*c,r.p.y,r.p.x*sn)*squash; v3 nm=norm(v3(r.n.x*c,r.n.y,r.n.x*sn)/squash); add(p,nm,v3(r.l,a*std::max(0.004f,r.p.x),r.p.x)); } }
      for(int j=0;j<seg;j++){ u32 a=b0+j*2; tri(a,a+1,a+3); tri(a,a+3,a+2); } } (void)full; }
  void sphere(v3 c,v3 r,int seg=24,int rings=12){ push(); move(c); std::vector<P2> p; for(int i=0;i<=rings;i++){float a=-PI/2+PI*i/rings;p.push_back({std::max(1e-5f,std::cos(a)),std::sin(a)});} lathe(p,seg,3.f,0,TAU,r); pop(); }
  void cyl(v3 a,v3 b,float r0,float r1,int seg=16,float bev=-1){ if(bev<0)bev=std::min(r0,r1)*0.15f; push(); v3 d=b-a; float l=len(d); M=M*mkxf(fromTo(v3(0,1,0),d),a); lathe({{1e-5f,0},{r0-bev,0},{r0,bev},{r1,l-bev},{r1-bev,l},{1e-5f,l}},seg,0.5f); pop(); }
  // sweep of a circle along points
  void tube(const std::vector<v3>&P,const std::function<float(float)>&rad,int seg=8,bool closed=false,bool caps=true){
    int n=(int)P.size(); if(n<2) return; nseed(); std::vector<v3> T(n); for(int i=0;i<n;i++){ v3 a=closed?P[(i+n-1)%n]:P[std::max(0,i-1)],b=closed?P[(i+1)%n]:P[std::min(n-1,i+1)]; T[i]=norm(b-a);} v3 u,w; basis(T[0],u,w); float L=0; u32 b0=(u32)v.size();
    int m=closed?n+1:n; for(int i=0;i<m;i++){ int k=i%n; if(i){ m3 r=fromTo(T[(i-1)%n],T[k]); u=norm(r*u); L+=len(P[k]-P[(i-1)%n]); } w=cross(T[k],u); float r=rad((float)i/(m-1)); for(int j=0;j<=seg;j++){ float a=TAU*j/seg; v3 d=u*std::cos(a)+w*std::sin(a); add(P[k]+d*r,d,v3(L,a*r,0)); } }
    for(int i=0;i<m-1;i++)for(int j=0;j<seg;j++){ u32 a=b0+i*(seg+1)+j; quad(a,a+1,a+seg+2,a+seg+1); }
    if(caps&&!closed) for(int e=0;e<2;e++){ int k=e?n-1:0; v3 nn=e?T[k]:-T[k]; u32 c=add(P[k],nn,v3(0,0,0)); u32 f=(u32)v.size(); for(int j=0;j<=seg;j++){ u32 s=b0+(e?(m-1):0)*(seg+1)+j; Vtx x=v[s]; x.n=norm(M.dir(nn)); v.push_back(x);} for(int j=0;j<seg;j++) if(e) tri(c,f+j,f+j+1); else tri(c,f+j+1,f+j); } }
  void tube(const std::vector<v3>&P,float r,int seg=8,bool closed=false,bool caps=true){ tube(P,[r](float){return r;},seg,closed,caps); }
  void rope(v3 a,v3 b,float r,int seg=5,float sag=0,int n=2){ std::vector<v3> P; for(int i=0;i<=n;i++){float s=(float)i/n;P.push_back(mix(a,b,s)+v3(0,-sag*4*s*(1-s),0));} tube(P,r,seg,false,false); }
  // general sheet with smooth normals; f(u,v)->position, tex = (u*su, v*sv)
  void sheet(int nu,int nv,const std::function<v3(float,float)>&f,float su,float sv,bool flip=false,const std::function<bool(float,float)>&keep=nullptr){
    nseed(); u32 b0=(u32)v.size(); std::vector<v3> P((nu+1)*(nv+1)); for(int j=0;j<=nv;j++)for(int i=0;i<=nu;i++)P[j*(nu+1)+i]=f((float)i/nu,(float)j/nv);
    for(int j=0;j<=nv;j++)for(int i=0;i<=nu;i++){ auto G=[&](int a,int b){a=std::clamp(a,0,nu);b=std::clamp(b,0,nv);return P[b*(nu+1)+a];}; v3 n=cross(G(i,j+1)-G(i,j-1),G(i+1,j)-G(i-1,j)); if(flip)n=-n; add(P[j*(nu+1)+i],n,v3(su*i/nu,sv*j/nv,0)); }
    for(int j=0;j<nv;j++)for(int i=0;i<nu;i++){ if(keep&&!keep((i+0.5f)/nu,(j+0.5f)/nv))continue; u32 a=b0+j*(nu+1)+i; if(!flip) quad(a,a+nu+1,a+nu+2,a+1); else quad(a,a+1,a+nu+2,a+nu+1); } }
  // extrude polygon (CCW, xy plane) along z from -h to h with bevel
  void extrude(const std::vector<P2>&poly,float h,float bev,bool smoothSide=false){
    nseed(); int n=(int)poly.size(); std::vector<P2> nn(n),in(n); float A=0; for(int i=0;i<n;i++){auto&a=poly[i],&b=poly[(i+1)%n];A+=a.x*b.y-a.y*b.x;} std::vector<P2> P=poly; if(A<0) std::reverse(P.begin(),P.end());
    std::vector<P2> en(n); for(int i=0;i<n;i++){float dx=P[(i+1)%n].x-P[i].x,dy=P[(i+1)%n].y-P[i].y,l=std::sqrt(dx*dx+dy*dy)+1e-12f;en[i]={dy/l,-dx/l};}
    for(int i=0;i<n;i++){P2 a=en[(i+n-1)%n],b=en[i];float x=a.x+b.x,y=a.y+b.y,l=std::sqrt(x*x+y*y)+1e-9f;nn[i]={x/l,y/l};float c=std::max(0.5f,nn[i].x*b.x+nn[i].y*b.y);in[i]={P[i].x-nn[i].x*bev/c,P[i].y-nn[i].y*bev/c};}
    std::vector<int> idx(n); for(int i=0;i<n;i++)idx[i]=i; std::vector<std::array<int,3>> T; auto cr=[&](int a,int b,int c){return (in[b].x-in[a].x)*(in[c].y-in[a].y)-(in[b].y-in[a].y)*(in[c].x-in[a].x);};
    int guard=0; while(idx.size()>3&&guard++<20000){ bool ok=false; int m=(int)idx.size(); for(int i=0;i<m;i++){ int a=idx[(i+m-1)%m],b=idx[i],c=idx[(i+1)%m]; if(cr(a,b,c)<=1e-14f)continue; bool in_=false; for(int k:idx){if(k==a||k==b||k==c)continue; if(cr(a,b,k)>=0&&cr(b,c,k)>=0&&cr(c,a,k)>=0){in_=true;break;}} if(in_)continue; T.push_back({a,b,c}); idx.erase(idx.begin()+i); ok=true; break; } if(!ok) break; } if(idx.size()==3)T.push_back({idx[0],idx[1],idx[2]});
    for(int s=0;s<2;s++){ float z=s?h:-h; v3 fn(0,0,s?1:-1); u32 b=(u32)v.size(); for(int i=0;i<n;i++)add(v3(in[i].x,in[i].y,z),fn,v3(in[i].x,in[i].y,z)); for(auto&q:T) if(s)tri(b+q[0],b+q[1],b+q[2]); else tri(b+q[0],b+q[2],b+q[1]);
      for(int i=0;i<n;i++){ int j=(i+1)%n; P2 na=smoothSide?nn[i]:en[i],nb=smoothSide?nn[j]:en[i]; float zz=s?h-bev:-h+bev; u32 a0=add(v3(in[i].x,in[i].y,z),fn,v3(in[i].x,in[i].y,z)),a1=add(v3(in[j].x,in[j].y,z),fn,v3(in[j].x,in[j].y,z)),c0=add(v3(P[i].x,P[i].y,zz),v3(na.x,na.y,0),v3(P[i].x,P[i].y,zz)),c1=add(v3(P[j].x,P[j].y,zz),v3(nb.x,nb.y,0),v3(P[j].x,P[j].y,zz)); if(s) quad(a0,c0,c1,a1); else quad(a0,a1,c1,c0); } }
    for(int i=0;i<n;i++){ int j=(i+1)%n; P2 na=smoothSide?nn[i]:en[i],nb=smoothSide?nn[j]:en[i]; float zl=-h+bev,zh=h-bev; u32 a=add(v3(P[i].x,P[i].y,zl),v3(na.x,na.y,0),v3(P[i].x,P[i].y,zl)),b=add(v3(P[j].x,P[j].y,zl),v3(nb.x,nb.y,0),v3(P[j].x,P[j].y,zl)),c=add(v3(P[j].x,P[j].y,zh),v3(nb.x,nb.y,0),v3(P[j].x,P[j].y,zh)),d=add(v3(P[i].x,P[i].y,zh),v3(na.x,na.y,0),v3(P[i].x,P[i].y,zh)); quad(a,b,c,d); } }
  void append(const Mesh&o){ u32 b=(u32)v.size(); v.insert(v.end(),o.v.begin(),o.v.end()); for(Tri q:o.t){q.a+=b;q.b+=b;q.c+=b;t.push_back(q);} }
  // smooth normals again for the triangles from index t0 on (after displacement)
  void renormal(size_t v0,size_t t0){ for(size_t i=v0;i<v.size();i++)v[i].n=v3(0,0,0); for(size_t i=t0;i<t.size();i++){auto&q=t[i];v3 n=cross(v[q.b].p-v[q.a].p,v[q.c].p-v[q.a].p);v[q.a].n+=n;v[q.b].n+=n;v[q.c].n+=n;} for(size_t i=v0;i<v.size();i++)v[i].n=norm(v[i].n); }
};
// Catmull-Rom through points
inline std::vector<v3> crom(const std::vector<v3>&P,int per,bool closed=false){ std::vector<v3> o; int n=(int)P.size(),m=closed?n:n-1; for(int i=0;i<m;i++)for(int k=0;k<per;k++){ float t=(float)k/per; auto G=[&](int j){return closed?P[(j%n+n)%n]:P[std::clamp(j,0,n-1)];}; v3 a=G(i-1),b=G(i),c=G(i+1),d=G(i+2); o.push_back((b*2.f+(c-a)*t+(a*2.f-b*5.f+c*4.f-d)*(t*t)+(b*3.f-a-c*3.f+d)*(t*t*t))*0.5f);} if(!closed)o.push_back(P.back()); return o; }
inline std::vector<P2> crom2(const std::vector<P2>&P,int per,bool closed=false){ std::vector<v3> q; for(auto&p:P)q.push_back(v3(p.x,p.y,0)); std::vector<P2> r; for(auto&p:crom(q,per,closed))r.push_back({p.x,p.y}); return r; }
