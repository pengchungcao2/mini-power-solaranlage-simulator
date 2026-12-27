#pragma once

#include <algorithm>
#include <cmath>
#include <vector>
#include "SolarClimate.h"

// Native equivalent of src/energy.js. The annual account and post-game clock
// share the same 3-class DWD profiles. No network, static generation curve or
// measured product ranking is used at runtime.
namespace solar::energy
{
constexpr double degree=0.017453292519943295;
constexpr double annualDemandKWh=3200.;
constexpr double limitW=800.;
// Gameplay adjustment to generated energy only. Keep the nameplate, raw
// samples and inverter limits intact until all conversion and clipping is done.
constexpr double yieldFactor=.945;
constexpr int maxPanels=40;
constexpr int dailyWeight()
{
    int sum=0;
    for(int w:weather::load) sum+=w;
    return sum;
}
inline double homeW(int h) { return weather::load[h]*annualDemandKWh*1000./(365.*dailyWeight()); }

#include "SolarShadeField.inl"
struct ArraySpec
{
    int city=0, tilt=0, watts=0, count=0, azimuth[maxPanels]{};
    double acLimitW=limitW, storageWh=0.;
    // Older layouts and single-plane forecasts only specify the site tilt.
    // Keep that default when a particular panel has no override.
    int panelTilt[maxPanels]{};
    int strings=0;
    unsigned long long optimized=0;
    ShadowField shadows{};
    // The E2700 Pro, E5000 Pro and STREAM 5000 have four independent parallel
    // inputs. A legacy installation with individual heads keeps its wiring.
    int inputLimitW=0;
    double batteryLimitW=0.;
    // A PV-coupled battery can take surplus upstream of the AC inverter.
    // Both limits are zero for AC-only batteries and bare inverters.
    double dcInputW=0.,dcChargeW=0.;
    double excess(double powerW) const { return std::max(0.,std::min(powerW,dcInputW)-acLimitW); }
    unsigned char mppt[12]{};
    // The live comparison may replace the game's bundled 14% loss with
    // installation losses and the particular microinverter's EU rating.
    double conversion=.86;
    // Square root of AC round-trip efficiency. Loss is applied once on each
    // storage leg. Direct PV continues through the unmodified yield path.
    double batteryLeg=.95;
    void capInputs(double* power) const
    {
        if(!inputLimitW || count>12) return;
        double input[4]{};
        for(int i=0;i<count;++i) input[mppt[i]%4]+=power[i];
        for(int i=0;i<count;++i)
        {
            const double wattsOnInput=input[mppt[i]%4];
            if(wattsOnInput>inputLimitW) power[i]*=inputLimitW/wattsOnInput;
        }
    }
    int inclination(int i) const { return panelTilt[i] ? panelTilt[i] : tilt; }
    bool operator==(const ArraySpec& b) const
    {
        if(city!=b.city || tilt!=b.tilt || watts!=b.watts || count!=b.count ||
           acLimitW!=b.acLimitW || storageWh!=b.storageWh || strings!=b.strings ||
           optimized!=b.optimized || inputLimitW!=b.inputLimitW || conversion!=b.conversion || batteryLeg!=b.batteryLeg ||
           batteryLimitW!=b.batteryLimitW || dcInputW!=b.dcInputW || dcChargeW!=b.dcChargeW ||
           !(shadows==b.shadows)) return false;
        if(inputLimitW && !std::equal(mppt,mppt+12,b.mppt)) return false;
        for(int i=0;i<count;++i)
            if(azimuth[i]!=b.azimuth[i] || inclination(i)!=b.inclination(i)) return false;
        return true;
    }
};
struct Sky
{
    double decl, lat, offset;
    Sky(int city,int month)
    {
        const auto& site=weather::sites[city];
        const double g=360.*degree*(weather::mid_month[month]-1)/365.;
        decl=.006918-.399912*std::cos(g)+.070257*std::sin(g)-.006758*std::cos(2.*g)+
             .000907*std::sin(2.*g)-.002697*std::cos(3.*g)+.00148*std::sin(3.*g);
        const double correction=229.18*(.000075+.001868*std::cos(g)-.032077*std::sin(g)-
            .014615*std::cos(2.*g)-.040849*std::sin(2.*g));
        offset=(month>=3 && month<=9 ? 2. : 1.)-site.longitude/15.-correction/60.;
        lat=site.latitude*degree;
    }
    // Hours either side of solar noon during which a beam can be present.
    double directHalfDay() const
    {
        const double x=(directUp-std::sin(lat)*std::sin(decl))/(std::cos(lat)*std::cos(decl));
        return std::acos(std::clamp(x,-1.,1.))/(15.*degree);
    }
    Sun at(double clock) const
    {
        const double ha=(clock-offset-12.)*15.*degree;
        const double line=std::cos(decl)*std::cos(ha);
        return {std::sin(lat)*std::sin(decl)+std::cos(lat)*line,
                std::sin(lat)*line-std::cos(lat)*std::sin(decl), std::cos(decl)*std::sin(ha)};
    }
};
inline double available(double ghi,double dhi,double up,double incidence,double cTilt,double ambient,int wp,double cover=0.,double conversion=.86)
{
    if(ghi<=0.) return 0.;
    if(up<directUp) dhi=ghi;
    const double beam=std::max(0.,ghi-dhi);
    const double anisotropy=std::clamp(beam/(1361.*std::max(directUp,up)),0.,1.);
    const double rb=std::clamp(incidence/std::max(directUp,up),0.,8.);
    const double sky=(1.+cTilt)*.5;
    const auto power=[&](double g)
    {
        if(g<=0.) return 0.;
        const double t=ambient+g/(26.9+6.2*1.5)-25.;
        const double l=std::log(g/1000.);
        const double relative=1.-.006756*l-.016444*l*l-t*(.003015+.000045*l+.000043*l*l);
        return wp*g/1000.*std::max(0.,relative)*conversion;
    };
    // Area blend of lit and shaded glass, as in src/energy.js. Remove only
    // the direct beam, preserving circumsolar diffuse and ground reflection.
    const double light=.97*((beam+dhi*anisotropy)*rb+dhi*(1.-anisotropy)*sky+.2*ghi*(1.-sky));
    const double full=power(light);
    if(cover<=0. || beam*rb<=0.) return full;
    const double diffuse=power(light-.97*beam*rb);
    return full-std::min(1.,cover)*std::max(0.,full-diffuse);
}

struct Flow
{
    double pv=0., feed=0., grid=0., battery=0., stored=0.;
    // pv is the AC-only reference. Only captured, never the unused
    // portion of captureW, can be added to the generator's meter.
    double captureW=0.,captured=0.;
};
struct Hour : Flow
{
    double module[maxPanels]{};
    double capturePart[maxPanels]{};
};
struct Day
{
    Hour h[24]{};
    double acLimitW=limitW, storageWh=0., batteryLimitW=0.,dcChargeW=0.,batteryLeg=.95;
    double kWh() const
    {
        double sum=0.;
        for(auto& row:h) sum+=row.pv;
        return sum*.001;
    }
};
struct Raw
{
    double outputW[3][maxPanels][18]{};
};
// Select an existing DWD irradiance class before panel conversion and
// inverter clipping. Default forecasts keep the full monthly distribution.
enum class Irradiance { Typical, Sunny, Cloudy, Rain, Snow };
inline Day production(const ArraySpec& b,int m,Raw* raw=nullptr,Irradiance weatherDay=Irradiance::Typical)
{
    const Sky sky(b.city,m);
    const auto& met=weather::sites[b.city].months[m];
    const double q=double(met.days/4)/met.days, shares[]={q,1.-2.*q,q};
    double south[maxPanels]{},west[maxPanels]{},up[maxPanels]{};
    const bool shadows=b.shadows.active();
    bool samePlane[maxPanels]{};
    for(int j=0;j<b.count;++j)
    {
        // A wall and the roof above it can face the same compass direction.
        const int angle=b.inclination(j);
        samePlane[j]=j && b.azimuth[j]==b.azimuth[j-1] && angle==b.inclination(j-1);
        if(samePlane[j] && !shadows) continue;
        const double sTilt=std::sin(angle*degree);
        up[j]=std::cos(angle*degree);
        west[j]=std::sin(b.azimuth[j]*degree)*sTilt;
        south[j]=std::cos(b.azimuth[j]*degree)*sTilt;
    }
    Day out;
    out.acLimitW=b.acLimitW;
    out.storageWh=b.storageWh;
    out.batteryLimitW=b.batteryLimitW;
    out.batteryLeg=b.batteryLeg;
    out.dcChargeW=b.dcChargeW;
    for(int k=0;k<18;++k)
    {
        const double t=k+3.5;
        const auto sun=sky.at(t+sky.offset);
        const double ambient=met.mean+(met.maximum-met.mean)*std::cos((t-14.)*15.*degree);
        const double start=k+3.+sky.offset;
        const int first=int(start);
        const double overlap=start-first;
        double cover[maxPanels]{};
        if(shadows && sun.up>=directUp)
            for(int j=0;j<b.count;++j) cover[j]=b.shadows.cover(j,sun);
        for(int c=0;c<3;++c)
        {
            double watts[maxPanels]{},total=0.;
            for(int j=0;j<b.count;++j)
            {
                if(samePlane[j] && !shadows) watts[j]=watts[j-1];
                else
                {
                    const double hit=sun.up*up[j]+sun.south*south[j]+sun.west*west[j];
                    watts[j]=available(met.sun[c][0][k],met.sun[c][1][k],sun.up,hit,up[j],ambient,b.watts,cover[j],b.conversion);
                }
            }
            if(b.strings) seriesPower(watts,b.count,b.strings,b.optimized);
            b.capInputs(watts);
            for(int j=0;j<b.count;++j)
            {
                if(raw) raw->outputW[c][j][k]=watts[j];
                total+=watts[j];
            }
            if(total<=0.) continue;
            // Allocate any common inverter clipping proportionally within this
            // weather class and solar hour, before mixing day types and clock bins.
            // The archive has no separate precipitation series. Rain and
            // snow use the cloudy class; only actual panel cover affects it.
            const double weight=weatherDay==Irradiance::Typical?shares[c]:
                                weatherDay==Irradiance::Sunny?double(c==2):double(c==0);
            const double factor=weight*std::min(1.,b.acLimitW/total);
            const double extra=weight*b.excess(total)/total;
            for(int side=0;side<2;++side)
            {
                auto& row=out.h[first+side];
                const double w=factor*(side?overlap:1.-overlap);
                for(int j=0;j<b.count;++j) row.module[j]+=watts[j]*w;
                row.pv+=total*w;
                if(extra>0.)
                {
                    const double dc=extra*(side?overlap:1.-overlap);
                    for(int j=0;j<b.count;++j) row.capturePart[j]+=watts[j]*dc;
                    row.captureW+=total*dc;
                }
            }
        }
    }
    for(auto& row:out.h)
    {
        row.pv*=yieldFactor;
        row.captureW*=yieldFactor;
        if(row.captureW>0.) for(int j=0;j<b.count;++j) row.capturePart[j]*=yieldFactor;
        for(int j=0;j<b.count;++j) row.module[j]*=yieldFactor;
    }
    return out;
}

// Direct, then paired 10/80% reserve profiles for every capacity.
constexpr int profiles=11;
constexpr double capacities[]={0.,2688.,1920.,5024.,4020.};
template<int samples,class Row>
inline double dispatchRows(Row* rows,int q,double acLimitW,double storageWh,double batteryLimitW=0.,double dcChargeW=0.,double installedLeg=.95)
{
    // Columns 9 and 10 use the actual capacity, including commissioned extensions.
    const double leg=q>=9?installedLeg:.95;
    const double cap=q>=9?storageWh:capacities[(q+1)/2];
    const double floorWh=cap*(q%2?.1:.8);
    const double usable=cap-floorWh, limit=std::min(acLimitW,q>=9 && batteryLimitW>0.?batteryLimitW:cap*.5);
    const double chargeLimit=cap>0. && dcChargeW>0.?dcChargeW:limit;
    double request[24*samples]{},sum=0.;
    for(int t=0;t<24*samples;++t)
    {
        const double pv=rows[t].pv;
        const double net=pv-homeW(t/samples);
        const double surplus=std::max(0.,net)+rows[t].captureW;
        request[t]=(surplus>0.?std::min(surplus,chargeLimit)*leg:-std::min({-net,limit,std::max(0.,acLimitW-pv)})/leg)/samples;
        sum+=request[t];
    }
    double x=sum>0.?usable:0.;
    for(double delta:request) x=std::clamp(x+delta,0.,usable);
    double used=0.;
    for(int t=0;t<24*samples;++t)
    {
        auto& row=rows[t];
        const double before=x;
        x=std::clamp(x+request[t],0.,usable);
        const double delta=(x-before)*samples;
        row.battery=delta<0.?-delta*leg:-delta/leg;
        row.stored=x+floorWh;
        row.captured=std::min(row.captureW,std::max(0.,-row.battery));
        const double net=row.pv+row.captured+row.battery-homeW(t/samples);
        row.grid=std::max(0.,-net);
        row.feed=std::max(0.,net);
        used+=homeW(t/samples)-row.grid;
    }
    return used*.001/samples;
}
inline double dispatch(Day& day,int q) { return dispatchRows<1>(day.h,q,day.acLimitW,day.storageWh,day.batteryLimitW,day.dcChargeW,day.batteryLeg); }

struct Annual
{
    ArraySpec spec;
    double pvKWh[12]{}, usedKWh[profiles]{}, juneW[24]{}, total=0.;
    double capturedKWh[12][profiles]{},juneCaptureW[24]{};
    double generated(int q) const
    {
        double kWh=total;
        if(q>0 && q<profiles) for(const auto& row:capturedKWh) kWh+=row[q];
        return kWh;
    }
    void update(const ArraySpec& next)
    {
        if(spec==next) return;
        *this=Annual{};
        spec=next;
        for(int m=0;m<12;++m)
        {
            auto day=production(spec,m);
            pvKWh[m]=day.kWh()*weather::days[m];
            total+=pvKWh[m];
            if(m==5) for(int h=0;h<24;++h)
            {
                juneW[h]=day.h[h].pv;
                juneCaptureW[h]=day.h[h].captureW;
            }
            for(int q=0;q<profiles;++q)
            {
                usedKWh[q]+=dispatch(day,q)*weather::days[m];
                if(day.dcChargeW>0.) for(const auto& row:day.h)
                    capturedKWh[m][q]+=row.captured*.001*weather::days[m];
            }
        }
    }
};
}
