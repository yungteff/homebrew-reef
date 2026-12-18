#pragma once
const char *octoVertex=R"GLSL(#version 150
uniform vec4 pose,motion;
uniform float aspect;
out vec3 local,norm;
out vec2 uv;
flat out int part;
const float pi=3.14159265;
// A swept surface from the crown of the mantle to the web between the arms.
vec3 mantle(float t,float a){
    float breath=sin(motion.x*1.35);
    float shoulder=smoothstep(.105,.61,t);
    float skirt=smoothstep(.68,1.,t);
    float x=-.165+.265*shoulder;
    float y=.677-1.079*t+.021*breath*(1.-t);
    float r=sqrt(max(0.,1.-pow(1.-2.*clamp(t/.88,0.,1.),2.)));
    r=r*(.423+.013*breath)*(1.-.22*shoulder);
    r=mix(r,.35+.085*skirt,smoothstep(.26,.64,t));
    r*=1.-smoothstep(.88,1.,t);
    r+=.039*skirt*cos(8.*a)*(1.-smoothstep(.88,1.,t));
    float hood=exp(-92.*(t-.49)*(t-.49))*pow(abs(sin(a+.62)),8.);
    return vec3(x+r*cos(a),y+.042*hood-.048*sin(a)*skirt,-.115+.195*shoulder+.91*r*sin(a)+.045*hood);
}
// Stagger the support stroke. Tips trail the thicker bases and coil back.
vec3 arm(float t,float i){
    float beat=motion.x+i*2.39;
    float a=i*.785398+.18+.13*sin(i*3.);
    float lift=max(0.,sin(beat));
    float sweep=.25*sin(beat*.65-5.*t)+.19*sin(i*3.+4.*t);
    float len=1.03+.23*cos(i*3.1)+.09*sin(beat)*motion.y;
    float curl=smoothstep(.61,1.,t);
    float angle=curl*(3.25+1.6*sin(i+beat*.55));
    float radius=.17+len*(t-.055*log(1.+exp((t-.665)/.055)))+.113*sin(angle);
    float y=-.097-.287*smoothstep(-.05,.48,t);
    y+=.085*sin(7.*t+beat)*sin(pi*t)+.12*lift*motion.y*sin(pi*t);
    y+=.118*(1.-cos(angle));
    vec3 p=vec3(.11+cos(a+sweep)*radius,y,.05+.78*sin(a+sweep)*radius);
    p.y-=.132*p.z;
    p.x-=.12*motion.y*sin(beat-3.*t)*t;
    if(i<1.||i>6.)p+=motion.z*t*t*vec3(.18,.70,.04);
    return p;
}
void main(){
    part=gl_VertexID/1089;
    int j=gl_VertexID%1089;
    uv=vec2(j%33,j/33)/32.;
    float t=uv.x,a=uv.y*2.*pi;
    vec3 n=vec3(sin(pi*t)*cos(a),cos(pi*t),sin(pi*t)*sin(a));
    vec3 p;
    if(part==12){
        p=vec3((uv.x-.5)*2.8,-.425+(uv.y-.5)*.49,-1.);
    }else if(part<2){
        float v=.5*(float(part)+t);
        p=mantle(v,a);
        vec3 dv=mantle(v+.002,a)-mantle(v-.002,a);
        vec3 da=mantle(v,a+.002)-mantle(v,a-.002);
        n=v<.001?vec3(0,1,0):normalize(cross(da,dv));
    }else if(part<4){
        vec3 center=mantle(.462,part==2?1.06:-.52);
        center+=vec3(-.037,.018,-.033);
        p=center+n*vec3(.102,.092,.084);
    }else{
        float i=float(part-4);
        vec3 axis=normalize(arm(t+.002,i)-arm(t-.002,i));
        vec3 right=normalize(cross(axis,vec3(0,1,0)));
        vec3 up=cross(right,axis);
        n=up*cos(a)+right*sin(a);
        float radius=.008+.153*pow(1.-t,1.27);
        p=arm(t,i)+radius*n;
    }
    if(part!=12)p.y=-.29+(p.y+.29)*.87;
    local=p;norm=n;
    float yaw=(1.-motion.w)*.965;
    mat2 turn=mat2(cos(yaw),sin(yaw),-sin(yaw),cos(yaw));
    if(part!=12)p.xz=turn*p.xz;

    gl_Position=vec4((pose.xy+pose.z*p.xy/vec2(aspect,1.))*2.-1.,pose.w-.3-p.z*.071,1.);
}
)GLSL";
const char *octoSkin=R"GLSL(#version 150
uniform vec4 motion;
uniform float cover,time;
uniform vec4 pose;
flat in int part;
in vec3 local,norm;
in vec2 uv;
out vec4 frag;
vec3 ring(vec3 base,float d,float mask){
    float stripe=abs(d-.163);
    base=mix(base,vec3(.027,.065,.145),mask*(1.-smoothstep(.096,.126,stripe)));
    return mix(base,vec3(.075,.49,.95),mask*(1.-smoothstep(.047,.073,stripe)));
}
void main(){
    if(part==12){
        frag=vec4(.008,.025,.038,.72*(1.-smoothstep(.06,.49,length(uv-.5))));
        gl_FragDepth=.99;
        return;
    }
    gl_FragDepth=gl_FragCoord.z;
    vec3 n=normalize(norm);
    float yaw=(1.-motion.w)*.965;
    n.xz=mat2(cos(yaw),sin(yaw),-sin(yaw),cos(yaw))*n.xz;

    vec3 ink=vec3(.032,.039,.061);
    vec3 gold=vec3(.95,.64,.22);
    vec3 ivory=vec3(1.,.94,.76);
    vec3 c=mix(vec3(.85,.23,.053),vec3(1.,.47,.068),smoothstep(-.26,.62,local.y));
    // Iridescent rings follow the mantle and arms in their own surface coordinates.
    if(part<2){
        float v=(float(part)+uv.x)*.5;
        vec2 st=vec2(uv.y*11.+.31*sin(v*15.),v*8.);
        st.x+=mod(floor(st.y),2.)*.5;
        float d=length(fract(st)-.5);
        float mask=smoothstep(.12,.22,v)*(1.-smoothstep(.325,.38,v));
        c=ring(c,d,mask);
    }
    if(part>=4){
        float edge=abs(uv.y-.5);
        c=mix(c,vec3(.98,.72,.44),1.-smoothstep(.147,.189,edge));
        float cups=length(vec2(fract(uv.x*15.)-.5,(edge-.082)*4.6));
        c=mix(c,ivory,1.-smoothstep(.235,.31,cups));
        c*=.77+.23*smoothstep(.045,.15,cups);
        float d=length(vec2(fract(uv.x*6.)-.5,(edge-.327)*6.));
        c=ring(c,d,1.-smoothstep(.48,.69,uv.x));
        c=mix(c,ink,.61*smoothstep(.85,.96,uv.x));
    }
    c*=.93+.07*cos(local.y*8.+local.x*2.);
    c=mix(c,vec3(.34,.18,.245),cover*.81);
    bool eye=part==2||part==3;
    if(eye){
        float phi=part==2?.29:1.55;
        vec2 q=vec2(norm.x*cos(phi)-norm.z*sin(phi),norm.y-.16);
        if(norm.z*cos(phi)+norm.x*sin(phi)<0.)q.x+=3.;
        float r=length(q*vec2(1.,1.02));
        c=mix(c,ink,1.-smoothstep(.74,.82,r));
        c=mix(c,gold,1.-smoothstep(.61,.67,r));
        c=mix(c,vec3(.004,.012,.02),1.-smoothstep(.39,.46,r));
        c+=vec3(.93)*exp(-64.*dot(q-vec2(.16,.22),q-vec2(.16,.22)));
    }
    vec3 l=normalize(vec3(-.34,.83,.62));
    float spec=pow(max(0.,dot(n,normalize(l+vec3(0,0,1)))),eye?55.:15.);
    float light=max(0.,dot(n,l));
    c*=vec3(.52,.60,.69)+light*vec3(.65,.62,.49);
    c+=vec3(.72,.93,1.)*(spec*(eye?.68:.16)+.096*pow(1.-abs(n.z),3.));
    float wave=sin(local.x*6.+time+pose.x*28.)+cos(local.y*10.+time*.81);
    c+=.105*light*exp(-10.*wave*wave);
    frag=vec4(mix(c,vec3(.018,.28,.37),pose.w*.67),1.);
}
)GLSL";
