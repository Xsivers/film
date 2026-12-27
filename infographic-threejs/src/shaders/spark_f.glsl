precision highp float; in vec3 vC; in float vW,vT; out vec4 o; void main(){ o=vec4(vC*exp(-vW*vW*2.8)*(1.-smoothstep(.975,1.,vT)),0.); }
