in vec3 vP; in vec2 vUV; flat in int vId;
uniform sampler2DArray uAtlas;
void main(){ int id=vId&255; if(id==13){ vec2 g=vec2(vUV.x+vUV.y,vUV.x-vUV.y)/.085; vec2 f=abs(fract(g)-.5); if(.5-max(f.x,f.y)>.13) discard; }
  if(id==12){ float par=float((vId>>8)&255)/255.; vec2 dx=dFdx(vUV),dy=dFdy(vUV); if(textureGrad(uLeaf,vec3(leafUV(vUV,par),leafLayer(par,length(dFdx(vP))/max(length(dx),1e-7))),dx,dy).a<.5) discard; }
  if(id==6&&texture(uAtlas,vec3(fract(vUV.x),vUV.y,floor(vUV.x))).a<.4) discard; }
