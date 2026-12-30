#pragma once

#include <algorithm>
#include <cmath>

namespace solar
{
// Generic vehicle. Capacity is usable kWh, consumption is battery kWh/100 km.
// The defaults are estimates, not measured specifications for a particular car.
// AC loss depends on the car, temperature and current. See the ADAC wallbox test:
// https://www.adac.de/rund-ums-fahrzeug/elektromobilitaet/laden/ladeverluste-elektroauto-studie/
enum class EVMode { Immediate, Solar, Reserve, Cheap };
struct EVConfig
{
    bool enabled=false;
    EVMode mode=EVMode::Reserve;
    double capacity=60., initial=50., target=80., km=40., consumption=18., eff=90.;
    int days=5, leave=450, back=1050, phases=1, limit=3680;
    int cheapFrom=1320, cheapTo=360;
    double cheapRate=.23;

    // 230 V per phase, 6 A minimum. Use fixed phases and ideal continuous
    // control above the threshold, without device-specific 1 A steps.
    // https://manuals.fronius.com/html/4204260400/index.html
    int minW() const { return phases*230*6; }
    int maxW() const { return std::min(limit,phases==1?3680:22000); }
    bool valid() const
    {
        const auto time=[](int m) { return m>=0 && m<1440; };
        return mode>=EVMode::Immediate && mode<=EVMode::Cheap &&
            capacity>=1. && capacity<=250. && initial>=0. && initial<=100. &&
            target>=0. && target<=100. && km>=0. && km<=1500. &&
            consumption>=1. && consumption<=100. && eff>=50. && eff<=100. &&
            days>=1 && days<=7 && (phases==1 || phases==3) && limit>=0 && limit<=22000 &&
            time(leave) && time(back) && time(cheapFrom) && time(cheapTo) &&
            cheapRate>=0. && cheapRate<=3.;
    }
};

struct ElectricVehicle
{
    struct Ledger
    {
        // kWh. stored = start + adjustment + charged - drive.
        // AC input = grid + solar = charged + loss. Missed kWh never enter load.
        double start=0., adjustment=0., input=0., solar=0., grid=0., loss=0., charged=0.;
        double drive=0., missed=0., targetMiss=0., cost=0., km=0.;
        int trips=0;
    };
    EVConfig cfg{};
    Ledger today{}, total{};
    bool home=true;
    double stored=0., watts=0., solarW=0., gridW=0.;
    double soc() const { return stored*100./cfg.capacity; }
    double targetKWh() const { return cfg.capacity*cfg.target*.01; }
    double tripKWh() const { return cfg.km*cfg.consumption*.01; }
    double rate(double normal) const { return cfg.mode==EVMode::Cheap?cfg.cheapRate:normal; }

