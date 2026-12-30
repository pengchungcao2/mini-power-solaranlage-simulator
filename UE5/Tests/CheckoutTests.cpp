#include "../Source/Solarwerk/SolarRecommendation.h"
#include "../Source/Solarwerk/SolarArchive.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string_view>

using namespace solar;
namespace
{
// Shopify draftOrderCalculate with the returned rate applied, 2026-12-30.
// These are anonymised consumer price checks, not store credentials or orders.
void select(int market)
{
    delivery::selectRelative(market-delivery::countryIndex());
    assert(delivery::countryIndex()==market);
}
void single()
{
    struct Expected { const char* country; int freight,tax,total; };
    static constexpr Expected expected[]={
        {"DE",9900,0,17700},
        {"AT",9900,3540,21240},
        {"BE",11900,4137,23837},
        {"BG",11900,3940,23640},
        {"HR",11900,4925,24625},
        {"CZ",11900,4137,23837},
        {"DK",11900,4925,24625},
        {"EE",11900,4728,24428},
        {"ES",17900,5397,31097},
        {"FI",11900,5024,24724},
        {"FR",11900,3940,23640},
        {"GR",11900,4728,24428},
        {"HU",11900,5319,25019},
        {"IE",17900,5911,31611},
        {"IT",11900,1970,21670},
        {"LT",11900,4137,23837},
        {"LU",11900,3349,23049},
        {"LV",11900,4137,23837},
        {"NL",11900,4137,23837},
        {"PL",11900,4531,24231},
        {"PT",17900,5911,31611},
        {"RO",17900,5397,31097},
        {"SE",11900,4925,24625},
        {"SI",11900,4334,24034},
        {"SK",11900,4531,24231},
    };
    static_assert(std::size(expected)==delivery::countryCount);
    for(int i=0;i<delivery::countryCount;++i)
    {
        select(i);
        const auto& want=expected[i];
        assert(std::string_view(delivery::countryCode())==want.country);
        const auto charge=delivery::modules(0,1).calculate(modulePrices[0]);
        std::printf("Market %s, unit -2, net %d freight %d VAT %d total %d\n",delivery::countryCode(),
                    modulePrices[0],charge.shipping,charge.vat,modulePrices[0]+charge.total());
        assert(charge.shipping==want.freight && charge.vat==want.tax && modulePrices[0]+charge.total()==want.total);
    }
    delivery::selectRelative(1);
    assert(delivery::countryIndex()==0);
}
void complete()
{
    // Two 27101, two 55100, two 51202, four 31002. Heads are 11016,
    // 10003 plus 10101 + 10108, and 15001 plus 38101 respectively.
    // 10012 is purchased separately on the following order.
    struct Expected { int market,unit,net,shipping,tax,total; };
    static constexpr Expected expected[]={
        {0,0,47176,9900,0,57076},
        {0,2,123756,9900,0,133656},
        {0,7,111866,9900,0,121766},
        {0,-1,60800,0,0,60800},
        {1,0,47176,9900,11415,68491},
        {1,2,123756,9900,26731,160387},
        {1,7,111866,11390,24651,147907},
        {1,-1,60800,1490,12458,74748},
        {10,0,47176,11900,11815,70891},
        {10,2,123756,11900,27131,162787},
        {10,7,111866,13890,25151,150907},
        {10,-1,60800,1990,12558,75348},
        {14,0,47176,11900,5908,64984},
        {14,2,123756,11900,13566,149222},
        {14,7,111866,13890,12576,138332},
        {14,-1,60800,1990,6279,69069},
        {9,0,47176,11900,15066,74142},
        {9,2,123756,11900,34593,170249},
        {9,7,111866,13890,32069,157825},
        {9,-1,60800,1990,16011,78801},
        {8,0,47176,17900,13666,78742},
        {8,2,123756,17900,29748,171404},
        {8,7,111866,19890,27669,159425},
        {8,-1,60800,1990,13186,75976},
        {2,0,47176,11900,12406,71482},
        {2,2,123756,11900,28488,164144},
        {2,7,111866,13890,26409,152165},
        {2,-1,60800,1990,13186,75976},
        {3,0,47176,11900,11815,70891},
        {3,2,123756,11900,27131,162787},
        {3,7,111866,13890,25151,150907},
        {3,-1,60800,1990,12558,75348},
        {4,0,47176,11900,14769,73845},
        {4,2,123756,11900,33915,169571},
        {4,7,111866,13890,31440,157196},
        {4,-1,60800,1990,15698,78488},
        {5,0,47176,11900,12406,71482},
        {5,2,123756,11900,28488,164144},
        {5,7,111866,13890,26409,152165},
        {5,-1,60800,1990,13186,75976},
        {6,0,47176,11900,14769,73845},
        {6,2,123756,11900,33915,169571},
        {6,7,111866,13890,31440,157196},
        {6,-1,60800,1990,15698,78488},
        {7,0,47176,11900,14178,73254},
        {7,2,123756,11900,32558,168214},
        {7,7,111866,13890,30182,155938},
        {7,-1,60800,1990,15070,77860},
        {11,0,47176,11900,14178,73254},
        {11,2,123756,11900,32558,168214},
        {11,7,111866,13890,30182,155938},
        {11,-1,60800,1990,15070,77860},
        {12,0,47176,11900,15951,75027},
        {12,2,123756,11900,36627,172283},
        {12,7,111866,13890,33954,159710},
        {12,-1,60800,1990,16953,79743},
        {13,0,47176,17900,14967,80043},
        {13,2,123756,17900,32581,174237},
        {13,7,111866,19890,30304,162060},
        {13,-1,60800,1990,14442,77232},
        {15,0,47176,11900,12406,71482},
        {15,2,123756,11900,28488,164144},
        {15,7,111866,13890,26409,152165},
        {15,-1,60800,1990,13186,75976},
        {16,0,47176,11900,10044,69120},
        {16,2,123756,11900,23062,158718},
        {16,7,111866,13890,21379,147135},
        {16,-1,60800,1990,10674,73464},
        {17,0,47176,11900,12406,71482},
        {17,2,123756,11900,28488,164144},
        {17,7,111866,13890,26409,152165},
        {17,-1,60800,1990,13186,75976},
        {18,0,47176,11900,12406,71482},
        {18,2,123756,11900,28488,164144},
        {18,7,111866,13890,26409,152165},
        {18,-1,60800,1990,13186,75976},
        {19,0,47176,11900,13587,72663},
        {19,2,123756,11900,31201,166857},
        {19,7,111866,13890,28924,154680},
        {19,-1,60800,1990,14442,77232},
        {20,0,47176,17900,14967,80043},
        {20,2,123756,17900,32581,174237},
        {20,7,111866,19890,30304,162060},
        {20,-1,60800,1990,14442,77232},
        {21,0,47176,17900,13666,78742},
        {21,2,123756,17900,29748,171404},
        {21,7,111866,19890,27669,159425},
        {21,-1,60800,1990,13186,75976},
        {22,0,47176,11900,14769,73845},
        {22,2,123756,11900,33915,169571},
        {22,7,111866,13890,31440,157196},
        {22,-1,60800,1990,15698,78488},
        {23,0,47176,11900,12998,72074},
        {23,2,123756,11900,29846,165502},
        {23,7,111866,13890,27668,153424},
        {23,-1,60800,1990,13814,76604},
        {24,0,47176,11900,13587,72663},
        {24,2,123756,11900,31201,166857},
        {24,7,111866,13890,28924,154680},
        {24,-1,60800,1990,14442,77232},
    };
    static_assert(std::size(expected)==4*delivery::countryCount);
    auto game=std::make_unique<Game>();
    auto& b=game->cfg;
    b.site=Site::Tile;
    b.city=1;
    b.homeStyle=0;
    HouseEditor::selectHouse(b);
    b.resetPose();
    const Build house=b;
    game->budgetCents=game->balanceCents=baseBudget;
    for(const auto& want:expected)
    {
        select(want.market);
        if(want.unit<0)
        {
            const auto& bp=storagePacks[1];
            const delivery::Shipment carton{delivery::Contents::Equipment,1,bp.grams};
            const auto c=carton.calculate(bp.cents);
            std::printf("Market %s, unit -1, net %d freight %d VAT %d total %d\n",delivery::countryCode(),
                        bp.cents,c.shipping,c.vat,bp.cents+c.total());
            assert(bp.cents==want.net && c.shipping==want.shipping && c.vat==want.tax && bp.cents+c.total()==want.total);
            continue;
        }
        b=house;
        b.panel=0;
        b.count=2;
        b.unit=want.unit;
        b.configureStations();
        if(b.unit==2) b.chooseMeter(meterchoice::Id::Solix);
        if(b.unit==7) b.chooseMeter(meterchoice::Id::ShellyPro);
        game->plan(true);
        assert(game->reviewOrder());
        const auto& q=game->receipt;
        assert(std::abs(economics::estimate(b)-want.total*.01)<1.e-6);
        if(want.market==1 && want.unit==2)
        {
            auto expanded=b;
            expanded.pack=1;
            expanded.packs=1;
            assert(std::abs(economics::alternative(b,expanded,1603.87)-2351.35)<1.e-6);
            assert(std::abs(economics::estimate(expanded)-2351.35)<1.e-6);
        }
        if(want.unit==7)
        {
            auto other=b;
            other.unit=2;
            other.chooseMeter(meterchoice::Id::Solix);
            // The installed cable stays. The second shipping group disappears.
            const int netDelta=76900+6390-64900-10290;
            const auto one=delivery::modules(0,2).calculate(0,want.market);
            const int grossDelta=netDelta+delivery::tax(76900,want.market)+delivery::tax(6390,want.market)
                -delivery::tax(64900,want.market)-delivery::tax(10290,want.market)
                +one.total()-want.shipping-delivery::tax(want.shipping,want.market);
            assert(std::abs(economics::alternative(b,other,want.total*.01)-(want.total+grossDelta)*.01)<1.e-6);
        }
        const auto c=q.charges();
        std::printf("Market %s, unit %d, net %d freight %d VAT %d total %d\n",delivery::countryCode(),
                    b.unit,q.total-c.total(),c.shipping,c.vat,q.total);
        std::fflush(stdout);
        assert(c.shipping==want.shipping && c.vat==want.tax && q.total==want.total && q.total-c.total()==want.net);
        assert(q.remaining()==baseBudget-want.total && quote(b,want.total).affordable() && !quote(b,want.total-1).affordable());
        select(want.market?0:1);
        assert(q.charges().shipping==want.shipping && q.charges().vat==want.tax && !game->approveOrder());
        assert(game->reviseOrder());
    }
}
void packs()
{
    select(1);
    auto project=std::make_unique<Game>();
    auto live=std::make_unique<Life>();
    auto& g=*project;
    g.cfg={Site::Garden,1,2,4};
    g.plan(true);
    g.cfg.mount={Face::Ground,g.cfg.house().front-65.,-460.};
    assert(g.reviewOrder() && g.approveOrder());
    g.stage=Stage::Work;
    g.step=Step::Finish;
    g.links=g.routeCount();
    g.linkedMask=15;
    live->begin(g.cfg,g.settledPolicy,2027,6,5,10.);
    live->setInvestment(g.receipt.total,0);
    assert(g.beginUpgrade() && archive::canSave(g,*live));
    const auto head=retrofit::describe(g,23,-1);
    assert(head.valid());
    // Checkout for variants 12218..12221. The three-pack is on a different shipping profile.
    struct Quote { int market,shipping[4],total[4]; };
    static constexpr Quote sets[]={
        {0,{0,0,0,0},{110900,157900,203900,250900}},
        {1,{4900,4900,1490,4900},{138960,195360,246468,306960}},
        {10,{6900,6900,1990,6900},{141360,197760,247068,309360}},
        {14,{6900,6900,1990,6900},{129580,181280,226479,283580}}
    };
    for(int n=1;n<=4;++n)
    {
        auto q=retrofit::bundle(g.cfg,head,7,n,&g);
        assert(q.valid() && q.zendureKit() && !q.pallet());
        // Exact 12218..12221 kit plus the separate 12102 meter, never
        // a second freight charge. Keep the original kit-only reference.
        assert(q.meterCents()==6890 && q.dueCents==sets[1].total[n-1]+6890+1378);
        for(const auto& want:sets)
        {
            select(want.market);
            q.priceDelivery();
            const auto c=q.charges();
            const int net=q.dueCents-c.total();
            const int withMeter=want.total[n-1]+6890+delivery::tax(6890,want.market);
            assert(net==delivery::zendureSet(n)+6890 && c.shipping==want.shipping[n-1] && q.dueCents==withMeter);
            assert(q.valid() && c.vat==withMeter-net-want.shipping[n-1]);
            std::printf("Set %s, sku %d, net %d freight %d VAT %d total %d\n",delivery::countryCode(),
                        12217+n,net,c.shipping,c.vat,q.dueCents);
            q.priceDelivery();
            assert(q.dueCents==withMeter);
        }
        select(1);
    }
    const delivery::Shipment loose{delivery::Contents::Equipment,2,28000};
    const int net=devicePrices[23]+storagePacks[7].cents;
    assert(net==111800 && net+loose.calculate(net).total()==135948);
    const auto paid=g.receipt;
    select(0);
    const auto path=(std::filesystem::temp_directory_path()/("SolarMarket-"+
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".swa"));
    assert(archive::save(path.c_str(),g,*live,0));
    int award=0;
    assert(archive::load(path.c_str(),g,*live,award));
    std::filesystem::remove(path);
    assert(g.receipt.total==paid.total && g.receipt.charges().vat==paid.charges().vat && paid.charges().vat>0);
    assert(g.balanceCents==paid.remaining());
}
}
int main()
{
    single();
    complete();
    packs();
    std::puts("PASS: 25 countries, checkout totals, separate packs, 2400 Pro sets, stale quotes and paid receipt.");
}
