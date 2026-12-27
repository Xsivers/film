// The sky as the cube sees it, for the light that bounces: azimuth x elevation, below the horizon lit sand
#include common
uniform vec3 uSun, uSunE; uniform float uEnvAlt;
#include atmo
float boxDummy; 
#include air
float boxShadow(vec3 p,vec3 l){ return 1.; }
out vec4 o;
void main(){ vec2 u=gl_FragCoord.xy/vec2(256.,128.); float a=(u.x-.5)*2.*PI,e=(u.y-.5)*PI; vec3 d=vec3(sin(a)*cos(e),cos(a)*cos(e),sin(e)); gUp=vec3(0,0,1); gAlt=uEnvAlt; vec3 L,T,S=vec3(0); 
  vec3 dd=normalize(vec3(d.xy,max(d.z,.004))); for(int i=0;i<4;i++){ air(dd,0.,1e9,(float(i)+.5)/4.,24,false,L,T); S+=L*.25; }
  if(d.z<0.){ vec3 sky=uSunE*max(uSun.z,0.)/PI; vec3 L2,T2; air(normalize(vec3(uSun.yx*vec2(1,-1),.8)),0.,1e9,.5,24,false,L2,T2); S=mix(S,vec3(.47,.36,.245)*(sky+L2*1.1),smoothstep(0.,-.03,d.z)); }
  o=vec4(S,1.); }
