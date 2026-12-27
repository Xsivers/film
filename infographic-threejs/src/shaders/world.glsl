// ---- sand, city, number. Coordinates are relative to the reference point; uWref is its place in the world
uniform vec3 uWref; uniform sampler2D tDune, tText, tCity, tEnv; uniform vec4 uTextO; uniform vec4 uTextS;      // uTextO: place of the number, w = height it still has to fall; uTextS: half width, height, pad, metres of distance per unit
uniform vec3 uCityO; uniform int uCityN; uniform float uDuneK;
const vec3 RTx=vec3(.8660254,.5,0.), NRx=vec3(.5,-.8660254,0.);
float boxShadow(vec3 p,vec3 l){ vec3 b0=-vec3(uRef)*vec3(CS,FH),b1=b0+vec3(1440.,1440.,1441.5),iv=1./l,x0=(b0-p)*iv,x1=(b1-p)*iv,mn=min(x0,x1),mx=max(x0,x1); return max(max(mn.x,mn.y),max(mn.z,0.))<min(mx.x,min(mx.y,mx.z))?0.:1.; }
// dunes: two copies of one big tile, turned against each other, calm around the cube
vec4 duneTex(vec2 w,float lod){
  vec4 a=textureLod(tDune,w/5600.,lod); const mat2 R=mat2(.7986,.6018,-.6018,.7986); vec4 b=textureLod(tDune,(R*w)/7900.+.37,lod); b.yz=b.yz*R; float k=smoothstep(.35,.65,vn2(w*1.7e-4+3.1));
  vec4 r=mix(a,b,k); vec2 q=abs(w-vec2(60.,-420.))-vec2(1500.,1350.); float m=length(max(q,0.)); float f=mix(.055,1.,smoothstep(150.,2600.,m+500.*(vn2(w*.0011)-.5))); f*=mix(.45,1.15,vn2(w*9e-5+9.)); r.xyz*=f; return r; }
float altW(vec3 p){ vec3 w=p+uWref; return w.z+dot(w.xy,w.xy)/(2.*RG)*(1.-w.z/RG); }                             // height above the sphere, good to 200 km
float sphereT(float alt,float mu){ float r=RG+alt,b=r*mu,c=alt*(2.*RG+alt),D=b*b-c; return (D<=0.||b>=0.)?-1.:c/(-b+sqrt(D)); }
bool ground(vec3 ro,vec3 rd,float alt,float mu,float tmax,bool any,float cone,inout Hit h){
  if(any){                                                                                                    // shadow of dunes on dunes
    if(uDuneK<=0.||alt>70.) return false; float t=4.; for(int i=0;i<14;i++){ vec3 p=ro+rd*t; float a=altW(p); if(a>58.) return false; float d=a-duneTex(p.xy+uWref.xy,1.).x*uDuneK; if(d<-.35) return true; t+=max(3.,max(d,0.)/(abs(rd.z)+.35)); } return false; }
  float t=sphereT(max(alt,.02),mu); if(t<0.) return false; 
  if(uDuneK>0.&&t<4e4){
    float ta=alt>60.?sphereT(alt-60.,mu):0.; ta=max(ta,0.); float u=ta; float k=length(rd.xy)*.42+abs(rd.z); bool ok=false;
    for(int i=0;i<22;i++){ vec3 p=ro+rd*u; float d=altW(p)-duneTex(p.xy+uWref.xy,clamp(log2(cone*u/2.7),0.,6.)).x*uDuneK; if(d<max(.05,cone*u*.5)){ ok=true; break; } u+=d/k; if(u>t*1.2+200.) break; }
    t=min(u,t*1.2+200.); }
  if(t>tmax) return false; h.t=t; h.id=4; return true;
}
// ---- the number: extruded outline with a rounded edge
float textSDF(vec3 p){ vec2 u=vec2(p.x/(2.*uTextS.x)+.5,(p.z+uTextS.z)/uTextS.y); vec2 c=clamp(u,vec2(.0005,.002),vec2(.9995,.998)); float d=textureLod(tText,c,0.).r+length((u-c)*vec2(2.*uTextS.x,uTextS.y)); const float R=4.5; vec2 w=vec2(d+R,abs(p.y)-36.+R); return length(max(w,0.))+min(max(w.x,w.y),0.)-R; }
uniform vec3 uFall; float gFall=0.;                              // height it still has to fall, at three moments of the shutter
vec3 toText(vec3 p){ vec3 q=p-uTextO.xyz; return vec3(dot(q,RTx),dot(q,NRx),q.z-gFall); }
bool textHit(vec3 ro,vec3 rd,float tmax,float cone,inout Hit h){
  vec3 o=toText(ro)+vec3(0,0,0.), d=vec3(dot(rd,RTx),dot(rd,NRx),rd.z),iv=1./d,lo=vec3(-uTextS.x,-37.,-uTextS.z),hi=vec3(uTextS.x,37.,uTextS.y-uTextS.z),x0=(lo-o)*iv,x1=(hi-o)*iv,mn=min(x0,x1),mx=max(x0,x1); float t=max(max(mn.x,mn.y),max(mn.z,0.)),te=min(min(mx.x,mx.y),min(mx.z,tmax)); if(t>=te) return false;
  for(int i=0;i<48;i++){ float s=textSDF(o+d*t); if(s<max(.12,cone*t*.4)){ h.t=t; h.id=5; return true; } t+=s*.96; if(t>te) return false; } return false; }
