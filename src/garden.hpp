#include "colonies.hpp"
// Each colony has a shared root. Branches with matching path prefixes
// share their skeleton until they fork. Only soft tissues drift in current.
const char* gardenVertex=R"GLSL(#version 150
uniform float time,aspect;
uniform vec4 root;
uniform int species;
out vec4 tissue;
out vec3 pigment;
float rnd(float x){return fract(sin(x*13.47+root.x*47.)*4375.3);}
void main(){
 int id=gl_VertexID/50;
 vec2 uv=vec2(gl_VertexID%2,(gl_VertexID/2)%25)/vec2(1,24);
 float a=uv.x*2.-1., t=uv.y, seed=float(id)+1.;
 float r=rnd(seed),s=rnd(seed+231.),b=rnd(seed+499.);
 float phase=time*.82+root.x*10.+r*.85;
 float surge=sin(phase-t*2.7)+.33*sin(phase*1.71-t*4.);
 float h=root.z;
 vec2 p;
 float z=root.w+.05*b;
 float w;
 if(species==0){
   // Twisted ribbon leaves with a stiff base and flexible tip.
   float bend=(r-.5)*1.12;
   float len=.38+.64*s;
   p=vec2(bend*(.21+t*t*.72)+t*(.09*sin(6.*t+seed)+.12*surge),t*len);
   w=(.012+.027*b)*sqrt(max(0.,1.-t*t))*(.63+.37*sin(6.*t+seed));
   pigment=mix(vec3(.015,.23,.22),vec3(.39,.68,.22),b*b);
 }else if(species==1 || species==2){
   // Five orders of calcified branches, with illuminated growing tips.
   p=vec2(0);
   bool polyp=id>=128;
   id=id%128;
   float path=floor(float(id)/32.)+1., angle=(path-2.5)*.51;
   float reach=.22;
   float level=polyp?6.:min(6.,t*6.35);
   for(int i=0;i<6;i++){
     float stepLen=reach*(.72+.48*rnd(path));
     float f=clamp(level-float(i),0.,1.);
     p+=vec2(sin(angle),cos(angle))*stepLen*f;
     path=path*2.+float((id>>(4-min(i,4)))&1)+8.;
     angle=angle*.56+((id>>(4-min(i,4))&1)==0?-.38:.38)+.58*(rnd(path+30.)-.5);
     reach*=.79+.121*rnd(path+80.);
   }
   p.x*=1.24;
   float cap=smoothstep(.90,1.,t);
   w=(.017+.044*pow(1.-t,2.4))*sqrt(max(0.,1.-cap*cap));
   p.y+=.018*cap;
   if(polyp){
      float open=.62+.38*sin(time*1.25+seed);
      p+=vec2(.016*sin(phase*1.7+seed+t)*t,.012+t*.036*open);
      w=.005*(1.+.6*t)*sqrt(1.-smoothstep(.8,1.,t));
      t=.97;
      z-=.075;
   }
   pigment=species==1?vec3(.94,.32,.23):vec3(.64,.36,.78);
   pigment=mix(pigment,vec3(1.,.84,.63),smoothstep(.82,1.,t)*.86);
   z+=.018*sin(path*3.);
 }else{
   // Anemone tentacles open and contract independently.
   float spread=r-.5;
   p=vec2(spread*(.9+.7*t)+.18*surge*t*t+.052*sin(7.*t+seed)*t,
          (.5+.49*s-.38*abs(spread))*t*(.93+.07*sin(phase+seed)));
   w=(.027+.026*b)*(1.+.62*smoothstep(.78,.96,t))*sqrt(1.-smoothstep(.91,1.,t));
   pigment=mix(vec3(.13,.25,.32),species==3?vec3(.97,.44,.28):vec3(.19,.89,.68),t);
   pigment+=vec3(.32,.23,.19)*smoothstep(.84,.96,t);
 }
 p.x+=a*w;
 vec2 world=root.xy+h*p/vec2(aspect,1.);
 tissue=vec4(a,t,b,world.y);
 gl_Position=vec4(world*2.-1.,z+.013*abs(a)-.02*t,1.);
}
)GLSL";
const char* gardenFragment=R"GLSL(#version 150
uniform int species;
uniform float time;
in vec4 tissue;
in vec3 pigment;
out vec4 frag;
void main(){
 float a=tissue.x,t=tissue.y,b=tissue.z;
 float l=sqrt(max(0.,1.-a*a));
 float grain=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.005837))));
 float shade=.42+.54*l-.16*a;
 if(species==0){
   shade*=.75+.17*cos(a*13.)+.24*exp(-abs(a)*24.)+.14*sin(9.*t+18.*b);
 }else if(species<3){
   shade*=.80+.35*grain+.085*sin(125.*t+2.*a);
 }
 vec3 c=pigment*shade*(.5+.54*t)*(.68+.38*b);
 c+=vec3(.045,.09,.078)*pow(l,12.)*t;
 c*=.93+.07*sin(gl_FragCoord.x*.054+time+t*8.);
 c=mix(c,vec3(.008,.22,.28),.38*smoothstep(.59,.98,gl_FragCoord.z));
 frag=vec4(c*smoothstep(-.05,.11,tissue.w),1.);
}
)GLSL";
