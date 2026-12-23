in vec2 q; out vec4 o; uniform sampler2D uTex,uBloom,uAO,uZ,uMeter; uniform sampler2DMS uDepth; uniform vec3 uSunS; uniform float uVhs,uDof,uFocus,uFade,uSat,uNear,uFar,uIll,uBeat;
float lin(vec2 u){ ivec2 sz=textureSize(uDepth); float z=texelFetch(uDepth,clamp(ivec2(u*vec2(sz)),ivec2(0),sz-1),0).r*2.-1.; return 2.*uNear*uFar/(uFar+uNear-z*(uFar-uNear)); }
vec3 scene(vec2 u){ vec3 c=textureLod(uTex,u,0.).rgb; return c*mix(1.,texture(uAO,u).r,.90-.55*smoothstep(.35,1.4,lum(c)*uExp)); }        // occlusion mostly dims ambient light
vec3 aces(vec3 x){ return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.); }
void main(){ vec2 u=q; float t=uTime;
  if(uVhs>.01){ vec2 c=u-.5; float r2=dot(c*vec2(uRes.x/uRes.y,1.),c*vec2(uRes.x/uRes.y,1.)); u=.5+c*(1.-.15*uVhs+.13*uVhs*r2); float ln=floor(u.y*240.); u.x+=(h21(vec2(ln,floor(t*30.)))-.5)*.0012*uVhs; float tr=smoothstep(.03,.0,abs(fract(u.y*.4+t*.09)-.5)); u.x+=tr*(h21(vec2(ln,floor(t*24.)))-.35)*.0035*uVhs; }
  float gl=uDoom.z; if(gl>.004){ float tt=floor(t*24.),ln=floor(u.y*(8.+40.*h11(tt))),k=step(1.-.55*gl,h21(vec2(ln,tt))); u.x+=k*(h21(vec2(ln,tt+7.))-.5)*.30*gl; u.y+=step(.93,h11(tt+3.))*gl*.06; vec2 b=floor(u*vec2(24.,13.)); if(h21(b+tt)<.10*gl) u=(b+.5+.12*(fract(u*vec2(24.,13.))-.5))/vec2(24.,13.); u=clamp(u,.001,.999); }      // zombie time: the picture tears when it has been looked at
  vec3 c;
  if(uDof>.01){ float z=lin(u),coc=clamp((z-uFocus)/z*uDof,-1.,1.); float mr=.012; vec3 s=vec3(0); float w=0.; float ph=h21(gl_FragCoord.xy)*6.28; for(int i=0;i<36;i++){ float r=sqrt((float(i)+.5)/36.),a=float(i)*2.39996+ph; vec2 v=u+vec2(cos(a)*uRes.y/uRes.x,sin(a))*r*mr; float zz=texture(uZ,v).r; float cc=clamp((zz-uFocus)/zz*uDof,-1.,1.); if(zz>z+.3) cc=min(abs(cc),abs(coc)); float k=smoothstep(r-.15,r+.15,abs(cc))+.004; s+=min(scene(v),vec3(12.))*k; w+=k; } c=s/w; c=mix(scene(u),c,smoothstep(.02,.10,max(abs(coc),.0)+.02)); }
  else c=scene(u);
  if(uVhs>.01){ vec2 e=vec2(.0015*uVhs,0.); c.r=mix(c.r,scene(u+e).r,.8); c.b=mix(c.b,scene(u-e).b,.8); }
  if(uDark+gl>.004){ vec2 e=(u-.5)*(.0042*uDark*(.5+uDread)*dot(u-.5,u-.5)*4.+.030*gl); c.r=scene(u+e).r; c.b=scene(u-e).b; }
  c+=texture(uBloom,u).rgb*.065*(1.+.7*uVhs)*mix(1.,1.5,uNight);
  c+=min(uSunCol*vec3(.35,.34,.31),vec3(1.))*texture(uAO,u).g*.24*uSunS.z;
  c=aces(c*uExp*texelFetch(uMeter,ivec2(0),0).r*(1.+.16*uVhs)); c=pow(c,vec3(1./2.2));
  float l=dot(c,vec3(.299,.587,.114)); c=mix(vec3(l),c,uSat*mix(1.,.45+.55*smoothstep(.02,.32,l),uNight)); c=mix(c,c*c*(3.-2.*c),.24*(1.-.45*uNight)); c*=mix(mix(vec3(1.005,1.,.995),vec3(.97,1.,1.05),uNight),vec3(1.035,1.0,.945),smoothstep(.12,.80,l)); c+=vec3(.012,.008,.004)*(1.-l)*(1.-uNight);
  vec2 vq=q-.5; if(uDark>.004){      // zombie time: colour drains away except the reds, shadows turn green, the edges close in with a slow pulse, grain
    float m=dot(c,vec3(.299,.587,.114)),rd=smoothstep(.05,.30,c.r-max(c.g,c.b)*1.08),pu=pow(.5+.5*sin(t*2.1),6.)*uDread; vec3 dr=mix(vec3(m),c,.42)*mix(vec3(.90,1.06,.93),vec3(1.04,1.,.92),smoothstep(.10,.75,m)); dr=mix(dr,c*vec3(1.14,.86,.84),rd); c=mix(c,dr,uDark); c*=1.-uDark*dot(vq,vq)*(.55+.55*uDread+.55*pu); c+=(h21(gl_FragCoord.xy+floor(t*24.)*3.)-.5)*.050*uDark*(1.-.5*m); }
  if(uIll>.004){ float r=length(vq*vec2(1.1,1.25)),v=texture(uNoise,vq*.35+vec2(0.,t*.003)).r,w=texture(uNoise,vq*1.3-t*.004).r,e=smoothstep(.74-.34*uIll,.95-.20*uIll,r+(v-.5)*.34+(w-.5)*.16); c=mix(c,c*vec3(.42,.70,.22)+vec3(.018,.050,.006),e*min(uIll*1.5,.9)); }      // an infection creeps in from the edges
  if(uBeat>.004) c=mix(c,c*vec3(1.05,.45,.42),smoothstep(.20,.75,length(vq))*uBeat);
  c*=1.-dot(vq,vq)*(.50+.22*uVhs); 
  if(uVhs>.01){ float ln=.5+.5*sin(q.y*uRes.y*PI*.5); c*=1.-.05*uVhs*ln; c=mix(c,c*vec3(1.03,1.,.95)+vec3(.012,.010,.022),uVhs); c+=(h21(gl_FragCoord.xy+floor(t*30.)*7.)-.5)*.045*uVhs; }
  if(gl>.004){ float tt=floor(t*24.); c=mix(c,vec3(h21(gl_FragCoord.xy+tt))*vec3(.9,1.,.92),gl*(.10+.55*step(.88,h21(vec2(floor(q.y*30.),tt))))); if(h11(tt+11.)>1.-.18*gl) c=1.-c; }
  c+=(h21(gl_FragCoord.xy+fract(t)*91.)-.5)*.012; o=vec4(c*uFade,1.); }
