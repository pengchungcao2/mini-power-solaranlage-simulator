#include "../Source/Solarwerk/SolarGridCharging.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>

namespace gc=solar::gridcharge;
namespace gd=solar::gridcharge::detail;
namespace
{
void equal(double actual,double expected,double tolerance=1.e-7)
{
    if(!(std::abs(actual-expected)<=tolerance))
        std::fprintf(stderr,"received %.12g, expected %.12g\n",actual,expected);
    assert(std::abs(actual-expected)<=tolerance);
}
void calendar()
{
    int sum=0,negative=0,index=0;
    for(int d=0;d<365;++d)
    {
        int twice=0;
        for(int i=0;i<gd::slots(d);++i,++index)
        {
            const int h=gd::localHour(d,i);
            assert(h>=0 && h<24 && index<8760);
            const int p=gd::cents[index];
            if(p<0) ++negative;
            sum+=p;
            if(h==2)
            {
                if(d==298) assert(p==(twice?202:319));
                ++twice;
            }
        }
        assert(twice==(d==88?0:d==298?2:1));
    }
    assert(index==8760 && sum==78245995 && negative==573);
    equal(std::round(double(sum)/index)*.01,89.32);
    constexpr gc::Window window{22,2};
    assert(window.valid() && window.contains(22) && window.contains(1));
    assert(!window.contains(2) && !window.contains(21));
}
void checkAccounting(const gc::Comparison& c,double capacity)
{
    assert(c.valid && c.count==3);
    equal(c.rows[0].gridChargeKWh,0.);
    for(const auto& r:c.rows)
    {
        equal(r.loadKWh,c.rows[0].loadKWh);
        equal(r.savedEuro,c.rows[0].costEuro-r.costEuro);
        equal(r.extraKWh,r.importKWh-c.rows[0].importKWh);
        equal(r.extraCycles,r.cycles-c.rows[0].cycles);
        equal(r.importKWh+r.pvKWh,r.loadKWh+r.exportKWh+r.lossKWh+r.netStoredKWh);
        equal(r.gridChargeKWh+r.pvChargeKWh,r.outputKWh+r.lossKWh+r.netStoredKWh);
        assert(r.lossKWh>=0. && r.netStoredKWh>=0. && r.netStoredKWh<=capacity);
    }
}
void paths(const solar::Build& b)
{
    auto spec=b.spec();
    spec.storage.thermal=false;
    const gd::System sys(spec,gc::device(b));
    for(bool direct:{false,true})
    {
        gd::Store state{};
        // A 250 W DC test supplies an AC-equivalent surplus to the meter.
        // Mains purchases are measured on the AC side already.
        const double inverter=solar::efficiency::conversion(b).percent*.01;
        const gd::Slot noon{12,.02,0.,direct?250.*inverter:0.,0.,20.};
        const gd::Slot eve{19,.12,300.,0.,0.,20.};
        const auto in=gd::step(sys,state,noon,direct?0.:1.e4,false);
        const double before=state.level();
        const auto out=gd::step(sys,state,eve,0.,false);
        const double required=150./.716+(300.-150.)*(800./.835-150./.716)/(800.-150.);
        if(direct) equal(in.pvCharge,250.*inverter);
        const double sourceWh=in.gridCharge+in.pvCharge/inverter;
        equal(out.output/out.taken*before/sourceWh,(300./required)*(direct?1.:.813/.835));
    }
    gd::Slot day[24]{};
    for(int i=0;i<24;++i) day[i]={i,.25,i>=18?100.:0.,0.,0.,20.};
    day[10].price=.05;
    day[15].price=-.02;
    const auto run=[&](){
        gd::Store stores[3]{};
        const auto replay=gd::replay(sys,day,24,{},stores,true);
        equal(stores[0].level(),stores[2].level());
        equal(replay.end[2][23].grid,0.);
        return replay;
    };
    auto r=run();
    equal(r.quota[2][10],0.);
    equal(r.quota[2][15]*sys.gridPoint(20.,0.,100.).outLeg,600.);
    assert(r.saving>0.);
    day[15].price=day[10].price=.20; // spread smaller than conversion loss
    equal(run().saving,0.);
    // The highest price occurs last. Do not spend the limited cheap energy
    // on earlier loads or buy more than the profitable portion.
    for(int h=0;h<24;++h) day[h].price=.10;
    day[23].price=.50;
    r=run();
    equal(r.flow[2][18].output,0.);
    equal(r.flow[2][23].output,100.);
    equal(r.saving,.05-.01/(.716*.813/.835));
    for(int h=18;h<24;++h) day[h].load=0.;
    day[12].price=-.20;
    equal(run().saving,0.);
    for(int h=18;h<24;++h) day[h].load=100.;
    for(int h=13;h<18;++h) day[h].solar=1100.;
    r=run();
    equal(r.saving,0.); // no speculative charge before a full solar afternoon
    for(int h=0;h<24;++h) equal(r.flow[2][h].gridCharge,0.);

}
void compare()
{
    solar::Build b{solar::Site::Flat,1,2,4};
    b.city=0;
    b.resetPose();
    paths(b);
    assert(gc::device(b).supported && gc::device(b).chargeW==1200.);
    auto home=std::make_unique<solar::Life>();
    home->begin(b,solar::Policy::Self,2025,1,1,0.);
    home->autoEvents=false;
    const double stored=home->stored;
    const auto c=gc::annual(b,*home);
    checkAccounting(c,b.storage()*.001);
    for(const auto& r:c.rows)
        std::printf("2025 load %.3f pv %.3f grid %.3f charged %.3f cost %.3f cycles %.3f saved %.3f extra %.3f extraCycles %.3f loss %.3f end %.3f\n",
            r.loadKWh,r.pvKWh,r.importKWh,r.gridChargeKWh,r.costEuro,r.cycles,r.savedEuro,r.extraKWh,r.extraCycles,r.lossKWh,r.netStoredKWh);
    double sum=0.;
    for(double saving:c.dailySavings) { assert(saving>=0.); sum+=saving; }
    equal(sum,c.rows[0].costEuro-c.rows[2].costEuro);
    equal(c.rows[0].netStoredKWh,c.rows[2].netStoredKWh);
    std::printf("profitable days: %d\n",c.profitableDays);
    assert(c.rows[1].gridChargeKWh>0. && c.rows[2].gridChargeKWh>0.);
    assert(c.rows[2].savedEuro>=c.rows[1].savedEuro);
    const double flat=.3797;
    const auto fixed=gc::annual(b,*home,{},&flat);
    checkAccounting(fixed,b.storage()*.001);
    assert(fixed.rows[1].savedEuro<=0. && fixed.rows[2].savedEuro<=0.);
    equal(fixed.rows[2].gridChargeKWh,0.);
    std::printf("flat %.4f EUR/kWh: timer %.3f EUR, smart %.3f EUR\n",flat,fixed.rows[1].savedEuro,fixed.rows[2].savedEuro);
    assert(!gc::annual(b,*home,{12,12}).valid);
    assert(home->day==1 && home->hour==0. && home->stored==stored && !home->autoEvents);
    const solar::Build bare{solar::Site::Flat,1,1,4};
    assert(!gc::device(bare).supported);
    const auto only=gc::annual(bare,*home);
    assert(only.valid && only.count==1 && !only.rows[0].gridChargeKWh);
}
}
int main()
{
    // The reference figures below describe conversion alone. The storage's
    // own draw has its own test, StandbyTests.
    solar::storagecycle::setOwnDrawEnabled(false);
    calendar();
    compare();
    std::puts("Grid charging tests passed.");
}
