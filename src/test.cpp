#include "session.hpp"
#include "tank.hpp"
#include "visibility.hpp"
#include <cassert>
#include <iostream>
int main(){
    Region screen={0,30,100,100};
    assert(frameRate(exposed(screen,{}))==30);
    assert(frameRate(exposed(screen,{{0,30,50,100},{50,30,90,120}}))==0);
    assert(frameRate(exposed(screen,{{0,0,90,140},{5,40,40,50}}))==8);
    assert(frameRate(exposed(screen,{{-10,30,90,150}}))==15);
    assert(frameRate(exposed(screen,{{0,0,100,30},{0,130,100,80}}))==30);
    Tank care("");
    for(auto &f:care.fish){f.fullness=1;f.health=1;}
    assert(care.careAlert().level==0&&care.careAlert().affected==0);
    care.fish[0].fullness=.10;
    assert(care.careAlert().level==1&&care.careAlert().affected==1);
    care.fish[1].health=.20;
    assert(care.careAlert().level==2&&care.careAlert().critical==1&&care.careAlert().worstID==care.fish[1].id);
    care.fish[2].fullness=0;
    assert(care.careAlert().critical==2&&care.careAlert().affected==3);
    care.fish[1].health=1;care.fish[2].fullness=1;
    assert(care.careAlert().level==1&&care.careAlert().critical==0);
    care.fish[0].fullness=1;assert(care.careAlert().level==0);
    care.fish[0].health=.5;assert(care.careAlert().level==1);
    care.fish[0].health=.30;assert(care.careAlert().level==2);
    care.fish[0].health=0;assert(care.careAlert().level==0);
    Tank idle("");
    idle.feed(.5,.8);
    for(int i=0;i<60;i++)idle.advance(.5);
    assert(idle.coins>40 && idle.food.empty() && std::abs(idle.fish[0].age-30)<.001);
    auto file=std::filesystem::temp_directory_path()/("reef-test-"+std::to_string(std::random_device{}()))/"growth";
    {
        SaveSession writer;
        writer.acquire(file);
        bool refused=false;
        try{SaveSession another;another.acquire(file);}catch(const std::runtime_error&){refused=true;}
        assert(refused);
    }
    SaveSession unlocked;
    unlocked.acquire(file);
    Tank tank(file);
    assert(tank.fishAt(.02f,.99f)==0);
    for(auto &f:tank.fish)assert(tank.fishAt(f.x,f.y)==f.id);
    Tank overlap("");
    overlap.fish[1].x=overlap.fish[0].x;
    overlap.fish[1].y=overlap.fish[0].y;
    assert(overlap.fishAt(.15f,.42f)==1);
    overlap.fish.erase(overlap.fish.begin());
    assert(!overlap.resident(1) && overlap.fishAt(.15f,.42f)==2);
    int total=0;
    for(int round=0;round<4;round++){
        tank.feed(.12f+.25f*(round%4),.84);
        for(int i=0;i<900;i++)tank.update(1.f/30);
        assert(tank.food.empty());
    }
    // Check bounded, continuous steering through both pursuits and idle turns.
    Tank swim("");
    float fastest=0,slowest=1;
    bool reversed=false,leftExit=false,rightExit=false,nearTop=false,nearBottom=false;
    float away[7]={};
    for(int frame=0;frame<5400;frame++){
        float dt=frame%2?1.f/60:1.f/24;
        if(frame==1200)swim.feed(.91f,.8f);
        auto before=swim.fish;
        swim.update(dt);
        for(int i=0;i<7;i++){
            const auto &f=swim.fish[i];
            assert(f.x>-.15f && f.x<1.15f && f.y>0 && f.y<1);
            assert(std::abs(f.x-before[i].x)*swim.aspect<.5f*dt);
            away[i]=f.outside()?away[i]+dt:0;
            assert(away[i]<5);
            leftExit|=f.x*swim.aspect<-1.65f*f.scale;
            rightExit|=(f.x-1)*swim.aspect>1.65f*f.scale;
            nearTop|=f.y>.90f;
            nearBottom|=f.y<.1f;
            assert(std::abs(f.heading-before[i].heading)<=5.81f*dt);
            assert(std::abs(f.tilt-before[i].tilt)<.45f);
            assert(f.phase>before[i].phase);
            assert(f.effort>=0 && f.effort<=1);
            if(i==0 && cosf(f.heading)<-.9f)reversed=true;
            fastest=std::max(fastest,f.speed);
            slowest=std::min(slowest,f.speed);
        }
    }
    assert(reversed && fastest>.19f && slowest<.05f);
    assert(leftExit&&rightExit&&nearTop&&nearBottom);
    // Removing a distant, unrelated resident must not change swim cadence.
    Tank pair("");
    pair.fish.resize(2);
    pair.fish[0].y=pair.fish[0].goalY=.1f;
    pair.fish[1].y=pair.fish[1].goalY=.8f;
    Tank alone=pair;
    alone.fish.erase(alone.fish.begin());
    for(int frame=0;frame<120;frame++){
        pair.update(1.f/30);alone.update(1.f/30);
        assert(pair.fish[1].phase==alone.fish[0].phase);
        assert(pair.fish[1].speed==alone.fish[0].speed);
    }
    // Same reversal, different inertia and tail frequency.
    auto turning=[](int kind){
        Tank sample("");sample.fish.clear();
        auto &f=sample.add(kind,1);
        f.fullness=1;f.x=.65f;f.goalX=.1f;f.goalY=f.y;
        for(int frame=0;frame<30;frame++){
            float lastBank=f.bank;
            sample.update(1.f/60);
            assert(fabsf(f.bank-lastBank)<.11f && fabsf(f.bank)<=1);
        }
        return f;
    };
    auto clownTurn=turning(0),sharkTurn=turning(shark);
    assert(clownTurn.heading>sharkTurn.heading && sharkTurn.heading>0);
    assert(clownTurn.phase>sharkTurn.phase && sharkTurn.bank>.5f);
    Tank returning("");
    returning.fish.resize(1);
    auto &roamer=returning.fish.front();
    roamer.x=-.02f;roamer.goalX=-.14f;roamer.heading=3.14159f;
    returning.feed(.23f,.55f);
    for(int frame=0;frame<300;frame++)returning.update(1.f/30);
    assert(!roamer.outside()&&roamer.meals>0);
    Tank saved(file);
    for(int i=0;i<7;i++){
        assert(saved.fish[i].meals==tank.fish[i].meals);
        total+=saved.fish[i].meals;
        if(saved.fish[i].meals)assert(saved.fish[i].scale>Tank("").fish[i].scale);
    }
    // A real legacy layout, including unequal meal counts.
    std::ofstream(file)<<"4\n4\n4\n3\n3\n2\n4\n";
    Tank old(file);
    assert(old.fish[5].meals==2 && old.fish[6].meals==4);
    assert(old.buy(3) && old.coins==16 && !old.buy(4));
    old.selected=2;
    old.fish.resize(2);
    for(auto &f:old.fish){f.meals=6;f.fullness=.8;f.kind=1;f.x=.45;f.y=.5;}
    old.update(.03f);
    assert(old.eggs.size()==1);
    Tank reload(file);
    assert(reload.selected==2 && reload.coins==16 && reload.eggs.size()==1);
    reload.life(121);
    assert(reload.fish.size()==3 && reload.fish.back().fry && reload.births==1);
    assert(reload.eggs.empty() && reload.fish[0].breed>0);
    reload.fish[0].age=2160000;
    reload.fish[1].health=.00001;
    reload.fish[1].fullness=0;
    reload.life(2);
    assert(reload.deaths==2 && reload.fish.size()==1);
    reload.fish[0].age=2160000;reload.coins=0;
    reload.life(1);reload.save();
    Tank empty(file);
    assert(empty.fish.empty() && empty.buy(0));
    empty.coins=999;
    while(empty.fish.size()<Tank::populationGoal+4)assert(empty.buy(1));
    Tank crowded(file);
    assert(crowded.crowded() && crowded.fish.size()==Tank::populationGoal+4);
    crowded.eggs.push_back({3,.45,.11,1});
    assert(crowded.buy(0));
    crowded.life(2);
    assert(crowded.fish.back().fry && crowded.eggs.empty());
    crowded.file="";
    crowded.life(Tank::visitAfter-1-crowded.unfed);
    crowded.update(.03f);
    assert(!crowded.visiting&&crowded.alertVisitor());
    crowded.life(2);
    crowded.update(.03f);
    assert(crowded.visiting&&!crowded.departing);
    // An incoming hunter is never an owned, sellable resident.
    assert(!crowded.resident(crowded.visitor.id));
    auto sold=crowded;
    sold.fish.resize(Tank::populationGoal);
    sold.update(.03f);
    assert(!sold.visiting||sold.departing);
    auto fed=crowded;
    fed.feed(.5,.7);
    assert(fed.departing&&fed.unfed==0);
    for(int frame=0;frame<600;frame++)fed.update(1.f/30);
    assert(!fed.visiting&&fed.deaths==crowded.deaths);
    Tank isolated("");
    isolated.fish.clear();
    for(size_t i=0;i<=Tank::populationGoal;i++)isolated.add(shark,isolated.next++).fullness=1;
    isolated.unfed=Tank::visitAfter;
    isolated.update(.03f);
    assert(!isolated.visiting);
    isolated.fish.back().kind=predator;
    isolated.nextVisit=isolated.unfed;
    isolated.update(.03f);
    assert(isolated.visiting&&isolated.visitor.kind==shark);
    auto count=crowded.fish.size();
    for(int frame=0;frame<1800;frame++)crowded.update(1.f/30);
    assert(!crowded.visiting && crowded.fish.size()==count-1);
    crowded.file=file;crowded.save();
    Tank resumed(file);
    assert(resumed.unfed>Tank::visitAfter&&resumed.nextVisit>resumed.unfed);
    resumed.update(.03f);
    assert(!resumed.visiting);
    crowded.file="";
    crowded.fish.resize(Tank::populationGoal);
    crowded.life(600);
    crowded.update(.03f);
    assert(!crowded.visiting);
    auto &mother=crowded.fish[1],&mate=crowded.fish[2];
    mother.meals=mate.meals=6;
    mother.fullness=mate.fullness=.9;
    mother.x=mate.x=.4;mother.y=mate.y=.4;
    crowded.life(.01);
    assert(crowded.eggs.empty());
    crowded.feed(.3,.6);crowded.life(.01);
    assert(crowded.eggs.size()==1);
    crowded.life(121);
    assert(crowded.fish.size()==Tank::populationGoal+1);
    for(int kind=0;kind<varieties;kind++){
        Fish model{};
        model.kind=kind;model.meals=200;
        assert(std::abs(model.lengthCm()-adultCm[kind])<.001f);
        assert(model.length()>=.0319f);
        model.meals=0;
        assert(model.lengthCm()<adultCm[kind]);
    }
    for(int type=0;type<3;type++){
        Tank sample("");
        sample.selected=type;sample.feed(.5,.7);
        for(int frame=0;frame<1200;frame++)sample.update(1.f/30);
        assert(sample.coins>40 && sample.food.empty());
        for(auto &f:sample.fish)f.fullness=1;
        int coins=sample.coins;
        sample.feed(.5,.7);
        for(int frame=0;frame<1200;frame++)sample.update(1.f/30);
        assert(sample.coins==coins);
    }
    for(int kind=predator;kind<=octopus;kind++){
        Tank sim("");
        sim.fish.clear();
        auto &small=sim.add(2,1);
        small.meals=100;small.scale=small.length();
        sim.coins=prices[kind];
        assert(sim.buy(kind));
        auto &adult=sim.fish.back();
        assert(adult.lengthCm()>sim.fish.front().lengthCm()/.74f);
        sim.life(1295);
        assert(!adult.hungryHunter()&&adult.needsFeeding());
        sim.life(2);
        assert(adult.hungryHunter()&&adult.canEat(sim.fish.front())==(kind==predator));
        adult.fullness=.34;
        assert(adult.canEat(sim.fish.front()));
        if(kind>=shark){
            Tank priority=sim;
            priority.add(predator,3).x=.9;
            float distance=0;
            assert(priority.findPrey(priority.fish[1],sim.fish[0].x,sim.fish[0].y,distance)->kind==predator);
        }
        sim.fish[0].x=.63;sim.fish[0].y=.28;sim.fish[0].goalY=.24;
        adult.x=.25;
        for(int frame=0;frame<1800&&!sim.deaths;frame++)sim.update(1.f/30);
        assert(sim.deaths==1&&sim.fish[0].kind==kind&&sim.fish[0].meals==1);
    }
    // A clear route on either side lets prey break pursuit and emerge again.
    for(int kind=predator;kind<=octopus;kind++)for(bool left:{true,false}){
        Tank escape("");
        escape.fish.clear();
        escape.add(kind,1);
        escape.add(0,2);
        escape.add(1,3);
        auto &hunter=escape.fish[0],&small=escape.fish[1],&bystander=escape.fish[2];
        hunter.fullness=.30;
        hunter.x=left?.39f:.61f;hunter.y=kind==octopus?.14f:.22f;
        small.x=left?.26f:.74f;small.y=.22f;
        bystander.x=.5f;bystander.y=.83f;
        small.heading=hunter.heading=left?3.14159f:0;
        escape.update(1.f/30);
        assert(small.escape>0 && !bystander.escape && (small.refugeX<.5f)==left);
        Tank interrupted=escape;
        interrupted.feed(.5,.8);
        interrupted.update(1.f/30);
        assert(!interrupted.fish[1].escape && !interrupted.fish[0].targetID);
        for(int i=0;i<90&&!escape.deaths&&!small.hide;i++)escape.update(1.f/30);
        assert(!escape.deaths && small.hide>5 && hunter.rest>small.hide);
        for(int i=0;i<30;i++)escape.update(1.f/30);
        assert(small.sheltered() && small.depth>1 && !hunter.canEat(small));
        assert(escape.fishAt(small.x,small.y)!=small.id);
        float x=small.x;
        for(int i=0;i<390;i++)escape.update(1.f/30);
        assert(!escape.deaths && !small.sheltered() && hunter.canEat(small));
        assert(std::abs(small.x-x)>.01);
    }
    Tank hunt(file);
    hunt.fish.clear();hunt.deaths=0;hunt.coins=40;
    hunt.add(0,1);hunt.next=2;
    assert(hunt.buy(predator));
    auto &g=hunt.fish[1];
    g.heading=0;g.x=.3;g.y=.4;
    hunt.fish[0].x=.3+g.scale/hunt.aspect;hunt.fish[0].y=.4;
    assert(!g.canEat(hunt.fish[0]));
    g.fullness=.48;
    assert(g.canEat(hunt.fish[0]));
    Tank rescued=hunt;rescued.file="";
    hunt.save();
    Tank grace(file);
    assert(!grace.fish.back().hungryHunter());
    grace.life(301);
    assert(grace.fish.back().hungryHunter());
    rescued.feed(.5,.52);
    for(int i=0;i<300;i++)rescued.update(.033f);
    assert(rescued.deaths==0 && rescued.fish[1].fullness>.50);
    hunt.update(.033f);
    Tank survivor(file);
    assert(survivor.deaths==1 && survivor.fish.size()==1 && survivor.fish.front().kind==predator);
    Tank apex(file);
    apex.coins=prices[shark];
    assert(apex.buy(shark));
    auto &hunter=apex.fish.back();
    auto &target=apex.fish.front();
    assert(!hunter.canEat(target));
    hunter.fullness=.42;
    assert(hunter.canEat(target));
    assert(!hunter.canEat(tank.fish.front()));
    assert(!target.canEat(hunter));
    hunter.heading=0;hunter.x=.4;hunter.y=.5;
    target.x=.4+hunter.scale/apex.aspect;target.y=.5;
    apex.update(.033f);
    assert(apex.fish.size()==1 && apex.fish.front().kind==shark);
    Tank sales(file);
    assert(sales.fish.size()==1 && sales.fish.front().kind==shark);
    sales.eggs.push_back({1,.4,.1,80});
    auto sale=sales.fish.front();
    int proceeds=sale.resale(),prior=sales.coins;
    assert(!sales.sell(sale.id,proceeds+1));
    assert(sales.sell(sale.id,proceeds));
    assert(!sales.sell(sale.id,proceeds));
    Tank check(file);
    assert(check.fish.empty() && check.coins==prior+proceeds && check.eggs.size()==1);
    assert(check.deaths==sales.deaths);
    Tank fallback("");
    fallback.fish.resize(1);fallback.coins=0;
    assert(fallback.sell(1,6) && fallback.coins==12 && fallback.buy(0));
    fallback.eggs.push_back({1,.4,.11,120});
    assert(fallback.sell(fallback.fish[0].id,6) && fallback.coins==6);
    fallback.life(121);
    assert(fallback.fish.size()==1 && fallback.fish[0].fry && fallback.coins==6);
    fallback.feed(.5,.7);
    for(int i=0;i<60;i++)fallback.advance(.5);
    assert(fallback.coins>6);
    Tank reef("");
    reef.fish.clear();reef.coins=prices[octopus];
    assert(reef.buy(octopus));
    auto &o=reef.fish.front();
    float startX=o.x;
    for(int frame=0;frame<300;frame++){
        reef.update(1.f/30);
        assert(o.y>.09 && o.y<.17);
    }
    assert(std::abs(o.x-startX)>.12 && o.cover>.9);
    assert(reef.fishAt(o.x,o.y)==o.id);
    o.fullness=.4;
    Tank foodRescue=reef;
    foodRescue.selected=2;foodRescue.feed(.66,.8);
    for(int frame=0;frame<1200;frame++)foodRescue.update(1.f/30);
    assert(foodRescue.fish[0].meals>0 && foodRescue.coins>0);
    reef.add(predator,reef.next++);
    reef.fish[1].x=.55;reef.fish[1].y=.245;
    assert(reef.fish[0].canEat(reef.fish[1]));
    assert(!reef.fish[0].canEat(tank.fish[0]));
    // A grouper can reach cover repeatedly now that its routes span the reef.
    for(int frame=0;frame<3600&&reef.deaths==0;frame++){
        reef.update(1.f/30);
        if(frame==45)assert(reef.fish[0].cover<.1);
    }
    assert(reef.deaths==1 && reef.fish.size()==1 && reef.fish.front().fullness>.75);
    for(int frame=0;frame<480;frame++)reef.update(1.f/30);
    assert(reef.fish[0].cover>.9);
    reef.file=file;reef.save();
    Tank restored(file);
    assert(restored.fish.size()==1 && restored.fish[0].kind==octopus && restored.fish[0].meals==1);
    for(float x:{0.f,1.f})for(float y:{0.f,1.f}){
        Tank edge("");
        edge.feed(x,y);
        for(auto p:edge.food){
            assert(std::abs(x-p.x)<.03f&&std::abs(y-p.y)<.03f);
        }
        edge.advance(.2);
        assert(!edge.food.empty());
    }
    Tank single("");
    single.food.push_back({single.fish[0].x+single.fish[0].scale/single.aspect,.42,1,1,.01,1});
    single.update(.03f);
    assert(single.food.size()==1 && single.food.front().pull>0);
    for(int i=0;i<30;i++)single.update(.03f);
    int bites=0;for(auto &f:single.fish)bites+=f.meals;
    assert(bites==1 && single.food.empty());
    // The alpha hunts sharks, cannot be hunted, and takes separate bites.
    Tank pod("");pod.fish.clear();pod.fish.reserve(4);
    assert(pod.adoptOrcas());assert(!pod.adoptOrcas());assert(pod.fish.size()==2);
    pod.fish.resize(1);
    auto &killer=pod.fish[0];killer.huntGrace=0;killer.fullness=.4;killer.heading=0;killer.tilt=0;
    auto &victim=pod.add(shark,pod.next++);victim.fullness=1;
    assert(killer.canEat(victim));assert(!victim.canEat(killer));
    Fish grouper{};grouper.kind=predator;grouper.fullness=.2;
    assert(!killer.canEat(grouper));assert(!grouper.canEat(killer));
    auto contact=[&]{
        killer.heading=0;killer.tilt=0;killer.cooldown=0;killer.rest=0;killer.fullness=.4;
        killer.y=.6f;victim.x=.60f;victim.y=.5f;victim.heading=0;victim.tilt=0;
        victim.escape=0;victim.hide=0;victim.cover=0;
        auto aim=pod.attackPoint(killer,victim);
        killer.x=aim[0]-.97f*killer.scale/pod.aspect;killer.y=aim[1];
        pod.update(.01f);
    };
    contact();assert(pod.fish.size()==2&&std::abs(victim.health-.82)<.001);
    assert(killer.bite>.9f&&killer.cooldown>3.9f&&victim.escape>0&&victim.wounds[0].radius>0);
    double injured=victim.health;
    pod.update(.01f);assert(victim.health>=injured); // no repeated damage during cooldown
    double previousHealth=victim.health;
    contact();assert(std::abs(previousHealth-victim.health-.12)<.001&&victim.wounds[1].radius>0);
    previousHealth=victim.health;
    contact();assert(std::abs(previousHealth-victim.health-.07)<.001&&victim.wounds[2].radius>0);
    for(int i=0;i<30;i++)contact();
    assert(pod.fish.size()==2&&pod.deaths==0&&victim.health>=.12&&victim.health<=.221);
    assert(!killer.canEat(victim)); // weak sharks are left alone
    Tank scarSave=pod;scarSave.file=file;scarSave.save();
    Tank scarReload(file);
    auto scarred=scarReload.resident(victim.id);
    assert(scarred&&std::abs(scarred->health-victim.health)<.00001);
    for(int i=0;i<3;i++){
        assert(std::abs(scarred->wounds[i].x-victim.wounds[i].x)<.00001);
        assert(std::abs(scarred->wounds[i].radius-victim.wounds[i].radius)<.00001);
    }
    // Older saves without a wound extension still load normally.
    std::ifstream savedScars(file);std::string savedText((std::istreambuf_iterator<char>(savedScars)),{});
    savedText.resize(savedText.find("BITES1"));
    std::ofstream(file)<<savedText;
    Tank oldSave(file);assert(oldSave.resident(victim.id)->wounds[0].radius==0);
    std::ofstream(file)<<savedText<<"BITES1 1\n"<<victim.id<<" 0 0 -1 .2 0 0 0 0 0 0 0 0\n";
    bool badScar=false;try{Tank invalidScar(file);}catch(const std::runtime_error&){badScar=true;}
    assert(badScar);scarSave.save();
    // Normal pursuit must reach the bite point, not just a forced overlap.
    for(int id=1;id<=3;id++){
        Tank chase("");chase.fish.clear();chase.fish.reserve(2);chase.next=id;
        auto &o=chase.add(orca,chase.next++);o.meals=25;o.scale=o.length();
        o.x=.18f;o.y=.50f;o.heading=0;o.fullness=.49;o.huntGrace=0;
        auto &s=chase.add(shark,chase.next++);s.x=.62f;s.y=.50f;s.heading=0;s.fullness=1;
        for(int frame=0;frame<3600;frame++)chase.update(1.f/30);
        assert(chase.fish.size()==2&&chase.deaths==0);
        assert(std::any_of(s.wounds.begin(),s.wounds.end(),[](const BiteMark &w){return w.radius>0;}));
    }
    Tank freshAdoption("");freshAdoption.file=file;freshAdoption.save();
    Tank adoption(file);size_t previous=adoption.fish.size();int balance=adoption.coins;
    assert(adoption.adoptOrcas());Tank adoptionReload(file);
    assert(adoptionReload.fish.size()==previous+2&&adoptionReload.coins==balance);
    assert(!adoptionReload.adoptOrcas());
    for(auto invalid:{"REEF4 unknown","REEF3 12 0 2 0 0 1 0 \"lost\"","3 4 5"}){
        std::ofstream(file)<<invalid;
        bool rejected=false;
        try{Tank broken(file);}catch(const std::runtime_error&){rejected=true;}
        assert(rejected);
    }
    std::filesystem::remove(file.string()+".lock");
    std::filesystem::remove(file);
    std::filesystem::remove(file.parent_path());
    std::cout<<total<<"/24 pellets eaten"<<std::endl;
    assert(total>=20);
}
