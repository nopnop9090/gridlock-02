// ---- what was shot at, blown up and smashed. The city is one baked mesh, so holes are not modelled: every pixel asks a grid over the map which damage reaches
// it and looks into the wall itself, by following the view ray through a field of depths. See destruction/damage.h, which fills the two textures.
uniform sampler2D uDDat; uniform usampler2D uDIdx;
const int HM=6; const float THICK=.44;
vec4 hB[HM],hC[HM],hR[HM]; vec2 hO[HM]; int hN=0; float hSoot=0.,hNear=.07; vec3 hT,hU; vec2 gW,gU,gS=vec2(1.);      // points at this pixel: normal and radius; depth, reach in glass, soot, kind + seed; the pane; place in the wall. hT, hU: along and up the wall; gW: this pixel in the wall, gU its texture coordinates, gS which way they run
void struck(vec3 p,vec3 n,vec2 uv){
  hN=0; hSoot=0.; ivec2 c=ivec2(floor((p.xz-uDmg.xy)*uDmg.z)); if(min(c.x,c.y)<0||max(c.x,c.y)>=128) return; uvec2 q=texelFetch(uDIdx,c,0).rg; if(q.y==0u) return;
  if(abs(n.y)>.7) hT=vec3(1.,0.,0.),hU=vec3(0.,0.,1.); else { hT=normalize(cross(vec3(0.,1.,0.),n)); hU=cross(n,hT); }
  gW=vec2(dot(p,hT),dot(p,hU)); gU=uv;
  for(int k=0;k<int(q.y);k++){ int j=int(q.x)+k; uvec2 w=texelFetch(uDIdx,ivec2((j>>1)&127,128+(j>>8)),0).rg; int i=int((j&1)==0?w.x:w.y);
    vec4 A=texelFetch(uDDat,ivec2(0,i),0); vec3 d=p-A.xyz; float l2=dot(d,d); if(l2>A.w*A.w) continue; vec4 B=texelFetch(uDDat,ivec2(1,i),0),C=texelFetch(uDDat,ivec2(2,i),0); float up=dot(n,B.xyz),nd=abs(dot(d,B.xyz));
    if(C.z>0.&&up>-.2){ float r=sqrt(l2)/C.z,a=fract(C.w)*40.; vec2 dl=normalize(gW-vec2(dot(A.xyz,hT),dot(A.xyz,hU))+1e-4); hSoot=max(hSoot,smoothstep(1.,.12,r+.55*(nsl(dl*.31+a,2.)-.5)+.30*(nsl(gW*.21,1.)-.5))); }
    if(hN<HM&&up>.8&&nd<hNear){ hB[hN]=B; hC[hN]=C; hR[hN]=C.y>0.?texelFetch(uDDat,ivec2(3,i),0):vec4(0.); hO[hN]=vec2(dot(A.xyz-p,hT),dot(A.xyz-p,hU)); hN++; } }
}
// How deep the wall is gone at x (metres along and up from this pixel). m: 0 plaster, stone and concrete, 1 bricks, 2 a road.
float gone(vec2 x,int m){
  float z=0.; for(int i=0;i<hN;i++){ float R=hB[i].w; if(R<=0.) continue; vec2 e=x-hO[i]; float l=length(e); if(l>R*1.6) continue; float D=hC[i].x,sd=fract(hC[i].w); int kind=int(hC[i].w); vec2 w=gW+x;
    if(m==1&&R>.10){                               // bricks come out whole, or leave a stump behind; the mortar between two that are gone is gone too
      const vec2 sz=vec2(.215,.075); vec2 b=(gU+gS*x)/sz; float row=floor(b.y),sh=.5*mod(row,2.); vec2 id=vec2(floor(b.x+sh),row),mid=(vec2(id.x+.5-sh,row+.5)*sz-gU)*gS,f=vec2(fract(b.x+sh),fract(b.y)); float r=length(mid-hO[i])/R,h=h21(id+floor(sd*97.)),h2=h21(id+5.3); float d=0.;
      if(r<.72+.38*h){ d=.098+.012*h2; if(h2>.66) d*=.25+.75*smoothstep(.15,.75,(h>.5?f.x:1.-f.x)+.35*(nsl(w*2.3,0.)-.5)); }
      vec2 id2=floor(vec2(b.x*1.0+.37,b.y)),m2=(vec2(id2.x+.13,id2.y+.5)*sz-gU)*gS; float r2=length(m2-hO[i])/R+.25*(h21(id2+9.)-.5); if(r2<.56) d=.20+.012*h21(id2+2.);
      if(D>.24){ float r3=l/R+.35*(nsl(w*.9,1.)-.5); if(r3<.40) d=max(d,.20+(D-.20)*smoothstep(.40,.10,r3)+.05*nsl(w*2.7,0.)); }
      if(kind==3&&l/R+.30*(h-.5)<.58) d=9.;
      z=max(z,kind==3?d:min(d,D+.01)); continue; }
    float r=l/R; r+=R<.10?.7*(nsl(w*1.9+sd*9.,0.)-.5)+.3*(nsl(w*5.3,0.)-.5):.55*(nsl(w*(.16/max(R,.12))+sd*9.,0.)-.5)+.22*(nsl(w*(.6/max(R,.12))+sd*5.,0.)-.5); if(r>=1.) continue;
    float d=R<.10?max(D*.30*(1.-r),D*(1.+.8*step(r,.30))*smoothstep(.62,.25,r)):D*(1.-r*r)*(.62+.76*nsl(w*(.9/max(R,.2)),0.)); if(m==0&&R>.25) d=max(d,min(D,.035)*step(r,.93));      // the skin of render comes off with an edge
    if(m==2) d=max(d,min(D,.075)*smoothstep(1.,.90,r));                                                                   // so does a layer of asphalt
    if(kind==3&&r<.62) d=9.; z=max(z,d); }
  return z;
}
struct Wound{ vec3 alb; vec3 n; float rough,metal,ao,sun,deep; bool open; vec2 at; };      // deep: how far in the eye met something, 0 when the surface here is whole; open: it looks right through the wall, at `at` along and up
float edgeOf(vec2 x){ float r=9.; for(int i=0;i<hN;i++) if(hB[i].w>0.) r=min(r,length(x-hO[i])/hB[i].w); return r; }
Wound probe(vec3 alb,vec3 N,vec3 V,float rough,int m,float fg){
  Wound o=Wound(alb,N,rough,0.,1.,1.,0.,false,vec2(0.)); float big=0.,Dm=0.; for(int i=0;i<hN;i++) if(hB[i].w>0.){ float l=length(hO[i])/hB[i].w; if(l<2.) big=max(big,hB[i].w); if(l<1.6) Dm=max(Dm,int(hC[i].w)==3?THICK:hC[i].x+.03); }
  if(big<=0.) return o; float nv=max(dot(V,N),.10); vec2 k=vec2(-dot(V,hT),-dot(V,hU))/nv; k*=min(1.,3.2/max(length(k),1e-3)); float z0=gone(vec2(0.),m);
  float e=.0035+fg*.7;
  if(z0<=.0015){                                   // whole, but close to an edge: flakes of paint gone, cracks running outwards, rubble on a road
    float r=edgeOf(vec2(0.)); if(!hi||r>2.||big<.1) return o; float a=nsl(gW*.8,0.),b=nsl(gW*2.9+.4,0.);
    if(m<2){ float fl=smoothstep(.03,.0,(r-1.06)*big-.16*min(big,1.)*(a*.75+b*.45)+.02); if(fl>0.){ vec3 un=m==1?alb*1.22+.015:mix(alb,vec3(.40,.375,.34),.6)*(.8+.4*b); o.alb=mix(alb,un,fl*.85); o.n=bump(N,fl,-.004); } }
    for(int i=0;i<hN;i++) if(hB[i].w>.18){ vec2 d=-hO[i]; float l=length(d),an=atan(d.y,d.x)+.9*(nsl(gW*.33,1.)-.5)*min(1.,.6/l),n=7.+floor(fract(hC[i].w)*5.),t=an/6.2832*n,q=h11(floor(t+.5)+fract(hC[i].w)*31.),s=abs(fract(t-.5)-.5)/n*6.2832*l,w=.0045*(1.6-l/hB[i].w*.75); if(q>.35&&l<hB[i].w*(1.1+q)) o.alb*=1.-.85*smoothstep(w+fg,w*.4,s)*smoothstep(2.4,.9,l/hB[i].w); }
    if(m==2){ vec2 g=gW/.085,id=floor(g),c=h22(id+3.),f=fract(g)-.22-.56*c; float h=h21(id+1.7),s=.30*sqrt(max(0.,h-.30-.62*smoothstep(1.,1.9,r))),q=length(f*vec2(1.,.75+.5*c.x)); if(q<s){ o.alb=mix(vec3(.062),vec3(.24,.22,.19),step(.72,c.y))*(.7+.6*b); vec2 u=f/s; o.n=normalize(N*sqrt(max(.05,1.-dot(u,u)))+hT*u.x+hU*u.y); o.rough=.95; } else { o.alb*=1.-.45*smoothstep(s+.22,s,q)*step(.01,s); o.alb=mix(o.alb,vec3(.20,.18,.155),.35*smoothstep(1.7,1.,r)*(.4+b)); } }
    return o; }
  // the way in
  int ns_=hi?16:3; float z=0.,st=Dm/float(ns_),lo=0.; bool met=false; for(int s=0;s<ns_;s++){ z+=st; if(gone(k*z,m)<z){ met=true; break; } lo=z; }
  if(met){ float a=lo,b=z; for(int s=0;s<(hi?5:1);s++){ float c=(a+b)*.5; if(gone(k*c,m)<c) b=c; else a=c; } z=b; }
  vec2 x=k*z; o.deep=z; o.at=x; o.rough=.95;
  vec2 w=gW+x; float g=nsl(w*1.9,0.),g2=texture(uNoise,w*3.7).b,r=edgeOf(x);
  // steel in the concrete: a mesh of bars, bent and torn off in the middle
  if(hi&&m!=2&&big>.42){ float zb=m==1?.215:.085; if(z>zb+.012){ vec2 b=gW+k*zb; b+=.05*(vec2(nsl(b*.11,2.),nsl(b*.13+.4,2.))-.5); vec2 c=b/.21,id=floor(c+.5),f=(c-id)*.21; float rb=edgeOf(k*zb); bvec2 bar=bvec2(abs(f.x)<.0085&&rb>.36+.45*h11(id.x*1.7+sign(gW.y)),abs(f.y)<.0085&&rb>.30+.5*h11(id.y*2.3+7.)); if(bar.x||bar.y){ float u=(bar.x?f.x:f.y)/.0085; vec3 ax=bar.x?hT:hU; o.alb=mix(vec3(.17,.075,.035),vec3(.10,.09,.085),g)*(.8+.3*step(.5,fract((bar.x?b.y:b.x)/.012))); o.metal=.35; o.rough=.7; o.n=normalize(N*sqrt(max(.02,1.-u*u))+ax*u); o.ao=.75; o.deep=zb; return o; } } }
  if(!met&&Dm>=THICK-.001){ o.open=true; return o; }
  float dx=gone(x+vec2(e,0.),m)-gone(x-vec2(e,0.),m),dy=gone(x+vec2(0.,e),m)-gone(x-vec2(0.,e),m); vec2 gr=vec2(dx,dy)/(2.*e); float gl=length(gr); if(gl>3.5) gr*=3.5/gl; o.n=normalize(N+hT*gr.x+hU*gr.y);
  if(hi){ vec3 b=bump(N,g2*.7+g*.5,.006*(1.-smoothstep(.01,.05,fg))); o.n=normalize(o.n+(b-N)*.9); }
  // layers
  if(m==1){ const vec2 sz=vec2(.215,.075); vec2 b=(gU+gS*x)/sz; b.x+=.5*mod(floor(b.y),2.); float v=h21(floor(b)+3.),mo=max(step(fract(b.y),.13),step(fract(b.x),.05)); vec3 clay=mix(alb*1.5+vec3(.05,.018,.008),vec3(.40,.155,.085),.55)*(.62+.55*v)*(.75+.5*g2),mort=vec3(.36,.34,.31)*(.7+.5*g); o.alb=mix(clay,mort,z>.012?mix(mo,step(.62,g),.35):mo);
    if(z>.19) o.alb=mix(o.alb,mix(vec3(.27,.25,.225),vec3(.30,.14,.09),step(.63,nsl(w*1.1,0.)))*(.6+.7*g2),.8); }
  else if(m==0){ vec2 q=w/.042,id=floor(q),f=fract(q)-.5-.35*(h22(id)-.5); float pb=step(length(f*vec2(1.,1.3)),.16+.26*h21(id+4.)); vec3 con=mix(vec3(.37,.355,.33),alb*1.1,.22)*(.62+.75*g); o.alb=mix(con,mix(vec3(.22,.20,.18),vec3(.47,.43,.37),h21(id+9.)),pb*.75)*(.8+.4*g2); if(z<.04) o.alb=mix(o.alb,mix(vec3(.50,.475,.43),alb,.4)*(.75+.4*g),.7); }
  else { vec2 q=w/.055,id=floor(q),f=fract(q)-.5-.35*(h22(id)-.5); float pb=step(length(f),.20+.24*h21(id+4.)); vec3 tar=vec3(.034,.034,.036)*(.7+.9*g2),grav=mix(vec3(.145,.125,.10),vec3(.27,.25,.225),pb*h21(id+2.))*(.6+.6*g),dirt=vec3(.115,.082,.052)*(.6+.8*g); o.alb=mix(mix(tar,grav,smoothstep(.070,.085,z+.02*(g-.5))),dirt,smoothstep(.17,.24,z+.05*(g-.5))); }
  if(big<.10){ float rc=r+.35*(nsl(w*5.3,0.)-.5); o.alb=mix(mix(o.alb*1.15,vec3(.46,.42,.37)*(.7+.5*g),m==2?.25:.45),o.alb*.25,smoothstep(.48,.22,rc)); }
  // shade: the mouth lets in less light the deeper it goes, and the rim throws its shadow
  o.ao=1./(1.+2.6*z/max(.30*big,.05)); if(z<.03) o.ao=mix(1.,o.ao,z/.03);
  if(hi&&uSunCol.g>.002){ vec3 sl=vec3(dot(uSun,hT),dot(uSun,hU),dot(uSun,N)); if(sl.z>.02){ vec2 sk=sl.xy/sl.z; float s=1.; for(int i=1;i<=6;i++){ float zz=z*(1.-float(i)/6.5); if(gone(x+sk*(z-zz),m)<zz-.006){ s=0.; break; } } o.sun=s; } }
  return o;
}
// Broken glass at x: 1 where it is gone. crack: white lines in what is left; tilt: how the pieces lean, for the reflections.
float smash(vec2 x,float fw,out float crack,out vec2 tilt){
  crack=0.; tilt=vec2(0.); float hole=0.; for(int i=0;i<hN;i++){ float G=hC[i].y; if(G<=0.) continue; vec2 d=x-hO[i]; vec4 q=hR[i]; vec2 a=d-q.xz,b=q.yw-d; float ed=min(min(a.x,b.x),min(a.y,b.y)); if(ed<0.) continue; float sd=fract(hC[i].w),s7=sd*61.,l=length(d)+1e-5,an=atan(d.y,d.x);
    float n=7.+floor(sd*6.99),t=(an+.33*sin(2.*an+s7)+.20*sin(3.*an+s7*1.7))/6.2832*n+n,k=floor(t),f=t-k,k1=mod(k+1.,n),k0=mod(k,n);
    float r0=G*mix(.42,1.,h11(k0*1.31+s7))*(mod(k0,2.)<.5?1.:.78),r1=G*mix(.42,1.,h11(k1*1.31+s7))*(mod(k1,2.)<.5?1.:.78),re=1./mix(1./r0,1./r1,f);
    float tooth=0.; if(G>.4||hC[i].x>.5){ bool fl=min(a.y,b.y)<min(a.x,b.x); float s=(fl?gW.x+x.x:gW.y+x.y)/.13+s7+(fl?0.:7.),ti=floor(s),tf=fract(s),h=h11(ti*1.7+s7),pk=.2+.6*h11(ti+3.3); tooth=(.012+.20*h*h*h+(ti-3.*floor(ti/3.)<.5?.05:0.))*(tf<pk?tf/pk:(1.-tf)/(1.-pk))*min(1.,G*2.); float cor=max(0.,.22-min(a.x,b.x)-min(a.y,b.y)); tooth=max(tooth,cor*step(.4,h11(s7+step(0.,a.x-b.x)*2.+step(0.,a.y-b.y)))); }
    if(l<re&&ed>tooth){ hole=1.; continue; }
    if(!hi||fw>.02) continue; float ss=min(f,1.-f)/n*6.2832*l,near_=f<.5?k0:k1,L=G*(1.25+1.9*h11(near_+s7*3.)); if(G<.16) L=max(L,.10+.32*h11(near_*2.1+s7)); float w=.0009+fw*.6,c=smoothstep(w*1.7,w*.3,ss)*step(l,L);
    float rg=0.; for(int j=1;j<4;j++){ float rj=mix(r0,r1,f)*(1.+float(j)*.55+.35*h11(k0+float(j)*5.+s7)); rj/=mix(1.,cos(3.1416/n)/cos((f-.5)*6.2832/n),.9); if(rj<L*.9&&h11(k0*3.+float(j)+s7)>.30) c=max(c,smoothstep(w*1.6,w*.3,abs(l-rj))*.8); rg+=step(rj,l); }
    c=max(c,smoothstep(.004+fw,.0,l<re?tooth-ed:l-re)*step(-.002,l-re)*.9);       // the cut edge shines
    crack=max(crack,c*smoothstep(.02,.006,fw)); if(l<L*1.05||tooth>ed) tilt=(h22(vec2(k0+s7,rg+3.))-.5)*.10; }
  return hole;
}
