layout(location=0) in vec3 aP; layout(location=1) in vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in vec4 aC; layout(location=4) in vec4 aM;
layout(location=5) in vec4 aI0; layout(location=6) in vec4 aI1; layout(location=7) in vec4 aI2; layout(location=8) in vec4 aTint; layout(location=9) in float aDef;
uniform mat4 uVP; uniform sampler2D uDef; uniform float uGust;
#ifdef MIRROR
uniform float uPlane;
#endif
#ifdef COLOUR
out vec4 vN; out vec4 vC;
#endif
#if defined(COLOUR)||defined(CUTDEPTH)
out vec3 vP; out vec2 vUV; flat out int vId;
#endif
// Soft body: trilinear displacement by the vehicle's lattice (same as latticeAt), and the normal carried through its gradient so that creases catch the light.
float fold(float x){ x=abs(fract(x)-.5)*2.; return x*x*1.7+x*.3-1.; }
// Sheet metal does not shrink, it folds: sharp crests over round valleys that cross each other at a slant. p: undeformed point, k: how much the skin is squeezed along the car, across it, and sheared. Height in metres.
vec4 folds(vec3 p){ float s=p.z*.9+p.y*1.15,w=sin(s*1.7+p.x*2.9)*.30+sin(p.x*4.7-s*3.1+1.)*.17,u=.5+.5*sin(p.x*2.3-s*3.7+w*3.),v=1.-.75*u; return vec4(fold(p.x*1.7+s*.95+w)*(.35+.65*u),fold(p.x*2.1-s*1.4-w*.8+.3)*v,fold(p.x*4.3+s*2.7+w*2.+.1)*(1.-abs(u*2.-1.)*.6),fold(s*2.3+p.x*.5+w)*(.4+.6*v)); }
float crease(vec4 f,vec3 k){ return k.x*(.085*f.x+.075*f.y+.022*f.z)+k.y*(.085*f.w+.04*f.y)+k.z*(.03*f.x+.03*f.y); }
// The folds rise along a direction that depends on the place alone, not on the normal, so that panels that share an edge stay closed.
void bend(inout vec3 p,inout vec3 n,out vec3 sq,out float amt){ int r=int(aDef+.5)-1; vec4 h=texelFetch(uDef,ivec2(84,r),0); vec3 g=clamp((vec3(p.x,p.y-h.w,p.z)/h.xyz*.5+.5)*vec3(6.,2.,3.),vec3(0.),vec3(5.999,1.999,2.999)); ivec3 i=ivec3(g); vec3 f=g-vec3(i),o=vec3(0.),dx=o,dy=o,dz=o;
  for(int c=0;c<8;c++){ ivec3 e=ivec3(c&1,(c>>1)&1,c>>2); vec3 d=texelFetch(uDef,ivec2(((i.x+e.x)*3+i.y+e.y)*4+i.z+e.z,r),0).xyz,w=mix(1.-f,f,vec3(e)),s=vec3(e)*2.-1.; o+=d*(w.x*w.y*w.z); dx+=d*(s.x*w.y*w.z); dy+=d*(s.y*w.x*w.z); dz+=d*(s.z*w.x*w.y); }
  vec3 X=vec3(1,0,0)+dx*3./h.x,Y=vec3(0,1,0)+dy/h.y,Z=vec3(0,0,1)+dz*1.5/h.z; sq=clamp(vec3(1.-X.x,1.-Z.z,.5*(abs(X.y)+abs(X.z)+abs(Z.x)+abs(Z.y))),vec3(0.),vec3(.8,.8,.5)); vec3 q=p; p+=o+normalize(vec3(0.,.35+max(p.y-h.w,-.2*h.y),p.z))*(crease(folds(q),sq)*.55); n=n.x*cross(Y,Z)+n.y*cross(Z,X)+n.z*cross(X,Y); amt=length(o); }
