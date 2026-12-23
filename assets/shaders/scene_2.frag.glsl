      if(isl&&h21(floor(p/7.)+3.)>.9875){ vec2 mc=fract(p/7.)*7.-3.5-2.*(h22(floor(p/7.))-.5),mk=abs(fract(mc/.075)-.5); float mr=length(mc),st=mix(smoothstep(.34,.24,max(mk.x,mk.y)),.4,smoothstep(.015,.05,fg)); a=mix(a,mix(vec3(.026,.025,.024),vec3(.085,.080,.074),mr>.345?smoothstep(.006+fg,.0,abs(mr-.352))*-.8+.8:st),smoothstep(.41+fg,.40,mr)); }      // cast iron covers: a waffle of studs in a ring
      vec2 r2=mat2(.8,.6,-.6,.8)*p; oil=max(smoothstep(.60,.74,ns(r2*.057+.7)*.55+ns(p*.0127+.2)*.45),texture(uWear,r2/23.+.2).a*smoothstep(.55,.70,ns(p*.0091+.5)))*.7;
    }
    a*=1.-.80*ck; a=mix(a,vec3(.020,.020,.022),seal*.88); a*=1.-.36*oil; rough=.94-.20*oil-.14*seal;
    if(id==19){ float w=smoothstep(.26,.50,texture(uNoise,p*.9+.3).r*.6+ns(p*.17)*.55); w*=1.-.85*ck; a=mix(a,desat(alb,.82)*(.55+.30*q+.16*g),mix(w*.90,.72,smoothstep(.05,.3,fg))); rough=.75; }
    alb=a; if(vP.y<3.&&p.y>-7.) wet=puddle(p); film=pools(p); if(hi&&fg<.05) N=bump(N,g*.55*close*(1.-seal)+l*.3,.0042*(1.-smoothstep(.01,.05,fg)));
  } else if(id==3){                                // sidewalk flags with joints, gum, stains and the odd hairline crack
    vec2 p=vP.xz; vec2 c=p/1.52; float j=max(pline(c.x,.0065,fp.x/1.52),pline(c.y,.0065,fp.y/1.52)),ff=smoothstep(.4,1.1,fg/1.52); vec2 ci=floor(c); float t=mix(h21(ci),.5,ff);
    float g=texture(uNoise,p*1.3).b,l=ns(p*.07),q=ns(p*.31); alb*=(.60+.20*t)*(.68+.36*l+.24*q)*(.84+.32*g)*mix(vec3(1.02,1.,.96),vec3(.96,1.,1.04),mix(h21(ci+2.),.5,ff));
    vec2 gc=p*2.3; vec2 gi=floor(gc); vec2 go=h22(gi); float gz=h21(gi+4.),gum=smoothstep(.30,.75,ns(p*.043+.6))*step(.74,gz)*smoothstep(.02+fg*2.,-.01,length((fract(gc)-.15-.7*go)*vec2(1.,.8+.5*go.x))-.045-.3*(gz-.74)); alb=mix(alb,vec3(.055),gum*.7);
    float ck=texture(uWear,p/9.+h22(ci)).r*step(.78,h21(ci+6.))*(1.-ff); alb*=1.-.7*ck; alb*=1.-.60*j; alb*=1.-.30*smoothstep(.58,.78,ns(p*.11+.3)); alb*=1.-.45*texture(uWear,p/10.).a;
    wet=puddle(p); film=pools(p)*vec3(1.,.55,1.); rough=.90; if(hi&&fg<.05) N=bump(N,g*.4*close-j,.0035*(1.-smoothstep(.01,.05,fg)));
  } else if(id==15){                               // hexagonal plaza pavers
    vec2 p=vP.xz/.32; const vec2 s=vec2(1.,1.7320508); vec4 hc=floor(vec4(p,p-vec2(.5,1.))/s.xyxy)+.5; vec4 h=vec4(p-hc.xy*s,p-(hc.zw+.5)*s); vec4 z=dot(h.xy,h.xy)<dot(h.zw,h.zw)?vec4(h.xy,hc.xy):vec4(h.zw,hc.zw+.5);
    vec2 a=abs(z.xy); float d=.5-max(dot(a,s*.5),a.x); float k=fg/.32; float j=mix(clamp((.034-d)/max(k,.02)+.5,0.,1.),.13,smoothstep(.12,.45,k)); float fd=1.-smoothstep(.2,.7,k),l=ns(vP.xz*.06),g=texture(uNoise,vP.xz*1.4).b,q=ns(vP.xz*.27+.1),t=mix(.5,h21(z.zw),fd);
    alb*=(.70+.30*t)*(.66+.42*l+.16*q)*(.84+.32*g)*mix(vec3(1.05,.98,.93),vec3(.95,1.,1.05),mix(.5,h21(z.zw+7.),fd)); alb*=1.-.52*j; alb*=1.-.35*smoothstep(.60,.78,ns(vP.xz*.10+.5)); alb*=1.-.4*texture(uWear,vP.xz/11.).a; wet=puddle(vP.xz); rough=.88; if(hi&&k<.5) N=bump(N,g*.35*close-j,.0045*fd);
    film=pools(vP.xz)*vec3(1.,.55,1.);
  }
#endif

