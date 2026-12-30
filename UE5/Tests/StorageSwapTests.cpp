#include "../Source/Solarwerk/SolarArchive.h"
#include "../Source/Solarwerk/SolarEconomics.h"
#include "../Source/Solarwerk/SolarAuxiliary.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <filesystem>

namespace
{
using namespace solar;
namespace fs=std::filesystem;

struct Project
{
    Game g;
    Life home;
    explicit Project(int unit,int panels=4)
    {
        g.cfg={Site::Garden,1,unit,panels};
        g.plan(true);
        g.cfg.mount={Face::Ground,g.cfg.house().front-65.,-460.};
        assert(g.cfg.unit==unit && g.reviewOrder() && g.approveOrder());
        g.stage=Stage::Work;
        g.step=Step::Finish;
        g.links=g.routeCount();
        g.linkedMask=(1ULL<<panels)-1;
        home.begin(g.cfg,g.settledPolicy,2027,6,5,10.);
        home.setInvestment(g.receipt.total,0);
        assert(g.beginUpgrade() && archive::canSave(g,home));
    }

    int choose(int id,bool rack=false)
    {
        for(int i=0;i<g.upgradeCount();++i)
        {
            const auto o=g.upgradeOffer(i);
            if(o.addPanel() || o.expansion() || o.pair()) continue;
            if(rack?o.addAC() && o.acStore==id:!o.addAC() && o.unit==id) return i;
        }
        return -1;
    }

    void purchase(int i)
    {
        assert(i>=0);
        const int cash=g.balanceCents;
        const auto original=g.cfg;
        const auto before=home.total;
        const auto q=g.upgradeOffer(i);
        Build preview;
        assert(q.valid() && g.previewUpgrade(q,preview));
        assert(g.cfg.unit==original.unit && g.cfg.storage()==original.storage() && cash==g.balanceCents);
        assert(g.orderUpgrade(i,&home));
        while(g.upgrade.phase!=UpgradePhase::Done) assert(g.nextUpgrade(home));
        assert(g.nextUpgrade(home) && !g.upgrade.swapCatalog);
        assert(g.cfg.unit==preview.unit && g.cfg.storage()==q.afterWh && g.cfg.acStore==preview.acStore);
        assert(home.currentBuild(g.cfg) && home.total.pv==before.pv && home.total.load==before.load);
        assert(g.cfg.validMeter() && g.balanceCents==cash-q.dueCents && retrofit::balanced(g));
        for(int j=0;j<original.count;++j)
        {
            assert((g.cfg.center(j)-original.center(j)).size()<1.e-7);
            assert(g.cfg.lines[j].port==original.lines[j].port);
        }
    }

