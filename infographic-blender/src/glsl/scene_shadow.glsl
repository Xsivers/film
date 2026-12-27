// scene_shadow.glsl: what the solid things do to the light on the sand (metres from the cube's base centre)
bool hitBox(vec3 o, vec3 id, vec3 c, vec3 b){ vec3 t0=(c-b-o)*id, t1=(c+b-o)*id, mn=min(t0,t1), mx=max(t0,t1); return min(min(mx.x,mx.y),mx.z)>max(max(max(mn.x,mn.y),mn.z),0.); }
// share of the sky (cosine weighted) hidden by a box, seen from a point on flat ground: sum over edges of the visible faces (Lambert's formula), z up
float faceF(vec3 a, vec3 b, vec3 c, vec3 d){ a=normalize(a); b=normalize(b); c=normalize(c); d=normalize(d); vec4 k=acos(clamp(vec4(dot(a,b),dot(b,c),dot(c,d),dot(d,a)),-.99999,.99999)); vec3 n1=cross(a,b),n2=cross(b,c),n3=cross(c,d),n4=cross(d,a); return abs(k.x*n1.z/max(length(n1),1e-5)+k.y*n2.z/max(length(n2),1e-5)+k.z*n3.z/max(length(n3),1e-5)+k.w*n4.z/max(length(n4),1e-5))/(2.*PI); }
vec4 cubeF(vec2 p){ // form factors of the four walls: south, east, north, west
 vec4 r=vec4(0); float H=1440.,b=720.; vec3 o=vec3(p,0.);
 if(p.y<-b-.5) r.x=faceF(vec3(-b,-b,0)-o,vec3(b,-b,0)-o,vec3(b,-b,H)-o,vec3(-b,-b,H)-o); if(p.x>b+.5) r.y=faceF(vec3(b,-b,0)-o,vec3(b,b,0)-o,vec3(b,b,H)-o,vec3(b,-b,H)-o); if(p.y>b+.5) r.z=faceF(vec3(b,b,0)-o,vec3(-b,b,0)-o,vec3(-b,b,H)-o,vec3(b,b,H)-o); if(p.x<-b-.5) r.w=faceF(vec3(-b,b,0)-o,vec3(-b,-b,0)-o,vec3(-b,-b,H)-o,vec3(-b,b,H)-o); return r; }
float solidShadow(vec3 o, vec3 s, vec2 px, int k){ // o metres above the ground, s to the sun; rays spread over the sun's disc
 vec3 t=normalize(cross(s,vec3(0,0,1))),u=cross(t,s); float v=0.; const int N=6; float a0=hash12(px+float(k)*17.3)*6.2832;
 for(int i=0;i<N;i++){ float r=.0085*sqrt((float(i)+.5)/float(N)),a=a0+float(i)*2.39996; vec3 d=normalize(s+t*(cos(a)*r)+u*(sin(a)*r)),id=1./d; bool h=hitBox(o,id,vec3(0,0,720),vec3(720,720,720));
  if(!h){ vec2 dc=vec2(-1390.,-1033.)-o.xy; float al=dot(dc,normalize(d.xy)), pe=abs(dc.x*normalize(d.xy).y-dc.y*normalize(d.xy).x); if(al>-700.&&al<6500.&&pe<700.) for(int j=0;j<int(uNt.x);j++){ vec4 q=uTw(j); if(hitBox(o,id,vec3(q.xy,q.w*.5),vec3(q.z,q.z,q.w*.5))){ h=true; break; } } }
  if(!h&&uDg.x>.5){ // the number: a slab of digits along RT, normal NR
   vec3 nr=vec3(.5,-.866,0.),rt=vec3(.866,.5,0.); float dn=dot(d,nr); float o_n=dot(o,nr)-uDg.y; for(int e=0;e<7;e++){ float t1=((float(e)/6.-.5)*uDg.z-o_n)/dn; if(t1<0.) continue; vec3 q=o+d*t1; vec2 uv=vec2(dot(q,rt),q.z); if(uv.y<0.||uv.y>uDg.w*1.05) continue; vec2 st=vec2((uv.x+uTx.x*.5)/uTx.x,uv.y/uTx.y); if(st.x<0.||st.x>1.||st.y>1.) continue; if(textureLod(tNum,st,0.).r>.5){ h=true; break; } } }
  v+=h?0.:1.; }
 return v/float(N); }
