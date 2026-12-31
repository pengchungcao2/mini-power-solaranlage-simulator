#pragma once

#include "SolarRig.h"
#include "SolarDeliveryCost.h"

namespace solar
{
// Prices in cents. DC pairs and mounting sets use the Mini Power retail
// snapshot (research/spielhaus-20261225/preise.json). Schuko leads are pieces.
enum class Stage { BuildPlan, Order, Delivery, Unpack, Work };
constexpr double freightSeconds=26., boxSeconds=.8;
constexpr int minBudget=0, baseBudget=5000000, largeBudget=baseBudget;
constexpr int maxDCRuns=12, mc4Pair=279; // Stäubli MC4-Evo 2, SKU 31002
struct CableSchedule
{
    int runs=0, rolls=0, cutRoll[maxDCRuns]{}, rollM[maxDCRuns]{};
    double cutCm[maxDCRuns]{};
    int grams() const
    {
        int metres=0;
        for(int i=0;i<rolls;++i) metres+=rollM[i];
        return metres*2*80; // Red and black NEUT H1Z2Z2-K 6 mm², 80 kg/km each.
    }
    double remaining(int run,bool cut) const
    {
        const int reel=cutRoll[run];
        double cm=100.*rollM[reel];
        for(int i=0;i<run+int(cut);++i) if(cutRoll[i]==reel) cm-=cutCm[i];
        return std::max(0.,cm);
    }
};
enum class Supply
{
    Panel, Mount, Strap, Middle, End, FrameBolt, Anchor, Brace, RoofHook, Rail,
    Join, Fixing, ClipSet, Carrier, BalconyHook, ShortRail, Stone,
    Device, Inverter, SmartMeter, DC, Connector, AC, BatteryAC, Dock, YBranch
};
struct PurchaseLine
{
    Supply kind=Supply::Panel;
    int number=0, amount=0, cents=0;
    bool cable() const { return (kind>=Supply::DC && kind<=Supply::BatteryAC) || kind==Supply::YBranch; }
    bool byLength() const { return !number && (kind==Supply::AC || kind==Supply::BatteryAC); }
};
struct Order
{
    PurchaseLine rows[26]{}; // allow one additional line per branch type
    CableSchedule schedule;
    int size=0, start=0, total=0, unit=-1, panel=-1;
    bool meterLan=false;
    int groups[4]{};
    double measured=0.;
    // The four merchandise groups and paid total are already archived.
    // Older invoices without freight still reconcile to exactly zero.
    delivery::Charges pricing(int country) const
    {
        auto shipment=delivery::modules(panel,rows[0].amount);
        // The exact RENEPV pair travels as a parcel. SKU 82450 uses
        // the complete-kit tariff. Old invoices retain their own tariff.
        if(panel==3 && unit==bdm600x && rows[0].amount==2 && groups[0]+groups[2]==19900)
            shipment.kind=delivery::Contents::CompleteKit;
        if(panel==3 && unit==hms400 && rows[0].amount==1)
            shipment.kind=delivery::Contents::Equipment;
        // Shopify rounds the tax on each merchandise line and the shipping
        // line independently. Rounding the grand total can differ by cents.
        int vat=0;
        for(int i=0;i<size;++i)
        {
            const auto& row=rows[i];
            if(row.kind==Supply::SmartMeter && row.number==int(meterchoice::Id::ShellyPro) && row.cents)
                shipment.separateMeter=true;
            vat+=delivery::tax(row.cents,country);
        }
        auto c=shipment.calculate(0,country);
        c.vat+=vat;
        return c;
    }
    delivery::Charges charges() const
    {
        const int net=groups[0]+groups[1]+groups[2]+groups[3];
        return delivery::paid(total-net,[this](int i){ return pricing(i); });
    }
    int freightCents() const { return charges().shipping; }
    int remaining() const { return start-total; }
    bool valid() const { return size>0 && total>0; }
    bool affordable() const { return valid() && remaining()>=0; }
    bool hasMeter() const
    {
        for(int i=0;i<size;++i) if(rows[i].kind==Supply::SmartMeter) return true;
        return false;
    }
    int meterNumber() const
    {
        for(int i=0;i<size;++i) if(rows[i].kind==Supply::SmartMeter) return rows[i].number;
        return -1;
    }
    meterchoice::Id meterModel() const
    {
        const int number=meterNumber();
        return number>1?meterchoice::Id(number):meterchoice::Id::Legacy;
    }
    void add(int group,Supply kind,int amount,int price,int number=0)
    {
        if(amount<=0) return;
        const int cents=amount*price;
        rows[size++]={kind,number,amount,cents};
        total+=cents;
        groups[group]+=cents;
    }
};

// Each pack contains the same length of red and black NEUT H1Z2Z2-K 6 mm².
struct Reel { int metres, cents; };
constexpr Reel neut[]={{10,3490},{15,4990},{25,6490},{40,10490},{50,13990},
                       {70,18990},{80,20490},{100,23990},{200,46990}};
constexpr int reelCount=sizeof(neut)/sizeof(neut[0]);
struct CablePlan
{
    int packs[reelCount]{};
    CableSchedule schedule;
    int cents=-1;
};

// Up to twelve direct module runs or four strings. Each subset stores
// just its price and winning roll, never an entire cable schedule.
inline CablePlan cablePlan(const double* cm,int runs)
{
    if(runs<1 || runs>maxDCRuns) return {};
    for(int i=0;i<runs;++i) if(!std::isfinite(cm[i]) || cm[i]<=0.) return {};
    struct Cut { int reel=0, cents=-1, group=0; };
    const int full=(1<<runs)-1;
    std::vector<Cut> best(full+1);
    best[0].cents=0;
    int pivot=1;
    for(int mask=1;mask<=full;++mask)
    {
        if(mask>=pivot*2) pivot*=2;
        double cut=0.;
        for(int i=0;i<runs;++i) if(mask&(1<<i)) cut+=cm[i];
        auto& current=best[mask];
        while(current.reel<reelCount && cut>neut[current.reel].metres*100.+1.e-7) ++current.reel;
        // Put the highest numbered cut on this roll. Every possible
        // partition has exactly one such roll, and no cut may be spliced.
        for(int group=mask;group>=pivot;group=(group-1)&mask)
        {
            const int r=best[group].reel, rest=best[mask^group].cents;
            if(r==reelCount || rest<0) continue;
            const int cost=rest+neut[r].cents;
            if(current.cents>=0 && current.cents<=cost) continue;
            current.cents=cost;
            current.group=group;
        }
    }
    CablePlan plan;
    plan.cents=best[full].cents;
    if(plan.cents<0) return {};
    auto& s=plan.schedule;
    s.runs=runs;
    for(int mask=full;mask;mask^=best[mask].group) ++s.rolls;
    int roll=s.rolls;
    for(int mask=full;mask;mask^=best[mask].group)
    {
        const int group=best[mask].group, r=best[group].reel;
        ++plan.packs[r];
        s.rollM[--roll]=neut[r].metres;
        for(int i=0;i<runs;++i) if(group&(1<<i))
        {
            s.cutRoll[i]=roll;
            s.cutCm[i]=cm[i];
        }
    }
    return plan;
}

// Mini Power DE, 2026-12-29. Exact single items from SolarShopStatus.h,
// including the 800 W variant of 11006. A second head on a shared dock
// uses the single-unit price, never a second meter bundle.
inline constexpr int devicePrices[deviceCount]={
    10500,21900,76900,47900,146900,91900,89900,64900,
    134900,152900,169900,189900,314800,332800,349800,369800,139900,
    24900,49800,24900+10500,212900,778900,129900,64900,134900,4900,
    // Starting prices only. An actual MAP0 quote always uses its selected kW.
    77900,412800,647800,882800,
    191900, // Solarbank MAX AE111, lab-catalog.json SKU 10121
    7390 // HMS-400-1T, SKU 11011 without a mains cable
};
inline int devicePrice(const Build& b) { return b.map0()?b.map0Price():devicePrices[b.unit]; }
// Shared by the initial order and matching panel retrofits.
inline constexpr int modulePrices[panelCount]={7800,11900,7000,9500};
namespace flexkit
{
// DE, 2026-12-30. These are whole offers, not a per-module catalogue
// price. Keep the spare off the fence, MPPT plan and generation curve.
inline constexpr int nepCents=19900,pairCents=17900;
inline bool nep(const Build& b) { return b.nep() && b.flex() && b.count==2; }
inline bool spare(const Build& b) { return b.unit==hms400 && b.fence() && b.flex() && b.count==1; }
inline int panelLine(const Build& b)
{
    // Allocate the kit across the original receipt groups. Keep the
    // inverter line at the solo price for replacements and old saves.
    if(nep(b)) return nepCents-devicePrices[bdm600x];
    if(spare(b)) return pairCents;
    return modulePrices[b.panel]*b.count;
}
}
namespace meterprice
{
// This kit shares its SKU with the solo E5000 Pro. Only the exact
// variant includes a Gen 2 meter. The EUR 29.90 difference is never
// quoted as a standalone meter price.
struct Set { const char* sku; const char* variant; int cents; };
inline constexpr Set sb4{"10004","53357464158555",149890};
struct Price
{
    int extra=0;
    bool kit=false,open=false;
    constexpr int separate() const { return kit?0:extra; }
};
constexpr Price lookup(int unit,Id id)
{
    id=resolved(unit,id);
    if(unit==4 && id==Id::Solix2) return {sb4.cents-devicePrices[4],true};
    if(supplied(unit,id)) return {};
    const int cents=standalone(unit,id);
    return {cents,false,!cents};
}
inline Price initial(const Build& b)
{
    return b.needsMeter()?lookup(b.meterProfile(),b.meterId):Price{};
}
inline Price exchange(const UpgradeOffer& q)
{
    return q.commissionsMeter()?lookup(q.meterProfile(),q.proposedMeter()):Price{};
}
// Inspect the paid line, never the currently selected model after a swap.
// No meter line means no new purchase. Kits and old inclusive receipts
// also have zero-price lines, so zero alone cannot signal an open price.
inline bool missingCost(const Order& order)
{
    for(int i=0;i<order.size;++i)
        if(order.rows[i].kind==Supply::SmartMeter)
            return !order.rows[i].cents && lookup(order.unit,order.meterModel()).open;
    return false;
}
template<class G> inline bool missingCost(const G& game)
{
    if(missingCost(game.receipt)) return true;
    for(const auto& item:game.upgrade.history) if(exchange(item).open) return true;
    return game.upgrade.phase!=UpgradePhase::Idle && exchange(game.upgrade.offer).open;
}
}
// One kit per module: 55103 (balcony), 55102 (ballast), 55100 (tile).
// LV-B094 has no confirmed retail price. €42 is a comparable game estimate.
inline constexpr int mountingPrices[]={0,2990,4200,2990,2990,4990,2990};
inline constexpr int strapCents=125, stoneCents=500;
namespace delivery
{
inline int initialGrams(const Build& b)
{
    int grams=modulesGrams(b.panel,b.count,b.site)+deviceGrams(b.unit);
    if(b.multiPV())
        grams+=(b.stationCount()-1)*deviceGrams(b.unit)+interconnects[b.dock].grams;
    if(b.needsMeter()) grams+=500;
    if(b.hasACStore()) grams+=acStores[b.acStore].grams;
    return grams;
}
}
// Use the very same retail lines for the equipment comparison. Bundled
// heads and separate meters have different tax rounding and delivery groups.
inline void addPrimaryEquipment(Order& result,const Build& b)
{
    const auto sensor=meterprice::initial(b);
    if(b.unit==6) result.add(2,Supply::Inverter,1,devicePrices[1]);
    if(b.dualHMS())
    {
        result.add(2,Supply::Device,b.unit==18?2:1,devicePrices[17],17);
        if(b.unit==19) result.add(2,Supply::Device,1,devicePrices[0],0);
    }
    else if(sensor.kit)
    {
        result.add(2,Supply::Device,1,meterprice::sb4.cents);
        if(b.multiPV()) result.add(2,Supply::Device,b.stationCount()-1,devicePrice(b));
    }
    else result.add(2,Supply::Device,b.multiPV()?b.stationCount():1,devicePrice(b),b.map0KW());
    if(b.multiPV()) result.add(2,Supply::Dock,1,interconnects[b.dock].cents,b.dock);
    if(b.needsMeter()) result.add(2,Supply::SmartMeter,1,sensor.separate(),
        b.meterId==meterchoice::Id::Legacy?int(result.meterLan):int(b.meterId));
}

inline Order quote(const Build& b,int budget)
{
    if(b.unit<0 || b.unit>=deviceCount || b.panel<0 || b.panel>=panelCount ||
       int(b.site)<0 || b.site>Site::Park || b.count<1 || b.count>energy::maxPanels || b.count>b.inputs() ||
       !b.systemOK() || !b.validMeter() || b.count>b.maxCount() || !b.layoutOK() || budget<0) return {};
    Order result;
    result.start=budget;
    result.panel=b.panel;
    result.unit=b.unit;
    result.meterLan=b.needsMeter() && b.unit!=21 && b.meterLan;
    result.add(0,Supply::Panel,b.count,flexkit::panelLine(b)/b.count);
    if(!b.fence()) result.add(1,Supply::Mount,b.count,mountingPrices[int(b.site)]);
    int straps=0, middle=0, end=0, bolts=0;
    for(int i=0;i<b.count;++i)
        for(int slot=0;slot<b.clampCount(i);++slot)
        {
            const auto part=b.fixed(i,slot,Step::Clamp).type;
            if(part==Hardware::Strap) ++straps;
            else if(part==Hardware::MidClamp) ++middle;
            else if(part==Hardware::EndClamp) ++end;
            else ++bolts;
        }
    result.add(1,Supply::Strap,straps,strapCents);
    result.add(1,Supply::Middle,middle,0);
    result.add(1,Supply::End,end,0);
    result.add(1,Supply::FrameBolt,bolts,0);
    if(b.wall())
    {
        result.add(1,Supply::Anchor,b.count*4,0);
        result.add(1,Supply::Brace,b.count*2,0);
    }
    if(b.tile() || b.ballast() || b.balcony())
    {
        Rig rig;
        rig.plan(b);
        auto count=[&](Part kind)
        {
            int n=0;
            for(int k=0;k<rig.size;++k) if(rig.pieces[k].type==kind) ++n;
            return n;
        };
        result.add(1,Supply::BalconyHook,count(Part::HandrailHook),0);
        result.add(1,Supply::ShortRail,count(Part::ShortRail),0);
        result.add(1,Supply::Brace,count(Part::Arm),0);
        result.add(1,Supply::Carrier,count(Part::Carrier),0);
        result.add(1,Supply::RoofHook,count(Part::RoofHook),0);
        result.add(1,Supply::Rail,count(Part::Rail),0);
        result.add(1,Supply::Join,count(Part::Join),0);
        result.add(1,Supply::Fixing,count(Part::Bolt),0);
        result.add(1,Supply::ClipSet,count(Part::Cable),0);
        result.add(1,Supply::Stone,count(Part::Stone),stoneCents);
    }
    addPrimaryEquipment(result,b);
    bool ports[energy::maxPanels]{};
    const int runs=b.grouped()?b.strings():b.count;
    int extensions=0;
    double cuts[maxDCRuns]{};
    for(int i=0;i<b.count;++i)
    {
        const auto& line=b.lines[i];
        if(line.port<0 || line.port>=(b.grouped()?b.count:b.inputs()) ||
           line.bends<0 || line.bends>3 || ports[line.port]) return {};
        ports[line.port]=true;
        const auto wire=b.route(i);
        if(!wire.valid || !std::isfinite(wire.cm) || wire.cm<=0.) return {};
        const int run=b.grouped()?routing::channel(b,line.port):i;
        double cm=wire.cm;
        if(b.branchCount(run)>1)
        {
            // One cable kit per input. The supplied leads need plugs
            // and extra cable only where an extension is required.
            cm=std::max(0.,cm-Build::suppliedBranchCm);
            if(cm>0.) ++extensions;
            if(routing::tail(b,line.port))
            {
                const auto main=b.trunk(run);
                if(!main.valid || !std::isfinite(main.cm) || main.cm<=0.) return {};
                cm+=main.cm;
            }
        }
        result.measured+=cm;
        cuts[run]+=cm;
    }
    const auto plan=cablePlan(cuts,runs);
    if(plan.cents<0) return {};
    result.schedule=plan.schedule;
    for(int r=0;r<reelCount;++r)
        result.add(3,Supply::DC,plan.packs[r],neut[r].cents,neut[r].metres);
    // Two conductors, two ends each: two male/female pairs per route.
    result.add(3,Supply::Connector,(runs+extensions)*2,mc4Pair);
    for(int ways:{2,3})
        result.add(3,Supply::YBranch,b.branchPairs(ways),yPairCents(ways),ways);
    // A replacement is one complete lead, not an extension of the short one.
    // An unconfirmed kit gets neither an invented length nor a price.
    const auto point=b.outletAnchor();
    const auto ac=b.acLead(point);
    if(!ac.allowed()) return {};
    if(ac.state==aclead::State::Fixed)
    {
        // Fixed wiring is outside the Schuko rule. Keep its existing tariff.
        const int half=b.legacyACHalfMetres(point);
        if(!half) return {};
        result.add(3,Supply::AC,half,50);
    }
    else if(ac.number()) result.add(3,Supply::AC,1,ac.cents+b.acRule().initialCents,ac.number());
    if(b.hasACStore())
    {
        const auto extra=b.acStoreLead(point);
        if(!extra.allowed() || result.size>=int(std::size(result.rows))) return {};
        if(extra.number()) result.add(3,Supply::BatteryAC,1,extra.cents,extra.number());
    }
    // Every first order contains new modules, including a one-panel kit.
    result.total+=result.pricing(delivery::countryIndex()).total();
    return result;
}
}
