#include "../Source/Solarwerk/SolarModel.h"
#include "PVLegacyCases.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace solar;
using Phase=UpgradePhase;
int projects=0, orders=0;
void nearValue(double a,double b) { assert(std::abs(a-b)<1.e-7); }

void checkBranchBill(const Build& b,const Order& bill)
{
    const int two=b.groupedPV()?std::min(b.count-4,12-b.count):0;
    const int three=b.groupedPV()?std::max(0,b.count-8):0;
    assert(b.branchPairs(2)==two && b.branchPairs(3)==three);
    int rows=0, cables=0;
    for(int k=0;k<bill.size;++k)
    {
        const auto& row=bill.rows[k];
        if(row.cable()) cables+=row.cents;
        if(row.kind!=Supply::YBranch) continue;
        assert(row.cable() && !row.byLength() && (row.number==2 || row.number==3));
        assert(row.amount==(row.number==2?two:three) && row.cents>0);
        assert(row.cents==row.amount*yPairCents(row.number));
        ++rows;
    }
    assert(rows==int(two>0)+int(three>0) && cables==bill.groups[3]);
}

struct Live
{
    Game g;
    Life h;
    int paid=0;
    void begin(int unit,int count=2,bool legacy=false,int funds=baseBudget,Site site=Site::Garden,int panel=0,
               int houseStep=0,Anchor mount={})
    {
        g=Game{};
        g.cfg={site,panel,unit,count};
        g.cfg.widthStep=g.cfg.depthStep=houseStep;
        g.cfg.resetPose();
        g.budgetCents=g.balanceCents=funds;
        if(!legacy)
        {
            g.plan(true);
            if(mount.face!=Face::Auto)
            {
                g.cfg.mount=mount;
                assert(g.cfg.layoutOK() && g.cfg.acLeadsFit(g.cfg.outletAnchor()));
            }
            if(pvlegacy::overCurrent(g.cfg))
            {
                pvlegacy::reviewOld(g);
                pvlegacy::deliverOld(g);
            }
            else assert(g.reviewOrder() && g.approveOrder());
            g.stage=Stage::Work; // skip original delivery and installation
        }
        g.step=Step::Finish;
        h.begin(g.cfg,Policy::Self,2027,6,5,11.);
        EVConfig c;
        c.enabled=true;
        c.mode=EVMode::Immediate;
        assert(h.setEV(c));
        h.advance(g.cfg,Policy::Self,1.);
        assert(g.beginUpgrade() && g.beginUpgrade());
        checkBranchBill(g.cfg,g.receipt);
        paid=g.receipt.total;
        assert(g.balanceCents==funds-paid);
        assert(g.upgrade.orders==0 && g.upgrade.spentCents==0);
        assert(!g.upgradeOffer(-1).valid() && !g.upgradeOffer(g.upgradeCount()).valid());
        assert(!g.orderUpgrade(-1) && !g.nextUpgrade(h));
        ++projects;
    }

    int find(int unit,int pack=-1,int dock=-1,int station=-1) const
    {
        for(int i=0;i<g.upgradeCount();++i)
        {
            const auto o=g.upgradeOffer(i);
            if(!o.addAC() && !o.addPanel() && o.unit==unit && o.pack==pack && o.dock==dock && (station<0 || o.station==station)) return i;
        }
        return -1;
    }

    int panelIndex() const
    {
        for(int i=g.upgradeCount()-1;i>=0;--i) if(g.upgradeOffer(i).addPanel()) return i;
        return -1;
    }

    void complete(int index)
    {
        const auto q=g.upgradeOffer(index);
        auto& u=g.upgrade;
        const int n=u.orders, unit=g.cfg.unit;
        const double stored=h.stored, wh=g.cfg.storage(), pv=h.pv;
        const auto initial=g.cfg;
        const int smartPage=g.smartPage;
        const bool originalMeter=g.receipt.hasMeter();
        assert(q.includesMeter()==(!initial.needsMeter() && q.afterWh>0));
        const auto before=h.total;
        const auto today=h.today;
        const auto vehicle=h.ev;
        const bool running=h.running;
        assert(q.valid() && q.from==unit && q.beforeWh==wh);
        const int expectedShipping=!q.panelCents?0:q.panel==3?(q.quantity<8?7900:0):(q.quantity<10?9900:0);
        assert(q.freightCents==expectedShipping);
        if(q.addPanel() && !g.panelPlanConfirmed())
        {
            assert(!g.orderUpgrade(index) && n==u.orders);
            assert(g.confirmPanelPlan() && g.panelPlanConfirmed());
        }
        if(q.addPanel() && initial.panel==0 && !initial.directStations && initial.stationCount()==1 &&
           ((Sun500::supports(unit) && initial.count+q.quantity>4) ||
            ((unit==4 || unit==16) && initial.count+q.quantity>8)))
            pvlegacy::mailOld(g,index);
        else assert(g.orderUpgrade(index));
        assert(u.offer==q && u.phase==Phase::Mail);
        assert(!g.editPanelPlan() && !g.movePanel(0,0.,1.));
        assert(!g.setPanelQuantity(1));
        assert(g.beginUpgrade() && !g.orderUpgrade(index));
        paid+=q.dueCents;
        assert(g.balanceCents==g.budgetCents-paid);
        assert(g.receipt.total+u.spentCents==paid && int(u.history.size())==n);
        assert(u.orders==n+1 && u.links==0);
        auto step=[&](Phase next)
        {
            assert(g.nextUpgrade(h) && u.phase==next);
            assert(g.balanceCents==g.budgetCents-paid && u.orders==n+1);
            assert(int(u.history.size())==n && !g.setPanelQuantity(1));
            assert(!g.orderUpgrade(index));
            assert(g.cfg.storage()==wh && g.cfg.unit==unit && g.cfg.count==initial.count);
            assert(g.smartPage==smartPage && g.receipt.hasMeter()==originalMeter);
            assert(h.stored==stored && h.total.load==before.load);
        };
        step(Phase::Delivery);
        step(Phase::Unpack);
        step(Phase::Isolate);
        assert(!h.isolated);
        if(!q.expansion() && !q.pair() && !q.addPanel()) step(Phase::Remove);
        step(Phase::Place);
        assert(h.isolated && !h.pv && !h.discharge && !h.charge);
        nearValue(h.load,h.gridIn);
        step(Phase::Reconnect);
        for(int i=1;i<=q.connections();++i)
        {
            step(i==q.connections()?Phase::Test:Phase::Reconnect);
            assert(u.links==i);
        }
        assert(h.isolated && g.nextUpgrade(h) && u.phase==Phase::Done);
        assert(!h.isolated && h.currentBuild(g.cfg));
        assert(g.smartPage==(q.includesMeter()?4:smartPage) && g.receipt.hasMeter()==originalMeter);
        assert(g.cfg.needsMeter()==(initial.needsMeter() || q.includesMeter()));
        assert(g.cfg.storage()==q.afterWh && g.cfg.spec().storageWh==q.afterWh);
        assert(g.cfg.unit==(q.pair() || q.expansion() || q.addPanel()?unit:q.unit) &&
               g.cfg.acLimitW()==initial.acLimitW());
        assert(g.cfg.stationCount()==initial.stationCount()+int(q.pair()));
        assert(g.cfg.stationUnit(q.station)==q.unit);
        for(int s=0;s<g.cfg.stationCount();++s)
        {
            const int added=s==q.station?q.newPacks():0;
            assert(g.cfg.stationPacks(s)==initial.stationPacks(s)+added);
            assert(g.cfg.stationPack(s)==(added?q.newPack():initial.stationPack(s)));
            if(s!=q.station) assert(g.cfg.stationWh(s)==initial.stationWh(s));
        }
        if(q.addPanel())
        {
            const auto& b=g.cfg;
            assert(q.panel==initial.panel && q.panels==initial.count && q.watts==initial.watts());
            assert(b.count==q.panels+q.quantity && b.panel==q.panel && b.storage()==wh && b.layoutOK());
            assert(g.index==b.count && g.links==g.routeCount() && g.rig.finished());
            assert(b.stationFor(q.panels)==q.station && b.lines[q.panels].port==q.linePort);
            assert(q.port==(b.stringInverter()?routing::channel(b,q.linePort):b.inputFor(q.panels)));
            assert(b.forecast().total>initial.forecast().total &&
                   h.pv-h.charge+h.discharge<=b.acLimitW()+1.e-7);
            assert(q.kits==q.quantity && q.connections()==q.quantity && u.links==q.quantity);
            assert(q.y2==std::max(0,b.branchPairs(2)-initial.branchPairs(2)));
            assert(q.y3==std::max(0,b.branchPairs(3)-initial.branchPairs(3)));
            assert(q.yCents==q.y2*yPairCents(2)+q.y3*yPairCents(3));
            double cm=0.;
            assert(q.cableCents==retrofit::panelWiring(initial,b,cm)+q.yCents);
            nearValue(cm,q.cableCm);
            for(int i=0;i<b.count;++i)
            {
                assert(g.linked(i) && b.route(i).valid);
                if(routing::tail(b,b.lines[i].port)) assert(g.portSeated(g.leadPort(i)));
                if(i>=q.panels)
                {
                    const int j=i-q.panels;
                    assert(h.module[i]>0. && h.total.module[i]==0. && h.today.module[i]==0.);
                    assert(q.panelStation(j)==b.stationFor(i) && q.panelLinePort(j)==b.lines[i].port);
                    assert(q.panelPort(j)==(b.stringInverter()?routing::channel(b,b.lines[i].port):b.inputFor(i)));
                    continue;
                }
                nearValue((b.center(i)-initial.center(i)).size(),0.);
                assert(b.angle(i)==initial.angle(i) && b.lines[i].port==initial.lines[i].port);
                assert(before.module[i]==h.total.module[i] && today.module[i]==h.today.module[i]);
            }
            assert(h.running==running && h.days==0 && h.year==2027 && h.month==6 && h.day==5);
            for(int k=0;k<h.installed;++k)
                assert(h.total.app[k]==before.app[k] && h.today.app[k]==today.app[k]);
        }
        else
        {
            // Existing AC output stays available. A new DC-coupled head
            // may additionally store energy which was previously clipped.
            Life baseline=h;
            baseline.advance(initial,Policy::Direct,0.);
            const double ac=baseline.pv;
            assert(h.pv+1.e-7>=ac && h.pv<=ac+h.charge+1.e-7);
            if(initial.spec().dcChargeW==g.cfg.spec().dcChargeW && stored<wh) nearValue(h.pv,pv);
            baseline.advance(g.cfg,Policy::Direct,0.);
            nearValue(baseline.pv,ac);
        }
        assert(h.stored==stored && h.hour==12. && h.pv>0.);
        assert(h.total.pv==before.pv && h.total.used==before.used && h.today.load==today.load);
        assert(h.total.gridIn==before.gridIn && h.today.charge==today.charge);
        assert(h.ev.stored==vehicle.stored && h.ev.today.input==vehicle.today.input);
        assert(int(u.history.size())==n+1 && u.history.back()==q);
        assert(!g.orderUpgrade(index) && g.nextUpgrade(h) && u.phase==Phase::Idle);
        assert(!g.nextUpgrade(h) && g.beginUpgrade() && g.balanceCents==g.budgetCents-paid);
        ++orders;
    }
};

