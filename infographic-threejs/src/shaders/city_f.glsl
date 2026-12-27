precision highp float; flat in vec4 vC; flat in vec2 vS; out vec4 o;
void main(){ vec2 d=(gl_PointCoord-.5)*vS.y; o=vec4(vC.rgb*exp(-dot(d,d)/(2.*vS.x*vS.x)),0.); }
