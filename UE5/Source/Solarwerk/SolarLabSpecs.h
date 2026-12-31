#pragma once

#include "SolarGridCharging.h"
#include "SolarStandby.h"
#include <algorithm>
#include <cmath>
#include <string_view>

// Data sheet of a comparison column and the ageing of its storage and
// modules. Display and comparison only: nothing here is saved. A reading of
// the model itself comes first, then the brand or class mean that the sheets
// in research/spec carry for it. What the sheets mark as not transferable
// stays unknown.
namespace solar::labspecs
{
struct Fact
{
    std::string_view id;
    // Minus one is not known. See UE5/Tools/BuildStorageFacts.py.
    float nominalWh,warrantyYears,retentionPct,unitWh,throughputMWh,limitCycles;
    float specCycles,specFloorPct,standbyGridW,standbyBatteryW,gridSharePct;
    float fadeYearPct,fadeCyclesPct,floorPct,acTripPct;
    // Where fade, standby and AC to AC come from: 1 the model itself (terms
    // or a test), 2 the mean of its brand, 3 the mean of its class.
    float fadeBasis,idleBasis,tripBasis;
};
inline constexpr Fact facts[]={
#include "SolarStorageFacts.inl"
};
constexpr const Fact* recordedFact(std::string_view id)
{
    for(const auto& f:facts) if(f.id==id) return &f;
    return nullptr;
}
// Keep the controller's measured conversion and fade profiles. Only the
// additional batteries contribute capacity and their estimated BMS draw.
constexpr Fact extendedAC(const solar::standby::Draw& draw)
{
    Fact f=*recordedFact(solar::standby::trialBase(draw.id));
    f.id=draw.id;
    f.nominalWh*=float(solar::standby::streamHeads(draw.id));
    f.nominalWh+=float(solar::standby::additionalAB3000X(draw.id))*recordedFact("ab3000x")->nominalWh;
    f.standbyGridW=float(draw.awakeW*draw.gridShare);
    f.standbyBatteryW=float(draw.awakeW*(1.-draw.gridShare));
    if(solar::standby::additionalAB3000X(draw.id)) f.idleBasis=3; // Class mean for the added BMS.
    return f;
}
inline constexpr Fact extendedFacts[]={
    extendedAC(solar::standby::extendedDraws[0]),extendedAC(solar::standby::extendedDraws[1]),
    extendedAC(solar::standby::extendedDraws[2]),extendedAC(solar::standby::extendedDraws[3]),
    extendedAC(solar::standby::extendedDraws[4])
};
constexpr const Fact* fact(std::string_view id)
{
    for(const auto& row:extendedFacts) if(row.id==id) return &row;
    return recordedFact(id);
}
// The storage unit of a column in the tables. Several equal heads share the
// row of one head, expansion packs follow their host. Empty for bare
// inverters and for equipment the tables do not list.
template<class B> inline std::string_view storageId(const B& b)
{
    if(b.storage()<=0) return {};
    if(const auto* model=b.labModel()) return model->key;
    if(b.hasACStore()) return solar::standby::acKey(b.acStore);
    const auto p=storagecycle::forBuild(b);
    if(p.count>=1 && p.device[0])
    {
        for(int i=1;i<p.count;++i) if(p.device[i]!=p.device[0]) return {};
        return p.device[0]->id;
    }
    if(b.map0()) return "luna7e1";
    if(b.stringInverter()) return b.huawei()?"luna14s1":"hit-unassigned";
    return {};
}
template<class B> inline std::string_view inverterId(const B& b)
{
    if(const auto* model=b.labModel();model && model->coupling!=1) return model->key;
    return pvplan::installed(b.stationUnit(0),b.map0()?b.map0Index():-1);
}

// Whether the warranty itself states a capacity floor. Decides only what the
// data sheet calls warranted, not whether a column ages.
constexpr bool warranted(const Fact* f)
{
    return f && f->retentionPct>0.f && f->retentionPct<100.f &&
           (f->warrantyYears>0.f || f->limitCycles>0.f || (f->throughputMWh>0.f && f->unitWh>0.f));
}

// Capacity fade of a storage unit, research/spec/storage-aging-filled.md:
// percent of the nominal capacity a year and per 100 equivalent full cycles.
// The worse of the two counts, they do not add up. Equipment outside the
// table takes separate brand means for calendar and cycle fade.
struct Fade
{
    double year=3.069,cycles=.574;
};
constexpr Fade fade(const Fact* f)
{
    return f && f->fadeYearPct>0.f && f->fadeCyclesPct>0.f?Fade{f->fadeYearPct,f->fadeCyclesPct}:Fade{};
}
struct Health
{
    bool known=false;
    double share=1.;
};
constexpr Health health(Fade rate,double years,double cycles)
{
    const double a=rate.year*(years>0.?years:0.),b=rate.cycles*(cycles>0.?cycles:0.)*.01;
    const double lost=a>b?a:b;
    return {true,lost<100.?1.-lost*.01:0.};
}

// Standby of a storage unit: watts drawn at the grid and from the battery
// while it neither charges nor discharges. The row of SolarStandby.h, which
// the year, the live game and the test also charge over time; the older
// sheet research/spec/storage-standby.csv only where that table has no row.
struct Standby
{
    bool known=false;
    double gridW=0.,batteryW=0.;
};
constexpr Standby standby(const Fact* f)
{
    if(!f) return {};
    if(const auto* d=solar::standby::find(f->id)) return {true,d->gridW(),d->batteryW()};
    if(f->standbyGridW<0.f && f->standbyBatteryW<0.f) return {};
    return {true,f->standbyGridW>0.f?f->standbyGridW:0.,f->standbyBatteryW>0.f?f->standbyBatteryW:0.};
}

// The tariff comparison and the data sheet must include the same pack BMS
// consumption. Fixed kits already include their original packs in the row.
template<class B> inline Standby standbyFor(const B& b)
{
    // The sheet remains available when the user turns own draw off for an
    // A/B test. Count each installed head and extension exactly as dispatch.
    if(b.storage()<=0.) return {};
    const auto draw=storagecycle::ownDraw(b,true);
    return {draw.awakeW>0.,draw.awakeGridW,draw.awakeBatteryW()};
}

// Linear power warranty of the four modules, percent of rated power, and its
// length in years: research/spec/pv-degradation.csv. The data sheet of the
// flexible module states no rate, it takes the mean of the other three.
struct PanelTerms
{
    double firstYear=-1.,laterYears=-1.,years=-1.;
    constexpr bool known() const { return firstYear>=0. && laterYears>=0.; }
};
inline constexpr PanelTerms panelTerms[4]={{1.,.40,30.},{1.,.35,30.},{1.,.40,30.},{1.,.383,25.}};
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
    Count,Watts,WattsFine,Volts,VoltRange,Amps,Percent,PercentFine,PercentWhole,PercentRange,KWh,MWh,Years,Cycles,Size,Celsius
};
struct Line
{
    const char* label;
    Form form;
    // Which way is better when two columns differ: 1 higher, -1 lower, 0 none.
    signed char better;
};
inline constexpr int perPage=8,pageCount=6,lineCount=perPage*pageCount;
inline constexpr const char* pageNames[pageCount]={"PV-Eingang","Netz und Speicher","Laden und Wirkungsgrad","Temperatur","Alterung","Garantie und Standby"};
// Line numbers used outside the table itself.
inline constexpr int lineClimate=24,lineAging=32,lineTerms=40;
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
    {"Ladestandsfenster im Test",Form::PercentRange,0},
    {"Entladegrenze des Geräts",Form::PercentWhole,-1},
    {"Am Netz nutzbar",Form::Percent,1},

    {"Entladeleistung maximal",Form::Watts,1},
    {"Ladeleistung aus PV",Form::Watts,1},
    {"Ladeleistung aus dem Netz",Form::Watts,1},
    {"Rundlauf AC zu AC",Form::Percent,1},
    {"Rundlauf bei kleiner Last",Form::Percent,1},
    {"Rundlauf über PV-Eingang",Form::Percent,1},
    {"Wirkungsgrad im Test",Form::Percent,1},
    {"Verlust je gespeicherter kWh",Form::KWh,-1},

    {"Temperatur am Speicher jetzt",Form::Celsius,0},
    {"Ladeleistung jetzt",Form::Watts,1},
    {"Entladeleistung jetzt",Form::Watts,1},
    {"Zellwirkungsgrad jetzt",Form::Percent,1},
    {"Heizbedarf jetzt",Form::Watts,-1},
    {"Ladeleistung bei 5 °C",Form::Watts,1},
    {"Ladeleistung bei −5 °C",Form::Watts,1},
    {"Heizbedarf bei −5 °C",Form::Watts,-1},

    {"Akku: Verlust je Jahr",Form::PercentFine,-1},
    {"Akku: Verlust je 100 Zyklen",Form::PercentFine,-1},
    {"Kapazität nach 10 Jahren",Form::Percent,1},
    {"Zyklen laut Datenblatt",Form::Cycles,1},
    {"Kapazität nach diesen Zyklen",Form::PercentWhole,1},
    {"Modul: Verlust im ersten Jahr",Form::PercentFine,-1},
    {"Modul: Verlust je Folgejahr",Form::PercentFine,-1},
    {"Modulleistung nach 25 Jahren",Form::Percent,1},

    {"Garantie",Form::Years,1},
    {"Garantierte Kapazität",Form::PercentWhole,1},
    {"Garantierter Durchsatz",Form::MWh,1},
    {"Leistungsgarantie Modul",Form::Years,1},
    {"Standby am Netz",Form::WattsFine,-1},
    {"Standby aus dem Akku",Form::WattsFine,-1},
    {"Ladestand-Verlust je Standby-Tag",Form::PercentFine,-1},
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

