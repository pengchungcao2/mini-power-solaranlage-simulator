#pragma once

#include "SolarLife.h"
#include <algorithm>
#include <array>
#include <iterator>
#include <memory>

// A side-by-side replay, never a mutation of Life, its meters or its archive.
namespace solar::gridcharge
{
struct Device
{
    bool supported=false;
    double chargeW=0.;
    double tariffBusW=0.;
    double ratedW=0.;
};
inline Device ratedDevice(const Build& b)
{
    // The single-device tariff optimiser must not be added on top of
    // shared-meter savings, which already include all active circuits.
    if(b.hasAuxiliary()) return {};
    if(b.powerDock())
    {
        if(powercontrol::tariffDock()) return {true,b.dockChargeW(),b.dockDischargeW()};
        return {true,std::min(b.acLimitW(),b.dockChargeW())};
    }
    const auto p=storagecycle::forBuild(b);
    // Do not infer AC charging from an AC output, bypass rating, DC charger,
    // a rack battery or the sum of several independently controlled heads.
    if(p.count!=1 || !p.device[0]) return {};
    const auto id=p.device[0]->id;
#include "SolarGridDevices.inl"
    return {};
}
inline Device device(const Build& b)
{
    auto d=ratedDevice(b);
    d.ratedW=d.chargeW;
    d.chargeW=powercontrol::charge(d.chargeW);
    return d;
}

struct Window
{
    int from=12,until=15;
    bool valid() const { return from>=0 && from<24 && until>=0 && until<=24 && from!=until; }
    bool contains(int h) const { return from<until?h>=from && h<until:h>=from || h<until; }
    bool operator==(const Window&) const = default;
};
struct Result
{
    double savedEuro=0.,extraKWh=0.,extraCycles=0.;
    double importKWh=0.,costEuro=0.,cycles=0.,gridChargeKWh=0.;
    double loadKWh=0.,pvKWh=0.,exportKWh=0.,pvChargeKWh=0.,outputKWh=0.;
    double netStoredKWh=0.,lossKWh=0.;
};
struct Comparison
{
    bool valid=false;
    int count=0;
    Window window{};
    Result rows[3]{};
    int profitableDays=0;
    double dailySavings[365]{};
};
namespace detail
{
inline constexpr int cents[]={
#include "SolarGridPrices.inl"
};
static_assert(std::size(cents)==8760);
constexpr int slots(int dayIndex) { return dayIndex==88?23:dayIndex==298?25:24; }
constexpr int localHour(int dayIndex,int slot)
{
    if(dayIndex==88 && slot>=2) return slot+1;  // 30 March
    if(dayIndex==298 && slot>=3) return slot-1; // 26 October, both 02:00 readings
    return slot;
}
inline double demand(const Life& house,int h)
{
    double wh=energy::homeW(h)*house.backgroundKWh()/energy::annualDemandKWh;
    for(int i=0;i<house.installed;++i)
    {
        const auto& a=house.apps[i];
        if(a.mode<0 || (house.ev.cfg.enabled && house.wallbox(i))) continue;
        const double start=a.from(),stop=a.until();
        const auto overlap=[h](double x,double y){
            return std::max(0.,std::min(h+1.,y)-std::max(double(h),x));
        };
        const double fraction=a.mode>0?1.:start<stop?overlap(start,stop):overlap(0.,stop)+overlap(start,24.);
        wh+=fraction*a.watts;
    }
    return wh;
}
struct Slot
{
    int hour=0;
    // Load, solar and excess are mean W. Existing tariff slots last one
    // hour. The advisor replays meter readings and appliance durations.
    double price=0.,load=0.,solar=0.,extra=0.,outdoor=0.;
    // Power levels of the household in this hour and the factor that brings
    // their mean to `load`. Absent, the hour runs steadily at its mean.
    const loadseconds::Spread* levels=nullptr;
    double gain=1.;
    double hours=1.;
};
// The power levels of the 24 local hours of a household, as Life::advance
// sees them, each scaled to the hourly mean of the replay.
struct Levels
{
    loadseconds::Spread hour[24];
    double gain[24]{};
    bool fine=false;
    void attach(Slot& t) const
    {
        if(!fine || gain[t.hour]<=0. || hour[t.hour].steady()) return;
        t.levels=&hour[t.hour];
        t.gain=gain[t.hour];
    }
};
inline void householdLevels(const Life& house,const double* loads,Levels& out)
{
    out.fine=loadseconds::enabled();
    if(!out.fine) return;
    auto probe=std::make_unique<Life>(house);
    for(int h=0;h<24;++h)
    {
        probe->hour=h+.5;
        loadseconds::Part parts[Life::loadPartLimit];
        const int n=probe->loadParts(parts);
        out.hour[h]=loadseconds::Spread{};
        for(int i=0;i<n;++i) out.hour[h].add(parts[i]);
        const double mean=out.hour[h].mean();
        out.gain[h]=mean>0. && loads[h]>0.?loads[h]/mean:0.;
    }
}
// Mean W of the hour's load that a source limited to `limitW` covers.
inline double cover(const Slot& t,double limitW)
{
    return t.gain*t.levels->covered(limitW/t.gain);
}
struct System
{
    const energy::ArraySpec& spec;
    storagecycle::Profile ac;
    double cap,outW,pvW,gridW,busW,ratedGridW,ratedOutW;
    System(const energy::ArraySpec& s,Device unit):spec(s),ac(s.storage),gridW(unit.chargeW)
    {
        ac.path=storagecycle::Path::AC;
        busW=unit.tariffBusW>0.?unit.tariffBusW:s.busLimitW();
        outW=unit.tariffBusW>0.?busW:std::min(busW,s.batteryLimitW>0.?s.batteryLimitW:s.storageWh*.5);
        pvW=s.dcChargeW>0.?s.dcChargeW:s.acChargeW>0.?s.acChargeW:outW;
        ratedGridW=unit.ratedW>0.?unit.ratedW:gridW;
        ratedOutW=outW;
        outW=std::min(outW,s.storage.dischargeCeiling);
        const double floor=storagecycle::dispatch(s.storage,20.,s.batteryLeg,0.,0.,0.,0.).floor;
        cap=s.storageWh*(1.-std::max(.1,floor));
    }
    storagecycle::Point gridPoint(double outdoor,double available,double need,storagecycle::DockRequest state={}) const
    {
        return storagecycle::dispatch(ac,outdoor,spec.batteryLeg,ratedGridW,ratedOutW,
            std::min(gridW,available),std::min(outW,need),state);
    }
};

// All stored amounts and transfers are Wh. Keep two energy origins
// inside one physical capacity. An AC purchase must never inherit the direct
// PV charging leg just because the unit also has a solar input.
struct Store
{
    double sun=0.,grid=0.;
    double level() const { return sun+grid; }
};
struct Flow
{
    double bought=0.,sold=0.,solar=0.,pvCharge=0.,gridCharge=0.,output=0.,added=0.,taken=0.;
    // What the storage's electronics took in an hour without a flow, Wh.
    double own=0.;
    // Delivery of the hour as a whole. With power levels `sold` also holds
    // what leaves at the low levels while the high ones are bought.
    double netSold=0.;
};
// Mean W the storage may add to the modules in this slot.
inline double demand(const System& sys,const Slot& t)
{
    if(!t.levels) return t.extra>0.?0.:std::max(0.,std::min(t.load-t.solar,sys.busW-t.solar));
    if(t.extra>0.) return 0.;
    return std::max(0.,cover(t,std::min(sys.busW,t.solar+sys.outW))-cover(t,t.solar));
}
inline Flow step(const System& sys,Store& soc,const Slot& t,double buyLimitWh,bool holdGrid,double gridDrawWh=0.)
{
    Flow f;
    const auto& s=sys.spec;
    const double hours=t.hours;
    // On power levels the modules serve the load only up to their output at
    // each level, and the storage only up to its own limit above that.
    const double direct=t.levels?cover(t,t.solar):0.;
    const double need=demand(sys,t);
    const double balance=s.storageWh-sys.cap+soc.level();
    const auto pv=storagecycle::dispatch(s.storage,t.outdoor,s.batteryLeg,sys.pvW,sys.ratedOutW,
        (t.levels?std::max(0.,t.solar-direct):std::max(0.,t.solar-t.load))+t.extra,need,{balance,t.extra,hours});
    const auto room=[&](){return std::max(0.,sys.cap-soc.level());};
    f.pvCharge=std::min(pv.chargeW*hours,room()/pv.inLeg);
    const double recovered=std::min({f.pvCharge,t.extra*hours,pv.captureW*hours});
    f.solar=t.solar*hours+recovered;
    f.added=f.pvCharge*pv.inLeg;
    soc.sun+=f.added;

    // Solar has first call on the charger. Conservatively share its input
    // budget and never credit an import while exporting the same energy.
    const double available=std::max(0.,sys.gridW-f.pvCharge/hours);
    // No grid stock or grid purchase is possible in a solar-only replay.
    const auto ac=buyLimitWh>0. || soc.grid>0.?
        sys.gridPoint(t.outdoor,available,need,{balance+f.added,0.,hours,buyLimitWh/hours,f.pvCharge/hours}):pv;
    if(buyLimitWh>0. && f.solar-f.pvCharge<=t.load*hours+1.e-8 && room()>1.e-8)
    {
        const double gain=std::min({room(),buyLimitWh,ac.chargeW*hours*ac.inLeg});
        f.gridCharge=gain/ac.inLeg;
        f.added+=gain;
        soc.grid+=gain;
    }
    // On power levels the unit charges at the low levels of an hour and
    // delivers at the high ones, as in Life::advance.
    if(f.gridCharge==0. && (t.levels || f.pvCharge==0.) && need>0.)
    {
        const auto draw=[&](double& stock,const storagecycle::Point& p){
            const double take=std::min(stock,std::max(0.,p.dischargeW*hours-f.output)/p.outLeg);
            stock-=take;
            f.taken+=take;
            f.output+=take*p.outLeg;
        };
        draw(soc.sun,pv);
        if(!holdGrid) draw(soc.grid,ac);
        else if(gridDrawWh>0.)
        {
            double portion=std::min(soc.grid,gridDrawWh);
            const double before=portion;
            draw(portion,ac);
            soc.grid-=before-portion;
        }
    }
    // Idle storage still feeds its electronics for the duration of this slot.
    if(f.gridCharge==0. && f.pvCharge==0. && f.output==0.)
        f.own=storagecycle::idleW(s.storage,soc.level()<=1.e-8)*hours;
    else if(!t.levels && sys.gridW==0. && soc.grid==0. && s.storage.awakeW>0.)
    {
        // As in Life::integrate, the remainder of a steady solar-only
        // interval after the pack fills or empties still has an idle draw.
        if(f.output>0. && pv.dischargeW>0.)
            f.own=s.storage.restW*std::max(0.,hours-f.output/pv.dischargeW);
        else if(f.pvCharge>0. && pv.chargeW>0.)
            f.own=s.storage.awakeW*std::max(0.,hours-f.pvCharge/pv.chargeW);
    }
    const double net=t.load*hours+f.own+f.gridCharge+f.pvCharge-f.solar-f.output;
    f.netSold=std::max(0.,-net);
    if(!t.levels)
    {
        f.bought=std::max(0.,net);
        f.sold=std::max(0.,-net);
        return f;
    }
    // A purchase at the high levels and a delivery at the low ones happen in
    // the same hour. Their difference stays the net above.
    const double charged=f.pvCharge-recovered;
    const double sold=std::max(0.,(t.solar-direct)*hours-charged);
    const double bought=std::max(0.,(t.load-direct)*hours-f.output)+f.gridCharge;
    const double fed=std::min(f.own,sold);
    f.sold=sold-fed;
    f.bought=bought+f.own-fed;
    return f;
}

// Historical comparison, not a controller. The recorded solar-only trace is
// the common starting point. Preserve every PV transfer, the EV schedule and
// midnight balance. Only unused capacity can carry an extra grid purchase.
struct Plan
{
    double charge[25]{},draw[25]{}; // cell Wh
    double saving=0.;
};
inline Plan optimize(const System& sys,const Slot* day,const Flow* base,const double* levels,int n)
{
    struct Bid { int slot; double price,wh; };
    Bid buys[25]{},uses[25]{};
    int b=0,u=0;
    double room[25]{};
    for(int i=0;i<n;++i)
    {
        const auto& t=day[i];
        const auto& f=base[i];
        room[i]=std::max(0.,sys.cap-levels[i]);
        if(t.hour<18)
        {
            // The same test as in step(): no purchase beside a surplus of the hour.
            if(f.output>0. || f.netSold>1.e-8 || f.solar-f.pvCharge>t.load+1.e-8) continue;
            const auto leg=sys.gridPoint(t.outdoor,std::max(0.,sys.gridW-f.pvCharge),0.);
            if(leg.chargeW>0. && leg.inLeg>0.)
                buys[b++]={i,t.price/leg.inLeg,leg.chargeW*leg.inLeg};
        }
        else if(f.bought>0. && !f.pvCharge && !t.extra)
        {
            const double need=demand(sys,t);
            const auto leg=sys.gridPoint(t.outdoor,0.,need);
            const double left=std::min(f.bought,leg.dischargeW-f.output);
            if(left>0. && leg.outLeg>0.) uses[u++]={i,t.price*leg.outLeg,left/leg.outLeg};
        }
    }
    // Every buy precedes every use. The constraints on the two sides of
    // 18:00 are nested prefix/suffix bounds. For each additional cell Wh
    // take the cheapest feasible source and highest-value feasible sink.
    // Once a slot has no remaining room, a longer interval cannot pass it.
    // This is a continuous allocation, without rounding to kWh or SOC bins.
    std::sort(buys,buys+b,[](const Bid& x,const Bid& y){
        return x.price!=y.price?x.price<y.price:x.slot>y.slot;});
    std::sort(uses,uses+u,[](const Bid& x,const Bid& y){
        return x.price!=y.price?x.price>y.price:x.slot<y.slot;});
    Plan plan;
    for(int k=0;k<b;++k)
    {
        auto& buy=buys[k];
        for(int l=0;l<u && buy.wh>1.e-8;++l)
        {
            auto& use=uses[l];
            if(use.price<=buy.price+1.e-12) break;
            if(use.wh<=1.e-8) continue;
            double wh=std::min(buy.wh,use.wh);
            for(int i=buy.slot;i<use.slot;++i) wh=std::min(wh,room[i]);
            if(wh<=1.e-8) continue;
            for(int i=buy.slot;i<use.slot;++i) room[i]-=wh;
            buy.wh-=wh;
            use.wh-=wh;
            plan.charge[buy.slot]+=wh;
            plan.draw[use.slot]+=wh;
            plan.saving+=wh*(use.price-buy.price)*.001;
        }
    }
    return plan;
}

struct Replay
{
    Flow flow[3][25]{};
    Store end[3][25]{};
    double quota[3][25]{};
    double saving=0.;
};
inline Replay replay(const System& sys,const Slot* day,int n,Window window,Store* stores,bool enabled)
{
    Replay r;
    double levels[25]{};
    const auto start=stores[0];
    for(int i=0;i<n;++i)
    {
        r.flow[0][i]=step(sys,stores[0],day[i],0.,false);
        r.end[0][i]=stores[0];
        // The highest stock within the hour bounds what else fits. On power
        // levels an hour may charge first and deliver afterwards.
        levels[i]=stores[0].level()+(r.flow[0][i].added>0.?r.flow[0][i].taken:0.);
        if(!enabled) continue;
        r.quota[1][i]=window.contains(day[i].hour)?sys.cap:0.;
        r.flow[1][i]=step(sys,stores[1],day[i],r.quota[1][i],false);
        r.end[1][i]=stores[1];
    }
    if(!enabled) return r;
    const auto plan=optimize(sys,day,r.flow[0],levels,n);
    Store trial=start;
    bool ok=plan.saving>1.e-10;
    // An hour the trial charges or discharges in does not idle. What the
    // electronics save there is real, and it is not part of the plan.
    double rested=0.;
    for(int i=0;i<n && ok;++i)
    {
        r.quota[2][i]=plan.charge[i];
        auto& f=r.flow[2][i];
        const double before=trial.level();
        f=step(sys,trial,day[i],plan.charge[i],true,plan.draw[i]);
        r.end[2][i]=trial;
        r.saving+=(r.flow[0][i].bought-f.bought)*day[i].price*.001;
        rested+=((r.flow[0][i].own-f.own)+(r.flow[0][i].sold-f.sold))*day[i].price*.001;
        ok=std::abs(trial.sun-r.end[0][i].sun)<1.e-7 &&
            std::abs(trial.level()-before-plan.charge[i]+plan.draw[i]
                     -r.flow[0][i].added+r.flow[0][i].taken)<1.e-7;
    }
    // Reject the whole trial, including its flows, on any mismatch. Never
    // clamp a negative amount in the report while leaving the energy spent.
    if(!ok || trial.grid>1.e-7 || r.saving<=1.e-10 || std::abs(r.saving-rested-plan.saving)>1.e-8)
    {
        r.saving=0.;
        for(int i=0;i<n;++i)
        {
            r.quota[2][i]=0.;
            r.flow[2][i]=r.flow[0][i];
            r.end[2][i]=r.end[0][i];
        }
    }
    stores[2]=stores[0]; // identical midnight stock by construction
    return r;
}


// Use one downstream EV schedule for every row, driven by the reference
// household. Traction energy cannot be served by the residential battery.
inline double carWh(ElectricVehicle& car,int m,int d,int dayIndex,int h,double spare)
{
    if(!car.cfg.enabled) return 0.;
    double result=0.;
    for(double cursor=h;cursor<h+1.;)
    {
        car.sample(2025,m,d,dayIndex,cursor,spare,false);
        const double next=std::min(h+1.,car.boundary());
        if(next<=cursor) break;
        result+=car.watts*(next-cursor);
        car.book(next-cursor,0.);
        cursor=next;
    }
    return result;
}
inline void book(Result& row,const System& sys,const Slot& t,const Flow& f,double car)
{
    const double evSolar=std::min(car,f.sold);
    const double imports=(f.bought+car-evSolar)*.001;
    row.importKWh+=imports;
    row.costEuro+=imports*t.price;
    row.loadKWh+=(t.load*t.hours+car)*.001;
    row.pvKWh+=f.solar*.001;
    row.gridChargeKWh+=f.gridCharge*.001;
    row.pvChargeKWh+=f.pvCharge*.001;
    row.outputKWh+=f.output*.001;
    row.exportKWh+=(f.sold-evSolar)*.001;
    // The own draw is a loss of the system, not a demand of the home.
    row.lossKWh+=(f.gridCharge+f.pvCharge-f.added+f.taken-f.output+f.own)*.001;
    if(sys.spec.storageWh>0.) row.cycles+=(f.added+f.taken)/(2.*sys.spec.storageWh);
}
}

inline Comparison annual(const Build& b,const Life& house,Window window={},const double* flatEuroPerKWh=nullptr)
{
    Comparison result;
    result.window=window;
    if(!house.active || !window.valid() || (flatEuroPerKWh && !std::isfinite(*flatEuroPerKWh))) return result;
    const auto spec=b.spec();
    const auto unit=device(b);
    const detail::System dispatchSystem(spec,unit);
    result.count=unit.supported?3:1;
    detail::Store stores[3]{};
    ElectricVehicle ev;
    if(house.ev.cfg.enabled && !ev.configure(house.ev.cfg)) return {};
    double loads[24]{};
    for(int h=0;h<24;++h) loads[h]=detail::demand(house,h);
    const auto fine=std::make_unique<detail::Levels>();
    detail::householdLevels(house,loads,*fine);
    int index=0,dayIndex=0;
    for(int m=0;m<12;++m)
    {
        const energy::MonthShape shape(spec,m,true);
        for(int d=1;d<=Life::monthLength(2025,m+1);++d,++dayIndex)
        {
            const auto profile=energy::production(spec,m,nullptr,energy::Irradiance::Typical,d,&shape);
            detail::Slot day[25]{};
            const int n=detail::slots(dayIndex);
            for(int i=0;i<n;++i,++index)
            {
                const int h=detail::localHour(dayIndex,i);
                const auto& row=profile.h[h];
                const double spot=flatEuroPerKWh?*flatEuroPerKWh:detail::cents[index]*.00001;
                day[i]={h,spot,loads[h],row.pv,spec.dcChargeW>0.?row.captureW:0.,profile.celsius[h]};
                fine->attach(day[i]);
            }
            const auto trace=detail::replay(dispatchSystem,day,n,window,stores,unit.supported);
            result.dailySavings[dayIndex]=trace.saving;
            if(trace.saving>0.) ++result.profitableDays;
            for(int i=0;i<n;++i)
            {
                const auto& t=day[i];
                const double car=detail::carWh(ev,m+1,d,dayIndex,t.hour,trace.flow[0][i].sold);
                for(int j=0;j<result.count;++j) detail::book(result.rows[j],dispatchSystem,t,trace.flow[j][i],car);
            }
            ev.midnight();
        }
    }
    for(int i=0;i<result.count;++i)
    {
        auto& row=result.rows[i];
        row.savedEuro=result.rows[0].costEuro-row.costEuro;
        row.extraKWh=row.importKWh-result.rows[0].importKWh;
        row.extraCycles=row.cycles-result.rows[0].cycles;
        row.netStoredKWh=stores[i].level()*.001;
    }
    double sum=0.;
    for(double gain:result.dailySavings) sum+=gain;
    result.valid=index==8760 && dayIndex==365 && std::abs(sum-result.rows[2].savedEuro)<1.e-7;
    result.rows[2].savedEuro=sum;
    return result;
}
}
