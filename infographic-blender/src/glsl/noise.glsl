// noise.glsl: gradient noise on integer hashes (no sine tricks: the same on every card, no seams)
uvec3 pcg3(uvec3 v){ v=v*1664525u+1013904223u; v.x+=v.y*v.z; v.y+=v.z*v.x; v.z+=v.x*v.y; v^=v>>16u; v.x+=v.y*v.z; v.y+=v.z*v.x; v.z+=v.x*v.y; return v; }
vec3 h33(vec3 p){ return vec3(pcg3(uvec3(ivec3(floor(p))+ivec3(1<<20))))/4294967295.; }
float gdot(ivec3 i, vec3 f){ uint h=pcg3(uvec3(i+ivec3(1<<20))).x&15u; float u=h<8u?f.x:f.y, v=h<4u?f.y:(h==12u||h==14u?f.x:f.z); return ((h&1u)==0u?u:-u)+((h&2u)==0u?v:-v); }
float gn(vec3 p){ vec3 fl=floor(p), f=p-fl; ivec3 i=ivec3(fl); vec3 w=f*f*f*(f*(f*6.-15.)+10.);
 return mix(mix(mix(gdot(i,f),gdot(i+ivec3(1,0,0),f-vec3(1,0,0)),w.x),mix(gdot(i+ivec3(0,1,0),f-vec3(0,1,0)),gdot(i+ivec3(1,1,0),f-vec3(1,1,0)),w.x),w.y),mix(mix(gdot(i+ivec3(0,0,1),f-vec3(0,0,1)),gdot(i+ivec3(1,0,1),f-vec3(1,0,1)),w.x),mix(gdot(i+ivec3(0,1,1),f-vec3(0,1,1)),gdot(i+ivec3(1,1,1),f-vec3(1,1,1)),w.x),w.y),w.z); }
const mat3 RM=mat3(.00,.80,.60,-.80,.36,-.48,-.60,-.48,.64);
// fractal sum that stops where a feature becomes smaller than the pixel: fw = pixel size in units of p. Fades the last octave: no popping
float fbmL(vec3 p, int o, float g, float fw){ float a=.5,s=0.; for(int i=0;i<o;i++){ float k=clamp(1.5-fw*2.2,0.,1.); if(k<=0.) break; s+=a*k*gn(p); p=RM*p*2.03+vec3(17.1,3.7,9.2); fw*=2.03; a*=g; } return s; }
float ridgeL(vec3 p, int o, float g, float fw){ float a=.5,s=0.,w=1.; for(int i=0;i<o;i++){ float k=clamp(1.5-fw*2.2,0.,1.); if(k<=0.) break; float n=1.-abs(gn(p)); n*=n; s+=a*n*w*k; w=clamp(n*1.4,0.,1.); p=RM*p*2.07+vec3(5.1,13.7,2.2); fw*=2.07; a*=g; } return s; }
float hash12(vec2 p){ return float(pcg3(uvec3(ivec3(p,7)+ivec3(1<<20))).x)/4294967295.; }
