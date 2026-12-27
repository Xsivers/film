//#include atmo.glsl
//#include sky_fn.glsl
// first look: air + bare ball
void main(){ ivec2 px=ivec2(gl_GlobalInvocationID.xy); if(px.x>=int(uRes.x)||px.y>=int(uRes.y)) return; vec3 acc=vec3(0); int S=4;
 for(int s=0;s<S;s++){ vec2 q=(vec2(px)+fract(vec2(.5)+float(s)*vec2(.7548777,.5698403)))/uRes.xy*2.-1.; vec3 rd=normalize(uF.xyz+q.x*uRes.z*uR.xyz+q.y*uRes.w*uU.xyz); vec3 pc=uPc.xyz, T, c=vec3(0); float t0=0.,t1=0.,tg; bool in_=rayShell(pc,rd,100.,t0,t1); bool g=rayGround(pc,rd,tg); t0=max(t0,0.); if(g) t1=tg; float j=fract(52.9829189*fract(dot(vec2(px)+float(s)*5.588,vec2(.06711056,.00583715))));
  vec3 L=in_?airRay(pc,rd,t0,t1,uSun.xyz,32,j,T):vec3(0); if(!in_) T=vec3(1);
  if(g){ vec3 P=pc+rd*tg+vec3(0,0,R), N=normalize(P); float ms=dot(N,uSun.xyz); vec3 e=vec3(N.x*uEx.xyz+N.y*uNx.xyz+N.z*uUx.xyz); vec2 uv=vec2(atan(e.y,e.x)/(2.*PI)+.5,.5-asin(clamp(e.z,-1.,1.))/PI); float land=textureLod(tLand,uv,0.).r; vec3 A=mix(vec3(.02,.05,.08),vec3(.46,.33,.2),land); c=A/PI*(sunT(0.,ms)*max(ms,0.)+msL(0.,ms)*PI*1.6)*T; }
  else { float d=dot(rd,uSun.xyz); c=T*smoothstep(cos(.0050),cos(.0043),d)*4000.; }
  acc+=(c+L)*20.; }
 imageStore(img,px,vec4(acc/float(S),1)); }