// ---- the tower and its district
float burjR(float z){ return z<598.?0.:z<640.?9.5:z<694.?6.6:z<744.?4.2:mix(2.4,.7,sat((z-744.)/84.)); }
float burj2(vec2 p,float z){
  if(z>598.) return length(p)-burjR(z);
  float d=length(p)-mix(17.,11.,z/598.); for(int w=0;w<3;w++){ float a=radians(float(w)*120.+20.); vec2 u=vec2(cos(a),sin(a)); float n=clamp(floor((z-86.-float(w)*20.)/60.)+1.,0.,9.); float len=68.-n*6.4; if(n>8.5) continue; float hw=mix(12.,8.5,z/600.); vec2 q=vec2(dot(p,u),dot(p,vec2(-u.y,u.x))); vec2 e=q-vec2(clamp(q.x,0.,len-hw),0.); d=min(d,length(e)-hw); }
  return d; }
float burjStep(float z,float s){                                  // distance to the next height where the plan changes
  float z1=z<598.?86.+20.*(floor((z-86.)/20.)+(s>0.?1.:0.)):s>0.?(z<640.?640.:z<694.?694.:z<744.?744.:828.):(z>744.?744.:z>694.?694.:z>640.?640.:598.); if(z<86.) z1=s>0.?86.:0.; return abs(z1-z); }
// pieces of a tower in its own frame, every piece starts below the ground: a box, an oval shaft, a box with a slanted roof
void slab(vec3 o,vec3 m,vec3 d,vec2 s,float z1,inout float b,inout vec3 nn){ vec3 n=m*(o-vec3(0,0,z1*.5-2.)),k=abs(m)*vec3(s,z1*.5+2.),ta=-n-k,tb=-n+k; float tn=max(max(ta.x,ta.y),ta.z),tf=min(min(tb.x,tb.y),tb.z); if(tn<tf&&tn>0.&&tn<b){ b=tn; nn=-sign(d)*step(ta.yzx,ta)*step(ta.zxy,ta); } }
void oval(vec3 o,vec3 d,vec2 s,float z1,inout float b,inout vec3 nn){ vec2 e=o.xy/s,f=d.xy/s; float A=dot(f,f),B=dot(e,f),C=dot(e,e)-1.,D=B*B-A*C; if(D<=0.) return; D=sqrt(D); float t=(-B-D)/A,te=(-B+D)/A;
  if(o.z+d.z*t>z1){ if(d.z>=0.) return; float tz=(z1-o.z)/d.z; if(tz>t&&tz<te&&tz>0.&&tz<b){ b=tz; nn=vec3(0,0,1); } return; } if(t>0.&&t<b){ b=t; nn=vec3(normalize((e+f*t)/s),0.); } }
