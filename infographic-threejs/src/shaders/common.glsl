precision highp float; precision highp int; precision highp sampler2D; precision highp sampler3D; precision highp isampler2D;
#define PI 3.14159265358979
#define sat(x) clamp(x,0.,1.)
// ---- hashes (integer, the same on every card)
uvec3 pcg3(uvec3 v){ v=v*1664525u+1013904223u; v.x+=v.y*v.z; v.y+=v.z*v.x; v.z+=v.x*v.y; v^=v>>16u; v.x+=v.y*v.z; v.y+=v.z*v.x; v.z+=v.x*v.y; return v; }
uint pcg1(uint v){ uint s=v*747796405u+2891336453u; uint w=((s>>((s>>28u)+4u))^s)*277803737u; return (w>>22u)^w; }
vec3 u3(uvec3 v){ return vec3(v>>8u)*(1./16777216.); }
float u1(uint v){ return float(v>>8u)*(1./16777216.); }
vec3 h33(vec3 p){ return u3(pcg3(uvec3(ivec3(floor(p))+ivec3(1<<20)))); }
float h31(vec3 p){ return h33(p).x; }
vec2 h22(vec2 p){ return u3(pcg3(uvec3(ivec3(floor(vec3(p,7.)))+ivec3(1<<20)))).xy; }
float h21(vec2 p){ return h22(p).x; }
// ---- low-discrepancy samples: Owen-scrambled Sobol pairs, one independent pair per "dimension"
uint rev(uint x){ x=((x&0x55555555u)<<1u)|((x>>1u)&0x55555555u); x=((x&0x33333333u)<<2u)|((x>>2u)&0x33333333u); x=((x&0x0f0f0f0fu)<<4u)|((x>>4u)&0x0f0f0f0fu); x=((x&0x00ff00ffu)<<8u)|((x>>8u)&0x00ff00ffu); return (x<<16u)|(x>>16u); }
uint lk(uint x,uint s){ x+=s; x^=x*0x6c50b47cu; x^=x*0xb82f1e52u; x^=x*0xc7afe638u; x^=x*0x8d22f6e6u; return x; }
uint gSeed; uint gIdx; uint gDim;
vec2 rnd2(){                                    // sample gIdx of the pair number gDim for this pixel
  uint s=pcg1(gSeed^(gDim*0x9e3779b9u)); gDim++;
  uint i=lk(rev(gIdx),s);                       // shuffled index, bit-reversed = first Sobol coordinate
  uint x=i, y=rev(i);
  uint v=0x80000000u, r=0u; for(int k=0;k<10;k++){ if((y&1u)!=0u) r^=v; y>>=1u; v^=v>>1u; } // ten bits are enough: up to 1024 samples
  uint s1=pcg1(s+1u), s2=pcg1(s+2u);
  x=rev(lk(rev(x),s1)); r=rev(lk(rev(r),s2));
  return vec2(x>>8u,r>>8u)*(1./16777216.);
}
// ---- small tools
mat2 rot(float a){ float c=cos(a),s=sin(a); return mat2(c,s,-s,c); }
void basis(vec3 n,out vec3 t,out vec3 b){ float s=n.z>=0.?1.:-1.,a=-1./(s+n.z),c=n.x*n.y*a; t=vec3(1.+s*n.x*n.x*a,s*c,-s*n.x); b=vec3(c,s+n.y*n.y*a,-n.y); }
vec3 cosDir(vec3 n,vec2 u){ float r=sqrt(u.x),a=2.*PI*u.y; vec3 t,b; basis(n,t,b); return normalize(t*(r*cos(a))+b*(r*sin(a))+n*sqrt(max(0.,1.-u.x))); }
float lum(vec3 c){ return dot(c,vec3(.2126,.7152,.0722)); }
vec3 hsv(float h,float s,float v){ vec3 k=abs(fract(vec3(h)+vec3(1.,2./3.,1./3.))*6.-3.); return v*mix(vec3(1.),sat(k-1.),s); }
vec3 toLin(vec3 c){ return mix(c/12.92,pow((c+.055)/1.055,vec3(2.4)),step(.04045,c)); }
// ---- noise
float vn(vec3 p){ vec3 i=floor(p),f=p-i; f=f*f*(3.-2.*f); 
  return mix(mix(mix(h31(i),h31(i+vec3(1,0,0)),f.x),mix(h31(i+vec3(0,1,0)),h31(i+vec3(1,1,0)),f.x),f.y),mix(mix(h31(i+vec3(0,0,1)),h31(i+vec3(1,0,1)),f.x),mix(h31(i+vec3(0,1,1)),h31(i+vec3(1,1,1)),f.x),f.y),f.z); }
float vn2(vec2 p){ vec2 i=floor(p),f=p-i; f=f*f*f*(f*(f*6.-15.)+10.); return mix(mix(h21(i),h21(i+vec2(1,0)),f.x),mix(h21(i+vec2(0,1)),h21(i+vec2(1,1)),f.x),f.y); }
