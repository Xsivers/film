#include common
uniform sampler2D tS; uniform vec2 uPx; uniform int uUp; uniform float uFirst; out vec4 o;     // bloom pyramid: 13-tap down, 9-tap tent up
#define S(x,y) textureLod(tS,u+vec2(x,y)*uPx,0.)
vec4 kar(vec4 a){ a.rgb/=max(a.a,1.); a.a=1.; return a; }
void main(){ vec2 u=gl_FragCoord.xy*uPx*(uUp==1?.5:2.); if(uFirst>.5) u=gl_FragCoord.xy*uPx*2.;
  vec4 c=S(0,0)*.125+(S(-2,-2)+S(2,-2)+S(-2,2)+S(2,2))*.03125+(S(0,-2)+S(-2,0)+S(2,0)+S(0,2))*.0625+(S(-1,-1)+S(1,-1)+S(-1,1)+S(1,1))*.125; o=vec4(min(c.rgb,vec3(400.)),1.); }
