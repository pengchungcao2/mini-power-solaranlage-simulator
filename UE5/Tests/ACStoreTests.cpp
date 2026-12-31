#include "../Source/Solarwerk/SolarArchive.h"
#include "../Source/Solarwerk/SolarEconomics.h"
#include "../Source/Solarwerk/SolarTestBench.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <filesystem>

namespace
{
using namespace solar;
namespace fs=std::filesystem;
using Phase=UpgradePhase;
struct ACFixture
{
    Game g;
    Life h;
    void start(int unit,int count,Site site=Site::Garden)
    {
        g.cfg={site,unit==bdm600x?3:1,unit,count};
        g.plan(true);
        // Keep this long-lead fixture on the original fence stand.
        // The free-play planner now prefers a wall slot within 5 m.
        // ACPlacementTests exercises that automatic wall position.
        if(site==Site::Fence && (unit==0 || unit==bdm600x)) g.cfg.mount={};
        // Keep both separate 3 m Zendure leads within reach of the same
        // outlet even when a dual-HMS pair occupies the nearest rack slot.
        if(site==Site::Garden && acceptsACStore(unit))
            g.cfg.mount={Face::Ground,g.cfg.house().front-65.,-460.};
        assert(g.cfg.unit==unit && g.cfg.count==count && g.reviewOrder() && g.approveOrder());
        g.stage=Stage::Work;
        g.step=Step::Finish;
        g.links=g.routeCount();
        g.linkedMask=(1ULL<<count)-1;
        h.begin(g.cfg,g.settledPolicy,2027,6,5,9.);
        h.setInvestment(g.receipt.total,0);
        assert(g.beginUpgrade() && archive::canSave(g,h));
    }
};

void samePV(const Build& a,const Build& b)
{
    const auto x=a.unitAnchor(),y=b.unitAnchor();
    assert(a.unit==b.unit && a.count==b.count && a.stationCount()==b.stationCount());
    assert(x.face==y.face && x.u==y.u && x.v==y.v && a.wireLength()==b.wireLength());
    for(int i=0;i<a.count;++i)
    {
        const auto& p=a.lines[i];
        const auto& q=b.lines[i];
        assert(a.stationFor(i)==b.stationFor(i) && a.inputFor(i)==b.inputFor(i));
        assert(p.port==q.port && p.feed==q.feed && p.bends==q.bends && p.reverse==q.reverse);
        for(int j=0;j<p.bends;++j)
            assert(p.via[j].u==q.via[j].u && p.via[j].v==q.via[j].v && p.via[j].face==q.via[j].face);
    }
}

void maxExpansion(const fs::path& dir,int unit)
{
    ACFixture x;
    x.start(unit,unit==18?4:2,unit==bdm600x?Site::Fence:Site::Garden);
    auto& g=x.g;
    auto& home=x.h;
    const auto bare=g.cfg;
    const int choice=bare.nep()?0:g.upgradeCount()-acStoreCount+solarbankMaxAC, balance=g.balanceCents;
    assert(choice>=0 && (!bare.nep() || choice==0));
    assert(g.upgradePackLimit(choice,bp7000Pack)==5);
    assert(!g.setUpgradePacks(choice,2,1) && !g.setUpgradePacks(choice,bp7000Pack,6));
    assert(g.setUpgradePacks(choice,bp7000Pack,2));
    const auto first=g.upgradeOffer(choice);
    const int packCost=126634;
    assert(first.addAC() && !first.extendAC() && first.acStore==solarbankMaxAC && first.extraPacks==2 &&
           first.extraCents==2*packCost && first.dueCents==148900+7390+2*packCost+(bare.nep()?3790:0) && first.afterWh==21000);
    assert(first.commissionsMeter() && first.meterId==meterchoice::Id::Solix2 && first.pallet() && !first.freightCents);
    Build preview;
    assert(g.acStoreFits(choice,&home) && g.previewUpgrade(first,preview));
    assert(!g.cfg.hasACStore() && !g.cfg.storage() && g.balanceCents==balance);
    assert(first.bought15()==bare.nep() && first.cableCents==preview.acStoreLead(preview.outletAnchor()).cents);
    const auto spec=preview.spec();
    assert(!spec.dcInputW && !spec.dcChargeW && spec.acChargeW==3000. && spec.batteryLimitW==bare.installedACW());
    assert(spec.acLimitW==bare.installedACW() && preview.stationWh(0)==0 && preview.storage()==21000.);
    assert(preview.equipmentHeight(0)==bare.equipmentHeight(0) && preview.equipmentHeight(acrack::acTower)>90.);
    assert(economics::equipmentCents(preview)-economics::equipmentCents(bare)==first.dueCents-first.cableCents);
    samePV(bare,preview);
    assert(g.orderUpgrade(choice,&home));
    while(g.upgrade.phase!=Phase::Done) assert(g.nextUpgrade(home));
    assert(g.nextUpgrade(home) && g.cfg.storage()==21000. && g.cfg.packs==2);
    TestBench bench;
    bench.open(g.cfg,g.settledPolicy,home,false,0);
    assert(bench.batteryPacks(1)==2 && bench.batteryPack(1)==bp7000Pack && bench.batteryLimit(1)==5);
    assert(!bench.setBattery(1,2,1) && !bench.setBattery(1,bp7000Pack,6));
    if(bare.nep()) assert(bench.acMaximum(1)==600 && !bench.requestAC(1,800));
    else
    {
        assert(bench.acMaximum(1)==3500 && !bench.requestAC(1,3600));
        assert(bench.requestAC(1,3500) && !bench.signedAC(1) && bench.setup(1).acLimitW()==800.);
        assert(!bench.signAC(1,3300) && bench.signAC(1,3500));
        const auto trial=bench.setup(1).spec();
        assert(trial.busLimitW()==3500. && trial.acChargeW==3500. && trial.acLimitW==800.);
        assert(trial.backupLimitW==3500.);
    }
    assert(bench.setBattery(1,bp7000Pack,5) && bench.setup(1).storage()==42000.);
    assert(!bench.signedAC(1) && bench.setup(1).acLimitW()==bare.installedACW());
    assert(bench.restore(1) && bench.setup(1).storage()==21000. && g.cfg.packs==2);
    assert(g.upgradePackLimit(0,bp7000Pack)==3 && !g.setUpgradePacks(0,bp7000Pack,4));
    assert(g.setUpgradePacks(0,bp7000Pack,3));
    const auto extra=g.upgradeOffer(0);
    assert(extra.extendAC() && !extra.addAC() && !extra.commissionsMeter() && extra.quantity==3 &&
           extra.beforeWh==21000 && extra.afterWh==42000 && extra.dueCents==3*packCost && !extra.freightCents);
    assert(g.previewUpgrade(extra,preview) && g.orderUpgrade(0,&home));
    while(g.upgrade.phase!=Phase::Done) assert(g.nextUpgrade(home));
    assert(g.nextUpgrade(home) && g.cfg.packs==5 && g.cfg.storage()==42000.);
    assert(g.cfg.meterId==first.meterId && g.cfg.acStoreOffset==first.acStoreOffset);
    // The fence installation needs a 15 m lead on the first purchase only.
    const int installedCost=148900+7390+5*packCost+(bare.nep()?3790:0);
    assert(!extra.bought15() && first.bought15()==bare.nep());
    assert(g.balanceCents==balance-installedCost && g.upgrade.spentCents==installedCost);
    for(int i=0;i<g.upgradeCount();++i) assert(g.upgradeOffer(i).addPanel());
    samePV(bare,g.cfg);
    const auto path=(dir/("max-"+std::to_string(unit)+".swa")).wstring();
    assert(archive::save(path.c_str(),g,home));
    ACFixture restored;
    int award=0;
    assert(archive::load(path.c_str(),restored.g,restored.h,award));
    assert(restored.g.upgrade.history==g.upgrade.history && restored.g.cfg.storage()==42000.);
    assert(restored.g.balanceCents==g.balanceCents && restored.h.currentBuild(restored.g.cfg));
    assert(restored.h.backupW()==3500. && restored.h.gridBatteryW()==bare.installedACW());
    samePV(bare,restored.g.cfg);
    restored.g.cfg.packs=4;
    assert(!archive::save(path.c_str(),restored.g,restored.h) && archive::available(path.c_str()));
    std::printf("PASS Max AC, micro=%d, 2+3 BP7000, 42000 Wh, cost=%d, save/reload and comparison\n",unit,g.upgrade.spentCents);
}

void acExpansion(const fs::path& dir,int id,int pack,int count)
{
    ACFixture f;
    f.start(0,2);
    auto& g=f.g;
    const auto bare=g.cfg;
    const int choice=g.upgradeCount()-acStoreCount+id;
    const int limit=acStackLimit(id,pack);
    assert(limit>0 && g.upgradePackLimit(choice,pack)==limit);
    const int incompatible=pack==9?7:9;
    assert(!g.setUpgradePacks(choice,incompatible,1) && !g.setUpgradePacks(choice,pack,limit+1));
    const auto base=g.upgradeOffer(choice);
    assert(g.setUpgradePacks(choice,pack,count));
    const auto quote=g.upgradeOffer(choice);
    constexpr int sets[]={54790,94900,131780,174900};
    constexpr int weights[]={38000,64300,90600,116900};
    const int extra=id==1?sets[count]-sets[0]:count*storagePacks[pack].cents;
    assert(quote.valid() && quote.addAC() && quote.extraCents==extra && quote.extraPacks==count);
    assert(quote.legacyACSet()==(id==1 && count>0));
    assert(quote.dueCents==base.dueCents+extra && quote.afterWh==acStores[id].wh+count*storagePacks[pack].wh);
    if(id==1) assert(quote.grams==weights[count] && !quote.pallet() && !quote.freightCents);
    Build p;
    assert(g.previewUpgrade(quote,p));
    assert(p.storage()==quote.afterWh && p.acStorageWh()==quote.afterWh);
    assert(economics::equipmentCents(p)-economics::equipmentCents(bare)==quote.dueCents);
    const auto branch=p.acStoreOrigin();
    p.packs=0; p.pack=-1;
    const auto lower=p.acStoreOrigin();
    assert(std::abs(branch.z-lower.z-count*packPitch(pack))<1.e-6);
    auto tampered=quote;
    tampered.extraPack=incompatible;
    assert(!tampered.valid());
    assert(g.setUpgradePacks(choice,pack,0) && g.upgradeOffer(choice)==base);
    assert(g.setUpgradePacks(choice,pack,count) && g.upgradeOffer(choice)==quote);
    const int initial=g.balanceCents;
    auto buy=[&](int i)
    {
        assert(g.orderUpgrade(i,&f.h));
        while(g.upgrade.phase!=Phase::Done) assert(g.nextUpgrade(f.h));
        assert(g.nextUpgrade(f.h));
    };
    buy(choice);
    assert(g.cfg.acStore==id && g.balanceCents==initial-quote.dueCents);
    int cost=quote.dueCents;
    if(count<limit)
    {
        assert(g.upgradePackLimit(0,pack)==limit-count);
        assert(g.setUpgradePacks(0,pack,limit-count));
        const auto add=g.upgradeOffer(0);
        assert(add.valid() && add.extendAC() && !add.legacyACSet() && !add.commissionsMeter());
        assert(add.beforeWh==quote.afterWh && add.afterWh==acStores[id].wh+limit*storagePacks[pack].wh);
        assert(add.dueCents==(limit-count)*storagePacks[pack].cents);
        cost+=add.dueCents;
        buy(0);
    }
    assert(g.balanceCents==initial-cost && g.upgrade.spentCents==cost);
    assert(g.cfg.packs==limit && g.cfg.pack==pack && g.cfg.storage()==acStores[id].wh+limit*storagePacks[pack].wh);
    for(int i=0;i<g.upgradeCount();++i) assert(!g.upgradeOffer(i).extendAC());
    samePV(bare,g.cfg);
    const auto path=(dir/("extra-"+std::to_string(id)+"-"+std::to_string(count)+".swa")).wstring();
    assert(archive::save(path.c_str(),g,f.h));
    ACFixture loaded;
    int award=0;
    assert(archive::load(path.c_str(),loaded.g,loaded.h,award));
    assert(loaded.g.upgrade.history==g.upgrade.history && loaded.g.cfg.storage()==g.cfg.storage());
    assert(loaded.g.balanceCents==g.balanceCents && loaded.h.currentBuild(loaded.g.cfg));
    samePV(bare,loaded.g.cfg);
    std::printf("PASS AC=%d pack=%d first=%d final=%d paid=%d\n",id,pack,count,limit,cost);
}

void addAndReload(const fs::path& dir,int unit,int count,int id,Site site=Site::Garden)
{
    ACFixture x;
    x.start(unit,count,site);
    auto& g=x.g;
    auto& l=x.h;
    const auto before=g.cfg;
    const auto invoice=g.receipt.total,initial=g.balanceCents;
    const auto path=(dir/("case-"+std::to_string(int(site))+"-"+std::to_string(unit)+"-"+std::to_string(id)+".swa")).wstring();
    const int choice=g.upgradeCount()-acStoreCount+id;
    constexpr int basePrices[]={129900,54790,53500,148900,139900,160900,299700,429600};
    constexpr int wh[]={5024,2880,2400,7000,8038,8038,10048,15072};
    constexpr double factors[]={.80,.84,.845,.835,.854,.868,.80,.80};
    static_assert(std::size(basePrices)==acStoreCount && std::size(wh)==acStoreCount && std::size(factors)==acStoreCount);
    const bool maxAC=id==solarbankMaxAC;
    const bool named=unit==1 || unit==18;
    // 15003 includes the Dual CT. The other AC products are solo prices.
    const int cents=basePrices[id]+(named?10290:maxAC?7390:streamACHeads(id)?0:6890);
    if(named) assert(g.switchUpgradeMeter(choice));
    const auto q=g.upgradeOffer(choice);
    assert(q.meterId==(maxAC?(named?meterchoice::next(solarbankMaxUnit,-1,meterchoice::Id::Solix2):meterchoice::Id::Solix2):
        named?meterchoice::Id::ShellyPro:meterchoice::Id::Legacy));
    assert(q.valid() && q.addAC() && q.acStore==id && q.from==unit && q.unit==unit);
    assert(!q.includesMeter() && q.commissionsMeter() && !q.creditCents && !q.newPacks() && q.connections()==1);
    assert(!q.beforeWh && q.afterWh==wh[id] && q.priceCents==cents && q.dueCents==cents);
    assert(!q.freightCents && q.pallet()==(id!=1 && id!=2));
    Build preview;
    assert(g.acStoreFits(choice,&l) && g.previewUpgrade(q,preview) && !g.beginReplacement(choice,&l));
    if(site==Site::Fence && (id==1 || id==2))
    {
        // The HMS and the independent Zendure rack are both beyond their
        // supplied lengths. Neither gets a fictitious accessory or charge.
        const auto outlet=preview.outletAnchor();
        const auto primary=preview.acLead(outlet),rack=preview.acStoreLead(outlet);
        assert(primary.cm>500. && primary.cm<=1500. && primary.state==aclead::State::Unavailable);
        assert(rack.cm>300. && rack.cm<=1500. && rack.state==aclead::State::Unavailable);
        assert(preview.acLeadsFit(outlet) && !rack.number() && !rack.cents && !q.cableCents && !q.bought15());
        for(int i=0;i<g.receipt.size;++i)
            assert(g.receipt.rows[i].kind!=Supply::AC && g.receipt.rows[i].kind!=Supply::BatteryAC);
    }
    samePV(before,preview);
    assert(preview.storage()==wh[id] && !preview.spec().dcInputW && !preview.spec().dcChargeW);
    assert(preview.spec().batteryLeg==std::sqrt(factors[id]) &&
           preview.spec().batteryLimitW==std::min<double>(preview.installedACW(),acStores[id].acOut));
    assert(preview.spec().acChargeW==((id==4 || id==5)?preview.acLimitW():acStores[id].acIn));
    assert(economics::equipmentCents(preview)-economics::equipmentCents(before)==cents);
    if(unit==0)
    {
        economics::Cache cache;
        const auto delta=cache.upgrade(g,g.settledPolicy,l,q);
        assert(delta.valid && std::abs(delta.cost-cents*.01)<.00001);
        // The same PV array produces the same kWh. With little surplus,
        // battery losses can outweigh the additional savings. These
        // scenarios have no EV tariff, so check both ledger differences.
        assert(delta.prior.pv==delta.planned.pv);
        assert(std::abs(delta.billDelta-(delta.planned.gridIn-delta.prior.gridIn)*Life::tariff)<1.e-7);
        assert(std::abs(delta.annual-(delta.planned.savings-delta.prior.savings))<1.e-7);
    }
    auto bogus=q;
    bogus.meterId=maxAC?meterchoice::Id::ZenCT:meterchoice::Id::Solix2;
    assert(!bogus.valid() && !g.previewUpgrade(bogus,preview));
    bogus=q;
    bogus.priceCents=bogus.dueCents=1;
    assert(!g.previewUpgrade(bogus,preview));
    bogus=q;
    bogus.acStoreOffset=0;
    assert(!g.previewUpgrade(bogus,preview));
    assert(!g.cfg.hasACStore() && g.balanceCents==initial && !g.upgrade.orders);
    assert(g.orderUpgrade(choice,&l) && !g.orderUpgrade(choice,&l));
    assert(g.balanceCents==initial-cents && g.upgrade.spentCents==cents);
    for(auto phase:{Phase::Mail,Phase::Delivery,Phase::Unpack,Phase::Isolate,Phase::Place,Phase::Reconnect})
    {
        assert(g.upgrade.phase==phase && !archive::canSave(g,l) && !g.cfg.hasACStore());
        assert(g.nextUpgrade(l));
    }
    assert(g.acUpgrade() && !g.ac.seated() && g.upgrade.links==1 && l.isolated);
    ACInput plug;
    plug.direction=1;
    for(int i=0;i<80 && !g.ac.seated();++i) assert(!g.operateAC(1./60.,plug,&l));
    assert(g.ac.seated() && !g.cfg.hasACStore());
    for(int i=0;i<110 && g.acUpgrade();++i) g.operateAC(1./60.,{},&l);
    assert(g.ac.tested() && g.upgrade.phase==Phase::Done && !l.isolated && !l.stored);
    assert(g.smartPage==4 && !g.receipt.hasMeter() && g.cfg.meterLan==(q.meterId==meterchoice::Id::ShellyPro) && g.receipt.total==invoice);
    assert(g.cfg.meterId==q.meterId && g.cfg.validMeter());
    assert(g.cfg.acStore==id && g.cfg.storage()==wh[id] && g.upgrade.history.size()==1);
    samePV(before,g.cfg);
    assert(g.links==g.routeCount() && g.linkedMask==(1ULL<<count)-1);
    // At midday some vertical sites have no surplus in the daily series.
    // Exercise a charged save at every location and leave the trial before saving.
    if(site!=Site::Garden) assert(l.setWeatherTest(energy::Irradiance::Sunny));
    l.advance(g.cfg,g.settledPolicy,4.);
    if(site!=Site::Garden) assert(l.setWeatherTest(energy::Irradiance::Typical));
    assert(l.stored>0. && archive::save(path.c_str(),g,l,123));
    // The existing grid-side inverter cannot supply the emergency circuit.
    // During a daytime grid failure only previously stored energy is usable.
    auto blackout=std::make_unique<Life>(l);
    const auto production=l.total.pv,charge=l.total.charge;
    assert(l.pv>0. && blackout->trigger(Fault::Trip));
    assert(!blackout->pv && !blackout->charge && !blackout->discharge && blackout->toggleBackup());
    blackout->advance(g.cfg,g.settledPolicy,.5);
    assert(blackout->outage() && !blackout->pv && !blackout->gridIn && !blackout->gridOut);
    assert(blackout->total.pv==production && blackout->total.charge==charge && blackout->stored<=l.stored);
    for(int i=0;i<count;++i) assert(!blackout->module[i]);
    archive::Details details;
    assert(archive::inspect(path.c_str(),details) && archive::renameSlot(path.c_str(),details.revision,L"AC-Test"));
    ACFixture loaded;
    int award=0;
    assert(archive::load(path.c_str(),loaded.g,loaded.h,award) && award==123);
    auto& saved=loaded.g;
    assert(saved.upgrade.offer==q && saved.upgrade.history==g.upgrade.history);
    assert(saved.cfg.meterId==q.meterId && saved.cfg.validMeter());
    assert(saved.balanceCents==initial-cents && saved.cfg.acStoreOffset==q.acStoreOffset);
    assert(saved.cfg.acStore==id && saved.cfg.storage()==wh[id] && loaded.h.stored==l.stored);
    samePV(before,saved.cfg);
    assert(saved.nextUpgrade(loaded.h) && !saved.orderUpgrade(saved.upgradeCount(),&loaded.h));
    for(int i=0;i<saved.upgradeCount();++i)
    {
        const auto candidate=saved.upgradeOffer(i);
        assert(candidate.addPanel() ||
               (candidate.extendAC() && candidate.acStore==id && acStackLimit(id,candidate.pack)>0) ||
               (candidate.streamACUpgrade() && candidate.streamACPrevious()==streamACHeads(id)));
    }
    l.advance(g.cfg,g.settledPolicy,5.);
    loaded.h.advance(saved.cfg,saved.settledPolicy,5.);
    assert(l.stored==loaded.h.stored && l.total.gridIn==loaded.h.total.gridIn);
    // Loading an AC upgrade must not transfer its appliance without
    // its receipt into the next new game. The source slot stays intact.
    {
        auto fresh=std::make_unique<ACFixture>(loaded);
        fresh->g.reset();
        auto& next=fresh->g;
        assert(next.cfg.acStore==-1 && next.cfg.acStoreOffset==0 && next.upgrade.history.empty());
        next.plan(true);
        assert(next.reviewOrder() && next.approveOrder());
        next.stage=Stage::Work;
        next.step=Step::Finish;
        next.links=next.routeCount();
        next.linkedMask=(1ULL<<count)-1;
        fresh->h=Life{};
        fresh->h.begin(next.cfg,next.settledPolicy,2027,6,5,9.);
        fresh->h.setInvestment(next.receipt.total,0);
        assert(next.beginUpgrade() && archive::canSave(next,fresh->h));
        auto copy=path+L".fresh";
        assert(archive::save(copy.c_str(),next,fresh->h));
        int score=-1;
        assert(archive::load(copy.c_str(),next,fresh->h,score));
        assert(!next.cfg.hasACStore() && next.upgrade.history.empty());
        assert(archive::load(path.c_str(),next,fresh->h,score) && score==123);
        assert(next.cfg.acStore==id && next.cfg.acStoreOffset==q.acStoreOffset && next.upgrade.history==g.upgrade.history);
        fs::remove(copy);
    }
    saved.upgrade.history[0].acStore=-1;
    assert(!archive::save(path.c_str(),saved,loaded.h,award) && archive::available(path.c_str()));
    if(unit==1 && id==0 && site==Site::Garden)
    {
        assert(g.nextUpgrade(l) && g.panelLimit() && g.confirmPanelPlan());
        int panelIndex=0;
        while(panelIndex<g.upgradeCount() && !g.upgradeOffer(panelIndex).addPanel()) ++panelIndex;
        assert(panelIndex<g.upgradeCount() && g.orderUpgrade(panelIndex,&l));
        while(g.upgrade.phase!=Phase::Done) assert(g.nextUpgrade(l));
        assert(g.cfg.count==count+1 && g.cfg.acStore==id && archive::save(path.c_str(),g,l));
        assert(archive::load(path.c_str(),saved,loaded.h,award));
        assert(saved.cfg.count==count+1 && saved.cfg.acStore==id && saved.upgrade.history.size()==2);
    }
    std::printf("PASS site=%d HMS=%d PV=%d ac=%d cost=%d Wh=%d offset=%d\n",int(site),unit,count,id,q.dueCents,q.afterWh,q.acStoreOffset);
}
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    // These checks follow the installation's exact trace: no ageing of storage or modules.
    solar::TestBench::agingDefault=false;
    using namespace solar;
    const auto dir=fs::temp_directory_path()/("SolarAC-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directory(dir));
    for(int n=0;n<=3;++n) acExpansion(dir,1,9,n);
    acExpansion(dir,2,7,2);
    acExpansion(dir,0,5,1);
    for(int id:{1,18,bdm600x}) maxExpansion(dir,id);
    for(int unit:{0,1,17,18,19})
        for(int id=0;id<acStoreCount;++id)
            addAndReload(dir,unit,unit>=18?4:2,id);
    for(auto site:{Site::Fence,Site::Balcony,Site::Wall,Site::Flat,Site::Tile}) addAndReload(dir,0,2,0,site);
    for(int id:{1,2}) addAndReload(dir,0,2,id,Site::Fence);
    ACFixture noFunds;
    noFunds.start(0,2);
    auto& g=noFunds.g;
    g.receipt.start=g.budgetCents=g.receipt.total;
    g.balanceCents=0;
    assert(!g.orderUpgrade(g.upgradeCount()-1,&noFunds.h) && !g.upgrade.orders && !g.balanceCents);
    ACFixture integrated;
    integrated.start(2,2);
    for(int i=0;i<integrated.g.upgradeCount();++i) assert(!integrated.g.upgradeOffer(i).addAC());
    fs::remove_all(dir);
    std::puts("ACStoreTests PASS: purchases, AC self-tests, save/reload, PV retention and blackout cut-off");
    return 0;
}
