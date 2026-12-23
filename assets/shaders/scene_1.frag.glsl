in vec3 vP; in vec4 vN; in vec2 vUV; in vec4 vC; flat in int vId;
#ifdef P_BASE
in vec3 vB; in vec3 vK;                           // cars: the point on the undamaged body, and how much the skin there is squeezed
float fold(float x){ x=abs(fract(x)-.5)*2.; return x*x*1.7+x*.3-1.; }
vec4 folds(vec3 p){ float s=p.z*.9+p.y*1.15,w=sin(s*1.7+p.x*2.9)*.30+sin(p.x*4.7-s*3.1+1.)*.17,u=.5+.5*sin(p.x*2.3-s*3.7+w*3.),v=1.-.75*u; return vec4(fold(p.x*1.7+s*.95+w)*(.35+.65*u),fold(p.x*2.1-s*1.4-w*.8+.3)*v,fold(p.x*4.3+s*2.7+w*2.+.1)*(1.-abs(u*2.-1.)*.6),fold(s*2.3+p.x*.5+w)*(.4+.6*v)); }      // the same as in the vertex shader
float crease(vec4 f,vec3 k){ return k.x*(.085*f.x+.075*f.y+.022*f.z)+k.y*(.085*f.w+.04*f.y)+k.z*(.03*f.x+.03*f.y); }
#endif
layout(location=0) out vec4 oC;                    // alpha: how strongly wet ground here mirrors the screen, picked up by the reflection pass
uniform sampler2DArray uAtlas; uniform sampler2D uRefl,uWear,uWords; uniform sampler2DArrayShadow uShadow; uniform float uPlane;
#ifdef LOW
const bool hi=false;
#else
const bool hi=true;
#endif
#define ENV(d,r) envAt(d,r,vP.y)
vec4 out_(vec3 c,float a){ c=min(c,vec3(48.)); return vec4(fogged(c.r+c.g+c.b<150.?c:vec3(0.),vP),a); }      // what leaves the shader: neither a glint near infinity nor a sliver of a triangle with no direction may get into the smaller copies of the picture
float ns(vec2 p){return texture(uNoise,p).r;}

float shadowTap(vec3 t,float c,mat2 R){
  const vec2 K[8]=vec2[8](vec2(-.32,-.94),vec2(.52,-.68),vec2(.96,-.1),vec2(.46,.52),vec2(-.15,.95),vec2(-.72,.45),vec2(-.85,-.32),vec2(.08,-.12));
  float r=0.; const float px=1./2048.; for(int i=0;i<8;i++) r+=texture(uShadow,vec4(t.xy+R*K[i]*px,c,t.z)); return r/8.;
}
float shadowAt(vec3 p,vec3 n){                     // four cascades, each fading into the next near its edge
  float an=h21(gl_FragCoord.xy)*6.283,r=1.,k=1.; mat2 R=mat2(cos(an),sin(an),-sin(an),cos(an));
  for(int c=0;c<4;c++){
    vec3 q=p+n*(c==0?.025:c==1?.06:c==2?.20:.80),t=(uSh[c]*vec4(q,1.)).xyz*.5+.5; vec2 e=abs(t.xy-.5); float m=max(e.x,e.y); if(m>.49||t.z>=1.) continue;
    float s=shadowTap(vec3(t.xy,t.z-(c<3?.0005:.0002)),float(c),R*(c==0?1.8:c==1?1.3:1.1)); r=k<1.?mix(s,r,k):s; if(k<1.||m<.44) return r; k=1.-smoothstep(.44,.49,m);
  }
  return r;
}
vec3 bump(vec3 n,float h,float k){                 // perturb a normal from a scalar height, using screen derivatives
  vec3 dx=dFdx(vP),dy=dFdy(vP); vec3 r1=cross(dy,n),r2=cross(n,dx); float det=dot(dx,r1);
  vec3 g=sign(det)*(dFdx(h)*r1+dFdy(h)*r2); return normalize(abs(det)*n-g*k);
}
// Repeating line of half width w (in periods) that fades to its average once a period is smaller than a pixel.
float pline(float x,float w,float f){ f=max(f,1e-4); float d=abs(fract(x-.5)-.5); return mix(clamp((min(d+f*.5,w)-max(d-f*.5,-w))/f,0.,1.),min(2.*w,1.),smoothstep(.35,1.1,f)); }
float above(float e,float x,float f){ return clamp((x-e)/max(f,1e-4)+.5,0.,1.); }     // step() softened over the pixel footprint f
float inside(vec2 q,vec2 lo,vec2 hi,vec2 f){ vec2 k=clamp((min(q+f*.5,hi)-max(q-f*.5,lo))/f,0.,1.); return k.x*k.y; }      // share of the pixel that a rectangle covers
float bar(float x,float c,float w,float f){ return clamp((min(x+f*.5,c+w)-max(x-f*.5,c-w))/f,0.,1.); }
vec3 desat(vec3 c,float s){ return mix(vec3(lum(c)),c,s); }
vec3 ambient(vec3 n,float y){                      // sky above, glow from the sun side, light bounced off sunny walls. Down in a street less sky shows, and more of what arrives has been thrown from wall to wall, which makes it warmer
  vec3 sf=normalize(vec3(uSky.x,0.,uSky.z)+1e-5); vec3 a=mix(uPal[9].rgb,uPal[8].rgb,n.y*.5+.5)+uPal[10].rgb*max(dot(n,sf),0.)+uPal[11].rgb*max(-dot(n,sf),0.); float open_=smoothstep(-.5,24.,y+n.y*4.);
  return a*mix(vec3(1.),vec3(1.42,1.33,1.20),uPal[16].w)*mix(mix(vec3(.80),vec3(1.08,.96,.82),uPal[16].w),vec3(1.),open_); }

// ---- standing water ----
#if defined(P_GROUND)||defined(P_RICH)
vec3 mirror(vec2 g){                               // half-resolution mirror image, four taps to smooth its edges
  vec2 u=gl_FragCoord.xy/uRes+g,e=1./vec2(textureSize(uRefl,0)); return .25*(texture(uRefl,u+e*vec2(.75,.3)).rgb+texture(uRefl,u+e*vec2(-.3,.75)).rgb+texture(uRefl,u-e*vec2(.75,.3)).rgb+texture(uRefl,u-e*vec2(-.3,.75)).rgb);
}
vec3 puddle(vec2 p){                               // the skate block's own puddles. x: damp ground, y: water cover, z: depth
  if(max(abs(p.x)-92.,abs(p.y-20.)-62.)>0.) return vec3(0.); float L=-9.; for(int i=0;i<uNPud;i++){ vec4 q=uPud[i]; if(q.z>.1) L=max(L,1.-length((p-q.xy)/vec2(1.,q.w))/q.z); }
  if(L<-.7) return vec3(0.);
  L+=(nsl(p*.13,3.)-.5)*.75+(nsl(p*.43+.3,2.)-.5)*.34-.08;
  return vec3(smoothstep(-.42,.02,L)*(.75+.5*nsl(p*.9,2.)),smoothstep(.0,.11,L),clamp(L*2.2,0.,1.));
}
vec2 waves(vec2 p,float k0){                       // slope of a few crossing wavelets
  vec2 g=vec2(0.); float ph=nsl(p*.21,3.)*9.; for(int i=0;i<5;i++){ float f=float(i),a=f*2.4+.7,k=k0*(1.+f*.62); vec2 d=vec2(cos(a),sin(a)); g+=d*cos(dot(p,d)*k+uTime*sqrt(9.8*k)*.55+ph)/(1.+f*.35); } return g;
}
vec2 wakeRings(vec2 p){ vec2 g=vec2(0.); for(int i=0;i<8;i++){ vec4 q=uRip[i]; if(q.w<=0.) continue; vec2 dv=p-q.xy; float r=length(dv),x=(r-q.z*.95)/(.07+q.z*.05); g+=dv/(r+.02)*sin(x*3.)*exp(-x*x*.35)*q.w*q.w; } return g; }
#endif

