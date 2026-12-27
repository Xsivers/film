// The body workshop: 16 heads and 8 bodies of the toy people, baked once into 3D distance fields (one slice per draw).
// Head space: metres of an adult 1.62 m tall, origin in the middle of the head, face looks along +y, z up.
// out: x distance, y >0 not skin, z >0 hat (else hair), w free detail
#include common
#include sdf
uniform int uWhat, uVar; uniform float uSlice; uniform vec3 uLo, uHi, uDim; out vec4 o;

float skull(vec3 p){ float d=sEll(p-vec3(0,-.004,.022),vec3(.160,.157,.152)); d=smin(d,sEll(p-vec3(0,.012,-.068),vec3(.140,.128,.106)),.07); return d; }
float window(vec3 p,float hw,float top,float y0,float k){ float d=smax(abs(p.x)-hw,p.z-top,k); return smax(d,y0-p.y,k); }   // the part of a hair shell that is cut away in front of the face
vec4 head(vec3 p,int v){
  float sk=skull(p), skin=sk; vec3 q=vec3(abs(p.x),p.yz);
  skin=smin(skin,sEll(q-vec3(.158,-.010,-.022),vec3(.022,.030,.038)),.012);                                  // ears
  skin=smin(skin,sEll(p-vec3(0,.146,-.040),vec3(.019,.022,.017)),.014);                                      // nose
  skin=min(skin,sCap(p,vec3(0,-.012,-.13),vec3(0,-.012,-.25),.062));                                         // neck
  float hair=1e3, hat=1e3; float a=atan(p.x,p.y), g=.0028*sin(a*19.+p.z*34.)+.002*sin(a*31.-p.z*52.);        // strands
  float line=dot(p.yz-vec2(.140,.092),vec2(.722,-.692)), nape=-(p.z+.105);                                   // short hair: hairline from forehead to ears, end at the nape
  float bump=.012*(sin(p.x*62.)*sin(p.y*58.+1.)*sin(p.z*60.+2.)+.6*sin(p.x*95.+2.)*sin(p.y*101.)*sin(p.z*90.));
  if(v==0){ hair=smax(sk-.024-g,max(line,nape),.02); }                                                       // short crop
  if(v==1){ hair=smax(sk-.026-g,max(line,nape),.02); hair=smin(hair,sEll(p-vec3(-.035,.085,.150),vec3(.125,.085,.045))+g,.05); }                 // quiff to the side
  if(v==2){ float s=min(sk-.027,sEll(p-vec3(0,-.045,-.105),vec3(.178,.118,.195)))-g; hair=smax(s,-window(p,.118,.062,.012,.035),.02); }        // long straight
  if(v==3){ float s=min(sk-.030,sEll(p-vec3(0,-.02,-.055),vec3(.182,.150,.130)))-g; s=smax(s,-(p.z+.150),.03); hair=smax(s,-window(p,.120,.038,.02,.03),.02); } // bob with a fringe
  if(v==4){ hair=smax(sk-.020-g,max(line+.004,nape),.02); hair=smin(hair,length(p-vec3(0,-.050,.196))-.062-g,.02); }                           // bun on top
  if(v==5){ hair=smax(sk-.021-g,max(line,nape),.02); hair=smin(hair,sCone(p,vec3(0,-.165,.06),vec3(0,-.215,-.13),.052,.024)-g,.03); }           // ponytail
  if(v==6){ float s=length(p-vec3(0,-.018,.040))-.200+bump*.8; s=smax(s,-(p.z+.09),.05); hair=smax(s,-window(p,.120,.070,.02,.05),.03); }       // big afro
  if(v==7){ hair=smax(sk-.032+bump*1.1,max(line+.006,nape),.025); }                                          // curls
  if(v==8){ hair=smax(sk-.009,max(p.z-(-.058+.050*smoothstep(.03,.13,abs(p.x))),-(p.y+.01)),.012); hair=smax(hair,-(sEll(p-vec3(0,.150,-.076),vec3(.050,.06,.020))),.01); } // bald, short beard
  if(v==9){ hair=smax(sk-.020-g,max(line,nape),.02); hair=smax(hair,p.z-.06,.01);                            // baseball cap
    hat=smax(sk-.032,-(p.z-.052),.012); float vis=sEll(vec3(p.x,p.y-.150,p.z-.058+.35*(p.y-.15)*(p.y-.15)+1.1*p.x*p.x),vec3(.112,.108,.013)); hat=smin(hat,vis,.012); hat=min(hat,sEll(p-vec3(0,-.004,.206),vec3(.014,.014,.008))); }
  if(v==10){ hair=smax(sk-.020-g,max(line,nape),.02); hair=smax(hair,p.z-.05,.01);                           // knitted hat with a pompom
    hat=smax(sk-.034-.003*sin(a*34.),-(p.z-.070),.015); hat=smin(hat,smax(abs(sk-.030)-.014-.0025*sin(a*34.),abs(p.z-.070)-.026,.015),.008); hat=min(hat,length(p-vec3(0,-.01,.232))-.036-bump*.5); }
  if(v==11){ hat=smax(abs(sEll(p-vec3(0,-.016,-.002),vec3(.186,.186,.198))-.001)-.012,-window(p,.128,.100,.0,.09),.016); hat=min(hat,sEll(p-vec3(0,-.03,-.185),vec3(.150,.115,.055)));       // hood
    hair=smax(sk-.018-g,max(line-.02,nape),.02); }
  if(v==12){ float s=min(sk-.021,sEll(p-vec3(0,-.012,-.150),vec3(.150,.122,.115))); float w=sEll(p-vec3(0,.16,-.012),vec3(.116,.15,.128)); hat=smax(s,-w,.02); hat-=.003*sin(p.z*60.+p.x*25.+a*3.); }  // headscarf
  if(v==13){ hair=smax(sk-.019-g,max(line,nape),.02); hair=smax(hair,p.z-.05,.01);                            // bucket hat
    float r=length(p.xy); hat=smax(sEll(p-vec3(0,-.004,.060),vec3(.178,.176,.135)),-(p.z-.060),.02); float b=abs(p.z-.066+.55*(r-.165))-.007; hat=smin(hat,smax(b,max(r-.212,.12-r),.008),.02); }
  if(v==14){ hair=smax(sk-.021-g,max(line+.004,nape),.02); hair=smin(hair,length(q-vec3(.150,-.045,.115))-.062-g,.015); }                       // two buns
  if(v==15){ hair=smax(sk-.018-g,max(line,nape),.02); for(int i=0;i<7;i++){ float t=float(i)/6.; vec3 c=vec3((h21(vec2(i,3))-.5)*.05,mix(.125,-.10,t),.135+.040*sin(t*3.1)); hair=smin(hair,sCone(p,c,c+vec3((h21(vec2(i,9))-.5)*.06,.035-.05*t,.052),.040,.008),.022); } hair=smin(hair,sCone(q,vec3(.08,.06,.13),vec3(.125,.075,.175),.04,.008),.02); } // tousled
  float nh=min(hair,hat); return vec4(min(skin,nh),skin-nh,hair-hat,0.);
}
// Body space: feet at 0, neck goes into the head at 1.25. out: x distance, y >0 top garment, z >0 skin, w >0 shoes (else trousers or skirt)
vec4 body(vec3 p,int v){
  vec3 q=vec3(abs(p.x),p.yz); float z=p.z;
  float shoe=sEll(q-vec3(.080,.034,.032),vec3(.062,.108,.058)); shoe=smin(shoe,sCap(q,vec3(.078,-.012,.05),vec3(.077,-.008,.11),.058),.03); shoe=smax(shoe,-z,.012);
  float leg=sCone(q,vec3(.078,-.006,.12),vec3(.072,0,.60),.060,.078), hips=sEll(p-vec3(0,0,.62),vec3(.158,.120,.12));
  float bot=smin(leg,hips,.05), top=1e3, skin=sCap(p,vec3(0,-.012,1.16),vec3(0,-.012,1.30),.060); float a=atan(p.x,p.y);
  vec3 e=vec3(p.x*.86,p.y*1.18,z);                                                                            // everybody is wider than deep
  float tor=sCone(e,vec3(0,0,1.090),vec3(0,.012,.70),.112,.136); tor=smin(tor,sEll(q-vec3(.115,0,1.140),vec3(.062,.070,.055)),.06);              // chest, belly, shoulders
  if(v==0){ top=smax(tor-.004,-(z-.60),.015); }                                                               // T-shirt
  if(v==1){ top=smax(tor-.018-.004*sin(a*5.+z*9.)*smoothstep(1.,.6,z),-(z-.575),.02); top=smin(top,smax(sEll(p-vec3(0,.10,.76),vec3(.105,.062,.075)),0.-(p.y),.01),.012);
    top=smin(top,sTor(p-vec3(0,-.02,1.215),.088,.034),.03); }                                                 // hoodie: pocket, hood on the shoulders
  if(v==2){ float r=mix(.215,.122,smoothstep(.34,.92,z)); float sk=(length(e.xy)-r-.012*sin(a*9.)*smoothstep(.85,.35,z))*.85; sk=smax(sk,max(-(z-.33),z-.96),.02); top=smin(tor-.002,sk,.05); bot=1e3; skin=min(skin,smin(leg-.0,hips,.05)+.012); }   // dress
  if(v==3){ float r=mix(.192,.125,smoothstep(.10,1.05,z)); float sk=(length(e.xy)-r-.009*sin(a*7.+z*3.)*smoothstep(1.,.15,z))*.88; sk=smax(sk,max(-(z-.085),z-1.10),.03); top=smin(tor-.004,sk,.06); }                 // long coat or robe
  if(v==4){ top=smax(tor-.006,-(z-.585),.015); bot=smax(bot-.012,-(z-.34),.012); skin=min(skin,leg+.010); }   // T-shirt and shorts
  if(v==5){ float f=abs(sin(z*46.)); top=smax(tor-.016-.020*sqrt(f),-(z-.60),.02); top=smin(top,sTor(p-vec3(0,-.012,1.215),.070,.032),.02); }   // puffer jacket
  if(v==6){ top=smax(tor-.010,-(z-.52),.012); float lap=smax(abs(p.x)-.040*smoothstep(.86,1.17,z)-.004,.0-p.y,.004); skin=min(skin,1e3); bot=min(bot,smax(tor-.004,max(lap,.80-z),.004)); top=smax(top,-smax(lap,.84-z,.004),.006); }   // open jacket, the shirt shows
  if(v==7){ top=smax(tor-.003,-(z-.60),.02); float bib=smax(tor-.013,max(max(abs(p.x)-.088,z-1.03),-p.y),.012); float st=smax(tor-.011,max(abs(q.x-.074)-.017,-(z-.9)),.008); bot=min(min(bot,smax(tor-.012,z-.80,.01)),min(bib,st)); }            // dungarees
  float d=min(min(top,bot),min(skin,shoe)); return vec4(d,min(min(bot,shoe),skin)-top,min(bot,shoe)-skin,bot-shoe);
}
void main(){
  vec3 t=vec3(gl_FragCoord.xy,uSlice+.5)/uDim;                                                                // texture axes: x = side, y = up, slice = depth
  vec3 p=mix(uLo,uHi,vec3(t.x,t.z,t.y)); o=uWhat==0?head(p,uVar):body(p,uVar);
}
