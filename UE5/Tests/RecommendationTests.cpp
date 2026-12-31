#include "../Source/Solarwerk/SolarRecommendation.h"
#include "../Source/Solarwerk/SolarUsage.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <limits>
#include <memory>
#include <thread>

namespace
{
using namespace solar;
using recommend::Option;
void near(double actual,double expected,double tolerance=1.e-6)
{
    if(std::abs(actual-expected)>tolerance)
        std::fprintf(stderr,"%.10f vs %.10f\n",actual,expected);
    assert(std::abs(actual-expected)<=tolerance);
}

Build home(Site site=Site::Garden)
{
    Build b;
    b.site=site;
    b.city=1; // Berlin
    b.homeStyle=site==Site::Balcony?4:site==Site::Flat?1:0;
    HouseEditor::selectHouse(b);
    b.resetPose();
    return b;
}

std::vector<double> profile(int start)
{
    std::vector<double> loads;
    for(int t=0;t<8760;++t)
    {
        const int h=t%24;
        loads.push_back(energy::homeW(h)*2540./energy::annualDemandKWh+(h>=start && h<start+4?1000.:0.));
    }
    return loads;
}

const Option& find(const recommend::Result& result,int panel,int count,int unit)
{
    const auto it=std::find_if(result.options.begin(),result.options.end(),[&](const Option& p){
        return p.build.panel==panel && p.build.count==count && p.build.unit==unit;
    });
    assert(it!=result.options.end());
    return *it;
}

void plans(const recommend::Result& result,int budget)
{
    assert(result.pickCount>=0 && result.pickCount<=5 && result.best==result.picks[0]);
    int eligible=0,partial=0;
    for(const auto& p:result.options)
    {
        if(!recommend::detail::eligible(p)) continue;
        ++eligible;
        if(p.partialInput) ++partial;
        assert(result.best>=0 && result.options[result.best].years<=p.years);
    }
    assert((result.pickCount>0)==(eligible>0));
    std::array<bool,panelCount+1> plain{};
    int stored=0;
    double previous=0.;
    for(int index:result.ranked)
    {
        const auto& row=result.options.at(index);
        assert(recommend::detail::eligible(row) && row.years>=previous);
        previous=row.years;
        if(row.build.storage()>0.) ++stored;
        else
        {
            const int key=row.build.unit==hms400?panelCount:row.build.panel;
            assert(!plain[key]);
            plain[key]=true;
        }
    }
    for(const auto& row:result.options)
        if(recommend::detail::eligible(row))
        {
            if(row.build.storage()>0.) --stored;
            else assert(plain[row.build.unit==hms400?panelCount:row.build.panel]);
        }
    assert(!stored);
    std::printf("load=%.3f kWh, bill=%.2f, %d/%d eligible rows have partial inputs, %d picks\n",
        result.loadKWh,result.baselineBill,partial,eligible,result.pickCount);
    for(int k=0;k<5;++k)
    {
        const int index=result.picks[k];
        if(k>=result.pickCount) { assert(index==-1); continue; }
        assert(index>=0 && index<int(result.options.size()));
        const auto& p=result.options[index];
        assert(p.stock==shopstatus::Status::Listed && p.stock==shopstatus::order(p.build));
        assert(!p.uncertain && !p.missingCost && p.saved>0. && p.years>0.);
        near(p.years,p.costCents*.01/p.saved);
        assert(index==result.ranked.at(k));
        std::printf("  %d: %dx%d W, panel=%d unit=%d battery=%.0f Wh, EUR %.2f, annual bill %.2f, saving %.2f, %.3f years\n",
            k+1,p.build.count,int(p.build.watts()),p.build.panel,p.build.unit,p.build.storage(),
            p.costCents*.01,p.bill,p.saved,p.years);
    }
    auto game=std::make_unique<Game>();
    game->budgetCents=budget;
    for(const auto& p:result.options)
    {
        game->cfg=p.build;
        assert(game->siteAvailable() && !game->inputConflict());
        assert(game->cfg.layoutOK() && game->cfg.acLimitW()<=800.);
        assert(quote(game->cfg,budget).total==p.costCents);
        game->plan(true);
        assert(game->reviewOrder() && game->receipt.total==p.costCents);
        assert(game->approveOrder()==p.affordable);
        assert(game->cfg.spec()==p.build.spec());
        near(p.pvKWh+p.gridKWh,result.loadKWh+p.exportKWh+p.storedKWh+p.lossKWh+p.standbyKWh);
        near(p.chargeKWh,p.dischargeKWh+p.lossKWh+p.storedKWh);
        near(p.usedKWh,result.loadKWh-p.gridKWh);
        int days=0;
        double charge=0.,discharge=0.;
        for(const auto& m:p.monthly)
        {
            assert(m.fullDays<=m.days && m.idleDays<=m.days);
            days+=m.days;
            charge+=m.chargeKWh;
            discharge+=m.dischargeKWh;
        }
        assert(days==365);
        near(charge,p.chargeKWh);
        near(discharge,p.dischargeKWh);
    }
}

// Compare the native calendar with itself. No web yields enter the model.
// A 30-degree tile roof matches the sample tilt (fixed garden rack is 20).
void daytime()
{
    const auto b=home(Site::Tile);
    double gain[2]{};
    for(const int h:{10,18})
    {
        const auto result=recommend::run(b,profile(h),.35,120.,300000);
        assert(result.valid && !result.options.empty() && result.best==0);
        const auto& best=result.options[result.best];
        assert(best.affordable && !best.uncertain && best.net>0.);
        near(result.loadKWh,4000.);
        near(result.baselineBill,1520.);
        const auto& sb3=find(result,0,4,2);
        const auto& sb4=find(result,0,4,4);
        std::printf("Berlin %02d:00 - %zu orders, SB3 %.2f EUR to SB4 %.2f EUR, %+.2f EUR/year\n",
            h,result.options.size(),sb3.saved,sb4.saved,sb4.upgrade);
        assert(sb3.build.tilt()==30. && sb3.build.watts()==500);
        assert(sb3.partialInput && !sb3.uncertain);
        const auto& two=find(result,0,2,2);
        const auto& plain=find(result,0,2,0);
        assert(two.plain.unit==plain.build.unit && two.plain.costCents==plain.costCents);
        assert(two.freightCents==9900 && two.plain.freightCents==9900 && two.expanded.freightCents==9900);
        const auto& heavy=find(result,0,2,4);
        assert(heavy.expanded.pack==2 && heavy.expanded.freightCents==9900);
        assert(heavy.expanded.costCents==heavy.costCents+storagePacks[2].cents);
        near(two.plain.saved,plain.saved);
        near(two.plain.years,plain.years);
        assert(plain.expanded.unit==-1 && two.build.packs==0 && two.build.pack==-1);
        assert(two.expanded.unit==two.build.unit && two.expanded.pack>=0);
        const auto& pack=storagePacks[two.expanded.pack];
        assert(pack.wh==2688 && pack.cents==60800);
        assert(two.expanded.costCents==two.costCents+pack.cents);
        near(two.expanded.wh,5376.);
        // Independently replay the extra pack as an already installed upgrade.
        Option expanded;
        expanded.build=two.build;
        expanded.build.pack=two.expanded.pack;
        expanded.build.packs=1;
        expanded.costCents=two.expanded.costCents;
        assert(expanded.build.systemOK() && expanded.build.layoutOK());
        usage::Timeline loads;
        const auto series=profile(h);
        for(int i=0;i<8760;++i) loads.push_back({i,60,series[i]});
        assert(recommend::detail::evaluate(expanded,loads,.35,120.,10,0.));
        near(expanded.saved,two.expanded.saved);
        near(expanded.years,two.expanded.years);
        assert(expanded.standbyKWh>two.standbyKWh);
        auto unavailable=two;
        unavailable.expanded={};
        unavailable.uncertain=true;
        recommend::detail::comparePack(unavailable,loads,.35,120.,10,0.);
        assert(unavailable.expanded.unit==-1);
        assert(sb3.build.meterId==meterchoice::Id::Solix && sb4.build.meterId==meterchoice::Id::Solix2);
        assert(sb4.priorCents==sb3.costCents && sb4.costCents-sb4.priorCents==149890-(76900+6390));
        near(sb4.upgrade,sb4.saved-sb3.saved);
        near(sb4.maxUpgrade,std::max(0.,sb4.upgrade*10.));
        gain[h==10?0:1]=sb4.upgrade;
        for(const auto& p:result.options)
        {
            assert(p.build.city==b.city && p.build.site==b.site);
            near(p.net,10.*p.saved-p.costCents*.01);
            near(p.saved,.35*(result.loadKWh-p.gridKWh));
            if(!p.uncertain && p.years>0.) assert(best.years<=p.years);
            if(p.missingCost) assert(p.years<0. && p.uncertain);
            if(p.missingPremium) assert(p.incrementalYears<0.);
        }
        plans(result,300000);
    }
    assert(gain[1]>gain[0] && gain[1]>0.);
    assert(b.unit==0 && b.count==2 && !b.hasAuxiliary());
}

void ranking()
{
    recommend::Result result;
    auto add=[&](int panels,int unit,int euros,double saved)->Option&
    {
        auto& p=result.options.emplace_back();
        p.build.count=panels;
        p.build.panel=0;
        p.build.unit=unit;
        p.costCents=euros*100;
        p.saved=saved;
        p.net=10.*saved-euros;
        p.years=recommend::detail::payback(p.costCents,saved);
        p.affordable=true;
        p.stock=shopstatus::Status::Listed;
        return p;
    };
    add(1,0,50,100.).missingCost=true;
    add(2,2,100,100.).uncertain=true;
    add(1,2,120,100.).stock=shopstatus::Status::SoldOut;
    add(3,0,100,0.);
    add(4,0,100,-1.);
    recommend::detail::shortlist(result);
    assert(result.best==-1 && !result.pickCount);
    add(3,2,1300,100.);
    recommend::detail::shortlist(result);
    assert(result.best==5 && result.pickCount==1 && result.options[result.best].years==13.);
    add(3,0,600,300.);
    add(2,0,400,200.).affordable=false; // equal payback, lower cost, wallet irrelevant
    add(2,0,450,210.);
    add(1,0,300,120.).build.panel=1;
    add(4,4,1900,700.);
    add(3,4,1850,260.); // storage designs remain even if dominated
    add(2,2,1500,450.);
    recommend::detail::shortlist(result);
    assert(result.pickCount==5 && result.best==7 && result.pages()==2);
    assert(result.ranked==std::vector<int>({7,9,10,12,11,5}));
    result.showPage(1);
    assert(result.pickCount==1 && result.picks[0]==5 && result.picks[1]==-1 && result.best==7);
    result.showPage(2);
    assert(!result.page && result.pickCount==5 && result.picks[0]==7);
    result.showPage(-1);
    assert(result.page==1 && result.pickCount==1);
    const auto filter=[&](int wh,int panels,int years)
    {
        recommend::detail::shortlist(result,[&](const Option& p){
            return recommend::detail::matches(p,wh,panels,years);
        });
        assert(!result.page);
    };
    filter(-2,0,0);
    assert(result.ranked==std::vector<int>({10,12,11,5}));
    filter(5024,0,3);
    assert(result.ranked==std::vector<int>({10}));
    filter(0,0,0);
    assert(result.ranked==std::vector<int>({7,9}));
    filter(0,3,2);
    assert(result.ranked==std::vector<int>({6})); // deduplicate after filtering
    filter(-1,0,2);
    assert(result.ranked==std::vector<int>({7}));
    filter(-1,0,1);
    assert(result.best==-1 && !result.pages() && !result.pickCount && result.picks[0]==-1);
    for(auto status:{shopstatus::Status::SoldOut,shopstatus::Status::Archived,
                     shopstatus::Status::PriceOpen,shopstatus::Status::Unknown})
    {
        result.options[7].stock=status;
        recommend::detail::shortlist(result);
        assert(result.best==6 && std::find(result.picks.begin(),result.picks.end(),7)==result.picks.end());
    }
    result.options[7].stock=shopstatus::Status::Listed;
    recommend::detail::shortlist(result);
    assert(result.best==7 && result.options[7].costCents==40000);
}

void availability()
{
    using shopstatus::Status;
    static_assert(std::string_view(shopstatus::unit(1).id)=="51384035180891");
    static_assert(std::string_view(shopstatus::unit(4).id)=="55291409203547");
    static_assert(std::string_view(meterprice::sb4.variant)=="53357464158555");
    static_assert(std::string_view(meterprice::sb4.sku)==shopstatus::unit(4).sku);
    static_assert(std::string_view(shopstatus::unit(17).id)=="51384061821275");
    static_assert(std::string_view(shopstatus::stores[1].id)=="50472736555355");
    static_assert(shopstatus::packs[0].status==Status::SoldOut);
    static_assert(shopstatus::trial("streamacpro").status==Status::Archived);
    static_assert(shopstatus::trial("sb2pro").status==Status::SoldOut);
    static_assert(shopstatus::trial("sb2ac").status==Status::Listed);
    static_assert(shopstatus::trial("hallhyper2000").status==Status::PriceOpen);
    static_assert(shopstatus::unit(8).status==Status::Unknown);
    Build b;
    b.unit=3;
    b.panel=0;
    b.chooseMeter(meterchoice::Id::ZenCT);
    assert(shopstatus::equipment(b)==Status::Listed && shopstatus::order(b)==Status::SoldOut);
    b.chooseMeter(meterchoice::Id::ShellyPro);
    assert(shopstatus::order(b)==Status::Listed);
    b.unit=7;
    b.chooseMeter(meterchoice::Id::Eco);
    assert(shopstatus::order(b)==Status::PriceOpen);
    b.chooseMeter(meterchoice::Id::ShellyPro);
    assert(shopstatus::order(b)==Status::Listed && meterprice::initial(b).separate()==10290);
    b.panel=3;
    assert(shopstatus::order(b)==Status::PriceOpen);
    b.unit=16;
    b.peer=16;
    b.dock=1;
    assert(shopstatus::equipment(b)==Status::SoldOut);
    b.unit=4;
    b.peer=solarbankMaxUnit;
    b.dock=0;
    assert(shopstatus::equipment(b)==Status::Listed);
    std::puts("Store snapshot OK: exact 800 W variants, shop meter, cabinet, stock, price and archive");
}

void advisorSamples()
{
    Build b;
    b.dwelling(2);
    b.site=Site::Tile;
    b.unit=1;
    b.count=4;
    b.panel=0;
    HouseEditor::selectHouse(b);
    b.resetPose();
    assert(b.placeHousePanels());
    usage::Schedule s;
    s.annualKWh=4000.;
    for(int i:{0,3,5,7,25}) s.items.push_back(usage::example(i));
    s.items.push_back({45,3600,1,18*60,21*60,2});
    for(bool fromDevices:{false,true})
    {
        if(fromDevices)
        {
            s.annualKWh=0.;
            s.items={{7,480,1,795,900,6},{8,500,1,840,870,1},
                     {12,1200,1,1065,1090,4},{10,1450,1,1080,1140,7}};
        }
        const auto demand=usage::calculate(s,fromDevices);
        assert(demand.valid);
        const int budget=fromDevices?3239700:300000;
        std::atomic<int> progress{0};
        std::atomic<bool> done{false};
        int samples=0;
        std::thread watcher([&]{
            int previous=0;
            while(!done.load())
            {
                const int now=progress.load();
                assert(now>=previous && now<=100);
                if(now!=previous && now<100) ++samples;
                previous=now;
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
        });
        const auto result=recommend::run(b,demand.intervals,.3797,0.,budget,10,0.,&progress);
        done.store(true);
        watcher.join();
        assert(progress.load()==100);
        std::printf("progress: %d intermediate readings, finished at 100%%\n",samples);
        assert(result.valid && result.best==0);
        near(result.loadKWh,fromDevices?1084.87:4000.);
        plans(result,budget);
        bool plain=false,stored=false;
        for(int i:result.ranked)
        {
            const auto& choice=result.options.at(i);
            bool& verified=choice.build.storage()>0.?stored:plain;
            if(verified) continue;
            const auto q=quote(choice.build,budget);
            auto stale=q;
            ++stale.rows[0].amount;
            assert(!recommend::plan(choice.build,stale,demand.intervals,.3797,0.,0.).valid);
            const auto preview=recommend::plan(choice.build,q,demand.intervals,.3797,0.,0.);
            assert(preview.valid);
            near(preview.annualLoad,result.loadKWh);
            near(preview.generated,choice.pvKWh);
            near(preview.annual,choice.saved);
            near(preview.invested,choice.costCents*.01);
            near(preview.annualUsed,choice.usedKWh);
            near(preview.years,choice.years);
            double generation=0.;
            for(double value:preview.monthlyPV) generation+=value;
            near(generation,preview.generated);
            const auto tariff=recommend::plan(choice.build,q,demand.intervals,.3797,480.,.08);
            near(tariff.annual,choice.saved+.08*choice.exportKWh);
            near(tariff.years,choice.costCents*.01/tariff.annual);
            verified=true;
        }
        assert(plain && stored);
    }
}

void intervals()
{
    using namespace gridcharge::detail;
    auto b=home(Site::Tile);
    const auto spec=b.spec();
    const System system(spec,{});
    Store store;
    Slot load{12,.35,2400.,800.,0.,20.};
    load.hours=5./60.;
    const auto peak=step(system,store,load,0.,false);
    near(peak.solar,800./12.);
    near(peak.bought,1600./12.);
    near(peak.sold,0.);
    load.load=0.;
    load.hours=55./60.;
    const auto idle=step(system,store,load,0.,false);
    near(idle.sold,800.*11./12.);
    near(idle.bought,0.);
    near(peak.solar+idle.solar+peak.bought-idle.sold,200.);
    b.unit=2;
    const auto storage=b.spec();
    const System battery(storage,{});
    Slot power{12,.35,0.,800.,0.,20.};
    power.hours=.25;
    const auto charge=step(battery,store,power,0.,false);
    assert(charge.pvCharge>0. && charge.pvCharge<=200.);
    near(charge.pvCharge+charge.sold+charge.own-charge.bought,200.);
    near(store.level(),charge.added);
    power.solar=0.;
    power.load=2400.;
    power.hours=1./60.;
    const auto discharge=step(battery,store,power,0.,false);
    assert(discharge.output>0. && discharge.output<=battery.busW/60.+1.e-8);
    near(discharge.output+discharge.bought-discharge.own,40.);
    near(store.level(),charge.added-discharge.taken);

    auto invalid=usage::calculate({}).intervals;
    std::atomic<bool> cancelled{true};
    std::atomic<int> progress{0};
    const auto aborted=recommend::run(b,invalid,.35,120.,300000,10,0.,&progress,&cancelled);
    assert(!aborted.valid && aborted.options.empty() && progress.load()<100);
    invalid.front().minutes=61;
    assert(!recommend::run(b,invalid,.35,120.,300000).valid);
    invalid.front().minutes=60;
    invalid[1].hour=4;
    assert(!recommend::run(b,invalid,.35,120.,300000).valid);
    std::puts("PASS: direct PV and battery energy at 1/5/15 minutes, malformed timelines rejected.");
}

// P0-03-B is a separate arithmetic fixture using the supplied frozen
// annual differences, so the €650 decision is independent of the platform.
void premium()
{
    std::vector<Option> options(2);
    auto& a=options[0];
    auto& b=options[1];
    a.build.unit=2;
    b.build.unit=4;
    a.costCents=162282;
    b.costCents=227282;
    for(double gain:{11.96,74.20})
    {
        b.saved=gain;
        recommend::detail::compare(options,0,10);
        near(b.maxUpgrade,gain*10.);
        near(b.upgradeYears,650./gain);
        assert((b.upgradeYears<=10.)==(gain==74.20));
        assert((b.maxUpgrade>=650.)==(gain==74.20));
    }
}

void budgetAndFeed()
{
    const auto b=home(Site::Balcony);
    const auto result=recommend::run(b,profile(18),.35,120.,95000,8,.08);
    assert(result.valid && result.best>=0);
    plans(result,95000);
    bool expensive=false,plain=false,storage=false,partial=false;
    for(const auto& p:result.options)
    {
        assert(p.build.count<=2 && p.build.panel!=3);
        assert(p.affordable==(p.costCents<=95000));
        expensive|=!p.affordable;
        plain|=!p.build.storage();
        storage|=p.build.storage()>0.;
        partial|=p.uncertain;
        near(p.bill,p.gridKWh*.35+120.-p.exportKWh*.08);
        near(p.net,p.saved*8.-p.costCents*.01);
        if(p.uncertain) assert(&p!=&result.options[result.best]);
        if(p.compared)
        {
            const auto& ref=find(result,p.build.panel,p.build.count,0);
            assert(p.extraCents==p.costCents-ref.costCents);
            near(p.lessBoughtKWh,ref.gridKWh-p.gridKWh);
            near(p.lessSoldKWh,ref.exportKWh-p.exportKWh);
            near(p.incremental,.35*p.lessBoughtKWh-.08*p.lessSoldKWh);
            near(p.maxPremium,std::max(0.,8.*p.incremental));
            if(!p.missingPremium && p.incremental>0.)
                near(p.incrementalYears,p.extraCents*.01/p.incremental);
        }
    }
    assert(expensive && plain && storage && partial);
    const auto zero=recommend::run(b,profile(18),.35,120.,0,8,.08);
    assert(zero.ranked==result.ranked && zero.best==result.best);
    assert(!zero.options[zero.best].affordable);
    plans(zero,0);
}

void noSurplus()
{
    const auto b=home(Site::Fence);
    const auto result=recommend::run(b,std::vector<double>(8760,1500.),.35,120.,0);
    assert(result.valid && result.best>=0 && result.pickCount==2);
    plans(result,0);
    const auto& large=find(result,3,1,4);
    assert(large.build.storage()==5024.);
    near(large.chargeKWh,0.);
    near(large.dischargeKWh,0.);
    near(large.storedKWh,0.);
    near(large.exportKWh,0.);
    assert(large.incremental<=0. && large.incrementalYears<0.);
    for(const auto& m:large.monthly) assert(m.idleDays==m.days && m.fullDays==0);
    const auto free=recommend::run(b,profile(10),0.,120.,300000);
    assert(free.valid && free.best==-1 && free.pickCount==0);
    for(const auto& p:free.options)
    {
        near(p.bill,120.);
        near(p.saved,0.);
        assert(p.years<0. && p.net<0.);
    }
}

void constraints()
{
    auto b=home(Site::Tile);
    auto loads=profile(10);
    const auto run=[&]{return recommend::run(b,loads,.35,120.,300000);};
    const auto bounds=b.zoneBounds(Face::Roof);
    b.zones=1;
    b.zone[0]={{Face::Roof,(bounds.hi+bounds.lo)*.5,0.},(bounds.hi-bounds.lo)*.5,bounds.side};
    assert(b.zonesOK());
    std::atomic<int> progress{0};
    const auto unavailable=recommend::run(b,loads,.35,120.,300000,10,0.,&progress);
    assert(unavailable.valid && unavailable.best==-1 && unavailable.options.empty() && progress.load()==100);
    b.city=weather::cityCount;
    assert(!run().valid);
    b=home();
    loads[0]=std::numeric_limits<double>::quiet_NaN();
    assert(!run().valid);
    loads[0]=-1.;
    assert(!run().valid);
    loads[0]=0.;
    loads.pop_back();
    assert(!run().valid);
}
}

int main()
{
    intervals();
    availability();
    ranking();
    advisorSamples();
    daytime();
    premium();
    budgetAndFeed();
    noSurplus();
    constraints();
    std::puts("Recommendation OK: payback ranking, plain panels, filters, pages, both usage paths, order budget, annual balance, timing, premium, feed, no surplus");
}