#ifdef P_RICH
  if(id==5){                                       // shop glass with a dressed interior behind it
    float lit,sh=shadowAt(vP,N); vec3 inn=interior(N,V,uv,dist,fw,sh); if(uDark>0.) inn*=mix(.05,1.,powered(vP.xz));
    float hole=0.,crk=0.; vec2 lean=vec2(0.); if(hN>0||hSoot>0.){ if(hN>0) hole=smash(vec2(0.),fw,crk,lean); inn*=mix(1.,.55,max(hole,hSoot)); }
    float wob=(nsl(uv*vec2(.055,.04),3.)-.5)*.05; vec3 n2=normalize(N+vec3(wob,wob*.6,-wob)+(hN>0?hT*lean.x+hU*lean.y:vec3(0.))); vec3 R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,.10)*(1.-hole)*(1.-.9*hSoot);
    vec3 e=ENV(R,.10); float s=pow(max(dot(R,uSun),0.),900.)*sh; float dirt=(ns(uv*vec2(.21,.33))*.25+smoothstep(1.0,.55,uv.y)*.5)*(1.-hole); vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.2,0.,dl,sl);
    vec3 c=mix(inn*.90*(1.-F)+e*F,vec3(.30,.27,.22)*(ambient(N,vP.y)*.4+uSunCol*sh*.2),dirt*.10)+(uSunCol*s*6.+sl*.6)*(1.-hole)+dl*.05; if(crk>0.) c=mix(c,vec3(.62,.68,.70)*(ambient(N,vP.y)*.7+uSunCol*max(dot(N,uSun),.15)*sh*.6+dl*.8),crk*.8); oC=out_(c,0.); return;
  } else if(id==30){                               // video billboard: LED dots up close
    if(dot(vN.xyz,V)<0.){ oC=out_(vec3(.045,.047,.050)*(.7+.6*ns(vP.xz*.7+vP.y*1.3))*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*shadowAt(vP,N)),0.); return; }
    vec3 Px=dFdx(vP),Py=dFdy(vP); vec2 ux=dFdx(uv),uy=dFdy(uv); float det=ux.x*uy.y-uy.x*ux.y; det=abs(det)<1e-12?1e-12:det; float su=length(Px*uy.y-Py*ux.y),sv=length(Py*ux.x-Px*uy.x),a=clamp(su/max(sv,1e-9),.1,10.); a=exp2(floor(log2(a)*4.+.5)*.25); float W=su/abs(det);
    int ch=int(par*16.+.5)&15; vec2 cell=clamp(vec2(W,W/a)/.055,vec2(1.),vec2(4e3)),u=uv; float px=max(f2.x*cell.x,f2.y*cell.y),led=1.-smoothstep(.25,.6,px); u=mix(u,(floor(u*cell)+.5)/cell,led); vec3 c=pow(max(screenCol(ch,clamp(u,0.,1.),a,h21(floor(vP.xz*.1))),0.),vec3(1.6)); if(uDoom.w>0.){      // zombie time, and once in a while a moment of an ordinary day: the board tears, and shows a name
      float sd=h21(floor(vP.xz*.1)),sl=floor(uTime*.23+sd*9.),tt=floor(uTime*13.); if(h21(vec2(sd*91.,sl))<uDoom.w){ vec2 g=clamp(u,0.,1.); float ln=floor(g.y*30.); g.x+=step(.84,h21(vec2(ln,tt+sd)))*(h21(vec2(ln,tt))-.5)*.4+.006*sin(g.y*40.+uTime*9.);
        float hh=min(.94*a/4.,.94),n=max(floor(.98/hh),1.); vec2 q=vec2((g.x-.5)*a/(hh*4.)+.5,(g.y-.5)/hh+.5*n); float row=floor(q.y),in_=step(0.,q.x)*step(q.x,1.)*step(0.,q.y)*step(q.y,n); q.y=fract(q.y); vec2 at=mix(uName.xy,uName.zw,q); float k=textureLod(uAtlas,vec3(fract(at.x),at.y,floor(uName.x)),0.).r*in_*step(.10,h21(vec2(row,floor(uTime*5.)+sd)));
        float st=h21(floor(g*vec2(150.*a,150.))+tt); c=mix(vec3(.010,.012,.011)+.05*st*st*st,mix(vec3(1.,.035,.02),vec3(.95,.9,.82),step(.93,h21(vec2(tt,sd)))),k)*(.75+.25*sin(g.y*300.)); if(h21(vec2(tt,sd+3.))>.94) c=vec3(.35)*st; } }
    vec2 e=fract(uv*cell)-.5; c*=mix(1.,smoothstep(.55,.25,length(e))*1.9,led*.85);
    if(hN>0){ float ck; vec2 le; float ho=smash(vec2(0.),fw,ck,le); c*=(1.-ho)*(1.-ck)*mix(1.,step(.35,h21(floor(uv*7.)+floor(uTime*9.))),step(.001,abs(le.x))); }
    vec3 R=reflect(-V,N); float sh=shadowAt(vP,N); c=c*max(em,1.2*uGain)*mix(.34,.52,uNight)+vec3(.008)*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh)+ENV(R,.5)*.012; oC=out_(c,0.); return;
  } else if(id==10){                               // fountain water over a tiled floor
    vec2 p=vP.xz,c0=p-uPud[0].xy; float r=length(c0),sh=shadowAt(vP,vec3(0,1,0)); bool pool=par<.5; vec2 g=waves(p,9.)*.016; float turb=0.;
    if(pool){ float a=atan(c0.y,c0.x),sg=PI*.2,ai=(a-sg*floor(a/sg+.5)); vec2 dv=vec2(r*cos(ai)-1.8,r*sin(ai)); float rr=length(dv); vec2 er=c0/max(r,.01),et=vec2(-er.y,er.x); vec2 dd=(er*dv.x+et*dv.y)/(rr+.02);          // rings where the ten rim jets and the overflow land
      g+=dd*sin(rr*34.-uTime*11.)*exp(-rr*1.9)*.13; float r2=r-1.42; g+=er*sign(r2)*sin(abs(r2)*30.-uTime*9.)*exp(-abs(r2)*2.4)*.10; turb=smoothstep(.34,.05,rr)+smoothstep(.22,.02,abs(r2)); g+=dropRings(p,.55,1.6)*.10*smoothstep(3.2,1.8,r); }
    else { g+=c0/max(r,.01)*sin(r*26.-uTime*8.)*.09*exp(-r*.8); turb=smoothstep(.36,.10,r); }
    g*=1.-.75*smoothstep(.012,.09,fg); g+=(vec2(nsl(p*1.3+uTime*.11,1.),nsl(p*1.3-uTime*.13+.4,1.))-.5)*turb*.35; N=normalize(vec3(-g.x,1.,-g.y));
    vec3 R=reflect(-V,N); R.y=abs(R.y); float nv=clamp(dot(N,V),0.,1.),F=.02+.98*pow(1.-nv,5.); bool mir=hi&&pool&&abs(vP.y-uPlane)<.12; vec3 rf=mir?mirror(g*vec2(.55,.35)):ENV(R,.05);
    float dep=pool?.30:.12; vec3 T=refract(-V,N,.75); vec2 b=p+T.xz/max(-T.y,.2)*dep; vec2 bw=b-uPud[0].xy; float bf=fg*1.3/.22; float tl=max(pline(b.x/.22,.035,bf),pline(b.y/.22,.035,bf)); float tv=h21(floor(b/.22));
    vec3 bed=mix(vec3(.20,.33,.34),vec3(.26,.40,.39),mix(tv,.5,smoothstep(.3,1.,bf)))*(1.-.35*tl); if(!pool) bed=vec3(.24,.29,.27); bed*=.72+.4*ns(b*.3);
    vec2 cu=b*2.1+vec2(uTime*.10,-uTime*.07); float c1=1.-abs(nsl(cu*.13,2.)*2.-1.),c2=1.-abs(nsl(cu*.17+.3-uTime*.013,2.)*2.-1.); float cau=pow(clamp(c1*c2*1.12,0.,1.),7.)*2.6;
    vec3 deep=bed*(vec3(.16,.21,.27)*uPal[16].w+uSunCol*sh*.52*(.62+cau))*mix(vec3(1.),vec3(.66,.90,.92),clamp(dep*2.4/max(nv,.3),0.,1.)); vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.12,0.,dl,sl); deep+=bed*dl; vec3 H=normalize(V+uSun); float s=pow(max(dot(N,H),0.),700.)*sh;
    float foam=turb*smoothstep(.42,.70,nsl(p*1.1+vec2(uTime*.23,-uTime*.19),.5)); vec3 c=deep*(1.-F)+rf*F+uSunCol*s*8.+sl; c=mix(c,vec3(.80,.84,.86)*(uPal[8].rgb*.52+uSunCol*sh*.42),foam*.72); oC=out_(c,0.); return;
  } else if(id==27){                               // big water: wind waves, a sun path, foam along the shore; colour = its body, param = how rough
    vec2 p=vP.xz; float amp=.35+1.1*par+.25*uRain,sh=shadowAt(vP,vec3(0,1,0)); vec4 wv=river(p,amp); float shore=min(min(abs(p.x+478.),abs(p.x+1270.)),abs(p.x-1908.)); if(min(shore,0.)<0.) shore=0.; vec2 g=wv.xy; if(uRain>.05&&fg<.12) g+=dropRings(p,.9,1.1)*.10*uRain;
    N=normalize(vec3(-g.x,1.,-g.y)); float nv=max(dot(N,V),.001),flat_=max(V.y,.001),F=.02+.98*pow(1.-max(nv,.06),5.); F*=1./(1.+wv.z*9.); vec3 R=reflect(-V,N); R.y=abs(R.y)+.02+wv.z*.6; R=normalize(R);
    vec3 body=alb*(uPal[8].rgb*.42+uSunCol*sh*.16*max(uSun.y,0.))*mix(.75,1.35,wv.w); vec3 c=body*(1.-F)+ENV(R,clamp(.12+wv.z*2.,0.,.6))*F;
    vec3 H=normalize(V+uSun); float a2=clamp(.0009+wv.z*1.1,.0009,.25); float ch=max(dot(N,H),1e-3),tn=(1.-ch*ch)/(ch*ch),D=exp(-tn/a2)/(PI*a2*ch*ch*ch*ch); c+=uSunCol*sh*min(D*.06,14.)*(.02+.98*pow(1.-max(dot(V,H),0.),5.))*max(uSun.y*2.,.12)/max(nv,.08);      // slopes inside the pixel widen the highlight, so the glitter path never sparkles
    float fn=nsl(p*.11+uTime*vec2(.011,-.007),0.)*.6+nsl(p*.031-uTime*vec2(.004,.006),0.)*.4,lace=1.-5.*abs(nsl(p*.19+(fn-.5)*.35+uTime*vec2(.004,-.003),0.)-.5),edge=smoothstep(7.,.2,shore+(fn-.5)*7.+sin(uTime*.6+p.y*.07)*.8),fo=edge*mix(smoothstep(.35,.95,lace),.8,smoothstep(.9,.1,shore+sin(uTime*.9+p.y*.21)*.4))*smoothstep(.02,.35,lace+edge*.5); fo=max(fo,smoothstep(.70,.80,wv.w+.12*(fn-.5))*.5*par*(1.-smoothstep(.2,1.2,fg))); c=mix(c,vec3(.62,.66,.68)*(uPal[8].rgb*.55+uSunCol*sh*.35),fo*.75);
    vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,clamp(.12+wv.z*2.,0.,.7),0.,dl,sl); c+=sl*.5+dl*alb*.3; oC=out_(c,F*(1.-fo)*(1.-hazeAmt(vP))*step(.5,float(hi))); return;
  } else if(id==25){                               // grass: clumps, blades close by, worn paths and fallen leaves
    vec2 p=vP.xz; float l=ns(p*.021),q=ns(p*.13+.3),g=texture(uNoise,p*1.9).b,b=ns(p*vec2(2.7,2.1)); float bl=1.-smoothstep(.006,.03,fg); alb=desat(alb,.50)*vec3(1.04,1.,.90)*(.50+.36*l+.26*q)*(.72+.56*g)*mix(vec3(.94,1.,.88),vec3(1.20,1.02,.78),smoothstep(.30,.72,ns(p*.037+.6))); alb*=mix(1.,.62+.75*b,bl); float dry=smoothstep(.62,.80,ns(p*.05+.13)+.18*(q-.5)); alb=mix(alb,vec3(.170,.135,.085)*(.7+.6*q),dry*.60);
    vec2 lp=p*3.1,li=floor(lp),lo=h22(li+5.),lv=(fract(lp)-.25-.5*lo)*mat2(cos(lo.x*6.),sin(lo.x*6.),-sin(lo.x*6.),cos(lo.x*6.)); float lf=step(.72,h21(li+1.)+.30*(ns(p*.06)-.5))*smoothstep(.17+fg*3.,.14,length(lv*vec2(1.,1.8)))*(1.-smoothstep(.05,.2,fg)); alb=mix(alb,mix(vec3(.36,.20,.03),vec3(.30,.09,.02),h21(li+9.)),lf*.9); rough=.92; wrap=.25; if(hi) N=bump(N,(b+g)*bl*.5+q*.5,.02*bl+.004); alb*=mix(1.,mix(.72,.88,uNight),uWet)*(1.+.8*uNight);
  } else if(id==26){                               // rock: weathered beds that tilt a little, broken by joints, with stains running down and lichen on the ledges
    vec3 an=pow(abs(N),vec3(6.)); an/=an.x+an.y+an.z; vec2 h=vec2(ns(vP.xz*.013),ns(vP.zy*.017+.4))-.5; float bed=vP.y+dot(vP.xz,vec2(.07,-.05))+h.x*3.5+h.y*1.5,along=vP.x*.75-vP.z*.66,b1=floor(bed/1.35+.35*h.y),s1=h11(b1*1.7+3.),fy=fract(bed/1.35+.35*h.y);
    float g=an.x*texture(uNoise,vP.zy*.75).b+an.y*texture(uNoise,vP.xz*.75).b+an.z*texture(uNoise,vP.xy*.75).b,m=an.x*ns(vP.zy*vec2(.11,.17))+an.y*ns(vP.xz*.12)+an.z*ns(vP.xy*vec2(.11,.17)),f=an.x*ns(vP.zy*vec2(.62,.85)+.3)+an.y*ns(vP.xz*.66+.3)+an.z*ns(vP.xy*vec2(.62,.85)+.3); float wd=2.2+3.*h11(b1+9.),jx=along/wd+s1*7.+(m-.5)*.5,jt=smoothstep(.030+fg*.3,.0,abs(fract(jx)-.5)*step(.35,h21(vec2(floor(jx+.5),b1)))+.0)*(1.-an.y),lb=smoothstep(.10,.0,min(fy,1.-fy)*1.35)*(1.-an.y),blk=h21(vec2(floor(jx+.5),b1+5.));
    alb=desat(alb,.75)*(.62+.42*m+.34*f)*(.78+.44*g)*mix(.86,1.12,blk*.7+.3*s1)*mix(vec3(1.04,.99,.94),vec3(.96,1.,1.04),s1); alb*=1.-.50*jt; alb*=1.-.22*lb; float run=ns(vec2(along*.42,vP.y*.021)); alb*=mix(1.,.66,smoothstep(.52,.78,run)*(1.-an.y)); alb=mix(alb,vec3(.17,.17,.115)*(.6+.8*g),smoothstep(.50,.74,f*.45+m*.35+.32*(N.y-.25))*.55); alb=mix(alb,vec3(.16,.135,.095)*(.6+.8*f),smoothstep(.70,.95,N.y)*.55); alb*=mix(1.,.6,uWet); rough=mix(.90,.45,uWet*.8);
    if(hi) N=bump(N,(m*1.3+f*.9+g*.25+blk*.5)*(1.-smoothstep(.12,.9,fg))-jt*.5-lb*.45,.085*(1.-smoothstep(.15,1.2,fg)));
  }
