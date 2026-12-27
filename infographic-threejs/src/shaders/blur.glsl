#include common
uniform sampler2D tS; uniform vec2 uDir; out vec4 o; uniform vec2 uSz;
void main(){ vec2 u=gl_FragCoord.xy/uSz; vec4 s=vec4(0); float w=0.; for(int i=-6;i<=6;i++){ float g=exp(-float(i*i)/12.); s+=textureLod(tS,u+uDir*float(i),0.)*g; w+=g; } o=s/w; }
