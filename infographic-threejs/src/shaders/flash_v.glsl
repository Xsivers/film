#include common
in vec3 position; in vec2 ex; uniform vec3 uP,uR,uU,uF; uniform float uTan,uAsp,uPx,uFr,uFlashK; flat out vec4 vC; flat out float vS;
void main(){ // every camera fires again and again, each time from another place would be too costly: a slot moves to a new person instead
  vec3 v=position-uP; float z=dot(v,uF); float age=uFr-ex.x; vC=vec4(0); vS=1.; gl_Position=vec4(9.,9.,9.,1.); gl_PointSize=1.; if(age<-.5||age>2.6||z<20.) return; float I=age<.5?1.:age<1.5?.42:.10; float s=clamp(900./z,.55,2.2)*uPx; vC=vec4(vec3(1.,.97,.92)*I*ex.y*uFlashK,1.); vS=s; gl_PointSize=ceil(s*26.)*2.+1.; gl_Position=vec4(dot(v,uR)/(uTan*uAsp),dot(v,uU)/uTan,0.,z); }
