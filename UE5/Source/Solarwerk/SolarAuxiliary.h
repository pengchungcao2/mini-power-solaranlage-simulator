#pragma once
#include "SolarModel.h"

// A second inverter owns its panels and ports. Neither its modules nor
// an AC-coupled appliance are DC expansion packs on the original device.
namespace solar::auxiliary
{
inline constexpr int units[]={0,1,17,2,3,4,5,7,16,23};
inline bool supported(int unit)
{
    return std::find(std::begin(units),std::end(units),unit)!=std::end(units);
}
inline bool balconyFree(const Build& b)
{
    return b.canAddBalcony() && !b.panelCountOn(Site::Balcony);
}
struct Choice
{
    int quantity=0, panel=1, unit=0, store=-1;
    bool operator==(const Choice&) const = default;
};
inline Choice current(const Build& b)
{
    return {b.balconyPanels,b.balconyPanel,std::max(0,b.balconyUnit),b.sharedStore};
}
inline Choice initial(const Build& b)
{
    auto c=current(b);
    if(!c.quantity && balconyFree(b)) c.quantity=2;
    else if(!c.quantity && !b.hasACStore() && c.store<0) c.store=0;
    return c;
}
inline void configure(Build& b,const UpgradeOffer& q)
{
    b.balconyUnit=q.quantity?q.unit:-1;
    b.balconyPanel=q.quantity?q.panel:1;
    b.balconyPanels=q.quantity;
    b.sharedStore=q.acStore;
    b.sharedOffset=q.acStoreOffset;
}
enum class Error { None, Unchanged, Balcony, Layout, Inputs, Cable, Rack, Locked, Invalid };
struct Draft
{
    UpgradeOffer order{};
    Error error=Error::Invalid;
    bool ready() const { return error==Error::None; }
};
inline Draft plan(const Game& g,const Choice& c,const Life* home=nullptr)
{
    const auto& b=g.cfg;
    if(!retrofit::canPlan(g) || b.park() || g.upgrade.orders>=128 ||
       c.quantity<0 || c.quantity>2 || c.store< -1 || c.store>=acStoreCount ||
       (c.store>=0 && b.hasACStore()) || (b.sharedStore>=0 && c.store<0) ||
       (b.balconyUnit>=0 && (c.quantity!=b.balconyPanels || c.panel!=b.balconyPanel))) return {};
    if(c.quantity && (!supported(c.unit) || c.panel<0 || c.panel>=3)) return {};
    if(c.quantity && !balconyFree(b)) return {{},Error::Balcony};
    const bool head=c.quantity && b.balconyUnit!=c.unit;
    const bool ac=c.store!=b.sharedStore;
    if(!head && !ac) return {{},Error::Unchanged};
    if(head && (g.upgrade.lockedUnits&(1u<<c.unit))) return {{},Error::Locked};
    UpgradeOffer q;
    q.site=Site::Balcony;
    q.station=-1;
    q.from=b.unit;
    q.panels=b.count;
    q.quantity=c.quantity;
    q.unit=c.quantity?c.unit:b.unit;
    q.panel=c.quantity?c.panel:-1;
    q.acStore=c.store;
    q.acStoreOffset=ac?0:b.sharedOffset;
    q.beforeWh=int(b.totalStorage());
    auto next=b;
    configure(next,q);
    if(c.quantity)
    {
        const auto second=next.balconySystem();
        if(!next.layoutOK() || !second.layoutOK()) return {{},Error::Layout};
        if(pvplan::plan(second).unsafe()) return {{},Error::Inputs};
        q.watts=second.watts();
        if(head)
        {
            const auto bill=quote(second,baseBudget);
            if(!bill.valid()) return {{},Error::Cable};
            q.priceCents=devicePrice(second);
            q.grams=delivery::deviceGrams(c.unit);
            if(b.balconyUnit<0)
            {
                q.grams+=delivery::modulesGrams(c.panel,c.quantity,Site::Balcony)+bill.schedule.grams();
                q.panelCents=bill.groups[0];
                q.mountingCents=c.quantity*mountingPrices[int(Site::Balcony)];
                q.cableCents=bill.groups[3];
                q.cableCm=bill.measured;
            }
            else
            {
                // Reuse a long enough run, otherwise buy the complete new cut.
                const auto old=b.balconySystem();
                double cuts[2]{};
                int runs=0;
                for(int i=0;i<c.quantity;++i)
                    if(second.route(i).cm>old.route(i).cm+.01)
                    {
                        cuts[runs++]=second.route(i).cm;
                        q.cableCm+=cuts[runs-1];
                    }
                if(runs)
                {
                    const auto reels=cablePlan(cuts,runs);
                    if(reels.cents<0) return {{},Error::Cable};
                    q.cableCents=reels.cents+2*runs*mc4Pair;
                    q.grams+=reels.schedule.grams();
                }
                q.cableCents+=second.acLead(second.outletAnchor()).cents;
            }
        }
    }
    if(c.store>=0)
    {
        if(!fitRack(next,home)) return {{},Error::Rack};
        q.acStoreOffset=next.sharedOffset;
        if(ac)
        {
            const int prior=streamACHeads(b.sharedStore),target=streamACHeads(c.store);
            if(prior && target && target<prior) return {{},Error::Invalid};
            if(target>1)
            {
                // Shared AC storage uses the same incremental hardware as
                // the dedicated AC rack. Quantity here counts balcony panels.
                q.priceCents+=(target-prior)*acStores[0].cents;
                q.grams+=(target-prior)*acStores[0].grams;
                if(prior<2)
                {
                    q.dockCents=interconnects[1].cents;
                    q.priceCents+=q.dockCents;
                    q.grams+=interconnects[1].grams;
                }
            }
            else
            {
                q.priceCents+=acStores[c.store].cents;
                q.grams+=acStores[c.store].grams;
            }
            auto r=rack(next);
            q.cableCents+=r.acStoreLead(r.outletAnchor()).cents;
        }
    }
    q.afterWh=int(next.totalStorage());
    // Both branches arrive together. A controller swap never ships the
    // installed panels again. The component groups above exclude freight.
    q.priceCents+=q.panelCents+q.mountingCents+q.cableCents;
    q.dueCents=q.priceCents;
    q.priceDelivery();
    return {q,Error::None};
}

inline bool install(Game& g,Life& home,const UpgradeOffer& confirmed)
{
    if(!home.active || !confirmed.auxiliary() || confirmed.dueCents<=0 || confirmed.dueCents>g.balanceCents) return false;
    auto next=g.cfg;
    configure(next,confirmed);
    const auto checked=plan(g,current(next),&home);
    if(!checked.ready() || checked.order!=confirmed) return false;
    if(!g.cfg.totalStorage() && next.totalStorage()>0.) g.meter.policy=g.settledPolicy=Policy::Self;
    g.cfg=next;
    g.original=next;
    g.upgrade.history.push_back(confirmed);
    ++g.upgrade.orders;
    g.upgrade.spentCents+=confirmed.dueCents;
    g.balanceCents-=confirmed.dueCents;
    home.advance(g.cfg,g.settledPolicy,0.);
    home.setInvestment(g.receipt.total,g.upgrade.spentCents);
    g.refreshPanelOffer();
    return true;
}
}
