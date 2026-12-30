#pragma once
#include <algorithm>
#include "SolarModel.h"

// Native model data in, text for existing HUD labels out. No actor state,
// layout, palette or scheduling here. Production is never run by a label.
// The engine and the existing HUD test stand-ins both provide FString and solarui::Num.
namespace solarpvtext
{
using Plan=solar::pvplan::Plan;
using Year=solar::energy::InputYear;
using Level=solar::stringcheck::Level;

// One row at a time: selected cable, or the most important unresolved
// input when summarising the whole array. Never let a data gap hide a fault.
inline int Focus(const Plan& P,int Panel=-1)
{
    if(!P.groups) return -1;
    if(Panel>=0 && Panel<P.count) return P.channel[Panel];
    int Limited=-1,Missing=-1;
    for(int K=0;K<P.groups;++K)
    {
        const auto F=P.finding(K);
        if(P.badWiring(K) || F.worst()==Level::Unsafe) return K;
        if(Limited<0 && (F.current==Level::Limited || F.power==Level::Limited || F.window==Level::Limited)) Limited=K;
        if(Missing<0 && !F.complete()) Missing=K;
    }
    return Limited>=0?Limited:Missing>=0?Missing:0;
}

inline FString Input(const Plan& P,int K)
{
    if(!P.valid(K)) return TEXT("MPPT");
    bool Multiple=false;
    for(int I=0;I<P.groups;++I) if(P.station(I)!=P.station(K)) Multiple=true;
    if(Multiple) return FString::Printf(TEXT("Gerät %d · MPPT %d"),P.station(K)+1,P.tracker(K)+1);
    return FString::Printf(TEXT("MPPT %d"),P.tracker(K)+1);
}

inline FString Detail(const Plan& P,int K)
{
    using solarui::Num;
    if(!P.valid(K)) return TEXT("MPPT · Daten fehlen");
    const auto F=P.finding(K);
    const auto Reason=P.reason(K);
    const auto Limit=solar::pvdata::input(P.id(K),P.tracker(K),P.mode(K));
    const auto Module=solar::pvdata::module(P.moduleIndex);
    FString Line=Input(P,K)+TEXT(" · ");
    const auto Pair=[](double A,double B,const TCHAR* Unit)
    {
        return solarui::Num(A,2)+TEXT("/")+solarui::Num(B,2)+TEXT(" ")+Unit;
    };
    if(Reason=="unequalStrings") return Line+TEXT("Ungleiche Stringlängen");
    if(Reason=="wiring") return Line+TEXT("Anschluss unzulässig");
    if(Reason=="voltage") Line+=FString(TEXT("Voc kalt "))+Pair(F.vocCold,Limit.vMax,TEXT("V"));
    else if(Reason=="shortCircuit") Line+=FString(TEXT("Isc "))+Pair(F.iShort,Limit.iscMax,TEXT("A"));
    else if(Reason=="window")
    {
        const auto V=Module.vmp*P.wiring(K).series;
        const double Low=F.vmpHot>0.?F.vmpHot:V,High=F.vmpCold>0.?F.vmpCold:V;
        const double Floor=std::max(Limit.vStart,Limit.mpptMin);
        if(Low<Floor) Line+=FString(TEXT("Vmp "))+Pair(Low,Floor,TEXT("V min."));
        else Line+=FString(TEXT("Vmp "))+Pair(High,Limit.mpptMax,TEXT("V max."));
    }
    else if(Reason=="current")
    {
        const double Socket=solar::pvdata::portLimit(P.id(K),P.tracker(K),P.mode(K));
        if(Socket>0. && Module.imp>Socket) Line+=FString(TEXT("Stecker "))+Pair(Module.imp,Socket,TEXT("A"));
        else Line+=FString(TEXT("Imp "))+Pair(F.iOperating,Limit.iMax,TEXT("A"));
    }
    else if(Reason=="power") Line+=Num(F.pArray,0)+TEXT("/")+Num(Limit.pMax,0)+TEXT(" W");
    else if(Reason=="ok") return Line+TEXT("Passend");
    else return Line+TEXT("Daten fehlen");
    // STC power clipping and annual energy loss are different quantities.
    // Keep power clipping visible even when the short-circuit rule blocks.
    if(F.power==Level::Limited) Line+=FString(TEXT(" · P −"))+Num(100.*F.clipShare,1)+TEXT(" %");
    if(!F.complete() && F.worst()!=Level::Unsafe) Line+=TEXT(" · offen");
    return Line;
}

inline FString Advice(const Plan& P,int K)
{
    const auto Reason=P.reason(K);
    if(Reason=="unequalStrings") return TEXT("Strings gleich lang belegen");
    if(Reason=="wiring") return TEXT("Andere Eingänge wählen");
    if(Reason=="voltage") return TEXT("String verkürzen");
    if(Reason=="window") return TEXT("Stringlänge anpassen");
    if(Reason=="unknown") return TEXT("Daten bestätigen lassen");
    if(Reason=="ok") return TEXT("Belegung beibehalten");
    if(P.wiring(K).parallel>1) return TEXT("Auf weitere MPPT verteilen");
    return TEXT("Anderes Gerät wählen");
}

inline FString Loss(const Year& Y)
{
    if(Y.reference<=0.) return TEXT("Jahresverlust offen");
    const double Percent=100.*Y.fraction();
    const auto Share=Y.discourage() && Percent<10.05?FString(TEXT(">10")):
        Percent>0. && Percent<.05?FString(TEXT("<0,1")):solarui::Num(Percent,1);
    const auto KWh=Y.lost()>0. && Y.lost()<.05?FString(TEXT("<0,1")):solarui::Num(Y.lost(),1);
    return FString(TEXT("Verlust "))+KWh+TEXT(" kWh/J (")+Share+TEXT(" %)");
}
}
