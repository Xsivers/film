// Four tileable noises for clouds: 0 soft fractal, 1 another one, 2 thin fibres, 3 puffs
#include common
uniform float uN; out vec4 o;
float g2(vec2 p,float per,float s){ vec2 i=floor(p),f=p-i; vec2 u=f*f*f*(f*(f*6.-15.)+10.); float r=0.; float v[4]; for(int k=0;k<4;k++){ vec2 c=vec2(k&1,k>>1); vec2 h=h22(mod(i+c,per)+s*131.)*6.2831853; v[k]=dot(vec2(cos(h.x),sin(h.x)),f-c); } return mix(mix(v[0],v[1],u.x),mix(v[2],v[3],u.x),u.y); }
float fbm(vec2 u,float b,float s,int n,float g){ float a=1.,r=0.,w=0.; for(int i=0;i<n;i++){ r+=a*g2(u*b,b,s+float(i)); w+=a; a*=g; b*=2.; } return r/w; }
float cel(vec2 p,float per,float s){ vec2 i=floor(p),f=p-i; float d=9.; for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++){ vec2 c=vec2(x,y); vec2 q=c+h22(mod(i+c,per)+s*57.)-f; d=min(d,dot(q,q)); } return sqrt(d); }
void main(){ vec2 u=gl_FragCoord.xy/uN; vec2 w=vec2(fbm(u,4.,1.,4,.5),fbm(u,4.,2.,4,.5)); float a=fbm(u,4.,3.,8,.55)*1.9+.5, b=fbm(u,6.,4.,8,.6)*1.9+.5;
  vec2 q=u+w*.16; float f=fbm(q,8.,5.,7,.58); float fib=1.-abs(f)*4.2; float p=0.,k=.6,s=8.; for(int i=0;i<4;i++){ p+=k*(1.-cel((u+w*.05)*s,s,float(i))); k*=.5; s*=2.; } o=vec4(a,b,fib,p); }