// tripInTest is the storage cycle the comparison applies to this column,
// outdoorC the outdoor temperature of the running hour. Leave either out
// and its lines stay empty.
template<class B> inline Sheet sheet(const B& b,int testW,int maxW,double tripInTest=-1.,double outdoorC=-1000.)
{
    Sheet s;
    auto set=[&](int row,double value,bool known=true){ if(known) s.cells[row]={true,value,0.,0.}; };
    const auto spec=b.spec();
    const auto* model=b.labModel();
    // PV side: the generated input table, never the module count in use.
    {
        const auto id=inverterId(b);
        const auto row=pvdata::lookup(id,pvplan::connectedMode(id,b.count));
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
    // A standalone store has no independent PV inverter to rate.
    if(!b.hiBatteryAC() && (!model || model->coupling==0))
        set(10,efficiency::conversion(b).percent);
    set(11,(b.hiBatteryX() || b.hiBatteryAC())?b.hb4020ACW:spec.backupLimitW,spec.backupLimitW>0.);
    const double wh=spec.storageWh;
    if(wh>0.)
    {
        set(12,wh*.001);
        const auto unit=gridcharge::device(b);
        const gridcharge::detail::System sys(spec,unit);
        const auto profile=spec.storage;
        s.cells[13]={true,(1.-sys.cap/wh)*100.,100.,0.};
        const auto* f=fact(storageId(b));
        set(14,f?f->floorPct:-1.,f && f->floorPct>=0.f);
        set(15,f?f->gridSharePct:-1.,f && f->gridSharePct>0.f);
        // A plug or test limit is shown on line 8. The hardware limit on
        // line 16 stays independent of that setting and of the EPS port.
        const bool rated=b.hiBatteryX() || b.hiBatteryAC() || (model && (model->dischargeLimit>0 || model->coupling==1));
        const double discharge=model && std::string_view(model->key)=="hb1920ac"?model->dischargeLimit:
            (b.hasACStore() || b.acCoupledTrial()) && maxW>0?maxW:
            rated?spec.batteryLimitW:sys.outW;
        set(16,discharge,discharge>0.);
        const double direct=spec.dcChargeW>0.?spec.dcChargeW:spec.acChargeW>0.?spec.acChargeW:0.;
        set(17,direct,direct>0.);
        set(18,unit.chargeW,unit.supported);
        const bool buffer=model && model->coupling==2;
        const std::string_view note=model?std::string_view(model->reference):std::string_view{};
        const bool directNote=note.find("DC-AC")!=note.npos;
        if(profile.count==1 && profile.device[0])
        {
            const auto& r=*profile.device[0];
            set(19,r.ac*100.,r.ac>0.);
            set(20,r.low*100.,r.low>0.);
            set(21,r.pv*100.,r.pv>0.);
        }
        else
        {
            // AC in to AC out: the sheet's value for the model, for rack and
            // high-voltage systems the class value the model already uses.
            if(f && f->acTripPct>0.f && !buffer) set(19,f->acTripPct);
            else if(!model && (b.map0() || b.stringInverter())) set(19,Life::efficiency*Life::efficiency*100.);
            if(buffer) set(21,efficiency::bufferTrip(model->key).percent*efficiency::conversion(b).percent*.01);
            else if(model && model->roundTrip>0. && directNote) set(21,model->roundTrip);
        }
        if(tripInTest>0.)
        {
            set(22,tripInTest*100.);
            set(23,1.-tripInTest);
        }
        // What the temperature model does to this unit in the running hour.
        const double in=sys.pvW,out=sys.outW;
        if(outdoorC>-500.)
        {
            const double here=profile.indoor?profile.roomC:outdoorC;
            storagecycle::Climate now{in,out};
            if(profile.thermal)
            {
                if(profile.count) now=storagecycle::limits(profile,here,in,out);
                else if(!profile.thermalOnly.empty()) now=storagecycle::singleClimate(profile.thermalOnly,profile.path,here,in,out);
            }
            set(24,here);
            set(25,now.chargeW);
            set(26,now.dischargeW);
            set(27,now.leg*now.leg*100.);
            set(28,now.heatW);
        }
        // Cold weather from the temperature model of the storage, outdoors.
        if(profile.count>0 || !profile.thermalOnly.empty())
        {
            auto cold=profile;
            cold.thermal=true;
            cold.indoor=false;
            const auto at=[&](double t){
                return cold.count?storagecycle::limits(cold,t,in,out):
                    storagecycle::singleClimate(cold.thermalOnly,cold.path,t,in,out);
            };
            const auto mild=at(20.),cool=at(5.),frost=at(-5.);
            // Only where the model has a family curve: otherwise the three equal.
            if(cool.chargeW<mild.chargeW-1.e-6 || frost.chargeW<mild.chargeW-1.e-6 || frost.heatW>0.)
            {
                set(29,cool.chargeW);
                set(30,frost.chargeW);
                set(31,frost.heatW);
            }
        }
        const auto rate=fade(f);
        set(32,rate.year);
        set(33,rate.cycles);
        set(34,health(rate,10.,0.).share*100.);
        if(f)
        {
            const double cycles=f->specCycles>0.f?f->specCycles:f->limitCycles;
            set(35,cycles,cycles>0.);
            const double floor=f->specCycles>0.f?f->specFloorPct:f->limitCycles>0.f?f->retentionPct:-1.;
            set(36,floor,cycles>0. && floor>0.);
            set(40,f->warrantyYears,f->warrantyYears>0.f);
            if(warranted(f))
            {
                set(41,f->retentionPct);
                if(f->throughputMWh>0.f && f->unitWh>0.f) set(42,f->throughputMWh*wh/f->unitWh);
            }
        }
        if(const auto idle=standbyFor(b);idle.known)
        {
            set(44,idle.gridW);
            set(45,idle.batteryW);
            set(46,idle.batteryW*24.*100./wh);
        }
    }
    if(b.count>0)
        if(const auto terms=panel(b.panel);terms.known())
        {
            set(37,terms.firstYear);
            set(38,terms.laterYears);
            set(39,moduleShare(b.panel,25.)*100.);
            set(43,terms.years,terms.years>0.);
        }
    if(model && model->width>0.) s.cells[47]={true,model->width,model->height,model->depth};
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
