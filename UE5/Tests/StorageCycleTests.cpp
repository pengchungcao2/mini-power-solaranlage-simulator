#include "../Source/Solarwerk/SolarGridCharging.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>

namespace
{
using namespace solar;
namespace sc=solar::storagecycle;
void equal(double actual,double expected,double tolerance=1.e-10)
{
    if(!(std::abs(actual-expected)<=tolerance))
        std::fprintf(stderr,"received %.12g, expected %.12g\n",actual,expected);
    assert(std::abs(actual-expected)<=tolerance);
}
sc::Profile one(const sc::Record& r,sc::Path path)
{
    sc::Profile p;
    p.count=1;
    p.device[0]=&r;
    p.share[0]=1.;
    p.path=path;
    return p;
}
// Independent worksheet. Required input is a fixed overhead plus a
// proportional term on the interval between the two measured points.
double referencePV(const sc::Record& r,double w)
{
    if(!r.pvLowW) return r.pv;
    const double slope=(800./r.pv-r.pvLowW/r.pvLow)/(800.-r.pvLowW);
    const double fixed=800./r.pv-800.*slope;
    const double output=std::clamp(w,r.pvLowW,800.);
    return output/(fixed+output*slope);
}
void calibration()
{
    int n=0;
    for(const auto& r:sc::records)
    {
        ++n;
        for(auto path:{sc::Path::AC,sc::Path::DirectPV})
        {
            if(path==sc::Path::DirectPV && !r.pv) continue;
            const auto p=one(r,path);
            const auto charge=sc::dispatch(p,-25.,.95,2500.,2500.,2000.,0.);
            equal(charge.chargeW,2000.);
            assert(charge.inLeg>0. && charge.inLeg<=1.);
            for(double watts:{1.,149.,150.,200.,300.,400.,450.,500.,799.,800.,1800.})
            {
                const auto release=sc::dispatch(p,60.,.95,2500.,2500.,0.,watts);
                equal(release.dischargeW,watts);
                assert(release.outLeg>0. && release.outLeg<=1.);
                const double mixed=r.id=="streamac5000"?.653:r.id=="sf2400acplus"?.830:r.id=="sbmaxac"?.705:0.;
                const double w=std::clamp(watts,200.,800.);
                const double expected=path==sc::Path::DirectPV?referencePV(r,watts):
                    mixed?w*600./((800.-w)*200./mixed+(w-200.)*800./r.ac):
                    watts<=400.?r.low:watts>=500.?r.ac:.5*(r.low+r.ac);
                equal(charge.inLeg*release.outLeg,expected);
                if(watts>=((path==sc::Path::DirectPV && r.pvLowW) || mixed?800.:500.)) equal((1.-release.floor)*release.outLeg,r.delivered);
                equal(charge.floor,release.floor);
            }
            // Clipping at the output limit changes the AC load band.
            const auto limited=sc::dispatch(p,25.,.95,2500.,300.,0.,1200.);
            const double slow=r.id=="streamac5000"?.653:r.id=="sf2400acplus"?.830:r.id=="sbmaxac"?.705:0.;
            equal(charge.inLeg*limited.outLeg,path==sc::Path::DirectPV?referencePV(r,300.):
                  slow?300.*6./(5.*200./slow+800./r.ac):r.low);
        }
    }
    assert(n==39);
    struct Mixed {const char* id; double paired200,paired500,fast;};
    for(auto checked:{Mixed{"streamac5000",.515,.713,.653},Mixed{"sf2400acplus",.704,.856,.830},Mixed{"sbmaxac",.600,.793,.705}})
    {
        auto profile=one(*sc::find(checked.id),sc::Path::AC);
        for(bool grid:{true,false})
        {
            profile.gridInput=grid;
            const auto leg=[&](double input,double output) {
                return sc::dispatch(profile,20.,.95,2500.,2500.,input,0.).inLeg*
                       sc::dispatch(profile,20.,.95,2500.,2500.,0.,output).outLeg;
            };
            equal(leg(200.,200.),checked.paired200);
            equal(leg(500.,500.),checked.paired500);
            equal(leg(2000.,200.),checked.fast);
            if(std::string_view(checked.id)=="streamac5000")
            {
                // Independent bidirectional meter, fast charging and a
                // separate low-power discharge (familie-elektrisiert.de).
                assert(std::abs(leg(1214.,296.)-.686)<.02);
                assert(std::abs(leg(2500.,790.)-.771)<.02);
            }
        }
    }
    const auto& r=*sc::find("sb3pro");
    equal(sc::roundTrip(one(r,sc::Path::DirectPV),250.),referencePV(r,250.));
    equal(sc::nominalCycle(one(r,sc::Path::DirectPV)),.835);
    equal(sc::roundTrip(one(r,sc::Path::AC),250.),.643);
    equal(sc::roundTrip(one(r,sc::Path::AC),500.),.813);
}
void testStorageCatalogue()
{
    for(int id:{2,3,4,5,6,7,16,22,23,24,30})
    {
        Build b{Site::Flat,1,id,4};
        const auto p=b.spec().storage;
        assert(p.count==1 && p.device[0]==sc::installed(id));
        assert((p.path==sc::Path::AC)==(id==6));
        assert(p.column==b.column(Policy::Self));
    }
    for(int id:{12,13,14,15,21,27,28,29})
    {
        Build b{Site::Flat,1,id,12};
        const auto spec=b.spec();
        assert(spec.storage.count==0);
        const auto point=sc::dispatch(spec.storage,-30.,spec.batteryLeg,1000.,1000.,800.,0.);
        equal(point.chargeW,800.);
        equal(point.inLeg*point.outLeg,.9025);
    }
    constexpr const char* names[]={"streamac5000","sf2400ac","sf2400acplus","sbmaxac",
                                  "sf3000mixacplus","sf4000mixacplus","streamac5000x2","streamac5000x3"};
    static_assert(std::size(names)==acStoreCount);
    for(int id=0;id<acStoreCount;++id)
    {
        Build b{Site::Flat,1,1,4};
        b.acStore=id;
        const auto p=b.spec().storage;
        assert(p.count==1 && p.device[0]==sc::find(names[id]) && p.path==sc::Path::AC);
    }
    Build b{Site::Flat,1,2,4};
    b.pack=1;
    b.packs=1;
    const auto p=b.spec().storage;
    assert(p.column==9 && p.count==1);
    equal(sc::roundTrip(p,300.),referencePV(*sc::find("sb3pro"),300.));
}
void expansionLimits()
{
    struct Limit { int unit,pack; double base,expanded,gridBase,gridExpanded; };
    const Limit limits[]={
        {2,1,1800.,3600.,1200.,1200.}, {3,3,1440.,2000.,1000.,1000.},
        {4,2,2500.,2500.,2500.,2500.}, {5,4,2000.,4000.,2000.,2500.},
        {16,5,2500.,4000.,2500.,3000.}
    };
    for(const auto& l:limits)
    {
        Build b{Site::Flat,1,l.unit,4};
        b.pack=l.pack;
        const int maxCount=stackLimit(l.unit,l.pack);
        for(int count:{0,1,maxCount})
        {
            b.packs=count;
            const auto spec=b.spec();
            const double watts=count?l.expanded:l.base;
            equal(spec.dcChargeW,watts);
            equal(spec.acLimitW,800.);
            equal(gridcharge::device(b).chargeW,count?l.gridExpanded:l.gridBase);
            auto p=spec.storage;
            p.thermal=true;
            p.indoor=false;
            equal(sc::dispatch(p,26.,.95,watts,800.,5000.,0.).chargeW,watts);
        }
    }
}
void temperatures()
{
    assert(sc::temperatureEnabled());
    auto p=one(*sc::find("sb3pro"),sc::Path::DirectPV);
    p.thermal=true;
    const auto charge=[&](double t,double w=1800.){return sc::dispatch(p,t,.95,1800.,800.,w,0.);};
    equal(charge(3.).chargeW,300.);
    equal(charge(12.).chargeW,580.);
    equal(charge(19.).chargeW,860.);
    equal(charge(26.).chargeW,1800.);
    equal(charge(-21.).chargeW,0.);
    equal(charge(-18.,100.).chargeW,0.);
    equal(charge(-18.).inLeg/charge(3.).inLeg,(300.-135.)/300.);
    assert(charge(10.).inLeg<charge(25.).inLeg);
    const auto cold=sc::dispatch(p,0.,.95,1800.,800.,0.,800.);
    equal(cold.dischargeW,400.);
    assert(cold.outLeg<sc::dispatch(p,25.,.95,1800.,800.,0.,800.).outLeg);
    const auto indoor=charge(20.);
    p.indoor=true;
    equal(charge(-18.).chargeW,indoor.chargeW);
    equal(charge(-18.).inLeg,indoor.inLeg);
    p.thermal=false;
    equal(charge(-18.).chargeW,1800.);
    equal(charge(-18.).inLeg,charge(55.).inLeg);
}
void liveAndForecast()
{
    Build b{Site::Flat,1,2,4};
    b.resetPose();
    const auto active=b.spec();
    assert(active.storage.thermal && !active.storage.indoor);
    const auto estimated=b.usedYear(Policy::Self);
    auto live=std::make_unique<Life>();
    live->begin(b,Policy::Self,2027,1,1,0.);
    live->autoEvents=false;
    live->advance(b,Policy::Self,31.*24.);
    equal(live->acceptedWh-live->withdrawnWh,live->stored,1.e-6);
    equal(live->total.pv+live->total.discharge,live->total.used+live->total.charge+live->total.gridOut,1.e-7);
    const double held=live->stored;
    sc::setTemperatureEnabled(false);
    const auto inactive=b.spec();
    assert(!inactive.storage.thermal && !(active==inactive));
    assert(!live->currentBuild(b));
    live->advance(b,Policy::Self,0.);
    equal(live->stored,held);
    assert(live->currentBuild(b));
    const auto clear=b.usedYear(Policy::Self);
    assert(clear>estimated);
    // The setting cannot retune module production, solar temperature or direct PV.
    const auto a=energy::production(active,0,nullptr,energy::Irradiance::Typical,5);
    const auto c=energy::production(inactive,0,nullptr,energy::Irradiance::Typical,5);
    for(int h=0;h<24;++h)
    {
        equal(a.h[h].pv,c.h[h].pv);
        equal(a.celsius[h],c.celsius[h]);
    }
    assert(a.celsius[3]!=a.celsius[14]);
    sc::setTemperatureEnabled(true);
    equal(b.usedYear(Policy::Self),estimated);
}
}
int main()
{
    // LFP cells without a calibrated cycle retain the legacy conversion.
    sc::Profile thermalOnly{};
    thermalOnly.thermal=true;
    thermalOnly.thermalOnly="conowcbe2000pro";
    auto hot=sc::dispatch(thermalOnly,51.,.95,800.,800.,600.,300.);
    equal(hot.chargeW,0.);
    equal(hot.dischargeW,300.);
    equal(hot.outLeg,.95);
    thermalOnly.thermalOnly="pvhub1200";
    equal(sc::dispatch(thermalOnly,46.,.95,800.,800.,600.,300.).dischargeW,0.);
    thermalOnly.thermalOnly="pvhub2000";
    auto high=sc::dispatch(thermalOnly,56.,.95,800.,800.,600.,300.);
    equal(high.chargeW,0.);
    equal(high.dischargeW,300.);
    auto cold=sc::singleClimate("msa2",sc::Path::AC,-1.,800.,800.);
    assert(cold.chargeW==0. && cold.dischargeW>0.);
    calibration();
    testStorageCatalogue();
    expansionLimits();
    temperatures();
    liveAndForecast();
    std::puts("Storage: 39 calibrated records, both paths, limits, climate, live ledger and forecast OK.");
}
