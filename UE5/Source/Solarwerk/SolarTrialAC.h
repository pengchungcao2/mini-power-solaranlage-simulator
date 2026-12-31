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

inline int streamGroup(const LabModel& model)
{
    const std::string_view key=model.key;
    return key=="streamac5000x2"?6:key=="streamac5000x3"?7:-1;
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
    const auto& model=*b.labModel();
    const int group=streamGroup(model);
    const bool twin=b.pack==msa2Peer && b.packs==1;
    const double half=model.width*.5+7.+(twin?29.:0.);
    const int layers=twin?0:group<0?b.packs:streamPacksAt(group,b.packs,0);
    const double top=(group<0?model.height:85.585)+layers*packPitch(b.pack)+21.;
    const V lo{-24.,-std::max(35.,half),-3.},hi{28.,std::max(33.,half),std::max(80.,top)};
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
    const double half=b.labModel()->width*.5+7.+(b.pack==msa2Peer && b.packs==1?29.:0.);
    const double separation=std::max(98.,half+39.);
    const int edge=std::max(0,int(std::ceil(half-32.)));
    int preview=0;
    for(int slot=1;slot<=acrack::slots;++slot)for(int side:{inward,-inward}){
        const int distance=side*slot*acrack::pitch;
        if(std::abs(distance)<separation || std::abs(distance-other)<separation || !clear(b,distance))continue;
        if(b.stationFits(distance) && (!edge || (b.stationFits(distance-edge) && b.stationFits(distance+edge))))return distance;
        // The isolated trial stand can extend beyond a constrained home.
        // Preserve the actual DC graph even when no purchasable slot fits.
        if(!preview)preview=distance;
    }
    return preview?preview:(other>0.?-1:1)*acrack::pitch*(separation>acrack::pitch?2:1);
}
}