#endif

#ifdef P_CUT
  if(hN>0&&id!=12) for(int i=0;i<hN;i++) if(hB[i].w>0.){ float R=hB[i].w,l=length(hO[i])/R; if(l<(R<.1?.8:1.)*(.72+.5*nsl(gW*(.15/max(R,.05))+fract(hC[i].w)*9.,0.))) discard; }
  if(id==6&&hN>0){ float ck; vec2 le; if(smash(vec2(0.),fg,ck,le)>0.) discard; }      // letters on a pane go with it
  if(id==6){                                       // printed signage
    vec4 t=texture(uAtlas,vec3(fract(uv.x),uv.y,floor(uv.x))); alpha=t.a; if(alpha<.35) discard; alb=desat(t.rgb,.90)*vC.rgb*.90; if(uDark>0.) em*=mix(.06,1.,powered(vP.xz)); emi=alb*em; alb*=.80+.3*ns(vP.xz*.4+vP.y*.3); if(par>.5) alpha=1.; if(rough<.68&&dot(vN.xyz,V)<0.){ alb=vec3(.115,.118,.122)*(.7+.6*ns(vP.xz*.9+vP.y*1.7)); emi=vec3(0.); } rough=.55;      // from behind: plain sheet metal; cloth (rough) shows through
  } else if(id==12){                               // foliage: cards cut out by a picture of twigs, lit as one soft crown
    vec2 dx=dFdx(uv),dy=dFdy(uv); float lay=leafLayer(par,length(dFdx(vP))/max(length(dx),1e-7)); vec4 t=textureGrad(uLeaf,vec3(leafUV(uv,par),lay),dx,dy); alpha=clamp((t.a-.5)/max(fwidth(t.a),.02)+.5,0.,1.); if(alpha<.02) discard;
    float sh=t.r*1.35+.10,hue=t.g-.5; alb=desat(alb,.86)*mix(vec3(1.),vec3(1.22,.96,.62),hue)*sh*(.60+.62*t.b); N=normalize(vN.xyz+vec3(0,.25,0)+V*.6*max(1.-length(vN.xyz),0.)); wrap=.45; rough=.72; spec=.03; alb*=mix(1.,.8,uWet);
    float back=max(dot(-N,uSun),0.)*.55+pow(max(dot(-V,uSun),0.),4.)*.8; if(uSunCol.g>.002) emi+=alb*vec3(1.05,1.,.55)*uSunCol*back*shadowAt(vP+uSun*.35,uSun)*.62;      // the sun shining through
  } else {                                         // chain link
    vec2 g=vec2(uv.x+uv.y,uv.x-uv.y)/.085; vec2 f=abs(fract(g)-.5); float d=.5-max(f.x,f.y); float k=fw/.085; alpha=mix(1.-smoothstep(.10,.10+k*1.4,d),.36,smoothstep(.5,1.4,k)); if(alpha<.06) discard; metal=.7; rough=.45;
  }
