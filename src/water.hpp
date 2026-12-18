const char* quad=R"GLSL(#version 150
out vec2 uv;
void main(){
 uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
 gl_Position=vec4(uv*2.-1.,0.999,1.);
}
)GLSL";
const char* ocean=R"GLSL(#version 150
in vec2 uv;
out vec4 frag;
uniform float time,aspect;
float hash(vec2 p){
 vec3 q=fract(p.xyx*vec3(.1031,.1030,.0973));
 q+=dot(q,q.yzx+33.33);
 return fract((q.x+q.y)*q.z);
}
float noise(vec2 p){
 vec2 a=floor(p),b=fract(p);b=b*b*(3.-2.*b);
 return mix(mix(hash(a),hash(a+vec2(1,0)),b.x),mix(hash(a+vec2(0,1)),hash(a+1.),b.x),b.y);
}
float rough(vec2 p){
 return noise(p)*.54+noise(p*2.15)*.25+noise(p*4.6)*.13+noise(p*9.5)*.08;
}
float web(vec2 p){
 vec2 q=vec2(sin(p.x+sin(p.y+time*.36)),cos(p.y+cos(p.x-time*.31)));
 return pow(max(0.,1.-abs(q.x+q.y)*.9),6.);
}
void main(){
 float y=uv.y,x=(uv.x-.5)*aspect,t=time*.09;
 vec2 p=vec2(x,y);
 float glow=exp(-2.6*length(vec2(x+.21,1.-y)));
 vec3 c=mix(vec3(.006,.065,.139),vec3(.012,.42,.55),y*y);
 float a=(x+.21)/(1.46-y);
 float rays=rough(vec2(a*17.+.11*sin(y*5.+t),t))+.28*noise(vec2(a*75.,t));
 c+=glow*(vec3(.14,.55,.49)+vec3(.35,.52,.53)*(rays-.52)*.85);
 c+=vec3(.02,.13,.15)*rays*y;
 if(y>.71){
  vec2 s=vec2(x*.85,1.)*6./(1.12-y);
  c+=vec3(.29,.48,.48)*smoothstep(.71,1.,y)*(.24*web(s)+1.2*(rough(s*.45+t)-.4))*(.5+glow);
 }
 float edge=pow(abs(uv.x*2.-1.),3.);
 if(y<.55){
  for(int i=0;i<3;i++){
   float z=float(i);
   vec2 r=p*vec2(5.,3.)+z*13.;
   float n=rough(r)+.14*rough(p*60.);
   float h=.13-.064*z+edge*.21+(n-.45)*.38;
   vec3 rock=vec3(.007,.17,.23)*(1.-z*.32)*(.35+n);
   c=mix(c,rock,smoothstep(-.003,.003,h-y)*(.53+.21*z));
  }
  float floorY=.148+.025*noise(vec2(x*4.,1.))-.09*edge;
  if(y<floorY){
   vec2 s=vec2(x,1.)*3./(.25-y);
   float l=web(s+sin(s.yx*.6))+.6*web(s*1.34);
   vec3 sand=vec3(.165,.35,.36)*(.65+.4*rough(s)+.35*l+.12*hash(p*1200.));
   c=mix(c,sand,smoothstep(0.,.11,floorY-y));
  }
  float n=rough(p*8.)+.23*rough(p*48.);
  float h=edge*.32+(n-.57)*.32-.045;
  if(y<h)c=vec3(.006,.048,.066)*(.55+n)+vec3(.02,.12,.105)*smoothstep(-.05,0.,y-h)*n;
 }
 for(int i=0;i<3;i++){
  vec2 q=(p+vec2(.01*sin(t*3.+y*4.+i),-t*(.09+.04*i)))*(15.+i*8.);
  float b=hash(floor(q));
  c+=vec3(.45,.83,.94)*smoothstep(.74,1.,b)*(1.-smoothstep(0.,.038-.008*i,length(fract(q)-.5)))*.48;
 }
 frag=vec4(c*(1.-.33*dot(uv-.5,uv-.5)),1.);
}
)GLSL";