void slant(vec3 o,vec3 m,vec3 d,vec2 s,float z1,float drop,inout float b,inout vec3 nn){ vec3 n=m*(o-vec3(0,0,z1*.5-2.)),k=abs(m)*vec3(s,z1*.5+2.),ta=-n-k,tb=-n+k; float tn=max(max(ta.x,ta.y),ta.z),tf=min(min(tb.x,tb.y),tb.z); vec3 nx=-sign(d)*step(ta.yzx,ta)*step(ta.zxy,ta), np=normalize(vec3(drop/(2.*s.x),0.,1.)); float de=dot(np,d),t=dot(np,vec3(-s.x,0.,z1)-o)/de; if(de<0.){ if(t>tn){ tn=t; nx=np; } } else tf=min(tf,t); if(tn<tf&&tn>0.&&tn<b){ b=tn; nn=nx; } }
// b: half sizes and two random numbers. The second one picks the shape
void tower(vec3 o,vec3 d,vec4 b,float H,inout float t,inout vec3 nn){ vec3 m=1./d; float k=b.w;
  if(k<.42){ float a=.40+.5*k,c=.72+.3*k; slab(o,m,d,b.xy,H*a,t,nn); slab(o,m,d,b.xy*.79,H*c,t,nn); slab(o,m,d,b.xy*.56,H,t,nn); if(H>210.) slab(o,m,d,vec2(1.1),H*1.13,t,nn); }
  else if(k<.62){ slab(o,m,d,b.xy*1.22,15.,t,nn); slab(o,m,d,b.xy,H*.94,t,nn); slab(o,m,d,b.xy*vec2(.55,.72),H,t,nn); }
  else if(k<.80){ oval(o,d,b.xy*1.12,H*.93,t,nn); oval(o,d,b.xy*.80,H,t,nn); }
  else { slab(o,m,d,b.xy*1.18,12.,t,nn); slant(o,m,d,b.xy,H,H*.10+16.,t,nn); } }
bool city(vec3 ro,vec3 rd,float tmax,float cone,inout Hit h){
  vec3 o=ro-uCityO, iv=1./rd, x0=(vec3(-760.,-760.,-3.)-o)*iv,x1=(vec3(760.,760.,829.)-o)*iv,mn=min(x0,x1),mx=max(x0,x1); float t0=max(max(mn.x,mn.y),max(mn.z,0.)),t1=min(min(mx.x,mx.y),min(mx.z,tmax)); if(t0>=t1) return false;
  float best=tmax; bool hit=false; vec3 q=o+rd*t0;                 // rebased
  { float A=dot(rd.xy,rd.xy),B=dot(q.xy,rd.xy),C=dot(q.xy,q.xy)-72.*72.,D=B*B-A*C; if(D>0.){ D=sqrt(D); float t=max((-B-D)/A,0.),te=min((-B+D)/A,t1-t0); float hr=sqrt(A);
      for(int i=0;i<56;i++){ if(t>te) break; vec3 p=q+rd*t; if(p.z>828.&&rd.z>0.) break; float d=p.z>828.?(p.z-828.)/max(-rd.z,1e-4)*hr+.05:burj2(p.xy,max(p.z,0.)); if(d<max(.08,cone*(t0+t)*.4)){ best=t0+t; hit=true; h.t=best; h.id=6; h.cell=ivec3(-1); const vec2 e=vec2(.15,0); float zz=clamp(p.z,0.,828.); vec2 g=vec2(burj2(p.xy+e.xy,zz)-burj2(p.xy-e.xy,zz),burj2(p.xy+e.yx,zz)-burj2(p.xy-e.yx,zz)); h.n=normalize(vec3(g,1e-4)); h.p=p; break; }
        float zs=burjStep(p.z,rd.z)/max(abs(rd.z),1e-5)+.02; float td=d/hr; if(td>zs&&p.z<=828.){ // the plan changes before we get there: a roof of a setback may be in the way
            vec3 pn=q+rd*(t+zs); if(rd.z<0.&&pn.z>0.&&burj2(pn.xy,pn.z)<0.){ best=t0+t+zs; hit=true; h.t=best; h.id=6; h.cell=ivec3(-1); h.n=vec3(0,0,1); h.p=pn; break; } t+=zs; } else t+=max(td,.03); } } }
  for(int i=0;i<uCityN;i++){ vec4 a=texelFetch(tCity,ivec2(i,0),0),b=texelFetch(tCity,ivec2(i,1),0); vec2 c=vec2(cos(a.z),sin(a.z)); vec2 p=q.xy-a.xy; vec3 oo=vec3(dot(p,c),dot(p,vec2(-c.y,c.x)),q.z), d=vec3(dot(rd.xy,c),dot(rd.xy,vec2(-c.y,c.x)),rd.z), m=1./d; float up=a.w*(a.w>210.&&b.w<.42?.565:.5)+2.; vec3 n=m*(oo-vec3(0,0,up-4.)), k=abs(m)*vec3(b.xy*1.24,up), ta=-n-k, tb=-n+k; float tn=max(max(ta.x,ta.y),max(ta.z,0.)),tf=min(min(tb.x,tb.y),tb.z);
    if(tn<tf&&t0+tn<best){ float t=best-t0; vec3 nn=vec3(0); tower(oo,d,b,a.w,t,nn); if(t0+t<best){ best=t0+t; hit=true; h.t=best; h.id=6; h.cell=ivec3(i,0,0); h.n=vec3(c*nn.x+vec2(-c.y,c.x)*nn.y,nn.z); h.p=oo+d*t; } } }
  return hit; }
