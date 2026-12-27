// The path tracer for everything between the eye of the hero and 250 km: people, hero, sand, city, number, air.
#include common
#include sdf
uniform vec2 uRes; uniform float uTan; uniform vec3 uCP[3]; uniform mat3 uCB[3]; uniform vec4 uCU[3];      // camera at the start, middle and end of the shutter: place, axes, (up, height)
uniform float uShut, uFocus, uLens; uniform vec3 uSun, uSunE; uniform int uS0,uSN; uniform uint uFrame; uniform float uDist;
uniform int uDepth; uniform float uSunMul,uSunPow,uStars,uSunR,uLandK,uDisc;
#include atmo
#include air
#include crowd
#ifdef HERO
#include hero
#endif
#include world
#include earth
#include clouds
layout(location=0) out vec4 oA; layout(location=1) out vec4 oB; layout(location=2) out vec4 oG; uniform int uHalf;                      // two independent halves of the samples: their difference tells the noise
float gNum; vec3 gCam, gGuide;                                                   // gGuide: colour of what this sample sees, without light
bool trace(vec3 ro,vec3 rd,float tmax,bool any,float cone,bool prim,int cells,out Hit h){
  h.t=tmax; h.id=0; bool hit=false;
#ifdef HERO
  if(hero(ro,rd,h.t,cone,h)){ if(any) return true; hit=true; }
#endif
#ifdef CROWD
  if(crowd(ro,rd,h.t,any,cone,cells,h)){ if(any) return true; hit=true; }
#endif
#ifdef WORLD
  if(uTextO.w<9e3&&textHit(ro,rd,h.t,cone,h)){ if(any) return true; hit=true; }
  if(city(ro,rd,h.t,cone,h)){ if(any) return true; hit=true; }
#endif
  float a=prim?gAlt:altW(ro); float mu=prim?dot(gUp,rd):dot(normalize(vec3((ro+uWref).xy,RG+(ro+uWref).z)),rd);
  if((any||mu<0.)&&ground(ro,rd,a,mu,h.t,any,cone,h)) hit=true;
  return hit;
}
// the great dunes of the Empty Quarter: ridges about two kilometres apart with grey gravel between them. Only seen from high above, so slope and colour are enough
float bigH(vec2 w){ const vec2 D=vec2(.42,-.9075),C=vec2(.9075,.42); vec2 q=vec2(dot(w,D),dot(w,C)); float wa=vn2(w/7400.+7.),wb=vn2(w/1500.+3.);
  // the phase of the ridges carries the angle of a smooth plane field: wherever that field is zero, a ridge forks or ends, as real dunes do
  vec2 z=vec2(vn2(vec2(q.x/5200.,q.y/9000.)+11.),vn2(vec2(q.x/5200.,q.y/9000.)+43.))-.5; float p=(q.x+2300.*(wa-.5)+520.*(wb-.5))/2050.+atan(z.y,z.x)/(2.*PI); float t=1.-abs(fract(p)-.5)*2.;
  float A=(.25+1.25*smoothstep(.22,.78,vn2(vec2(q.x/3100.,q.y/4700.)+5.)))*smoothstep(.0,.13,length(z)); float h=A*pow(t,1.5);
  float x2=dot(w,vec2(.93,.37))+420.*(wb-.5); float t2=1.-abs(fract(x2/760.)-.5)*2.; h+=.26*pow(t2,1.3)*smoothstep(.30,.75,wb)*smoothstep(.05,.45,h); return h; }
