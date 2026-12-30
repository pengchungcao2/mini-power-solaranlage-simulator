#pragma once

namespace solar
{
// The editor owns a copy of the scene. The live installation and household
// remain authoritative until the user applies a valid set of surroundings.
inline bool Game::initializeEnvironment()
{
    if(environment.active || upgrade.phase!=UpgradePhase::Idle || !cfg.seedEnvironment()) return false;
    if(upgrade.ready) refreshPanelOffer();
    return true;
}

inline bool Game::beginEnvironment(const Life& household)
{
    if(environment.active || cfg.park() || !finished() || editing || stage!=Stage::Work ||
       upgrade.phase!=UpgradePhase::Idle || household.isolated || !household.currentBuild(cfg)) return false;
    environment={};
    environment.active=true;
    environment.draft=cfg;
    if(!cfg.customEnvironment) environment.draft.seedEnvironment();
    return true;
}

inline bool Game::addEnvironment(Item kind)
{
    auto& e=environment;
    if(!e.active || kind<Item::Maple || kind>Item::House) return false;
    const int i=e.draft.addItem(kind);
    if(i<0) return false;
    e.selected=i;
    e.preview=-1.;
    return true;
}

inline bool Game::removeEnvironment()
{
    auto& e=environment;
    if(!e.editable()) return false;
    e.draft.removeItem(e.selected);
    e.selected=-1;
    e.preview=-1.;
    return true;
}

inline bool Game::placeEnvironment(double u,double v,bool dragging)
{
    auto& e=environment;
    if(!e.editable() || !std::isfinite(u) || !std::isfinite(v)) return false;
    auto& d=e.draft.decor[e.selected];
    const auto old=d.at;
    // Let a continuous motion cross the home. The invalid intermediate
    // position is shown in red and can never be applied or saved.
    const bool freeDrag=dragging && d.item==Item::House;
    if(freeDrag)
    {
        u=std::clamp(u,-neighbourRange,neighbourRange);
        v=std::clamp(v,-neighbourRange,neighbourRange);
    }
    d.at={Face::Ground,u,v};
    if(!freeDrag && !e.draft.itemOK(e.selected)) { d.at=old; return false; }
    e.preview=-1.;
    return true;
}

inline bool Game::moveEnvironment(double du,double dv)
{
    const auto& e=environment;
    if(!e.editable()) return false;
    const auto& p=e.draft.decor[e.selected].at;
    return placeEnvironment(p.u+du,p.v+dv,true);
}

inline bool Game::resizeEnvironment(int sizeSteps,int heightSteps)
{
    auto& e=environment;
    if(!e.editable() || (sizeSteps==0 && heightSteps==0)) return false;
    auto& d=e.draft.decor[e.selected];
    const auto old=d;
    d.scalePct=std::clamp(d.scalePct+10*std::clamp(sizeSteps,-40,40),Decor::minScale,d.maxScale());
    if(heightSteps)
        d.heightCm=std::clamp(d.height()+50.*heightSteps,d.minHeight(),d.maxHeight());
    if((d.scalePct==old.scalePct && d.height()==old.height()) || !e.draft.itemOK(e.selected))
    {
        d=old;
        return false;
    }
    e.preview=-1.;
    return true;
}

// The measured size stays fixed. A change in the crown base can still
// change the amount of direct light on the panels at this same hour.
inline bool Game::kindEnvironment(int turn)
{
    auto& e=environment;
    if(!e.editable() || !turn) return false;
    auto& d=e.draft.decor[e.selected];
    if(!d.tree()) return false;
    const int count=Decor::kinds(d.item);
    const int next=((d.kind()+turn)%count+count)%count;
    if(d.item==Item::Maple && Decor::crownHalfHeight(next)!=Decor::crownHalfHeight(d.kind())) e.preview=-1.;
    d.variant=d.variant%Decor::kindStep+next*Decor::kindStep;
    return true;
}

inline bool Game::environmentOK() const
{
    return environment.active && environment.draft.sceneOK();
}

inline double Game::environmentPreview(const Life& household) const
{
    const auto& e=environment;
    if(!e.active) return household.pv;
    if(e.preview<0. || e.hour!=household.hour || e.month!=household.month ||
       e.capturing!=household.canCaptureDC() || e.sky!=household.weatherTest())
    {
        e.preview=household.previewEnvironment(e.draft);
        e.hour=household.hour;
        e.month=household.month;
        e.capturing=household.canCaptureDC();
        e.sky=household.weatherTest();
    }
    return e.preview;
}

inline bool Game::applyEnvironment(Life& household)
{
    if(!environmentOK() || !finished() || editing || stage!=Stage::Work ||
       upgrade.phase!=UpgradePhase::Idle || household.isolated || !household.currentBuild(cfg)) return false;
    // Whitelist the scenery, so no change to the installed system, its
    // original invoice or an attached battery can slip in via the draft.
    auto next=cfg;
    next.customEnvironment=true;
    next.items=environment.draft.items;
    std::copy_n(environment.draft.decor,next.items,next.decor);
    if(!next.layoutOK()) return false;
    cfg=next;
    household.applyEnvironment(cfg);
    household.layoutDirty=true;
    cancelEnvironment();
    if(upgrade.ready) refreshPanelOffer();
    return true;
}

inline TigoOffer Game::tigoQuote(const Life& household,int i) const
{
    TigoOffer q;
    q.beforeW=q.afterW=household.pv;
    if(i<0 || i>=cfg.count || !household.active) return q;
    q.shaded=household.coveredBySun(i,household.sun());
    if(!cfg.stringInverter()) { q.status=TigoStatus::Micro; return q; }
    if(cfg.optimized(i)) { q.status=TigoStatus::Installed; return q; }
    if(!retrofit::canPlan(*this) || household.isolated || !household.currentBuild(cfg)) return q;
    q.mask=tigoMaskFor(cfg,i);
    auto next=cfg;
    next.tigoMask|=q.mask;
    if(!q.mask || !tigoLayoutOK(next)) { q.status=TigoStatus::Incompatible; return q; }
    // A mixed string is a single purchase. Exclude modules already fitted.
    for(int j=0;j<cfg.count;++j) if(q.mask&(1ULL<<j)) ++q.quantity;
    q.priceCents=tigoUnitCents*q.quantity;
    q.afterW=household.previewEnvironment(next);
    q.status=q.priceCents>balanceCents?TigoStatus::Funds:TigoStatus::Ready;
    return q;
}

inline bool Game::installTigo(Life& household,int i)
{
    const auto q=tigoQuote(household,i);
    if(!q.ready()) return false;
    cfg.tigoMask|=q.mask;
    balanceCents-=q.priceCents;
    upgrade.tigoCents+=q.priceCents;
    upgrade.spentCents+=q.priceCents;
    household.setInvestment(receipt.total,upgrade.spentCents);
    household.applyEnvironment(cfg);
    household.layoutDirty=true;
    refreshPanelOffer();
    return true;
}
}