uniform float uEnvK;
vec3 env(vec3 d,float lod){ return uEnvK* textureLod(tEnv,vec2(atan(d.x,d.y)/(2.*PI)+.5,asin(clamp(d.z,-1.,1.))/PI+.5),lod).rgb; }

// ---- the kick of sand when the number lands: a rolling cloud around its foot, marched along the view ray
uniform float uKick;                                            // seconds since the impact, <0 none
float kickD(vec3 q){ float t=uKick; vec2 a=max(abs(q.xy)-vec2(uTextS.x-60.,36.),0.); float d=length(a); float R=60.+360.*(1.-exp(-2.3*t)), H=(80.+190.*(1.-exp(-3.6*t)))*(1.-.60*sat(d/R)); if(d>R*1.25||q.z>H*1.5) return 0.;
  vec3 n=vec3(q.xy-normalize(q.xy*vec2(.12,1.)+1e-3)*R*.55,q.z-70.*t)*.0105; float f=vn(n)*.55+vn(n*2.3+5.)*.30+vn(n*5.1+9.)*.15; float edge=max(d/R,q.z/H); float r=smoothstep(0.,.30,f-.62*edge*edge-.05); return r*1.8*exp(-t*5.2)*smoothstep(0.,.05,t+.02); }
vec4 kick(vec3 ro,vec3 rd,float tmax,float j){ // rgb light, a cover
  vec3 o=ro-uTextO.xyz; o=vec3(dot(o,RTx),dot(o,NRx),o.z); vec3 d=vec3(dot(rd,RTx),dot(rd,NRx),rd.z),iv=1./d,lo=vec3(-uTextS.x-460.,-500.,-6.),hi=vec3(uTextS.x+460.,500.,400.),x0=(lo-o)*iv,x1=(hi-o)*iv,mn=min(x0,x1),mx=max(x0,x1); float t0=max(max(mn.x,mn.y),max(mn.z,0.)),t1=min(min(mx.x,mx.y),min(mx.z,tmax)); if(t0>=t1) return vec4(0);
  const int N=12; float dt=(t1-t0)/float(N),T=1.; vec3 L=vec3(0),sl=vec3(dot(uSun,RTx),dot(uSun,NRx),uSun.z); float ph=.6*phM(dot(rd,uSun),.55)+.4*.0796; for(int i=0;i<N;i++){ vec3 q=o+d*(t0+dt*(float(i)+j)); float r=kickD(q)*.021; if(r<1e-5) continue; float sh=exp(-kickD(q+sl*45.)*1.7); float a=1.-exp(-r*dt); L+=T*a*(uSunE*ph*4.2*(.25+.75*sh)*vec3(1.,.72,.46)+env(vec3(0,0,1),4.)*.50*vec3(.95,.72,.50)); T*=1.-a; if(T<.02) break; }
  return vec4(L,1.-T); }
