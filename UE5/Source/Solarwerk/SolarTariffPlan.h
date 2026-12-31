#pragma once

#include "SolarGridCharging.h"
#include <cmath>
#include <memory>

// Household tariffs with hourly prices and three ways to use a storage unit
// with them. A replay of 2025 beside the game, like SolarGridCharging.h:
// nothing here changes Life, a meter or a save. All energy flows go through
// gridcharge::detail::step and storagecycle::dispatch.
namespace solar::tariff
{
// Order of SolarTariffPrices.inl. The two Modul 3 plans carry the time-variable
// grid fee of section 14a EnWG and need a controllable consumer and a smart
// metering system. They are shown, never assumed.
enum class Plan { Awattar, Rheine, AwattarModul3, RheineModul3 };
inline constexpr int planCount=4;
inline constexpr const char* planNames[planCount]={"aWATTar HOURLY","Rheine","aWATTar + Modul 3","Rheine + Modul 3"};
constexpr bool modul3(Plan p) { return p==Plan::AwattarModul3 || p==Plan::RheineModul3; }
constexpr Plan plain(Plan p) { return p==Plan::AwattarModul3?Plan::Awattar:p==Plan::RheineModul3?Plan::Rheine:p; }

// 0 only stores solar surplus, 1 also charges from the grid in a fixed daily
// window, 2 plans charging and discharging from the published prices.
enum class Strategy { SolarOnly, Window, Smart };
inline constexpr int strategyCount=3;

namespace detail
{
inline constexpr int milliCent[]={
#include "SolarTariffPrices.inl"
};
static_assert(sizeof(milliCent)/sizeof(milliCent[0])==planCount*8760);
}
// Gross price in euro per kWh for one chronological hour of 2025.
constexpr double price(Plan p,int index)
{
    return index>=0 && index<8760?detail::milliCent[int(p)*8760+index]*1.e-5:0.;
}

namespace detail
{
namespace gd=gridcharge::detail;
constexpr double eps=1.e-7;

// Marginal value of each stored Wh, highest first. Continuous, no SOC bins.
struct Value
{
    struct Piece { double len,m; };
    static constexpr int capacity=280;
    Piece a[capacity]{};
    int n=0;
    double sum=0.;
    bool overflow=false;
    void clip(double to)
    {
        while(n && sum>to+eps)
        {
            if(sum-a[n-1].len>=to-eps) { sum-=a[n-1].len; --n; }
            else { a[n-1].len-=sum-to; sum=to; }
        }
        if(!n) sum=0.;
    }
    void insert(double q,double worth)
    {
        if(q<eps) return;
        if(n>=capacity-1) { overflow=true; return; }
        int pos=n;
        while(pos && a[pos-1].m<worth-1.e-13) { a[pos]=a[pos-1]; --pos; }
        if(pos && std::abs(a[pos-1].m-worth)<=1.e-13)
        {
            a[pos-1].len+=q;
            for(int j=pos;j<n;++j) a[j]=a[j+1];
        }
        else { a[pos]={q,worth}; ++n; }
        sum+=q;
    }
    // Replace the dearest stock by energy that can be had for `cost`.
    void supply(double q,double cost)
    {
        if(q<eps || !n || a[0].m<=cost+1.e-13) return;
        int p=0;
        double used=0.;
        while(p<n && a[p].m>cost+1.e-13 && q>eps)
        {
            const double take=std::min(q,a[p].len);
            q-=take; used+=take; a[p].len-=take;
            if(a[p].len<eps) ++p;
        }
        for(int j=p;j<n;++j) a[j-p]=a[j];
        n-=p; sum-=used;
        insert(used,cost);
    }
    double keep(double marginal) const
    {
        double r=0.;
        for(int j=0;j<n && a[j].m>marginal+1.e-12;++j) r+=a[j].len;
        return r;
    }
    // One percent per hour off a forecast value. Only the plan sees it.
    void risk(double hours)
    {
        const double u=std::pow(.99,hours);
        for(int j=0;j<n;++j) if(a[j].m>0.) a[j].m*=u;
    }
};

// Weekday of a 2025 day index, Monday is 0.
constexpr int weekday(int dayIndex) { return (2+dayIndex)%7; }

// One hour as the planner sees it, after the solar-only step.
struct View
{
    double capAfter=0.,cAC=0.,dAC=0.,buy=0.,sell=0.,price=0.;
};
inline View look(const gd::System& sys,gd::Store& sun,double gridStock,const gd::Slot& t)
{
    // Grid energy already in the unit takes room from the sun, but only now.
    gd::Store trial{sun.sun,gridStock};
    const auto f=gd::step(sys,trial,t,0.,true,0.);
    sun.sun=trial.sun;
    const double need=gd::demand(sys,t);
    // Future discharge is a price opportunity, including inventory yet to
    // be bought. Replay dispatch applies the actual available stock.
    const auto ac=sys.gridPoint(t.outdoor,std::max(0.,sys.gridW-f.pvCharge),need,
        {-1.,0.,1.,1.e12,f.pvCharge});
    View v;
    v.price=t.price;
    v.capAfter=std::max(0.,sys.cap-sun.sun);
    const double remainder=f.bought-f.sold;
    if(f.output<eps && remainder>=-eps && ac.inLeg>0.) v.cAC=ac.chargeW*ac.inLeg;
    if(f.pvCharge<eps && need>0. && ac.outLeg>0.)
        v.dAC=std::max(0.,std::min(f.bought,ac.dischargeW-f.output))/ac.outLeg;
    v.buy=ac.inLeg>0.?t.price/ac.inLeg:1.e9;
    v.sell=t.price*ac.outLeg;
    return v;
}
}

// Standby of the storage unit in watts, at the grid and from the battery.
struct Idle
{
    double gridW=0.,batteryW=0.;
};
struct Row
{
    gridcharge::Result energy{};
    // Share of the nominal capacity, sampled at the end of every minute.
    double socMin=0.,socMax=0.,socMean=0.;
    int chargeDays=0;
    // Time (hours) in which the unit neither charged nor discharged and what it
    // drew meanwhile. Beside the bill: `energy` stays the replay without it.
    // An empty battery cannot feed its own standby, the grid then covers both.
    // Grid standby is billed at the price of its hour, the battery's share
    // at the mean price paid for imports in this row.
    double idleHours=0.,idleGridKWh=0.,idleBatteryKWh=0.,idleEuro=0.;
};
struct Year
{
    bool valid=false,supported=false;
    Plan plan=Plan::Awattar;
    gridcharge::Window window{};
    // Technical floor of the unit as a share of nominal capacity.
    double floor=0.;
    // The same consumption, car included, bought from the grid alone.
    double gridOnlyEuro=0.;
    Row rows[strategyCount]{};
};

// One year of chronological hours. `slots[i].price` is the billed price.
// `known` gives, for every hour, how many following hours already have a
// published price; later ones use `estimate`.
struct Input
{
    detail::gd::Slot slots[8760]{};
    double estimate[8760]{};
    // What the plan expects for an hour that is still ahead: outdoor
    // temperature, module output to the house and direct charge, both in W.
    double expected[8760]{};
    float sun[8760]{},capture[8760]{};
    bool forecastSun=false;
    // The local load repeats daily, generation and EV charging do not.
    detail::gd::MinuteLoads loads;
    std::vector<detail::gd::Reading> readings;
    unsigned char day[8760]{};
    short dayIndex[8760]{};
};

// Day-ahead prices appear at 14:00 for the next day. Beyond that the plan
// uses the mean of the same local hour over the previous month, with double
// weight for the same kind of day, leaving out the last three days.
inline void forecast(Input& in,Plan plan)
{
    constexpr double fallback[planCount]={.266213,.314886,.266213,.314886};
    const Plan base=plain(plan);
    for(int i=0;i<8760;++i)
    {
        const int day=in.dayIndex[i],hour=in.slots[i].hour;
        double sum=0.,weight=0.;
        for(int l=std::max(0,i-24*31);l<i && in.dayIndex[l]<=day-3;++l)
        {
            if(in.slots[l].hour!=hour) continue;
            const double w=(detail::weekday(in.dayIndex[l])>=5)==(detail::weekday(day)>=5)?2.:1.;
            sum+=price(base,l)*w; weight+=w;
        }
        // The grid fee steps of Modul 3 are fixed by the clock, not forecast.
        in.estimate[i]=(weight>0.?sum/weight:fallback[int(plan)])+price(plan,i)-price(base,i);
    }
}

inline void run(const detail::gd::System& dispatch,const Input& in,Strategy strategy,gridcharge::Window window,Row& out,int horizon=36,Idle idle={})
{
    using namespace detail;
    const auto sys=strategy==Strategy::Window?dispatch.timed():dispatch;
    gd::Store soc{};
    double mean=0.;
    out={};
    out.socMin=1.;
    const double nominal=sys.spec.storageWh;
    int events=0;
    bool boughtBefore=false,released=false;
    auto views=std::make_unique<View[]>(std::size_t(horizon)+1);
    for(int i=0;i<8760;++i)
    {
        const auto& t=in.slots[i];
        double buyLimit=0.,draw=0.;
        bool hold=false;
        if(strategy==Strategy::Window) buyLimit=window.contains(t.hour)?sys.cap:0.;
        else if(strategy==Strategy::Smart && sys.gridW>0.)
        {
            hold=true;
            gd::Store sun{soc.sun,0.};
            int n=0;
            const int today=in.dayIndex[i];
            for(int k=i;k<8760 && k<i+horizon;++k,++n)
            {
                auto slot=in.slots[k];
                if(in.dayIndex[k]>today+(t.hour>=14?1:0)) slot.price=in.estimate[k];
                if(k>i)
                {
                    slot.outdoor=in.expected[k];
                    if(in.forecastSun) { slot.solar=in.sun[k]; slot.extra=in.capture[k]; }
                }
                views[n]=look(sys,sun,k==i?soc.grid:0.,slot);
            }
            Value w;
            w.insert(sys.cap,0.);
            double charge=0.,keep=0.;
            for(int j=n-1;j>=0;--j)
            {
                const auto& z=views[j];
                w.clip(z.capAfter);
                if(!j)
                {
                    charge=w.keep(z.buy);
                    keep=z.price<0.?sys.cap:w.keep(z.sell);
                    break;
                }
                if(z.price>=0.) w.insert(z.dAC,z.sell);
                w.supply(z.cAC,z.buy);
                w.risk(1.);
                w.clip(sys.cap);
            }
            const auto& a=views[0];
            if(a.cAC>eps && soc.grid<charge-eps)
                buyLimit=std::min({a.cAC,charge-soc.grid,a.capAfter-soc.grid});
            else if(a.dAC>eps && soc.grid>keep+eps)
                draw=std::min(a.dAC,soc.grid-keep);
            buyLimit=std::max(0.,buyLimit);
        }
        const double gridBefore=soc.grid;
        const auto settled=gd::settle(sys,soc,t,buyLimit,hold,draw);
        const auto& f=settled.flow;
        gd::book(out.energy,sys,t,f,settled.car,settled.carSolar);
        if(idle.gridW>0. || idle.batteryW>0.)
        {
            const double hours=(settled.emptyMinutes+settled.restingMinutes)/60.;
            const double gridWh=idle.gridW*hours+idle.batteryW*settled.emptyMinutes/60.;
            out.idleHours+=hours;
            out.idleGridKWh+=gridWh*.001;
            out.idleBatteryKWh+=idle.batteryW*settled.restingMinutes/60000.;
            out.idleEuro+=gridWh*.001*t.price;
        }
        out.socMin=std::min(out.socMin,nominal>0.?settled.minWh/nominal:0.);
        out.socMax=std::max(out.socMax,nominal>0.?settled.maxWh/nominal:0.);
        if(nominal>0.) mean+=settled.meanWh/nominal;
        if(f.gridCharge>eps)
        {
            if(!boughtBefore || released) ++events;
            boughtBefore=true; released=false;
        }
        if(soc.grid<gridBefore-eps) released=true;
        if(i==8759 || in.dayIndex[i+1]!=in.dayIndex[i])
        {
            out.chargeDays+=events>0;
            events=0; boughtBefore=false; released=false;
        }
    }
    out.socMean=mean/8760.;
    if(out.energy.importKWh>0.) out.idleEuro+=out.idleBatteryKWh*out.energy.costEuro/out.energy.importKWh;
    out.energy.netStoredKWh=soc.level()*.001;
}

// The household of the comparison column under one tariff, three strategies.
inline Year annual(const Build& b,const Life& house,Plan plan,gridcharge::Window window={},Idle idle={})
{
    using namespace detail;
    Year result;
    result.plan=plan;
    result.window=window;
    if(!house.active || !window.valid()) return result;
    const auto spec=b.spec();
    const auto unit=gridcharge::device(b);
    result.supported=unit.supported;
    const gd::System sys(spec,unit);
    result.floor=spec.storageWh>0.?1.-sys.cap/spec.storageWh:0.;
    ElectricVehicle ev;
    if(house.ev.cfg.enabled && !ev.startReplay(house.ev)) return result;
    auto in=std::make_unique<Input>();
    in->loads.prepare(house);
    in->readings.resize(8760*60);
    auto minutes=std::make_unique<energy::MinuteDay>();
    int index=0,dayIndex=0;
    {
        // The car follows the solar-only export, as in the grid comparison.
        gd::Store base{};
        for(int m=0;m<12;++m)
        {
            const energy::MonthShape shape(spec,m,true);
            // The plan expects the usual temperature of the month for the
            // hours ahead. The bill uses the day as it happens.
            const auto usual=energy::production(spec,m);
            for(int d=1;d<=Life::monthLength(2025,m+1);++d,++dayIndex)
            {
                const auto profile=energy::production(spec,m,nullptr,energy::Irradiance::Typical,d,&shape,minutes.get());
                const int n=gd::slots(dayIndex);
                for(int i=0;i<n;++i,++index)
                {
                    const int h=gd::localHour(dayIndex,i);
                    const auto& row=profile.h[h];
                    auto& slot=in->slots[index];
                    slot={h,price(plan,index),0.,row.pv,spec.dcChargeW>0.?row.captureW:0.,profile.celsius[h]};
                    in->loads.attach(slot);
                    auto* readings=in->readings.data()+60*index;
                    gd::attachReadings(sys,slot,readings,*minutes,ev,base,m+1,d,dayIndex);
                    in->expected[index]=usual.celsius[h];
                    in->sun[index]=float(usual.h[h].pv);
                    in->capture[index]=float(spec.dcChargeW>0.?usual.h[h].captureW:0.);
                    in->dayIndex[index]=short(dayIndex);
                    double wh=slot.load;
                    if(ev.cfg.enabled) for(int j=0;j<60;++j) wh+=readings[j].car;
                    result.gridOnlyEuro+=wh*.001*slot.price;
                }
                ev.midnight();
            }
        }
    }
    if(index!=8760 || dayIndex!=365) return result;
    in->forecastSun=true;
    forecast(*in,plan);
    const int count=unit.supported?strategyCount:1;
    if(spec.storageWh<=0.) idle={};
    for(int s=0;s<count;++s) run(sys,*in,Strategy(s),window,result.rows[s],36,idle);
    for(int s=count;s<strategyCount;++s) result.rows[s]=result.rows[0];
    for(auto& row:result.rows)
    {
        auto& e=row.energy;
        e.savedEuro=result.rows[0].energy.costEuro-e.costEuro;
        e.extraKWh=e.importKWh-result.rows[0].energy.importKWh;
        e.extraCycles=e.cycles-result.rows[0].energy.cycles;
    }
    result.valid=true;
    return result;
}
}