vec4 bigDune(vec2 w,float foot){ float R=length(w-vec2(0.,-300.)); float k=smoothstep(2300.,7000.,R+1800.*(vn2(w/2300.)-.5))*(1.-smoothstep(150.,620.,foot)); if(k<=0.) return vec4(0.,0.,.5,0.); k*=.30+.85*smoothstep(.30,.62,vn2(w/17000.+2.)); float e=max(foot*.8,38.),h=bigH(w); return vec4(vec2(bigH(w+vec2(e,0.))-h,bigH(w+vec2(0.,e))-h)/e*118.*k,h,k); }
uniform float uVeil,uSandS;                                             // desert haze that hides the far edge of the land
void surface(vec3 ro,vec3 rd,inout Hit h,float foot,bool prim,out vec3 n,out Mat M){
  vec3 p=ro+rd*h.t; M.a=vec3(.5); M.e=vec3(0); M.gloss=0.; M.sss=0.; n=h.n;
  if(h.id==1) crowdMat(p,h,foot,n,M);
#ifdef HERO
  else if(h.id==3) heroMat(p,h,foot,n,M);
#endif
  else if(h.id==2){ int L=layerOf(max(h.cell.z-1,0)); vec3 l=LAY[L]; float pur=smoothstep(.12,1.1,foot); M.a=mix(vec3(.74,.72,.68),l,(h.n.z<-.5?.30:.16)+.40*pur); M.gloss=.12;                    // slab: light, with a breath of the colour of its layer
    if(foot<.05&&h.n.z>.5){ vec2 g=abs(fract((p.xy)/CS)-.5)*CS; M.a*=mix(1.,.72,smoothstep(.004,.0,min(CS.x*.5-g.x,CS.y*.5-g.y))); } }
  else if(h.id==7){ M.a=vec3(.56,.34,.17); }
  else if(h.id==8){ M.a=vec3(.0); }
  else if(h.id==9){ M.a=folk(h.cell,max(foot,.4))*.80; M.gloss=.1; }
#ifdef WORLD
  else if(h.id==5){ vec3 q=toText(p); vec2 e=vec2(max(.35,foot*.5),0); vec3 g=vec3(textSDF(q+e.xyy)-textSDF(q-e.xyy),textSDF(q+e.yxy)-textSDF(q-e.yxy),textSDF(q+e.yyx)-textSDF(q-e.yyx)); g=normalize(g); n=RTx*g.x+NRx*g.y+vec3(0,0,g.z); M.a=vec3(.95,.94,.92); M.gloss=.35; M.e=vec3(.050,.048,.046)+vec3(.62,.52,.38)*smoothstep(.30,-.12,dot(NRx,uSun))*(.45+.55*sat(dot(n,NRx))); }                                                 // when the sun leaves the front of the number, it glows by itself
  else if(h.id==6){ n=h.n; vec3 q=h.p; 
    if(h.cell.x<0){ float an=atan(q.x,q.y); float fl=fract(q.z/3.9), mech=step(.93,fract(q.z/118.+.12)); M.a=mix(vec3(.46,.50,.55),vec3(.20,.225,.26),smoothstep(.45,.6,fl)); M.a=mix(M.a,vec3(.045),mech*.8); M.gloss=1.2; float w=sin((q.x*n.y-q.y*n.x)*2.2); n=normalize(n+vec3(-n.y,n.x,0.)*.16*w); if(q.z>600.) M.a=vec3(.52,.54,.57);
      float lit=step(.62,h31(vec3(floor(q.z/3.9),floor((q.x*n.y-q.y*n.x)/3.),7.))); M.e=vec3(1.,.72,.40)*lit*uDusk*1.4*step(fl,.7); }
    else { vec4 b=texelFetch(tCity,ivec2(h.cell.x,1),0); float side=step(abs(n.z),.5); float u=b.w>.62&&b.w<.80?atan(q.y/b.y,q.x/b.x)*(b.x+b.y)*.5:q.x+q.y; bool gl=b.z>.70;
      // rows of windows: floors, bands of three floors, dark belts of machines; stone towers have pillars, glass ones panels that mirror the sky each a little differently
      vec2 g1=fract(vec2(u/3.4,q.z/3.6)),g3=fract(vec2(u/(gl?9.:6.2),q.z/10.8)); vec2 id=floor(vec2(u/(gl?9.:6.2),q.z/10.8)); float hs=h31(vec3(id,b.w*97.)), belt=side*step(.91,fract(q.z/43.2+b.z)); float win=side*(gl?step(.10,g3.x)*step(.13,g3.y):step(.30,g3.x)*step(.24,g3.y)*(.35+.65*step(.30,g1.y)));
      vec3 wall=b.z<.20?vec3(.72,.62,.49):b.z<.38?vec3(.58,.50,.42):b.z<.55?vec3(.80,.76,.70):b.z<.70?vec3(.50,.36,.27):vec3(.62,.66,.69); M.a=mix(wall,gl?mix(vec3(.055,.10,.13),vec3(.13,.20,.23),hs):vec3(.075,.085,.10)*(.6+.9*hs),win*(gl?.94:.86)); M.a=mix(M.a,vec3(.06),belt*.8); M.gloss=mix(.05,1.15,win*(1.-belt)); if(gl&&win>.5) n=normalize(n+(vec3(hs,fract(hs*17.),fract(hs*53.))-.5)*.05);
      if(side<.5){ vec2 r=floor(q.xy/5.5); M.a=mix(vec3(.50,.46,.40),vec3(.30,.29,.28),step(.62,h31(vec3(r,b.w*31.)))); M.gloss=.05; }
      M.e=vec3(1.,.70,.38)*win*step(.55,h31(vec3(floor(vec2(u/3.4,q.z/3.6)),b.w)))*uDusk*1.3; } }
#endif
  else if(h.id==4){ vec3 w=p+uWref; vec3 up=normalize(vec3(w.xy,RG+w.z)); vec3 X=uENU*up; float land,rel; vec3 al; earthLook(X,foot,al,land,rel); n=up;
    float nearK=1.-smoothstep(3e4,9e4,h.t); 
    if(prim){ // relief of the far country
      if(foot>25.){ float e=max(foot*1.2,220.); vec3 t1=normalize(cross(vec3(0,1,0),up)),t2=cross(up,t1); vec3 a2; float l2,r1,r2; earthLook(normalize(X+uENU*t1*(e/RG)),foot,a2,l2,r1); earthLook(normalize(X+uENU*t2*(e/RG)),foot,a2,l2,r2); n=normalize(up-(t1*(r1-rel)+t2*(r2-rel))/e*1.1); }
    }
    if(nearK>0.&&land>.0){ float lod=clamp(log2(foot/2.7),0.,9.); vec4 d=duneTex(w.xy,lod);
      // what the wind does to calm sand: ripples of about forty metres, long streaks, coarse dark grain in the hollows
      const vec2 W1=vec2(.617,-.787),W2=vec2(.787,.617); vec2 wq=vec2(dot(w.xy,W1),dot(w.xy,W2)); float bend=vn2(w.xy*.0041)*7.+vn2(w.xy*.0127+5.)*2.6, ph=wq.x*.150+bend, rk=smoothstep(.22,.66,vn2(w.xy*.0017+3.))*(1.-smoothstep(9.,22.,foot));
      float rp=sin(ph)+.32*sin(2.*ph+.9), rs=cos(ph)+.64*cos(2.*ph+.9); wq.y+=150.*(vn2(w.xy*.0011+23.)-.5)+44.*(vn2(w.xy*.0043+29.)-.5); float str=vn2(vec2(wq.x*.0026,wq.y*.0125)+11.)*.62+vn2(vec2(wq.x*.0095,wq.y*.041)+17.)*.38*(1.-smoothstep(12.,40.,foot))+.19*smoothstep(12.,40.,foot);
      vec4 bd=prim&&h.t>2500.?bigDune(w.xy,foot):vec4(0.,0.,.5,0.); float inl=smoothstep(.55,.97,textureLod(tLand,landUV(X),2.6).r); bd.xyw*=inl; vec3 dn=normalize(vec3(-d.yz*uDuneK-W1*rs*.070*rk-bd.xy,1.)); n=normalize(mix(n,dn,nearK*land)); vec3 s=mix(vec3(.60,.455,.305),vec3(.66,.455,.265),sat(d.x*.022+.35)); s*=.90+.2*vn2(w.xy*.0021); s*=mix(vec3(.86,.845,.83),vec3(1.09,1.10,1.11),smoothstep(.22,.76,str))*(1.+.085*rp*rk); s=mix(s,vec3(.64,.54,.42),.55*smoothstep(.55,.8,vn2(w.xy*4.1e-4+7.))*(1.-sat(d.x*.05)));
      s=mix(s,mix(vec3(.300,.262,.238),vec3(.600,.425,.262),smoothstep(.10,.62,bd.z))*(.9+.2*vn2(w.xy*.0021)),min(bd.w,1.)*.80); s=mix(vec3(.54,.475,.385)*(.88+.24*vn2(w.xy/2600.)),s,mix(1.,inl,smoothstep(1.2e4,3e4,length(w.xy))));            // a pale plain along the coast
      vec2 cq=w.xy-vec2(-1390.,-1033.); float cr=length(cq); if(cr<760.){ // the ground of the district: asphalt with pale kerbs, low houses, gardens, a round plaza with a pool; the edge of the town is lost in the sand
        float in0=1.-smoothstep(400.,690.,cr+300.*(vn2(cq/130.+3.)-.5)); vec2 u0=cq/62.,ip=floor(u0+.5),lp=(u0-ip)*62.; vec2 g=31.-abs(lp); ivec2 ic=ivec2(ip); vec3 ph=u3(pcg3(uvec3(ivec3(ic,3)+64)));
        // now and then two plots belong together and the street between them is missing
        ivec2 sx=ivec2(ic.x+(lp.x>0.?0:-1),ic.y),sy=ivec2(ic.x,ic.y+(lp.y>0.?0:-1)); bool nox=u3(pcg3(uvec3(ivec3(sx,11)+64))).x<.34,noy=u3(pcg3(uvec3(ivec3(sy,17)+64))).x<.34; float st=min(nox?99.:g.x,noy?99.:g.y); float av=min(abs(cq.x-31.),abs(cq.y+31.)); st=min(st,av-7.);
        vec3 plot=mix(vec3(.50,.43,.34),vec3(.43,.385,.335),ph.y); if(ph.x<.15) plot=vec3(.105,.135,.060)*(.7+.7*vn2(cq*.12)); else if(ph.x<.72){ vec2 hc=(lp+31.)/15.5,hi=floor(hc),hl=(hc-hi-.5)*15.5; vec3 hh=u3(pcg3(uvec3(ivec3(ivec2(hi)+ic*8,29)+4096))); vec2 hs=vec2(4.6)+hh.xy*2.4; float roof=hh.z<.80?step(max(abs(hl.x)-hs.x,abs(hl.y)-hs.y),0.):0.; plot=mix(plot*.62,mix(vec3(.78,.73,.64),vec3(.60,.50,.40),step(.72,hh.x)),roof); }
        vec3 road=vec3(.120,.116,.115); vec3 tw=mix(road,mix(vec3(.56,.52,.46),plot,smoothstep(8.2,9.2,st)),smoothstep(5.6,6.6,st));
        float ring=abs(cr-112.); tw=mix(tw,mix(vec3(.60,.55,.47),vec3(.50,.45,.385),step(.5,fract(cr/9.))),1.-smoothstep(104.,106.,cr)); tw=mix(tw,road,1.-smoothstep(6.,7.,ring)); vec2 pk=(cq-vec2(26.,-66.))/vec2(44.,19.); float pool=1.-smoothstep(.94,1.,length(pk)+.10*sin(atan(pk.y,pk.x)*3.)); tw=mix(tw,vec3(.020,.115,.125),pool); if(pool>.5&&in0>.5) M.gloss=1.1;
        s=mix(s,tw,in0*.94); n=normalize(mix(n,up,in0*.9)); }
      float ed=smoothstep(0.,60.,max(abs(w.x)-720.,abs(w.y)-720.)); s*=mix(.80,1.,ed); al=mix(al,s,nearK*land); }
    al=mix(vec3(lum(al))*vec3(1.05,1.,.93),al,uSandS);
    M.a=al*(land<.5?1.+1.3*smoothstep(1.,2.,uLandK):1.); if(land<.5) M.gloss=2.; }
}
float ggx(float nh,float a){ float a2=a*a,d=nh*nh*(a2-1.)+1.; return a2/(PI*d*d); }
vec3 radiance(ivec2 px){
  // camera: point on the pixel, moment in the shutter, point on the lens
  vec2 u=rnd2(); float g=sqrt(-2.*log(1.-u.x*.994))*.43; vec2 q=vec2(px)+.5+g*vec2(cos(2.*PI*u.y),sin(2.*PI*u.y)); q=(q-.5*uRes)/(.5*uRes.y)*uTan;
  vec2 l=rnd2(), tm=rnd2(); float rr=rnd2().x; float tau=(tm.x-.5)*2.; int a=tau<0.?0:2; tau=abs(tau);
#ifdef WORLD
  gFall=mix(uFall.y,a==0?uFall.x:uFall.z,tau);
#endif
  vec3 cp=mix(uCP[1],uCP[a],tau); mat3 B=uCB[1]*(1.-tau)+uCB[a]*tau; vec4 cu=mix(uCU[1],uCU[a],tau); gUp=normalize(cu.xyz); gAlt=cu.w; vec3 F=normalize(B[2]),R=normalize(B[0]-F*dot(B[0],F)),U=cross(R,F);
  vec3 rd=F+q.x*R+q.y*U; float cone=uTan/uRes.y*1.1; vec3 ro=cp;
  if(uLens>0.){ float r=sqrt(l.x)*uLens,f=l.y*2.*PI; vec3 fp=cp+rd*uFocus; ro=cp+R*(r*cos(f))+U*(r*sin(f)); rd=fp-ro; } rd=normalize(rd); gCam=ro;
  gNum=0.; gGuide=vec3(.4); vec3 L=vec3(0),thr=vec3(1),pend=vec3(0),nRo=ro,nRd=rd,nThr=vec3(1); bool shadow=false; int depth=0; float c=cone; int maxD=uDepth;
  for(int seg=0;seg<8;seg++){
    Hit h; bool prim=depth==0&&!shadow; int cells=prim?MAXC:shadow?(depth<2?14:7):(depth<2?9:4); bool hit=trace(ro,rd,shadow?2e5:1e9,shadow,c,prim,cells,h);
    if(shadow){ if(!hit) L+=pend; if(depth>maxD) break; ro=nRo; rd=nRd; thr=nThr; shadow=false; continue; }
    if(prim){ vec3 aL,aT; float jit=tm.y,tc,te=hit?h.t:1e9; bool sh=uDist<9e4; vec4 cl=hit&&h.t<3e3?vec4(0):clouds(ro,rd,te,l.y,cone,tc); 
      if(cl.a>.003){ air(rd,0.,tc,jit,AIRN/2,sh,aL,aT); L+=aL+aT*cl.rgb; thr*=aT*(1.-cl.a); air(rd,tc,te,jit,AIRN/2,sh,aL,aT); L+=thr*aL; thr*=aT; }
      else { air(rd,0.,te,jit,hit&&h.t<2e3?3:AIRN,sh,aL,aT); L+=aL; thr*=aT; }
#ifdef WORLD
      if(uKick>=0.){ vec4 kk=kick(ro,rd,te,tm.y); L+=thr*kk.rgb; thr*=1.-kk.a; }
#endif
      if(uVeil>0.&&hit&&h.id==4){ vec3 up=normalize(gUp*(RG+gAlt)+rd*h.t); float a=1.-exp(-uVeil*(1.-exp(-gAlt/1700.))/(max(dot(up,-rd),0.)+.02)); L+=thr*a*env(normalize(vec3(normalize(rd.xy),.045)),2.5)/uEnvK*vec3(1.13,.985,.93); thr*=1.-a; }
      if(uSpace>0.){ // moonlit air: a thin blue rim, thicker towards the edge
        float r0=RG+gAlt,b=r0*dot(gUp,rd); float am; if(hit&&h.id==4){ vec3 up=normalize(gUp*r0+rd*h.t); am=1./(max(dot(up,-rd),0.)+.026); } else { float hm=b<0.?gAlt+(-b*b)/(r0+sqrt(max(r0*r0-b*b,1.))):1e9; am=66.*exp(-max(hm,0.)/9500.); if(hm<0.) am=66.; }
        float side=.45+.55*sat(dot(normalize(gUp*r0+rd*max(-b,0.)),uMoon)+.35); L+=uSpace*uMoonE*vec3(.45,.72,1.)*(1.-exp(-am*vec3(.0065,.0145,.034)))*1.25*side; }
      if(!hit){ float sd=dot(rd,uSun); if(gAlt>6e4){ L+=thr*stars(rd,cone)*uStars; if(sd>.9999885) L+=thr*uE0*260.*uDisc; } break; } }
    else if(!hit){ vec3 e=env(rd,0.); L+=thr*min(e,vec3(4.)); break; }
    if(prim){ gNum=h.id==5?1.:0.; float ft=c*h.t; vec3 g=vec3(.4); if((h.id==1||h.id==2||h.id==8)&&ft>.10||h.id==9){ vec3 pp=ro+rd*(h.t+.05); ivec3 ce=h.id==1?h.cell:ivec3(ivec2(floor(pp.xy/CS))+uRef.xy,h.id==2?h.cell.z-1:int(floor(pp.z/FH))+uRef.z); g=folk(ce,ft); } gGuide=thr*g+(1.-thr)*.4; }
    if(h.id==8){ break; }
    vec3 n; Mat M; float foot=c*h.t; surface(ro,rd,h,foot,prim,n,M); vec3 p=ro+rd*h.t; if(dot(n,rd)>0.) n=normalize(n-rd*dot(n,rd)*1.02);
    if(prim){ float far=h.id<3?smoothstep(.10,.45,foot):0.; vec3 g=thr*M.a+(1.-thr)*.4; gGuide=mix(g,gGuide,far); }
    L+=thr*M.e; vec2 b1=rnd2(),b2=rnd2();
    // sun: a small disc, softened a little
    vec3 l0; { vec3 t,b; basis(uSun,t,b); float r=sqrt(b1.x)*uSunR,f=b1.y*2.*PI; l0=normalize(uSun+t*(r*cos(f))+b*(r*sin(f))); }
    float nl=dot(n,l0); vec3 dif=vec3(max(nl,0.)); if(M.sss>0.){ vec3 w=vec3(.30,.13,.08)*M.sss; dif=max((vec3(nl)+w)/(1.+w),0.); dif*=dif*.35+.65; }
    vec3 E=uSunE; bool farG=h.id==4&&foot>12.; vec3 gup=n; if(h.id==4){ vec3 w=p+uWref; gup=prim?normalize(gUp*(RG+gAlt)+rd*h.t):normalize(vec3(w.xy,RG+w.z)); if(h.t>2e4) E=uE0*uSunMul*pow(sunT(300.,dot(gup,uSun)),vec3(uSunPow)); E*=cloudShade(p,gup)*uLandK; if(farG||h.t>9e3){ float ge=dot(gup,uSun),k=smoothstep(9e3,3e4,h.t); nl=mix(nl,max(nl,0.)*.75+.10*smoothstep(-.03,.05,ge),k); dif=vec3(max(nl,0.)); } } vec3 v=-rd,hv=normalize(v+l0); float gls=min(M.gloss,1.), al=mix(.42,.13,gls); al*=al; if(M.gloss>=2.) al=.20; float vh=max(dot(v,hv),0.),fr=.04+.96*pow(sat(1.-vh),5.); float sp=M.gloss>0.&&nl>0.?min(ggx(max(dot(n,hv),0.),al)*fr*.25/max(.12,max(dot(n,v),nl)),12.)*nl*gls:0.;
    pend=thr*E*(M.a*dif/PI+sp); 
    float off=h.id<4?clamp(foot*.8,.0025,.02):max(.02,foot*.8)*(h.id==4?0.:1.); vec3 so=p+n*off; if(h.id==4) so=p+vec3(0,0,max(.25,foot*.25)); 
    // where the light goes next
    float nv=max(dot(n,v),0.), F0=(.04+.96*pow(sat(1.-nv),5.))*gls; float ps=(depth==0&&M.gloss>.3)?clamp(F0*1.5+.10,0.,.6):0.; vec3 d; vec3 nt;
    if(M.gloss>=2.) ps=1.;
    if(b2.x<ps){ float x=b2.x/ps; vec3 rf=reflect(rd,n); vec3 t,b; basis(rf,t,b); float r=sqrt(x/(1.-x*.98))*al*.6,f=b2.y*2.*PI; d=normalize(rf+t*(r*cos(f))+b*(r*sin(f))); if(dot(d,n)<0.) d=normalize(d-n*dot(d,n)*1.1); nt=thr*F0/ps; }
    else { d=cosDir(n,vec2((b2.x-ps)/(1.-ps),b2.y)); nt=thr*M.a/(1.-ps); }
    if(depth==0&&h.id<4&&tm.x>1.-smoothstep(.06,.35,foot)*1.001) maxD=min(maxD,1); bool last=depth+1>maxD; 
    if(last){ L+=thr*M.a*env(normalize(n+vec3(0,0,.25)),5.)*.42; }                                            // the rest of the bounces, as one soft term
    // under the moon, as in a long exposure from orbit: sand turns to silver, the sea stays ink
    if(farG){ float ms=dot(gup,uSun); L+=thr*M.a*multiS(100.,ms)*uE0*uAirK*2.6; if(uSpace>0.){ float ml=max(dot(n,uMoon),0.); vec3 hm=normalize(v+uMoon); float gl=M.gloss>=2.?pow(max(dot(n,hm),0.),42.)*.13+pow(max(dot(n,hm),0.),10.)*.035:0.; float nt2=smoothstep(.185,.5,uMoonE.z); vec3 ma=M.a; if(M.gloss<2.&&nt2>0.){ float la=lum(M.a); ma=mix(M.a,mix(M.a,vec3(la)*vec3(.96,1.,1.05),.70)*clamp(pow(la/.36,1.1),.25,1.9),nt2); ml=mix(ml,max(dot(normalize(gup+(n-gup)*3.),uMoon),0.),nt2); } L+=thr*uSpace*uMoonE*(ma*ml/PI*1.35+vec3(.75,.88,1.)*gl); } if(M.gloss>=2.){ float f=.02+.98*pow(sat(1.-nv),5.); L+=thr*f*mix(env(normalize(vec3(rd.xy,abs(rd.z)+mix(.035,.10,smoothstep(3.5e3,9e3,gAlt)))),2.)/uEnvK*mix(vec3(1.95,1.62,1.45),vec3(1.2),smoothstep(3.5e3,9e3,gAlt)),multiS(3000.,ms)*uE0*uAirK*1.6,smoothstep(3e3,2e4,gAlt)); } L+=nl>0.?pend*(uDist<4e5?boxShadow(p+gup*3.,l0):1.):vec3(0); break; }
    float mx=max(pend.x,max(pend.y,pend.z)); if(depth==0&&foot>.03){ float pc=mix(1.,.5,smoothstep(.03,.25,foot)); if(rr>pc) maxD=0; else nt/=pc; }
    nRo=so; nRd=d; nThr=nt; depth++; c=depth>1?.05:.022;
    if(mx>1e-5){ shadow=true; ro=M.sss>0.?so+l0*.012:so; rd=l0; } else { if(depth>maxD) break; ro=nRo; rd=nRd; thr=nThr; }
  }
  return min(L,vec3(uDist>2e5?1e4:14.));
}

void main(){
  ivec2 px=ivec2(gl_FragCoord.xy); gSeed=pcg1(uint(px.x)+pcg1(uint(px.y)+pcg1(uFrame))); vec4 a=vec4(0),b=vec4(0),g=vec4(0);
  for(int i=0;i<uSN;i++){ gIdx=uint(uS0+i); gDim=0u; vec3 r=radiance(px); if(!(r.x<1e6&&r.y<1e6&&r.z<1e6)) r=vec3(9.,0.,9.); if(uS0+i<uHalf) a+=vec4(r,1.); else b+=vec4(r,1.); g+=vec4(gGuide,gNum); }
  oA=a; oB=b; oG=g;
}
