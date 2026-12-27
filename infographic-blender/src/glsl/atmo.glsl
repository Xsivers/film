// atmo.glsl: the air. Kilometres, centre of the Earth is at (0,0,-R) from the cube's base. Rayleigh + dust haze + ozone; transmittance and multiple scattering from tables
const float PI=3.14159265, R=6371., RT=6471.; const vec3 bR=vec3(5.802,13.558,33.1)*1e-3, bO=vec3(.650,1.881,.085)*1e-3; const float HR=8., HM=1.2;
#ifndef HAZE
#define HAZE 2.2
#endif
const vec3 bM=vec3(3.996e-3)*HAZE*vec3(1.,.96,.88), bMa=vec3(.44e-3)*HAZE*vec3(1.,1.35,2.1);        // desert dust swallows blue: warm haze
void dens(float h, out float dr, out float dm, out float doz){ h=max(h,0.); dr=exp(-h/HR); dm=exp(-h/HM); doz=max(0.,1.-abs(h-25.)/15.); }
vec3 ext(float h){ float a,b,c; dens(h,a,b,c); return bR*a+(bM+bMa)*b+bO*c; }
// altitude after going t along a ray that starts with q0=r0^2-R^2 and b=dot(ro,rd): stable near the ground and far away
float altq(float q){ return q/(R+sqrt(max(R*R+q,1.))); }
vec2 trUV(float h,float mu){ float r=R+h, H=sqrt(RT*RT-R*R), rho=sqrt(max(h*(2.*R+h),0.)); float d=max(0.,-r*mu+sqrt(max(r*r*mu*mu+(RT-r)*(RT+r),0.))); float a=RT-r, b=rho+H; return vec2((d-a)/(b-a), rho/H); }
float horizonMu(float h){ return -sqrt(max(h*(2.*R+h),0.))/(R+h); }
#ifndef NO_LUT
vec3 trans(float h,float mu){ vec2 u=trUV(clamp(h,0.,99.99),mu); return textureLod(tTr,(u*vec2(255,63)+.5)/vec2(256,64),0.).rgb; }
// light of the sun that reaches a point: table * visible part of the disc above the edge of the Earth
vec3 sunT(float h,float mu){ float s=mu-horizonMu(h); return s<-.006?vec3(0):trans(h,mu)*smoothstep(-.0052,.0052,s); }
#endif
#ifndef NO_MS
vec3 msL(float h,float mu){ vec2 u=vec2(mu*.5+.5,clamp(h/100.,0.,1.)); return textureLod(tMs,(u*31.+.5)/32.,0.).rgb; }
#endif
float phR(float c){ return 3./(16.*PI)*(1.+c*c); }
float phM(float c){ const float g=.78; float k=3./(8.*PI)*(1.-g*g)/(2.+g*g); return k*(1.+c*c)/pow(max(1.+g*g-2.*g*c,1e-4),1.5); }
