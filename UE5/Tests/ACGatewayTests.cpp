#include "../Source/Solarwerk/SolarArchive.h"
#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <cstdio>
#include <chrono>
#include <memory>
#include <filesystem>

namespace
{
using namespace solar;
struct GatewayFixture
{
    Game g;
    Life l;

    void start()
    {
        g.cfg={Site::Garden,1,0,2};
        g.plan(true);
        g.cfg.mount={Face::Ground,g.cfg.house().front-65.,-460.};
        assert(g.reviewOrder() && g.approveOrder());
        g.stage=Stage::Work;
        g.step=Step::Finish;
        g.links=g.routeCount();
        g.linkedMask=3;
        l.begin(g.cfg,g.settledPolicy,2027,6,5,9.);
        l.setInvestment(g.receipt.total,0);
        assert(g.beginUpgrade() && archive::canSave(g,l));
    }

    int choice(int id,bool extend=false)
    {
        for(int i=0;i<g.upgradeCount();++i)
        {
            const auto o=g.upgradeOffer(i);
            if(o.acStore==id && (extend?o.extendAC():o.addAC())) return i;
        }
        return -1;
    }

    void install(int id,int extra,int heads,int cents)
    {
        const int i=choice(id,!heads);
        assert(i>=0);
        const auto before=g.cfg;
        const int funds=g.balanceCents;
        if(extra) assert(g.setUpgradePacks(i,5,extra));
        const auto o=g.upgradeOffer(i);
        std::printf("model %d offset %d quantity %d existing heads %d new packs %d, %d Wh, %d cents + %d shipping/tax\n",
            id,o.acStoreOffset,o.quantity,o.streamACPrevious(),o.newPacks(),o.afterWh,o.dueCents-o.freightCents,o.freightCents);
        std::fflush(stdout);
        assert(o.valid() && o.dueCents-o.freightCents==cents && o.pallet());
        assert(o.streamACGateway()==(heads && id!=0 && streamACHeads(before.acStore)<2));
        if(heads)
        {
            assert(o.quantity==heads && o.streamACPrevious()==streamACHeads(before.acStore));
            assert(o.commissionsMeter()==!before.hasACStore() && !o.replacesStorage());
        }
        Build preview;
        assert(g.acStoreFits(i,&l) && g.previewUpgrade(o,preview));
        assert(preview.storage()==before.storage()+(heads+extra)*5024);
        assert(preview.unit==before.unit && preview.packs==before.packs+extra);
        assert(preview.stationCount()==before.stationCount() && preview.dock==-1 && preview.peer==-1);
        assert(preview.wireLength()==before.wireLength() && preview.stationWh(0)==0);
        if(id!=0)
        {
            assert(preview.acStoreLead(preview.outletAnchor()).state==aclead::State::Fixed);
            auto clash=preview;
            clash.acStoreOffset=acrack::pitch;
            assert(!clash.acStorePositionOK());
        }
        assert(g.orderUpgrade(i,&l));
        while(g.upgrade.phase!=UpgradePhase::Done) assert(g.nextUpgrade(l));
        assert(g.nextUpgrade(l) && g.cfg.storage()==preview.storage());
        assert(g.balanceCents==funds-o.dueCents);
        assert(archive::canSave(g,l));
    }
};
}

int main()
{
    namespace fs=std::filesystem;
    const auto dir=fs::temp_directory_path()/("SolarGateway-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directory(dir));
    const auto path=dir/"test.swa";
    const auto file=path.wstring();
    auto house=std::make_unique<GatewayFixture>();
    house->start();
    house->install(0,2,1,129900+2*119900);
    house->install(6,1,1,129900+39900+119900);
    house->install(7,1,1,129900+119900);
    house->install(7,2,0,2*119900);
    assert(house->choice(6)<0 && house->choice(7)<0 && house->choice(7,true)<0);
    assert(house->g.cfg.storage()==45216 && house->g.cfg.packs==6);
    assert(archive::save(file.c_str(),house->g,house->l));
    auto restored=std::make_unique<GatewayFixture>();
    int award=0;
    assert(archive::load(file.c_str(),restored->g,restored->l,award));
    assert(restored->g.upgrade.history==house->g.upgrade.history);
    assert(restored->g.cfg.storage()==45216 && restored->g.cfg.packs==6);
    restored->g.upgrade.history[1].quantity=2;
    assert(!archive::save(file.c_str(),restored->g,restored->l));
    auto named=std::make_unique<GatewayFixture>();
    named->start();
    assert(named->g.switchUpgradeMeter(named->choice(0)));
    const auto meter=named->g.upgradeOffer(named->choice(0)).meterId;
    assert(meter==meterchoice::Id::ShellyPro);
    named->install(0,0,1,129900+10290);
    assert(!named->g.switchUpgradeMeter(named->choice(6)));
    named->install(6,0,1,129900+39900);
    named->install(7,0,1,129900);
    assert(named->g.cfg.meterId==meter);
    assert(archive::save(file.c_str(),named->g,named->l));
    assert(archive::load(file.c_str(),restored->g,restored->l,award));
    assert(restored->g.cfg.meterId==meter && restored->g.cfg.storage()==15072);
    assert(fs::remove(path));
    assert(fs::remove(file+L".bak"));
    assert(fs::remove(dir));
    auto direct=std::make_unique<GatewayFixture>();
    direct->start();
    direct->install(7,6,3,3*129900+39900+6*119900);
    int withoutShipping=0;
    for(const auto& order:house->g.upgrade.history) withoutShipping+=order.dueCents-order.freightCents;
    assert(direct->g.upgrade.spentCents-direct->g.upgrade.history.back().freightCents==withoutShipping);
    std::puts("PASS: Gateway, single -> dual -> triple, packs, shared PV, retained receipt and archive");
}
