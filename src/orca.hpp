#pragma once
// Orcas have their own mesh and skin: no fish fins, scales or gill slits.
const char* orcaVertex=R"GLSL(#version 150
uniform vec4 pose,anim,life;
uniform float aspect,time;
out vec3 local,pos,normal;
out vec2 param;
flat out int part;
mat2 rotateOrca(float a){return mat2(cos(a),sin(a),-sin(a),cos(a));}
float radius(float x){
 if(x<-.75)return mix(.025,.085,smoothstep(-1.,-.75,x));
 if(x<-.40)return mix(.085,.235,smoothstep(-.75,-.40,x));
 if(x<.05)return mix(.235,.325,smoothstep(-.40,.05,x));
 if(x<.40)return mix(.325,.305,smoothstep(.05,.40,x));
 if(x<.72)return mix(.305,.225,smoothstep(.40,.72,x));
 return .225*sqrt(max(0.,1.-pow((x-.72)/.28,2.)));
}
void main(){
 part=gl_VertexID/1089;
 int j=gl_VertexID%1089;
 param=vec2(j%33,j/33)/32.;
 float u=param.x,v=param.y,a=v*6.283185;
 float x=-cos(u*3.141593),r=radius(x);
 float center=.025+.025*smoothstep(.1,.75,x);
 vec3 p=vec3(x,center+r*cos(a),.78*r*sin(a));
 float side=part==4||part==6?1.:-1.;
 vec3 n=normalize(vec3(-(radius(x+.001)-radius(x-.001))*500.,cos(a),sin(a)/.78));
 if(part==1){
   // Horizontal, swept flukes with a central notch and rounded tips.
   float w=2.*u-1.,t=abs(w);
   float leading=-.91-.28*t;
   float chord=.23*pow(max(0.,1.-t*t),.55);
   float notch=.095*exp(-w*w*100.);
   p=vec3(leading-v*chord+v*notch,.025+.055*t*t+.018*sin(3.141593*v),.53*w);
   n=vec3(0,1,0);
 }else if(part==2){
   // Broad root and a tall, gently swept dorsal fin.
   float base=mix(-.43,.10,v);
   float front=mix(.10,-.19,u);
   float back=mix(-.43,-.205,u)+.055*sin(3.141593*u);
   p=vec3(mix(back,front,v),radius(base)*(1.-u)+.79*u,.012*sin(v*3.141593)*(1.-u));
   n=vec3(0,0,1);
 }else if(part==4||part==5){
   // Rounded paddle flippers rather than pointed shark pectoral fins.
   float width=(.065+.13*sin(3.141593*u))*sqrt(max(0.,1.-u));
   p=vec3(.39-.31*u+(2.*v-1.)*width,-.13-.34*u,side*(.16+.30*u));
   p.y+=.035*sin(v*3.141593)*sin(u*3.141593);
   n=normalize(vec3(0,.65,side*.75));
 }else if(part==6||part==7){
   // Small dark eyes sit in front of, and below, the white eye patches.
   n=vec3(x,sin(u*3.141593)*cos(a),sin(u*3.141593)*sin(a));
   p=vec3(.705,.070,side*.179)+n*.018;
 }else if(part!=0){p=vec3(0);n=vec3(0,0,1);}
 local=p;
 if(part==0){
   float jaw=smoothstep(.53,.96,p.x)*(1.-smoothstep(-.08,.015,p.y));
   p.y-=.10*life.x*jaw;
 }
 // Cetacean thrust moves the tail vertically. Yaw bends only during turns.
 float arm=max(0.,.20-p.x);
 float amplitude=.035+.055*anim.w;
 float wave=anim.z+p.x*2.15;
 p.y+=amplitude*arm*arm*sin(wave);
 float pitch=amplitude*arm*(2.15*arm*cos(wave)-2.*sin(wave));
 n.xy=rotateOrca(atan(pitch))*n.xy;
 float arc=.32*life.z*arm;
 p.z+=.5*arc*arm;
 n.xz=rotateOrca(-arc)*n.xz;
 float roll=-.28*life.z+.09*sin(anim.z*.45+pose.w);
 p.yz=rotateOrca(roll)*p.yz;n.yz=rotateOrca(roll)*n.yz;
 p.xy=rotateOrca(anim.y)*p.xy;n.xy=rotateOrca(anim.y)*n.xy;
 p.xz=rotateOrca(anim.x)*p.xz;n.xz=rotateOrca(anim.x)*n.xz;
 pos=p;normal=n;
 gl_Position=vec4((pose.xy+pose.z*p.xy/vec2(aspect,1.))*2.-1.,pose.w-.3-p.z*.089,1.);
}
)GLSL";
const char* orcaSkin=R"GLSL(#version 150
in vec3 local,pos,normal;
in vec2 param;
flat in int part;
uniform vec4 pose,anim,life;
uniform float time;
out vec4 frag;
void main(){
 vec3 black=vec3(.008,.012,.017),white=vec3(.95,.97,.94);
 vec3 col=black;
 float x=local.x,y=local.y;
 bool eye=part==6||part==7;
 if(part==0){
   // White chin and belly, with a rising flank blaze behind the flippers.
   float bellyLine=-.17+.095*smoothstep(.35,.85,x);
   float flank=.14*exp(-pow((x+.48)/.25,2.));
   float belly=1.-smoothstep(bellyLine+flank-.012,bellyLine+flank+.012,y);
   vec2 patch=vec2((x-.455)/.155,(y-.145-.15*(x-.455))/.066);
   float eyePatch=1.-smoothstep(.88,1.04,length(patch));
   float saddle=exp(-pow((x+.42)/.19,2.))*smoothstep(.11,.24,y);
   col=mix(col,vec3(.28,.31,.32),saddle*.8);
   col=mix(col,white,max(belly,eyePatch));
   float mouth=-.064-.045*(1.-x);
   float lip=(1.-smoothstep(.006,.013+.040*life.x,abs(y-mouth)))*smoothstep(.55,.74,x);
   col=mix(col,vec3(.004,.006,.009),lip);
 }else if(eye){
   col=vec3(.006,.009,.012);
   float glint=exp(-16000.*dot(local.xy-vec2(.710,.077),local.xy-vec2(.710,.077)));
   col+=vec3(.65)*glint;
 }else if(part==1&&normal.y<0.){col=white*.85;}
 vec3 n=normalize(normal);
 if(part!=0&&!eye){
   n=normalize(cross(dFdx(pos),dFdy(pos)));
   if(n.z<0.)n=-n;
 }
 vec3 lightDir=normalize(vec3(-.34,.83,.62));
 float diffuse=max(0.,dot(n,lightDir));
 float spec=pow(max(0.,dot(n,normalize(lightDir+vec3(0,0,1)))),eye?72.:38.);
 col*=vec3(.58,.65,.72)+diffuse*vec3(.53,.50,.40);
 col+=vec3(.55,.77,.88)*spec*(eye?.40:.11);
 float ripple=sin(x*6.+time+pose.x*28.)+cos(y*10.+time*.81);
 col+=.022*diffuse*exp(-10.*ripple*ripple);
 frag=vec4(mix(col,vec3(.018,.28,.37),pose.w*.42),1.);
}
)GLSL";
