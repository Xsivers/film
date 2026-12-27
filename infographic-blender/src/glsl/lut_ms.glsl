#define NO_MS
//#include atmo.glsl
// multiple scattering after Hillaire 2020: second order over the sphere, the rest as a geometric series
void main(){ ivec2 p=ivec2(gl_GlobalInvocationID.xy); vec2 u=vec2(p)/31.; float mus=u.x*2.-1., h=max(u.y*100.,.01), r=R+h; vec3 sun=vec3(sqrt(max(0.,1.-mus*mus)),0,mus); vec3 L2=vec3(0),F=vec3(0); const int ND=64,NS=24;
 for(int k=0;k<ND;k++){ float z=1.-2.*(float(k)+.5)/float(ND), a=float(k)*2.399963; vec3 rd=vec3(sqrt(1.-z*z)*vec2(cos(a),sin(a)),z); float b=r*rd.z,q0=h*(2.*R+h),D=b*b-q0; bool g=b<0.&&D>0.; float tm=g?q0/(-b+sqrt(D)):-b+sqrt(max(b*b+(RT-r)*(RT+r),0.)); vec3 T=vec3(1),L=vec3(0),f=vec3(0);
  for(int i=0;i<NS;i++){ float t0=tm*pow(float(i)/float(NS),1.6),t1=tm*pow(float(i+1)/float(NS),1.6),t=mix(t0,t1,.4),dt=t1-t0; float hh=altq(q0+2.*b*t+t*t); vec3 P=vec3(0,0,r)+rd*t; float ms=dot(normalize(P),sun); float a1,b1,c1; dens(hh,a1,b1,c1); vec3 sc=bR*a1+bM*b1, ex=max(sc+bMa*b1+bO*c1,1e-7), st=exp(-ex*dt); vec3 S=sc*sunT(hh,ms)/(4.*PI); L+=T*(S-S*st)/ex; f+=T*(sc-sc*st)/ex; T*=st; }
  if(g){ vec3 N=normalize(vec3(0,0,r)+rd*tm); float ms=dot(N,sun); L+=T*sunT(0.,ms)*max(ms,0.)*.25/PI; } L2+=L/float(ND); F+=f/float(ND); }
 imageStore(img,p,vec4(L2/(1.-F),1)); }
