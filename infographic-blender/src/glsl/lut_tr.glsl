#define NO_LUT
#define NO_MS
//#include atmo.glsl
void main(){ ivec2 p=ivec2(gl_GlobalInvocationID.xy); vec2 u=vec2(p)/vec2(255,63); float H=sqrt(RT*RT-R*R), rho=H*u.y, r=sqrt(rho*rho+R*R), h=altq(rho*rho); float a=RT-r,b=rho+H,d=a+u.x*(b-a); float mu=d==0.?1.:(H*H-rho*rho-d*d)/(2.*r*d); mu=clamp(mu,-1.,1.);
 vec3 s=vec3(0); float q0=rho*rho,bb=r*mu; const int N=200; for(int i=0;i<N;i++){ float x0=float(i)/float(N),x1=float(i+1)/float(N); float t=d*(x0+x1)*.5; s+=ext(altq(q0+2.*bb*t+t*t))*(d/float(N)); } imageStore(img,p,vec4(exp(-s),1)); }
