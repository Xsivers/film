// one step of the glow pyramid: 13-tap down or 9-tap tent up
void main(){ ivec2 p=ivec2(gl_GlobalInvocationID.xy); ivec2 sz=imageSize(img); if(p.x>=sz.x||p.y>=sz.y) return; vec2 uv=(vec2(p)+.5)/vec2(sz), t=1./vec2(textureSize(src,0)); vec3 c;
 if(uM.x<.5){ vec3 a=vec3(0),b=vec3(0),d=vec3(0); for(int i=0;i<4;i++){ vec2 s=vec2(i%2,i/2)*2.-1.; a+=min(textureLod(src,uv+s*t,0.).rgb,uM.yyy); b+=min(textureLod(src,uv+s*2.*t,0.).rgb,uM.yyy); d+=min(textureLod(src,uv+(i<2?vec2(s.x,0)*2.:vec2(0,s.x)*2.)*t,0.).rgb,uM.yyy); } c=a*.125+b*.03125+d*.0625+min(textureLod(src,uv,0.).rgb,uM.yyy)*.125; }
 else { c=vec3(0); for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++) c+=textureLod(src,uv+vec2(x,y)*t*uM.z,0.).rgb*float((2-abs(x))*(2-abs(y)))/16.; c=c*uM.w+texelFetch(add,p,0).rgb; }
 imageStore(img,p,vec4(c,1)); }
