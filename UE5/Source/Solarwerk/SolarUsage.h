#pragma once

#include "SolarClimate.h"
#include "SolarDesign.h"
#include "SolarUsageIntervals.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>
#include <vector>

namespace solar::usage
{
struct Example
{
    const char* name;
    int watts,begin,end,days;
};
namespace detail
{
// The same average operating power and time windows as the furnished home.
// Always-on items use an explicit end of 24:00 in the usage editor.
inline constexpr const char* names[]={
    "Kühlschrank","Fernseher","Geschirrspüler","Waschmaschine","Stehlampe",
    "Herd","Computer","Ventilator","Trockner",nullptr,nullptr,nullptr,
#define SOLAR_APPLIANCE(Key,Label,...) Label,
#include "SolarAppliances.inl"
#undef SOLAR_APPLIANCE
};
constexpr Example device(std::string_view id,int days=7,const char* label=nullptr)
{
    for(int i=0;i<bedKind;++i) if(id==roomIds[i])
    {
        const auto& a=catalogue[i];
        const int from=60*a.start+a.startMinute, to=60*a.end+a.endMinute;
        return {label?label:names[i],a.watts,from,from==to?1440:to,days};
    }
    return {};
}
}

// Separate entries may use the same device kind at different times.
inline constexpr Example catalog[]={
    detail::device("fridge"),detail::device("freezer"),{"Beleuchtung",35,18*60,23*60,7},
    detail::device("router"),detail::device("lamp"),
    detail::device("washer",4),detail::device("dryer",2),detail::device("dish",6),
    detail::device("iron",1),detail::device("vacuum",2),
    detail::device("oven"),{"Backofen",1500,17*60,18*60,3},detail::device("hob",4),
    detail::device("kettle"),detail::device("coffee"),
    detail::device("microwave",5),detail::device("toaster",5),detail::device("rice",3),
    detail::device("fryer",2),detail::device("blender",3),
    detail::device("laptop",5),detail::device("pc",5),detail::device("monitor",5),
    detail::device("printer",3),detail::device("desklight",5),
    detail::device("tv"),detail::device("console",4),detail::device("phone"),
    detail::device("nas"),detail::device("stereo",4),
    detail::device("heatpump"),detail::device("aircon",2),detail::device("fan",3),
    detail::device("pump"),detail::device("heater",2),
    detail::device("instant"),detail::device("boiler"),detail::device("hairdryer"),
    detail::device("purifier"),detail::device("dehumidifier",4),
    detail::device("gardenpump",3),detail::device("pondpump"),detail::device("poolpump",3),
    detail::device("mower",1),detail::device("floodlight"),
    detail::device("wallbox",2,"E-Auto mit Wallbox"),detail::device("ebike",3),
    detail::device("scooter",4),detail::device("toolcharge",2),{"Eigenes Gerät",100,18*60,19*60,7}
};
inline constexpr int count=int(sizeof(catalog)/sizeof(catalog[0]));
inline constexpr int customKind=count-1;
struct Entry
{
    int kind=-1,watts=0,quantity=1,begin=0,end=1440,days=7;
    bool enabled=true;
};
constexpr Entry example(int kind)
{
    if(kind<0 || kind>=count) return {};
    const auto& a=catalog[kind];
    return {kind,a.watts,1,a.begin,a.end,a.days};
}
constexpr bool valid(const Entry& e)
{
    return e.kind>=0 && e.kind<count && e.watts>=1 && e.watts<=100000 &&
           e.quantity>=1 && e.quantity<=99 && e.begin>=0 && e.begin<1440 &&
           e.end>=0 && e.end<=1440 && e.begin!=e.end && e.days>=1 && e.days<=7;
}
struct Schedule
{
    bool total=true;
    double annualKWh=3500.,nightW=60.;
    std::vector<Entry> items;

