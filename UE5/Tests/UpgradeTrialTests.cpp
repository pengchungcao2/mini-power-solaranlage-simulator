#include "../Source/Solarwerk/SolarTestBench.h"
#include "../Source/Solarwerk/SolarCalculation.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace solar;
using Jump=TestBench::Jump;

struct Trial
{
    Game g;
    Life home;
    TestBench bench;
    economics::Delta expected;

    Trial(int unit,int panels,Site site=Site::Garden,bool upstairs=false)
    {
        g.cfg={site,0,unit,panels};
        if(upstairs) g.cfg.homeStyle=0;
        if(g.cfg.roof()) g.cfg.widthStep=g.cfg.depthStep=1;
        g.cfg.resetPose();
        g.plan(true);
        assert(g.reviewOrder() && g.approveOrder());
        g.stage=Stage::Work;
        g.step=Step::Finish;
        assert(g.beginUpgrade());
        home.begin(g.cfg,g.settledPolicy,2027,3,1,7.25);
        home.setInvestment(g.receipt.total,0);
        EVConfig ev;
        ev.enabled=true;
        ev.mode=EVMode::Cheap;
        assert(home.setEV(ev) && home.setWatts(0,231));
        if(g.cfg.storage())
        {
            g.settledPolicy=Policy::Reserve;
            home.stored=g.cfg.storage()*.62;
            assert(home.dispatchMode(g.settledPolicy,40));
        }
        home.advance(g.cfg,g.settledPolicy,5.);
    }
    int find(int unit,int pack=-1,int dock=-1) const
    {
        for(int i=0;i<g.upgradeCount();++i)
        {
            const auto o=g.upgradeOffer(i);
            if(!o.addPanel() && o.unit==unit && o.pack==pack && o.dock==dock) return i;
        }
        return -1;
    }
    void annual() const
    {
        assert(bench.finished() && bench.paused && bench.days==365 && bench.intervals()==1);
        const auto& a=bench.columns[0];
        const auto& b=bench.columns[1];
        const auto detail=calculation::upgrade(expected,g.receipt.total*.01,false);
        assert(detail.year && detail.count==2);
        assert(detail.col[1].gain==expected.annual && detail.col[1].extra==expected.cost);
        assert(detail.col[1].extraYears==(expected.missingCost?-1.:expected.years));
        assert(!calculation::upgrade(expected,100.,true).col[1].priced);
        assert(bench.columns[2].saved==a.saved);
        assert(std::abs(a.saved-expected.before)<1.e-7 && std::abs(b.saved-expected.after)<1.e-7);
        assert(std::llround(100.*(b.saved-a.saved))==std::llround(100.*expected.annual));
        assert(std::abs(a.pv-expected.prior.pv)<1.e-7 && std::abs(b.pv-expected.planned.pv)<1.e-7);
        for(int col=0;col<2;++col)
        {
            const auto& v=bench.columns[col];
            assert(std::abs(v.pv+v.discharge-v.used-v.exported-v.charge)<1.e-7);
            assert(std::abs(v.demand-v.used-v.imported-v.unmet)<1.e-7);
            assert(v.startWh==home.stored && !bench.live(col).incident() && !bench.live(col).autoEvents);
            const auto& trace=detail.col[col];
            assert(std::abs(trace.storage.startWh-v.startWh)<1.e-6);
            assert(std::abs(trace.storage.endWh-bench.live(col).stored)<1.e-5);
            assert(std::abs(trace.storage.ownWh-bench.live(col).ownDrawWh)<1.e-5);
            assert(std::abs(trace.bill-v.gridCost)<1.e-7);
            assert(std::abs(trace.energy.savings-v.saved)<1.e-7);
        }
    }
    void compare(int index,int tigo=-1)
    {
        const auto prior=g.cfg.spec();
        const auto history=g.upgrade.history;
        const int funds=g.balanceCents;
        const auto saved=home.total.euro(),charge=home.stored,car=home.ev.stored,hour=home.hour;
        const auto q=g.upgradeOffer(index);
        economics::Cache cache;
        expected=tigo>=0?cache.tigo(g,g.settledPolicy,home,g.tigoQuote(home,tigo)):
                         cache.upgrade(g,g.settledPolicy,home,q);
        assert(expected.valid && bench.openUpgrade(g,home,6,index,tigo));
        assert(bench.upgradeView() && !bench.demo && bench.previousView==6);
        assert(bench.upgradeCents()==std::llround(100.*expected.cost));
        assert(bench.setup(0).spec()==prior && bench.setup(2).spec()==prior);
        assert(bench.renderSource(0)==0 && bench.renderSource(1)==1 && bench.renderSource(2)==0);
        assert(!bench.cycle(1,1) && !bench.policy(0) && !bench.restore(1) && !bench.setBattery(1,1,1));
        assert(!bench.requestAC(0,400) && !bench.requestAC(1,900) && !bench.pendingAC() && !bench.signAC(1,900));
        bench.togglePractice();
        // The March cases include 29 February 2028. The January case
        // completes a 365-day year before that leap day.
        assert(!bench.practice() && bench.horizon()==(home.month==1?365.:366.)*24.);
        annual();
        assert(!bench.openUpgrade(g,home,0,-1) && !bench.openUpgrade(g,home,0,-1,g.cfg.count));
        annual();
        assert(g.balanceCents==funds && !g.upgrade.orders && g.upgrade.history==history && g.cfg.spec()==prior);
        assert(g.upgrade.phase==UpgradePhase::Idle && g.upgradeOffer(index)==q);
        assert(home.stored==charge && home.ev.stored==car && home.total.euro()==saved && home.hour==hour);
        std::printf("Trial: %d cents, %.2f -> %.2f EUR/y, %.2f -> %.2f kWh/y\n",
            bench.upgradeCents(),expected.before,expected.after,expected.prior.pv,expected.planned.pv);
    }
};

