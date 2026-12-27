// ---- light of the air along a view ray (uses gUp, gAlt: up and height of this sample's camera)
vec3 gUp; float gAlt; uniform float uAirK;
float boxShadow(vec3 p,vec3 l);                                  // the shadow of the cube, also in the haze
void air(vec3 rd,float tmin,float tmax,float jit,int N,bool sh,out vec3 L,out vec3 T){
  L=vec3(0); T=vec3(1); float r0=RG+gAlt,mu=dot(gUp,rd),b=r0*mu,c=(gAlt-TA)*(2.*RG+gAlt+TA),D=b*b-c; if(D<=0.) return; float s=sqrt(D),t0=max(tmin,-b-s),t1=min(tmax,-b+s); if(t1<=t0) return;
  float cs=dot(rd,uSun),pR=phR(cs),pM=phM(cs,.78),pD=phDust(cs); float k=mix(2.4,1.,smoothstep(3e3,6e4,gAlt)); float x0=0.;
  for(int i=0;i<N;i++){ float x1=pow(float(i+1)/float(N),k); float xm=pow((float(i)+jit)/float(N),k); float dt=(t1-t0)*(x1-x0); x0=x1; float t=t0+(t1-t0)*xm;
    float h=altitude(r0,gAlt,mu,t); vec3 up=normalize(gUp*r0+rd*t); float ms=dot(up,uSun); float a=exp(-max(h,0.)/8000.),bb=exp(-max(h,0.)/1200.),d=exp(-max(h,0.)/1700.)*uDust;
    vec3 ra=bR*a,ext=ra+bMe*bb+dE*d+bO*max(0.,1.-abs(h-25000.)/15000.); vec3 st=exp(-ext*dt); float v=sh?boxShadow(rd*t,uSun):1.;
    vec3 S=(ra*pR+bMs*bb*pM+dS*d*pD)*sunT(h,ms)*v+(ra+bMs*bb+dS*d)*multiS(h,ms); L+=T*S*(1.-st)/max(ext,1e-12); T*=st; }
  L*=uE0*uAirK;
}