#if defined(P_BASE)&&defined(COLOUR)
out vec3 vB; out vec3 vK;
#endif
// Crowds: every vertex hangs on one bone and leans towards its parent. The row also carries the tints for top, trousers, skin and hair, and in their fourth parts how bloody, how charred, how far gone to ash the body is, and how its eyes glow.
const int PAR[27]=int[27](0,0,1,2,3,4,2,6,7,2,9,10,0,12,13,0,15,16,18,19,20,21,22,23,24,25,26);
vec3 bone(int r,int b,vec4 q){ return vec3(dot(texelFetch(uDef,ivec2(b*3,r),0),q),dot(texelFetch(uDef,ivec2(b*3+1,r),0),q),dot(texelFetch(uDef,ivec2(b*3+2,r),0),q)); }
void main(){ vec3 p=aP,n=aN.xyz,sq=vec3(0.),tn=vec3(1.); float amt=0.,glow=1.; int m=int(aM.x*255.+.5); bool sk=aDef>999.5; if(sk){ int r=80+int(aDef+.5)-1001,k=int(aC.a*255.+.5),b=min(k&31,26),t=k>>5; p=mix(bone(r,b,vec4(aP,1.)),bone(r,PAR[b],vec4(aP,1.)),aM.w); n=mix(bone(r,b,vec4(aN.xyz,0.)),bone(r,PAR[b],vec4(aN.xyz,0.)),aM.w);
#ifdef COLOUR
    vec4 a=texelFetch(uDef,ivec2(81,r),0),c=texelFetch(uDef,ivec2(82,r),0),d=texelFetch(uDef,ivec2(83,r),0),e=texelFetch(uDef,ivec2(84,r),0); sq=vec3(a.w,c.w,d.w); tn=t==1?a.rgb:t==2?c.rgb:t==3?d.rgb:t==4?e.rgb:tn; if(t==5) glow=e.w;
#endif
  } else if(aDef>.5){ bend(p,n,sq,amt); if(m==19||m==6) p+=normalize(n)*min(.16*(sq.x+sq.y+sq.z)+.02*amt,.035); } vec4 q=vec4(p,1.),w=vec4(dot(aI0,q),dot(aI1,q),dot(aI2,q),1.); if(m==12){ float g=uGust,a=.035+.03*sin(g*.43+w.x*.031+w.z*.023); w.x+=a*sin(g*1.9+w.x*.55+w.z*.37+w.y*.6)+.012*sin(g*6.3+dot(w.xyz,vec3(2.1,3.3,1.7))); w.z+=a*cos(g*1.6+w.x*.41-w.z*.52+w.y*.5); w.y+=.5*a*sin(g*2.7+w.x*.9+w.z*.7); }      // foliage stirs in the wind
  gl_Position=uVP*w;
#ifdef COLOUR
  vN=vec4(dot(aI0.xyz,n),dot(aI1.xyz,n),dot(aI2.xyz,n),amt); vec3 c=min(aC.rgb*tn,vec3(1.)); if((m==17&&aTint.w>0.)||aTint.w>1.5) c*=aTint.rgb; c=pow(c,vec3(2.2)); c*=.94-.30*pow(dot(c,vec3(.33)),1.5); vC=vec4(c,aM.y);
  if(m==19||m==6) gl_Position.z-=gl_Position.w*5e-7;                 // paint and posters win over the surface they lie on, however far away
#endif
#if defined(P_BASE)&&defined(COLOUR)
  vB=aP; vK=sq;
#endif
#if defined(COLOUR)||defined(CUTDEPTH)
  vP=w.xyz; vUV=aUV; vId=m|int((sk?0.:aM.w)*255.+.5)<<8|int(clamp(aM.z*glow,0.,1.)*255.+.5)<<16; if(sk) vId|=1<<26; if(m==17&&aTint.w>0.&&fract(sin(dot(floor(aTint.rgb*63.),vec3(1.,7.,31.)))*43.7)>.42) vId|=1<<24; if(aDef>.5&&!sk) vId|=1<<25;      // bit 24: this colour of car paint carries flakes; 25: the body is bent; 26: one of the dead
#endif
#ifdef MIRROR
  gl_ClipDistance[0]=w.y-uPlane-.012;
#endif
}
