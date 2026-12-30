#include "../Source/Solarwerk/SolarEconomics.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
using namespace solar;
constexpr auto self=Policy::Self;
void near(double actual,double expected)
{
    if(std::abs(actual-expected)>1.e-7) std::fprintf(stderr,"%.9f vs %.9f\n",actual,expected);
    assert(std::abs(actual-expected)<1.e-7);
}
struct Fixture
{
    Game g;
    Life h;
    economics::Cache cache;
    Fixture(int unit,int count,Site site=Site::Garden)
    {
        g.cfg={site,0,unit,count};
        g.budgetCents=g.balanceCents=baseBudget;
        g.plan(true);
        assert(g.cfg.count==count && g.reviewOrder() && g.approveOrder());
        g.stage=Stage::Work;
        g.step=Step::Finish;
        h.begin(g.cfg,self,2027,3,1,7.25);
        h.running=false;
        assert(g.beginUpgrade());
    }
    int find(int unit,int pack=-1,int dock=-1,int station=0)
    {
        for(int i=0;i<g.upgradeCount();++i)
        {
            const auto o=g.upgradeOffer(i);
            if(o.unit==unit && o.pack==pack && o.dock==dock && o.station==station && !o.addPanel())
                return i;
        }
        return -1;
    }
    void purchase(int i)
    {
        const auto q=g.upgradeOffer(i);
        assert(i>=0 && q.valid());
        const auto before=cache.live(g,self,h);
        const auto d=cache.upgrade(g,self,h,q);
        assert(d.valid && before.valid);
        near(d.before,before.annual);
        near(d.cost,.01*(q.priceCents-q.creditCents));
        near(d.net,d.annual-d.cost);
        near(d.annual,d.after-d.before);
        if(d.annual>=.005) near(d.years,d.cost/d.annual);
        else assert(d.years<0.);
        const auto cash=g.balanceCents;
        const auto state=h.stored;
        if(q.addPanel()) assert(g.confirmPanelPlan());
        assert(g.orderUpgrade(i));
        near(cache.live(g,self,h).invested,before.invested+d.cost);
        for(int n=0;n<40 && g.upgrade.phase!=UpgradePhase::Idle;++n) assert(g.nextUpgrade(h));
        assert(g.upgrade.phase==UpgradePhase::Idle && cash-g.balanceCents==q.dueCents && h.stored==state);
        const auto after=cache.live(g,self,h);
        assert(after.valid);
        near(after.invested,before.invested+d.cost);
        near(after.balance,g.balanceCents*.01);
        near(after.annual,d.after);
        near(after.saved,before.saved);
        assert(!cache.upgrade(g,self,h,q).valid);
    }
};
void planYear()
{
    for(const int n:{8,12})
    {
        Game g;
        auto& b=g.cfg;
        b.assignJob(int(Site::Tile));
        b.panel=0;
        b.unit=4;
        b.count=n;
        b.configureStations();
        g.plan(true);
        assert(b.placeUnit(Face::EG));
        b.optimize(false);
        const auto q=quote(b,baseBudget);
        assert(q.valid());
        economics::Cache cache;
        for(auto mode:{Policy::Self,Policy::Reserve,Policy::Direct})
        {
            const auto planned=cache.initial(b,mode,q);
            const auto review=cache.projection(b,mode);
            auto life=std::make_unique<Life>();
            life->begin(b,mode,2027,1,1,0.);
            life->autoEvents=false;
            double sum=0.;
            for(int i=0;i<12;++i)
            {
                const double previous=life->total.pv;
                for(int k=0;k<Life::monthLength(2027,i+1);++k) life->advance(b,mode,24.);
                near(planned.monthlyPV[i],life->total.pv-previous);
                sum+=review.monthlyPV[i];
            }
            assert(planned.valid && review.valid && sum>0.);
            near(planned.generated,sum);
            near(review.generated,life->total.pv);
            near(review.annualUsed,life->total.used);
            near(review.annualLoad,life->total.load);
            near(review.annual,life->total.euro());
            g.settledPolicy=mode;
            const double reward=solar::economics::awardUsage(g);
            near(reward,review.annualUsed);
            Career wallet;
            assert(wallet.award(b.site,100,reward,true)==wholeEuros(review.annualUsed));
            assert(wallet.award(b.site,100,reward,true)==0);
            std::printf("roof %d mode %d plan %.6f review %.6f daily %.6f kWh saved %.2f EUR\n",
                        n,int(mode),planned.generated,review.generated,life->total.pv,review.annual);
        }
    }
}
void hardware()
{
    Fixture f(0,2);
    auto& g=f.g;
    const auto start=f.cache.initial(g.cfg,self,g.receipt);
    assert(start.valid && start.annual>0. && !start.paidOff);
    near(start.invested,g.receipt.total*.01);
    near(start.invested,economics::estimate(g.cfg));
    near(start.years,start.invested/start.annual);
    near(start.net,-start.invested);
    const auto trade=g.upgradeOffer(f.find(2));
    assert(trade.creditCents==devicePrices[0]/2);
    f.purchase(f.find(2));
    f.purchase(f.find(2,1));
    f.purchase(f.find(4,-1,0,1));
    f.purchase(f.find(4,2,-1,1));
    assert(g.cfg.peerPacks==1 && g.cfg.packs==1);
    assert(g.panelLimit() && g.setPanelQuantity(1));
    f.purchase(g.upgradeCount()-1);
    assert(g.cfg.count==3);
    auto variant=g.cfg;
    variant.peerPacks=0;
    const auto r=f.cache.live(g,self,f.h);
    near(economics::alternative(g.cfg,variant,r.invested),r.invested-979.);
    assert(g.upgrade.history.size()==5 && g.receipt.total==int(std::lround(100.*start.invested)));
    near(r.invested,start.invested+g.upgrade.spentCents*.01);
    near(r.net,-r.invested);
    std::printf("Trade-in %.2f EUR, 5 paid changes, %.2f EUR spent, %.2f EUR annual saving\n",
                trade.creditCents*.01,r.invested,r.annual);
}
void household()
{
    Fixture f(2,4);
    auto& h=f.h;
    auto& g=f.g;
    EVConfig c;
    c.enabled=true;
    c.mode=EVMode::Cheap;
    assert(h.setEV(c));
    h.stored=1530.;
    h.advance(g.cfg,self,2.);
    assert(!h.autoEvents);
    h.toggleEvents();
    const auto start=h;
    const auto r=f.cache.live(g,self,h);
    near(r.saved,h.total.euro());
    near(r.bill,h.total.gridCost());
    near(r.left,(r.invested-r.saved)/r.annual);
    Life expected=h;
    expected.autoEvents=false;
    expected.advance(g.cfg,self,366.*24.);
    assert(expected.year==2028 && expected.month==3 && expected.day==1);
    near(r.annual,expected.total.euro()-h.total.euro());
    near(r.generated,expected.total.pv-h.total.pv);
    Life::Appliance lamp{4};
    lamp.start=1;
    lamp.end=3;
    lamp.endMinute=30;
    const auto d=f.cache.appliance(g,self,h,lamp);
    assert(d.valid && d.cost==0. && d.years<0.);
    near(d.loadDelta,lamp.watts*.001*2.5*366.);
    near(d.billDelta+d.annual,d.loadDelta*Life::tariff);
    assert(!f.cache.appliance(g,self,h,Life::Appliance{9}).valid);
    assert(h.total.load==start.total.load && h.ev.stored==start.ev.stored && h.stored==start.stored &&
           h.hour==start.hour && h.installed==start.installed && h.autoEvents);
    h.setMode(5,-1);
    const auto changed=f.cache.live(g,self,h);
    assert(changed.annual!=r.annual);
    h.total.used=1.e6;
    const auto paid=f.cache.live(g,self,h);
    assert(paid.valid && paid.paidOff && paid.net>0. && paid.left==0. && paid.remaining==0.);
    near(paid.net,paid.saved-paid.invested);
    std::printf("Leap-year EV projection %.2f EUR, appliance %.2f kWh and %.2f EUR more grid cost\n",
                r.annual,d.loadDelta,d.billDelta);
}
void checkOptimizerCurve(const Build& b)
{
    auto bare=b.spec(),first=bare,both=bare;
    first.optimized=1;
    both.optimized=3;
    for(int m=0;m<12;++m)
    {
        const energy::MonthShape shape(bare,m);
        auto day=[&](const energy::ArraySpec& spec)
        {
            energy::Raw raw;
            const auto metered=energy::production(spec,m,&raw,energy::Irradiance::Typical,1,&shape);
            // This inverter has ample headroom. The interpolation must keep
            // all the Wh of the input samples before household dispatch.
            double wh=0.;
            for(int j=0;j<spec.count;++j) for(double watts:raw.outputW[0][j]) wh+=watts;
            near(metered.kWh(),wh*energy::yieldFactor*.001);
            return metered;
        };
        const auto a=day(bare),c=day(first),d=day(both);
        for(int i=0;i<24;++i)
            assert(a.h[i].pv<=c.h[i].pv+1.e-8 && c.h[i].pv<=d.h[i].pv+1.e-8);
    }
}
void optimizer()
{
    Fixture f(8,10,Site::Flat);
    auto& g=f.g;
    auto& h=f.h;
    auto& b=g.cfg;
    b.emptyLot=true;
    assert(g.initializeEnvironment() && b.items==0 && h.currentBuild(b));
    const auto clear=f.cache.tigo(g,self,h,g.tigoQuote(h,0));
    assert(clear.valid && clear.years<0.);
    // Without a shadow the optimizer recovers nothing and takes its own
    // draw from the module: a little less than nothing a year.
    assert(clear.annual<0. && clear.annual>-.5);
    near(clear.net,clear.annual-30.90);
    {
        // The same offer without the own draw is worth exactly nothing.
        solar::storagecycle::setOwnDrawEnabled(false);
        Fixture bare(8,10,Site::Flat);
        bare.g.cfg.emptyLot=true;
        assert(bare.g.initializeEnvironment());
        const auto none=bare.cache.tigo(bare.g,self,bare.h,bare.g.tigoQuote(bare.h,0));
        assert(none.valid);
        near(none.annual,0.);
        near(none.net,-30.90);
        solar::storagecycle::setOwnDrawEnabled(true);
    }
    // Use the same placement rules as the live surroundings editor.
    assert(g.beginEnvironment(h) && g.addEnvironment(Item::Maple));
    assert(g.placeEnvironment(-300.,-24.) && g.resizeEnvironment(4,29));
    assert(g.applyEnvironment(h) && b.items==1 && b.layoutOK() && h.currentBuild(b));
    checkOptimizerCurve(b);
    const auto q=g.tigoQuote(h,0);
    const auto shade=f.cache.tigo(g,self,h,q);
    assert(q.ready() && q.mask==1ULL && q.quantity==1);
    std::printf("optimizer offer: clear %.4f, shaded %.4f EUR a year, pv %.3f -> %.3f kWh\n",clear.annual,shade.annual,shade.prior.pv,shade.planned.pv); std::fflush(stdout);
    // The recovered output comes at midday, when this large array without
    // storage already delivers. The optimizer's own draw also falls into the
    // hours in which every Wh is used. Worth more than without a shadow, yet
    // not necessarily more than nothing.
    assert(shade.valid && shade.annual>clear.annual && shade.before<clear.before);
    assert(shade.prior.pv<shade.planned.pv && shade.planned.pv<clear.prior.pv);
    near(shade.billDelta,-shade.annual);
    // With no storage or EV, recovered output reduces imports only up to
    // demand. At a larger fixed load the same Wh should save more money.
    assert(!b.storage() && !h.ev.cfg.enabled);
    auto busy=h;
    busy.setMode(0,1);
    assert(busy.setWatts(0,3500));
    const auto high=f.cache.tigo(g,self,busy,q);
    assert(high.valid && high.annual>shade.annual && high.billDelta<0.);
    near(high.planned.pv,shade.planned.pv);
    near(high.prior.pv,shade.prior.pv);
    near(high.annual,(high.planned.used-high.prior.used)*Life::tariff);
    near(high.billDelta,-high.annual);
    assert(g.installTigo(h,0) && !f.cache.tigo(g,self,h,q).valid);
    const auto report=f.cache.live(g,self,h);
    near(report.annual,shade.after);
    near(report.upgrades,30.90);
    near(report.invested,g.receipt.total*.01+30.90);
}
}
int main()
{
    {
        Build small{Site::Tile,0,0,1},heavy{Site::Tile,0,2,1};
        const int premium=economics::equipmentCents(heavy)-economics::equipmentCents(small);
        near(economics::alternative(small,heavy,400.),400.+premium*.01);
    }
    assert(economics::payback(100.,0.)<0. && economics::payback(100.,-1.)<0. &&
           economics::payback(-10.,10.)<0. && economics::payback(100.,.00001)<0. &&
           economics::payback(100.,std::numeric_limits<double>::quiet_NaN())<0.);
    for(int id:{0,6,18,19,21})
    {
        Build b{id==21?Site::Tile:Site::Garden,0,id,id==21?40:id==18 || id==19?6:2};
        const double estimate=economics::estimate(b);
        b.resetPose();
        const auto q=quote(b,baseBudget);
        assert(q.valid());
        near(estimate,.01*q.total);
    }
    for(int n=1;n<=40;++n)
    {
        Build b{n>12?Site::Tile:Site::Garden,0,n<=2?0:n<=4?1:n<=8?18:4,n};
        if(n>12) b.unit=b.hybrid(false);
        b.configureStations();
        const double estimate=economics::estimate(b);
        if(estimate<=0.) std::fprintf(stderr,"Missing demo estimate: %d panels\n",n);
        assert(estimate>0.);
    }
    planYear();
    hardware();
    household();
    optimizer();
    std::puts("Economics OK");
}
