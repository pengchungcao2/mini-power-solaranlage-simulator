#pragma once

#include "SolarTestBench.h"
#include "SolarEfficiency.h"
#include <array>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace solar::libraryspecs
{
struct Row
{
    const char* label;
    std::string value;
    bool localize=false;
    bool estimated=false;
    int meanBasis=0; // 2 = same brand, 3 = comparable models
};

namespace detail
{
using Card=std::vector<Row>;
using Catalogue=std::array<Card,Selection::count()>;

inline std::string number(double n)
{
    const int hundredths=int(std::lround(100.*n));
    auto result=std::to_string(hundredths/100);
    if(hundredths%100)
    {
        result+=',';
        result+=char('0'+hundredths/10%10);
        if(hundredths%10) result+=char('0'+hundredths%10);
    }
    return result;
}
inline void weight(Card& card,int grams)
{
    if(grams>0) card.push_back({"Versandgewicht (ca.)",number(grams/1000.)+" kg"});
}
inline void capacity(Card& card,int base,int count,int extra,const char* name)
{
    card.push_back({"Zusatzakku",std::to_string(count)+" × "+name});
    card.push_back({"Erweiterte Kapazität",std::to_string(base+count*extra)+" Wh"});
}
inline void device(Card& card,const Build& b,int maximum)
{
    const int standard=int(b.acLimitW());
    const auto s=labspecs::sheet(b,standard,maximum);
    const auto spec=b.spec();
    const auto* model=b.labModel();
    const std::string_view key=model?model->key:"";
    const bool acOnly=b.hiBatteryAC() || (model && model->coupling==1);
    const bool dcOnly=model && model->coupling==2;
    auto put=[&](int i,double n,const char* suffix,bool estimate=false,int basis=0)
    {
        if(n>0.) card.push_back({labspecs::lines[i].label,number(n)+suffix,false,estimate,estimate?basis:0});
    };
    auto cell=[&](int i,const char* suffix,bool estimate=false,int basis=0)
    {
        if(s.cells[i].known) put(i,s.cells[i].a,suffix,estimate,basis);
    };
    if(acOnly) card.push_back({"Verbindung","AC-Speicher",true});
    if(dcOnly) card.push_back({"Verbindung","Nur über Mikro-Wechselrichter",true});
    else
    {
        cell(9," W");
        card.push_back({"Netzlimit im Spiel",std::to_string(standard)+" W"});
    }
    const int wh=int(b.storage());
    put(12,wh," Wh");
    if(wh>0)
    {
        // The simulated window can be narrower than the manufacturer's
        // adjustable minimum. A missing test limit is not a zero.
        const auto& window=s.cells[13];
        if(window.known) card.push_back({labspecs::lines[13].label,number(window.a)+"–"+number(window.b)+" %"});
        if(s.cells[14].known) card.push_back({labspecs::lines[14].label,number(s.cells[14].a)+" %"});
    }
    if(!acOnly)
    {
        cell(0,"");
        if(spec.dcInputW>0.) put(1,spec.dcInputW," W");
        else cell(1," W");
    }
    if(wh>0)
    {
        const auto* f=labspecs::fact(labspecs::storageId(b));
        // A single HiBattery can pass more PV through the AC port than it
        // can discharge. The charge slider and local grid cap are separate.
        const bool generic=model?!model->dischargeLimit && !dcOnly && !acOnly:
            b.unit==7 || (b.unit>=12 && b.unit<=15);
        const double discharge=acOnly && !b.hiBatteryAC() && key!="hb1920ac"?
            maximum:model && model->dischargeLimit?model->dischargeLimit:
            dcOnly?model->ac:b.storagePowerW(false);
        put(16,discharge," W",generic);
        if(!acOnly) put(17,spec.dcChargeW," W",model?!model->chargeLimit:b.unit==7);
        const auto grid=gridcharge::ratedDevice(b);
        if(acOnly && model && model->chargeLimit) put(18,model->chargeLimit," W");
        else if(grid.supported) put(18,grid.chargeW," W");
        if(!dcOnly) cell(11," W");
        if(!dcOnly) cell(19," %",!f || f->tripBasis!=1.f,f?int(f->tripBasis):0);
        if(!acOnly) cell(21," %",!model || std::string_view(model->reference).find("DC-AC")==std::string_view::npos);
    }
    if(!acOnly && !dcOnly)
    {
        const auto conversion=efficiency::conversion(b);
        if(conversion.basis>1 && conversion.samples>0)
            card.push_back({labspecs::lines[10].label,number(conversion.percent)+" % (n="+
                std::to_string(conversion.samples)+")",false,true,conversion.basis});
        else if(conversion.basis>0) put(10,conversion.percent," %",conversion.basis>1);
        else cell(10," %");
    }
    if(!acOnly)
    {
        cell(2," W");
        cell(3," V");
        const auto& range=s.cells[4];
        if(range.known) card.push_back({labspecs::lines[4].label,number(range.a)+"–"+number(range.b)+" V"});
        cell(5," V"); cell(6," A"); cell(7," A");
    }
    if(b.map0()) capacity(card,0,Selection::mapKits-1,batteryWh[mapSeries::first+1],"LUNA2000-7-E1");
    for(int p=0;p<storagePackCount;++p)
    {
        const int n=b.stationPackCapacity(0,p);
        if(n<=0) continue;
        capacity(card,wh,n,storagePacks[p].wh,p==5?"STREAM 5000":storagePacks[p].name);
        if(p==5)
        {
            Build enlarged=b;
            enlarged.pack=p; enlarged.packs=n;
            const int watts=model?enlarged.streamACPowerW():3000;
            if(watts>maximum) card.push_back({"AC mit Zusatzakku",std::to_string(watts)+" W"});
        }
    }
    if(model && key.substr(0,8)=="sf2400ac" && key!="sf2400acplus")
        card.push_back({"Zusatzakku",std::to_string(wh/storagePacks[9].wh)+" × AB3000X"});
    const int dock=model?(key.substr(0,12)=="streamac5000"?1:-1):connectionFor(b.unit,b.unit);
    if(dock>=0) card.push_back({"Verbund",interconnects[dock].name});
    if(!model && b.unit==solarbankMaxUnit) card.push_back({"Verbund","Solarbank 4 Pro + Power Dock"});
    if(wh>0)
    {
        const auto* f=labspecs::fact(labspecs::storageId(b));
        cell(35,"");
        cell(44," W",key!="msa2" && (!f || f->idleBasis!=1.f),f?int(f->idleBasis):0);
        cell(45," W",!f || f->idleBasis!=1.f,f?int(f->idleBasis):0);
    }
    if(!wh)
    {
        const auto night=b.inverterNight();
        if(night.watts>0.)
        {
            const bool small=night.watts<1.;
            const std::string prefix=night.upper?"< ":"";
            card.push_back({"Nachtverbrauch",prefix+number(night.watts*(small?1000.:1.))+
                (small?" mW":" W"),false,night.meanBasis>1,night.meanBasis});
        }
    }
    const auto& size=s.cells[47];
    if(size.known) card.push_back({labspecs::lines[47].label,
        number(size.a*10.)+" × "+number(size.b*10.)+" × "+number(size.c*10.)+" mm"});
    weight(card,model?model->grams:delivery::deviceGrams(b.unit));
}

inline Catalogue catalogue()
{
    Catalogue data;
    // A private, zero-duration demo gives cards the very same installation
    // and AC ratings as comparison. No player equipment, unlock or test is
    // modified. Visit each panel-count class only once on first use.
    auto home=std::make_unique<Life>();
    auto bench=std::make_unique<TestBench>();
    Career demo{};
    demo.tools=(1<<Career::brandPass)|(1<<Career::hallPass);
    bench->setLabPasses(demo);
    for(int count:{2,1,3,4,6,8,12,16,24,28,32,40,-1,-2})
    {
        const auto site=count>0?Build{}:Build{Site::Fence,3,count==-1?hms400:bdm600x,-count};
        bench->open(site,Policy::Self,*home,true,0,std::abs(count),0,1);
        for(int j=0;j<bench->choices();++j)
        {
            const int id=bench->option(j),m=bench->mapOption(j);
            if(m<0 && mapSeries::has(id)) continue;
            const std::string key=m>=0?"map-"+std::to_string(m):
                id>=deviceCount?std::string(labModels[id-deviceCount].key):"unit-"+std::to_string(id);
            const int i=Selection::index(key);
            if(i<0 || !data[i].empty() || !bench->choose(1,j)) continue;
            device(data[i],bench->setup(1),bench->acMaximum(1));
        }
    }
    for(int i=Selection::firstPack;i<Selection::firstDock;++i)
    {
        auto& card=data[i];
        const int p=Selection::pack(i);
        const auto& pack=storagePacks[p];
        card.push_back({labspecs::lines[12].label,std::to_string(pack.wh)+" Wh"});
        // Fixed kits and AC accessories have distinct retail families even
        // when their control unit has the same number in the model name.
        auto host=[&](const char* name,int limit)
        {
            if(limit>0) card.push_back({"Kompatibilität",std::string(name)+" · × "+std::to_string(limit)});
        };
        host("Solarbank 3 Pro",stackLimit(2,p));
        host("Solarbank 4 Pro",stackLimit(4,p));
        host("SolarFlow 800 Pro 2",stackLimit(3,p));
        host("HiBattery 4020 X",stackLimit(5,p));
        host("HiBattery 4020 AC",stackLimit(6,p));
        host("STREAM 5000",stackLimit(16,p));
        host("STREAM AC 5000",acStackLimit(0,p));
        host("SunEnergyXT 500 / 500 PRO",stackLimit(22,p));
        host("SolarFlow 2400 Pro",stackLimit(23,p));
        host("SolarFlow 2400 AC+",acStackLimit(2,p));
        host("Solarbank MAX",stackLimit(solarbankMaxUnit,p));
        host("Solarbank MAX AC",acStackLimit(solarbankMaxAC,p));
        if(p==9) host("SolarFlow 2400 AC",labModels[labIndex("sf2400ac4")].wh/pack.wh);
        if(p==venusDPack) host("VENUS D",5);
        if(card.size()==1) card.push_back({"Kompatibilität","Daten fehlen",true});
        if(const auto* idle=standby::forPack(p);idle && idle->awakeW>0.)
        {
            const int basis=int(idle->source());
            card.push_back({"Standby",number(idle->awakeW)+" W",false,basis>=2,basis});
        }
        weight(card,pack.grams);
    }
    for(int i=Selection::firstDock;i<Selection::count();++i)
    {
        auto& card=data[i];
        const int d=Selection::dock(i);
        card.push_back({"Hauptgeräte",std::to_string(stationLimit(d))});
        card.push_back({"Netzlimit im Spiel",std::to_string(TestBench::acStandard)+" W"});
        if(d==0)
        {
            card.push_back({"Kompatibilität","Solarbank 3 Pro / 4 Pro"});
            card.push_back({"Verbund","Solarbank 4 Pro + MAX"});
        }
        else if(d==1) card.push_back({"Kompatibilität","STREAM 5000 / AC 5000"});
        else card.push_back({"Kompatibilität","STREAM Ultra"});
        card.push_back({"Standby",d==2?"Passiv":"Nicht separat erfasst",true});
        weight(card,interconnects[d].grams);
    }
    return data;
}
}

inline const std::vector<Row>& rows(int index)
{
    static const std::vector<Row> empty;
    if(index<0 || index>=Selection::count()) return empty;
    static const auto data=detail::catalogue();
    return data[index];
}
inline int rowCount(int index) { return int(rows(index).size()); }
}
