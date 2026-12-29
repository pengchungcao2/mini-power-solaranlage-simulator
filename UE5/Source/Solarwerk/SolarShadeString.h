#pragma once

// Partly shaded modules on one MPPT input.
//
// Each module is split into the cell groups its bypass diodes protect. Cells
// in series carry one current, so a group delivers what its darkest cell
// allows. Above that current the bypass diode conducts and the group costs
// one diode drop. Groups and modules in series add their voltages at a common
// current. Branches in parallel add their currents at a common voltage. The
// tracker then either scans the whole power curve or climbs from the open
// circuit side to the first maximum.
//
// The curve is the explicit single-diode form through Isc, Voc and the rated
// maximum power point. Series resistance, shunt resistance and the cell
// temperature are left to the caller's unshaded power. This header only
// returns each module's share of its own unshaded maximum.
// Sources and the simplifications are in research/spec/shading-string.md.

#include <algorithm>
#include <cmath>
#include <cstring>

namespace solar::shadestring
{
constexpr int side=5,samples=side*side;
constexpr int panelCapacity=40,branchCapacity=8,levelCapacity=48;
// Conducting Schottky bypass diode.
constexpr double diodeV=.5;
// Buck stage of a module optimizer at its best point (Tigo TS4-A-O data sheet: 99.6 %).
constexpr double optimizerEfficiency=.996;

struct Curve
{
    double a=0.,c1=0.,isc=0.;
    static Curve fit(double voc,double vmp,double isc,double imp)
    {
        if(!(voc>vmp && vmp>0. && isc>imp && imp>0.)) { voc=39.78; vmp=33.22; isc=14.38; imp=13.55; }
        Curve c;
        const double c2=(vmp/voc-1.)/std::log(1.-imp/isc);
        c.a=c2*voc;
        c.c1=(1.-imp/isc)*std::exp(-vmp/c.a);
        c.isc=isc;
        return c;
    }
};

// groups: bypass diodes. halfCut: two half strings in parallel per diode.
// series: cells in series behind one diode (per half string when half cut).
// reverseV: reverse voltage at which a shaded cell passes the string current
// itself. Ordinary cells stay far above the diode's reach. Back-contact
// cells with a low soft breakdown act as their own bypass.
struct Cells
{
    int groups=3;
    bool halfCut=true;
    int series=18;
    double reverseV=15.;
    bool operator==(const Cells&) const = default;
};
// Module rows of SolarPVData.h: joly, aiko, ulica, flex.
constexpr Cells layout(int module)
{
    // AIKO ABC: one shaded cell costs a single-digit share, the diode takes
    // over from four shaded cells. 2.5 V per cell reproduces both statements
    // for 18 cells per diode.
    if(module==1) return {3,true,18,2.5};
    if(module==3) return {2,false,30,15.};
    return {};
}

struct Panel
{
    double light=0.;      // unshaded irradiance on the glass relative to STC
    double diffuse=1.;    // share of that light a hard shadow leaves
    const unsigned char* shade=nullptr; // beam opacity 0..255 at (u+2)*5+(v+2); null is open
    bool longU=true;      // the long edge follows u
    bool optimizer=false;
    int branch=0;         // series string on this input
};
struct Tracker
{
    bool scan=true;       // periodic sweep of the whole curve
    double vMin=0.;       // lower end of the MPPT window, 0 if unknown
};

namespace detail
{
struct Half
{
    double f[side]{},w[side]{},low=1.,high=0.;
    int n=0;
};
struct Group
{
    double iph=0.;
    bool cellwise=false;
    int halves=1;
    Half half[2];
};
struct Unit
{
    Group g[3];
    int groups=3;
    double light=0.,reference=0.,ownI=0.,ownP=0.;
    bool optimizer=false;
};

inline double cellV(double x,double photo,double dark,double a,double reverseV)
{
    return x<photo?a*std::log((photo-x)/dark+1.):-reverseV;
}
inline double halfV(const Half& h,double x,double base,double dark,double a,const Cells& cells)
{
    double v=0.;
    for(int k=0;k<h.n;++k) v+=h.w[k]*cells.series*cellV(x,h.f[k]*base,dark,a,cells.reverseV);
    return v;
}
inline double groupV(const Unit& u,const Group& g,double i,const Curve& c,const Cells& cells)
{
    const double ag=c.a/u.groups;
    if(!g.cellwise)
        return i<g.iph?std::max(-diodeV,ag*std::log((g.iph-i)/(c.c1*c.isc)+1.)):-diodeV;
    const double base=c.isc*u.light/g.halves,dark=c.c1*c.isc/g.halves,a=ag/cells.series;
    double v;
    if(g.halves==1) v=halfV(g.half[0],i,base,dark,a,cells);
    else
    {
        auto gap=[&](double x) { return halfV(g.half[0],x,base,dark,a,cells)-halfV(g.half[1],i-x,base,dark,a,cells); };
        double lo=0.,hi=i;
        if(gap(lo)<=0.) v=halfV(g.half[1],i,base,dark,a,cells);
        else if(gap(hi)>=0.) v=halfV(g.half[0],i,base,dark,a,cells);
        else
        {
            for(int n=0;n<24;++n)
            {
                const double mid=.5*(lo+hi);
                (gap(mid)>0.?lo:hi)=mid;
            }
            v=.5*(halfV(g.half[0],lo,base,dark,a,cells)+halfV(g.half[1],i-lo,base,dark,a,cells));
        }
    }
    return std::max(-diodeV,v);
}
inline double moduleV(const Unit& u,double i,const Curve& c,const Cells& cells)
{
    double v=0.;
    for(int g=0;g<u.groups;++g) v+=groupV(u,u.g[g],i,c,cells);
    return v;
}
// An optimizer lowers its voltage for a string that runs above the module's
// own best current. Up to that current it passes the module through, so a
// module that does not hold the string back is left as it is.
inline double unitV(const Unit& u,double i,const Curve& c,const Cells& cells)
{
    if(u.optimizer && u.ownP>0. && i>u.ownI) return optimizerEfficiency*u.ownP/i;
    return moduleV(u,i,c,cells);
}
constexpr double ratios[]={.6,.72,.8,.85,.88,.9,.92,.935,.95,.965,.98,.992,1.0005};
constexpr int ratioCount=int(sizeof(ratios)/sizeof(ratios[0]));
struct Levels
{
    double v[levelCapacity]{};
    int n=0;
    void add(double level)
    {
        if(level<=1.e-6) return;
        for(int i=0;i<n;++i) if(std::abs(v[i]-level)<=.004*level) return;
        if(n<levelCapacity) v[n++]=level;
    }
};
inline void levels(const Unit& u,const Curve& c,Levels& out)
{
    const double full=c.isc*u.light;
    for(int k=0;k<u.groups;++k)
    {
        const auto& g=u.g[k];
        if(!g.cellwise) { out.add(g.iph); continue; }
        for(int h=0;h<g.halves;++h)
        {
            const auto& other=g.half[g.halves-1-h];
            for(int j=0;j<g.half[h].n;++j)
            {
                const double f=g.half[h].f[j];
                out.add(g.halves==1?f*full:.5*(f+other.low)*full);
                if(g.halves==2) out.add(.5*(f+other.high)*full);
            }
        }
    }
}
inline double unshaded(double light,const Curve& c)
{
    if(light<=0.) return 0.;
    const double full=c.isc*light;
    double best=0.;
    for(double r=.8;r<.9975;r+=.005)
    {
        const double i=r*full;
        best=std::max(best,i*c.a*std::log((full-i)/(c.c1*c.isc)+1.));
    }
    return best;
}
inline Unit build(const Panel& p,const Curve& c,const Cells& cells)
{
    Unit u;
    u.groups=std::clamp(cells.groups,1,3);
    u.light=p.light;
    u.optimizer=p.optimizer;
    u.reference=unshaded(p.light,c);
    const double full=c.isc*p.light;
    for(int g=0;g<u.groups;++g)
    {
        auto& group=u.g[g];
        group.halves=cells.halfCut?2:1;
        double along[side];
        for(int l=0;l<side;++l)
        {
            int dark=0;
            if(p.shade) for(int s=0;s<side;++s)
            {
                if(std::min(u.groups-1,int((s+.5)*u.groups/side))!=g) continue;
                dark=std::max(dark,int(p.shade[p.longU?l*side+s:s*side+l]));
            }
            along[l]=p.diffuse+(1.-p.diffuse)*(1.-dark/255.);
        }
        bool uneven=false;
        for(int h=0;h<group.halves;++h)
        {
            auto& half=group.half[h];
            const int first=group.halves==1?0:h?2:0,last=group.halves==1?side-1:h?side-1:2;
            for(int l=first;l<=last;++l)
            {
                half.f[half.n]=along[l];
                half.w[half.n++]=group.halves==1?.2:l==2?.2:.4;
                half.low=std::min(half.low,along[l]);
                half.high=std::max(half.high,along[l]);
            }
            uneven=uneven || half.high-half.low>1.e-9;
        }
        group.cellwise=uneven && cells.reverseV<cells.series*.6;
        double share=0.;
        for(int h=0;h<group.halves;++h) share+=group.half[h].low/group.halves;
        group.iph=full*share;
    }
    // The module's own best point, as its optimizer would hold it.
    Levels own;
    levels(u,c,own);
    for(int k=0;k<own.n;++k) for(double r:ratios)
    {
        const double i=own.v[k]*r,watts=i*moduleV(u,i,c,cells);
        if(watts>u.ownP) { u.ownP=watts; u.ownI=i; }
    }
    return u;
}
}

// share[i]: output of module i over its own unshaded maximum at the same light.
// All modules share one MPPT input. Modules with the same branch are in series.
// Returns the input's voltage at the chosen point.
inline double solve(const Curve& c,const Cells& cells,const Panel* panels,int n,const Tracker& tracker,double* share)
{
    using namespace detail;
    if(n<1 || n>panelCapacity) return 0.;
    static thread_local Unit units[panelCapacity];
    int kind[panelCapacity],kinds=0,branches=0;
    for(int i=0;i<n;++i)
    {
        share[i]=0.;
        kind[i]=-1;
        branches=std::max(branches,std::clamp(panels[i].branch,0,branchCapacity-1)+1);
        for(int j=0;j<i && kind[i]<0;++j)
        {
            const auto &p=panels[i],&q=panels[j];
            const bool same=p.light==q.light && p.diffuse==q.diffuse && p.longU==q.longU && p.optimizer==q.optimizer &&
                (p.shade==q.shade || (p.shade && q.shade && !std::memcmp(p.shade,q.shade,samples)));
            if(same) kind[i]=kind[j];
        }
        if(kind[i]<0) { units[kinds]=build(panels[i],c,cells); kind[i]=kinds++; }
    }
    Levels all;
    // A module's own best current is one of these points already.
    for(int k=0;k<kinds;++k) levels(units[k],c,all);
    if(!all.n) return 0.;
    constexpr int capacity=levelCapacity*ratioCount+1;
    static thread_local double amps[capacity],volts[branchCapacity][capacity];
    int points=0;
    amps[points++]=0.;
    for(int k=0;k<all.n;++k) for(double r:ratios) amps[points++]=all.v[k]*r;
    std::sort(amps,amps+points);
    int members[branchCapacity][panelCapacity]{},size[branchCapacity]{};
    for(int i=0;i<n;++i)
    {
        const int b=std::clamp(panels[i].branch,0,branchCapacity-1);
        members[b][size[b]++]=i;
    }
    for(int b=0;b<branches;++b) for(int k=0;k<points;++k)
    {
        double per[panelCapacity];
        bool known[panelCapacity]{};
        double v=0.;
        for(int m=0;m<size[b];++m)
        {
            const int id=kind[members[b][m]];
            if(!known[id]) { per[id]=unitV(units[id],amps[k],c,cells); known[id]=true; }
            v+=per[id];
        }
        volts[b][k]=size[b]?v:-1.;
    }
    double chosen[branchCapacity]{},voltage=0.;
    const double floorV=std::max(0.,tracker.vMin);
    if(branches==1)
    {
        double best=0.,last=-1.;
        for(int k=1;k<points;++k)
        {
            const double v=volts[0][k];
            if(v<floorV)
            {
                // The tracker rests on the lower end of its window.
                if(volts[0][k-1]>floorV && floorV>0.)
                {
                    const double t=(volts[0][k-1]-floorV)/(volts[0][k-1]-v);
                    const double i=amps[k-1]+t*(amps[k]-amps[k-1]);
                    if(i*floorV>best) { best=i*floorV; chosen[0]=i; voltage=floorV; }
                }
                if(!tracker.scan) break;
                continue;
            }
            const double watts=amps[k]*v;
            if(!tracker.scan && watts<last) break;
            last=watts;
            if(watts>best) { best=watts; chosen[0]=amps[k]; voltage=v; }
        }
    }
    else
    {
        // Common voltage. A branch below its own open circuit voltage adds
        // the current of its curve. Above it, the branch is held off.
        static thread_local double grid[branchCapacity*capacity+1];
        int count=0;
        for(int b=0;b<branches;++b) if(size[b]) for(int k=0;k<points;++k)
            if(volts[b][k]>=floorV) grid[count++]=volts[b][k];
        if(floorV>0.) grid[count++]=floorV;
        std::sort(grid,grid+count,[](double x,double y) { return x>y; });
        auto current=[&](int b,double v)
        {
            if(!size[b] || v>=volts[b][0]) return 0.;
            int lo=0,hi=points-1;
            if(v<=volts[b][hi]) return amps[hi];
            while(hi-lo>1)
            {
                const int mid=(lo+hi)/2;
                (volts[b][mid]>v?lo:hi)=mid;
            }
            const double span=volts[b][lo]-volts[b][hi];
            return span>0.?amps[lo]+(volts[b][lo]-v)/span*(amps[hi]-amps[lo]):amps[hi];
        };
        double best=0.,last=-1.;
        for(int k=0;k<count;++k)
        {
            if(k && grid[k]==grid[k-1]) continue;
            double sum=0.;
            for(int b=0;b<branches;++b) sum+=current(b,grid[k]);
            const double watts=sum*grid[k];
            if(!tracker.scan && watts<last) break;
            last=watts;
            if(watts>best) { best=watts; voltage=grid[k]; }
        }
        if(best>0.) for(int b=0;b<branches;++b) chosen[b]=current(b,voltage);
    }
    double total=0.,positive=0.;
    for(int i=0;i<n;++i)
    {
        const auto& u=units[kind[i]];
        const double amp=chosen[std::clamp(panels[i].branch,0,branchCapacity-1)];
        const double watts=amp>0.?amp*unitV(u,amp,c,cells):0.;
        total+=watts;
        share[i]=u.reference>0.?std::max(0.,watts)/u.reference:0.;
        positive+=std::max(0.,watts);
    }
    // A conducting bypass diode costs the lit modules its drop.
    const double keep=positive>0.?std::clamp(total/positive,0.,1.):0.;
    for(int i=0;i<n;++i) share[i]=std::min(1.,share[i]*keep);
    return voltage;
}
}