// ---- rooms behind glass ----
#if defined(P_WALL)||defined(P_RICH)
vec3 pack(float h){                                // printed packaging: a handful of ink colours rather than a rainbow
  const vec3 K[10]=vec3[10](vec3(.52,.07,.05),vec3(.62,.44,.09),vec3(.60,.57,.50),vec3(.07,.14,.36),vec3(.09,.27,.12),vec3(.58,.24,.06),vec3(.25,.15,.08),vec3(.55,.48,.36),vec3(.10,.30,.34),vec3(.44,.10,.16)); return desat(K[int(fract(h)*9.99)],.88);
}
// Light of a lit room by its hash: mostly warm bulbs, some tubes, a few televisions.
vec3 bulb(float r,float office){ vec3 c=mix(mix(vec3(1.0,.62,.31),vec3(1.0,.80,.54),h11(r*31.)),vec3(.80,.94,.98),step(1.-.22-.45*office,h11(r*53.))); float tv=step(.955,h11(r*71.))*(1.-office); return mix(c,vec3(.34,.50,.95)*(.65+.35*h11(floor(uTime*3.+r*90.)+r)),tv); }
// A box room seen from its window at p (x, y across the opening, z into the building) along d. r: its hash, lit: 0 dark, 1 lights on.
vec3 roomAt(vec3 p,vec3 d,vec3 room,float r,float lit,float office){
  vec3 inv=1./(max(abs(d),vec3(1e-4))*(step(vec3(0.),d)*2.-1.)),t=max(-p*inv,(room-p)*inv); t.z=(room.z-p.z)*inv.z; float k=min(t.x,min(t.y,t.z)); vec3 h=p+d*k,c=mix(vec3(.52,.44,.34),vec3(.36,.42,.42),h11(r*91.)); c=mix(c,vec3(.58,.58,.55),office); float gl=0.;
  if(k==t.z){ c*=.85; vec2 f=abs(h.xy-vec2(room.x*(.3+.4*h11(r*7.)),1.7)); if(f.x<.42&&f.y<.30&&office<.5) c=mix(vec3(.30,.13,.09),vec3(.10,.17,.24),h11(r*13.)); c*=1.-.6*step(h.y,.82)*step(abs(h.x-room.x*.5),.9); if(office>.5) c*=1.-.45*step(h.y,1.35)*step(.3,fract(h.x*.62+r)); }
  else if(k==t.y){ if(h.y>1.6){ c=vec3(.66,.62,.54); if(office>.5){ vec2 g=abs(fract(vec2(h.x/1.6,h.z/1.9))-.5); gl=step(g.x,.36)*step(g.y,.07); } else gl=smoothstep(.20,.13,length(h.xz-room.xz*.5)); } else c=vec3(.20,.13,.08); }
  else c*=1.-.5*step(h.y,.75+.9*h11(r*3.))*step(abs(h.z-room.z*.55),.7);
  vec3 b=bulb(r,office); return c*(b*uGain*lit*(.30+.62*smoothstep(.3,3.2,h.y))*exp(-h.z*.10)+vec3(.10,.12,.16)*uPal[16].w*exp(-h.z*.22)*(1.-h.z*.12))+b*gl*lit*uGain*1.5;
}
#endif
#ifdef P_WALL
float glint(){ return 1.+1.5*uNight*smoothstep(150.,1100.,distance(vP,uCam)); }      // lit windows read brighter against the dark from afar, as they do to the eye
// The glass of one window: q runs over the opening from lo to up (metres), id its hash, V3 the view in wall space (z inwards). Rooms up close, a flat average far away.
vec3 windowCol(vec2 q,vec2 lo,vec2 up,float r,vec3 d,vec3 N,vec3 V,float sh,float fw,float lit,float office,float far){
  vec2 cq=clamp((q-lo)/(up-lo),0.,1.); float near=1.-smoothstep(.03,.09,fw); vec3 b=bulb(r,office)*glint(),in_=mix(vec3(.028,.032,.042)*uPal[16].w,b*uGain*.36,lit);
  if(near>0.&&hi) in_=mix(in_,roomAt(vec3(q.x+1.6,q.y,0.),d,vec3(3.2,3.35,office>.5?7.:4.),r,lit,office),near);
  float bl=h11(r*37.),ty=h11(r*61.),m; vec3 day=ambient(N,vP.y)*.36+uSunCol*max(dot(N,uSun),0.)*sh*.42,bc; vec3 back=b*uGain*lit*(office>.5?.20:.30);
  if(office>.5){ m=above(1.-bl*bl*.95,cq.y,fw)*step(.25,ty); bc=vec3(.60,.60,.56)*mix(.55+.45*smoothstep(0.,.4,abs(fract(q.y/.055)-.5)*2.),.80,smoothstep(.012,.035,fw)); }      // venetian blinds, down by different amounts
  else if(ty>.55){ m=step(.34,bl)*above(.24+.05*bl,abs(cq.x-.5),fw); bc=mix(vec3(.60,.56,.47),mix(vec3(.42,.47,.48),vec3(.36,.20,.15),step(.7,h11(r*17.))),h11(r*5.))*(.72+.28*sin(q.x*70.+sin(q.y*2.)*.6)*(1.-smoothstep(.01,.04,fw))); }      // curtains
  else { m=step(.22,bl)*above(.92-bl*.62,cq.y,fw); bc=mix(vec3(.62,.58,.48),vec3(.50,.52,.50),h11(r*5.)); }                                                                       // roller shades
  in_=mix(in_,bc*(day+back),m);
  vec3 mean=mix(mix(vec3(.030,.034,.044)*uPal[16].w,b*uGain*.33,lit),vec3(.5,.48,.42)*(day+back),.33); return mix(in_,mean,far);
}
#endif
#ifdef P_RICH
// A shelf bay seen face on: groups of repeated products, shelf boards with a price strip, dark gaps.
vec3 shelves(vec2 q,float rh,float seed,float f,float gaudy){
  float row=floor(q.y/rh), y=fract(q.y/rh), fy=f/rh, gx=q.x/.42+row*.37; float gi=floor(gx); vec2 id=vec2(gi+seed*17.,row); float hh=h21(id),h2=h21(id+41.3),u=mix(.055,.14,h2),x=fract(q.x/u);
  vec3 c=mix(vec3(.46,.40,.31)*(.6+.6*h2),pack(mix(h11(floor(hh*3.)+seed*37.),hh,step(.72,h2))),step(h21(id+7.),.45+.5*gaudy));      // most goods in a shop share three colours of its own
  float near=1.-smoothstep(.03,.10,f), top=mix(.52,.86,h21(id+3.1));
  float item=(1.-above(top,y,fy))*mix(1.,.72+.28*smoothstep(.0,.18,min(x,1.-x)),near)*step(.06,h2); c*=1.-.35*near*above(.35*top,y,fy)*(1.-above(.62*top,y,fy))*step(.5,h21(id+19.));
  vec3 b=mix(vec3(.030,.026,.022),c*(.55+.45*y/top),item); return mix(b,mix(vec3(.62,.60,.54),vec3(.45,.10,.06),step(.8,h21(id+5.))),(1.-above(.075,y,fy))*.8*mix(.6,1.,near));
}
// A dressed shop behind its window; the trade follows from the position along the street.
vec3 rail_(vec2 q,float seed,float f,vec3 wall){      // clothes on a rail, folded things on the board above
  float g=q.x/.085,id=floor(g),lo=.52+.34*h11(floor(id*.13)+seed); vec3 c=pack(h11(floor(id*.34)+seed*9.))*(.50+.60*mix(fract(g+.18*sin(q.y*7.+id)),.5,smoothstep(.02,.07,f)));
  c=mix(wall,c,step(lo,q.y)*step(q.y,1.52)*step(.10,h11(id+seed))); c=mix(c,vec3(.55),(1.-smoothstep(.0,.012+f,abs(q.y-1.60)))); return q.y>1.78&&q.y<2.3?shelves(q-vec2(0.,1.78),.26,seed+5.,f,.5):c;
}
vec3 interior(vec3 N,vec3 V,vec2 uv,float dist,float fw,float sh){
  vec3 R=normalize(cross(vec3(0,1,0),N)+vec3(1e-5,0.,0.)),d=vec3(dot(-V,R),-V.y,max(dot(V,N),.03)); vec3 sl=vec3(dot(uSun,R),uSun.y,-dot(uSun,N));
  float si=floor(uv.x/25.2),i=mod(si,14.); vec3 p=vec3(uv.x-si*25.2,uv.y,0.); float sd=h11(si+4.7),D=5.4+1.8*sd;
  vec3 tone=mix(vec3(1.0,.90,.74),vec3(.84,.96,1.0),step(.45,h11(si*3.+.2))); bool cool=i==3.||i==7.; float vr=i==4.||i==10.||i==11.||i==2.||i==8.?mod(floor(si/14.),4.):0.; if(cool) tone=vec3(.74,.90,1.05);
  bool records=i==1.,food=i==2.||i==8.,net=i==3.,skate=i==5.,wash=i==7.,cuts=i==12.,desk=i==6.||i==9.||i==13.; float gaudy=i==11.?1.:i==10.?.25:.6;
  vec3 wall=mix(vec3(.46,.42,.35),.30+.22*cos(6.28*(h11(si*7.7)*.35+vec3(0.,.12,.25))),.55); if(net) wall=vec3(.07,.08,.15); if(cuts) wall=vec3(.50,.52,.52);
  float tb=D/d.z,ty=d.y>0.?(3.0-p.y)/d.y:-p.y/min(d.y,-1e-4),tx=d.x<0.&&p.x>2.6?(2.6-p.x)/min(d.x,-1e-4):1e4; float k=min(tb,min(ty,tx)); vec3 h=p+d*k,c; float glow=0.;
  float f=fw*(dist+k)/dist;
  if(k==tb){ vec2 q=h.xy; c=wall;                  // back wall, dressed for the trade
    if(records){ vec2 g=q/.36; vec2 id=floor(g); vec2 e=abs(fract(g)-.5); vec3 s=pack(h21(id+si))*mix(.35,1.2,h21(id+9.)); s=mix(s,pack(h21(id+27.)),step(length(fract(g)-.5),.2)); c=mix(wall,s,(1.-above(.43,max(e.x,e.y),f/.36))*step(1.0,q.y)*(1.-above(2.52,q.y,f))); if(q.y<1.) c=shelves(q,.33,sd,f,.9); }
    else if(skate){ float g=q.x/.27; vec2 e=vec2(abs(fract(g)-.5)*.27,abs(q.y-1.75)); float dk=length(max(vec2(e.x,e.y-.30),0.))-.095; vec3 s=pack(h11(floor(g)*1.7+si)); s=mix(s,pack(h11(floor(g)*3.1+4.)),step(abs(q.y-1.75),.14)); c=mix(wall,s,smoothstep(f,0.,dk)); if(q.y<1.05) c=shelves(q,.35,sd,f,.4); }
    else if(food&&vr==1.){ vec2 g=vec2(q.x/1.15,q.y); vec2 id=vec2(floor(g.x),3.),e=abs(vec2((fract(g.x)-.5)*1.15,q.y-1.72)); float fr=max(e.x-.20-.12*h21(id+si),e.y-.27); c=mix(pack(h11(si*8.7)),vec3(.48,.34,.22),.55)*.85; c=mix(c,mix(pack(h21(id+sd))*(.4+.7*fract(q.x*1.3+q.y)),vec3(.52,.40,.20),step(-.045,fr)),step(fr,0.));      // a dining room: panelling and pictures
      if(q.y<1.) c=vec3(.19,.105,.055)*(1.-.4*step(.93,fract(q.x/.45))*(1.-smoothstep(.02,.05,f)))*(q.y>.93?1.7:1.); }
    else if(food&&vr==3.){ float x=q.x/.115,b=floor(x),r=floor(q.y/.40),y=fract(q.y/.40),a=h21(vec2(b+si*3.,r)),bw=y<.42+.12*a?.34:.12; c=vec3(.17,.09,.05); if(q.y>1.2&&q.y<2.4){ c=vec3(.95,.52,.20)*(.45+.55*y); glow=.55; float s=step(y,.62+.18*a)*step(.12,a)*mix(step(abs(fract(x)-.5),bw),.55,smoothstep(.03,.08,f)); c=mix(c,mix(vec3(.05,.10,.04),vec3(.22,.07,.02),h21(vec2(b,r+9.)))*(.6+a),s); glow*=1.-s; if(y<.07){ c=vec3(.10,.055,.03); glow=0.; } } }      // a bar: bottles in front of a lit wall
    else if(food){ if(q.y>1.75&&q.y<2.5){ vec2 g=vec2(fract(q.x/1.3),(q.y-1.75)/.75); glow=step(.03,g.x)*step(g.x,.97); c=mix(mix(vec3(.75,.70,.58),vec3(.12,.11,.10),step(.5,h11(si*2.3))),pack(h11(si*5.1)),step(.8,g.y)); float tx1=step(.45,h21(vec2(floor(q.x/.05),floor(g.y*9.))))*step(.3,fract(g.y*9.))*step(g.y,.78); c=mix(c,vec3(.90,.86,.74)-c*.98,.75*mix(tx1,.35,smoothstep(.02,.06,f))); } else if(q.y<1.75){ vec3 tile=sd<.3?vec3(.42,.42,.40):mix(pack(h11(si*8.7)),vec3(.50,.47,.40),.35); c=mix(tile*(1.-.3*max(step(.92,fract(q.x/.2)),step(.92,fract(q.y/.2)))*(1.-smoothstep(.01,.03,f))),vec3(.10,.10,.10),step(abs(fract(q.x/1.7)-.5),.32)*step(.7,q.y)*step(q.y,1.5)); if(abs(fract(q.x/1.7)-.5)<.25&&q.y>.95&&q.y<1.1) { c=vec3(1.0,.42,.10); glow=.8; } } }
    else if(net){ c=wall*(.7+.6*q.y/3.); vec2 g=vec2(fract(q.x/2.4)-.5,q.y-2.); glow=step(length(g*vec2(2.4,1.)),.34)*step(.27,length(g*vec2(2.4,1.))); c=mix(c,vec3(.15,.75,.85),glow); }
    else if(wash){ vec2 g=vec2(fract(q.x/.74)-.5,q.y-(q.y>1.05?1.55:.52)); vec2 e=abs(g)*vec2(.74,1.); float r=length(g*vec2(.74,1.)); c=q.y<2.1?mix(vec3(.55,.57,.58),vec3(.60),step(r,.24)):wall; c=mix(c,vec3(.035,.05,.06),step(r,.19)); c*=1.-.6*step(.345,e.x); }
    else if(cuts){ vec2 e=abs(vec2(fract(q.x/1.8)-.5,(q.y-1.65)/1.8))*1.8; c=mix(wall,vec3(.20,.24,.27)+.12*step(.3,fract((q.x+q.y)*.9)),step(e.x,.55)*step(e.y,.55)); if(q.y<.95&&q.y>.8) c=vec3(.10,.08,.07); }
    else if(i==0.){ if(q.y<2.15){ float g=fract(q.x/.78); c=shelves(q,.36,sd,f,1.)*vec3(1.1,1.25,1.4); glow=.45; c=mix(c,vec3(.10,.10,.11),step(abs(g-.5),.5)*step(.455,abs(g-.5))); } else if(q.y<2.45){ c=vec3(.55,.05,.05); glow=.5; } }
    else if(desk&&i!=9.){ vec2 g=q/vec2(.24,.30); vec2 id=floor(g),e=abs(fract(g)-.5); c=mix(wall*.8,pack(h21(id+si)),step(max(e.x*1.2,e.y),.34)*step(1.,q.y)*step(q.y,2.4)*step(.2,h21(id+2.))); }
    else if(vr==1.) c=rail_(q,sd,f,wall);
    else if(vr==2.){ vec2 g=q/vec2(.72,.62)+vec2(0.,.12); vec2 id=floor(g),e=abs(fract(g)-.5)*vec2(.72,.62); float fr=max(e.x-.16-.12*h21(id+si),e.y-.20); c=mix(wall,mix(pack(h21(id+sd))*(.5+.7*fract(q.x*1.3+q.y)),vec3(.62,.56,.42),step(-.035,fr)),step(fr,0.)*step(1.,q.y)*step(q.y,2.6)); if(q.y<.95) c=shelves(q,.31,sd,f,gaudy); }
    else c=q.y<2.3?shelves(q,.36,sd,f,gaudy):wall;
    c*=mix(1.,.45,smoothstep(1.6,3.,abs(fract(q.x/6.3+sd)-.5)*6.3)*.6); }
  else if(k==ty){ if(d.y>0.){ c=vec3(.34,.33,.30); vec2 g=vec2(fract(h.x/1.9)-.5,fract(h.z/1.7)-.5); float s=smoothstep(.42+f,.40,abs(g.x))*(1.-smoothstep(.045,.05+f,abs(g.y))); glow=s*2.6; c=mix(c,vec3(1.),s); }
    else { vec2 g=floor(h.xz/.4); c=mix(vec3(.24,.21,.17),vec3(.33,.30,.26),mod(g.x+g.y,2.)*step(f,.2)*step(.35,sd)); } }
  else c=h.y<2.2&&!net&&!cuts&&!food?(vr==1.?rail_(h.zy,sd+3.,f,wall*.8):shelves(h.zy,.36,sd+3.,f,gaudy)):wall*.8;
  // an island or counter part way in gives the parallax that sells the depth
  float zc=desk||food?2.1:2.5,hc=food||desk?1.08:net?1.2:records?.98:wash?.55:cuts?1.15:1.38, tc=zc/d.z; vec3 q=p+d*tc; float px=net?1.15:cuts?1.8:desk||food?30.:3.1, gx=fract(q.x/px), gw=net||cuts?.62:desk||food?1.:.72; bool dine=food&&vr==1.,bar_=food&&vr==3.; if(dine){ px=1.75; gx=fract(q.x/px); }
  if(tc<k&&q.y<hc&&gx<gw){ float ff=fw*(dist+tc)/dist,gl=0.; vec2 u=vec2(gx*px,q.y); vec3 ci=vec3(.03); bool on=true;
    if(net){ vec2 e=abs(vec2(u.x-.36,q.y-.98)); if(q.y>.74){ on=max(e.x-.21,e.y-.18)<0.; ci=vec3(.42,.40,.35); if(e.x<.165&&e.y<.13){ ci=mix(vec3(.10,.30,.75),vec3(.35,.70,.90),h21(vec2(floor(q.x/px),floor(uTime*.4)))); gl=1.4; } } else if(q.y>.70) ci=vec3(.34,.24,.15); }
    else if(cuts){ float e=abs(u.x-.5); on=q.y>.45?e<.24:e<.09; ci=q.y>.45?vec3(.30,.03,.025):vec3(.45); }
    else if(records) ci=q.y>.70?mix(pack(h11(floor(q.x/.05)+si)),vec3(.32,.24,.17),smoothstep(.02,.06,ff)):vec3(.20,.13,.075)*(q.y<.12?.3:1.);
    else if(dine){ float tx_=abs(u.x-.54),cx=abs(u.x-1.40); bool tb_=tx_<.52&&q.y<.78&&(q.y>.50||tx_<.05); on=tb_||(cx<.19&&q.y<.95&&(q.y>.42||cx>.155)); ci=!tb_?vec3(.17,.09,.05)*(.75+.5*step(.12,fract(u.y/.11))):q.y>.50?mix(vec3(.60,.56,.48),pack(h11(si*3.9)),.55*step(.5,fract(q.x/.13))*step(ff,.08))*(q.y>.74?1.15:.8):vec3(.05); }
    else if(bar_) ci=q.y>1.02?vec3(.42,.24,.12):vec3(.20,.11,.06)*(1.-.45*step(.94,fract(q.x/.6)))*(q.y<.12?.4:1.);
    else if(food||desk){ ci=q.y>1.02?vec3(.50,.48,.44):mix(pack(h11(si*3.9)),vec3(.42,.40,.36),desk?.8:step(.6,sd)); if(q.y>.55&&q.y<1.&&food){ ci=mix(vec3(.10,.09,.08),vec3(.62,.40,.16),step(h21(vec2(floor(q.x/.28),1.)),.75)*step(abs(fract(q.x/.28)-.5),.4)*step(q.y,.78)); gl=.4; } ci*=q.y<.1?.3:1.; }
    else if(wash) ci=vec3(.52,.24,.05)*(q.y>.42?1.:.12);
    else if(vr==1.){ ci=rail_(vec2(q.x,q.y+.22),sd+1.,ff,vec3(.03)); on=q.y>.3; } else ci=shelves(vec2(q.x,q.y+.02),.34,sd+1.,ff,gaudy);
    if(on){ c=ci; glow=gl; h=q; k=tc; } }
  if(dine&&tc<k&&q.y>1.9&&q.y<3.&&abs(gx*px-.54)<(q.y>2.12?.012:.09+.55*(2.12-q.y))){ c=q.y>2.12?vec3(.04):vec3(1.,.66,.30); glow=q.y>2.12?0.:1.5; h=q; k=tc; }      // a lamp over every table
  // goods in the window itself, standing on the sill in daylight
  if(!net&&!wash&&!cuts&&!dine&&!bar_){ float tw=.42/d.z; vec3 w=p+d*tw; float g=w.x/.62; vec2 id=vec2(floor(g),si); float a=h21(id),bw=mix(.10,.24,h21(id+3.)),bh=.62+mix(.12,.50,h21(id+5.)); if(tw<k&&a>.42&&w.y<bh&&abs(fract(g)-.5)*.62<bw){ vec2 e=vec2(abs(fract(g)-.5)*.62/bw,(w.y-.6)/(bh-.6)); c=pack(h21(id+8.)); c=mix(c,pack(h21(id+13.)),step(.42,e.y)*step(e.y,.74)*step(e.x,.78)); c*=.75+.25*e.y; h=w; k=tw; glow=0.; } }
  float sy=h.y+uSun.y*h.z/max(-sl.z,.05); float beam=sl.z<0.&&h.z>.05?step(.62,sy)*step(sy,2.7)*sh:0.; if(h.z<.05) beam=0.;
  vec3 light=tone*uGain*(.34+.50*smoothstep(-.2,3.,h.y))*mix(1.,.66,h.z/D)+vec3(.24,.26,.30)*uPal[16].w*exp(-h.z*.9)+uSunCol*beam*.42; return c*(light+tone*uGain*glow*.80);
}
// ---- moving pictures on the big screens. u: 0..1 each way, a: width over height ----
float word(vec2 q,float k,float w){ q=q/vec2(w,w*.25)+.5; if(min(q.x,q.y)<0.||max(q.x,q.y)>1.) return 0.; return texture(uWords,vec2((mod(k,4.)+q.x)*.25,.25+(floor(k*.25)+1.-q.y)*.125)).r; }       // printed word k centred on the origin, w wide and a quarter as high
float ticker(float x,float y,float row,float sp){ return y<0.||y>1.?0.:texture(uWords,vec2(fract(x/32.+uTime*sp),(row+1.-y)/16.)).r; }    // x in letter heights
float blob(vec2 p,vec2 c,vec2 r){ return length((p-c)/r)-1.; }
float seg(vec2 p,vec2 a,vec2 b,float w){ vec2 e=b-a; return length(p-a-e*clamp(dot(p-a,e)/dot(e,e),0.,1.))-w; }
float dancer(vec2 p,float b){                    // distance to a figure dancing on the spot; b: the beat
  float s=sin(b),k=abs(sin(b*.5)),z=.05*s; vec2 h=vec2(z,-.06+.03*k),sl=h+vec2(-.085-z,.20),sr=h+vec2(.085-z,.20),el=sl+vec2(-.13,.05+.10*s),er=sr+vec2(.13,.05-.10*s),kl=h+vec2(-.12-.04*s,-.16+.05*k),kr=h+vec2(.12-.05*s,-.17),fl=vec2(-.15,-.40+.06*max(s,0.)),fr=vec2(.14,-.40+.06*max(-s,0.));
  float d=min(blob(p,h+vec2(-z*.6,.33),vec2(.070,.085))*.07,seg(p,h+vec2(0.,.02),h+vec2(-z*.8,.17),.090)); d=min(d,min(seg(p,h,kl,.066),seg(p,h,kr,.066))); d=min(d,min(seg(p,kl,fl,.048),seg(p,kr,fr,.048))); d=min(d,min(seg(p,fl,fl+vec2(-.05,-.005),.034),seg(p,fr,fr+vec2(.05,-.005),.034)));
  d=min(d,min(seg(p,sl,el,.038),seg(p,sr,er,.038))); return min(d,min(seg(p,el,el+vec2(.02+.05*s,.15),.030),seg(p,er,er+vec2(-.02+.05*s,.14),.030)));
}
vec3 screenCol(int ch,vec2 u,float a,float seed){
  vec2 p=(u-.5)*vec2(a,1.); float t=uTime,m=min(a,1.); vec3 c=vec3(0.); p/=m;
  if(ch==0){ vec2 q=vec2(u.x*a,fract(u.y*3.)); float r=floor(u.y*3.); float s=ticker(q.x*3.*1.3,(q.y-.16)*1.45,r,.010+.004*r); vec3 k=r<.5?vec3(1.,.55,.06):r<1.5?vec3(.95,.16,.10):vec3(.25,.95,.35); c=vec3(.012)+k*s; }
  else if(ch==1){ float b=floor(u.x*7.); c=vec3(step(b,1.)+step(4.,b)*step(b,5.),step(b,3.),1.-mod(b,2.)); c=u.y<.25?vec3(.03+.9*step(.4,u.x)*step(u.x,.6)):c*.75; c=mix(c,vec3(1.),smoothstep(.02,.0,abs(u.y-fract(t*.21)))*.5); }
  else if(ch==2){ float g=.5+.5*sin(t*.8); c=mix(vec3(.55,.02,.02),vec3(.95,.12,.03),u.y+.25*sin(p.x*3.+t)); vec2 q=p*mat2(cos(.12*sin(t)),sin(.12*sin(t)),-sin(.12*sin(t)),cos(.12*sin(t))); float w=.115-.055*smoothstep(.02,.20,q.y)+.02*smoothstep(-.10,-.25,q.y); float b=max(abs(q.x)-w,abs(q.y+.02)-.36); float sh=.35+.65*smoothstep(-w,w,q.x)*smoothstep(w,.2*w,q.x)*1.4; vec3 gl=vec3(.20,.06,.02)*sh+vec3(.7,.5,.4)*smoothstep(.012,.0,abs(q.x+w*.55)); gl=mix(gl,vec3(.95,.93,.88)*sh,step(abs(q.y+.08),.075)); c=mix(c,gl,step(b,0.)); vec2 bb=fract(vec2(p.x*7.,p.y*7.-t*.7))-.5; c+=.25*step(length(bb),.09)*step(.7,h21(floor(vec2(p.x*7.,p.y*7.-t*.7)))); c=mix(c,vec3(1.,.95,.85),word(p-vec2(0.,.40+.01*g),0.,.80)); }
  else if(ch==3){ float A=max(a,1.),nb=floor(A/.72+.5),bw=A/nb,i=floor((p.x+A*.5)/bw),b=t*7.5+i*2.1,k=clamp(1./a,1.,1.55),n=mod(floor(t*.4)+i,3.); vec3 bg=n<.5?vec3(.90,.36,.12):n<1.5?vec3(.10,.52,.56):vec3(.80,.62,.14); p.x-=(i+.5)*bw-A*.5; p/=k; c=bg*(1.05-.45*length(p))*(1.+.16*step(.5,fract(length(p-vec2(0.,.06))*4.5-t*.9))); c=mix(c,bg*.42,smoothstep(-.405,-.41,p.y));      // a dancer in each band of colour, over spreading rings, with two echoes of the step before
    c=mix(c,c*.72,step(dancer(p-vec2(-.17,0.),b-1.1),0.)); c=mix(c,c*.72,step(dancer(p-vec2(.17,0.),b-1.1),0.)); c=mix(c,vec3(.012,.010,.016),step(dancer(p,b),0.)); vec2 h=vec2(.02*sin(b),.27+.03*abs(sin(b*.5))); c=mix(c,vec3(1.,.93,.80),step(abs(blob(p,h,vec2(.085,.098)))-.09,0.)*step(h.y,p.y)); c=mix(c,vec3(1.,.93,.80),step(min(blob(p,h+vec2(-.078,-.008),vec2(.020,.034)),blob(p,h+vec2(.078,-.008),vec2(.020,.034))),0.)); c=mix(c,vec3(1.),word(p-vec2(0.,-.46),1.,.42)); }
  else if(ch==4){ c=vec3(.01,.02,.05)+vec3(.02,.06,.12)*max(pline(u.x*12.,.03,.02),pline(u.y*7.,.03,.02)); float x=u.x+t*.03,y=.30+.42*nsl(vec2(x*.11,.37+seed),1.)+.10*nsl(vec2(x*.7,.7),0.); vec3 k=mix(vec3(.95,.15,.10),vec3(.2,.95,.35),step(.5,nsl(vec2(floor(x*8.)/8.*.11+.1,.37+seed),1.))); c+=k*(smoothstep(.02,.004,abs(u.y-y))+.22*step(u.y,y)*step(.17,u.y)); if(u.y<.15) c=vec3(.5,.04,.03)+ticker(u.x*a*7.,(u.y-.02)*8.5,3.,.012); }
  else if(ch==5){ c=mix(vec3(.90,.40,.02),vec3(.95,.70,.05),u.y); c=mix(c,vec3(1.,.9,.3),.45*step(.5,fract((p.x+p.y*.5)*3.-t*.4))); vec2 q=p-vec2(.03*sin(t*2.),.02+.05*abs(sin(t*2.))); float so=max(abs(q.x)-.36,abs(q.y+.13)-.030),up_=max(max(q.y-.10+.55*max(q.x+.02,0.),-q.y-.10),abs(q.x)-.34); up_=min(up_,max(abs(q.x+.24)-.10,abs(q.y-.04)-.13)); c=mix(c,vec3(.10,.14,.55),step(up_,0.)); c=mix(c,vec3(.98),step(so,0.)); float sw=abs(q.y+.02-.35*(q.x+.05)*(q.x+.05)-.02)-.022*(1.-smoothstep(-.2,.3,q.x)); c=mix(c,vec3(.95,.2,.1),step(max(sw,abs(q.x)-.22),0.)*step(up_,0.)); c=mix(c,vec3(.10,.08,.12),word(p-vec2(0.,-.36),2.,.85)); }
  else if(ch==6){ c=mix(vec3(.02,.10,.35),vec3(.10,.45,.75),u.y)+.10*sin(length(p-vec2(-.2,0.))*30.-t*4.); vec2 q=p-vec2(-.18,-.02); float bd=min(max(abs(q.x)-.11,abs(q.y+.14)-.15),max(abs(q.x)-.11,abs(q.y-.17)-.15)); c=mix(c,vec3(.72,.75,.80)*(.8+.3*q.y),step(bd,0.)); c=mix(c,mix(vec3(.15,.75,.35),vec3(.95,.8,.2),step(.5,fract(t*.5+q.y*3.))),step(max(abs(q.x)-.08,abs(q.y-.18)-.10),0.)); vec2 kp=abs(fract((q-vec2(-.09,-.27))/vec2(.06,.052))-.5); c=mix(c,vec3(.10,.12,.2),step(max(kp.x,kp.y),.34)*step(max(abs(q.x)-.09,abs(q.y+.16)-.11),0.)); c=mix(c,vec3(1.),word(p-vec2(.22,.10),3.,.42)+word(p-vec2(.22,.0),4.,.42)); }
  else if(ch==7){ c=mix(vec3(.02,.06,.20),vec3(.06,.18,.42),u.y)*(.8+.4*step(.5,fract(p.x*3.+t*.05))); float hd=blob(p,vec2(-.05+.006*sin(t*2.3),.12),vec2(.105,.135)); float bd=max(blob(p,vec2(-.05,-.34),vec2(.30,.32)),0.); c=mix(c,vec3(.08,.08,.12),step(bd,0.)); c=mix(c,vec3(.9),step(max(abs(p.x+.05)-.05,abs(p.y+.09)-.07),0.)); c=mix(c,vec3(.7,.1,.08),step(max(abs(p.x+.05)-.018,abs(p.y+.11)-.09),0.)); c=mix(c,vec3(.80,.55,.42),step(hd,0.)); c=mix(c,vec3(.16,.09,.05),step(hd,0.)*step(.175,p.y)); c=mix(c,vec3(.35,.08,.07),step(blob(p,vec2(-.05,.055),vec2(.032,.006+.012*abs(sin(t*9.)*sin(t*3.1)))),0.)); if(u.y<.24){ c=u.y>.13?vec3(.75,.05,.05):vec3(.93); c=mix(c,u.y>.13?vec3(1.):vec3(.05),u.y>.13?word(vec2(u.x*a-.30,u.y-.185),5.,.55):ticker(u.x*a*10.,(u.y-.015)*9.5,1.,.010)); } }
  else if(ch==8){ float n=22.,i=floor(u.x*n),e=.18+.70*nsl(vec2(i*.071,t*.35),0.)*(.6+.5*abs(sin(t*4.+i*.4))); vec3 k=.5+.5*cos(6.28*(u.y*.6+t*.1+vec3(0.,.33,.67))); c=k*step(u.y,e)*step(.14,fract(u.x*n))*step(.2,fract(u.y*26.)); c+=k.zxy*.12; }
  else if(ch==9){ if(abs(u.y-.5)<.36){ float n=nsl(p*.22+vec2(t*.012,-t*.02),1.),f=nsl(p*.5+n*.3-vec2(0.,t*.05),0.); c=mix(vec3(.02,.01,.03),vec3(1.0,.42,.08),smoothstep(.35,.75,f+.25-length(p)*.6))+vec3(1.,.9,.6)*pow(max(1.-length(p*vec2(1.,1.6))*1.6,0.),3.)*(.7+.3*sin(t*13.)); c=mix(c,vec3(1.),word(p,6.+step(.5,fract(t*.2)),.90)*smoothstep(0.,.2,abs(fract(t*.2+.5)-.5))); } }
  else if(ch==10){ float hr=floor(uPal[17].w),mi=floor(fract(uPal[17].w)*60.); vec2 q=p*vec2(5.2,3.1)+vec2(2.6,.0); float i=floor(q.x); if(i>=0.&&i<5.&&abs(q.y)<.75){ float dg=i<.5?floor(hr/10.):i<1.5?mod(hr,10.):i<2.5?-1.:i<3.5?floor(mi/10.):mod(mi,10.); vec2 g=vec2(fract(q.x)-.5,q.y); if(dg<-.5) c=vec3(1.,.25,.05)*step(length(vec2(g.x,abs(g.y)-.25)),.09); else { int s=int[10](0x77,0x12,0x5D,0x5B,0x3A,0x6B,0x6F,0x52,0x7F,0x7B)[int(dg)]; float w=.075,o=0.; vec2 e=abs(g); 
        o=max(o,float((s>>6)&1)*step(abs(g.y-.6),w)*step(e.x,.26)); o=max(o,float((s>>5)&1)*step(abs(g.x+.33),w)*step(abs(g.y-.3),.24)); o=max(o,float((s>>4)&1)*step(abs(g.x-.33),w)*step(abs(g.y-.3),.24)); o=max(o,float((s>>3)&1)*step(abs(g.y),w)*step(e.x,.26)); o=max(o,float((s>>2)&1)*step(abs(g.x+.33),w)*step(abs(g.y+.3),.24)); o=max(o,float((s>>1)&1)*step(abs(g.x-.33),w)*step(abs(g.y+.3),.24)); o=max(o,float(s&1)*step(abs(g.y+.6),w)*step(e.x,.26)); c=vec3(1.,.25,.05)*o; } } c+=vec3(.03,.01,.01); }
  else if(ch==11){ float hz=.06; c=u.y>.5+hz?mix(vec3(1.,.45,.15),vec3(.15,.12,.45),(u.y-.5)*2.):vec3(.05); if(u.y>.5+hz) c=mix(c,vec3(1.,.85,.4),smoothstep(.16,.15,length(p-vec2(0.,.16)))); if(u.y<.5+hz){ float z=.12/(.5+hz-u.y+.01),x=p.x*z; c=mix(vec3(.05,.05,.06),vec3(.9,.8,.3),step(abs(x),.03)*step(.5,fract(z*1.5+t*3.))); c=mix(c,vec3(.12,.05,.14),step(.55,abs(x))); } vec2 q=p-vec2(.03*sin(t*.9),-.20+.004*sin(t*21.)); float b=min(max(abs(q.x)-.25,abs(q.y)-.055),max(abs(q.x)-.17+max(q.y-.06,0.)*.7,abs(q.y-.10)-.055)); c=mix(c,vec3(.80,.05,.03),step(b,0.)); c=mix(c,vec3(1.,.1,.05)*1.5,step(max(abs(abs(q.x)-.18)-.05,abs(q.y-.01)-.017),0.)); c=mix(c,vec3(.02),step(max(abs(abs(q.x)-.17)-.05,abs(q.y+.075)-.03),0.)); c=mix(c,vec3(1.),word(p-vec2(0.,.40),8.,.75)); }
  else if(ch==12){ c=mix(vec3(.03,.02,.05),vec3(.45,.22,.30),smoothstep(.0,1.,u.x+.3*sin(u.y*3.+t*.4))); float f=blob(p,vec2(.14,.06),vec2(.20,.29)); f=min(f,seg(p,vec2(.16,-.2),vec2(.22,-.5),.09)); f=min(f,max(blob(p,vec2(-.055,.05),vec2(.045,.05)),0.)); c=mix(c,vec3(.02,.01,.02),step(f,0.)*.95); c=mix(c,vec3(.95,.70,.35),step(max(abs(p.x+.22)-.055,abs(p.y+.17)-.09),0.)*(.6+.5*smoothstep(-.28,-.17,p.x))); c=mix(c,vec3(.95,.85,.7),word(p-vec2(0.,-.40),9.,.6)); }
  else if(ch==13){ c=mix(vec3(.95,.70,.05),vec3(.90,.35,.02),length(p)*1.4); c=mix(c,vec3(1.,.85,.2),.4*step(.5,fract(atan(p.y,p.x)*1.91+t*.08))); vec2 q=p-vec2(0.,-.02); float o=.03*abs(sin(t*2.2)); 
    c=mix(c,vec3(.72,.38,.12),step(max(blob(q,vec2(0.,.06+o*2.),vec2(.30,.20)),-(q.y-.06-o*2.)),0.)); c=mix(c,vec3(.25,.65,.12),step(abs(q.y-.035-o*1.4-.012*sin(q.x*40.))-.018,0.)*step(abs(q.x),.32)); c=mix(c,vec3(.98,.75,.05),step(max(abs(q.y+.005-o)-.016,abs(q.x)-.30),0.)); c=mix(c,vec3(.28,.12,.05),step(max(abs(q.y+.055-o*.5)-.035,abs(q.x)-.29),0.)); c=mix(c,vec3(.75,.42,.15),step(max(abs(q.y+.14)-.045,abs(q.x)-.28),0.)); c=mix(c,vec3(.75,.05,.03),word(p-vec2(0.,.38),10.,.85)); }
  else if(ch==14){ float n=nsl(p*.12+vec2(t*.01,0.),2.),k=sin(p.x*5.+n*14.+t)+sin(p.y*6.-n*11.+t*.7); c=.5+.5*cos(k*1.5+vec3(0.,1.6,3.2)+t*.3); c*=c; c=mix(c,vec3(1.),word(p,11.,.80)*smoothstep(.1,.3,fract(t*.1))); }
  else { vec2 q=floor(p*56.); c=vec3(.01,.01,.04)+.5*step(.992,h21(q+floor(t*.5))); vec2 g=q-vec2(floor(sin(t*.6)*8.),4.); vec2 k=floor(g/vec2(12.,10.)); vec2 e=mod(g,vec2(12.,10.)); if(abs(k.x+.5)<2.&&k.y>=0.&&k.y<2.){ float x=abs(e.x-5.),y=e.y,fr=step(.5,fract(t*1.5)); bool on=(y==3.||y==4.)&&x<6.||y==5.&&x<5.&&x!=2.||y==6.&&x<4.||y==7.&&x==3.||y==2.&&(fr>.5?x==2.:x==4.)||y==1.&&(fr>.5?x==4.:x==1.); if(on) c=k.y<.5?vec3(.3,1.,.4):vec3(1.,.4,.9); } float sx=floor(sin(t*1.1)*16.); if(q.y>-22.&&q.y<-18.&&abs(q.x-sx)<(q.y<-20.?5.:1.5)) c=vec3(.3,.8,1.); if(q.x==sx&&mod(q.y+22.-floor(t*40.),44.)<3.&&q.y>-18.) c=vec3(1.,1.,.4); c=mix(c,vec3(1.,.9,.3),word(p-vec2(0.,.42),12.,.5)); }
  return c;
}
#endif

