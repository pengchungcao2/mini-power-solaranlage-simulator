#include "../Source/Solarwerk/SolarLife.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
using namespace solar;
constexpr auto self=Policy::Self;
int checks=0;
void near(double a,double b,double tol=1.e-7)
{
    if(!(std::abs(a-b)<=tol)) std::fprintf(stderr,"expected %.12f, got %.12f\n",b,a);
    assert(std::abs(a-b)<=tol);
}
void check(const Life& t)
{
    ++checks;
    const auto& e=t.ev;
    assert(e.soc()>=0. && e.soc()<=100.0000001);
    assert(!e.watts || (e.home && !t.outage() && e.cfg.enabled &&
           e.watts>=e.cfg.minW() && e.watts<=e.cfg.maxW()));
    assert(e.gridW>=0. && e.gridW<=t.gridIn+1.e-7 && e.solarW>=0. && e.solarW<=t.pv+1.e-7);
    near(e.gridW+e.solarW,e.watts);
    near(t.pv+t.gridIn+t.discharge+t.unmet,t.gridOut+t.load+t.charge);
    near(t.gridIn*t.gridOut,0.);
    for(auto* a:{&e.today,&e.total})
    {
        near(a->start+a->adjustment+a->charged-a->drive,e.stored);
        near(a->grid+a->solar,a->input);
        near(a->charged+a->loss,a->input);
        assert(a->loss>=-1.e-10);
    }
    for(auto* a:{&t.today,&t.total})
    {
        near(a->load,a->used+a->gridIn+a->unmet);
        near(a->pv+a->discharge,a->charge+a->used+a->gridOut);
    }
}
EVConfig enabled(EVMode mode)
{
    EVConfig c;
    c.enabled=true;
    c.mode=mode;
    return c;
}
void fractionalAndEdits()
{
    Build b{Site::Garden,0,2,4};
    Life t;
    auto c=enabled(EVMode::Immediate);
    assert(!t.setEV(c));
    t.begin(b,self,2027,1,1,22.);
    t.stored=b.storage();
    t.advance(b,self,0.);
    Life before=t;
    c.target=51.;
    assert(t.setEV(c));
    near(t.ev.watts,3680.);
    near(t.discharge,before.discharge);
    near(t.gridIn-before.gridIn,3680.);
    before.advance(b,self,.5);
    t.advance(b,self,.5);
    near(t.ev.stored,30.6);
    near(t.ev.total.input,.6/.9);
    near(t.ev.total.grid,.6/.9);
    near(t.total.gridIn-before.total.gridIn,.6/.9);
    near(t.total.load-before.total.load,.6/.9);
    near(t.stored,before.stored);
    near(t.ev.total.cost,.6/.9*Life::tariff);
    near(t.ev.watts,0.);
    c.enabled=false;
    assert(t.setEV(c));
    c.enabled=true;
    assert(t.setEV(c));
    near(t.ev.stored,30.6);
    c.capacity=20.;
    assert(t.setEV(c));
    near(t.ev.stored,20.);
    c.initial=35.;
    assert(t.setEV(c));
    near(t.ev.stored,7.);
    near(t.ev.total.adjustment,7.-30.6);
    c.eff=std::numeric_limits<double>::quiet_NaN();
    assert(!t.setEV(c));
    near(t.ev.cfg.eff,90.);
    check(t);
}
void noDoubleMeter()
{
    Build b{Site::Garden,0,0,2};
    Life t;
    t.begin(b,self,2027,1,2,12.5);
    const double home=t.load;
    int wall=-1;
    for(int k=0;k<roomKinds;++k) if(std::string_view(roomIds[k])=="wallbox") wall=k;
    assert(wall>=0);
    const int first=t.installed;
    for(int i=0;i<2;++i) t.apps[t.installed++]=RoomDevice(wall);
    t.advance(b,self,0.);
    near(t.load-home,22000.);
    t.advance(b,self,.1);
    near(t.total.app[first],1.1);
    auto c=enabled(EVMode::Solar);
    assert(t.setEV(c) && t.wallbox(first) && !t.on(first));
    t.setMode(first,1);
    near(t.load,home);
    near(t.ev.watts,0.); // A small 800 W array cannot reach 6 A on one phase.
    c.mode=EVMode::Immediate;
    c.phases=3;
    c.limit=11000;
    assert(t.setEV(c));
    near(t.load-home,11000.);
    t.advance(b,self,.2);
    near(t.ev.total.input,2.2);
    near(t.total.app[first],1.1);
    c.enabled=false;
    assert(t.setEV(c) && t.on(first));
    near(t.load-home,22000.);
    check(t);
}
void scheduleAndTrip()
{
    assert(ElectricVehicle::weekday(2027,1,1)==4);
    assert(ElectricVehicle::weekday(2028,2,29)==1);
    assert(ElectricVehicle::weekday(2100,3,1)==0);
    Build b{Site::Garden,0,0,2};
    Life t;
    auto c=enabled(EVMode::Reserve);
    t.begin(b,self,2027,1,1,17.); // Friday, next departure Monday
    c.km=100.;
    c.consumption=15.;
    assert(t.setEV(c) && !t.ev.home);
    t.advance(b,self,57.); // Monday 02:00
    assert(t.ev.home && !t.ev.watts && !t.ev.total.trips);
    t.advance(b,self,5.5);
    near(t.ev.total.input,20.);
    near(t.ev.total.grid,20.);
    near(t.ev.total.charged,18.);
    near(t.ev.total.loss,2.);
    near(t.ev.total.drive,15.);
    near(t.ev.total.km,100.);
    near(t.ev.total.targetMiss,0.);
    near(t.ev.stored,33.);
    assert(!t.ev.home && t.ev.total.trips==1);
    t.advance(b,self,0.);
    assert(t.setEV(c));
    assert(t.ev.total.trips==1); // sample again at the exact departure
    check(t);
    // Friday night shift into a Saturday. The trip cannot create energy.
    t.begin(b,self,2027,1,1,22.);
    c.leave=22*60+5; c.back=360;
    c.initial=5.; c.mode=EVMode::Solar;
    assert(t.setEV(c));
    t.advance(b,self,2.);
    assert(!t.ev.home && t.ev.total.trips==1 && t.ev.today.trips==0);
    near(t.ev.total.missed,12.);
    near(t.ev.total.targetMiss,45.);
    near(t.ev.total.km,20.);
    near(t.ev.stored,0.);
    t.advance(b,self,6.);
    assert(t.ev.home);
    check(t);
    c.back=c.leave=0;
    t.begin(b,self,2027,1,4,0.);
    assert(t.setEV(c) && !t.ev.home);
    t.advance(b,self,24.);
    assert(!t.ev.home && t.ev.total.trips==2 && t.ev.today.trips==1);
    check(t);
}
void cheapAndOutage()
{
    Build b{Site::Garden,0,2,4};
    Life t;
    t.begin(b,self,2027,12,31,21.);
    t.stored=b.storage();
    auto c=enabled(EVMode::Cheap);
    c.capacity=100.; c.initial=0.; c.target=100.;
    c.cheapFrom=22*60+15; c.cheapTo=5*60+45;
    assert(t.setEV(c));
    t.advance(b,self,3.);
    near(t.ev.total.input,1.75*3.68);
    near(t.ev.today.input,0.);
    near(t.ev.today.start,t.ev.stored);
    assert(t.year==2028 && t.month==1 && t.day==1);
    t.backup=true;
    assert(t.trigger(Fault::Trip) && t.repair(Fault::Trip));
    assert(!t.ev.watts && !t.gridIn && !t.pv);
    t.advance(b,self,1.);
    assert(t.outage() && !t.ev.watts);
    near(t.ev.today.grid,0.);
    t.advance(b,self,5.);
    assert(!t.outage() && !t.ev.watts);
    near(t.ev.today.input,4.25*3.68);
    near(t.ev.total.cost,6.*3.68*.23);
    near(t.total.gridCost(),(t.total.gridIn-t.ev.total.grid)*Life::tariff+t.ev.total.cost);
    check(t);
}
void surplus()
{
    Build b{Site::Tile,0,15,40};
    Life t;
    t.begin(b,self,2027,6,5,12.);
    assert(t.charge>0. && t.pv-t.load>1380.);
    // Concurrent grid charging of the EV must not consume PV already
    // assigned to the home battery, even for a discounted grid tariff.
    auto grid=enabled(EVMode::Cheap);
    grid.phases=3; grid.limit=22000; grid.cheapFrom=grid.cheapTo=0;
    const double house=t.load, storage=t.charge, excess=t.gridOut;
    assert(t.setEV(grid) && t.ev.gridW>0.);
    near(t.ev.solarW,excess);
    near(t.gridIn,22000.-excess);
    t.advance(b,self,.125);
    near(t.total.used,(house+excess)*.000125);
    near(t.total.charge,storage*.000125);
    near(t.total.gridIn,t.ev.total.grid);
    near(t.total.gridCost(),t.ev.total.cost);
    check(t);
    t.begin(b,self,2027,6,5,12.);
    const double fillHours=.083;
    assert(t.chargeEfficiency()==Life::efficiency); // High voltage remains unchanged.
    t.stored=b.storage()-fillHours*t.charge*t.chargeEfficiency();
    auto c=enabled(EVMode::Solar);
    assert(t.setEV(c));
    const double initial=t.ev.watts, later=std::min(3680.,t.pv-(t.load-initial));
    t.advance(b,self,.5);
    near(t.ev.total.input,(initial*fillHours+later*(.5-fillHours))*.001);
    near(t.ev.total.solar,t.ev.total.input);
    near(t.ev.total.grid,0.);
    near(t.stored,b.storage());
    check(t);
    // Enforce minimum power even when the remaining charge takes seconds.
    c.phases=3; c.limit=4100;
    assert(t.setEV(c));
    near(t.ev.watts,0.);
    c.limit=11000; c.mode=EVMode::Cheap; c.cheapFrom=c.cheapTo=0;
    c.target=t.ev.soc()+.05;
    assert(t.setEV(c));
    const double rate=t.ev.solarW/11000., prior=t.ev.total.solar;
    t.advance(b,self,.1);
    near(t.ev.soc(),c.target);
    near(t.ev.total.solar-prior,rate*.03/.9);
    near(t.total.euro(),t.total.used*Life::tariff+(t.ev.total.solar-prior)*(.23-Life::tariff));
    check(t);
}
void jumps()
{
    for(auto mode:{EVMode::Immediate,EVMode::Solar,EVMode::Reserve,EVMode::Cheap})
    for(auto policy:{Policy::Self,Policy::Direct,Policy::Reserve})
    {
        Build b{Site::Tile,0,15,40};
        Life t;
        t.begin(b,policy,2028,2,27,22.75);
        auto c=enabled(mode);
        c.leave=405; c.back=895; c.days=6; c.phases=3; c.limit=11000;
        c.initial=0.; c.target=87.; c.cheapFrom=1245; c.cheapTo=315;
        assert(t.setEV(c));
        Life fine=t;
        t.advance(b,policy,10.*24.);
        for(int i=0;i<10*24*60;++i)
        {
            fine.advance(b,policy,1./60.);
            if(!(i%59)) check(fine);
        }
        near(t.ev.stored,fine.ev.stored);
        near(t.ev.total.input,fine.ev.total.input);
        near(t.ev.total.solar,fine.ev.total.solar);
        near(t.ev.total.drive,fine.ev.total.drive);
        near(t.ev.total.cost,fine.ev.total.cost);
        near(t.ev.today.input,fine.ev.today.input);
        near(t.total.gridIn,fine.total.gridIn);
        near(t.total.gridOut,fine.total.gridOut);
        near(t.total.load,fine.total.load);
        near(t.total.load,3200.*10./365.+t.ev.total.input);
        assert(t.ev.total.trips==9);
        check(t);
    }
}
}

int main()
{
    // The reference figures below describe conversion alone. The storage's
    // own draw has its own test, StandbyTests.
    solar::storagecycle::setOwnDrawEnabled(false);
    fractionalAndEdits();
    noDoubleMeter();
    scheduleAndTrip();
    cheapAndOutage();
    surplus();
    jumps();
    std::printf("SolarEV OK: %d balance checks\n",checks);
}
