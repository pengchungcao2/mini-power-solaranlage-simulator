// Appliance power levels inside an interval: the parts keep the catalogue
// mean, the spread agrees with a second-by-second run of the same parts, and a
// household year stays balanced while less of it is covered behind a limit.
#include "../Source/Solarwerk/SolarLife.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>

using namespace solar;
namespace ls=solar::loadseconds;

namespace
{
struct YearSum { double load,pv,used,gridIn,gridOut,charge,discharge,euro; };
YearSum year(Site site,int unit,int count,bool fine,ls::Meter meter=ls::Meter::Balanced)
{
    ls::setEnabled(fine);
    ls::setMeter(meter);
    Build b{site,0,unit,count};
    b.city=0;
    b.resetPose();
    auto sim=std::make_unique<Life>();
    sim->begin(b,Policy::Self,2027,1,1,0.);
    sim->autoEvents=false;
    sim->stored=.1*b.storage();
    sim->advance(b,Policy::Self,365.*24.);
    const auto& t=sim->total;
    assert(sim->year==2028 && sim->month==1 && sim->day==1);
    assert(std::abs(t.load-3200.)<1.e-6);
    assert(std::abs(t.load-t.used-t.gridIn)<1.e-6);
    assert(std::abs(t.pv+t.discharge-t.used-t.charge-t.gridOut)<1.e-6);
    ls::setEnabled(false);
    ls::setMeter(ls::Meter::Balanced);
    return {t.load,t.pv,t.used,t.gridIn,t.gridOut,t.charge,t.discharge,t.euro()};
}
}

