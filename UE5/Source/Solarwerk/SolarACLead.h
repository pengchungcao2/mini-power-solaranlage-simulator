#pragma once
#include <algorithm>
#include <cmath>
#include <string_view>

// Finished Schuko leads only. Fixed wiring, internal battery cables, PV
// strings and legacy half-metre receipts have separate accounting.
namespace solar::aclead
{
enum class State { Supplied,Owned,Purchase,Unavailable,TooLong,Pending,Fixed,Invalid };
struct Rule
{
    int suppliedCm=0;
    bool longLead=false,fixed=false;
    int initialCents=0; // separate lead included in the proposed purchase, not the bare inverter
};
inline constexpr int item10108=3790; // 2026-12-28 DE, 0% qualifying VAT
inline constexpr int longCm=1500;
inline constexpr Rule solix{300,true},hoymiles{500},zendure{300},hardwired{0,false,true};
constexpr Rule unitRule(int unit)
{
    switch(unit)
    {
        case 0: case 1: case 5: case 6: case 17: case 18: case 19: return hoymiles;
        case 25: return {300}; // NEP + 2 RENEPV, kit 82450
        case 31: return {500,false,false,1990}; // HMS-400, add SKU 11101 once
        case 2: case 4: case 30: return solix;
        case 3: case 23: return zendure;
        case 7: return {150}; // STREAM Ultra German bundle
        case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15:
        case 20: case 21: case 26: case 27: case 28: case 29: return hardwired;
        default: return {}; // No inferred cable length from a different SKU.
    }
}
constexpr Rule storeRule(int store)
{
    if(store==6 || store==7) return hardwired; // STREAM Gateway, fixed connection
    if(store==3) return solix;
    if(store==1 || store==2 || store==4 || store==5) return zendure;
    return {};
}
constexpr Rule labRule(std::string_view key)
{
    if(key=="sb2pro" || key=="sb2plus" || key=="sb2ac") return solix;
    if(key.starts_with("sf") || key=="hallhyper2000" || key=="hyper2000") return zendure;
    if(key=="msa2" || key=="hb1920ac") return hoymiles;
    return {};
}
struct Result
{
    State state=State::Invalid;
    double cm=0.,metres=0.;
    int cents=0;
    bool allowed() const { return state!=State::Invalid && state!=State::TooLong; }
    int shortenCm() const { return state==State::TooLong?std::max(1,int(std::ceil(cm-metres*100.))):0; }
    // Existing row.number was always 0 for AC. Non-zero codes identify a
    // finished product. 150 denotes the only fractional length (150 cm).
    int number() const { return metres==1.5?150:int(metres); }
};
constexpr double metres(int number) { return number==150?1.5:double(number); }
inline Result choose(Rule rule,double cm,bool owns15=false)
{
    if(!std::isfinite(cm) || cm<0. || cm>1.e7) return {};
    if(rule.fixed) return {State::Fixed,cm};
    // A missing stock length changes the warning, never the 15 m plug limit.
    if(cm>longCm) return {State::TooLong,cm,longCm*.01};
    if(!rule.suppliedCm) return {State::Pending,cm};
    if(cm<=rule.suppliedCm) return {State::Supplied,cm,rule.suppliedCm*.01};
    if(rule.longLead)
        return owns15?Result{State::Owned,cm,15.}:Result{State::Purchase,cm,15.,item10108};
    return {State::Unavailable,cm}; // No shop item and no per-metre charge.
}
constexpr bool invoice(Rule rule,int number,int amount,int cents)
{
    if(!number) return amount>=2 && amount<=100000 && cents==amount*50;
    if(amount!=1 || !rule.suppliedCm) return false;
    if(number==15) return rule.longLead && cents==item10108;
    return (number==3 || number==5 || number==150) && metres(number)*100.==rule.suppliedCm && cents==rule.initialCents;
}
}
