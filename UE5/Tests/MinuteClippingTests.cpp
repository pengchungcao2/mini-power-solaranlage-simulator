#include "SolarGridCharging.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace solar;
namespace gd=solar::gridcharge::detail;

static void near(double a,double b)
{
    if(std::abs(a-b)>=1.e-8) std::fprintf(stderr,"%.12f vs %.12f\n",a,b);
    assert(std::abs(a-b)<1.e-8);
}

// The charger takes clipped DC first. At full power it also consumes
// 400 W of ordinary surplus. Once it stops the inverter stays at 800 W.
static void chargeToFull(double limit,double fraction,bool tariff,bool levels)
{
    energy::ArraySpec spec;
    spec.storageWh=2688.;
    spec.dcChargeW=limit;
    spec.storage.awakeW=8.6;
    spec.storage.restW=1.4;
    const gd::System sys(spec,tariff?gridcharge::Device{true,1200.,800.,1200.}:gridcharge::Device{});
    gd::Slot slot{13,.3797,400.,800.,800.,20.};
    slot.hours=1./60.;
    loadseconds::Spread spread;
    spread.add(500.,300.,.5);
    if(levels) slot.levels=&spread;
    const double input=std::min(limit,1200.);
    const double charged=input*fraction*slot.hours;
    const double recovered=std::min(800.,input)*fraction*slot.hours;
    gd::Store single,split;
    single.sun=split.sun=sys.cap-charged*spec.batteryLeg;
    const auto full=gd::step(sys,single,slot,0.,false);
    near(full.pvCharge,charged);
    near(full.solar,800.*slot.hours+recovered);
    near(full.bought,0.);
    near(full.own,8.6*(1.-fraction)*slot.hours);
    near(full.sold,400.*slot.hours+recovered-charged-full.own);
    near(single.level(),sys.cap);

    // Replaying the same minute with a cut at the instant of saturation
    // must not change any energy on the meter.
    if(fraction>0. && fraction<1.)
    {
        slot.hours=fraction/60.;
        const auto first=gd::step(sys,split,slot,0.,false);
        slot.hours=(1.-fraction)/60.;
        const auto rest=gd::step(sys,split,slot,0.,false);
        near(rest.pvCharge,0.);
        near(rest.solar,slot.solar*slot.hours);
        near(rest.sold,(slot.solar-slot.load-8.6)*slot.hours);
        near(full.pvCharge,first.pvCharge+rest.pvCharge);
        near(full.solar,first.solar+rest.solar);
        near(full.sold,first.sold+rest.sold);
        near(full.own,first.own+rest.own);
        near(split.level(),single.level());
    }
}

// On a mixed Power Dock only the 4 Pro can take clipped DC. After 30 s
// it fills up. The MAX can take any remaining AC surplus. With no spare
// AC the electronics draw power from the grid for the remaining 30 s.
static void dockHandoff(bool byHead,double load)
{
    Build b{Site::Tile,1,4,4};
    b.fitMeter();
    b.resetPose();
    b.peer=solarbankMaxUnit;
    b.dock=0;
    assert(b.systemOK() && b.maxDocked());
    const auto spec=b.spec();
    const gd::System sys(spec,byHead?gridcharge::ratedDevice(b):gridcharge::Device{});
    const double surplus=std::max(0.,800.-load);
    const double reserve=1.-sys.cap/spec.storageWh;
    const auto rates=storagecycle::dispatch(spec.storage,20.,spec.batteryLeg,
        sys.pvW,sys.ratedOutW,800.+surplus,0.,{spec.storageWh-sys.cap,800.});
    near(rates.chargeW,800.+surplus);
    near(rates.captureW,800.);
    gd::Store single,split;
    const double firstLimit=spec.storage.dock[0].wh*(1.-reserve);
    single.sun=single.heads[0]=firstLimit-rates.chargeW*rates.inLeg/120.;
    split=single;
    gd::Slot slot{13,.3797,load,800.,800.,20.};
    slot.hours=1./60.;
    const auto full=gd::step(sys,single,slot,0.,false);
    slot.hours=1./120.;
    const auto first=gd::step(sys,split,slot,0.,false);
    const auto rest=gd::step(sys,split,slot,0.,false);
    near(first.pvCharge,(800.+surplus)/120.);
    near(rest.pvCharge,surplus/120.);
    near(rest.solar,800./120.);
    near(full.solar,20.);
    near(full.solar,first.solar+rest.solar);
    near(full.pvCharge,first.pvCharge+rest.pvCharge);
    near(full.added,first.added+rest.added);
    const double idle=surplus>0.?0.:spec.storage.awakeW/120.;
    near(full.own,idle);
    near(full.own,first.own+rest.own);
    near(full.bought,std::max(0.,load-800.)/60.+idle);
    near(full.bought,first.bought+rest.bought);
    near(full.sold,0.);
    near(single.level(),split.level());
    if(byHead)
    {
        near(single.heads[0],firstLimit);
        near(single.heads[1],split.heads[1]);
        near(single.heads[1],rest.added);
    }
}

