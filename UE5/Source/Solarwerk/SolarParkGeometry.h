#pragma once

#include "SolarModel.h"

// World centimetres shared by the park renderer and the three operating views.
// The service road is at X=-1230. Leave the pad around the origin free for the
// four modules and their delivery, installation and commissioning sequences.
namespace solar::parkart
{
constexpr int groupLimit=36, cabinetLimit=24, containerLimit=12;
constexpr int rows=6, tables=5, columns=10, tiers=2;
static_assert(rows*tables*columns*tiers==Farm::panelsPerGroup);
constexpr double plotX=5400., plotY=6700., rowStep=800., firstX=1860., serviceX=-390.;

// Add an outer L at each perfect square. Existing plots do not jump when the
// next plot is bought. Alternate the two sides of the entrance avenue.
inline V field(int i)
{
    const int ring=int(std::sqrt(double(i))), offset=i-ring*ring;
    const int a=std::min(offset,ring), b=std::min(2*ring-offset,ring);
    const int lane=b%2 ? (b+1)/2 : -b/2;
    return {firstX+plotX*a,plotY*lane,0.};
}

inline V inverter(int i)
{
    if(!i) return {serviceX,966.,0.};
    const auto f=field(i);
    return {f.x-310.,f.y+2710.,0.};
}
inline V cabinet(int i)
{
    return {serviceX+480.*(i%4),i<4?1175.:-1020.-186.*(i/4-1),0.};
}
inline V container(int i)
{
    return {serviceX+480.*(i%4),1730.+1160.*(i/4),0.};
}

struct Plan
{
    V center,array,equipment;
    double spanX,spanY;
    int groups,cabinets,containers;
    bool cropped;
};

inline Plan plan(const Game& g)
{
    const auto& f=g.farm;
    Plan p{};
    p.groups=std::clamp(f.groups,1,groupLimit);
    p.cabinets=std::clamp(f.cabinets,0,cabinetLimit);
    p.containers=std::clamp(f.containers,0,containerLimit);
    p.cropped=p.groups!=f.groups || p.cabinets!=f.cabinets || p.containers!=f.containers;
    double xMax=firstX,yMin=0.,yMax=0.;
    for(int i=1;i<p.groups;++i)
    {
        const auto origin=field(i);
        xMax=std::max(xMax,origin.x);
        yMin=std::min(yMin,origin.y);
        yMax=std::max(yMax,origin.y);
    }
    constexpr double left=-900.;
    xMax+=rowStep*(rows-1)+870.;
    yMin-=plotY*.5;
    yMax+=plotY*.5;
    if(p.containers) yMax=std::max(yMax,container(p.containers-1).y+855.);
    p.center={(left+xMax)*.5,(yMin+yMax)*.5,118.};
    p.spanX=xMax-left;
    p.spanY=yMax-yMin;
    p.array={firstX,0.,78.+(g.cfg.length()+1.)*std::sin(g.cfg.tilt()*rad)};
    p.equipment={serviceX-65.,p.containers?1570.:1075.,p.containers?146.:116.};
    return p;
}
}