int main()
{
    // The sums below describe the household alone. The storage's own draw
    // has its own test, StandbyTests.
    solar::storagecycle::setOwnDrawEnabled(false);
    // Every signature keeps the mean, and its upper level lies above it.
    for(const auto& s:ls::signatures)
    {
        const auto p=ls::part(s.id,480.,0);
        assert(std::abs(p.mean()-480.)<1.e-9);
        assert(p.hi>=480. && p.lo<=480. && p.share>0. && p.share<=1.);
        assert(s.phases==1 || s.phases==3);
    }
    assert(ls::part("tv",90.,4).steady() && ls::part("tv",90.,4).phase==1);
    assert(std::abs(ls::part("fridge",32.,0).hi-96.)<1.e-9);
    assert(ls::part("oven",1450.,5).phase==3);
    for(int h=0;h<24;++h)
    {
        ls::Part b[3];
        const double hourW=.48*energy::homeW(h), dayW=.48*3200000./8760.;
        assert(ls::base(hourW,dayW,b)==3);
        assert(std::abs(b[0].mean()+b[1].mean()+b[2].mean()-hourW)<1.e-9);
        assert(b[1].share<=.85+1.e-9 && b[2].share<.2);
    }

    // The spread of an evening: base, refrigerator, oven, television, lamp.
    ls::Part parts[8];
    int n=ls::base(.48*energy::homeW(18),.48*3200000./8760.,parts);
    parts[n++]=ls::part("fridge",32.,0);
    parts[n++]=ls::part("tv",90.,1);
    parts[n++]=ls::part("lamp",65.,4);
    parts[n++]=ls::part("oven",1450.,5);
    ls::Spread s;
    double mean=0.,total=0.;
    for(int i=0;i<n;++i) { s.add(parts[i]); mean+=parts[i].mean(); }
    for(double x:s.p) total+=x;
    assert(std::abs(total-1.)<1.e-12 && std::abs(s.mean()-mean)<1.e-9 && !s.steady());
    assert(std::abs(s.covered(1.e9)-mean)<1.e-9);
    double last=0.;
    for(double limit=0.;limit<=6000.;limit+=100.)
    {
        const double c=s.covered(limit);
        assert(c>=last-1.e-12 && c<=std::min(mean,limit)+1.e-9);
        last=c;
    }
    // An 800 W source covers clearly less than the mean suggests.
    assert(mean>800. && s.covered(800.)<700.);

    // The same parts second by second over 60 days agree with the spread.
    const std::uint64_t seed=20270101;
    const long long seconds=60ll*86400;
    double sum=0.,under800=0.,under2000=0.,peak=0.;
    for(long long t=0;t<seconds;++t)
    {
        const double w=ls::at(parts,n,seed,t);
        sum+=w;
        under800+=std::min(w,800.);
        under2000+=std::min(w,2000.);
        peak=std::max(peak,w);
    }
    assert(std::abs(sum/seconds-mean)<.01*mean);
    assert(std::abs(under800/seconds-s.covered(800.))<.02*s.covered(800.));
    assert(std::abs(under2000/seconds-s.covered(2000.))<.02*s.covered(2000.));
    assert(peak>=2900.);
    // Fixed seed, same curve. Another seed moves the cycles.
    int differs=0;
    for(long long t=0;t<3600;++t)
    {
        assert(ls::at(parts,n,seed,t)==ls::at(parts,n,seed,t));
        differs+=ls::at(parts,n,seed,t)!=ls::at(parts,n,seed+1,t);
    }
    assert(differs>0);
    // The compressor start shows for one second.
    {
        const auto fridge=ls::part("fridge",32.,0);
        double top=0.;
        int starts=0;
        for(long long t=0;t<86400;++t)
        {
            const double w=ls::at(fridge,seed,t);
            top=std::max(top,w);
            starts+=w>fridge.hi;
        }
        assert(std::abs(top-288.)<1.e-9 && starts==32);
    }

    // A meter that counts each conductor alone leaves two thirds of an even
    // load and every load on the other conductors to the grid.
    ls::Spread own;
    for(int i=0;i<n;++i) own.add(parts[i],ls::Meter::PerPhase);
    assert(std::abs(own.mean()+own.other-mean)<1.e-9 && own.other>.5*mean);

    // Household years in Munich. The plain model and the levelled model use
    // the same demand, weather and equipment.
    std::puts("system,model,load_kWh,PV_kWh,self_kWh,import_kWh,feed_kWh,charge_kWh,discharge_kWh,self_share_of_PV,savings_EUR");
    struct Case { const char* name; Site site; int unit,count; };
    const Case cases[]={
        {"balcony 2 modules, 800 W, no storage",Site::Balcony,0,2},
        {"balcony 2 modules, Solarbank 3 Pro",Site::Balcony,2,2},
        {"balcony 2 modules, SolarFlow 800 Pro",Site::Balcony,3,2},
        {"garden 4 modules, Solarbank 3 Pro",Site::Garden,2,4},
    };
    for(const auto& c:cases)
    {
        const auto plain=year(c.site,c.unit,c.count,false);
        const auto fine=year(c.site,c.unit,c.count,true);
        const auto again=year(c.site,c.unit,c.count,true);
        for(const auto* r:{&plain,&fine})
            std::printf("%s,%s,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.3f,%.2f\n",c.name,r==&plain?"plain":"levels",
                r->load,r->pv,r->used,r->gridIn,r->gridOut,r->charge,r->discharge,(r->used-r->discharge+r->charge)/r->pv,r->euro);
        assert(fine.used==again.used && fine.gridIn==again.gridIn && fine.charge==again.charge);
        assert(std::abs(plain.pv-fine.pv)<1.e-6 || c.unit);
        assert(fine.used<plain.used && fine.gridIn>plain.gridIn);
        assert(fine.used>.6*plain.used);
    }
    {
        const auto net=year(Site::Balcony,0,2,true);
        const auto each=year(Site::Balcony,0,2,true,ls::Meter::PerPhase);
        std::printf("balcony 2 modules, no storage, per-phase meter,levels,%.1f,%.1f,%.1f,%.1f,%.1f,0.0,0.0,%.3f,%.2f\n",
            each.load,each.pv,each.used,each.gridIn,each.gridOut,each.used/each.pv,each.euro);
        assert(each.used<.75*net.used && each.used>.2*net.used);
    }
    std::puts("load seconds: parts, spread, second-by-second run, household years and both meter kinds agree");
}
