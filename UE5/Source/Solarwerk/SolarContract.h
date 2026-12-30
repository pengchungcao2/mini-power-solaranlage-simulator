#pragma once
#include <array>
#include <string>
#include <string_view>

// Session-only terms for comparing recommendations. Neither the saved home
// nor past bills use this tariff. Keep the two rates in 1/10000 of a cent,
// the annual standing charge in whole cents.
namespace solar::contract
{
using Terms=std::array<int,3>;
inline constexpr Terms defaults{379700,0,0};
inline Terms applied=defaults;
inline unsigned changes=0;
inline double price() { return applied[0]/1000000.; }
inline double fixedAnnual() { return applied[1]/100.; }
inline double feedIn() { return applied[2]/1000000.; }
inline unsigned revision() { return changes; }

inline std::string format(int field,int amount)
{
    const int scale=field==1?100:10000;
    auto decimals=std::to_string(scale+amount%scale).substr(1);
    while(decimals.size()>2 && decimals.back()=='0') decimals.pop_back();
    return std::to_string(amount/scale)+","+decimals;
}

// Parse without depending on the Windows locale. Reject unfinished edits,
// negative amounts and excess precision rather than changing the amount.
inline int parse(int field,std::string_view text)
{
    const int precision=field==1?2:4;
    int result=0,whole=0,places=-1;
    for(char key:text)
    {
        if((key==',' || key=='.') && places<0) { places=0; continue; }
        if(key<'0' || key>'9') return -1;
        if(places<0) { if(++whole>8-precision) return -1; }
        else if(++places>precision) return -1;
        result=result*10+key-'0';
    }
    if(text.empty() || !places) return -1;
    for(int i=places<0?0:places;i<precision;++i) result*=10;
    return result;
}

struct Editor
{
    bool visible=false,direct=false,replace=true;
    int focus=0;
    std::array<std::string,3> fields;
    void select(int field) { focus=field; replace=true; }
    void load(const Terms& values)
    {
        for(int i=0;i<3;++i) fields[i]=format(i,values[i]);
        select(0);
    }
    void type(char key)
    {
        auto& value=fields[focus];
        if(replace) value.clear();
        replace=false;
        if(key=='.') key=',';
        if(key==',' && value.empty()) value="0";
        if(value.size()<12) value.push_back(key);
    }
    void erase(bool all)
    {
        auto& value=fields[focus];
        if(all) value.clear();
        else if(!value.empty()) value.pop_back();
        replace=false;
    }
    bool apply()
    {
        Terms next{};
        for(int i=0;i<3;++i)
        {
            next[i]=parse(i,fields[i]);
            if(next[i]<0) { select(i); return false; }
        }
        if(next!=applied) { applied=next; ++changes; }
        visible=false;
        return true;
    }
};

inline Editor editor;
inline void open(bool direct=false)
{
    editor.load(applied);
    editor.direct=direct;
    editor.visible=true;
}
}
