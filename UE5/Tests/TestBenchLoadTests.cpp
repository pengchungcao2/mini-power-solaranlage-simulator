#include "../Source/Solarwerk/SolarTestBench.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <set>

using namespace solar;
namespace {
void near(double a,double b)
{
    if(std::abs(a-b)>1.e-6) std::fprintf(stderr,"expected %.10f, got %.10f\n",b,a);
    assert(std::abs(a-b)<1.e-6);
}
std::vector<TestBench::Load> rows(const TestBench& test)
{
    std::vector<TestBench::Load> result;
    for(int i=0;i<test.loadCount();++i) result.push_back(test.loadAt(i));
    return result;
}
int box(const TestBench& test)
{
    for(int i=0;i<test.loadCount();++i) if(test.loadAt(i).wallbox) return i;
    assert(false);
    return -1;
}
void check(const TestBench& test,double demand)
{
    for(int i=0;i<3;++i)
    {
        const auto& c=test.columns[i];
        const auto& home=test.live(i);
        near(c.demand,demand);
        near(c.used+c.imported+c.unmet,demand);
        near(c.gridCost,home.total.gridCost());
        near(c.saved+c.gridCost,(demand-c.unmet)*Life::tariff+
             home.ev.total.input*(home.ev.rate(Life::tariff)-Life::tariff));
        double bars=0.;
        for(int j=0;j<test.slices();++j) bars+=c.grid[j]+c.local[j];
        near(bars+c.unmet,demand);
    }
}
void independentBalcony()
{
    Build b{Site::Tile,1,2,4};
    b.resetPose();
    b.balconyUnit=3;
    b.balconyPanels=2;
    b.sharedStore=1;
    Life home;
    home.begin(b,Policy::Self,2027,6,15,4.);
    home.autoEvents=false;
    home.advance(b,Policy::Self,12.);
    assert(home.stored>0.);
    TestBench test;
    test.open(b,Policy::Self,home,false,4);
    assert(test.columns[0].ac==1600 && test.columns[0].wh==b.totalStorage());
    near(test.columns[0].startWh,home.stored);
    assert(test.restart(2027,1,1,0.));
    for(int i=0;i<3;++i) near(test.live().auxStored(i),home.auxStored(i));
    test.finish();
    check(test,test.columns[0].demand);
    assert(test.cycle(1,1));
    const auto& variant=test.setup(1);
    assert(variant.balconyUnit==b.balconyUnit && variant.sharedStore==b.sharedStore);
    near(test.columns[1].wh,variant.totalStorage());
    near(test.live(1).stored,test.columns[1].startWh+test.live(1).acceptedWh-test.live(1).withdrawnWh);
}
void catalogueLoads()
{
    Build b{Site::Garden,0,0,2};
    Life home;
    home.begin(b,Policy::Self,2028,1,1,0.);
    home.autoEvents=false;
    TestBench test;
    assert(!test.setLoad(0,-1,0,0) && !test.resetLoads());
    test.open(b,Policy::Self,home,false,4);
    assert(test.loadCount()==82 && !test.loadsChanged());
    assert(test.period(1) && test.cycle(1,1) && test.cycle(2,-1));
    test.finish();
    const double original=test.columns[0].demand;
    const auto initial=rows(test);
    auto plan=initial;
    std::set<int> types;
    for(int i=0;i<81;++i)
    {
        const auto& a=initial[i];
        assert(a.kind>=0 && !a.ev && a.watts==catalogue[a.kind].watts);
        assert(a.extra==(i>=home.installed));
        if(a.extra) assert(!a.enabled());
        assert(types.insert(a.kind).second && a==test.originalLoadAt(i));
        plan[i].mode=-1;
    }
    assert(types.size()==81 && plan.back().ev && !plan.back().enabled());
    assert(test.setLoads(plan) && test.loadsChanged());
    const double empty=test.columns[0].demand;
    check(test,empty);
    for(int i=0;i<81;++i)
    {
        assert(test.setLoad(i,0,23*60+37,23));
        assert(test.loadAt(i).duration()==46);
        check(test,empty+plan[i].watts*46./60000.);
        assert(test.setLoad(i,1,0,0));
        check(test,empty+plan[i].watts*.024);
        assert(test.setLoad(i,-1,0,0));
        check(test,empty);
        assert(test.finished() && test.paused && test.live().installed==home.installed);
    }
    assert(test.resetLoads() && !test.loadsChanged() && rows(test)==initial);
    check(test,original);
    assert(!test.setLoad(-1,0,0,1) && !test.setLoad(test.loadCount(),0,0,1));
    assert(!test.setLoad(0,2,0,1) && !test.setLoad(0,0,-1,1) && !test.setLoad(0,0,1,1440));
    plan.back().end=1440;
    assert(!test.setLoads(plan) && rows(test)==initial);
    assert(!test.setLoads(initial) && !test.resetLoads());
    assert(home.total.load==0. && home.apps[0].mode==0 && !home.ev.cfg.enabled);
    std::puts("81/81 powered models: separate midnight, always-on and disabled runs on A/B/C.");
}
void duplicatesAndYear()
{
    Build b{Site::Garden,0,0,2};
    Life home;
    home.begin(b,Policy::Self,2028,1,1,0.);
    home.autoEvents=false;
    while(home.installed<roomCapacity) home.apps[home.installed++]=RoomDevice(2);
    home.apps[home.installed-1].watts=999;
    home.furnishings=1;
    home.apps[home.installed]=RoomDevice(9);
    TestBench test;
    test.open(b,Policy::Self,home,false,4);
    assert(test.loadCount()==82+roomCapacity-roomDefaults);
    assert(test.live().furnishings==1 && test.loadAt(roomCapacity-1).watts==999);
    assert(test.period(365) && test.cycle(1,1) && test.cycle(2,-1));
    test.finish();
    assert(test.elapsed==366.*24.);
    const double before=test.columns[0].demand;
    auto plan=rows(test);
    double daily=0.;
    for(int i=0;i<test.loadCount()-1;++i)
    {
        auto& a=plan[i];
        a.mode=0;
        a.start=1439-i;
        a.end=4+i;
        daily+=a.watts*(5.+2.*i)/60000.;
    }
    assert(test.setLoads(plan));
    assert(test.live().installed==roomCapacity && test.live().furnishings==1);
    assert(test.live().apps[2].startMinute!=test.live().apps[roomCapacity-1].startMinute);
    check(test,366.*(home.backgroundKWh()/365.+daily));
    near(test.live().scheduledKWh(),home.backgroundKWh()+daily*365.);
    assert(test.resetLoads());
    check(test,before);
    assert(test.setLoads(plan) && test.restart(2027,1,1,0.));
    assert(test.loadsChanged() && test.horizon()==365.*24.);
    test.finish();
    check(test,home.backgroundKWh()+365.*daily);
    assert(home.total.load==0. && home.apps[roomCapacity-1].watts==999 && home.apps[roomCapacity].furniture());
    std::puts("365/366-day ledgers: 24 installed slots with duplicates plus every remaining type, furniture excluded.");
}
void carAndTariff()
{
    Build b{Site::Garden,0,0,2};
    Life home;
    home.begin(b,Policy::Self,2028,1,1,20.);
    home.autoEvents=false;
    EVConfig cfg;
    cfg.enabled=true; cfg.mode=EVMode::Cheap; cfg.days=7;
    cfg.initial=20.; cfg.target=100.; cfg.limit=2000;
    cfg.cheapFrom=22*60+30; cfg.cheapTo=5*60+30; cfg.cheapRate=.17;
    assert(home.setEV(cfg));
    TestBench test;
    test.open(b,Policy::Self,home,false,4);
    const int ev=test.loadCount()-1,wall=box(test);
    assert(test.loadAt(ev).enabled() && test.loadAt(wall).blocked);
    assert(test.period(1) && test.cycle(1,1) && test.cycle(2,-1));
    test.finish();
    const auto original=test.columns[0];
    assert(test.setLoad(ev,-1,0,0));
    const double normal=test.columns[0].demand;
    assert(test.setLoad(wall,0,0,60));
    check(test,normal+11.);
    assert(test.setLoad(ev,0,23*60+37,6*60+23));
    const double charged=2.*(5.*60.+30.+23.)/60.;
    check(test,normal+charged);
    for(int i=0;i<3;++i){
        const auto& car=test.live(i).ev;
        near(car.total.input,charged);
        near(car.total.cost,car.total.grid*.17);
        near(car.stored,12.+charged*.9-7.2);
        assert(car.total.trips==1 && test.loadAt(wall).blocked);
    }
    assert(test.setLoad(ev,0,10*60,11*60));
    check(test,normal);
    assert(test.resetLoads());
    check(test,original.demand);
    near(test.columns[0].gridCost,original.gridCost);
    assert(test.setLoad(ev,-1,0,0) && test.restart(2028,1,1,7.5));
    assert(test.live().ev.total.trips==0 && !test.live().ev.cfg.enabled);
    assert(test.resetLoads() && test.live().ev.total.trips==1);
    assert(test.restart(2028,1,1,20.) && test.period(365));
    assert(test.setLoad(ev,0,23*60+37,6*60+23));
    test.finish();
    check(test,normal*366.+test.live().ev.total.input);
    assert(test.live().ev.total.trips==366);
    near(home.ev.stored,12.);
    assert(home.ev.total.input==0. && home.ev.cfg.enabled);
    std::puts("EV: timed and all-day, tariff intersection across midnight, optional wallbox, 366 departures, reset.");
}
void reserveAndDemo()
{
    Build b{Site::Garden,0,0,2};
    Life home;
    home.begin(b,Policy::Self,2027,1,3,20.);
    home.autoEvents=false;
    EVConfig cfg;
    cfg.enabled=true; cfg.mode=EVMode::Reserve;
    assert(home.setEV(cfg));
    TestBench test;
    test.open(b,Policy::Self,home,false,4);
    const int ev=test.loadCount()-1;
    test.advance(2.);
    assert(test.toggle()==false && test.paused);
    near(test.live().ev.total.input,0.);
    assert(test.setLoad(ev,0,20*60+17,21*60+17));
    near(test.live().ev.total.input,3.68);
    assert(test.elapsed==2. && test.paused);
    const double prior=test.live().ev.stored;
    assert(test.setLoad(ev,-1,0,0) && test.setLoad(ev,0,20*60+17,21*60+17));
    near(test.live().ev.stored,prior);
    test.open(b,Policy::Self,home,true,4);
    assert(!test.loadsChanged() && !test.loadAt(ev).enabled());
    assert(test.setLoad(ev,0,1260,100) && test.setLoad(1,0,899,927));
    test.open(b,Policy::Self,home,true,4,12,1,365,false,true);
    assert(test.loadAt(ev).duration()==280 && test.loadAt(1).duration()==28 && test.loadsChanged());
    test.open(b,Policy::Self,home,true,4);
    assert(!test.loadsChanged() && !test.loadAt(ev).enabled());
    std::puts("Reserve deadline, paused replay, no energy gifts on toggles, demo edits persist only within one session.");
}
}
int main()
{
    // These checks follow the installation's exact trace: no ageing of storage or modules.
    solar::TestBench::agingDefault=false;

    // The reference figures below describe conversion alone. The storage's
    // own draw has its own test, StandbyTests.
    solar::storagecycle::setOwnDrawEnabled(false);
    catalogueLoads();
    duplicatesAndYear();
    carAndTariff();
    reserveAndDemo();
    independentBalcony();
    std::puts("PASS: 5 shared load suites.");
}
