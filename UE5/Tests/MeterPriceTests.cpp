#include "../Source/Solarwerk/SolarRecommendation.h"
#include <cassert>
#include <cstdio>
using namespace solar;
// Exact variant prices, with the returned delivery option applied to
// a non-persisting Shopify calculation (Berlin and Vienna, 2026-12-30).
static void checkoutMeters()
{
    using Id=meterchoice::Id;
    struct Basket { Id meter; int net,de,at; };
    for(int market:{0,1})
    {
        delivery::selectRelative(market-delivery::countryIndex());
        auto project=std::make_unique<Game>();
        auto& b=project->cfg;
        b.site=Site::Tile; b.city=1; b.homeStyle=0;
        HouseEditor::selectHouse(b);
        b.resetPose();
        b.panel=0; b.count=2; b.unit=3;
        b.configureStations();
        project->budgetCents=baseBudget;
        project->plan(true);
        assert(project->reviewOrder());
        for(const auto item:{Basket{Id::ShellyPro,94866,104766,127507},
                             Basket{Id::ZenCT,91466,101366,121639},
                             Basket{Id::ZenD0,90476,100376,120451}})
        {
            assert(project->selectMeter(item.meter));
            const auto& bill=project->receipt;
            const auto fees=bill.charges();
            assert(bill.total==(market?item.at:item.de) && bill.total-fees.total()==item.net);
            assert(fees.shipping==(market && item.meter==Id::ShellyPro?11390:9900));
            assert(!meterprice::missingCost(bill));
            assert((shopstatus::order(b)==shopstatus::Status::SoldOut)==(item.meter==Id::ZenCT));
            assert(std::abs(economics::estimate(b)-bill.total*.01)<1.e-6);
            std::printf("check %d %d %d %d %d %d\n",market,int(item.meter),item.net,fees.shipping,fees.vat,bill.total);
        }
        for(const int model:{0,solarbankMaxAC,-1})
        {
            UpgradeOffer offer;
            offer.from=0; offer.unit=model<0?solarbankMaxUnit:0; offer.acStore=model;
            offer.afterWh=model<0?7000:acStores[model].wh;
            offer.grams=model<0?delivery::deviceGrams(offer.unit):acStores[model].grams;
            offer.meterId=model==0?Id::EcoDual:Id::Solix2;
            const int net=(model<0?devicePrices[offer.unit]:acStores[model].cents)+meterprice::exchange(offer).extra;
            offer.priceCents=offer.dueCents=net;
            offer.priceDelivery();
            const auto fees=offer.charges();
            assert(net==(model<0?199290:model?156290:129900));
            assert(offer.dueCents==(market?(model<0?245028:model?193428:161760):net));
            assert(fees.shipping==(market?4900:0) && fees.total()+net==offer.dueCents);
            std::printf("check %d %d %d %d %d %d\n",market,100+model,net,fees.shipping,fees.vat,offer.dueCents);
        }
    }
    delivery::selectRelative(-delivery::countryIndex());
}

int main()
{
    checkoutMeters();
    using Id=meterchoice::Id;
    struct Item { int profile; Id id; int cents; bool available; };
    for(const auto item:{
        Item{2,Id::Solix,6390,true},Item{solarbankMaxUnit,Id::Solix2,7390,true},
        Item{23,Id::ZenCT,6890,false},Item{3,Id::ZenD0,5900,true},
        Item{5,Id::HoyCT,8900,false},Item{23,Id::ShellyPro,10290,true},
        Item{3,Id::TrackerIR,7500,false},Item{26,Id::Dhsu,12990,true},
        Item{20,Id::Dtsu,12990,true},Item{22,Id::Shelly50,6290,false}})
    {
        const auto price=meterprice::lookup(item.profile,item.id);
        const auto variant=shopstatus::meter(item.id);
        assert(!price.open && !price.kit && price.separate()==item.cents);
        assert(variant.id && variant.sku && (variant.status==shopstatus::Status::Listed)==item.available);
        Build quoteBuild{Site::Garden,0,item.profile,4};
        quoteBuild.chooseMeter(item.id);
        assert(quoteBuild.validMeter());
        Order lines;
        addPrimaryEquipment(lines,quoteBuild);
        assert(lines.hasMeter() && lines.meterModel()==item.id && lines.groups[2]==devicePrice(quoteBuild)+item.cents);
        assert(!meterprice::missingCost(lines) && economics::equipmentCents(quoteBuild)==lines.groups[2]);
    }
    static_assert(meterprice::retail(Id::EcoDual).cents==9900);
    static_assert(meterprice::lookup(16,Id::EcoDual).extra==0 && !meterprice::lookup(16,Id::EcoDual).open);
    static_assert(meterprice::lookup(21,Id::Dtsu).extra==0 && !meterprice::lookup(21,Id::Dtsu).open);
    static_assert(meterprice::lookup(8,Id::HitKit).extra==0 && !meterprice::lookup(8,Id::HitKit).open);
    static_assert(meterprice::lookup(4,Id::Shelly).open);
    Build b;
    b.unit=0;
    assert(!meterprice::initial(b).open);
    b.unit=4;
    b.chooseMeter(Id::Solix2);
    assert(meterprice::initial(b).kit && !meterprice::initial(b).open);
    b.unit=7;
    b.chooseMeter(Id::Eco);
    assert(meterprice::initial(b).open && economics::equipmentCents(b)==-1);
    assert(recommend::detail::missingPrice(b,shopstatus::Status::SoldOut));
    Order order;
    assert(!meterprice::missingCost(order));
    order.unit=7;
    order.add(2,Supply::SmartMeter,1,0,int(Id::Eco));
    assert(meterprice::missingCost(order));
    order.unit=4;
    order.rows[0].number=int(Id::Solix2);
    assert(!meterprice::missingCost(order));
    b.chooseMeter(Id::ShellyPro);
    assert(!meterprice::initial(b).open && meterprice::initial(b).separate()==10290);
    b.unit=2; b.chooseMeter(Id::Solix);
    assert(!meterprice::initial(b).open && meterprice::initial(b).separate()==6390);
    UpgradeOffer q;
    q.from=0; q.unit=7; q.afterWh=1920; q.meterId=Id::Eco;
    assert(meterprice::exchange(q).open);
    struct Mini {Order receipt; Upgrade upgrade;} g;
    g.upgrade.history.push_back(q);
    assert(meterprice::missingCost(g));
    q.from=q.unit; q.pack=1;
    assert(!meterprice::exchange(q).open);
    std::puts("PASS: known, included, absent, open, old, historical and reused meter pricing");
}
