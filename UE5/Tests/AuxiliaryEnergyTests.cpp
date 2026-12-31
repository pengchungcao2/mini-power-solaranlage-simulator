#include "../Source/Solarwerk/SolarEconomics.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace solar;
void near(double actual,double expected,double tolerance=1.e-6)
{
    if(std::abs(actual-expected)>tolerance)
        std::fprintf(stderr,"%.10f vs %.10f\n",actual,expected);
    assert(std::abs(actual-expected)<=tolerance);
}

Build roof(int id=2)
{
    Build b{Site::Tile,1,id,4};
    b.resetPose();
    return b;
}

Build combined(int id=2,int second=3,int ac=-1)
{
    auto b=roof(id);
    b.balconyUnit=second;
    b.balconyPanels=second>=0?2:0;
    b.sharedStore=ac;
    return b;
}

void oneMeter()
{
    auto b=combined(1,0);
    const auto s=b.spec();
    assert(s.balcony && s.balcony->count==2 && s.count==4);
    near(s.acLimitW,800.);
    near(s.balcony->acLimitW,800.);
    energy::SharedMeter meter;
    meter.configure(s,0.);
    meter.sun[0]=meter.sun[1]=800.;
    meter.prepare(20.,.1,true);
    near(meter.at(1200.).bought,0.);
    near(meter.at(1800.).bought,200.);
    // P0-04-B. The second inverter supplies 500 W. After the one
    // household consumes 300 W the same 200 W cannot be sold and stored.
    auto surplus=[](bool connected,bool full)
    {
        energy::SharedMeter test;
        const auto array=combined(2,0,connected?1:-1).spec();
        test.configure(array,0.);
        test.sun[1]=500.;
        if(full) test.bank[2].stored=test.bank[2].wh;
        test.prepare(20.,.1,true);
        const auto f=test.at(300.);
        near(f.bought,0.);
        near(f.charge[0]+f.charge[1],0.);
        near(f.charge[2],connected && !full?200.:0.);
        return test.sun[1]-300.-f.charge[2];
    };
    near(surplus(false,false),200.);
    near(surplus(true,false),0.);
    near(surplus(true,true),200.);
    auto row=combined(2,3,1).spec();
    assert(row!=s && row==combined(2,3,1).spec());
    assert(row!=combined(2,7,1).spec() && row!=combined(2,3,2).spec());
    meter.configure(row,0.);
    meter.sun[1]=0.;
    meter.clip[0]=350.;
    meter.prepare(20.,.1,true);
    auto step=meter.at(300.);
    near(step.charge[0],850.);
    near(step.capture[0],350.);
    near(step.charge[1]+step.charge[2],0.);
    meter.bank[0].stored=meter.bank[0].wh;
    meter.prepare(20.,.1,true);
    step=meter.at(300.);
    near(step.charge[0]+step.charge[1],0.);
    near(step.charge[2],500.);
    near(step.capture[0],0.);
    meter.sun[0]=meter.clip[0]=0.;
    meter.sun[1]=650.;
    meter.bank[1].stored=meter.bank[1].wh;
    meter.prepare(20.,.1,true);
    step=meter.at(200.);
    near(step.charge[2],450.);
    meter.bank[2].stored=meter.bank[2].wh;
    meter.sun[1]=0.;
    meter.prepare(20.,.1,true);
    step=meter.at(1750.);
    near(step.discharge[0],800.);
    near(step.discharge[1],800.);
    near(step.discharge[2],0.);
    near(step.bought,150.);
    meter.bank[0].stored=0.;
    meter.prepare(20.,.1,true);
    step=meter.at(1300.);
    near(step.discharge[1],800.);
    near(step.discharge[2],500.);
    near(step.bought,0.);
}

void physicalBalance(const Life& l)
{
    near(l.total.pv+l.total.gridIn+l.total.discharge,
         l.total.load+l.total.charge+l.total.gridOut);
    near(l.total.load,l.total.used+l.total.gridIn);
    near(l.total.euro()+l.total.gridCost(),(l.total.load-l.ownDrawWh*.001)*Life::tariff);
    near(l.stored,l.auxStored(0)+l.auxStored(1)+l.auxStored(2));
    near(l.stored,l.acceptedWh-l.withdrawnWh);
}

