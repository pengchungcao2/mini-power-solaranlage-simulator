#pragma once

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <string_view>

// Household load below the length of a schedule entry. The catalogue lists the
// mean power of an appliance while it runs. A thermostat, a compressor or a
// heating phase draws a multiple of that mean for part of the time and little
// in between. An inverter or a battery limit cuts the high part, a mean does
// not show it. Each appliance becomes a two-level part with the same mean.
// The power levels of all running parts and their probabilities form a
// Spread, and the household dispatch is evaluated on every level.
//
// No measured series is stored here. The HTW Berlin one-second profiles are
// CC BY-NC 4.0 and stay out of this product. The shape is checked against
// published figures only, see research/spec/load-seconds.md.
namespace solar::loadseconds
{
// Session settings, not part of a save. The plain model stays the default
// for stand-alone tools. The game switches the fine model on at start.
inline std::atomic<bool> fine{false};
inline void setEnabled(bool on) { fine.store(on); }
inline bool enabled() { return fine.load(); }
// A balancing meter nets the three phases, as German household meters do.
// A meter that counts each phase alone credits a single-phase inverter only
// against the load on its own phase.
enum class Meter { Balanced, PerPhase };
inline std::atomic<int> metering{0};
inline void setMeter(Meter m) { metering.store(int(m)); }
inline Meter meter() { return Meter(metering.load()); }

struct Signature
{
    std::string_view id;
    double peak, low; // upper and lower level as multiples of the mean
    int cycle;        // seconds from one start to the next
    double surge;     // first second after a start, multiple of the upper level
    int phases;       // 1 or 3
};
// Upper level from common rating plates, lower level and cycle from the usual
// run of the appliance. An entry that is absent runs steadily at its mean.
inline constexpr Signature signatures[]={
    {"fridge",3.,.03,2700,3.,1},       {"freezer",3.2,.04,3000,3.,1},
    {"dish",4.2,.12,3600,1.,1},        {"washer",5.7,.3,7200,1.,1},
    {"oven",2.,.03,120,1.,3},          {"dryer",1.4,.25,900,2.,1},
    {"kettle",1.22,0.,300,1.,1},       {"coffee",1.6,.05,40,1.,1},
    {"rice",1.35,.1,1800,1.,1},        {"fryer",1.2,.03,60,1.,1},
    {"hob",1.75,.02,20,1.,3},          {"aquarium",1.8,.2,600,1.,1},
    {"iron",4.8,0.,60,1.,1},           {"vacuum",1.,1.,0,2.,1},
    {"instant",1.,1.,0,1.,3},          {"aircon",1.25,.08,900,2.5,1},
    {"dehumidifier",1.2,.1,1200,2.5,1},{"heater",1.33,.01,300,1.,1},
    {"heatpump",1.3,.05,1800,1.5,3},   {"wallbox",1.,1.,0,1.,3},
    {"gardenpump",1.,1.,0,3.,1},       {"rainpump",1.,1.,0,3.,1},
    {"pressurewash",1.3,.02,30,2.,1},  {"mower",1.,1.,0,2.,1},
    {"drillpress",1.6,0.,60,2.,1},     {"anglegrinder",1.6,0.,60,2.,1},
    {"sander",1.5,0.,45,1.,1},         {"jigsaw",1.5,0.,45,1.,1},
    {"print3d",2.2,.3,20,1.,1},        {"shopvac",1.,1.,0,2.,1},
    {"compressor",1.45,0.,240,3.,1},   {"solder",3.,.2,30,1.,1},
    {"blanket",2.2,0.,120,1.,1},       {"footwarm",2.,0.,120,1.,1},
    {"bread",3.6,.1,14400,1.,1},       {"waffle",1.55,0.,90,1.,1},
};
constexpr const Signature* find(std::string_view id)
{
    for(const auto& s:signatures) if(s.id==id) return &s;
    return nullptr;
}

struct Part
{
    double hi=0., lo=0., share=1.; // W at each level, fraction of the time at hi
    int cycle=0;                   // seconds, 0 for a steady draw
    double surge=1.;
    // 0..2 for one conductor, 3 for an even three-phase load, 4 for short
    // events that fall on any one conductor in turn.
    int phase=0;
    constexpr double mean() const { return lo+(hi-lo)*share; }
    constexpr bool steady() const { return share>=1. || share<=0. || hi==lo; }
};
// `watts` is the catalogue or player value, the mean while the entry runs.
constexpr Part part(std::string_view id,double watts,int slot)
{
    Part p{watts,watts,1.,0,1.,((slot%3)+3)%3};
    const auto* s=find(id);
    if(!s) return p;
    p.surge=s->surge;
    if(s->phases==3) p.phase=3;
    if(s->peak<=1. || s->low>=1.) return p;
    p.hi=watts*s->peak;
    p.lo=watts*s->low;
    p.share=(1.-s->low)/(s->peak-s->low);
    p.cycle=s->cycle;
    return p;
}
// The household demand that no listed appliance explains: a steady floor,
// groups of lamps and electronics, and short heating events. `hourW` is its
// mean in this hour, `dayW` its mean over the day. Writes three parts.
constexpr int base(double hourW,double dayW,Part* out)
{
    constexpr double floorShare=.32, heatShare=.3, groupW=150., heatW=1800.;
    const double floor=std::min(hourW,floorShare*dayW);
    const double rest=hourW-floor;
    const double heat=rest*heatShare, group=rest-heat;
    const double level=std::max(groupW,group/.85);
    out[0]=Part{floor,floor,1.,0,1.,3};
    out[1]=Part{level,0.,level>0.?group/level:0.,1800,1.,4};
    out[2]=Part{heatW,0.,heat/heatW,0,1.,4};
    // A heating event lasts about three minutes.
    out[2].cycle=out[2].share>0.?int(std::min(86400.,180./out[2].share)):0;
    return 3;
}

// Probability of each power level while a fixed set of parts runs. Bins keep
// their probability and their probability-weighted power, so the mean of the
// spread always equals the sum of the part means.
struct Spread
{
    static constexpr int fineBins=64, size=80;
    static constexpr double fineW=50., coarseW=2000.;
    double p[size]{1.}, e[size]{};
    double other=0.; // mean W on conductors that the system cannot offset
    static constexpr int bin(double w)
    {
        if(w<fineBins*fineW) return std::max(0,int(w/fineW));
        return std::min(size-1,fineBins+int((w-fineBins*fineW)/coarseW));
    }
    constexpr double level(int i) const { return p[i]>0.?e[i]/p[i]:0.; }
    constexpr double mean() const
    {
        double sum=0.;
        for(double x:e) sum+=x;
        return sum;
    }
    constexpr bool steady() const
    {
        int n=0;
        for(double x:p) n+=x>0.;
        return n<=1 && other<=0.;
    }
    constexpr void add(double hi,double lo,double share)
    {
        share=std::clamp(share,0.,1.);
        double q[size]{}, f[size]{};
        for(int i=0;i<size;++i)
        {
            if(p[i]<=0.) continue;
            const double w=e[i]/p[i];
            for(int state=0;state<2;++state)
            {
                const double pr=p[i]*(state?share:1.-share);
                if(pr<=0.) continue;
                const double next=w+(state?hi:lo);
                const int j=bin(next);
                q[j]+=pr;
                f[j]+=pr*next;
            }
        }
        for(int i=0;i<size;++i) { p[i]=q[i]; e[i]=f[i]; }
    }
    constexpr void add(const Part& item,Meter mode=Meter::Balanced)
    {
        if(mode==Meter::Balanced) { add(item.hi,item.lo,item.share); return; }
        // The system feeds conductor 0.
        if(item.phase==3)
        {
            add(item.hi/3.,item.lo/3.,item.share);
            other+=item.mean()*2./3.;
        }
        else if(item.phase==4)
        {
            // Never two levels at once on the same conductor for one group.
            add(item.hi,item.lo,item.share/3.);
            other+=(item.hi-item.lo)*item.share*2./3.;
        }
        else if(item.phase==0) add(item.hi,item.lo,item.share);
        else other+=item.mean();
    }
    // Mean of f(W) over the spread.
    template<class F> constexpr double expect(F&& f) const
    {
        double sum=0.;
        for(int i=0;i<size;++i) if(p[i]>0.) sum+=p[i]*f(e[i]/p[i]);
        return sum;
    }
    // Mean power that a source limited to `limitW` can cover.
    constexpr double covered(double limitW) const
    {
        return expect([limitW](double w) { return std::min(w,std::max(0.,limitW)); });
    }
};

// The last load states of a household. A day repeats the same few dozen.
struct Cache
{
    static constexpr int slots=32;
    std::uint64_t key[slots]{};
    Spread value[slots];
    Spread* find(std::uint64_t k)
    {
        auto& at=key[k%slots];
        return at==k?&value[k%slots]:nullptr;
    }
    Spread& store(std::uint64_t k)
    {
        key[k%slots]=k;
        return value[k%slots]=Spread{};
    }
};
constexpr std::uint64_t mix(std::uint64_t h,std::uint64_t v)
{
    h^=v+0x9e3779b97f4a7c15ull+(h<<6)+(h>>2);
    h*=0xff51afd7ed558ccdull;
    return h^(h>>33);
}

// One part second by second. The seed fixes where in its cycle a part stands,
// so the same household shows the same curve every time.
constexpr double at(const Part& item,std::uint64_t seed,long long second)
{
    if(item.steady() || item.cycle<=0) return item.mean();
    const long long shifted=second+(long long)(mix(seed,1)%std::uint64_t(item.cycle));
    const long long turn=shifted/item.cycle, t=shifted%item.cycle;
    // Whole seconds per turn, the remainder spread over the turns.
    const double exact=item.share*item.cycle;
    const double dither=double(mix(seed,std::uint64_t(turn)+2)%10000ull)*.0001;
    const long long on=(long long)std::floor(exact+dither);
    if(t>=on) return item.lo;
    return t==0?std::max(item.hi,item.hi*item.surge):item.hi;
}
constexpr double at(const Part* parts,int count,std::uint64_t seed,long long second)
{
    double sum=0.;
    for(int i=0;i<count;++i) sum+=at(parts[i],mix(seed,std::uint64_t(i)+11),second);
    return sum;
}
}
