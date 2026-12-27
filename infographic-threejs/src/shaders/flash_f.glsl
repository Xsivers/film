precision highp float; flat in vec4 vC; flat in float vS; out vec4 o; uniform float uPx;
void main(){ vec2 d=(gl_PointCoord-.5)*(ceil(vS*26.)*2.+1.)/vS; float r2=dot(d,d); float star=exp(-abs(d.x)*1.7)*exp(-abs(d.y)*.20)+exp(-abs(d.y)*1.7)*exp(-abs(d.x)*.20); o=vec4(vC.rgb*(5.5*exp(-r2/1.3)+.55*star+.10/(1.+r2*.12)*exp(-r2/160.)),0.); }
