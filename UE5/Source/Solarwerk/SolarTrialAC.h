#pragma once
#include "SolarLayout.h"

// Presentation only. An AC trial keeps the installed microinverter(s)
// and their exact PV endpoints. It never writes an offset into the home.
namespace solar::trialac
{
inline bool connected(const Build& b)
{
    const auto* trial=b.labModel();
    return trial && trial->coupling==1 && b.microPV() && b.count>0;
}

inline bool clear(const Build& b,int offset)
{
    const auto origin=b.unitAt(0.,offset,0.);
    const auto forward=b.unitAt(1.,offset,0.)-origin;
    const auto up=b.unitAt(0.,offset,1.)-origin;
    auto local=[&](V world){
        const auto v=world-origin;
        return V{v.dot(forward),v.y,v.dot(up)};
    };
    // Include the feet, connector boots and the outermost AC cable bend.
    const V lo{-24.,-35.,-3.},hi{28.,33.,std::max(80.,b.labModel()->height+21.)};
    for(int i=0;i<b.count;++i){
        const auto wire=b.route(i);
        for(int p=1;p<wire.size;++p)
            if(acrack::crosses(local(wire.points[p-1]),local(wire.points[p]),lo,hi))return false;
    }
    return true;
}

inline int offset(const Build& b)
{
    if(!connected(b))return 0;
    const int inward=b.unitAnchor().v<0.?1:-1;
    const double other=b.dualHMS()?b.stationOffset(1):0.;
    int preview=0;
    for(int slot=1;slot<=acrack::slots;++slot)for(int side:{inward,-inward}){
        const int distance=side*slot*acrack::pitch;
        if(std::abs(distance-other)<98. || !clear(b,distance))continue;
        if(b.stationFits(distance))return distance;
        // The isolated trial stand can extend beyond a constrained home.
        // Preserve the actual DC graph even when no purchasable slot fits.
        if(!preview)preview=distance;
    }
    return preview?preview:(other>0.?-1:1)*acrack::pitch;
}
}
