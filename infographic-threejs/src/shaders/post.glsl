// Develops the picture: bloom, white balance, film curve, grain. uCurve: 0 ACES-like, 1 AgX-like, 2 our own
#include common
uniform sampler2D tA,tB1,tB2,tB3,tB4,tB5,tB6; uniform float uExp,uBloom,uFrame,uSat,uCurve,uVig,uGrain,uToe; uniform vec2 uRes; uniform vec3 uWB; out vec4 o;
vec3 aces(vec3 v){ v=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*v; v=(v*(v+.0245786)-.000090537)/(v*(.983729*v+.4329510)+.238081); return sat(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*v); }
vec3 agx(vec3 c){ const mat3 A=mat3(.6274,.0691,.0164,.3293,.9195,.0880,.0433,.0113,.8956),I=mat3(.856627153315983,.137318972929847,.11189821299995,.0951212405381588,.761241990602591,.0767994186031903,.0482516061458583,.101439036467562,.811302368396859),O=mat3(1.1271005818144368,-.1413297634984383,-.14132976349843826,-.11060664309660323,1.157823702216272,-.11060664309660294,-.016493938717834573,-.016493938717834257,1.2519364065950405),Z=mat3(1.6605,-.1246,-.0182,-.5876,1.1329,-.1006,-.0728,-.0083,1.1187);
  c=I*(A*c); c=clamp((log2(max(c,1e-10))+12.47393)/(4.026069+12.47393),0.,1.); vec3 x=c,x2=x*x,x4=x2*x2; c=15.5*x4*x2-40.14*x4*x+31.96*x4-6.868*x2*x+.4298*x2+.1191*x-.00232; float l=dot(c,vec3(.2126,.7152,.0722)); c=pow(max(c,0.),vec3(1.12)); c=l+(c-l)*1.25; c=O*c; c=pow(max(c,0.),vec3(2.2)); return sat(Z*c); }
// our own: soft toe, straight middle, long shoulder; bright colours walk to white slowly
float crv(float x){ const float P=1.,a=1.,m=.22,l=.4,c=1.22,b=0.; float l0=((P-m)*l)/a,S0=m+l0,S1=m+a*l0,C2=(a*P)/(P-S1),CP=-C2/P; float w0=1.-smoothstep(0.,m,x),w2=step(m+l0,x),w1=1.-w0-w2; float T=m*pow(max(x,0.)/m,c)+b,S=P-(P-S1)*exp(CP*(x-S0)),L=m+a*(x-m); return T*w0+L*w1+S*w2; }
vec3 own(vec3 c){ float m=max(c.r,max(c.g,c.b)); vec3 k=mix(c,vec3(m),.0); const mat3 IN=mat3(.88,.05,.04,.08,.90,.07,.04,.05,.89); const mat3 OUT=mat3(1.1433,-.0598,-.0470,-.0982,1.1176,-.0834,-.0451,-.0578,1.1304); c=IN*max(k,0.); c=vec3(crv(c.r),crv(c.g),crv(c.b)); return sat(OUT*c); }
void main(){ vec2 u=gl_FragCoord.xy/uRes; vec4 a=texelFetch(tA,ivec2(gl_FragCoord.xy),0); vec3 c=a.rgb; 
  vec3 b=texture(tB1,u).rgb*.20+texture(tB2,u).rgb*.20+texture(tB3,u).rgb*.19+texture(tB4,u).rgb*.17+texture(tB5,u).rgb*.14+texture(tB6,u).rgb*.10; c=mix(c,b,uBloom);
  c*=uExp*uWB; vec2 v=(u-.5)*vec2(uRes.x/uRes.y,1.); c*=1.-uVig*smoothstep(.35,1.25,length(v));
  float l=lum(c); c=max(l+(c-l)*uSat,0.); c=uCurve<.5?aces(c*1.6):uCurve<1.5?agx(c):own(c);
  c=mix(c*12.92,1.055*pow(max(c,0.),vec3(1./2.4))-.055,step(.0031308,c));
  uvec3 h=pcg3(uvec3(uvec2(gl_FragCoord.xy),uint(uFrame)+77u)); vec3 n=u3(h),n2=u3(pcg3(h)); vec3 g=n+n2-1.; c+=(vec3(g.x)*.75+g*.25)*uGrain*(.35+.65*(1.-abs(2.*lum(c)-1.)))+g/255.;   // grain, and it also hides the 8-bit steps
  o=vec4(sat(c),1.); }
