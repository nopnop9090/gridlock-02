layout(location=0) in vec2 aP; layout(location=1) in vec2 aU; layout(location=2) in vec4 aK; layout(location=3) in vec2 aM; layout(location=4) in vec4 aC; layout(location=5) in vec4 aD; uniform vec2 uScr;
out vec2 vU; flat out vec4 vK; flat out vec2 vM; out vec4 vC; flat out vec4 vD; void main(){ vU=aU; vK=aK; vM=aM; vC=aC; vD=aD; gl_Position=vec4(aP.x/uScr.x*2.-1.,1.-aP.y/uScr.y*2.,0.,1.); }
