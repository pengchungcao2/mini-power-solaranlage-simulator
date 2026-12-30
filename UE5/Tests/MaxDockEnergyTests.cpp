#include "../Source/Solarwerk/SolarEconomics.h"
#include "../Source/Solarwerk/SolarGridCharging.h"
#include "../Source/Solarwerk/SolarTariffPlan.h"
#include <cassert>
#include <cstdio>
#include <memory>

namespace
{
using namespace solar;
void near(double a,double b)
{
    if(std::abs(a-b)>1.e-6) std::fprintf(stderr,"%.10f vs %.10f\n",a,b);
    assert(std::abs(a-b)<=1.e-6);
}

Build roof(int count)
{
    Build b{Site::Tile,1,4,count};
    b.fitMeter();
    b.resetPose();
    return b;
}
Build linked(Build b)
{
    b.peer=solarbankMaxUnit;
    b.dock=0;
    return b;
}

void originalPanels()
{
    for(int count:{1,2,4,6,8,12})
    {
        auto b=roof(count);
        if(count>1) std::swap(b.lines[0].port,b.lines[count-1].port);
        if(count==6) { b.pack=2; b.packs=1; }
        const auto joined=linked(b);
        assert(joined.systemOK() && joined.maxDocked() && joined.paired());
        assert(joined.stationCount()==2 && joined.pvStations()==1);
        assert(joined.stationInputs(0)==4 && joined.stationInputs(1)==0);
        assert(!joined.solarbankMax() && !joined.stringInverter());
        assert(joined.stationPackCapacity(1,bp7000Pack)==0);
        assert(joined.meterId==b.meterId && joined.validMeter());
        near(joined.storage(),b.storage()+7000.);
        near(joined.stationWh(1),7000.);
        near(joined.acLimitW(),800.);
        near(joined.householdLimitW(),800.);
        near(joined.pvLimitW(),b.pvLimitW());
        assert(joined.householdWp()==b.householdWp());
        const auto old=b.spec();
        const auto current=joined.spec();
        near(current.storageWh,b.storage()+7000.);
        near(current.dcInputW,5000.);
        near(current.dcChargeW,2500.);
        near(current.acLimitW,800.);
        near(current.busLimitW(),800.);
        near(current.backupLimitW,old.backupLimitW);
        assert(current.inputs==old.inputs && current.inputs.groups==std::min(count,4));
        for(int i=0;i<count;++i)
        {
            assert(joined.stationFor(i)==0 && joined.unitFor(i)==4);
            assert(joined.inputFor(i)==b.inputFor(i));
            const auto port=routing::solixPort(joined,i);
            assert(port.model==4 && port.pin==b.inputFor(i));
        }
        for(int g=0;g<current.inputs.groups;++g)
            assert(current.inputs.id(g)=="sb4pro" && current.inputs.station(g)==0);
        // Same weather, same array and clipping before any battery action.
        for(int m:{0,5,11})
        {
            const auto a=energy::production(old,m,nullptr,energy::Irradiance::Typical,16);
            const auto d=energy::production(current,m,nullptr,energy::Irradiance::Typical,16);
            for(int h=0;h<24;++h)
            {
                near(a.h[h].pv,d.h[h].pv);
                near(a.h[h].captureW,d.h[h].captureW);
            }
        }
        const auto& profile=current.storage;
        assert(profile.count==2);
        assert(profile.pathFor(0)==storagecycle::Path::DirectPV);
        assert(profile.pathFor(1)==storagecycle::Path::AC);
        near(profile.share[0],b.storage()/joined.storage());
        near(profile.share[1],7000./joined.storage());
        near(storagecycle::roundTrip(profile,100.),
             .770*profile.share[0]+profile.device[1]->low*profile.share[1]);
        near(storagecycle::nominalCycle(profile),
             .843*profile.share[0]+profile.device[1]->ac*profile.share[1]);
        near(economics::equipmentCents(joined)-economics::equipmentCents(b),
             devicePrices[solarbankMaxUnit]+interconnects[0].cents);
    }
}

void constraints()
{
    const auto joined=linked(roof(4));
    auto b=joined;
    b.peerPack=bp7000Pack;
    b.peerPacks=1;
    assert(!b.systemOK());
    b=joined;
    b.third=2;
    assert(!b.systemOK());
    b=joined;
    b.dock=1;
    assert(!b.systemOK());
    b=joined;
    b.directStations=true;
    assert(!b.systemOK());
    b=joined;
    b.unit=2;
    assert(!b.systemOK());
    b=joined;
    b.peer=2;
    assert(b.systemOK() && !b.maxDocked() && b.pvStations()==2);
    for(int i=0;i<b.count;++i)
        assert(b.stationFor(i)==i%2 && b.inputFor(i)==i/2);
    b.third=solarbankMaxUnit;
    assert(!b.systemOK());
    b=roof(12);
    b.unit=solarbankMaxUnit;
    assert(b.solarbankMax() && !b.maxDocked());
    near(b.spec().dcInputW,maxbank::maxPV);
    b=joined;
    b.balconyUnit=3;
    b.balconyPanels=2;
    b.sharedStore=1;
    near(b.householdLimitW(),1600.);
    near(b.spec().totalWh(),b.totalStorage());
    near(b.spec().acLimitW,800.);
    near(b.spec().balcony->acLimitW,800.);
}

void dispatch()
{
    using namespace gridcharge;
    namespace gd=gridcharge::detail;
    const auto mix=linked(roof(4));
    const auto one=roof(4);
    auto twins=mix;
    twins.unit=twins.peer=2;
    assert(mix.storageChargeW()==6000. && mix.storageDischargeW()==6000.);
    assert(twins.storageChargeW()==2400. && twins.storageDischargeW()==2400.);
    const auto spec=mix.spec();
    const auto& p=spec.storage;
    const auto pv=[&](double stored,double extra,double surplus) {
        return storagecycle::dispatch(p,26.,.95,spec.dcChargeW,800.,surplus+extra,0.,{stored,extra});
    };
    near(pv(0.,3000.,0.).chargeW,2500.);
    near(pv(0.,3000.,500.).chargeW,3000.);
    const double filled=5024.+.1*7000.;
    near(pv(5024.,3000.,0.).chargeW,2500.);
    near(pv(filled,3000.,0.).chargeW,0.);
    near(pv(filled,3000.,500.).chargeW,500.);
    near(pv(filled,3000.,500.).captureW,0.);
    near(pv(12024.,1000.,500.).chargeW,0.);
    const auto light=storagecycle::dispatch(p,20.,.95,2500.,800.,0.,200.,{3200.});
    const auto single=storagecycle::dispatch(one.spec().storage,20.,.95,2500.,800.,0.,200.);
    near(light.outLeg,single.outLeg);
    const gd::Slot cheap{12,.05,0.,0.,0.,26.};
    const gd::Slot dear{19,.55,8000.,0.,0.,26.};
    for(const Build* b:{static_cast<const Build*>(&twins),&mix})
    {
        for(const bool boost:{false,true,false})
        {
            powercontrol::set(0,0,boost);
            const auto s=b->spec();
            const auto d=device(*b);
            gd::System sys(s,d);
            const double watts=boost?b->dockChargeW():800.;
            near(s.acLimitW,800.);
            near(d.chargeW,watts);
            gd::Store stock;
            near(gd::step(sys,stock,cheap,0.,false).gridCharge,0.);
            const auto buy=gd::step(sys,stock,cheap,sys.cap,false);
            near(buy.gridCharge,watts);
            const auto second=gd::step(sys,stock,cheap,sys.cap,false);
            assert(second.gridCharge<=watts+1.e-6);
            const auto sell=gd::step(sys,stock,dear,0.,false);
            near(sell.output,watts);
            near(sell.bought,dear.load-watts);
            near(sell.sold,0.);
            near(buy.added+second.added,stock.level()+sell.taken);
            assert(sys.gridPoint(-30.,6000.,6000.).chargeW==0.);
            std::printf("Dock %.0f W, boost %d, cheap charge %.0f W, expensive discharge %.0f W\n",
                b->dockChargeW(),int(boost),buy.gridCharge,sell.output);
        }
    }
    // The automatic price scheduler must really buy into cheap hours
    // and serve a large expensive load, not just report a higher limit.
    auto year=std::make_unique<tariff::Input>();
    for(int i=0;i<8760;++i)
    {
        year->slots[i]={i%24,i<2?.05:.55,i==2?8000.:0.,0.,0.,26.};
        year->dayIndex[i]=short(i/24);
        year->expected[i]=26.;
    }
    for(bool boost:{false,true})
    {
        powercontrol::set(0,0,boost);
        const auto array=twins.spec();
        gd::System smart(array,device(twins));
        tariff::Row report;
        tariff::run(smart,*year,tariff::Strategy::Smart,{},report,3);
        std::printf("Smart tariff, boost %d, %.3f kWh purchased to store, %.3f kWh delivered\n",
            int(boost),report.energy.gridChargeKWh,report.energy.outputKWh);
        assert(report.energy.gridChargeKWh>0.);
        assert(report.energy.outputKWh>(boost?2.:.6));
        assert(report.energy.outputKWh<=(boost?2.4:.8)+1.e-6);
    }
    powercontrol::set(200,350,true);
    const auto limit=mix.spec();
    gd::System sys(limit,device(mix));
    near(sys.gridW,200.);
    near(sys.outW,350.);
    gd::Store soc{2000.,0.};
    near(gd::step(sys,soc,cheap,sys.cap,false).gridCharge,200.);
    near(gd::step(sys,soc,dear,0.,false).output,350.);
    near(storagecycle::dispatch(limit.storage,26.,.95,2500.,800.,1400.,0.,{1500.,1200.}).chargeW,200.);
    const auto spill=storagecycle::dispatch(limit.storage,26.,.95,2500.,800.,1400.,0.,{filled,1200.});
    near(spill.chargeW,200.);
    near(spill.captureW,0.);
    const auto basic=one.spec();
    gd::System singleSystem(basic,device(one));
    near(singleSystem.gridPoint(18.,2500.,0.).chargeW,200.);
    near(singleSystem.gridPoint(5.,0.,800.).dischargeW,350.);
    auto pair=mix;
    pair.balconyUnit=3;
    pair.balconyPanels=2;
    pair.sharedStore=1;
    auto joint=std::make_unique<energy::SharedMeter>();
    joint->configure(pair.spec(),8000.);
    joint->sun[0]=joint->sun[1]=750.;
    joint->prepare(26.,.1,true);
    const auto in=joint->at(0.);
    near(in.charge[0]+in.charge[1]+in.charge[2],200.);
    joint->sun[0]=joint->sun[1]=0.;
    const auto out=joint->at(1700.);
    near(out.discharge[0]+out.discharge[1]+out.discharge[2],350.);
    assert(!device(pair).supported);
    powercontrol::set(0,0,false);
}

void operation()
{
    const auto base=roof(4);
    const auto joined=linked(base);
    auto h=std::make_unique<Life>();
    h->begin(base,Policy::Self,2027,6,15,4.);
    h->autoEvents=false;
    h->advance(base,Policy::Self,10.);
    const double before=h->stored;
    assert(before>0.);
    h->commissionUpgrade(joined);
    near(h->stored,before);
    h->advance(joined,Policy::Self,48.);
    near(h->stored,h->acceptedWh-h->withdrawnWh);
    assert(h->stored<=joined.storage());
    for(const Build* b:{&base,&joined})
    {
        h->begin(*b,Policy::Self,2027,1,1,0.);
        h->autoEvents=false;
        h->advance(*b,Policy::Self,8760.);
        const auto& t=h->total;
        near(t.pv+t.gridIn+t.discharge,t.load+t.charge+t.gridOut);
        near(t.euro()+t.gridCost(),(t.load-h->ownDrawWh*.001)*Life::tariff);
        near(h->stored,h->acceptedWh-h->withdrawnWh);
        std::printf("4 x 480 W, %.0f Wh, %.0f W AC: bought %.2f kWh, bill %.2f EUR\n",
            b->storage(),b->acLimitW(),t.gridIn,t.gridCost());
    }
}
}
int main()
{
    originalPanels();
    constraints();
    dispatch();
    operation();
    std::puts("MAX Power Dock OK: retained PV assignments, no extra array, common storage and 800 W cap");
    return 0;
}
