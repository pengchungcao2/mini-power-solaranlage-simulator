#pragma once

#include "SolarLife.h"
#include <algorithm>
#include <array>
#include <iterator>
#include <memory>
#include <vector>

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
struct MinuteLoad
{
    double watts=0.;
    const loadseconds::Spread* levels=nullptr;
};
struct Reading
{
    energy::MinutePower light{};
    double car=0.; // traction charger input, Wh in this minute
};
struct Slot
{
    int hour=0;
    // Load, solar and excess are mean W. Price forecasts use the full hour.
    double price=0.,load=0.,solar=0.,extra=0.,outdoor=0.;
    // Power levels of the household in this hour and the factor that brings
    // their mean to `load`. Absent, the hour runs steadily at its mean.
    const loadseconds::Spread* levels=nullptr;
    double gain=1.;
    double hours=1.;
    // The matching 60 local minutes for settlement, in chronological order.
    const MinuteLoad* schedule=nullptr;
    const Reading* readings=nullptr;
};
// The same household repeats each day. Build its schedule once, including
// the extra appliances of a comparison and the wallbox replacement rule.
// The hourly mixture is only used to plan ahead, never to settle a bill.
struct MinuteLoads
{
    MinuteLoad minute[1440]{};
    double mean[24]{};
    loadseconds::Spread hour[24]{};
    std::vector<loadseconds::Spread> shapes;
    void prepare(const Life& house)
    {
        const bool fine=loadseconds::enabled();
        shapes.resize(fine?1440:0);
        auto probe=std::make_unique<Life>(house);
        for(int h=0;h<24;++h)
        {
            mean[h]=0.;
            auto& average=hour[h];
            average={};
            average.p[0]=0.;
            for(int j=0;j<60;++j)
            {
                const int i=60*h+j;
                probe->hour=(i+.5)/60.;
                auto& point=minute[i];
                point={};
                loadseconds::Part parts[Life::loadPartLimit];
                const int n=probe->loadParts(parts);
                for(int k=0;k<n;++k) point.watts+=parts[k].mean();
                mean[h]+=point.watts/60.;
                if(!fine) continue;
                auto& levels=shapes[i];
                levels=probe->spread();
                if(!levels.steady()) point.levels=&levels;
                for(int k=0;k<levels.size;++k)
                {
                    average.p[k]+=levels.p[k]/60.;
                    average.e[k]+=levels.e[k]/60.;
                }
                average.other+=levels.other/60.;
            }
        }
    }
    void attach(Slot& t) const
    {
        t.schedule=minute+60*t.hour;
        t.load=mean[t.hour];
        t.levels=!shapes.empty() && !hour[t.hour].steady()?&hour[t.hour]:nullptr;
    }
};
// Mean W of the hour's load that a source limited to `limitW` covers.
inline double cover(const Slot& t,double limitW)
{
    return limitW>0.?t.gain*t.levels->covered(limitW/t.gain):0.;
}
struct System
{
    const energy::ArraySpec& spec;
    storagecycle::Profile ac;
    double cap,outW,pvW,gridW,busW,ratedGridW,ratedOutW;
    System(const energy::ArraySpec& s,Device unit):spec(s),ac(s.storage),gridW(unit.chargeW)
    {
        ac.gridInput=true;
        busW=unit.tariffBusW>0.?unit.tariffBusW:s.busLimitW();
        outW=unit.tariffBusW>0.?busW:std::min(busW,s.batteryLimitW>0.?s.batteryLimitW:s.storageWh*.5);
        pvW=s.dcChargeW>0.?s.dcChargeW:s.acChargeW>0.?s.acChargeW:outW;
        ratedGridW=unit.ratedW>0.?unit.ratedW:gridW;
        ratedOutW=outW;
        outW=std::min(outW,s.storage.dischargeCeiling);
        const double floor=storagecycle::dispatch(s.storage,20.,s.batteryLeg,0.,0.,0.,0.).floor;
        cap=s.storageWh*(1.-std::max(s.storage.reserveShare,floor));
    }
    System timed() const
    {
        // MS-A2 Dual firmware 2.0: the scheduled feed-in profile is capped
        // at 800 W even when the metered self-use profile permits 2000 W.
        auto schedule=*this;
        if(ac.count==1 && ac.device[0]==&storagecycle::msa2Pair)
        {
            schedule.busW=std::min(800.,busW);
            schedule.outW=std::min(800.,outW);
        }
        return schedule;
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
    double heads[3]{}; // transferable cell Wh for each docked head
    double level() const { return sun+grid; }
    // Distribute only the transfer actually accepted after the controller's
    // limits. A grid-purchase quota can end in the middle of a minute.
    void transfer(double wh,const double* rates)
    {
        const double total=rates[0]+rates[1]+rates[2];
        if(total<=0.) return;
        for(int i=0;i<3;++i) heads[i]=std::max(0.,heads[i]+wh*rates[i]/total);
    }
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
inline Flow step(const System& sys,Store& soc,const Slot& t,double buyLimitWh,bool holdGrid,double gridDrawWh=0.,
                 const storagecycle::SingleSetup* setup=nullptr)
{
    Flow f;
    const auto& s=sys.spec;
    const double hours=t.hours;
    if(s.storageWh==0. && !t.levels && s.storage.awakeW==0. && s.storage.restW==0.)
    {
        f.solar=t.solar*hours;
        f.own=s.storage.inverterIdleW(t.solar+t.extra)*hours;
        const double net=t.load*hours+f.own-f.solar;
        f.bought=std::max(0.,net);
        f.sold=f.netSold=std::max(0.,-net);
        return f;
    }
    // On power levels the modules serve the load only up to their output at
    // each level, and the storage only up to its own limit above that.
    const double direct=t.levels?cover(t,t.solar):0.;
    const double need=t.levels?(t.extra>0.?0.:std::max(0.,cover(t,std::min(sys.busW,t.solar+sys.outW))-direct)):
        demand(sys,t);
    const double balance=s.storageWh-sys.cap+soc.level();
    const bool byHead=s.storage.docked() && sys.gridW>0. && hours<1.;
    double pvIn[3],pvOut[3],acIn[3],acOut[3];
    storagecycle::DockRequest solarRequest{balance,t.extra,hours};
    if(byHead)
    {
        for(int i=0;i<3;++i) pvIn[i]=pvOut[i]=acIn[i]=acOut[i]=0.;
        solarRequest.reserve=1.-sys.cap/s.storageWh;
        solarRequest.usableWh=soc.heads;
        solarRequest.addedW=pvIn;
        solarRequest.takenW=pvOut;
    }
    const double surplus=std::max(0.,t.solar-(t.levels?direct:t.load))+t.extra;
    const auto pv=setup && !s.storage.docked()?
        storagecycle::singlePrepared(s.storage,*setup,s.batteryLeg,sys.ratedOutW,
            std::min(surplus,s.storage.chargeCeiling),std::min(need,s.storage.dischargeCeiling)):
        storagecycle::dispatch(s.storage,t.outdoor,s.batteryLeg,sys.pvW,sys.ratedOutW,surplus,need,solarRequest);
    const auto room=[&](){return std::max(0.,sys.cap-soc.level());};
    f.pvCharge=std::min(pv.chargeW*hours,room()/pv.inLeg);
    const double recovered=f.pvCharge*energy::clippedShare(t.extra,pv);
    f.solar=t.solar*hours+recovered;
    f.added=f.pvCharge*pv.inLeg;
    soc.sun+=f.added;
    if(byHead && f.added>0.) soc.transfer(f.added,pvIn);

    // Solar has first call on the charger. Conservatively share its input
    // budget and never credit an import while exporting the same energy.
    // On the Mix Pro the AC socket has its own setting. PV and AC share
    // the 4 kW battery inlet even when grid imports are restricted to 800 W.
    const double inlet=s.inputs.id(0)=="sf4000mixpro"?std::min(sys.pvW,s.storage.chargeCeiling):sys.gridW;
    const double available=std::max(0.,inlet-f.pvCharge/hours);
    // No grid stock or grid purchase is possible in a solar-only replay.
    storagecycle::DockRequest gridRequest{balance+f.added,0.,hours,buyLimitWh/hours,f.pvCharge/hours};
    if(byHead)
    {
        gridRequest.reserve=solarRequest.reserve;
        gridRequest.usableWh=soc.heads;
        gridRequest.addedW=acIn;
        gridRequest.takenW=acOut;
    }
    const auto ac=buyLimitWh>0. || soc.grid>0.?
        sys.gridPoint(t.outdoor,available,need,gridRequest):pv;
    if(buyLimitWh>0. && f.solar-f.pvCharge<=t.load*hours+1.e-8 && room()>1.e-8)
    {
        const double gain=std::min({room(),buyLimitWh,ac.chargeW*hours*ac.inLeg});
        f.gridCharge=gain/ac.inLeg;
        f.added+=gain;
        soc.grid+=gain;
        if(byHead && gain>0.) soc.transfer(gain,acIn);
    }
    // On power levels the unit charges at the low levels of an hour and
    // delivers at the high ones, as in Life::advance.
    if(f.gridCharge==0. && (t.levels || f.pvCharge==0.) && need>0.)
    {
        const auto draw=[&](double& stock,const storagecycle::Point& p,const double* rates){
            const double take=std::min(stock,std::max(0.,p.dischargeW*hours-f.output)/p.outLeg);
            stock-=take;
            f.taken+=take;
            f.output+=take*p.outLeg;
            if(byHead && take>0.) soc.transfer(-take,rates);
        };
        draw(soc.sun,pv,pvOut);
        if(!holdGrid) draw(soc.grid,ac,acOut);
        else if(gridDrawWh>0.)
        {
            double portion=std::min(soc.grid,gridDrawWh);
            const double before=portion;
            draw(portion,ac,acOut);
            soc.grid-=before-portion;
        }
    }
    // Idle storage still feeds its electronics for the duration of this slot.
    if(f.gridCharge==0. && f.pvCharge==0. && f.output==0.)
        f.own=storagecycle::idleW(s.storage,soc.level()<=1.e-8)*hours;
    // A PV-only fill leaves an idle tail even if the device also supports
    // grid charging. Concurrent output or a purchase uses that time too.
    else if(f.gridCharge==0. && f.output==0. && f.pvCharge>0. && pv.chargeW>0.)
        f.own=s.storage.awakeW*std::max(0.,hours-pv.chargeShare*f.pvCharge/pv.chargeW);
    else if(!t.levels && soc.level()<=1.e-8 && f.gridCharge==0. && f.output>0. && pv.dischargeW>0.)
        f.own=s.storage.restW*std::max(0.,hours-f.output/pv.dischargeW);
    f.own+=s.storage.inverterIdleW(t.solar+t.extra)*hours;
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

// Prices, forecasts and limits are issued per hour. Actual transfers run on
// each of the 60 minutes. A limit is a single cell-Wh budget for the hour.
inline Slot minuteSlot(const Slot& t,int minute)
{
    Slot s=t;
    s.hours=1./60.;
    if(t.schedule)
    {
        s.load=t.schedule[minute].watts;
        s.levels=t.schedule[minute].levels;
        s.gain=1.;
    }
    if(t.readings)
    {
        s.solar=t.readings[minute].light.pv;
        s.extra=t.readings[minute].light.captureW;
    }
    s.schedule=nullptr;
    s.readings=nullptr;
    return s;
}

// Keep exactly one EV schedule per comparison, determined by the reference
// household's surplus. Use actual minute boundaries for departures, arrivals
// and the charger, including a target reached partway through a minute.
inline void attachReadings(const System& sys,Slot& t,Reading* readings,const energy::MinuteDay& light,
                           ElectricVehicle& car,Store& reference,int month,int day,int index)
{
    t.readings=readings;
    for(int j=0;j<60;++j)
    {
        const int time=60*t.hour+j;
        auto& r=readings[j];
        r={light[time],0.};
        if(sys.spec.dcChargeW<=0.) r.light.captureW=0.;
        if(!car.cfg.enabled) continue;
        const auto f=step(sys,reference,minuteSlot(t,j),0.,false);
        const double end=(time+1)/60.;
        for(double cursor=time/60.;cursor<end;)
        {
            car.sample(2025,month,day,index,cursor,f.sold*60.,false);
            const double next=std::min(end,car.boundary());
            if(next<=cursor) break;
            r.car+=car.watts*(next-cursor);
            car.book(next-cursor,0.);
            cursor=next;
        }
    }
}
struct Settlement
{
    Flow flow{};
    double peak=0.,minWh=0.,maxWh=0.,meanWh=0.;
    double car=0.,carSolar=0.;
    int emptyMinutes=0,restingMinutes=0;
};
inline Settlement settle(const System& sys,Store& soc,const Slot& t,double buy,bool hold,double draw=0.)
{
    Settlement result;
    result.minWh=sys.cap;
    auto& sum=result.flow;
    const auto setup=sys.spec.storage.docked()?storagecycle::SingleSetup{}:
        storagecycle::prepareSingle(sys.spec.storage,t.outdoor,sys.pvW,sys.ratedOutW);
    for(int j=0;j<60;++j)
    {
        const auto s=minuteSlot(t,j);
        const double before=soc.grid;
        const auto f=step(sys,soc,s,buy,hold,draw,&setup);
        const double change=soc.grid-before;
        if(change>0.) buy=std::max(0.,buy-change);
        if(change<0.) draw=std::max(0.,draw+change);
        sum.solar+=f.solar;
        sum.pvCharge+=f.pvCharge;
        sum.gridCharge+=f.gridCharge;
        sum.output+=f.output;
        sum.added+=f.added;
        sum.taken+=f.taken;
        sum.own+=f.own;
        sum.bought+=f.bought;
        sum.sold+=f.sold;
        sum.netSold+=f.netSold;
        if(t.readings)
        {
            const double car=t.readings[j].car;
            result.car+=car;
            result.carSolar+=std::min(car,f.sold);
        }
        const double level=soc.level();
        result.peak=std::max(result.peak,level+(f.added>0.?f.taken:0.));
        result.minWh=std::min(result.minWh,level);
        result.maxWh=std::max(result.maxWh,level);
        result.meanWh+=level/60.;
        if(f.added<1.e-7 && f.taken<1.e-7)
        {
            if(level>1.e-7) ++result.restingMinutes;
            else ++result.emptyMinutes;
        }
    }
    return result;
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
    double car[25]{},carSolar[3][25]{};
    double saving=0.;
};
inline Replay replay(const System& sys,const Slot* day,int n,Window window,Store* stores,bool enabled)
{
    Replay r;
    double levels[25]{};
    const auto start=stores[0];
    const auto scheduled=sys.timed();
    for(int i=0;i<n;++i)
    {
        const auto base=settle(sys,stores[0],day[i],0.,false);
        r.flow[0][i]=base.flow;
        r.car[i]=base.car;
        r.carSolar[0][i]=base.carSolar;
        r.end[0][i]=stores[0];
        // The highest stock within the hour bounds what else fits. On power
        // levels an hour may charge first and deliver afterwards.
        levels[i]=base.peak;
        if(!enabled) continue;
        r.quota[1][i]=window.contains(day[i].hour)?sys.cap:0.;
        const auto timed=settle(scheduled,stores[1],day[i],r.quota[1][i],false);
        r.flow[1][i]=timed.flow;
        r.carSolar[1][i]=timed.carSolar;
        r.end[1][i]=stores[1];
    }
    if(!enabled) return r;
    const auto plan=optimize(sys,day,r.flow[0],levels,n);
    Store trial=start;
    bool ok=plan.saving>1.e-10;
    // The hour's bid estimates a margin. The actual savings depend on
    // minute-specific low-load efficiency, standby and available EV surplus.
    for(int i=0;i<n && ok;++i)
    {
        r.quota[2][i]=plan.charge[i];
        auto& f=r.flow[2][i];
        const double before=trial.level();
        const auto smart=settle(sys,trial,day[i],plan.charge[i],true,plan.draw[i]);
        f=smart.flow;
        r.carSolar[2][i]=smart.carSolar;
        r.end[2][i]=trial;
        r.saving+=(r.flow[0][i].bought-f.bought+smart.carSolar-r.carSolar[0][i])*day[i].price*.001;
        ok=std::abs(trial.sun-r.end[0][i].sun)<1.e-7 &&
            std::abs(trial.level()-before-plan.charge[i]+plan.draw[i]
                     -r.flow[0][i].added+r.flow[0][i].taken)<1.e-7;
    }
    // Reject the whole trial, including its flows, on any mismatch. Never
    // clamp a negative amount in the report while leaving the energy spent.
    if(!ok || trial.grid>1.e-7 || r.saving<=1.e-10)
    {
        r.saving=0.;
        for(int i=0;i<n;++i)
        {
            r.quota[2][i]=0.;
            r.flow[2][i]=r.flow[0][i];
            r.carSolar[2][i]=r.carSolar[0][i];
            r.end[2][i]=r.end[0][i];
        }
    }
    stores[2]=stores[0]; // identical midnight stock by construction
    return r;
}


inline void book(Result& row,const System& sys,const Slot& t,const Flow& f,double car,double coveredCar=-1.)
{
    const double evSolar=coveredCar>=0.?coveredCar:std::min(car,f.sold);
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
    if(house.ev.cfg.enabled && !ev.startReplay(house.ev)) return {};
    detail::Store reference{};
    const auto loads=std::make_unique<detail::MinuteLoads>();
    loads->prepare(house);
    auto readings=std::make_unique<detail::Reading[]>(25*60);
    auto minutes=std::make_unique<energy::MinuteDay>();
    int index=0,dayIndex=0;
    for(int m=0;m<12;++m)
    {
        const energy::MonthShape shape(spec,m,true);
        for(int d=1;d<=Life::monthLength(2025,m+1);++d,++dayIndex)
        {
            const auto profile=energy::production(spec,m,nullptr,energy::Irradiance::Typical,d,&shape,minutes.get());
            detail::Slot day[25]{};
            const int n=detail::slots(dayIndex);
            for(int i=0;i<n;++i,++index)
            {
                const int h=detail::localHour(dayIndex,i);
                const auto& row=profile.h[h];
                const double spot=flatEuroPerKWh?*flatEuroPerKWh:detail::cents[index]*.00001;
                day[i]={h,spot,0.,row.pv,spec.dcChargeW>0.?row.captureW:0.,profile.celsius[h]};
                loads->attach(day[i]);
                detail::attachReadings(dispatchSystem,day[i],readings.get()+60*i,*minutes,ev,reference,m+1,d,dayIndex);
            }
            const auto trace=detail::replay(dispatchSystem,day,n,window,stores,unit.supported);
            result.dailySavings[dayIndex]=trace.saving;
            if(trace.saving>0.) ++result.profitableDays;
            for(int i=0;i<n;++i)
            {
                const auto& t=day[i];
                for(int j=0;j<result.count;++j)
                    detail::book(result.rows[j],dispatchSystem,t,trace.flow[j][i],trace.car[i],trace.carSolar[j][i]);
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
