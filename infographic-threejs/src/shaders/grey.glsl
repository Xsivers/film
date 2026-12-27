// The simplest form of the film: a box with six colours, a sphere, a cone for the tower, the sun. Checks the camera and nothing else.
precision highp float; precision highp int;
uniform vec2 uRes; uniform float uTan; uniform vec3 uCam, uR, uU, uF, uUp, uSun, uBox0, uBox1, uTower; uniform float uAlt, uDist;
out vec4 o;
vec3 lay(float h){ return h<5.?vec3(.275,.84,.77):h<42.?vec3(.47,.66,1.):h<107.?vec3(.745,.47,1.):h<179.?vec3(1.,.84,.36):h<331.?vec3(1.,.36,.36):vec3(1.,.59,.235); }
void main(){
  vec2 q=(gl_FragCoord.xy-.5*uRes)/(.5*uRes.y)*uTan; vec3 rd=normalize(uF+q.x*uR+q.y*uU); float day=clamp((uSun.z+.1)*4.,0.,1.);
  vec3 c = uDist<2e5 ? vec3(.59,.69,.8)*(.15+.85*day) : vec3(.02,.03,.06);
  if(dot(rd,uSun)>.99996) c=vec3(1.,.94,.63);
  const float R=6371000.; float b=(R+uAlt)*dot(uUp,rd), cc=uAlt*(2.*R+uAlt), D=b*b-cc, t=1e30;
  if(D>0.&&b<0.){ t=cc/(-b+sqrt(D)); vec3 n=normalize(uUp*(R+uAlt)+rd*t); float l=uAlt>3e5?clamp(dot(n,uSun)*2.+.1,0.,1.):day; c=mix(vec3(.04,.055,.1),vec3(.77,.66,.48),l); }
  vec3 a=(uBox0-uCam)/rd,e=(uBox1-uCam)/rd,mn=min(a,e),mx=max(a,e); float t0=max(mn.x,max(mn.y,mn.z)),t1=min(mx.x,min(mx.y,mx.z));
  if(t0<t1&&t1>0.&&t0<t){ t=max(t0,0.); vec3 p=uCam+rd*t; vec3 n=step(mn.yzx,mn)*step(mn.zxy,mn); float fl=(uBox1.z-p.z)/1.8; c=n.z>.5?lay(0.):lay(floor(fl))*(n.y>.5?.92:.5); if(uDist<900.&&fract(fl)<.05&&n.z<.5) c=vec3(.9); c*=.35+.65*day; }
  vec3 w=uTower-uCam; float s=dot(w.xy,rd.xy)/dot(rd.xy,rd.xy); float z=uCam.z+rd.z*s-uTower.z; if(s>0.&&s<t&&z>0.&&z<828.&&length(w.xy-rd.xy*s)<mix(45.,5.,z/828.)) c=vec3(.47,.51,.57)*(.35+.65*day);
  o=vec4(c,1.);
}
