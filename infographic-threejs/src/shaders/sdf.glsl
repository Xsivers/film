// ---- distance-field primitives
float sEll(vec3 p,vec3 r){ float a=length(p/r),b=length(p/(r*r)); return a*(a-1.)/max(b,1e-6); }
float sCap(vec3 p,vec3 a,vec3 b,float r){ vec3 q=p-a,d=b-a; return length(q-d*sat(dot(q,d)/dot(d,d)))-r; }
float sCone(vec3 p,vec3 a,vec3 b,float r1,float r2){ vec3 q=p-a,d=b-a; float h=sat(dot(q,d)/dot(d,d)); return length(q-d*h)-mix(r1,r2,h); }   // soft cone: good enough for limbs
float sBox(vec3 p,vec3 b,float r){ vec3 q=abs(p)-b+r; return length(max(q,0.))+min(max(q.x,max(q.y,q.z)),0.)-r; }
float sBox2(vec2 p,vec2 b,float r){ vec2 q=abs(p)-b+r; return length(max(q,0.))+min(max(q.x,q.y),0.)-r; }
float smin(float a,float b,float k){ float h=max(k-abs(a-b),0.)/k; return min(a,b)-h*h*k*.25; }
float smax(float a,float b,float k){ return -smin(-a,-b,k); }
float sTor(vec3 p,float R,float r){ return length(vec2(length(p.xy)-R,p.z))-r; }