void movedPanel()
{
    Trial t(1,4,Site::Tile,true);
    auto& g=t.g;
    const auto at=g.cfg.panelAnchor(0);
    const int balance=g.balanceCents;
    const auto other=g.cfg.center(1);
    assert(!g.moveInstalled(0,at.u,other.y));
    assert(!g.moveInstalled(0,at.u,10000.) && !g.panelMove.offer.valid());
    assert(g.moveInstalled(0,at.u,at.v-50.));
    assert(g.panelMove.offer.movesPanel() && !g.panelMove.offer.panelCents);
    assert(g.panelMove.offer.mountingCents==mountingPrices[int(Site::Tile)]);
    // The existing array arrived by pallet. Only a mounting kit and
    // possibly a longer lead are needed now. No second pallet charge.
    assert(g.receipt.freightCents()==9900);
    assert(!g.panelMove.offer.freightCents && !g.panelMove.offer.pallet());
    assert(g.panelMove.offer.dueCents==g.panelMove.offer.mountingCents+g.panelMove.offer.cableCents);
    assert(!g.moveInstalled(1,at.u,at.v));
    t.compare(moveOfferIndex);
    const auto oldQuote=g.panelMove.offer;
    assert(g.rotateInstalled(0));
    assert(!g.movePreview().portrait(0) && g.cfg.portrait(0));
    assert((other-g.movePreview().center(1)).size()<.001);
    Build next;
    assert(!g.previewUpgrade(oldQuote,next));
    t.compare(moveOfferIndex);
    assert(g.switchInstalled(0,Site::Balcony));
    const auto order=g.panelMove.offer;
    assert(order.mountingCents==mountingPrices[int(Site::Balcony)] && !order.panelCents);
    assert(!order.freightCents && order.dueCents==order.mountingCents+order.cableCents);
    assert(g.previewUpgrade(order,next));
    assert(next.panelSite(0)==Site::Balcony && next.retroBalcony());
    assert(next.center(0).z>next.balconyDeck() && next.center(0).x<next.balconyFront());
    assert(next.route(0).valid && next.lines[0].port==g.cfg.lines[0].port);
    assert(!g.rotateInstalled(0) && g.panelMove.offer==order);
    t.compare(moveOfferIndex);
    assert(std::abs(t.expected.prior.pv-t.expected.planned.pv)>.01);
    const auto time=t.home.hour;
    const auto saved=t.home.total.euro();
    assert(!g.orderUpgrade(moveOfferIndex));
    assert(g.commitInstalled(t.home) && !g.commitInstalled(t.home));
    assert(g.cfg.count==4 && g.cfg.panelSite(0)==Site::Balcony);
    assert(g.balanceCents==balance-order.dueCents && retrofit::balanced(g));
    assert(g.upgrade.orders==1 && g.upgrade.history.back()==order);
    assert(t.home.hour==time && t.home.total.euro()==saved && t.home.currentBuild(g.cfg));
    assert(g.switchInstalled(0,Site::Tile) && g.commitInstalled(t.home) && !g.cfg.retroBalcony());
    assert(g.cfg.panelSite(0)==Site::Tile && g.cfg.count==4);
    std::puts("Existing panel: drag, collision, rotation, balcony, exact price and two-column forecasts OK.");
}

