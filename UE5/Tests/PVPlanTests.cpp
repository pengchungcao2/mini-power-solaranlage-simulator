// Native C++20. Verify include order with Unreal's function-like check macro.
#define check(value) (1000+(value))
#include "../Source/Solarwerk/SolarPVPlan.h"
static_assert(check(7)==1007);
#undef check
#include "../Source/Solarwerk/SolarLayout.h"
#include <cassert>
#include <cmath>
#include <cstdio>

namespace
{
using namespace solar;
using stringcheck::Level;
bool closeTo(double a,double b) { return std::abs(a-b)<1.e-7; }

// Exercise the trial branch without persisting an override in a real Build.
struct Trial: Build
{
    const LabModel* profile=nullptr;
    const LabModel* labModel() const { return profile; }
};

void coverage()
{
    static_assert(sizeof(pvplan::Plan)<256);
    static_assert(pvdata::module(0).pmax==500. && pvdata::module(3).pmax==250.);
    static_assert(pvdata::module(-1).pmax==0. && pvdata::module(4).pmax==0.);
    static_assert(pvdata::input("sxt500",3).pMax==625.);
    static_assert(pvdata::input("sxt500",4).pMax==0.);
    static_assert(pvdata::input("sxt500",2,1).pMax==800.);
    static_assert(pvdata::input("sxt500",0,1).iMax==0.);
    static_assert(pvdata::input("sxt500pro",1,2).pMax==800.);
    static_assert(pvdata::input("sun8map0",1).iscMax==22.);
    static_assert(pvdata::input("sun8map0",1).pMax==0.);
    static_assert(pvdata::strictV("sf2400pro") && pvdata::strictIsc("sf800pro2"));
    static_assert(pvdata::forbidParallel("sbmax") && pvdata::forbidSeries("stream5000"));
    for(int u=0;u<deviceCount;++u)
    {
        Build b;
        b.unit=u;
        b.count=b.solarbankMax()?8:b.stringInverter()?12:b.dualHMS()?6:b.sunEnergyXT()?4:2;
        if(u==hms400 || u==bdm600x)
        {
            b.site=Site::Fence; b.panel=3; b.count=u==hms400?1:2;
            assert(b.flexUnit()==u && b.systemOK() && b.microPV() && !b.storage());
            assert(b.inputs()==b.count && b.strings()==b.count && b.stationCount()==1);
        }
        const auto p=pvplan::plan(b);
        assert(p.groups>0 && p.count==b.count);
        if(u==hms400)
        {
            assert(p.groups==1 && p.id(0)=="hms4001t" && !p.unsafe() && !p.limited());
            assert(b.installedACW()==400. && b.spec().acLimitW==400. && !b.needsMeter());
            auto invalid=b;
            invalid.count=2;
            assert(!invalid.systemOK() && invalid.flexUnit()==bdm600x);
            invalid=b; invalid.site=Site::Garden;
            assert(!invalid.systemOK() && invalid.flexUnit()<0);
            invalid=b; invalid.panel=0;
            assert(!invalid.systemOK() && invalid.flexUnit()<0);
        }
        for(int i=0;i<b.count;++i)
        {
            const int g=p.channel[i];
            assert(p.hasTracker(g) && p.tracker(g)>=0 && !p.id(g).empty());
            assert(p.station(g)==b.stationFor(i));
        }
    }
    Trial trial;
    trial.profile=&labModels[labIndex("streammicro")];
    trial.count=1;
    const auto oneInput=pvplan::plan(trial);
    assert(oneInput.mode(0)==1 && pvdata::lookup(oneInput.id(0),oneInput.mode(0)).limits.pMax==430.);
    trial.count=2;
    const auto bothInputs=pvplan::plan(trial);
    assert(bothInputs.mode(0)==0 && !pvdata::lookup(bothInputs.id(0),bothInputs.mode(0)).limits.pMax);
    for(const auto& model:labModels)
    {
        trial.profile=&model;
        const auto p=pvplan::plan(trial);
        assert(p.id(0)==(model.coupling==1?"hms8002wb":model.key));
        if(!pvdata::trackers(p.id(0)))
        {
            const double watts[]={467.,335.};
            assert(p.unknown() && !p.unsafe() && p.limit(watts,2)==802.);
        }
    }
}

void parallel()
{
    Build b;
    b.unit=22; b.count=4;
    const auto single=pvplan::plan(b);
    assert(single.groups==4 && !single.unsafe() && !single.unknown() && !single.limited());
    assert(single.reason(0)=="ok" && single.finding(0).worst()==Level::Ok);
    b.count=5;
    const auto y=pvplan::plan(b);
    assert(y.groups==4 && y.unsafe() && y.limited() && !y.unknown());
    assert(y.channel[0]==y.channel[4] && y.wiring(0).parallel==2);
    const auto f=y.finding(0);
    assert(f.voltage==Level::Ok && f.shortCircuit==Level::Unsafe);
    assert(f.current==Level::Limited && f.power==Level::Limited);
    assert(y.reason(0)=="shortCircuit" && closeTo(f.clipShare,.375));
    // The total is far below 2500 W. Only the occupied Y lead is clipped.
    double watts[]={400.,125.,0.,0.,350.};
    assert(closeTo(y.limit(watts,5),750.) && watts[0]==400.);
    assert(closeTo(y.limit(watts,5,.8),625.));
    assert(closeTo(y.apply(watts,5),750.));
    assert(closeTo(watts[0],400.*625./750.) && watts[1]==125.);
    assert(closeTo(y.apply(watts,5),750.));
    b.switchPort(0,1);
    const auto swapped=pvplan::plan(b);
    assert(swapped!=y && swapped.channel[1]==swapped.channel[4]);
    const double sample[]={400.,125.,0.,0.,350.};
    assert(swapped.limit(sample,5)==875.);
    b.panel=1; // no NOCT. STC already exceeds the 25 A short-circuit limit.
    const auto partial=pvplan::plan(b);
    assert(partial.unsafe() && partial.unknown());
    b.unit=2; b.count=8; b.panel=0;
    const auto bank=pvplan::plan(b);
    assert(bank.unknown() && !bank.unsafe() && bank.limited());
    const double full[]={500.,500.,500.,500.,500.,500.,500.,500.};
    assert(closeTo(bank.limit(full,8),3600.));
    b.unit=4; b.count=12;
    const auto triple=pvplan::plan(b);
    const double bright[]={500.,500.,500.,500.,500.,500.,500.,500.,500.,500.,500.,500.};
    assert(triple.unsafe() && closeTo(triple.limit(bright,12),4.*36.*33.5));
}

void heads()
{
    Build b;
    b.unit=19; b.count=6;
    auto p=pvplan::plan(b);
    assert(p.groups==6 && p.id(p.channel[1])=="hms8002wb" && p.id(p.channel[4])=="hms20004wb");
    const double full[]={500.,500.,500.,500.,500.,500.};
    assert(closeTo(p.limit(full,6),4.*500.+2.*14.*33.5));
    const double one[]={500.,0.,0.,0.,0.,0.};
    assert(p.limit(one,6)==500.);
    b.switchPort(0,1);
    assert(closeTo(pvplan::plan(b).limit(one,6),14.*33.5));
    b.unit=b.peer=b.third=16; b.count=12; b.directStations=true; b.dock=connectionFor(16,16);
    p=pvplan::plan(b);
    assert(p.groups==12 && p.station(p.channel[11])==2 && p.tracker(p.channel[11])==3);
}

void strings()
{
    Build b;
    b.unit=26; b.count=13; b.commissionedMap0=3;
    auto p=pvplan::plan(b);
    assert(p.id(0)=="sun10map0" && p.groups==2 && p.wiring(0).series==7 && p.wiring(1).series==6);
    assert(p.unknown() && !p.unsafe());
    b.switchPort(0,7);
    p=pvplan::plan(b);
    assert(p.tracker(p.channel[0])==1 && p.wiring(p.channel[0]).series==6);
    b.unit=30; b.count=9;
    p=pvplan::plan(b);
    assert(p.id(0)=="sbmax" && p.groups==3 && p.tracker(p.channel[0])==2);
    b.unit=20; b.count=40; b.resetPose();
    p=pvplan::plan(b);
    assert(p.groups==2 && p.wiring(0).series==10 && p.wiring(0).parallel==2 && !p.unsafe());
    assert(p.channel[0]==p.channel[10] && p.channel[0]!=p.channel[20]);
    double watts[40]{};
    for(int i=0;i<10;++i) { watts[i]=700.; watts[10+i]=100.; }
    // A single socket has its own 20 A limit even below the combined 30 A cap.
    assert(closeTo(p.limit(watts,40),6700.+1000.));
    for(int i=0;i<20;++i) watts[i]=600.;
    assert(closeTo(p.limit(watts,40),30.*335.));
    b.count=34;
    p=pvplan::plan(b);
    assert(!p.unsafe() && p.channel[0]==p.channel[17]);
    b.count=33;
    p=pvplan::plan(b);
    assert(p.unsafe() && p.reason(0)=="unequalStrings");
    b.unit=8;
    assert(pvplan::plan(b).unsafe()); // 10L has only three tracker inputs
}

void missing()
{
    Build b;
    const double watts[]={130.,290.};
    b.lines[0].port=b.lines[1].port;
    auto p=pvplan::plan(b);
    assert(p.unknown() && !p.unsafe() && p.limit(watts,2)==420.);
    assert(p.id(-1).empty() && p.tracker(0)==-1 && p.reason(0)=="unknown");
    b.lines[0].port=-1;
    assert(pvplan::plan(b).groups==0);
    b.lines[0].port=0; b.count=41;
    assert(pvplan::plan(b).groups==0);
    b.count=2; b.panel=99;
    assert(pvplan::plan(b).unknown());
}
}

int main()
{
    coverage();
    parallel();
    heads();
    strings();
    missing();
    std::puts("PV planning, MPPT routing and instantaneous limits passed");
}
