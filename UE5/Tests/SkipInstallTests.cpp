#include "../Source/Solarwerk/SolarModel.h"
#include "../Source/Solarwerk/SolarEconomics.h"
#include "../Source/Solarwerk/SolarPhoneControls.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <memory>

namespace
{
using namespace solar;

void manual(Game& g)
{
    g.tick(.1);
    assert(!g.skipInstallation()); // The manual delivery has already started.
    g.tick(freightSeconds);
    for(int i=0;i<4;++i)
    {
        assert(g.openBox());
        g.tick(boxSeconds);
    }
    assert(g.beginInstallation());
    for(int i=0;i<512 && !g.live();++i)
    {
        if(g.meterPending()) assert(g.meterAction(1));
        else if(g.step==Step::Climb) g.climb(g.cfg.rungs());
        else if(g.step==Step::Rising) g.tick(3.5);
        else
        {
            if(g.wallTravel>0.) g.tick(1.);
            if(g.step==Step::Align) g.adjust(-g.shiftU,-g.shiftV,-g.skew);
            if(g.fastening() && !g.driver && !g.cfg.fence()) g.tool();
            assert(g.use(true,1.,true)==Result::Ok);
        }
    }
    assert(g.reply(g.requiredReply())==Result::Ok && g.finished());
}

void equivalent(Site site,int unit)
{
    auto skipped=std::make_unique<Game>();
    auto& g=*skipped;
    g.cfg=Build{site,0,unit,site==Site::Fence?1:4};
    if(g.cfg.balcony()) g.cfg.count=std::min(g.cfg.count,g.cfg.maxCount());
    g.plan(true);
    assert(!g.skipInstallation());
    assert(g.reviewOrder() && !g.skipInstallation());
    assert(g.approveOrder() && !g.firstCrewShot());
    auto reference=std::make_unique<Game>(g);
    const int paid=g.receipt.total;
    assert(g.skipInstallation());
    assert(g.finished() && g.skippedInstallation && g.celebration>0.);
    assert(g.elapsed==0. && g.stage==Stage::Work && !g.delivering());
    assert(g.ac.tested() && g.socketLead()<0 && g.links==g.routeCount());
    assert(g.receipt.total==paid && g.balanceCents==g.budgetCents-paid);
    assert(!g.approveOrder() && !g.skipInstallation() && !g.beginInstallation());
    if(site==Site::Tile) assert(g.cfg.count==4 && g.rung==g.cfg.rungs());
    manual(*reference);
    Career open;
    for(int& mark:open.best) mark=100;
    assert(g.nextJob(open)==-1 && reference->nextJob(open)==-1);
    assert(g.balanceCents==reference->balanceCents && !reference->skippedInstallation);
    assert(g.smartPage==reference->smartPage && g.bench.run==reference->bench.run);
    assert(g.linkedMask==reference->linkedMask && g.seatedPorts==reference->seatedPorts);
    assert(g.rig.finished() && g.rig.cursor==reference->rig.cursor);
    assert(g.settledPolicy==reference->settledPolicy);
    assert(std::abs(g.year()-reference->year())<1.e-7);
    assert(std::abs(g.usedYear()-reference->usedYear())<1.e-7);
    g.tick(4.);
    assert(!g.skipInstallation() && g.celebration==0.);
}

void crewShots()
{
    auto model=std::make_unique<Game>();
    auto& g=*model;
    g.cfg=Build{Site::Tile,0,1,4};
    g.plan(true);
    assert(g.reviewOrder() && g.approveOrder());
    g.startWork();
    g.prepare();
    int shots=0,groups=0;
    while(g.rigging())
    {
        assert(g.batchable());
        if(g.firstCrewShot()) ++shots;
        const int before=g.rig.cursor;
        assert(g.crew()>0 && g.rig.cursor>before);
        ++groups;
    }
    // One close-up for the roof hook, one view for the empty rack. All
    // remaining batches still install their hardware.
    assert(groups>shots && shots==2 && g.rig.finished());
    g.reset();
    assert(!g.crewShots && !g.arrayShown && !g.skippedInstallation);
}

void park()
{
    auto model=std::make_unique<Game>();
    auto& g=*model;
    Career career;
    career.coins=250;
    assert(career.purchase(Career::parkPass) && career.preparePark(g.cfg));
    g.plan(false);
    assert(g.reviewOrder() && g.approveOrder() && g.skipInstallation());
    assert(g.step==Step::Manage && g.farm.month==0 && !g.skipInstallation());
}

void advance()
{
    auto model=std::make_unique<Game>();
    auto& g=*model;
    g.cfg=Build{Site::Fence,0,1,1};
    Career profile;
    g.plan(false);
    assert(g.reviewOrder() && g.approveOrder());
    auto reference=std::make_unique<Game>(g);
    assert(g.nextJob(profile)==-1);
    assert(g.skipInstallation());
    assert(g.nextJob(profile)==-1); // Not yet settled.
    g.deductions=30;
    profile.award(g.cfg.site,g.score(),economics::awardUsage(g),g.freePlay);
    assert(g.nextJob(profile)==int(Site::Balcony));
    auto active=std::make_unique<Life>();
    solarphone::startClock(g,*active);
    assert(active->active && g.beginUpgrade(profile));
    assert(g.nextJob(profile)==int(Site::Balcony));
    manual(*reference);
    // Replaying the first challenge with the rest unlocked still offers #2.
    for(int& mark:profile.best) mark=100;
    assert(reference->nextJob(profile)==int(Site::Balcony));
    reference->deductions=31;
    assert(reference->nextJob(profile)==-1);
    reference->deductions=0;
    for(int i=1;i<=int(Site::Park);++i)
    {
        reference->cfg.site=Site(i);
        assert(reference->nextJob(profile)==(i<int(Site::Tile)?i+1:-1));
    }
    std::puts("PASS: challenge prompt for manual and skipped jobs, continuous operation, replay, 69/70, final, park and free play");
}

void career()
{
    auto model=std::make_unique<Game>();
    auto& g=*model;
    g.cfg=Build{Site::Tile,0,2,4};
    g.plan(false);
    auto household=std::make_unique<Life>();
    Career profile;
    for(int job=0;job<int(Site::Tile);++job) profile.best[job]=85;
    assert(profile.unlocked()==int(Site::Tile) && g.reviewOrder());
    const auto start=std::chrono::steady_clock::now();
    assert(g.approveOrder() && g.skipInstallation() && g.finished());
    const auto usage=economics::awardUsage(g);
    const int earned=profile.award(g.cfg.site,g.score(),usage,g.freePlay);
    assert(profile.best[int(Site::Tile)]==g.score());
    assert(g.nextJob(profile)==-1);
    assert(earned>0 && profile.award(g.cfg.site,g.score(),usage,g.freePlay)==0);
    solarphone::startClock(g,*household);
    assert(household->active && household->hour==9. && g.cfg.count==4);
    assert(g.beginUpgrade(profile));
    household->setInvestment(g.receipt.total,g.upgrade.spentCents);
    const auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start);
    std::printf("4-panel tile roof, order to running household (model only): %.3f s; single career award %d\n",
                elapsed.count(),earned);
}
}

int main()
{
    for(auto site:{solar::Site::Fence,solar::Site::Balcony,solar::Site::Wall,
                   solar::Site::Garden,solar::Site::Flat,solar::Site::Tile})
        for(int unit:{1,2}) equivalent(site,unit);
    crewShots();
    park();
    advance();
    career();
    std::puts("PASS: 12 manual/skip pairs, one rack shot, one payment, park clock unchanged");
}