void exchanges()
{
    // German shipping is priced per delivery of new modules only.
    static_assert(delivery::fee(39999)==0 && delivery::fee(40000)==0 && delivery::fee(40001)==0);
    static_assert(delivery::fee(55000,delivery::Contents::Mounts)==0);
    static_assert(delivery::fee(27300,delivery::Contents::Modules)==9900);
    static_assert(delivery::fee(9*27300,delivery::Contents::Modules,9)==9900);
    static_assert(delivery::fee(10*27300,delivery::Contents::Modules,10)==0);
    static_assert(delivery::fee(4300,delivery::Contents::Flexible)==7900);
    static_assert(delivery::fee(7*4300,delivery::Contents::Flexible,7)==7900);
    static_assert(delivery::fee(8*4300,delivery::Contents::Flexible,8)==0);
    Live l;
    auto& g=l.g;
    for(int id:{0,1,17}) for(int to:{2,3,4,5,7,16,22,23,24})
    {
        l.begin(id,id==0?2:4,id==0);
        assert(g.upgradeCount()==(id==0?7:9)+acStoreCount && l.find(6)<0);
        if(id==0 && Sun500::supports(to)){ assert(l.find(to)<0); continue; }
        const int i=l.find(to);
        const auto q=g.upgradeOffer(i);
        assert(q.creditCents==(id==0?5250:id==1?10950:12450));
        assert(q.dueCents==devicePrices[to]+meterprice::exchange(q).extra-q.creditCents && q.connections()==g.cfg.count);
        assert(q.pallet()==(to==4 || to==5 || to==16 || Sun500::supports(to)));
        if(to==7)
        {
            const int cash=g.balanceCents;
            auto atCurrent=g.cfg;
            atCurrent.unit=to;
            const auto lead=atCurrent.acLead(atCurrent.outletAnchor());
            assert(lead.state==aclead::State::Unavailable && lead.allowed() && !lead.cents && !q.cableCents);
            assert(g.replacementFits(i,&l.h) && g.balanceCents==cash);
            assert(g.beginReplacement(i,&l.h));
            assert(g.replacementQuote()==q);
            // A legal ground location can still be beyond the 15 m limit.
            const Anchor far{Face::Ground,-660.,440.};
            atCurrent.mount=far;
            assert(atCurrent.layoutOK() && atCurrent.acLead(atCurrent.outletAnchor()).state==aclead::State::TooLong);
            assert(!g.moveReplacement(far,&l.h) && !g.confirmReplacement(&l.h) && g.balanceCents==cash);
            assert(g.moveReplacement({Face::Ground,g.cfg.house().front-65.,-460.},&l.h));
            assert(g.replacement.draft.acLead(g.cfg.outletAnchor()).state==aclead::State::Supplied);
            assert(g.confirmReplacement(&l.h));
        }
        l.complete(i);
        assert(g.cfg.unit==to && g.receipt.unit==id && g.cfg.storage()==batteryWh[to]);
        assert(l.h.stored==0. && g.cfg.inputs()==4);
        for(int j=0;j<g.upgradeCount();++j) assert(g.upgradeOffer(j).creditCents==0);
    }
    // Exact funding, one cent short, and trade-in based on a historic invoice.
    l.begin(0);
    const int limit=l.paid+g.upgradeOffer(0).dueCents;
    l.begin(0,2,false,limit-1);
    const int cash=g.balanceCents;
    assert(!g.orderUpgrade(0) && !g.upgrade.orders && g.balanceCents==cash);
    l.begin(0,2,false,limit);
    l.complete(0);
    assert(g.balanceCents==0 && !g.orderUpgrade(0));
    l.begin(1);
    for(int i=0;i<g.receipt.size;++i) if(g.receipt.rows[i].kind==Supply::Device)
        g.receipt.rows[i].cents=19900;
    assert(g.upgradeOffer(0).creditCents==9950);
    g.cfg.lines[0].port=100;
    assert(!g.upgradeCount() && !g.orderUpgrade(0) && !g.upgrade.orders);
    g.cfg.lines[0].port=g.cfg.lines[1].port;
    assert(!g.upgradeCount() && !g.orderUpgrade(0) && !g.upgrade.orders);
}
void packs()
{
    Live l;
    auto& g=l.g;
    for(int unit:{2,3,4,5,6,7,16,22,23,24}) for(int pack=0;pack<storagePackCount;++pack)
    {
        // Stack every pack with the close socket. Also exercise the full
        // stack crossing the 3 m threshold without purchasing an accessory.
        const bool zendure=unit==3 || unit==23;
        const Anchor head=zendure?Anchor{Face::Ground,649.,-440.}:Anchor{};
        l.begin(unit,Sun500::supports(unit)?4:2,false,baseBudget,Site::Garden,0,0,head);
        const int limit=stackLimit(unit,pack);
        assert((l.find(unit,pack)>=0)==(limit>0));
        if(!limit) continue;
        l.h.stored=1500.;
        for(int k=1;k<=limit;++k)
        {
            const int i=l.find(unit,pack);
            const auto q=g.upgradeOffer(i);
            auto enlarged=g.cfg;
            enlarged.pack=pack; enlarged.packs=k;
            const auto accessory=enlarged.acLead(enlarged.outletAnchor(),retrofit::owns15(g));
            if(zendure) assert(accessory.cm<=300. && accessory.state==aclead::State::Supplied && !accessory.cents);
            assert(accessory.allowed() && q.cableCents==accessory.cents);
            assert(q.priceCents==storagePacks[pack].cents+accessory.cents && q.connections()==1);
            assert(q.pallet()==(pack==2 || pack==5 || pack==6));
            l.complete(i);
            assert(g.cfg.pack==pack && g.cfg.packs==k && l.h.stored==1500.);
            assert(g.cfg.storage()==batteryWh[unit]+k*storagePacks[pack].wh);
            assert(g.cfg.column(Policy::Self)==9 && g.cfg.column(Policy::Reserve)==10);
            assert(g.cfg.forecast().spec.storageWh==g.cfg.storage());
            for(int p=0;p<storagePackCount;++p) if(p!=pack) assert(l.find(unit,p)<0);
        }
        assert(l.find(unit,pack)<0);
        const double original=l.h.stored;
        const auto start=l.h.total;
        const double accepted=l.h.acceptedWh, withdrawn=l.h.withdrawnWh;
        l.h.advance(g.cfg,Policy::Self,48.);
        const auto& t=l.h.total;
        nearValue(l.h.stored,original+(l.h.acceptedWh-accepted)-(l.h.withdrawnWh-withdrawn));
        assert(l.h.acceptedWh-accepted<=1000.*(t.charge-start.charge)+1.e-7);
        assert(l.h.withdrawnWh-withdrawn+1.e-7>=1000.*(t.discharge-start.discharge));
        nearValue(t.load,t.gridIn+t.used+t.unmet);
        nearValue(t.pv+t.discharge,t.used+t.charge+t.gridOut);
        if(zendure)
        {
            l.begin(unit);
            const auto startLead=g.cfg.acLead(g.cfg.outletAnchor());
            assert(startLead.state==aclead::State::Supplied);
            const int i=l.find(unit,pack);
            const int before=g.balanceCents;
            assert(g.setUpgradePacks(i,pack,limit));
            const auto full=g.upgradeOffer(i);
            Build preview;
            assert(g.previewUpgrade(full,preview));
            const auto raised=preview.acLead(preview.outletAnchor());
            assert(raised.state==aclead::State::Unavailable && raised.allowed() && raised.cm>300. && raised.cm<=1500.);
            assert(!raised.cents && !raised.number() && !full.cableCents && !full.bought15());
            assert(full.dueCents==limit*storagePacks[pack].cents && !full.freightCents);
            l.complete(i);
            assert(g.balanceCents==before-full.dueCents && g.cfg.packs==limit);
        }
    }
}
void pairs()
{
    Live l;
    auto& g=l.g;
    for(int unit:{2,4,7,16}) for(int peer:{2,4,7,16})
    {
        l.begin(unit,4);
        const int dock=connectionFor(unit,peer);
        if(dock<0)
        {
            for(int k=0;k<3;++k) assert(l.find(peer,-1,k)<0);
            continue;
        }
        const int pack=unit==16?5:unit==7?-1:1;
        if(pack>=0) l.complete(l.find(unit,pack));
        const int i=l.find(peer,-1,dock);
        const auto q=g.upgradeOffer(i);
        assert(q.station==1 && q.connections()==2 && q.pair() && q.newDock() && q.dockGrams>0 && q.dockCents>0);
        assert(q.dockCents==(dock==0?28390:dock==1?39900:1990));
        assert(q.dueCents==devicePrices[peer]+q.dockCents && q.creditCents==0);
        assert(q.pallet()==(peer==4 || peer==16));
        if(peer==2) assert(q.grams==33000 && q.dockGrams==14000 && !q.freightCents);
        l.complete(i);
        assert(g.cfg.paired() && g.cfg.peer==peer && g.cfg.dock==dock && g.cfg.pack==pack);
        for(int j=0;j<4;++j)
        {
            assert(g.cfg.stationFor(j)==j%2 && g.cfg.inputFor(j)==j/2);
            assert(g.cfg.unitFor(j)==(j%2?peer:unit));
        }
        assert(g.cfg.storage()==batteryWh[unit]+batteryWh[peer]+extensionWh(unit,pack,1));
        assert((l.find(peer,-1,dock,2)>=0)==(dock!=2));
        if(dock==2) assert(!g.upgradeCount());
        if(pack>=0) l.complete(l.find(unit,pack));
        assert(g.cfg.paired() && g.cfg.peer==peer && g.cfg.packs==(pack<0?0:2));
        g.reset();
        assert(!g.cfg.paired() && !g.cfg.packs && !g.upgrade.ready && g.upgrade.history.empty());
    }
    l.begin(2,1);
    assert(l.find(2,-1,0)<0 && l.find(4,-1,0)<0);
    l.begin(2,2);
    l.complete(l.find(4,-1,0));
    assert(l.find(2,-1,0)<0 && l.find(4,-1,0)<0 && l.find(4,2,-1,1)>=0);
}
void triples()
{
    Live l;
    auto& g=l.g;
    for(int first:{2,4,16}) for(int second:{2,4,16}) for(int third:{2,4,16})
    {
        const int dock=connectionFor(first,second);
        if(dock<0 || connectionFor(first,third)!=dock) continue;
        const bool eco=dock==1;
        l.begin(first,first==2?3:4);
        const auto annual=g.cfg.forecast().total;
        const auto length=g.cfg.wireLength();
        const int primaryPrice=l.paid;
        l.h.stored=1500.;
        l.complete(l.find(second,-1,dock,1));
        assert(g.upgradeCount()==(eco?3:6)+int(g.cfg.count<retrofit::panelCapacity(g.cfg)));
        const double secondOffset=g.cfg.stationOffset(1);
        const int pack[]={eco?5:first==2?1:2,eco?5:2,eco?5:third==2 || first==4?2:1};
        const int limit=eco?2:5;
        // Put a pack on head two before adding a third, even when both
        // controllers have the same model ID. Never retarget by model.
        l.complete(l.find(second,pack[1],-1,1));
        assert(!g.cfg.packs && g.cfg.peerPacks==1);
        const int i=l.find(third,-1,dock,2);
        const auto offer=g.upgradeOffer(i);
        assert(offer.valid() && offer.pair() && !offer.newDock() && offer.connections()==1);
        assert(!offer.dockCents && !offer.dockGrams && !offer.creditCents);
        assert(offer.dueCents==devicePrices[third] && offer.pallet()==(third!=2));
        l.complete(i);
        const auto& b=g.cfg;
        assert(b.stationCount()==3 && b.peer==second && b.third==third && b.dock==dock);
        assert(b.stationOffset(1)==secondOffset && b.stationOffset(2)!=secondOffset);
        for(int s=0;s<3;++s) assert(b.stationFits(b.stationOffset(s)));
        assert(!retrofit::describe(g,first,-1,dock).valid());
        for(int k=0;k<g.upgradeCount();++k) assert(g.upgradeOffer(k).expansion() || k==l.panelIndex());
        for(int k=0;k<b.count;++k)
        {
            assert(b.stationFor(k)==k%3 && b.inputFor(k)==k/3);
            assert(b.unitFor(k)==b.stationUnit(k%3));
        }
        int cost=devicePrices[second]+devicePrices[third]+interconnects[dock].cents;
        int capacityWh=0;
        for(int s:{2,0,1})
        {
            const int id=b.stationUnit(s), p=pack[s];
            assert(stackLimit(id,p)==limit);
            assert(!retrofit::describe(g,eco?2:16,p,-1,s).valid());
            for(int n=b.stationPacks(s);n<limit;++n)
            {
                const int idx=l.find(id,p,-1,s);
                assert(g.upgradeOffer(idx).maxPacks==limit);
                l.complete(idx);
                assert(b.stationPacks(s)==n+1 && b.stationWh(s)==batteryWh[id]+(n+1)*storagePacks[p].wh);
                for(int alt=0;alt<storagePackCount;++alt) if(alt!=p) assert(l.find(id,alt,-1,s)<0);
            }
            assert(l.find(id,p,-1,s)<0);
            capacityWh+=batteryWh[id]+limit*storagePacks[p].wh;
            cost+=limit*storagePacks[p].cents;
        }
        assert(g.upgradeCount()==int(b.count<retrofit::panelCapacity(b)) && !g.orderUpgrade(g.upgradeCount()));
        assert(g.upgrade.orders==2+3*limit && g.upgrade.spentCents==cost);
        assert(g.balanceCents==g.budgetCents-primaryPrice-cost);
        assert(b.storage()==capacityWh && b.forecast().spec.storageWh==capacityWh);
        assert(l.h.stored==1500. && l.h.currentBuild(b) && b.spec().acLimitW==800.);
        nearValue(b.forecast().total,annual);
        nearValue(b.wireLength(),length);
        if(eco) assert(capacityWh==45216);
        else if(first==4 && second==4 && third==4) assert(capacityWh==90432);
        int hubs=0;
        for(const auto& order:g.upgrade.history) hubs+=int(order.newDock());
        assert(hubs==1);
        g.reset();
        assert(g.cfg.stationCount()==1 && g.cfg.dock==-1 && g.cfg.storage()==batteryWh[first]);
        for(int s=0;s<3;++s) assert(!g.cfg.stationPacks(s) && g.cfg.stationPack(s)==-1);
        assert(g.cfg.peer==-1 && g.cfg.third==-1 && g.upgrade.history.empty());
    }
}
void thirdLimits()
{
    Live l;
    auto& g=l.g;
    l.begin(16,4);
    const int exact=l.paid+2*devicePrices[16]+interconnects[1].cents;
    l.begin(16,4,false,exact-1);
    l.complete(l.find(16,-1,1));
    const int cash=g.balanceCents;
    assert(cash==devicePrices[16]-1 && !g.orderUpgrade(l.find(16,-1,1)));
    assert(g.balanceCents==cash && g.upgrade.orders==1 && g.cfg.stationCount()==2);
    l.begin(16,4,false,exact);
    l.complete(l.find(16,-1,1));
    const int i=l.find(16,-1,1);
    Career c;
    assert(g.beginUpgrade(c) && !g.upgradeOffer(i).locked);
    l.complete(i);
    assert(!g.balanceCents && !g.orderUpgrade(l.find(16,5,-1,2)));
    auto damaged=g.cfg;
    damaged.third=4;
    assert(!retrofit::portsIntact(damaged));
    damaged=g.cfg;
    damaged.thirdPack=5;
    damaged.thirdPacks=3;
    assert(!retrofit::portsIntact(damaged));
    damaged=g.cfg;
    damaged.third=-1;
    damaged.thirdPack=5;
    damaged.thirdPacks=1;
    assert(!retrofit::portsIntact(damaged));
}
void placement()
{
    // At the edge of a ground installation the two neighbouring slots
    // can both be obstructed after a trade-in.
    for(auto site:{Site::Flat,Site::Tile})
    {
        Game g;
        auto& b=g.cfg;
        b.assignJob(int(site));
        b.unit=1;
        b.count=4;
        b.compactRows=b.emptyLot=true;
        assert(b.placeUnit(Face::Ground));
        b.unit=b.peer=2;
        b.dock=0;
        const double second=b.stationOffset(1);
        assert(b.stationFits(second) && !b.stationFits(2.*second) && !b.stationFits(-second));
        const auto q=retrofit::describe(g,4,-1,0);
        assert(q.valid() && q.station==2 && retrofit::prepare(b,q));
        assert(b.stationOffset(1)==second && b.stationFits(b.stationOffset(2)));
    }
}
void panels()
{
    Live l;
    auto& g=l.g;
    const int first=orders;
    // Every panel model, both roof orientations and the freestanding rack.
    for(auto site:{Site::Garden,Site::Flat,Site::Tile}) for(int p=0;p<panelCount;++p)
    {
        l.begin(1,3,false,baseBudget,site,p);
        const int i=l.panelIndex();
        const auto q=g.upgradeOffer(i);
        assert(i==7 && q.valid() && q.addPanel() && !q.locked && q.pallet() && q.connections()==1);
        assert(q.panelCents==modulePrices[p] && q.mountingCents==4990 && q.cableCents>=3490+2*mc4Pair);
        assert(q.panelCents+q.mountingCents+q.cableCents+q.freightCents==q.dueCents && !q.creditCents);
        assert(q.port==3 && q.station==0 && q.grams>delivery::modulesGrams(p,1,site));
        const int invoice=g.receipt.total;
        auto preview=g.cfg;
        assert(retrofit::panelPreview(preview,q) && preview.layoutOK() && preview.count==4);
        l.h.running=false;
        l.complete(i);
        assert(l.panelIndex()<0 && g.upgradeCount()==9+acStoreCount && g.receipt.total==invoice);
        nearValue((preview.center(3)-g.cfg.center(3)).size(),0.);
        l.h.advance(g.cfg,Policy::Self,.5);
        assert(l.h.total.module[3]>0. && l.h.total.module[3]==l.h.today.module[3]);
    }
    // A centred row of three cannot shift on a wall. A different surface
    // remains an option; an apartment tenant has only their own balcony.
    l.begin(1,3,false,baseBudget,Site::Wall);
    assert(!g.panelSiteAvailable(Site::Wall) && g.panelSiteAvailable(Site::Garden));
    assert(g.panelOffer(1).site==Site::Garden && l.panelIndex()>=0);
    l.begin(1,1,false,baseBudget,Site::Balcony);
    assert(g.panelLimit()==1 && g.panelOffer(1).mountingCents==2990);
    l.complete(l.panelIndex());
    assert(g.cfg.count==2 && !g.panelLimit() && l.panelIndex()<0);
    l.begin(1,2,false,baseBudget,Site::Wall);
    assert(g.upgradeOffer(l.panelIndex()).mountingCents==4200);
    l.complete(l.panelIndex());
    l.complete(l.panelIndex());
    assert(g.cfg.count==4 && l.panelIndex()<0);
    l.begin(0,1,false,baseBudget,Site::Fence,3);
    auto q=g.upgradeOffer(l.panelIndex());
    // Even the lightweight fence module requires a freight delivery.
    // Twelve straps and its cable roll ride on the same shipment.
    assert(q.grams>delivery::modulesGrams(3,1,Site::Fence) && q.grams<40000 && q.mountingCents==1500);
    assert(q.pallet() && q.freightCents==7900 && q.dueCents==q.panelCents+q.mountingCents+q.cableCents+7900);
    l.complete(l.panelIndex());
    assert(g.cfg.count==2 && l.panelIndex()<0);
    assert(g.receipt.freightCents()==7900 && g.upgrade.history.back().freightCents==7900);
    // Both modules, straps and cables shipped together cost just one fee.
    l.begin(0,2,false,baseBudget,Site::Fence,3);
    assert(g.receipt.freightCents()==7900 && g.receipt.groups[1]==2*1500);
    assert(delivery::initialGrams(g.cfg)+g.receipt.schedule.grams()<40000);
    l.begin(0,2);
    assert(l.panelIndex()<0);
    l.complete(l.find(2));
    l.complete(l.find(4,-1,0));
    l.complete(l.find(4,2,-1,1));
    l.h.stored=2700.;
    l.complete(l.panelIndex());
    q=g.upgradeOffer(l.panelIndex());
    assert(q.station==1 && q.unit==4 && q.port==1);
    l.complete(l.panelIndex());
    assert(g.cfg.paired() && g.cfg.peerPacks==1 && g.cfg.storage()==12736.);
    l.complete(l.find(4,-1,0,2));
    assert(g.cfg.stationCount()==3 && g.cfg.count==4 && l.h.stored==2700.);
    // A shuffled original terminal assignment can leave a low-numbered
    // socket free. Do not duplicate its neighbour or rewrite existing leads.
    l.begin(2,2);
    g.cfg.switchPort(0,3);
    // The test changes a commissioned lead directly. Refresh the household
    // as a real wiring commit does before ordering the next panel.
    assert(!l.h.currentBuild(g.cfg));
    const auto recorded=l.h.total.pv;
    l.h.applyEnvironment(g.cfg);
    assert(l.h.currentBuild(g.cfg) && l.h.total.pv==recorded);
    const auto route=g.cfg.spec().inputs;
    assert(route.tracker(route.channel[0])==3);
    g.refreshPanelOffer();
    assert(g.upgradeOffer(l.panelIndex()).linePort==0);
    l.complete(l.panelIndex());
    assert(g.cfg.lines[0].port==3 && g.cfg.lines[1].port==1 && g.cfg.lines[2].port==0);
    // One cent short, exact budget and a stale layout between quote and pay.
    l.begin(1,3);
    const int exact=l.paid+g.upgradeOffer(l.panelIndex()).dueCents;
    l.begin(1,3,false,exact-1);
    const int cash=g.balanceCents;
    assert(g.confirmPanelPlan());
    assert(!g.orderUpgrade(l.panelIndex()) && cash==g.balanceCents && !g.upgrade.orders);
    l.begin(1,3,false,exact);
    const int i=l.panelIndex();
    assert(g.confirmPanelPlan());
    g.cfg.pose[2].across=999.;
    assert(!g.orderUpgrade(i) && !g.upgrade.orders);
    g.cfg.pose[2].across=0.;
    l.complete(i);
    assert(!g.balanceCents);
    // Stay on the installed string model at its rated game size. Keep
    // existing positions and preserve the original retail invoice.
    for(int count:{5,10,20,30,39})
    {
        l.begin(15,count,false,baseBudget,Site::Flat);
        assert(l.panelIndex()==0 && g.upgradeCount()==1);
        const auto option=g.upgradeOffer(0);
        assert(option.port==count/10 && option.linePort==count);
        l.complete(0);
        assert(g.cfg.count==count+1 && g.cfg.unit==15 && g.receipt.unit==15);
        if(count==39) assert(l.panelIndex()<0);
    }
    l.begin(8,20,false,baseBudget,Site::Tile);
    assert(g.cfg.acLimitW()==10000. && l.panelIndex()<0);
    std::printf("SolarPanel OK: %d completed orders in panel scenarios\n",orders-first);
}
void batches()
{
    Live l;
    auto& g=l.g;
    for(auto site:{Site::Tile,Site::Flat})
        for(int amount=1;amount<=8;++amount)
        {
            const bool tile=site==Site::Tile;
            const int initial=tile?10:20;
            l.begin(tile?8:14,initial,false,baseBudget,site,1,1);
            assert(g.panelLimit()==8 && g.panelQuantity()==1 && g.upgradeCount()==1);
            assert(!g.setPanelQuantity(0) && !g.setPanelQuantity(9) && !g.setPanelQuantity(-1));
            assert(!g.panelOffer(0).valid() && !g.panelOffer(9).valid() && g.panelQuantity()==1);
            assert(g.setPanelQuantity(amount));
            const auto q=g.upgradeOffer(0);
            assert(q==g.panelOffer(amount) && q.quantity==amount && q.panels==initial);
            assert(q.panelStation(-1)==-1 && q.panelPort(amount)==-1 && q.panelLinePort(amount)==-1);
            assert(q.panelCents==11900*amount && q.mountingCents==4990*amount && q.kits==amount);
            assert(q.grams>delivery::modulesGrams(q.panel,amount,q.site) && q.pallet() && q.freightCents==9900);
            assert(q.cableCents>=3490+amount*2*mc4Pair && !q.creditCents && !q.dockCents);
            assert(q.dueCents==q.panelCents+q.mountingCents+q.cableCents+q.freightCents);
            if(tile)
            {
                assert(!q.stones && !q.straps && q.rails==2*((amount+1)/2));
                assert(q.midClamps==2*(amount-1) && q.endClamps==4);
                assert(q.roofHooks==(amount==1?4:2*amount) && q.railJoins==2*((amount-1)/2));
            }
            else assert(q.stones==4*amount && !q.straps && !q.rails && !q.roofHooks);
            auto preview=g.cfg;
            assert(retrofit::panelPreview(preview,q) && preview.layoutOK() && preview.count==initial+amount);
            retrofit::PanelWiring purchase;
            double wire=0.;
            const int cable=retrofit::panelWiring(g.cfg,preview,wire,&purchase);
            assert(cable==q.cableCents);
            assert(q.grams==delivery::modulesGrams(q.panel,amount,q.site)+purchase.cable.schedule.grams());
            const auto planned=quote(preview,g.budgetCents);
            assert(planned.valid() && planned.groups[1]-g.receipt.groups[1]==q.mountingCents);
            const int balance=g.balanceCents, bill=g.receipt.total;
            l.h.running=false;
            if(!tile) l.h.stored=4000.;
            l.complete(0);
            assert(g.upgrade.orders==1 && g.upgrade.history.size()==1 && g.upgrade.history[0]==q);
            assert(g.upgrade.spentCents==q.dueCents && g.balanceCents==balance-q.dueCents);
            assert(g.receipt.total==bill && g.panelQuantity()==1 && g.cfg.count==initial+amount);
            for(int j=0;j<g.cfg.count;++j) nearValue((g.cfg.center(j)-preview.center(j)).size(),0.);
            l.h.advance(g.cfg,Policy::Self,.5);
            for(int j=initial;j<g.cfg.count;++j) assert(l.h.total.module[j]>0.);
            if(amount==8) std::printf("SolarPanel batch %d->%d: %d kits, %d g, %d cents, %d links, one order\n",
                initial,g.cfg.count,q.kits,q.grams,q.dueCents,q.connections());
        }

    // Neither insufficient funds nor a stale offer may result in a smaller,
    // partially installed order. Only the exact selected batch is payable.
    l.begin(8,10,false,baseBudget,Site::Tile,1,1);
    const int exact=l.paid+g.panelOffer(8).dueCents;
    l.begin(8,10,false,exact-1,Site::Tile,1,1);
    assert(g.setPanelQuantity(8) && g.panelOffer(7).dueCents<=g.balanceCents);
    const int before=g.balanceCents;
    assert(g.confirmPanelPlan());
    assert(!g.orderUpgrade(0) && g.upgrade.orders==0 && g.upgrade.history.empty());
    assert(g.balanceCents==before && g.panelQuantity()==8 && g.cfg.count==10);
    l.begin(8,10,false,exact,Site::Tile,1,1);
    assert(g.setPanelQuantity(8));
    assert(g.confirmPanelPlan());
    const auto intact=g.upgrade.panelOptions[7];
    g.upgrade.panelOptions[7].panelSlots[7].up=9000.;
    assert(!g.orderUpgrade(0) && g.balanceCents==intact.dueCents && !g.upgrade.spentCents);
    g.upgrade.panelOptions[7]=intact;
    l.complete(0);
    assert(!g.balanceCents && g.panelLimit()==2 && !g.setPanelQuantity(3));
    assert(!retrofit::panelQuote(g.cfg,3).valid() && !retrofit::panelQuote(g.cfg,9).valid());

    // One two-panel order reaches both heads through distinct unused ports.
    l.begin(2,2);
    l.complete(l.find(4,-1,0));
    assert(g.panelLimit()==6 && g.setPanelQuantity(2));
    auto q=g.panelOffer(2);
    assert(q.panelStation(0)==0 && q.panelStation(1)==1 && q.panelPort(0)==1 && q.panelPort(1)==1);
    assert(q.kits==2 && q.stones==8 && q.mountingCents==9980);
    l.complete(l.panelIndex());
    assert(g.cfg.count==4 && g.panelLimit()==4 && g.upgrade.orders==2);
    assert(g.setPanelQuantity(4));
    l.complete(l.panelIndex());
    assert(g.cfg.count==8 && !g.panelLimit() && g.cfg.groupedPV() && g.cfg.stationCount()==2);
    l.begin(1,2,false,baseBudget,Site::Wall);
    assert(g.panelLimit()==2 && g.setPanelQuantity(2));
    q=g.panelOffer(2);
    assert(q.kits==2 && q.mountingCents==8400 && !q.stones);
    l.complete(l.panelIndex());
    l.begin(15,32,false,baseBudget,Site::Flat);
    assert(g.setPanelQuantity(8));
    l.complete(0);
    assert(g.cfg.count==40 && !g.panelLimit() && !g.upgradeCount());
}
void groupedPanels()
{
    Live l;
    auto& g=l.g;
    const auto& b=g.cfg;
    const int first=orders;
    for(auto site:{Site::Garden,Site::Tile,Site::Flat}) for(int unit:{2,4,16,22,24})
    {
        const int cap=unit==2 || Sun500::supports(unit)?8:12;
        // Cross the fourth panel in one delivery or extend a system that
        // was built with parallel collection from the outset.
        for(int count:{4,5,cap-1})
        {
            l.begin(unit,count,false,baseBudget,site,0,1);
            const auto prior=b;
            const int quantity=cap-count;
            assert(g.panelLimit()==quantity && g.setPanelQuantity(quantity));
            const auto q=g.panelOffer(quantity);
            assert(q.station==0 && !q.spareInputs && !q.spareWp && q.kits==quantity && q.priceCents>0);
            l.complete(l.panelIndex());
            assert(b.count==cap && b.groupedPV() && !b.stringInverter() && b.stationCount()==1);
            assert(b.pvLimitW()==(unit==2?3600.:Sun500::supports(unit)?2500.:5000.) && b.acLimitW()==800.);
            assert(!g.panelLimit() && l.panelIndex()<0 && b.originalSmallLot==(count==4));
            nearValue((b.unitPos()-prior.unitPos()).size(),0.);
            nearValue(b.house().back,prior.house().back);
            int ports[4]{}, terminals=0;
            for(int i=0;i<cap;++i)
            {
                const int port=b.inputFor(i), slot=b.lines[i].port;
                assert(port==slot%4 && b.stationFor(i)==0 && g.leadPort(i)==port);
                assert(routing::channel(b,slot)==port);
                terminals+=int(routing::tail(b,slot));
                ++ports[port];
            }
            assert(terminals==4 && g.seatedPorts==15);
            for(int n:ports) assert(n==cap/4);
            assert(g.tigoQuote(l.h,0).status==TigoStatus::Micro);
        }
    }
    for(int unit:{18,19})
    {
        l.begin(unit,4,false,baseBudget,Site::Tile,0,1);
        const int cap=unit==18?8:6;
        const auto initial=b;
        assert(!b.needsMeter() && !g.receipt.hasMeter() && !b.storage());
        assert(g.upgradeCount()==1+acStoreCount && g.panelLimit()==cap-4 && !g.setPanelQuantity(cap-3));
        l.complete(0); // Keep the 4 -> 5 boundary observable.
        assert(b.count==5 && b.originalSmallLot && g.setPanelQuantity(cap-5));
        l.complete(0);
        assert(b.originalSmallLot && b.dualHMS() && !b.groupedPV() && b.count==cap);
        assert(g.upgradeCount()==acStoreCount && !g.panelLimit() && !g.receipt.hasMeter() && !b.needsMeter());
        nearValue((b.unitPos()-initial.unitPos()).size(),0.);
        nearValue(b.stationOffset(1),initial.stationOffset(1));
        int used[2]{};
        for(int i=0;i<cap;++i)
        {
            const int station=b.stationFor(i), input=b.inputFor(i);
            assert(station>=0 && station<2 && input>=0 && input<b.stationInputs(station));
            assert(!(used[station]&(1<<input)));
            used[station]|=1<<input;
        }
        assert(used[0]==15 && used[1]==(unit==18?15:3) && g.seatedPorts==(1u<<cap)-1u);
    }
    for(int unit:{20,21})
    {
        l.begin(unit,32,false,baseBudget,Site::Flat);
        // 33 panels produce four strings. No pairing can put equal
        // lengths on both trackers. Reject before charging the customer.
        const int funds=g.balanceCents;
        assert(g.setPanelQuantity(1) && g.confirmPanelPlan());
        auto bad=b;
        assert(retrofit::prepare(bad,g.panelOffer(1)));
        assert(pvplan::plan(bad).unsafe() && !g.orderUpgrade(0));
        assert(g.balanceCents==funds && !g.upgrade.orders && b.count==32);
        assert(g.editPanelPlan());
        assert(b.huawei() && b.acLimitW()==15000. && b.pvLimitW()==22500.);
        assert(g.upgradeCount()==1 && g.panelLimit()==8 && g.setPanelQuantity(8));
        assert(g.panelOffer(8).spareWp==2500 && g.panelOffer(8).spareInputs==0);
        assert(g.tigoQuote(l.h,0).status==TigoStatus::Incompatible);
        l.complete(0);
        assert(b.count==40 && !g.upgradeCount() && b.storage()==(unit==21?13800.:0.));
    }
    std::printf("PV capacity OK: %d commissions with four input groups, dual HMS and Huawei\n",orders-first);
}
void branchRetrofits()
{
    Live l;
    auto& g=l.g;
    const auto& b=g.cfg;
    l.begin(4,6,false,baseBudget,Site::Flat,0,1);
    const int invoice=g.receipt.total;
    // Two pairs already fitted. On input 1 a 3-way pair replaces the
    // 2-way pair, which moves to a different input in the same order.
    assert(b.branchPairs(2)==2 && b.branchPairs(3)==0);
    assert(g.setPanelQuantity(3));
    const auto q=g.panelOffer(3);
    assert(q.y2==1 && q.y3==1 && q.yCents==yPairCents(2)+yPairCents(3));
    l.complete(l.panelIndex());
    assert(b.branchCount(0)==3 && b.branchCount(1)==2 && b.branchPairs(2)==3);
    assert(g.setPanelQuantity(3) && g.panelOffer(3).y2==0 && g.panelOffer(3).y3==3);
    l.complete(l.panelIndex());
    assert(b.branchPairs(2)==0 && b.branchPairs(3)==4 && g.receipt.total==invoice);
    assert(g.upgrade.history[0]==q && g.upgrade.history[1].yCents==3*yPairCents(3));
    l.begin(16,8,false,baseBudget,Site::Tile,0,1);
    const auto step=g.panelOffer(1);
    assert(step.y2==0 && step.y3==1 && step.yCents==yPairCents(3));
    const int shortByOne=g.receipt.total+step.dueCents-1;
    l.begin(16,8,false,shortByOne,Site::Tile,0,1);
    const int cash=g.balanceCents;
    assert(g.confirmPanelPlan() && !g.orderUpgrade(l.panelIndex()));
    assert(g.balanceCents==cash && !g.upgrade.orders && b.count==8);
}
void crossSurface()
{
    Live l;
    auto& g=l.g;
    l.begin(8,10,false,baseBudget,Site::Tile,1,1);
    const auto b=g.cfg;
    const int cash=g.balanceCents;
    assert(!g.setPanelSite(Site::Flat) && !g.setPanelSite(Site::Fence));
    assert(g.setPanelQuantity(8) && g.setPanelSite(Site::Garden));
    assert(g.panelQuantity()==8 && g.panelSite()==Site::Garden && g.panelLimit()==8);
    const auto initial=g.panelOffer(8);
    assert(initial.kits==8 && initial.stones==32 && !initial.rails && initial.grams>8*(24200+5000) && initial.freightCents==9900);
    assert(initial.spareWp==1360 && initial.spareInputs==2 && initial.cableCm>0.);
    assert(!g.orderUpgrade(0) && !g.panelPlanConfirmed());
    auto next=b;
    assert(retrofit::panelPreview(next,initial));
    assert(next.count==18 && next.panelCountOn(Site::Tile)==10 && next.panelCountOn(Site::Garden)==8);
    nearValue((b.unitPos()-next.unitPos()).size(),0.);
    for(int i=0;i<next.count;++i)
    {
        assert(next.panelFace(i)==(i<10?Face::Roof:Face::Ground));
        if(i<10) nearValue((b.center(i)-next.center(i)).size(),0.);
        else assert(next.center(i).z<50. && next.spec().panelTilt[i]==20);
    }
    const auto second=next.panelAnchor(11);
    assert(!g.placePanel(0,second.u,second.v) && !g.movePanel(2,10000.,0.));
    assert(!g.movePanel(8,1.,0.) && !g.movePanel(-1,0.,0.));
    assert(g.panelOffer(8)==initial && g.confirmPanelPlan());
    assert(g.movePanel(0,5.,0.) && !g.panelPlanConfirmed());
    assert(g.panelOffer(8).cableCm!=initial.cableCm && !g.orderUpgrade(0));
    assert(g.resetPanelPlan() && g.panelOffer(8)==initial);
    assert(g.movePanel(7,-5.,0.) && g.confirmPanelPlan());
    const auto moved=g.panelOffer(8);
    assert(g.editPanelPlan() && g.panelOffer(8)==moved && !g.orderUpgrade(0));
    assert(g.balanceCents==cash && g.cfg.count==10 && !g.upgrade.orders);
    l.complete(0);
    assert(g.upgrade.history[0]==moved && !g.panelPlanConfirmed());
    nearValue(g.cfg.center(17).x,next.center(17).x-5.);
    assert(g.setPanelSite(Site::Tile) && g.setPanelQuantity(2));
    assert(!g.turnPanel(0,1) && g.panelOffer(2).rails && !g.panelOffer(2).stones);
    l.complete(0);
    assert(g.cfg.count==20 && g.cfg.panelCountOn(Site::Garden)==8 && !g.panelLimit());
    assert(g.cfg.panelSite(18)==Site::Tile && g.upgrade.history[1].site==Site::Tile);
    l.begin(1,2,false,baseBudget,Site::Garden,1);
    assert(g.setPanelSite(Site::Tile) && g.panelOffer(1).roofHooks==4);
    l.complete(l.panelIndex());
    assert(g.cfg.panelWidth(2)==113.4 && g.cfg.panelTilt(2)==g.cfg.house().slope);
    assert(g.setPanelSite(Site::Wall) && g.panelOffer(1).mountingCents==4200);
    l.complete(l.panelIndex());
    assert(g.cfg.panelSite(3)==Site::Wall && !g.panelLimit());
    l.begin(1,2,false,baseBudget,Site::Flat,1);
    assert(g.setPanelSite(Site::Garden) && g.turnPanel(0,1));
    l.complete(l.panelIndex());
    assert(g.cfg.angle(2)==15 && g.cfg.panelSite(2)==Site::Garden);
    for(int unit:{1,2,4,16})
    {
        Build home;
        home.dwelling(4);
        home.unit=unit;
        home.count=2;
        home.resetPose();
        assert(home.house().front==180. && home.limits(Face::Terrace).side==210.);
        assert(home.maxCount()==2 && home.layoutOK() && home.unitAnchor().face==Face::Terrace);
        assert(!home.placeUnit(Face::EG) && home.placeUnit(Face::OG));
        assert(home.unitAnchor().face==Face::OG && home.unitPos().x>home.house().front);
        assert(home.surface(home.unitAnchor()).z==home.platform() && home.layoutOK() && home.wireLength()>0.);
        assert(home.placeUnit(Face::Terrace) && home.unitOK());
        home.dwelling(2);
        home.resetPose();
        assert(home.placeUnit(Face::EG) && home.placeUnit(Face::OG));
        assert(home.layoutOK() && home.wireLength()>0.);
    }
}
void environmentSizes()
{
    Game g;
    Life h;
    auto& b=g.cfg;
    b={Site::Garden,0,1,2};
    g.step=Step::Finish;
    assert(g.initializeEnvironment());
    h.begin(b,Policy::Self,2027,6,5,11.);
    assert(g.beginEnvironment(h) && g.addEnvironment(Item::Fir));
    auto& e=g.environment;
    auto& draft=e.draft;
    const int tree=e.selected;
    auto& fir=draft.decor[tree];
    fir.variant=2;
    // The 5.94 m fir in the editor screenshot could not grow from
    // 100 to 110 percent. Its crown reached the fence at Y = 7.89 m.
    assert(g.placeEnvironment(-317.,912.));
    nearValue(fir.height(),594.);
    nearValue(fir.width()*2.,213.84);
    const auto normal=draft;
    for(int pct=110;pct<=400;pct+=10)
    {
        assert(g.resizeEnvironment(1,0) && fir.scalePct==pct && g.environmentOK());
        nearValue(fir.width()*2.,213.84*pct/100.);
        nearValue(fir.groundWidth(),energy::trunkRadiusCm);
        assert(fir.height()==594. && fir.at.u==-317. && fir.at.v==912.);
    }
    assert(!g.resizeEnvironment(1,0) && fir.scalePct==400);
    assert(!g.placeEnvironment(-317.,789.)); // A trunk cannot occupy the fence.
    assert(!g.placeEnvironment(draft.center(0).x,draft.center(0).y));
    assert(!g.placeEnvironment(draft.unitAnchor().u,draft.unitAnchor().v));
    const auto shadow=draft.spec().shadows.objects[tree];
    nearValue(shadow.dx,427.68);
    nearValue(shadow.dy,427.68);
    assert(shadow.height==594. && shadow.x==-317. && shadow.y==912.);
    bool darker=false;
    for(int month=1;month<=12 && !darker;++month)
        for(double hour=6.;hour<19. && !darker;hour+=.25)
            darker=shadeAt(draft,0,month,hour)>shadeAt(normal,0,month,hour);
    assert(darker && g.addEnvironment(Item::Maple));
    assert(g.placeEnvironment(-317.,992.) && g.resizeEnvironment(30,0));
    assert(!g.placeEnvironment(-317.,913.) && g.environmentOK()); // no duplicate trunks
    const auto preview=g.environmentPreview(h);
    assert(g.applyEnvironment(h) && h.currentBuild(b) && b.decor[tree].scalePct==400);
    nearValue(h.pv,preview);
    // House dimensions are independent of nearby trees and other houses.
    b.items=0;
    b.emptyLot=true;
    h.applyEnvironment(b);
    assert(g.beginEnvironment(h) && g.addEnvironment(Item::House) && g.placeEnvironment(3050.,0.));
    auto& house=draft.decor[e.selected];
    assert(g.resizeEnvironment(15,0) && house.scalePct==250);
    assert(!g.resizeEnvironment(1,0) && house.scalePct==250);
    nearValue(house.width(),1262.5);
    nearValue(house.depth(),1027.5);
    assert(g.resizeEnvironment(-15,0));
    const int lot=e.selected;
    assert(g.addEnvironment(Item::Fir) && g.placeEnvironment(3050.,600.));
    e.selected=lot;
    assert(g.resizeEnvironment(2,0) && house.scalePct==120 && g.environmentOK());
    house.scalePct=251;
    assert(!g.environmentOK() && !g.applyEnvironment(h));
    house.scalePct=100;
    assert(g.placeEnvironment(-1300.,0.) && g.resizeEnvironment(0,60));
    const auto onRoad=g.environmentPreview(h);
    assert(g.placeEnvironment(-521.5,0.) && g.environmentOK());
    const auto nearHome=g.environmentPreview(h);
    assert(nearHome<h.pv && nearHome<=onRoad);
    assert(g.addEnvironment(Item::House));
    const int next=e.selected;
    assert(g.placeEnvironment(-521.5,1010.)); // attached at the eaves
    assert(g.placeEnvironment(-521.5,0.) && g.environmentOK()); // same footprint
    assert(!g.placeEnvironment(950.,0.) && !g.placeEnvironment(294.,0.));
    // Moving across a blocked position must not trap a dragged house.
    assert(g.placeEnvironment(950.,0.,true) && !g.environmentOK() && !g.applyEnvironment(h));
    assert(g.moveEnvironment(1200.,0.) && g.environmentOK());
    assert(!g.placeEnvironment(10001.,-10000.) && g.placeEnvironment(10000.,-10000.));
    const auto far=draft.spec().shadows.objects[next];
    assert(far.x==10000. && far.y==-10000. && far.z>0.);
    assert(far.z==draft.surface(draft.decor[next].at).z && far.height==draft.decor[next].height());
    const auto power=g.environmentPreview(h);
    assert(g.applyEnvironment(h) && b.decor[next].at.v==-10000. && h.currentBuild(b));
    nearValue(power,h.pv);
    std::puts("Environment OK: screenshot fir 2.14 to 8.55 m, crowns, road, joined houses, 100 m and shade");
}
void surroundings()
{
    Live l;
    auto& g=l.g;
    auto& h=l.h;
    // Both pre-existing and newly created neighbours participate in the
    // same physical scene. The duplex has one fewer original tree.
    for(int site=0;site<6;++site)
    {
        Game sample;
        auto& b=sample.cfg;
        b.assignJob(site);
        b.count=2;
        b.panel=site?1:3;
        b.unit=site?1:0;
        sample.step=Step::Finish;
        assert(sample.initializeEnvironment() && !sample.initializeEnvironment());
        assert(b.customEnvironment && b.sceneOK() && b.items==(b.homeStyle==2?15:16));
        Life live;
        live.begin(b,Policy::Self,2027,1,1,11.);
        assert(sample.beginEnvironment(live) && !sample.beginEnvironment(live));
        assert(!sample.addEnvironment(Item::Skylight) && !sample.addEnvironment(Item::Chimney));
        for(auto kind:{Item::Maple,Item::Fir,Item::House})
        {
            assert(sample.addEnvironment(kind) && sample.environmentOK());
            assert(sample.resizeEnvironment(-1,1) && sample.moveEnvironment(0.,2.));
        }
        assert(sample.environment.draft.items>16 && sample.applyEnvironment(live));
        assert(b.spec().shadows.items==b.items && live.currentBuild(b));
        assert(sample.tigoQuote(live,0).status==TigoStatus::Micro && !sample.installTigo(live,0));
    }

    l.begin(8,10,false,baseBudget,Site::Flat,1,1);
    auto& b=g.cfg;
    b.emptyLot=true;
    assert(g.initializeEnvironment() && !b.items && h.currentBuild(b));
    h.running=false;
    h.rate=4;
    const auto before=h;
    const int cash=g.balanceCents;
    auto unchanged=[&]()
    {
        assert(h.currentBuild(b) && h.running==before.running && h.rate==before.rate);
        assert(h.month==before.month && h.year==before.year && h.day==before.day &&
               h.hour==before.hour && h.days==before.days && h.stored==before.stored);
        assert(h.total.pv==before.total.pv && h.total.load==before.total.load &&
               h.total.euro()==before.total.euro() && h.total.gridCost()==before.total.gridCost());
        assert(h.today.pv==before.today.pv && h.today.used==before.today.used &&
               h.today.gridIn==before.today.gridIn && h.today.gridOut==before.today.gridOut);
        for(int i=0;i<b.count;++i)
            assert(h.total.module[i]==before.total.module[i] && h.today.module[i]==before.today.module[i]);
        for(int i=0;i<h.installed;++i)
            assert(h.total.app[i]==before.total.app[i] && h.today.app[i]==before.today.app[i]);
        assert(h.ev.stored==before.ev.stored && h.ev.total.input==before.ev.total.input);
    };
    auto tree=[&]()
    {
        assert(g.beginEnvironment(h) && g.addEnvironment(Item::Maple));
        assert(!g.placeEnvironment(-1300.,0.) && !g.placeEnvironment(5000.,0.));
        assert(g.placeEnvironment(-300.,-24.) && g.resizeEnvironment(4,29));
        assert(!g.orderUpgrade(0) && !g.installTigo(h,0));
        assert(b.items==0 && !b.tigoMask && g.balanceCents==cash);
        const auto w=g.environmentPreview(h);
        assert(w>0. && w<before.pv && w==g.environmentPreview(h));
        return w;
    };
    tree();
    g.cancelEnvironment();
    assert(!g.applyEnvironment(h) && !b.items && h.pv==before.pv);
    unchanged();
    const auto shaded=tree();
    assert(g.applyEnvironment(h) && b.items==1 && g.balanceCents==cash);
    nearValue(shaded,h.pv);
    unchanged();
    const auto q=g.tigoQuote(h,0);
    assert(q.ready() && q.quantity==1 && q.priceCents==3090 && q.mask==1ULL);
    assert(q.shaded>0. && q.gainW()>0. && q.afterW<=before.pv);
    assert(g.installTigo(h,0) && b.optimized(0) && !b.optimized(1));
    assert(g.balanceCents==cash-q.priceCents && g.upgrade.tigoCents==q.priceCents && g.beginUpgrade());
    nearValue(q.afterW,h.pv);
    unchanged();
    assert(g.tigoQuote(h,0).status==TigoStatus::Installed && !g.installTigo(h,0));
    assert(!g.installTigo(h,-1) && !g.installTigo(h,b.count) && g.balanceCents==cash-q.priceCents);
    std::printf("Environment %.2f W -> %.2f W with tree -> %.2f W after TS4-A-O, history retained\n",
                before.pv,shaded,h.pv);
    auto noOpt=before;
    auto bare=b;
    bare.tigoMask=0;
    noOpt.advance(bare,Policy::Self,.25);
    h.advance(b,Policy::Self,.25);
    assert(h.total.pv>noOpt.total.pv && h.today.pv>noOpt.today.pv);
    const auto recorded=h.total.pv;
    assert(g.beginEnvironment(h));
    g.environment.selected=0;
    assert(g.removeEnvironment() && g.applyEnvironment(h));
    assert(!b.items && b.optimized(0) && h.total.pv==recorded && h.pv>shaded);
    // Different orientations on one tracker must be paid for together.
    for(int shortage:{1,0})
    {
        const int bill=g.receipt.total;
        l.begin(8,10,false,bill+10*tigoUnitCents-shortage,Site::Flat,1,1);
        b.turn(0,12);
        h.applyEnvironment(b);
        const auto all=g.tigoQuote(h,0);
        assert(all.quantity==10 && all.priceCents==30900 && all.mask==1023ULL);
        // The turned panel is partially shaded on 5 June. The live quote
        // uses the city and calendar day, whereas shadeAt(month, hour)
        // uses the reference station at mid-month for the legacy charts.
        // Rebuild the field independently from the edited panel layout.
        assert(h.weatherTest()==energy::Irradiance::Typical && h.month==6 && h.day==5);
        const energy::Sky liveSky(b.city,h.month-1,h.day);
        assert(all.shaded>0. && all.shaded<1.);
        nearValue(all.shaded,b.spec().shadows.beamCover(0,liveSky.at(h.hour)));
        assert(all.status==(shortage?TigoStatus::Funds:TigoStatus::Ready));
        auto planned=b;
        assert(g.previewTigo(all,planned) && planned.tigoMask==all.mask && !b.tigoMask);
        assert(g.installTigo(h,0)==!shortage);
        assert(g.balanceCents==(shortage?30899:0) && b.tigoMask==(shortage?0ULL:1023ULL));
        assert(g.upgrade.spentCents==(shortage?0:30900) && g.beginUpgrade());
    }
}
void positionedSwap()
{
    Live l;
    l.begin(0);
    auto& g=l.g;
    auto& h=l.h;
    const int choice=l.find(2);
    const auto standard=g.upgradeOffer(choice);
    const auto old=g.cfg.unitAnchor();
    const auto cash=g.balanceCents;
    assert(standard.includesMeter() && !standard.relocated && g.replacementFits(choice,&h));
    assert(g.beginReplacement(choice,&h) && !g.orderUpgrade(choice,&h));
    assert(g.replacementQuote()==standard && !g.replacement.confirmed);
    assert(!g.moveReplacement({Face::EG,g.cfg.house().front+80.,0.},&h) && !g.replacement.valid);
    assert(!g.confirmReplacement(&h) && g.balanceCents==cash);
    assert(g.resetReplacement(&h) && g.replacementQuote()==standard);
    assert(g.replacementFloor(Face::OG,&h) && g.replacement.valid);
    const auto location=g.replacement.draft.unitAnchor();
    const auto moved=g.replacementQuote();
    assert(moved.relocated && moved.targetFace==Face::OG && moved.targetU==location.u && moved.targetV==location.v);
    assert(g.cfg.unitAnchor().face==old.face && g.cfg.unit==0 && g.balanceCents==cash);
    auto preview=g.cfg;
    assert(retrofit::swapPreview(preview,moved) && preview.unitAnchor().face==Face::OG && preview.layoutOK());
    assert(preview.unit==2 && (preview.homeOutlet()-g.cfg.homeOutlet()).size()==0.);
    double cuts[maxDCRuns]{};
    int runs=0;
    for(int i=0;i<preview.count;++i)
    {
        const auto cm=preview.route(i).cm;
        if(cm>g.receipt.schedule.cutCm[i]+1.e-7) cuts[runs++]=cm;
        assert((preview.center(i)-g.cfg.center(i)).size()==0.);
    }
    const auto ac=preview.acLead(preview.outletAnchor(),retrofit::owns15(g));
    assert(ac.allowed() && moved.acCents==ac.cents && moved.acHalfMetres==(ac.cents?30:0));
    assert(moved.newRuns==runs && moved.cableCents==moved.acCents+
           (runs?cablePlan(cuts,runs).cents+2*runs*mc4Pair:0));
    assert(moved.grams==standard.grams+(runs?cablePlan(cuts,runs).schedule.grams():0));
    assert(moved.dueCents==standard.dueCents-standard.cableCents+moved.cableCents && moved.creditCents==standard.creditCents);
    nearValue(moved.cableCm,preview.wireLength());
    assert(g.confirmReplacement(&h) && g.upgradeOffer(choice)==moved && !g.replacement.active);
    assert(g.beginReplacement(choice,&h) && g.replacementQuote()==moved);
    g.cancelReplacement();
    assert(g.upgradeOffer(choice)==standard && g.balanceCents==cash);
    assert(g.beginReplacement(choice,&h) && g.moveReplacement(location,&h) && g.confirmReplacement(&h));
    // A live occupant can move a device after planning. Reject that sale
    // without taking money or losing the option to select another floor.
    const auto previous=h.apps[0];
    h.apps[0].floor=Face::OG; h.apps[0].x=location.u-g.cfg.house().front; h.apps[0].y=location.v;
    assert(!g.replacementFits(choice,&h) && !g.orderUpgrade(choice,&h) && g.balanceCents==cash);
    h.apps[0]=previous;
    ++g.replacement.quote.dueCents;
    assert(!g.orderUpgrade(choice,&h) && g.balanceCents==cash);
    --g.replacement.quote.dueCents;
    l.complete(choice);
    assert(g.cfg.unitAnchor().face==Face::OG && g.cfg.unitAnchor().u==location.u &&
           g.cfg.unitAnchor().v==location.v && g.balanceCents==cash-moved.dueCents);
    assert(!g.beginReplacement(0,&h));

    l.begin(0,2,false,baseBudget,Site::Balcony);
    assert(g.beginReplacement(l.find(2),&h));
    for(Face f:{Face::EG,Face::Ground,Face::Roof,Face::Rear})
        assert(!g.replacementFloor(f,&h));
    assert(g.replacementFloor(Face::OG,&h) && g.confirmReplacement(&h));
    g.cancelReplacement();
    assert(g.cfg.unitAnchor().face==Face::Terrace);
    std::puts("Swap: placement, active household, one quote, rollback, PV and AC leads OK");
}

