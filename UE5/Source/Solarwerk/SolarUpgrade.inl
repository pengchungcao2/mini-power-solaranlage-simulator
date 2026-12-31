#pragma once

namespace solar
{
namespace auxiliary
{
// Reuse the rack, clearance and lead geometry. The master never changes
// its controller ID or assigns any existing DC packs to this appliance.
inline Build rack(const Build& b)
{
    auto r=b;
    r.acStore=b.sharedStore;
    r.acStoreOffset=b.sharedOffset;
    r.packs=0;
    r.pack=-1;
    return r;
}
inline bool fitRack(Build& b,const Life* home)
{
    auto r=rack(b);
    const int inward=r.unitAnchor().v<0.?1:-1;
    for(int step=1;step<=acrack::slots;++step) for(int sign:{inward,-inward})
    {
        const int offset=step*sign*acrack::pitch;
        if(b.sharedOffset && b.sharedOffset!=offset) continue;
        r.acStoreOffset=offset;
        const auto at=r.acStoreAnchor();
        if(!r.acStorePositionOK() || !r.sceneOK() || !r.acStoreLead(r.outletAnchor()).allowed()) continue;
        bool occupied=false;
        for(int i=1;i<b.stationCount();++i)
            if(std::abs(b.stationOffset(i)-offset)<49.+streamACClearance(r.acStore)) occupied=true;
        if(occupied || (home && Build::indoor(at.face) && !apartment::deviceFits(home->apps,home->items(),-1,
            at.face,at.u-b.house().front,at.v,30.,streamACClearance(r.acStore)))) continue;
        b.sharedOffset=offset;
        return true;
    }
    return false;
}

}
namespace retrofit
{
// The original invoice remains the source of the trade-in value after a
// price change. A meter, cable, or paired AC inverter is never traded in.
inline int deviceCents(const Order& bill)
{
    for(int i=0;i<bill.size;++i)
        if(bill.rows[i].kind==Supply::Device && bill.rows[i].amount>=1)
            return bill.rows[i].cents;
    return 0;
}

inline bool balanced(const Game& g)
{
    return g.upgrade.ready && g.receipt.start>=0 && g.receipt.start<=daily::maxFunds &&
           g.balanceCents==g.receipt.remaining()-g.upgrade.spentCents &&
           g.balanceCents>=0;
}

inline bool portsIntact(const Build& b)
{
    if(b.unit<0 || b.unit>=deviceCount || !b.systemOK() ||
       b.count<b.pvStations() || b.count>b.inputs() || b.park()) return false;
    // Reject orphaned heads and packs, including a third Ultra or a head
    // belonging to a different hub family.
    const int stations=b.stationCount();
    if(stations==1 && b.dock!=-1) return false;
    for(int s=0;s<3;++s)
    {
        const int unit=b.stationUnit(s), pack=b.stationPack(s), n=b.stationPacks(s);
        if(s>=stations && unit!=-1) return false;
        if(n<0 || n>b.stationPackCapacity(s,pack) || (!n && pack!=-1)) return false;
    }
    bool taken[energy::maxPanels]{};
    for(int i=0;i<b.count;++i)
    {
        const auto& line=b.lines[i];
        if(line.port<0 || line.port>=(b.grouped()?b.count:b.inputs()) || taken[line.port] ||
           line.bends<0 || line.bends>3) return false;
        taken[line.port]=true;
    }
    return true;
}

inline int panelCapacity(const Build& b)
{
    // At four modules the existing leads still occupy four independent
    // sockets. Additional modules use the game's parallel groups.
    if(b.count<=4 && !b.directStations)
    {
        if(b.unit==2 || b.sunEnergyXT()) return 8;
        if(b.unit==4 || b.unit==16) return 12;
    }
    return b.inputs();
}

// Changing count ordinarily recentres the planner's preset slots. Compensate
// for that shift so installed modules, even a custom last row, stay put.
inline void appendSlot(Build& b,int port)
{
    if(b.map0()) b.commissionedMap0=b.map0Index();
    const int n=b.count;
    double rows[energy::maxPanels], sides[energy::maxPanels];
    for(int i=0;i<n;++i) { rows[i]=b.rowX(i); sides[i]=b.across(i); }
    if(n==4 && !b.stringInverter() && !b.large()) b.originalSmallLot=true;
    ++b.count;
    for(int i=0;i<n;++i)
    {
        if(b.pose[i].site!=Site::Park) continue;
        b.pose[i].up+=(rows[i]-b.rowX(i))/std::cos(b.pitch()*rad);
        b.pose[i].across+=sides[i]-b.across(i);
    }
    b.pose[n]={};
    b.lines[n]={};
    b.lines[n].port=port;
}

inline int hookBatch(const Upgrade& u,int panel,int count)
{
    for(const auto& order:u.history)
        if(order.addPanel() && !order.movesPanel() && order.panels>panel)return order.panels;
    return count;
}

inline bool panelPreview(Build& next,const UpgradeOffer& q)
{
    if(!q.addPanel() || q.panel!=next.panel || q.panels!=next.count ||
       q.quantity<1 || q.quantity>maxPanelBatch || next.count<1 ||
       !next.supportsPanelSite(q.site) || next.count+q.quantity>panelCapacity(next) ||
       next.panelCountOn(q.site)+q.quantity>Build::sitePanelLimit(q.site)) return false;
    for(int i=0;i<q.quantity;++i) appendSlot(next,q.panelLinePort(i));
    for(int i=0;i<q.quantity;++i)
    {
        const auto& slot=q.panelSlots[i];
        next.pose[q.panels+i]={slot.up,slot.across,slot.yaw,q.site==next.site?Site::Park:q.site};
    }
    return true;
}

// The original harness is retained. Only changed runs in the final layout
// need new wire. Group strings before picking rolls for the entire order.
// The material export needs the exact paid cuts. A price alone does not
// identify a reel combination or distinguish new leads from reused ones.
struct PanelWiring
{
    CablePlan cable;
    int pairs=0;
};
inline int panelWiring(const Build& before,const Build& next,double& measured,PanelWiring* purchase=nullptr)
{
    if(purchase) *purchase={};
    measured=0.;
    double cuts[maxDCRuns]{};
    int paidRuns=0;
    if(next.groupedPV())
    {
        // A pre-existing direct cable becomes this input's downlead.
        // Never bill it a second time. Recalculate both the old legs
        // and the new ones, since the centre of the group can move.
        auto extra=[&](int c,double needed,double installed)
        {
            const double cm=needed-installed;
            if(cm<=.001) return;
            cuts[c]+=cm;
            measured+=cm;
            ++paidRuns;
        };
        auto leg=[](const Wire& w) { return std::max(0.,w.cm-Build::suppliedBranchCm); };
        for(int i=0;i<next.count;++i)
        {
            const int slot=next.lines[i].port,c=slot%4;
            const bool split=next.branchCount(c)>1,hadSplit=before.branchCount(c)>1;
            if(split)
            {
                const auto branch=next.route(i);
                if(!branch.valid || !std::isfinite(branch.cm) || branch.cm<=0.) return -1;
                extra(c,leg(branch),i<before.count && hadSplit?leg(before.route(i)):0.);
            }
            if(slot>=4) continue;
            const auto main=split?next.trunk(c):next.route(i);
            if(!main.valid || !std::isfinite(main.cm) || main.cm<=0.) return -1;
            extra(c,main.cm,i<before.count?(hadSplit?before.trunk(c):before.route(i)).cm:0.);
        }
        if(!paidRuns) return 0;
    }
    else
    for(int i=0;i<next.count;++i)
    {
        if(i<before.count && (!before.stringInverter() || (before.wireFinish(i)-next.wireFinish(i)).size()<.001)) continue;
        const auto wire=next.route(i);
        if(!wire.valid || !std::isfinite(wire.cm) || wire.cm<=0.) return -1;
        measured+=wire.cm;
        cuts[next.stringInverter()?routing::channel(next,next.lines[i].port):i-before.count]+=wire.cm;
    }
    int runs=0;
    for(double cm:cuts) if(cm>0.) cuts[runs++]=cm;
    const auto plan=cablePlan(cuts,runs);
    const int pairs=2*(next.groupedPV()?paidRuns:next.count-before.count);
    if(purchase && plan.cents>=0) *purchase={plan,pairs};
    return plan.cents<0?-1:plan.cents+mc4Pair*pairs;
}

inline bool planFits(const Build& prior,const Build& next)
{
    if(!portsIntact(next) || !next.layoutOK() || (next.tigoMask && !tigoLayoutOK(next)) ||
       (next.stringInverter() && next.count*next.watts()>next.pvLimitW())) return false;
    for(int s=1;s<prior.stationCount();++s)
    {
        const double offset=prior.stationOffset(s);
        if(!next.stationFits(offset) || next.stationOffset(s)!=offset) return false;
    }
    const double cm=next.wireLength();
    return std::isfinite(cm) && cm>0.;
}

inline void locate(Build& b,int i,Site site,double u,double v,int yaw)
{
    b.pose[i]={};
    if(site!=b.site) b.pose[i]={u,v,yaw,site};
    else
    {
        const auto origin=b.panelAnchor(i);
        const double along=b.balcony()?0.:(u-origin.u)/std::cos(b.pitch()*rad);
        b.pose[i]={along,v-origin.v,yaw};
    }
}

// Try a deterministic starting layout. The player can reposition any new
// panel on the chosen surface before accepting the measured bill.
inline bool placePanel(Build& next,Site site)
{
    if(!next.supportsPanelSite(site) || next.count>=panelCapacity(next) ||
       next.panelCountOn(site)>=Build::sitePanelLimit(site) ||
       (next.stringInverter() && (next.count+1)*next.watts()>next.pvLimitW())) return false;
    const auto b=next;
    const int n=b.count;
    int slot=n;
    if(!b.grouped() && b.count<b.inputs())
    {
        bool used[maxDCRuns]{};
        for(int i=0;i<n;++i) used[b.lines[i].port]=true;
        slot=0;
        while(slot<b.inputs() && used[slot]) ++slot;
        if(slot==b.inputs()) return false;
    }
    appendSlot(next,slot);
    const auto base=next.panelAnchor(n);
    if(site!=b.site) next.pose[n].site=site;
    const bool vertical=next.panelVertical(n);
    const double spacing=next.panelWidth(n)+next.panelGap(n);
    const auto bounds=next.panelBounds(site);
    auto fit=[&](double u,double v,int yaw)
    {
        locate(next,n,site,u,v,yaw);
        if(!next.panelPositionOK(n)) return false;
        for(int i=0;i<n;++i)
            if(site==b.panelSite(i) && !vertical && !next.separated(i,n,0.)) return false;
        return planFits(b,next);
    };
    // Prefer a free slot alongside an existing rail. Otherwise try a new
    // row on the same roof or ground, with the original azimuth and pitch.
    for(int i=n-1;i>=0;--i) if(b.panelSite(i)==site) for(double sign:{1.,-1.})
    {
        const auto c=b.center(i)+b.sideAxis(i)*(sign*spacing);
        if(fit(vertical?c.z:c.x,c.y,b.angle(i))) return true;
    }
    if(site==b.site && fit(base.u,base.v,0)) return true;
    if(!vertical)
    {
        const double step=2.*next.panelHalfRun(n)+next.panelRowGap(n);
        for(int i=n-1;i>=0;--i) if(b.panelSite(i)==site) for(double sign:{1.,-1.})
        {
            const auto c=b.center(i)+b.run(i)*(sign*step);
            if(fit(c.x,c.y,b.angle(i))) return true;
        }
        if(site!=b.site)
        {
            for(double fraction:{.35,.65,.5,.2,.8})
                for(double y:{.5,-.5,1.5,-1.5,0.})
                    if(fit(bounds.lo+fraction*(bounds.hi-bounds.lo),y*spacing,0)) return true;
        }
    }
    else if(site==Site::Wall && site!=b.site)
    {
        for(double u=bounds.lo;u<=bounds.hi;u+=10.)
            for(double v=0.;v<bounds.side;v+=25.)
                if(fit(u,v,0) || (v>0. && fit(u,-v,0))) return true;
    }
    return false;
}

// A tile row shares clamps and rails. Count only new hardware after using
// the existing pieces. The R059 kit price already covers these components.
struct RoofParts
{
    int rails=0, mid=0, end=0, joins=0;
    explicit RoofParts(const Build& b)
    {
        Rig rig;
        rig.plan(b);
        for(const auto& part:rig.pieces)
        {
            rails+=int(part.type==Part::Rail);
            joins+=int(part.type==Part::Join);
        }
        for(int i=0;i<b.count;++i)
            for(int j=0;j<b.clampCount(i);++j)
            {
                const auto kind=b.fixed(i,j,Step::Clamp).type;
                mid+=int(kind==Hardware::MidClamp);
                end+=int(kind==Hardware::EndClamp);
            }
    }
};

inline UpgradeOffer panelBatch(const Build& b,const Build& next)
{
    UpgradeOffer q;
    q.quantity=next.count-b.count;
    if(q.quantity<1 || q.quantity>maxPanelBatch) return {};
    q.panel=b.panel;
    q.panels=b.count;
    q.watts=b.watts();
    q.from=b.unit;
    q.site=next.panelSite(b.count);
    q.spareInputs=panelCapacity(next)-next.count;
    if(next.stringInverter())
    {
        q.spareWp=int(next.pvLimitW())-next.count*q.watts;
        q.spareInputs=std::min(q.spareInputs,q.spareWp/q.watts);
    }
    else if(!next.multiPV() && (next.unit==2 || next.unit==4 || next.unit==16 || next.sunEnergyXT()))
        q.spareWp=std::max(0,int(next.pvLimitW())-next.count*q.watts);
    else q.spareWp=q.spareInputs*q.watts;
    for(int j=0;j<q.quantity;++j)
    {
        const int i=b.count+j;
        const auto& p=next.pose[i];
        const int line=next.lines[i].port;
        q.panelSlots[j]={p.up,p.across,p.yaw,line,next.stationFor(i),
                         next.stringInverter()?routing::channel(next,line):next.inputFor(i)};
    }
    q.station=q.panelStation(0);
    q.unit=next.stationUnit(q.station);
    q.port=q.panelPort(0);
    q.linePort=q.panelLinePort(0);
    q.beforeWh=q.afterWh=int(b.storage());
    q.kits=q.quantity;
    const bool ballast=q.site==Site::Garden || q.site==Site::Flat;
    q.stones=ballast?4*q.kits:0;
    q.straps=q.site==Site::Fence?12*q.kits:0;
    if(q.site==Site::Tile)
    {
        const RoofParts old(b), after(next);
        q.rails=std::max(0,after.rails-old.rails);
        q.midClamps=std::max(0,after.mid-old.mid);
        q.endClamps=std::max(0,after.end-old.end);
        // The end clamp may be reused, but the original anchors stay
        // seated under their pans. Count the new rail supports directly.
        for(int i=b.count;i<next.count;++i)q.roofHooks+=next.joints(i,Step::Bolts);
        q.railJoins=std::max(0,after.joins-old.joins);
    }
    q.panelCents=modulePrices[b.panel]*q.quantity;
    q.mountingCents=mountingPrices[int(q.site)]*q.kits+q.straps*strapCents+q.stones*stoneCents;
    PanelWiring purchase;
    q.cableCents=panelWiring(b,next,q.cableCm,&purchase);
    if(q.cableCents<0 || (!q.cableCents && !next.groupedPV())) return {};
    // Reuse complete pairs, including a 2-way pair freed on another input.
    // A three-panel input uses one 3-way pair, never two cascaded splitters.
    // Earlier saves are treated as already fitted. Never rebill old work.
    q.y2=std::max(0,next.branchPairs(2)-b.branchPairs(2));
    q.y3=std::max(0,next.branchPairs(3)-b.branchPairs(3));
    q.yCents=q.y2*yPairCents(2)+q.y3*yPairCents(3);
    q.cableCents+=q.yCents;
    q.grams=delivery::modulesGrams(q.panel,q.quantity,q.site)+purchase.cable.schedule.grams();
    q.priceCents=q.dueCents=q.panelCents+q.mountingCents+q.cableCents;
    q.priceDelivery();
    return q;
}

inline std::vector<UpgradeOffer> panelOptions(const Build& b,int limit=maxPanelBatch,Site site=Site::Park)
{
    if(!portsIntact(b) || b.panel<0 || b.panel>=panelCount || b.site<Site::Fence || b.site>=Site::Park ||
       !b.layoutOK() || limit<1 || limit>maxPanelBatch) return {};
    if(site==Site::Park) site=b.site;
    auto next=b;
    std::vector<UpgradeOffer> options;
    for(int i=0;i<limit && placePanel(next,site);++i)
    {
        routing::pairNewSlots(next,b.count);
        const auto q=panelBatch(b,next);
        if(!q.valid()) break;
        options.push_back(q);
    }
    return options;
}

inline UpgradeOffer panelQuote(const Build& b,int quantity=1)
{
    const auto options=panelOptions(b,quantity);
    return quantity>0 && int(options.size())==quantity?options.back():UpgradeOffer{};
}
inline bool canPlan(const Game& g)
{
    return g.upgrade.phase==UpgradePhase::Idle && g.finished() && !g.editing && !g.environment.active &&
           g.stage==Stage::Work && balanced(g);
}
inline bool verifyPanel(const Build& b,const UpgradeOffer& q)
{
    auto next=b;
    return q.valid() && panelPreview(next,q) && planFits(b,next) && q==panelBatch(b,next);
}
inline bool revisePanel(Game& g,int j,double u,double v,int turn)
{
    if(!canPlan(g) || !std::isfinite(u) || !std::isfinite(v)) return false;
    const auto q=g.panelOffer(g.panelQuantity());
    auto next=g.cfg;
    if(!q.panelIndex(j) || !panelPreview(next,q)) return false;
    const int i=q.panels+j;
    if(turn && !next.panelBallast(i)) return false;
    if(q.site==Site::Balcony && std::abs(u-next.panelAnchor(i).u)>.001) return false;
    const int yaw=(next.angle(i)+360+(turn%24)*15)%360;
    locate(next,i,q.site,u,v,yaw);
    routing::pairNewSlots(next,g.cfg.count);
    if(!planFits(g.cfg,next)) return false;
    const auto candidate=panelBatch(g.cfg,next);
    if(!candidate.valid()) return false;
    g.upgrade.panelOptions[q.quantity-1]=candidate;
    g.upgrade.confirmedPanel={};
    return true;
}

// An owned 15 m cable follows one physical socket. Legacy cuts, the
// inverter and the independent AC rack cannot lend each other a lead.
inline bool owns15(const Game& game,bool rack=false)
{
    for(int i=0;i<game.receipt.size;++i)
    {
        const auto& row=game.receipt.rows[i];
        if(row.kind==(rack?Supply::BatteryAC:Supply::AC) && row.number==15 && row.amount==1 &&
           row.cents==aclead::item10108) return true;
    }
    for(const auto& item:game.upgrade.history)
        if(item.bought15() && (item.acStore>=0)==rack) return true;
    return false;
}
inline void priceLead(UpgradeOffer& q,const aclead::Result& lead)
{
    // The total may already contain the single-pack or old location price.
    const int difference=lead.cents-q.cableCents;
    q.priceCents+=difference;
    q.dueCents+=difference;
    q.cableCents=lead.cents;
    q.priceDelivery();
    if(q.relocated || q.maxExpansion())
    {
        q.acHalfMetres=lead.cents?30:0;
        q.acCents=lead.cents;
    }
}
inline UpgradeOffer rackLead(const Build& b,UpgradeOffer q,const Game* game)
{
    Build next=b;
    next.acStore=q.acStore;
    next.acStoreOffset=q.acStoreOffset;
    next.packs=(q.extendAC() || q.streamACUpgrade()?b.packs:0)+q.newPacks();
    next.pack=q.newPacks()?q.newPack():next.packs?b.pack:-1;
    const auto lead=next.acStoreLead(next.outletAnchor(),game && owns15(*game,true));
    // Keep an unavailable slot visible in the selector. acSpace rejects it.
    priceLead(q,lead);
    return q;
}

// On AE111, moving the head changes both the length to the outlet and
// the last vertical leg of each string. Re-quote from the installed cuts
// for every quantity. A short cut is replaced whole, never spliced.
inline UpgradeOffer maxLeads(const Build& b,UpgradeOffer q,const Game* game)
{
    if(q.addAC() || q.extendAC()) return rackLead(b,q,game);
    if(!q.expansion() || q.station!=0 || b.paired()) return q;
    if(q.quantity<1 || b.packs+q.quantity>b.stationPackLimit(0,q.pack)) return {};
    auto next=b;
    next.pack=q.pack;
    next.packs+=q.quantity;
    const auto plugLead=next.acLead(next.outletAnchor(),game && owns15(*game));
    if(!plugLead.allowed()) return {};
    priceLead(q,plugLead);
    if(!q.maxExpansion()) return q.valid()?q:UpgradeOffer{};
    if(!b.solarbankMax()) return {};
    // The single-pack preview may already contain replacement reels.
    // Rebuild their weight with this quantity's new cuts only.
    q.grams=q.quantity*storagePacks[q.pack].grams;
    const bool changedStrings=game && std::any_of(game->upgrade.history.begin(),game->upgrade.history.end(),
        [](const UpgradeOffer& order){ return order.addPanel(); });
    q.newRuns=0;
    q.cableCm=0.;
    double needed[maxbank::mppts]{},cuts[maxbank::mppts]{};
    for(int i=0;i<next.count;++i)
    {
        const int run=routing::channel(next,next.lines[i].port);
        if(run<0 || run>=next.strings()) return {};
        const auto lead=next.route(i);
        if(!lead.valid || !std::isfinite(lead.cm) || !(lead.cm>0.)) return {};
        needed[run]+=lead.cm;
    }
    for(int run=0;run<next.strings();++run)
    {
        // Only the riser grows. Retain surplus from the original cut
        // until a panel order changes the actual string assignments.
        double paid=needed[run]-q.quantity*maxbank::pitch;
        if(game && !changedStrings && run<game->receipt.schedule.runs)
        {
            const double original=game->receipt.schedule.cutCm[run];
            paid=b.packs?std::max(paid,original):original;
        }
        if(needed[run]<=paid+1.e-7) continue;
        cuts[q.newRuns++]=needed[run];
        q.cableCm+=needed[run];
    }
    if(q.newRuns)
    {
        const auto plan=cablePlan(cuts,q.newRuns);
        if(plan.cents<0) return {};
        q.cableCents+=plan.cents+2*mc4Pair*q.newRuns;
        q.grams+=plan.schedule.grams();
    }
    q.priceCents+=q.cableCents-q.acCents;
    q.dueCents+=q.cableCents-q.acCents;
    q.priceDelivery();
    return q.valid()?q:UpgradeOffer{};
}

inline bool replaceHead(const Build& b)
{
    return !b.hasACStore() && b.stationCount()==1 && storageHead(b.unit);
}
inline void installHead(Build& b,const UpgradeOffer& q)
{
    b.unit=q.unit;
    b.chooseMeter(q.meterId);
    // Old accessories leave with the old head, even on a downgrade.
    b.pack=q.extraPacks?q.extraPack:-1;
    b.packs=q.extraPacks;
}
inline UpgradeOffer describe(const Game& g,int unit,int pack,int dock=-1,int station=0)
{
    const auto& b=g.cfg;
    if((b.hasACStore() && (station!=0 || dock!=-1 || !acStackLimit(b.acStore,pack))) ||
       !portsIntact(b) || dock < -1) return {};
    UpgradeOffer q;
    q.from=b.unit;
    q.unit=unit;
    q.pack=pack;
    q.dock=dock;
    q.station=q.pair()?b.stationCount():station;
    q.panels=b.count;
    q.beforeWh=int(b.storage());
    if(!q.expansion())
    {
        if(pack!=-1) return {};
        const bool dockedMax=q.pair() && maxDockPair(b.unit,unit);
        // SKU 10121 (AE111 solo), listed unit mass, delivered on a pallet.
        // https://miniminipower.com/products/anker-solix-solarbank-max-ae111-solo-ohne-smart-meter
        if(dockedMax) q.grams=76500;
        for(const auto& item:swaps) if(item.unit==unit) q.grams=item.grams;
        if(!q.grams) return {};
        q.priceCents=devicePrices[unit];
        if(q.pair())
        {
            if((b.meterId!=meterchoice::Id::Legacy && !meterchoice::allowed(b.unit,dock,b.meterId)) ||
               (b.multiPV() && unit!=b.unit) || b.maxDocked() || (dockedMax?b.paired():b.count<=q.station) ||
               q.station>=stationLimit(dock) ||
               connectionFor(b.unit,unit)!=dock || (b.paired() && b.dock!=dock)) return {};
            auto placement=b;
            placement.dock=dock;
            if(dockedMax)
            {
                placement.peer=unit;
                if(!placement.layoutOK() || !portsIntact(placement) ||
                   (placement.sharedStore>=0 && !auxiliary::fitRack(placement,nullptr))) return {};
            }
            if(!placement.stationFits(placement.stationOffset(q.station))) return {};
            if(!b.paired())
            {
                q.dockCents=interconnects[dock].cents;
                q.dockGrams=interconnects[dock].grams;
            }
            q.priceCents+=q.dockCents;
            q.afterWh=q.beforeWh+batteryWh[unit];
        }
        else
        {
            if(station!=0 || b.unit==unit) return {};
            if(Sun500::supports(unit) && (b.count<4 || b.count>8)) return {};
            if(replaceableHMS(b.unit))
            {
                if(b.packs || g.receipt.unit!=b.unit) return {};
                q.creditCents=deviceCents(g.receipt)/2;
            }
            else
            {
                if(!replaceHead(b)) return {};
                q.meterId=meterchoice::next(unit,-1);
                auto trial=b;
                installHead(trial,q);
                if(!portsIntact(trial) || !tigoLayoutOK(trial)) return {};
            }
            q.afterWh=batteryWh[unit];
            if(g.upgrade.meterProfile==unit) q.meterId=g.upgrade.selectedMeter;
            q.priceCents+=meterprice::exchange(q).extra;
            q.grams+=500; // One new meter, as in an initial installation.
        }
    }
    else
    {
        // A dual-HMS receipt uses its kit ID, distinct from either head.
        if(q.pair() || station<0 || station>=b.stationCount() ||
           unit!=(b.hasACStore()?b.unit:b.stationUnit(station))) return {};
        q.maxPacks=b.stationPackLimit(station,pack);
        if(b.hasACStore())
        {
            q.acStore=b.acStore;
            q.acStoreOffset=b.acStoreOffset;
        }
        const int installed=b.stationPacks(station);
        if(installed>=q.maxPacks || (installed && pack!=b.stationPack(station))) return {};
        const auto& item=storagePacks[pack];
        q.priceCents=item.cents;
        q.grams=item.grams;
        q.afterWh=q.beforeWh+item.wh;
    }
    q.dueCents=q.priceCents-q.creditCents;
    q.priceDelivery();
    return q.valid()?maxLeads(b,q,&g):UpgradeOffer{};
}

// The storage device sits on its own AC branch. Keeping the original PV
// equipment ID preserves both the DC graph and the original invoice.
inline bool acceptsAC(const Game& g)
{
    const auto& b=g.cfg;
    return b.sharedStore<0 && acceptsACStore(b.unit) && !b.hasACStore() && !b.storage() &&
           g.receipt.unit==b.unit && portsIntact(b);
}
inline bool replaceAC(const Build& b)
{
    return b.hasACStore() && b.sharedStore<0 && !b.nep() && acceptsACStore(b.unit);
}
inline int acLocation(const Build& b,int model=0)
{
    const int inward=b.unitAnchor().v<0.?1:-1;
    auto preview=b;
    preview.acStore=b.nep()?solarbankMaxAC:model;
    if(streamACHeads(model)>1 && streamACHeads(b.acStore))
    {
        if(preview.acStorePositionOK() && preview.sceneOK()) return b.acStoreOffset;
    }
    else { preview.pack=-1; preview.packs=0; }
    int fallback=0;
    for(int distance=1;distance<=acrack::slots;++distance) for(int direction:{inward,-inward})
    {
        preview.acStoreOffset=direction*distance*acrack::pitch;
        if(!preview.acStorePositionOK() || !preview.sceneOK()) continue;
        if(preview.acStoreLead(preview.outletAnchor()).allowed()) return preview.acStoreOffset;
        if(!fallback) fallback=preview.acStoreOffset;
    }
    return fallback; // Preserve a physical draft to explain an overlong lead.
}
inline UpgradeOffer acQuote(const Game& g,int id)
{
    if(id<0 || id>=acStoreCount || id==g.cfg.acStore || !acceptsACStore(g.cfg.unit,id) ||
       !(replaceAC(g.cfg) || acceptsAC(g))) return {};
    const auto& product=acStores[id];
    UpgradeOffer q;
    q.from=q.unit=g.cfg.unit;
    q.panels=g.cfg.count;
    q.acStore=id;
    q.beforeWh=int(g.cfg.storage());
    const int heads=streamACHeads(id),existing=streamACHeads(g.cfg.acStore);
    if(heads && existing>=heads) return {}; // No implicit disposal of a STREAM stack.
    if(heads>1) q.quantity=heads-existing;
    if(q.streamACUpgrade()) q.meterId=meterchoice::Id::Legacy; // keep the commissioned meter
    else if(g.upgrade.meterProfile==q.meterProfile()) q.meterId=g.upgrade.selectedMeter;
    else if(q.beforeWh) q.meterId=meterchoice::next(q.meterProfile(),-1);
    else if(id==solarbankMaxAC) q.meterId=meterchoice::Id::Solix2;
    q.acStoreOffset=id==solarbankMaxAC?g.upgrade.maxACOffset:id==1 || id==2?
        g.upgrade.zendureOffset[id-1]:id==4 || id==5?g.upgrade.mixOffset[id-4]:g.upgrade.acStoreOffset;
    if(heads>1)
    {
        q.acStoreOffset=g.upgrade.gatewayOffset[heads-2];
        const int hub=q.streamACGateway()?1:0;
        q.priceCents=q.dueCents=q.quantity*acStores[0].cents+hub*interconnects[1].cents+
            (q.commissionsMeter()?meterprice::exchange(q).extra:0);
        q.grams=q.quantity*acStores[0].grams+hub*interconnects[1].grams;
        q.afterWh=(q.streamACUpgrade()?q.beforeWh:0)+q.quantity*acStores[0].wh;
    }
    else
    {
        q.priceCents=q.dueCents=product.cents+meterprice::exchange(q).extra;
        q.afterWh=product.wh;
        q.grams=product.grams;
    }
    q.priceDelivery();
    return rackLead(g.cfg,q,&g);
}
inline bool acSpace(const Build& b,const UpgradeOffer& q,const Life* household)
{
    if((!q.addAC() && !q.extendAC()) || !q.acStoreOffset) return false;
    // The quote can outlive a change in furniture, obstacles or wiring.
    // Recheck the quoted slot instead of silently buying a different one.
    auto preview=b;
    preview.acStore=q.acStore;
    preview.acStoreOffset=q.acStoreOffset;
    if(q.streamACUpgrade() && streamACHeads(b.acStore)!=q.streamACPrevious()) return false;
    if(q.addAC() && !q.streamACUpgrade()) { preview.packs=0; preview.pack=-1; }
    if(q.newPacks()) { preview.pack=q.newPack(); preview.packs+=q.newPacks(); }
    if(!preview.acStorePositionOK() || !preview.sceneOK() || !preview.acStoreLead(preview.outletAnchor()).allowed()) return false;
    const auto at=b.unitAnchor();
    return !household || !household->active || !Build::indoor(at.face) ||
        apartment::deviceFits(household->apps,household->items(),-1,
            at.face,at.u-b.house().front,at.v+q.acStoreOffset,30.,streamACClearance(q.acStore));
}

// One order targets exactly one tower. Rebuild the entire quote from the
// installed system every time so changing quantities never compounds costs.
inline int packLimit(const Build& b,const UpgradeOffer& base,int pack)
{
    if(!base.valid() || base.addPanel() || pack<0 || pack>=storagePackCount) return 0;
    if(base.pair() && maxDockPair(base.from,base.unit)) return 0;
    if(base.addAC()) return std::max(0,acStackLimit(base.acStore,pack)-(base.streamACUpgrade()?b.packs:0));
    if(base.expansion())
        return base.pack==pack?std::max(0,b.stationPackLimit(base.station,pack)-b.stationPacks(base.station)):0;
    return stackLimit(base.unit,pack);
}

constexpr const LabModel& legacyACVariant(int extraPacks)
{
    constexpr int sets[]={labIndex("sf2400ac"),labIndex("sf2400ac2"),labIndex("sf2400ac3"),labIndex("sf2400ac4")};
    return labModels[sets[extraPacks>=1 && extraPacks<=3?extraPacks:0]];
}

inline UpgradeOffer bundle(const Build& b,UpgradeOffer base,int pack,int count,const Game* game=nullptr)
{
    if(!base.valid() || base.addPanel()) return {};
    if(!base.expansion() && pack==-1 && !count) return base;
    const int limit=packLimit(b,base,pack);
    if(limit<=0 || count>limit || count<int(base.expansion())) return {};
    // Returning to zero on the AC tab must restore the bare appliance,
    // without a BP7000 identifier on the invoice or in the archive.
    if(base.addAC() && !count) return base;
    const auto& item=storagePacks[pack];
    const int added=count-int(base.expansion());
    if(base.expansion()) base.quantity=count;
    else
    {
        base.extraPack=pack;
        base.extraPacks=count;
        base.extraCents=count*item.cents;
    }
    base.afterWh+=added*item.wh;
    const int set=!base.expansion() && base.unit==23 && pack==7?delivery::zendureSet(count):0;
    // The original 2400 AC already includes one AB3000X. The other
    // three complete sets have their own variants, prices and weights.
    int delta=set?set-devicePrices[23]:added*item.cents;
    if(base.legacyACSet())
    {
        const auto& sku=legacyACVariant(count);
        delta=base.extraCents=sku.cents-acStores[1].cents;
        base.grams=sku.grams;
    }
    else base.grams+=added*item.grams;
    base.priceCents+=delta;
    base.dueCents+=delta;
    base.priceDelivery();
    return base.valid()?maxLeads(b,base,game):UpgradeOffer{};
}

inline UpgradeOffer rebuild(const Game& g,const UpgradeOffer& q)
{
    if(q.addAC()) return bundle(g.cfg,acQuote(g,q.acStore),q.newPack(),q.newPacks(),&g);
    return bundle(g.cfg,describe(g,q.unit,q.pack,q.dock,q.station),q.newPack(),q.newPacks(),&g);
}

// An exchange keeps the roof, outlet, PV ports and outdoor waypoints.
// An indoor waypoint follows a change of floor; it disappears when the
// target moves outside. Always derive the route from the installed array,
// not the previous draft, so a round trip through floors is reversible.
inline void moveMount(Build& b,Anchor at)
{
    b.mount=at;
    for(int i=0;i<b.count;++i)
    {
        auto& line=b.lines[i];
        int kept=0;
        for(int j=0;j<line.bends;++j)
        {
            auto point=line.via[j];
            if(Build::indoor(point.face))
            {
                if(!Build::indoor(at.face)) continue;
                point.face=at.face;
            }
            line.via[kept++]=point;
        }
        while(line.bends>kept) line.via[--line.bends]={};
    }
}

inline bool occupied(const Build& next,const Life* household,int station=0)
{
    const auto at=next.unitAnchor();
    return household && household->active && Build::indoor(at.face) &&
        !apartment::deviceFits(household->apps,household->items(),-1,
            at.face,at.u-next.house().front,at.v+next.stationOffset(station),30.,49.);
}

inline bool replacementSurface(const Build& b,Face floor)
{
    if(floor==Face::Terrace && !b.balcony()) return false;
    return floor>=Face::Ground && floor<Face::Auto && b.has(floor) &&
        (b.style()!=4 || floor==Face::Terrace || floor==Face::OG || floor==Face::Facade);
}
inline Bounds replacementBounds(const Build& b,Face floor)
{
    auto bounds=b.limits(floor);
    if(b.style()==4 && floor==Face::Facade)
        bounds={b.platform(),std::min(b.platform()+270.,bounds.hi),std::min(b.design.half(),bounds.side)};
    return bounds;
}
inline bool legalSwapPoint(const Build& b,Anchor at)
{
    if(!replacementSurface(b,at.face) || !std::isfinite(at.u) || !std::isfinite(at.v)) return false;
    const auto bounds=replacementBounds(b,at.face);
    return b.style()==4 && at.face==Face::Facade?bounds.inside(at,40.,49.):bounds.inside(at);
}

inline bool swapPreview(Build& next,const UpgradeOffer& q)
{
    if(!q.includesMeter() || q.unit<0 || q.unit>=deviceCount || next.unit!=q.from) return false;
    if(q.relocated)
    {
        if(next.sharedStore>=0) return false;
        const Anchor point{q.targetFace,q.targetU,q.targetV};
        if(!legalSwapPoint(next,point) || !portsIntact(next)) return false;
        moveMount(next,point);
    }
    installHead(next,q);
    return true;
}

// Recheck the new socket even when the installed base does not move.
// At a new location reuse each sufficiently long factory-cut pair. Buy
// unbroken replacements only for short runs, with two pairs of connectors.
inline UpgradeOffer exchange(const Game& g,const UpgradeOffer& base,Anchor at,Build& next,const Life* household)
{
    const auto& b=g.cfg;
    if(!base.includesMeter() || !base.valid() || at.face<Face::Ground || at.face>=Face::Auto ||
        !std::isfinite(at.u) || !std::isfinite(at.v) || !b.has(at.face)) return {};
    next=b;
    installHead(next,base);
    const auto old=b.unitAnchor();
    auto q=base;
    q.relocated=at.face!=old.face || at.u!=old.u || at.v!=old.v;
    // A shared AC rack has a fixed offset from the original mount. A
    // change of controller must leave its anchor and cable unchanged.
    if(b.sharedStore>=0 && (q.relocated || !auxiliary::fitRack(next,household))) return {};
    if(q.relocated)
    {
        if(!legalSwapPoint(b,at)) return {};
        moveMount(next,at);
    }
    if(!portsIntact(next) || !next.layoutOK() || occupied(next,household)) return {};
    const auto lead=next.acLead(next.outletAnchor(),owns15(g));
    if(!lead.allowed()) return {};
    priceLead(q,lead);
    if(!q.relocated) return next.wireLength()>0.?q:UpgradeOffer{};
    q.targetFace=at.face;
    q.targetU=at.u;
    q.targetV=at.v;
    const auto& schedule=g.receipt.schedule;
    double cuts[maxDCRuns]{};
    if(next.count>maxDCRuns) return {};
    for(int i=0;i<next.count;++i)
    {
        const auto run=next.route(i);
        if(!run.valid || !(run.cm>0.) || !std::isfinite(run.cm)) return {};
        q.cableCm+=run.cm;
        // A retrofitted panel is not listed on the original invoice.
        const double existing=i<schedule.runs?schedule.cutCm[i]:b.route(i).cm;
        if(run.cm>existing+1.e-7) cuts[q.newRuns++]=run.cm;
    }
    q.cableCents=q.acCents;
    if(q.newRuns)
    {
        const auto plan=cablePlan(cuts,q.newRuns);
        if(plan.cents<0) return {};
        q.cableCents+=plan.cents+2*mc4Pair*q.newRuns;
        q.grams+=plan.schedule.grams();
    }
    q.priceCents+=q.cableCents-q.acCents;
    q.dueCents+=q.cableCents-q.acCents;
    q.priceDelivery();
    return q;
}

inline bool verifyExchange(const Game& g,const UpgradeOffer& q,const Life* household)
{
    if(!q.includesMeter() || !q.valid()) return false;
    const auto base=rebuild(g,q);
    const auto point=q.relocated?Anchor{q.targetFace,q.targetU,q.targetV}:g.cfg.unitAnchor();
    Build candidate;
    return q==exchange(g,base,point,candidate,household);
}

// Do the same geometry and routing test before billing and before the
// closing test. An order cannot strand the player with an unusable layout.
inline bool prepare(Build& next,const UpgradeOffer& q,const Life* household=nullptr)
{
    if(!q.valid()) return false;
    if(q.addAC() || q.extendAC())
    {
        if(next.unit!=q.from || next.count!=q.panels || next.storage()!=q.beforeWh ||
           (q.extendAC() && (next.acStore!=q.acStore || next.acStoreOffset!=q.acStoreOffset)) ||
           !acSpace(next,q,household)) return false;
        next.acStore=q.acStore;
        next.acStoreOffset=q.acStoreOffset;
        if(q.addAC() && !q.streamACUpgrade())
        {
            next.chooseMeter(q.meterId);
            next.pack=-1;
            next.packs=0;
        }
    }
    else if(q.addPanel())
    {
        if(!panelPreview(next,q)) return false;
    }
    else if(q.pair())
    {
        if(q.station!=next.stationCount() || q.from!=next.unit || next.maxDocked() ||
           connectionFor(next.unit,q.unit)!=q.dock || (maxDockPair(next.unit,q.unit) && next.paired())) return false;
        if(q.station==1) { next.peer=q.unit; next.dock=q.dock; }
        else if(q.station==2 && next.dock==q.dock) next.third=q.unit;
        else return false;
    }
    else if(q.expansion())
    {
        if(q.station<0 || q.station>=next.stationCount() || next.stationUnit(q.station)!=q.unit) return false;
        if(next.stationPacks(q.station) && next.stationPack(q.station)!=q.pack) return false;
    }
    else if(!swapPreview(next,q)) return false;
    if((q.pair() || q.expansion() || q.addAC()) && q.newPacks())
    {
        if(next.stationPacks(q.station)+q.newPacks()>next.stationPackLimit(q.station,q.newPack())) return false;
        if(q.station==0) { next.pack=q.newPack(); next.packs+=q.newPacks(); }
        else if(q.station==1) { next.peerPack=q.newPack(); next.peerPacks+=q.newPacks(); }
        else { next.thirdPack=q.newPack(); next.thirdPacks+=q.newPacks(); }
    }
    // The original floor plan can differ from the live furnishings. Check
    // the same station both before payment and at the commissioning test.
    if((q.pair() || (q.expansion() && !q.extendAC())) && occupied(next,household,q.station)) return false;
    if((q.includesMeter() || (q.expansion() && !q.extendAC() && q.station==0)) &&
       !next.acLead(next.outletAnchor()).allowed()) return false;
    if(next.sharedStore>=0 && !auxiliary::fitRack(next,household)) return false;
    return next.validMeter() && portsIntact(next) && next.storage()==q.afterWh &&
           next.layoutOK() && next.wireLength()>=0.;
}

// A separate list leaves the original product order, hotkeys and saved
// quotations untouched. A swap never becomes an extra linked station.
inline int replacements(const Game& g,int wanted,UpgradeOffer& result)
{
    if(!g.finished() || g.editing || g.stage!=Stage::Work || !balanced(g)) return 0;
    int count=0;
    auto add=[&](const UpgradeOffer& q)
    {
        if(!q.valid() || !q.replacesStorage()) return;
        if(count==wanted) result=q;
        ++count;
    };
    if(replaceHead(g.cfg))
        for(const auto& item:swaps) add(describe(g,item.unit,-1));
    else if(replaceAC(g.cfg))
        for(int id=0;id<acStoreCount;++id) add(acQuote(g,id));
    return count;
}

inline int list(const Game& g,int wanted,UpgradeOffer& result)
{
    if(g.upgrade.swapCatalog) return replacements(g,wanted,result);
    if(!g.finished() || g.editing || g.stage!=Stage::Work || !balanced(g)) return 0;
    int count=0;
    auto add=[&](const UpgradeOffer& q)
    {
        if(!q.valid()) return;
        if(count==wanted) result=q;
        ++count;
    };
    if(!g.cfg.hasACStore() && replaceableHMS(g.cfg.unit))
    {
        for(const auto& item:swaps) add(describe(g,item.unit,-1));
    }
    else if(g.cfg.hasACStore())
    {
        for(int p=0;p<storagePackCount;++p)
            if(acStackLimit(g.cfg.acStore,p)) add(describe(g,g.cfg.unit,p));
    }
    else if(!g.cfg.hasACStore())
    {
        for(int s=0;s<g.cfg.stationCount();++s)
            for(int p=0;p<storagePackCount;++p)
                add(describe(g,g.cfg.stationUnit(s),p,-1,s));
        for(const auto& item:swaps)
        {
            const int dock=connectionFor(g.cfg.unit,item.unit);
            if(dock>=0) add(describe(g,item.unit,-1,dock));
        }
        if(g.cfg.unit==4 && !g.cfg.paired()) add(describe(g,solarbankMaxUnit,-1,0));
    }
    // Append, preserving all prior offer indices. The search is performed
    // once per installed layout, never once for every HUD row and frame.
    const auto panel=g.panelOffer(g.panelQuantity());
    if(panel.valid() && panel.panels==g.cfg.count && panel.panel==g.cfg.panel &&
       panel.from==g.cfg.unit && panel.beforeWh==g.cfg.storage() && portsIntact(g.cfg)) add(panel);
    if(acceptsAC(g))
        for(int id=0;id<acStoreCount;++id) add(acQuote(g,id));
    else if(streamACHeads(g.cfg.acStore))
        for(int id:{6,7}) add(acQuote(g,id));
    return count;
}
}

// The free-placement editor also has a confirmation path after installation.
// Quote both plugs before touching the ledger. A cancelled edit never gets here.
inline bool Game::confirmEditedAC()
{
    const auto outlet=cfg.outletAnchor();
    if(!cfg.acLeadsFit(outlet)) return false;
    if(!paid || !receipt.valid()) return true;
    auto bill=receipt;
    for(int i=0;i<1+int(cfg.hasACStore());++i)
    {
        const auto kind=i?Supply::BatteryAC:Supply::AC;
        const bool owned=retrofit::owns15(*this,i!=0);
        const auto result=i?cfg.acStoreLead(outlet,owned):cfg.acLead(outlet,owned);
        if(owned || (result.state!=aclead::State::Unavailable && !result.cents)) continue;
        // A zero-price kit can be removed or replaced. Keep every paid cut.
        for(int r=0;r<bill.size;++r) if(bill.rows[r].kind==kind && !bill.rows[r].cents)
        {
            for(int j=r+1;j<bill.size;++j) bill.rows[j-1]=bill.rows[j];
            bill.rows[--bill.size]={};
            break;
        }
        if(result.cents)
        {
            if(bill.size>=int(std::size(bill.rows))) return false;
            bill.add(3,kind,1,result.cents,result.number());
        }
    }
    const int cost=bill.total-receipt.total;
    if(cost>balanceCents) return false;
    balanceCents-=cost;
    receipt=bill;
    return true;
}

inline void Game::refreshPanelOffer()
{
    upgrade.acStoreOffset=retrofit::acceptsAC(*this) || retrofit::replaceAC(cfg)?retrofit::acLocation(cfg):0;
    upgrade.maxACOffset=upgrade.acStoreOffset?retrofit::acLocation(cfg,solarbankMaxAC):0;
    for(int id:{6,7}) upgrade.gatewayOffset[id-6]=upgrade.acStoreOffset?retrofit::acLocation(cfg,id):0;
    for(int id:{1,2}) upgrade.zendureOffset[id-1]=upgrade.acStoreOffset?retrofit::acLocation(cfg,id):0;
    for(int id:{4,5}) upgrade.mixOffset[id-4]=upgrade.acStoreOffset?retrofit::acLocation(cfg,id):0;
    upgrade.panelOptions=retrofit::panelOptions(cfg);
    upgrade.selectedQuantity=1;
    upgrade.confirmedPanel={};
    upgrade.panelSites=panelLimit()?1u<<int(cfg.site):0u;
    if(cfg.count>=retrofit::panelCapacity(cfg)) return;
    for(Site site:{Site::Garden,Site::Tile,Site::Flat,Site::Wall})
    {
        if(site==cfg.site || !cfg.supportsPanelSite(site)) continue;
        auto choices=retrofit::panelOptions(cfg,panelLimit()?1:maxPanelBatch,site);
        if(choices.empty()) continue;
        upgrade.panelSites|=1u<<int(site);
        if(!panelLimit()) upgrade.panelOptions=std::move(choices);
    }
}

inline bool Game::setPanelQuantity(int quantity)
{
    if(!retrofit::canPlan(*this) || quantity<1 || quantity>panelLimit()) return false;
    upgrade.confirmedPanel={};
    upgrade.selectedQuantity=quantity;
    return true;
}

inline bool Game::setPanelSite(Site site)
{
    if(!retrofit::canPlan(*this) || !panelSiteAvailable(site)) return false;
    if(site==panelSite()) return true;
    auto choices=retrofit::panelOptions(cfg,maxPanelBatch,site);
    if(choices.empty()) return false;
    upgrade.panelOptions=std::move(choices);
    return setPanelQuantity(std::min(panelQuantity(),panelLimit()));
}
inline bool Game::editPanelPlan()
{
    if(!retrofit::canPlan(*this) || !panelLimit()) return false;
    upgrade.confirmedPanel={};
    return true;
}
inline bool Game::resetPanelPlan()
{
    if(!editPanelPlan()) return false;
    auto choices=retrofit::panelOptions(cfg,maxPanelBatch,panelSite());
    if(choices.empty()) return false;
    upgrade.panelOptions=std::move(choices);
    return setPanelQuantity(std::min(panelQuantity(),panelLimit()));
}
inline bool Game::placePanel(int j,double u,double v)
{
    return retrofit::revisePanel(*this,j,u,v,0);
}
inline bool Game::movePanel(int j,double du,double dv)
{
    auto next=cfg;
    const auto q=panelOffer(panelQuantity());
    if(!q.panelIndex(j) || !retrofit::panelPreview(next,q)) return false;
    const auto a=next.panelAnchor(q.panels+j);
    return placePanel(j,a.u+du*std::cos(next.inclination(a.face)*rad),a.v+dv);
}
inline bool Game::turnPanel(int j,int by)
{
    auto next=cfg;
    const auto q=panelOffer(panelQuantity());
    if(!q.panelIndex(j) || !retrofit::panelPreview(next,q)) return false;
    const auto a=next.panelAnchor(q.panels+j);
    return retrofit::revisePanel(*this,j,a.u,a.v,by);
}
inline bool Game::confirmPanelPlan()
{
    const auto q=panelOffer(panelQuantity());
    if(!retrofit::canPlan(*this) || !retrofit::verifyPanel(cfg,q)) return false;
    upgrade.confirmedPanel=q;
    return true;
}

inline bool Game::beginUpgrade()
{
    if(!finished() || editing || stage!=Stage::Work) return false;
    if(upgrade.ready) return retrofit::balanced(*this);
    if(cfg.packs || cfg.peerPacks || cfg.thirdPacks || cfg.hasACStore()) return false;
    auto initial=cfg;
    initial.configureStations();
    if(cfg.peer!=initial.peer || cfg.third!=initial.third || cfg.dock!=initial.dock) return false;
    // Interactive games have paid once already. In a legacy/free session
    // without an invoice, first reserve the same bill against its plan.
    const auto invoice=paid?receipt:quote(cfg,budgetCents);
    if(!invoice.affordable() || invoice.start!=budgetCents || invoice.unit!=cfg.unit ||
       invoice.panel!=cfg.panel || retrofit::deviceCents(invoice)<=0 ||
       (paid && invoice.remaining()!=balanceCents)) return false;
    if(!paid)
    {
        receipt=invoice;
        balanceCents=invoice.remaining();
    }
    upgrade.ready=true;
    refreshPanelOffer();
    return true;
}

inline int Game::upgradeCount() const
{
    UpgradeOffer none;
    return retrofit::list(*this,-1,none);
}
inline bool Game::beginUpgrade(const Career&)
{
    if(!beginUpgrade()) return false;
    // Retain the old archive field for save compatibility. New offers
    // depend only on the current system and the project budget.
    upgrade.lockedUnits=0;
    return true;
}
inline UpgradeOffer Game::upgradeOffer(int indexOfOffer) const
{
    if(indexOfOffer==moveOfferIndex) return panelMove.offer;
    UpgradeOffer result;
    retrofit::list(*this,indexOfOffer,result);
    if(upgrade.packOffer>=0 && upgrade.packOffer==indexOfOffer)
        result=retrofit::bundle(cfg,result,upgrade.selectedPack,upgrade.selectedPacks,this);
    if(replacement.confirmed && replacement.offer==indexOfOffer && result.includesMeter() &&
       result.unit==replacement.quote.unit && result.from==replacement.quote.from)
        return replacement.quote;
    // List the price at the current position. Keep a too-long offer as a
    // draft so beginReplacement can still search for a legal new position.
    if(result.includesMeter())
    {
        auto trial=cfg;
        trial.unit=result.unit;
        trial.pack=result.extraPack;
        trial.packs=result.extraPacks;
        retrofit::priceLead(result,trial.acLead(trial.outletAnchor(),retrofit::owns15(*this)));
    }
    return result;
}

inline int Game::upgradePackLimit(int indexOfOffer,int pack) const
{
    UpgradeOffer base;
    retrofit::list(*this,indexOfOffer,base);
    return retrofit::packLimit(cfg,base,pack);
}

inline bool Game::switchUpgradeMeter(int indexOfOffer,int direction)
{
    if(upgrade.phase!=UpgradePhase::Idle || replacement.active || indexOfOffer<0) return false;
    const auto item=upgradeOffer(indexOfOffer);
    if(!item.valid() || !item.commissionsMeter()) return false;
    const int profile=item.meterProfile();
    const auto id=direction?meterchoice::next(profile,-1,item.proposedMeter(),direction):item.proposedMeter();
    if(!meterchoice::allowed(profile,-1,id)) return false;
    upgrade.meterProfile=profile;
    upgrade.selectedMeter=id;
    if(replacement.confirmed && replacement.offer==indexOfOffer)
    {
        replacement.quote.meterId=id;
        const int difference=meterprice::exchange(replacement.quote).extra-meterprice::exchange(item).extra;
        replacement.quote.priceCents+=difference;
        replacement.quote.dueCents+=difference;
        replacement.quote.priceDelivery();
        replacement.draft.chooseMeter(id);
    }
    return true;
}

inline bool Game::setUpgradePacks(int indexOfOffer,int pack,int count)
{
    if(!retrofit::canPlan(*this) || replacement.active || indexOfOffer<0) return false;
    UpgradeOffer item;
    retrofit::list(*this,indexOfOffer,item);
    const auto base=retrofit::bundle(cfg,item,pack,count,this);
    if(!base.valid()) return false;
    if(replacement.confirmed && replacement.offer==indexOfOffer)
    {
        Build trial;
        const auto updated=retrofit::exchange(*this,base,replacement.draft.unitAnchor(),trial,nullptr);
        if(!updated.valid()) return false;
        replacement.quote=updated;
        replacement.draft=trial;
    }
    else if(replacement.confirmed) cancelReplacement();
    upgrade.packOffer=indexOfOffer;
    upgrade.selectedPack=pack;
    upgrade.selectedPacks=count;
    return true;
}

inline void Game::clearUpgradePacks()
{
    if(upgrade.packOffer>=0 && replacement.confirmed && replacement.offer==upgrade.packOffer &&
       !setUpgradePacks(upgrade.packOffer,-1,0)) cancelReplacement();
    upgrade.packOffer=-1;
    upgrade.selectedPack=-1;
    upgrade.selectedPacks=0;
}

#include "SolarPanelMove.inl"

inline bool Game::previewUpgrade(const UpgradeOffer& q,Build& next) const
{
    if(panelMove.adjusted() && q==UpgradeOffer{})
    {
        if(!retrofit::canPlan(*this) || replacement.active || panelMove.slot>=cfg.count || cfg.park() ||
           panelMove.city>=weather::cityCount || panelMove.city< -1 ||
           (panelMove.localWeather!=weather::LocalClimate{} &&
            (!panelMove.localWeather.valid() || !panelMove.localWeather.active(panelMove.city))) ||
           panelMove.headingDelta< -359 || panelMove.headingDelta>359 ||
           panelMove.yawDelta< -359 || panelMove.yawDelta>359 ||
           (panelMove.yawDelta && !cfg.panelBallast(panelMove.slot))) return false;
        auto trial=movePreview();
        if(!retrofit::planFits(cfg,trial) || pvplan::plan(trial).unsafe()) return false;
        next=trial;
        return true;
    }
    if(!q.valid()) return false;
    if(q.movesPanel())
    {
        if(q!=panelMove.offer || !retrofit::canPlan(*this)) return false;
        const auto trial=movePreview();
        const int i=retrofit::moveIndex(cfg,q.linePort);
        if(i<0 || q!=retrofit::moveQuote(cfg,trial,i) || pvplan::plan(trial).unsafe()) return false;
        next=trial;
        return true;
    }
    if(q.addPanel()? !retrofit::verifyPanel(cfg,q) :
       q.includesMeter()? !retrofit::verifyExchange(*this,q,nullptr) : !(q==retrofit::rebuild(*this,q))) return false;
    auto trial=cfg;
    if(!retrofit::prepare(trial,q)) return false;
    next=trial;
    return true;
}

inline bool Game::previewTigo(const TigoOffer& q,Build& next) const
{
    if((!q.ready() && q.status!=TigoStatus::Funds) || !q.mask || (cfg.tigoMask&q.mask)) return false;
    bool matches=false;
    int count=0;
    for(int i=0;i<cfg.count;++i) if(q.mask&(1ULL<<i))
    {
        ++count;
        if(!matches && tigoMaskFor(cfg,i)==q.mask) matches=true;
    }
    if(!matches || q.quantity!=count || q.priceCents!=tigoUnitCents*count) return false;
    auto trial=cfg;
    trial.tigoMask|=q.mask;
    if(!tigoLayoutOK(trial)) return false;
    next=trial;
    return true;
}

inline bool Game::acStoreFits(int indexOfOffer,const Life* household) const
{
    return retrofit::acSpace(cfg,upgradeOffer(indexOfOffer),household);
}

inline bool Game::replacementFits(int indexOfOffer,const Life* household) const
{
    if(!retrofit::canPlan(*this)) return false;
    if(replacement.active && replacement.offer==indexOfOffer)
        return replacement.valid && !retrofit::occupied(replacement.draft,household);
    return retrofit::verifyExchange(*this,upgradeOffer(indexOfOffer),household);
}

inline bool Game::beginReplacement(int indexOfOffer,const Life* household)
{
    if(cfg.sharedStore>=0 || !retrofit::canPlan(*this)) return false;
    const auto q=upgradeOffer(indexOfOffer);
    if(!q.includesMeter() || !q.valid()) return false;
    const auto point=q.relocated?Anchor{q.targetFace,q.targetU,q.targetV}:cfg.unitAnchor();
    replacement.active=true;
    replacement.confirmed=false;
    replacement.offer=indexOfOffer;
    replacement.draft=cfg;
    retrofit::installHead(replacement.draft,q);
    replacement.quote={};
    replacement.valid=false;
    // Keep an invalid original visible, so the player can choose a new site.
    moveReplacement(point,household);
    return true;
}

inline bool Game::moveReplacement(Anchor point,const Life* household)
{
    auto& p=replacement;
    if(!p.active || !retrofit::canPlan(*this)) return false;
    const auto originalPoint=cfg.unitAnchor();
    if((point.face!=originalPoint.face || point.u!=originalPoint.u || point.v!=originalPoint.v) &&
       !retrofit::legalSwapPoint(cfg,point)) return false;
    const auto q=upgradeOffer(p.offer);
    if(!q.includesMeter()) return false;
    p.quote=retrofit::exchange(*this,q,point,p.draft,household);
    p.valid=p.quote.valid();
    return p.valid;
}

inline bool Game::replacementFloor(Face floor,const Life* household)
{
    auto& p=replacement;
    if(!p.active || !retrofit::canPlan(*this) || !retrofit::replacementSurface(cfg,floor)) return false;
    const auto base=upgradeOffer(p.offer);
    if(!base.includesMeter()) return false;
    auto trial=cfg;
    retrofit::installHead(trial,base);
    auto tryAt=[&](Anchor at)
    {
        if(!retrofit::legalSwapPoint(cfg,at)) return false;
        trial.mount=at;
        if(!trial.unitOK() || retrofit::occupied(trial,household)) return false;
        const auto q=retrofit::exchange(*this,base,at,trial,household);
        if(!q.valid()) return false;
        p.draft=trial;
        p.quote=q;
        p.valid=true;
        return true;
    };
    const auto current=p.draft.unitAnchor();
    if((current.face==floor || (Build::indoor(current.face) && Build::indoor(floor))) &&
       tryAt({floor,current.u,current.v})) return true;
    const auto originalPoint=cfg.unitAnchor();
    if(originalPoint.face==floor && tryAt(originalPoint)) return true;
    // Prefer the normal planner's first free slot, then allow for a home
    // whose occupants have moved furniture since the initial installation.
    retrofit::moveMount(trial,{floor,current.u,current.v});
    if(trial.placeUnit(floor) && tryAt(trial.unitAnchor())) return true;
    const auto bounds=retrofit::replacementBounds(cfg,floor);
    for(double fraction:{.5,.25,.75,.12,.88,.06,.94})
    {
        const double x=bounds.lo+(bounds.hi-bounds.lo)*fraction;
        for(double y=0.;y<=bounds.side-49.;y+=20.)
            if(tryAt({floor,x,y}) || (y>0. && tryAt({floor,x,-y}))) return true;
    }
    return false;
}

inline bool Game::resetReplacement(const Life* household)
{
    return moveReplacement(cfg.unitAnchor(),household);
}

inline bool Game::confirmReplacement(const Life* household)
{
    auto& p=replacement;
    if(!p.active || !p.valid || !retrofit::canPlan(*this) ||
       !retrofit::verifyExchange(*this,p.quote,household)) return false;
    p.active=false;
    p.confirmed=true;
    return true;
}

inline bool Game::orderUpgrade(int indexOfOffer,const Life* household)
{
    if(environment.active || replacement.active || upgrade.phase!=UpgradePhase::Idle || !beginUpgrade()) return false;
    const auto q=upgradeOffer(indexOfOffer);
    if(q.includesMeter() && !retrofit::verifyExchange(*this,q,household)) return false;
    auto next=cfg;
    if(q.addPanel() && (!panelPlanConfirmed() || !retrofit::verifyPanel(cfg,q))) return false;
    if(!q.valid() || q.locked || q.dueCents>balanceCents || !retrofit::prepare(next,q,household)) return false;
    if(!next.park())
    {
        const auto proposed=pvplan::plan(next);
        if(proposed!=pvplan::plan(cfg) && proposed.unsafe()) return false;
    }
    balanceCents-=q.dueCents;
    upgrade.spentCents+=q.dueCents;
    ++upgrade.orders;
    upgrade.offer=q;
    upgrade.links=0;
    upgrade.phase=UpgradePhase::Mail;
    cancelReplacement();
    clearUpgradePacks();
    return true;
}

inline bool Game::nextUpgrade(Life& household)
{
    using Phase=UpgradePhase;
    auto& u=upgrade;
    const auto& q=u.offer;
    if(!finished() || editing || stage!=Stage::Work || !retrofit::balanced(*this) ||
       u.phase==Phase::Idle || !household.currentBuild(cfg)) return false;
    if(u.phase==Phase::Done)
    {
        u.phase=Phase::Idle;
        u.offer={};
        u.links=0;
        return true;
    }
    if(!q.valid()) return false;
    if(q.includesMeter())
    {
        if(!retrofit::verifyExchange(*this,q,&household)) return false;
    }
    else if(!(q==(q.addPanel()?panelOffer(q.quantity):
       retrofit::rebuild(*this,q)))) return false;
    switch(u.phase)
    {
        case Phase::Mail: u.phase=Phase::Delivery; break;
        case Phase::Delivery: u.phase=Phase::Unpack; break;
        case Phase::Unpack: u.phase=Phase::Isolate; break;
        case Phase::Isolate:
            household.isolateUpgrade();
            u.phase=q.expansion() || q.pair() || q.addPanel() || q.addAC()?Phase::Place:Phase::Remove;
            break;
        case Phase::Remove: u.phase=Phase::Place; break;
        case Phase::Place: u.phase=Phase::Reconnect; break;
        case Phase::Reconnect:
            if(++u.links==q.connections())
            {
                u.phase=Phase::Test;
                if(q.commissionsMeter()) ac={};
            }
            break;
        case Phase::Test:
        {
            if(!household.isolated || u.links!=q.connections()) return false;
            auto next=cfg;
            if(q.addPanel() && (!panelPlanConfirmed() || !retrofit::verifyPanel(cfg,q))) return false;
            if(!retrofit::prepare(next,q,&household)) return false;
            cfg=next;
            if(q.relocated || q.newPacks() || q.pair() || q.addAC() || q.replacesStorage()) household.layoutDirty=true;
            // The first storage retrofit on a bare HMS includes the meter.
            // The commissioning visit leaves the original invoice unchanged.
            if(q.commissionsMeter()) { smartPage=4; wrongReading=false; }
            if(q.addPanel())
            {
                index=cfg.count;
                links=routeCount();
                linkedMask=(1ULL<<cfg.count)-1;
                plugTime=0.;
                seatedPorts=0;
                for(int i=0;i<cfg.count;++i)
                    if(routing::tail(cfg,cfg.lines[i].port)) seatedPorts|=1u<<leadPort(i);
                rig.plan(cfg);
                rig.cursor=rig.size;
            }
            household.setInvestment(receipt.total,u.spentCents);
            household.commissionUpgrade(cfg);
            u.history.push_back(q);
            u.swapCatalog=false;
            refreshPanelOffer();
            u.phase=Phase::Done;
            break;
        }
        default: return false;
    }
    return true;
}
}