void main(){
  vec3 Ng=normalize(cross(dFdx(vP),dFdy(vP))); vec3 V=uCam-vP; float dist=length(V); V/=dist; if(dot(Ng,V)<0.) Ng=-Ng;
  vec3 N=normalize(vN.xyz); if(dot(N,Ng)<0.) N=-N;
  int id=vId&255; float par=float((vId>>8)&255)/255.; vec3 alb=vC.rgb; float rough=vC.a, metal=0., em=float((vId>>16)&255)/255.*8.*uGain, alpha=1., spec=.04, clear=0., wrap=0.; vec3 emi=alb*em; vec2 uv=vUV; vec3 wet=vec3(0.),film=vec3(0.);
  vec2 f2=max(abs(dFdx(uv)),abs(dFdy(uv)))+1e-6, fp=max(abs(dFdx(vP.xz)),abs(dFdy(vP.xz))); float fw=max(f2.x,f2.y), fg=max(fp.x,fp.y);     // pixel footprint in uv and on the ground
  float close=1.-smoothstep(.008,.05,fw);
  float dsh=1.,dao=1.; vec3 N0=N; if(uDmg.w>.5){ vec3 dx=dFdx(vP),dy=dFdy(vP); vec2 ux=dFdx(uv),uy=dFdy(uv); if(id==6) hNear=.045; struck(vP,N,uv); if(hN>0){ float det=ux.x*uy.y-uy.x*ux.y; gS=vec2(dot(dx*uy.y-dy*ux.y,hT)*det<0.?-1.:1.,dot(dy*ux.x-dx*uy.x,hU)*det<0.?-1.:1.); } }

#ifdef P_WALL
  bool lid=(id==29||id==28)&&abs(N.y)>.7,fac=id==29&&!lid,cur=id==28&&!lid,brick=id==1,stone=id==14; float open=0.,pane=0.,sh=-1.; vec3 glass=vec3(0.);
  if(fac||cur){                                    // a whole wall of windows on one quad
    vec3 R3=normalize(cross(vec3(0,1,0),N)+vec3(1e-4,0,0)); vec3 d=vec3(dot(-V,R3),-V.y,max(dot(V,N),.05)),sl=vec3(dot(uSun,R3),uSun.y,-dot(uSun,N)); sh=dot(N,uSun)>0.?shadowAt(vP,Ng):0.; float bh=h11(floor(uv.x/64.)*1.7+3.),day=uPal[16].w; int st=int(par*8.+.5);
    if(fac){
      const vec4 WR[8]=vec4[8](vec4(.62,.90,2.75,.15),vec4(.74,.85,2.85,.24),vec4(1.34,.95,2.45,.07),vec4(.72,.72,2.92,.34),vec4(1.34,.62,3.04,.50),vec4(1.46,.98,3.18,.06),vec4(1.30,.72,3.02,.20),vec4(.70,.90,2.80,.20));      // half width, sill, head, depth of the reveal
      const vec2 P=vec2(3.2,3.4); vec4 w=WR[st]; vec2 id2=floor(uv/P),q=uv-id2*P-vec2(1.6,0.),lo=vec2(-w.x,w.y),up=vec2(w.x,w.z); float r=h21(id2*1.37+7.3),far=smoothstep(.40,1.0,max(f2.x/P.x,f2.y/P.y)),near=1.-smoothstep(.05,.14,fw),mean=(up.x-lo.x)*(up.y-lo.y)/(P.x*P.y);
      vec2 g=q+d.xy/d.z*w.w*near; open=inside(q,lo,up,f2); pane=open*inside(g,lo,up,f2); open=mix(open,mean,far); pane=mix(pane,mean*.93,far);
      bool off=st>=3&&st<=5; float lv=max(log2(fw*2.2),0.),cs=exp2(floor(lv)); vec2 lc=floor(id2/cs); float share=off?uOffice*mix(.25,1.5,h21(vec2(floor(id2.y),floor(uv.x/64.)*3.1))):uHomes; share=clamp(share,0.,.96)*mix(.035,1.,powered(vP.xz)); float lit=mix(step(1.-share,h21(lc*2.13+.7)),share,1.-1./(cs*mix(1.,2.,fract(lv))));
      float hole=0.,crk=0.; vec2 lean=vec2(0.); if(hN>0&&pane>.004) hole=smash((g-q)*gS,fw,crk,lean);
      if(pane>.004){
        float shg=sh; if(near>0.&&sh>0.&&sl.z<0.){ vec2 s3=g+sl.xy/max(-sl.z,.04)*w.w; shg*=mix(1.,inside(s3,lo,up,vec2(.03)),near); }
        glass=windowCol(g,lo,up,r,d,N,V,shg,fw,lit,off?1.:0.,far);
        vec2 e=g; float fr=1.-inside(e,lo+.05,up-.05,f2),mid=(lo.y+up.y)*.5; vec3 fc=vec3(.42,.40,.36);
        if(st<=1||st==3||st==7){ fr=max(fr,bar(e.y,mid,.025,f2.y)); if(st==1) fr=max(fr,bar(e.x,0.,.018,f2.x)); fc=mix(vec3(.10,.09,.08),vec3(.50,.47,.40),step(.45,h11(bh*17.))); if(st==7) fc=vec3(.07,.10,.08); }
        else if(st==2){ fr=max(fr,max(bar(abs(e.x),.50,.03,f2.x),bar(e.y,1.45,.025,f2.y)*step(.50,abs(e.x)))); fc=vec3(.45,.46,.46); }
        else if(st==6){ vec2 mt=(e-lo)/vec2(.433,.46); fr=max(fr,max(pline(mt.x,.035,f2.x/.433),pline(mt.y,.035,f2.y/.46))); fc=vec3(.075,.095,.09); }
        else { fr=max(fr,max(bar(e.x,0.,.03,f2.x),st==4?bar(e.y,2.35,.03,f2.y):0.)); fc=vec3(.20,.20,.20); }
        fr=mix(fr,.16,far); vec2 tl=(h22(id2+bh*9.)-.5)*(.012+.02*step(3.,float(st)))*(1.-far); float wob=(nsl(g*vec2(.055,.04)+r,3.)-.5)*.03*near; vec3 n2=normalize(N+R3*(tl.x+wob+lean.x)+vec3(0,1,0)*(tl.y+wob*.6+lean.y)),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,off?.20:.11); F*=1.-.9*hSoot;
        glass=mix(glass*mix(1.,.80,float(off)),ENV(R,mix(.14,.40,smoothstep(.03,.25,fw))),F)+uSunCol*pow(max(dot(R,uSun),0.),mix(900.,120.,far))*shg*mix(7.,1.2,far);
        if(hole>0.){ glass=roomAt(vec3(g.x+1.6,g.y,0.),d,vec3(3.2,3.35,off?7.:4.),r,lit*.35,off?1.:0.)*(1.-.5*hSoot); fr*=step(1.-inside(e,lo+.05,up-.05,f2),.5)*0.+(1.-inside(e,lo+.05,up-.05,f2)); } else glass=mix(glass,vec3(.62,.68,.70)*(ambient(N,vP.y)*.7+uSunCol*max(dot(N,uSun),.15)*shg*.6),crk*.75);
        glass=mix(glass,fc*(ambient(N,vP.y)*.8+uSunCol*max(dot(N,uSun),0.)*shg),fr);
        if((st==0||st==2||st==7)&&fract(r*13.7)<.17&&near>0.){ float ac=inside(q,vec2(-.33,lo.y-.02),vec2(.33,lo.y+.40),f2)*near; vec3 k=vec3(.42,.41,.37)*(.75+.25*smoothstep(.2,.5,abs(fract(q.y/.05)-.5)))*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh); glass=mix(glass,k,ac); }      // a window air conditioner
      }
      float jam=clamp(open-pane,0.,1.),dress=0.; brick=st==0||st==2||st==6||st==7; stone=!brick; vec3 trim=mix(vec3(.50,.46,.38),vec3(.32,.20,.15),step(.6,h11(bh*7.)));
      if(st==2) alb=mix(alb,vec3(.50),.25);
      if(st==0||st==1||st==7||st==6){ float sill=inside(q,vec2(lo.x-.10,lo.y-.14),vec2(up.x+.10,lo.y),f2),lin=st==1?0.:inside(q,vec2(lo.x-.13,up.y),vec2(up.x+.13,up.y+.22),f2); dress=max(sill,lin); if(st==7) dress=max(dress,(inside(q,vec2(lo.x-.14,lo.y),vec2(up.x+.14,up.y),f2)-open)); if(st==1) trim=alb*1.08; if(st==6) trim=vec3(.34,.32,.29); dress=mix(dress,.07,far); }
      if(st==7||st==1){ float bd=pline((uv.y+.35)/(3.4*4.),.018,f2.y/13.6); dress=max(dress,bd); }
      if(st==3){ float rib=inside(vec2(abs(q.x),0.),vec2(1.12,-1.),vec2(1.7,1.),vec2(f2.x,.1)),sp=(1.-step(1.12,abs(q.x))); alb*=mix(mix(1.,.62,sp*(1.-far)),.85,far); N=normalize(N+R3*(.5*bar(q.x,-1.12,.05,f2.x)-.5*bar(q.x,1.12,.05,f2.x))*(1.-far)); dress=0.; }
      if(st==4){ float jt=max(pline(uv.x/3.2,.004,f2.x/3.2),pline(uv.y/3.4,.004,f2.y/3.4)); alb*=1.-.4*jt; }
      if(st==5){ float jt=max(pline(uv.x/1.6,.008,f2.x/1.6),max(bar(q.y,.86,.02,f2.y),bar(q.y,3.30,.02,f2.y))); alb*=1.-.55*mix(jt,.05,far); stone=false; rough=.35; metal=.15; }
      if(!off||st==4){ float str=ns(vec2(q.x*.9+r*3.,uv.y*.05)); alb*=1.-.20*smoothstep(.45,.75,str)*step(abs(q.x),w.x+.1)*smoothstep(lo.y,lo.y-.7,q.y)*step(q.y,lo.y)*(1.-far); }      // rain streaks under the sills
      alb=mix(alb,trim,dress); if(dress>.5) brick=stone=false,alb*=.8+.35*ns(uv*.23);
      if(jam>.01){ vec3 jn=g.x>up.x?-R3:g.x<lo.x?R3:g.y>up.y?vec3(0,-1,0):vec3(0,1,0); alb=mix(alb,(g.y<lo.y?trim:alb*.85),jam/max(1.-pane,.02)); N=normalize(mix(N,jn,jam)); brick=stone=false; }
    } else {                                       // curtain wall: mullions every 1.6 m, a spandrel band at every 3.9 m floor
      const vec3 TN[6]=vec3[6](vec3(.10,.22,.22),vec3(.20,.13,.07),vec3(.22,.24,.25),vec3(.035,.038,.045),vec3(.07,.20,.13),vec3(.09,.17,.30)); vec3 tn=TN[clamp(st,0,5)]; const vec2 P=vec2(1.6,3.9); vec2 id2=floor(uv/P),q=uv-id2*P; float far=smoothstep(.40,1.0,max(f2.x/P.x,f2.y/P.y)),near=1.-smoothstep(.05,.14,fw),ofw=smoothstep(.35,.9,f2.y/P.y);
      float sp=mix(1.-above(.98,q.y,f2.y),.25,ofw),mu=max(pline(uv.x/P.x,.026,f2.x/P.x),max(bar(q.y,.98,.035,f2.y),bar(q.y,.03,.03,f2.y)+bar(q.y,3.9,.03,f2.y))); if(ofw>0.) mu=mix(mu,.08,ofw);
      float fh=h21(vec2(id2.y,floor(uv.x/64.)*7.7)),lv=max(log2(fw*3.4),0.),cs=exp2(floor(lv)); vec2 room=vec2(floor(id2.x/3.),id2.y),lc=floor(room/cs); float share=clamp(uOffice*mix(.15,1.7,fh),0.,.97)*mix(.015,1.,powered(vP.xz)),lit=mix(step(1.-share,h21(lc*2.13+4.1)),share,1.-1./(cs*mix(1.,2.,fract(lv)))),r=h21(room+bh*31.); vec3 b=mix(vec3(1.,.90,.72),vec3(.84,.96,1.),step(.5,fract(r*7.+bh)));
      vec3 in_=mix(vec3(.030,.034,.040)*day,b*uGain*.40*glint(),lit); if(near>0.&&hi){ vec3 rc=roomAt(vec3(uv.x-room.x*4.8,q.y,0.),d,vec3(4.8,3.25,9.),r,lit,1.); float bl=step(.45,fract(r*17.)),bd=bl*above(3.6-2.2*fract(r*41.),q.y,fw); in_=mix(in_,rc,near); in_=mix(in_,vec3(.55)*(ambient(N,vP.y)*.3+b*lit*uGain*.2),bd*near); }
      in_*=mix(vec3(.9),tn*3.2,.6); in_=mix(in_,tn*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh)*.55,sp);
      float hole=0.,crk=0.; vec2 lean=vec2(0.); if(hN>0) hole=smash(vec2(0.),fw,crk,lean);
      vec2 tl=(h22(id2+bh*5.)-.5)*.016*(1.-far)+lean; vec2 pq=(q/P-.5)*vec2(1.,.6); vec3 n2=normalize(N+R3*(tl.x+pq.x*.010*(1.-far))+vec3(0,1,0)*(tl.y+pq.y*.010*(1.-far))),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,st==2?.42:st==3?.16:.30); vec3 rt=mix(vec3(1.),tn/max(max(tn.r,tn.g),tn.b),.45);
      glass=mix(in_,ENV(R,mix(.10,.35,smoothstep(.03,.25,fw)))*rt,F)+uSunCol*rt*pow(max(dot(R,uSun),0.),mix(1200.,160.,far))*sh*mix(9.,1.6,far); if(hole>0.) glass=q.y<.98?vec3(.035)*(ambient(N,vP.y)+.1):roomAt(vec3(uv.x-room.x*4.8,q.y,0.),d,vec3(4.8,3.25,9.),r,lit*.35,1.)*(1.-.5*hSoot); else glass=mix(glass*(1.-.6*hSoot),vec3(.62,.68,.70)*(ambient(N,vP.y)*.7+uSunCol*max(dot(N,uSun),.15)*sh*.6),crk*.7); pane=1.-clamp(mu,0.,1.); alb=st==1?vec3(.17,.12,.07):st==3?vec3(.05):vec3(.36,.37,.38); metal=.5; rough=.4; open=1.;
    }
  }
  if(lid){ float g=texture(uNoise,vP.xz*.9).b,l=ns(vP.xz*.031); alb=mix(vec3(.17,.155,.14),vec3(.26,.245,.22),h21(floor(vP.xz/30.)))*(.6+.5*l)*(.8+.4*g); rough=.95; }      // the flat top of a box whose walls are one of these
  if(pane<.996&&brick){                            // running bond, sooty and uneven
    vec2 sz=vec2(.215,.075), b=uv/sz, fb=f2/sz; float rowf=floor(b.y); b.x+=.5*mod(rowf,2.); vec2 c=vec2(floor(b.x),rowf); float far=smoothstep(.25,.9,fb.y);
    float m=max(pline(b.y,.075,fb.y),pline(b.x,.028,fb.x)); float v=mix(h21(c),.5,far),v2=mix(h21(c+9.),.5,far);
    alb=desat(alb,.80); vec3 bc=alb*(.70+.52*v)*mix(vec3(1.06,.96,.92),vec3(.92,1.02,1.06),v2); bc*=mix(1.,.55,step(.95,v2)*(1.-far)); vec3 mort=mix(vec3(.21,.195,.18),alb,.25);
    alb=mix(bc,mort,m); float soot=ns(uv*vec2(.35,.035)), blot=ns(uv*.09); alb*=.80+.40*blot; alb*=mix(1.,.80,smoothstep(.48,.78,soot)); alb=mix(alb,alb*vec3(1.12,1.08,1.04)+.012,smoothstep(.62,.8,ns(uv*vec2(.22,.11)+.4))*.6);
    rough=.92; if(hi&&fb.y<.8) N=bump(N,v*.25*(1.-m)-m,.0032*(1.-far));
  } else if(pane<.996&&stone){                     // cut stone; param = block size
    vec2 bs=fac?vec2(1.6,.85):mix(vec2(.9,.45),vec2(2.4,1.0),par); vec2 b=uv/bs; b.x+=.5*mod(floor(b.y),2.); float fs=smoothstep(.4,1.2,fw/bs.y),j=max(pline(b.x,.007/bs.x,f2.x/bs.x),pline(b.y,.007/bs.y,f2.y/bs.y)); float g=texture(uNoise,uv*1.1).b,l=ns(uv*.13); alb*=(.74+.20*mix(h21(floor(b)),.5,fs))*(.72+.35*l+.18*g); alb*=1.-.45*j; alb*=mix(1.,.83,smoothstep(.5,.8,ns(uv*vec2(.5,.05)+.2))); rough=.85; if(hi) N=bump(N,g*.3*close-j,.003);
  } else if(id==4){                                // apartment glass with a room behind it, set in a modelled frame
    vec2 cid=floor(uv/vec2(3.1,3.3)),lq=vec2(uv.x-cid.x*3.1-1.55,uv.y-cid.y*3.3); float r=h21(cid*1.7+floor(vP.xz*.05)); vec3 R3=normalize(cross(vec3(0,1,0),N)+vec3(1e-4,0,0)); sh=shadowAt(vP,N); float share=mix(uHomes,uOffice*.6,step(.8,h21(floor(vP.xz*.02))))*mix(.05,1.,powered(vP.xz)),far=smoothstep(.5,1.6,fw),lit=mix(step(1.-share,fract(r*7.13)),share,far);
    vec3 inn=windowCol(vec2(lq.x*1.05,lq.y),vec2(-.72,.9),vec2(.72,2.7),r,vec3(dot(-V,R3),-V.y,max(dot(V,N),.05)),N,V,sh,fw,lit,0.,far);
    float hole=0.,crk=0.; vec2 lean=vec2(0.); if(hN>0) hole=smash(vec2(0.),fw,crk,lean); if(hole>0.) inn=roomAt(vec3(lq.x*1.05+1.6,lq.y,0.),vec3(dot(-V,R3),-V.y,max(dot(V,N),.05)),vec3(3.2,3.35,4.),r,lit*.35,0.)*(1.-.5*hSoot);
    float wob=(nsl(uv*vec2(.055,.04),3.)-.5)*.05*(1.-smoothstep(.05,.3,fw))*(1.-hole); vec3 n2=normalize(N+vec3(wob,wob*.6,-wob)+R3*lean.x+vec3(0,1,0)*lean.y),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,.14)*(1.-hole)*(1.-.9*hSoot); inn=mix(inn,vec3(.62,.68,.70)*(ambient(N,vP.y)*.7+uSunCol*max(dot(N,uSun),.15)*sh*.6),crk*.75);
    vec3 c=inn*.90*(1.-F)+ENV(R,mix(.05,.4,smoothstep(.03,.25,fw)))*F; c=mix(c,vec3(.30,.27,.22)*(ambient(N,vP.y)*.4+uSunCol*sh*.2),ns(uv*vec2(.21,.33))*.025*(1.-hole))+uSunCol*pow(max(dot(R,uSun),0.),900.)*sh*6.*(1.-hole); vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.25,0.,dl,sl); oC=vec4(fogged(c+dl*.04+sl*.5,vP),0.); return;
  }
