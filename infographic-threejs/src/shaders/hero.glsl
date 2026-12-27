// ---- the hero: a corner man in a yellow raincoat, one distance field evaluated exactly (no baking), so he stands a close-up
uniform vec3 uHeroP, uHeroX, uHeroY;                             // feet (relative to the reference point), viewer's right, direction he faces
uniform vec4 uHead;                                             // turn, nod, tilt, lift of the brows
uniform vec4 uFace;                                             // blink 0..1, smile open 0..1, gaze x, gaze z
uniform vec3 uElbow, uWrist, uPalmF, uPalmS;                      // the waving arm (viewer's right): elbow, wrist, direction of the fingers, side of the palm
uniform vec3 uElbow2, uWrist2;
#define HID_COAT 1.
#define HID_SKIN 2.
#define HID_HAIR 3.
#define HID_EYE 4.
#define HID_TRIM 5.
#define HID_JEANS 6.
#define HID_BOOT 7.
#define HID_DARK 8.
#define HID_MOUTH 9.
#define HID_INNER 10.
#define HID_SOLE 11.
vec2 hU(vec2 a,vec2 b){ return a.x<b.x?a:b; }
vec3 heroHead(vec3 p){                                           // body space -> head space
  vec3 q=p-vec3(0,.0,1.30); float c,s; c=cos(uHead.z);s=sin(uHead.z); q.xz=vec2(c*q.x-s*q.z,s*q.x+c*q.z); c=cos(uHead.y);s=sin(uHead.y); q.yz=vec2(c*q.y-s*q.z,s*q.y+c*q.z);
  c=cos(uHead.x);s=sin(uHead.x); q.xy=vec2(c*q.x-s*q.y,s*q.x+c*q.y); return q-vec3(0,0,.12); }