// The 4 Pro can run for 30 s, the MAX for 15 s. At low DC they charge
// in sequence. At high DC the 4 Pro is limited and leaves AC for the
// MAX from the start. Only their common idle tail costs standby power.
static void bothFull(bool concurrent)
{
    Build b{Site::Tile,1,4,8};
    b.fitMeter();
    b.resetPose();
    b.peer=solarbankMaxUnit;
    b.dock=0;
    assert(b.systemOK() && b.maxDocked());
    const auto spec=b.spec();
    const gd::System sys(spec,gridcharge::ratedDevice(b));
    const double reserve=1.-sys.cap/spec.storageWh;
    const double firstLimit=spec.storage.dock[0].wh*(1.-reserve);
    const double peerLimit=spec.storage.dock[1].wh*(1.-reserve);
    const auto first=storagecycle::dispatch(spec.storage,20.,spec.batteryLeg,
        sys.pvW,sys.ratedOutW,1200.,0.,{spec.storageWh-sys.cap,800.});
    const auto peer=storagecycle::dispatch(spec.storage,20.,spec.batteryLeg,
        sys.pvW,sys.ratedOutW,400.,0.,{spec.storageWh-sys.cap+firstLimit,0.});
    near(peer.chargeW,400.);
    // At 20 C the thermal controller may limit the DC head below 2500 W.
    const auto dcOnly=storagecycle::dispatch(spec.storage,20.,spec.batteryLeg,
        sys.pvW,sys.ratedOutW,2800.,0.,{spec.storageWh-sys.cap,2800.});
    const double localW=concurrent?dcOnly.chargeW:1200.;
    assert(localW>0. && localW<2800.);
    gd::Store single;
    single.heads[0]=firstLimit-localW*first.inLeg/120.;
    single.heads[1]=peerLimit-400.*peer.inLeg/240.;
    single.sun=single.heads[0]+single.heads[1];
    auto split=single;
    gd::Slot slot{13,.3797,400.,800.,concurrent?2800.:800.,20.};
    slot.hours=1./60.;
    const auto full=gd::step(sys,single,slot,0.,false);
    slot.hours=1./240.;
    double generated=0.,sold=0.,own=0.,charged=0.;
    for(int i=0;i<4;++i)
    {
        const auto part=gd::step(sys,split,slot,0.,false);
        generated+=part.solar;
        sold+=part.sold;
        own+=part.own;
        charged+=part.pvCharge;
    }
    near(full.own,spec.storage.awakeW*(concurrent?30.:15.)/3600.);
    near(full.pvCharge,localW/120.+400./240.);
    near(full.solar,800./60.+(concurrent?localW:800.)/120.);
    near(full.own,own);
    near(full.sold,sold);
    near(full.solar,generated);
    near(full.pvCharge,charged);
    near(single.level(),sys.cap);
    near(split.level(),sys.cap);
}

// Exercise the independent representative-day dispatch used by Review.
// One sunny minute with just 30 seconds of room, and no other generation.
template<int samples>
static void representativeDay()
{
    constexpr int first=13*samples;
    std::vector<energy::Flow> rows(24*samples);
    const double load=energy::homeW(13);
    assert(load<800.);
    const double charged=(800.-load+600.)/120.;
    const double capacityWh=charged*.95/.9;
    for(int i=first;i<first+samples/60;++i)
    {
        rows[i].pv=800.;
        rows[i].captureW=600.;
    }
    energy::dispatchRows<samples>(rows.data(),9,800.,capacityWh,800.,2000.,.95);
    double capturedWh=0.,inputWh=0.,fedWh=0.;
    for(int i=first;i<first+samples/60;++i)
    {
        capturedWh+=rows[i].captured/samples;
        inputWh-=rows[i].battery/samples;
        fedWh+=rows[i].feed/samples;
    }
    near(capturedWh,600./120.);
    near(inputWh,charged);
    near(fedWh,(800.-load)/120.);
    near(rows[first+samples/60-1].stored,capacityWh);
}

int main()
{
    for(double limit:{300.,800.,900.,1200.,1600.})
        for(double fraction:{0.,.125,.5,.875,1.})
            for(bool tariff:{false,true})
                for(bool levels:{false,true}) chargeToFull(limit,fraction,tariff,levels);
    for(double load:{400.,800.,1200.})
        for(bool byHead:{false,true}) dockHandoff(byHead,load);
    bothFull(false);
    bothFull(true);
    representativeDay<60>();
    representativeDay<120>();
    std::puts("MinuteClippingTests passed");
}