#endif
#ifdef P_PANE
  float crk=0.; if(hN>0){ vec2 lean; if(smash(vec2(0.),fw,crk,lean)>0.) discard; N=normalize(N+hT*lean.x+hU*lean.y); }
  { vec3 R=reflect(-V,N); float F=.06+.94*pow(1.-clamp(dot(N,V),0.,1.),5.); vec3 c=mix(alb*.25*uPal[16].w,ENV(R,.05),F),dl=vec3(0.),sl=dl; lamps(vP,N,V,.15,0.,dl,sl); c+=uSunCol*pow(max(dot(R,uSun),0.),700.)*5.*shadowAt(vP,N)+sl*.6; if(crk>0.) c=mix(c,vec3(.62,.68,.70)*(ambient(N,vP.y)*.7+dl+uSunCol*.3),crk); oC=out_(c,clamp(F+.16+par+crk*.8,0.,1.)); return; }      // clear panes, blended
#endif

#ifdef P_BASE
  if(id==7){                                // metal; param = bare metal amount
    metal=par; float s=ns(uv*vec2(.7,3.)); rough=clamp(rough*(.75+.5*s),.05,1.); alb*=.82+.3*s; float rust=smoothstep(.60,.86,ns(uv*vec2(.37,.21)+vP.zx*.043)*.65+ns(uv*vec2(1.9,.55))*.45)*(1.-par); alb=mix(desat(alb,.82)*mix(.92,1.,par),vec3(.16,.075,.035),rust*.40); clear=(1.-par)*.35*(1.-rust);
  } else if(id==8||id==9){                         // planks / skate-lite plywood
    if(id==8&&par>.5){ float br=ns(uv*vec2(1.7,.30)); alb*=.45+1.0*br; rough=.95; if(hi) N=bump(N,br*close,.010); }      // bark: furrows running up the trunk
    else { float w=id==8?.14:1.22; float k=floor(uv.y/w); float f=fract(uv.y/w); vec2 q=vec2(uv.x*.35+h11(k)*7.,uv.y*(id==8?3.5:1.2)); float gr=ns(q)*.7+ns(q*vec2(3.,4.))*.3;
    alb=desat(alb,.86)*(.62+.55*gr)*(id==8?.82+.3*h11(k+2.):1.); float j=pline(uv.y/w,.004/w,f2.y/w); alb*=1.-.65*j; rough=id==8?.75:.55; if(hi) N=bump(N,gr*close-j,.0016);
    if(id==9){ float sc=smoothstep(.56,.72,texture(uNoise,uv*vec2(.12,1.9)).r); alb=mix(alb,alb*.58,sc*.5); alb*=1.-.35*smoothstep(.55,.8,ns(uv*.17+.2)); } }
  } else if(id==11){ float w=ns(uv*2.3); alb=desat(alb,.94)*(.88+.10*w+.08*ns(uv*7.1)); wrap=.30; rough=.95; spec=.03;           // cloth
  } else if(id==16){ emi=alb*(em+1.5*uGain);             // neon, lamps
  } else if(id==17){                               // car paint under clear coat. Some colours carry flakes, all carry dust near the sills and streaks where the rain ran down
    vec3 b=vB; float sat_=max(alb.r,max(alb.g,alb.b)),fl=(vId>>24&1)!=0?step(sat_,.62):0.; clear=1.; rough=max(rough,.42); alb=desat(alb,.94)*(.80+.08*ns(vP.xz*.5));
    float dust=smoothstep(.85,.22,b.y)*(.45+.55*ns(b.xy*vec2(.7,1.3)+b.z)),run=smoothstep(.50,.95,ns(vec2(b.x*2.1+b.z*1.7,b.y*.16+.3)))*smoothstep(.55,.25,abs(N.y)); dust=max(dust,run*.30)*mix(.45,1.,smoothstep(.02,.22,lum(alb))); alb=mix(alb,vec3(.13,.115,.10),dust*.42); clear=1.-dust*.62;
    if(hi&&fl>0.){ alb*=mix(.74,1.22,pow(clamp(dot(N,V),0.,1.),1.4)); metal=.38; rough=.38; float c0=smoothstep(.0035,.0012,length(fwidth(b))); if(c0>0.) alb*=1.+c0*(1.1*step(.955,h21(floor(b.xy*620.)+floor(b.z*620.)*7.))-.05); }
    if((vId>>25&1)!=0){                      // bent: the folds again, sharp to the pixel, scuffs where something rubbed, and a little bare metal where a fold is sharp enough to crack the paint
      vec4 f=folds(b); vec3 k=max(vK-.015,0.); float bent=smoothstep(.01,.06,vN.w),dm=min(k.x+k.y+k.z,1.); if(hi) N=bump(N,crease(f,k)*bent,.8);
      float n=ns(b.xy*.42+b.z*.31),m=ns(b.zy*1.3+b.x*.9),near=smoothstep(.10,.42,vN.w),rub=near*smoothstep(.55,.72,n*.5+m*.5+dm*.10),lines=ns(vec2(b.x*.55+b.z*.5,b.y*4.6)); rub*=smoothstep(.40,.64,lines)*.9+.1;
      vec4 e4=smoothstep(vec4(.80),vec4(.985),abs(f))*vec4(k.x+k.z*.5,k.x+k.z*.5,k.x*.6,k.y); float crack=max(max(e4.x,e4.y),max(e4.z,e4.w)); crack=smoothstep(.16,.46,crack*(.35+1.3*m)*smoothstep(.42,.60,n+dm*.12));
      vec3 mark=mix(vec3(.115,.11,.105),vec3(.05,.047,.044),smoothstep(.03,.30,lum(alb))); alb=mix(alb*mix(1.,.80,smoothstep(.05,.7,dm)),mark,rub*.62); alb=mix(alb,vec3(.20,.195,.19),crack*.75); metal=max(metal,crack*.55); clear*=1.-.80*max(rub,crack); rough=mix(rough,mix(.66,.42,crack),max(rub,crack)); }
  } else if(id==18){ wrap=.25; rough=.6; alb=desat(alb,1.12)*.86;            // skin
  } else if(id==20){ float g=texture(uNoise,uv*.9).b,l=ns(uv*.07); alb*=(.6+.6*l)*(.8+.4*g); rough=.95;
  } else if(id==21){ float f=fract(uv.y/.09),k=smoothstep(.045,.012,f2.y); f=sqrt(max(4.*f*(1.-f),0.)); alb*=mix(.92,.52+.48*f,k); if(hi) N=bump(N,f*k,.004); metal=.35; rough=.5;
  } else if(id==23){ rough=.9; alb*=.8+.4*texture(uNoise,uv*2.).b;
  } else if(id==24){ float g=texture(uNoise,uv*9.).b; alb*=.6+.9*g; rough=.95; }
  float dead=0.,ember=0.; if((vId>>26&1)!=0){      // the dead: grime, veins and blood laid over whatever it is, by the place on the body, so that nothing swims when they move. vK: bloody, charred, crumbling
    vec3 b=vB; float n1=ns(b.xy*vec2(1.3,1.1)+b.z*.9),n2=ns(b.zy*vec2(4.1,3.7)+b.x*3.3),n3=ns(b.xy*11.+b.z*7.); dead=1.;
    if(em<.02){
      if(id==18){ float v=1.-abs(ns(b.xy*3.1+b.z*2.3+n2*.25)*2.-1.); alb*=mix(vec3(1.),vec3(.52,.50,.62),smoothstep(.80,.97,v)*.75); alb=mix(alb,alb*vec3(.72,.55,.60),smoothstep(.48,.72,n1)*.8); alb*=.72+.5*n2; rough=.5; }
      else alb*=mix(1.,.30+.75*n2,.75*smoothstep(.30,.75,n1+.18*smoothstep(1.1,.1,b.y)));
      float low=smoothstep(.62,.0,b.y),bl=vK.x*.56-.34+n1*.55+n2*.45-.25*low+.15*smoothstep(1.0,1.35,b.y)*step(0.,b.x)*step(b.y,1.45)-.20*step(1.45,b.y)+.42*smoothstep(.075,.02,length(vec2(b.y-1.515,b.z)))*step(.04,b.x),wet_=smoothstep(.62,.74,bl); alb=mix(alb,mix(vec3(.070,.006,.004),vec3(.024,.004,.003),n3),wet_*.93); rough=mix(rough,.24,wet_*.85); spec=mix(spec,.05,wet_);
      float ch=smoothstep(1.05-vK.y*1.15,1.2-vK.y*1.15,n1*.6+n2*.5); alb=mix(alb,vec3(.012,.010,.009)*(.6+n3),ch*step(.001,vK.y)); ember=ch*step(.001,vK.y)*smoothstep(.62,.8,ns(b.xy*5.3+vec2(b.z*4.,-uTime*.10)))*.9; }
    if(vK.z>0.){ float d=ns(b.xy*3.7+b.z*2.9)*.55+n2*.30+.15*(1.-b.y*.5),k=vK.z*1.15-.08; if(d<k) discard; ember+=smoothstep(.10,.0,d-k)*2.2; alb=mix(alb,vec3(.055,.052,.050),smoothstep(0.,.35,vK.z)); em*=1.-smoothstep(.2,.7,vK.z); emi=alb*em; }
    emi+=vec3(1.,.23,.03)*ember*.55; }
