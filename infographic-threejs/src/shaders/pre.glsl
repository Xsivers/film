// Before denoising: light without colour (picture divided by the guide) in an eye-like scale, and in alpha the measured noise of the mean, a little smoothed
#include common
uniform sampler2D tA,tB,tG; out vec4 o;
vec3 T(vec3 c){ return pow(min(max(c,0.),12.),vec3(.4545)); }
void main(){ ivec2 p=ivec2(gl_FragCoord.xy),mx=textureSize(tA,0)-1; vec4 a=texelFetch(tA,p,0),b=texelFetch(tB,p,0),g=texelFetch(tG,p,0); vec3 G=g.rgb/max(a.a+b.a,1.)+.03, m=(a.rgb+b.rgb)/max(a.a+b.a,1.)/G; float v=0.,w=0.,v0=0.;
  for(int y=-2;y<=2;y++) for(int x=-2;x<=2;x++){ ivec2 q=clamp(p+ivec2(x,y),ivec2(0),mx); vec4 c=texelFetch(tA,q,0),d=texelFetch(tB,q,0),h=texelFetch(tG,q,0); vec3 H=h.rgb/max(c.a+d.a,1.)+.03; vec3 e=T(c.rgb/max(c.a,1.)/H)-T(d.rgb/max(d.a,1.)/H); float k=exp(-float(x*x+y*y)*.35),s=dot(e,e)/12.; if(x==0&&y==0) v0=s; v+=s*k; w+=k; }
  o=vec4(T(m),max(v/w,v0*.5)); }
