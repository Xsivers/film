//#include tone.glsl
void main(){ ivec2 p=ivec2(gl_GlobalInvocationID.xy); vec4 c=texelFetch(src,p,0); vec3 v=c.rgb*uE.x*uWB.rgb; imageStore(img,p,vec4(agx(v,uLk.x,uLk.y,uLk.z),1)); }