    bool configure(const EVConfig& next)
    {
        if(!next.valid()) return false;
        if(!initialized && next.enabled)
        {
            initialized=true;
            today.start=total.start=stored=next.capacity*next.initial*.01;
        }
        else if(initialized)
        {
            // Toggling the charger must not refill the battery. Deliberate
            // edits of the initial state, or downsizing, are not metered energy.
            const double level=next.initial!=cfg.initial?next.capacity*next.initial*.01:
                std::min(stored,next.capacity);
            total.adjustment+=level-stored;
            today.adjustment+=level-stored;
            stored=level;
        }
        cfg=next;
        cfg.limit=cfg.maxW();
        return true;
    }
    // Start the reference year from the configured initial charge. Retain
    // the comparison's plug-in window, never its trips or live meter.
    bool startReplay(const ElectricVehicle& source)
    {
        ElectricVehicle fresh;
        if(!fresh.configure(source.cfg)) return false;
        fresh.plugFrom=source.plugFrom;
        fresh.plugTo=source.plugTo;
        *this=fresh;
        return true;
    }
    void midnight()
    {
        today=Ledger{};
        today.start=stored;
    }
    // Civil date, Monday = 0. Include leap days when a time jump spans years.
    static int weekday(int year,int month,int day)
    {
        constexpr int offset[]={0,3,2,5,0,3,5,1,4,6,2,4};
        const long long y=year-(month<3);
        return int((y+y/4-y/100+y/400+offset[month-1]+day+6)%7);
    }
    void sample(int year,int month,int day,int days,double hour,double surplus,bool outage)
    {
        watts=solarW=gridW=0.;
        nextBoundary=24.;
        home=true;
        if(!cfg.enabled) return;
        const int week=weekday(year,month,day);
        const double leave=cfg.leave/60., back=cfg.back/60.;
        const bool tripToday=week<cfg.days;
        // The entire round trip is debited once on departure. Enabling while
        // already away never backdates a trip. A return may be the next day.
        const bool away=leave<back ? tripToday && hour>=leave && hour<back :
            (tripToday && hour>=leave) || ((week+6)%7<cfg.days && hour<back);
        home=!away;
        if(tripToday && hour==leave && lastTrip!=days)
        {
            lastTrip=days;
            const double requested=tripKWh(), delivered=std::min(stored,requested);
            const double deficit=std::max(0.,targetKWh()-stored);
            stored-=delivered;
            for(auto* ledger:{&today,&total})
            {
                ++ledger->trips;
                ledger->drive+=delivered;
                ledger->missed+=requested-delivered;
                ledger->targetMiss+=deficit;
                ledger->km+=delivered*100./cfg.consumption;
            }
        }
        auto split=[&](double at)
        {
            if(at>hour && at<nextBoundary) nextBoundary=at;
        };
        split(leave);
        split(back);
        const double room=targetKWh()-stored;
        const double cap=cfg.maxW();
        if(!home || outage || room<=1.e-10 || cap<cfg.minW()) return;
        // A comparison can restrict plug-in hours without moving a trip
        // or turning a discounted tariff into an all-day rate.
        const double fromHour=plugFrom/60.,toHour=plugTo/60.;
        if(plugFrom!=plugTo)
        {
            split(fromHour);
            split(toHour);
            if(!(fromHour<toHour ? hour>=fromHour && hour<toHour : hour>=fromHour || hour<toHour)) return;
        }
        if(cfg.mode==EVMode::Cheap)
        {
            const double from=cfg.cheapFrom/60., to=cfg.cheapTo/60.;
            split(from);
            split(to);
            if(!(from<to?hour>=from && hour<to:hour>=from || hour<to)) return;
        }

        const double pv=surplus>=cfg.minW()?std::min(surplus,cap):0.;
        const double acWh=room*1000./(cfg.eff*.01);
        watts=cap;
        if(cfg.mode==EVMode::Solar) watts=pv;
        if(cfg.mode==EVMode::Reserve)
        {
            // Wait for surplus whenever the remaining target can still be
            // reached at full power. Recompute at every household change.
            int ahead=0;
            while((week+ahead)%7>=cfg.days || (ahead==0 && hour>=leave)) ++ahead;
            const double deadline=ahead*24.+leave;
            double left=deadline-hour;
            if(plugFrom!=plugTo)
            {
                // Reserve mode may wait for surplus only if enough eligible
                // charging time remains before the next departure.
                left=0.;
                for(int offset=0;offset<=ahead;++offset)
                {
                    const double dayStart=offset*24.;
                    const auto overlap=[&](double a,double b){
                        return std::max(0.,std::min(deadline,dayStart+b)-std::max(hour,dayStart+a));
                    };
                    left+=fromHour<toHour ? overlap(fromHour,toHour) :
                        overlap(0.,toHour)+overlap(fromHour,24.);
                }
            }
            const double slack=left-acWh/cap;
            if(slack>1.e-9 && pv<cap)
            {
                watts=pv;
                split(hour+slack/(1.-pv/cap));
            }
        }
        solarW=std::min(surplus,watts);
        gridW=watts-solarW;
        if(watts>0.) split(hour+acWh/watts);
    }
    double boundary() const { return nextBoundary; }
    void book(double hours,double normal)
    {
        if(watts<=0. || hours<=0.) return;
        const double input=watts*hours*.001;
        const double gain=std::min(input*(cfg.eff*.01),std::max(0.,targetKWh()-stored));
        stored+=gain;
        for(auto* ledger:{&today,&total})
        {
            ledger->input+=input;
            ledger->solar+=solarW*hours*.001;
            ledger->grid+=gridW*hours*.001;
            ledger->charged+=gain;
            ledger->loss+=input-gain;
            ledger->cost+=gridW*hours*.001*rate(normal);
        }
    }
private:
    friend struct ArchiveAccess;
    friend struct TestBench;
    // Trial-only daily window. Equal endpoints leave ordinary play unchanged.
    int plugFrom=0,plugTo=0;
    bool initialized=false;
    int lastTrip=-1;
    double nextBoundary=24.;
};
}
