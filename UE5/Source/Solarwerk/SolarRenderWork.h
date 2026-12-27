#pragma once

// Static scene batches are ordered by the painter. Only trim exact matches
// at the two ends: no hashes, tolerances or changes to instance ordering.
namespace solar::render
{
struct Range
{
    int first, end;
    constexpr int size() const { return end-first; }
};

template<typename Equal>
inline Range changes(int existing,int count,Equal equal)
{
    int first=0,end=existing<count?existing:count;
    while(first<end && equal(first)) ++first;
    while(end-first>1 && equal(end-1)) --end;
    return {first,end};
}

// UE removes one item at a time. For major layout changes clear and add
// as before. Likewise avoid shifting a large new tail for a tiny prefix.
constexpr bool incremental(int existing,int count)
{
    return existing>0 && count>0 && existing-count<=8 && existing>=count/4;
}

struct Sky
{
    float cloud,overcast;
    constexpr Sky(float rain,float flakes,float cover)
        :cloud(.72f*cover+(rain>flakes?rain:flakes)),overcast(cover)
    {
        if(cloud>1.f) cloud=1.f;
    }
    constexpr float sunlight(float base) const { return cloud>0.f?base*(1.f-.74f*cloud):base; }
    constexpr float fill(float base) const { return cloud>0.f && overcast>0.f?base*(1.f+.17f*overcast):base; }
};

// The particle system restarts from the same seed every frame. Keep the
// six draws per particle once, and resume the stream for panel glints.
template<typename Stream>
struct Precipitation
{
    static constexpr int rain=2680,snow=1970;
    struct Drop {float speed,drift,offset,x,y,radius;};
    Drop drops[rain];
    Stream glints{34761};
    Precipitation()
    {
        for(auto& d:drops)
            d={glints.FRand(),glints.FRand(),glints.FRand(),glints.FRand(),glints.FRand(),glints.FRand()};
    }
};
}
