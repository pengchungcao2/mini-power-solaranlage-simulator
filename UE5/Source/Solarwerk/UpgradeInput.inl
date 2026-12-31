#pragma once
#include "SolarReplacementPlan.inl"
#include "SolarOfferControls.inl"
#include "SolarUpgradeWays.inl"

// Shared by the input handler and the HUD. Coordinates are in 1440 × 810.
namespace solarupgrade
{
using Stage=solar::UpgradePhase;
constexpr solarfront::Rect backTo{48,52,214,50};
constexpr solarfront::Rect action{1040,626,352,53};
// Never share the mouse target with the mail and unpacking actions.
constexpr solarfront::Rect skipTransport{1040,526,352,48};
static_assert(skipTransport.y+skipTransport.h<action.y);
// A double click on "review" must not also pay for the order.
constexpr solarfront::Rect pay{1040,558,352,52};
constexpr solarfront::Rect meterPick{42,264,300,26};
constexpr solarfront::Rect fewerPanels{1040,246,52,43},morePanels{1340,246,52,43};
constexpr solarfront::Rect planSite(solar::Site Site)
{return {46.f+149*(int(Site)%2),248.f+46*(int(Site)/2),143,40};}
constexpr solarfront::Rect planSlot(int Index)
{return {46.f+75*(Index%4),435.f+46*(Index/4),67,40};}
constexpr solarfront::Rect shiftLeft{1040,382,106,42},shiftRight{1286,382,106,42};
constexpr solarfront::Rect shiftUp{1163,334,106,42},shiftDown{1163,382,106,42};
constexpr solarfront::Rect turnLeft{1040,436,169,42},turnRight{1223,436,169,42};
constexpr solarfront::Rect alignPanels{1040,490,352,42};
// Left sidebar in the installed-module editor. Keep the same hit regions
// for the first click and every accelerated repeat.
constexpr solarfront::Rect installedStep(int Field,int Direction)
{return {Direction<0?46.f:294.f,394.f+51.f*Field,44,43};}
constexpr solarfront::Rect installedRear{46,603,292,43};
constexpr solarfront::Rect installedLocation{96,installedStep(2,-1).y,192,43};
static_assert(installedStep(2,-1).x+installedStep(2,-1).w<installedLocation.x &&
              installedLocation.x+installedLocation.w<installedStep(2,1).x);
inline bool installedField(const solar::Build& Layout,int Slot,int Field)
{
    const auto Surface=Layout.panelSite(Slot);
    if(Field==0) return solar::Build::tiltAdjustable(Surface);
    if(Field==3) return Surface==solar::Site::Flat || Surface==solar::Site::Garden;
    if(Field==4) return Layout.rearApplicable();
    return Field==1 || Field==2;
}
static_assert(installedStep(3,1).y+installedStep(3,1).h<installedRear.y);
// Up to nine ordinary offers. AC-only offers have their own tab.
constexpr solarfront::Rect product(int Row) {return {46,327.f+41*Row,292,39};}
static_assert(product(8).y+product(8).h<=700);
constexpr double seconds(Stage S,int Quantity=1)
{
    switch(S)
    {
    case Stage::Delivery: return 12.;
    case Stage::Unpack: return Quantity>1?3.2:2.2;
    case Stage::Isolate: return 1.6;
    case Stage::Remove: return 2.;
    case Stage::Place: return solar::roofhook::rackDuration(Quantity);
    case Stage::Reconnect: return 1.6;
    case Stage::Test: return 2.;
    default: return 0.;
    }
}
inline bool canOrder(const solar::Game& G,const solar::UpgradeOffer& O)
{
    return O.valid() && !O.locked && O.dueCents<=G.balanceCents && (!O.addPanel() || G.panelPlanConfirmed());
}
// The financial transaction and commissioning remain atomic, each
// physical action needs its own input.
inline int lastTask(Stage S,const solar::UpgradeOffer& O)
{
    if(O.addAC()) return S==Stage::Place?1:0; // storage, then the meter
    if(!O.includesMeter()) return 0;
    return S==Stage::Isolate?1:S==Stage::Remove?O.panels+1:S==Stage::Place?2:0;
}
inline double taskSeconds(Stage S,const solar::UpgradeOffer& O,int Task)
{
    if(S==Stage::Place && O.addPanel() && O.site==solar::Site::Tile)
        return seconds(S,O.quantity)+solar::roofhook::seconds;
    return O.includesMeter() && S==Stage::Isolate && !Task?4.:seconds(S,O.addPanel()?O.quantity:1);
}
inline bool moveInput(ASolarPawn& P,bool Click,float X,float Y,bool Enter,bool Back,int Vertical,int Side,
                      bool Cycle,bool Rotate,bool ChangeSite)
{
    auto& G=P.Session;
    auto& Slot=P.UpgradePanelSlot;
    auto on=[&](solarfront::Rect R){return Click && R.hit(X,Y);};
    if(Back || on(backTo) || (P.UpgradeConfirm && on(action)))
    {
        if(!P.UpgradeConfirm)
        {
            G.panelMove={};
            P.UpgradePlan=P.UpgradeChoice=Slot=0;
            P.UpgradeGuide=true;
        }
        P.UpgradeConfirm=P.UpgradeError=false;
        return true;
    }
    if(P.UpgradeConfirm)
    {
        if(Enter || on(pay))
        {
            P.UpgradeError=!G.commitInstalled(P.Life);
            if(!P.UpgradeError)
            {
                P.UpgradePlan=P.UpgradeChoice=Slot=0;
                P.UpgradeConfirm=false;
                P.AppView=0;
            }
        }
        return true;
    }
    const auto View=G.movePreview();
    if(on(G.panelMove.adjusted()?alignPanels:turnRight)) { G.panelMove={}; P.UpgradeError=false; return true; }
    if(Enter || on(action))
    {
        solar::Build Check;
        const bool Adjusting=G.panelMove.adjusted();
        P.UpgradeConfirm=(Adjusting || G.panelMove.offer.valid()) &&
            !solar::pvplan::plan(View).unsafe() && G.previewUpgrade(G.panelMove.offer,Check);
        P.UpgradeError=!P.UpgradeConfirm;
        if(P.UpgradeConfirm && Adjusting)
        {
            // The preview stays frozen until the user edits again.
            G.panelMove.annualKWh[0]=G.adjustmentEnergy(P.Life,false);
            G.panelMove.annualKWh[1]=G.adjustmentEnergy(P.Life,true);
        }
        return true;
    }
    if(G.panelMove.adjusted()) return true; // no paid move on a free draft
    if(Cycle || on(fewerPanels) || on(morePanels))
    {
        Slot=(Slot+View.count+(on(fewerPanels)?-1:1))%View.count;
        G.panelMove={};
        P.UpgradeError=false;
        return true;
    }
    const auto Here=View.panelSite(Slot);
    const int Up=Here==solar::Site::Balcony?0:on(shiftUp)?1:on(shiftDown)?-1:-Vertical;
    const int Across=on(shiftRight)?1:on(shiftLeft)?-1:Side;
    if(Up || Across)
    {
        const auto At=View.panelAnchor(Slot);
        P.UpgradeError=!G.moveInstalled(Slot,At.u+5.*Up*std::cos(View.inclination(At.face)*solar::rad),At.v+5.*Across);
    }
    else if(Rotate || on(turnLeft)) P.UpgradeError=!G.rotateInstalled(Slot);
    else for(int K=0;K<int(solar::Site::Park);++K)
    {
        const auto Site=solar::Site(ChangeSite?(int(Here)+K+1)%int(solar::Site::Park):K);
        if(Site==Here || !(ChangeSite || on(planSite(Site))) ||
           (Site!=View.site && Site!=G.cfg.panelSite(Slot) && Site!=solar::Site::Balcony) ||
           !View.supportsPanelSite(Site)) continue;
        P.UpgradeError=!G.switchInstalled(Slot,Site);
        break;
    }
    return true;
}

inline bool handle(ASolarPawn& P,double Dt,bool Click,float X,float Y,bool Enter,bool Escape,int Move,bool Shop=false,int Adjust=0,
                   bool CycleSlot=false,bool Align=false,bool CycleSite=false,bool Place=false,bool Hold=false,
                   bool SkipDelivery=false)
{
    if(P.AppView!=6) return false;
    auto& G=P.Session;
    if(G.acUpgrade()) return true; // Only the projected grip can start the self-test here.
    const Stage S=G.upgrade.phase;
    const bool Next=Click && action.hit(X,Y);
    const bool Back=(Click && backTo.hit(X,Y)) || (S==Stage::Done && Shop);
    if(S==Stage::Idle)
    {
        P.UpgradeT=0.;
        P.UpgradeTask=0;
        if(P.UpgradePlan==solar::movePanelScreen)
            return moveInput(P,Click,X,Y,Enter,Escape,Move,Adjust,CycleSlot,Align,CycleSite);
        const int N=G.upgradeCount();
        if(P.UpgradeChoice<0 || P.UpgradeChoice>=N)
        {
            G.cancelReplacement();
            P.UpgradeChoice=P.UpgradePlan=P.UpgradePanelSlot=0;
            P.UpgradeConfirm=false;
        }
        if(P.UpgradePlan==placement::screen)
        {
            placement::input(P,Click,X,Y,Hold,Enter || Next,Escape || Back,Move,Adjust,CycleSlot,Align);
            return true;
        }
        if(Escape || Back || (Next && P.UpgradeConfirm))
        {
            if(!P.UpgradeConfirm)
            {
                if(P.UpgradePlan>0)
                {
                    if(P.UpgradePlan==2) G.editPanelPlan();
                    --P.UpgradePlan;
                }
                else {G.cancelReplacement();G.clearUpgradePacks();G.upgrade.swapCatalog=false;P.AppView=0;}
            }
            P.UpgradeConfirm=false;
            P.UpgradeError=false;
            return true;
        }
        if(!N)
        {
            if(Next || Enter) P.AppView=0;
            return Next || Enter;
        }
        auto& I=P.UpgradeChoice;
        const auto Offer=G.upgradeOffer(I);
        const bool Check=Enter || Next || P.UpgradeConfirm;
        const bool Fits=!Check || (Offer.addAC() || Offer.extendAC()?G.acStoreFits(I,&P.Life):
            !Offer.includesMeter() || G.replacementFits(I,&P.Life));
        const bool CanBuy=Fits && canOrder(G,Offer) && (!Offer.addPanel() || P.UpgradePlan==2);
        if(P.UpgradeConfirm)
        {
            if(!CanBuy) P.UpgradeConfirm=false;
            else if(Enter || (Click && pay.hit(X,Y)))
            {
                P.UpgradeError=(Offer.commissionsMeter() && !G.switchUpgradeMeter(I,0)) ||
                    !G.orderUpgrade(I,&P.Life);
                P.UpgradeConfirm=false;
                if(!P.UpgradeError) P.UpgradePlan=P.UpgradePanelSlot=0;
            }
            return true;
        }
        auto on=[&](solarfront::Rect R){return Click && R.hit(X,Y);};
        if(P.UpgradePlan==2)
        {
            if(!Offer.addPanel() || !G.panelPlanConfirmed())
            {
                P.UpgradePlan=Offer.addPanel()?1:0;
                P.UpgradeError=true;
            }
            else if(Enter || Next) {P.UpgradeConfirm=CanBuy;P.UpgradeError=false;}
            return true;
        }
        if(!P.UpgradePlan)
        {
            if(on(meterPick) && Offer.commissionsMeter()) return G.switchUpgradeMeter(I);
            if(Click) for(int J=0,Row=0;J<N;++J)
            {
                if(G.upgradeOffer(J).addAC()!=Offer.addAC()) continue;
                if(on(product(Row++))) {catalog::select(P,J);return true;}
            }
            if(Move!=0) {catalog::select(P,(I+N+(Move>0?1:-1))%N);return true;}
            if(catalog::configure(P,Offer,Click,X,Y,Adjust,CycleSite)) return true;
            if(Offer.includesMeter() && G.cfg.sharedStore<0 && (Place || on(placement::open) || !Fits))
            {
                P.UpgradeError=!G.beginReplacement(I,&P.Life);
                if(G.replacement.active) P.UpgradePlan=placement::screen;
                P.UpgradeDragging=false;
                return true;
            }
        }
        if(Offer.addPanel() && P.UpgradeSpot<0)
        {
            auto& Slot=P.UpgradePanelSlot;
            const int Change=on(fewerPanels)?-1:on(morePanels)?1:P.UpgradePlan?0:Adjust;
            if(Change)
            {
                if(G.setPanelQuantity(Offer.quantity+(Change>0?1:-1)))
                {
                    Slot=std::min(Slot,G.panelQuantity()-1);
                    P.UpgradeError=false;
                }
                return true;
            }
            if(P.UpgradePlan==1)
            {
                for(int J=0;J<int(solar::Site::Park);++J)
                {
                    const auto Site=solar::Site(CycleSite?(int(G.panelSite())+J+1)%int(solar::Site::Park):J);
                    if(!(CycleSite || on(planSite(Site))) || !G.panelSiteAvailable(Site)) continue;
                    if(Site!=G.panelSite())
                    {
                        P.UpgradeError=!G.setPanelSite(Site);
                        if(!P.UpgradeError) Slot=0;
                    }
                    return true;
                }
                for(int J=0;J<Offer.quantity;++J)
                    if(on(planSlot(J)) || CycleSlot)
                    {
                        Slot=CycleSlot?(Slot+1)%Offer.quantity:J;
                        P.UpgradeError=false;
                        return true;
                    }
                const int Up=G.panelSite()==solar::Site::Balcony?0:on(shiftUp)?1:on(shiftDown)?-1:-Move;
                const int Right=on(shiftRight)?1:on(shiftLeft)?-1:Adjust;
                if(Up || Right) P.UpgradeError=!G.movePanel(Slot,Up*5.,Right*5.);
                else if((on(turnLeft) || on(turnRight)) && (G.panelSite()==solar::Site::Garden || G.panelSite()==solar::Site::Flat))
                    P.UpgradeError=!G.turnPanel(Slot,on(turnRight)?1:-1);
                else if(Align || on(alignPanels)) P.UpgradeError=!G.resetPanelPlan();
                else if(Enter || Next)
                {
                    P.UpgradeError=!G.confirmPanelPlan();
                    if(!P.UpgradeError) P.UpgradePlan=2;
                }
                return true;
            }
            if(Enter || Next)
            {
                P.UpgradePlan=1;
                Slot=0;
                P.UpgradeError=false;
                return true;
            }
        }
        if(Enter || Next) {P.UpgradeConfirm=CanBuy;P.UpgradeError=false;return true;}
        return false;
    }

    // The animation is independent of simulated time and the speed multiplier.
    // Never carry unused time or a click across a phase or cable boundary.
    P.UpgradeConfirm=false;
    auto advance=[&]()
    {
        P.UpgradeT=0.;
        if(P.UpgradeTask<lastTask(S,G.upgrade.offer)){
            ++P.UpgradeTask;
            return;
        }
        P.UpgradeError=!G.nextUpgrade(P.Life);
        if(!P.UpgradeError) P.UpgradeTask=0;
        if(!P.UpgradeError && S==Stage::Done) {P.UpgradeChoice=0;P.AppView=Back?6:0;}
    };
    if(S==Stage::Done && (Back || Escape)) {advance();return true;}
    if(P.UpgradeError)
    {
        if(Next || Enter) advance();
        return true;
    }
    const double Duration=taskSeconds(S,G.upgrade.offer,P.UpgradeTask);
    if(Duration>0. && (S==Stage::Delivery || P.UpgradeT>0.))
    {
        if(S==Stage::Delivery && (SkipDelivery || (Click && skipTransport.hit(X,Y))))
        {
            advance();
            return true;
        }
        if(Dt>0. && std::isfinite(Dt))
            P.UpgradeT=std::min(1.,P.UpgradeT+std::min(.25,Dt)/Duration);
        if(P.UpgradeT>=1.-1.e-9) advance();
        return true;
    }
    if(Enter || Next)
    {
        if(Duration>0.) P.UpgradeT=1.e-9;
        else advance();
    }
    return true;
}
}
