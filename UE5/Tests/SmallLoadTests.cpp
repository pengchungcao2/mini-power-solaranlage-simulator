// Small loads of a system without a cycle record, and the optimizer's own draw.
#include "../Source/Solarwerk/SolarStorageCycle.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace solar;

int main()
{
    // The helper with its own floor: unchanged at and above it, lower below.
    assert(standby::smallLoadLeg(.95,17.8,1250.,1250.)==.95 && standby::smallLoadLeg(.95,17.8,4000.,1250.)==.95);
    assert(std::abs(standby::smallLoadLeg(.95,17.8,200.,1250.)-200./(200.*(1250./.95-17.8)/1250.+17.8))<1.e-12);
    // The plug-in form is the same call with the 200 W test floor.
    assert(standby::smallLoadLeg(.9,8.,50.)==standby::smallLoadLeg(.9,8.,50.,standby::testFloorW));
    // A rack system: no record, 17.8 W awake, 5 kW discharge limit.
    storagecycle::Profile rack{};
    rack.awakeW=17.8; rack.awakeGridW=17.8; rack.restW=17.8;
    double last=0.;
    for(double w:{25.,50.,100.,200.,400.,800.,1249.})
    {
        const auto p=storagecycle::dispatch(rack,20.,.95,5000.,5000.,0.,w);
        assert(p.dischargeW==w && p.outLeg>last && p.outLeg<.95 && p.inLeg==.95);
        last=p.outLeg;
    }
    const auto at=[&](double w){ return storagecycle::dispatch(rack,20.,.95,5000.,5000.,0.,w).outLeg; };
    assert(at(1250.)==.95 && at(5000.)==.95);
    assert(std::abs(at(200.)-.887)<.001 && std::abs(at(50.)-.717)<.001);
    std::printf("rack, 5 kW limit, 17.8 W awake: 50 W %.1f %%, 200 W %.1f %%, 800 W %.1f %%, from 1250 W %.1f %%\n",
        at(50.)*100.,at(200.)*100.,at(800.)*100.,at(1250.)*100.);
    // Without a fixed draw the generic leg stays as it was.
    storagecycle::Profile plain{};
    assert(storagecycle::dispatch(plain,20.,.95,5000.,5000.,0.,50.).outLeg==.95);
    // A draw larger than all the generic leg loses at the floor leaves it alone.
    rack.awakeW=80.;
    assert(storagecycle::dispatch(rack,20.,.95,5000.,5000.,0.,50.).outLeg==.95);
    // The optimizer's row.
    assert(standby::optimizerW()==.5 && standby::find("ts4ao")->restW==0.);
    std::puts("small loads: rack leg follows the fixed draw below a quarter of the limit, optimizer 0.5 W");
    return 0;
}
