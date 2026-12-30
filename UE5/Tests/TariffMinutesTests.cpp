#include "../Source/Solarwerk/SolarTariffPlan.h"
#include "../Source/Solarwerk/SolarTestBench.h"
#include <cassert>
#include <cmath>
#include <cstdio>

namespace gc=solar::gridcharge;
namespace gd=solar::gridcharge::detail;

namespace
{
void near(double value,double expected)
{
    if(std::abs(value-expected)>1.e-7)
        std::fprintf(stderr,"received %.12g, expected %.12g\n",value,expected);
    assert(std::abs(value-expected)<1.e-7);
}
void overlap()
{
    // Same 300 Wh of demand and production. Morning sun cannot retroactively
    // supply a load, and the second half of an hour cannot charge a car
    // that has already left the house.
    gd::MinuteLoad load[60]{};
    gd::Reading data[60]{};
    gd::Slot t{10,.4,300.,300.,0.,20.};
    t.schedule=load;
    t.readings=data;
    const solar::energy::ArraySpec bare{};
    const gd::System direct(bare,{});
    gd::Store stock;
    for(int i=0;i<30;++i)
    {
        load[i].watts=600.;
        data[i].light.pv=600.;
    }
    const auto same=gd::settle(direct,stock,t,0.,false);
    near(same.flow.solar,300.);
    near(same.flow.bought,0.);
    near(same.flow.sold,0.);
    for(int i=0;i<30;++i)
    {
        data[i].light.pv=0.;
        data[i+30].light.pv=600.;
        data[i].car=10.;
    }
    const auto early=gd::settle(direct,stock,t,0.,false);
    near(early.flow.solar,300.);
    near(early.flow.bought,300.);
    near(early.flow.sold,300.);
    near(early.car,300.);
    near(early.carSolar,0.);
    gc::Result bill;
    gd::book(bill,direct,t,early.flow,early.car,early.carSolar);
    near(bill.loadKWh,.6);
    near(bill.importKWh,.6);
    near(bill.exportKWh,.3);
    near(bill.costEuro,.24);

    solar::energy::ArraySpec battery;
    battery.storageWh=1000.;
    battery.batteryLeg=.9;
    battery.batteryLimitW=600.;
    const gd::System sys(battery,{true,600.});
    const auto late=gd::settle(sys,stock,t,0.,false);
    near(late.flow.bought,300.);
    near(late.flow.pvCharge,300.);
    near(late.flow.output,0.);
    near(stock.sun,270.);
    stock={};
    for(int i=0;i<30;++i)
    {
        std::swap(data[i],data[i+30]);
        std::swap(load[i],load[i+30]);
    }
    const auto stored=gd::settle(sys,stock,t,0.,false);
    near(stored.maxWh,270.);
    near(stored.flow.output,243.);
    near(stored.flow.bought,57.);
    near(stock.level(),0.);
    for(auto& d:data) d={};
    for(auto& item:load) item={};
    t.solar=t.load=0.;
    const auto cheap=gd::settle(sys,stock,t,90.,true);
    near(cheap.flow.gridCharge,100.);
    near(stock.grid,90.);
    near(cheap.restingMinutes,50.);
    for(auto& item:load) item.watts=600.;
    t.load=600.;
    const auto costly=gd::settle(sys,stock,t,0.,true,40.);
    near(costly.flow.output,36.);
    near(stock.grid,50.);
}

void schedules()
{
    solar::Build b{solar::Site::Flat,1,2,4};
    b.resetPose();
    auto home=std::make_unique<solar::Life>();
    home->begin(b,solar::Policy::Self,2025,1,1,0.);
    auto& a=home->apps[0];
    a.mode=0;
    a.start=23; a.startMinute=59;
    a.end=0; a.endMinute=1;
    a.watts=1800;
    for(int i=1;i<home->installed;++i) home->apps[i].mode=-1;
    for(bool fine:{false,true})
    {
        solar::loadseconds::setEnabled(fine);
        auto loads=std::make_unique<gd::MinuteLoads>();
        loads->prepare(*home);
        near(loads->minute[1439].watts-loads->minute[1438].watts,1800.);
        near(loads->minute[0].watts-loads->minute[1].watts,1800.);
        near(loads->mean[0]-loads->minute[1].watts,30.);
    }
    solar::loadseconds::setEnabled(false);
    solar::EVConfig ev;
    ev.enabled=true;
    ev.mode=solar::EVMode::Immediate;
    ev.leave=7*60+17;
    ev.back=18*60+43;
    assert(home->setEV(ev));
    const auto grid=gc::annual(b,*home);
    const auto tariff=solar::tariff::annual(b,*home,solar::tariff::Plan::Awattar);
    assert(grid.valid && tariff.valid);
    for(int i=0;i<2;++i)
    {
        const auto& g=grid.rows[i];
        const auto& u=tariff.rows[i].energy;
        near(g.importKWh,u.importKWh);
        near(g.exportKWh,u.exportKWh);
        near(g.loadKWh,u.loadKWh);
        near(g.gridChargeKWh,u.gridChargeKWh);
        near(g.pvKWh+g.importKWh,g.loadKWh+g.exportKWh+g.lossKWh+g.netStoredKWh);
        assert(g.loadKWh>home->scheduledKWh()+1000.);
    }
    assert(home->day==1 && home->hour==0.);

    // The test bench can narrow the plug-in window without changing the
    // vehicle's normal trips. Its replay begins with a fresh ledger.
    auto bench=std::make_unique<solar::TestBench>();
    bench->open(b,solar::Policy::Self,*home,false,4);
    assert(bench->setLoad(bench->loadCount()-1,0,20*60+17,20*60+19));
    solar::ElectricVehicle replay;
    assert(replay.startReplay(bench->live().ev));
    replay.sample(2025,1,1,0,20.+16./60.,0.,false);
    near(replay.watts,0.);
    replay.sample(2025,1,1,0,20.+17./60.,0.,false);
    near(replay.watts,ev.maxW());
    replay.sample(2025,1,1,0,20.+19./60.,0.,false);
    near(replay.watts,0.);
}

void dock()
{
    using namespace solar;
    powercontrol::set(0,0,true);
    for(bool mixed:{false,true})
    {
        Build b{Site::Tile,1,mixed?4:2,4};
        b.fitMeter();
        b.resetPose();
        b.peer=mixed?solarbankMaxUnit:2;
        b.dock=0;
        const auto array=b.spec();
        const gd::System sys(array,gc::device(b));
        gd::Store soc;
        assert(array.storage.docked() && sys.gridW>=2400.);
        for(int i=0;i<1440;++i)
        {
            const int h=i/60;
            // The AC input curve permits the full dock rating at 26 °C.
            gd::Slot t{h,.35,i<120?0.:500.+i%19*200.,h>=10 && h<16?650.:0.,0.,26.};
            if(i==1) t.outdoor=24.;
            t.hours=1./60.;
            const auto f=gd::step(sys,soc,t,h<2 || h==12 || h==16?sys.cap:0.,false);
            near(soc.level(),soc.heads[0]+soc.heads[1]);
            assert(soc.heads[0]>=0. && soc.heads[1]>=0.);
            assert(soc.heads[0]<=array.storage.dock[0].wh+1.e-7);
            assert(soc.heads[1]<=array.storage.dock[1].wh+1.e-7);
            if(i==0)
            {
                assert(soc.heads[0]>0. && soc.heads[1]>0.);
                near(f.gridCharge*60.,sys.gridW);
            }
            // Both mixed heads follow the same derating curve at 24 °C.
            if(i==1 && mixed)
                near(f.gridCharge*60.,sys.gridW*.5*(1.+(860.+(1800.-860.)*5./7.)/1800.));
        }
    }
    powercontrol::set(0,0,false);
}
}

int main()
{
    overlap();
    schedules();
    dock();
    std::puts("PASS minute tariff: load overlap, EV, storage order, grid quotas, minute schedules and both annual replays");
}
