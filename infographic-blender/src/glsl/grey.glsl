// grey box: the camera check. Everything relative to the hero's corner, metres
float box(vec3 ro, vec3 rd, vec3 a, vec3 b, out vec3 n){ vec3 i=1./rd, t0=(a-ro)*i, t1=(b-ro)*i, mn=min(t0,t1), mx=max(t0,t1); float n0=max(max(mn.x,mn.y),mn.z), f=min(min(mx.x,mx.y),mx.z); n=-sign(rd)*step(mn.yzx,mn.xyz)*step(mn.zxy,mn.xyz); return f<max(n0,0.)?-1.:max(n0,0.); }
void main(){ ivec2 px=ivec2(gl_GlobalInvocationID.xy); if(px.x>=int(uRes.x)||px.y>=int(uRes.y)) return; vec3 acc=vec3(0);
 for(int s=0;s<4;s++){ vec2 q=(vec2(px)+vec2(s%2,s/2)*.5+.25)/uRes.xy*2.-1.; vec3 rd=normalize(uF.xyz+q.x*uRes.z*uR.xyz+q.y*uRes.w*uU.xyz); vec3 ro=uRo.xyz, n; vec3 c=mix(vec3(.55,.65,.8),vec3(.35,.45,.65),clamp(rd.z*2.,0.,1.));
  float b=dot(ro-uC.xyz,rd), cc=uC.w, D=b*b-cc; float t=1e30; if(D>0.&&b<0.){ t=cc/(-b+sqrt(D)); vec3 p=ro+rd*t; vec3 N=normalize(p-uC.xyz); float l=max(dot(N,uSun.xyz),0.); c=vec3(.77,.66,.48)*(.1+l*3.); }
  else if(uC.w>2.e12*.5) c=vec3(0);
  if(dot(rd,uSun.xyz)>cos(.012) && t>1e29) c=vec3(1,.95,.6);
  float h=box(ro,rd,vec3(-1440,0,-1440),vec3(0,1440,0),n); if(h>0.&&h<t){ t=h; vec3 p=ro+rd*h; float k=800.+p.z/1.8; vec3 L=k>795.?vec3(.27,.84,.77):k>758.?vec3(.47,.66,1):k>693.?vec3(.75,.47,1):k>621.?vec3(1,.84,.36):k>469.?vec3(1,.36,.36):vec3(1,.59,.24); c=L*(n.x>.5?.45:n.z>.5?1.:.9); }
  h=box(ro,rd,uTow.xyz-vec3(30,30,0),uTow.xyz+vec3(30,30,828),n); if(h>0.&&h<t) c=vec3(.45,.5,.55);
  acc+=c*.25; }
 imageStore(img,px,vec4(acc,1)); }
