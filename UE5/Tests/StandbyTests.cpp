#include "../Source/Solarwerk/SolarLife.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>

namespace
{
using namespace solar;
namespace sc=solar::storagecycle;
void near(double actual,double expected,double tolerance=1.e-9)
{
    if(!(std::abs(actual-expected)<=tolerance)) std::fprintf(stderr,"received %.12g, expected %.12g\n",actual,expected);
    assert(std::abs(actual-expected)<=tolerance);
}
void table()
{
    int n=0;
    for(const auto& d:standby::draws)
    {
        // The optimizer runs on its module and draws nothing at night.
        assert(!d.id.empty() && d.awakeW>0. && (d.restW>0. || d.id=="ts4ao" || d.id=="sb3pro") && (d.restW<=d.awakeW+1.e-12 || d.id=="venuse3"));
        assert(d.gridShare>=0. && d.gridShare<=1. && d.basis<=3);
        near(d.gridW()+d.batteryW(),d.awakeW);
        // One row per ID.
        for(const auto& other:standby::draws) assert(&other==&d || other.id!=d.id);
        ++n;
    }
    assert(n==139);
    // Every storage with a cycle record, every installable device and every
    // expansion pack has its row.
    for(const auto& r:sc::records) assert(standby::find(r.id));
    for(int unit=0;unit<deviceCount;++unit) assert(standby::forUnit(unit));
    for(int pack=0;pack<storagePackCount;++pack) assert(standby::forPack(pack));
    assert(!standby::forUnit(-1) && !standby::forUnit(deviceCount) && !standby::forPack(-1) && !standby::forPack(storagePackCount));
    for(const auto& m:labModels) assert(standby::find(m.key));
    // Readings quoted in the table.
    near(standby::find("hb1920ac")->awakeW,4.39);
    near(standby::find("hb1920ac")->restW,2.84);
    near(standby::find("hms800")->awakeW,.05);
    near(standby::find("bdm600x")->restW,.11);
    near(standby::find("neo800mx")->restW,.03);
    near(standby::find("evt800b")->restW,.10);
    near(standby::find("venuse3")->restW,8.);
    near(standby::find("sf4000mixacplus")->restW,standby::find("sf4000mixacplus")->awakeW);
    near(standby::find("sf800")->gridW(),.1);
    near(standby::find("maxxicharge5v2")->restW,5.);
    near(standby::find("sf800pro")->gridW(),.2);
    near(standby::find("sf800pro2")->batteryW(),4.25);
    near(standby::find("sbmax")->gridW(),16.);
    near(standby::find("venusa")->awakeW,2.1);
    assert(standby::forPack(venusDPack)==standby::find("venusdext"));
    // HTW 2026 p.26: only RCT's per-module increment is transferable.
    for(int id=0;id<storagePackCount;++id)
    {
        if(id==msa2Peer) continue;
        near(standby::forPack(id)->batteryW(),.6);
        assert(standby::forPack(id)->source()==standby::Basis::GroupMean);
    }
    near(sc::find("hallhyper2000")->ac,.7923);
    near(sc::find("hyper2000")->ac,.852);
    near(standby::find("hms4001t")->awakeW,.05);
    near(standby::find("sf2400ac")->batteryW(),3.6);
    near(standby::find("sf2400ac4")->batteryW(),3.6+3.*.6);
    assert(standby::find("sf2400ac4")->source()==standby::Basis::GroupMean);
    assert(!standby::find("sf2400ac5"));
    near(standby::find("streammicro")->restW,.06);
    for(const char* id:{"sunm60g4","sunm100g4"}){
        assert(standby::find(id)->source()==standby::Basis::BrandMean);
        near(standby::find(id)->restW,standby::find("sunm80g4")->restW);
    }
    assert(standby::trialExpansion("sf1600acplus")==standby::find("ab2000x"));
    near(standby::find("sun2000map0")->awakeW,5.5);
    assert(standby::find("sf800plus")->source()==standby::Basis::Reading);
    assert(standby::find("conowcbe2000pro")->source()==standby::Basis::DataSheet);
    assert(standby::find("sbmax")->source()==standby::Basis::Reading);
    assert(standby::find("us5000c")->source()==standby::Basis::GroupMean);
}
void smallLoad()
{
    // Unchanged at and above the lowest test point and without a draw.
    near(standby::smallLoadLeg(.9,7.,200.),.9);
    near(standby::smallLoadLeg(.9,7.,800.),.9);
    near(standby::smallLoadLeg(.9,0.,50.),.9);
    // Continuous at the test floor, falling towards small outputs.
    near(standby::smallLoadLeg(.9,7.,199.999),.9,1.e-6);
    const double at100=standby::smallLoadLeg(.9,7.,100.),at50=standby::smallLoadLeg(.9,7.,50.);
    assert(at100<.9 && at50<at100 && at50>.5);
    // 200/.9 = 222.2 W from the cells, 7 W of it fixed. At 50 W output the
    // cells give 50*215.2/200 + 7 = 60.8 W.
    near(at50,50./(50.*(200./.9-7.)/200.+7.));
    // A draw larger than the whole test loss leaves the reading alone.
    near(standby::smallLoadLeg(.99,7.,50.),.99);
}
Build house(int unit,int acStore=-1,int pack=-1,int packs=0)
{
    Build b{Site::Flat,1,acStore>=0?1:unit,4};
    b.city=0;
    if(acStore>=0) b.acStore=acStore;
    if(packs>0) { b.pack=pack; b.packs=packs; }
    b.resetPose();
    return b;
}
void profiles()
{
    sc::setOwnDrawEnabled(true);
    const auto bank=sc::forBuild(house(2));
    assert(bank.count==1);
    near(bank.awakeW,8.6);
    near(bank.restW,0.);
    near(bank.awakeGridW,8.6);
    // One expansion pack more.
    const auto stacked=sc::forBuild(house(2,-1,1,1));
    near(stacked.awakeW,8.6+standby::find("bp2700")->awakeW);
    near(stacked.restW,standby::find("bp2700")->restW);
    // AC appliance beside an unchanged microinverter.
    near(sc::forBuild(house(1,0)).awakeW,5.75);
    // A tower without a cycle record keeps the generic legs and its own draw.
    const auto tower=sc::forBuild(house(28));
    assert(tower.count==0);
    near(tower.awakeW,55.5);
    near(tower.restW,20.5);
    // No storage, no profile.
    const auto none=sc::forBuild(house(0));
    assert(none.count==0 && none.awakeW==0.);
    // The switch for comparisons removes the draw and nothing else.
    sc::setOwnDrawEnabled(false);
    const auto plain=sc::forBuild(house(2));
    assert(plain.count==1 && plain.awakeW==0. && plain.restW==0.);
    assert(sc::forBuild(house(28))==sc::Profile{});
    sc::setOwnDrawEnabled(true);
    // Small outputs lose more, the test range stays as measured.
    const double at800=sc::outputLeg(bank,800.),at200=sc::outputLeg(bank,200.);
    const double at100=sc::outputLeg(bank,100.),at50=sc::outputLeg(bank,50.);
    assert(at800>0. && at800<=1. && at200>0. && at100<at200 && at50<at100);
    near(at200,sc::outputLeg(plain,200.),1.e-12);
    near(at800,sc::outputLeg(plain,800.),1.e-12);
    // Awake while charge is left, at rest on the floor.
    near(sc::idleW(bank,false),bank.awakeW);
    near(sc::idleW(bank,true),bank.restW);
    near(sc::idleW(plain,false),0.);
}
struct Outcome { double load,used,gridIn,euro,own,discharge; };
Outcome year(int unit,bool own)
{
    sc::setOwnDrawEnabled(own);
    const Build b=house(unit);
    auto sim=std::make_unique<Life>();
    sim->begin(b,Policy::Self,2027,1,1,0.);
    sim->autoEvents=false;
    const double initialWh=.1*b.storage();
    sim->stored=initialWh;
    sim->advance(b,Policy::Self,365.*24.);
    const auto& t=sim->total;
    // The ledger still closes. The own draw is metered as load.
    near(t.load-t.used-t.gridIn,0.,1.e-7);
    near(t.pv+t.discharge-t.used-t.charge-t.gridOut,0.,1.e-7);
    near(t.load,3200.+sim->ownDrawWh*.001,1.e-6);
    near(initialWh+sim->acceptedWh-sim->withdrawnWh-sim->stored,0.,1.e-6);
    sc::setOwnDrawEnabled(true);
    return {t.load,t.used,t.gridIn,t.euro(),sim->ownDrawWh,t.discharge};
}
void live()
{
    const auto with=year(5,true),without=year(5,false);
    assert(without.own==0.);
    near(without.load,3200.,1.e-6);
    // HiBattery 4020 X: 7.5 W from the socket whenever nothing flows.
    assert(with.own>10000. && with.own<50000.);
    assert(with.gridIn>without.gridIn+10.);
    // The benefit falls by the value of what the unit bought for itself.
    assert(with.euro<without.euro-3. && with.euro>without.euro-30.);
    std::printf("HiBattery 4020 X, one year: own draw %.1f kWh, purchase %.1f -> %.1f kWh, benefit %.2f -> %.2f EUR\n",
        with.own*.001,without.gridIn,with.gridIn,without.euro,with.euro);
}
void annual()
{
    // The planning year books the same idle steps.
    sc::setOwnDrawEnabled(false);
    const Build before=house(5);
    const double plain=before.forecast().usedKWh[9];
    sc::setOwnDrawEnabled(true);
    const Build after=house(5);
    const double net=after.forecast().usedKWh[9];
    assert(plain>0. && net<plain-5. && net>plain-80.);
    std::printf("Planning year, self profile: %.1f -> %.1f kWh net of the storage's own purchase\n",plain,net);
}
}
int main()
{
    table();
    smallLoad();
    profiles();
    live();
    annual();
    std::puts("Standby: 139 rows, small-load leg, profiles, live ledger and planning year OK.");
}
