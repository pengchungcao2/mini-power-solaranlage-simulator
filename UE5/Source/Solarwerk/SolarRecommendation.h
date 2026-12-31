#pragma once

#include "SolarGridCharging.h"
#include "SolarModel.h"
#include "SolarShopStatus.h"
#include "SolarUsageIntervals.h"
#include "SolarEconomics.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>

// New home, before the first order. Only the explicit choice is copied
// to the planning page. No mutation of the household, orders or archive.
namespace solar::recommend
{
struct Month
{
    double chargeKWh=0.,dischargeKWh=0.,clippedFullKWh=0.,generationKWh=0.;
    int days=0,fullDays=0,idleDays=0;
};
// These prices are for a complete system. A second pack is an optional
// later upgrade, never an item silently appended to the initial order.
struct ComparisonRow
{
    int unit=-1,pack=-1,costCents=0;
    double wh=0.,saved=0.,years=-1.;
    int freightCents=0,vatCents=0;
};
struct Option
{
    Build build;
    int costCents=0,freightCents=0,vatCents=0;
    bool affordable=false,uncertain=false,missingCost=false,partialInput=false;
    shopstatus::Status stock=shopstatus::Status::Unknown;
    double pvKWh=0.,gridKWh=0.,usedKWh=0.,exportKWh=0.;
    double chargeKWh=0.,dischargeKWh=0.,storedKWh=0.,standbyKWh=0.,lossKWh=0.,cycles=0.;
    std::array<Month,12> monthly{};
    double bill=0.,saved=0.,years=-1.,net=0.;
    // Same panels on the least expensive compatible plain inverter.
    int extraCents=0;
    bool compared=false,missingPremium=false;
    double incremental=0.,incrementalYears=-1.,maxPremium=0.,lessBoughtKWh=0.,lessSoldKWh=0.;
    // Solarbank 4 vs 3 on this array. -1 if this comparison isn't available.
    int priorCents=-1;
    double upgrade=0.,upgradeYears=-1.,maxUpgrade=0.;
    ComparisonRow plain,expanded;
};
struct Result
{
    bool valid=false;
    int best=-1; // -1 keeps the original home, no investment
    std::array<int,5> picks{-1,-1,-1,-1,-1}; // current page of ranked indices
    int pickCount=0;
    std::vector<int> ranked;
    int page=0;
    std::vector<Option> options;
    double loadKWh=0.,baselineBill=0.;
    int pages() const { return (int(ranked.size())+int(picks.size())-1)/int(picks.size()); }
    void showPage(int n)
    {
        const int total=pages();
        page=total?(n%total+total)%total:0;
        picks.fill(-1);
        const int offset=page*int(picks.size());
        pickCount=std::min(int(picks.size()),int(ranked.size())-offset);
        for(int i=0;i<pickCount;++i) picks[i]=ranked[offset+i];
    }
};

namespace detail
{
// reviewOrder has already rejected bad wiring, cold overvoltage and
// overcurrent (including STC Isc where there is no thermal curve).
// Require the protective limits and module ratings themselves. A partial
// thermal or clipping model remains visible separately, e.g. missing NOCT
// or operating power per MPPT. Do not invent a missing equipment limit.
inline bool knownLimits(const pvplan::Plan& plan)
{
    const auto panel=pvdata::module(plan.moduleIndex);
    if(!plan.groups || panel.isc<=0.) return false;
    for(int g=0;g<plan.groups;++g)
    {
        if(!plan.hasTracker(g) || plan.finding(g).voltage!=stringcheck::Level::Ok) return false;
        const auto& limits=pvdata::devices[plan.routes[g].row].limits;
        if(limits.iscMax<=0.) return false;
    }
    return true;
}

// Only the documented 82450 pair, never a custom split or series
// connection. Its EU data sheet lists operating current but no Isc limit.
// Allow cost/yield comparison with an explicit notice. Never infer Isc.
inline bool matchedNEP(const Build& b,const pvplan::Plan& plan)
{
    if(!flexkit::nep(b) || plan.moduleIndex!=3 || plan.groups!=2 || plan.count!=2 ||
       plan.unsafe() || plan.tracker(0)==plan.tracker(1)) return false;
    for(int g=0;g<2;++g)
    {
        const auto& r=plan.routes[g];
        if(!plan.hasTracker(g) || plan.id(g)!="bdm600x" || r.series!=1 || r.parallel!=1 ||
           plan.finding(g).voltage!=stringcheck::Level::Ok) return false;
    }
    return true;
}

inline double payback(int cents,double annual)
{
    return economics::payback(cents*.01,annual);
}

// Use the tariff replay's solar-only path. One usable stock starts empty
// above the unit's reserve and crosses every midnight, including month ends.
// Match each minute of generation to the household and update the
// usable stock before moving to the next minute. Coarser meter readings
// retain their measured mean. Repeated autumn hours replay the sun clock
// twice without repeating a reading or resetting the battery.
inline void annual(Option& option,const usage::Timeline& loads,double price)
{
    const auto spec=option.build.spec();
    const gridcharge::detail::System system(spec,{});
    gridcharge::detail::Store store;
    gridcharge::Result row;
    energy::MinuteDay minutes;
    int t=0;
    auto reading=loads.begin();
    for(int m=0;m<12;++m)
    {
        const energy::MonthShape shape(spec,m);
        auto& month=option.monthly[m];
        for(int d=1;d<=weather::days[m];++d)
        {
            const auto profile=energy::production(spec,m,nullptr,energy::Irradiance::Typical,d,&shape,&minutes);
            // Full if the usable stock reached 99% at a step boundary.
            const auto full=[&](){return system.cap>0. && store.level()>=.99*system.cap;};
            bool filled=full(),idle=true;
            for(int h=0;h<24;++h,++t)
            {
                const auto setup=storagecycle::prepareSingle(spec.storage,profile.celsius[h],system.pvW,system.ratedOutW);
                int offset=0;
                for(;reading!=loads.end() && reading->hour==t;++reading)
                for(int i=0;i<reading->minutes;++i)
                {
                    const auto& pv=minutes[60*h+offset];
                    if(++offset==60) offset=0;
                    gridcharge::detail::Slot slot{h,price,reading->watts,pv.pv,
                        spec.dcChargeW>0.?pv.captureW:0.,profile.celsius[h]};
                    slot.hours=1./60.;
                    const auto flow=gridcharge::detail::step(system,store,slot,0.,false,0.,&setup);
                    gridcharge::detail::book(row,system,slot,flow,0.);
                    option.standbyKWh+=flow.own*.001;
                    month.generationKWh+=flow.solar*.001;
                    month.chargeKWh+=flow.pvCharge*.001;
                    month.dischargeKWh+=flow.output*.001;
                    if(flow.pvCharge>0. || flow.output>0.) idle=false;
                    if(full())
                    {
                        filled=true;
                        // Excess above the AC limit, excluding any DC recovered
                        // by the charger. Export is metered separately.
                        month.clippedFullKWh+=std::max(0.,(slot.solar+slot.extra)*slot.hours-flow.solar)*.001;
                    }
                }
            }
            ++month.days;
            if(filled) ++month.fullDays;
            if(idle && system.cap>0.) ++month.idleDays;
        }
    }
    option.pvKWh=row.pvKWh;
    option.gridKWh=row.importKWh;
    option.usedKWh=row.loadKWh-row.importKWh;
    option.exportKWh=row.exportKWh;
    option.chargeKWh=row.pvChargeKWh;
    option.dischargeKWh=row.outputKWh;
    option.storedKWh=store.level()*.001;
    option.lossKWh=std::max(0.,row.lossKWh-option.standbyKWh);
    option.cycles=row.cycles;
}

inline bool missingPrice(const Build& b,shopstatus::Status stock)
{
    const auto state=b.acLead(b.outletAnchor()).state;
    return meterprice::initial(b).open || stock==shopstatus::Status::PriceOpen ||
        state==aclead::State::Unavailable || state==aclead::State::Pending;
}

// Use one calculation for the ranked options, the selected equipment
// and edits made before checkout. A standing charge belongs on both
// bills, never in the difference used to rank otherwise equal quotes.
inline bool evaluate(Option& p,const usage::Timeline& loads,double price,double fixedAnnual,int horizon,double feed)
{
    annual(p,loads,price);
    p.bill=p.gridKWh*price+fixedAnnual-p.exportKWh*feed;
    p.saved=p.usedKWh*price+p.exportKWh*feed;
    p.net=p.saved*horizon-p.costCents*.01;
    p.years=p.missingCost?-1.:payback(p.costCents,p.saved);
    return std::isfinite(p.net) && std::isfinite(p.bill);
}

inline ComparisonRow summary(const Option& p)
{
    return {p.build.unit,p.build.pack,p.costCents,p.build.storage(),p.saved,p.years,p.freightCents,p.vatCents};
}

// Hold the site, panels, inverter, meter, schedule and tariff fixed.
// Compare the integrated battery to one further compatible battery of
// the same size, including its standby consumption and charging limits.
inline void comparePack(Option& p,const usage::Timeline& loads,double price,double fixedAnnual,int horizon,double feed)
{
    const auto& b=p.build;
    if(p.uncertain || p.missingCost || b.storage()<=0. || b.packs || b.paired() || b.hasACStore()) return;
    for(int k=0;k<storagePackCount;++k)
    {
        const auto& pack=storagePacks[k];
        if(b.stationPackLimit(0,k)<1 || pack.wh!=b.storage() || pack.cents<=0) continue;
        auto x=std::make_unique<Option>();
        x->build=b;
        x->build.pack=k;
        x->build.packs=1;
        if(shopstatus::order(x->build)!=shopstatus::Status::Listed || !x->build.systemOK() ||
           !x->build.layoutOK() || missingPrice(x->build,shopstatus::Status::Listed)) continue;
        const int base=economics::equipmentCents(b),plus=economics::equipmentCents(x->build);
        if(base<0 || plus-base!=pack.cents) continue;
        // The extra battery arrives on a later order. Never reweigh the
        // modules or charge for the first delivery twice.
        const delivery::Shipment carton{delivery::Contents::Equipment,1,pack.grams};
        const auto charges=carton.calculate(pack.cents);
        x->freightCents=p.freightCents+charges.shipping;
        x->vatCents=p.vatCents+charges.vat;
        x->costCents=p.costCents+pack.cents+charges.total();
        if(evaluate(*x,loads,price,fixedAnnual,horizon,feed)) p.expanded=summary(*x);
        return;
    }
}

// Keep module, electronics, wiring and mounting prices tied to each real
// order. The premium is the difference of the two complete quotes.
inline void compare(std::vector<Option>& rows,int first,int horizon,int end=-1)
{
    if(end<0) end=int(rows.size());
    const Option* plain=nullptr;
    const Option* sb3=nullptr;
    for(int i=first;i<end;++i)
    {
        const auto& p=rows[i];
        if(p.build.unit==2) sb3=&p;
        if(!p.build.storage() && (!plain || (p.uncertain!=plain->uncertain?!p.uncertain:p.costCents<plain->costCents)))
            plain=&p;
    }
    for(int i=first;i<end;++i)
    {
        auto& p=rows[i];
        if(plain && p.build.storage()>0.)
        {
            if(!plain->uncertain && !plain->missingCost) p.plain=summary(*plain);
            p.compared=true;
            p.lessBoughtKWh=plain->gridKWh-p.gridKWh;
            p.lessSoldKWh=plain->exportKWh-p.exportKWh;
            p.incremental=p.saved-plain->saved;
            p.maxPremium=std::max(0.,p.incremental*horizon);
            p.extraCents=p.costCents-plain->costCents;
            p.missingPremium=p.missingCost || plain->missingCost;
            if(!p.missingPremium) p.incrementalYears=payback(p.extraCents,p.incremental);
        }
        if(sb3 && p.build.unit==4)
        {
            p.priorCents=sb3->costCents;
            p.upgrade=p.saved-sb3->saved;
            p.maxUpgrade=std::max(0.,p.upgrade*horizon);
            if(!p.missingCost && !sb3->missingCost)
                p.upgradeYears=payback(p.costCents-p.priorCents,p.upgrade);
        }
    }
}

inline bool eligible(const Option& p)
{
    return p.stock==shopstatus::Status::Listed && !p.uncertain && !p.missingCost && p.costCents>0 &&
        p.saved>0. && p.years>0. && std::isfinite(p.years);
}

inline bool better(const Option& a,const Option& b)
{
    if(eligible(a)!=eligible(b)) return eligible(a);
    if(a.uncertain!=b.uncertain) return !a.uncertain;
    if(eligible(a) && a.years!=b.years) return a.years<b.years;
    if(a.costCents!=b.costCents) return a.costCents<b.costCents;
    return a.saved>b.saved;
}

// Only filter indices. The original annual simulation and order quotes stay
// intact. Budget is an order check and never changes the ranking.
inline bool matches(const Option& option,int capacityFilter,int panelFilter,int yearFilter)
{
    const int wh=int(std::lround(option.build.storage()));
    return (capacityFilter==-1 || (capacityFilter==-2 && wh>0) || capacityFilter==wh) &&
        (!panelFilter || option.build.count==panelFilter) &&
        (!yearFilter || option.years<=yearFilter);
}

template<class Accept>
inline void shortlist(Result& result,Accept accept)
{
    const auto& rows=result.options;
    auto& ranked=result.ranked;
    ranked.clear();
    for(int i=0;i<int(rows.size());++i)
        if(eligible(rows[i]) && accept(rows[i])) ranked.push_back(i);
    std::stable_sort(ranked.begin(),ranked.end(),[&](int a,int b){return better(rows[a],rows[b]);});

    // Keep the quickest plain inverter per panel model *after* filtering,
    // even if a different count would have won without the panel filter.
    // A one-input fence with a boxed spare is a different purchase
    // from the two-input kit, even though they use the same module.
    std::array<bool,panelCount+1> seen{};
    int kept=0;
    for(int i:ranked)
    {
        const auto& b=rows[i].build;
        if(b.storage()<=0.)
        {
            if(b.panel<0 || b.panel>=panelCount) continue;
            const int key=flexkit::spare(b)?panelCount:b.panel;
            if(seen[key]) continue;
            seen[key]=true;
        }
        ranked[kept++]=i;
    }
    ranked.resize(kept);
    result.best=ranked.empty()?-1:ranked.front();
    result.showPage(0);
}
inline void shortlist(Result& result)
{
    shortlist(result,[](const Option&){return true;});
}
}

using Batch=void (*)(int,const std::function<void(int)>&);

// Monetary inputs in EUR except the budget and values named *Cents.
// Fixed first-year projection over horizon years, no grid charging, no
// discounting or degradation. Feed-in credit is applied once at the meter.
inline Result run(const Build& house,const usage::Timeline& loads,double price,double fixedAnnual,
                  int budgetCents,int horizon=10,double feed=0.,std::atomic<int>* progress=nullptr,
                  const std::atomic<bool>* cancelled=nullptr,Batch batch=nullptr,
                  std::uint64_t enabledUnits=~std::uint64_t{0})
{
    if(progress) progress->store(0,std::memory_order_relaxed);
    if(budgetCents<0 || horizon<=0 ||
       !std::isfinite(price) || !std::isfinite(fixedAnnual) || !std::isfinite(feed) ||
       price<0. || fixedAnnual<0. || feed<0. || house.site<Site::Fence || house.site>=Site::Park ||
       house.city<0 || house.city>=weather::cityCount || !house.dimensionsOK() ||
       house.items<0 || house.items>capacity || house.zones<0 || house.zones>maxZones ||
       house.hasAuxiliary() || house.hasACStore() || house.packs || house.peerPacks || house.thirdPacks)
        return {};
    Result result;
    result.loadKWh=usage::demandKWh(loads);
    if(result.loadKWh<0.) return {};
    result.baselineBill=result.loadKWh*price+fixedAnnual;
    if(!std::isfinite(result.baselineBill)) return {};

    // Single-head choices from the free-play equipment page, up to 4
    // modules and 800 W AC. Filter before planning, so Game::plan never
    // silently reduces the requested count or substitutes another system.
    auto game=std::make_unique<Game>();
    game->budgetCents=budgetCents;
    static_assert(deviceCount<=64);
    constexpr int units[]={0,1,17,bdm600x,hms400,2,3,4,5,6,7,16,22,23,24};
    constexpr int perPanel=4*int(std::size(units)),total=panelCount*perPanel;
    int checked=0;
    const auto report=[&]{
        if(progress) progress->store(checked*10/total,std::memory_order_relaxed);
    };
    for(int panel=0;panel<panelCount;++panel)
    {
        if(house.fence()!=(panel==3)) { checked+=perPanel; report(); continue; }
        for(int count=1;count<=4;++count)
        {
            for(int unit:units)
            {
                if(cancelled && cancelled->load(std::memory_order_relaxed)) return {};
                report();
                ++checked;
                if(!(enabledUnits & (std::uint64_t{1}<<unit))) continue;
                auto& b=game->cfg;
                b=house;
                b.panel=panel;
                b.count=count;
                b.unit=unit;
                b.comparisonAC={};
                b.configureStations();
                // Match a new system to an in-stock meter. Keep explicit
                // compatible selections, including a sold-out selection
                // which must not be recommended as a buyable system.
                if(b.meterId==meterchoice::Id::Legacy || !b.validMeter())
                {
                    if(unit==2) b.chooseMeter(meterchoice::Id::Solix);
                    if((unit>=5 && unit<=7) || unit==3 || unit==23)
                        b.chooseMeter(meterchoice::Id::ShellyPro);
                }
                if(!game->siteAvailable() || b.acLimitW()>800.) continue;
                game->plan(true);
                if(b.unit!=unit || !game->reviewOrder()) continue;
                auto& p=result.options.emplace_back();
                p.build=b;
                p.costCents=game->receipt.total;
                p.freightCents=game->receipt.freightCents();
                p.vatCents=game->receipt.charges().vat;
                p.affordable=game->receipt.affordable();
                p.stock=shopstatus::order(b);
                p.missingCost=detail::missingPrice(b,p.stock);
                const auto plan=pvplan::plan(b);
                const bool limits=detail::knownLimits(plan);
                p.partialInput=plan.unknown() || !limits;
                p.uncertain=p.stock!=shopstatus::Status::Listed || p.missingCost ||
                    (!limits && !detail::matchedNEP(b,plan));
            }
        }
    }
    report();
    // Order construction is serial. Once the vector is stable, simulations
    // own separate rows and can run on a bounded number of engine workers.
    // Ranking and tie-breaking are always in the original catalog order.
    const int size=int(result.options.size());
    std::atomic<int> done{0};
    std::atomic<bool> failed{false};
    const auto simulate=[&](int i)
    {
        if((cancelled && cancelled->load(std::memory_order_relaxed)) || failed.load()) return;
        auto& p=result.options[i];
        if(!detail::evaluate(p,loads,price,fixedAnnual,horizon,feed)) { failed=true;return; }
        detail::comparePack(p,loads,price,fixedAnnual,horizon,feed);
        const int n=++done;
        if(progress)
        {
            const int now=10+n*89/size;
            int last=progress->load(std::memory_order_relaxed);
            while(last<now && !progress->compare_exchange_weak(last,now,std::memory_order_relaxed)) {}
        }
    };
    if(batch && size>1) batch(size,simulate);
    else for(int i=0;i<size;++i) simulate(i);
    if(failed || done!=size || (cancelled && cancelled->load(std::memory_order_relaxed))) return {};
    for(int first=0;first<size;)
    {
        const auto& layout=result.options[first].build;
        int end=first+1;
        while(end<size && result.options[end].build.panel==layout.panel && result.options[end].build.count==layout.count) ++end;
        detail::compare(result.options,first,horizon,end);
        first=end;
    }
    std::stable_sort(result.options.begin(),result.options.end(),detail::better);
    detail::shortlist(result);
    result.valid=true;
    if(progress) progress->store(100,std::memory_order_relaxed);
    return result;
}

// Compatibility for callers supplying a fixed 24-hour-per-day series.
inline Result run(const Build& house,const std::vector<double>& hourlyWh,double price,double fixedAnnual,
                  int budgetCents,int horizon=10,double feed=0.,std::atomic<int>* progress=nullptr)
{
    if(progress) progress->store(0,std::memory_order_relaxed);
    if(hourlyWh.size()!=8760) return {};
    usage::Timeline loads;
    loads.reserve(8760);
    for(int h=0;h<8760;++h) loads.push_back({h,60,hourlyWh[h]});
    return run(house,loads,price,fixedAnnual,budgetCents,horizon,feed,progress);
}

// The module comparison has a typical-day graph, but its annual columns
// must use the same dated year, household and storage as the score card.
// Only change the panel variant. No quote is issued for the alternatives.
using PanelYears=std::array<economics::Report,panelCount>;
inline PanelYears panelYears(const Build& house,Policy policy,const usage::Timeline* loads,
                             double price,double fixedAnnual,double feed)
{
    PanelYears years{};
    if(house.park()) return years;
    for(int i=0;i<panelCount;++i)
    {
        auto b=house;
        b.panel=i;
        auto& year=years[i];
        if(!loads)
        {
            year=economics::Cache{}.projection(b,policy);
            continue;
        }
        Option p;
        p.build=b;
        if(!detail::evaluate(p,*loads,price,fixedAnnual,10,feed)) continue;
        year.generated=p.pvKWh;
        year.annualUsed=p.usedKWh;
        year.annual=p.saved;
        year.valid=true;
    }
    return years;
}

inline economics::Report plan(const Build& b,const Order& q,const usage::Timeline& loads,
                              double price,double fixedAnnual,double feed)
{
    economics::Report r;
    if(!q.valid() || q.unit!=b.unit || q.panel!=b.panel || q.rows[0].kind!=Supply::Panel || q.rows[0].amount!=b.count ||
       b.unit<0 || b.unit>=deviceCount || b.panel<0 || b.panel>=panelCount || b.city<0 || b.city>=weather::cityCount ||
       b.park() || b.hasAuxiliary() || b.hasACStore() ||
       (!meterprice::missingCost(q) && detail::missingPrice(b,shopstatus::order(b))) ||
       !std::isfinite(price) || !std::isfinite(fixedAnnual) || !std::isfinite(feed) ||
       price<0. || fixedAnnual<0. || feed<0.) return r;
    r.annualLoad=usage::demandKWh(loads);
    if(r.annualLoad<0.) return {};
    Option p;
    p.build=b;
    p.costCents=q.total;
    p.missingCost=meterprice::missingCost(q);
    if(!detail::evaluate(p,loads,price,fixedAnnual,10,feed)) return {};
    r.missingCost=p.missingCost;
    r.initial=r.invested=q.total*.01;
    r.balance=q.remaining()*.01;
    if(!r.missingCost) { r.remaining=r.invested; r.net=-r.invested; }
    r.years=r.left=p.years;
    r.generated=p.pvKWh;
    r.annual=p.saved;
    r.annualUsed=p.usedKWh;
    for(int i=0;i<12;++i) r.monthlyPV[i]=p.monthly[i].generationKWh;
    r.valid=true;
    return r;
}
}
