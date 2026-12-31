#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <span>
#include <vector>
#include "SolarClimate.h"
#include "SolarLocalClimate.h"
#include "SolarCalendar.h"
#include "SolarDaySpread.h"
#include "SolarStorageCycle.h"
#include "SolarPVPlan.h"
#include "SolarShadeString.h"

// Native equivalent of src/energy.js. The annual household account and live
// clock use the same local daily records. Manual trials and representative
// monthly charts retain the three irradiance classes.
namespace solar::energy
{
constexpr double degree=0.017453292519943295;
constexpr double annualDemandKWh=3200.;
constexpr double limitW=800.;
// Apply the site yield adjustment to available power before the AC/DC split.
// Raw samples stay unadjusted. Hardware ratings are not subject to this loss.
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
#include "SolarRearIrradiance.inl"
struct ArraySpec
{
    int city=0, tilt=0, watts=0, count=0, azimuth[maxPanels]{};
    double acLimitW=limitW, storageWh=0.;
    // Older layouts and single-plane forecasts only specify the site tilt.
    // Keep that default when a particular panel has no override.
    int panelTilt[maxPanels]{};
    int strings=0;
    unsigned long long optimized=0;
    // What each fitted optimizer takes from its own module while it delivers, W.
    double optimizerW=0.;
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
    // Legacy leg for unmapped systems and independent comparison columns.
    double batteryLeg=.95;
    // A separate AC charger cannot recover DC clipping. Its signed bus
    // limit may exceed the original PV inverter's unchanged production cap.
    double acChargeW=0.;
    // A pass-through grid port can carry power from the microinverter
    // and the battery together. Its rating is neither converter's rating.
    double gridPortW=0.;
    double busLimitW() const { return gridPortW>0.?gridPortW:acChargeW>0.?batteryLimitW:acLimitW; }
    // Optional one-based cable order. The MAX routes by actual serial slot,
    // which can differ from the physical panel index after cable planning.
    unsigned char seriesSlot[maxPanels]{};
    // An independently rated emergency outlet. Zero keeps the legacy
    // household model. Neither the annual profile nor AC dispatch uses it.
    double backupLimitW=0.;
    storagecycle::Profile storage{};
    pvplan::Plan inputs{};
    bool applyLimits=true;
    // Cell groups, bypass diodes and the tracker of each input instead of the
    // area blend. module is the row of pvdata::modules, -1 for a generic one.
    // peakScan: the tracker sweeps the whole curve from time to time.
    bool cellStrings=false,peakScan=true;
    int module=-1;
    // Independent PV circuit and AC-side appliance, all behind one meter.
    // The original array keeps its own inputs, battery and AC limit.
    std::shared_ptr<const ArraySpec> balcony{};
    struct ACBranch
    {
        double wh=0.,inW=0.,outW=0.,leg=0.;
        storagecycle::Profile profile{};
        bool existing=false; // the original AC store already counts in storageWh
        bool operator==(const ACBranch&) const = default;
    } acBranch{};
    weather::LocalClimate localWeather{};
    RearView rear[maxPanels]{};
    bool auxiliary() const { return balcony || acBranch.wh>0.; }
    double totalWh() const
    {
        return storageWh+(balcony?balcony->storageWh:0.)+(acBranch.existing?0.:acBranch.wh);
    }
    bool tracked() const { return inputs.groups && inputs.count==count; }
    bool perInput() const { return applyLimits && (tracked() || inputLimitW); }
    void applyStrings(double* power) const { applyStrings(power,optimized); }
    void applyStrings(double* power,unsigned long long mask) const
    {
        if(!strings || count>maxPanels) return;
        // Unequal, single-string MPPTs from a trial follow their actual
        // channel map. The original cable slots belong to another inverter.
        if(!seriesSlot[0] && tracked() && strings==inputs.groups)
        {
            for(int g=0;g<strings;++g)
            {
                double branch[maxPanels]{};
                unsigned long long local=0;
                int n=0;
                for(int i=0;i<count;++i) if(inputs.channel[i]==g)
                {
                    if(mask&(1ULL<<i)) local|=1ULL<<n;
                    branch[n++]=power[i];
                }
                seriesPower(branch,n,1,local);
                n=0;
                for(int i=0;i<count;++i) if(inputs.channel[i]==g) power[i]=branch[n++];
            }
            return;
        }
        if(!seriesSlot[0]) { seriesPower(power,count,strings,mask); return; }
        double ordered[maxPanels]{};
        unsigned long long orderedMask=0;
        for(int i=0;i<count;++i)
        {
            if(seriesSlot[i]<1 || seriesSlot[i]>count) return;
            ordered[seriesSlot[i]-1]=power[i];
            if(mask&(1ULL<<i)) orderedMask|=1ULL<<(seriesSlot[i]-1);
        }
        seriesPower(ordered,count,strings,orderedMask);
        for(int i=0;i<count;++i) power[i]=ordered[seriesSlot[i]-1];
    }
    void capInputs(double* power) const
    {
        if(!applyLimits) return;
        if(tracked())
        {
            inputs.apply(power,count,conversion);
            return;
        }
        if(!inputLimitW || count>12) return;
        // SunEnergyXT 500/Pro: hypothetical aggregate clipping for the
        // four-input comparison. This is not a per-connector rating.
        if(inputLimitW==625 && count>=4 && count<=8)
        {
            double sum=0.;
            for(int i=0;i<count;++i) sum+=power[i];
            const double ceiling=4.*inputLimitW;
            if(sum>ceiling) for(int i=0;i<count;++i) power[i]*=ceiling/sum;
            return;
        }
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
        if(localWeather!=b.localWeather || acBranch!=b.acBranch || bool(balcony)!=bool(b.balcony) ||
           (balcony && !(*balcony==*b.balcony))) return false;
        if(inputs!=b.inputs || applyLimits!=b.applyLimits || city!=b.city || tilt!=b.tilt || watts!=b.watts || count!=b.count ||
           acLimitW!=b.acLimitW || storageWh!=b.storageWh || strings!=b.strings ||
           cellStrings!=b.cellStrings || peakScan!=b.peakScan || module!=b.module ||
           storage!=b.storage || optimized!=b.optimized || optimizerW!=b.optimizerW || inputLimitW!=b.inputLimitW || conversion!=b.conversion || batteryLeg!=b.batteryLeg ||
           batteryLimitW!=b.batteryLimitW || dcInputW!=b.dcInputW || dcChargeW!=b.dcChargeW || acChargeW!=b.acChargeW || gridPortW!=b.gridPortW ||
           backupLimitW!=b.backupLimitW || !(shadows==b.shadows)) return false;
        if(inputLimitW && !std::equal(mppt,mppt+12,b.mppt)) return false;
        for(int i=0;i<count;++i)
            if(azimuth[i]!=b.azimuth[i] || inclination(i)!=b.inclination(i) || seriesSlot[i]!=b.seriesSlot[i] ||
               rear[i]!=b.rear[i]) return false;
        return true;
    }
};
constexpr int calendarIndex(int month,int day)
{
    constexpr int start[]={0,31,59,90,120,151,181,212,243,273,304,334};
    return start[month]+std::clamp(day,1,weather::days[month])-1;
}
struct Sky
{
    double decl, lat, offset;
    // Zero retains the reference station and typical month for the old
    // charts. Negative dates use city-centre mid-month shading geometry.
    Sky(int city,int month,int day=0,const weather::LocalClimate& local={})
    {
        const auto& site=weather::sites[city];
        const double g=360.*degree*(day>0?calendarIndex(month,day):weather::mid_month[month]-1)/365.;
        decl=.006918-.399912*std::cos(g)+.070257*std::sin(g)-.006758*std::cos(2.*g)+
             .000907*std::sin(2.*g)-.002697*std::cos(3.*g)+.00148*std::sin(3.*g);
        const double correction=229.18*(.000075+.001868*std::cos(g)-.032077*std::sin(g)-
            .014615*std::cos(2.*g)-.040849*std::sin(2.*g));
        const bool pinpoint=local.active(city);
        const double utc=pinpoint?1.:weather::utc[city];
        offset=utc+double((pinpoint || weather::summer[city]) && month>=3 && month<=9)-
               (pinpoint?local.longitude:day?weather::longitudes[city]:site.longitude)/15.-correction/60.;
        lat=(pinpoint?local.latitude:day?weather::latitudes[city]:site.latitude)*degree;
    }
    double halfDay() const
    {
        return std::acos(std::clamp(-std::tan(lat)*std::tan(decl),-1.,1.))/(15.*degree);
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
inline double available(double ghi,double dhi,double up,double incidence,double cTilt,double ambient,int wp,double cover=0.,double conversion=.86,
                        stringcheck::Module panel={},double* cell=nullptr,RearView rear={},double rearRatio=0.)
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
        // A measured power coefficient replaces the generic temperature term.
        // Keep the low-light response and the pre-existing conversion exactly once.
        if(panel.pmax==wp && panel.pmaxPerK!=0.)
        {
            const double temp=panel.noct>0.?stringcheck::cellTemperature(ambient,g,panel.noct):25.+t;
            if(cell && panel.noct>0.) *cell=temp;
            const double atSTC=stringcheck::modulePower(panel,g,temp);
            return std::max(0.,atSTC-wp*g/1000.*(.006756*l+.016444*l*l))*conversion;
        }
        const double relative=1.-.006756*l-.016444*l*l-t*(.003015+.000045*l+.000043*l*l);
        return wp*g/1000.*std::max(0.,relative)*conversion;
    };
    // Area blend of lit and shaded glass, as in src/energy.js. Remove only
    // the direct beam, preserving circumsolar diffuse and ground reflection.
    const auto back=rearRatio>0.?rear.receive(ghi,dhi,up,incidence,cTilt,anisotropy):RearView::Flux{};
    const double direct=beam*rb+rearRatio*back.direct;
    const double light=.97*(direct+dhi*(anisotropy*rb+(1.-anisotropy)*sky)+.2*ghi*(1.-sky)+rearRatio*back.diffuse);
    const double full=power(light);
    if(cover<=0. || direct<=0.) return full;
    cell=nullptr; // temperature of the illuminated module, not the diffuse-only remainder
    const double diffuse=power(light-.97*direct);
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
    storagecycle::Profile storage{};
    double celsius[24]{};
    double acLimitW=limitW, storageWh=0., batteryLimitW=0.,dcChargeW=0.,batteryLeg=.95,acChargeW=0.;
    double gridPortW=0.;
    double busLimitW() const { return gridPortW>0.?gridPortW:acChargeW>0.?batteryLimitW:acLimitW; }
    double kWh() const
    {
        double sum=0.;
        for(auto& row:h) sum+=row.pv;
        return sum*.001;
    }
};
using SampleRow=std::array<double,18>;
struct Raw
{
    double outputW[3][maxPanels][18]{};
    int day=0;
    std::vector<SampleRow> unoptimized;
};
// Manual trials select a monthly irradiance class before panel conversion.
// Automatic operation uses the daily normal for each civil date.
enum class Irradiance { Typical, Sunny, Cloudy, Rain, Snow };
// The 2021–2025 NASA POWER daily normals repeat by civil month and day. Leap day uses
// the last February entry, never March 1. Month indices here are zero based.
// With weather::spread enabled the same months carry the day-to-day spread
// of single years; monthly irradiation is the same in both.
inline const auto& record(int city,int month,int day)
{
    const int site=std::clamp(city,0,weather::cityCount-1);
    if(weather::spread::enabled()) return weather::spread::year(site).day[calendarIndex(month,day)];
    return weather::daily[site][calendarIndex(month,day)];
}
inline Irradiance visualWeather(int city,int month,int day)
{
    // Daily precipitation has no start time or phase. Use mean temperature
    // for the visual effect only. Do not book a second irradiance loss.
    const auto& current=record(city,month,day);
    if(current[3]>=30) return current[2]<=0?Irradiance::Snow:Irradiance::Rain;
    int total=0;
    for(int d=1;d<=weather::days[month];++d) total+=record(city,month,d)[0];
    const int light=current[0]*weather::days[month]*10;
    return light<7*total?Irradiance::Cloudy:light>13*total?Irradiance::Sunny:Irradiance::Typical;
}
struct Radiation { double ghi,dhi; };

// Share the monthly radiation weights. Dated runs cast rays at that day's
// declination, representative charts at mid-month. Daily records supply
// the horizontal direct and diffuse totals, never a second clipping factor.
// The 18 local solar hours and temperature swing are modelled, not observed.
struct MonthShape
{
    int city,month;
    double offset,q;
    double beam[18]{},diffuse[18]{},swing[18]{},tiltCos[maxPanels]{};
    double south[maxPanels]{},west[maxPanels]{},cover[18][maxPanels]{};
    // Where the shadow lies on each module, for the cell groups.
    unsigned char cell[18][maxPanels][shadestring::samples]{};
    bool repeat[maxPanels]{};
    bool local=false,casts=false;
    double directDay=1.,diffuseDay=1.,directClass=1.,diffuseClass=1.;
    MonthShape(const ArraySpec& b,int m,bool normal=true,int civilDays=0):city(b.city),month(m)
    {
        const Sky sky(city,m,normal?-1:0,b.localWeather);
        const auto& met=weather::sites[city].months[m];
        offset=sky.offset;
        q=double(met.days/4)/met.days;
        double sunUp[18]{};
        for(int j=0;j<b.count;++j)
        {
            const double angle=b.inclination(j)*degree;
            repeat[j]=j && b.azimuth[j]==b.azimuth[j-1] && b.inclination(j)==b.inclination(j-1) &&
                b.rear[j]==b.rear[j-1];
            tiltCos[j]=std::cos(angle);
            west[j]=std::sin(b.azimuth[j]*degree)*std::sin(angle);
            south[j]=std::cos(b.azimuth[j]*degree)*std::sin(angle);
        }
        casts=b.shadows.active();
        double directSum=0.,skySum=0.,heightSum=0.;
        for(int k=0;k<18;++k)
        {
            const double t=k+3.5;
            const auto sun=sky.at(t+offset);
            sunUp[k]=sun.up;
            heightSum+=std::max(0.,sun.up);
            swing[k]=(met.maximum-met.mean)*std::cos((t-14.)*15.*degree);
            double global=0.;
            for(int c=0;c<3;++c)
            {
                const double share=c==1?1.-2.*q:q;
                global+=share*met.sun[c][0][k];
                diffuse[k]+=share*met.sun[c][1][k];
            }
            beam[k]=std::max(0.,global-diffuse[k]);
            directSum+=beam[k];
            skySum+=diffuse[k];
            for(int j=0;j<b.count;++j)
            {
                if(casts && sun.up>=directUp)
                    cover[k][j]=b.shadows.cover(j,sun,b.cellStrings?cell[k][j]:nullptr);
            }
        }
        for(int k=0;k<18;++k)
        {
            const double fallback=heightSum>0.?std::max(0.,sunUp[k])/heightSum:1./18.;
            const double d=directSum>0.?beam[k]/directSum:skySum>0.?diffuse[k]/skySum:fallback;
            diffuse[k]=skySum>0.?diffuse[k]/skySum:d;
            beam[k]=d;
        }
        local=b.localWeather.active(city);
        if(local)
        {
            // The grid observes monthly energy. Keep the region's timing and
            // split local beam and diffuse energy *before* tilt and clipping.
            // The life clock can visit February 29. Its calendar sample
            // repeats February 28, so include that weight in both divisors.
            // Undated annual comparisons still use the 365-day calendar.
            const int days=m==1 && civilDays==29?29:weather::days[m];
            double totalBeam=0.,totalDiffuse=0.;
            for(int day=1;day<=days;++day)
            {
                const auto& sample=record(city,m,day);
                totalBeam+=std::max(0,sample[0]-sample[1]);
                totalDiffuse+=sample[1];
            }
            const double skyWh=1000.*b.localWeather.dhi[m];
            const double beamWh=1000.*b.localWeather.ghi[m]-skyWh;
            directDay=totalBeam>0.?beamWh/totalBeam:0.;
            diffuseDay=totalDiffuse>0.?skyWh/totalDiffuse:0.;
            // met.days counts all station observations (e.g. 612 January
            // days in Berlin). It sets class weights, never the month length.
            double trialBeam=0.;
            for(int c=0;c<3;++c) for(int k=0;k<18;++k)
                trialBeam+=(c==1?1.-2.*q:q)*std::max(0.,met.sun[c][0][k]-met.sun[c][1][k]);
            directClass=trialBeam>0.?beamWh/(days*trialBeam):0.;
            diffuseClass=skySum>0.?skyWh/(days*skySum):0.;
        }
    }
    Radiation typical(int c,int k) const
    {
        const auto& sun=weather::sites[city].months[month].sun[c];
        if(!local) return {sun[0][k],sun[1][k]};
        const double dhi=diffuseClass*sun[1][k];
        return {directClass*std::max(0.,double(sun[0][k])-sun[1][k])+dhi,dhi};
    }
    Radiation radiation(int day,int k) const
    {
        const auto& sample=record(city,month,day);
        const double dhi=diffuse[k]*sample[1]*diffuseDay;
        return {beam[k]*std::max(0,sample[0]-sample[1])*directDay+dhi,dhi};
    }
};

// Dated output is integrated Wh per civil hour. Slide any spill from
// partially lit hours towards solar noon. Extremely short polar days
// can saturate even the final daylight bin. Its excess must be clipped.
inline void daylightBins(Day& curve,const ArraySpec& spec,const Sky& sky)
{
    const double noon=12.+sky.offset,half=sky.halfDay(),dawn=noon-half,dusk=noon+half;
    const int center=std::clamp(int(noon),1,22);
    auto fit=[&](int h,int step,bool dc)
    {
        auto& row=curve.h[h];
        auto& watts=dc?row.captureW:row.pv;
        if(watts<=0.) return;
        const double ceiling=dc?spec.excess(spec.dcInputW):spec.acLimitW;
        const double lit=std::max(0.,std::min(h+1.,dusk)-std::max(double(h),dawn));
        const double maximum=ceiling*lit;
        if(watts<=maximum) return;
        const double keep=maximum/watts;
        auto& modules=dc?row.capturePart:row.module;
        if(step)
        {
            auto& adjacent=curve.h[h+step];
            auto& target=dc?adjacent.capturePart:adjacent.module;
            (dc?adjacent.captureW:adjacent.pv)+=watts-maximum;
            for(int i=0;i<spec.count;++i) target[i]+=modules[i]*(1.-keep);
        }
        for(int i=0;i<spec.count;++i) modules[i]*=keep;
        watts=maximum;
    };
    for(int pass=0;pass<=(spec.dcChargeW>0.?1:0);++pass)
    {
        for(int h=0;h<center;++h) fit(h,1,pass!=0);
        for(int h=23;h>center;--h) fit(h,-1,pass!=0);
        fit(center,0,pass!=0);
    }
}

// Civil-minute mean power, after the same MPPT and inverter limits as
// the hour counters. Keep unclaimed DC separate until a battery accepts it.
struct MinutePower { double pv=0.,captureW=0.; };
using MinuteDay=std::array<MinutePower,24*60>;

#include "SolarDailyCurve.inl"

// Each MPPT input is solved by itself. watts holds the unshaded power of
// each module, rest the share of it a hard shadow leaves. Inputs without a
// shadow, an optimizer or unequal modules keep their power untouched.
inline void shadedInputs(const ArraySpec& b,const unsigned char cellsByPanel[][shadestring::samples],
                         double* watts,const double* rest,unsigned long long optimized)
{
    if(b.count<1 || b.count>maxPanels || b.watts<=0) return;
    const bool series=b.strings>0 && b.strings<b.count;
    const bool tracked=b.tracked();
    int input[maxPanels],branch[maxPanels];
    for(int i=0;i<b.count;++i)
    {
        int slot=i;
        if(series && b.seriesSlot[0])
        {
            if(b.seriesSlot[i]<1 || b.seriesSlot[i]>b.count) return;
            slot=b.seriesSlot[i]-1;
        }
        branch[i]=series && !b.seriesSlot[0] && tracked && b.strings==b.inputs.groups?
            int(b.inputs.channel[i]):series?slot*b.strings/b.count:i;
        input[i]=tracked?int(b.inputs.channel[i]):series?branch[i]:i;
    }
    const auto m=pvdata::module(b.module);
    const auto curve=shadestring::Curve::fit(m.voc,m.vmp,m.isc,m.imp);
    const auto cells=shadestring::layout(b.module);
    const double rated=b.watts*b.conversion;
    bool done[maxPanels]{};
    for(int first=0;first<b.count;++first)
    {
        if(done[first]) continue;
        int member[maxPanels],n=0,names[shadestring::branchCapacity],branches=0;
        shadestring::Panel panel[maxPanels];
        bool work=false;
        for(int i=first;i<b.count;++i)
        {
            if(input[i]!=input[first]) continue;
            done[i]=true;
            auto& p=panel[n];
            p.light=std::max(0.,watts[i]/rated);
            p.diffuse=std::clamp(rest[i],0.,1.);
            p.shade=p.diffuse<1.?cellsByPanel[i]:nullptr;
            p.longU=b.shadows.longU(i);
            p.optimizer=(optimized&(1ULL<<i))!=0;
            int at=0;
            while(at<branches && names[at]!=branch[i]) ++at;
            if(at==branches)
            {
                if(branches==shadestring::branchCapacity) return;
                names[branches++]=branch[i];
            }
            p.branch=at;
            work=work || p.shade || p.light!=panel[0].light;
            member[n++]=i;
        }
        if(!work || n<1) continue;
        shadestring::Tracker tracker{b.peakScan,0.};
        if(tracked && b.inputs.valid(input[first]) && b.inputs.hasTracker(input[first]))
            tracker.vMin=pvdata::devices[b.inputs.routes[input[first]].row].limits.mpptMin;
        // An optimizer passes its module through where converting would not
        // pay. Take them one by one and keep each only where the input gains
        // more than the spacing of the solver's current steps. Fitting one
        // more never lowers the input's output, and none changes an input
        // without a shadow.
        bool fitted[maxPanels];
        for(int j=0;j<n;++j) { fitted[j]=panel[j].optimizer; panel[j].optimizer=false; }
        double share[maxPanels],trial[maxPanels];
        shadestring::solve(curve,cells,panel,n,tracker,share);
        auto output=[&](const double* part)
        {
            double sum=0.;
            for(int j=0;j<n;++j) sum+=watts[member[j]]*part[j];
            return sum;
        };
        double best=output(share);
        for(int j=0;j<n;++j) if(fitted[j])
        {
            panel[j].optimizer=true;
            shadestring::solve(curve,cells,panel,n,tracker,trial);
            const double gain=output(trial);
            if(gain>best*1.0005) { best=gain; std::copy_n(trial,n,share); }
            else panel[j].optimizer=false;
        }
        for(int j=0;j<n;++j) watts[member[j]]*=share[j];
    }
}

inline Day production(const ArraySpec& b,int m,Raw* raw=nullptr,Irradiance weatherDay=Irradiance::Typical,
                      int date=0,const MonthShape* cached=nullptr,MinuteDay* minutes=nullptr)
{
    if(!cached)
    {
        const MonthShape once(b,m,date>0 && weatherDay==Irradiance::Typical);
        return production(b,m,raw,weatherDay,date,&once,minutes);
    }
    const auto& shape=*cached;
    const auto& met=weather::sites[b.city].months[m];
    const bool daily=date>0 && weatherDay==Irradiance::Typical;
    const Sky sky(b.city,m,daily?date:0,b.localWeather);
    const bool polarNight=sky.halfDay()<=0.;
    const double mean=daily?record(b.city,m,date)[2]*.1:met.mean;
    if(raw) raw->day=daily?date:0;
    double samples[maxPanels][18];
    std::vector<SampleRow> unoptimized;
    if(daily && b.strings && b.optimized) unoptimized.resize(b.count);
    Day out;
    out.acLimitW=b.acLimitW;
    out.storageWh=b.storageWh;
    out.batteryLimitW=b.batteryLimitW;
    out.batteryLeg=b.batteryLeg;
    out.storage=b.storage;
    // Same local mean and solar-time swing used by the modules, also at night.
    for(int h=0;h<24;++h)
        out.celsius[h]=mean+(met.maximum-met.mean)*std::cos((h+.5-sky.offset-14.)*15.*degree);
    out.acChargeW=b.acChargeW;
    out.gridPortW=b.gridPortW;
    const auto panel=pvdata::module(b.inputs.moduleIndex);
    const double rearRatio=bifaciality(b.module,b.watts);
    out.dcChargeW=b.dcChargeW;
    for(int k=0;k<18;++k)
    {
        const double ambient=mean+shape.swing[k];
        const auto sun=sky.at(k+3.5+sky.offset);
        double today[maxPanels]{};
        unsigned char cells[maxPanels][shadestring::samples];
        const bool dated=daily && shape.casts;
        if(dated && sun.up>=directUp)
            for(int j=0;j<b.count;++j) today[j]=b.shadows.cover(j,sun,b.cellStrings?cells[j]:nullptr);
        const auto* obscured=dated?today:shape.cover[k];
        const auto* shading=dated?cells:shape.cell[k];
        const double start=k+3.+sky.offset;
        const int first=int(std::floor(start));
        const double overlap=start-first;
        for(int c=0;c<(daily?1:3);++c)
        {
            const auto light=daily?shape.radiation(date,k):shape.typical(c,k);
            double watts[maxPanels]{},cell[maxPanels]{},rest[maxPanels],total=0.;
            for(int j=0;j<b.count;++j)
            {
                rest[j]=1.;
                if(shape.repeat[j] && obscured[j]==obscured[j-1]) { watts[j]=watts[j-1]; cell[j]=cell[j-1]; rest[j]=rest[j-1]; }
                else if(!polarNight)
                {
                    const double hit=sun.up*shape.tiltCos[j]+sun.south*shape.south[j]+sun.west*shape.west[j];
                    const double cover=b.cellStrings?0.:obscured[j];
                    watts[j]=available(light.ghi,light.dhi,sun.up,hit,shape.tiltCos[j],ambient,b.watts,cover,b.conversion,panel,&cell[j],b.rear[j],rearRatio);
                    // The cell groups need the unshaded power and what a hard shadow leaves of it.
                    if(b.cellStrings && obscured[j]>0. && watts[j]>0.)
                        rest[j]=available(light.ghi,light.dhi,sun.up,hit,shape.tiltCos[j],ambient,b.watts,1.,b.conversion,panel,nullptr,b.rear[j],rearRatio)/watts[j];
                }
            }
            if(b.applyLimits && b.tracked()) b.inputs.window(watts,cell);
            // Only fitted optimizers need a second, bare-string reference.
            if(!unoptimized.empty())
            {
                double bare[maxPanels];
                std::copy_n(watts,b.count,bare);
                if(b.cellStrings) shadedInputs(b,shading,bare,rest,0);
                else b.applyStrings(bare,0);
                for(int j=0;j<b.count;++j) unoptimized[j][k]=bare[j];
            }
            if(b.cellStrings) shadedInputs(b,shading,watts,rest,b.optimized);
            else b.applyStrings(watts);
            // A fitted optimizer runs on its module, converting or passing through.
            if(b.optimized && b.optimizerW>0.)
                for(int j=0;j<b.count;++j)
                    if((b.optimized>>j&1) && watts[j]>0.) watts[j]=std::max(0.,watts[j]-b.optimizerW);
            // The dated path clips each MPPT once, after interpolation in
            // meterDay. Clipping the knots as well loses energy near the limit.
            if(raw) for(int j=0;j<b.count;++j) raw->outputW[c][j][k]=watts[j];
            if(!daily) b.capInputs(watts);
            for(int j=0;j<b.count;++j)
            {
                if(daily) samples[j][k]=watts[j];
                else watts[j]*=yieldFactor;
                total+=watts[j];
            }
            if(daily || total<=0.) continue;
            const double weight=weatherDay==Irradiance::Typical?(c==1?1.-2.*shape.q:shape.q):
                                weatherDay==Irradiance::Sunny?double(c==2):double(c==0);
            const double factor=weight*std::min(1.,b.acLimitW/total),extra=weight*b.excess(total)/total;
            for(int side=0;side<2;++side)
            {
                const int slot=std::clamp(first+side,0,23);
                auto& row=out.h[slot];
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
    if(minutes) minutes->fill({});
    if(daily) meterDay(out,b,sky,samples,unoptimized,minutes);
    if(raw) raw->unoptimized=std::move(unoptimized);
    if(date>0) daylightBins(out,b,sky);
    if(minutes && !daily) trialMinutes(*minutes,out,b,sky,date>0);
    return out;
}

// Direct, then paired 10/80% reserve profiles for every capacity.
constexpr int profiles=11;
constexpr double capacities[]={0.,2688.,1920.,5024.,4020.};
// While the charger runs, clipped DC has first claim on its input. Once
// the pack is full none of that DC can pass through the AC inverter. Use
// this fraction on the accepted Wh, including a partial final minute.
inline double clippedShare(double extraW,const storagecycle::Point& cycle)
{
    if(extraW<=0. || cycle.chargeW<=0.) return 0.;
    return std::min({extraW,cycle.captureW,cycle.chargeW})/cycle.chargeW;
}
template<int samples,class Row>
inline double dispatchRows(Row* rows,int q,double acLimitW,double storageWh,double batteryLimitW=0.,double dcChargeW=0.,double installedLeg=.95,double acChargeW=0.,
    const storagecycle::Profile& storage={},const double* celsius=nullptr)
{
    // Columns 9 and 10 use the actual capacity, including commissioned extensions.
    const double leg=q>=9?installedLeg:.95;
    const double cap=q>=9?storageWh:capacities[(q+1)/2];
    const bool match=q>=9 || q==storage.column || q==storage.column+1;
    const storagecycle::Profile empty{};
    const auto& active=match?storage:empty;
    const double floorWh=cap*std::max(q%2?active.reserveShare:.8,storagecycle::dispatch(active,20.,leg,0.,0.,0.,0.).floor);
    const double usable=cap-floorWh, limit=std::min(acLimitW,q>=9 && batteryLimitW>0.?batteryLimitW:cap*.5);
    const double chargeLimit=q>=9 && acChargeW>0.?acChargeW:cap>0. && dcChargeW>0.?dcChargeW:limit;
    double request[24*samples]{},flowLeg[24*samples]{},sum=0.;
    double captureShare[24*samples]{};
    auto apply=[&](int t,double stored)
    {
        const double pv=rows[t].pv;
        const double net=pv-homeW(t/samples);
        const double surplus=std::max(0.,net)+rows[t].captureW;
        const auto cycle=storagecycle::dispatch(active,celsius?celsius[t/samples]:20.,leg,chargeLimit,limit,
            surplus,surplus>0.?0.:std::min(-net,std::max(0.,acLimitW-pv)),
            {stored,rows[t].captureW,1./samples,1.e12,0.,q%2?active.reserveShare:.8});
        flowLeg[t]=surplus>0.?cycle.inLeg:cycle.outLeg;
        request[t]=(surplus>0.?cycle.chargeW*cycle.inLeg:-cycle.dischargeW/cycle.outLeg)/samples;
        captureShare[t]=clippedShare(rows[t].captureW,cycle);
        return cycle.chargeShare;
    };
    for(int t=0;t<24*samples;++t)
    {
        apply(t,-1.);
        sum+=request[t];
    }
    double x=sum>0.?usable:0.;
    for(double delta:request) x=std::clamp(x+delta,0.,usable);
    double used=0.;
    const bool owns=cap>0. && active.awakeW>0.;
    for(int t=0;t<24*samples;++t)
    {
        auto& row=rows[t];
        const double before=x;
        const double chargeShare=active.docked()?apply(t,x+floorWh):1.;
        x=std::clamp(x+request[t],0.,usable);
        const double delta=(x-before)*samples;
        // A step without a flow still feeds the electronics, and so does the
        // part of a step after the pack has filled up or reached its floor.
        double own=0.;
        if(owns)
        {
            const double idle=request[t]==0.?1.:std::clamp(1.-chargeShare*(x-before)/request[t],0.,1.);
            own=idle*storagecycle::idleW(active,x<=0.);
        }
        own+=storage.inverterIdleW(row.pv+row.captureW);
        row.battery=delta<0.?-delta*flowLeg[t]:-delta/flowLeg[t];
        row.stored=x+floorWh;
        row.captured=captureShare[t]*std::max(0.,-row.battery);
        const double net=row.pv+row.captured+row.battery-homeW(t/samples)-own;
        row.grid=std::max(0.,-net);
        row.feed=std::max(0.,net);
        // What the storage buys for itself is part of the purchase, so the
        // benefit below is net of it.
        used+=homeW(t/samples)-row.grid;
    }
    return used*.001/samples;
}
inline double dispatch(Day& day,int q)
{
    return dispatchRows<1>(day.h,q,day.busLimitW(),
        day.storageWh,day.batteryLimitW,day.dcChargeW,day.batteryLeg,day.acChargeW,day.storage,day.celsius);
}

// A representative day is repeated in the overview. Solve its periodic
// overnight stock on the same minute grid as the selected day. Store the
// hourly captured Wh separately so the reporting API remains unchanged.
inline double dispatchMinutes(Day& day,int q,const MinuteDay& minutes,std::vector<Flow>& rows)
{
    rows.resize(minutes.size());
    for(size_t t=0;t<minutes.size();++t)
    {
        rows[t].pv=minutes[t].pv;
        rows[t].captureW=minutes[t].captureW;
    }
    const double used=dispatchRows<60>(rows.data(),q,day.busLimitW(),
        day.storageWh,day.batteryLimitW,day.dcChargeW,day.batteryLeg,day.acChargeW,day.storage,day.celsius);
    for(int h=0;h<24;++h)
    {
        day.h[h].captured=0.;
        for(int i=0;i<60;++i) day.h[h].captured+=rows[60*h+i].captured/60.;
    }
    return used;
}

#include "SolarPVYear.inl"

struct Annual
{
    ArraySpec spec;
    double pvKWh[12]{}, usedKWh[profiles]{}, juneW[24]{}, total=0.;
    double capturedKWh[12][profiles]{},juneCaptureW[24]{},juneCelsius[24]{};
    double generated(int q) const
    {
        double kWh=total;
        if(q>0 && q<profiles) for(const auto& row:capturedKWh) kWh+=row[q];
        return kWh;
    }
    void update(const ArraySpec& next,std::span<const MonthShape> months={})
    {
        if(spec==next) return;
        *this=Annual{};
        spec=next;
        MinuteDay minutes;
        std::vector<Flow> rows;
        for(int m=0;m<12;++m)
        {
            auto day=production(spec,m,nullptr,Irradiance::Typical,0,months.size()==12?&months[m]:nullptr,&minutes);
            pvKWh[m]=day.kWh()*weather::days[m];
            total+=pvKWh[m];
            if(m==5) for(int h=0;h<24;++h)
            {
                juneW[h]=day.h[h].pv;
                juneCelsius[h]=day.celsius[h];
                juneCaptureW[h]=day.h[h].captureW;
            }
            for(int q=0;q<profiles;++q)
            {
                usedKWh[q]+=dispatchMinutes(day,q,minutes,rows)*weather::days[m];
                if(day.dcChargeW>0.) for(const auto& row:day.h)
                    capturedKWh[m][q]+=row.captured*.001*weather::days[m];
            }
        }
    }
};
}
