// light gathered along a ray inside the air, t in km; returns radiance for a sun of irradiance 1, T = what is left of the light behind
vec3 airRay(vec3 pc, vec3 rd, float t0, float t1, vec3 sun, int N, float jit, out vec3 T){
 vec3 ro=pc+vec3(0,0,R); float q0=dot(pc,pc)+2.*R*pc.z, b=dot(pc,rd)+R*rd.z, c=dot(rd,sun), pr=phR(c), pm=phM(c); vec3 L=vec3(0); T=vec3(1); float len=t1-t0; if(len<=0.) return L;
 float tc=clamp((-b-t0)/len,0.,1.);              // closest point to the ground: samples gather there
 for(int i=0;i<N;i++){ float a=float(i)/float(N),e=float(i+1)/float(N); float x0,x1,x;
#define WARP(u) (tc<=0.?(u)*(u):tc>=1.?1.-(1.-(u))*(1.-(u)):((u)<tc?tc-tc*pow(1.-(u)/tc,1.7):tc+(1.-tc)*pow(((u)-tc)/(1.-tc),1.7)))
  x0=WARP(a); x1=WARP(e); x=mix(x0,x1,jit); float t=t0+len*x, dt=len*(x1-x0), h=altq(q0+2.*b*t+t*t); if(h>100.) continue; vec3 P=ro+rd*t; float ms=dot(P,sun)/(R+h); float dr,dm,doz; dens(h,dr,dm,doz); vec3 sr=bR*dr, sm=bM*dm, ex=max(sr+sm+bMa*dm+bO*doz,1e-8), st=exp(-ex*dt); vec3 S=(sr*pr+sm*pm)*sunT(h,ms)+(sr+sm)*msL(h,ms); L+=T*(S-S*st)/ex; T*=st; }
 return L; }
bool rayGround(vec3 pc, vec3 rd, out float t){ float q0=dot(pc,pc)+2.*R*pc.z,b=dot(pc,rd)+R*rd.z,D=b*b-q0; t=0.; if(b>=0.||D<=0.) return false; t=q0/(-b+sqrt(D)); return true; }
bool rayShell(vec3 pc, vec3 rd, float h, out float t0, out float t1){ float q0=dot(pc,pc)+2.*R*pc.z-h*(2.*R+h),b=dot(pc,rd)+R*rd.z,D=b*b-q0; if(D<=0.){t0=t1=0.; return false;} float s=sqrt(D); if(b>0.){ t0=-b-s; t1=-q0/(b+s); } else { t1=-b+s; t0=q0/(-b+s); } return t1>0.; }
