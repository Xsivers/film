#include common
uniform sampler2D tA; out vec4 o; void main(){ vec4 a=texelFetch(tA,ivec2(gl_FragCoord.xy),0); o=vec4(a.rgb/max(a.a,1.),1.); }
