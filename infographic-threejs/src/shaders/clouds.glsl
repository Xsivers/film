// ---- clouds: shells of air with noise, lit by the sun through themselves. A random height inside the shell for every sample makes it a volume
uniform sampler2D tNoise; uniform float uCloudK,uLowCl,uCover,uFront;                      // uFront: how brightly a cloud answers the sun behind us
float shellT(float r0,float h0,float mu,float hs){              // first crossing of the sphere at height hs, seen from height h0; <0 none
  float b=r0*mu,c=(h0-hs)*(2.*RG+h0+hs),D=b*b-c; if(D<=0.) return -1.; float s=sqrt(D); if(h0<hs) return -b+s; return b<0.?c/(-b+s):-1.; }
// optical depth straight through. k 0: rows of small puffs, 1: high fibres, 2 and 3: wisps on the way of the rocket
float veil(vec2 w,float foot,int k,float j){                   // j: height inside the layer, 0 base .. 1 top: a cloud is wide below and narrow above
  const mat2 R=mat2(.829,.559,-.559,.829); vec2 q=R*w+float(k)*vec2(31700.,52300.)+j*vec2(260.,-190.); float la=log2(max(foot,1.));
  vec4 M=textureLod(tNoise,q/190000.+.31,max(0.,la-7.5)), G=textureLod(tNoise,(q*mat2(.6,.8,-.8,.6))/523000.+.77,max(0.,la-9.)), A=textureLod(tNoise,q/vec2(88000.,41000.)+(M.xy-.5)*.7,max(0.,la-5.6)); vec2 wp=(A.xy-.5);
  vec4 B=textureLod(tNoise,q/vec2(23000.,7900.)+wp*.42,max(0.,la-3.6)), C=textureLod(tNoise,q/vec2(5200.,2300.)+(B.xy-.5)*.35,max(0.,la-1.8)); float cov=A.x*.46+M.y*.30+G.x*.30-.03-uCover;
  float r; if(k==0){ vec4 P=textureLod(tNoise,q/vec2(17000.,14500.)+wp*.12,max(0.,la-3.9)); r=smoothstep(.50,.66,cov+.10*(B.x-.5))*smoothstep(.36+.30*j*j,.74+.26*j,P.w+.36*(C.x-.5)+.2*(B.y-.5)+.16*(C.w-.4))*1.45; }
  else { float f=B.z*.42+B.x*.42+(C.x-.5)*.30+(C.z-.4)*.10; r=smoothstep(.44,.72,cov)*smoothstep(.20+.12*j,.86+.08*j,f)*(k==1?1.05:.9); }
  float d=dot(w,w); r*=smoothstep(1.6e7,2.6e8,d)*(1.-smoothstep(3.0e10,1.6e11,d)); return r*(k==1?1.:uLowCl); }                                       // a clear sky over the cube; far away the world weather takes over
vec4 shade(vec3 up,vec3 rd,float d,float d2,float hs,float cz,float j){
  float ms=dot(up,uSun),cs=dot(rd,uSun); float sh=exp(-(d2*1.15+d*.45)*1.25); float ph=.55*phM(cs,.78)+.30*phM(cs,.2)+.15*.0796; vec3 E=uE0*uSunMul*pow(sunT(hs,ms),vec3(uSunPow)); 
  vec3 L=E*(ph*2.3*(.22+.78*sh)+.05+uFront*(.5-.5*cs)*(1.-exp(-d*1.6))*(.45+.55*sh))*(.62+.76*j)+multiS(hs,ms)*uE0*.60*uAirK*(.80+.40*j); float mm=max(dot(up,uMoon),0.); L+=uMoonE*.26*(.25+.75*sqrt(mm))*step(0.,mm); return vec4(L,1.-exp(-d*.55/cz)); }
vec4 clouds(vec3 ro,vec3 rd,float tmax,float j,float foot,out float tc){
  tc=0.; vec4 s=vec4(0); float ts=0.,r0=RG+gAlt,mu=dot(gUp,rd);
  if(uCloudK>0.){ bool below=gAlt<8900.; for(int i=0;i<CLOUDN;i++){ int k=below?i:CLOUDN-1-i; int kk=CLOUDN==2?k:(k==0?2:k==1?0:k==2?3:1); float hs=kk==0?4850.+j*520.:kk==1?8800.+(j-.5)*240.:kk==2?3000.+j*260.:6900.+(j-.5)*240.;
      float t=shellT(r0,gAlt,mu,hs); if(t<0.||t>tmax||t>6e5) continue; vec3 p=ro+rd*t; vec2 w=(p+uWref).xy; vec3 up=normalize(gUp*r0+rd*t); float cz=max(abs(dot(up,rd)),.05); float d=veil(w,foot*t,kk,j)*uCloudK; if(d<.003) continue;
      vec2 sd=uSun.xy/max(length(uSun.xy),.01); float d2=veil(w+sd*1300.,foot*t+250.,kk,.5)*uCloudK; vec4 c=shade(up,rd,d,d2,hs,cz,j); float a=c.a*(1.-s.a); s.rgb+=c.rgb*a; s.a+=a; ts+=t*a; } }
  if(uSpace>0.&&gAlt>12000.){ float hs=7000.+j*6000.,t=shellT(r0,gAlt,mu,hs); if(t>0.&&t<tmax){ vec3 up=normalize(gUp*r0+rd*t); float cz=max(dot(up,-rd),.06); vec3 w=ro+rd*t+uWref; float far=smoothstep(1.2e5,5e5,length(w.xy)); vec3 X=uENU*up; vec4 W=textureLod(tWeather,landUV(X),clamp(log2(foot*t/9800.),0.,6.)); float nz=fb3(X*900.,foot*t<4e3?4:1)-.47;
        vec3 l=uSun.z<-.05&&dot(up,uSun)<-.1?uMoon:uSun; vec3 Xs=normalize(X+uENU*(l-up*dot(l,up))*.0065); vec4 W2=textureLod(tWeather,landUV(Xs),clamp(log2(foot*t/9800.),1.,6.)); float d=(W.x*2.6+W.y*.42)*(1.+nz*1.1),d2=W2.x*2.8+W2.y*.3; d=max(d,0.)*uSpace*far; if(d>.004){ vec4 c=shade(up,rd,d,d2,9000.,cz,.5); float a=c.a*(1.-s.a); s.rgb+=c.rgb*a; s.a+=a; ts+=t*a; } } }
  if(s.a>0.) tc=ts/s.a; return s; }
float cloudShade(vec3 p,vec3 up){ float r=1.; if(uCloudK>0.){ vec3 w=p+uWref; if(dot(w.xy,w.xy)>3.0e7&&uSun.z>.02) r*=exp(-veil(w.xy+uSun.xy*(5000./max(uSun.z,.06)),200.,0,.3)*uCloudK*.9); } return r; }
