// World weather, once: noise carried along by winds and wound up by cyclones. x thick cloud, y thin veil, z relief for shading, w free
#include common
uniform mat3 uENU; uniform vec2 uSz; uniform sampler2D tLand; out vec4 o;
float gn(vec3 p){ return vn(p)*2.-1.; }
float fb(vec3 p,int n,float g){ float a=1.,s=0.,w=0.; for(int i=0;i<n;i++){ s+=a*gn(p); w+=a; p=p*2.03+vec3(3.1,7.7,5.3); a*=g; } return s/w; }
vec3 spin(vec3 X,vec3 c,float r,float k){ float d=acos(clamp(dot(X,c),-1.,1.))/r; float a=k*exp(-d*d*1.4)*(1.+1.6*exp(-d*3.)); float co=cos(a),si=sin(a); return X*co+cross(c,X)*si+c*dot(c,X)*(1.-co); }
vec3 ll(float la,float lo){ la=radians(la); lo=radians(lo); return vec3(cos(la)*cos(lo),cos(la)*sin(lo),sin(la)); }
void main(){
  vec2 u=gl_FragCoord.xy/uSz; float lon=(u.x-.5)*2.*PI,lat=(.5-u.y)*PI; vec3 X=vec3(cos(lat)*cos(lon),cos(lat)*sin(lon),sin(lat)),Y=X; float la=degrees(lat);
  // cyclones: north turns one way, south the other
  Y=spin(Y,ll(52.,-18.),.22,3.6); Y=spin(Y,ll(60.,38.),.15,2.6); Y=spin(Y,ll(47.,150.),.24,3.6); Y=spin(Y,ll(56.,95.),.16,2.4); Y=spin(Y,ll(16.,67.),.085,4.6); Y=spin(Y,ll(17.,131.),.10,4.8);
  Y=spin(Y,ll(-46.,28.),.20,-3.4); Y=spin(Y,ll(-52.,72.),.24,-3.8); Y=spin(Y,ll(-44.,112.),.20,-3.2); Y=spin(Y,ll(-18.,62.),.085,-4.4); Y=spin(Y,ll(-57.,-12.),.22,-3.2); Y=spin(Y,ll(-58.,140.),.22,-3.4); Y=spin(Y,ll(44.,-160.),.24,3.4); Y=spin(Y,ll(50.,-60.),.2,3.);
  for(int i=0;i<9;i++){ float e=.02; vec3 p=Y*3.1+float(i)*.035; float a=fb(p,3,.5); vec3 g=vec3(fb(p+vec3(e,0,0),3,.5)-a,fb(p+vec3(0,e,0),3,.5)-a,fb(p+vec3(0,0,e),3,.5)-a)/e; Y=normalize(Y+cross(Y,g)*.0105); Y=normalize(Y+cross(vec3(0,0,1),Y)*.012*sin(radians(la)*4.)); }
  float big=fb(Y*4.2+1.7,5,.55), mid=fb(Y*13.+9.,6,.58), fine=fb(X*70.+Y*20.,6,.62);
  float itc=exp(-pow((la-3.+4.*big)/8.5,2.)), sub=exp(-pow((la-24.)/9.5,2.))+.8*exp(-pow((la+22.)/8.,2.)), midl=exp(-pow((la-54.)/15.,2.))+1.15*exp(-pow((la+53.)/14.,2.));
  float cov=big*1.05+mid*.62+.20*itc-.42*sub+.26*midl-.10; float d=smoothstep(.02,.62,cov+.42*fine*(1.-.4*midl)); 
  float puff=smoothstep(.25,.75,fb(X*150.,4,.55)*.7+mid*.6+.18)*smoothstep(-.35,.25,cov)*.55; d=max(d,puff*(1.-.8*sub));
  float veil=smoothstep(-.18,.62,fb(Y*vec3(9.,9.,15.)+4.,6,.62)+.55*big-.16*sub); 
  float dry=max(max(exp(-pow(length((vec2(lon,lat)-radians(vec2(47.,24.)))/vec2(.33,.22)),2.)),exp(-pow(length((vec2(lon,lat)-radians(vec2(12.,24.)))/vec2(.42,.16)),2.))),max(.85*exp(-pow(length((vec2(lon,lat)-radians(vec2(77.,24.)))/vec2(.20,.16)),2.)),.55*exp(-pow(length((vec2(lon,lat)-radians(vec2(14.,47.)))/vec2(.30,.13)),2.))));
  d*=1.-.92*dry; veil*=1.-.75*dry; o=vec4(d,veil,fine*.5+.5,1.); }