#endif

#ifdef P_GROUND
  if(id==2||id==19){                               // asphalt, and paint worn into it
    vec2 p=vP.xz; float g=texture(uNoise,p*1.7).b, l=ns(p*.045), q=ns(p*.23+.4); vec4 w1=texture(uWear,p/12.); vec3 a; float ck=0.,seal=0.,oil=0.; bool block=abs(p.x)<88.&&abs(p.y)<6.&&vP.y<3.;
    if(block){                                     // the skate block keeps its own well-worn street
      vec4 w2=texture(uWear,mat2(.8,.6,-.6,.8)*p/17.+.37); a=vec3(.097,.095,.092)*(.72+.38*l+.24*q)*(.72+.56*g); a+=.05*smoothstep(.80,.95,g)*close;                     // aggregate showing through
      float ln=abs(abs(p.y)-2.); a*=1.+.10*smoothstep(.45,.15,abs(ln-.78)); a*=1.-.24*smoothstep(.55,.05,ln+(q-.5)*.5)*smoothstep(.25,.7,ns(vec2(p.x*.05,3.7))); a*=1.-.42*smoothstep(4.9,6.,abs(p.y)+(q-.5)*.8);      // wheel tracks, drip line, gutter grime
      vec2 cs=vec2(11.,5.2),pc=floor((p+vec2(3.,.8))/cs),pf=(fract((p+vec2(3.,.8))/cs)-.5)*cs; float hp=h21(pc); if(hp>.60){ vec2 hs=vec2(.6+4.*h21(pc+3.),.45+1.6*h21(pc+5.)); vec2 e=abs(pf-(h22(pc+8.)-.5)*(cs-hs*2.)*.9)-hs; float bd=max(e.x,e.y)+(q-.5)*.05; float in_=smoothstep(.012+fg,-.012,bd); a=mix(a,mix(vec3(.066,.066,.068),vec3(.150,.144,.135),step(.86,hp))*(.7+.35*l+.6*(g-.5)),in_*.9); seal=smoothstep(.034+fg,.02,abs(bd)); w1*=1.-in_; w2*=1.-in_*.8; }  // utility cuts
      float al=w1.b*smoothstep(.60,.72,ns(p*.052+.23)); ck=max(max(w1.r*smoothstep(.36,.50,l),w2.r*smoothstep(.56,.68,ns(p*.031+.6))),al); seal=max(seal,max(w1.g*smoothstep(.40,.46,ns(p*.027+.1)),smoothstep(.030+fg,.012,abs(p.y+.10*(ns(p*.05)-.5)-.42)))); a*=1.-.30*smoothstep(.62,.72,ns(p*.052+.23)); oil=max(smoothstep(.70,.82,ns(p*.13+.7)),w2.a);
    } else {                                       // the rest of the city: lanes worn along the grid, blocks resurfaced at different times, the odd trench
      bool isl=p.x>-478.&&p.x<1908.&&vP.y<2.; float ax=mod(p.x+528.,176.)-88.,sz=mod(p.y+38.,76.)-38.; bool av=isl&&abs(ax)<13.; float s=av?p.y:p.x,t=av?ax:sz,e=isl?(av?abs(ax)-8.:abs(sz)-6.):-9.; if(isl&&e>4.) t=p.x*.96-p.y*.19,s=p.y,e=-9.; vec2 blk=isl?floor(vec2((p.x+(av?528.:440.))/176.,(p.y+38.)/(av?152.:76.))):floor(p/90.); float age=h21(blk+(av?31.:0.)),big=ns(p*.0063+.2),mid=ns(p*.017+.7);
      a=mix(vec3(.040,.041,.044),vec3(.063,.062,.061),age*.7+.3*big)*(.82+.24*mid+.14*l+.10*q)*(.76+.48*g); a+=.028*smoothstep(.80,.95,g)*close*age;
      float ln=isl||vP.y>3.?(av?abs(fract(t/3.5+.5)-.5)*3.5:abs(abs(t)-1.8)):9.; a*=1.+.09*smoothstep(.50,.10,abs(ln-.78)); a*=1.-.20*smoothstep(.60,.05,ln+(q-.5)*.6)*smoothstep(.30,.75,ns(vec2(s*.031,floor(t/3.5+.5)*.13+.3)));      // polished wheel tracks, a darker drip line between them
      a*=1.-.38*smoothstep(-1.3,.1,e+(q-.5)*1.2)*step(e,3.);
      vec2 cs=vec2(37.,3.3),k=vec2(s+11.*h11(floor(t/cs.y)+3.),t)/cs,pc=floor(k),pf=(k-pc-.5)*cs; float hp=h21(pc+blk*3.); if(hp>.80&&isl){ vec2 hs=vec2(1.2+15.*h21(pc+3.)*h21(pc+4.),.30+1.0*h21(pc+5.)); vec2 e2=abs(pf-(h22(pc+8.)-.5)*(cs-hs*2.)*.9)-hs; float bd=max(e2.x,e2.y)+(q-.5)*.10+(l-.5)*.2,in_=smoothstep(.03+fg,-.03,bd),nw=h21(pc+9.); a=mix(a,mix(vec3(.052,.053,.056),vec3(.104,.102,.098),nw)*(.75+.35*l+.5*(g-.5)),in_*.75); seal=.6*smoothstep(.05+fg,.02,abs(bd))*(1.-smoothstep(.05,.3,fg)); w1*=1.-in_; }
      float m1=smoothstep(.54,.70,ns(p*.0137+.4))*age; ck=max(w1.r*m1,w1.b*smoothstep(.70,.78,ns(p*.0191+.23))*step(.4,age)*.8); seal=max(seal,w1.g*smoothstep(.55,.62,ns(p*.0113+.1))*.8); 
