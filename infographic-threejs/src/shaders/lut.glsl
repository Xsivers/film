// Tables for the air: 0 transmittance, 1 many-times scattered light
#define LUT
#include common
#include atmo
uniform int uWhat; uniform sampler2D tTr; out vec4 o;
vec3 sunTr(float h,float mu){ float r=RG+h,mh=-sqrt(max(h*(2.*RG+h),0.))/r; if(mu<mh) return vec3(0); return textureLod(tTr,(trUV(h,mu)*vec2(255.,63.)+.5)/vec2(256.,64.),0.).rgb; }
void main(){
  if(uWhat==0){
    vec2 u=(gl_FragCoord.xy-.5)/vec2(255.,63.); float rho=Hh*u.y, r=sqrt(rho*rho+RG*RG), h=max(rho*rho/(r+RG),0.), a=TA-h,b=rho+Hh,d=a+u.x*(b-a); float mu=d<=0.?1.:clamp((Hh*Hh-rho*rho-d*d)/(2.*r*d),-1.,1.);
    vec3 od=vec3(0); const int N=120; for(int i=0;i<N;i++){ float x0=float(i)/float(N),x1=float(i+1)/float(N); x0*=x0; x1*=x1; float t=d*(x0+x1)*.5; vec3 ra,mi,ex; medium(altitude(r,h,mu,t),ra,mi,ex); od+=ex*d*(x1-x0); } o=vec4(exp(-od),1.); return; }
  vec2 u=(gl_FragCoord.xy-.5)/31.; float mus=u.x*2.-1., h0=clamp(u.y*TA,10.,TA-10.), r0=RG+h0; vec3 sun=vec3(sqrt(max(0.,1.-mus*mus)),0,mus); vec3 L2=vec3(0),F=vec3(0);
  for(int j=0;j<64;j++){ float z=1.-2.*(float(j)+.5)/64., f=float(j)*2.399963; vec3 d=vec3(sqrt(1.-z*z)*vec2(cos(f),sin(f)),z);
    float bq=r0*z, cg=h0*(2.*RG+h0), Dg=bq*bq-cg; float tm=toTop(h0,z); bool g=Dg>0.&&bq<0.; if(g) tm=cg/(-bq+sqrt(Dg));
    vec3 T=vec3(1); const int N=24; float dt; for(int i=0;i<N;i++){ float x0=float(i)/float(N),x1=float(i+1)/float(N); x0*=x0; x1*=x1; dt=tm*(x1-x0); float t=tm*(x0+x1)*.5, h=altitude(r0,h0,z,t); vec3 ra,mi,ex; medium(h,ra,mi,ex); vec3 up=normalize(vec3(0,0,r0)+d*t); vec3 st=exp(-ex*dt), s=ra+mi, in1=(1.-st)/max(ex,1e-12);
      L2+=T*s*sunTr(clamp(h,0.,TA),dot(up,sun))*in1*.0795775; F+=T*s*in1; T*=st; }
    if(g){ vec3 up=normalize(vec3(0,0,r0)+d*tm); float m=max(dot(up,sun),0.); L2+=T*sunTr(0.,m)*m*vec3(.30,.26,.20)/PI; } }
  L2/=64.; F/=64.; o=vec4(L2/(1.-F),1.);                        // multiplied by the scattering coefficient and E0 where it is used
}
