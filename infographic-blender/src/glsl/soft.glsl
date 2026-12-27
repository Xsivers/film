// blur with alpha: down, then tent up
void main(){ ivec2 p=ivec2(gl_GlobalInvocationID.xy); ivec2 sz=imageSize(img); if(p.x>=sz.x||p.y>=sz.y) return; vec2 uv=(vec2(p)+.5)/vec2(sz), t=1./vec2(textureSize(src,0)); vec4 c=vec4(0);
 if(uM.x<.5){ for(int i=0;i<4;i++) c+=textureLod(src,uv+(vec2(i%2,i/2)*2.-1.)*t,0.)*.25; } else { for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++) c+=textureLod(src,uv+vec2(x,y)*t,0.)*float((2-abs(x))*(2-abs(y)))/16.; c=mix(c,texelFetch(add,p,0),uM.y); } imageStore(img,p,c); }
