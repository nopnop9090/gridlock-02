in vec2 vU; flat in vec4 vK; flat in vec2 vM; in vec4 vC; flat in vec4 vD; out vec4 o; uniform sampler2D uFont,uNoise; uniform float uPx;
float cov(float d){ return clamp(d/uPx+.5,0.,1.); }
float box(vec2 p,vec2 h,float r){ vec2 q=abs(p)-h+r; return r-length(max(q,0.))-min(max(q.x,q.y),0.); }
void main(){
  int k=int(vK.x+.5); vec4 c=vC; float a=1.;
  if(k==0) a=clamp(vU.x,0.,1.);
  else if(k==1){ float d=(texture(uFont,vU).r-.5)*vK.y; if(vM.x>0.){ vec4 n=texture(uNoise,gl_FragCoord.xy*uPx*.0045+vM.y); d-=vM.x*smoothstep(.50,.78,n.r)*(.4+n.b); } if(vK.w>0.) a=smoothstep(-vK.w,vK.w,d+vK.z); else { float f=cov(d); a=cov(d+vK.z); c=vec4(mix(vD.rgb,vC.rgb,vK.z>0.?f:1.),mix(vD.a*vC.a,vC.a,f)); } }
  else if(k==2){ float d=box(vU,vK.yz,vK.w); if(vM.y>0.) a=smoothstep(-vM.y,vM.y,d); else { a=cov(d); if(vM.x>0.) c=mix(vec4(vD.rgb,vD.a*vC.a),vC,cov(d-vM.x)); } }
  else if(k==3){ float r=length(vU),d=vK.z-abs(r-vK.y),s=vM.y-vM.x; if(s<6.28){ float q=mod(atan(vU.y,vU.x)-vM.x,6.2831853),e=q<s?min(q,s-q):-min(q-s,6.2831853-q); d=min(d,e*r); } a=cov(d); }
  else if(k<6){ a=cov(box(vU,vK.yz,vK.w)); float z=abs(vM.x),m; if(k==4){ m=cov((abs(fract((vU.x+vU.y)/z+vM.y)-.5)-.25)*z*.7); } else { vec2 q=(abs(fract((vU+vK.yz)/z*.5)-.5)-.25)*z*2.; vec2 s=vec2(cov(q.x),cov(q.y)); m=s.x*s.y+(1.-s.x)*(1.-s.y); } c=mix(vec4(vD.rgb,vD.a*vC.a),vC,m); }
  else if(k==6){ vec2 h=vK.yz; float n=texture(uNoise,vec2(vU.x*.0009,vU.y*.016)+vM.y).r,e=texture(uNoise,vec2(vU.x*.004+vM.y,vU.y*.011)).g,g=texture(uNoise,vU*.013+vM.y).b,x=vU.x/h.x*.5+.5; float d=min(h.x-abs(vU.x)-h.y*(.15+1.1*smoothstep(.35,.7,n)),h.y-abs(vU.y)-h.y*.24*smoothstep(.40,.66,e)); a=smoothstep(-.7,.9,d)*(1.-.96*smoothstep(.0,.09,x*1.02-.70-(1.-n)*.52-g*.06))*clamp((vM.x-x)*24.,0.,1.); }
  else { float r=length(vU)/vK.y,g=texture(uNoise,vU*.0065+vM.y).b,f=texture(uNoise,vU*.0026+vM.y).r; a=smoothstep(1.,.05,r+(f-.5)*.5); a=clamp(a*1.25,0.,1.)*mix(smoothstep(1.02-a,1.32-a,g+.32),1.,smoothstep(.55,.95,a)); }
  o=vec4(c.rgb,c.a*a);
}
