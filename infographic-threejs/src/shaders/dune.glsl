// One big tile of wind-made sand: height in metres and its slope
#include common
uniform sampler2D tH; uniform int uPass; uniform float uN; out vec4 o; const float L=5600.;
float pn(vec2 p,float per){ vec2 i=floor(p),f=p-i; f=f*f*f*(f*(f*6.-15.)+10.); 
  #define G(a) h21(mod(i+a,per)+per*3.)
  return mix(mix(G(vec2(0,0)),G(vec2(1,0)),f.x),mix(G(vec2(0,1)),G(vec2(1,1)),f.x),f.y); }
float saw(float x,float lee){ x=fract(x); float a=x<1.-lee?x/(1.-lee):(1.-x)/lee; return a; }                 // long climb, short slip face
float dune(vec2 u){ // u in 0..1, periodic
  vec2 w=vec2(pn(u*6.,6.)+.5*pn(u*13.+3.,13.),pn(u*6.+9.,6.)+.5*pn(u*13.+7.,13.))-.75; float amp=.25+.95*smoothstep(.25,.8,pn(u*5.+2.,5.)+.35*(pn(u*17.,17.)-.5));
  float p1=dot(u,vec2(11.,-14.))+w.x*2.6+.35*pn(u*29.,29.)+.10*pn(u*67.,67.); float h=30.*amp*pow(saw(p1,.27),1.25);
  float p2=dot(u,vec2(37.,-29.))+w.y*3.4+.5*pn(u*41.+5.,41.); h+=6.5*(1.-.5*amp)*pow(saw(p2,.30),1.2)*smoothstep(.2,.6,pn(u*9.+4.,9.));
  float p3=dot(u,vec2(83.,-117.))+w.x*7.+.7*pn(u*113.,113.); h+=1.5*saw(p3,.33)*pn(u*21.,21.);
  h+=1.1*pn(u*160.,160.)+.5*pn(u*330.,330.); return h; }
void main(){ if(uPass==0){ o=vec4(dune(gl_FragCoord.xy/uN),0,0,1); return; }
  ivec2 p=ivec2(gl_FragCoord.xy); int n=int(uN); 
  #define H(x,y) texelFetch(tH,(p+ivec2(x,y)+n)%n,0).r
  float e=2.*L/uN; o=vec4(H(0,0),(H(1,0)-H(-1,0))/e,(H(0,1)-H(0,-1))/e,1.); }
