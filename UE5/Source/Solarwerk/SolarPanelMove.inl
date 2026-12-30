// Included from SolarUpgrade.inl inside namespace solar.
namespace retrofit
{
inline int moveIndex(const Build& b,int linePort)
{
    for(int i=0;i<b.count;++i) if(b.lines[i].port==linePort) return i;
    return -1;
}

// Keep the installed module and its input. Charge one new mounting kit
// and replace only leads which can no longer reach. As in exchange(), a
// short pair is replaced whole. Ribbon lengths are net of supplied Y legs.
inline UpgradeOffer moveQuote(const Build& b,const Build& next,int i)
{
    if(i<0 || i>=b.count || b.park() || next.count!=b.count || !planFits(b,next)) return {};
    if(next.panelSite(i)==b.panelSite(i) && next.portrait(i)==b.portrait(i) &&
       (next.center(i)-b.center(i)).size()<.001) return {};
    UpgradeOffer q;
    q.quantity=0;
    q.from=q.unit=b.unit;
    q.panel=b.panel;
    q.panels=b.count;
    q.watts=b.watts();
    q.site=next.panelSite(i);
    q.station=b.stationFor(i);
    q.linePort=b.lines[i].port;
    q.port=b.stringInverter()?routing::channel(b,q.linePort):b.inputFor(i);
    const auto at=next.panelAnchor(i);
    q.panelSlots[0]={at.u,at.v,(next.angle(i)+(next.transposed(i)?90:0))%360,q.linePort,q.station,q.port};
    q.beforeWh=q.afterWh=int(b.storage());
    q.kits=1;
    q.straps=q.site==Site::Fence?12:0;
    q.mountingCents=mountingPrices[int(q.site)]+q.straps*strapCents;
    double lengths[maxDCRuns]{};
    int paid=0;
    auto replace=[&](int run,const Wire& oldWire,const Wire& proposed,double included)
    {
        if(run<0 || run>=maxDCRuns || !oldWire.valid || !proposed.valid ||
           !std::isfinite(oldWire.cm) || !std::isfinite(proposed.cm)) return false;
        if(proposed.cm>std::max(oldWire.cm,included)+1.e-7)
        {
            lengths[run]+=proposed.cm-included;
            ++paid;
        }
        return true;
    };
    for(int j=0;j<b.count;++j)
    {
        const auto line=b.lines[j].port;
        const int run=b.grouped()?routing::channel(b,line):j;
        const bool shared=b.branchCount(run)>1;
        if(!replace(run,b.route(j),next.route(j),shared?Build::suppliedBranchCm:0.)) return {};
        if(shared && routing::tail(b,line) && !replace(run,b.trunk(run),next.trunk(run),0.)) return {};
    }
    if(paid)
    {
        int runs=0;
        for(double cm:lengths) if(cm>0.) { q.cableCm+=cm; lengths[runs++]=cm; }
        const auto plan=cablePlan(lengths,runs);
        if(plan.cents<0) return {};
        q.cableCents=plan.cents+2*mc4Pair*paid;
    }
    q.dueCents=q.priceCents=q.mountingCents+q.cableCents;
    q.priceDelivery();
    return q;
}

inline bool draftMove(Game& g,const Build& next,int i)
{
    if(!canPlan(g) || g.replacement.active || i<0 || i>=g.cfg.count) return false;
    if(next.panelSite(i)==g.cfg.panelSite(i) && next.portrait(i)==g.cfg.portrait(i) &&
        (next.center(i)-g.cfg.center(i)).size()<.001)
    {
        g.panelMove={};
        return true;
    }
    const auto q=moveQuote(g.cfg,next,i);
    if(!q.valid()) return false;
    g.panelMove={next.pose[i],q};
    return true;
}
}

inline Build Game::movePreview() const
{
    auto next=cfg;
    if(panelMove.offer.movesPanel())
    {
        const int i=retrofit::moveIndex(cfg,panelMove.offer.linePort);
        if(i>=0) next.pose[i]=panelMove.pose;
    }
    return next;
}
inline bool Game::moveInstalled(int i,double u,double v)
{
    if(i<0 || i>=cfg.count || !std::isfinite(u) || !std::isfinite(v)) return false;
    auto next=movePreview();
    if(panelMove.offer.movesPanel() && panelMove.offer.linePort!=cfg.lines[i].port) return false;
    const auto surface=next.panelSite(i);
    if(surface==Site::Balcony) u=next.panelAnchor(i).u;
    if(surface==cfg.site) next.locatePanel(i,u,v,next.transposed(i));
    else retrofit::locate(next,i,surface,u,v,next.angle(i));
    return retrofit::draftMove(*this,next,i);
}
inline bool Game::rotateInstalled(int i)
{
    if(i<0 || i>=cfg.count || (panelMove.offer.movesPanel() && panelMove.offer.linePort!=cfg.lines[i].port)) return false;
    auto next=movePreview();
    return next.rotatePanel(i) && retrofit::draftMove(*this,next,i);
}
inline bool Game::switchInstalled(int i,Site destination)
{
    if(i<0 || i>=cfg.count || !cfg.supportsPanelSite(destination) ||
       (panelMove.offer.movesPanel() && panelMove.offer.linePort!=cfg.lines[i].port)) return false;
    if(destination==cfg.panelSite(i)) {panelMove={};return true;}
    auto next=cfg;
    if(destination==Site::Balcony)
    {
        // Leave the other half of the rail free for a second module.
        const double half=(next.length()+12.)*.5;
        for(double y:{-half,half,0.})
        {
            next.pose[i]={0.,y,0,Site::Balcony};
            if(retrofit::draftMove(*this,next,i)) return true;
        }
        return false;
    }
    if(destination!=cfg.site) return false;
    next.pose[i]={};
    if(retrofit::draftMove(*this,next,i)) return true;
    const auto bounds=next.panelBounds(destination);
    for(double u=bounds.lo;u<=bounds.hi;u+=10.)
        for(double v=0.;v<bounds.side;v+=10.) for(double sign:{1.,-1.})
        {
            next.locatePanel(i,u,v*sign,false);
            if(next.panelPositionOK(i) && retrofit::draftMove(*this,next,i)) return true;
        }
    return false;
}

inline bool Game::commitInstalled(Life& household)
{
    const auto q=panelMove.offer;
    Build next;
    if(!q.movesPanel() || !household.active || household.isolated || !household.currentBuild(cfg) ||
       upgrade.orders>=128 || q.dueCents>balanceCents || !previewUpgrade(q,next)) return false;
    upgrade.history.push_back(q);
    ++upgrade.orders;
    balanceCents-=q.dueCents;
    upgrade.spentCents+=q.dueCents;
    cfg=next;
    rig.plan(cfg);
    rig.cursor=rig.size;
    household.setInvestment(receipt.total,upgrade.spentCents);
    household.applyEnvironment(cfg);
    household.layoutDirty=true;
    panelMove={};
    refreshPanelOffer();
    return true;
}