    int first(int kind) const
    {
        for(int i=0;i<int(items.size());++i) if(items[i].kind==kind) return i;
        return -1;
    }
    // Visible suggestions are off until the customer selects or adjusts them.
    void suggest()
    {
        for(int kind:{0,25,7,5,4,10})
        {
            if(items.size()>=6) break;
            if(first(kind)>=0) continue;
            auto e=example(kind);
            e.enabled=false;
            items.push_back(e);
        }
    }
};
enum class Control { Quantity, Begin, End, Days };
// Inline time buttons use the same overnight convention as the full editor.
// Midnight at the end of the day is displayed as 24:00. Avoid creating a
// zero-duration interval when crossing the other end of the time window.
inline bool adjust(Entry& e,Control control,int delta)
{
    if(!delta) return false;
    int* fields[]={&e.quantity,&e.begin,&e.end,&e.days};
    int& value=*fields[int(control)];
    int next=value+delta;
    if(control==Control::Quantity || control==Control::Days)
        next=std::clamp(next,1,control==Control::Quantity?99:7);
    else
    {
        next=(next%1440+1440)%1440;
        const int other=control==Control::Begin?e.end%1440:e.begin;
        if(next==other && next!=0) next=(next+delta+1440)%1440;
        if(control==Control::End && next==0) next=1440;
        if(control==Control::Begin && next==0 && e.end==0) e.end=1440;
    }
    const bool changed=value!=next || !e.enabled;
    value=next;
    e.enabled=true;
    return changed;
}
struct Result
{
    std::vector<double> wh;
    Timeline intervals;
    double listedKWh=0.,nightKWh=0.,totalKWh=0.,requiredKWh=0.;
    bool valid=false,exceeds=false;
};

namespace detail
{
// Monday first. As in the household forecast, 1 January 2027 is Friday.
// Five days means weekdays, lower frequencies spread use across the week.
inline constexpr int januaryFirst=4;
constexpr bool active(int days,int weekday)
{
    constexpr int mask[]={0,0b0100000,0b0100010,0b0010101,0b1010101,0b0011111,0b0111111,0b1111111};
    return (mask[days] & (1<<weekday))!=0;
}
constexpr bool night(int hour) { return hour>=22 || hour<6; }
}

// The 365th day is Friday. A window that began on Thursday night can
// overlap Friday even when Friday is not a start day.
constexpr double annual(const Entry& e)
{
    if(!e.enabled || !valid(e)) return 0.;
    const int first=(e.end<e.begin?1440:e.end)-e.begin, next=e.end<e.begin?e.end:0;
    const int minutes=(first+next)*52*e.days+
        (detail::active(e.days,detail::januaryFirst)?first:0)+
        (detail::active(e.days,(detail::januaryFirst+6)%7)?next:0);
    return double(e.watts)*e.quantity*minutes/60000.;
}

inline Result calculate(const Schedule& s,bool fromDevices=false)
{
    Result r;
    if(!std::isfinite(s.annualKWh) || s.annualKWh<0. || !std::isfinite(s.nightW) || s.nightW<0.) return r;
    for(const auto& e:s.items) if(e.enabled && !valid(e)) return r;
    // Integrate the exact minute boundaries. A kettle used for five minutes
    // cannot cover the remaining 55 minutes of the night-time minimum.
    constexpr int week=7*1440;
    std::vector<double> changes(week+1);
    for(const auto& e:s.items)
    {
        if(!e.enabled) continue;
        r.listedKWh+=annual(e);
        const double watts=double(e.quantity)*e.watts;
        for(int d=0;d<7;++d) if(detail::active(e.days,d))
        {
            changes[d*1440+e.begin]+=watts;
            if(e.begin<e.end) changes[d*1440+e.end]-=watts;
            else
            {
                changes[(d+1)*1440]-=watts;
                const int next=(d+1)%7*1440;
                changes[next]+=watts;
                changes[next+e.end]-=watts;
            }
        }
    }
    std::array<double,168> appliances{},floor{};
    std::array<std::vector<Interval>,168> patterns;
    double power=0.;
    for(int t=0;t<week;++t)
    {
        power+=changes[t];
        appliances[t/60]+=power;
        if(detail::night(t/60%24) && power<s.nightW) floor[t/60]+=s.nightW-power;
        const double actual=detail::night(t/60%24)?std::max(power,s.nightW):power;
        auto& pattern=patterns[t/60];
        if(pattern.empty() || pattern.back().watts!=actual) pattern.push_back({0,1,actual});
        else ++pattern.back().minutes;
    }
    constexpr int hours=365*24;
    double added=0.,weight=0.;
    r.wh.resize(hours);
    for(int h=0;h<hours;++h)
    {
        const int i=(h+detail::januaryFirst*24)%168;
        r.wh[h]=(appliances[i]+floor[i])/60.;
        added+=floor[i];
        if(!detail::night(h%24)) weight+=weather::load[h%24];
    }
    r.nightKWh=added/60000.;
    // Without a bill, the measured time windows and uncovered night-time
    // minimum are the entire profile. Never fill daytime with a default.
    if(fromDevices)
    {
        r.totalKWh=r.listedKWh+r.nightKWh;
        r.valid=r.listedKWh>0. && std::isfinite(r.totalKWh*1000.);
    }
    else
    {
        // In total mode the bill already contains the listed loads. In base
        // mode the entered household demand excludes just the listed loads.
        r.requiredKWh=(s.total?r.listedKWh:0.)+r.nightKWh;
        r.totalKWh=s.annualKWh+(s.total?0.:r.listedKWh);
        r.exceeds=r.requiredKWh>s.annualKWh+1.e-8;
        r.valid=!r.exceeds && std::isfinite(r.totalKWh*1000.) && r.totalKWh>0.;
    }
    if(!r.valid) {r.wh.clear();return r;}
    const double scale=fromDevices?0.:std::max(0.,s.annualKWh-r.requiredKWh)*1000./weight;
    r.intervals.reserve(hours);
    for(int h=0;h<hours;++h)
    {
        const double base=detail::night(h%24)?0.:scale*weather::load[h%24];
        r.wh[h]+=base;
        for(const auto& item:patterns[(h+detail::januaryFirst*24)%168])
            r.intervals.push_back({h,item.minutes,item.watts+base});
    }
    return r;
}
}
