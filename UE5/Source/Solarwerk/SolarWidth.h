#pragma once

#include <string>
#include <string_view>

// A detached measurement. Examples never alter the installed system,
// module dimensions or the usable area in the 3D planner.
namespace solarwidth
{
struct Row
{
    int available,panels,span,gap; // horizontal dimensions in millimetres
    constexpr bool valid() const
    {
        return available>=1 && available<=999999 && panels>=1 && panels<=999 &&
               span>=1 && span<=999999 && gap>=0 && gap<=999999;
    }
    // Only the interior gaps count. Even the largest valid row fits int32.
    constexpr int minimum() const { return valid()?panels*span+(panels-1)*gap:0; }
    constexpr int spare() const { return valid()?available-minimum():0; }
    constexpr bool fits() const { return valid() && spare()>=0; }
    bool operator==(const Row&) const=default;
};
inline constexpr Row examples[]={{7000,6,1159,40},{4300,4,1159,40}};

// Decimal metres to integer millimetres, without rounding away an overhang.
// The editable text can be temporarily invalid while the user is typing.
inline int read(std::string_view text,bool length)
{
    if(text.empty()) return -1;
    int number=0,places=-1,digits=0;
    for(char c:text)
    {
        if(length && (c==',' || c=='.') && places==-1) { places=0; continue; }
        if(c<'0' || c>'9' || places==3 || (places==-1 && digits==3)) return -1;
        number=number*10+(c-'0');
        ++digits;
        if(places>=0) ++places;
    }
    if(!digits) return -1;
    if(length) for(int i=places<0?0:places;i<3;++i) number*=10;
    return number;
}
inline std::string metres(int mm)
{
    return std::to_string(mm/1000)+","+std::to_string(1000+mm%1000).substr(1);
}
struct Form
{
    std::string field[4];
    int focus=0;
    bool replace=true;
    Form() { choose(0); }
    Row row() const { return {read(field[0],true),read(field[1],false),read(field[2],true),read(field[3],true)}; }
    void select(int i) { focus=i; replace=true; }
    void choose(int i)
    {
        const auto& preset=examples[i];
        field[0]=metres(preset.available);
        field[1]=std::to_string(preset.panels);
        field[2]=metres(preset.span);
        field[3]=metres(preset.gap);
        select(0);
    }
    void type(char c)
    {
        auto& value=field[focus];
        if(replace) value.clear();
        replace=false;
        if(c=='\b') { if(!value.empty()) value.pop_back(); }
        else if(value.size()<10) value+=c;
    }
    void step(int i,int by)
    {
        select(i);
        const int n=read(field[i],i!=1);
        if(n<0) return;
        const int low=i==3?0:1,high=i==1?999:999999;
        const int value=n+by<low?low:n+by>high?high:n+by;
        if(n!=value) field[i]=i==1?std::to_string(value):metres(value);
    }
};

inline bool active=false;
inline Form form;
inline void open() { active=true; form.select(0); }

// Use the same letterboxed rectangles for hit testing and rendering.
template<class Rect>
struct Layout
{
    static constexpr Rect back{48,34,204,52};
    static constexpr Rect sample(int i) { return {70.f+274.f*i,179,262,54}; }
    static constexpr Rect input(int i) { return {132.f,307.f+111.f*i,412,60}; }
    static constexpr Rect step(int i,int by) { return {by<0?70.f:554.f,input(i).y,52,60}; }
};
}
