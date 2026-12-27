#include common
in vec3 position; in vec4 tg,ex; uniform vec3 uUp,uR,uU,uF,uLay[6]; uniform float uAlt,uTan,uAsp,uPx,uFr,uWave,uWaveT; uniform vec2 uRes; out vec3 vC; out float vW,vT;
const float RG=6371000.;
vec3 at(float th,vec2 d,float A,float hk){ float h=A*RG*hk*sin(PI*sat(th/A)); return vec3(sin(th)*d,cos(th))*(RG+h)-uUp*(RG+uAlt); }
vec4 pr(vec3 v){ return vec4(dot(v,uR)/(uTan*uAsp),dot(v,uU)/uTan,0.,dot(v,uF)); }
void main(){ float A=tg.w; vec2 d=normalize(tg.xy); float late=ex.z*.55; float hd=min(uWave*mix(.30+1.35*ex.w*ex.w+.25*ex.z,1.+.10*ex.w,smoothstep(.04,.85,uWave))+.004,A), tl=min(mix(uWaveT,uWave,late)*(1.-.0),A); float age=uFr-ex.y; vC=vec3(0); vW=position.y; vT=0.; gl_Position=vec4(9.,9.,9.,1.); if(hd-tl<1e-5) return;
  float t=position.x, th=mix(tl,hd,t), hk=.030+.075*ex.w; vec3 v=at(th,d,A,hk); vec3 up=normalize(v+uUp*(RG+uAlt)); if(dot(up,normalize(-v))<-.10) return; vec4 a=pr(v),b=pr(at(th+.004,d,A,hk)); vec2 s=normalize((b.xy/b.w-a.xy/a.w)*uRes+1e-6); vec2 n=vec2(-s.y,s.x);
  vT=t; float w=(mix(.35,.85,t*t)+.55*smoothstep(.90,1.,t))*uPx; float wd=max(w,.95); a.xy+=n*position.y*wd*2./uRes*a.w; gl_Position=a; int g=int(ex.x+.5); float I=(pow(t,2.4)+.9*pow(t,26.))*(.45+1.9*ex.z*ex.z)*(w/wd)*1.7; I*=smoothstep(0.,.05,uWave)*mix(.030,.60,smoothstep(.05,.80,uWave))*(1.-.45*smoothstep(.9,1.4,uWave)); vC=mix(uLay[g],vec3(1.,.95,.86),.62*pow(t,14.))*I; }
