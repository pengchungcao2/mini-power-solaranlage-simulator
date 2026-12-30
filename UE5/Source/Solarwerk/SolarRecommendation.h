#pragma once

#include "SolarGridCharging.h"
#include "SolarModel.h"
#include "SolarShopStatus.h"
#include "SolarUsageIntervals.h"
#include "SolarEconomics.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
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
struct Option
{
    Build build;
    int costCents=0;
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

inline double payback(int cents,double annual)
{
    return economics::payback(cents*.01,annual);
}

// Use the tariff replay's solar-only path. One usable stock starts empty
// above the unit's reserve and crosses every midnight, including month ends.
// PV is the mean power of the model hour. Keep the actual order and
// duration of the household loads inside it, including both autumn 02:00s.
inline void annual(Option& option,const usage::Timeline& loads,double price)
{
    const auto spec=option.build.spec();
    const gridcharge::detail::System system(spec,{});
    gridcharge::detail::Store store;
    gridcharge::Result row;
    int t=0;
    auto reading=loads.begin();
    for(int m=0;m<12;++m)
    {
        const energy::MonthShape shape(spec,m);
        auto& month=option.monthly[m];
        for(int d=1;d<=weather::days[m];++d)
        {
            const auto profile=energy::production(spec,m,nullptr,energy::Irradiance::Typical,d,&shape);
            // Full if the usable stock reached 99% at a step boundary.
            const auto full=[&](){return system.cap>0. && store.level()>=.99*system.cap;};
            bool filled=full(),idle=true;
            for(int h=0;h<24;++h,++t)
            for(;reading!=loads.end() && reading->hour==t;++reading)
            {
                const auto& pv=profile.h[h];
                gridcharge::detail::Slot slot{h,price,reading->watts,pv.pv,
                    spec.dcChargeW>0.?pv.captureW:0.,profile.celsius[h]};
                slot.hours=reading->minutes/60.;
                const auto flow=gridcharge::detail::step(system,store,slot,0.,false);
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
                    month.clippedFullKWh+=std::max(0.,slot.extra*slot.hours-flow.pvCharge)*.001;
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
    return stock==shopstatus::Status::PriceOpen ||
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
    if(!p.missingCost) p.years=payback(p.costCents,p.saved);
    return std::isfinite(p.net) && std::isfinite(p.bill);
}

// Keep module, electronics, wiring and mounting prices tied to each real
// order. The premium is the difference of the two complete quotes.
inline void compare(std::vector<Option>& rows,int first,int horizon)
{
    const Option* plain=nullptr;
    const Option* sb3=nullptr;
    for(int i=first;i<int(rows.size());++i)
    {
        const auto& p=rows[i];
        if(p.build.unit==2) sb3=&p;
        if(!p.build.storage() && (!plain || (p.uncertain!=plain->uncertain?!p.uncertain:p.costCents<plain->costCents)))
            plain=&p;
    }
    for(int i=first;i<int(rows.size());++i)
    {
        auto& p=rows[i];
        if(plain && p.build.storage()>0.)
        {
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
    std::array<bool,panelCount> seen{};
    int kept=0;
    for(int i:ranked)
    {
        const auto& b=rows[i].build;
        if(b.storage()<=0.)
        {
            if(b.panel<0 || b.panel>=panelCount || seen[b.panel]) continue;
            seen[b.panel]=true;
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

// Monetary inputs in EUR except the budget and values named *Cents.
// Fixed first-year projection over horizon years, no grid charging, no
// discounting or degradation. Feed-in credit is applied once at the meter.
inline Result run(const Build& house,const usage::Timeline& loads,double price,double fixedAnnual,
                  int budgetCents,int horizon=10,double feed=0.,std::atomic<int>* progress=nullptr,
                  const std::atomic<bool>* cancelled=nullptr)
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
    constexpr int units[]={0,1,17,bdm600x,2,3,4,5,6,7,16,22,23,24};
    constexpr int perPanel=4*int(std::size(units)),total=panelCount*perPanel;
    int checked=0;
    const auto report=[&]{
        if(progress) progress->store(std::min(99,checked*100/total),std::memory_order_relaxed);
    };
    for(int panel=0;panel<panelCount;++panel)
    {
        if(house.fence()!=(panel==3)) { checked+=perPanel; report(); continue; }
        for(int count=1;count<=4;++count)
        {
            const int first=int(result.options.size());
            for(int unit:units)
            {
                if(cancelled && cancelled->load(std::memory_order_relaxed)) return {};
                report();
                ++checked;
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
                    if(unit>=5 && unit<=7) b.chooseMeter(meterchoice::Id::ShellyPro);
                }
                if(!game->siteAvailable() || b.acLimitW()>800.) continue;
                game->plan(true);
                if(!game->reviewOrder()) continue;
                auto& p=result.options.emplace_back();
                p.build=b;
                p.costCents=game->receipt.total;
                p.affordable=game->receipt.affordable();
                p.stock=shopstatus::order(b);
                p.missingCost=detail::missingPrice(b,p.stock);
                const auto plan=pvplan::plan(b);
                p.partialInput=plan.unknown();
                p.uncertain=p.stock!=shopstatus::Status::Listed || p.missingCost || !detail::knownLimits(plan);
                if(!detail::evaluate(p,loads,price,fixedAnnual,horizon,feed)) return {};
            }
            detail::compare(result.options,first,horizon);
        }
    }
    report();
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

inline economics::Report plan(const Build& b,const Order& q,const usage::Timeline& loads,
                              double price,double fixedAnnual,double feed)
{
    economics::Report r;
    if(!q.valid() || q.unit!=b.unit || q.panel!=b.panel || q.rows[0].kind!=Supply::Panel || q.rows[0].amount!=b.count ||
       b.unit<0 || b.unit>=deviceCount || b.panel<0 || b.panel>=panelCount || b.city<0 || b.city>=weather::cityCount ||
       b.park() || b.hasAuxiliary() || b.hasACStore() || detail::missingPrice(b,shopstatus::order(b)) ||
       !std::isfinite(price) || !std::isfinite(fixedAnnual) || !std::isfinite(feed) ||
       price<0. || fixedAnnual<0. || feed<0.) return r;
    r.annualLoad=usage::demandKWh(loads);
    if(r.annualLoad<0.) return {};
    Option p;
    p.build=b;
    p.costCents=q.total;
    if(!detail::evaluate(p,loads,price,fixedAnnual,10,feed)) return {};
    r.initial=r.invested=r.remaining=q.total*.01;
    r.balance=q.remaining()*.01;
    r.net=-r.invested;
    r.years=r.left=p.years;
    r.generated=p.pvKWh;
    r.annual=p.saved;
    r.annualUsed=p.usedKWh;
    for(int i=0;i<12;++i) r.monthlyPV[i]=p.monthly[i].generationKWh;
    r.valid=true;
    return r;
}
}
