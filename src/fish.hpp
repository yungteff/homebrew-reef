const char* model=R"GLSL(#version 150
uniform vec4 pose,anim;
uniform float aspect,time;
uniform int kind,species;
uniform vec4 life;
uniform vec4 wounds[3];
out vec3 local,pos,normal;
out vec2 param;
flat out int part;
float profile(float x){
 if(species==6)return sqrt(max(0.,1.-x*x))*(.79+.31*x+.14*cos(3.2*x)-.32*smoothstep(.57,1.,x));
 float taper=kind==2?.47:kind==1?.36:.28;
 return sqrt(max(0.,1.-x*x))*(.84+.27*x+.15*cos(3.75*x)-taper*smoothstep(.52,1.,x));
}
mat2 rotate(float a){return mat2(cos(a),sin(a),-sin(a),cos(a));}
void main(){
 part=gl_VertexID/1089;
 int j=gl_VertexID%1089;
 param=vec2(j%33,j/33)/32.;
 float u=param.x,v=param.y,a=v*6.283185;
 float h=species==6?.241:kind==0?.398:kind==1?.478:.57;
 float x=-cos(u*3.141593),r=profile(x);
 float arch=.045*(1.-x*x);
 vec3 p=vec3(x,h*r*cos(a)+arch,.27*r*sin(a));
 float breath=exp(-65.*(x-.48)*(x-.48))*.012*sin(time*4.+pose.w);
 p.z+=breath*sin(a);
 float slope=(profile(x+.001)-profile(x-.001))*500.;
 vec3 n=normalize(vec3(-slope+.09*x*cos(a)/h,cos(a)/h,sin(a)/.27));
 float side=part%2==0?1.:-1.;
 if(part==1){
  float w=v*2.-1.;
  float fork=kind==0?-.13:kind==1?.175:.035;
  p=vec3(-.72-u*(.65+fork*w*w),w*(.062+(.26+.04*float(kind))*pow(u,1.35)),.018*sin(anim.z)*u);
 }else if(part==2 || part==3){
  float reach=part==2?1.46:1.04;
  float base=-.83+reach*u;
  float ridge=pow(max(0.,sin(3.14159*u)),.63);
  float sweep=(.19+.078*sin(4.6*u))*ridge;
  if(kind==0)sweep*=.84+.16*cos(u*10.);
  p=vec3(base-.145*v*ridge,side*(h*profile(base)*.82+v*sweep)+.045*(1.-base*base),.014*sin(u*8.+anim.z));
 }else if(part==4 || part==5){
  // Paired fins spread to brake and steer asymmetrically in turns.
  float stroke=sin(time*4.+pose.w*18.+.42*anim.z+side*.35);
  float flare=(1.-anim.w)*.085+side*.09*life.z;
  float w=v*2.-1.;
  p=vec3(.32-(.49+.078*stroke)*u+.105*w*w*u,-.018-.157*u+.12*w*(.37+.73*u),
          side*(.244+(.15-.10*stroke+flare)*u));
 }else if(part==6 || part==7){
  p=vec3(.68,h*.295,side*.174)+vec3(x,sin(u*3.141593)*cos(a),sin(u*3.141593)*sin(a))*.086;
  n=vec3(x,sin(u*3.141593)*cos(a),sin(u*3.141593)*sin(a));
 }else if(part>=8){
  p=vec3(.22-.40*u+.15*v*u,-h*(.54+.68*u)+.025*v,side*(.104+.059*u));
 }
 if(species==6){
   if(part==1){
     float w=2.*v-1.;
     p=vec3(-.77-u*(.34+.37*abs(w)+.12*w),w*(.047+u*(.29+.11*w)),0.);
   }else if(part==2||part==3){
     float base=part==2?-.32+.53*u:-.66+.23*u;
     float height=part==2?.33:.115;
     p=vec3(mix(base,part==2?-.26:-.62,v),side*(h*.57+height*v)+.04,0.);
   }else if(part==4||part==5){
     p=vec3(mix(.13+.29*v,-.24,u),-.058-.235*u,side*(.142+.53*u));
   }else if(part==6||part==7){
     p=vec3(.68,h*.295,side*.18)+n*.049;
   }else if(part>=8){
     p=vec3(-.17-.22*u+.12*v*(1.-u),-.128-.088*u,side*(.055+.083*u));
   }
 }
 if(species==3)p.y*=.82;
 if(species==4)p.x+=.12*smoothstep(.71,1.,p.x);
 if(part==0){
    p.x+=.043*life.x*smoothstep(.78,.97,x);
    p.y-=.094*life.x*smoothstep(.78,.97,x)*(1.-smoothstep(-.05,.02,p.y));
    p.y-=.026*life.w*smoothstep(.0,.29,-p.y)*exp(-6.*x*x);
 }
 local=p;
 if(species==3)local.y/=.82;
 if(species==4)local.x-=.12*smoothstep(.71,1.,x);
 // Bend the spine along a circular arc behind the gills. When the
 // nose yaws, the rear retains its previous tangent and follows through.
 float arm=max(0.,(species==6?.66:.42)-p.x);
 float curvature=life.z*(species==6?.49:.68);
 float arc=curvature*arm;
 float wave=anim.z+p.x*(species==6?2.25:2.85);
 float amplitude=(species==6?.035:.012)+.092*anim.w;
 float bend=amplitude*arm*arm*sin(wave);
 float slopeZ=amplitude*arm*((species==6?2.25:2.85)*arm*cos(wave)-2.*sin(wave));
 // Shorten the projected spine during each power stroke.
 float halfArc=.5*arc;
 float chord=arm*(abs(halfArc)<.0001?1.:sin(halfArc)/halfArc);
 float offset=p.z+bend;
 p.x+=arm-chord*cos(halfArc)+offset*sin(arc)+.32*bend*bend;
 p.z=chord*sin(halfArc)+offset*cos(arc);
 n.xz=rotate(-arc+atan(slopeZ))*n.xz;
 float roll=-.32*life.z+.022*sin(anim.z);
 p.yz=rotate(roll)*p.yz;
 n.yz=rotate(roll)*n.yz;
 p.xy=rotate(anim.y)*p.xy;
 n.xy=rotate(anim.y)*n.xy;
 p.xz=rotate(anim.x)*p.xz;
 n.xz=rotate(anim.x)*n.xz;
 pos=p;normal=n;
 gl_Position=vec4((pose.xy+pose.z*p.xy/vec2(aspect,1.))*2.-1.,pose.w-.3-p.z*.089,1.);
}
)GLSL";
const char* skin=R"GLSL(#version 150
in vec3 local,pos,normal;
in vec2 param;
flat in int part;
uniform int kind,species;
uniform vec4 life;
uniform vec4 wounds[3];
uniform vec4 pose,anim;
uniform float time;
uniform bool wild;
out vec4 frag;
float stripe(float d,float w){return 1.-smoothstep(w,w+.019,abs(d));}
void main(){
 bool eye=part==6||part==7;
 bool fin=part!=0&&!eye;
 float biteRim=0.;
 if(species==6&&!eye){
   for(int i=0;i<3;i++)if(wounds[i].z>0.){
     vec2 q=(local.xy-wounds[i].xy)/vec2(wounds[i].z*1.25,wounds[i].z);
     float edge=length(q)+.045*cos(atan(q.y,q.x)*7.);
     if(edge<.72)discard;
     biteRim=max(biteRim,(1.-smoothstep(.76,1.08,edge))*min(1.,.55+wounds[i].w));
   }
 }
 vec3 n=fin?normalize(cross(dFdx(pos),dFdy(pos))):normalize(normal);
 float x=local.x,y=local.y,u=param.x,v=param.y;
 vec3 ink=vec3(.032,.039,.061), gold=vec3(1.,.72,.064);
 vec3 col;
 float opacity=1.;
 if(kind==0){
  col=mix(vec3(1.,.29,.028),vec3(1.,.61,.12),smoothstep(.15,.96,x)-.22*y);
  float d=min(min(abs(x-.446+.042*sin(y*9.))-.101,abs(x+.16-.125*exp(-y*y*54.))-.105),abs(x+.716)-.062);
  col=mix(ink,col,smoothstep(.024,.051,d));
  col=mix(vec3(1.,.99,.935),col,smoothstep(-.012,.013,d));
 }else if(kind==1){
  col=mix(vec3(.045,.15,.68),vec3(.115,.59,1.),smoothstep(-.06,.42,-y));
  float band=abs(y-.185+.26*x*x)-.083;
  if(x<.29)band=min(band,abs(y+.12-.38*x)-.064);
  col=mix(ink,col,smoothstep(-.012,.018,band));
  if(x<-.58+abs(y)*.9)col=gold;
 }else{
  col=mix(vec3(1.,.95,.74),gold,smoothstep(.09,.46,abs(x)+y*.2));
  col*=1.-.09*stripe(sin(53.*(x-.66*abs(y))),.28);
  col=mix(ink,col,smoothstep(.065,.098,abs(x-.71+.43*y)));
  col=mix(ink,col,smoothstep(.081,.128,abs(x+.42-.34*y)));
 }
 if(species==6){
    col=mix(vec3(.91,.935,.91),vec3(.31,.44,.53),smoothstep(-.105,.056,y));
    if(wild){
      float bars=cos(31.*x+2.*sin(y*13.));
      col*=1.-.56*smoothstep(.33,.9,bars)*smoothstep(-.08,.14,y)*(1.-smoothstep(.24,.55,x));
    }
    float slits=abs(fract((x-.3)*21.+.17*sin(y*20.))-.5);
    if(x>.29&&x<.525)col*=1.-.6*(1.-smoothstep(.06,.18,slits))*(1.-smoothstep(.06,.105,abs(y)));
 }else if(species==5){
    vec2 grid=vec2(8.*x,9.*y);
    grid.x+=.47*sin(floor(grid.y)*7.);
    float spot=length(fract(grid)-.5);
    col=mix(vec3(.94,.74,.47),vec3(.69,.215,.105),smoothstep(-.4,.08,y));
    col*=.88+.12*sin(16.*x+sin(7.*y));
    col=mix(col,vec3(.16,.76,.93),1.-smoothstep(.085,.146,spot));
    if(wild){
      col=mix(vec3(.98,.78,.37),vec3(.25,.42,.28),smoothstep(-.38,.19,y));
      col*=.7+.3*smoothstep(.04,.25,spot);
    }
 }else if(species==3){
    col=mix(vec3(1.,.79,.035),vec3(.55,.088,.85),smoothstep(-.44,-.13,x+.15*y+.035*sin(y*55.)));
    col*=1.-.73*stripe(y-.115+.33*(x-.68),.018)*smoothstep(.15,.55,x);
 }else if(species==4){
    col=mix(vec3(.98,.95,.83),vec3(1.,.51,.075),stripe(sin(7.7*x+1.12-.72*y),.52));
    col=mix(col,ink,stripe(length(vec2(x+.48,y-.23)),.07));
 }
 if(part==0){
  vec2 st=vec2(27.*x,37.*y);
  st.x+=mod(floor(st.y),2.)*.5;
  float scale=length(fract(st)-.5);
  float mask=1.-smoothstep(.28,.61,x);
  col*=1.+mask*.066*cos(8.*scale);
  col=mix(col,vec3(.9,.91,.77),.44*smoothstep(.065,.52,-y));
  float gill=x-.47-.91*y*y-.01*sin(time*4.+pose.w);
  col*=1.-.37*stripe(gill,.007)*(1.-smoothstep(.12,.25,abs(y)));
  col*=1.-.81*stripe(y+.044-.31*(x-.85),.009+.048*life.x)*smoothstep(.802,.92,x);
  col+=.15*stripe(y+.077-.31*(x-.85),.007)*smoothstep(.82,.93,x);
  col*=1.-.48*stripe(length(vec2(x-.831,y-.062)),.011);
 }else if(fin){
  bool ridge=part==2||part==3;
  float edge=ridge?v:u;
  float rays=ridge?u:v;
  col=kind==0?vec3(1.,.43,.07):gold;
  if(kind==1&&ridge)col=vec3(.05,.19,.52);
  if(kind==2&&ridge)col=mix(col,ink,stripe(x+.39-.3*y,.094));
  if(species==3)col=part==1?gold:vec3(.56,.17,.81);
  if(species==5)col=vec3(.68,.28,.12);
  if(species==4)col=vec3(1.,.75,.39);
  float rib=.5+.5*cos(rays*(ridge?151.:87.));
  col*=.83+.17*rib;
  col=mix(col,ink,smoothstep(.8,.94,edge)*(kind==0?.91:.49));
  col+=.19*smoothstep(.965,1.,edge);
  opacity=.84+.14*rib-.24*edge;
  if(part==4||part==5)opacity-=.19;
  if(species==6){
    col=mix(vec3(.32,.44,.52),ink,smoothstep(.79,.95,edge));
    opacity=1.;
  }
 }else{
  float h=species==6?.241:kind==0?.398:kind==1?.478:.57;
  vec2 q=vec2(x-.68,y-h*.295);
  if(species==6)q*=1.76;
  float d=length(q);
  col=mix(ink,vec3(.95,.64,.22),stripe(d-.062,.004));
  col=mix(col,vec3(.004,.012,.02),1.-smoothstep(.037,.045,d));
  col+=vec3(.93)*exp(-3200.*dot(q-vec2(.016,.022),q-vec2(.016,.022)));
 }
 if(biteRim>0.)col=mix(col,vec3(.39,.12,.11),biteRim);
 vec3 l=normalize(vec3(-.34,.83,.62));
 float spec=pow(max(0.,dot(n,normalize(l+vec3(0,0,1)))),eye?55.:15.);
 float light=max(0.,dot(n,l));
 col*=vec3(.52,.60,.69)+light*vec3(.65,.62,.49);
 col+=vec3(.72,.93,1.)*(spec*(eye?.68:.16)+.096*pow(1.-abs(n.z),3.));
 float wave=sin(x*6.+time+pose.x*28.)+cos(y*10.+time*.81);
 col+=.105*light*exp(-10.*wave*wave);
 col=mix(vec3(dot(col,vec3(.3,.55,.15))),col,.36+.64*life.y);
 frag=vec4(mix(col,vec3(.018,.28,.37),pose.w*.67),opacity);
}
)GLSL";
