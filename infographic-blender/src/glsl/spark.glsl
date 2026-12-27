// spark.glsl: a grain of light on its way home, along the great circle from the dot to its city; it lands exactly when the city lights up.
// pos = direction to the city, angle to it; dat = brightness, frame of departure, frame of landing, region; tl = place in the tail 0..1, side -1..1, random, -
vec3 reg(int i){ return i==0?vec3(.061,.672,.565):i==1?vec3(.188,.392,1.):i==2?vec3(.515,.188,1.):i==3?vec3(1.,.673,.107):i==4?vec3(1.,.107,.107):vec3(1.,.305,.045); }
vec3 at(float f, out float u){ float x=clamp((f-dat.y)/max(dat.z-dat.y,.5),0.,1.); u=x*(.45+.55*x); float a=pos.w*u; vec3 t=normalize(pos.xyz-vec3(0,0,pos.z)+vec3(1e-6,0,0)); vec3 d=vec3(0,0,cos(a))+t*sin(a); return d*(6374.+(.028+.075*tl.z)*pos.w*6371.*4.*u*(1.-u))+vec3(0,0,-6371.); }
vec3 scr(vec3 P){ P-=uP.xyz; float z=dot(P,uF.xyz); return vec3((vec2(dot(P,uR.xyz)/uF.w,dot(P,uU.xyz)/uU.w)/z*.5+.5)*uT.zw,z); }
void main(){ c=vec4(0); e=vec4(0); gl_Position=vec4(9,9,9,1); float L=uW.x*(.75+.5*tl.z), f=uT.x-tl.x*L; if(uT.x<=dat.y||uT.x-L>=dat.z) return; float u,u2; vec3 P=at(f,u), Q=at(f-.30,u2), Q2=at(f+.30,u2);
 vec3 a=scr(P), b=scr(Q), b2=scr(Q2); vec2 d=b2.xy-b.xy; float l=length(d); d=l>1e-4?d/l:vec2(1,0); float w=max((.55+.35*dat.x)*uT.w/1080.,.50);
 // hidden by the Earth?
 vec3 C=uP.xyz, D=normalize(P-C); vec3 oc=C-vec3(0,0,-6371.); float bb=dot(oc,D), q=length(oc-D*bb), far=length(P-C); float vis=far<-bb?1.:smoothstep(6371.,6430.,q);
 float hd=exp(-tl.x*7.); vec3 col=mix(reg(int(dat.w+.5)),vec3(1.,.60,.22),.10); col=mix(col,vec3(1.,.90,.74),.42*hd); float br=dat.x*pow(1.-tl.x,2.2)*(1.+2.6*hd)*smoothstep(0.,.02,u)*(uT.x>dat.z?exp(-(uT.x-dat.z)*.9):1.);
 c=vec4(col*br*uT.y*vis*(.62*uT.w/1080./w),1.); float cap=tl.x<=0.?2.6:0.; w*=mix(1.12,.60,sqrt(tl.x)); e=vec4(tl.y*3.,cap,0,0); vec2 px=a.xy+vec2(-d.y,d.x)*tl.y*w*3.+d*cap*w*1.3; gl_Position=vec4(px/uT.zw*2.-1.,0.,1.); }
