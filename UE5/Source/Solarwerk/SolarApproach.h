#pragma once
#include "SolarModel.h"
#include <vector>

namespace solar
{
// The straight approach may stop at a panel corner with the clamp on the
// far side. Look for a short path on the same roof, testing each 6 cm step
// with the regular collision rules. Never move or operate a tool on failure.
inline bool approachRoofClamp(Game& game)
{
    if(game.stage!=Stage::Work || game.step!=Step::Clamp || game.editing ||
       game.detail || game.phone || !game.cfg.roof() || game.distance()<=game.range()) return false;
    constexpr int radius=60, width=2*radius+1, start=radius*width+radius;
    const auto origin=game.feet, aim=game.target();
    const auto& build=game.cfg;
    auto position=[&](int i)
    {
        const double x=origin.x+6.*(i%width-radius);
        return V{x,origin.y+6.*(i/width-radius),build.deck(x)};
    };
    std::vector<int> parent(width*width,-1), queue{start};
    parent[start]=start;
    for(size_t head=0;head<queue.size();++head)
    {
        const int from=queue[head];
        for(int i:{from-width,from+width,from-1,from+1})
        {
            if(i<0 || i>=width*width || parent[i]!=-1 || std::abs(i%width-from%width)>1) continue;
            parent[i]=from;
            const auto at=position(i);
            if(!build.canWalk(at.x,at.y,true,true)) continue;
            if((aim-(at+V{0.,0.,163.})).size()>game.range()-.5) { queue.push_back(i); continue; }
            std::vector<int> path;
            for(int j=i;j!=start;j=parent[j]) path.push_back(j);
            for(auto p=path.rbegin();p!=path.rend();++p) game.walk(position(*p)-game.feet);
            if(game.distance()<=game.range()) return true;
            game.feet=origin;
            return false;
        }
    }
    return false;
}
}