void movedStorage()
{
    Trial t(0,2);
    auto& g=t.g;
    const int choice=t.find(2);
    assert(g.setUpgradePacks(choice,2,3) && g.beginReplacement(choice,&t.home));
    assert(g.replacementFloor(Face::OG,&t.home) && g.confirmReplacement(&t.home));
    const auto q=g.upgradeOffer(choice);
    assert(q.relocated && q.acHalfMetres==(q.acCents?30:0) && q.extraPacks==3);
    assert(q.acCents==g.replacement.draft.acLead(g.replacement.draft.outletAnchor()).cents);
    assert(t.home.trigger(Fault::Heat));
    t.compare(choice);
    auto& b=t.bench;
    assert(t.home.faulted && g.replacement.confirmed && b.setup(1).packs==3);
    const auto at=b.setup(1).unitAnchor();
    assert(at.face==Face::OG && at.u==q.targetU && at.v==q.targetV);
    assert(std::abs(b.setup(1).wireLength()-q.cableCm)<1.e-7);
    assert(b.toggle() && b.elapsed==0.);
    b.tick(.25);
    assert(std::abs(b.elapsed-.25)<1.e-8);
    for(auto jump:{Jump::Day,Jump::ThreeDays,Jump::FiveDays,Jump::Week,Jump::Month,Jump::Year})
        assert(b.jump(jump) && b.upgradeCents()==q.dueCents && b.setup(1).unitAnchor().u==q.targetU);
    t.annual();
    assert(!b.jump(Jump::Year));
    b.reset();
    assert(b.jump(Jump::Year));
    t.annual();
    assert(b.period(1) && b.restart(2028,1,31,23.75) && b.jump(Jump::Month));
    assert(!b.finished() && b.live().day==29 && b.live().month==2 && b.live(1).day==29);
    assert(b.setup(1).packs==3 && b.upgradeCents()==q.dueCents && b.renderSource(1)==1);
    assert(b.period(365) && b.restart(t.home.year,t.home.month,t.home.day,t.home.hour));
    b.finish();
    t.annual();
    assert(g.upgradeOffer(choice)==q && !g.cfg.storage() && !g.upgrade.orders);
    b.open(g.cfg,g.settledPolicy,t.home,false,0);
    assert(!b.upgradeView() && !b.upgradeCents() && b.renderSource(1)==0 && b.cycle(1,1));
}
void panels()
{
    Trial t(10,20,Site::Tile);
    const int i=t.g.upgradeCount()-1;
    assert(t.g.setPanelQuantity(8) && t.g.confirmPanelPlan());
    const auto q=t.g.upgradeOffer(i);
    t.compare(i);
    const auto& proposal=t.bench.setup(1);
    assert(t.g.panelPlanConfirmed() && t.g.cfg.count==20 && proposal.count==28);
    assert(t.bench.columns[1].pv>t.bench.columns[0].pv);
    for(int j=0;j<8;++j)
    {
        const int k=20+j;
        assert(proposal.lines[k].port==q.panelLinePort(j) && proposal.route(k).valid);
        assert(proposal.pose[k].up==q.panelSlots[j].up && proposal.pose[k].across==q.panelSlots[j].across);
    }
}
void tigo()
{
    Trial t(8,10,Site::Flat);
    const auto p=t.g.cfg.center(0);
    t.g.cfg.items=1;
    t.g.cfg.decor[0]={Item::Maple,{Face::Ground,p.x-280.,p.y},0};
    t.g.cfg.decor[0].heightCm=1350.;
    t.home.applyEnvironment(t.g.cfg);
    assert(t.home.setWeatherTest(energy::Irradiance::Cloudy));
    t.compare(-1,0);
    assert(!t.g.cfg.tigoMask && t.bench.setup(1).tigoMask==1 && t.bench.upgradeCents()==tigoUnitCents);
    assert(t.home.weatherHours()==24. && t.bench.columns[1].pv>t.bench.columns[0].pv);
}
void dcCapture()
{
    using Sky=energy::Irradiance;
    // Isolate DC clipping and exact charge-stop timing from temperature limits.
    storagecycle::setTemperatureEnabled(false);
    Trial t(2,4);
    auto& b=t.g.cfg;
    auto& l=t.home;
    b.customEnvironment=true;
    t.g.settledPolicy=Policy::Self;
    l.begin(b,Policy::Self,2027,6,1,13.);
    l.autoEvents=false;
    assert(l.setWeatherTest(Sky::Sunny));
    const auto near=[](double a,double c){ assert(std::abs(a-c)<1.e-7); };
    auto raw=b.spec();
    assert(raw.dcInputW==3600. && raw.dcChargeW==1800. && raw.storageWh==2688.);
    energy::MinuteDay forecast;
    const auto reference=energy::production(raw,5,nullptr,Sky::Sunny,1,nullptr,&forecast);
    const auto& row=reference.h[13];
    const auto& first=forecast[13*60];
    const double ac=800.,available=first.pv+first.captureW;
    // At 13:00 the unclipped input changes from minute to minute. Keep
    // the AC ceiling and potential DC surplus independent throughout.
    double hourWh=0.,quarterWh=0.;
    for(int m=0;m<60;++m)
    {
        const auto& sample=forecast[13*60+m];
        near(sample.pv,ac);
        const double watts=sample.pv+sample.captureW;
        assert(sample.captureW>0. && watts-l.load<raw.dcChargeW);
        hourWh+=watts/60.;
        if(m<15) quarterWh+=watts/60.;
    }
    // Independent check with an inverter large enough to avoid clipping.
    raw.acLimitW=3600.;
    near(hourWh,energy::production(raw,5,nullptr,Sky::Sunny,1).h[13].pv);
    assert(std::abs(quarterWh-hourWh*.25)>.01);
    assert(available>1400. && available<1800. && l.load<ac);
    near(l.pv,available);
    near(l.charge,l.pv-l.load);
    const double initialCharge=l.charge;
    near(l.gridIn+l.gridOut,0.);
    for(int i=0;i<b.count;++i)
        near(l.module[i],first.pv*row.module[i]/row.pv+first.captureW*row.capturePart[i]/row.captureW);
    // The preview follows storage acceptance even with a stationary clock.
    assert(t.g.beginEnvironment(l));
    near(t.g.environmentPreview(l),available);
    assert(l.dispatchMode(Policy::Direct,80));
    near(t.g.environmentPreview(l),ac);
    assert(!l.charge && !l.discharge);
    assert(l.dispatchMode(Policy::Self,80));
    near(t.g.environmentPreview(l),available);
    t.g.cancelEnvironment();
    const int choice=t.find(2,1);
    assert(choice>=0 && t.bench.openUpgrade(t.g,l,6,choice));
    assert(t.bench.setup(1).spec().dcChargeW==3600.); // Added BP2700
    t.bench.reset();
    t.bench.advance(1.);
    const double oneHour=hourWh-l.load;
    // Panel readings are AC-equivalent. SB3's measured cycle starts at DC.
    const double inlet=std::sqrt(.835)/(efficiency::conversion(b).percent*.01);
    for(int j=0;j<2;++j)
    {
        near(t.bench.columns[j].pv,hourWh*.001);
        near(t.bench.columns[j].charge,oneHour*.001);
        near(t.bench.live(j).stored,oneHour*inlet);
        near(t.bench.columns[j].exported,0.);
    }

    // Stop capturing DC after exactly 15 minutes. No spill to AC.
    auto almost=l;
    const double quarterCharge=quarterWh-l.load*.25;
    almost.stored=b.storage()-inlet*quarterCharge;
    almost.advance(b,Policy::Self,1.);
    near(almost.total.pv,(quarterWh+ac*.75)*.001);
    near(almost.total.charge,quarterCharge*.001);
    near(almost.total.gridOut,(ac-l.load)*.00075);
    near(almost.stored,b.storage());
    near(almost.pv,ac);
    double sum=0.;
    for(int i=0;i<b.count;++i)
    {
        const double dc=(quarterWh-ac*.25)*row.capturePart[i]/row.captureW;
        near(almost.total.module[i],(row.module[i]+dc)*.001);
        sum+=almost.total.module[i];
    }
    near(sum,almost.total.pv);
    auto demand=l;
    assert(demand.setWatts(0,3200));
    demand.setMode(0,1);
    const double need=demand.load-ac;
    assert(need>0.);
    near(demand.gridIn,need);
    near(demand.charge,available-ac);
    demand.advance(b,Policy::Self,1.);
    near(demand.total.gridIn,need*.001);
    near(demand.total.gridCost(),need*.001*Life::tariff);
    near(demand.total.used,ac*.001);
    assert(demand.trigger(Fault::Trip));
    assert(!demand.charge && !demand.pv && !demand.gridOut && !demand.gridIn);
    auto acOnly=b;
    acOnly.unit=6;
    l.commissionUpgrade(acOnly);
    near(l.pv,ac);
    near(l.charge,ac-l.load);
    assert(!acOnly.spec().dcChargeW);
    std::printf("DC: 2 kWp / 800 W, %.2f W PV, %.2f W charging, full pack and %.2f W import OK\n",
                available,initialCharge,need);
}

