#pragma once
namespace solar
{
// HIT-10/12/15/20L-G3 has four separate trackers. Each simulated run
// terminates on its own MPPT (see SolarWire.inl).
inline unsigned long long tigoMaskFor(const Build& b,int i)
{
    if(!b.stringInverter() || b.huawei() || b.solarbankMax() || b.flex() || b.count<5 || b.count>40 ||
       i<0 || i>=b.count || b.optimized(i)) return 0;
    const int n=b.strings(), branch=b.lines[i].port*n/b.count;
    unsigned long long mask=0;
    bool mixed=false;
    double voltage=0.;
    for(int j=0;j<b.count;++j) if(b.lines[j].port*n/b.count==branch)
    {
        mask|=1ULL<<j;
        if(b.angle(i)!=b.angle(j) || b.panelTilt(i)!=b.panelTilt(j)) mixed=true;
        voltage+=b.watts()==500?33.50:b.watts()==480?34.50:33.22;
    }
    if(voltage<150. || voltage>900.) return 0;
    return (mixed?mask:1ULL<<i)&~b.tigoMask;
}
inline bool tigoLayoutOK(const Build& b)
{
    if(!b.tigoMask) return true;
    if(b.count<5 || b.count>40 || b.flex() || !b.stringInverter() || b.huawei() || b.solarbankMax() || b.tigoMask>>b.count) return false;
    for(int i=0;i<b.count;++i) if(b.optimized(i))
        for(int j=0;j<b.count;++j)
            if(!b.optimized(j) && b.lines[i].port*b.strings()/b.count==b.lines[j].port*b.strings()/b.count &&
               (b.angle(i)!=b.angle(j) || b.panelTilt(i)!=b.panelTilt(j))) return false;
    return true;
}
inline double shadeAt(const Build& b,int i,int month,double hour)
{
    if(i<0 || i>=b.count || month<1 || month>12 || !std::isfinite(hour)) return 0.;
    const energy::Sky sky(b.city,month-1,0,b.localWeather);
    return b.spec().shadows.beamCover(i,sky.at(hour));
}
}