void bundledPacks()
{
    Live l;
    auto& g=l.g;
    Build preview;
    l.begin(1,2);
    const int zendure=l.find(23);
    assert(zendure>=0 && g.upgradePackLimit(zendure,7)>=4);
    const int sets[]={64900,110900,157900,203900,250900};
    for(int count=0;count<=4;++count)
    {
        assert(g.setUpgradePacks(zendure,7,count));
        const auto kit=g.upgradeOffer(zendure);
        assert(kit.zendureKit()==(count>0) && !kit.freightCents);
        assert(kit.priceCents==sets[count]+6890+kit.cableCents && kit.dueCents==kit.priceCents-kit.creditCents);
        assert(kit.grams>=28000+count*26300 && !kit.pallet());
    }
    l.complete(zendure);
    const auto single=g.upgradeOffer(l.find(23,7));
    assert(single.expansion() && !single.zendureKit() && single.packCents()==46900);
    l.begin(0,2);
    const int first=l.find(2);
    const auto bare=g.upgradeOffer(first);
    assert(g.upgradePackLimit(first,1)==5 && !g.upgradePackLimit(first,5));
    assert(g.setUpgradePacks(first,2,0) && !g.upgradeOffer(first).newPacks());
    assert(g.upgradeOffer(first).dueCents==bare.dueCents && g.upgradeOffer(first).extraPack==2);
    g.clearUpgradePacks();
    assert(g.upgradeOffer(first)==bare);
    assert(g.beginReplacement(first,&l.h) && g.replacementFloor(Face::OG,&l.h) &&
           g.confirmReplacement(&l.h));
    const auto moved=g.upgradeOffer(first);
    assert(moved.relocated && g.setUpgradePacks(first,1,3));
    const auto combo=g.upgradeOffer(first);
    const auto& bp=storagePacks[1];
    assert(combo.includesMeter() && combo.extraPacks==3 && combo.extraCents==3*bp.cents);
    assert(combo.dueCents==moved.dueCents+3*bp.cents && !combo.freightCents && combo.creditCents==bare.creditCents);
    assert(combo.cableCents==moved.cableCents && combo.grams==moved.grams+3*bp.grams && !combo.pallet());
    assert(!g.setUpgradePacks(first,1,6) && !g.setUpgradePacks(first,3,1) && g.upgradeOffer(first)==combo);
    assert(g.previewUpgrade(combo,preview) && preview.packs==3 && preview.unitAnchor().face==Face::OG);
    assert(g.cfg.unit==0 && !g.cfg.storage() && g.balanceCents==g.budgetCents-l.paid);
    auto bad=combo;
    ++bad.extraPacks;
    assert(!g.previewUpgrade(bad,preview) && preview.packs==3);
    l.complete(first);
    const int more=l.find(2,1,-1,0);
    assert(g.upgradePackLimit(more,1)==2 && l.find(2,2)<0);
    assert(!g.setUpgradePacks(more,1,0) && !g.setUpgradePacks(more,2,1));
    assert(!g.setUpgradePacks(more,1,3) && g.setUpgradePacks(more,1,2));
    const auto top=g.upgradeOffer(more);
    assert(top.expansion() && top.quantity==2 && !top.extraPacks && top.grams==2*bp.grams);
    // Separate 27 kg packages stay below the limit, even at 54 kg combined.
    assert(top.grams==54000 && !top.freightCents && !top.pallet());
    assert(top.priceCents==2*bp.cents && top.afterWh==batteryWh[2]+5*bp.wh && top.connections()==1);
    assert(g.previewUpgrade(top,preview) && preview.packs==5 && g.cfg.packs==3);
    l.complete(more);
    assert(g.cfg.packs==5 && l.find(2,1)<0 && g.upgrade.history.size()==2);

    for(int primary:{2,16})
    {
        l.begin(primary,4);
        const int dock=primary==2?0:1,peer=primary==2?4:16;
        const int pack=primary==2?2:5,n=stackLimit(peer,pack);
        for(int s=1;s<=2;++s)
        {
            const int i=l.find(peer,-1,dock,s);
            const auto base=g.upgradeOffer(i);
            assert(base.newDock()==(s==1) && g.upgradePackLimit(i,pack)==n);
            assert(g.setUpgradePacks(i,pack,n) && !g.setUpgradePacks(i,pack,n+1));
            const auto q=g.upgradeOffer(i);
            assert(q.priceCents==devicePrices[peer]+(s==1?interconnects[dock].cents:0)+n*storagePacks[pack].cents);
            assert(q.grams==base.grams+n*storagePacks[pack].grams && q.dockGrams==base.dockGrams);
            assert(q.newPacks()==n && q.station==s && q.pair() && q.connections()==base.connections());
            assert(g.previewUpgrade(q,preview) && preview.stationPacks(s)==n);
            l.complete(i);
            assert(g.cfg.stationCount()==s+1 && l.find(peer,pack,-1,s)<0);
        }
        assert(!g.cfg.packs && g.cfg.peerPacks==n && g.cfg.thirdPacks==n);
        assert(g.cfg.storage()==batteryWh[primary]+2*(batteryWh[peer]+n*storagePacks[pack].wh));
    }

    l.begin(2);
    const int cost=l.paid+5*bp.cents+aclead::item10108;
    for(int funds:{cost-1,cost})
    {
        l.begin(2,2,false,funds);
        const int i=l.find(2,1);
        assert(g.setUpgradePacks(i,1,5) && g.previewUpgrade(g.upgradeOffer(i),preview));
        assert(g.upgradeOffer(i).bought15());
        if(funds<cost)
            assert(!g.orderUpgrade(i) && !g.upgrade.orders && g.balanceCents==funds-l.paid && !g.cfg.packs);
        else { l.complete(i); assert(!g.balanceCents && g.cfg.packs==5); }
    }
    std::puts("Batches: movable head, stacks, hubs, previews, capacity and exact budget OK");
}

