#include "../Source/Solarwerk/SolarModel.h"
#include "../Source/Solarwerk/SolarReserveDisplay.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace solar;
    energy::ArraySpec s;
    assert(!reserveui::limits(s,80).percent());
    s.storageWh=1000.;
    s.storage.reserveShare=.05;
    const auto normal=reserveui::limits(s,42);
    assert(normal.percent()==5 && normal.percent(true)==42);
    s.storage.reserveShare=.15;
    assert(reserveui::limits(s,10).percent()==15 && reserveui::limits(s,10).percent(true)==10);
    // Synthetic 20% technical floor must take precedence over either target.
    constexpr storagecycle::Record sample{"display",.81,.81,0.,.72};
    s.storage.device[0]=&sample;
    s.storage.count=1;
    s.storage.share[0]=1.;
    const auto clipped=reserveui::limits(s,10);
    assert(clipped.percent()==20 && clipped.percent(true)==20);
    assert(reserveui::limits(s,44).percent(true)==44);

    // Independent and shared AC storage. Do not count an existing pack twice.
    s.acBranch.wh=3000.;
    s.acBranch.leg=.9;
    s.acBranch.profile.reserveShare=.08;
    assert(reserveui::limits(s,42).percent()==11);
    assert(std::abs(reserveui::limits(s,42).backup-.2)<1.e-7);
    s.acBranch.existing=true;
    assert(reserveui::limits(s,42).percent()==20);
    energy::ArraySpec balcony;
    balcony.storageWh=1000.;
    balcony.storage.reserveShare=.04;
    s.balcony=std::make_shared<const energy::ArraySpec>(balcony);
    assert(reserveui::limits(s,42).percent()==12 && reserveui::limits(s,42).percent(true)==42);

    for(int id=0;id<deviceCount;++id)
    {
        Build setup{Site::Flat,1,id,2};
        if(!setup.storage()) continue;
        setup.resetPose();
        const auto spec=setup.spec();
        const auto floor=storagecycle::dispatch(spec.storage,20.,spec.batteryLeg,0.,0.,0.,0.).floor;
        const auto shown=reserveui::limits(spec,66);
        assert(std::abs(shown.automatic-std::max(floor,spec.storage.reserveShare))<1.e-10);
        assert(std::abs(shown.custom-std::max(floor,.66))<1.e-10);
    }
    std::puts("PASS reserve display: device, custom setting, technical floor, balcony and shared AC");
}
