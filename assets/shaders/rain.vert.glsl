uniform mat4 uVP; uniform sampler2D uRoof; out vec2 vQ; out vec3 vC; 
void main(){ int i=gl_VertexID/6,c=gl_VertexID%6; vec2 q=vec2(c==1||c==2||c==4?1.:-1.,c>1&&c!=3?1.:0.); float s=float(i); vec3 h=vec3(h11(s*.717+1.),h11(s*1.313+7.),h11(s*.531+3.)); const vec3 B=vec3(30.,16.,30.); vec3 v=vec3(-1.1,-8.6-1.6*h.x,.7);
  vec3 p=uCam+mod(h*B+v*uTime-uCam,B)-B*.5; vec4 t=uRainM*vec4(p,1.); vec2 u=t.xy*.5+.5; bool dry=min(u.x,u.y)>0.&&max(u.x,u.y)<1.&&texture(uRoof,u).r<t.z*.5+.5-.0005;
  vec3 e=p-uCam; float d=length(e); vec3 dir=normalize(v),sd=normalize(cross(dir,e)); float w=max(.0018,d*1.1/uRes.y),al=min(.0018/w*2.,1.)*smoothstep(15.,8.,d)*smoothstep(.8,3.5,d); vec3 l=uPal[8].rgb*.50+uSunCol*.05,sp=vec3(0.); lamps(p,vec3(0,1,0),vec3(0,1,0),1.,3.,l,sp); vC=min(l,vec3(.8))*al; vQ=vec2(q.x,q.y);
  p+=sd*q.x*w+dir*(q.y*(.22+.16*h.x)); gl_Position=dry||h.z>uRain*1.05?vec4(0.,0.,2.,1.):uVP*vec4(p,1.); }
