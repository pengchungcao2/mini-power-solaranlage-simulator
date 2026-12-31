#include "../Source/Solarwerk/SolarGridCharging.h"
#include "../Source/Solarwerk/SolarTestBench.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>

namespace
{
using namespace solar;
namespace gd=solar::gridcharge::detail;
namespace sc=solar::storagecycle;

void near(double actual,double expected,int line)
{
    if(std::abs(actual-expected)<=1.e-10) return;
    std::fprintf(stderr,"NightDrawTests.cpp:%d expected %.12g, got %.12g\n",line,expected,actual);
    std::exit(1);
}
#define CHECK_NEAR(actual,expected) near((actual),(expected),__LINE__)

Build roof(int unit=0,int panels=2)
{
    Build b{Site::Tile,1,unit,panels};
    b.resetPose();
    return b;
}

void devices()
{
    const auto hms=roof().inverterNight();
    CHECK_NEAR(hms.watts,.05);
    CHECK_NEAR(hms.upper,1);
    CHECK_NEAR(hms.meanBasis,0);
    CHECK_NEAR(roof(hms400,1).inverterNight().watts,.05);
    CHECK_NEAR(roof(bdm600x).inverterNight().watts,.11);
    CHECK_NEAR(roof(1,4).inverterNight().watts,.05);
    CHECK_NEAR(roof(17,4).inverterNight().watts,.05);
    CHECK_NEAR(roof(18,8).inverterNight().watts,.10);
    CHECK_NEAR(roof(19,6).inverterNight().watts,.10);
    // Replacing a microinverter replaces its draw. Only an AC addition keeps it.
    auto bench=std::make_unique<TestBench>();
    auto home=std::make_unique<Life>();
    Career profile;
    profile.restoreEquipment((1<<Career::hallPass)|(1<<Career::brandPass),-1);
    bench->setLabPasses(profile);
    // One 500 Wp panel also fits the SUN-M60G4 (840 Wp DC maximum).
    bench->open(roof(),Policy::Self,*home,true,0,1,0,1,true);
    struct Sample { const char* key; double w; int basis; };
    const Sample tests[]={{"ez1m",.02,0},{"sunm80g4",.05,0},{"neo800mx",.03,0},
                          {"evt800b",.10,0},{"streammicro",.06,0},{"sunm60g4",.05,2},
                          {"sunm100g4",.05,2},{"sb2pro",0.,0},{"msa2",.05,0}};
    for(const auto& item:tests)
    {
        std::printf("Testing %s\n",item.key);
        int index=1;
        while(index<bench->choices() && bench->option(index)!=deviceCount+labIndex(item.key)) ++index;
        CHECK_NEAR(bench->choose(1,index),1);
        const auto& b=bench->setup(1);
        CHECK_NEAR(b.labModel()!=nullptr,1);
        CHECK_NEAR(b.inverterNight().watts,item.w);
        CHECK_NEAR(b.inverterNight().meanBasis,item.basis);
        CHECK_NEAR(b.spec().storage.nightW,item.w);
    }
}

void gridSlot(const Build& b,double expectedW)
{
    const auto spec=b.spec();
    const gd::System sys(spec,gridcharge::device(b));
    gd::Store soc{};
    gd::Slot slot{};
    for(const double hours:{1.,1./60.})
    {
        slot.hours=hours;
        const auto dark=gd::step(sys,soc,slot,0.,false);
        CHECK_NEAR(dark.own,expectedW*hours);
        CHECK_NEAR(dark.bought,dark.own);
        CHECK_NEAR(dark.sold,0.);
        CHECK_NEAR(dark.gridCharge,0.);
    }
    if(spec.storageWh>0.) return;
    // A non-null levels pointer takes the general dispatch path.
    loadseconds::Spread levels{};
    slot.levels=&levels;
    const auto fine=gd::step(sys,soc,slot,0.,false);
    CHECK_NEAR(fine.own,expectedW/60.);
    CHECK_NEAR(fine.bought,fine.own);
    slot.levels=nullptr;
    slot.load=240.;
    slot.solar=120.;
    const auto light=gd::step(sys,soc,slot,0.,false);
    CHECK_NEAR(light.own,0.);
    CHECK_NEAR(light.bought,2.);
    // Clipped DC still means active PV, even with no AC delivery.
    slot.solar=0.;
    slot.extra=10.;
    CHECK_NEAR(gd::step(sys,soc,slot,0.,false).own,0.);
}

void planning(const Build& b,double watts)
{
    const auto spec=b.spec();
    auto day=energy::production(spec,0,nullptr,energy::Irradiance::Typical,1);
    CHECK_NEAR(day.storage.nightW,watts);
    for(auto& hour:day.h) hour={};
    // 24 hours of darkness must reduce the benefit by the entire night load.
    CHECK_NEAR(energy::dispatch(day,9),-24.*watts*.001);
    for(int h=0;h<24;++h) CHECK_NEAR(day.h[h].grid,energy::homeW(h)+watts);
    day.h[12].pv=20.;
    CHECK_NEAR(energy::dispatch(day,9),(20.-23.*watts)*.001);
    CHECK_NEAR(day.h[12].grid,energy::homeW(12)-20.);
    energy::MinuteDay minutes{};
    std::vector<energy::Flow> flows;
    minutes[720].pv=20.;
    CHECK_NEAR(energy::dispatchMinutes(day,9,minutes,flows),(20.-1439.*watts)/60000.);
    CHECK_NEAR(flows[719].grid,energy::homeW(11)+watts);
    CHECK_NEAR(flows[720].grid,energy::homeW(12)-20.);
    CHECK_NEAR(flows[721].grid,energy::homeW(12)+watts);
}

double oneMinute(const Build& b,double watts)
{
    auto sim=std::make_unique<Life>();
    sim->begin(b,Policy::Direct,2027,1,1,0.);
    sim->autoEvents=false;
    CHECK_NEAR(sim->ownDrawWh,0.);
    sim->advance(b,Policy::Direct,1./60.);
    CHECK_NEAR(sim->total.pv,0.);
    CHECK_NEAR(sim->ownDrawWh,watts/60.);
    CHECK_NEAR(sim->total.load,sim->total.gridIn);
    return sim->total.gridIn;
}

void drawControls()
{
    const auto base=roof();
    auto pair=roof(1,4);
    pair.balconyUnit=0;
    pair.balconyPanels=2;
    auto ac=roof(1,4);
    ac.acStore=1; // One SolarFlow 2400 AC with its included AB3000X.
    const auto hybrid=roof(2,4);
    CHECK_NEAR(ac.spec().storage.restW,3.6);
    CHECK_NEAR(hybrid.inverterNight().watts,0.);
    CHECK_NEAR(pair.spec().storage.nightW,.05);
    CHECK_NEAR(pair.spec().balcony->storage.nightW,.05);
    gridSlot(ac,3.6+.05);
    gridSlot(hybrid,hybrid.spec().storage.restW);
    sc::setOwnDrawEnabled(false);
    CHECK_NEAR(base.spec().storage.nightW,0.);
    CHECK_NEAR(pair.spec().balcony->storage.nightW,0.);
    gridSlot(ac,0.);
    gridSlot(base,0.);
    planning(base,0.);
    const double without=oneMinute(base,0.),withoutPair=oneMinute(pair,0.);
    auto live=std::make_unique<Life>();
    live->begin(base,Policy::Direct,2027,1,1,0.);
    live->advance(base,Policy::Direct,1./60.);
    CHECK_NEAR(live->ownDrawWh,0.);
    sc::setOwnDrawEnabled(true);
    live->advance(base,Policy::Direct,1./60.);
    CHECK_NEAR(live->ownDrawWh,.05/60.);
    sc::setOwnDrawEnabled(false);
    live->advance(base,Policy::Direct,1./60.);
    CHECK_NEAR(live->ownDrawWh,.05/60.);
    sc::setOwnDrawEnabled(true);
    gridSlot(base,.05);
    planning(base,.05);
    // Compare with the same household: gridIn is kWh, ownDrawWh is Wh.
    CHECK_NEAR(oneMinute(base,.05)-without,.05/60000.);
    CHECK_NEAR(oneMinute(pair,.10)-withoutPair,.10/60000.);
    oneMinute(ac,3.6+.05);
    oneMinute(hybrid,hybrid.spec().storage.restW);
}
#undef CHECK_NEAR
}

int main()
{
    const bool saved=sc::ownDrawEnabled();
    sc::setOwnDrawEnabled(true);
    drawControls();
    devices();
    sc::setOwnDrawEnabled(saved);
    std::puts("Night draw: inverter selection, grid slots, planning, live minutes and own-draw switch passed.");
}
