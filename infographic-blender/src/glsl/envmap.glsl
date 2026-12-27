//#include atmo.glsl
//#include sky_fn.glsl
// the whole sky as light for Cycles (no sun disc), the lower half is hazy sunlit sand
void main(){ ivec2 p=ivec2(gl_GlobalInvocationID.xy); vec2 u=(vec2(p)+.5)/uRes.xy; float a=(.5-u.x)*2.*PI, e=(u.y-.5)*PI; vec3 rd=vec3(cos(e)*cos(a),cos(e)*sin(a),sin(e)), pc=uPc.xyz, T; float t0,t1,tg; bool i=rayShell(pc,rd,100.,t0,t1); bool g=rayGround(pc,rd,tg); t0=max(t0,0.); if(g) t1=tg;
 vec3 L=i?airRay(pc,rd,t0,t1,uSun.xyz,48,.5,T):vec3(0); if(g){ float ms=uSun.z; L+=T*uAlb.rgb/PI*(sunT(0.,ms)*max(ms,0.)+msL(0.,ms)*PI*1.7); } imageStore(img,p,vec4(L*uE0.x,1)); }