#endif

  // ---- damage
#if defined(P_BASE)||defined(P_GROUND)||defined(P_WALL)||defined(P_RICH)
  if(hN>0){
    int m=0; bool solid_=true;
#ifdef P_WALL
    m=(id==1||(id==29&&!lid&&int(par*8.+.5)!=3&&int(par*8.+.5)!=4&&int(par*8.+.5)!=5&&int(par*8.+.5)!=1))?1:0;
#endif
#ifdef P_GROUND
    m=id==3||id==15?0:2;
#endif
#ifdef P_RICH
    m=id==25?2:0; solid_=id==25||id==26;
#endif
#ifdef P_BASE
    solid_=id==0||id==20;
    if(id==7||id==21||id==8||id==9){               // sheet metal is punched and dented, wood splinters along the grain
      bool wood=id>7&&id<10; vec3 al=wood&&hN>0?hT:hU; float hol=0.,raw=0.; vec3 nn=vec3(0.); for(int i=0;i<hN;i++){ float R=hB[i].w; if(R<=0.) continue; vec2 e=-hO[i]; if(wood){ float hg=nsl(vec2(gW.x*.3,gW.y*3.1)+fract(hC[i].w)*7.,0.); e.x*=.34+.5*hg; } float r=length(e)/R; r+=(R<.1?.25:.55)*(nsl(gW*(.18/max(R,.05))+fract(hC[i].w)*9.,0.)-.5); hol=max(hol,1.-smoothstep(.50,.50+fg/R+.03,r)); raw=max(raw,smoothstep(1.15,.62,r)); nn+=(hT*e.x+hU*e.y)/R*smoothstep(1.5,.7,r)*(wood?-.3:-1.1); }
      N=normalize(N+nn); if(wood) alb=mix(alb,vec3(.46,.31,.17)*(.55+.7*ns(vec2(gW.x*.8,gW.y*9.))),raw*.9); else { alb=mix(alb,vec3(.30,.30,.29),raw*.65); metal=mix(metal,.85,raw*.7); clear*=1.-raw; rough=mix(rough,.42,raw); }
      alb*=1.-.97*hol; emi*=1.-hol; if(hol>.5){ metal=0.; clear=0.; rough=1.; dao=.25; } }
#endif
    if(solid_){ Wound w=probe(alb,N0,V,rough,m,fg);
      if(w.open){                                  // through the wall: a dark room, or just the dark
        vec3 rc=vec3(.012);
#if defined(P_WALL)||defined(P_RICH)
        vec3 q3=vec3(mod(gW.x+w.at.x,4.2),mod(gW.y+w.at.y,3.4),.0); rc=roomAt(q3,vec3(dot(-V,hT),-V.y,max(dot(V,N0),.05)),vec3(4.2,3.3,4.5),h21(floor(vec2(gW.x/4.2,gW.y/3.4))),0.,0.)*.55;
#endif
        oC=out_(rc,0.); return; }
      if(w.deep>0.||w.alb!=alb){ if(w.deep>0.){ metal=w.metal; emi*=0.; clear=0.; spec=.03; wet=vec3(0.); film.y=0.; dao*=w.ao; dsh=w.sun; N=w.n;
#ifdef P_WALL
        pane=0.;
#endif
        } else N=normalize(N+w.n-N0); alb=w.alb; rough=w.rough; } }
  }
  if(hSoot>0.){ alb*=1.-.90*hSoot*(.75+.25*ns(gW*1.3)); rough=mix(rough,.97,hSoot); clear*=1.-hSoot; metal*=1.-.7*hSoot; emi*=1.-.8*hSoot; }
