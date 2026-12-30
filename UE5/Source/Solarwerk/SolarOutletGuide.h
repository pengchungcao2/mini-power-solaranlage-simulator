#pragma once

#include "SolarHouseControls.h"
#include <algorithm>
#include <cmath>

namespace solar::houseui
{
// These are HUD coordinates, shared by mouse hits and the drawing pass.
// Keep the tag clear of the editing tools, the AC summary and the number
// on each module. If the socket is outside the view, point to it at the
// edge instead of inventing a substitute position on the visible wall.
struct OutletPin
{
    Button tag{};
    float x=0.f,y=0.f;
    bool edge=false;
    bool hit(float u,float v) const { return tag.w>0 && tag.hit(u,v); }
    template<class Occupied>
    static OutletPin place(float u,float v,Occupied occupied)
    {
        if(!std::isfinite(u) || !std::isfinite(v)) return {};
        const float tx=std::clamp(u,436.f,1412.f),ty=std::clamp(v,174.f,750.f);
        const bool clipped=tx!=u || ty!=v;
        const float dx=u-tx,dy=v-ty;
        const float norm=std::max(.01f,std::hypot(dx,dy));
        constexpr float moves[][2]={{0,-51},{0,51},{77,0},{-77,0},{77,-51},{-77,-51},{77,51},{-77,51}};
        for(int k=0;k<9;++k)
        {
            if(!k && !clipped) continue;
            const float cx=std::clamp(tx+(k?moves[k-1][0]:-64.f*dx/norm),466.f,1378.f);
            const float cy=std::clamp(ty+(k?moves[k-1][1]:-51.f*dy/norm),184.f,740.f);
            if(std::abs(cx-tx)<46.f && std::abs(cy-ty)<30.f) continue;
            const Button area{cx-34.f,cy-17.f,68.f,34.f};
            if(occupied(area)) continue;
            return {area,tx,ty,clipped};
        }
        // The fixed AC button still opens the plan if no label fits.
        return {};
    }
};
}
