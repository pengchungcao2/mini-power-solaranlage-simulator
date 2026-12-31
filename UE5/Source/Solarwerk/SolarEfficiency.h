#pragma once
#include "SolarLabModels.h"
#include "SolarStorageCycle.h"
#include <string_view>

// European weighted PV -> AC efficiency in percent. No battery round trips,
// peak ratings, design limits or shop prices are inferred from these data.
// Sources, cohorts and calibration: research/spec/efficiency-014.md.
namespace solar::efficiency
{
struct Weighted
{
    double percent;
    int basis; // 1 individual, 2 same brand, 3 same class
    int samples=1;
};
struct Sample { std::string_view brand; double percent; };
inline constexpr Sample benchmarks[]={
    {"Hoymiles",96.}, // HF-800-WB
    {"Hoymiles",93.}, // HM-1500
    {"Hoymiles",(94.5+93.5)/2.}, // HMS-800W-2T, two labs count once
    // Energies 17 (2024), Table 1, successfully tested units >=400 W.
    {"Hoymiles",95.}, {"Hoymiles",94.7}, {"Hoymiles",92.5},
    {"Envertech",94.6}, {"Deye",94.5}, {"Huaju",94.5},
    {"Involar",94.3}, {"Bosswerk",94.3}, {"Technaxx",94.2},
    {"APsystems",94.1}, {"Anker",93.6}, {"APsystems",93.},
    {"EcoFlow",92.7}, {"NEP",92.5}, {"Tsun",92.4}
};
constexpr Weighted microMean(std::string_view brand={})
{
    double sum=0.,same=0.;
    int n=0,own=0;
    for(const auto& row:benchmarks)
    {
        sum+=row.percent; ++n;
        if(row.brand==brand) { same+=row.percent; ++own; }
    }
    for(const auto& model:labModels)
    {
        if(model.wh || !(model.euroEfficiency>0. && model.euroEfficiency<=100.)) continue;
        sum+=model.euroEfficiency; ++n;
        const std::string_view name=model.name;
        if(!brand.empty() && name.substr(0,name.find(' '))==brand)
        { same+=model.euroEfficiency; ++own; }
    }
    return own?Weighted{same/own,2,own}:Weighted{sum/n,3,n};
}
inline constexpr auto portable=microMean();
inline constexpr auto hoymiles=microMean("Hoymiles");
inline constexpr auto ecoflow=microMean("EcoFlow");
inline constexpr auto anker=microMean("Anker");
inline constexpr auto nep=microMean("NEP");
// A DC buffer has no grid converter. Estimate its storage-only round trip
// from comparable measured solar -> cells -> AC paths, removing exactly
// one estimated output conversion. The host inverter stays in systemFactor.
constexpr Weighted bufferTrip(std::string_view key)
{
    using storagecycle::find;
    const double sb3=find("sb3pro")->pv, sb4=find("sb4pro")->pv;
    const double sf=find("sf2400pro")->pv;
    const double ef1=find("stream5000")->pv, ef2=find("streamultra")->pv;
    if(key=="sb1") return {10000.*(sb3+sb4)/2./anker.percent,2,2};
    if(key=="pvhub1200" || key=="pvhub2000") return {10000.*sf/portable.percent,2,1};
    return {10000.*(sb3+sb4+sf+ef1+ef2)/5./portable.percent,3,5};
}
template<class B> inline Weighted conversion(const B& b)
{
    if(const auto* model=b.labModel();model && model->coupling==0)
    {
        if(model->euroEfficiency>0.) return {model->euroEfficiency,1};
        return microMean(std::string_view(model->name).substr(0,std::string_view(model->name).find(' ')));
    }
    // AC add-ons and DC buffers retain the actual PV inverter.
    if(b.map0()) return {b.mapEfficiency(),1};
    if(b.unit>=8 && b.unit<=15) return {b.unit==8 || b.unit==12?97.6:98.,1};
    if(b.unit==20 || b.unit==21) return {98.,1};
    switch(b.unit)
    {
    case 0: case 1: case 5: case 6: case 17: case 18: case 19: case 31: return hoymiles;
    case 7: case 16: return ecoflow;
    case 2: case 4: case 30: return anker;
    case 25: return nep;
    default: return portable;
    }
}
// Fix the field baseline at the original 25-unit reference. Changes to
// the catalogue must not change unrelated models' non-inverter losses.
// Provenance describes uncertainty only. The optical and weather terms
// belong to the irradiance and minute models, never to measured AC data.
inline constexpr double fieldReferencePercent=93.888;
inline constexpr double fieldReferenceFactor=.86;
inline constexpr double otherFactor=fieldReferenceFactor/(fieldReferencePercent*.01);
inline constexpr double systemFactor(Weighted value)
{
    return fieldReferenceFactor*(value.percent/fieldReferencePercent);
}
template<class B> inline double systemFactor(const B& b)
{
    return systemFactor(conversion(b));
}
}
