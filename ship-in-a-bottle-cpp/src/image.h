// image.h - PNG writer (own deflate: dynamic Huffman + run lengths), raw float buffers
#pragma once
#include "base.h"
#include <queue>
struct Img{ int w=0,h=0; std::vector<v3> p; Img(){} Img(int W,int H):w(W),h(H),p((size_t)W*H){} v3& at(int x,int y){return p[(size_t)y*w+x];} const v3& at(int x,int y)const{return p[(size_t)y*w+x];}
  v3 cl(int x,int y)const{x=std::clamp(x,0,w-1);y=std::clamp(y,0,h-1);return at(x,y);} };
namespace png{
struct BitW{ std::vector<u8>&o; u64 b=0; int n=0; void put(u32 v,int c){ b|=(u64)v<<n; n+=c; while(n>=8){o.push_back((u8)b);b>>=8;n-=8;} } void flush(){ if(n>0){o.push_back((u8)b);b=0;n=0;} } };
inline u32 rev(u32 v,int n){u32 r=0;for(int i=0;i<n;i++){r=(r<<1)|(v&1);v>>=1;}return r;}
inline void huff(std::vector<u32> f,int maxl,std::vector<int>&L){ // code lengths, limited
  int n=(int)f.size(); L.assign(n,0);
  while(true){ struct N{u64 f;int l,r;}; std::vector<N> t; using P=std::pair<u64,int>; std::priority_queue<P,std::vector<P>,std::greater<P>> q;
    for(int i=0;i<n;i++) if(f[i]){t.push_back({f[i],-1-i,0});q.push({f[i],(int)t.size()-1});}
    if(q.empty()) return; if(q.size()==1){L[-1-t[0].l]=1;return;}
    while(q.size()>1){auto a=q.top();q.pop();auto b=q.top();q.pop();t.push_back({a.first+b.first,a.second,b.second});q.push({a.first+b.first,(int)t.size()-1});}
    int mx=0; std::fill(L.begin(),L.end(),0); std::vector<std::pair<int,int>> st{{(int)t.size()-1,0}};
    while(!st.empty()){auto[i,d]=st.back();st.pop_back(); if(t[i].l<0){L[-1-t[i].l]=d;mx=std::max(mx,d);} else {st.push_back({t[i].l,d+1});st.push_back({t[i].r,d+1});}}
    if(mx<=maxl) return; for(auto&x:f) if(x) x=(x+1)/2; } }
inline void codes(const std::vector<int>&L,std::vector<u32>&C){ int bl[17]={0}; for(int l:L)bl[l]++; bl[0]=0; u32 nc[17]={0},c=0; for(int i=1;i<=16;i++){c=(c+bl[i-1])<<1;nc[i]=c;} C.assign(L.size(),0); for(size_t i=0;i<L.size();i++) if(L[i]) C[i]=rev(nc[L[i]]++,L[i]); }
inline void deflateBlock(BitW&bw,const u8*d,size_t n,bool last){
  std::vector<u32> tok; tok.reserve(n); std::vector<u32> fl(286,0),fd(30,0); // tokens: literal or (1<<16|len)
  static const int lb[29]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258}, le[29]={0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
  auto lc=[&](int l){int k=28;while(lb[k]>l)k--;return k;};
  for(size_t i=0;i<n;){ size_t r=0; if(i>0){while(r<258&&i+r<n&&d[i+r]==d[i-1])r++;} if(r>=4){tok.push_back(0x10000u|(u32)r);fl[257+lc((int)r)]++;fd[0]++;i+=r;} else {tok.push_back(d[i]);fl[d[i]]++;i++;} }
  fl[256]++; if(!fd[0])fd[0]=1; std::vector<int> Ll,Ld; huff(fl,15,Ll);huff(fd,15,Ld); std::vector<u32> Cl,Cd; codes(Ll,Cl);codes(Ld,Cd);
  int hl=286;while(hl>257&&!Ll[hl-1])hl--; int hd=1; std::vector<int> all(Ll.begin(),Ll.begin()+hl); all.insert(all.end(),Ld.begin(),Ld.begin()+hd);
  std::vector<std::array<int,3>> rl; std::vector<u32> fc(19,0);
  for(size_t i=0;i<all.size();){ size_t r=1;while(i+r<all.size()&&all[i+r]==all[i])r++; int v=all[i];
    if(v==0&&r>=3){int k=(int)std::min<size_t>(r,138); if(k<=10){rl.push_back({17,k-3,3});fc[17]++;} else {rl.push_back({18,k-11,7});fc[18]++;} i+=k;}
    else { rl.push_back({v,0,0});fc[v]++;i++;r--; while(r>=3){int k=(int)std::min<size_t>(r,6);rl.push_back({16,k-3,2});fc[16]++;i+=k;r-=k;} } }
  std::vector<int> Lc; huff(fc,7,Lc); std::vector<u32> Cc; codes(Lc,Cc); static const int ord[19]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
  int hc=19;while(hc>4&&!Lc[ord[hc-1]])hc--;
  bw.put(last?1:0,1);bw.put(2,2);bw.put(hl-257,5);bw.put(hd-1,5);bw.put(hc-4,4); for(int i=0;i<hc;i++)bw.put(Lc[ord[i]],3);
  for(auto&r:rl){bw.put(Cc[r[0]],Lc[r[0]]); if(r[2])bw.put(r[1],r[2]);}
  for(u32 t:tok){ if(t&0x10000u){int l=t&0xffff,k=lc(l);bw.put(Cl[257+k],Ll[257+k]);if(le[k])bw.put(l-lb[k],le[k]);bw.put(Cd[0],Ld[0]);} else bw.put(Cl[t],Ll[t]); }
  bw.put(Cl[256],Ll[256]); }
inline u32 crc(const u8*d,size_t n,u32 c=0xffffffffu){ static u32 T[256]; static bool init=[](){for(u32 i=0;i<256;i++){u32 k=i;for(int j=0;j<8;j++)k=k&1?0xEDB88320u^(k>>1):k>>1;T[i]=k;}return true;}(); (void)init; for(size_t i=0;i<n;i++)c=T[(c^d[i])&255]^(c>>8); return c; }
inline bool write(const std::string&fn,int w,int h,const u8*rgb,int ch=3){
  std::vector<u8> raw; raw.reserve((size_t)h*(w*ch+1)); std::vector<u8> best(w*ch),cur(w*ch),zero(w*ch,0);
  for(int y=0;y<h;y++){ const u8*r=rgb+(size_t)y*w*ch,*u=y?r-w*ch:zero.data(); long long bs=1LL<<60; int bf=0;
    for(int f=1;f<=4;f++){ if(f==3) continue; long long s=0; for(int i=0;i<w*ch;i++){ int a=i>=ch?r[i-ch]:0,b=u[i],c=i>=ch?u[i-ch]:0,p; if(f==1)p=a; else if(f==2)p=b; else {int q=a+b-c,pa=abs(q-a),pb=abs(q-b),pc=abs(q-c);p=pa<=pb&&pa<=pc?a:(pb<=pc?b:c);} cur[i]=(u8)(r[i]-p); s+=abs((int)(int8_t)cur[i]); } if(s<bs){bs=s;bf=f;best.swap(cur);} }
    raw.push_back((u8)bf); raw.insert(raw.end(),best.begin(),best.end()); }
  std::vector<u8> z; z.push_back(0x78);z.push_back(0x9c); {BitW bw{z}; const size_t B=1<<18; for(size_t i=0;i<raw.size();i+=B)deflateBlock(bw,raw.data()+i,std::min(B,raw.size()-i),i+B>=raw.size()); bw.flush();}
  u32 a=1,b=0; for(size_t i=0;i<raw.size();){size_t e=std::min(raw.size(),i+5000);for(;i<e;i++){a+=raw[i];b+=a;}a%=65521;b%=65521;} u32 ad=(b<<16)|a; for(int i=3;i>=0;i--)z.push_back((u8)(ad>>(8*i)));
  std::string tmp=fn+".tmp"; FILE*f=fopen(tmp.c_str(),"wb"); if(!f)return false; const u8 sig[8]={0x89,'P','N','G',13,10,26,10}; fwrite(sig,1,8,f);
  auto chunk=[&](const char*t,const std::vector<u8>&d){ u32 n=(u32)d.size(); u8 q[4]={(u8)(n>>24),(u8)(n>>16),(u8)(n>>8),(u8)n}; fwrite(q,1,4,f); std::vector<u8> x(t,t+4); x.insert(x.end(),d.begin(),d.end()); fwrite(x.data(),1,x.size(),f); u32 c=~crc(x.data(),x.size()); u8 e[4]={(u8)(c>>24),(u8)(c>>16),(u8)(c>>8),(u8)c}; fwrite(e,1,4,f); };
  std::vector<u8> ih={(u8)(w>>24),(u8)(w>>16),(u8)(w>>8),(u8)w,(u8)(h>>24),(u8)(h>>16),(u8)(h>>8),(u8)h,8,(u8)(ch==1?0:2),0,0,0}; chunk("IHDR",ih); chunk("IDAT",z); chunk("IEND",{}); fclose(f);
  remove(fn.c_str()); return rename(tmp.c_str(),fn.c_str())==0; }
}
