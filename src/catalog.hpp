#pragma once
#import <Cocoa/Cocoa.h>
#include "render.hpp"
#include <memory>

static NSString* ageText(double seconds){
    int s=(int)seconds;
    if(s<60)return [NSString stringWithFormat:@"%ds",s];
    if(s<3600)return [NSString stringWithFormat:@"%dm %ds",s/60,s%60];
    return [NSString stringWithFormat:@"%dh %dm",s/3600,s/60%60];
}

@interface Catalog : NSObject<NSTableViewDelegate,NSTableViewDataSource>
-(instancetype)initWithTank:(Tank*)source format:(NSOpenGLPixelFormat*)format;
-(void)showFish:(int)identifier;
-(void)showSection:(NSInteger)section;
-(void)refresh;
@property(nonatomic,readonly) NSButton *feedButton;
-(void)dismiss;
@property(nonatomic) BOOL paused;
@property(nonatomic) BOOL quickKey;
-(BOOL)onScreen;
-(void)exercise;
@end

@implementation Catalog {
    Tank *tank;
    NSWindow *panel;
    NSOpenGLView *preview;
    std::unique_ptr<Renderer> painter;
    NSSegmentedControl *tabs;
    NSTableView *list;
    NSTextField *news,*balance,*title,*subtitle,*message;
    NSArray<NSTextField*> *keys,*values;
    NSButton *buy,*pauseButton;
    int selectedID,choice,nursery,eggCount,foodChoice;
    double fedUntil;
    BOOL changing;
    std::vector<int> ids;
    double start,lastPaint;
}
-(NSTextField*)label:(NSRect)frame size:(int)size bold:(BOOL)bold{
    NSTextField *l=[NSTextField labelWithString:@""];
    l.frame=frame;
    l.font=[NSFont systemFontOfSize:size weight:bold?NSFontWeightSemibold:NSFontWeightRegular];
    l.textColor=bold?NSColor.labelColor:NSColor.secondaryLabelColor;
    [panel.contentView addSubview:l];
    return l;
}
-(instancetype)initWithTank:(Tank*)source format:(NSOpenGLPixelFormat*)format{
    if(!(self=[super init]))return nil;
    tank=source;
    panel=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,696,512)
        styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable
        backing:NSBackingStoreBuffered defer:NO];
    panel.releasedWhenClosed=NO;
    panel.title=@"Reef";
    panel.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
    panel.backgroundColor=[NSColor colorWithSRGBRed:.045 green:.095 blue:.13 alpha:1];
    [panel center];
    tabs=[NSSegmentedControl segmentedControlWithLabels:@[@"Fish shop",@"My fish",@"Food",@"Nursery"]
        trackingMode:NSSegmentSwitchTrackingSelectOne target:self action:@selector(changeMode:)];
    tabs.frame=NSMakeRect(16,404,356,32);
    tabs.selectedSegment=0;
    [panel.contentView addSubview:tabs];
    balance=[self label:NSMakeRect(378,409,296,23) size:14 bold:YES];
    balance.alignment=NSTextAlignmentRight;
    balance.textColor=[NSColor colorWithSRGBRed:.49 green:.91 blue:.83 alpha:1];
    NSScrollView *scroll=[[NSScrollView alloc] initWithFrame:NSMakeRect(16,20,217,369)];
    scroll.hasVerticalScroller=YES;scroll.drawsBackground=NO;
    list=[[NSTableView alloc]initWithFrame:scroll.bounds];
    list.headerView=nil;list.rowHeight=42;list.backgroundColor=NSColor.clearColor;
    list.style=NSTableViewStyleSourceList;
    NSTableColumn *column=[[NSTableColumn alloc]initWithIdentifier:@"species"];
    column.width=195;
    [list addTableColumn:column];
    list.delegate=self;list.dataSource=self;
    scroll.documentView=list;[panel.contentView addSubview:scroll];
    preview=[[NSOpenGLView alloc]initWithFrame:NSMakeRect(250,201,424,188) pixelFormat:format];
    preview.wantsBestResolutionOpenGLSurface=YES;
    [panel.contentView addSubview:preview];
    title=[self label:NSMakeRect(250,156,424,32) size:23 bold:YES];
    subtitle=[self label:NSMakeRect(251,132,425,22) size:13 bold:NO];
    NSMutableArray *k=[NSMutableArray array],*v=[NSMutableArray array];
    for(int i=0;i<3;i++){
        [k addObject:[self label:NSMakeRect(251+145*i,100,132,19) size:12 bold:NO]];
        [v addObject:[self label:NSMakeRect(251+145*i,73,132,26) size:17 bold:YES]];
    }
    keys=k;values=v;
    message=[self label:NSMakeRect(251,25,244,24) size:13 bold:NO];
    buy=[NSButton buttonWithTitle:@"Buy fish" target:self action:@selector(purchase:)];
    buy.bezelStyle=NSBezelStyleRounded;
    buy.controlSize=NSControlSizeLarge;
    buy.frame=NSMakeRect(493,17,185,40);
    [panel.contentView addSubview:buy];
    for(NSView *item in panel.contentView.subviews){
        NSPoint origin=item.frame.origin;origin.y+=54;
        [item setFrameOrigin:origin];
    }
    NSBox *line=[[NSBox alloc]initWithFrame:NSMakeRect(18,56,660,1)];
    line.boxType=NSBoxSeparator;[panel.contentView addSubview:line];
    news=[self label:NSMakeRect(20,16,300,23) size:13 bold:NO];
    news.lineBreakMode=NSLineBreakByTruncatingTail;
    _feedButton=[NSButton buttonWithTitle:@"Feed anywhere" target:NSApp.delegate action:@selector(quickFeed:)];
    _feedButton.bezelColor=[NSColor colorWithSRGBRed:.04 green:.42 blue:.43 alpha:1];
    _feedButton.toolTip=@"Show the tank and click to drop food. Right-click to finish.";
    _feedButton.frame=NSMakeRect(325,12,137,32);
    [panel.contentView addSubview:_feedButton];
    pauseButton=[NSButton buttonWithTitle:@"Pause" target:NSApp.delegate action:@selector(pauseReef:)];
    pauseButton.frame=NSMakeRect(467,12,100,32);
    pauseButton.keyEquivalent=@"p";
    [panel.contentView addSubview:pauseButton];
    NSButton *quit=[NSButton buttonWithTitle:@"Quit Reef" target:NSApp action:@selector(terminate:)];
    quit.frame=NSMakeRect(572,12,106,32);quit.keyEquivalent=@"q";
    [panel.contentView addSubview:quit];
    start=NSProcessInfo.processInfo.systemUptime;
    return self;
}
-(NSInteger)numberOfRowsInTableView:(NSTableView*)table{
    switch(tabs.selectedSegment){
        case 1:return ids.size();
        case 2:return 3;
        case 3:return varieties+eggCount;
        default:return varieties;
    }
}
-(NSView*)tableView:(NSTableView*)table viewForTableColumn:(NSTableColumn*)column row:(NSInteger)row{
    bool mine=tabs.selectedSegment==1;
    auto f=mine?tank->resident(ids.at(row)):nullptr;
    bool pantry=tabs.selectedSegment==2, hatch=tabs.selectedSegment==3;
    int kind=f?f->kind:(mine?0:(int)row);
    bool egg=hatch&&row<eggCount;
    if(hatch)kind=egg?(row<(int)tank->eggs.size()?tank->eggs[row].kind:0):int(row)-eggCount;
    NSView *cell=[[NSTableCellView alloc]initWithFrame:NSMakeRect(0,0,190,45)];
    NSTextField *name=[NSTextField labelWithString:f?[NSString stringWithFormat:@"%s  #%d",species[kind],f->id]:
        [NSString stringWithUTF8String:species[kind]]];
    name.frame=NSMakeRect(9,22,179,18);name.font=[NSFont systemFontOfSize:14 weight:NSFontWeightMedium];
    [cell addSubview:name];
    NSString *detail=f?[NSString stringWithFormat:@"Likes %s",foods[favorite(kind)]]:[NSString stringWithFormat:@"%d coins  ·  up to %g cm",prices[kind],adultCm[kind]];
    if(pantry){
        name.stringValue=[NSString stringWithUTF8String:foods[row]];
        detail=(@[@"Slow drift",@"Fast sinking",@"Live prey"])[row];
    }
    if(hatch){
        if(egg)name.stringValue=[NSString stringWithFormat:@"%s egg",species[kind]];
        detail=egg?@"Incubating":@"Breeding & fry";
    }
    NSTextField *sub=[NSTextField labelWithString:detail];
    sub.frame=NSMakeRect(9,4,179,16);sub.textColor=NSColor.secondaryLabelColor;
    sub.font=[NSFont systemFontOfSize:12];[cell addSubview:sub];
    return cell;
}
-(void)tableViewSelectionDidChange:(NSNotification*)note{
    if(changing||list.selectedRow<0)return;
    int row=(int)list.selectedRow;
    switch(tabs.selectedSegment){
        case 1:selectedID=ids.at(row);break;
        case 2:tank->selected=row;tank->save();foodChoice=row;fedUntil=0;break;
        case 3:nursery=row;break;
        default:choice=row;
    }
    message.stringValue=@"";
    [self refresh];
}
-(void)reload{
    changing=YES;
    ids.clear();for(auto &f:tank->fish)ids.push_back(f.id);
    eggCount=(int)tank->eggs.size();foodChoice=tank->selected;
    nursery=std::min(nursery,varieties+eggCount-1);
    int row=tabs.selectedSegment==3?nursery:tabs.selectedSegment==2?foodChoice:choice;
    if(tabs.selectedSegment==1){
        auto it=std::find(ids.begin(),ids.end(),selectedID);
        row=it==ids.end()?0:(int)(it-ids.begin());
        selectedID=ids.empty()?0:ids[row];
    }
    [list reloadData];
    if(row<[self numberOfRowsInTableView:list]){
        [list selectRowIndexes:[NSIndexSet indexSetWithIndex:row] byExtendingSelection:NO];
        [list scrollRowToVisible:row];
    }
    changing=NO;
}
-(void)changeMode:(id)sender{
    message.stringValue=@"";
    [self reload];[self refresh];
}
-(void)showFish:(int)identifier{
    selectedID=identifier;
    [self showSection:identifier?1:0];
}
-(void)showSection:(NSInteger)section{
    tabs.selectedSegment=section;
    [self changeMode:nil];
    [NSApp activateIgnoringOtherApps:YES];
    [panel deminiaturize:nil];
    [panel makeKeyAndOrderFront:nil];
    [self refresh];
}
-(void)purchase:(id)sender{
    if(tabs.selectedSegment==1){
        const Fish *fish=tank->resident(selectedID);
        if(!fish)return;
        int identifier=fish->id,quote=fish->resale();
        NSAlert *confirm=[NSAlert new];
        confirm.messageText=[NSString stringWithFormat:@"Sell %s #%d for %d coins?",species[fish->kind],identifier,quote];
        confirm.informativeText=@"This fish will leave your reef permanently. Existing eggs stay in the nursery.";
        [confirm addButtonWithTitle:@"Cancel"];
        [confirm addButtonWithTitle:@"Sell fish"];
        [confirm beginSheetModalForWindow:panel completionHandler:^(NSModalResponse result){
            if(result!=NSAlertSecondButtonReturn)return;
            if(!self->tank->sell(identifier,quote))NSBeep();
            [self reload];[self refresh];
        }];
        return;
    }
    if(tabs.selectedSegment==2){
        if(!_paused&&tank->food.size()<60){
            tank->feed(tank->random(.25,.75),.89);
            fedUntil=NSProcessInfo.processInfo.systemUptime+2;
        }
        [self refresh];return;
    }
    if(tabs.selectedSegment)return;
    if(tank->buy(choice)){
        message.stringValue=[NSString stringWithFormat:@"%s #%d added",species[choice],tank->fish.back().id];
    }
    [self refresh];
}
-(void)dismiss{[panel orderOut:nil];}
-(BOOL)onScreen{
    return panel.visible&&!panel.miniaturized&&(panel.occlusionState&NSWindowOcclusionStateVisible);
}
-(void)setPaused:(BOOL)value{
    _paused=value;
    pauseButton.title=value?@"Resume":@"Pause";
}
-(void)refresh{
    if(!panel.visible||panel.miniaturized)return;
    bool mine=tabs.selectedSegment==1;
    bool pantry=tabs.selectedSegment==2, hatch=tabs.selectedSegment==3;
    if(eggCount!=(int)tank->eggs.size()||foodChoice!=tank->selected||ids.size()!=tank->fish.size() || (!ids.empty()&&ids.back()!=tank->fish.back().id))[self reload];
    auto f=mine?tank->resident(selectedID):nullptr;
    const char *notice=tank->populationNotice();
    news.stringValue=_paused?@"Aquarium paused":[NSString stringWithUTF8String:notice?notice:tank->news.c_str()];
    news.textColor=notice&&!_paused?NSColor.systemOrangeColor:NSColor.secondaryLabelColor;
    news.toolTip=news.stringValue;
    _feedButton.enabled=!_paused&&!tank->fish.empty();
    balance.stringValue=[NSString stringWithFormat:@"%zu fish   •   %zu eggs   •   %d coins",tank->fish.size(),tank->eggs.size(),tank->coins];
    buy.hidden=(mine&&!f)||hatch;
    preview.hidden=mine&&!f;
    if(mine&&!f){
        title.stringValue=eggCount?@"Waiting for hatchlings":@"Your reef is empty";
        subtitle.stringValue=eggCount?@"Check the Nursery for hatch times.":@"Open Fish shop to add a clownfish for 12 coins.";
        for(NSTextField *l in keys)l.stringValue=@"";
        for(NSTextField *l in values)l.stringValue=@"";
        message.stringValue=@"";
        return;
    }
    int kind=f?f->kind:choice;
    title.stringValue=f?[NSString stringWithFormat:@"%s  #%d",species[kind],f->id]:[NSString stringWithUTF8String:species[kind]];
    NSArray *labels,*data;
    bool egg=hatch&&nursery<eggCount;
    if(pantry){
        kind=foodChoice;
        int fans=0,hungry=0;
        for(auto &r:tank->fish){fans+=favorite(r.kind)==kind;hungry+=r.fullness<.94;}
        title.stringValue=[NSString stringWithUTF8String:foods[kind]];
        subtitle.stringValue=(@[@"Light flakes drift slowly across the water.",@"Dense pellets sink quickly to deeper swimmers.",@"Small shrimp dart and tumble in the current."])[kind];
        labels=@[@"Serving size",@"Prefer this food",@"Have appetite"];
        data=@[[NSString stringWithFormat:@"%d pieces",portions[kind]],[NSString stringWithFormat:@"%d fish",fans],[NSString stringWithFormat:@"%d fish",hungry]];
        message.frame=NSMakeRect(251,79,244,24);
        message.stringValue=_paused?@"Resume Reef to feed.":fedUntil>NSProcessInfo.processInfo.systemUptime?@"Serving dropped into the reef.":(_quickKey?@"Feed anywhere   ⌃⌥F":@"Click Feed anywhere below.");
        buy.enabled=!_paused&&!tank->fish.empty()&&tank->food.size()<60;
        buy.title=@"Feed tank";
    }else if(hatch){
        kind=egg?tank->eggs[nursery].kind:nursery-eggCount;
        int ready=0,fry=0,total=0;
        for(auto &r:tank->fish)if(r.kind==kind){total++;ready+=r.ready();fry+=r.fry;}
        title.stringValue=[NSString stringWithFormat:egg?@"%s egg":@"%s",species[kind]];
        subtitle.stringValue=egg?@"A new fry will emerge after two active minutes.":@"Pairs need 5 bites each, 65% fullness and over 80% health.";
        labels=@[egg?@"Hatches in":@"Residents",@"Ready to breed",@"Fry"];
        data=@[egg?ageText(ceil(tank->eggs[nursery].remaining)):[NSString stringWithFormat:@"%d",total],
            [NSString stringWithFormat:@"%d",ready],[NSString stringWithFormat:@"%d",fry]];
        message.frame=NSMakeRect(251,79,420,24);
        message.stringValue=[NSString stringWithFormat:@"Whole reef    •    %d eggs    •    %d hatched    •    %d died",eggCount,tank->births,tank->deaths];
    }else if(f){
        NSString *stage=f->fry?@"Fry":f->meals<5?@"Young":@"Adult";
        subtitle.stringValue=[NSString stringWithFormat:@"%@   •   %.1f cm   •   %d bites   •   Prefers %s",stage,f->lengthCm(),f->meals,foods[favorite(kind)]];
        labels=@[@"Active age",@"Hunger",@"Health"];
        data=@[ageText(f->age),[NSString stringWithFormat:@"%.0f%%",100*(1-f->fullness)],[NSString stringWithFormat:@"%.0f%%",100*f->health]];
        buy.title=[NSString stringWithFormat:@"Sell for %d coins…",f->resale()];
        buy.enabled=YES;
        message.frame=NSMakeRect(251,79,244,24);
        message.stringValue=f->needsFeeding()?@"Hungry predator • Feed now":f->ready()?@"Ready to breed":f->breed>0?[NSString stringWithFormat:@"Breeding rest   ·   %@",ageText(f->breed)]:f->fullness<.15?@"Needs food":@"Growing in the reef";
        if(f->huntGrace>0&&f->fullness<=.5)message.stringValue=[NSString stringWithFormat:@"Feed within %@",ageText(ceil(f->huntGrace))];
        if(kind==shark&&std::any_of(f->wounds.begin(),f->wounds.end(),[](const BiteMark &w){return w.radius>0;}))
            message.stringValue=@"Orca bite wounds • Feed to recover";
        if(auto state=f->escapeStatus())message.stringValue=[NSString stringWithUTF8String:state];
        if(kind==octopus&&!f->needsFeeding())message.stringValue=f->cover>.55f?@"Sheltering in coral":@"Exploring the seabed";
    }else{
        message.frame=NSMakeRect(251,79,244,24);
        int owned=0;for(auto &r:tank->fish)if(r.kind==kind)owned++;
        subtitle.stringValue=(@[@"White bands and a rounded orange tail",@"Deep blue markings and a forked yellow tail",@"A golden body with dark vertical bands",@"Violet scales fading into a yellow tail",@"A long snout and narrow copper bands",@"Predator • Hunts smaller fish at 50% hunger",@"Apex predator • Groupers first, other fish at 65% hunger",@"Coral dweller • Groupers first, other fish at 65% hunger",@"Alpha of the reef • Hunts sharks with repeated bites"])[kind];
        labels=@[@"Favorite food",@"In your reef",@"Price"];
        data=@[[NSString stringWithUTF8String:foods[favorite(kind)]],[NSString stringWithFormat:@"%d",owned],[NSString stringWithFormat:@"%d coins",prices[kind]]];
        buy.enabled=tank->coins>=prices[kind];
        buy.title=!buy.enabled?@"Not enough coins":[NSString stringWithFormat:@"Buy for %d coins",prices[kind]];
        if(kind>=predator && buy.enabled)buy.title=[NSString stringWithFormat:@"Buy predator · %d coins",prices[kind]];
        if(kind>=predator && !message.stringValue.length)message.stringValue=@"Feed before hunger reaches 50%.";
        if(!message.stringValue.length)message.stringValue=@"Earn coins by feeding fish.";
    }
    for(int i=0;i<3;i++){keys[i].stringValue=labels[i];values[i].stringValue=data[i];}
    for(NSTextField *value in values)value.textColor=NSColor.labelColor;
    if(f){
        if(f->needsFeeding()||f->fullness<.15)values[1].textColor=NSColor.systemOrangeColor;
        values[2].textColor=f->health<.35?NSColor.systemRedColor:
                            f->health<.75?NSColor.systemOrangeColor:balance.textColor;
    }
    double now=NSProcessInfo.processInfo.systemUptime;
    if(![self onScreen]||now-lastPaint<.061)return;
    lastPaint=now;
    [preview.openGLContext makeCurrentContext];
    if(!painter)painter=std::make_unique<Renderer>();
    NSSize size=[preview convertRectToBacking:preview.bounds].size;
    if(pantry)painter->serving(kind,now-start,size.width,size.height);
    else painter->portrait(kind,f,now-start,size.width,size.height,egg);
    [preview.openGLContext flushBuffer];
}
-(void)exercise{
    if(!panel.visible)exit(8);
    [list selectRowIndexes:[NSIndexSet indexSetWithIndex:octopus] byExtendingSelection:NO];
    if(![title.stringValue isEqualToString:@"Octopus"])exit(9);
    [list selectRowIndexes:[NSIndexSet indexSetWithIndex:3] byExtendingSelection:NO];
    [buy performClick:nil];
    [self showFish:tank->fish.back().id];
    if(selectedID!=8||buy.hidden||![[title stringValue] containsString:@"Royal gramma"])exit(3);
    tabs.selectedSegment=2;[self changeMode:nil];
    [list selectRowIndexes:[NSIndexSet indexSetWithIndex:0] byExtendingSelection:NO];
    [buy performClick:nil];
    if(tank->food.size()!=8||tank->selected!=0)exit(4);
    tank->food.clear();
    [list selectRowIndexes:[NSIndexSet indexSetWithIndex:2] byExtendingSelection:NO];
    [pauseButton performClick:nil];
    if(!_paused||buy.enabled)exit(6);
    [pauseButton performClick:nil];
    if(_paused||!buy.enabled)exit(7);
    tank->eggs.push_back({2,.4,.11,90});
    tabs.selectedSegment=3;[self changeMode:nil];
    if(![title.stringValue containsString:@"Butterflyfish egg"]||!buy.hidden)exit(5);
    tank->eggs.clear();
    [panel orderOut:nil];
}
@end
