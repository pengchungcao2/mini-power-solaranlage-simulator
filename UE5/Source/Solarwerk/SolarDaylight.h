#pragma once

#include <vector>
#include "SolarEnergy.h"

namespace solar::energy
{
// Continuous representative day corresponding to dayModel() in src/energy.js.
// A minute-scale mesh follows the local geometric horizon rather than civil
// clock bins, so both endpoints are exactly zero in all twelve months.
struct Daylight
{
    using Curve=std::vector<double>;
    double dawn=0., spacing=1.;
    int steps=0;
    Curve ac,dc;
    std::vector<Curve> panels;

    void build(const ArraySpec& b,int month,const Raw& raw)
    {
        const Sky sky(b.city,month,raw.day);
        const double halfDay=sky.halfDay();
        const double rise=std::max(12.-halfDay,-sky.offset);
        const double set=std::min(12.+halfDay,24.-sky.offset);
        dawn=rise+sky.offset;
        steps=std::max(1,int(std::ceil((set-rise)*60.)));
        spacing=halfDay>0.?(set-rise)/steps:1.;
        const int n=weather::sites[b.city].months[month].days;
        const double q=double(n/4)/n, shares[]={raw.day?1.:q,1.-2.*q,q};
        ac.assign(steps+1,0.);
        dc.assign(steps+1,0.);
        panels.resize(b.count);
        for(auto& panel:panels) panel.assign(steps+1,0.);
        Curve slice(steps+1), combined(steps+1), clear;
        Raw reference;
        if(b.shadows.active())
        {
            auto open=b;
            open.shadows={};
            production(open,month,&reference,Irradiance::Typical,raw.day);
            clear.resize(steps+1);
        }
        // The minute display interpolates between the neighbouring nodes.
        // Include both ends of each segment crossing the diffuse-only edge.
        const int edge=std::min(steps/2,int((halfDay-sky.directHalfDay())/spacing)+1);
        auto interpolate=[&](const Raw& source,int c,int j,Curve& values)
        {
            panelCurve(source.outputW[c][j],rise,set,steps,spacing,values.data(),source.unoptimized,j);
        };
        for(int c=0;c<(raw.day?1:3);++c)
        {
            std::fill(combined.begin(),combined.end(),0.);
            for(int j=0;j<b.count;++j)
            {
                const auto& row=raw.outputW[c][j];
                interpolate(raw,c,j,slice);
                if(!clear.empty() && !std::equal(row,row+18,reference.outputW[c][j]))
                {
                    interpolate(reference,c,j,clear);
                    // Restore the unobstructed curve outside the beam window.
                    // Conserve the DWD sample's Wh by retaining the loss on
                    // the adjacent sunlit hour, extending it only if required.
                    for(int step:{1,-1})
                    {
                        const int first=step>0?0:steps;
                        double correction=0.,power=0.;
                        for(int k=1;k<=edge;++k)
                        {
                            const int i=first+k*step;
                            correction+=clear[i]-slice[i];
                            slice[i]=clear[i];
                        }
                        int end=edge;
                        while(end<steps/2 && (end-edge<60 || power<correction))
                            power+=slice[first+(++end)*step];
                        if(power>0.)
                        {
                            const double ratio=std::max(0.,1.-correction/power);
                            for(int k=edge+1;k<=end;++k) slice[first+k*step]*=ratio;
                        }
                    }
                }
                for(int i=1;i<steps;++i)
                {
                    const double watts=slice[i];
                    panels[j][i]+=shares[c]*watts;
                    combined[i]+=watts;
                }
            }
            for(int i=1;i<steps;++i)
            {
                ac[i]+=shares[c]*std::min(b.acLimitW,combined[i]);
                dc[i]+=shares[c]*b.excess(combined[i]);
            }
        }
        // The energy-preserving interpolation can slightly overshoot a
        // flat input plateau. Keep each MPPT under its own limit.
        if(b.inputLimitW) for(int i=1;i<steps;++i)
        {
            double watts[maxPanels]{},sum=0.;
            for(int j=0;j<b.count;++j) watts[j]=panels[j][i];
            b.capInputs(watts);
            for(int j=0;j<b.count;++j) { panels[j][i]=watts[j]; sum+=watts[j]; }
            ac[i]=std::min(ac[i],sum);
            dc[i]=std::min(dc[i],sum-ac[i]);
        }
        // Interpolation starts from unscaled Raw samples, not the hourly
        // production rows. Finish both curves after their respective caps.
        for(auto& watts:ac) watts*=yieldFactor;
        for(auto& watts:dc) watts*=yieldFactor;
        for(auto& panel:panels) for(auto& watts:panel) watts*=yieldFactor;
    }

    double position(double hour) const { return std::clamp((hour-dawn)/spacing,0.,double(steps)); }
    double at(const Curve& curve,double hour) const
    {
        const double x=position(hour);
        const int i=std::min(steps-1,int(x));
        return curve[i]+(curve[i+1]-curve[i])*(x-i);
    }
    // Analytic trapezoids over the displayed curve, including fractional
    // endpoints. Only evaluated when the interval, layout or month changes.
    double wattHours(const Curve& curve,double start,double duration) const
    {
        auto area=[&](double first,double last)
        {
            const double a=position(first), z=position(last);
            double result=0.;
            for(int k=int(a);k<steps && k<z;++k)
            {
                const double lo=std::max(0.,a-k),hi=std::min(1.,z-k);
                result+=(hi-lo)*(curve[k]+(hi+lo)*.5*(curve[k+1]-curve[k]));
            }
            return result*spacing;
        };
        const double end=start+duration;
        return end<=24.?area(start,end):area(start,24.)+area(0.,end-24.);
    }
};
}
