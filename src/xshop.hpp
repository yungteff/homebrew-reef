#pragma once
// The preview is a child drawable. Reuse the aquarium GL context for it.
struct XShop {
    Display *d;
    Window panel,preview;
    GC gc;
    bool visible=false;
    static constexpr int pageSize=12;
    int page=0;
    int tab=0,choice=0,id=0,nursery=0,quote=0;
    XShop(Display *display,Window root,XVisualInfo *vi,XSetWindowAttributes &wa,Atom close):d(display){
        panel=XCreateWindow(d,root,100,100,650,512,0,vi->depth,InputOutput,vi->visual,CWColormap|CWEventMask,&wa);
        preview=XCreateWindow(d,panel,225,65,400,200,0,vi->depth,InputOutput,vi->visual,CWColormap,&wa);
        XStoreName(d,panel,"Reef");
        XSetWMProtocols(d,panel,&close,1);
        XSizeHints hints{};hints.flags=PMinSize|PMaxSize;
        hints.min_width=hints.max_width=650;hints.min_height=hints.max_height=512;
        XSetWMNormalHints(d,panel,&hints);
        gc=XCreateGC(d,panel,0,nullptr);
        XSetWindowBackground(d,panel,0x0b1c28);
    }
    void show(int resident=0){
        page=resident?-1:0;id=resident;tab=id?1:0;quote=0;visible=true;
        XMapWindow(d,preview);XMapRaised(d,panel);
    }
    void hide(){visible=false;XUnmapWindow(d,panel);}
    int rows(const Tank &t)const{
        return tab==1?int(t.fish.size()):tab==2?3:tab==3?int(t.eggs.size())+varieties:varieties;
    }
    int spacing(const Tank &t)const{return std::min(44,384/std::clamp(rows(t),1,pageSize));}
    void click(Tank &t,int x,int y){
        if(y>=10&&y<48&&x>=12&&x<460){
            page=0;tab=(x-12)/112;quote=0;nursery=0;return;
        }
        if(x>=12&&x<209&&y>=65){
            if(y>=455&&rows(t)>pageSize){
                page=std::clamp(page+(x<110?-1:1),0,(rows(t)-1)/pageSize);
                quote=0;return;
            }
            int local=(y-65)/spacing(t);
            if(local>=pageSize||page<0)return;
            int row=page*pageSize+local;
            if(row>=rows(t))return;
            quote=0;
            if(tab==0)choice=row;
            if(tab==1)id=t.fish[row].id;
            if(tab==2){t.selected=row;t.save();}
            if(tab==3)nursery=row;
            return;
        }
        if(x<225||x>=625||y<430||y>=473)return;
        if(tab==0)t.buy(choice);
        if(tab==1){
            auto f=t.resident(id);
            if(!f)return;
            if(!quote)quote=f->resale();
            else{
                if(x>=425)t.sell(id,quote);
                quote=0;
            }
        }
        if(tab==2&&!t.fish.empty())t.feed(.5,.86);
    }
    void paint(Tank &t,Renderer &renderer,GLXContext ctx,float seconds){
        using std::to_string;
        if(!t.resident(id)){id=t.fish.empty()?0:t.fish.front().id;quote=0;}
        auto f=tab==1?t.resident(id):nullptr;
        if(tab==3&&nursery>=rows(t))nursery=0;
        int n=(int)t.eggs.size();
        bool egg=tab==3&&nursery<n;
        int kind=f?f->kind:tab==3?(egg?t.eggs[nursery].kind:nursery-n):choice;
        glXMakeCurrent(d,preview,ctx);
        if(tab==2)renderer.serving(t.selected,seconds,400,200);
        else renderer.portrait(kind,f,seconds,400,200,egg);
        glXSwapBuffers(d,preview);
        auto box=[&](int x,int y,int w,int h,long color){
            XSetForeground(d,gc,color);XFillRectangle(d,panel,gc,x,y,w,h);
        };
        auto text=[&](int x,int y,std::string str){
            XSetForeground(d,gc,0xe3f6f7);XDrawString(d,panel,gc,x,y,str.c_str(),str.size());
        };
        box(0,0,650,512,0x0b1c28);
        const char* tabs[]={"Fish shop","My fish","Food","Nursery"};
        for(int i=0;i<4;i++){
            box(12+i*112,10,109,38,tab==i?0x12675f:0x163346);
            text(21+i*112,33,tabs[i]);
        }
        text(477,33,to_string(t.fish.size())+" fish  "+to_string(n)+" eggs  "+to_string(t.coins)+" coins");
        if(page<0&&f)page=int(f-t.fish.data())/pageSize;
        int lastPage=std::max(0,(rows(t)-1)/pageSize);
        page=std::clamp(page,0,lastPage);
        if(lastPage){
            box(12,455,96,32,0x163346);box(112,455,97,32,0x163346);
            text(20,475,"< Prev");text(122,475,"Next >");
            text(78,475,to_string(page+1)+"/"+to_string(lastPage+1));
        }
        for(int i=page*pageSize;i<std::min(rows(t),(page+1)*pageSize);i++){
            int h=spacing(t),y=65+(i%pageSize)*h;
            bool hit=tab==0?choice==i:tab==1?t.fish[i].id==id:tab==2?t.selected==i:nursery==i;
            box(12,y,197,h-2,hit?0x12675f:0x163346);
            std::string label;
            if(tab==0)label=std::string(species[i])+"  "+to_string(prices[i])+" coins";
            if(tab==1)label=std::string(species[t.fish[i].kind])+" #"+to_string(t.fish[i].id);
            if(tab==2)label=foods[i];
            if(tab==3)label=i<n?std::string(species[t.eggs[i].kind])+" egg":species[i-n];
            text(19,y+h/2+4,label);
        }
        if(auto notice=t.populationNotice())text(225,494,notice);
        auto button=[&](std::string label,bool enabled=true){
            box(225,430,400,43,enabled?0x12675f:0x304353);text(236,456,label);
        };
        if(tab==2){
            text(225,301,foods[t.selected]);
            text(225,340,to_string(portions[t.selected])+" pieces per serving");
            text(225,370,"Selected for desktop feeding");
            button("Feed tank",!t.fish.empty());
        }else if(tab==3){
            int fry=0,ready=0;
            for(auto &r:t.fish)if(r.kind==kind){fry+=r.fry;ready+=r.ready();}
            text(225,301,species[kind]);
            if(egg)text(225,337,"Hatches in "+to_string(int(ceil(t.eggs[nursery].remaining)))+" seconds");
            text(225,368,to_string(ready)+" ready to breed, "+to_string(fry)+" fry");
            text(225,407,to_string(n)+" eggs, "+to_string(t.births)+" hatched, "+to_string(t.deaths)+" died");
        }else if(tab==1&&!f)text(225,301,"No fish yet");
        else{
            text(225,301,std::string(species[kind])+(f?" #"+to_string(id):""));
            char size[64];
            if(f)snprintf(size,sizeof(size),"   %.1f cm",f->lengthCm());
            else snprintf(size,sizeof(size),"   Up to %g cm",adultCm[kind]);
            text(225,331,std::string("Favorite food: ")+foods[favorite(kind)]+size);
            if(f){
                text(225,360,"Age: "+to_string(int(f->age/60))+" min   Bites: "+to_string(f->meals));
                text(225,386,"Hunger: "+to_string(int(100*(1-f->fullness)))+"%   Health: "+to_string(int(100*f->health))+"%");
                if(quote){
                    text(225,414,"This fish will leave permanently.");
                    button("Cancel");text(438,456,"Confirm sale: "+to_string(quote)+" coins");
                }else{
                    if(kind==shark&&std::any_of(f->wounds.begin(),f->wounds.end(),[](const BiteMark &w){return w.radius>0;}))
                        text(225,414,"Orca bite wounds - feed to recover health");
                    if(auto state=f->escapeStatus())text(225,414,state);
                    button("Sell for "+to_string(f->resale())+" coins...");
                }
            }else{
                text(225,375,kind==orca?"Alpha of the reef: hunts and bites sharks.":kind>=shark?"Apex predator! Groupers at 50% hunger, others at 65%.":kind==predator?"Predator! Eats smaller fish at 50% hunger.":t.news);
                bool ok=t.coins>=prices[kind];
                button(!ok?"Not enough coins":"Buy "+std::string(species[kind])+" for "+to_string(prices[kind])+" coins",ok);
            }
        }
        XFlush(d);
    }
};
