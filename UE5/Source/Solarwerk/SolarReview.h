#pragma once

#include "SolarLayout.h"
#include "SolarDaylight.h"

namespace solar
{
// A review is read-only with respect to construction, career credit and the
// park account. The selected interval may cross midnight. Equal ends mean 24 h.
struct Review
{
    static constexpr int quarterCount=96;
    static constexpr double secondsPerHour[]={28.,7.,2.,.5,1./3.,.1,1./30.};
    static constexpr int rateCount=int(sizeof(secondsPerHour)/sizeof(secondsPerHour[0]));
    static constexpr int nameplate[4]={500,480,450,250};
    int month=5, start=0, end=0, rate=1;
    double hour=11.;
    bool running=true, compare=false;
    int model=0, curveMonth=-1, curvePolicy=-1;
    energy::Annual estimate[panelCount]{};
    // Keep the 24 x 40 per-product samples off the Game stack. Minutely
    // metering needs aggregate flow only, not a second per-module history.
    std::vector<energy::Day> days;
    energy::Daylight curves[panelCount]{};
    double windowWh[panelCount]{}, now[panelCount]{};
    double module[energy::maxPanels]{}, moduleWh[energy::maxPanels]{}, limited=0.,captured=0.;
    struct Today
    {
        double ac=0., used=0., feed=0., stored=0., battery=0., captured=0., captureW=0.;
    };
    std::vector<Today> ledger;
    const Today& today() const { return ledger[std::clamp(int(hour*60.),0,1440)]; }
    // Match the visible AC curve. Scrubbing or playing a second loop reads
    // the same completed minutes and cannot change the annual settlement.
    void buildLedger(int q)
    {
        const auto& curve=curves[model];
        std::vector<energy::Flow> minutes(1440);
        for(int i=0;i<1440;++i)
        {
            minutes[i].pv=curve.wattHours(curve.ac,i/60.,1./60.)*60.;
            minutes[i].captureW=curve.wattHours(curve.dc,i/60.,1./60.)*60.;
        }
        const auto& spec=estimate[model].spec;
        energy::dispatchRows<60>(minutes.data(),q,spec.busLimitW(),spec.storageWh,spec.batteryLimitW,spec.dcChargeW,spec.batteryLeg,spec.acChargeW,spec.storage,days[model].celsius);
        ledger.assign(1441,Today{});
        ledger[0].stored=minutes.back().stored;
        for(int i=0;i<1440;++i)
        {
            const auto& m=minutes[i];
            const auto& prior=ledger[i];
            ledger[i].battery=m.battery;
            ledger[i].captureW=m.captured;
            auto& out=ledger[i+1];
            out.ac=prior.ac+m.pv/60000.;
            out.captured=prior.captured+m.captured/60000.;
            out.used=prior.used+std::max(0.,energy::homeW(i/60)-m.grid)/60000.;
            out.feed=prior.feed+m.feed/60000.;
            out.stored=m.stored;
        }
    }
    int measuredStart=-1, measuredEnd=-1;

    double length() const { return (end>start?end-start:end-start+quarterCount)*.25; }
    double position() const { return std::fmod(hour+24.-start*.25,24.); }
    int quarter() const { return int(std::floor(hour*4.+.5))%quarterCount; }
    void scrub(int delta)
    {
        hour=((quarter()+delta+quarterCount)%quarterCount)*.25;
        running=false;
    }
    void mark(bool first)
    {
        if(first) { start=quarter(); running=false; }
        else { end=quarter(); hour=start*.25; running=true; }
    }
    void play()
    {
        running=!running;
        if(running && position()>=length()) hour=start*.25;
    }
    void advance(double dt)
    {
        if(!running) return;
        const double perHour=secondsPerHour[std::clamp(rate,0,rateCount-1)];
        const double progress=std::fmod(position()+dt/perHour,length());
        hour=std::fmod(start*.25+progress,24.);
    }
    void prepare(const Build& b,Policy policy)
    {
        auto setup=b.spec();
        if(model!=b.panel) { model=b.panel; measuredStart=curvePolicy=-1; }
        const int q=b.column(policy);
        if(curveMonth!=month || !(estimate[model].spec==setup))
        {
            // Module electrical and rear-side properties vary across columns.
            // Share the shadow rays for this layout, not the electrical output.
            std::vector<energy::MonthShape> shapes;
            if(setup.shadows.active() && !(estimate[model].spec==setup))
            {
                shapes.reserve(12);
                for(int m=0;m<12;++m) shapes.emplace_back(setup,m,false);
            }
            days.resize(panelCount);
            for(int i=0;i<panelCount;++i)
            {
                setup.watts=nameplate[i];
                setup.module=i;
                if(setup.tracked()) setup.inputs.moduleIndex=i;
                estimate[i].update(setup,shapes);
                energy::Raw raw;
                days[i]=energy::production(setup,month,&raw,energy::Irradiance::Typical,0,
                                          shapes.empty()?nullptr:&shapes[month]);
                curves[i].build(setup,month,raw);
            }
            curveMonth=month;
            curvePolicy=-1;
            measuredStart=-1;
        }
        if(curvePolicy!=q)
        {
            buildLedger(q);
            curvePolicy=q;
        }
        if(measuredStart!=start || measuredEnd!=end)
        {
            for(int i=0;i<panelCount;++i)
                windowWh[i]=curves[i].wattHours(curves[i].ac,start*.25,length());
            for(int i=0;i<b.count;++i)
                moduleWh[i]=curves[model].wattHours(curves[model].panels[i],start*.25,length());
            std::fill(moduleWh+b.count,moduleWh+energy::maxPanels,0.);
            measuredStart=start;
            measuredEnd=end;
        }
    }
    energy::Sun sun() const { return energy::Sky(estimate[model].spec.city,month,0,estimate[model].spec.localWeather).at(hour); }
    // Keep metering on the same local-minute ledger as the day totals.
    template<class MeterType>
    void display(const Build& b,MeterType& meter)
    {
        prepare(b,meter.policy);
        const bool night=sun().up<=0.;
        double beforeLimit=0.;
        const double ceiling=b.acLimitW();
        for(int i=0;i<panelCount;++i)
            now[i]=night?0.:std::min(ceiling,curves[i].at(curves[i].ac,hour));
        for(int i=0;i<b.count;++i)
        {
            module[i]=night?0.:curves[model].at(curves[model].panels[i],hour);
            beforeLimit+=module[i];
        }
        std::fill(module+b.count,module+energy::maxPanels,0.);
        now[model]=std::min(beforeLimit,now[model]);
        limited=beforeLimit-now[model];
        meter.hour=hour;
        meter.total=windowWh[model];
        meter.load=energy::homeW(std::clamp(int(hour),0,23));
        meter.stored=today().stored;
        const double net=now[model]-meter.load;
        const double battery=today().battery;
        const auto& curve=curves[model];
        // The minute's average charge can include AC surplus. Only the DC
        // actually captured before the pack filled belongs on this meter.
        const double extra=std::min({limited,curve.at(curve.dc,hour),today().captureW});
        meter.charge=std::max(0.,std::min(-battery,std::max(0.,net)+extra));
        captured=std::min(extra,meter.charge);
        limited-=captured;
        meter.discharge=std::max(0.,std::min({battery,-net,ceiling-now[model]}));
        meter.pv=now[model]-std::max(0.,meter.charge-captured);
        meter.gridIn=std::max(0.,meter.load-meter.pv-meter.discharge);
        meter.gridOut=std::max(0.,meter.pv+meter.discharge-meter.load);
    }
};
}
