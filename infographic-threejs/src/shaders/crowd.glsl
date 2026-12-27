// ---- the cube of people. Nothing is stored: a ray walks from cell to cell, and the person of a cell is made from the hash of the cell.
#ifndef LMAX
#define LMAX 3.
#endif
#ifndef LB
#define LB 2.
#endif
uniform sampler3D tHead, tBody, tHeadD, tBodyD;                // baked distance fields: with materials, and distance only (with mips)
uniform ivec3 uRef;                                             // grid cell of the reference point (all coordinates are relative to its corner)
uniform float uTime, uDusk, uSpread;                            // seconds; 0 day .. 1 people light their lamps
uniform float uFlash;                                           // frame number for camera flashes
const vec3 HLO=vec3(-.24,-.30,-.27),HHI=vec3(.24,.30,.29); const vec3 BLO=vec3(-.24,-.20,-.02),BHI=vec3(.24,.20,1.34);
const vec2 CS=vec2(.5,.4); const float FH=1.8; const ivec3 NC=ivec3(2880,3600,800);
struct Hit{ float t; int id; ivec3 cell; vec3 n; vec3 p; };
struct Man{ uvec3 h1; vec2 c; float sb,sh,sx,hz,top; vec2 ax; vec2 lean; vec4 hr; int hv,bv; vec3 eL,hL,eR,hR; uvec3 h; float kid,cheer; };

float headTex(vec3 p,int v,float lod){ vec3 a=clamp(p,HLO+.0025,HHI-.0025); vec3 u=(a-HLO)/(HHI-HLO); return textureLod(tHeadD,vec3(u.x,u.z,(u.y+float(v))/16.),lod).r+length(p-a); }
float bodyTex(vec3 p,int v,float lod){ vec3 a=clamp(p,BLO+.0025,BHI-.0025); vec3 u=(a-BLO)/(BHI-BLO); return textureLod(tBodyD,vec3(u.x,u.z,(u.y+float(v))/8.),lod).r+length(p-a); }
vec4 headTex4(vec3 p,int v){ vec3 u=(clamp(p,HLO+.0025,HHI-.0025)-HLO)/(HHI-HLO); return textureLod(tHead,vec3(u.x,u.z,(u.y+float(v))/16.),0.); }
vec4 bodyTex4(vec3 p,int v){ vec3 u=(clamp(p,BLO+.0025,BHI-.0025)-BLO)/(BHI-BLO); return textureLod(tBody,vec3(u.x,u.z,(u.y+float(v))/8.),0.); }

