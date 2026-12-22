in vec2 vQ; in vec3 vC; out vec4 o; void main(){ float a=(1.-abs(vQ.x))*smoothstep(0.,.25,vQ.y)*smoothstep(1.,.6,vQ.y)*.62; o=vec4(vC*a,a*.16); }