#endif

  // ---- lighting
  float damp=max(min(wet.x,1.),film.x), mw=0.;
  if(damp>0.){ alb*=mix(1.,.46,damp); alb=desat(alb,1.+.25*damp); rough=mix(rough,mix(.38,.27,film.x),damp*.85); spec=mix(spec,.05,damp); N=normalize(mix(N,vec3(0.,1.,0.),damp*.6+.35*film.y)); }
#if defined(P_BASE)||defined(P_WALL)
  if(uWet>0.){ float k=uWet*smoothstep(.1,.7,Ng.y+.12); alb*=1.-.35*k; rough=mix(rough,min(rough,.42),k); }
#endif
  float ndl=dot(N,uSun),sn=ndl>-wrap&&uSunCol.g>.002?shadowAt(vP,Ng)*dsh:0.,dif=max((ndl+wrap)/(1.+wrap),0.)*sn; vec3 ld=uPal[17].rgb*(lampGlow(vP)*(.6+.4*N.y)),ls=vec3(0.); lamps(vP,N,V,rough,wrap,ld,ls); vec3 amb=ambient(N,vP.y)*dao; ld*=.35+.65*dao; ls*=dao;
  vec3 F0=mix(vec3(spec),alb,metal); vec3 dcol=alb*(1.-metal);
  vec3 H=normalize(V+uSun); float a=max(rough*rough,.012),nh=max(dot(N,H),0.),vh=clamp(dot(V,H),0.,1.),nv=clamp(dot(N,V),.03,1.); float dd=nh*nh*(a*a-1.)+1.; float D=a*a/(PI*dd*dd); float k=(rough+1.)*(rough+1.)/8.; float nl=max(ndl,0.); float G=1./((nv*(1.-k)+k)*(nl*(1.-k)+k)); vec3 F=F0+(1.-F0)*pow(1.-vh,5.);
  vec3 c=dcol*(uSunCol*dif+amb+ld)+uSunCol*F*min(D*G*.25,16.)*nl*sn+ls*mix(vec3(1.),alb*14.,metal);
  vec3 R=reflect(-V,N); vec3 Fe=F0+(max(vec3(1.-rough),F0)-F0)*pow(1.-nv,5.);