// stadium waves: a small map of the faces and the roof, redrawn for every frame (cheer.glsl)
uniform sampler2D tCheer; uniform vec4 uRing; uniform float uRing2;     // people answer the hero in two waves: radius of the first around him, its strength, strength of the later stadium waves, strength of the second
// people who stand side by side on the same floor (or bundle of floors): pieces of uneven length along the row
vec3 row(float x,float size,float k,uint salt){ uint r=uint(int(k)+9000)*131u+salt; x=x/size+u1(pcg1(r))*50.+100.; float i=floor(x),f=x-i; float a=.36*(u1(pcg1(r+uint(i)*7u))-.5),b=1.+.36*(u1(pcg1(r+uint(i+1.)*7u))-.5); if(f<a) i-=1.; else if(f>b) i+=1.; return u3(pcg3(uvec3(r,uint(i),salt))); }
float cheerAt(ivec3 c){
  float r=u1(pcg1(uint(c.x*7919+c.y*104729+c.z*1299709))); if(r>.93) return 0.; float a=0.;
  if(uRing.y>0.||uRing.w>0.){                                                                       // two broad waves around the hero, torn into groups: friends raise their arms together, others miss it
    vec3 q=vec3(float(c.x-2879)*.5,float(c.y)*.4,float(c.z-799)*1.8); float d=length(q), x=d/uRing.x-1.,y=d/uRing2-1.; vec2 lp=vec2(log2(d+.6)*3.4,atan(q.z,abs(q.x)+q.y+.01)*5.+(q.x<-.3?20.:0.)), sq=vec2(q.x-q.y,q.z*1.3);
    // sectors answer one after another: every block of people has a delay and a temper of its own
    float kz=float(c.z),sx=float(c.x)*.5+float(c.y)*.4; vec3 b1,b2; if(c.z==799){ vec2 w=vec2(c.xy)*vec2(.5,.4); b1=u3(pcg3(uvec3(uvec2(w/vec2(27.,22.)),871u))); b2=u3(pcg3(uvec3(uvec2(w/vec2(83.,71.)+.37),877u))); } else { b1=row(sx,25.,floor(kz/8.+.7*vn2(vec2(kz*.13,sx*.011))),871u); b2=row(sx,74.,floor(kz/23.+.7*vn2(vec2(kz*.05,sx*.004))),877u); }
    float dl=1.+smoothstep(6.,60.,d)*(.34*(b1.x-.5)+.30*(b2.x-.5)); x=d*dl/uRing.x-1.; y=d*dl/uRing2-1.; float temper=1.-smoothstep(6.,60.,d)*(.45*b1.y+.25*b2.y);
    float torn=vn2(lp*1.5+3.)*.42+vn2(lp*3.7+31.)*.33+vn2(sq*.145+7.)*.25, pal=u1(pcg3(uvec3(uint(c.x)/4u,uint(c.y)/5u,uint(c.z)*3u+71u)).x);
    a=max(uRing.y*(x>0.?exp(-x*x*22.):exp(x*2.3)),uRing.w*(y>0.?exp(-y*y*22.):exp(y*2.3))); a=sat((a*1.30-.95*(torn-.20)-.34*pal-.26*r)*2.8)*temper; }
  if(uRing.z<=0.) return a;
  float z=float(c.z)*1.8; vec2 q=c.z>=799?vec2(float(c.x)*.5,1440.+float(c.y)*.4):c.y<40?vec2(float(c.x)*.5,z):c.x>2839?vec2(1440.+float(c.y)*.4,z):vec2(-1.); if(q.x<0.) return a; vec3 bw=c.z>=799?vec3(.5):row(q.x,31.,floor(z/17.+.7*vn2(vec2(z*.07,q.x*.01))),883u); float w=textureLod(tCheer,(q+vec2(110.*(bw.x-.5),0.))/2880.,0.).r*uRing.z*(1.08-.30*bw.y); if(w<.02) return a; float g=u1(pcg3(uvec3(uint(c.x)/3u,uint(c.y)/3u,uint(c.z)+911u)).x); vec2 m=q*vec2(1.,1.3); return max(a,sat((w*1.24-.28*g-.28*r-.92*(vn2(m*.135)*.36+vn2(m*.041+5.)*.42+vn2(m*.0125+9.)*.22-.20))*1.9)); }
