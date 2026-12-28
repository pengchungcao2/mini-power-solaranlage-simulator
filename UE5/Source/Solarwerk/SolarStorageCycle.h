#pragma once

#include <algorithm>
#include <atomic>
#include <cmath>
#include <string_view>

namespace solar::storagecycle
{
struct Record
{
    std::string_view id;
    double ac, low, pv, delivered;
};
inline constexpr Record records[]={
#include "SolarStorageData.inl"
};
constexpr const Record* find(std::string_view id)
{
    if(id=="hallhyper2000") id="hyper2000";
    for(const auto& r:records) if(id==r.id) return &r;
    return nullptr;
}

// Session setting. ArraySpec captures the choice so that switching it also
// invalidates the annual cache, without adding anything to a save file.
inline std::atomic<bool> useTemperature{true};
inline void setTemperatureEnabled(bool on) { useTemperature.store(on); }
inline bool temperatureEnabled() { return useTemperature.load(); }

enum class Path { DirectPV, AC };
struct Profile
{
    const Record* device[3]{};
    double share[3]{};
    int count=0,column=9;
    Path path=Path::DirectPV;
    bool thermal=false,indoor=false;
    double roomC=20.;
    // A lab unit can have cell data without a calibrated conversion record.
    // LabModel::key has static storage. No profile is written to a save.
    std::string_view thermalOnly{};
    bool operator==(const Profile&) const = default;
};
constexpr const Record* installed(int unit)
{
    switch(unit)
    {
        case 2: return find("sb3pro");
        case 3: return find("sf800pro2");
        case 4: return find("sb4pro");
        case 5: return find("hb4020x");
        case 6: return find("hb4020ac");
        case 7: return find("streamultra");
        case 16: return find("stream5000");
        case 22: return find("sxt500");
        case 23: return find("sf2400pro");
        case 24: return find("sxt500pro");
        case 30: return find("sbmax");
        default: return nullptr; // Includes high voltage / rack equipment.
    }
}
template<class B> inline Profile forBuild(const B& b)
{
    Profile p;
    const auto wh=b.storage();
    if(wh<=0) return {};
    if(b.hasACStore())
    {
        constexpr std::string_view acIds[]={"streamac5000","sf2400ac","sf2400acplus","sbmaxac"};
        if(b.acStore<0 || b.acStore>=int(sizeof(acIds)/sizeof(acIds[0]))) return {};
        p.device[0]=find(acIds[b.acStore]);
        p.path=Path::AC;
        p.count=1;
        p.share[0]=1.;
    }
    else if(const auto* model=b.labModel())
    {
        p.path=model->coupling==1?Path::AC:Path::DirectPV;
        p.device[0]=model->coupling==2?nullptr:find(model->key);
        if(p.device[0])
        {
            p.count=1;
            p.share[0]=1.;
        }
        else p.thermalOnly=model->key;
    }
    else
    {
        // The simulation already has one shared SOC. Expansion Wh follow
        // their host. Split a multi-head load in proportion to installed Wh.
        for(int s=0;s<b.stationCount();++s)
        {
            const int part=b.stationWh(s);
            if(part<=0) continue;
            const auto* r=installed(b.stationUnit(s));
            if(!r || p.count>=3) return {};
            if(!r->pv) p.path=Path::AC;
            p.device[p.count]=r;
            p.share[p.count++]=double(part)/wh;
        }
    }
    if((!p.count || !p.device[0]) && p.thermalOnly.empty()) return {};
    if(!b.hasACStore() && b.unit<12 && !b.packs && !b.paired())
        p.column=b.unit==2?1:b.unit==4?5:(b.unit==5 || b.unit==6)?7:3;
    using FaceType=decltype(b.unitAnchor().face);
    const auto face=b.unitAnchor().face;
    p.indoor=face==FaceType::EG || face==FaceType::OG;
    p.thermal=temperatureEnabled();
    return p;
}

inline double interpolate(double t,double a,double b,double low,double high)
{
    return low+(high-low)*std::clamp((t-a)/(b-a),0.,1.);
}
// Keep the entire measured low-load band (200..400 W), then transition
// continuously to the normal-load value at 500 W. Some units improve at low load.
inline double roundTrip(const Profile& p,double demandW)
{
    double result=0.;
    for(int i=0;i<p.count;++i)
    {
        const auto& r=*p.device[i];
        result+=p.share[i]*(p.path==Path::DirectPV && r.pv>0.?r.pv:
            interpolate(demandW*p.share[i],400.,500.,r.low,r.ac));
    }
    return result;
}

struct Climate
{
    double chargeW,dischargeW;
    double leg=1.,heatW=0.;
};
#include "SolarStorageTemperature.inl"

struct Point
{
    double chargeW,dischargeW,inLeg,outLeg,floor;
};
inline Point dispatch(const Profile& p,double outdoorC,double legacyLeg,
    double inLimit,double outLimit,double surplusW,double demandW)
{
    Climate climate{inLimit,outLimit};
    if(p.thermal)
    {
        const double t=p.indoor?p.roomC:outdoorC;
        if(p.count) climate=limits(p,t,inLimit,outLimit);
        else if(!p.thermalOnly.empty()) climate=singleClimate(p.thermalOnly,p.path,t,inLimit,outLimit);
    }
    const double input=std::max(0.,std::min(surplusW,climate.chargeW));
    const double output=std::max(0.,std::min(demandW,climate.dischargeW));
    if(!p.count) return {input,output,legacyLeg*climate.leg,legacyLeg*climate.leg,0.};

    double normal=0.,peak=0.,delivered=0.;
    for(int i=0;i<p.count;++i)
    {
        const auto& r=*p.device[i];
        const bool direct=p.path==Path::DirectPV && r.pv>0.;
        normal+=p.share[i]*(direct?r.pv:r.ac);
        peak+=p.share[i]*(direct?r.pv:std::max(r.ac,r.low));
        delivered+=p.share[i]*r.delivered;
    }
    // Split the cycle only once. In the absence of independent leg tests
    // use a symmetric split constrained by usable <= nominal and both
    // legs <= 1, including the MS-A2 whose low-load result exceeds normal.
    // The full-to-technical-floor AC yield is calibrated at normal load:
    // (1-floor)*normalOut = delivered. Policy reserves overlap this floor.
    const double normalOut=std::clamp(std::sqrt(normal),delivered,normal/peak);
    const double inLeg=normal/normalOut;
    const double outLeg=roundTrip(p,output)/inLeg;
    const double floor=1.-delivered/normalOut;
    // Heater consumption belongs to the available charging supply. If there
    // is not enough surplus to sustain it, defer charging, never import silently.
    const bool charging=input>climate.heatW;
    const double net=charging?1.-climate.heatW/input:1.;
    return {charging?input:0.,output,inLeg*climate.leg*net,outLeg*climate.leg,floor};
}
}
