in vec2 q; out vec4 o; uniform sampler2D uZ; uniform mat4 uP;
vec3 pos(vec2 u){ u=floor(u*uRes); float z=texture(uZ,(u+.5)/uRes).r; u=(u+.25)/uRes; return vec3((u*2.-1.)*z/vec2(uP[0][0],uP[1][1]),-z); }      // rebuilt where the depth was taken, else flat ground shades itself in bands
void main(){ vec3 p=pos(q); if(-p.z>120.){ o=vec4(1); return; } vec2 e=1./uRes; vec3 a=pos(q+vec2(e.x,0))-p,b=p-pos(q-vec2(e.x,0)),c=pos(q+vec2(0,e.y))-p,d=p-pos(q-vec2(0,e.y)); vec3 dx=abs(a.z)<abs(b.z)?a:b,dy=abs(c.z)<abs(d.z)?c:d; vec3 n=normalize(cross(dx,dy));
  float R=.80, occ=0.; vec2 g=mod(gl_FragCoord.xy,4.); float ph=(g.x+g.y*4.)*.3927+mod(g.x*7.+g.y*3.,5.); float sr=min(R*uP[1][1]*.5/max(-p.z,.3),.16);
  for(int i=0;i<12;i++){ float t=(float(i)+.5)/12.; float an=ph+float(i)*2.39996; vec2 u=q+vec2(cos(an)*uRes.y/uRes.x,sin(an))*sr*sqrt(t); vec3 v=pos(u)-p; float l=length(v); occ+=max(dot(n,v)/(l+1e-4)-.09,0.)*smoothstep(R*1.6,R*.2,l); }
  float ao=clamp(1.-occ/12.*2.2,0.,1.); o=vec4(mix(ao,1.,smoothstep(50.,110.,-p.z)),-p.z/120.,0.,1.); }
