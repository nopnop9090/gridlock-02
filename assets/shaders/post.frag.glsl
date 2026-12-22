in vec2 q; out vec4 o; uniform sampler2D uTex,uBloom,uAO,uZ,uMeter; uniform sampler2DMS uDepth; uniform vec3 uSunS; uniform float uVhs,uDof,uFocus,uFade,uSat,uNear,uFar;
float lin(vec2 u){ ivec2 sz=textureSize(uDepth); float z=texelFetch(uDepth,clamp(ivec2(u*vec2(sz)),ivec2(0),sz-1),0).r*2.-1.; return 2.*uNear*uFar/(uFar+uNear-z*(uFar-uNear)); }
vec3 scene(vec2 u){ vec3 c=textureLod(uTex,u,0.).rgb; return c*mix(1.,texture(uAO,u).r,.90-.55*smoothstep(.35,1.4,lum(c)*uExp)); }        // occlusion mostly dims ambient light
vec3 aces(vec3 x){ return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.); }
void main(){ vec2 u=q; float t=uTime;
  if(uVhs>.01){ vec2 c=u-.5; float r2=dot(c*vec2(uRes.x/uRes.y,1.),c*vec2(uRes.x/uRes.y,1.)); u=.5+c*(1.-.15*uVhs+.13*uVhs*r2); float ln=floor(u.y*240.); u.x+=(h21(vec2(ln,floor(t*30.)))-.5)*.0012*uVhs; float tr=smoothstep(.03,.0,abs(fract(u.y*.4+t*.09)-.5)); u.x+=tr*(h21(vec2(ln,floor(t*24.)))-.35)*.0035*uVhs; }
  vec3 c;
  if(uDof>.01){ float z=lin(u),coc=clamp((z-uFocus)/z*uDof,-1.,1.); float mr=.012; vec3 s=vec3(0); float w=0.; float ph=h21(gl_FragCoord.xy)*6.28; for(int i=0;i<36;i++){ float r=sqrt((float(i)+.5)/36.),a=float(i)*2.39996+ph; vec2 v=u+vec2(cos(a)*uRes.y/uRes.x,sin(a))*r*mr; float zz=texture(uZ,v).r; float cc=clamp((zz-uFocus)/zz*uDof,-1.,1.); if(zz>z+.3) cc=min(abs(cc),abs(coc)); float k=smoothstep(r-.15,r+.15,abs(cc))+.004; s+=min(scene(v),vec3(12.))*k; w+=k; } c=s/w; c=mix(scene(u),c,smoothstep(.02,.10,max(abs(coc),.0)+.02)); }
  else c=scene(u);
  if(uVhs>.01){ vec2 e=vec2(.0015*uVhs,0.); c.r=mix(c.r,scene(u+e).r,.8); c.b=mix(c.b,scene(u-e).b,.8); }
  c+=texture(uBloom,u).rgb*.065*(1.+.7*uVhs)*mix(1.,1.5,uNight);
  c+=min(uSunCol*vec3(.35,.34,.31),vec3(1.))*texture(uAO,u).g*.24*uSunS.z;
  c=aces(c*uExp*texelFetch(uMeter,ivec2(0),0).r*(1.+.16*uVhs)); c=pow(c,vec3(1./2.2));
  float l=dot(c,vec3(.299,.587,.114)); c=mix(vec3(l),c,uSat*mix(1.,.45+.55*smoothstep(.02,.32,l),uNight)); c=mix(c,c*c*(3.-2.*c),.24*(1.-.45*uNight)); c*=mix(mix(vec3(1.005,1.,.995),vec3(.97,1.,1.05),uNight),vec3(1.035,1.0,.945),smoothstep(.12,.80,l)); c+=vec3(.012,.008,.004)*(1.-l)*(1.-uNight);
  vec2 vq=q-.5; c*=1.-dot(vq,vq)*(.50+.22*uVhs); 
  if(uVhs>.01){ float ln=.5+.5*sin(q.y*uRes.y*PI*.5); c*=1.-.05*uVhs*ln; c=mix(c,c*vec3(1.03,1.,.95)+vec3(.012,.010,.022),uVhs); c+=(h21(gl_FragCoord.xy+floor(t*30.)*7.)-.5)*.045*uVhs; }
  c+=(h21(gl_FragCoord.xy+fract(t)*91.)-.5)*.012; o=vec4(c*uFade,1.); }