// the cheap part: enough to throw a ray at the bounding cylinder
void manQuick(ivec3 c,out Man m){
  uvec3 h=pcg3(uvec3(c)+uvec3(11u,57u,131u)); vec3 a=u3(h); m.h=h; m.kid=a.x<.2?1.:0.;
  float H=m.kid>.5?mix(1.06,1.38,a.y):mix(1.50,1.72,.5+.5*(a.y+fract(a.y*7.3)-1.)); m.sh=m.kid>.5?mix(.84,.94,a.y):mix(.94,1.03,a.z);
  m.sb=(H-.375*m.sh)/1.245; m.hz=m.sb*1.245+.175*m.sh; m.sx=m.kid>.5?mix(.78,.88,a.z):mix(.88,1.06,fract(a.z*5.7));
  m.c=(vec2(c.xy-uRef.xy)+.5)*CS+(vec2(fract(a.x*37.),fract(a.y*41.))-.5)*vec2(.05,.03); m.cheer=0.; m.top=H+.05;
  m.h1=pcg3(m.h+uvec3(3u,7u,13u)); vec3 a1=u3(m.h1); float az=radians(145.+30.*(a1.x+a1.y-1.)); m.ax=vec2(sin(az),cos(az));
}
void manFull(ivec3 c,inout Man m){
  m.cheer=cheerAt(c);
  vec3 a=u3(m.h1),b=u3(pcg3(m.h1+uvec3(17u,19u,23u))); float ph=a.x*6.283;
  float tw=uTime+ph; m.lean=vec2(sin(tw*1.3+ph*3.)*.011,sin(tw*.9+ph*5.)*.007);
  float yaw=(b.x-.5)*.75+.10*sin(tw*.45+ph*2.),tilt=(b.y-.5)*.22+.03*sin(tw*.7+ph); m.hr=vec4(cos(yaw),sin(yaw),cos(tilt),sin(tilt));
  m.hv=int(a.z*16.); m.bv=int(b.z*8.); if(m.kid>.5&&(m.hv==8||m.hv==12)) m.hv=14; if(m.bv==2&&(m.hv==0||m.hv==1||m.hv==8)) m.hv=3; if(c.z==799&&(c.x<2864||c.y>17)&&fract(b.z*19.)<.46) m.hv=fract(b.z*7.)<.45?11:12; if(m.hv==11) m.bv=1;
  // arms: elbow and hand for a set of poses, x outwards
  vec3 e=vec3(.200,-.012,.930),w=vec3(.204,.045,.745); vec3 eL=e,hL=w,eR=e,hR=w; float r=fract(a.z*16.+b.x),s=sin(uTime*9.+ph*4.);
  if(r<.045){ eR=vec3(.205,.045,1.135); hR=vec3(.200+.045*s,.075,1.375); m.top=max(m.top,(hR.z+.06)*m.sb+.02); }           // waves to us
  else if(r<.075){ eL=eR=vec3(.205,.02,1.275); hL=vec3(.165+.02*s,.04,1.47); hR=vec3(.165-.02*s,.04,1.47); m.top=max(m.top,1.55*m.sb); }  // both arms up
  else if(r<.17){ eL=eR=vec3(.205,-.02,.93); hL=vec3(.060,.155,.875); hR=vec3(.060,.150,.845); }                             // hands on the belly
  else if(r<.23){ eR=eL=vec3(.195,.07,.955); hL=hR=vec3(.045,.215,1.10); }                                                  // takes a picture of us
  else if(r<.31){ eR=vec3(.225,-.03,.935); hR=vec3(.150,.065,.805); }                                                       // hand on the hip
  else if(r<.36){ eL=eR=vec3(.215,-.03,.945); hL=hR=vec3(.150,.070,.80); }
  if(m.cheer>0.){ vec3 u=vec3(.205,.02,1.270),v=vec3(.170+.03*s,.04,1.455); eL=mix(eL,u,m.cheer); eR=mix(eR,u,m.cheer); hL=mix(hL,v,m.cheer); hR=mix(hR,v,m.cheer); m.top=max(m.top,mix(m.top,1.54*m.sb,m.cheer)); }
  vec3 k=vec3(m.sx,1.,m.sb); m.eL=eL*k*vec3(-1,1,1); m.hL=hL*k*vec3(-1,1,1); m.eR=eR*k; m.hR=hR*k;
}
vec3 toMan(vec3 q,Man m){ vec2 a=m.ax; vec3 p=vec3(q.x*a.y-q.y*a.x,q.x*a.x+q.y*a.y,q.z); p.xy-=m.lean*(p.z*p.z*.5); return p; }
vec3 toHead(vec3 p,Man m){ vec3 q=p-vec3(0,.010,m.hz); q.xy=vec2(m.hr.x*q.x+m.hr.y*q.y,-m.hr.y*q.x+m.hr.x*q.y); q.xz=vec2(m.hr.z*q.x+m.hr.w*q.z,-m.hr.w*q.x+m.hr.z*q.z); return q/m.sh; }
vec2 armD(vec3 p,Man m){                                         // x: sleeve, y: hand (only the arm on our side)
  bool l=p.x<0.; vec3 s=vec3(l?-.142*m.sx:.142*m.sx,0.,1.135*m.sb),e=l?m.eL:m.eR,w=l?m.hL:m.hR; float k=m.kid>.5?.85:1.;
  return vec2(min(sCone(p,s,e,.052*k,.045*k),sCone(p,e,mix(e,w,.86),.045*k,.040*k)),length((p-w)*vec3(1.,1.,.85))-.044*k);
}
float manD(vec3 q,Man m,float lod){
  vec3 p=toMan(q,m); float d=bodyTex(vec3(p.x/m.sx,p.y/m.sx,p.z/m.sb),m.bv,lod)*min(m.sx,m.sb); d=min(d,headTex(toHead(p,m),m.hv,lod)*m.sh);
  vec2 a=armD(p,m); return min(smin(d,a.x,.018),a.y);
}
// Walks through one storey. any=true: is there anything at all (for shadows)
bool crowd(vec3 ro,vec3 rd,float tmax,bool any,float cone,int cells,inout Hit h){
  vec3 b0=-vec3(uRef)*vec3(CS,FH), b1=b0+vec3(1440.,1440.,1442.1); if(cone*max(ro.z-b1.z,length(max(b0.xy-ro.xy,ro.xy-b1.xy)))>.03) b1.z-=.36; vec3 iv=1./rd, x0=(b0-ro)*iv, x1=(b1-ro)*iv, mn=min(x0,x1), mx=max(x0,x1);
  float ta=max(max(mn.x,mn.y),max(mn.z,0.)), tb=min(min(mx.x,mx.y),min(mx.z,tmax)); if(ta>=tb) return false;
  vec3 o=ro+rd*ta; float base=ta; tb-=ta; bool enter=ta>0.;                                        // rebased: small numbers from here on
  vec3 fn=ta<=0.?-rd:(mn.x>mn.y&&mn.x>mn.z?vec3(-sign(rd.x),0,0):mn.y>mn.z?vec3(0,-sign(rd.y),0):vec3(0,0,1));
  float zr=(o.z+rd.z*1e-4)/FH; int kr=int(floor(zr+1e-6)); int kk=kr+uRef.z; float z0=float(kr)*FH;
  if(kk<=0){ h.t=base; h.id=7; h.n=fn; return true; }                                               // the base of the cube
  bool roof=kk>=800; if(kk>800){ kk=800; z0=float(800-uRef.z)*FH; }
  if(!roof&&o.z-z0>1.74){ h.t=base; h.id=2; h.n=fn; h.cell=ivec3(0,0,kk); return true; }              // edge of a slab
  float te=tb; int hitF=0; if(rd.z<0.){ float t=(z0-o.z)/rd.z; if(t<te){ te=t; hitF=1; } } else if(!roof){ float t=(z0+1.74-o.z)/rd.z; if(t<te){ te=t; hitF=2; } }
  float t=0.; ivec2 lo=-uRef.xy, hi=lo+NC.xy-1; ivec2 c=clamp(ivec2(floor((o.xy+rd.xy*1e-4)/CS)),lo,hi); ivec2 st=ivec2(rd.x>0.?1:-1,rd.y>0.?1:-1);
  vec2 td=CS/abs(rd.xy), tn=((vec2(c)+max(vec2(st),0.))*CS-o.xy)*iv.xy; float A0=dot(rd.xy,rd.xy); float lb=cone>.01?LB:0.; bool tight=cone>.01||cone*base>.008;                 // from afar an oval is enough: a cap may lose two centimetres of its peak
  int s=0, state=0;                                                                                  // 1: left the cube sideways, 2: came to the floor or the ceiling
  for(int g=0;g<40;g++){                                                                             // first every ray finds its next candidate, then all of them march together
    Man m; ivec3 id; float s0=0.,s1=0.; bool cand=false;
    for(;s<cells;){
      id=ivec3(c+uRef.xy,kk-1);
#ifdef HERO
      if(!(id.x==2879&&id.y==0&&id.z==799))
#endif
      { manQuick(id,m); vec2 q=o.xy-m.c; float R2=m.kid>.5?.0540:.0784; float A,B,C; if(tight){ vec2 qe=vec2(q.x*m.ax.y-q.y*m.ax.x,dot(q,m.ax)-.022)*vec2(1.,1.42), de=vec2(rd.x*m.ax.y-rd.y*m.ax.x,dot(rd.xy,m.ax))*vec2(1.,1.42); A=dot(de,de); B=dot(qe,de); C=dot(qe,qe)-R2; } else { A=A0; B=dot(q,rd.xy); C=dot(q,q)-R2; } float D=B*B-A*C;
        if(D>0.){ D=sqrt(D); s0=max((-B-D)/A,0.); s1=min((-B+D)/A,te); cand=s0<s1&&min(o.z+rd.z*s0,o.z+rd.z*s1)-z0<max(m.top,1.62); } }
      if(tn.x<tn.y){ t=tn.x; tn.x+=td.x; c.x+=st.x; } else { t=tn.y; tn.y+=td.y; c.y+=st.y; } s++;
      if(roof&&s==27&&rd.z<0.){ float z=o.z+rd.z*t-z0; if(z>1.74){ float tj=t+(z-1.73)/-rd.z; if(tj<te){ t=tj; c=ivec2(floor((o.xy+rd.xy*t)/CS)); tn=((vec2(c)+max(vec2(st),0.))*CS-o.xy)*iv.xy; } } }     // far away nobody's raised arm is missed
      if(t>te) state=2; else if(c.x<lo.x||c.y<lo.y||c.x>hi.x||c.y>hi.y) state=1;
      if(cand||state>0) break;
    }
    if(cand){
      manFull(id,m); float za=o.z+rd.z*s0-z0, zb=o.z+rd.z*s1-z0; if(za>m.top&&rd.z<0.) s0=max(s0,(m.top+z0-o.z)/rd.z); if(zb>m.top&&rd.z>0.) s1=min(s1,(m.top+z0-o.z)/rd.z);
      float u=s0; vec3 f=o-vec3(m.c,z0);
      if(s0<s1) for(int i=0;i<STEPS;i++){
        float e=clamp(cone*(base+u)*.6,.0007,.020); float lod=clamp(log2(e*230.)+lb,0.,LMAX); float d=manD(f+rd*u,m,lod); 
        if(d<e){ h.t=base+u; h.id=1; h.cell=id; return true; }
        u+=max(d*.93,e*.5); if(u>s1) break;
      }
    }
    if(state>0||s>=cells) break;
  }
  if(state==1) return false;
  if(t<=te&&roof&&o.z+rd.z*t-z0>.9){                                                                  // a ray that skims over a hundred heads: the sea of heads itself, met at the height of somebody's head, or passed over
    float lv=1.50+.20*u1(pcg1(floatBitsToUint(rd.x)^(floatBitsToUint(rd.y)*7919u))), tp=(z0+lv-o.z)/min(rd.z,-1e-6); if(o.z+rd.z*t-z0>lv){ if(tp>tb) return false; t=max(t,tp); c=clamp(ivec2(floor((o.xy+rd.xy*t)/CS)),lo,hi); }
    h.t=base+t; h.id=9; h.n=normalize(vec3(-rd.xy,.45)); h.cell=ivec3(c+uRef.xy,799); return true; }
  if(t<=te){ h.t=base+t; h.id=8; h.n=-rd; return true; }                                             // deep inside: only the dark between people
  if(hitF==0) return false;
  h.t=base+te; h.id=2; h.n=vec3(0,0,hitF==1?1.:-1.); h.cell=ivec3(0,0,kk); return true;
}
// ---- colours of a person
const vec3 LAY[6]=vec3[6](vec3(.025,.70,.62),vec3(.060,.315,1.),vec3(.335,.135,1.),vec3(1.,.67,.090),vec3(1.,.098,.100),vec3(1.,.305,.035));     // the six hex colours, linear; the cold ones are a little purer, because the evening sun warms them
// the same six from afar: the low sun turns teal to green, violet to pink and red to orange, so the far crowd leans the other way and reads as the colour of the brief
const vec3 LAYF[6]=vec3[6](vec3(.012,.62,.86),vec3(.040,.275,1.),vec3(.215,.112,1.),vec3(1.,.68,.085),vec3(1.,.080,.150),vec3(1.,.300,.030));
int layerOf(int k){ int f=799-k; return f<5?0:f<42?1:f<107?2:f<179?3:f<331?4:5; }
vec3 hueRot(vec3 c,float a){ const vec3 k=vec3(.57735); float s=sin(a),n=cos(a); return max(c*n+cross(k,c)*s+k*dot(k,c)*(1.-n),0.); }
vec3 skinTone(float r){ int i=int(r*7.); return i==0?vec3(.92,.66,.50):i==1?vec3(.86,.55,.36):i==2?vec3(.73,.40,.22):i==3?vec3(.55,.27,.13):i==4?vec3(.34,.145,.065):i==5?vec3(.175,.070,.034):vec3(.085,.033,.018); }
vec3 hairTone(float r){ return r<.34?vec3(.012,.009,.008):r<.55?vec3(.035,.017,.010):r<.70?vec3(.10,.043,.018):r<.76?vec3(.27,.065,.020):r<.86?vec3(.58,.33,.10):r<.91?vec3(.74,.55,.27):r<.96?vec3(.33,.32,.31):r<.99?vec3(.75,.74,.71):vec3(.75,.18,.42); }
struct Mat{ vec3 a; float gloss; vec3 e; float sss; };
float ell(vec2 p,vec2 r){ return length(p/r)-1.; }
// what a person wears; lay is the colour of his layer with his own hue and brightness
struct Wear{ vec3 lay,top,bot,skin,hair,shoe,a,b,c; };
// friends and fan clubs: the nearest of scattered points decides to which group a person belongs. x,y,z: three random numbers of the group
vec3 club(vec2 p,float size,uint salt){ vec2 g=floor(p/size),f=p/size-g; float best=9.; vec3 r=vec3(0); for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++){ vec2 q=vec2(i,j); vec3 u=u3(pcg3(uvec3(ivec3(ivec2(g+q)+40000,int(salt))))); vec2 d=q+u.xy-f; float l=dot(d,d)*(.55+.9*u.z); if(l<best){ best=l; r=u; } } return fract(r*vec3(17.3,29.7,41.1)); }
void wear(uvec3 hash,ivec3 cell,float cheer,float foot,out Wear w){
  uvec3 h2=pcg3(hash+uvec3(101u,103u,107u)); vec3 a=u3(h2),b=u3(pcg3(h2)),c=u3(pcg3(h2+uvec3(5u))); int L=layerOf(cell.z); w.a=a; w.b=b; w.c=c;
  float mean=smoothstep(.22,1.0,foot);                                     // people smaller than a pixel take the average look of their group: same picture, no static
  vec3 lay=hueRot(mix(LAY[L],LAYF[L],smoothstep(.08,.45,foot)),(a.x+a.y-1.)*.21*(L==3?.55:1.)*(1.-.9*mean)); lay*=mix(mix(.80,1.20,b.x),1.,.9*mean);
  // neighbours differ: friends who came together, sectors of three sizes, and every floor has a tone of its own. Nobody stands quite still
  float far=smoothstep(.08,.6,foot), str=smoothstep(.035,.20,foot); vec2 sz=cell.z==799?vec2(cell.xy)*CS:vec2(float(cell.x)*.5+float(cell.y)*.4,float(cell.z)*1.8); vec3 g=u3(pcg3(uvec3(uint(cell.x)/3u,uint(cell.y)/3u,uint(cell.z)+4177u)));
  lay*=mix(1.,mix(.70,1.30,g.x),(.30+.70*far)*(1.-smoothstep(.45,1.5,foot))); if(far>0.) lay=hueRot(lay,(g.y-.5)*.20*far*(1.-smoothstep(.45,1.5,foot))*(L==3?.5:1.));
  if(str>0.){ float kz=float(cell.z), jx=(fract(b.x*23.)-.5); vec3 s1,s2,s3; float t0=0.,t1,t2,t3, h=L==3?.45:L==4?.40:1.;
    if(cell.z==799){ vec2 q=sz+(vec2(jx,fract(b.z*13.)-.5))*1.6; s1=club(q,7.5,171u); s2=club(q+3.*(vn2(sz*.35)-.5),23.,277u); s3=club(q+9.*(vn2(sz*.11)-.5),74.,377u); }
    else { float k3=floor(kz/3.+.8*vn2(vec2(kz*.31,4.))),k11=floor(kz/11.+.9*vn2(vec2(kz*.09,9.))); s1=row(sz.x+jx*1.0,4.2,kz,171u); s2=row(sz.x+jx*2.0+4.*(vn2(vec2(sz.x*.21,kz))-.5),10.5,k3,277u); s3=row(sz.x+jx*3.+16.*(vn2(vec2(sz.x*.07,k3))-.5),37.,k11,377u);
      t0=.36*(u1(pcg1(uint(cell.z)+90001u))-.5)*(1.-smoothstep(.6,1.6,foot))+.15*(u1(pcg1(uint(k3)+70001u))-.5)*(1.-smoothstep(2.6,6.,foot))+.10*(u1(pcg1(uint(k11)+50001u))-.5); }
    t1=.44*(s1.x-.5)*(1.-smoothstep(.8,2.0,foot)); t2=.46*(s2.x-.5)*(1.-smoothstep(3.5,8.,foot)); t3=.36*(s3.x-.5); if(far>0.&&cell.z<799){ vec3 s4=row(sz.x+jx*4.+30.*(vn2(vec2(sz.x*.03,floor(kz/11.)))-.5),112.,floor(kz/34.+.8*vn2(vec2(kz*.05,sz.x*.004))),477u); t3+=.17*far*(s4.x-.5); lay=hueRot(lay,far*h*.13*(s4.y-.5)); }
    lay*=max(1.+str*(L==3?.78:1.)*(t0+t1+t2+t3),.35); lay=hueRot(lay,str*h*(.14*(s1.y-.5)*(1.-smoothstep(.8,2.0,foot))+.18*(s2.y-.5)+.12*(s3.y-.5))); lay*=1.+.10*far*sin(uTime*(1.7+3.4*s2.y)+6.283*s2.z); }
  float fine=1.-.85*smoothstep(.45,1.5,foot);
  if(fine>0.&&(cell.x<2866||cell.y>15||cell.z<795)){ vec2 sj=sz+(vec2(fract(b.x*23.),fract(b.z*13.))-.5)*vec2(2.2,2.6)*(1.-.45*mean); bool top=cell.z==799; float kz=float(cell.z); vec3 k=top?club(sj,8.5,71u):row(sj.x,6.5,floor(kz/2.+.7*vn2(vec2(kz*.37,sz.x*.02))),71u),k2=top?club(sj,2.9,977u):row(sj.x,2.6,kz,977u); bool big=k.x<.24; float v=big?k.y:k2.x<.60?k2.y:1.;
    if(v<.92){ float pm=big?.80:.72; vec3 cl; if(v<.30) cl=mix(lay,vec3(lum(lay)*.9+.16),.24)*1.50; else if(v<.60) cl=lay*(L==3?.66:.54); else cl=pow(lay,vec3(1.15))*1.38; if(v>.80||v<.10) cl*=1.+.36*sin(uTime*7.5+sz.x*.9+sz.y*.6+6.283*k2.z);
      lay=mix(lay,cl,mix(step(fract(b.y*31.),pm),pm,mean)*fine); } }                                                                                   // light, dark and vivid groups; some of them wave flags
  w.lay=lay; w.top=a.z<.055?vec3(.80,.79,.76):a.z<.10?vec3(.030,.032,.040):lay; vec3 pale=mix(vec3(lum(lay)),lay,.55)*.9+.10; if(a.z>.88) w.top=pale;
  w.bot=b.y<.52?lay*mix(.32,.62,b.z):b.y<.72?vec3(.035,.055,.11)*mix(.7,1.6,b.z):b.y<.86?lay*.95:b.y<.94?vec3(.50,.42,.32):vec3(.05,.05,.055);
  w.skin=skinTone(c.x); w.hair=hairTone(c.x>.57&&c.y>.55&&c.y<.96?c.y*.45:c.y); w.shoe=c.z<.4?vec3(.70,.70,.68):c.z<.7?vec3(.03,.03,.035):c.z<.85?lay*.8:vec3(.20,.09,.045);
  if(mean>0.){ float q=.92*mean; w.top=mix(w.top,.055*vec3(.80,.79,.76)+.045*vec3(.03)+.12*pale+.78*lay,q); w.bot=mix(w.bot,lay*.378+vec3(.051,.049,.054),q); w.skin=mix(w.skin,vec3(.523,.308,.187),q); w.hair=mix(w.hair,vec3(.171,.117,.066),q); w.shoe=mix(w.shoe,vec3(.319,.307,.299)+lay*.12,q); }
  if(cheer>0.){ vec3 lit=mix(lay,vec3(lum(lay)*1.2+.28),mix(.34,.18,smoothstep(.12,.8,foot))); float near=.38+mix(.42,.62,smoothstep(.7,1.6,foot))*smoothstep(.12,.55,foot); w.top=mix(w.top,min(lit*1.7,vec3(.95)),.8*cheer*near); w.bot=mix(w.bot,min(lit*1.2,vec3(.95)),.6*cheer*near); w.lay=mix(lay,min(lit*1.62,vec3(.95)),cheer*near); }     // a wave of arms is also a wave of light
}
float purity(float foot,int k){ int L=layerOf(k); return (L==0?.82:L==1?.88:L==2?.82:L==3?.52:L==4?.62:.48)*smoothstep(.04,.62,foot); }                                                    // from afar the colour of the clothes wins over hair and skin
vec3 folk(ivec3 cell,float foot){                                                                          // the mean colour of a whole person: guides the denoiser, never replaces the figure
  cell=clamp(cell,ivec3(0),NC-1); Wear w; wear(pcg3(uvec3(cell)+uvec3(11u,57u,131u)),cell,cheerAt(cell),foot,w); return min(mix(w.top*.42+w.bot*.27+w.skin*.17+w.hair*.10+w.shoe*.04,w.lay*1.02,purity(foot,cell.z)),vec3(.94)); }
