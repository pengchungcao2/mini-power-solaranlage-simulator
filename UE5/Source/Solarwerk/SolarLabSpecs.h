#pragma once

#include "SolarGridCharging.h"
#include <algorithm>
#include <cmath>
#include <string_view>

// Data sheet of a comparison column and the ageing terms of its storage and
// modules. Display and comparison only: nothing here is saved, and a value
// that the tables do not hold stays unknown instead of being filled in.
namespace solar::labspecs
{
struct Fact
{
    std::string_view id;
    // Minus one is not known. See UE5/Tools/BuildStorageFacts.py.
    float nominalWh,warrantyYears,retentionPct,unitWh,throughputMWh,limitCycles;
    float specCycles,specFloorPct,standbyGridW,standbyBatteryW,gridWh;
};
inline constexpr Fact facts[]={
#include "SolarStorageFacts.inl"
};
constexpr const Fact* fact(std::string_view id)
{
    for(const auto& f:facts) if(f.id==id) return &f;
    return nullptr;
}
// The storage unit of a column in the tables, empty for several heads,
// racks and bare inverters.
template<class B> inline std::string_view storageId(const B& b)
{
    if(b.storage()<=0) return {};
    if(const auto* model=b.labModel()) return model->key;
    const auto p=storagecycle::forBuild(b);
    if(p.count==1 && p.device[0]) return p.device[0]->id;
    return {};
}
template<class B> inline std::string_view inverterId(const B& b)
{
    if(const auto* model=b.labModel();model && model->coupling!=1) return model->key;
    return pvplan::installed(b.stationUnit(0),b.map0()?b.map0Index():-1);
}

// Written warranty terms only: capacity floor after the warranty period, or
// earlier at the warranted cycles or energy throughput. Linear, whichever
// comes first. Without a written floor there is no projection.
struct Health
{
    bool known=false;
    double share=1.;
};
constexpr bool warranted(const Fact* f)
{
    return f && f->retentionPct>0.f && f->retentionPct<100.f &&
           (f->warrantyYears>0.f || f->limitCycles>0.f || (f->throughputMWh>0.f && f->unitWh>0.f));
}
inline Health health(const Fact* f,double nominalWh,double years,double cycles,double dischargedKWh)
{
    if(!warranted(f)) return {};
    double used=0.;
    if(f->warrantyYears>0.f) used=std::max(used,years/f->warrantyYears);
    if(f->limitCycles>0.f) used=std::max(used,cycles/f->limitCycles);
    if(f->throughputMWh>0.f && f->unitWh>0.f && nominalWh>0.)
        used=std::max(used,dischargedKWh*.001/(f->throughputMWh*nominalWh/f->unitWh));
    return {true,std::clamp(1.-(1.-f->retentionPct*.01)*std::max(0.,used),0.,1.)};
}

// Linear power warranty of the four modules, percent of rated power:
// research/spec/panels.md. The flexible module has no recorded terms.
struct PanelTerms
{
    double firstYear=-1.,laterYears=-1.;
    constexpr bool known() const { return firstYear>=0. && laterYears>=0.; }
};
inline constexpr PanelTerms panelTerms[4]={{1.,.40},{1.,.35},{1.,.40},{}};
constexpr PanelTerms panel(int index) { return index>=0 && index<4?panelTerms[index]:PanelTerms{}; }
constexpr double moduleShare(int index,double years)
{
    const auto t=panel(index);
    if(!t.known() || years<=0.) return 1.;
    const double lost=t.firstYear*(years<1.?years:1.)+t.laterYears*(years>1.?years-1.:0.);
    return lost<60.?1.-lost*.01:.4;
}

enum class Form : unsigned char
{
    Count,Watts,WattsFine,Volts,VoltRange,Amps,Percent,PercentWhole,PercentRange,KWh,MWh,Years,Cycles,Size
};
struct Line
{
    const char* label;
    Form form;
    // Which way is better when two columns differ: 1 higher, -1 lower, 0 none.
    signed char better;
};
inline constexpr int perPage=8,pageCount=4,lineCount=perPage*pageCount;
inline constexpr const char* pageNames[pageCount]={"PV-Eingang","Netz und Speicher","Laden und Wirkungsgrad","Lebensdauer und Gerät"};
inline constexpr Line lines[lineCount]={
    {"MPPT-Eingänge",Form::Count,1},
    {"PV-Leistung maximal",Form::Watts,1},
    {"Leistung je Eingang",Form::Watts,1},
    {"Eingangsspannung maximal",Form::Volts,1},
    {"MPPT-Spannungsbereich",Form::VoltRange,0},
    {"Startspannung",Form::Volts,-1},
    {"Eingangsstrom maximal",Form::Amps,1},
    {"Kurzschlussstrom maximal",Form::Amps,1},

    {"AC-Leistung im Test",Form::Watts,0},
    {"AC-Leistung maximal",Form::Watts,1},
    {"EU-Wirkungsgrad",Form::Percent,1},
    {"Notstromausgang",Form::Watts,1},
    {"Nennkapazität",Form::KWh,1},
    {"Ladestandsfenster",Form::PercentRange,0},
    {"Am Netz nutzbar, gemessen",Form::Percent,1},
    {"Entladeleistung maximal",Form::Watts,1},

    {"Ladeleistung aus PV",Form::Watts,1},
    {"Ladeleistung aus dem Netz",Form::Watts,1},
    {"Rundlauf AC zu AC",Form::Percent,1},
    {"Rundlauf bei kleiner Last",Form::Percent,1},
    {"Rundlauf über PV-Eingang",Form::Percent,1},
    {"Ladeleistung bei 5 °C",Form::Watts,1},
    {"Ladeleistung bei −5 °C",Form::Watts,1},
    {"Heizbedarf bei −5 °C",Form::Watts,-1},

    {"Garantie",Form::Years,1},
    {"Garantierte Kapazität",Form::PercentWhole,1},
    {"Garantierter Durchsatz",Form::MWh,1},
    {"Zyklen laut Datenblatt",Form::Cycles,1},
    {"Kapazität nach diesen Zyklen",Form::PercentWhole,1},
    {"Standby am Netz, gemessen",Form::WattsFine,-1},
    {"Standby aus dem Akku, gemessen",Form::WattsFine,-1},
    {"Abmessungen",Form::Size,0}
};
struct Cell
{
    bool known=false;
    double a=0.,b=0.,c=0.;
};
struct Sheet
{
    Cell cells[lineCount]{};
};

template<class B> inline Sheet sheet(const B& b,int testW,int maxW)
{
    Sheet s;
    auto set=[&](int row,double value,bool known=true){ if(known) s.cells[row]={true,value,0.,0.}; };
    const auto spec=b.spec();
    const auto* model=b.labModel();
    // PV side: the generated input table, never the module count in use.
    {
        const auto id=inverterId(b);
        const auto row=pvdata::lookup(id);
        const auto& in=row.limits;
        const int trackers=row.count>0?row.count:model && model->inputs>0?model->inputs:0;
        set(0,trackers,trackers>0);
        const double total=model && model->pv>0?model->pv:in.pMax>0. && row.count>0?in.pMax*row.count:0.;
        set(1,total,total>0.);
        set(2,in.pMax,in.pMax>0.);
        set(3,in.vMax,in.vMax>0.);
        if(in.mpptMin>0. && in.mpptMax>0.) s.cells[4]={true,in.mpptMin,in.mpptMax,0.};
        set(5,in.vStart,in.vStart>0.);
        set(6,in.iMax,in.iMax>0.);
        set(7,in.iscMax,in.iscMax>0.);
    }
    set(8,testW,testW>0);
    set(9,maxW,maxW>0);
    if(model && model->euroEfficiency>0.) set(10,model->euroEfficiency);
    else if(b.map0()) set(10,mapSeries::model[b.map0Index()].efficiency);
    set(11,spec.backupLimitW,spec.backupLimitW>0.);
    const double wh=spec.storageWh;
    if(wh>0.)
    {
        set(12,wh*.001);
        const auto unit=gridcharge::device(b);
        const gridcharge::detail::System sys(spec,unit);
        const auto profile=spec.storage;
        const bool mapped=profile.count>0;
        if(mapped) s.cells[13]={true,(1.-sys.cap/wh)*100.,100.,0.};
        const auto* f=fact(storageId(b));
        // The measurement belongs to the unit without added packs.
        if(f && f->gridWh>0.f && f->nominalWh>0.f && std::abs(f->nominalWh-wh)<1.)
            set(14,100.*f->gridWh/f->nominalWh);
        set(15,sys.outW,sys.outW>0.);
        const double direct=spec.dcChargeW>0.?spec.dcChargeW:spec.acChargeW>0.?spec.acChargeW:0.;
        set(16,direct,direct>0.);
        set(17,unit.chargeW,unit.supported);
        if(profile.count==1 && profile.device[0])
        {
            const auto& r=*profile.device[0];
            set(18,r.ac*100.,r.ac>0.);
            set(19,r.low*100.,r.low>0.);
            set(20,r.pv*100.,r.pv>0.);
        }
        // Cold weather from the temperature model of the storage, outdoors.
        if(mapped || !profile.thermalOnly.empty())
        {
            auto cold=profile;
            cold.thermal=true;
            cold.indoor=false;
            const double in=sys.pvW,out=sys.outW;
            const auto at=[&](double t){
                return cold.count?storagecycle::limits(cold,t,in,out):
                    storagecycle::singleClimate(cold.thermalOnly,cold.path,t,in,out);
            };
            const auto mild=at(20.),cool=at(5.),frost=at(-5.);
            // Only where the model has a family curve: otherwise the three equal.
            if(cool.chargeW<mild.chargeW-1.e-6 || frost.chargeW<mild.chargeW-1.e-6 || frost.heatW>0.)
            {
                set(21,cool.chargeW);
                set(22,frost.chargeW);
                set(23,frost.heatW);
            }
        }
        if(f)
        {
            set(24,f->warrantyYears,f->warrantyYears>0.f);
            if(warranted(f))
            {
                set(25,f->retentionPct);
                if(f->throughputMWh>0.f && f->unitWh>0.f) set(26,f->throughputMWh*wh/f->unitWh);
            }
            const double cycles=f->specCycles>0.f?f->specCycles:f->limitCycles;
            set(27,cycles,cycles>0.);
            const double floor=f->specCycles>0.f?f->specFloorPct:f->limitCycles>0.f?f->retentionPct:-1.;
            set(28,floor,cycles>0. && floor>0.);
            set(29,f->standbyGridW,f->standbyGridW>=0.f);
            set(30,f->standbyBatteryW,f->standbyBatteryW>=0.f);
        }
    }
    if(model && model->width>0.) s.cells[31]={true,model->width,model->height,model->depth};
    return s;
}

// Columns holding the best value of one line, as bits. Nothing is marked
// with fewer than two known values or when all of them agree.
inline int best(const Sheet* sheets,int columns,int row)
{
    if(row<0 || row>=lineCount || !lines[row].better) return 0;
    const double way=lines[row].better;
    double top=0.,low=0.;
    int known=0;
    for(int c=0;c<columns;++c)
    {
        const auto& cell=sheets[c].cells[row];
        if(!cell.known) continue;
        const double v=cell.a*way;
        if(!known || v>top) top=v;
        if(!known || v<low) low=v;
        ++known;
    }
    if(known<2 || top-low<1.e-9) return 0;
    int mask=0;
    for(int c=0;c<columns;++c)
        if(sheets[c].cells[row].known && sheets[c].cells[row].a*way>top-1.e-9) mask|=1<<c;
    return mask;
}
}
