#pragma once
#include "SolarModel.h"

namespace solarbranch
{
// The paid order includes any additional cable extensions. A cutting
// schedule alone cannot tell the player how many connectors were bought.
inline int connectors(const solar::Order& paid)
{
    int total=0;
    for(int i=0;i<paid.size;++i)
        if(paid.rows[i].kind==solar::Supply::Connector)total+=paid.rows[i].amount;
    return total;
}

inline int routingModule(const solar::Game& g)
{
    if(g.linkView() && g.links<g.cfg.count && g.socketLead()>=0)
        return g.socketLead()+1;
    return std::min(g.cfg.count,g.index+1);
}

// Coordinates in the 1440 × 810 design space. Reserve the module
// numbers first, then move crowded branch labels to the nearest free row.
struct WireTags
{
    struct Point { float x,y; };
    Point taken[17]{}; // at most 12 panels, 1 station and 4 splitters
    int count=0;
    void add(float x,float y)
    {
        if(count<17)taken[count++]={x,y};
    }
    bool place(Point origin,Point& label)
    {
        if(origin.x<0 || origin.y<0 || origin.x>1440 || origin.y>810)return false;
        auto available=[&](Point p){
            if(p.x<446 || p.x>1416 || p.y<176 || p.y>786)return false;
            for(int i=0;i<count;++i)
                if(std::abs(p.x-taken[i].x)<39.f && std::abs(p.y-taken[i].y)<38.f)return false;
            add(p.x,p.y);
            label=p;
            return true;
        };
        if(available(origin))return true;
        for(float d:{40.f,56.f,72.f,88.f,104.f,120.f}){
            for(float side:{0.f,-40.f,40.f}){
                if(available({origin.x+side,origin.y-d}) ||
                   available({origin.x+side,origin.y+d}))return true;
            }
            if(available({origin.x-d,origin.y}) || available({origin.x+d,origin.y}))return true;
        }
        return false;
    }
};
}
