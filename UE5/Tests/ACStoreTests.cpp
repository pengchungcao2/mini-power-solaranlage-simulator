#include "../Source/Solarwerk/SolarArchive.h"
#include "../Source/Solarwerk/SolarEconomics.h"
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
        g.cfg={site,1,unit,count};
        g.plan(true);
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
    constexpr int cents[]={129900,54790,53500},wh[]={5024,2880,2400};
    constexpr double factors[]={.80,.84,.845};
    const bool named=unit==1 || unit==18;
    if(named) assert(g.switchUpgradeMeter(choice));
    const auto q=g.upgradeOffer(choice);
    assert(q.meterId==(named?meterchoice::Id::ShellyPro:meterchoice::Id::Legacy));
    assert(q.valid() && q.addAC() && q.acStore==id && q.from==unit && q.unit==unit);
    assert(!q.includesMeter() && q.commissionsMeter() && !q.creditCents && !q.newPacks() && q.connections()==1);
    assert(!q.beforeWh && q.afterWh==wh[id] && q.priceCents==cents[id] && q.dueCents==cents[id]);
    Build preview;
    assert(g.acStoreFits(choice,&l) && g.previewUpgrade(q,preview) && !g.beginReplacement(choice,&l));
    samePV(before,preview);
    assert(preview.storage()==wh[id] && !preview.spec().dcInputW && !preview.spec().dcChargeW);
    assert(preview.spec().batteryLeg==std::sqrt(factors[id]) && preview.spec().batteryLimitW==acStores[id].acOut);
    assert(economics::equipmentCents(preview)-economics::equipmentCents(before)==cents[id]);
    if(unit==0)
    {
        economics::Cache cache;
        const auto delta=cache.upgrade(g,g.settledPolicy,l,q);
        assert(delta.valid && std::abs(delta.cost-cents[id]*.01)<.00001);
        assert(delta.prior.pv==delta.planned.pv && delta.annual>0.);
    }
    auto bogus=q;
    bogus.meterId=meterchoice::Id::Solix2;
    assert(!bogus.valid() && !g.previewUpgrade(bogus,preview));
    bogus=q;
    bogus.priceCents=bogus.dueCents=1;
    assert(!g.previewUpgrade(bogus,preview));
    bogus=q;
    bogus.acStoreOffset=0;
    assert(!g.previewUpgrade(bogus,preview));
    assert(!g.cfg.hasACStore() && g.balanceCents==initial && !g.upgrade.orders);
    assert(g.orderUpgrade(choice,&l) && !g.orderUpgrade(choice,&l));
    assert(g.balanceCents==initial-cents[id] && g.upgrade.spentCents==cents[id]);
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
    assert(g.smartPage==4 && !g.receipt.hasMeter() && g.cfg.meterLan==named && g.receipt.total==invoice);
    assert(g.cfg.meterId==q.meterId && g.cfg.validMeter());
    assert(g.cfg.acStore==id && g.cfg.storage()==wh[id] && g.upgrade.history.size()==1);
    samePV(before,g.cfg);
    assert(g.links==g.routeCount() && g.linkedMask==(1ULL<<count)-1);
    l.advance(g.cfg,g.settledPolicy,4.);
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
    assert(saved.balanceCents==initial-cents[id] && saved.cfg.acStoreOffset==q.acStoreOffset);
    assert(saved.cfg.acStore==id && saved.cfg.storage()==wh[id] && loaded.h.stored==l.stored);
    samePV(before,saved.cfg);
    assert(saved.nextUpgrade(loaded.h) && !saved.orderUpgrade(choice,&loaded.h));
    for(int i=0;i<saved.upgradeCount();++i) assert(saved.upgradeOffer(i).addPanel());
    l.advance(g.cfg,g.settledPolicy,5.);
    loaded.h.advance(saved.cfg,saved.settledPolicy,5.);
    assert(l.stored==loaded.h.stored && l.total.gridIn==loaded.h.total.gridIn);
    saved.upgrade.history[0].acStore=-1;
    assert(!archive::save(path.c_str(),saved,loaded.h,award) && archive::available(path.c_str()));
    if(unit==1 && id==0 && site==Site::Garden)
    {
        assert(g.nextUpgrade(l) && g.panelLimit() && g.confirmPanelPlan());
        assert(g.orderUpgrade(0,&l));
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
    using namespace solar;
    const auto dir=fs::temp_directory_path()/("SolarAC-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directory(dir));
    for(int unit:{0,1,17,18,19})
        for(int id=0;id<acStoreCount;++id)
            addAndReload(dir,unit,unit>=18?4:2,id);
    for(auto site:{Site::Fence,Site::Balcony,Site::Wall,Site::Flat,Site::Tile}) addAndReload(dir,0,2,0,site);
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
    std::puts("ACStoreTests PASS: 20 purchases, AC self-tests, save/reload, PV retention and blackout cut-off");
}
