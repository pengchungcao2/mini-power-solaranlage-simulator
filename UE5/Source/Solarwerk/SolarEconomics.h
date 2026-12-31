#pragma once

#include "SolarModel.h"
#include <array>
#include <bit>
#include <memory>
#include <tuple>

namespace solar::economics
{
// All exposed money values are euros. Negative years mean no meaningful
// simple payback. No feed-in income, inflation, financing or resale proceeds.
struct Report
{
    bool valid=false, paidOff=false, missingCost=false;
    double initial=0., upgrades=0., invested=0., balance=0.;
    double saved=0., bill=0., net=0., remaining=0.;
    double annual=0., years=-1., left=-1., generated=0.; // projected generation in kWh
    double annualUsed=0., annualLoad=0.;
    std::array<double,12> monthlyPV{}; // January to December, fixed planning year only
};
// Endpoints of the same forecast that supplied the displayed bill.
// Kept only in memory. An opening charge is not a storage gain.
struct StorageTrace
{
    double startWh=0., endWh=0., ownWh=0.;
};
struct Delta
{
    bool valid=false, missingCost=false;
    double cost=0., annual=0., net=0., years=-1.;
    double billDelta=0., loadDelta=0., before=0., after=0.;
    double billBefore=0., billAfter=0.;
    Life::Reading prior{}, planned{};
    StorageTrace priorStorage{}, plannedStorage{};
};
inline double payback(double cost,double savedPerYear)
{
    if(!std::isfinite(cost) || !std::isfinite(savedPerYear) ||
       cost<=0. || savedPerYear<.005) return -1.;
    const double years=cost/savedPerYear;
    return std::isfinite(years)?years:-1.;
}

// Hardware only, for comparing alternative configurations on the same
// installed array. The invoiced route and mounting stay with the original.
inline int equipmentCents(const Build& b)
{
    // A wallet unlock is not a euro price for the simulated installation.
    if(b.unit<0 || b.unit>=deviceCount) return -1;
    const auto* trial=b.labModel();
    if(trial && trial->cents<=0) return -1;
    const int shared=b.sharedStore>=0 && b.sharedStore<acStoreCount?acStores[b.sharedStore].cents:0;
    const auto sensor=meterprice::initial(b);
    if(sensor.open) return -1;
    if(trial)
    {
        // A priced trial is the complete variant, including every bundled
        // pack. Only AC storage retains and pays for the actual PV head.
        const int head=trial->coupling==1?(b.unit==6?devicePrices[1]:devicePrice(b)):0;
        if(b.packs<0 || b.packs>b.stationPackCapacity(0,b.pack)) return -1;
        const int packs=b.packs?b.packs*storagePacks[b.pack].cents:0;
        return head+trial->cents+sensor.extra+packs+shared+std::popcount(b.tigoMask)*tigoUnitCents;
    }
    int amount=devicePrice(b)+(b.unit==6?devicePrices[1]:0)+sensor.extra+shared;
    // A replacement-cost comparison quotes a complete 2400 AC variant.
    // Actual standalone additions are charged from their order history.
    if(b.hasACStore()) amount+=b.acStore==1?retrofit::legacyACVariant(b.packs).cents:acStores[b.acStore].cents;
    if(b.paired()) amount+=interconnects[b.dock].cents;
    for(int s=0;s<b.stationCount();++s)
    {
        const int unit=b.stationUnit(s),n=b.stationPacks(s),pack=b.stationPack(s);
        if(unit<0 || unit>=deviceCount || n<0 || n>b.stationPackCapacity(s,pack)) return -1;
        if(s && !b.dualHMS()) amount+=devicePrices[unit];
        if(n && b.acStore!=1) amount+=n*storagePacks[pack].cents;
    }
    return amount+std::popcount(b.tigoMask)*tigoUnitCents;
}
// The comparison keeps the original panels, fixings and measured cables.
// Price the head and meter as part of the panel delivery. Model subsequent
// expansions as one more shipment, as in the two-battery recommendation.
inline int trialCharges(const Build& b,int country,bool additionsOnly=false)
{
    if(!country) return 0;
    int charges=0;
    const auto* trial=b.labModel();
    const auto sensor=meterprice::initial(b);
    if(!additionsOnly)
    {
        Order kit;
        kit.panel=b.panel;
        kit.add(0,Supply::Panel,b.count,0);
        if(trial && trial->cents>0)
        {
            if(trial->coupling==1)
            {
                Build head;
                head.unit=b.unit==6?1:b.unit;
                head.count=b.count;
                addPrimaryEquipment(kit,head);
            }
            else
            {
                kit.add(2,Supply::Device,1,trial->cents);
                kit.add(2,Supply::SmartMeter,1,sensor.separate(),int(b.meterId));
            }
        }
        else addPrimaryEquipment(kit,b);
        if(b.paired() && !b.multiPV())
        {
            for(int s=1;s<b.stationCount();++s)
                kit.add(2,Supply::Device,1,devicePrices[b.stationUnit(s)]);
            kit.add(2,Supply::Dock,1,interconnects[b.dock].cents,b.dock);
        }
        charges=kit.pricing(country).total()-delivery::modules(b.panel,b.count).calculate(0,country).total();
    }
    if(b.pricedACTrial())
    {
        // AB3000X units ship individually. The largest carton, not the
        // combined stack weight, determines postage on the one AC delivery.
        int grams=standby::trialBase(trial->key)=="sf2400ac"?acStores[1].grams:trial->grams;
        if(b.packs>0 && b.packs<=b.stationPackCapacity(0,b.pack))
        {
            charges+=delivery::tax(b.packs*storagePacks[b.pack].cents,country);
            grams=std::max(grams,storagePacks[b.pack].grams);
        }
        const bool separate=sensor.extra>0 && b.meterId==meterchoice::Id::ShellyPro;
        return charges+delivery::tax(trial->cents,country)+delivery::tax(sensor.extra,country)
            +delivery::Shipment{delivery::Contents::Equipment,1,grams,separate}.calculate(0,country).total();
    }
    if(b.sharedStore>=0 && b.sharedStore<acStoreCount)
    {
        const auto& shared=acStores[b.sharedStore];
        charges+=delivery::Shipment{delivery::Contents::Equipment,1,shared.grams}.calculate(shared.cents,country).total();
    }
    int heaviest=0;
    if(b.hasACStore())
    {
        const auto& ac=acStores[b.acStore];
        charges+=delivery::tax(b.acStore==1?retrofit::legacyACVariant(b.packs).cents:ac.cents,country);
        heaviest=ac.grams;
    }
    for(int s=0;s<b.stationCount();++s)
    {
        const int n=b.stationPacks(s);
        if(n<=0 || b.acStore==1) continue;
        const auto& pack=storagePacks[b.stationPack(s)];
        charges+=delivery::tax(n*pack.cents,country);
        heaviest=std::max(heaviest,pack.grams);
    }
    if(heaviest) charges+=delivery::Shipment{delivery::Contents::Equipment,1,heaviest}.calculate(0,country).total();
    return charges;
}
inline double estimate(const Build& b)
{
    const int equipment=equipmentCents(b);
    if(equipment<0 || b.count<1 || b.count>energy::maxPanels) return -1.;
    const auto q=quote(b,baseBudget);
    if(!q.valid()) return -1.;
    return (q.total-q.groups[2]+equipment+trialCharges(b,delivery::countryIndex(),true))*.01;
}
inline double alternative(const Build& original,const Build& variant,double originalEuros)
{
    const int a=equipmentCents(original),b=equipmentCents(variant);
    if(a<0 || b<0 || !std::isfinite(originalEuros) || originalEuros<=0. ||
       original.count!=variant.count || original.panel!=variant.panel) return -1.;
    // The panel count is unchanged. Both trial kits have one oversized
    // delivery. Keep all paid delivery costs of an existing system.
    const int market=delivery::countryIndex();
    const double value=originalEuros+(b-a+trialCharges(variant,market)-trialCharges(original,market))*.01;
    return value>0.?value:-1.;
}

class Cache
{
    // Keep comparisons on the same calendar and initial energy (Wh). One
    // snapshot per household, keyed by energy inputs, not by the render frame.
    struct Year { double saved,bill,load,generated; Life::Reading energy; std::array<double,12> monthlyPV; StorageTrace trace; };
    struct Entry
    {
        energy::ArraySpec spec;
        int slot;
        Life::Appliance app;
        Year result;
    };
    std::shared_ptr<const Life> source;
    Policy policy=Policy::Self;
    bool planned=false;
    energy::ArraySpec original;
    std::vector<Entry> rows;
    static auto applianceKey(const Life::Appliance& a)
    {
        return std::tie(a.kind,a.watts,a.mode,a.start,a.startMinute,a.end,a.endMinute);
    }
    static auto carKey(const EVConfig& c)
    {
        return std::tie(c.enabled,c.mode,c.capacity,c.initial,c.target,c.km,c.consumption,c.eff,
                        c.days,c.leave,c.back,c.phases,c.limit,c.cheapFrom,c.cheapTo,c.cheapRate);
    }
    bool sameHousehold(const Life& l,bool exact) const
    {
        const auto& a=*source;
        if(a.weatherTest()!=l.weatherTest() || a.installed!=l.installed ||
           a.reservePercent!=l.reservePercent || a.backgroundKWh()!=l.backgroundKWh() ||
           carKey(a.ev.cfg)!=carKey(l.ev.cfg) || l.days<a.days ||
           (l.days==a.days && (l.hour<a.hour || l.year!=a.year || l.month!=a.month || l.day!=a.day)))
            return false;
        if((exact || !l.running) && (a.days!=l.days || a.hour!=l.hour || a.stored!=l.stored || a.ev.stored!=l.ev.stored))
            return false;
        if(exact || !l.running)
            for(int i=0;i<3;++i) if(a.auxStored(i)!=l.auxStored(i)) return false;
        for(int i=0;i<l.installed;++i)
            if(applianceKey(l.apps[i])!=applianceKey(a.apps[i])) return false;
        return true;
    }
    void capture(const Build& b,Policy mode,const Life* home,bool exact=false)
    {
        auto spec=b.spec();
        if(source && planned==!home && policy==mode && spec==original &&
           (home?sameHousehold(*home,exact):source->matchesPlanLoads(b)))
            return;
        auto snapshot=std::make_shared<Life>();
        if(home) *snapshot=*home;
        else snapshot->begin(b,mode,2027,1,1,0.);
        // Forecast normal service. Do not book random failures, maintenance
        // downtime or a manual isolation lasting an entire simulated year.
        snapshot->autoEvents=false;
        snapshot->faulted=snapshot->called=snapshot->isolated=false;
        snapshot->snow=snapshot->hail=false;
        snapshot->total={};
        snapshot->today={};
        source=std::move(snapshot);
        policy=mode;
        original=std::move(spec);
        planned=!home;
        rows.clear();
    }
    Year project(const Build& b,int slot=-1,const Life::Appliance& app={})
    {
        auto spec=b.spec();
        for(const auto& row:rows)
            if(slot==row.slot && applianceKey(app)==applianceKey(row.app) && spec==row.spec)
                return row.result;
        auto sim=std::make_unique<Life>(*source);
        if(slot>=0)
        {
            if(slot==sim->installed) ++sim->installed;
            sim->apps[slot]=app;
        }
        const double start=std::clamp(sim->stored,0.,spec.totalWh()), own=sim->ownDrawWh;
        std::array<double,12> monthly{};
        if(planned)
        {
            // Keep battery state across month boundaries. The annual and monthly
            // views read the same dispatch, even with custom appliance schedules.
            for(double& pv:monthly)
            {
                const double before=sim->total.pv;
                sim->advance(b,policy,Life::monthLength(sim->year,sim->month)*24.);
                pv=sim->total.pv-before;
            }
        }
        else
        {
            int days=std::min(sim->day,Life::monthLength(sim->year+1,sim->month))-sim->day;
            for(int i=0;i<12;++i)
            {
                const int m=sim->month-1+i;
                days+=Life::monthLength(sim->year+m/12,m%12+1);
            }
            sim->advance(b,policy,days*24.);
        }
        const Year result{sim->total.euro(),sim->total.gridCost(),sim->total.load,sim->total.pv,
                          Life::Reading::from(sim->total),monthly,{start,sim->stored,sim->ownDrawWh-own}};
        if(rows.size()>=24) rows.erase(rows.begin()+1);
        rows.push_back({std::move(spec),slot,app,result});
        return result;
    }
    static void setEnergy(Report& r,const Year& year)
    {
        r.annual=year.saved;
        r.generated=year.generated;
        r.annualUsed=year.energy.used;
        r.annualLoad=year.load;
        r.monthlyPV=year.monthlyPV;
    }
    static Report report(const Order& q,int spent,const Life::Totals& t,const Year& year,bool missingCost)
    {
        Report r;
        if(!q.valid() || spent<0 || !std::isfinite(year.saved) || year.saved<0. ||
           !std::isfinite(t.euro()) || !std::isfinite(t.gridCost())) return r;
        r.initial=q.total*.01;
        r.upgrades=spent*.01;
        r.invested=r.initial+r.upgrades;
        r.balance=(q.remaining()-spent)*.01;
        r.saved=t.euro();
        r.bill=t.gridCost();
        setEnergy(r,year);
        r.valid=true;
        r.missingCost=missingCost;
        if(missingCost) return r;
        r.net=r.saved-r.invested;
        r.remaining=std::max(0.,-r.net);
        r.paidOff=r.remaining==0.;
        r.years=payback(r.invested,r.annual);
        r.left=r.paidOff?0.:payback(r.remaining,r.annual);
        return r;
    }
    Delta compare(const Game& g,Policy mode,const Life& l,const Build& next,
                  int cents,int slot=-1,const Life::Appliance& app={})
    {
        if(!l.active || cents<0) return {};
        // A newly selected change starts at its own selection time, even
        // if the running household previously displayed another forecast.
        capture(g.cfg,mode,&l,true);
        const auto a=project(g.cfg),b=project(next,slot,app);
        Delta d;
        d.cost=cents*.01;
        d.before=a.saved;
        d.after=b.saved;
        d.annual=b.saved-a.saved;
        d.billDelta=b.bill-a.bill;
        d.billBefore=a.bill;
        d.billAfter=b.bill;
        d.prior=a.energy;
        d.planned=b.energy;
        d.priorStorage=a.trace;
        d.plannedStorage=b.trace;
        d.loadDelta=b.load-a.load;
        d.net=d.annual-d.cost;
        d.years=payback(d.cost,d.annual);
        d.valid=std::isfinite(d.annual) && std::isfinite(d.billDelta) && std::isfinite(d.loadDelta);
        return d;
    }
public:
    // A replacement may change the device without changing the original
    // invoice. Rebuild only the energy view, never the paid order.
    Report projection(const Build& b,Policy mode)
    {
        capture(b,mode,nullptr);
        Report r;
        setEnergy(r,project(b));
        r.valid=true;
        return r;
    }
    Report initial(const Build& b,Policy mode,const Order& q)
    {
        if(!q.valid() || q.unit!=b.unit || q.panel!=b.panel) return {};
        capture(b,mode,nullptr);
        return report(q,0,{},project(b),meterprice::missingCost(q));
    }
    Report live(const Game& g,Policy mode,const Life& l)
    {
        // spentCents already includes credits, Tigo and any paid order in
        // transit. Adding delivery history or Tigo separately would double it.
        if(!l.active || !g.receipt.valid() || !(g.paid || g.upgrade.ready) ||
           g.balanceCents!=g.receipt.remaining()-g.upgrade.spentCents) return {};
        capture(g.cfg,mode,&l);
        return report(g.receipt,g.upgrade.spentCents,l.total,project(g.cfg),meterprice::missingCost(g));
    }
    Delta auxiliary(const Game& g,Policy mode,const Life& l,const Build& next,int cents)
    {
        if(!next.hasAuxiliary() && !g.cfg.hasAuxiliary()) return {};
        if(!g.cfg.totalStorage() && next.totalStorage()>0.) mode=Policy::Self;
        return compare(g,mode,l,next,cents);
    }
    Delta upgrade(const Game& g,Policy mode,const Life& l,const UpgradeOffer& q)
    {
        if(!q.valid() || q.from!=g.cfg.unit || q.panels!=g.cfg.count || q.unit>=deviceCount ||
           q.beforeWh!=g.cfg.storage() || q.creditCents<0 || q.priceCents-q.creditCents!=q.dueCents)
            return {};
        auto next=g.cfg;
        if(!g.previewUpgrade(q,next)) return {};
        auto d=compare(g,mode,l,next,q.dueCents);
        // A later expansion of an existing installation is priced on its
        // own. Only a new unpriced meter invalidates the incremental return.
        if(meterprice::exchange(q).open) { d.missingCost=true; d.years=-1.; d.net=0.; }
        return d;
    }
    Delta tigo(const Game& g,Policy mode,const Life& l,const TigoOffer& q)
    {
        if((!q.ready() && q.status!=TigoStatus::Funds) || !q.mask || (g.cfg.tigoMask&q.mask) ||
           q.quantity!=std::popcount(q.mask) || q.priceCents!=tigoUnitCents*q.quantity) return {};
        auto next=g.cfg;
        if(!g.previewTigo(q,next)) return {};
        return compare(g,mode,l,next,q.priceCents);
    }
    Delta appliance(const Game& g,Policy mode,const Life& l,const Life::Appliance& a,int slot=-1)
    {
        if(slot==-1) slot=l.installed;
        if(a.kind<0 || a.kind>=roomKinds || !catalogue[a.kind].watts || a.watts<1 ||
           a.watts>maxDeviceWatts || slot<0 || slot>l.installed || slot>=roomCapacity ||
           a.start<0 || a.start>=24 || a.end<0 || a.end>=24 || a.startMinute<0 ||
           a.startMinute>=60 || a.endMinute<0 || a.endMinute>=60 || a.mode<-1 || a.mode>1)
            return {};
        // Appliances have a load and a schedule, no purchase price in this game.
        return compare(g,mode,l,g.cfg,0,slot,a);
    }
};

// Only called when settling an installation, never once per render frame.
// The career still pays whole euros up to the existing per-site limit.
inline double awardUsage(const Game& g)
{
    if(g.cfg.park()) return g.usedYear();
    return Cache{}.projection(g.cfg,g.settledPolicy).annualUsed;
}
}
