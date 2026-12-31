#include "../Source/Solarwerk/SolarAuxiliary.h"
#include "../Source/Solarwerk/SolarArchive.h"
#include "../Source/Solarwerk/SolarPhoto.h"
#include "../Source/Solarwerk/SolarEconomics.h"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <memory>
#include <cstdio>

int main()
{
    using namespace solar;
    auto game=std::make_unique<Game>();
    auto home=std::make_unique<Life>();
    auto& g=*game;
    auto& b=g.cfg;
    assert(photo::arrange(g,photo::View::Dusk));
    b.homeStyle=0;
    assert(g.beginUpgrade());
    g.phone=false;
    home->begin(b,g.settledPolicy,2027,1,1,9.);
    home->setInvestment(g.receipt.total,0);
    const int original=g.balanceCents;
    auto c=auxiliary::initial(b);
    assert(c.quantity==2 && b.count==4);
    auto reelGrams=[&](const UpgradeOffer& q)
    {
        auto planned=b;
        auxiliary::configure(planned,q);
        const auto bill=quote(planned.balconySystem(),baseBudget);
        assert(bill.valid() && bill.schedule.grams()>0);
        return bill.schedule.grams();
    };
    // Both sides of the 40 kg threshold contain a new oversize panel.
    // Exactly one pallet is billed in either case.
    for(int unit:{0,1})
    {
        const auto parcel=auxiliary::plan(g,{1,0,unit,-1},home.get());
        const auto& q=parcel.order;
        assert(parcel.ready() && q.grams==(unit?38900:36500)+reelGrams(q));
        std::printf("Balcony inverter %d, DC reels %d g, shipment %d g, freight %d cents\n",
                    unit,reelGrams(q),q.grams,q.freightCents);
        assert(q.freightCents==9900 && q.pallet());
    }
    // Nothing already on the roof belongs to an AC-only shipment.
    for(int store:{0,1,2})
    {
        const auto side=auxiliary::plan(g,{0,1,0,store},home.get());
        const auto& q=side.order;
        const auto& ac=acStores[store];
        assert(side.ready() && q.grams==ac.grams && !q.panelCents && !q.mountingCents);
        assert(!q.freightCents && q.pallet()==(store==0));
        assert(q.dueCents==ac.cents+q.cableCents+q.freightCents && q.priceCents==q.dueCents);
    }
    for(const int unit:auxiliary::units)
    {
        c.unit=unit;
        const auto choice=auxiliary::plan(g,c,home.get());
        assert(choice.ready() && choice.order.freightCents==9900);
        assert(choice.order.grams==delivery::modulesGrams(c.panel,2,Site::Balcony)+
                                  delivery::deviceGrams(unit)+reelGrams(choice.order));
        assert(choice.order.dueCents==devicePrices[unit]+2*modulePrices[c.panel]+
            2*mountingPrices[int(Site::Balcony)]+choice.order.cableCents+9900);
    }
    c.unit=3;
    c.store=1;
    const auto offer=auxiliary::plan(g,c,home.get());
    assert(offer.ready() && offer.order.freightCents==9900);
    assert(offer.order.dueCents==devicePrices[3]+acStores[1].cents+offer.order.panelCents+
        offer.order.mountingCents+offer.order.cableCents+9900);
    auto next=b;
    auxiliary::configure(next,offer.order);
    const auto estimate=economics::Cache{}.auxiliary(g,g.settledPolicy,*home,next,offer.order.dueCents);
    assert(estimate.valid && std::abs(estimate.cost-offer.order.dueCents*.01)<1.e-7);
    assert(estimate.years==economics::payback(estimate.cost,estimate.annual));
    g.balanceCents=offer.order.dueCents-1;
    assert(!auxiliary::install(g,*home,offer.order) && g.upgrade.orders==0);
    g.balanceCents=original;
    auto altered=offer.order;
    altered.dueCents-=altered.freightCents;
    altered.priceCents=altered.dueCents;
    altered.freightCents=0;
    assert(!auxiliary::install(g,*home,altered) && !b.hasAuxiliary() && g.balanceCents==original);
    assert(auxiliary::install(g,*home,offer.order) && b.count==4 && b.balconyPanels==2);
    assert(b.unit==2 && b.balconySystem().unit==3 && b.householdLimitW()==1600.);
    assert(!auxiliary::install(g,*home,offer.order) && original-g.balanceCents==offer.order.dueCents);
    assert(!retrofit::acceptsAC(g) && b.totalStorage()==batteryWh[2]+batteryWh[3]+acStores[1].wh);
    home->autoEvents=false;
    home->advance(b,g.settledPolicy,120.);
    c.unit=7;
    const auto headOnly=auxiliary::plan(g,c,home.get());
    assert(headOnly.ready() && !headOnly.order.freightCents);
    assert((headOnly.order.grams>delivery::deviceGrams(7))==(headOnly.order.cableCm>0.));
    const auto storeOnly=auxiliary::plan(g,{2,1,3,2},home.get());
    assert(storeOnly.ready() && storeOnly.order.grams==acStores[2].grams && !storeOnly.order.freightCents);
    // Two light replacements sent together exceed 40 kg. Reused hardware
    // stays off the bill and each replacement is its own light parcel.
    c.store=2;
    const auto exchange=auxiliary::plan(g,c,home.get());
    assert(exchange.ready() && !exchange.order.panelCents && !exchange.order.mountingCents);
    assert(exchange.order.grams==headOnly.order.grams+storeOnly.order.grams && !exchange.order.freightCents && !exchange.order.pallet());
    assert(exchange.order.dueCents==devicePrices[7]+acStores[2].cents+exchange.order.cableCents);
    assert(auxiliary::install(g,*home,exchange.order));
    assert(g.balanceCents==original-offer.order.dueCents-exchange.order.dueCents);
    assert(g.upgrade.spentCents==offer.order.dueCents+exchange.order.dueCents);
    assert(b.sharedStore==2 && b.balconyUnit==7 && b.unit==2);
    // A 3.2 kg replacement and 38 kg AC store priced together cross the
    // threshold by 1.2 kg. Each on its own would still be a parcel.
    const auto combined=auxiliary::plan(g,{2,1,0,1},home.get());
    assert(combined.ready() && combined.order.grams>=41200 && !combined.order.freightCents && !combined.order.pallet());
    assert((combined.order.grams>41200)==(combined.order.cableCm>0.));
    const auto dir=std::filesystem::temp_directory_path()/("SolarAux-"+std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(std::filesystem::create_directory(dir));
    const auto path=(dir/"house.sav").wstring();
    assert(archive::canSave(g,*home));
    assert(archive::save(path.c_str(),g,*home,0));
    auto other=std::make_unique<Game>();
    auto live=std::make_unique<Life>();
    int award=0;
    assert(archive::load(path.c_str(),*other,*live,award));
    assert(auxiliary::current(other->cfg)==c);
    assert(other->cfg.sharedOffset==b.sharedOffset);
    assert(other->balanceCents==g.balanceCents && other->cfg.count==4);
    assert(other->upgrade.history.size()==2 && other->upgrade.spentCents==g.upgrade.spentCents);
    assert(other->upgrade.history[0].freightCents==9900 && !other->upgrade.history[1].freightCents);
    const auto totals=economics::Cache{}.live(*other,other->settledPolicy,*live);
    assert(totals.valid && std::abs(totals.invested-(g.receipt.total+g.upgrade.spentCents)*.01)<1.e-7);
    std::printf("Stored before %.12f, after %.12f Wh\n",home->stored,live->stored);
    std::fflush(stdout);
    assert(std::abs(live->stored-home->stored)<1.e-7);
    live->advance(other->cfg,other->settledPolicy,1.);
    assert(archive::canSave(*other,*live));
    // A previous release recorded neither weight nor freight on this
    // branch. Loading its paid receipt must not charge either delivery.
    for(auto& order:g.upgrade.history)
    {
        g.upgrade.spentCents-=order.freightCents;
        g.balanceCents+=order.freightCents;
        order.dueCents-=order.freightCents;
        order.priceCents=order.dueCents;
        order.freightCents=order.grams=0;
    }
    home->setInvestment(g.receipt.total,g.upgrade.spentCents);
    assert(archive::save(path.c_str(),g,*home,0));
    assert(archive::load(path.c_str(),*other,*live,award));
    assert(other->balanceCents==g.balanceCents && other->upgrade.spentCents==g.upgrade.spentCents);
    assert(!other->upgrade.history[0].freightCents && !other->upgrade.history[1].freightCents);
    // Keep the existing balcony inverter and main PV array. The first
    // extra AC head needs a Gateway, the third reuses the same one.
    for(const int id:{0,6,7})
    {
        c.store=id;
        const auto gateway=auxiliary::plan(*other,c,live.get());
        assert(gateway.ready());
        const auto& order=gateway.order;
        assert(order.auxiliary() && order.pallet() && order.quantity==2);
        assert(order.dockCents==(id==6?39900:0));
        assert(order.grams==50000+(id==6?9000:0));
        assert(order.priceCents==129900+order.dockCents+order.freightCents);
        assert(auxiliary::install(*other,*live,order));
        assert(!auxiliary::install(*other,*live,order));
        assert(other->cfg.sharedStore==id && other->cfg.balconyPanels==2 && other->cfg.count==4);
        assert(other->cfg.totalStorage()==other->cfg.storage()+other->cfg.balconySystem().storage()+5024*streamACHeads(id));
        assert(archive::save(path.c_str(),*other,*live,0));
        assert(archive::load(path.c_str(),g,*home,award));
        assert(g.balanceCents==other->balanceCents && g.cfg.totalStorage()==other->cfg.totalStorage());
    }
    std::filesystem::remove_all(dir);
    std::printf("10 balcony heads, AC-only, split and combined freight, payback, swap, save and resume OK.\n");
}
