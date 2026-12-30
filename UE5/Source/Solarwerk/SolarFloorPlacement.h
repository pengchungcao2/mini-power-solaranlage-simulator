#pragma once

#include "SolarLife.h"

namespace solarhome
{
// The 3D ray and both drawings resolve to the same floor centimetres.
// Only an original device can snap into its reserved built-in niche.
inline void pointAtFloor(const solar::Build& b,solar::Life::Interior& room,double u,double v)
{
    auto& d=room.preview;
    d.x=std::round(u/5.)*5.;
    d.y=std::round(v/5.)*5.;
    if(!b.design.custom && room.slot==d.kind && d.kind<solar::roomDefaults && d.floor==solar::livingFloor(b) &&
       std::abs(u-d.model().x)<d.model().depth*.5 && std::abs(v-d.model().y)<d.model().width*.5)
    {
        d.x=d.model().x;
        d.y=d.model().y;
        d.turn=0;
    }
}
}
