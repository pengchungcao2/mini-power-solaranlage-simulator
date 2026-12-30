// The hourly replays on the household's power levels: grid comparison and
// tariff plan stay balanced, buy more than the mean suggests behind a limit,
// and the smart rows remain valid with the storage's own draw switched on.
#include "../Source/Solarwerk/SolarTariffPlan.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>

namespace gc=solar::gridcharge;
namespace tf=solar::tariff;
namespace ls=solar::loadseconds;

namespace
{
bool closes(const gc::Result& e)
{
    return std::abs(e.importKWh+e.pvKWh-(e.loadKWh+e.exportKWh+e.lossKWh+e.netStoredKWh))<1.e-6;
}
void hour()
{
    // One slot by hand: 300 W mean, of which a fifth of the time at 1100 W.
    ls::Spread s;
    s.add(1100.,100.,.2);
    assert(std::abs(s.mean()-300.)<1.e-9);
    solar::Build b{solar::Site::Flat,1,2,4};
    b.city=0;
    b.resetPose();
    const auto spec=b.spec();
    const gc::detail::System sys(spec,gc::device(b));
    gc::detail::Slot t{12,.30,300.,200.,0.,20.};
    // Mean view: the modules cover 200 W, the storage adds 100 W.
    assert(std::abs(gc::detail::demand(sys,t)-100.)<1.e-9);
    t.levels=&s; t.gain=1.;
    // Levels: 120 W direct, the storage adds up to its limit at the high level.
    const double direct=gc::detail::cover(t,200.);
    assert(std::abs(direct-120.)<1.e-9);
    const double reach=std::min(spec.busLimitW(),200.+sys.outW);
    const double need=gc::detail::demand(sys,t);
    assert(std::abs(need-(s.covered(reach)-120.))<1.e-9 && need>100.);
    // Empty storage: 180 W bought and 80 W delivered in the same hour.
    gc::detail::Store empty{};
    solar::storagecycle::setOwnDrawEnabled(false);
    const auto f=gc::detail::step(sys,empty,t,0.,false);
    assert(f.pvCharge>0. || std::abs(f.bought-180.)<1.e-9);
    assert(std::abs((f.bought-f.sold)-(300.+f.pvCharge-200.-f.output))<1.e-9);
    // A scaled hour keeps the shape.
    t.gain=2.; t.load=600.; t.solar=400.;
    assert(std::abs(gc::detail::cover(t,400.)-240.)<1.e-9);
    solar::storagecycle::setOwnDrawEnabled(true);
}
void years(bool own)
{
    solar::storagecycle::setOwnDrawEnabled(own);
    solar::Build b{solar::Site::Flat,1,2,4};
    b.city=0;
    b.resetPose();
    auto home=std::make_unique<solar::Life>();
    home->begin(b,solar::Policy::Self,2025,1,1,0.);
    home->autoEvents=false;
    ls::setEnabled(false);
    const auto plain=gc::annual(b,*home);
    ls::setEnabled(true);
    const auto fine=gc::annual(b,*home);
    assert(plain.valid && fine.valid && fine.count==3);
    for(int i=0;i<3;++i)
    {
        assert(closes(plain.rows[i]) && closes(fine.rows[i]));
        assert(std::abs(fine.rows[i].loadKWh-plain.rows[i].loadKWh)<1.e-6);
        assert(std::abs(fine.rows[i].pvKWh-plain.rows[i].pvKWh)<1.e-6 || b.spec().dcChargeW>0.);
    }
    // Behind the limits more is bought and more leaves unused.
    assert(fine.rows[0].importKWh>plain.rows[0].importKWh+10.);
    assert(fine.rows[0].exportKWh>plain.rows[0].exportKWh);
    assert(fine.rows[2].savedEuro>=fine.rows[1].savedEuro-1.e-9 && fine.rows[2].savedEuro>0.);
    double sum=0.;
    for(double day:fine.dailySavings) { assert(day>=0.); sum+=day; }
    assert(std::abs(sum-(fine.rows[0].costEuro-fine.rows[2].costEuro))<1.e-7);
    std::printf("own draw %d: grid %.1f -> %.1f kWh, export %.1f -> %.1f kWh, cost %.2f -> %.2f EUR, smart %+.2f -> %+.2f EUR\n",
        int(own),plain.rows[0].importKWh,fine.rows[0].importKWh,plain.rows[0].exportKWh,fine.rows[0].exportKWh,
        plain.rows[0].costEuro,fine.rows[0].costEuro,plain.rows[2].savedEuro,fine.rows[2].savedEuro);
    std::fflush(stdout);
    // The tariff plan of the test bench, one plan, three strategies.
    ls::setEnabled(false);
    const auto before=tf::annual(b,*home,tf::Plan::Awattar);
    ls::setEnabled(true);
    const auto after=tf::annual(b,*home,tf::Plan::Awattar);
    assert(before.valid && after.valid && after.supported);
    for(const auto& r:after.rows)
    {
        assert(closes(r.energy));
        assert(std::abs(r.energy.savedEuro-(after.rows[0].energy.costEuro-r.energy.costEuro))<1.e-9);
        assert(r.socMin>=-1.e-9 && r.socMax<=1.-after.floor+1.e-9);
    }
    assert(after.rows[0].energy.importKWh>before.rows[0].energy.importKWh+10.);
    assert(after.rows[2].energy.savedEuro>0.);
    // The same household, the same year: the two replays agree without grid charging.
    assert(std::abs(after.rows[0].energy.importKWh-fine.rows[0].importKWh)<1.e-6);
    std::printf("tariff plan: grid %.1f -> %.1f kWh, smart %+.2f -> %+.2f EUR\n",
        before.rows[0].energy.importKWh,after.rows[0].energy.importKWh,before.rows[2].energy.savedEuro,after.rows[2].energy.savedEuro);
    std::fflush(stdout);
    ls::setEnabled(false);
}
}

int main()
{
    hour();
    years(false);
    years(true);
    solar::storagecycle::setOwnDrawEnabled(true);
    std::puts("grid levels: hourly replays balanced on power levels, with and without the storage's own draw");
    return 0;
}
