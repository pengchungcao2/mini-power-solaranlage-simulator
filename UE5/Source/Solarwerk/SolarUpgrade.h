#pragma once

#include "SolarDesign.h"
#include "SolarACLead.h"
#include "SolarMeterRetail.h"
#include "SolarMarket.h"
#include <vector>

namespace solar
{
enum class Site { Fence, Balcony, Wall, Garden, Flat, Tile, Park };
// The main unit IDs are shared with Build, the original receipt and the HUD.
// Add-on IDs stay separate. A 4020 AC retains its paired microinverter.
// Grams are estimates including packaging, used for simulated delivery.
struct StoragePack
{
    const char* name;
    int wh, cents, grams;
};
inline constexpr StoragePack storagePacks[]={
    {"Anker SOLIX BP1600", 1600,0,20000}, // reserved ID pending price
    {"Anker SOLIX BP2700", 2688,60800,27000},
    {"Anker SOLIX BP5000", 5024,97900,46000},
    {"Zendure AB2000L", 1920,39900,21000},
    {"Hoymiles HB-4020-S", 4020,69900,40000},
    {"EcoFlow STREAM Erweiterungsbatterie 5000",5024,119900,44000},
    {"SunEnergyXT B500",5024,99900,43500},
    {"Zendure AB3000L",2880,46900,26300},
    {"Anker SOLIX BP7000",7000,126634,63000}, // lab-catalog.json, SKU 10014
    {"Zendure AB3000X",2880,39900,28800}, // 12003, standalone parcel
    {"MARSTEK MST-E2.5ST-D",2560,59900,24600}, // 14006, only the *additional* modules
    {"Hoymiles MS-A2",2240,64900,33600}
};
inline constexpr int venusDPack=10;
// This virtual expansion row is the second complete MS-A2, not a loose cell pack.
inline constexpr int msa2Peer=11;
inline constexpr int storagePackCount=int(sizeof(storagePacks)/sizeof(storagePacks[0]));
// Only stacks of a single documented pack family. STREAM Ultra is a full
// parallel device, so the STREAM 5000 accessory is never offered for it.
constexpr int stackLimit(int unit,int pack)
{
    if((unit==2 || unit==4) && (pack==1 || pack==2)) return 5;
    if(unit==3 && pack==3) return 5;
    if((unit==5 || unit==6) && pack==4) return 3;
    if(unit==16 && pack==5) return 2;
    // https://sunenergyxt.com/details-500-series — one head and up to five B500 units.
    if((unit==22 || unit==24) && pack==6) return 5;
    if(unit==23 && pack==7) return 5;
    if(unit==solarbankMaxUnit && pack==bp7000Pack) return maxbank::floorPacks;
    return 0;
}
struct Interconnect { const char* name; int cents, grams; };
inline constexpr Interconnect interconnects[]={
    {"Anker SOLIX Power Dock",28390,14000},
    {"EcoFlow STREAM Gateway",39900,9000},
    {"EcoFlow STREAM Parallelkabel",1990,1000}
};
// Links are game actions. This model assumes appropriate hardware revisions
// and professional commissioning, with a single shared 800 W AC ceiling.
// https://www.ankersolix.com/de/products/a17c5-multisystem
// https://de.ecoflow.com/products/stream-gateway
// https://de.ecoflow.com/products/stream-parallel-cable
// One specific storage-only retrofit. The existing 4 Pro keeps its PV
// inputs. This is neither a reverse pairing nor a new MAX string array.
constexpr bool maxDockPair(int unit,int peer) { return unit==4 && peer==solarbankMaxUnit; }
constexpr int connectionFor(int unit,int peer)
{
    if(maxDockPair(unit,peer)) return 0;
    if((unit==2 || unit==4) && (peer==2 || peer==4)) return 0;
    if(unit==16 && peer==16) return 1;
    if(unit==7 && peer==7) return 2;
    return -1;
}
// One hub per household. In this game even the four-port Power Dock is
// limited to three main units. The Ultra cable is a two-endpoint link.
constexpr int stationLimit(int dock)
{
    return dock==0 || dock==1?3:dock==2?2:1;
}
constexpr int extensionWh(int unit,int pack,int count)
{
    return count>0 && count<=stackLimit(unit,pack)?storagePacks[pack].wh*count:0;
}

enum class UpgradePhase { Idle, Mail, Delivery, Unpack, Isolate, Remove, Place, Reconnect, Test, Done };
enum class TigoStatus { Ready, Unavailable, Installed, Micro, Incompatible, Clear, Funds };
inline constexpr int tigoUnitCents=3090; // game hardware price, excluding labour and freight
struct TigoOffer
{
    TigoStatus status=TigoStatus::Unavailable;
    int quantity=0, priceCents=0;
    unsigned long long mask=0;
    double beforeW=0., afterW=0., shaded=0.;
    double gainW() const { return afterW-beforeW; }
    bool ready() const { return status==TigoStatus::Ready; }
};
inline constexpr int maxPanelBatch=8;
// In-game unit price for a complete positive and negative branch pair.
constexpr int yPairCents(int ways) { return ways==2?990:ways==3?1490:0; }
// Trade-in is available for a single bare microinverter only. AC coupling
// keeps every existing inverter, including both heads of a dual-HMS set.
constexpr bool replaceableHMS(int unit) { return unit==0 || unit==1 || unit==17; }
namespace retrofit
{
// Complete direct-PV kits only. An AC-only battery keeps its microinverter.
struct Replacement { int unit, grams; };
inline constexpr Replacement swaps[]={{2,33000},{3,26000},{4,55000},{5,47000},{7,27000},{16,51000},
                                       {22,58000},{23,28000},{24,58000}};
constexpr bool storageHead(int id)
{
    for(const auto& item:swaps) if(item.unit==id) return true;
    return false;
}
}
inline constexpr int bdm600x=25,hms400=31,solarbankMaxAC=3;
constexpr bool acceptsACStore(int unit,int model=solarbankMaxAC)
{
    return replaceableHMS(unit) || unit==18 || unit==19 || (unit==bdm600x && model==solarbankMaxAC);
}
// IDs belong to the separate AC branch, never to the PV controller list.
// Prices and nameplate values follow src/lab-catalog.json. Packaged weights
// and round-trip factors are simulation estimates. AB3000X is part of set 1.
struct ACStore
{
    const char* name;
    int wh, acIn, acOut, cents, grams;
    double roundTrip;
};
inline constexpr ACStore acStores[]={
    {"EcoFlow STREAM AC 5000",5024,2500,2500,129900,50000,.80},
    {"Zendure SolarFlow 2400 AC + 1 × AB3000X",2880,2400,2400,54790,38000,.84},
    {"Zendure SolarFlow 2400 AC+",2400,2400,2400,53500,29000,.845},
    // SKU 10005. Factory settings, not the dedicated-circuit rating.
    // https://www.ankersolix.com/de/balkonkraftwerk-mit-speicher/solarbank-max-a17e2
    // 800 W AC test: https://energienerds.nl/index.php/2026/05/16/anker-solix-solarbank-max-ac-review
    {"Anker SOLIX Solarbank Max AC",7000,3000,800,148900,77000,.835},
    {"Zendure SolarFlow 3000 Mix AC+",8038,3000,3000,139900,81000,.854},
    {"Zendure SolarFlow 4000 Mix AC+",8038,4000,4000,160900,82000,.868},
    {"2 × EcoFlow STREAM AC 5000 + Gateway",10048,5000,5000,299700,109000,.80},
    {"3 × EcoFlow STREAM AC 5000 + Gateway",15072,7400,7400,429600,159000,.80}
};
inline constexpr int acStoreCount=int(sizeof(acStores)/sizeof(acStores[0]));
constexpr int streamACHeads(int model) { return model==0?1:model==6?2:model==7?3:0; }
// Include the 55 cm centre spacing of the separate AC towers when
// checking the room, wall edges and the neighbouring inverter.
constexpr double streamACClearance(int model)
{
    const int heads=streamACHeads(model);
    return 49.+(heads>1?27.5*(heads-1):0.);
}
constexpr int streamPacksAt(int model,int packs,int i)
{
    const int n=streamACHeads(model);
    return i>=0 && i<n?packs/n+int(i<packs%n):0;
}
constexpr int acStackLimit(int model,int pack)
{
    if(pack==5) return 2*streamACHeads(model);
    if(model==1 && pack==9) return 3; // First AB3000X included in the base SKU.
    if(model==2 && pack==7) return 5;
    return model==solarbankMaxAC && pack==bp7000Pack?maxbank::floorPacks:0;
}
inline constexpr int maxACDedicatedW=3500;
inline constexpr int moveOfferIndex=-2, movePanelScreen=5;
struct PanelSlot
{
    double up=0., across=0.;
    int yaw=0, linePort=-1, station=-1, port=-1;
    bool operator==(const PanelSlot&) const = default;
};
namespace delivery
{
constexpr int deviceGrams(int unit)
{
    // Use the same boxed head in a first order and in a replacement.
    for(const auto& item:retrofit::swaps) if(item.unit==unit) return item.grams;
    switch(unit)
    {
    case 0: return 3200;
    case 1: case 17: return 5600;
    case 6: return 42000+5600; // 4020 AC plus its microinverter
    case 8: case 9: case 10: case 11: return 41000;
    case 12: case 13: case 14: case 15: return 141000;
    case 18: return 11200;
    case 19: return 8800;
    case 20: return 21000;
    case 21: return 169000;
    case bdm600x: return 2900;
    case hms400: return 1750;
    case 26: return 21000;
    case 27: case 28: case 29: return 21000+12000+68000*(unit-26);
    case solarbankMaxUnit: return 76500;
    default: return 0;
    }
}
// A new controller with AB3000L is one SKU. A later addition is SKU 12010.
constexpr int zendureSet(int n)
{
    constexpr int prices[]={0,110900,157900,203900,250900};
    return n>=1 && n<=4?prices[n]:0;
}
}
struct UpgradeOffer
{
    meterchoice::Id meterId=meterchoice::Id::Legacy;
    int from=-1, unit=-1, pack=-1, panels=0, maxPacks=0;
    int acStore=-1, acStoreOffset=0;
    int priceCents=0, creditCents=0, dueCents=0, beforeWh=0, afterWh=0, grams=0;
    int dock=-1, dockCents=0, dockGrams=0;
    // Stand-alone packs use pack + quantity. When a new head arrives with
    // a stack, keep the head as the product and itemise its own add-ons.
    int extraPack=-1,extraPacks=0,extraCents=0;
    bool locked=false;
    int station=0; // zero-based destination, including for identical devices
    // One delivery and one bill. Each slot contains its final position
    // and circuit in the completed array, indexed relative to panels.
    int panel=-1, watts=0, port=-1, linePort=-1, quantity=1;
    Site site=Site::Park;
    double cableCm=0.;
    // A replacement may reuse the existing installation or move the main
    // unit. Coordinates are Build::mount coordinates, not room-local ones.
    bool relocated=false;
    Face targetFace=Face::Auto;
    double targetU=0.,targetV=0.;
    int acHalfMetres=0,acCents=0,newRuns=0;
    int spareInputs=0, spareWp=0;
    // This pre-existing archive slot holds all charges outside the goods
    // subtotal. Use charges() for separate shipping and VAT on receipts.
    int panelCents=0, mountingCents=0, cableCents=0, freightCents=0;
    int y2=0, y3=0, yCents=0; // New pairs only. yCents is included in cableCents.
    int kits=0, stones=0, straps=0, rails=0, midClamps=0, endClamps=0, roofHooks=0, railJoins=0;
    PanelSlot panelSlots[maxPanelBatch]{};
    // A separate circuit has no station on the original DC bus. It uses
    // the same invoice fields and order record as any other addition.
    bool auxiliary() const { return station==-1 && site==Site::Balcony; }
    bool panelIndex(int i) const { return addPanel() && i>=0 && i<quantity && i<maxPanelBatch; }
    int panelStation(int i) const { return panelIndex(i)?panelSlots[i].station:-1; }
    int panelPort(int i) const { return panelIndex(i)?panelSlots[i].port:-1; }
    int panelLinePort(int i) const { return panelIndex(i)?panelSlots[i].linePort:-1; }
    bool addPanel() const { return panel>=0 && !auxiliary(); }
    // A mounting order for an existing module adds no PV capacity. The
    // same physical line identifies it even when a string has been split.
    bool movesPanel() const { return addPanel() && quantity==0; }
    bool addAC() const { return acStore>=0 && acStore<acStoreCount && !expansion() && !auxiliary(); }
    // SKU 12208 includes one battery. 12209–12211 are each a single set
    // line, including for tax rounding. Later AB3000X purchases use 12003.
    bool legacyACSet() const { return addAC() && acStore==1 && extraPack==9 && extraPacks>=1 && extraPacks<=3; }
    bool extendAC() const { return expansion() && acStackLimit(acStore,pack)>0; }
    bool expansion() const { return pack>=0; }
    bool pair() const { return dock>=0; }
    // Both kinds of head exchange include a compatible meter. Only a bare
    // HMS has a trade-in price. AC swaps never remove the PV head.
    bool includesMeter() const
    {
        return !auxiliary() && (replaceableHMS(from) || retrofit::storageHead(from)) && from!=unit &&
               !addAC() && !addPanel() && !pair() && !expansion() && afterWh>0;
    }
    // On a Gateway order quantity counts only the newly supplied AC heads.
    // These are new AC model IDs. The original single-unit records stay intact.
    int streamACPrevious() const
    {
        const int n=streamACHeads(acStore);
        return addAC() && n>1 && quantity>0 && quantity<n?n-quantity:0;
    }
    bool streamACUpgrade() const { return streamACPrevious()>0; }
    bool streamACGateway() const { return addAC() && streamACHeads(acStore)>1 && streamACPrevious()<2; }
    bool replacesStorage() const { return beforeWh>0 && (includesMeter() || (addAC() && !streamACUpgrade())); }
    bool commissionsMeter() const { return includesMeter() || (addAC() && !streamACUpgrade()); }
    int meterProfile() const { return meterchoice::profile(unit,acStore); }
    meterchoice::Id proposedMeter() const
    {
        return meterId!=meterchoice::Id::Legacy?meterId:meterchoice::next(meterProfile(),-1);
    }
    bool newDock() const { return pair() && dockCents>0; }
    int newPack() const { return expansion()?pack:extraPack; }
    int newPacks() const { return expansion()?quantity:extraPacks; }
    bool maxExpansion() const { return unit==solarbankMaxUnit && pack==bp7000Pack && acStore==-1; }
    // The existing archive only serializes acCents on a relocation or a
    // MAX DC extension. All other storage orders have no DC reel charge,
    // so the single cableCents slot already holds the whole accessory.
    bool bought15() const
    {
        if(auxiliary()) return false;
        if(addPanel() || pair()) return false;
        return relocated || maxExpansion()?acCents==aclead::item10108:cableCents==aclead::item10108;
    }
    bool historicAC() const { return (relocated || maxExpansion()) && acHalfMetres>0 && !bought15(); }
    int packCents() const { return expansion()?priceCents-freightCents-cableCents:extraCents; }
    int connections() const { return addPanel()?quantity:newDock()?2:pair() || expansion() || addAC()?1:panels; }
    int meterCents() const
    {
        return commissionsMeter()?meterprice::standalone(meterProfile(),proposedMeter()):0;
    }
    bool zendureKit() const
    {
        return unit==23 && extraPack==7 && extraPacks>=1 && extraPacks<=4 &&
            (priceCents-freightCents-cableCents==delivery::zendureSet(extraPacks) ||
             priceCents-freightCents-cableCents-meterCents()==delivery::zendureSet(extraPacks));
    }
    delivery::Shipment shipment() const
    {
        if(panelCents>0) return delivery::modules(panel,quantity);
        if(movesPanel()) return {delivery::Contents::Mounts};
        // Total weight drives the animation. Service selection depends on
        // the heaviest individual carton and exact product variant.
        int largest=dockGrams;
        if(newPacks()>0 && newPack()>=0 && newPack()<storagePackCount)
            largest=std::max(largest,storagePacks[newPack()].grams);
        if(auxiliary())
        {
            const int head=quantity?delivery::deviceGrams(unit):0;
            const int rack=acStore>=0 && acStore<acStoreCount?acStores[acStore].grams:0;
            if(streamACHeads(acStore)>1 && grams>=acStores[0].grams)
                largest=std::max(head,acStores[0].grams);
            else if(grams==rack) largest=rack;
            else largest=grams>=head+rack?std::max(head,rack):head;
        }
        else if(addAC()) largest=std::max(largest,acStores[streamACHeads(acStore)>1?0:acStore].grams);
        else if(!expansion())
        {
            const int head=delivery::deviceGrams(unit);
            largest=std::max(largest,newPacks() && head?head:grams);
        }
        const bool meter=meterCents()>0 && proposedMeter()==meterchoice::Id::ShellyPro;
        return {delivery::Contents::Equipment,1,largest,meter,zendureKit() && extraPacks!=3};
    }
    bool pallet() const { return shipment().pallet(); }
    delivery::Charges pricing(int country) const
    {
        auto c=shipment().calculate(0,country);
        int net=priceCents-freightCents;
        auto line=[&](int cents)
        {
            if(cents>0 && cents<net) { c.vat+=delivery::tax(cents,country); net-=cents; }
        };
        line(panelCents);
        line(mountingCents);
        line(cableCents);
        line(dockCents);
        if(streamACGateway()) line(interconnects[1].cents);
        if(!zendureKit() && !legacyACSet()) line(extraCents);
        line(meterCents());
        c.vat+=delivery::tax(net,country);
        return c;
    }
    delivery::Charges charges() const
    {
        return delivery::paid(freightCents,[this](int i){ return pricing(i); });
    }
    void priceDelivery()
    {
        const int charge=pricing(delivery::countryIndex()).total();
        priceCents+=charge-freightCents;
        dueCents+=charge-freightCents;
        freightCents=charge;
    }
    bool valid() const
    {
        // Historical receipts can have zero freight even on heavy deliveries.
        // Keep their original amount without recomputing it on load.
        if(grams<0 || grams>1000000 || dockGrams<0 || dockGrams>1000000 ||
           (freightCents && (freightCents<0 || priceCents<=freightCents || charges().shipping<0))) return false;
        if(auxiliary())
            return from>=0 && unit>=0 && !pair() && !expansion() && !dockGrams &&
                   quantity>=0 && quantity<=2 && (quantity || acStore>=0) &&
                   !creditCents && dueCents==priceCents && panelCents>=0 && mountingCents>=0 && cableCents>=0 &&
                   static_cast<long long>(panelCents)+mountingCents+cableCents+freightCents<priceCents;
        if(pair() && unit==solarbankMaxUnit)
            return maxDockPair(from,unit) && dock==0 && station==1 && panels>=1 && panels<=12 &&
                   beforeWh>0 && afterWh>beforeWh && afterWh-beforeWh==7000 && priceCents==dueCents && !creditCents &&
                   dockCents>0 && priceCents>dockCents && dockGrams>0 && grams>0 && !relocated &&
                   meterId==meterchoice::Id::Legacy && acStore==-1 && !acStoreOffset &&
                   panel==-1 && pack==-1 && quantity==1 && !maxPacks && extraPack==-1 && !extraPacks &&
                   !extraCents && !panelCents && !mountingCents && !cableCents &&
                   !acHalfMetres && !acCents && !newRuns && !cableCm;
        if(movesPanel())
        {
            const auto& at=panelSlots[0];
            return unit>=0 && from==unit && beforeWh==afterWh && !pair() && !expansion() && acStore==-1 &&
                !relocated && !locked && !extraPacks && !newDock() && meterId==meterchoice::Id::Legacy &&
                !creditCents && !panelCents && !yCents && !grams && panels>0 && watts>0 &&
                site>=Site::Fence && site<Site::Park && station>=0 && linePort>=0 && port>=0 &&
                at.linePort==linePort && at.station==station && at.port==port &&
                at.yaw>=0 && at.yaw<360 && std::abs(at.up)<=5000. && std::abs(at.across)<=5000. &&
                kits==1 && straps==(site==Site::Fence?12:0) && stones==0 && mountingCents>0 &&
                cableCm>=0. && cableCm<1.e6 && cableCents>=0 && (cableCm>0.)==(cableCents>0) &&
                dueCents==priceCents && priceCents==mountingCents+cableCents+freightCents;
        }
        if(meterId!=meterchoice::Id::Legacy &&
           (!commissionsMeter() || !meterchoice::allowed(meterProfile(),-1,meterId))) return false;
        if(bought15() && (acStore!=-1?!aclead::storeRule(acStore).longLead:!aclead::unitRule(unit).longLead)) return false;
        if(!relocated && !maxExpansion() && !addPanel() &&
           (acHalfMetres || acCents || (cableCents && !bought15()))) return false;
        if((relocated || maxExpansion()) && (acHalfMetres<0 || acHalfMetres>100000 || acCents<0 ||
            acCents>cableCents || (bought15()?acHalfMetres!=30:acCents && acCents!=50*acHalfMetres))) return false;
        if(acStore!=-1)
        {
            if((!addAC() && !extendAC()) || !acceptsACStore(from,acStore) || unit!=from || panels<1 ||
               station || creditCents || relocated || priceCents<=0 || priceCents!=dueCents || grams<=0 ||
               panel!=-1 || dock!=-1 || dockCents || dockGrams || panelCents || mountingCents || cableCents>=priceCents-freightCents)
                return false;
            const int limit=acStackLimit(acStore,newPack());
            if(extendAC())
                return limit && maxPacks==limit && quantity>=1 && quantity<=limit && extraPack==-1 &&
                       !extraPacks && !extraCents && beforeWh>=acStores[acStore].wh &&
                       afterWh>beforeWh && afterWh<=acStores[acStore].wh+limit*storagePacks[pack].wh &&
                       afterWh-quantity*storagePacks[pack].wh==beforeWh;
            if(const int heads=streamACHeads(acStore);heads>1)
            {
                if(quantity<1 || quantity>heads || pack!=-1 || maxPacks || beforeWh<0 ||
                   extraPacks<0 || extraPacks>heads*2 || extraPack!=(extraPacks?5:-1) ||
                   extraCents<0 || extraCents>=priceCents || bool(extraPacks)!=bool(extraCents)) return false;
                const int kept=streamACPrevious(),unitWh=acStores[0].wh;
                if(kept && (beforeWh<kept*unitWh || beforeWh>kept*3*unitWh || beforeWh%unitWh)) return false;
                const int carried=kept?beforeWh/unitWh-kept:0;
                return carried+extraPacks<=heads*2 && afterWh==(heads+carried+extraPacks)*unitWh;
            }
            return beforeWh>=0 && quantity==1 && pack==-1 && !maxPacks &&
                   (extraPacks?limit>0:extraPack==-1) && extraPacks>=0 && extraPacks<=limit &&
                   extraCents>=0 && extraCents<priceCents && bool(extraPacks)==bool(extraCents) &&
                   afterWh==acStores[acStore].wh+(extraPacks?extraPacks*storagePacks[extraPack].wh:0);
        }
        if(acStoreOffset) return false;
        if(maxExpansion() && (cableCents<0 || cableCents>=priceCents ||
           (acCents && acHalfMetres<2) ||
           newRuns<0 || newRuns>maxbank::mppts || bool(newRuns)!=(cableCents>acCents) ||
           (newRuns?!(cableCm>0. && cableCm<=1.e6):cableCm!=0.))) return false;
        if(extraPacks<0 || extraPack< -1 || extraPack>=storagePackCount || extraCents<0 ||
           extraCents>priceCents || bool(extraPacks)!=bool(extraCents) ||
           ((addPanel() || expansion()) && (extraPack!=-1 || extraPacks)) ||
           (extraPack>=0 && (!stackLimit(unit,extraPack) || extraPacks>stackLimit(unit,extraPack))) ||
           (extraPacks && extraPack==-1) ||
           (expansion() && (quantity<1 || quantity>stackLimit(unit,pack))) ||
           (!expansion() && !addPanel() && quantity!=1)) return false;
        if(replacesStorage())
            return retrofit::storageHead(from) && retrofit::storageHead(unit) && !station && !creditCents &&
                   priceCents==dueCents && dueCents>0 && grams>0 && panels>0;
        return unit>=0 && dueCents>0 && grams>0 && (addPanel()?
            !pair() && !expansion() && watts>0 && port>=0 && afterWh==beforeWh &&
            quantity>=1 && quantity<=maxPanelBatch && kits==quantity && mountingCents>0 &&
            dueCents==panelCents+mountingCents+cableCents+freightCents:afterWh>beforeWh);
    }
    const char* packName() const
    {
        const int id=newPack();
        return id>=0 && id<storagePackCount?storagePacks[id].name:"";
    }
    const char* dockName() const
    {
        return pair() && dock<int(sizeof(interconnects)/sizeof(interconnects[0]))?interconnects[dock].name:"";
    }
    bool operator==(const UpgradeOffer&) const = default;
};
struct Upgrade
{
    UpgradePhase phase=UpgradePhase::Idle;
    UpgradeOffer offer{};
    std::vector<UpgradeOffer> panelOptions; // one quote per feasible batch size
    int selectedQuantity=1;
    unsigned int panelSites=0;
    int acStoreOffset=0; // recommended position, recomputed when the layout changes
    int gatewayOffset[2]{}; // different widths for two and three AC heads
    int maxACOffset=0; // the wider Max AC has a separate meter post
    int zendureOffset[2]{},mixOffset[2]{}; // different AC sockets, cache slots outside the archive
    UpgradeOffer confirmedPanel{};
    int meterProfile=-1;
    meterchoice::Id selectedMeter=meterchoice::Id::Legacy;
    int packOffer=-1,selectedPack=-1,selectedPacks=0;
    bool ready=false;
    bool swapCatalog=false; // transient selection, never an archive field
    unsigned int lockedUnits=0; // zero for model-only sessions
    int orders=0, spentCents=0, links=0;
    int tigoCents=0; // included in spentCents; on-site service, no delivery
    std::vector<UpgradeOffer> history; // one entry per commissioned order
};
}
