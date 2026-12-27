#pragma once

#include "SolarLayout.h"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace solar
{
// The training rig determines the location, panel geometry and climate.
// Use the field inverter's AC rating per panel in place of the domestic
// 800 W limit. production() already applies the gameplay yield factor.
inline double parkPotential(const Build& b,int month)
{
    if(!b.park() || month<0 || month>=12 || b.count<1 || b.count>energy::maxPanels ||
       b.city<0 || b.city>=weather::cityCount) return 0.;
    auto reference=b.spec();
    reference.acLimitW=500.*reference.count; // 300 kW / 600 modules
    reference.storageWh=reference.batteryLimitW=0.;
    reference.inputLimitW=reference.strings=0;
    reference.optimized=0;
    const energy::MonthShape shape(reference,month);
    double monthly=0.;
    for(int d=1;d<=weather::days[month];++d)
        monthly+=energy::production(reference,month,nullptr,energy::Irradiance::Typical,d,&shape).kWh();
    return monthly*(4./reference.count);
}

struct Farm
{
    // Numerical guard only. Storage, settlement and forecasts are O(1)
    // in the number of fields and do not allocate a row per installation.
    static constexpr int maxGroups=1000000000;
    static constexpr int panelsPerGroup=600;
    static constexpr double leg=.95, offPeak=.08, peak=.23;

    int month=0, groups=1, cabinets=1, containers=0, years=0;
    double budget=1800000., health=1., sold=0., generated=0., stored=0.;
    double revenue=0., spent=0.;
    double lastSold=0., lastPV=0., lastRevenue=0., lastDischarge=0., lastLoss=0.;

    double capacity() const { return 215.*cabinets+2032.*containers; } // kWh
    double power() const { return 108.*cabinets+1000.*containers; } // kW
    double grid() const { return 150.*groups; } // shared export limit in kW
    double rated(int watts) const { return .6*watts*groups; } // kWp

    static bool validBatch(int n) { return n==1 || n==10 || n==100 || n==1000; }

    // All prices and proceeds are fictional game points.
    double cost(int option,int batch=1) const
    {
        if(!validBatch(batch)) return 0.;
        switch(option)
        {
            case 2: return 150000.*batch;
            case 3: return 250.*groups+40.*cabinets+160.*containers;
            case 4: return 50000.*batch;
            case 5: return 350000.*batch;
            default: return 0.;
        }
    }

    bool valid() const
    {
        if(month<0 || month>12 || years<0 || groups<1 || groups>maxGroups ||
           cabinets<0 || cabinets>maxGroups || containers<0 || containers>maxGroups ||
           !(health>=.55 && health<=1.) || stored>capacity()) return false;
        for(double value:{budget,sold,generated,stored,revenue,spent,lastSold,lastPV,
                          lastRevenue,lastDischarge,lastLoss})
            if(!(value>=0.) || !std::isfinite(value)) return false;
        return true;
    }

    bool can(int option,int batch=1) const
    {
        if(!valid() || month==12 || !validBatch(batch) || budget<cost(option,batch)) return false;
        switch(option)
        {
            case 1: return true;
            case 2: return groups<=maxGroups-batch;
            case 3: return health<1.;
            case 4: return cabinets<=maxGroups-batch;
            case 5: return containers<=maxGroups-batch;
            default: return false;
        }
    }

    bool operate(int option,double potential,int watts=500,int batch=1)
    {
        if(!can(option,batch)) return false;
        Farm next=*this;
        if(option==1)
        {
            if(watts<=0 || !(potential>=0.) || !std::isfinite(potential*150.)) return false;
            next.settle(potential,watts);
        }
        else
        {
            const double price=cost(option,batch);
            next.budget-=price;
            next.spent+=price;
            if(next.budget>=budget || next.spent<=spent) return false;
            if(option==2) next.groups+=batch;
            if(option==3) next.health=1.;
            if(option==4) next.cabinets+=batch;
            if(option==5) next.containers+=batch;
        }
        if(!next.valid()) return false;
        *this=next;
        return true;
    }

private:
    // The DWD monthly input is already weather-weighted. Redistribute it
    // over a normalized day and representative clear, mixed and cloudy
    // days for converter limits and peak sales. A full cycle averages 1.
    void settle(double potential,int watts)
    {
        constexpr int daylight[]={8,10,12,14,16,16,16,14,12,10,8,8};
        constexpr double variation[]={1.45,.95,.60};
        constexpr double pi=3.14159265358979323846;
        const int days=weather::days[month], hours=daylight[month], sunrise=12-hours/2;
        double weight[24]{},sum=0.;
        for(int j=0;j<hours;++j)
        {
            weight[sunrise+j]=std::sin(pi*(j+.5)/hours);
            sum+=weight[sunrise+j];
        }
        for(double& w:weight) w/=sum;
        const double perDay=potential*150./days*health;
        const double limit=std::min(300.,.6*watts);
        const double cap=capacity(), pcs=power(), connection=grid();
        lastPV=lastSold=lastRevenue=lastDischarge=lastLoss=0.;
        for(int d=0;d<days;++d)
        {
            const double input=perDay*(d<days-days%3?variation[d%3]:1.);
            double pv[24]{}, charged[24]{};
            for(int h=0;h<24;++h)
                pv[h]=std::min(limit,input*weight[h])*groups;

            // Reserve room first for surplus that would be curtailed. The
            // remaining headroom may shift cheaper power to the evening.
            // No discharge occurs before these charging slots have ended.
            for(int pass=0;pass<2;++pass)
                for(int h=0;h<19;++h)
                {
                    const double available=pass==0?std::max(0.,pv[h]-connection):pv[h]-charged[h];
                    const double in=std::min({available,pcs-charged[h],(cap-stored)/leg});
                    charged[h]+=in;
                    stored=std::clamp(stored+in*leg,0.,cap);
                }
            for(int h=0;h<24;++h)
            {
                const bool evening=h>=19 && h<23;
                const double direct=std::min(connection,pv[h]-charged[h]);
                const double out=evening?std::min({stored*leg,pcs,connection-direct}):0.;
                stored=std::clamp(stored-out/leg,0.,cap);
                lastPV+=pv[h];
                lastSold+=direct+out;
                lastRevenue+=(direct+out)*(evening?peak:offPeak);
                lastDischarge+=out;
                lastLoss+=std::max(0.,pv[h]-charged[h]-direct);
            }
        }
        generated+=lastPV;
        sold+=lastSold;
        budget+=lastRevenue;
        revenue+=lastRevenue;
        health=std::max(.55,health-.01);
        ++month;
    }
};
}
