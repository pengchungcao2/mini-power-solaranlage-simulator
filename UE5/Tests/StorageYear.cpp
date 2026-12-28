// Compare identical household inputs against the original code without a
// legacy switch in production. For the "before" run, define
// SOLAR_STORAGE_BASELINE and supply the unmodified Source/Solarwerk via /I.
#ifdef SOLAR_STORAGE_BASELINE
#include "SolarLife.h"
#else
#include "../Source/Solarwerk/SolarLife.h"
#endif
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>

namespace
{
void household(const char* variant,bool ac)
{
    using namespace solar;
    // Munich, default household, four identical panels on the same roof.
    // The AC household retains its own unchanged microinverter.
    Build b{Site::Flat,1,ac?1:2,4};
    b.city=0;
    if(ac) b.acStore=0;
    b.resetPose();
    auto sim=std::make_unique<Life>();
    sim->begin(b,Policy::Self,2027,1,1,0.);
    sim->autoEvents=false;
    const double initialWh=.1*b.storage();
    sim->stored=initialWh;
    sim->advance(b,Policy::Self,365.*24.);
    const auto& t=sim->total;
    assert(sim->year==2028 && sim->month==1 && sim->day==1 && sim->hour==0.);
    assert(std::abs(t.load-3200.)<1.e-6);
    assert(std::abs(t.load-t.used-t.gridIn)<1.e-7);
    assert(std::abs(t.pv+t.discharge-t.used-t.charge-t.gridOut)<1.e-7);
#ifndef SOLAR_STORAGE_BASELINE
    assert(b.spec().storage.count==1);
    assert(std::abs(initialWh+sim->acceptedWh-sim->withdrawnWh-sim->stored)<1.e-6);
#endif
    std::printf("%s,%s,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
        ac?"streamac5000":"sb3pro",variant,b.watts()*b.count,t.load,t.pv,
        t.used,t.euro(),t.gridIn,t.gridOut,t.charge,t.discharge,initialWh,sim->stored);
}
}
int main()
{
    std::puts("id,scenario,Wp,load_kWh,PV_kWh,self_kWh,savings_EUR,import_kWh,feed_kWh,charge_kWh,discharge_kWh,start_Wh,end_Wh");
    for(bool ac:{false,true})
    {
#ifdef SOLAR_STORAGE_BASELINE
        household("before",ac);
#else
        solar::storagecycle::setTemperatureEnabled(false);
        household("calibrated",ac);
        solar::storagecycle::setTemperatureEnabled(true);
        household("calibrated+temperature",ac);
#endif
    }
}
