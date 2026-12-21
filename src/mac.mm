#import <Cocoa/Cocoa.h>
#import <Carbon/Carbon.h>
#import <QuartzCore/QuartzCore.h>
#include "session.hpp"
#include "cli.hpp"
#include "render.hpp"
#include "catalog.hpp"
#include "visibility.hpp"

static double desktopExposure(){
    NSScreen *screen=NSScreen.screens.firstObject;
    if(!screen)return 0;
    NSRect area=screen.visibleFrame;
    Region target={NSMinX(area),NSMaxY(screen.frame)-NSMaxY(area),area.size.width,area.size.height};
    NSArray *layers=CFBridgingRelease(CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly,kCGNullWindowID));
    std::vector<Region> windows;
    for(NSDictionary *entry in layers){
        if([entry[(id)kCGWindowLayer] intValue]!=0||[entry[(id)kCGWindowAlpha] doubleValue]<.99)continue;
        CGRect r;
        if(CGRectMakeWithDictionaryRepresentation((__bridge CFDictionaryRef)entry[(id)kCGWindowBounds],&r))
            windows.push_back({r.origin.x,r.origin.y,r.size.width,r.size.height});
    }
    return exposed(target,windows);
}

// Only this view takes clicks while feeding. A nonactivating panel leaves
// the foreground app and its windows where they were.
@interface FeedingSurface : NSOpenGLView
@property(nonatomic,copy) void (^drop)(NSPoint);
@property(nonatomic,copy) void (^finish)(void);
@end
@implementation FeedingSurface
-(BOOL)acceptsFirstMouse:(NSEvent*)e{return YES;}
-(void)mouseDown:(NSEvent*)e{
    if(self.drop)self.drop(e.locationInWindow);
}
-(void)rightMouseDown:(NSEvent*)e{
    if(self.finish)self.finish();
}
-(void)resetCursorRects{
    [self addCursorRect:self.bounds cursor:NSCursor.crosshairCursor];
}
@end

// The badge never intercepts the menu or right-click feeding gestures.
@interface CareBadge : NSView
@end
@implementation CareBadge
-(NSView*)hitTest:(NSPoint)point{return nil;}
-(void)drawRect:(NSRect)dirty{
    NSDictionary *style=@{NSFontAttributeName:[NSFont boldSystemFontOfSize:9],
                           NSForegroundColorAttributeName:NSColor.whiteColor};
    NSSize size=[@"!" sizeWithAttributes:style];
    [@"!" drawAtPoint:NSMakePoint((NSWidth(self.bounds)-size.width)/2,(NSHeight(self.bounds)-size.height)/2)
          withAttributes:style];
}
@end

@interface Reef : NSObject <NSApplicationDelegate,NSWindowDelegate>
-(void)quickFeed:(id)sender;
@end