void unlocks()
{
    Live l;
    auto& g=l.g;
    Career c;
    l.begin(0);
    assert(c.deviceReady(16) && g.beginUpgrade(c));
    g.upgrade.lockedUnits=unsigned((1ull<<deviceCount)-1); // legacy save, including bit 31
    for(int id:{3,5,7,16})
    {
        const int i=l.find(id);
        assert(!g.upgradeOffer(i).locked && g.upgradeOffer(i).dueCents>0);
    }
    assert(!g.upgradeOffer(l.find(2)).locked && !g.upgradeOffer(l.find(4)).locked);
    c.tools=1<<7;
    assert(c.deviceReady(16) && g.beginUpgrade(c));
    assert(!g.upgradeOffer(l.find(7)).locked && !g.upgradeOffer(l.find(16)).locked);
    l.complete(l.find(16));
    c.tools=0;
    assert(g.beginUpgrade(c) && !g.upgradeOffer(l.find(16,-1,1)).locked);
    assert(!g.upgradeOffer(l.find(16,5)).locked);
    l.complete(l.find(16,5));
}
}
int main()
{
    bundledPacks();
    positionedSwap();
    exchanges();
    packs();
    pairs();
    triples();
    thirdLimits();
    placement();
    unlocks();
    panels();
    batches();
    groupedPanels();
    branchRetrofits();
    crossSurface();
    environmentSizes();
    surroundings();
    std::printf("SolarUpgrade OK: %d projects, %d orders with commissioning\n",projects,orders);
}