void crowdMat(vec3 pos,Hit h,float foot,out vec3 n,out Mat M){
  Man m; manQuick(h.cell,m); manFull(h.cell,m); vec3 q=pos-vec3(m.c,float(h.cell.z+1-uRef.z)*FH); float e=clamp(foot*.6,.0022,.02), lod=clamp(log2(foot*220.),0.,LMAX);
  const vec2 k=vec2(1,-1); n=normalize(k.xyy*manD(q+k.xyy*e,m,lod)+k.yyx*manD(q+k.yyx*e,m,lod)+k.yxy*manD(q+k.yxy*e,m,lod)+k.xxx*manD(q+k.xxx*e,m,lod));
  Wear w; wear(m.h,h.cell,m.cheer,foot,w); vec3 a=w.a,b=w.b,c=w.c,lay=w.lay,top=w.top,bot=w.bot,skin=w.skin,hair=w.hair,shoe=w.shoe;
  vec3 p=toMan(q,m), hp=toHead(p,m); vec2 ar=armD(p,m); vec3 bp=vec3(p.xy/m.sx,p.z/m.sb);
  float dh=headTex(hp,m.hv,0.)*m.sh, db=bodyTex(bp,m.bv,0.)*min(m.sx,m.sb); M.gloss=.35; M.e=vec3(0); M.sss=0.;
  if(ar.y<min(min(ar.x,dh),db)){ M.a=skin; M.sss=1.; }
  else if(ar.x<min(dh,db)){ bool bare=(m.bv==0||m.bv==4||m.bv==7)&&length(p-vec3(sign(p.x)*.142*m.sx,0.,1.135*m.sb))>.115; M.a=bare?skin:top; M.sss=bare?1.:0.; }
  else if(db<dh){ vec4 t=bodyTex4(bp,m.bv); M.a=t.y>0.?top:t.z>0.?skin:t.w>0.?shoe:bot; if(m.bv==6&&t.y<=0.&&bp.z>.80) M.a=vec3(.78); if(m.bv==7&&t.y<=0.) M.a=bot;
    if(foot<.02&&t.y>0.&&b.z>.72&&m.bv<2){ M.a=mix(M.a,vec3(.82),smoothstep(-.1,.1,sin(bp.z*78.))*.85); }                                                              // striped shirts
    if(foot<.02&&m.bv==0&&b.z<.16&&bp.y>0.&&length((bp.xz-vec2(0,.96))*vec2(1.,1.))<.052) M.a=vec3(.85,.80,.7); }
  else { vec4 t=headTex4(hp,m.hv); vec3 hat=a.y<.35?vec3(.75,.74,.71):a.y<.5?vec3(.04,.045,.06):lay*mix(.6,1.15,a.x); if(m.hv==11) hat=top; if(m.hv==12) hat=mix(lay,vec3(lum(lay))*1.2+.08,.25)*mix(.7,1.2,a.x);
    if(t.y>0.){ M.a=t.z>0.?hat:hair; M.gloss=t.z>0.?.55:.30; }
    else { M.a=skin; M.sss=1.;
      if(hp.y>.03&&foot<.035){                                                                        // the painted face: eyes, brows, smile, cheeks
        float bl=fract(uTime*mix(.18,.33,b.x)+c.z*7.); float shut=smoothstep(.0,.012,bl)*smoothstep(.045,.030,bl); vec2 f=vec2(abs(hp.x),hp.z);
        M.a=mix(M.a,M.a*vec3(1.12,.62,.55),.55*exp(-dot(f-vec2(.096,-.058),f-vec2(.096,-.058))/(.021*.021)));
        vec2 eR=vec2(.0175,mix(.0255,.0030,shut)); vec2 ec=vec2(.060,-.004-.012*shut); float ed=ell(f-ec,eR);
        if(ed<0.){ M.a=vec3(.010,.008,.008); M.gloss=.08; M.sss=0.; vec2 g=vec2(hp.x-sign(hp.x)*ec.x,hp.z-ec.y); if(shut<.5&&(length(g-vec2(.0055,.0095))<.0062||length(g-vec2(-.0055,-.0085))<.0030)) M.e=vec3(.85); }
        float bw=abs(f.y-(.043+.006*a.x-1.6*(f.x-.060)*(f.x-.060)*4.))-.0042; if(bw<0.&&abs(f.x-.060)<.022) { M.a=hair*.8; }
        float mo=b.y; if(mo<.45){ float dm=max(ell(vec2(hp.x,hp.z+.071),vec2(.036,.026)),hp.z+.071); if(dm<0.) { M.a=hp.z>-.079?vec3(.85):vec3(.20,.018,.022); M.sss=0.; } }     // open smile
        else { float w=.032+.010*a.y; float r2=length(vec2(hp.x,hp.z+.030)); if(abs(r2-.048)<.0036&&hp.z<-.030-.048*.55&&abs(hp.x)<w) { M.a=mix(skin*.30,vec3(.20,.02,.02),.5); M.sss=0.; } }
        if(c.z>.86&&m.kid<.5){ float g=abs(length((hp.xz-vec2(sign(hp.x)*.060,-.004))*vec2(1.,1.05))-.0365)-.0035; if(min(g,max(abs(hp.z-.004)-.0035,abs(hp.x)-.026))<0.){ M.a=vec3(.02); M.sss=0.; M.gloss=.2; } }                                                    // glasses
      } } }
  M.a=min(mix(M.a,lay*1.02,purity(foot,h.cell.z)),vec3(.94));
  // in the evening everybody lights a lamp
  if(uDusk>0.){ vec3 lp=vec3(0.,.20,.98*m.sb); float dl=length(p-lp), k=.35+.65*fract(a.x*61.); M.e+=uDusk*(M.a*mix(vec3(1.,.62,.26),vec3(1.),.15)*(.55+.05/(dl*dl+.03))*k+vec3(1.,.60,.24)*.35*k)*1.25; }
}
