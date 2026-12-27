// Stadium waves: every layer of the cube runs its own one around the corner, a sharp front and a soft tail. On the roof they start at the hero
#include common
uniform float uTime; out vec4 o;
float front(float x){ return x>0.?exp(-x*x/(95.*95.)):exp(-x*x/(300.*300.)); }                                  // x: metres ahead of the front
float run(float s,float z,float dir,float v,float off,float per,float bend){ float wob=190.*(vn2(vec2(z*.0034+off,off*.7+s*.0006))-.5); float x=mod(s*dir-v*uTime+off+wob+bend*z,per)-per*.5; float m=.74+.26*smoothstep(.25,.70,vn2(vec2(s*.0026+off,z*.0048+off))); return front(x)*m*.85; }
void main(){ vec2 q=gl_FragCoord.xy*4.; float w=0.;
  if(q.y>1440.){ if(q.x<1440.){ float d=length(q-vec2(1440.,1440.)); w=front(mod(d-330.*uTime+200.+60.*(vn2(q*.006)-.5),1050.)-525.); } }
  else { float s=q.x,z=q.y; int k=799-int(z/1.8); w=k<5?run(s,z,1.,300.,150.,1300.,0.):k<42?run(s,z,-1.,250.,420.,1500.,.25):k<107?run(s,z,1.,280.,1010.,1650.,-.2):k<179?run(s,z,-1.,310.,60.,1550.,.2):k<331?run(s,z,1.,260.,330.,1700.,-.22):run(s,z,-1.,290.,760.,1450.,.30); }
  o=vec4(min(w,1.),0,0,1); }
