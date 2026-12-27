// ---- air: Rayleigh, haze, ozone and desert dust, single scattering along the ray plus a table for the light that bounced many times
const float RG=6371000., TA=100000., RT_=6471000.;
uniform float uDust;                                            // desert haze near the ground
uniform vec3 uE0;                                               // sunlight outside the air
const vec3 bR=vec3(5.802,13.558,33.1)*1e-6; const vec3 bMs=vec3(3.6e-6), bMe=vec3(4.0e-6); const vec3 bO=vec3(.650,1.881,.085)*1e-6; const vec3 dS=vec3(.96,.87,.72), dE=vec3(1.,1.02,1.06);
void medium(float h,out vec3 ray,out vec3 mie,out vec3 ext){
  float a=exp(-max(h,0.)/8000.),b=exp(-max(h,0.)/1200.),c=exp(-max(h,0.)/1700.)*uDust; ray=bR*a; mie=bMs*b+dS*c; ext=ray+bMe*b+dE*c+bO*max(0.,1.-abs(h-25000.)/15000.);
}
float altitude(float r0,float h0,float mu,float t){ float k=2.*r0*t*mu+t*t; return h0+k/(r0+sqrt(max(r0*r0+k,1.))); }          // height after t metres, without losing digits
float toTop(float h,float mu){ float r=RG+h,b=r*mu,c=(h-TA)*(2.*RG+h+TA); return -b+sqrt(max(b*b-c,0.)); }
const float Hh=1132342.5;                                       // sqrt(RT^2-RG^2)
vec2 trUV(float h,float mu){ float r=RG+h, rho=sqrt(max(h*(2.*RG+h),0.)), d=toTop(h,mu), a=TA-h, b=rho+Hh; return vec2(sat((d-a)/(b-a)),sat(rho/Hh)); }
#ifndef LUT
uniform sampler2D tTr, tMs;
vec3 sunT(float h,float mu){                                    // sunlight that reaches height h; the disc sinks behind the horizon softly
  h=clamp(h,0.,TA); float r=RG+h, mh=-sqrt(max(h*(2.*RG+h),0.))/r; float v=smoothstep(-.0065,.0065,mu-mh); if(v<=0.) return vec3(0); vec2 u=trUV(h,max(mu,mh+1e-5)); return textureLod(tTr,(u*vec2(255.,63.)+.5)/vec2(256.,64.),0.).rgb*v; }
vec3 multiS(float h,float mu){ return textureLod(tMs,(vec2(.5+.5*mu,sat(h/TA))*31.+.5)/32.,0.).rgb; }
float phR(float c){ return .0596831*(1.+c*c); }
float phM(float c,float g){ float g2=g*g; return .1193662*(1.-g2)/(2.+g2)*(1.+c*c)/pow(max(1.+g2-2.*g*c,1e-4),1.5); }
float phDust(float c){ return mix(phM(c,.72),.0795775,.25); }
#endif