float mouthU(float x){ return -.0745+6.3*x*x; }
float mouthL(float x){ float o=uFace.y; return -.0745-(.0035+.0335*o)*max(0.,1.-x*x/(.0485*.0485))+6.3*x*x; }
vec2 heroHeadMap(vec3 q){
  float b=length(q-vec3(0,-.02,.02)); if(b>.33) return vec2(b-.27,HID_COAT);
  vec3 a=vec3(abs(q.x),q.yz); vec2 r;
  // hood: shell, soft peak, face opening with a rolled edge
  float outer=sEll(q-vec3(0,-.020,.006),vec3(.196,.198,.199)); outer=smin(outer,sCone(q,vec3(0,-.075,.150),vec3(0,-.150,.215),.075,.020),.09);
  float an=atan(q.x,q.z+.02); outer+=.0022*sin(an*7.+q.y*22.)*smoothstep(.06,-.10,q.y);
  float op=(length(vec2(q.x/.138,(q.z+.010)/(q.z>-.01?.146:.158)))-1.)*.138; float open=max(op,.015-q.y);
  float shell=smax(abs(outer+.008)-.008,-open,.010); r=vec2(shell,outer>-.0075?HID_COAT:HID_INNER);
  float rim=q.y>.0?length(vec2(outer+.004,op))-.0135:1.; if(rim<r.x) r=vec2(smin(rim,r.x,.006),HID_COAT);
  // face
  float f=sEll(q-vec3(0,.002,.016),vec3(.152,.149,.152)); f=smin(f,sEll(q-vec3(0,.014,-.058),vec3(.139,.134,.110)),.075);
  f=smin(f,sEll(a-vec3(.078,.098,-.058),vec3(.046,.040,.036)),.045);                                     // cheeks
  f=smin(f,sEll(q-vec3(0,.152,-.038),vec3(.0150,.0155,.0130)),.018);                                      // nose
  vec3 e=a-vec3(.0605,.1285,-.001); f=smax(f,-sEll(e-vec3(0,.004,0),vec3(.0318,.0215,.0405)),.004);                // sockets
  float mU=mouthU(q.x), mL=mouthL(q.x); float m2=smax(max(mL-q.z,q.z-mU),abs(q.x)-.0485,.004); float carve=max(m2*.8,.10-q.y); 
  float skin=smax(f,-max(carve,-(f+.013)),.0035); r=hU(r,vec2(skin,(f<-.0028&&q.y>.08&&m2<.004)?HID_MOUTH:HID_SKIN));
  float teeth=max(max(f+.0075,-(q.z-(mU-.0105))),max(q.z-mU-.002,abs(q.x)-.040)); if(uFace.y>.25) r=hU(r,vec2(teeth,12.));
  // eyes: ball, lids that really close, lashes
  float ball=sEll(e,vec3(.0300,.0170,.0392)); r=hU(r,vec2(ball,HID_EYE));
  float up=mix(.0315-11.*(e.x+.002)*(e.x+.002),-.0150+7.5*e.x*e.x,uFace.x), lo=mix(-.0345+.0065*uFace.y+7.*e.x*e.x,-.0172+7.5*e.x*e.x,uFace.x); float big=sEll(e,vec3(.0322,.0196,.0416));
  float lidU=smax(big,up-e.z,.003), lidL=smax(big,e.z-lo,.003); r=hU(r,vec2(lidU,HID_SKIN)); r=hU(r,vec2(lidL,HID_SKIN)); if(uFace.x>.02) r=hU(r,vec2(smin(skin,min(lidU,lidL),.0005+.0075*uFace.x),HID_SKIN));      // closed lids melt into the face
  float lash=length(vec2(big+.0002-.0016*uFace.x,(e.z-up+.0004)*.9))-mix(.0021,.0034,smoothstep(-.02,.028,e.x))*(1.+.45*uFace.x); lash=max(lash,abs(e.x-.003)-.0300); r=hU(r,vec2(lash,HID_DARK));
  float bl=uHead.w*.011; float brow=min(sCone(a,vec3(.037,.1490,.0635+bl),vec3(.060,.1440,.0720+bl),.0042,.0056),sCone(a,vec3(.060,.1440,.0720+bl),vec3(.087,.1285,.0630+bl),.0056,.0030)); r=hU(r,vec2(brow,HID_HAIR));
  // hair under the hood: a swept fringe of thick locks
  float h=1.; for(int i=0;i<6;i++){ float t=float(i); vec3 s=vec3(.085-.034*t,.082+.012*sin(t*1.7),.128-.002*t), k=vec3(.108-.040*t-.010*sin(t*2.3),.140-.010*abs(t-2.6),.097+.007*sin(t*2.9)+.010*abs(t-1.5)*.4); float l=sCone(q,s,k,.033,.0085); h=smin(h,l,.010); }
  h=smax(h,outer+.017,.006); h+=.0011*sin(q.x*330.+q.z*160.); r=hU(r,vec2(h*.9,HID_HAIR));
  return r;
}
float handMap(vec3 p,vec3 w,vec3 f,vec3 s,float k){                // mitten-soft hand with four fingers and a thumb; k = -1 or 1 for the side of the thumb
  vec3 n=cross(f,s), d=p-w; vec3 q=vec3(dot(d,s)*k,dot(d,n),dot(d,f)); float b=length(q-vec3(0,0,.05)); if(b>.14) return b-.10;
  float h=sEll(q-vec3(0,0,.042),vec3(.0370,.0195,.0430)); h=smin(h,sCap(q,vec3(0,0,-.03),vec3(0,0,.02),.0235),.02);
  for(int i=0;i<4;i++){ float t=float(i)-1.5; vec3 a=vec3(t*.0172,0,.068),e=vec3(t*.0255,.004,.112+(i==1||i==2?.013:i==0?.004:.0)); h=smin(h,sCone(q,a,e,.0112,.0098),.006); }
  h=smin(h,sCone(q,vec3(-.026,.004,.030),vec3(-.062,.012,.072),.0135,.0108),.012); return h;
}
vec2 heroMap(vec3 p){
  vec2 r=vec2(1e3,0.); vec3 a=vec3(abs(p.x),p.yz); float z=p.z;
  // the coat
  float an=atan(p.x,p.y), t=smoothstep(1.10,.48,z); vec3 e=vec3(p.x*.90,p.y*1.20,z); float rad=mix(.141,.212,t)+.0065*t*sin(an*6.+1.2)+.003*t*sin(an*11.-z*6.);
  float coat=(length(e.xy)-rad)*.86; coat=smax(coat,z-1.08,.05); coat=smin(coat,sEll(e-vec3(0,0,1.075),vec3(.150,.146,.128)),.05); 
  coat+=.0030*sin(z*31.+an*2.+sin(an*3.)*1.5)*smoothstep(.45,.10,abs(z-.93))*smoothstep(.2,.9,abs(sin(an*1.5+.4)));                              // soft creases
  float solid=coat; coat=smax(coat,.500-z,.012); float hollow=max(coat,-max(solid+.012,z-.62)); coat=hollow;
  float pl=smoothstep(.0045,.0,abs(p.x)-.026)*step(0.,p.y); coat-=.0034*pl; float hem=smoothstep(.004,.0,abs(z-.517)-.016); coat-=.0022*hem;
  if(p.y>0.){ float pk=sBox2(vec2(a.x-.100,z-.735),vec2(.050,.054),.016); coat-=.0034*smoothstep(.004,-.001,pk); float fl=sBox2(vec2(a.x-.100,z-.785),vec2(.054,.019),.010); coat-=.0040*smoothstep(.004,-.001,fl); }
  r=vec2(coat,solid<-.010?HID_INNER:HID_COAT);
  if(p.y>0.&&a.x<.05){ float zi=1.085-.135*floor((1.085-z)/.135+.5); if(zi>.52&&zi<1.10){ float bt=max(length(vec2(p.x,z-zi))-.0132,abs(solid+.0034+.0012)-.0072); r=hU(r,vec2(bt-.0014,HID_TRIM)); } }
  float col=sTor((p-vec3(0,-.012,1.198))*vec3(.92,1.,1.),.088,.036); r=vec2(smin(r.x,col,.035),col<r.x?HID_COAT:r.y);
  // strings of the hood
  if(p.y>0.){ float cd=sCap(a,vec3(.030,.128,1.205),vec3(.036,.147,1.105),.0042); r=hU(r,vec2(cd,HID_TRIM)); r=hU(r,vec2(sCap(a,vec3(.036,.148,1.103),vec3(.0365,.150,1.082),.0078),HID_TRIM)); }
  // sleeves and hands
  vec3 s1=vec3(.128,.0,1.128), s2=vec3(-.128,.0,1.128);
  float cr=.0016*sin(length(p-uElbow)*150.)*smoothstep(.10,.03,length(p-uElbow)), cr2=.0016*sin(length(p-uElbow2)*150.)*smoothstep(.10,.03,length(p-uElbow2));
  float a1=smin(sCone(p,s1,uElbow,.060,.053),sCone(p,uElbow,uWrist,.053,.055),.02)+cr, a2=smin(sCone(p,s2,uElbow2,.060,.053),sCone(p,uElbow2,uWrist2,.053,.055),.02)+cr2;
  vec3 d1=normalize(uWrist-uElbow), d2=normalize(uWrist2-uElbow2); float q1=dot(p-uWrist,d1), q2=dot(p-uWrist2,d2);
  a1=smax(a1,q1-.004,.008); a2=smax(a2,q2-.004,.008); a1=max(a1,-(length(p-uWrist-d1*q1)-.038+max(0.,-q1-.02))); a2=max(a2,-(length(p-uWrist2-d2*q2)-.038+max(0.,-q2-.02)));
  a1-=.0026*smoothstep(.003,.0,abs(q1+.024)-.017); a2-=.0026*smoothstep(.003,.0,abs(q2+.024)-.017);
  float arms=min(a1,a2); r=vec2(smin(r.x,arms,.022),arms<r.x?HID_COAT:r.y);
  r=hU(r,vec2(handMap(p,uWrist-d1*.012,uPalmF,uPalmS,1.),HID_SKIN)); r=hU(r,vec2(handMap(p,uWrist2-d2*.012,d2,normalize(cross(d2,vec3(1,0,0))),-1.),HID_SKIN));
  // legs and boots
  if(z<.64){ float leg=sCone(a,vec3(.082,0,.62),vec3(.084,0,.20),.076,.064); r=hU(r,vec2(leg,HID_JEANS));
    float bt=sCone(a,vec3(.085,-.004,.275),vec3(.087,-.006,.07),.071,.066); bt=smax(bt,z-.285,.01); bt=smin(bt,sEll(a-vec3(.092,.045,.050),vec3(.066,.120,.062)),.04); bt=min(bt,sTor(a-vec3(.085,-.004,.280),.067,.0095)); bt=smax(bt,-z+.0,.004); r=hU(r,vec2(bt,z<.022?HID_SOLE:HID_BOOT)); }
  // head
  r=hU(r,heroHeadMap(heroHead(p))); return r;
}
vec3 heroLocal(vec3 p){ vec3 q=p-uHeroP; return vec3(dot(q,uHeroX),dot(q,uHeroY),q.z); }
vec3 heroWorld(vec3 v){ return uHeroX*v.x+uHeroY*v.y+vec3(0,0,v.z); }
bool hero(vec3 ro,vec3 rd,float tmax,float cone,inout Hit h){
  vec3 o=heroLocal(ro), d=vec3(dot(rd,uHeroX),dot(rd,uHeroY),rd.z); vec3 lo=vec3(-.36,-.30,.0),hi=vec3(.42,.32,1.72), iv=1./d, x0=(lo-o)*iv,x1=(hi-o)*iv,mn=min(x0,x1),mx=max(x0,x1);
  float t=max(max(mn.x,mn.y),max(mn.z,0.)), te=min(min(mx.x,mx.y),min(mx.z,tmax)); if(t>=te) return false;
  for(int i=0;i<HSTEPS;i++){ float e=max(.00035,cone*t); vec2 m=heroMap(o+d*t); if(m.x<e){ h.t=t; h.id=3; h.cell=ivec3(int(m.y),0,0); return true; } t+=max(m.x*.86,e*.5); if(t>te) return false; }
  return false;
}
void heroMat(vec3 pos,Hit h,float foot,out vec3 n,out Mat M){
  vec3 p=heroLocal(pos); float e=max(.0006,foot*.5); const vec2 k=vec2(1,-1);
  n=normalize(k.xyy*heroMap(p+k.xyy*e).x+k.yyx*heroMap(p+k.yyx*e).x+k.yxy*heroMap(p+k.yxy*e).x+k.xxx*heroMap(p+k.xxx*e).x); n=heroWorld(n);
  float id=heroMap(p).y; vec3 q=heroHead(p); vec2 f=vec2(abs(q.x),q.z); M.e=vec3(0); M.sss=0.; M.gloss=.4; M.a=vec3(.8);
  if(id==HID_COAT){ M.a=vec3(.93,.60,.020); M.gloss=.75; if(length(q-vec3(0,0,.0))>.23){ float sx=abs(abs(p.x)-.0215); float st=step(.45,fract(p.z*62.)); if(p.y>0.&&p.z<1.13&&sx<.0011&&st>0.) M.a=vec3(.97,.90,.62); if(abs(p.z-.5345)<.0011&&step(.45,fract(atan(p.x,p.y)*20.))>0.) M.a=vec3(.97,.90,.62); } }
  else if(id==HID_INNER){ M.a=vec3(.62,.36,.02); M.gloss=.1; }
  else if(id==HID_SKIN){ M.a=vec3(.80,.47,.29); M.sss=1.; M.gloss=.32; if(length(q)<.24){ float c=exp(-dot(f-vec2(.092,-.052),f-vec2(.092,-.052))/(.027*.027)); M.a=mix(M.a,vec3(.84,.26,.17),.55*c); c=exp(-dot(q-vec3(0,.165,-.036),q-vec3(0,.165,-.036))/(.016*.016)); M.a=mix(M.a,vec3(.86,.34,.22),.4*c); } else { M.a=mix(M.a,vec3(.84,.36,.23),.25); } }
  else if(id==HID_HAIR){ M.a=vec3(.115,.045,.018)*(1.+.25*sin(q.x*330.+q.z*160.)); M.gloss=.45; }
  else if(id==HID_EYE){ vec2 g=vec2(q.x-sign(q.x)*.0605-uFace.z*.010+sign(q.x)*-.0020,q.z+.0015-uFace.w*.010); float r=length(g*vec2(1.,.90))*.93; M.a=vec3(.86,.85,.83); M.gloss=1.;
    if(r<.0225){ float a=atan(g.x,g.y); vec3 ir=mix(vec3(.23,.092,.028),vec3(.060,.022,.009),smoothstep(.010,.0215,r)); ir*=.75+.35*sin(a*26.)*sin(a*17.+2.)+smoothstep(.012,-.018,g.y)*1.3; M.a=mix(ir,vec3(.86,.85,.83),smoothstep(.0205,.0225,r)); }
    if(r<.0112) M.a=mix(vec3(.004),M.a,smoothstep(.0100,.0112,r));
    if(length(g-vec2(-.0078,.0098))<.0058||length(g-vec2(.0072,-.0085))<.0027) M.e=vec3(1.6);
    M.a*=mix(1.,.55,smoothstep(.0,.012,g.y-.010)); }                                                       // shadow of the upper lid
  else if(id==HID_TRIM){ M.a=vec3(.85,.83,.78); M.gloss=.7; if(p.z<1.09&&abs(p.x)<.016){ float rr=length(vec2(p.x,mod(1.085-p.z+.0675,.135)-.0675)); M.a=mix(M.a,vec3(.36,.33,.28),smoothstep(.0012,.0,abs(rr-.0082))); } }
  else if(id==HID_JEANS){ M.a=vec3(.045,.085,.20); M.gloss=.05; }
  else if(id==HID_BOOT){ M.a=vec3(.72,.055,.035); M.gloss=.85; if(p.z>.262) M.a=vec3(.85,.83,.78); }
  else if(id==HID_SOLE){ M.a=vec3(.80,.78,.72); }
  else if(id==HID_DARK){ M.a=vec3(.018,.010,.008); M.gloss=.2; }
  else if(id==HID_MOUTH){ float lz=q.z-mouthL(q.x); M.a=mix(vec3(.50,.10,.10),vec3(.13,.012,.016),smoothstep(.008,.016,lz)); M.gloss=.5; if(uFace.y<.25) M.a=vec3(.16,.03,.025); }
  else if(id==12.){ M.a=vec3(.88,.87,.84); M.gloss=.8; }
}
