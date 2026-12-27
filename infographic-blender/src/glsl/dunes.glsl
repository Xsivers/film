//#include noise.glsl
// dunes.glsl: height of the desert in metres; uMap = centre x,y (km), size (km), resolution
float dune(vec2 p, float L, float seed, out float crest){ vec2 w=normalize(vec2(.93,.22)); float n1=fbmL(vec3(p/(L*3.2),seed),3,.5,0.), n2=fbmL(vec3(p/(L*1.1),seed+7.),3,.5,0.); float ph=dot(p,w)/L+n1*2.1+n2*.55; float u=fract(ph), id=floor(ph); float a=.68; float h=u<a?u/a:1.-(u-a)/(1.-a); h=u<a?h*h*(1.6-.6*h):h*h*(3.-2.*h)*.55+h*.45; crest=exp(-pow((u-a)*9.,2.)); float amp=smoothstep(-.28,.42,gn(vec3(p/(L*2.6)+id*.37,seed+3.))+.25*gn(vec3(p/(L*.9),seed+5.))); return h*amp; }
void main(){ ivec2 px=ivec2(gl_GlobalInvocationID.xy); vec2 p=uMap.xy+((vec2(px)+.5)/uMap.w-.5)*uMap.z; float c1,c2,c3; vec3 q=vec3(p,0.);
 float field=smoothstep(-.35,.35,fbmL(q/9.+3.1,4,.5,0.)+.12); float big=dune(p,.62,1.,c1), mid=dune(p+.31,.23,2.,c2), sm=dune(p*1.02+.7,.085,3.,c3);
 float h=field*(46.*big+11.*mid*(1.-.5*big)+2.6*sm)+7.*fbmL(q*.55,4,.5,0.)*1.4+(1.-field)*(3.2*mid+1.4*sm);
 // flat ground around the cube, the number and the towers
 vec2 a=abs(p-vec2(0.,-.18))-vec2(.92,1.1); float d=length(max(a,0.))+min(max(a.x,a.y),0.); float d2=length((p-vec2(-1.39,-1.033))*vec2(1.,1.1))-.62; vec2 rt=vec2(.866,.5),nr=vec2(.5,-.866); vec2 t=abs(vec2(dot(p,rt),dot(p,nr)-1.23))-vec2(1.42,.20); float d3=length(max(t,0.))+min(max(t.x,t.y),0.); float fl=smoothstep(.0,.75,min(min(d,d2),d3)+.12*gn(q*2.3));
 h=mix(.9*sm+1.3*mid*.6,h,fl); imageStore(img,px,vec4(h,mix(.0,max(c1*big,c2*mid*.6),fl)*field,field,1)); }
