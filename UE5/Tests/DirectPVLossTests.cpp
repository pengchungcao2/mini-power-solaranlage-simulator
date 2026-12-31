#include "../Source/Solarwerk/SolarGridCharging.h"
#include <cassert>
#include <cmath>
#include <cstdio>

namespace
{
using namespace solar;
namespace sc=solar::storagecycle;
namespace gd=solar::gridcharge::detail;

void equal(double actual,double expected)
{
    if(std::abs(actual-expected)>1.e-7)
        std::fprintf(stderr,"received %.10f, expected %.10f\n",actual,expected);
    assert(std::abs(actual-expected)<=1.e-7);
}

void measured()
{
    // Independent DC-in to AC-out readings at 800 W discharge.
    // research/spec/storage-roundtrip.md, section on direct PV charging.
    struct Pair { int unit; double acWh; };
    for(auto sample:{Pair{2,835.},Pair{4,843.},Pair{23,882.},Pair{7,826.},Pair{16,799.}})
    {
        Build b{Site::Flat,1,sample.unit,4};
        const auto spec=b.spec();
        // The historic .86 reference includes a 93.888% inverter. Compare
        // production at identical irradiance, keeping all other losses.
        const auto arrayW=[](double factor) {
            return energy::available(900.,80.,1.,1.,1.,20.,500,0.,factor)*energy::yieldFactor;
        };
        const double eta=arrayW(spec.conversion)/arrayW(.86/.93888);
        equal(eta,efficiency::conversion(b).percent*.01);
        const gd::System sys(spec,{});
        for(bool fast:{false,true})
        {
            gd::Store soc{};
            // Same 1000 Wh of DC, either below the AC limit, or partly clipped.
            const double watts=fast?1000.:500.;
            const double ac=std::min(watts*eta,spec.acLimitW);
            gd::Slot sun{12,.30,0.,ac,watts*eta-ac,26.};
            sun.hours=1000./watts;
            const auto prepared=sc::prepareSingle(spec.storage,sun.outdoor,sys.pvW,sys.ratedOutW);
            const auto fill=gd::step(sys,soc,sun,0.,false,0.,fast?&prepared:nullptr);
            equal(fill.pvCharge,1000.*eta);
            equal(fill.solar,fill.pvCharge);
            equal(fill.gridCharge,0.);
            assert(fill.added<=fill.pvCharge);
            gd::Slot night{22,.30,800.,0.,0.,26.};
            night.hours=2.;
            const auto release=gd::step(sys,soc,night,0.,false);
            equal(fill.added,release.taken);
            equal(soc.level(),0.);
            equal(release.output,sample.acWh);
            equal(release.bought+release.output,1600.+release.own);
            if(fast) std::printf("Unit %d, 1000 Wh DC, %.3f AC-equivalent Wh, %.3f delivered Wh\n",
                                 b.unit,fill.pvCharge,release.output);
        }
    }
}

void controlPaths()
{
    const auto point=[](const sc::Profile& p,double watts) {
        return sc::dispatch(p,26.,.95,2500.,800.,watts,800.);
    };
    const auto unchanged=[&](sc::Profile p) {
        for(double watts:{200.,500.,800.,2500.})
        {
            p.pvInverter=1.;
            const auto ref=point(p,watts);
            p.pvInverter=.90;
            const auto check=point(p,watts);
            equal(check.chargeW,ref.chargeW);
            equal(check.inLeg,ref.inLeg);
            equal(check.outLeg,ref.outLeg);
            equal(check.floor,ref.floor);
        }
    };
    for(int id=0;id<acStoreCount;++id)
    {
        Build ac{Site::Flat,1,1,4};
        ac.acStore=id;
        const auto p=ac.spec().storage;
        assert(p.path==sc::Path::AC);
        unchanged(p);
    }
    sc::Profile buffer;
    buffer.thermalOnly="pvhub1200";
    unchanged(buffer);
    for(int id:{2,3,4,5,6,7,16,22,23,24,30})
    {
        Build b{Site::Flat,1,id,4};
        auto p=b.spec().storage;
        auto original=p;
        original.pvInverter=1.;
        const auto ref=point(original,2500.);
        const auto actual=point(p,2500.);
        equal(actual.chargeW,ref.chargeW);
        equal(actual.outLeg,ref.outLeg);
        equal(actual.floor,ref.floor);
        assert(actual.inLeg>=ref.inLeg && actual.inLeg<=1.);
        p.gridInput=true;
        unchanged(p);
    }
    // On a mixed Dock the second head sees only the AC bus. Transfer
    // surplus to it by filling the first battery to its usable ceiling.
    Build mix{Site::Tile,1,4,4};
    mix.peer=solarbankMaxUnit;
    mix.dock=0;
    const auto dock=mix.spec().storage;
    assert(dock.docked() && dock.acPeer);
    const auto docked=[](sc::Profile p,double level) {
        return sc::dispatch(p,26.,.95,2500.,800.,500.,0.,{level});
    };
    const auto fullHead=dock.dock[0].wh+.1*dock.dock[1].wh;
    auto oldDock=dock;
    oldDock.pvInverter=1.;
    equal(docked(dock,0.).inLeg*dock.pvInverter,docked(oldDock,0.).inLeg);
    equal(docked(dock,fullHead).chargeW,500.);
    equal(docked(dock,fullHead).inLeg,docked(oldDock,fullHead).inLeg);
}
}

int main()
{
    measured();
    controlPaths();
    std::puts("Direct PV: 5 metered paths, clipping, grid, AC, buffer and hybrid Dock controls OK.");
}