static const EventHotKeyID feedKey={'Reef',1};
static OSStatus hotKeyHandler(EventHandlerCallRef,EventRef event,void *context){
    EventHotKeyID key{};
    if(GetEventParameter(event,kEventParamDirectObject,typeEventHotKeyID,nullptr,sizeof(key),nullptr,&key)!=noErr ||
       key.signature!=feedKey.signature || key.id!=feedKey.id)return eventNotHandledErr;
    [(__bridge Reef*)context quickFeed:nil];
    return noErr;
}
@implementation Reef {
    NSWindow *window;
    Catalog *catalog;
    NSOpenGLView *view;
    NSStatusItem *status;
    CareBadge *careBadge;
    EventHotKeyRef shortcut;
    EventHandlerRef handler;
    BOOL feedingMode;
    double feedDeadline;
    NSPanel *hint;
    NSTextField *instructions;
    int alertState;
    id monitor;
    std::unique_ptr<Tank> tank;
    std::unique_ptr<Renderer> renderer;
    double last,checkAt,nextFrame,nextCatalog,nextCare;
    NSTimer *clockTimer;
    int fps;
    BOOL asleep,firstFrame,trace;
    BOOL paused,desktop,eco;
    SaveSession session;
}
-(void)endFeeding{
    if(!feedingMode)return;
    feedingMode=NO;
    [hint orderOut:nil];
    if(desktop){
        window.ignoresMouseEvents=YES;
        window.level=CGWindowLevelForKey(kCGDesktopWindowLevelKey)+1;
        [window orderFrontRegardless];
    }
    checkAt=nextFrame=0;
    clockTimer.fireDate=[NSDate date];
}
-(void)showHint{
    NSString *line=[NSString stringWithFormat:@"%s   •   Click to feed anywhere   •   Right-click to finish",foods[tank->selected]];
    instructions.stringValue=line;
}
-(void)dropAt:(NSPoint)p{
    if(!feedingMode||paused||!NSPointInRect(p,view.bounds))return;
    feedDeadline=NSProcessInfo.processInfo.systemUptime+60;
    if(tank->food.size()>=60){
        instructions.stringValue=@"Wait for the fish to eat   •   Right-click to finish";
        return;
    }
    [self showHint];
    tank->feed(p.x/view.bounds.size.width,p.y/view.bounds.size.height);
}
-(void)quickFeed:(id)sender{
    if(feedingMode){[self endFeeding];return;}
    if(paused||tank->fish.empty()||asleep)return;
    [catalog dismiss];
    feedingMode=YES;
    feedDeadline=NSProcessInfo.processInfo.systemUptime+60;
    if(desktop){
        window.level=NSFloatingWindowLevel+1;
        window.ignoresMouseEvents=NO;
    }
    [window orderFrontRegardless];
    if(!hint){
        hint=[[NSPanel alloc] initWithContentRect:NSMakeRect(0,0,410,34)
            styleMask:NSWindowStyleMaskBorderless|NSWindowStyleMaskNonactivatingPanel
            backing:NSBackingStoreBuffered defer:NO];
        hint.hidesOnDeactivate=NO;hint.opaque=NO;hint.backgroundColor=NSColor.clearColor;
        hint.ignoresMouseEvents=YES;hint.hasShadow=NO;
        hint.collectionBehavior=NSWindowCollectionBehaviorCanJoinAllSpaces|NSWindowCollectionBehaviorStationary|NSWindowCollectionBehaviorIgnoresCycle;
        hint.level=NSFloatingWindowLevel+2;
        NSView *bar=hint.contentView;
        bar.wantsLayer=YES;
        bar.layer.backgroundColor=[NSColor colorWithSRGBRed:.02 green:.08 blue:.13 alpha:.86].CGColor;
        bar.layer.cornerRadius=17;
        instructions=[NSTextField labelWithString:@""];
        instructions.frame=NSMakeRect(5,7,400,20);
        instructions.textColor=NSColor.whiteColor;
        instructions.alignment=NSTextAlignmentCenter;
        [bar addSubview:instructions];
    }
    [self showHint];
    [hint setFrameOrigin:NSMakePoint(NSMidX(window.frame)-205,NSMaxY(window.screen.visibleFrame)-52)];
    [hint orderFrontRegardless];
    checkAt=nextFrame=0;
    clockTimer.fireDate=[NSDate date];
}
-(void)toggleEco:(id)sender{
    eco=!eco;
    [NSUserDefaults.standardUserDefaults setBool:eco forKey:@"ReefEco"];
    checkAt=nextFrame=0;
    clockTimer.fireDate=[NSDate date];
}
-(void)pauseReef:(id)sender{
    [self endFeeding];
    paused=!paused;
    catalog.paused=paused;
    last=NSProcessInfo.processInfo.systemUptime;
    clockTimer.fireDate=[NSDate date];
    [catalog refresh];
}
-(void)selectFood:(NSMenuItem*)item{
    tank->selected=(int)item.tag;
    tank->save();
    [catalog refresh];
}
-(void)serve:(id)sender{
    if(!paused&&!tank->fish.empty()&&tank->food.size()<60)
        tank->feed(tank->random(.25,.75),.89);
}
-(void)openSection:(NSMenuItem*)item{
    [catalog showSection:item.tag];
}
-(void)inspectCare:(id)sender{
    auto care=tank->careAlert();
    if(care.worstID)[catalog showFish:care.worstID];
    else [catalog showSection:1];
}
-(void)refreshCare{
    auto care=tank->careAlert();
    int level=std::max(care.level,int(tank->alertVisitor()));
    if(level!=alertState){
        alertState=level;
        status.length=level?40:NSVariableStatusItemLength;
        status.button.title=level?@"🐠   ":@"🐠";
        careBadge.hidden=!level;
        careBadge.layer.backgroundColor=(level==2?NSColor.systemRedColor:NSColor.systemOrangeColor).CGColor;
        careBadge.layer.shadowColor=NSColor.systemRedColor.CGColor;
        careBadge.layer.shadowOpacity=level==2?.7:0;
    }
    BOOL pulse=level==2&&!asleep&&!NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion;
    if(pulse&&![careBadge.layer animationForKey:@"criticalPulse"]){
        CABasicAnimation *animation=[CABasicAnimation animationWithKeyPath:@"opacity"];
        animation.fromValue=@.30;animation.toValue=@1.;
        animation.duration=.65;animation.autoreverses=YES;animation.repeatCount=HUGE_VALF;
        animation.timingFunction=[CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionEaseInEaseOut];
        [careBadge.layer addAnimation:animation forKey:@"criticalPulse"];
    }else if(!pulse){
        [careBadge.layer removeAnimationForKey:@"criticalPulse"];
    }
    if(care.affected){
        auto f=tank->resident(care.worstID);
        NSString *summary=care.critical?[NSString stringWithFormat:@"%d fish in critical condition",care.critical]:
                                        [NSString stringWithFormat:@"%d fish need care",care.affected];
        status.button.toolTip=[NSString stringWithFormat:@"Reef — %@%@\n%s #%d: %.0f%% health, %.0f%% hunger.\nClick the warning in the menu to inspect. Right-click to feed.",
            summary,paused?@" (paused)":@"",species[f->kind],f->id,100*f->health,100*(1-f->fullness)];
    }else{
        status.button.toolTip=tank->alertVisitor()?@"Reef — Feed soon to deter wild predators":@"Reef menu • Right-click to feed anywhere";
    }
    status.button.accessibilityLabel=care.critical?@"Reef: fish in critical condition":level?@"Reef: fish need care":@"Reef aquarium";
}
-(NSMenu*)reefMenu{
    NSMenu *menu=[[NSMenu alloc]initWithTitle:@"Reef"];
    menu.autoenablesItems=NO;
    auto add=[&](NSString *title,SEL action){
        NSMenuItem *item=[menu addItemWithTitle:title action:action keyEquivalent:@""];
        item.target=self;
        return item;
    };
    BOOL ready=!paused&&!tank->fish.empty();
    NSMenuItem *feed=add(@"Feed anywhere",@selector(quickFeed:));
    feed.enabled=ready;
    if(shortcut){
        feed.keyEquivalent=@"f";
        feed.keyEquivalentModifierMask=NSEventModifierFlagControl|NSEventModifierFlagOption;
    }
    NSMenu *food=[[NSMenu alloc]initWithTitle:@"Food"];
    for(int i=0;i<3;i++){
        NSMenuItem *item=[food addItemWithTitle:[NSString stringWithUTF8String:foods[i]]
                                         action:@selector(selectFood:) keyEquivalent:@""];
        item.tag=i;item.target=self;
        item.state=i==tank->selected?NSControlStateValueOn:NSControlStateValueOff;
    }
    add([NSString stringWithFormat:@"Food · %s",foods[tank->selected]],nullptr).submenu=food;
    add(@"Drop one serving",@selector(serve:)).enabled=ready&&tank->food.size()<60;
    auto care=tank->careAlert();
    if(care.affected){
        NSString *warning=care.critical?[NSString stringWithFormat:@"🚨 %d fish in critical condition — inspect",care.critical]:
                                        [NSString stringWithFormat:@"⚠️ %d fish need care — inspect",care.affected];
        add(warning,@selector(inspectCare:));
    }
    if(tank->crowded()){
        NSString *warning=tank->populationNotice()?[NSString stringWithUTF8String:tank->populationNotice()]:
            @"Feed every 30 min to deter wild hunters";
        add(warning,nullptr).enabled=NO;
    }
    [menu addItem:NSMenuItem.separatorItem];
    add(@"Fish shop",@selector(openSection:)).tag=0;
    add(@"My fish",@selector(openSection:)).tag=1;
    add(@"Food details",@selector(openSection:)).tag=2;
    add(@"Nursery",@selector(openSection:)).tag=3;
    [menu addItem:NSMenuItem.separatorItem];
    add(@"Eco mode (20 fps)",@selector(toggleEco:)).state=eco?NSControlStateValueOn:NSControlStateValueOff;
    add(paused?@"Resume":@"Pause",@selector(pauseReef:));
    add(@"Quit Reef",@selector(terminate:)).target=NSApp;
    return menu;
}
-(void)openMenu:(id)sender{
    if(feedingMode){[self endFeeding];return;}
    if(NSApp.currentEvent.type==NSEventTypeRightMouseUp){[self quickFeed:nil];return;}
    NSStatusBarButton *button=status.button;
    NSRect rect=[button.window convertRectToScreen:[button convertRect:button.bounds toView:nil]];
    [[self reefMenu] popUpMenuPositioningItem:nil atLocation:NSMakePoint(NSMinX(rect),NSMinY(rect)-2) inView:nil];
}
-(void)applicationWillTerminate:(NSNotification*)notification{
    if(shortcut)UnregisterEventHotKey(shortcut);
    if(handler)RemoveEventHandler(handler);
    if(tank)tank->save();
}
-(void)visibilityChanged:(NSNotification*)note{
    checkAt=nextFrame=0;
    clockTimer.fireDate=[NSDate date];
}
-(void)sleepDisplay:(NSNotification*)note{
    [self endFeeding];
    asleep=YES;[self visibilityChanged:note];
}
-(void)wakeDisplay:(NSNotification*)note{
    asleep=NO;last=NSProcessInfo.processInfo.systemUptime;
    [self visibilityChanged:note];
}
-(void)tick:(NSTimer*)sender{
    double now=NSProcessInfo.processInfo.systemUptime;
    double dt=now-last;last=now;
    if(feedingMode&&(now>=feedDeadline||tank->fish.empty()))[self endFeeding];
    if(now>=checkAt){
        checkAt=now+.48;
        BOOL visible=!asleep && window.visible && !window.miniaturized &&
            (window.occlusionState&NSWindowOcclusionStateVisible);
        int rate=feedingMode?30:visible?(desktop?frameRate(desktopExposure()):30):0;
        if(eco&&!feedingMode)rate=std::min(rate,20);
        if(rate!=fps||!firstFrame){
            nextFrame=0;fps=rate;
            if(trace)fprintf(stderr,"Reef %.3f wallpaper %d fps\n",now,fps);
        }
    }
    BOOL shopping=!asleep && [catalog onScreen];
    int hz=std::max(paused?0:fps,shopping?15:2);
    double interval=1./hz;
    if(!sender||fabs(sender.timeInterval-interval)>.0001){
        [clockTimer invalidate];
        clockTimer=[NSTimer scheduledTimerWithTimeInterval:interval target:self selector:@selector(tick:) userInfo:nil repeats:YES];
        clockTimer.tolerance=hz==2?.04:.001;
    }
    if(shopping&&now>=nextCatalog){[catalog refresh];nextCatalog=now+.06;}
    if(!paused)tank->advance(dt);
    if(now>=nextCare){[self refreshCare];nextCare=now+.5;}
    if(paused)return;
    // Paint once on startup so the Dock never shows an uninitialised surface.
    if(firstFrame&&(!fps||now+.003<nextFrame))return;
    if(asleep)return;
    firstFrame=YES;nextFrame=now+1./std::max(1,fps);
    [view.openGLContext makeCurrentContext];
    auto size=view.bounds.size;
    renderer->draw(*tank,size.width,size.height);
    [view.openGLContext flushBuffer];
}
-(void)windowWillClose:(NSNotification*)notification{[NSApp terminate:nil];}
-(void)applicationDidFinishLaunching:(NSNotification*)notification{
    NSArray *args=NSProcessInfo.processInfo.arguments;
    NSUInteger index=[args indexOfObject:@"--snapshot"];
    BOOL snap=index!=NSNotFound && index+1<args.count;
    desktop=![args containsObject:@"--window"]&&!snap;
    NSString* path=[NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/Reef/growth"];
    eco=[args containsObject:@"--eco"]||[NSUserDefaults.standardUserDefaults boolForKey:@"ReefEco"];
    try{
        if(!snap)session.acquire(path.fileSystemRepresentation);
        tank=std::make_unique<Tank>(snap?"":path.fileSystemRepresentation);
    }catch(const std::exception &error){
        fprintf(stderr,"%s\n",error.what());
        if(NSBundle.mainBundle.bundleIdentifier){
            NSAlert *alert=[NSAlert new];
            alert.messageText=@"Reef couldn’t open your aquarium";
            alert.informativeText=[NSString stringWithUTF8String:error.what()];
            [alert runModal];
        }
        exit(1);
    }
    if(!snap && std::filesystem::exists(tank->file)){
        std::ifstream previous(tank->file);
        int legacy;
        if(previous>>legacy){
            std::filesystem::copy_file(tank->file,tank->file.string()+".v2.bak",
                                       std::filesystem::copy_options::skip_existing);
            tank->save();
        }
    }
    if(!snap&&[args containsObject:@"--add-orcas"])tank->adoptOrcas();
    NSRect rect=desktop?NSScreen.screens.firstObject.frame:NSMakeRect(0,0,1200,750);
    NSUInteger style=desktop?NSWindowStyleMaskBorderless:(NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable);
    if(desktop){
        NSPanel *wallpaper=[[NSPanel alloc] initWithContentRect:rect styleMask:style|NSWindowStyleMaskNonactivatingPanel backing:NSBackingStoreBuffered defer:NO];
        wallpaper.hidesOnDeactivate=NO;
        wallpaper.becomesKeyOnlyIfNeeded=YES;
        wallpaper.floatingPanel=NO;
        window=wallpaper;
    }else window=[[NSWindow alloc] initWithContentRect:rect styleMask:style backing:NSBackingStoreBuffered defer:NO];
    window.delegate=self;
    window.releasedWhenClosed=NO;
    window.title=@"Reef";
    if(desktop){
        window.level=CGWindowLevelForKey(kCGDesktopWindowLevelKey)+1;
        window.collectionBehavior=NSWindowCollectionBehaviorCanJoinAllSpaces|NSWindowCollectionBehaviorStationary|NSWindowCollectionBehaviorIgnoresCycle;
        window.ignoresMouseEvents=YES;
    }else [window center];
    NSOpenGLPixelFormatAttribute attrs[]={NSOpenGLPFAOpenGLProfile,NSOpenGLProfileVersion3_2Core,
        NSOpenGLPFADoubleBuffer,NSOpenGLPFAAccelerated,NSOpenGLPFADepthSize,24,NSOpenGLPFASampleBuffers,1,NSOpenGLPFASamples,2,0};
    NSOpenGLPixelFormat *fmt=[[NSOpenGLPixelFormat alloc]initWithAttributes:attrs];
    if(!fmt){
        attrs[6]=0;
        fmt=[[NSOpenGLPixelFormat alloc]initWithAttributes:attrs];
    }
    if(desktop){
        FeedingSurface *surface=[[FeedingSurface alloc]initWithFrame:window.contentView.bounds pixelFormat:fmt];
        __weak Reef *owner=self;
        surface.drop=^(NSPoint p){[owner dropAt:p];};
        surface.finish=^{[owner endFeeding];};
        view=surface;
    }else view=[[NSOpenGLView alloc]initWithFrame:window.contentView.bounds pixelFormat:fmt];
    view.wantsBestResolutionOpenGLSurface=NO;
    window.contentView=view;
    if(!view.openGLContext){fprintf(stderr,"No OpenGL context\n");exit(1);}
    if(desktop)[window orderFrontRegardless];else [window makeKeyAndOrderFront:nil];
    [view.openGLContext makeCurrentContext];
    [view.openGLContext update];
    renderer=std::make_unique<Renderer>();
    catalog=[[Catalog alloc]initWithTank:tank.get() format:fmt];
    if(snap){
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,300000000),dispatch_get_main_queue(),^{
        [self->view.openGLContext makeCurrentContext];
        [self->view.openGLContext update];
        if([args containsObject:@"--showcase"]){
            auto active=NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier;
            NSMenu *menu=[self reefMenu];
            if([menu itemAtIndex:0].action!=@selector(quickFeed:))exit(13);
            NSMenu *food=[menu itemAtIndex:1].submenu;
            [food performActionForItemAtIndex:0];
            if(tank->selected!=0||[[[self reefMenu] itemAtIndex:1].submenu itemAtIndex:0].state!=NSControlStateValueOn)exit(14);
            [menu performActionForItemAtIndex:2];
            if(tank->food.size()!=portions[0]||[catalog onScreen])exit(15);
            tank->food.clear();
            [food performActionForItemAtIndex:1];
            [menu performActionForItemAtIndex:[menu indexOfItemWithTitle:@"Pause"]];
            if(!paused||[[self reefMenu] itemAtIndex:0].enabled)exit(16);
            menu=[self reefMenu];
            [menu performActionForItemAtIndex:[menu indexOfItemWithTitle:@"Resume"]];
            if(paused)exit(17);
            menu=[self reefMenu];
            [menu performActionForItemAtIndex:0];
            [self dropAt:NSMakePoint(3,5)];
            [self dropAt:NSMakePoint(1195,747)];
            if(!feedingMode||tank->food.front().x>.06||tank->food.back().x<.94)exit(11);
            [status.button performClick:nil];
            if(feedingMode||tank->food.size()!=2*portions[tank->selected]||[catalog onScreen]||
               active!=NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier)exit(10);
            tank->food.clear();
            [menu performActionForItemAtIndex:[menu indexOfItemWithTitle:@"Food details"]];
            [catalog.feedButton performClick:nil];
            if(!feedingMode||[catalog onScreen])exit(12);
            [status.button performClick:nil];
            [menu performActionForItemAtIndex:[menu indexOfItemWithTitle:@"Fish shop"]];
            [catalog exercise];
            [view.openGLContext makeCurrentContext];

            if(tank->selected!=2||tank->fish.size()!=8||tank->coins!=16)exit(2);
            auto oldFish=tank->fish;
            for(auto &f:tank->fish){f.fullness=1;f.health=1;}
            [self refreshCare];
            if(!careBadge.hidden||[careBadge.layer animationForKey:@"criticalPulse"])exit(19);
            tank->fish.front().health=.2;[self refreshCare];
            if(careBadge.hidden||alertState!=2||![status.button.toolTip containsString:@"critical condition"])exit(20);
            if(!NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion&&![careBadge.layer animationForKey:@"criticalPulse"])exit(21);
            tank->fish.front().health=.5;[self refreshCare];
            if(careBadge.hidden||alertState!=1||[careBadge.layer animationForKey:@"criticalPulse"])exit(22);
            tank->fish=oldFish;[self refreshCare];
            tank->fish.back().x=.31f;
            tank->fish.back().y=.8f;
            tank->add(4,tank->next++).x=.74f;
            tank->fish.back().y=.34f;
            auto &grouper=tank->add(predator,tank->next++);
            grouper.x=.67f;grouper.y=.53f;grouper.heading=3.14f;grouper.goalX=.22f;
            grouper.goalY=.53f;grouper.meals=14;grouper.scale=grouper.length();grouper.fullness=1;
            auto &apex=tank->add(shark,tank->next++);
            apex.x=.53f;apex.y=.264f;apex.heading=0;apex.goalX=.92f;apex.goalY=.29f;apex.meals=25;apex.scale=apex.length();apex.fullness=1;
            auto &crawler=tank->add(octopus,tank->next++);
            crawler.x=.38; crawler.goalX=.61; crawler.fullness=1; crawler.meals=25; crawler.scale=crawler.length();
            auto &alpha=tank->add(orca,tank->next++);
            alpha.x=.26f;alpha.y=.60f;alpha.heading=0;alpha.goalX=.90f;
            alpha.goalY=.60f;alpha.meals=25;alpha.scale=alpha.length();alpha.fullness=1;
            // Exercise a crowded tank and visiting predators before the showcase.
            size_t count=tank->fish.size();
            while(tank->fish.size()<64)tank->add(int(tank->fish.size())%predator,int(tank->fish.size())+1);
            tank->unfed=Tank::visitAfter;
            tank->visit(.03f);
            if(!tank->visiting)exit(18);
            tank->visitor.x=.5;
            renderer->draw(*tank,1200,750);
            renderer->draw(*tank,1200,750);
            tank->visiting=false;
            tank->fish.resize(count);
            tank->feed(.53,.82);
            tank->eggs.push_back({1,.47f,.113f,120});
        }
        for(int i=0;i<36;i++)tank->update(1.f/60);
        renderer->draw(*tank,1200,750);
        renderer->capture([args[index+1] fileSystemRepresentation],1200,750);
        exit(glGetError()!=GL_NO_ERROR);
        });
    }
    status=[NSStatusBar.systemStatusBar statusItemWithLength:NSVariableStatusItemLength];
    status.button.title=@"🐠";
    status.button.toolTip=@"Reef menu • Right-click to feed anywhere";
    careBadge=[[CareBadge alloc]initWithFrame:NSMakeRect(27,5.5,11,11)];
    careBadge.wantsLayer=YES;careBadge.hidden=YES;
    careBadge.layer.cornerRadius=5.5;
    careBadge.layer.borderWidth=.6;careBadge.layer.borderColor=NSColor.whiteColor.CGColor;
    careBadge.layer.shadowRadius=3;careBadge.layer.shadowOffset=CGSizeZero;
    [status.button addSubview:careBadge];
    [status.button sendActionOn:NSEventMaskLeftMouseUp|NSEventMaskRightMouseUp];
    status.button.target=self;
    status.button.action=@selector(openMenu:);
    if(!snap){
        EventTypeSpec press={kEventClassKeyboard,kEventHotKeyPressed};
        if(InstallEventHandler(GetApplicationEventTarget(),hotKeyHandler,1,&press,(__bridge void*)self,&handler)==noErr){
            OSStatus result=RegisterEventHotKey(kVK_ANSI_F,controlKey|optionKey,feedKey,GetApplicationEventTarget(),0,&shortcut);
            if(result!=noErr){shortcut=nullptr;fprintf(stderr,"Reef shortcut unavailable (%d)\n",(int)result);}
        }
    }
    catalog.quickKey=shortcut!=nullptr;
    if([args containsObject:@"--shop"])[catalog showFish:0];
    if(desktop){
        monitor=[NSEvent addGlobalMonitorForEventsMatchingMask:NSEventMaskLeftMouseDown handler:^(NSEvent *e){
            if(self->feedingMode)return;
            NSPoint p=NSEvent.mouseLocation;
            NSRect frame=self->window.frame;
            if(!NSPointInRect(p,frame))return;
            float x=(p.x-frame.origin.x)/frame.size.width,y=(p.y-frame.origin.y)/frame.size.height;
            bool feeding=e.modifierFlags&NSEventModifierFlagOption;
            if(feeding&&self->paused)return;
            int fishID=feeding?0:self->tank->fishAt(x,y);
            if(!feeding&&!fishID)return;
            // Do not respond through an application window covering the fish.
            CGPoint point=CGPointMake(p.x,NSMaxY(frame)-p.y);
            NSArray *layers=CFBridgingRelease(CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly,kCGNullWindowID));
            for(NSDictionary *info in layers){
                if([info[(id)kCGWindowLayer] intValue]<0)continue;
                CGRect bounds;
                if(CGRectMakeWithDictionaryRepresentation((__bridge CFDictionaryRef)info[(id)kCGWindowBounds],&bounds)
                   && CGRectContainsPoint(bounds,point))return;
            }
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,80000000),dispatch_get_main_queue(),^{
                NSString *app=NSWorkspace.sharedWorkspace.frontmostApplication.bundleIdentifier;
                if(![app isEqualToString:@"com.apple.finder"])return;
                if(feeding)self->tank->feed(x,y);
                else if(self->tank->resident(fishID))[self->catalog showFish:fishID];
            });
        }];
    }else{
        monitor=[NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskLeftMouseDown|NSEventMaskRightMouseDown handler:^NSEvent*(NSEvent *e){
            if(e.type==NSEventTypeRightMouseDown){
                if(self->feedingMode){[self endFeeding];return nil;}
                return e;
            }
            if(self->feedingMode&&e.window==self->window){
                [self dropAt:e.locationInWindow];
                return nil;
            }
            if(e.window==self->window){
                NSPoint p=e.locationInWindow;NSSize s=self->view.bounds.size;
                if(p.y<s.height){
                    float x=p.x/s.width,y=p.y/s.height;
                    int fishID=self->tank->fishAt(x,y);
                    if(fishID&&!(e.modifierFlags&NSEventModifierFlagOption))[self->catalog showFish:fishID];
                    else if(!self->paused)self->tank->feed(x,y);
                }
            }
            return e;
        }];
    }
    if(!snap){
        trace=[args containsObject:@"--trace"];
        for(NSNotificationName name in @[NSWindowDidChangeOcclusionStateNotification,NSWindowDidMiniaturizeNotification,NSWindowDidDeminiaturizeNotification,NSWindowWillCloseNotification])
            [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(visibilityChanged:) name:name object:nil];
        NSNotificationCenter *workspace=NSWorkspace.sharedWorkspace.notificationCenter;
        [workspace addObserver:self selector:@selector(sleepDisplay:) name:NSWorkspaceScreensDidSleepNotification object:nil];
        [workspace addObserver:self selector:@selector(wakeDisplay:) name:NSWorkspaceScreensDidWakeNotification object:nil];
        [workspace addObserver:self selector:@selector(visibilityChanged:) name:NSWorkspaceActiveSpaceDidChangeNotification object:nil];
        last=NSProcessInfo.processInfo.systemUptime;
        [self tick:nil];
    }
}
-(void)applicationDidChangeScreenParameters:(NSNotification*)notification{
    [self endFeeding];
    [self visibilityChanged:notification];
    if(desktop)[window setFrame:NSScreen.screens.firstObject.frame display:YES];
}
@end
int main(int argc,char**argv){
    if(printInfo(argc,argv))return 0;
    @autoreleasepool{
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
        Reef* delegate=[Reef new];
        NSApp.delegate=delegate;
        [NSApp run];
        (void)delegate;
    }
}
