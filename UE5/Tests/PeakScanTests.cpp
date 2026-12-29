// The sweep of the tracker by device: every installable unit has a row, the
// array spec carries it, and a shaded module yields less behind a tracker
// that only climbs.
#include "../Source/Solarwerk/SolarLife.h"
#include <cassert>
#include <cstdio>

using namespace solar;

namespace
{
double year(Build b,bool scan)
{
    auto spec=b.spec();
    spec.peakScan=scan;
    double kWh=0.;
    for(int m=0;m<12;++m) kWh+=energy::production(spec,m).kWh()*weather::days[m];
    return kWh;
}
}

int main()
{
    // Every device number of the standby table has a row here as well.
    for(int unit=0;unit<=30;++unit)
    {
        const auto id=standby::unitId(unit);
        assert(!id.empty() && peakscan::find(id));
    }
    assert(peakscan::sweeps(99)); // no row: as before the table
    // Hoymiles HiFlow and the string inverters can sweep, the plug-in storage units cannot.
    for(int unit:{0,1,5,6,8,11,17,20,21,26}) assert(peakscan::sweeps(unit));
    for(int unit:{2,3,4,7,16,22,23,24,25,30}) assert(!peakscan::sweeps(unit));
    assert(!peakscan::sweeps(std::string_view("hp2000ultra")) && !peakscan::sweeps(std::string_view("no-such-unit")));
    // The spec of a build carries the row of its unit.
    Build micro{Site::Garden,0,0,4},bank{Site::Garden,0,2,4};
    micro.city=bank.city=0;
    micro.resetPose(); bank.resetPose();
    assert(micro.spec().peakScan && !bank.spec().peakScan);
    assert(!(micro.spec()==[&]{ auto s=micro.spec(); s.peakScan=false; return s; }()));
    // Without a shadow there is one peak and the sweep changes nothing. The
    // shaded cases are in ShadeStringTests.
    Build open{Site::Garden,0,2,4};
    open.city=0;
    open.resetPose();
    const double swept=year(open,true),climbed=year(open,false);
    std::printf("garden, four modules, no shadow: %.1f kWh with a sweep, %.1f kWh without\n",swept,climbed);
    assert(climbed<=swept+1.e-9 && swept-climbed<1.e-6*swept);
    std::puts("peak scan: rows for every unit, spec carries the sweep, one peak without a shadow");
    return 0;
}
