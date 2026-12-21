#pragma once
#ifdef __APPLE__
#include <OpenGL/gl3.h>
#else
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#endif
#include "tank.hpp"
#include "water.hpp"
#include "fish.hpp"
#include "octopus.hpp"
#include "orca.hpp"
#include "garden.hpp"
#include <stdexcept>
GLuint program(const char* v,const char* f){
    GLuint p=glCreateProgram();
    char log[4096]={};
    GLint ok;
    for(auto type:{GL_VERTEX_SHADER,GL_FRAGMENT_SHADER}){
        GLuint s=glCreateShader(type);
        auto src=type==GL_VERTEX_SHADER?v:f;
        glShaderSource(s,1,&src,nullptr);
        glCompileShader(s);
        glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
        if(!ok){glGetShaderInfoLog(s,sizeof log,nullptr,log);throw std::runtime_error(log);}
        glAttachShader(p,s);glDeleteShader(s);
    }
    glLinkProgram(p);glGetProgramiv(p,GL_LINK_STATUS,&ok);
    if(!ok){glGetProgramInfoLog(p,sizeof log,nullptr,log);throw std::runtime_error(log);}
    return p;
}
struct Renderer {
    GLuint garden=program(gardenVertex,gardenFragment);
    GLuint water=program(quad,ocean),body=program(model,skin),vao;
    GLuint pellet=program(R"(#version 150
uniform vec2 xy;
void main(){gl_Position=vec4(xy*2.-1.,-.9,1.);}
)",R"(#version 150
uniform int type;
uniform float angle;
out vec4 frag;
void main(){
 vec2 q=gl_PointCoord*2.-1.;
 float r=length(q);
 vec3 c;
 if(type==3){
   if(r>.99)discard;
   c=mix(vec3(.94,.64,.27),vec3(.99,.88,.53),r);
   if(length(q-vec2(.18,-.06))<.32)c=vec3(.11,.15,.19);
   c+=.42*exp(-48.*dot(q+.32,q+.32));
 }else if(type==1){
   if(r>.96)discard;
   c=vec3(.96,.61,.23)*(.99-.3*q.y-.29*r*r);
 }else{
   q=mat2(cos(angle),sin(angle),-sin(angle),cos(angle))*q;
   if(type==0){
      if(abs(q.x)+abs(q.y)*1.95>.95)discard;
      c=vec3(.98,.74,.34)*(.87+.22*sin(q.x*5.));
   }else{
      q.y+=.36*cos(q.x*3.);
      if(abs(q.y)>.26-.15*q.x||abs(q.x)>.81)discard;
      c=vec3(1.,.58,.44)+.21*cos(q.x*17.);
   }
 }
 frag=vec4(c,1.);
}
)");
    struct Uniforms {
        GLint pose,anim,kind,species,life,wild,aspect,time,root,xy,type,angle,motion,cover,wounds;
        explicit Uniforms(GLuint p):
            pose(glGetUniformLocation(p,"pose")),anim(glGetUniformLocation(p,"anim")),
            kind(glGetUniformLocation(p,"kind")),species(glGetUniformLocation(p,"species")),
            life(glGetUniformLocation(p,"life")),wild(glGetUniformLocation(p,"wild")),
            aspect(glGetUniformLocation(p,"aspect")),time(glGetUniformLocation(p,"time")),
            root(glGetUniformLocation(p,"root")),xy(glGetUniformLocation(p,"xy")),
            type(glGetUniformLocation(p,"type")),angle(glGetUniformLocation(p,"angle")),
            motion(glGetUniformLocation(p,"motion")),cover(glGetUniformLocation(p,"cover")),wounds(glGetUniformLocation(p,"wounds[0]")){}
    };
    Uniforms fishU{body},gardenU{garden},waterU{water},foodU{pellet};
    GLuint fishGrid,smallGrid,gardenGrid,cephalopod=0,cetacean=0;
    // Share grid corners between adjacent triangles. Each part keeps its
    // own seam vertices and the original triangle order.
    static GLuint mesh(int parts,int columns,int rows,int step=1,int shortStripsFrom=-1){
        std::vector<GLuint> indices;
        GLuint stride=columns+1;
        for(int part=0;part<parts;part++){
            // The final 128 strips are short coral polyps. They only need
            // six segments, using the same shader coordinates as the stems.
            int rowStep=shortStripsFrom>=0&&part>=shortStripsFrom?4:step;
            for(int y=0;y<rows;y+=rowStep)
                for(int x=0;x<columns;x+=step){
                    GLuint a=(part*(rows+1)+y)*stride+x;
                    GLuint b=a+step,c=a+rowStep*stride;
                    indices.insert(indices.end(),{a,b,c,c,b,c+step});
                }
        }
        GLuint buffer;
        glGenBuffers(1,&buffer);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,buffer);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,indices.size()*sizeof(GLuint),indices.data(),GL_STATIC_DRAW);
        return buffer;
    }
    // Slow-moving water is independent of the fish and plants. Keep a
    // full-resolution texture between updates, bypassing it for portraits.
    GLuint seaTexture=0,seaBuffer=0;
    GLuint copy=program(quad,R"(#version 150
uniform sampler2D sea;
in vec2 uv;
out vec4 frag;
void main(){frag=texture(sea,uv);}
)");
    int seaWidth=0,seaHeight=0;
    float seaTime=-1;
    void background(const Tank &t,int w,int h,bool cache){
        bool resize=w!=seaWidth||h!=seaHeight;
        if(cache&&resize){
            if(!seaTexture){
                glGenTextures(1,&seaTexture);
                glGenFramebuffers(1,&seaBuffer);
            }
            glBindTexture(GL_TEXTURE_2D,seaTexture);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
            glBindFramebuffer(GL_FRAMEBUFFER,seaBuffer);
            glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,seaTexture,0);
            cache=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
            glBindFramebuffer(GL_FRAMEBUFFER,0);
            seaWidth=cache?w:0;seaHeight=cache?h:0;
        }
        if(!cache||resize||t.time<seaTime||t.time-seaTime>=.095f){
            if(cache)glBindFramebuffer(GL_FRAMEBUFFER,seaBuffer);
            glUseProgram(water);
            glUniform1f(waterU.time,t.time);
            glUniform1f(waterU.aspect,t.aspect);
            glDrawArrays(GL_TRIANGLES,0,3);
            if(!cache)return;
            glBindFramebuffer(GL_FRAMEBUFFER,0);
            seaTime=t.time;
        }
        glUseProgram(copy);
        glBindTexture(GL_TEXTURE_2D,seaTexture);
        glDrawArrays(GL_TRIANGLES,0,3);
    }
    Renderer(){
        glGenVertexArrays(1,&vao);glBindVertexArray(vao);
        fishGrid=mesh(13,32,32);
        smallGrid=mesh(10,32,32,2);
        gardenGrid=mesh(256,1,24,1,128);
    }
    void draw(Tank &t,int w,int h,float magnify=1){
        if(!w||!h)return;
        t.aspect=float(w)/h;
        glViewport(0,0,w,h);
        glClear(GL_DEPTH_BUFFER_BIT|GL_COLOR_BUFFER_BIT);
        glDisable(GL_DEPTH_TEST);
        background(t,w,h,magnify==1&&h>=500&&w>=640);
        glEnable(GL_DEPTH_TEST);
        glUseProgram(garden);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,gardenGrid);
        glUniform1f(gardenU.time,t.time);
        glUniform1f(gardenU.aspect,t.aspect);
        for(auto c:reefGarden){
            glUniform4f(gardenU.root,c.x,c.y,c.height,c.z);
            glUniform1i(gardenU.species,c.type);
            int count=c.type==0?31:c.type>=3?65:128+128/4;
            glDrawElements(GL_TRIANGLES,count*144,GL_UNSIGNED_INT,nullptr);
        }
        glUseProgram(body);

        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glUniform1f(fishU.time,t.time);
        glUniform1f(fishU.aspect,t.aspect);
        for(size_t i=0;i<t.fish.size()+t.visiting;i++){
            bool wild=i==t.fish.size();
            const auto &f=wild?t.visitor:t.fish[i];
            if(f.outside()&&std::max(-f.x,f.x-1)*t.aspect>2*f.scale)continue;
            // Sample every other grid point on small silhouettes.
            bool small=f.kind!=octopus && f.scale*h<48;
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,small?smallGrid:fishGrid);
            if(f.kind==orca){
                if(!cetacean)cetacean=program(orcaVertex,orcaSkin);
                glUseProgram(cetacean);
                glUniform4f(glGetUniformLocation(cetacean,"pose"),f.x,f.y,f.scale,f.depth);
                glUniform4f(glGetUniformLocation(cetacean,"anim"),f.heading,f.tilt,f.phase,f.effort);
                glUniform4f(glGetUniformLocation(cetacean,"life"),f.bite,f.health,f.bank,f.fullness);
                glUniform1f(glGetUniformLocation(cetacean,"aspect"),t.aspect);
                glUniform1f(glGetUniformLocation(cetacean,"time"),t.time);
                glDrawElements(GL_TRIANGLES,(small?256:1024)*6*10,GL_UNSIGNED_INT,nullptr);
                glUseProgram(body);continue;
            }
            if(f.kind==octopus){
                if(!cephalopod)cephalopod=program(octoVertex,octoSkin);
                glUseProgram(cephalopod);
                glUniform4f(glGetUniformLocation(cephalopod,"pose"),f.x,f.y,f.scale,f.depth);
                glUniform4f(glGetUniformLocation(cephalopod,"motion"),f.phase,f.effort,f.bite,cosf(f.heading));
                glUniform1f(glGetUniformLocation(cephalopod,"aspect"),t.aspect);
                glUniform1f(glGetUniformLocation(cephalopod,"time"),t.time);
                glUniform1f(glGetUniformLocation(cephalopod,"cover"),f.cover);
                glDrawElements(GL_TRIANGLES,1024*6*13,GL_UNSIGNED_INT,nullptr);
                glUseProgram(body);continue;
            }
            glUniform1i(fishU.wild,wild);
            glUniform4f(fishU.pose,f.x,f.y,f.scale,f.depth);
            glUniform4f(fishU.anim,f.heading,f.tilt,f.phase,f.effort);
            glUniform1i(fishU.kind,f.kind==3?0:f.kind==4?2:f.kind);
            glUniform1i(fishU.species,f.kind);
            glUniform4f(fishU.life,f.bite,f.health,f.bank,f.fullness);
            glUniform4fv(fishU.wounds,3,&f.wounds[0].x);
            glDrawElements(GL_TRIANGLES,(small?256:1024)*6*10,GL_UNSIGNED_INT,nullptr);
        }
        glDisable(GL_BLEND);glUseProgram(pellet);
        auto morsel=[&](float x,float y,int type,float angle,float scale){
            float size=magnify>1?std::max(6.f,h*(type==3?.016f:type==1?.008f:.013f)):
                std::max(3.f,h*(type==3?.008f:type==1?.003f:.005f));
            glPointSize(magnify*scale*size);
            glUniform2f(foodU.xy,x,y);
            glUniform1i(foodU.type,type);
            glUniform1f(foodU.angle,angle);
            glDrawArrays(GL_POINTS,0,1);
        };
        for(auto p:t.food)morsel(p.x,p.y,p.type,p.phase+p.age*(p.type==2?4:2),1-.88f*p.pull);
        for(auto e:t.eggs)morsel(e.x,e.y,3,0,1);
    }
    // A separate tank keeps store previews independent of the live simulation.
    void serving(int type,float seconds,int width,int height){
        static Tank tray("");
        tray.fish.clear();tray.food.clear();tray.time=seconds;
        for(int i=0;i<portions[type];i++){
            float phase=i*2.39f,age=fmodf(seconds+i*.79f,5.f);
            float x=.23f+.54f*i/(portions[type]-1)+.027f*sinf(phase+seconds*(type==2?5:1));
            float y=.87f-age*(type==0?.09f:.15f)+(type==2?.04f*sinf(age*6):0);
            tray.food.push_back({x,y,age,phase,.03f,type});
        }
        draw(tray,width,height,5);
    }
    void portrait(int kind,const Fish *resident,float seconds,int width,int height,bool egg=false){
        static Tank studio("");
        studio.fish.resize(1);
        auto &f=studio.fish.front();
        f.kind=kind;
        f.fullness=resident?resident->fullness:.5;
        f.health=resident?resident->health:1.;
        f.wounds=resident?resident->wounds:std::array<BiteMark,3>{};
        f.scale=.43f;
        f.x=.54f+.03f*sinf(seconds*.7f);
        f.y=.53f+.025f*sinf(seconds*1.35f);
        f.heading=.24f*sinf(seconds*.78f);
        f.tilt=.052f*cosf(seconds*1.35f);
        f.phase=seconds*(kind==octopus?5.f:swimming[kind].beat*5.f);
        if(kind==octopus){
            f.x=.49f+.043f*sinf(seconds*.6f);f.y=.435f;f.scale=.588f;
            f.heading=1.07f+.33f*sin(seconds*.72f);f.effort=.72f;f.phase=seconds*2.85f;
        }
        studio.eggs.clear();
        if(egg)studio.eggs.push_back({kind,.50f,.15f,120});
        studio.time=seconds;
        draw(studio,width,height,egg?4:1);
    }
    void capture(const char* path,int w,int h){
        std::vector<unsigned char> data(4*w*h);
        glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,data.data());
        std::ofstream out(path,std::ios::binary);
        out<<"P6\n"<<w<<" "<<h<<"\n255\n";
        for(int y=h-1;y>=0;y--)for(int x=0;x<w;x++)
            out.write((char*)&data[4*(y*w+x)],3);
    }
};
