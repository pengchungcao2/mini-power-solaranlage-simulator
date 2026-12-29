#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <cstdio>
#include <memory>

int main()
{
    using namespace solar;
    auto owner=std::make_unique<Game>();
    Game& g=*owner;
    g.cfg={Site::Garden,0,22,4};
    g.plan(true);
    g.wiring=true;
    const auto cash=g.balanceCents;
    const auto quoteBefore=quote(g.cfg,g.budgetCents);
    assert(g.canStudy() && quoteBefore.valid());
    for(int mode=0;mode<3;++mode)
    {
        g.inputStudy=mode;
        auto spec=g.cfg.spec();
        spec.inputs=g.inputPlan();
        const auto& p=spec.inputs;
        assert(p.groups==(mode?3:4) && p.count==4 && p.id(0)=="sxt500");
        assert((p.channel[0]==p.channel[1])==(mode!=0));
        for(int i=2;i<4;++i) assert(p.tracker(p.channel[i])==g.cfg.inputFor(i));
        assert(p.wiring(0).series==(mode==1?2:1) && p.wiring(0).parallel==(mode==2?2:1));
        assert(p.unsafe()==(mode==2));
        if(!mode) assert(!p.limited() && p.reason(0)=="ok");
        if(mode==1) assert(p.limited() && p.reason(0)=="window");
        if(mode==2) assert(p.reason(0)=="shortCircuit");
        const auto year=energy::inputYear(spec,g.cfg.column(g.meter.policy));
        assert(year.discourage()==(mode==1));
        assert((year.reference>0.)==(mode!=2));
        if(mode) assert(!g.reviewOrder() && !g.paid && g.balanceCents==cash);
        assert(!g.inputConflict());
        std::printf("mode %d: reference %.3f kWh, loss %.3f kWh (%.3f %%), unsafe %d\n",
            mode,year.reference,year.lost(),100.*year.fraction(),int(p.unsafe()));
    }
    g.inputStudy=0;
    assert(g.reviewOrder() && g.receipt.total==quoteBefore.total && g.approveOrder());
    assert(!g.canStudy() && g.balanceCents==cash-quoteBefore.total);
}
