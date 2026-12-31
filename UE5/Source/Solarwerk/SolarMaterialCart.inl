#pragma once
#include "SolarModel.h"
#include "SolarShopStatus.h"
#include <string>

namespace solar::report::material
{
// Mini Power DE storefront snapshot, 2026-12-29. A variant ID and its
// matching SKU travel together. No lookup by simulated price or PDF text.
struct Variant { const char* id=nullptr; const char* sku=nullptr; };
constexpr Variant head(int unit)
{
    switch(unit)
    {
    case 0: return {"51372966871387","11016"}; // HMS-800-2WB
    case hms400: return {"52670171480411","11011"}; // HMS-400-1T
    case 1: return {"51384035180891","11006"}; // HMS-1600, 800 W
    case 2: return {"50287056748891","10003"}; // E2700 Pro
    case 4: return {"55291409203547","10004"}; // E5000 Pro, no meter
    case 17:return {"51384061821275","11009"}; // HMS-2000, 800 W
    case solarbankMaxUnit:return {"55291409662299","10121"};
    default:return {};
    }
}
constexpr Variant pack(int id)
{
    constexpr Variant packs[]={
        {}, // BP1600 reserved
        {"50392702779739","10012"}, // BP2700
        {"53049896894811","10013"}, // BP5000
        {"53368473190747","12001"}, // AB2000L
        {"53748244709723","11047"}, // HB-4020-S
        {"53450613358939","15005"}, // STREAM 5000
        {"53567562613083","29003"}, // B500
        {"53748077756763","12010"}, // AB3000L, distinct from AB3000X
        {"53102188691803","10014"}, // BP7000
        {"50555106492763","12003"}, // AB3000X
        {shopstatus::packs[10].id,shopstatus::packs[10].sku}, // VENUS D battery only
        {shopstatus::packs[msa2Peer].id,shopstatus::packs[msa2Peer].sku}
    };
    static_assert(std::size(packs)==storagePackCount);
    return id>=0 && id<storagePackCount?packs[id]:Variant{};
}
static_assert(std::string_view(pack(10).sku)=="14006" &&
              std::string_view(pack(10).id)!=shopstatus::trial("venusd").id);
constexpr Variant reel(int metres)
{
    // One SKU already contains both colours in the selected length.
    switch(metres)
    {
    case 10: return {"47116850921819","51201"};
    case 15: return {"47116850954587","51202"};
    case 25: return {"47116850987355","51204"};
    case 40: return {"50887325581659","51205"};
    case 50: return {"47116851020123","51206"};
    case 70: return {"50887325614427","51207"};
    case 80: return {"50887325647195","51208"};
    case 100:return {"47116851052891","51200"};
    case 200:return {"47246665843035","51203"};
    default:return {};
    }
}
constexpr Variant mc4{"47265970389339","31002"},dock{"51300489593179","10105"};

struct Cart
{
    std::string rows;
    const char* error=nullptr;
    int lines=0,pieces=0;
    void block(const char* reason="UNMAPPED")
    {
        if(!error) error=reason;
    }
    void add(Variant item,int quantity=1)
    {
        if(!item.id || !item.sku || quantity<=0) return block();
        rows+="MPITEM1|";
        rows+=item.id;
        rows+='|'+std::to_string(quantity)+'|'+item.sku+'\n';
        ++lines;
        pieces+=quantity;
    }
    std::string finish() const
    {
        // A partial mapping must never produce a purchasable subset.
        if(error || !lines) return std::string("MPBLOCK1|")+(error?error:"UNMAPPED")+'\n';
        return rows+"MPEND1|"+std::to_string(lines)+'|'+std::to_string(pieces)+'\n';
    }
    void panels(int id,int n)
    {
        switch(id)
        {
        case 0:return add({"51530527113563","27101"},n);
        case 1:return add({"54716483731803","20104"},n);
        case 2:return add({"54716483666267","70100"},n);
        default:return block();
        }
    }
    void mount(Site site,int n)
    {
        if(site==Site::Balcony) return add({"53638485508443","55103"},n);
        // 55100/55102 have no verified one-set-per-panel quantity.
        block();
    }
    void meter(meterchoice::Id id)
    {
        // Only these two entries are in the website's import allow-list.
        const auto item=meterprice::retail(id);
        if(id==meterchoice::Id::Solix2 || id==meterchoice::Id::ShellyPro)
            return add({item.variant,item.sku});
        block();
    }
    void lead(int unit)
    {
        // 10108 is the 15 m Schuko lead for Solarbank 2/3 only. Neither
        // Solarbank 4 nor MAX can silently substitute the Wieland lead.
        if(unit==2) return add({"50539013603675","10108"});
        block("MISMATCH");
    }
    void initial(const Build& b,const Order& order)
    {
        // This is the unpaid order only. Compare against its exact cuts and
        // rows so missing lines cannot silently become a smaller cart.
        const auto expected=quote(b,order.start);
        if(!expected.valid() || order.panel!=expected.panel || order.unit!=expected.unit ||
           order.total!=expected.total || order.size!=expected.size) return block("MISMATCH");
        const auto ac=b.acLead(b.outletAnchor());
        if(ac.state!=aclead::State::Supplied && ac.state!=aclead::State::Purchase)
            return block("UNAVAILABLE");
        for(int i=0;i<order.size;++i)
        {
            const auto& row=order.rows[i];
            const auto& check=expected.rows[i];
            if(row.kind!=check.kind || row.number!=check.number || row.amount!=check.amount ||
               row.cents!=check.cents) return block("MISMATCH");
            // The invoice splits one retail kit between the panel and head
            // groups. Export one SKU, never two kits or a second inverter.
            if(row.kind==Supply::Panel && flexkit::nep(b))
            {
                add({"55609555419483","82450"});
                continue;
            }
            if(row.kind==Supply::Device && flexkit::nep(b)) continue;
            if(row.kind==Supply::Panel && flexkit::spare(b))
            {
                add({"53621135376731","35100"}); // one installed, one spare
                continue;
            }
            if(row.kind==Supply::SmartMeter)
            {
                // A set is NOT the same-SKU solo variant. The Gen 2 set
                // and Gen 1 standalone sensor are not on the export list.
                // Never export just the head or silently replace the kit.
                if(meterprice::initial(b).kit) return block("UNMAPPED");
                if(row.cents && (order.unit==2 || order.unit==4 || order.unit==solarbankMaxUnit))
                    meter(meterprice::resolved(order.unit,order.meterModel()));
                else block("MISMATCH"); // No confirmed bundle with the advertised meter.
                continue;
            }
            if(!row.cents) continue; // supplied rails, clips and AC leads
            switch(row.kind)
            {
            case Supply::Panel:panels(order.panel,row.amount); break;
            case Supply::Mount:mount(b.site,row.amount); break;
            case Supply::Device:add(head(b.dualHMS()?row.number:order.unit),row.amount); break;
            case Supply::Inverter:add(head(1),row.amount); break;
            case Supply::Dock:if(!row.number) add(dock,row.amount); else block(); break;
            case Supply::DC:add(reel(row.number),row.amount); break;
            case Supply::Connector:add(mc4,row.amount); break;
            case Supply::AC:
                if(order.unit==hms400 && row.number==5) add({"47498339778907","11101"},row.amount);
                else if(row.number==15) lead(order.unit);
                else block();
                break;
            default:block(); break;
            }
        }
    }
    void panelOrder(const Build& before,const Build& next,const UpgradeOffer& q)
    {
        if(q.quantity) panels(q.panel,q.quantity);
        mount(q.site,q.kits);
        if(q.stones || q.straps || q.y2 || q.y3 || q.yCents) return block();
        if(!q.cableCents) return;
        if(q.movesPanel()) return block();
        retrofit::PanelWiring purchase;
        double measured=0.;
        if(retrofit::panelWiring(before,next,measured,&purchase)!=q.cableCents ||
           std::abs(measured-q.cableCm)>.001) return block("MISMATCH");
        for(int i=0;i<reelCount;++i)
            if(purchase.cable.packs[i]) add(reel(neut[i].metres),purchase.cable.packs[i]);
        add(mc4,purchase.pairs);
    }
    void upgrade(const Build& before,const Build& next,const UpgradeOffer& q)
    {
        // Never walk the old receipt or the upgrade history for quantities.
        if(q.auxiliary()) return block();
        if(!q.valid() || q.priceCents-q.creditCents!=q.dueCents) return block("MISMATCH");
        if(q.addPanel()) return panelOrder(before,next,q);
        if(q.newRuns || q.historicAC()) return block();
        if(q.addAC())
        {
            // Export the exact retail kit once. Standalone batteries are
            // separate only on a later order. Never sell a subset if a
            // required meter or the shared Gateway cannot be supplied.
            const auto sensor=meterprice::exchange(q);
            const int heads=streamACHeads(q.acStore);
            if(q.streamACGateway() && shopstatus::joins[1].status!=shopstatus::Status::Listed)
                return block("UNAVAILABLE");
            const int base=heads>1?q.quantity*acStores[0].cents+
                (q.streamACGateway()?interconnects[1].cents:0):acStores[q.acStore].cents;
            if(q.priceCents!=base+(q.commissionsMeter()?sensor.extra:0)+q.extraCents+q.cableCents+q.freightCents)
                return block("MISMATCH");
            if(q.commissionsMeter())
            {
                if(sensor.open || sensor.kit) return block();
                if(sensor.separate()) meter(q.proposedMeter());
                else if(!meterprice::supplied(q.meterProfile(),q.proposedMeter())) return block();
            }
            const auto store=shopstatus::stores[heads?0:q.acStore];
            if(store.status!=shopstatus::Status::Listed) return block("UNAVAILABLE");
            if(q.acStore==1)
            {
                if(q.extraPacks<0 || q.extraPacks>3 || (q.extraPacks && q.extraPack!=9))
                    return block("MISMATCH");
                const auto& model=retrofit::legacyACVariant(q.extraPacks);
                if(base+q.extraCents!=model.cents) return block("MISMATCH");
                const auto offer=shopstatus::trial(model.key);
                if(offer.status!=shopstatus::Status::Listed) return block("UNAVAILABLE");
                add({offer.id,offer.sku});
            }
            else
            {
                add({store.id,store.sku},heads>1?q.quantity:1);
                if(q.streamACGateway()) add({shopstatus::joins[1].id,shopstatus::joins[1].sku});
            }
        }
        else if(!q.expansion())
        {
            if(q.includesMeter())
            {
                const auto sensor=meterprice::exchange(q);
                if(sensor.kit) return block("UNMAPPED");
                if((q.unit!=2 && q.unit!=4) || sensor.open || !sensor.separate() ||
                    q.priceCents!=devicePrices[q.unit]+sensor.extra+q.extraCents+q.cableCents+q.freightCents)
                    return block("MISMATCH");
                meter(q.proposedMeter());
            }
            add(head(q.unit));
        }
        if(q.newPacks() && !(q.addAC() && q.acStore==1))
        {
            if(q.newPack()==1 && q.unit!=2) return block("MISMATCH");
            add(pack(q.newPack()),q.newPacks());
        }
        if(q.newDock())
        {
            if(q.dock) return block();
            add(dock);
        }
        if(q.bought15()) lead(q.acStore>=0?-1:q.unit);
        else if(q.cableCents) block();
    }
};
inline std::string items(const Game& game,const UpgradeOffer* pending,const Build* target)
{
    Cart cart;
    if(!game.paid) cart.initial(game.cfg,game.receipt);
    else if(pending && target) cart.upgrade(game.cfg,*target,*pending);
    return cart.finish();
}
}
