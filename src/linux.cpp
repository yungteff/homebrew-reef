#include "cli.hpp"
#include "session.hpp"
#include "render.hpp"
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <X11/cursorfont.h>
#include <X11/extensions/shape.h>
#include <GL/glx.h>
#include <chrono>
#include <poll.h>
#include <cstring>
#include "xshop.hpp"

int main(int argc,char**argv)try{
    if(printInfo(argc,argv))return 0;
    auto flag=[&](const char* s){return argc>1&&!strcmp(s,argv[1]);};
    const char* data=getenv("XDG_DATA_HOME");
    std::string base=data?data:std::string(getenv("HOME")?getenv("HOME"):".")+"/.local/share";
    if(flag("--status")){
        Tank t(base+"/reef/growth");
        printf("%zu fish, %zu eggs, %d coins, %s. %s\n",t.fish.size(),t.eggs.size(),t.coins,foods[t.selected],t.news.c_str());
        for(auto f:t.fish)printf("%s #%d: %.0f%% full, %.0f%% health %s\n",species[f.kind],f.id,100*f.fullness,100*f.health,f.fry?"fry":f.ready()?"ready to breed":"");
        for(auto e:t.eggs)printf("%s egg: %.0fs remaining\n",species[e.kind],e.remaining);
        return 0;
    }
    bool smoke=flag("--smoke");
    auto option=[&](const char* name){return std::find_if(argv+1,argv+argc,[&](const char *v){return !strcmp(v,name);})!=argv+argc;};
    bool desktop=option("--desktop")||(!getenv("WAYLAND_DISPLAY")&&!option("--window")&&!smoke);
    bool eco=option("--eco");
    Display* d=XOpenDisplay(nullptr);
    if(!d){fprintf(stderr,"Reef requires X11 or XWayland.\n");return 1;}
    auto atom=[&](const char* name){return XInternAtom(d,name,False);};
    Atom feed=atom("_REEF_FEED"),close=atom("WM_DELETE_WINDOW"),owner=atom("_REEF_OWNER");
    if(flag("--feed-mode")||flag("--shop")||flag("--feed")||flag("--quit")||flag("--food")||flag("--buy")){
        int command=flag("--feed-mode")?3:flag("--shop")?2:flag("--quit");
        if(flag("--food")||flag("--buy")){
            int max=flag("--food")?3:varieties;
            if(argc!=3||strlen(argv[2])!=1||argv[2][0]<'1'||argv[2][0]>'0'+max){
                for(int i=0;i<max;i++){
                    if(max==3)printf("%d %s\n",i+1,foods[i]);
                    else printf("%d %s (%d coins)%s\n",i+1,species[i],prices[i],i>=shark?" - hunts groupers at 50% hunger, smaller fish at 65%":i==predator?" - eats smaller fish at 50% hunger":"");
                }
                return 1;
            }
            command=(max==3?10:20)+argv[2][0]-'1';
        }
        Window w=XGetSelectionOwner(d,owner);
        if(!w){fprintf(stderr,"Start reef first.\n");return 1;}
        XEvent e{};
        e.xclient.type=ClientMessage;e.xclient.window=w;e.xclient.format=32;
        e.xclient.message_type=feed;e.xclient.data.l[0]=command;
        XSendEvent(d,w,False,0,&e);XCloseDisplay(d);return 0;
    }
    SaveSession session;
    if(!smoke)session.acquire(base+"/reef/growth");
    int screen=DefaultScreen(d);
    Window root=DefaultRootWindow(d);
    int w=desktop?DisplayWidth(d,screen):1100,h=desktop?DisplayHeight(d,screen):700;
    int attr[]={GLX_RGBA,GLX_DOUBLEBUFFER,GLX_DEPTH_SIZE,24,None};
    auto vi=glXChooseVisual(d,screen,attr);
    if(!vi){fprintf(stderr,"No suitable GLX visual\n");return 1;}
    XSetWindowAttributes wa{};
    wa.colormap=XCreateColormap(d,root,vi->visual,AllocNone);
    wa.event_mask=ButtonPressMask|KeyPressMask|StructureNotifyMask|VisibilityChangeMask;
    Window win=XCreateWindow(d,root,0,0,w,h,0,vi->depth,InputOutput,vi->visual,CWColormap|CWEventMask,&wa);
    XStoreName(d,win,"Reef");
    XSetWMProtocols(d,win,&close,1);
    if(desktop){
        Atom type=atom("_NET_WM_WINDOW_TYPE_DESKTOP");
        XChangeProperty(d,win,atom("_NET_WM_WINDOW_TYPE"),XA_ATOM,32,PropModeReplace,(unsigned char*)&type,1);
        XShapeCombineRectangles(d,win,ShapeInput,0,0,nullptr,0,ShapeSet,Unsorted);
    }
    XMapWindow(d,win);
    if(desktop)XLowerWindow(d,win);
    auto ctx=glXCreateContext(d,vi,nullptr,True);
    if(!ctx||!glXMakeCurrent(d,win,ctx)){fprintf(stderr,"GLX context failed\n");return 1;}
    if(!smoke)XSetSelectionOwner(d,owner,win,CurrentTime);
    XShop shop(d,root,vi,wa,close);
    Renderer renderer;
    Tank tank(smoke?"":base+"/reef/growth");
    using namespace std::chrono;
    auto last=steady_clock::now(),nextFrame=last,nextShop=last;
    bool covered=false,shopCovered=false,feeding=false;
    auto timeout=last;
    // Keep the desktop window click-through. This temporary drawable uses
    // the same renderer but never grabs keyboard focus or changes WM hints.
    Window overlay=None;
    auto toggleFeed=[&]{
        feeding=!feeding;
        if(!feeding){
            if(overlay){
                glXMakeCurrent(d,win,ctx);
                XUnmapWindow(d,overlay);
                XFlush(d);
            }
            XStoreName(d,win,"Reef");
        }else{
            timeout=steady_clock::now()+seconds(60);
            if(desktop){
                if(!overlay){
                    wa.override_redirect=True;
                    overlay=XCreateWindow(d,root,0,0,w,h,0,vi->depth,InputOutput,vi->visual,
                        CWOverrideRedirect|CWColormap|CWEventMask,&wa);
                    XDefineCursor(d,overlay,XCreateFontCursor(d,XC_crosshair));
                }
                XMapRaised(d,overlay);
            }else XStoreName(d,win,"Reef - Click to feed, right-click to finish");
        }
        nextFrame=steady_clock::now();
    };
    for(;;){
        auto start=steady_clock::now();
        if(feeding&&start>=timeout)toggleFeed();
        while(XPending(d)){
            XEvent e;XNextEvent(d,&e);
            if(e.type==VisibilityNotify || e.type==UnmapNotify || e.type==MapNotify){
                bool hidden=e.type==UnmapNotify||(e.type==VisibilityNotify && e.xvisibility.state==VisibilityFullyObscured);
                if(e.xany.window==win)covered=hidden;
                if(e.xany.window==shop.panel)shopCovered=hidden;
                continue;
            }
            if(e.xany.window==shop.panel){
                if(e.type==ButtonPress)shop.click(tank,e.xbutton.x,e.xbutton.y);
                if((e.type==ClientMessage&&Atom(e.xclient.data.l[0])==close)||(e.type==KeyPress&&XLookupKeysym(&e.xkey,0)==XK_Escape))shop.hide();
                continue;
            }
            if(e.type==ClientMessage){
                if(e.xclient.message_type==feed){
                    auto cmd=e.xclient.data.l[0];
                    if(cmd==1){tank.save();return 0;}
                    if(cmd==2){if(feeding)toggleFeed();shop.show();}
                    if(cmd==3)toggleFeed();
                    if(cmd==0)tank.feed(.5,.86);
                    if(cmd>=10&&cmd<13){tank.selected=cmd-10;tank.save();}
                    if(cmd>=20&&cmd<20+varieties)tank.buy(cmd-20);
                }else if(e.xclient.message_type==atom("WM_PROTOCOLS")&&Atom(e.xclient.data.l[0])==close){tank.save();return 0;}
            }
            if(e.type==KeyPress && XLookupKeysym(&e.xkey,0)==XK_Escape){tank.save();return 0;}
            if(e.type==KeyPress && XLookupKeysym(&e.xkey,0)==XK_f)toggleFeed();
            if(e.type==KeyPress && XLookupKeysym(&e.xkey,0)==XK_s)shop.show();
            if(e.type==ButtonPress){
                float x=float(e.xbutton.x)/w,y=1.f-float(e.xbutton.y)/h;
                if(feeding){
                    if(e.xbutton.button==Button3)toggleFeed();
                    else if(e.xbutton.button==Button1){tank.feed(x,y);timeout=start+seconds(60);}
                    continue;
                }
                int id=tank.fishAt(x,y);
                if(id)shop.show(id);else tank.feed(x,y);
            }
            if(e.type==ConfigureNotify){w=e.xconfigure.width;h=e.xconfigure.height;}
        }
        tank.advance(duration<double>(start-last).count());last=start;
        bool focused=feeding&&desktop;
        if(smoke||((focused||!covered)&&start>=nextFrame)){
            if(focused)glXMakeCurrent(d,overlay,ctx);
            renderer.draw(tank,w,h);
            glXSwapBuffers(d,focused?overlay:win);
            nextFrame=start+milliseconds(eco&&!feeding?50:33);
        }
        if(smoke){
            // Exercise the cached frame as well as the first render.
            renderer.draw(tank,w,h);
            shop.show();shop.choice=octopus;
        }
        bool show=shop.visible&&!shopCovered&&!focused;
        if(smoke||(show&&start>=nextShop)){
            nextShop=start+milliseconds(67);
            shop.paint(tank,renderer,ctx,tank.time);
            glXMakeCurrent(d,win,ctx);
        }
        if(smoke)return glGetError()!=GL_NO_ERROR;
        auto wake=covered&&!focused?start+milliseconds(500):nextFrame;
        if(show)wake=std::min(wake,nextShop);
        int wait=std::max(0,int(ceil(duration<double,std::milli>(wake-steady_clock::now()).count())));
        pollfd events{ConnectionNumber(d),POLLIN,0};
        if(!XPending(d))poll(&events,1,wait);
    }
}catch(const std::exception &error){
    fprintf(stderr,"Reef: %s\n",error.what());
    return 1;
}
