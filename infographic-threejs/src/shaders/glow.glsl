// The dot, its burst, and the glare of the sun inside the lens
#include common
uniform vec2 uRes; uniform float uPx,uBurst,uFr; uniform vec4 uDot,uSunP; uniform vec3 uDotC,uSunC,uLimb; uniform float uDawn,uGhost,uPool; out vec4 o;
float ghost(vec2 p,vec2 c,float r,float e){ float d=length(p-c)/r; return smoothstep(1.,1.-e,d)*(.55+.45*smoothstep(.2,1.,d)); }
void main(){ vec2 p=gl_FragCoord.xy; vec3 c=vec3(0);
  if(uDot.z>0.){ vec2 d=(p-uDot.xy)/uPx/uDot.w; float r=length(d); c+=uDot.z*(mix(uDotC,vec3(1.,.86,.62),.75)*7.*exp(-r*r/(2.*2.0*2.0))+uDotC*(.85*exp(-r*r/(2.*5.2*5.2))+.20/(1.+r*r/110.)*exp(-r/70.))+uPool*(uDotC*.9+vec3(.10,.04,0.))*(.30*exp(-r/16.)+.085*exp(-r/58.))); }
  if(uBurst>=0.){ vec2 d=(p-uDot.xy)/uPx; float r=length(d),t=uBurst; float a=atan(d.y,d.x); float ray=pow(.5+.5*sin(a*9.+1.3*sin(a*4.+2.)),6.)*.6+pow(.5+.5*sin(a*23.+sin(a*7.)*2.),10.)*.5; float e=exp(-t*.42);
    c+=e*(vec3(1.,.80,.52)*7.*exp(-r*r/(2.*pow(4.+t*3.,2.)))+uDotC*1.5*exp(-r/(20.+t*13.))*(.5+ray)); float R=8.+t*17.; c+=vec3(1.,.62,.30)*.26*exp(-pow((r-R)/(3.+t*2.6),2.))*exp(-t*.34)*smoothstep(0.,2.,t); }
  if(uLimb.z>0.&&uDawn>0.){ // dawn on the edge of the Earth: a crescent that is brightest at the sun, gold inside, blue outside
    vec2 q=p-uLimb.xy; float rr=length(q),h=(rr-uLimb.z)/uPx; float fi=acos(clamp(dot(q/rr,normalize(uSunP.xy-uLimb.xy)),-1.,1.)); float w=exp(-fi*fi/(2.*.20*.20))*1.25+exp(-fi*fi/(2.*.62*.62))*.42+.05*exp(-fi*1.1);
    float thin=h>0.?exp(-h/2.6):exp(h/(3.2+9.*exp(-fi*fi*3.))); float wide=exp(-max(h,0.)/15.)*exp(min(h,0.)/26.); c+=uDawn*w*(mix(vec3(.30,.56,1.),vec3(1.,.80,.55),exp(-fi*fi*7.))*2.3*thin+mix(vec3(.10,.27,.85),vec3(.95,.55,.28),exp(-fi*fi*10.))*.20*wide); }
  if(uSunP.z>.0005){ vec2 d=(p-uSunP.xy)/uPx; float r=length(d),a=atan(d.y,d.x); vec3 s=uSunC*uSunP.z; float n=.7+.3*sin(a*5.)*sin(a*3.+1.);
    float ray=0.; for(int i=0;i<7;i++){ float b=float(i)*PI/7.+.21; float k=abs(sin(a-b)); ray+=exp(-k*r*.62)*(.5+.5*sin(float(i)*2.4+1.)); } ray*=exp(-r/88.); float fine=pow(.5+.5*sin(a*61.+sin(a*17.)*3.),8.)*exp(-r/52.);
    c+=s*(8.*exp(-r*r/(2.*8.*8.))+2.6*exp(-r/13.)+.34*exp(-r/52.)*n+.030*exp(-r/210.)+1.15*ray+.30*fine); c+=s*vec3(.55,.75,1.)*.13*exp(-abs(d.y)/2.2)*exp(-abs(d.x)/330.);             // streak
    vec2 m=(uRes*.5-uSunP.xy)/uPx, q=d; vec3 g=vec3(.10,.34,.42)*ghost(q,m*.62,34.,.5)+vec3(.40,.20,.08)*ghost(q,m*1.38,62.,.35)+vec3(.12,.22,.46)*ghost(q,m*1.72,24.,.6)+vec3(.30,.14,.30)*ghost(q,m*2.15,96.,.25); c+=s*g*.022*uGhost; }
  o=vec4(c,0.); }
