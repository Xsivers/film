// Non-local means that knows the noise: the light of a pixel is averaged only with places that differ from it no more than the noise explains. Colour comes back from the guide
#include common
uniform sampler2D tA,tB,tG,tP; uniform float uK; out vec4 o;
void main(){ ivec2 p=ivec2(gl_FragCoord.xy),mx=textureSize(tP,0)-1; vec4 P[9]; for(int i=0;i<9;i++) P[i]=texelFetch(tP,clamp(p+ivec2(i%3-1,i/3-1),ivec2(0),mx),0);
  vec4 a0=texelFetch(tA,p,0)+texelFetch(tB,p,0),g0=texelFetch(tG,p,0); vec3 c0=a0.rgb/max(a0.a,1.), G=g0.rgb/max(a0.a,1.)+.03; if(uK<=0.){ o=vec4(c0,1.); return; } c0/=G; vec3 s=vec3(0); float W=0.,best=0.;
  for(int y=-6;y<=6;y++) for(int x=-6;x<=6;x++){ if(x==0&&y==0) continue; ivec2 q=p+ivec2(x,y); if(q.x<0||q.y<0||q.x>mx.x||q.y>mx.y) continue; float d=0.;
    for(int i=0;i<9;i++){ vec4 b=texelFetch(tP,clamp(q+ivec2(i%3-1,i/3-1),ivec2(0),mx),0); vec3 e=P[i].rgb-b.rgb; float vp=P[i].a,vq=b.a; d+=(dot(e,e)/3.-(vp+min(vp,vq)))/(2e-6+uK*uK*(vp+vq)); }
    float w=exp(-max(d/9.,0.)); if(w<.003) continue; vec4 c=texelFetch(tA,q,0)+texelFetch(tB,q,0),h=texelFetch(tG,q,0); s+=min(c.rgb/max(c.a,1.)/(h.rgb/max(c.a,1.)+.03),vec3(200.))*w; W+=w; best=max(best,w); }
  best=max(best,.02); o=vec4((s+c0*best)/(W+best)*G,1.); }
