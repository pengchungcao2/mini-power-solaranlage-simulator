#pragma once

// First page of "Optimieren": the ways an installed system can change,
// grouped by what they act on. Each card leads to the existing tab, planner
// or Tigo list. Nothing is ordered here and no offer index changes.
// A household can use several of them one after another: more modules on
// the same device, a second mounting surface, an AC-coupled store behind a
// microinverter, extra packs, a new main unit and optimisers.
namespace solarupgrade::ways
{
enum Id { Modules, Storage, Device, Surface, Packs, Shade, MovePanel, Balcony, count };
// Three columns (generation, storage, devices), two rows.
constexpr solarfront::Rect card(int I)
{
    return I>=MovePanel?solarfront::optimizeAction(I-MovePanel):solarfront::Rect{44.f+456.f*(I%3),216.f+232.f*(I/3),440,216};
}
constexpr solarfront::Rect summary{44,112,1352,88};
static_assert(card(count-1).x+card(count-1).w<=1396 && card(count-1).y+card(count-1).h<=732);

struct State
{
    bool open=false;
    bool exchange=false; // separate replacement list on the storage card
    int offer=-1;      // first matching offer of the shop, unchanged index
    int choices=0;     // offers of this kind
    int fromCents=0;   // lowest price among them, zero for planned modules
    solar::Site site=solar::Site::Park; // surface the planner opens on
    unsigned int sites=0;               // other surfaces that accept modules
};

inline State state(const solar::Game& G,int Which)
{
    State S;
    const auto& B=G.cfg;
    if(Which==Balcony)
    {
        S.open=G.upgrade.ready && !B.park() && (B.canAddBalcony() || !B.hasACStore());
        return S;
    }
    if(Which==Shade || Which==MovePanel)
    {
        S.open=B.count>0 && !B.park() && G.upgrade.ready;
        return S;
    }
    if(Which==Storage && (solar::retrofit::replaceHead(B) || solar::retrofit::replaceAC(B)))
    {
        S.exchange=true;
        solar::UpgradeOffer First;
        S.choices=solar::retrofit::replacements(G,0,First);
        S.open=S.choices>0;
        S.offer=S.open?0:-1;
        return S;
    }
    const int N=G.upgradeCount();
    for(int I=0;I<N;++I)
    {
        const auto Q=G.upgradeOffer(I);
        const bool Match=Which==Modules || Which==Surface?Q.addPanel():
            Which==Storage?Q.addAC() && !Q.streamACUpgrade():
            Which==Packs?Q.expansion():
            catalog::group(Q)==0;
        if(!Match) continue;
        if(S.offer<0) S.offer=I;
        ++S.choices;
        if(!Q.addPanel() && (!S.fromCents || Q.dueCents<S.fromCents)) S.fromCents=Q.dueCents;
    }
    if(Which==Modules || Which==Surface)
    {
        const auto Proposed=G.panelSite();
        for(int J=0;J<int(solar::Site::Park);++J)
        {
            const auto Other=solar::Site(J);
            if(Other==Proposed || !G.panelSiteAvailable(Other)) continue;
            S.sites|=1u<<J;
            if(S.site==solar::Site::Park) S.site=Other;
        }
        if(Which==Modules) S.site=Proposed;
        S.open=S.offer>=0 && G.panelLimit()>0 && (Which==Modules || S.sites);
        return S;
    }
    S.open=S.offer>=0;
    return S;
}

// Leave the overview for the chosen way. Shade only reports the choice:
// the caller picks the most shaded module with the household at hand.
inline bool choose(ASolarPawn& P,int Which)
{
    auto& G=P.Session;
    const auto S=state(G,Which);
    if(Which<0 || Which>=count || !S.open) return false;
    P.UpgradeGuide=false;
    P.UpgradePlan=P.UpgradePanelSlot=0;
    P.UpgradeError=false;
    G.upgrade.swapCatalog=S.exchange;
    if(Which==Shade || Which==Balcony) return true;
    if(Which==MovePanel)
    {
        P.UpgradeChoice=solar::moveOfferIndex;
        P.UpgradePlan=solar::movePanelScreen;
        G.panelMove={};
        return true;
    }
    catalog::openGroup(P,S.offer);
    if(Which==Surface)
    {
        // Straight to the planner on the other surface. The quote is still
        // calculated and reviewed before anything is paid.
        P.UpgradePlan=1;
        P.UpgradeError=!G.setPanelSite(S.site);
    }
    return true;
}

// -1 back to the installation, the Id of a chosen way, -2 otherwise.
inline int input(ASolarPawn& P,bool Click,float X,float Y,bool Escape,int Digit)
{
    if(!P.UpgradeGuide) return -2;
    if(Escape || (Click && catalog::back.hit(X,Y)))
    {
        P.UpgradeGuide=false;
        P.Session.cancelReplacement();
        P.Session.clearUpgradePacks();
        P.AppView=0;
        return -1;
    }
    for(int I=0;I<count;++I)
        if((Click && card(I).hit(X,Y)) || Digit==I+1)
            return choose(P,I)?I:-2;
    return -2;
}
}