#ifdef P_GROUND
  if(film.x>0.&&Ng.y>.6){ mw=(.04+.96*pow(1.-clamp(dot(normalize(mix(N,vec3(0,1,0),film.y)),V),0.,1.),mix(3.6,5.,film.y)))*mix(film.x*.95,1.,film.y)*(1.-wet.y); c*=1.-.35*film.y*film.z; } else if(hi&&uNight>.01&&Ng.y>.6) mw=uNight*(id==2||id==19?.62:.20)*pow(1.-max(V.y,0.),3.)*(1.-wet.y)*(.55+.9*ns(vP.xz*.05));      // the reflection itself is added by the screen-space pass
  if(!hi||mw==0.||film.x<=0.)
#endif
  if(rough<.86||metal>.3) c+=ENV(R,rough)*Fe*mix(.55,1.,metal)*(1.-rough*.55);
#ifdef P_BASE
  if(clear>0.){ float Fc=.04+.96*pow(1.-nv,5.); vec3 dl=vec3(0.),sl=dl; if(uGridP.w>.5) lamps(vP,N,V,.12,0.,dl,sl); c=mix(c,ENV(R,id==17?.21:mix(.05,.20,uNight)),Fc*clear); c+=(uSunCol*pow(max(dot(R,uSun),0.),420.)*5.*sn+sl)*clear; }
  if(id==18) c+=vec3(.5,.13,.06)*dcol*uSunCol*smoothstep(-.35,.15,ndl)*smoothstep(.45,.05,ndl)*sn*.5;
  if((id==18||id==11)&&uNight>.01) c+=dcol*vec3(.70,.82,1.)*uNight*(.055+.24*pow(1.-nv,2.5)*max(.35+N.y,0.))*smoothstep(16.,6.,distance(vP,uCam));      // people close by never sink into the dark altogether
  if(dead>0.&&uNight>.01) c+=(alb*.5+.018)*vec3(.55,.78,1.)*uNight*(.05+.55*pow(1.-nv,3.)*max(.45+N.y,0.))*smoothstep(42.,10.,distance(vP,uCam));      // a cold edge around the dead, so that a horde reads as one against the night