void packs()
{
    Trial t(4,4);
    int i=t.find(4,1);
    assert(t.g.setUpgradePacks(i,1,5));
    t.compare(i);
    assert(t.bench.setup(1).packs==5 && !t.g.cfg.packs);
    i=t.find(2,-1,0);
    assert(t.g.setUpgradePacks(i,2,4));
    t.compare(i);
    assert(t.bench.setup(1).peerPacks==4 && t.bench.setup(1).peer==2 && t.bench.setup(1).dock==0);
    assert(!t.g.cfg.paired() && t.bench.setup(1).stationCount()==2);
}

void berlinExpansion(bool thermal)
{
    storagecycle::setTemperatureEnabled(thermal);
    // Both systems start empty. The old monthly-average day only released
    // the extra usable capacity once between spring and autumn.
    Trial t(4,8,Site::Flat);
    auto& g=t.g;
    g.cfg.city=1;
    g.settledPolicy=Policy::Self;
    t.home.begin(g.cfg,g.settledPolicy,2027,1,1,9.);
    const int offer=t.find(4,1);
    assert(offer>=0);
    t.compare(offer);
    const auto& a=t.bench.columns[0];
    const auto& b=t.bench.columns[1];
    assert(a.ac==800 && b.ac==800 && a.wh==5024 && b.wh==7712 && !a.startWh && !b.startWh);
    assert(std::abs(a.demand-3200.)<1.e-6 && std::abs(a.demand-b.demand)<1.e-6);
    assert(t.bench.setup(0).spec().dcChargeW==t.bench.setup(1).spec().dcChargeW);
    // At 10% reserve, only 90% of added nameplate energy can be
    // delivered in one cycle, before the one-way discharge loss.
    const double cycle=(b.wh-a.wh)*.001*.9*std::max(.931,std::sqrt(.843));
    // The light-load house does not necessarily empty its original pack.
    // Keep an exact cell and cash ledger here. Exercise the extra capacity
    // with an explicit overnight load below, with and without temperature.
    for(int col=0;col<2;++col)
    {
        const auto& live=t.bench.live(col);
        const auto& row=t.bench.columns[col];
        assert(t.bench.setup(col).spec().storage.thermal==thermal);
        assert(std::abs(live.stored-row.startWh-live.acceptedWh+live.withdrawnWh)<1.e-5);
        if(!thermal)
        {
            // The input leg is fixed. The output leg changes with demand.
            const double inlet=.843/.931/(efficiency::conversion(t.bench.setup(col)).percent*.01);
            assert(std::abs(live.acceptedWh*.001-row.charge*inlet)<1.e-7);
            assert(std::abs(live.stored*.001-row.charge*inlet+live.withdrawnWh*.001)<1.e-7);
            assert(row.discharge<=live.withdrawnWh*.001*.931+1.e-7);
            assert(row.discharge>=live.withdrawnWh*.001*(.770*.931/.843)-1.e-7);
        }
    }
    std::printf("Berlin thermal=%d, starter delta discharge %.6f kWh, one cycle %.6f kWh\n",
        int(thermal),b.discharge-a.discharge,cycle);
    assert(std::abs((b.used-a.used)*Life::tariff-(b.saved-a.saved))<1.e-7);
    const auto improvement=b.saved-a.saved;
    auto& load=t.home.apps[t.home.installed++];
    load=Life::Appliance(0);
    load.start=22;load.end=6;load.startMinute=load.endMinute=0;load.watts=300;
    t.home.advance(g.cfg,g.settledPolicy,0.);
    t.compare(offer);
    assert(std::abs(t.bench.columns[0].demand-4076.)<1.e-6);
    assert(t.expected.annual>improvement);
    // Same installation, same weather and capacity. The added 300 W
    // overnight consumer must use the expansion on repeated cycles.
    const auto& loadedA=t.bench.columns[0];
    const auto& loadedB=t.bench.columns[1];
    assert(loadedB.discharge-loadedA.discharge>cycle);
    assert(std::abs((loadedB.used-loadedA.used)*Life::tariff-(loadedB.saved-loadedA.saved))<1.e-7);
    std::printf("Berlin 8 x 500 Wp BP2700: %.4f EUR extra saved, with 300 W overnight %.4f EUR\n",improvement,t.expected.annual);
}
}

int main()
{
    // These checks follow the installation's exact trace: no ageing of storage or modules.
    solar::TestBench::agingDefault=false;

    // The reference figures below describe conversion alone. The storage's
    // own draw has its own test, StandbyTests.
    solar::storagecycle::setOwnDrawEnabled(false);
    movedPanel();
    dcCapture();
    solar::storagecycle::setTemperatureEnabled(true);
    movedStorage();
    panels();
    tigo();
    packs();
    berlinExpansion(false);
    berlinExpansion(true);
    std::puts("Upgrade trial: all prices, annual savings, geometry, controls and original ledgers agree.");
}
