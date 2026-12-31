#pragma once
#include "SolarModel.h"

// Mini Power DE storefront, 2026-12-30. A dated availability check, not a
// live inventory feed or a replacement for the game's order price tables.
// Only exact variants are matched. Same-SKU kits, other meter revisions and
// other power limits do not establish availability of this configuration.
namespace solar::shopstatus
{
enum class Status { Listed, Unknown, PriceOpen, SoldOut, Archived };
struct Variant
{
    const char* sku=nullptr;
    const char* id=nullptr;
    Status status=Status::Unknown;
};
constexpr Variant listed(const char* sku,const char* id) { return {sku,id,Status::Listed}; }
constexpr Variant soldOut(const char* sku,const char* id) { return {sku,id,Status::SoldOut}; }
constexpr Status combine(Status a,Status b)
{
    // Do not infer the retirement of an entire system from one missing part.
    return int(a)>int(b)?a:b;
}
constexpr Variant unit(int id,int mapIndex=0)
{
    switch(id)
    {
        case 0: return listed("11016","51372966871387");
        case 1: return listed("11006","51384035180891"); // 800 W
        case 2: return listed("10003","50287056748891");
        case 3: return listed("12009","52777775759707");
        case 4: return listed("10004","55291409203547"); // without meter
        case 5: return listed("11048","53383227703643");
        case 6: return listed("11025","53383213547867");
        case 7: return listed("15001","52088100979035");
        // HIT-L-G3S is not proof of an identical HIT-L-G3.
        case 16: return listed("15006","53443242230107");
        case 17: return listed("11009","51384061821275"); // 800 W
        case 20: case 21: return listed("13025","47606932078939");
        case 22: return listed("29001","53491878691163");
        case 23: return listed("12007","52040742273371");
        case 24: return listed("29002","53491890880859");
        case hms400: return listed("11011","52670171480411");
        case bdm600x: return listed("82001","55609555288411");
        case 26: case 27: case 28: case 29:
        {
            constexpr Variant map[]={
                listed("13040","54308885659995"),listed("13041","54308886020443"),
                listed("13033","50707169542491"),listed("13022","50155044929883"),
                listed("13023","50203457814875")
            };
            static_assert(std::size(map)==mapSeries::models);
            return mapIndex>=0 && mapIndex<mapSeries::models?map[mapIndex]:Variant{};
        }
        case solarbankMaxUnit: return listed("10121","55291409662299");
        default: return {};
    }
}
inline constexpr Variant modules[]={
    listed("27101","51530527113563"),listed("20104","54716483731803"),
    listed("70100","54716483666267"),
    {nullptr,nullptr,Status::PriceOpen} // no single-module price. Match exact offers in order()
};
inline constexpr Variant packs[]={
    soldOut("10011","48796093743451"),listed("10012","50392702779739"),
    listed("10013","53049896894811"),listed("12001","53368473190747"),
    listed("11047","53748244709723"),listed("15005","53450613358939"),
    listed("29003","53567562613083"),listed("12010","53748077756763"),
    listed("10014","53102188691803"),listed("12003","50555106492763"),
    listed("14006","51685926273371"), // VENUS D, one extra MST-E2.5ST-D (battery only)
    soldOut("11041","50344971993435") // MS-A2, second identical unit
};
inline constexpr Variant stores[]={
    listed("15003","53450642555227"),listed("12208","50472736555355"), // one AB3000X
    listed("12006","52056149590363"),listed("10005","55291409531227"),
    listed("12016","53143304733019"),listed("12017","53143416865115"),
    soldOut("15102","54203626488155"),soldOut("15102","54203626488155") // STREAM sets require Gateway
};
inline constexpr Variant joins[]={
    listed("10105","51300489593179"),soldOut("15102","54203626488155"),{}
};
inline constexpr Variant luna[]={
    listed("13216","48325523374427"),listed("13241","48325847744859"),listed("13262","48325983011163")
};
static_assert(std::size(modules)==panelCount && std::size(packs)==storagePackCount &&
              std::size(stores)==acStoreCount && std::size(joins)==std::size(interconnects));

constexpr Variant trial(std::string_view key)
{
    if(key=="sf3000mixacplus") return listed("12016","53143304733019");
    if(key=="sf4000mixpro") return listed("12018","53599259197787");
    if(key=="sf4000mixacplus") return listed("12017","53143416865115");
    if(key=="streamac5000") return stores[0];
    if(key=="streamac5000x2" || key=="streamac5000x3")
        return {nullptr,nullptr,combine(stores[0].status,joins[1].status)};
    if(key=="sf2400ac") return stores[1];
    if(key=="sf2400ac2") return listed("12209","50472736588123");
    if(key=="sf2400ac3") return listed("12210","50472736620891");
    if(key=="sf2400ac4") return listed("12211","50472736653659");
    if(key=="sf2400acplus") return stores[2];
    if(key=="sbmaxac") return stores[3];
    if(key=="hb1920ac") return listed("11002","51372959072603");
    if(key=="venusd") return listed("14205","51685926043995"); // D + one 2.56 kWh pack
    if(key=="sf1600acplus") return listed("12200","52042610639195"); // with one AB2000X
    if(key=="streammicro") return listed("15007","54308760191323"); // 800 W with 5 m AC lead
    if(key=="venusa") return soldOut("14003","51479446520155"); // stand-alone unit
    if(key=="venuse3") return soldOut("14013","51260781396315");
    if(key=="sf800pro") return soldOut("12008","50688253493595");
    if(key=="sb2plus") return soldOut("10024","48775046037851");
    if(key=="sb2pro") return soldOut("10002","50620790014299");
    if(key=="sb2ac") return listed("10001","50398982668635");
    if(key=="sb1") return soldOut("10020","48759613882715");
    if(key=="pvhub1200") return soldOut("12228","47601874829659"); // + AB1000
    if(key=="pvhub2000") return soldOut("12222","47687568327003"); // + AB2000
    if(key=="msa2") return packs[msa2Peer];
    if(key=="streamacpro") return {"15004","52088131354971",Status::Archived};
    // The historical Hyper + AB2000 cannot use an AB2000X bundle price.
    return {nullptr,nullptr,Status::PriceOpen};
}

// Device-only comparison prices in cents. These are not installed quotes.
constexpr int trialPrice(std::string_view key)
{
    const int i=labIndex(key);
    if(i>=0 && labModels[i].cents>0) return labModels[i].cents;
    if(key=="hb1920ac") return 53900;
    if(key=="sf1600acplus") return 91900;
    if(key=="streammicro") return 7498;
    return -1;
}

constexpr Variant meter(meterchoice::Id id)
{
    const auto item=meterprice::retail(id);
    if(!item.variant) return {};
    return item.available?listed(item.sku,item.variant):soldOut(item.sku,item.variant);
}

// The comparison picker describes the chosen hardware, not the home's
// installed panels, commissioning or whether a meter is included in a box.
inline Status equipment(const Build& b)
{
    if(const auto* model=b.labModel())
    {
        const auto state=trial(model->key).status;
        if(!b.packs) return state;
        return combine(state,b.pack>=0 && b.pack<storagePackCount?packs[b.pack].status:Status::Unknown);
    }
    Status state=Status::Listed;
    for(int s=0;s<b.stationCount();++s)
    {
        const int id=b.stationUnit(s);
        state=combine(state,unit(id,b.map0()?b.map0Index():0).status);
        if(b.stationPacks(s)>0)
        {
            const int pack=b.stationPack(s);
            state=combine(state,pack>=0 && pack<storagePackCount?packs[pack].status:Status::Unknown);
        }
    }
    if(b.unit==6) state=combine(state,unit(1).status);
    if(b.unit==21) state=combine(state,luna[1].status);
    if(b.map0() && b.map0Modules()>0) state=combine(state,luna[b.map0Modules()-1].status);
    if(b.hasACStore()) state=combine(state,stores[b.acStore].status);
    if(b.paired()) state=combine(state,joins[b.dock].status);
    return state;
}
inline Status order(const Build& b)
{
    auto state=equipment(b);
    const auto panels=flexkit::nep(b)?listed("82450","55609555419483").status:
        flexkit::spare(b)?listed("35100","53621135376731").status:
        b.panel>=0 && b.panel<panelCount?modules[b.panel].status:Status::Unknown;
    state=combine(state,panels);
    // A selected, explicitly sold-out sensor blocks the recommendation.
    // Generic metering supplied in a kit has no separate purchase line.
    if(b.needsMeter())
    {
        const auto price=meterprice::initial(b);
        if(price.kit) return combine(state,listed(meterprice::sb4.sku,meterprice::sb4.variant).status);
        if(price.open) return combine(state,Status::PriceOpen);
        if(!price.separate()) return state;
        const auto sensor=meter(meterprice::resolved(meterchoice::profile(b.unit,b.acStore),b.meterId)).status;
        if(sensor!=Status::Unknown) state=combine(state,sensor);
    }
    return state;
}
}
