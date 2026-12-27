#include common
in vec3 position,dat; uniform vec3 uUp,uR,uU,uF,uLay[6],uSunV; uniform float uAlt,uTan,uAsp,uPx,uFr,uGain; uniform sampler2D tWeather; uniform mat3 uENU; flat out vec4 vC; flat out vec2 vS;
void main(){ const float RG=6371000.; float age=uFr-dat.z; vec3 v=position*RG-uUp*(RG+uAlt); float z=dot(v,uF); float cv=dot(position,normalize(-v)); vC=vec4(0); vS=vec2(1); gl_Position=vec4(9.,9.,9.,1.); gl_PointSize=1.; if(age<0.||cv<.012||z<1.) return;
  float p=max(dat.x,350.); int g=int(dat.y+.5); float I=pow(p/1e5,.72)*1.05; float big=sat(log2(p/2e5)/6.); 
  vec3 X=uENU*position; vec4 w=textureLod(tWeather,vec2(atan(X.y,X.x)/(2.*PI)+.5,.5-asin(clamp(X.z,-1.,1.))/PI),1.); float cl=sat(w.x*1.1+w.y*.12);
  float fl=exp(-age/3.0), st=smoothstep(0.,1.,age); vec3 gold=mix(vec3(1.,.60,.235),vec3(1.,.74,.42),big); vec3 c=mix(uLay[g]*1.25,gold,smoothstep(1.,10.5,age)); 
  I*=mix(1.,.30,cl)*mix(.35,1.,smoothstep(.0,.35,cv)); I=I*(1.+3.2*fl)+fl*.16*pow(p/1e4,.22); float s=(.62+.62*big+.45*fl*(.4+big)+cl*.8)*uPx; float k=max(s,.52); float day=smoothstep(-.02,.06,dot(position,uSunV)); I*=1.-day*.9;
  vC=vec4(c*I*uGain*uPx*uPx/(2.*PI*k*k)*st,1.); vS=vec2(k,ceil(k*3.2)*2.+1.); gl_PointSize=vS.y; gl_Position=vec4(dot(v,uR)/(uTan*uAsp),dot(v,uU)/uTan,0.,z); }
