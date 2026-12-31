#pragma once
#include "SolarEnergy.h"

// Read the same calibrated floor as dispatch. The policy target overlaps
// the hardware floor. A manually chosen reserve is a separate preset.
namespace solar::reserveui
{
struct Limits
{
    double automatic=0.,custom=0.,backup=0.;
    double effective(bool manual) const { return manual?custom:automatic; }
    int percent(bool manual=false) const { return int(std::lround(100.*effective(manual))); }
};
inline Limits limits(const energy::ArraySpec& s,int preset)
{
    Limits result;
    const double total=s.totalWh();
    if(total<=0.) return result;
    auto add=[&](double wh,const storagecycle::Profile& p,double leg)
    {
        if(wh<=0.) return;
        const double floor=storagecycle::dispatch(p,20.,leg,0.,0.,0.,0.).floor;
        result.automatic+=wh/total*std::max(floor,p.reserveShare);
        result.custom+=wh/total*std::max(floor,preset*.01);
    };
    add(s.storageWh,s.storage,s.batteryLeg);
    // The EPS estimate uses the primary battery, not the pooled household.
    if(s.storageWh>0.) result.backup=result.automatic*total/s.storageWh;
    if(s.balcony) add(s.balcony->storageWh,s.balcony->storage,s.balcony->batteryLeg);
    if(!s.acBranch.existing) add(s.acBranch.wh,s.acBranch.profile,s.acBranch.leg);
    return result;
}
}
