#include "../Source/Solarwerk/SolarRecommendation.h"
#include "../Source/Solarwerk/SolarUsage.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace solar;
    for(int kWh:{3000,3500,4000})
    {
        Build b;
        b.site=Site::Fence;
        b.panel=3;
        b.unit=hms400;
        b.count=1;
        b.city=1;
        b.homeStyle=0;
        HouseEditor::selectHouse(b);
        b.resetPose();
        usage::Schedule schedule;
        schedule.suggest();
        schedule.annualKWh=kWh;
        auto curve=usage::calculate(schedule,false);
        const auto report=recommend::run(b,curve.intervals,.38,0.,0);
        std::printf("Gartenzaun %d kWh profile=%.2f picks=%d raw=%d\n",kWh,report.loadKWh,report.pickCount,int(report.options.size()));
        for(const auto& row:report.options)
        {
            const auto& cfg=row.build;
            if(cfg.unit!=bdm600x && cfg.unit!=hms400) continue;
            const auto plan=pvplan::plan(cfg);
            const auto bill=quote(cfg,0);
            std::printf("  %d x %d W, unit=%d, AC=%.0f W lead=%.1f cm status=%d groups=%d V=%d unknown=%d missing=%d uncertain=%d cost=%d saved=%.2f PV=%.2f years=%.3f\n",
                  cfg.count,cfg.watts(),cfg.unit,cfg.acLimitW(),cfg.acLead(cfg.outletAnchor()).cm,int(cfg.acLead(cfg.outletAnchor()).state),
                  plan.groups,int(plan.finding(0).voltage),int(plan.unknown()),int(row.missingCost),int(row.uncertain),
                  row.costCents,row.saved,row.pvKWh,row.years);
            std::fflush(stdout);
            assert(bill.total==row.costCents && !row.freightCents && !row.vatCents);
            assert(cfg.strings()==cfg.count && plan.groups==cfg.count && !plan.unsafe());
            assert(!row.affordable && row.build.site==Site::Fence);
            if(cfg.unit==hms400)
            {
                assert(cfg.count==1 && cfg.acLimitW()==400.);
                assert(bill.groups[0]==17900 && bill.groups[2]==7390);
                bool lead=false;
                for(int i=0;i<bill.size;++i)
                    if(bill.rows[i].kind==Supply::AC) lead=bill.rows[i].number==5 && bill.rows[i].cents==1990;
                assert(lead);
            }
            else
            {
                assert(cfg.count==2 && cfg.acLimitW()==600.);
                assert(bill.groups[0]+bill.groups[2]==19900);
                assert(!recommend::detail::knownLimits(plan) && row.partialInput);
                auto bad=plan;
                bad.routes[1].pin=bad.routes[0].pin;
                assert(!recommend::detail::matchedNEP(cfg,bad));
            }
        }
        assert(report.valid && std::abs(report.loadKWh-kWh)<.01 && report.pickCount==2);
        double previous=0.;
        int mask=0;
        for(int i:report.ranked)
        {
            const auto& row=report.options[i];
            assert(row.years>0. && row.years>=previous);
            previous=row.years;
            assert(recommend::detail::matches(row,0,row.build.count,0));
            assert(!recommend::detail::matches(row,-2,0,0));
            assert(!recommend::detail::matches(row,0,3-row.build.count,0));
            auto game=std::make_unique<Game>();
            game->cfg=row.build;
            game->plan(true);
            assert(game->reviewOrder() && game->receipt.total==row.costCents);
            mask|=1<<row.build.count;
        }
        assert(mask==6);
        if(kWh==3500)
        {
            for(int only:{-1,bdm600x,hms400})
            {
                const auto enabled=only<0?std::uint64_t{0}:std::uint64_t{1}<<only;
                const auto limited=recommend::run(b,curve.intervals,.38,0.,0,10,0.,nullptr,nullptr,nullptr,enabled);
                assert(limited.valid && limited.pickCount==(only<0?0:1));
                for(const auto& row:limited.options) assert(row.build.unit==only);
                if(only<0) assert(limited.options.empty() && limited.ranked.empty());
                else assert(limited.options[limited.best].build.unit==only);
            }
        }
    }
}
