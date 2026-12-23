layout(location=0) in vec2 aP; layout(location=1) in vec2 aN; layout(location=2) in vec3 aW; layout(location=3) in vec4 aC; uniform vec2 uX,uY,uO,uScr; uniform float uPpm; out vec4 vC;
void main(){ vec2 q=aP+aN*(max(aW.x,aW.y/uPpm)+(aW.z-.5)/uPpm),s=vec2(dot(uX,q),dot(uY,q))+uO; vC=vec4(aC.rgb,aC.a*(1.-aW.z)); gl_Position=vec4(s.x/uScr.x*2.-1.,1.-s.y/uScr.y*2.,0.,1.); }
