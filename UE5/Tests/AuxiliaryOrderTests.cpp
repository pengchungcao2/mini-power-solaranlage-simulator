#include "../Source/Solarwerk/SolarAuxiliary.h"
#include "../Source/Solarwerk/SolarArchive.h"
#include "../Source/Solarwerk/SolarPhoto.h"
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
    for(const int unit:auxiliary::units)
    {
        c.unit=unit;
        const auto choice=auxiliary::plan(g,c,home.get());
        assert(choice.ready() && choice.order.dueCents==devicePrices[unit]+2*modulePrices[c.panel]+
            2*mountingPrices[int(Site::Balcony)]+choice.order.cableCents);
    }
    c.unit=3;
    c.store=1;
    const auto offer=auxiliary::plan(g,c,home.get());
    assert(offer.ready());
    auto altered=offer.order;
    altered.dueCents--;
    assert(!auxiliary::install(g,*home,altered) && !b.hasAuxiliary() && g.balanceCents==original);
    assert(auxiliary::install(g,*home,offer.order) && b.count==4 && b.balconyPanels==2);
    assert(b.unit==2 && b.balconySystem().unit==3 && b.householdLimitW()==1600.);
    assert(!auxiliary::install(g,*home,offer.order) && original-g.balanceCents==offer.order.dueCents);
    assert(!retrofit::acceptsAC(g) && b.totalStorage()==batteryWh[2]+batteryWh[3]+acStores[1].wh);
    home->autoEvents=false;
    home->advance(b,g.settledPolicy,120.);
    c.unit=7;
    c.store=2;
    const auto exchange=auxiliary::plan(g,c,home.get());
    assert(exchange.ready() && !exchange.order.panelCents && !exchange.order.mountingCents);
    assert(auxiliary::install(g,*home,exchange.order));
    assert(g.balanceCents==original-offer.order.dueCents-exchange.order.dueCents);
    assert(b.sharedStore==2 && b.balconyUnit==7 && b.unit==2);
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
    std::printf("Stored before %.12f, after %.12f Wh\n",home->stored,live->stored);
    std::fflush(stdout);
    assert(std::abs(live->stored-home->stored)<1.e-7);
    live->advance(other->cfg,other->settledPolicy,1.);
    assert(archive::canSave(*other,*live));
    std::filesystem::remove_all(dir);
    std::printf("10 balcony heads, two DC stores, shared AC, quote, swap, save and resume OK.\n");
}
