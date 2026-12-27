// bvh.h - 8-wide bounding volume hierarchy, AVX2 traversal, binned SAH build
#pragma once
#include "base.h"
#include "mesh.h"
#include <memory>
#include <omp.h>
struct TriHit{ float t=INF,u=0,v=0; u32 prim=~0u; };
struct Bvh{
  struct alignas(32) Node{ float b[6][8]; u32 c[8]; u32 pad[8]; };
  struct alignas(32) Leaf{ float v0[3][8],e1[3][8],e2[3][8]; u32 id[8]; };
  std::vector<Node> nodes; std::vector<Leaf> leaves; box3 bb; bool empty=true;
  struct Tmp{ box3 b[8]; std::unique_ptr<Tmp> ch[8]; int lo[8],hi[8]; int n=0; };
  struct Prim{ box3 b; v3 c; };
  std::vector<Prim> P; std::vector<u32> idx;
  static constexpr int LEAF=8;
  void range(int lo,int hi,box3&b,box3&cb){ for(int i=lo;i<hi;i++){b.add(P[idx[i]].b);cb.add(P[idx[i]].c);} }
  int split(int lo,int hi,const box3&cb){ // returns mid
    int n=hi-lo; v3 e=cb.hi-cb.lo; float best=INF; int ba=-1,bs=0; const int NB=n>4096?32:(n>64?16:8);
    for(int a=0;a<3;a++){ if(e[a]<1e-12f) continue; box3 bb[32]; int cnt[32]={0}; float k=NB*0.9999f/e[a]; for(int i=lo;i<hi;i++){const Prim&p=P[idx[i]];int q=std::min(NB-1,std::max(0,(int)((p.c[a]-cb.lo[a])*k)));bb[q].add(p.b);cnt[q]++;}
      box3 r[32]; box3 acc; for(int i=NB-1;i>0;i--){acc.add(bb[i]);r[i]=acc;} acc=box3(); int c=0; int tot=n; for(int i=1;i<NB;i++){acc.add(bb[i-1]);c+=cnt[i-1]; if(!c||c==tot)continue; float s=acc.area()*std::ceil(c/4.f)+r[i].area()*std::ceil((tot-c)/4.f); if(s<best){best=s;ba=a;bs=i;}} }
    if(ba<0) return (lo+hi)/2; float k=NB*0.9999f/e[ba]; auto it=std::partition(idx.begin()+lo,idx.begin()+hi,[&](u32 q){return std::min(NB-1,std::max(0,(int)((P[q].c[ba]-cb.lo[ba])*k)))<bs;}); int m=(int)(it-idx.begin()); if(m==lo||m==hi) m=(lo+hi)/2; return m; }
  std::unique_ptr<Tmp> build(int lo,int hi){
    auto T=std::make_unique<Tmp>(); struct R{int lo,hi;box3 b,cb;}; R r[8]; int n=1; r[0].lo=lo;r[0].hi=hi; range(lo,hi,r[0].b,r[0].cb);
    while(n<8){ int k=-1; float ba=-1; for(int i=0;i<n;i++) if(r[i].hi-r[i].lo>LEAF||(n==1&&r[i].hi-r[i].lo>1)){float a=r[i].b.area()*(r[i].hi-r[i].lo>LEAF?1.f:0.001f);if(a>ba){ba=a;k=i;}} if(k<0) break; int m=split(r[k].lo,r[k].hi,r[k].cb); R a,b; a.lo=r[k].lo;a.hi=m;b.lo=m;b.hi=r[k].hi; range(a.lo,a.hi,a.b,a.cb);range(b.lo,b.hi,b.b,b.cb); r[k]=a; r[n++]=b; }
    T->n=n; for(int i=0;i<n;i++){ T->b[i]=r[i].b;T->lo[i]=r[i].lo;T->hi[i]=r[i].hi; if(r[i].hi-r[i].lo>LEAF){ int L=r[i].lo,H=r[i].hi; if(H-L>3000){
      #pragma omp task shared(T) firstprivate(i,L,H)
      T->ch[i]=build(L,H); } else T->ch[i]=build(L,H); } }
    #pragma omp taskwait
    return T; }
  u32 flat(Tmp*T,const std::function<void(u32,v3&,v3&,v3&)>&get){ u32 me=(u32)nodes.size(); nodes.emplace_back(); u32 ch[8]; for(int i=0;i<8;i++)ch[i]=~0u;
    for(int i=0;i<T->n;i++){ if(T->ch[i]) ch[i]=flat(T->ch[i].get(),get); else { u32 li=(u32)leaves.size(); leaves.emplace_back(); Leaf&f=leaves.back(); memset(&f,0,sizeof f); int k=0; for(int j=T->lo[i];j<T->hi[i];j++,k++){ v3 a,b,c; get(idx[j],a,b,c); v3 e1=b-a,e2=c-a; for(int q=0;q<3;q++){f.v0[q][k]=a[q];f.e1[q][k]=e1[q];f.e2[q][k]=e2[q];} f.id[k]=idx[j]; } for(;k<8;k++) f.id[k]=~0u; ch[i]=0x80000000u|li; } }
    Node&N=nodes[me]; for(int i=0;i<8;i++){ N.c[i]=ch[i]; N.pad[i]=0; for(int q=0;q<3;q++){ if(i<T->n){N.b[q][i]=T->b[i].lo[q];N.b[q+3][i]=T->b[i].hi[q];} else {N.b[q][i]=INF;N.b[q+3][i]=-INF;} } } return me; }
  void build(const Mesh&m,int threads=4){ int n=(int)m.t.size(); nodes.clear();leaves.clear();bb=box3();empty=n==0; if(!n)return; P.resize(n);idx.resize(n);
    #pragma omp parallel for num_threads(threads) schedule(static)
    for(int i=0;i<n;i++){ const Tri&q=m.t[i]; box3 b; b.add(m.v[q.a].p);b.add(m.v[q.b].p);b.add(m.v[q.c].p); P[i].b=b;P[i].c=(b.lo+b.hi)*0.5f; idx[i]=i; }
    for(int i=0;i<n;i++)bb.add(P[i].b); std::unique_ptr<Tmp> T;
    #pragma omp parallel num_threads(threads)
    #pragma omp single
    T=build(0,n);
    nodes.reserve(n/12+8);leaves.reserve(n/5+8); flat(T.get(),[&](u32 k,v3&a,v3&b,v3&c){const Tri&q=m.t[k];a=m.v[q.a].p;b=m.v[q.b].p;c=m.v[q.c].p;}); std::vector<Prim>().swap(P);std::vector<u32>().swap(idx); }
  size_t bytes()const{return nodes.size()*sizeof(Node)+leaves.size()*sizeof(Leaf);}
  template<bool ANY> bool trace(v3 o,v3 d,float tmin,float&tmax,TriHit&h)const{
    if(empty) return false; v3 id=safeInv(d); { float a,b; if(!hitBox(bb,o,id,tmax,a,b)) return false; }
    const __m256 ox=_mm256_set1_ps(o.x),oy=_mm256_set1_ps(o.y),oz=_mm256_set1_ps(o.z),ix=_mm256_set1_ps(id.x),iy=_mm256_set1_ps(id.y),iz=_mm256_set1_ps(id.z);
    const int nx=id.x<0?3:0,ny=id.y<0?4:1,nz=id.z<0?5:2,fx=3-nx,fy=5-ny,fz=7-nz;
    struct S{u32 c;float t;} st[96]; int sp=0; u32 cur=0; bool hit=false; const __m256 vmn=_mm256_set1_ps(tmin);
    const __m256 dx=_mm256_set1_ps(d.x),dy=_mm256_set1_ps(d.y),dz=_mm256_set1_ps(d.z);
    while(true){
      if(!(cur&0x80000000u)){
        const Node&N=nodes[cur]; __m256 tn=_mm256_max_ps(_mm256_max_ps(_mm256_mul_ps(_mm256_sub_ps(_mm256_load_ps(N.b[nx]),ox),ix),_mm256_mul_ps(_mm256_sub_ps(_mm256_load_ps(N.b[ny]),oy),iy)),_mm256_max_ps(_mm256_mul_ps(_mm256_sub_ps(_mm256_load_ps(N.b[nz]),oz),iz),vmn));
        __m256 tf=_mm256_min_ps(_mm256_min_ps(_mm256_mul_ps(_mm256_sub_ps(_mm256_load_ps(N.b[fx]),ox),ix),_mm256_mul_ps(_mm256_sub_ps(_mm256_load_ps(N.b[fy]),oy),iy)),_mm256_min_ps(_mm256_mul_ps(_mm256_sub_ps(_mm256_load_ps(N.b[fz]),oz),iz),_mm256_set1_ps(tmax)));
        tf=_mm256_mul_ps(tf,_mm256_set1_ps(1.0000004f)); u32 m=(u32)_mm256_movemask_ps(_mm256_cmp_ps(tn,tf,_CMP_LE_OQ));
        if(m){ if(!(m&(m-1))){ cur=N.c[__builtin_ctz(m)]; continue; }
          alignas(32) float t[8]; _mm256_store_ps(t,tn); int s0=sp; while(m){int i=__builtin_ctz(m);m&=m-1; S e{N.c[i],t[i]}; int j=sp++; while(j>s0&&st[j-1].t<e.t){st[j]=st[j-1];j--;} st[j]=e;} cur=st[--sp].c; continue; }
      } else {
        const Leaf&F=leaves[cur&0x7fffffffu]; __m256 e1x=_mm256_load_ps(F.e1[0]),e1y=_mm256_load_ps(F.e1[1]),e1z=_mm256_load_ps(F.e1[2]),e2x=_mm256_load_ps(F.e2[0]),e2y=_mm256_load_ps(F.e2[1]),e2z=_mm256_load_ps(F.e2[2]);
        __m256 px=_mm256_fmsub_ps(dy,e2z,_mm256_mul_ps(dz,e2y)),py=_mm256_fmsub_ps(dz,e2x,_mm256_mul_ps(dx,e2z)),pz=_mm256_fmsub_ps(dx,e2y,_mm256_mul_ps(dy,e2x));
        __m256 det=_mm256_fmadd_ps(e1x,px,_mm256_fmadd_ps(e1y,py,_mm256_mul_ps(e1z,pz))); __m256 inv=_mm256_div_ps(_mm256_set1_ps(1),det);
        __m256 tx=_mm256_sub_ps(ox,_mm256_load_ps(F.v0[0])),ty=_mm256_sub_ps(oy,_mm256_load_ps(F.v0[1])),tz=_mm256_sub_ps(oz,_mm256_load_ps(F.v0[2]));
        __m256 u=_mm256_mul_ps(_mm256_fmadd_ps(tx,px,_mm256_fmadd_ps(ty,py,_mm256_mul_ps(tz,pz))),inv);
        __m256 qx=_mm256_fmsub_ps(ty,e1z,_mm256_mul_ps(tz,e1y)),qy=_mm256_fmsub_ps(tz,e1x,_mm256_mul_ps(tx,e1z)),qz=_mm256_fmsub_ps(tx,e1y,_mm256_mul_ps(ty,e1x));
        __m256 w=_mm256_mul_ps(_mm256_fmadd_ps(dx,qx,_mm256_fmadd_ps(dy,qy,_mm256_mul_ps(dz,qz))),inv);
        __m256 t=_mm256_mul_ps(_mm256_fmadd_ps(e2x,qx,_mm256_fmadd_ps(e2y,qy,_mm256_mul_ps(e2z,qz))),inv);
        const __m256 e=_mm256_set1_ps(-1e-6f); __m256 M=_mm256_and_ps(_mm256_cmp_ps(u,e,_CMP_GE_OQ),_mm256_cmp_ps(w,e,_CMP_GE_OQ)); M=_mm256_and_ps(M,_mm256_cmp_ps(_mm256_add_ps(u,w),_mm256_set1_ps(1.000001f),_CMP_LE_OQ)); M=_mm256_and_ps(M,_mm256_and_ps(_mm256_cmp_ps(t,vmn,_CMP_GT_OQ),_mm256_cmp_ps(t,_mm256_set1_ps(tmax),_CMP_LT_OQ)));
        u32 m=(u32)_mm256_movemask_ps(M); if(m){ alignas(32) float T[8]; _mm256_store_ps(T,t); int bi=-1; float bt=tmax; while(m){int i=__builtin_ctz(m);m&=m-1; if(F.id[i]!=~0u&&T[i]<bt){bt=T[i];bi=i;}} if(bi>=0){ if constexpr(ANY) return true; alignas(32) float U[8],W[8]; _mm256_store_ps(U,u);_mm256_store_ps(W,w); tmax=bt;h.t=bt;h.u=U[bi];h.v=W[bi];h.prim=F.id[bi];hit=true; } } }
      do{ if(!sp) return hit; --sp; } while(st[sp].t>tmax); cur=st[sp].c; } }
  FI bool occluded(v3 o,v3 d,float tmin,float tmax)const{ TriHit h; float t=tmax; return trace<true>(o,d,tmin,t,h); }
};
