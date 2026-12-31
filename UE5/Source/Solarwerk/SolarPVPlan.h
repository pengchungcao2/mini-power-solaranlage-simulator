#pragma once

// Unreal defines a function-like check macro. The engine-independent solver
// has a function of the same name. Restore the caller's macro below.
#ifdef check
#pragma push_macro("check")
#undef check
#define SOLAR_PV_RESTORE_CHECK 1
#endif
#include "SolarPVData.h"
#include <algorithm>
#include <cstdint>
#include <string_view>

namespace solar::pvplan
{
// Index the generated table, not a save-file enum. Nothing here is persisted.
using Index=std::uint8_t;
constexpr int panelCapacity=40, groupCapacity=12;
constexpr int rowCount=int(sizeof(pvdata::devices)/sizeof(pvdata::devices[0]));
static_assert(rowCount<255);
// EcoFlow publishes a separate 430 W limit when a single PV input is
// occupied. Its two-input setup must keep the normal tracker limits.
constexpr int connectedMode(std::string_view key,int count)
{
    return count==1 && key=="streammicro"?1:0;
}
constexpr Index device(std::string_view key,int mode=0)
{
    for(int i=0;i<rowCount;++i)
        if(pvdata::devices[i].mode==mode && pvdata::devices[i].id==key) return Index(i);
    return Index(rowCount);
}
constexpr std::string_view installed(int unit,int mapIndex)
{
    constexpr std::string_view standard[]={
        "hms8002wb","hms16004wb","sb3pro","sf800pro2","sb4pro","hb4020x","hms16004wb","streamultra",
        "hit10lg3s","hit12lg3s","hit15lg3s","hit20lg3s","hit10lg3s","hit12lg3s","hit15lg3s","hit20lg3s",
        "stream5000","hms20004wb","","","sun15mb0","sun15mb0","sxt500","sf2400pro","sxt500pro","bdm600x",
        "","","","","sbmax","hms4001t"
    };
    constexpr std::string_view map[]={"sun5map0","sun6map0","sun8map0","sun10map0","sun12map0"};
    if(unit>=26 && unit<=29) return mapIndex>=0 && mapIndex<5?map[mapIndex]:std::string_view{};
    // 18/19 are two separate heads. Build::stationUnit resolves each one.
    return unit>=0 && unit<int(sizeof(standard)/sizeof(standard[0]))?standard[unit]:std::string_view{};
}

struct Group
{
    Index row=Index(rowCount),head=0,pin=0;
    Index series=1,parallel=1;
    bool unequal=false;
    bool operator==(const Group&) const = default;
};

struct Plan
{
    int count=0,groups=0,moduleIndex=-1;
    Index channel[panelCapacity]{};
    Group routes[groupCapacity]{};
    // Only the MB0 has two independently limited sockets per tracker.
    std::uint64_t secondSocket=0;
    bool operator==(const Plan&) const = default;

