// ---- the face of the Earth: coast from the land mask, everything else is noise and latitude
uniform sampler2D tLand,tWeather; uniform mat3 uENU;             // columns: east, north, up of the cube in Earth coordinates
uniform vec3 uMoon,uMoonE; uniform float uSpace;                 // moonlight; 0 near the ground, 1 out in space
vec2 landUV(vec3 X){ return vec2(atan(X.y,X.x)/(2.*PI)+.5,.5-asin(clamp(X.z,-1.,1.))/PI); }
float landCubic(vec2 uv,float lod){                              // smooth coast between the 5 km pixels
  vec2 s=vec2(8192.,4096.); if(lod>.8) return textureLod(tLand,uv,lod).r; vec2 p=uv*s-.5,f=fract(p); p-=f; vec2 w0=(1.-f)*(1.-f)*(1.-f)/6.,w1=(4.-6.*f*f+3.*f*f*f)/6.,w3=f*f*f/6.,w2=1.-w0-w1-w3;
  vec2 g0=w0+w1,g1=w2+w3,h0=(p-1.+w1/g0+.5)/s,h1=(p+1.+w3/g1+.5)/s; return g0.y*(g0.x*textureLod(tLand,h0,0.).r+g1.x*textureLod(tLand,vec2(h1.x,h0.y),0.).r)+g1.y*(g0.x*textureLod(tLand,vec2(h0.x,h1.y),0.).r+g1.x*textureLod(tLand,h1,0.).r); }
float fb3(vec3 p,int n){ float a=.5,s=0.; for(int i=0;i<n;i++){ s+=a*vn(p); p=p*2.03+vec3(11.7,5.3,8.1); a*=.5; } return s; }
float ridge(vec3 p,int n){ float a=.5,s=0.; for(int i=0;i<n;i++){ float v=1.-abs(2.*vn(p)-1.); s+=a*v*v; p=p*2.07+vec3(3.7,9.1,4.4); a*=.52; } return s; }
float blob(vec2 ll,vec2 c,vec2 r){ vec2 d=(ll-c)/r; return exp(-dot(d,d)); }
float mounts(vec2 ll){ return .9*blob(ll,vec2(56.55,25.2),vec2(.42,1.25))+.9*blob(ll,vec2(57.8,23.35),vec2(1.3,.42))+.8*blob(ll,vec2(52.5,30.),vec2(4.6,2.2))+.7*blob(ll,vec2(57.5,28.),vec2(4.,1.3))+.8*blob(ll,vec2(47.,34.5),vec2(3.,2.))+.9*blob(ll,vec2(43.,38.),vec2(6.,2.))+.8*blob(ll,vec2(66.,31.),vec2(4.,4.))+1.4*blob(ll,vec2(80.,33.),vec2(12.,4.))+blob(ll,vec2(72.,38.),vec2(6.,3.))+.7*blob(ll,vec2(44.,15.),vec2(1.6,3.))+.7*blob(ll,vec2(38.5,9.5),vec2(3.,4.))+.6*blob(ll,vec2(10.,46.5),vec2(6.,1.5))+.6*blob(ll,vec2(98.,30.),vec2(6.,6.))+.5*blob(ll,vec2(36.,0.),vec2(3.,5.))+.5*blob(ll,vec2(29.,-29.),vec2(2.5,3.)); }
// X: unit vector in Earth coordinates, px: size of a pixel on the ground, metres. land 0..1, relief as a height in metres
void earthLook(vec3 X,float px,out vec3 alb,out float land,out float relief){
  float lod=clamp(log2(px/4900.),0.,9.); vec3 Y=X; if(px<2e4){ vec3 q=X*2400.; vec3 w=(vec3(vn(q),vn(q+17.),vn(q+31.))-.5)*1.5+(vec3(vn(q*5.),vn(q*5.+7.),vn(q*5.+3.))-.5)*.55; Y=normalize(X+w*(1./6371.)*2.6*(1.-smoothstep(4e3,2e4,px))); }
  vec2 uv=landUV(Y); float m=landCubic(uv,lod); land=smoothstep(.5-.06-.44*sat(px/9e3),.5+.06+.44*sat(px/9e3),m); float shelf=textureLod(tLand,uv,3.).r*.6+textureLod(tLand,uv,4.5).r*.4;
  vec2 ll=vec2(uv.x*360.-180.,90.-uv.y*180.); float la=abs(ll.y), n1=fb3(X*38.,4), n2=fb3(X*260.+5.,px<3e3?5:3), mt=sat(mounts(ll)*1.2)*smoothstep(.2,.6,n1+.25);
  relief=land*(mt*3400.*ridge(X*190.,px<3e3?6:4)+140.*fb3(X*900.,3));
  float wet=smoothstep(.36,.62,n1+.45*(exp(-pow(la/11.,2.))-.5)+.5*(smoothstep(34.,48.,la)-.4)+.55*blob(ll,vec2(80.,20.),vec2(9.,9.))+.5*blob(ll,vec2(104.,20.),vec2(16.,14.))-.5*blob(ll,vec2(45.,24.),vec2(22.,10.))-.5*blob(ll,vec2(5.,23.),vec2(30.,8.))-.35*blob(ll,vec2(62.,38.),vec2(14.,8.)));
  vec3 sand=mix(vec3(.47,.36,.245),vec3(.52,.335,.19),smoothstep(.35,.65,n2+.5*blob(ll,vec2(52.,20.5),vec2(5.,2.5)))); sand=mix(sand,vec3(.54,.46,.36),.5*smoothstep(.5,.75,fb3(X*120.+9.,3)));
  vec3 rock=mix(vec3(.17,.125,.095),vec3(.29,.215,.155),n2); vec3 green=mix(vec3(.055,.080,.028),vec3(.13,.13,.055),n2); vec3 L=mix(sand,green,wet); L=mix(L,rock,mt*.85*(1.-wet*.5)); L=mix(L,vec3(.75,.78,.82),smoothstep(62.,72.,la+6.*(n1-.5)));
  vec3 sea=mix(vec3(.0035,.011,.026),vec3(.014,.078,.100),smoothstep(.16,.62,shelf)*.9*(1.-smoothstep(35.,50.,la))); alb=mix(sea,L,land); }
