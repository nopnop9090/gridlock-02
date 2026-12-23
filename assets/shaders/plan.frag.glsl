in vec4 vC; out vec4 o; uniform vec3 uRound; void main(){ o=vC; if(uRound.z>0.) o.a*=clamp(uRound.z-distance(gl_FragCoord.xy,uRound.xy)+.5,0.,1.); }