    bool valid(int g) const { return g>=0 && g<groups && routes[g].row<rowCount; }
    std::string_view id(int g) const { return valid(g)?pvdata::devices[routes[g].row].id:std::string_view{}; }
    int mode(int g) const { return valid(g)?pvdata::devices[routes[g].row].mode:0; }
    int tracker(int g) const { return valid(g)?int(routes[g].pin):-1; }
    int station(int g) const { return valid(g)?int(routes[g].head):-1; }
    stringcheck::Layout wiring(int g) const
    {
        if(!valid(g)) return {0,0};
        return {int(routes[g].series),int(routes[g].parallel)};
    }
    bool hasTracker(int g) const
    {
        return valid(g) && routes[g].pin<pvdata::devices[routes[g].row].count;
    }
    bool badWiring(int g) const
    {
        if(!valid(g)) return false;
        const auto& r=routes[g];
        const auto& d=pvdata::devices[r.row];
        return r.unequal || (d.count>0 && r.pin>=d.count) ||
               (r.series>1 && d.noSeries) || (r.parallel>1 && d.noParallel);
    }
    stringcheck::Finding finding(int g,stringcheck::Site site={}) const
    {
        if(!hasTracker(g) || routes[g].unequal) return {};
        using stringcheck::Level;
        const auto& d=pvdata::devices[routes[g].row];
        const auto& in=d.limits;
        const auto m=pvdata::module(moduleIndex);
        const auto link=wiring(g);
        auto f=stringcheck::check(m,in,link,site);
        if(d.exclusiveV && in.vMax>0. && f.vocCold>=in.vMax) f.voltage=Level::Unsafe;
        // A missing thermal coefficient must never turn an STC violation
        // into a pass. Values below the limit still need the hot check.
        const double stcShort=link.parallel*m.isc;
        const double shortA=std::max(stcShort,f.iShort);
        if(in.iscMax>0. && (shortA>in.iscMax || (d.exclusiveIsc && shortA==in.iscMax)))
        {
            f.iShort=shortA;
            f.shortCircuit=Level::Unsafe;
        }
        if(d.portAmps>0. && m.imp>d.portAmps) f.current=Level::Limited;
        if(m.vmp>0. && in.mpptMin>0. && in.mpptMax>0. &&
           (link.series*m.vmp<in.mpptMin || link.series*m.vmp>in.mpptMax)) f.window=Level::Limited;
        return f;
    }
    bool unsafe() const
    {
        for(int g=0;g<groups;++g)
            if(badWiring(g) || finding(g).worst()==stringcheck::Level::Unsafe) return true;
        return false;
    }
    bool unknown() const
    {
        if(!groups) return true;
        for(int g=0;g<groups;++g) if(!finding(g).complete()) return true;
        return false;
    }
    bool limited() const
    {
        for(int g=0;g<groups;++g)
        {
            using stringcheck::Level;
            const auto f=finding(g);
            if(f.current==Level::Limited || f.power==Level::Limited || f.window==Level::Limited) return true;
        }
        return false;
    }
    // Stable keys for the presentation layer. Call finding() to retain
    // simultaneous faults, e.g. short circuit AND power clipping.
    std::string_view reason(int g) const
    {
        using stringcheck::Level;
        if(badWiring(g)) return routes[g].unequal?"unequalStrings":"wiring";
        const auto f=finding(g);
        if(f.voltage==Level::Unsafe) return "voltage";
        if(f.shortCircuit==Level::Unsafe) return "shortCircuit";
        if(f.window==Level::Limited) return "window";
        if(f.current==Level::Limited) return "current";
        if(f.power==Level::Limited) return "power";
        return f.complete()?"ok":"unknown";
    }
    // Each group uses its actual string length. Equal parallel branches
    // share voltage. No NOCT means no thermal cut based on a guessed Vmp.
    void window(double* watts,const double* cell) const
    {
        const auto m=pvdata::module(moduleIndex);
        if(m.noct<=0. || m.vmp<=0. || m.vocPerK==0.) return;
        double temp[groupCapacity]{};
        int active[groupCapacity]{};
        bool off[groupCapacity]{};
        for(int i=0;i<count;++i) if(watts[i]>0.)
        {
            temp[channel[i]]+=cell[i];
            ++active[channel[i]];
        }
        for(int g=0;g<groups;++g) if(active[g] && hasTracker(g) && !badWiring(g))
        {
            const auto& in=pvdata::devices[routes[g].row].limits;
            const double v=routes[g].series*stringcheck::scaled(m.vmp,m.vocPerK,temp[g]/active[g]);
            off[g]=(in.mpptMin>0. && v<in.mpptMin) || (in.mpptMax>0. && v>in.mpptMax);
        }
        for(int i=0;i<count;++i) if(off[channel[i]]) watts[i]=0.;
    }
    double limit(const double* watts,int n,double conversion=1.) const
    {
        return constrain(watts,nullptr,n,conversion);
    }
    double apply(double* watts,int n,double conversion=1.) const
    {
        return constrain(watts,watts,n,conversion);
    }

private:
    // The energy engine supplies non-negative watts after string mismatch.
    // Current and power restrictions are ceilings on the SAME sample, not
    // multiplicative losses. The caller handles the thermal voltage window.
    double constrain(const double* watts,double* out,int n,double conversion) const
    {
        if(!watts || n<=0 || n>panelCapacity) return 0.;
        if(n!=count || !groups || !(conversion>0.))
        {
            double total=0.;
            for(int i=0;i<n;++i) total+=watts[i];
            return total;
        }
        double first[groupCapacity]{},second[groupCapacity]{};
        for(int i=0;i<n;++i)
        {
            const bool extra=(secondSocket & (1ULL<<i))!=0;
            (extra?second:first)[channel[i]]+=watts[i];
        }
        const auto m=pvdata::module(moduleIndex);
        double total=0.;
        for(int g=0;g<groups;++g)
        {
            double left=first[g],right=second[g];
            if(hasTracker(g) && !badWiring(g))
            {
                const auto& d=pvdata::devices[routes[g].row];
                const auto& in=d.limits;
                const double volt=m.vmp*routes[g].series;
                if(d.portAmps>0. && volt>0.)
                {
                    const double cap=d.portAmps*volt*conversion;
                    left=std::min(left,cap);
                    right=std::min(right,cap);
                }
                const double sum=left+right;
                double usable=sum;
                if(volt>0. && in.iMax>0.) usable=std::min(usable,in.iMax*volt*conversion);
                if(in.pMax>0.) usable=std::min(usable,in.pMax*conversion);
                if(usable<sum && sum>0.) { left*=usable/sum; right*=usable/sum; }
            }
            total+=left+right;
            if(out)
            {
                first[g]=first[g]>0.?left/first[g]:1.;
                second[g]=second[g]>0.?right/second[g]:1.;
            }
        }
        if(out) for(int i=0;i<n;++i)
            out[i]*=(secondSocket & (1ULL<<i))?second[channel[i]]:first[channel[i]];
        return total;
    }
};
static_assert(sizeof(Plan)<256);

// Balanced slot order has no MPPT pairing field in the archive. Keep
// each connected string intact; only pair equal-length strings on MB0.
// Huawei SUN2000-(12K-25K)-MB0 User Manual, issue 19, §5, p.63.
inline void mb0Routing(int n,const int* length,int* pin,bool* second,bool* unequal)
{
    if(n<=2) return;
    if(n==3)
    {
        if(length[0]==length[1])
        {
            pin[1]=0; pin[2]=1; second[1]=true;
        }
        else
        {
            pin[2]=1; second[2]=true;
            unequal[1]=length[1]!=length[2];
        }
        return;
    }
    const int pair=length[0]==length[1]?1:length[0]==length[2]?2:3;
    int firstOther=-1;
    for(int s=1;s<4;++s)
    {
        if(s==pair)
        {
            pin[s]=0; second[s]=true;
            unequal[0]=length[0]!=length[s];
        }
        else
        {
            pin[s]=1;
            if(firstOther<0) firstOther=s;
            else { second[s]=true; unequal[1]=length[firstOther]!=length[s]; }
        }
    }
}

// Mix Pro has two independent high-voltage inputs, not two module sockets.
// A Build uses one panel type. Group by plane even if the original inverter
// interleaved its cable slots. Each used MPPT has exactly one series string.
template<class B> Plan mixSeries(const B& b)
{
    constexpr auto row=device("sf4000mixpro");
    static_assert(row<rowCount);
    const auto& d=pvdata::devices[row];
    const auto m=pvdata::module(b.panel);
    if(b.count<1 || b.count>panelCapacity || m.pmax<=0.) return {};
    Plan p;
    p.count=b.count;
    p.moduleIndex=b.panel;
    int first[2]{};
    for(int i=0;i<b.count;++i)
    {
        int g=0;
        for(;g<p.groups;++g)
            if(b.panelTilt(i)==b.panelTilt(first[g]) && (b.angle(i)-b.angle(first[g]))%360==0) break;
        if(g==p.groups)
        {
            if(g==2) return {};
            first[p.groups++]=i;
        }
        p.channel[i]=Index(g);
    }
    if(p.groups==1 && b.count>=4)
    {
        p.groups=2;
        for(int i=(b.count+1)/2;i<b.count;++i) p.channel[i]=1;
    }
    for(int g=0;g<p.groups;++g)
    {
        auto& r=p.routes[g];
        r.row=row; r.pin=Index(g); r.series=0;
        for(int i=0;i<b.count;++i) if(p.channel[i]==g) ++r.series;
        if(r.series*m.pmax>d.limits.pMax || r.series*m.vmp<d.limits.mpptMin ||
           r.series*m.vmp>d.limits.mpptMax || m.imp>d.limits.iMax) return {};
    }
    return p.unsafe()?Plan{}:p; // includes cold Voc and hot Isc
}

template<class B> Plan plan(const B& b)
{
    Plan p;
    if(b.count<1 || b.count>panelCapacity || pvdata::module(b.panel).pmax<=0.) return p;
    p.count=b.count;
    p.moduleIndex=b.panel;
    const auto* model=b.labModel();
    if(model && std::string_view(model->key)=="sf4000mixpro") return mixSeries(b);
    const bool trial=model && model->coupling!=1;
    const bool series=!trial && b.stringInverter();
    const int strings=series?b.strings():0;
    if(series && (strings<1 || strings>4 || strings>b.count)) return {};
    int lengths[4]{},pins[4]={0,1,2,3};
    bool second[4]{},unequal[4]{};
    for(int i=0;i<b.count && series;++i) ++lengths[i*strings/b.count];
    const bool mb0=series && (b.unit==20 || b.unit==21);
    if(mb0) mb0Routing(strings,lengths,pins,second,unequal);
    const int mapIndex=b.map0()?b.map0Index():0;
    const int slots=series || b.groupedPV()?b.count:trial?model->inputs:b.inputs();
    std::uint64_t used=0;
    for(int i=0;i<b.count;++i)
    {
        const int slot=b.lines[i].port;
        if(slot<0 || slot>=slots || slot>=panelCapacity || (used & (1ULL<<slot))) return {};
        used|=1ULL<<slot;
        const int head=trial?0:b.stationFor(i);
        if(head<0 || head>=3) return {};
        const auto key=trial?std::string_view(model->key):installed(b.stationUnit(head),mapIndex);
        const auto row=device(key,connectedMode(key,b.count));
        if(row>=rowCount) return {};
        const int string=series?slot*strings/b.count:0;
        const int pin=series?pins[string]:trial?slot:b.inputFor(i);
        if(pin<0 || pin>=panelCapacity) return {};
        int g=0;
        for(;g<p.groups;++g) if(p.routes[g].head==head && p.routes[g].pin==pin) break;
        if(g==p.groups)
        {
            if(g==groupCapacity) return {};
            ++p.groups;
            Group& r=p.routes[g];
            r.row=row; r.head=Index(head); r.pin=Index(pin);
            if(series)
            {
                r.series=Index(lengths[string]);
                if(mb0)
                {
                    r.unequal=unequal[pin];
                    for(int s=0;s<strings;++s)
                        if(pins[s]==pin && second[s]) r.parallel=2;
                }
            }
        }
        else if(!series) ++p.routes[g].parallel;
        p.channel[i]=Index(g);
        if(series && second[string]) p.secondSocket|=1ULL<<i;
    }
    return p;
}
}

#ifdef SOLAR_PV_RESTORE_CHECK
#pragma pop_macro("check")
#undef SOLAR_PV_RESTORE_CHECK
#endif