// ---- stars: at most one in every little square of six faces of a box
vec3 stars(vec3 d,float px){
  vec3 a=abs(d); vec2 u; float f; if(a.x>=a.y&&a.x>=a.z){ u=d.yz/a.x; f=d.x>0.?0.:1.; } else if(a.y>=a.z){ u=d.xz/a.y; f=d.y>0.?2.:3.; } else { u=d.xy/a.z; f=d.z>0.?4.:5.; }
  vec3 s=vec3(0); for(int k=0;k<2;k++){ float N=k==0?46.:150.; vec2 g=u*N; vec2 c=floor(g); vec3 h=u3(pcg3(uvec3(ivec3(vec3(c,f+float(k)*10.))+4096))); vec3 h2=u3(pcg3(uvec3(ivec3(vec3(c,f+float(k)*10.+50.))+4096))); vec2 p=c+.15+.7*h.xy; float r=length(g-p)/N/(1.+dot(u,u))/px; float m=pow(h.z,k==0?11.:14.); float w=.60+.34*m; vec3 t=mix(vec3(1.,.80,.60),vec3(.68,.80,1.),h2.x); s+=t*exp(-r*r/(w*w))*(k==0?m*6.+.05*step(.72,h2.y):m*.9+.030*step(.86,h2.y)*h2.z*2.); }
  vec3 mw=normalize(vec3(.42,.55,-.72)); float b=dot(d,mw); float band=exp(-b*b*22.); vec3 q=d*5.; float n=fb3(q+3.,5), dk=fb3(q*2.3+9.,5); s+=band*(vec3(.030,.033,.046)*smoothstep(.25,.75,n)*1.6*(1.-.85*smoothstep(.42,.62,dk)*exp(-b*b*90.))); return s; }
