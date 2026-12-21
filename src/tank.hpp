#pragma once
#include "colonies.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <random>
#include <stdexcept>
#include <unordered_set>
#include <vector>

#include <iomanip>
#include <string>
inline constexpr const char* species[]={"Clownfish","Blue tang","Butterflyfish","Royal gramma","Copperband","Grouper","Reef shark","Octopus","Orca"};
inline constexpr int prices[]={12,16,18,24,28,36,160,120,320};
inline constexpr int predator=5, shark=6, octopus=7, orca=8, varieties=9;
// Reference total lengths in cm, in species order. See README for sources.
// The octopus uses extended length as a proxy for its moving arm span.
inline constexpr float adultCm[varieties]={11,31,23,7.5f,20,50,200,80,500};
// Neutral nose-to-tail spans of the procedural meshes in fish.hpp.
inline constexpr float meshSpan[varieties]={2.37f,2.545f,2.405f,2.37f,2.525f,2.405f,2.60f,2.1f,2.60f};
inline constexpr float waterHeightCm=640;
inline int favorite(int kind){return kind>=shark?2:kind%3;}
inline constexpr int portions[]={8,6,5};
inline constexpr const char* foods[]={"Flakes","Pellets","Brine shrimp"};
struct Pellet { float x,y,age,phase,sink; int type,owner=0; float pull=0; };
struct Egg { int kind; float x,y; double remaining; };
// Speeds in water heights per second, tail cadence in cycles per second.
// Small reef fish alternate fin strokes and glides. Sharks sustain thrust.
struct SwimStyle {float cruise,beat,turnRate,coast;};
inline constexpr SwimStyle swimming[varieties]={
    {.046f,3.6f,4.1f,.26f}, {.077f,2.6f,3.3f,.48f}, {.057f,2.9f,3.6f,.35f},
    {.044f,3.9f,4.3f,.22f}, {.054f,2.8f,3.4f,.34f}, {.061f,1.8f,2.7f,.34f},
    {.106f,1.1f,1.9f,.78f}, {0,1,1,1}, {.14f,.85f,1.6f,.85f}
};
struct BiteMark {float x=0,y=0,radius=0,damage=0;};
static_assert(sizeof(BiteMark)==4*sizeof(float));
struct Fish {
    float x,y,depth,heading,tilt,phase,goalX,goalY,timer,scale;
    float speed=.055f,effort=.42f,turn=0,cooldown=0,bite=0,cover=0;
    float bank=0,drift=0;
    int meals=0,kind=0,id=0;
    double fullness=.36,health=1,breed=0,age=0;
    bool fry=false;
    std::array<BiteMark,3> wounds{}; // Head, flank and tail, in model coordinates.
    double huntGrace=0;
    // Transient movement state. Only the octopus uses cover for camouflage.
    int targetID=0;
    float escape=0,hide=0,rest=0,refugeX=0,refugeY=0;
    bool outside()const{return x<0||x>1;}
    bool leaving()const{return goalX<0||goalX>1;}
    bool sheltered()const{return kind!=octopus&&(hide>0||cover>0);}
    const char *escapeStatus()const{
        return sheltered()?"Hiding in coral":escape>0?"Fleeing to coral":nullptr;
    }
    int careLevel()const{
        if(health<=0)return 0;
        if(health<=.30||fullness<=.01)return 2;
        return health<.65||fullness<.15||needsFeeding()?1:0;
    }
    bool needsFeeding()const{return kind>=predator&&!fry&&fullness<=.55;}
    bool hungryHunter()const{return needsFeeding()&&fullness<=.50&&huntGrace<=0;}
    bool canEat(const Fish &other)const{
        if(!hungryHunter()||outside()||other.outside()||other.sheltered()||other.health<=0||health<=0)return false;
        if(other.kind==orca)return false;
        if(kind==orca)return other.kind==shark&&other.health>.22;
        if(kind>=shark){
            if(other.kind==predator)return true;
            if(fullness>.35)return false;
        }
        return other.kind<predator && other.lengthCm()<lengthCm()*.74f;
    }
    int resale()const{return prices[kind]*(50+std::min(meals,25))/100;}
    bool ready()const{return meals>=5 && fullness>=.65 && health>.8 && breed<=0 && !fry;}
    float lengthCm()const{
        float growth=(1+.46f*(1-std::exp(-meals*.115f)))/1.46f;
        if(fry)growth*=.4f+.6f*std::min(1.f,meals/5.f);
        return adultCm[kind]*growth;
    }
    // A display floor keeps tiny residents readable at desktop scale.
    // Biological length remains available separately for diet and growth.
    float length()const{return (kind==orca?.65f:1.f)*std::max((fry?.014f:.032f)*(1-.30f*std::exp(-meals*.115f)),lengthCm()/(waterHeightCm*meshSpan[kind]));}
};
struct CareAlert {int level=0,affected=0,critical=0,worstID=0;};
struct Tank {
    static constexpr size_t populationGoal=36;
    static constexpr double visitAfter=30*60,visitInterval=5*60;
    double unfed=0,nextVisit=visitAfter;
    // A passing hunter never enters the resident list, save file or shop.
    Fish visitor{};
    bool visiting=false,departing=false;
    std::vector<int> targets;
    std::vector<Fish> fish;
    std::vector<Egg> eggs;
    std::vector<Pellet> food;
    std::mt19937 rng{721};
    float time=0,aspect=1.6f,elapsed=0;
    int coins=40,selected=1,next=1,births=0,deaths=0;
    std::string news="Welcome to the reef";
    std::filesystem::path file;
    float random(float a,float b){return std::uniform_real_distribution<float>(a,b)(rng);}
    Fish& add(int kind,int id){
        auto &f=fish.emplace_back();
        int i=(id-1)%7;
        f.id=id; f.kind=kind;
        f.x=id<=7?.15f+.113f*i:random(.19,.81);
        f.y=id<=7?.26f+.08f*((i*5+2)%7):random(.26,.72);
        f.depth=i*.105f;
        f.heading=id%2?0:3.14159f;
        f.goalX=id%2?.90f:.10f;
        f.goalY=f.y+.11f*sinf(i*3.9f);
        f.timer=6+i; f.phase=i*2;
        f.scale=f.length();
        if(kind==octopus){
            f.x=id%2?.37f:.63f;f.goalX=id%2?.17f:.84f;
            f.y=.106f+.36f*f.scale;f.timer=24;
        }
        return f;
    }
    Tank(std::filesystem::path path):file(path){
        std::ifstream in(file);
        bool existing=!file.empty()&&std::filesystem::exists(file);
        if(existing&&!in)throw std::runtime_error("Cannot read the existing Reef save.");
        std::string header;
        if(in>>header && header=="REEF3"){
            int count,n;
            if(!(in>>coins>>selected>>next>>births>>deaths>>count>>n>>std::quoted(news))
                ||selected<0||selected>2||count<0||n<0||next<1||coins<0||births<0||deaths<0)throw std::runtime_error("Invalid Reef save");
            std::unordered_set<int> ids;
            for(int i=0;i<count;i++){
                int id,kind;
                if(!(in>>id>>kind)||id<1||id>=next||!ids.insert(id).second||kind<0||kind>=varieties)throw std::runtime_error("Invalid fish");
                auto &f=add(kind,id);
                if(!(in>>f.meals>>f.fullness>>f.health>>f.breed>>f.age>>f.fry))throw std::runtime_error("Incomplete fish");
                if(f.meals<0||f.health<0||f.health>1||f.fullness<0||f.fullness>1||f.age<0)
                    throw std::runtime_error("Invalid resident data in Reef save.");
                // Allow time to feed an already hungry resident after reopening.
                if(f.hungryHunter())f.huntGrace=300;
                f.scale=f.length();
            }
            for(int i=0;i<n;i++){
                Egg e;
                if(!(in>>e.kind>>e.x>>e.y>>e.remaining)||e.kind<0||e.kind>=varieties)throw std::runtime_error("Invalid egg");
                if(e.x<0||e.x>1||e.y<0||e.y>1||e.remaining<0)
                    throw std::runtime_error("Invalid egg position or timer.");
                eggs.push_back(e);
            }
            // Older REEF3 saves end immediately after the eggs.
            double idle,due;
            if(in>>idle>>due && idle>=0 && due>=visitAfter){
                unfed=idle;nextVisit=due;
            }
            // Optional extension: old REEF3 saves have no bite records.
            std::string extension;
            if(in>>extension){
                int wounded;
                if(extension!="BITES1"||!(in>>wounded)||wounded<0||wounded>int(fish.size()))
                    throw std::runtime_error("Invalid Reef bite records");
                std::unordered_set<int> marked;
                for(int i=0;i<wounded;i++){
                    int id;
                    if(!(in>>id)||!marked.insert(id).second)throw std::runtime_error("Invalid wounded resident");
                    auto f=std::find_if(fish.begin(),fish.end(),[&](const Fish &v){return v.id==id;});
                    if(f==fish.end()||f->kind!=shark)throw std::runtime_error("Invalid wounded shark");
                    for(auto &w:f->wounds){
                        if(!(in>>w.x>>w.y>>w.radius>>w.damage)||!std::isfinite(w.x)||!std::isfinite(w.y)||
                           !std::isfinite(w.radius)||!std::isfinite(w.damage)||w.x< -1.5f||w.x>1.1f||
                           std::abs(w.y)>.5f||w.radius<0||w.radius>.3f||w.damage<0||w.damage>1)
                            throw std::runtime_error("Invalid bite mark");
                    }
                }
            }
            return;
        }
        in.clear();in.seekg(0);
        for(int i=0;i<7;i++){
            auto &f=add(i%3,next++);
            int meals;
            if(in>>meals)f.meals=std::clamp(meals,0,1000000);
            else if(existing)throw std::runtime_error("Unrecognized or incomplete Reef save. Original file preserved.");
            f.scale=f.length();
        }
    }
    // Explicit, idempotent adoption: existing saves gain a pair only on request.
    bool adoptOrcas(){
        for(auto &f:fish)if(f.kind==orca)return false;
        for(int i=0;i<2;i++){
            auto &f=add(orca,next++);f.meals=25;f.scale=f.length();
            f.x=i?.76f:.24f;f.y=i?.68f:.42f;
            f.fullness=.45;f.huntGrace=8;
        }
        news="Two orcas joined the reef - the new apex predators";
        save();return true;
    }
    void save(){
        if(file.empty())return;
        std::error_code ec;
        std::filesystem::create_directories(file.parent_path(),ec);
        auto tmp=file.string()+".tmp";
        std::ofstream out(tmp);
        out<<"REEF3 "<<coins<<' '<<selected<<' '<<next<<' '<<births<<' '<<deaths<<' '
           <<fish.size()<<' '<<eggs.size()<<' '<<std::quoted(news)<<'\n'<<std::setprecision(12);
        for(auto &f:fish)out<<f.id<<' '<<f.kind<<' '<<f.meals<<' '<<f.fullness<<' '<<f.health
            <<' '<<f.breed<<' '<<f.age<<' '<<f.fry<<'\n';
        for(auto e:eggs)out<<e.kind<<' '<<e.x<<' '<<e.y<<' '<<e.remaining<<'\n';
        out<<unfed<<' '<<nextVisit<<'\n';
        int wounded=0;
        auto marked=[](const Fish &f){return f.kind==shark&&std::any_of(f.wounds.begin(),f.wounds.end(),[](const BiteMark &w){return w.radius>0;});};
        for(auto &f:fish)wounded+=marked(f);
        out<<"BITES1 "<<wounded<<'\n';
        for(auto &f:fish)if(marked(f)){
            out<<f.id;
            for(auto &w:f.wounds)out<<' '<<w.x<<' '<<w.y<<' '<<w.radius<<' '<<w.damage;
            out<<'\n';
        }
        out.close();
        if(!out || std::rename(tmp.c_str(),file.c_str()))perror("Saving Reef");
    }
    const Fish* resident(int id)const{
        for(auto &f:fish)if(f.id==id)return &f;
        return nullptr;
    }
    // Project the head, body and tail along their current swimming axis.
    // Return a stable ID because hatching and deaths can reallocate the vector.
    int fishAt(float x,float y)const{
        float nearest=100;
        int id=0;
        for(auto &f:fish){
            if(f.sheltered())continue;
            float dx=(x-f.x)*aspect,dy=y-f.y;
            if(f.kind==octopus){
                if(f.depth<nearest&&hypotf(dx*.74f,dy-.14f*f.scale)<.76f*f.scale+.007f){
                    id=f.id;nearest=f.depth;
                }
                continue;
            }
            float ax=cosf(f.heading)*cosf(f.tilt),ay=sinf(f.tilt);
            float along=(dx*ax+dy*ay)/std::max(.01f,ax*ax+ay*ay);
            along=std::clamp(along,-1.23f*f.scale,.8f*f.scale);
            float radius=f.scale*(f.kind==2||f.kind==4?.61f:.49f);
            if(along<-.6f*f.scale)radius*=.68f;
            float miss=hypotf(dx-ax*along,dy-ay*along);
            if(miss>radius+.009f)continue;
            float score=f.depth+(miss>radius?1.f:0.f);
            if(score<nearest){nearest=score;id=f.id;}
        }
        return id;
    }
    CareAlert careAlert()const{
        CareAlert alert;
        double lowestHealth=2;
        for(auto &f:fish){
            int level=f.careLevel();
            if(!level)continue;
            alert.affected++;alert.critical+=level==2;
            if(level>alert.level||(level==alert.level&&f.health<lowestHealth)){
                alert.level=level;alert.worstID=f.id;lowestHealth=f.health;
            }
        }
        return alert;
    }
    bool crowded()const{return fish.size()>populationGoal;}
    bool alertVisitor()const{return crowded()&&unfed>=visitAfter-300;}
    const char* populationNotice()const{
        if(visiting&&!departing)return visitor.kind==shark?"Wild shark hunting - feed now":"Wild grouper hunting - feed now";
        if(alertVisitor())return "Feed soon to deter wild predators";
        return nullptr;
    }
    void sendAway(){
        if(!visiting||departing)return;
        departing=true;
        visitor.targetID=0;
        visitor.goalX=visitor.x<.5f?-1.f:2.f;
        visitor.goalY=visitor.y;
    }
    bool sell(int id,int quoted){
        auto it=std::find_if(fish.begin(),fish.end(),[&](const Fish &f){return f.id==id;});
        if(it==fish.end()||quoted!=it->resale())return false;
        news="Sold "+std::string(species[it->kind])+" #"+std::to_string(id)+" for "+std::to_string(quoted)+" coins";
        coins+=quoted;
        fish.erase(it);
        if(fish.empty()&&eggs.empty())coins=std::max(coins,prices[0]);
        save();return true;
    }
    bool buy(int kind){
        if(kind<0||kind>=varieties||coins<prices[kind])return false;
        coins-=prices[kind];
        auto &newFish=add(kind,next++);
        if(kind>=predator)newFish.fullness=.68;
        news=std::string(species[kind])+" joined the reef";
        save();return true;
    }
    void feed(float x,float y){
        int count=portions[selected];
        float fall=selected==0?.019f:selected==1?.047f:.031f;
        size_t first=food.size();
        for(int i=0;i<count && food.size()<60;i++)
            food.push_back({std::clamp(x+random(-.025,.025),.004f,.996f),
                            std::clamp(y+random(-.012,.025),.006f,.994f),0,random(0,6.28),fall*random(.77,1.22),selected});
        if(first<food.size()){
            unfed=0;nextVisit=visitAfter;
            sendAway();
        }
        // The first offered bites go to hungry predators, so feeding can stop a hunt.
        for(auto &f:fish)if(!f.sheltered()&&(f.needsFeeding()||(f.kind==octopus&&f.fullness<.94)) && first<food.size()){
            bool busy=std::any_of(food.begin(),food.end(),[&](auto &p){return p.owner==f.id;});
            if(!busy)food[first++].owner=f.id;
        }
    }
    // Timers advance only while the simulation runs.
    bool life(double dt){
        unfed+=dt;
        bool changed=false;
        for(auto &f:fish){
            f.age+=dt;
            // The stomach empties faster after a big meal. Energy reserves
            // last 90 minutes for adult predators and six hours for other fish.
            double digest=std::min(dt,std::max(0.,f.fullness-.75)*720.);
            double reserves=f.kind>=predator&&!f.fry?7200.:28800.;
            f.huntGrace=std::max(0.,f.huntGrace-dt);
            f.fullness=std::max(0.,f.fullness-digest/720.-(dt-digest)/reserves);
            f.health=std::clamp(f.health+(f.fullness>0?dt/7200.:-dt/86400.),0.,1.);
            f.breed=std::max(0.,f.breed-dt);
            if(f.health<=0||f.age>=2160000.){
                news=std::string(species[f.kind])+" #"+std::to_string(f.id)+(f.health<=0?" died of hunger":" died of old age");
                f.health=0;deaths++;changed=true;
            }
        }
        fish.erase(std::remove_if(fish.begin(),fish.end(),[](auto &f){return f.health<=0;}),fish.end());
        for(auto it=eggs.begin();it!=eggs.end();){
            it->remaining-=dt;
            if(it->remaining>0){++it;continue;}
            auto &child=add(it->kind,next++);
            child.fry=true;child.scale=child.length();child.x=it->x;child.y=it->y;
            news=std::string(species[child.kind])+" #"+std::to_string(child.id)+" hatched";
            births++;changed=true;it=eggs.erase(it);
        }
        if(fish.empty()&&eggs.empty())coins=std::max(coins,prices[0]);
        for(auto &f:fish){
            if(unfed>=visitAfter && fish.size()+eggs.size()>=populationGoal)break;
            if(!f.ready())continue;
            for(auto &mate:fish){
                if(&mate==&f||mate.kind!=f.kind||!mate.ready())continue;
                if(hypotf((mate.x-f.x)*aspect,mate.y-f.y)>.32f)continue;
                f.breed=mate.breed=7200;
                eggs.push_back({f.kind,random(.32,.68),.113f,120});
                news=std::string(species[f.kind])+" pair laid an egg";
                changed=true;break;
            }
        }
        return changed;
    }
    // Orcas hunt sharks; other large hunters prefer groupers.
    Fish* findPrey(const Fish &hunter,float x,float y,float &distance){
        Fish *target=nullptr;
        float best=0;
        for(auto &other:fish){
            if(!hunter.canEat(other))continue;
            float d=hypotf((other.x-x)*aspect,other.y-y);
            float score=d-(other.id==hunter.targetID?.17f:0.f); // avoid switching at every crossing
            if(!target||(other.kind==predator&&target->kind!=predator)||
               ((other.kind==predator)==(target->kind==predator)&&score<best)){
                target=&other;distance=d;best=score;
            }
        }
        return target;
    }
    // A strike aims at a specific part of the shark, rather than its center.
    std::array<float,2> attackPoint(const Fish &hunter,const Fish &prey)const{
        if(hunter.kind!=orca)return {prey.x,prey.y};
        static constexpr float sites[]={.67f,.02f,-.68f};
        float x=sites[(hunter.id+hunter.meals)%3];
        float t=std::clamp((x-.57f)/.43f,0.f,1.f);
        float profile=sqrtf(std::max(0.f,1-x*x))*(.79f+.31f*x+.14f*cosf(3.2f*x)-.32f*t*t*(3-2*t));
        float y=.045f*(1-x*x)+(hunter.y>=prey.y?1:-1)*.86f*.241f*profile;
        float c=cosf(prey.tilt),sn=sinf(prey.tilt);
        return {prey.x+cosf(prey.heading)*(x*c-y*sn)*prey.scale/aspect,
                prey.y+(x*sn+y*c)*prey.scale};
    }
    bool biteShark(Fish &hunter,Fish &prey,float localX,float localY){
        if(hunter.kind!=orca||prey.kind!=shark||prey.health<=.22||hunter.cooldown>0)return false;
        int region=localX>.43f?0:localX<-.40f?2:1;
        static constexpr double damage[]={.18,.12,.07};
        static constexpr const char *names[]={"head","flank","tail"};
        double before=prey.health;
        prey.health=std::max(.12,prey.health-damage[region]);
        auto &w=prey.wounds[region];
        w.x=std::clamp(localX,-1.3f,.93f);w.y=std::clamp(localY,-.4f,.4f);
        w.damage=std::min(1.f,w.damage+float(before-prey.health));
        w.radius=(region==1?.125f:region==0?.095f:.085f)+.025f*std::min(1.f,w.damage*3);
        prey.escape=5;prey.hide=0;
        prey.refugeX=hunter.x<prey.x?.98f:.02f;prey.refugeY=prey.y<.5f?.82f:.18f;
        hunter.bite=1;hunter.cooldown=4;hunter.rest=6;hunter.targetID=0;hunter.timer=0;
        hunter.fullness=std::min(.95,hunter.fullness+.10);hunter.meals++;
        news="Orca #"+std::to_string(hunter.id)+" bit Reef shark #"+std::to_string(prey.id)+
             " on the "+names[region]+" ("+std::to_string(int(std::round(prey.health*100)))+"% health)";
        return true;
    }
    // Choose a branch cluster once per escape. Penalize routes that would
    // take the fish past the hunter, even if that colony is slightly closer.
    void fleeToCoral(Fish &f,const Fish &hunter){
        float best=100;
        float hx=(hunter.x-f.x)*aspect,hy=hunter.y-f.y;
        for(auto &c:reefGarden){
            if((c.type!=1&&c.type!=2)||c.height<.2f)continue;
            float y=c.y+c.height*(.46f+.044f*(f.id%5));
            float dx=(c.x-f.x)*aspect,dy=y-f.y;
            float along=std::clamp((hx*dx+hy*dy)/std::max(.0001f,dx*dx+dy*dy),0.f,1.f);
            float gap=hypotf(hx-along*dx,hy-along*dy);
            float cost=hypotf(dx,dy)+4*std::max(0.f,.22f-gap);
            if(cost<best){best=cost;f.refugeX=c.x;f.refugeY=y;}
        }
        f.escape=4;
    }
    // Resolve intent before moving anyone so only the targeted fish bolts.
    // Sharks and octopuses act first: a fleeing grouper abandons its hunt.
    void planHunts(float dt){
        targets.assign(fish.size(),-1);
        for(auto &f:fish){
            if(!food.empty())f.targetID=0;
            f.rest=std::max(0.f,f.rest-dt);
            f.escape=food.empty()?std::max(0.f,f.escape-dt):0.f;
        }
        if(!food.empty())return;
        for(int tier=2;tier>=0;--tier)for(size_t i=0;i<fish.size();++i){
            auto &h=fish[i];
            if((h.kind==orca?2:h.kind>=shark?1:0)!=tier||!h.hungryHunter()||h.cooldown>0||h.rest>0||
               h.escape>0||h.sheltered())continue;
            float nose=h.kind==octopus?0:.97f*h.scale;
            float distance=100;
            auto prey=findPrey(h,h.x+cosf(h.heading)*cosf(h.tilt)*nose/aspect,
                              h.y+sinf(h.tilt)*nose,distance);
            h.targetID=prey?prey->id:0;
            if(prey)targets[i]=int(prey-fish.data());
            if(!prey||prey->escape>0)continue;
            if(distance<(h.kind==orca?.65f:h.kind==octopus?.23f:.34f)){
                if(h.kind==orca){
                    prey->escape=4;prey->refugeX=h.x<prey->x?.98f:.02f;
                    prey->refugeY=prey->y<.5f?.82f:.18f;
                }else fleeToCoral(*prey,h);
            }
        }
        for(auto &f:fish){
            if(f.kind==shark||f.escape<=0||hypotf((f.refugeX-f.x)*aspect,f.refugeY-f.y)>.04f)continue;
            f.escape=0;f.hide=random(6,12);f.timer=0;
            for(size_t i=0;i<fish.size();++i)if(targets[i]==int(&f-fish.data())){
                targets[i]=-1;
                auto &h=fish[i];
                h.targetID=0;
                h.rest=f.hide+random(6,14);
                h.goalX=f.x<.5f?.8f:.2f;h.goalY=.55f;h.timer=6;
            }
        }
    }
    // One visitor at a time. Enter from outside the frame, hunt for up
    // to 45 seconds and leave even if every target gets away.
    Fish* visit(float dt){
        if(!visiting){
            if(!crowded()||unfed<nextVisit||!food.empty())return nullptr;
            nextVisit=unfed+visitInterval;
            bool small=false,groupers=false;
            for(auto &f:fish){
                small|=f.kind<predator;
                groupers|=f.kind==predator;
            }
            if(!small&&!groupers)return nullptr;
            visiting=true;departing=false;
            visitor=Fish{};
            visitor.kind=(!small||random(0,1)<(groupers?.5f:.25f))?shark:predator;
            visitor.meals=35;visitor.scale=visitor.length();visitor.fullness=.25;
            bool left=random(0,1)<.5f;
            visitor.heading=left?0.f:3.14159f;
            visitor.x=left?-2*visitor.scale/aspect:1+2*visitor.scale/aspect;
            visitor.y=visitor.goalY=random(.23,.76);
            visitor.goalX=left?.8f:.2f;
            visitor.timer=45;
        }
        auto &v=visitor;
        v.timer-=dt;
        if(!crowded()||!food.empty()||v.timer<=0)sendAway();
        if(departing){
            if(std::max(-v.x,v.x-1)*aspect>1.8f*v.scale)visiting=false;
            return nullptr;
        }
        if(v.outside())return nullptr;
        float distance=100;
        auto prey=findPrey(v,v.x+cosf(v.heading)*cosf(v.tilt)*v.scale/aspect,
                           v.y+sinf(v.tilt)*v.scale,distance);
        v.targetID=prey?prey->id:0;
        if(prey&&distance<.34f&&!prey->escape)fleeToCoral(*prey,v);
        return prey;
    }
    // Keep foot contact on the sand. The mantle rises only for a short strike.
    bool crawl(Fish &f,float dt,Fish *prey){
        f.cooldown-=dt;
        f.timer-=dt;
        float dest=f.goalX;
        int bite=-1;
        float best=10;
        if(f.cooldown<=0&&f.fullness<.94){
            for(int i=0;i<int(food.size());i++){
                auto &p=food[i];
                if(p.owner&&p.owner!=f.id)continue;
                if(!p.owner&&p.y>.22f)continue;
                float cost=fabsf(p.x-f.x)*aspect+fabsf(p.y-f.y);
                if(p.owner==f.id){bite=i;break;}
                if(cost<best){best=cost;bite=i;}
            }
        }
        bool hunting=f.hungryHunter()&&food.empty()&&f.cooldown<=0&&f.rest<=0;
        float floor=.106f+.36f*f.scale+.007f*sinf(f.x*15);
        float height=floor;
        bool ate=false;
        if(bite>=0){
            auto &p=food[bite];p.owner=f.id;dest=p.x;
            float dx=fabsf(dest-f.x)*aspect;
            if(dx<1.1f*f.scale&&p.y<floor+f.scale){
                p.pull=std::min(1.f,p.pull+dt*3);
                p.x+=(f.x-p.x)*dt*10;p.y+=(f.y-p.y)*dt*10;
                f.bite=1;
                if(p.pull>=1){
                    f.fullness=std::min(1.,f.fullness+(p.type==0?.09:p.type==1?.14:.18));
                    coins+=p.type==favorite(f.kind)?2:1;
                    food.erase(food.begin()+bite);ate=true;
                }
            }
        }else if(prey){
            dest=prey->x;
            if(fabsf(dest-f.x)*aspect<.115f&&prey->y<.52f){
                height=std::max(floor,prey->y);
                f.bite=1;
                if(hypotf((prey->x-f.x)*aspect,prey->y-f.y)<1.07f*f.scale){
                    news="Octopus #"+std::to_string(f.id)+" caught "+std::string(species[prey->kind])+" #"+std::to_string(prey->id);
                    prey->health=0;deaths++;ate=true;f.fullness=.83;
                }
            }
        }else{
            if(f.timer<=0){
                bool den=f.goalX<.25f||f.goalX>.75f;
                f.goalX=(den||hunting)?random(.31,.69):(f.x<.5f?.17f:.84f);
                f.timer=den?random(10,17):random(20,36);
            }
            dest=f.goalX;
        }
        if(ate){
            ++f.meals;if(f.meals>=5)f.fry=false;
            f.cooldown=2;f.goalX=f.x<.5f?.17f:.84f;f.timer=25;
        }
        float dx=(dest-f.x)*aspect;
        float stride=.82f+.18f*sinf(f.phase*2);
        float pace=prey?.21f:bite>=0?.13f:.058f;
        f.speed=std::min(pace*stride,fabsf(dx)*2);
        if(fabsf(dx)>.01f)f.heading+=std::clamp((dx>0?0.f:3.14159f)-f.heading,-dt*3.1f,dt*3.1f);
        f.x=std::clamp(f.x+copysignf(f.speed*dt/aspect,dx),.07f,.93f);
        f.y+=std::clamp(height-f.y,-dt*.32f,dt*.63f);
        bool inDen=!hunting&&bite<0&&(f.x<.21f||f.x>.79f);
        f.cover+=std::clamp(float(inDen)-f.cover,-dt*2,dt*.85f);
        f.depth=.12f+.85f*f.cover;
        f.phase+=dt*(.85f+32*f.speed);
        f.effort=f.speed/.21f;
        f.bite=std::max(0.f,f.bite-3*dt);
        return ate;
    }
    // Side trips continue until even the tail has cleared the edge.
    // Use world distances so a wide monitor does not lengthen the return.
    void steerCruise(Fish &f,float dt,bool busy){
        f.timer-=dt;
        float beyond=std::max(-f.x,f.x-1)*aspect;
        if(f.outside()&&(!f.leaving()||beyond>=1.65f*f.scale+.035f||busy||!food.empty())){
            if(f.leaving()||f.timer<=0||f.goalX<.25f||f.goalX>.75f){
                f.goalX=f.x<0?.65f:.35f;
                f.goalY=std::clamp(f.y+random(-.16,.16),.06f,.94f);
                f.timer=10;
            }
            return;
        }
        if(busy||!food.empty()){
            if(f.leaving())f.timer=0;
        }else if(f.leaving())return;
        if(f.timer>0)return;
        bool left=f.x>.5f;
        if(!busy&&food.empty()&&random(0,1)<.27f){
            float extension=(1.65f*f.scale+.18f)/aspect;
            f.goalX=left?-extension:1+extension;
        }else{
            // Include short local routes as well as crossings and edge visits.
            float edge=random(0,1)<.4f?random(.01,.13):random(.13,.56);
            f.goalX=left?edge:1-edge;
        }
        // Visit the surface and the sand as well as open water.
        float zone=random(0,1);
        f.goalY=zone<.2f?random(.035,.11):zone>.8f?random(.90,.965):random(.13,.87);
        f.timer=random(10,23);
    }
    // Batch short physics steps while idle. Never replay a long sleep or stall.
    void advance(double elapsedSeconds){
        double seconds=std::clamp(elapsedSeconds,0.,1.);
        int steps=std::max(1,int(std::ceil(seconds*24)));
        for(int i=0;i<steps;i++)update(float(seconds/steps));
    }
    void update(float dt){
        time+=dt;elapsed+=dt;
        bool dirty=life(dt);
        if(elapsed>=30){elapsed=0;dirty=true;}
        for(auto &p:food){
            p.age+=dt;
            auto owner=resident(p.owner);
            if(!owner||owner->fullness>=.94){p.owner=0;p.pull=0;}
            if(p.pull>0)continue;
            if(owner&&owner->kind==octopus){
                p.y=std::max(.112f,p.y-dt*std::max(.062f,p.sink));
                p.x=std::clamp(p.x,.08f,.92f);
                p.age=std::min(p.age,30.f);
                continue;
            }
            float drift=sin(time*1.6f+p.y*7)*.013f;
            float flutter=sinf(p.phase+p.age*(p.type==2?7.f:2.7f));
            p.x+=dt*(drift+flutter*(p.type==1?.004f:.044f))/aspect;
            p.x=std::clamp(p.x,.004f,.996f);
            p.y+=dt*(-p.sink*(1-expf(-5*p.age))+(p.type==2?.048f*flutter:0));
            if(p.y<.105f){
                // Keep low drops reachable. A gentle drift carries them off the edges.
                p.y+=(.112f-p.y)*std::min(1.f,dt*2);
                p.age+=dt*4;
            }
            p.x+=(std::clamp(p.x,.047f,.953f)-p.x)*std::min(1.f,dt*1.7f);
        }
        food.erase(std::remove_if(food.begin(),food.end(),[](auto p){return p.pull==0 && p.age>38;}),food.end());

        planHunts(dt);
        auto wildPrey=visit(dt);
        for(size_t i=0;i<fish.size()+visiting;i++){
            bool wild=i==fish.size();
            auto &f=wild?visitor:fish[i];
            if(f.health<=0)continue;
            f.scale+=(f.length()-f.scale)*dt*2;
            Fish *prey=wild?wildPrey:targets[i]<0?nullptr:&fish[targets[i]];
            // Resident hunters may already have reduced the population this step.
            if(wild&&dirty&&std::count_if(fish.begin(),fish.end(),[](const Fish &r){return r.health>0;})<=int(populationGoal)){
                sendAway();prey=nullptr;
            }
            if(prey&&prey->health<=0)prey=nullptr;
            if(f.kind==octopus){dirty=crawl(f,dt,prey)||dirty;continue;}
            const auto &style=swimming[f.kind];
            // Accumulate depth from actual yaw, with a gentle return to open water.
            f.drift=std::clamp(f.drift-dt*(f.speed*sinf(f.heading)*1.4f+.19f*f.drift),-.14f,.14f);
            f.depth=wild?.11f:std::clamp(.05f+.092f*((f.id-1)%7)+f.drift,0.f,.72f);
            f.bite=std::max(0.f,f.bite-dt*4);
            // Move behind the actual branches in the depth buffer, keeping
            // fins moving while the fish waits and cautiously re-emerges.
            f.cover+=std::clamp(float(f.hide>0)-f.cover,-dt*1.5f,dt*3);
            f.depth+=(1.07f-f.depth)*f.cover;
            if(f.hide>0||f.cover>0){
                f.hide=std::max(0.f,f.hide-dt);
                f.speed*=expf(-dt*12);f.turn*=expf(-dt*8);
                f.effort+=(.12f-f.effort)*dt*6;
                f.bank*=expf(-dt*6);f.phase+=dt*3;f.tilt*=expf(-dt*4);
                continue;
            }
            float facing=cosf(f.heading);
            float snout=f.scale*(f.kind==4?1.09f:.97f);
            float mx=f.x+facing*cosf(f.tilt)*snout/aspect;
            float my=f.y+sinf(f.tilt)*snout;
            f.cooldown-=dt;
            float d=100,best=100;
            int k=-1;
            for(int j=0;!wild && f.cooldown<=0 && f.fullness<.94 && j<(int)food.size();j++){
                auto &p=food[j];
                if(p.owner && p.owner!=f.id)continue;
                float r=hypotf((p.x-mx)*aspect,p.y-my);
                if(p.owner==f.id){d=r;k=j;break;}
                float range=.24f+.61f*(1.f-f.fullness)+.09f*p.age;
                if(r>range || (p.age<.12f+.07f*(f.id%5) && r>.05f))continue;
                float cost=r+.05f*(p.type!=favorite(f.kind));
                if(cost<best){best=cost;d=r;k=j;}
            }
            float tx=0,ty=0;
            bool gulp=false,hunt=false;
            if(k>=0){
                auto &p=food[k];
                p.owner=f.id;
                // Aim a little below the food, then draw it into the open jaw.
                tx=p.x;ty=p.y-std::min(.28f,d*1.6f)*p.sink;
                if(d<.045f)f.bite=std::max(f.bite,1-d/.045f);
                if(p.pull>0 || d<.009f+.26f*f.scale){
                    gulp=true;
                    p.pull=std::min(1.f,p.pull+dt/.17f);
                    f.bite=sinf(p.pull*2.35f+.42f);
                    float amount=std::min(1.f,dt/(.18f*(1-p.pull)+.001f));
                    p.x+=(mx-p.x)*amount;p.y+=(my-p.y)*amount;
                    if(p.pull>=1){
                        int type=p.type;
                        f.fullness=std::min(1.,f.fullness+(type==0?.09:type==1?.14:.18));
                        coins+=type==favorite(f.kind)?2:1;
                        food.erase(food.begin()+k);
                        ++f.meals;if(f.meals>=5)f.fry=false;
                        dirty=true;k=-1;f.timer=0;f.cooldown=random(1.2,3.2);
                    }
                }
            }else if(prey){
                auto aim=attackPoint(f,*prey);
                d=hypotf((aim[0]-mx)*aspect,aim[1]-my);
                hunt=true;tx=aim[0];ty=aim[1];
                if(f.kind==orca)f.depth=std::max(0.f,prey->depth-.015f);
                if(d<(f.kind==orca?.18f:.07f))f.bite=1;
                if(d<(f.kind==orca?.006f+prey->scale*.14f:.016f+prey->scale*.48f)&&
                   (f.kind!=orca||std::abs(cosf(prey->heading))>.35f)){
                    std::string hunter=wild?(f.kind==shark?"Wild shark":"Wild grouper"):std::string(species[f.kind])+" #"+std::to_string(f.id);
                    if(f.kind==orca){
                        // Map the actual mouth contact back into the shark's model.
                        float horizontal=(mx-prey->x)*aspect/cosf(prey->heading);
                        float vertical=my-prey->y;
                        float localX=(horizontal*cosf(prey->tilt)+vertical*sinf(prey->tilt))/prey->scale;
                        float localY=(-horizontal*sinf(prey->tilt)+vertical*cosf(prey->tilt))/prey->scale;
                        dirty=biteShark(f,*prey,localX,localY)||dirty;hunt=false;
                    }else{
                        news=hunter+" ate "+species[prey->kind]+" #"+std::to_string(prey->id);
                        if(wild)sendAway();
                        prey->health=0;deaths++;dirty=true;
                        f.fullness=.83;f.cooldown=5;f.meals++;f.timer=0;hunt=false;
                    }
                }
            }
            bool chase=k>=0||hunt;
            if(!wild)steerCruise(f,dt,chase||f.escape>0);
            float dx=((chase?tx:f.goalX)-f.x)*aspect;
            if(chase && !f.outside() && fabsf(dx)<.045f)dx=copysignf(.045f,facing);
            float dy=(chase?ty:f.goalY)-f.y;
            bool flee=f.escape>0;
            if(flee){
                chase=true;
                dx=(f.refugeX-f.x)*aspect;
                dy=f.refugeY-f.y;
            }
            // Look ahead while cruising so fish can steer around one another
            // before their silhouettes touch. Distant depth layers can cross.
            float avoid=0;
            for(const auto &other:fish){
                if(&other==&f||other.health<=0||other.sheltered())continue;
                float gap=f.y-other.y;
                float lateral=(f.x-other.x)*aspect;
                float space=1.65f*(f.scale+other.scale)+.022f;
                if(fabsf(gap)>space||fabsf(lateral)>space+.13f)continue;
                if(!chase)lateral+=.48f*(f.speed*facing-other.speed*cosf(other.heading));
                float distance=hypotf(lateral,gap*1.3f);
                float layer=std::max(0.f,1-2.2f*fabsf(f.depth-other.depth));
                if(distance<space)avoid+=copysignf((1-distance/space)*layer,gap);
            }
            float len=std::max(.03f,hypotf(dx,dy));
            float seed=f.id*2.39996f;
            float sway=sinf(time*.67f+seed+.52f*sinf(time*.31f+seed));
            // Keep the current facing on a steep climb instead of oscillating
            // left and right as the nose crosses the waypoint.
            bool right=!chase&&fabsf(dx)<.035f?facing>0:dx>0;
            float target=(right?0.f:3.14159f)+(chase?.025f:.21f)*sway;
            float rate=flee?8.f:chase?5.8f:style.turnRate;
            float desired=std::clamp((target-f.heading)*5,-rate,rate);
            f.turn+=(desired-f.turn)*(1-expf(-dt*(chase?10.f:7.f)));
            f.heading+=dt*f.turn;
            float turning=std::min(1.f,fabsf(f.turn)/rate);
            f.bank+=(f.turn/rate-f.bank)*(1-expf(-dt*6));

            // Build thrust quickly, then let momentum carry the fish through
            // the glide. Stable per-fish timing survives a sale or hatch.
            float cycle=time*(.9f+.23f*style.beat)+seed+.65f*sinf(.74f*time+seed);
            float pulse=.5f+.5f*sinf(cycle);
            float thrust=style.coast+(1-style.coast)*pulse*pulse;
            float drive=gulp?.13f:chase?1.f:std::min(1.f,.88f*thrust+.34f*turning);
            f.effort+=(drive-f.effort)*(1-expf(-dt*(drive>f.effort?9.f:4.f)));
            float cruise=style.cruise*(.32f+1.1f*thrust)*(1+.09f*cosf(seed));
            if(wild)cruise=.24f;
            if(f.outside())cruise=std::max(cruise,.115f+f.scale);
            float speed=chase?(.17f+.16f*std::min(1.f,d*6)):cruise;
            // Short startle burst, then fatigue gives the hunter a chance.
            if(flee)speed=.205f+.295f*std::clamp((f.escape-3.16f)*2.5f,0.f,1.f);
            if(hunt)speed=f.kind==orca?.57f:f.kind==shark?.44f:.39f;
            if(gulp){speed=.025f;f.speed*=expf(-dt*17);}
            speed*=(.72f+.28f*f.health)*(f.fry?.77f:1.f);
            speed*=1-(chase?.56f:.37f)*turning;
            float response=chase?5.f:speed>f.speed?4.6f:1.65f;
            f.speed+=(speed-f.speed)*(1-expf(-dt*response));
            float rise=dy/len+avoid*(chase?.045f:.78f);
            if(!chase){
                rise+=.085f*sinf(cycle*.72f)+.055f*sway;
                rise+=std::max(0.f,.09f-f.y)*5-std::max(0.f,f.y-.91f)*5;
            }
            float pitch=std::clamp(rise,chase?-.85f:-.62f,chase?.85f:.62f);
            f.tilt+=(pitch-f.tilt)*(1-expf(-dt*(chase?6.f:3.f)));
            float cadence=style.beat*(.28f+.81f*f.effort+.31f*std::min(1.f,f.speed/style.cruise));
            f.phase+=dt*6.283185f*cadence*(f.fry?1.23f:1.f);
            float forward=chase?std::min(1.f,fabsf(dx)/len+.07f):cosf(f.tilt);
            float vx=f.speed*cosf(f.heading)*forward;
            float vy=f.speed*(chase?rise:sinf(f.tilt));
            f.x+=dt*vx/aspect;
            f.y=std::clamp(f.y+dt*vy,.025f,.975f);
            if(!chase && len<.045f)f.timer=0;
        }
        if(dirty){
            fish.erase(std::remove_if(fish.begin(),fish.end(),[](auto &f){return f.health<=0;}),fish.end());
            save();
        }
    }
};