void devices()
{
    auto a=roof();
    auto b=combined(2,3,1);
    auto h=std::make_unique<Life>();
    h->begin(a,Policy::Self,2027,6,15,4.);
    h->autoEvents=false;
    h->advance(a,Policy::Self,10.);
    const double original=h->stored;
    assert(original>0.);
    h->commissionUpgrade(b);
    near(h->auxStored(0),original);
    near(h->auxStored(1),0.);
    near(h->auxStored(2),0.);
    assert(h->balconyW()>0.);
    h->advance(b,Policy::Self,48.);
    physicalBalance(*h);
    assert(h->auxStored(1)>0.);
    const auto s=b.spec();
    near(s.totalWh(),b.totalStorage());
    energy::SharedMeter loaded;
    loaded.configure(s,h->stored);
    near(loaded.sum(),h->stored);
    for(const auto& bank:loaded.bank) near(bank.stored/bank.wh,h->stored/s.totalWh());
    const auto before=h->stored;
    h->advance(b,Policy::Direct,12.);
    near(h->stored,before);
    h->isolateUpgrade();
    near(h->pv+h->charge+h->discharge,0.);
    h->advance(b,Policy::Self,12.);
    near(h->stored,before);
    h->commissionUpgrade(b);
    assert(h->trigger(Fault::Trip));
    const auto balcony=h->auxStored(1),rack=h->auxStored(2);
    h->backup=true;
    h->advance(b,Policy::Self,.5);
    near(h->auxStored(1),balcony);
    near(h->auxStored(2),rack);
    auto old=combined(1,3);
    old.acStore=1;
    auto kept=old.spec();
    near(kept.totalWh(),old.totalStorage());
    loaded={};
    loaded.configure(kept,0.);
    near(loaded.bank[0].wh,0.);
    near(loaded.bank[2].wh,acStores[1].wh);
    auto large=combined(12,-1,0);
    near(large.spec().acLimitW,large.installedACW());
    near(large.spec().totalWh(),large.totalStorage());
}

void playback()
{
    loadseconds::setEnabled(true);
    auto b=combined(2,3,1);
    Life fast;
    fast.begin(b,Policy::Self,2027,6,15,0.);
    fast.autoEvents=false;
    Life gradual=fast;
    fast.advance(b,Policy::Self,72.);
    for(int i=0;i<4320;++i) gradual.advance(b,Policy::Self,1./60.);
    near(fast.total.gridCost(),gradual.total.gridCost());
    near(fast.total.pv,gradual.total.pv);
    near(fast.total.used,gradual.total.used);
    for(int i=0;i<3;++i) near(fast.auxStored(i),gradual.auxStored(i));
    physicalBalance(fast);
    physicalBalance(gradual);
}

void year(bool fine)
{
    loadseconds::setEnabled(fine);
    auto g=std::make_unique<Game>();
    g->cfg=roof();
    auto next=combined(2,3,1);
    auto initial=std::make_unique<Life>();
    initial->begin(g->cfg,Policy::Self,2027,1,1,0.);
    initial->autoEvents=false;
    economics::Cache cache;
    auto delta=cache.auxiliary(*g,Policy::Self,*initial,next,123400);
    assert(delta.valid && delta.planned.pv>delta.prior.pv);
    near(delta.billBefore-delta.billAfter,delta.annual);
    near(delta.cost,1234.);
    near(initial->total.load,0.);
    auto direct=std::make_unique<Life>(*initial);
    direct->advance(next,Policy::Self,8760.);
    physicalBalance(*direct);
    near(direct->total.euro(),delta.after);
    near(direct->total.gridCost(),delta.billAfter);
    near(direct->total.pv,delta.planned.pv);
    assert(direct->year==2028 && direct->month==1 && direct->day==1);
    assert(direct->stored<=next.totalStorage());
    auto plain=combined(1,0);
    auto noStore=cache.auxiliary(*g,Policy::Self,*initial,plain,123400);
    assert(noStore.valid && noStore.planned.charge==0. && noStore.planned.discharge==0.);
    auto split=std::make_unique<Life>();
    split->begin(plain.balconySystem(),Policy::Self,2027,1,1,0.);
    split->autoEvents=false;
    split->advance(plain.balconySystem(),Policy::Self,8760.);
    auto base=roof(1);
    initial->advance(base,Policy::Self,8760.);
    near(noStore.planned.pv,initial->total.pv+split->total.pv);
    // One household, two independent microinverters. Count each inverter's
    // own night draw exactly once, not the second household load.
    assert(initial->ownDrawWh>0. && split->ownDrawWh>0.);
    near(noStore.planned.load,initial->total.load+split->ownDrawWh*.001);
    assert(noStore.planned.used<=initial->total.used+split->total.used);
    std::printf("fine=%d one year %.2f -> %.2f EUR, incremental savings %.2f, PV %.1f -> %.1f kWh\n",
        int(fine),delta.billBefore,delta.billAfter,delta.annual,delta.prior.pv,delta.planned.pv);
}
}

int main()
{
    oneMeter();
    devices();
    playback();
    year(false);
    year(true);
    std::puts("AuxiliaryEnergyTests passed");
}
