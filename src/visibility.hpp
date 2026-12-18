#pragma once
#include <algorithm>
#include <vector>

// Subtract opaque rectangles from the usable desktop. The remaining pieces
// never overlap, so a stack of windows cannot double-count covered pixels.
struct Region {
    double x,y,w,h;
};
inline double exposed(Region screen,const std::vector<Region>& blockers){
    if(screen.w<=0||screen.h<=0)return 1;
    std::vector<Region> pieces{screen},next;
    for(auto b:blockers){
        next.clear();
        for(auto p:pieces){
            double l=std::max(p.x,b.x),r=std::min(p.x+p.w,b.x+b.w);
            double t=std::max(p.y,b.y),bottom=std::min(p.y+p.h,b.y+b.h);
            if(l>=r||t>=bottom){next.push_back(p);continue;}
            if(t>p.y)next.push_back({p.x,p.y,p.w,t-p.y});
            if(bottom<p.y+p.h)next.push_back({p.x,bottom,p.w,p.y+p.h-bottom});
            if(l>p.x)next.push_back({p.x,t,l-p.x,bottom-t});
            if(r<p.x+p.w)next.push_back({r,t,p.x+p.w-r,bottom-t});
        }
        pieces.swap(next);
        if(pieces.empty())return 0;
    }
    double pixels=0;
    for(auto p:pieces)pixels+=p.w*p.h;
    return pixels/(screen.w*screen.h);
}
inline int frameRate(double fraction){
    return fraction<.005?0:fraction<.15?8:fraction<.4?15:30;
}