    void roundTrip(const fs::path& path)
    {
        const auto file=path.wstring();
        assert(archive::save(file.c_str(),g,home));
        auto loaded=std::make_unique<Game>();
        auto live=std::make_unique<Life>();
        int award=0;
        assert(archive::load(file.c_str(),*loaded,*live,award));
        assert(loaded->cfg.unit==g.cfg.unit && loaded->cfg.acStore==g.cfg.acStore);
        assert(loaded->cfg.peer==g.cfg.peer && loaded->cfg.dock==g.cfg.dock && loaded->cfg.storage()==g.cfg.storage());
        for(int i=0;i<g.cfg.count;++i)
            assert(loaded->cfg.stationFor(i)==g.cfg.stationFor(i) && loaded->cfg.inputFor(i)==g.cfg.inputFor(i));
        assert(loaded->cfg.meterId==g.cfg.meterId && loaded->cfg.pack==g.cfg.pack && loaded->cfg.packs==g.cfg.packs);
        assert(loaded->receipt.unit==g.receipt.unit && loaded->receipt.total==g.receipt.total);
        assert(loaded->upgrade.history==g.upgrade.history && loaded->balanceCents==g.balanceCents);
        assert(!loaded->upgrade.swapCatalog && live->currentBuild(loaded->cfg) && live->stored==home.stored);
        fs::remove(path);
    }
};

int maxOffer(const Game& g)
{
    int found=-1;
    for(int i=0;i<g.upgradeCount();++i)
    {
        const auto q=g.upgradeOffer(i);
        if(!q.pair() || q.unit!=solarbankMaxUnit) continue;
        assert(found<0);
        found=i;
    }
    return found;
}

void maxDock(const fs::path& dir)
{
    static_assert(connectionFor(4,solarbankMaxUnit)==0 && connectionFor(2,solarbankMaxUnit)<0 &&
                  connectionFor(solarbankMaxUnit,4)<0);
    for(const int panels:{1,2,4})
    {
        auto project=std::make_unique<Project>(4,panels);
        auto& p=*project;
        auto& g=p.g;
        if(panels==4)
        {
            int pack=-1;
            for(int i=0;i<g.upgradeCount();++i) if(g.upgradeOffer(i).pack==2) pack=i;
            p.purchase(pack);
            assert(g.cfg.packs==1 && g.cfg.pack==2);
        }
        p.roundTrip(dir/"solo.swa");
        const auto original=g.cfg;
        const int i=maxOffer(g);
        assert(i>=0 && !retrofit::describe(g,solarbankMaxUnit,-1).valid());
        const auto q=g.upgradeOffer(i);
        assert(q.valid() && q.from==4 && q.station==1 && q.dock==0 && q.newDock() && q.connections()==2);
        assert(q.priceCents==devicePrices[solarbankMaxUnit]+interconnects[0].cents && q.dueCents==220290 &&
               q.dockCents==28390 && !q.includesMeter() && !q.creditCents && !q.newPacks());
        assert(!g.upgradePackLimit(i,bp7000Pack) && !g.setUpgradePacks(i,bp7000Pack,1));
        auto invalid=q;
        invalid.dockCents=0;
        Build draft;
        assert(!invalid.valid() && !g.previewUpgrade(invalid,draft));
        p.purchase(i);
        const auto& b=g.cfg;
        assert(b.maxDocked() && b.unit==4 && b.peer==solarbankMaxUnit && b.dock==0 && b.third==-1);
        assert(b.pack==original.pack && b.packs==original.packs && b.storage()==original.storage()+7000.);
        assert(b.meterId==original.meterId && b.pvStations()==1 && b.stationInputs(1)==0);
        for(int j=0;j<b.count;++j) assert(b.stationFor(j)==0 && b.inputFor(j)==original.inputFor(j));
        assert(maxOffer(g)<0 && !retrofit::describe(g,4,-1,0).valid());
        for(int k=0;k<g.upgradeCount();++k) assert(!g.upgradeOffer(k).pair());
        p.roundTrip(dir/"dock.swa");
        auto& paid=g.upgrade.history[g.upgrade.orders-1];
        assert(paid.newDock() && paid.unit==solarbankMaxUnit && paid.pallet() && !paid.freightCents);
        paid.dockCents=0;
        assert(!archive::save((dir/"missing-dock.swa").wstring().c_str(),g,p.home));
    }
    std::puts("PASS 4 Pro + Max, 1/2/4 PV on original inputs, existing BP5000, one Power Dock, archive");
}

void dcHead(const fs::path& dir)
{
    auto project=std::make_unique<Project>(2);
    auto& p=*project;
    auto& g=p.g;
    const auto invoice=g.receipt;
    // Install a matching accessory first. It must leave with the old head.
    int pack=-1;
    for(int i=0;i<g.upgradeCount();++i) if(g.upgradeOffer(i).pack==1) pack=i;
    p.purchase(pack);
    assert(g.cfg.packs==1 && g.cfg.pack==1);
    p.home.stored=4000.;
    g.upgrade.swapCatalog=true;
    assert(p.choose(2)<0 && g.upgradeCount()<=9);
    const int zen=p.choose(3);
    auto q=g.upgradeOffer(zen);
    assert(q.replacesStorage() && q.includesMeter() && !q.creditCents && q.dueCents==devicePrices[3]+6890);
    assert(q.beforeWh>q.afterWh && !g.setUpgradePacks(zen,1,1));
    assert(g.switchUpgradeMeter(zen,1));
    const auto meter=g.upgradeOffer(zen).proposedMeter();
    assert(g.beginReplacement(zen,&p.home) && g.replacement.valid);
    assert(!g.replacement.draft.packs && g.replacement.draft.pack==-1 && g.confirmReplacement(&p.home));
    p.purchase(zen);
    assert(g.cfg.unit==3 && !g.cfg.packs && g.cfg.meterId==meter && p.home.stored==1920.);
    assert(g.receipt.unit==invoice.unit && g.receipt.total==invoice.total && g.receipt.meterNumber()==invoice.meterNumber());
    g.upgrade.swapCatalog=true;
    const int eco=p.choose(7);
    q=g.upgradeOffer(eco);
    assert(q.replacesStorage() && q.beforeWh==q.afterWh && q.valid());
    p.purchase(eco);
    assert(g.cfg.unit==7 && g.cfg.meterId==meterchoice::Id::Eco && p.home.stored==1920.);
    g.upgrade.swapCatalog=true;
    const int solix=p.choose(4);
    assert(g.setUpgradePacks(solix,2,1) && !g.setUpgradePacks(solix,3,1));
    p.purchase(solix);
    assert(g.cfg.pack==2 && g.cfg.packs==1 && g.cfg.storage()==10048. && p.home.stored==1920.);
    p.roundTrip(dir/"heads.swa");
    g.upgrade.swapCatalog=true;
    const int index=p.choose(16);
    assert(index>=0);
    const int funds=g.balanceCents;
    g.balanceCents=0;
    assert(!g.orderUpgrade(index,&p.home) && g.upgrade.orders==4);
    g.balanceCents=funds;
    std::puts("PASS Anker + BP2700 -> Zendure -> EcoFlow -> Anker + BP5000, cap, meter, price, save/reload");
}

void acBranch(const fs::path& dir)
{
    auto project=std::make_unique<Project>(1);
    auto& p=*project;
    auto& g=p.g;
    const double lead=g.cfg.wireLength();
    const int start=p.choose(solarbankMaxAC,true);
    assert(start>=0 && g.setUpgradePacks(start,bp7000Pack,2));
    p.purchase(start);
    assert(g.cfg.storage()==21000.);
    g.upgrade.swapCatalog=true;
    const int next=p.choose(0,true);
    assert(g.upgradeCount()==acStoreCount-1 && p.choose(solarbankMaxAC,true)<0);
    assert(g.upgradeOffer(next).replacesStorage() && g.acStoreFits(next,&p.home));
    p.purchase(next);
    assert(g.cfg.acStore==0 && g.cfg.storage()==5024. && g.cfg.pack==-1 && !g.cfg.packs);
    g.upgrade.swapCatalog=true;
    p.purchase(p.choose(1,true));
    assert(g.cfg.unit==1 && g.cfg.acStore==1 && g.cfg.storage()==2880. && g.cfg.wireLength()==lead);
    p.roundTrip(dir/"rack.swa");
    std::puts("PASS Max AC + 2 BP7000 -> EcoFlow AC -> Zendure AC, original inverter and PV wiring, save/reload");
}

void sharedAC(const fs::path& dir)
{
    auto project=std::make_unique<Project>(2);
    auto& p=*project;
    auto& g=p.g;
    const auto ac=auxiliary::plan(g,{0,1,0,0},&p.home);
    assert(ac.ready() && auxiliary::install(g,p.home,ac.order));
    const auto at=auxiliary::rack(g.cfg).acStoreAnchor();
    assert(g.cfg.sharedStore==0 && !g.cfg.hasACStore() && !retrofit::acQuote(g,1).valid());
    g.upgrade.swapCatalog=true;
    const int zen=p.choose(3);
    assert(zen>=0 && g.replacementFits(zen,&p.home) && !g.beginReplacement(zen,&p.home));
    auto other=g.cfg.unitAnchor();
    other.v+=10.;
    Build next;
    assert(!retrofit::exchange(g,g.upgradeOffer(zen),other,next,&p.home).valid());
    p.purchase(zen);
    const auto after=auxiliary::rack(g.cfg).acStoreAnchor();
    assert(g.cfg.sharedStore==0 && at.face==after.face && at.u==after.u && at.v==after.v);
    assert(g.cfg.totalStorage()==1920+acStores[0].wh);
    p.roundTrip(dir/"shared.swa");
    std::puts("PASS Anker -> Zendure with shared AC, rack position unchanged, save/reload");
}
}

int main()
{
    const auto dir=fs::temp_directory_path()/("SolarSwap-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directory(dir));
    maxDock(dir);
    dcHead(dir);
    acBranch(dir);
    sharedAC(dir);
    fs::remove(dir);
}