#endif
  if(uRainP.x>0.){ float L=distance(vP,uCam); c+=dcol*vec3(1.,.93,.82)*uRainP.x*max(dot(N,V),0.)/(1.+.07*L*L); }      // the lamp on the video camera, in replays of tricks after dark
#ifdef P_GROUND
  if(wet.y>.004&&Ng.y>.6){                         // the block's puddles: a clean mirror of the scene, disturbed by drops and wheels
    vec2 p=vP.xz; vec2 g=waves(p,13.)*.0022; vec2 jp=p-uPud[1].xy+vec2(.5,.75); float jet=uNPud>1?smoothstep(2.2,.2,length(jp)):0.; if(jet>.01) g+=dropRings(p,.34,1.9)*.085*jet+waves(p*1.7,16.)*.012*jet; g+=dropRings(p,1.7,.35)*.012; if(uRain>.02) g+=dropRings(p,.5,1.6)*.05*uRain; g+=wakeRings(p)*.075; g*=1.-.8*smoothstep(.01,.08,fg);
    vec3 wn=normalize(vec3(-g.x,1.,-g.y)); float Fw=.05+.95*pow(1.-clamp(dot(wn,V),0.,1.),3.4); bool mir=hi&&abs(vP.y-uPlane)<.2;
    vec3 rf=mir?mirror(g*vec2(.75,.55)):ENV(reflect(-V,wn),.05); float s=pow(max(dot(wn,H),0.),900.)*sn; c=mix(c,c*mix(.85,.50,wet.z)*(1.-Fw)+rf*Fw+uSunCol*s*6.,wet.y);
    if(jet>.3){ float fo=smoothstep(.45,1.,jet)*smoothstep(.40,.86,nsl(p*.9+vec2(-uTime*.05,uTime*.21),.5)*.6+nsl(p*2.3-vec2(uTime*.11,uTime*.33),0.)*.4); c=mix(c,vec3(.80,.84,.86)*(uPal[8].rgb*.52+ld*.28+uSunCol*sn*.42),fo*.75*wet.y); }      // churned white where the hydrant lands
  }
#endif
#ifdef P_WALL
  c=mix(c,glass+ls*.5,pane);
#endif
  c+=emi;
#ifdef P_CUT
  oC=out_(c,alpha);
#else
  oC=out_(c,mw*(1.-hazeAmt(vP)));
#endif
}
