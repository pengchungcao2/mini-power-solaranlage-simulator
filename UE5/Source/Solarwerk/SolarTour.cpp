#include "SolarRuntime.h"
#include "SolarFront.h"
#include "SolarLabControls.h"
#include "SolarParkControls.h"
#include "SolarFreightView.h"
#include "UpgradeInput.inl"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "HAL/PlatformMemory.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// -SolarRun=Free -SolarUpgradeTest [-SolarUpgradeKind=Replace|Pack|Anker|Eco|Full|EcoPlus|DockTrio|FlowTrio|Panel|Panel8|StreamAC|FlowAC|FlowACPlus|MaxAC]
// Add -SolarControlsTest to check Vergleichen before each purchase and, with
// -SolarLabTest, the three battery selectors and six calendar buttons.
// Reuse the production hit regions and animation lengths, but never call the
// transaction methods. Every change has to come through the player controller.
struct FSolarUpgradeTour
{
    using Phase=solar::UpgradePhase;
    static constexpr int OrderFrames=1044;
    static constexpr int CompareFrames=249;
    bool Compare=false;
    int Compared=0;
    FString Kind;
    int Orders=0, Completed=0, Choice=-1, Spent=0, Links=0;
    int StartBalance=0, StartDays=0;
    double PV=0., Load=0., Stored=0., Car=0., PreviousT=0.;
    solar::UpgradeOffer Offer;

    solar::V Original[10]{};
    solar::Wire PVLeads[2]{};
    solar::V OriginalUnit{};
    solar::meterchoice::Id ExpectedMeter=solar::meterchoice::Id::Legacy;
    bool MaxAC() const { return Kind==TEXT("MaxAC"); }
    int ACModel() const { return MaxAC()?solar::solarbankMaxAC:Kind==TEXT("StreamAC")?0:Kind==TEXT("FlowAC")?1:Kind==TEXT("FlowACPlus")?2:-1; }
    bool SeparateAC() const { return ACModel()>=0; }
    bool Batch() const { return Kind==TEXT("Panel8"); }
    bool Panel() const { return Kind==TEXT("Panel") || Batch(); }
    int Before() const { return Batch()?10:3; }
    int Quantity() const { return Batch()?8:1; }
    bool Triple() const { return Kind==TEXT("DockTrio") || Kind==TEXT("FlowTrio"); }
    // The three-panel swap needs one more DC reconnection than the two-panel route.
    int Extra() const { return SeparateAC()?80:Panel()?(Batch()?970:340)+FMath::CeilToInt(24.*solar::roofhook::seconds):Orders && InitialUnit()==1?670+(Triple()?55:0):0; }
    int Stride() const { return OrderFrames+(Compare?CompareFrames:0); }
    int Frames() const { return Orders*Stride()+Extra(); }
    int Inspection() const { return Triple()?550:Panel()?338:0; }
    int InitialUnit() const { return Panel() || Triple() || SeparateAC() || Kind==TEXT("Replace") || Kind==TEXT("Full") || Kind==TEXT("EcoPlus") || Kind==TEXT("Eco")?1:2; }
    bool Matches(const solar::UpgradeOffer& Q,int Order) const
    {
        if(MaxAC() && Order==1) return Q.extendAC() && Q.pack==solar::bp7000Pack;
        if(SeparateAC()) return Q.addAC() && Q.acStore==ACModel();
        if(Q.addAC()) return false;
        if(Panel()) return Q.addPanel();
        if(Q.addPanel()) return false;
        if(Triple())
        {
            const bool Stream=Kind==TEXT("FlowTrio");
            const int S=Order/2;
            if(Q.station!=S || Q.unit!=(Stream?16:S==1?4:2)) return false;
            if(Order%2) return Q.expansion() && Q.pack==(Stream?5:S==1?2:1);
            return !Q.expansion() && (S?Q.pair() && Q.dock==(Stream?1:0):!Q.pair());
        }
        if(Kind==TEXT("Full"))
        {
            if(Order==0) return Q.unit==2 && !Q.expansion() && !Q.pair();
            if(Order==1) return Q.unit==2 && Q.pack==1 && !Q.pair();
            return Q.unit==4 && Q.dock==0;
        }
        if(Kind==TEXT("Pack")) return Q.unit==2 && Q.pack==1 && !Q.pair();
        if(Kind==TEXT("Anker")) return Q.unit==4 && Q.dock==0;
        if(Kind==TEXT("EcoPlus") && Order==2) return Q.unit==16 && Q.pack==5 && !Q.pair();
        if(Kind==TEXT("Eco") || Kind==TEXT("EcoPlus")) return Q.unit==16 && Q.dock==(Order?1:-1) && !Q.expansion();
        return Q.unit==2 && !Q.expansion() && !Q.pair();
    }

    bool ProbeFrame(Phase S,double Progress)
    {
        auto Crossed=[&](double Target){ return PreviousT<Target && Progress>=Target; };
        const bool Capture=S==Phase::Delivery?(Crossed(.53) || Crossed(.83)):
            S==Phase::Reconnect?Crossed(.8):(S==Phase::Place || S==Phase::Unpack) && Crossed(.7);
        PreviousT=Progress;
        return Capture;
    }

    template<class ClickFn,class CheckFn>
    void Play(const ASolarPawn& P,int Age,int Start,ClickFn Click,CheckFn Check)
    {
        if(Age<Start-9 || Age>=Start+Frames()-9) return;
        const int Order=FMath::Max(0,Age-Start+9-Extra())/Stride();
        Start+=Order*Stride()+(Order?Extra():0);
        const int F=Age-Start;
        const auto& G=P.Session;
        const auto& B=G.cfg;
        const auto& U=G.upgrade;
        const auto& L=P.Life;
        auto Press=[&](int At,solarfront::Rect R){ Click(Start+At,int(R.center()),int(R.mid())); };
        auto Expect=[&](int At,bool OK,const TCHAR* Label){ Check(Start+At,OK,Label); };
        auto AtPhase=[&](Phase S){ return P.AppView==6 && U.phase==S && !P.UpgradeError; };
        if(F==0 && !Order)
        {
            if(Panel()) for(int J=0;J<Before();++J) Original[J]=B.center(J);
            if(SeparateAC())
            {
                OriginalUnit=B.unitPos();
                for(int J=0;J<2;++J) PVLeads[J]=B.route(J);
            }
            StartBalance=G.balanceCents;
            StartDays=L.days;
            PV=L.total.pv; Load=L.total.load; Stored=L.stored; Car=L.ev.total.input;
        }
        Expect(0,P.AppView==0 && !L.running && L.currentBuild(B) && U.orders==Order &&
            G.balanceCents==StartBalance-Spent && U.phase==Phase::Idle,TEXT("upgrade-yard"));
        Press(0,solarfront::upgradeLive);
        if(F==8)
        {
            Choice=-1;
            Offer={};
            const int N=G.upgradeCount();
            for(int I=0;I<N;++I)
            {
                const auto Q=G.upgradeOffer(I);
                if(Q.valid() && Matches(Q,Order)) { Choice=I; Offer=Q; break; }
            }
            Expect(8,AtPhase(Phase::Idle) && Choice>=0 && !Offer.locked && Offer.beforeWh==B.storage() &&
                Offer.priceCents-Offer.creditCents==Offer.dueCents && Offer.dueCents<=G.balanceCents,
                TEXT("upgrade-offer"));
        }
        if(Choice<0 || F<8) return;
        if(SeparateAC()) Press(12,solarupgrade::catalog::tab(1));
        Press(24,solarupgrade::product(Offer.addAC()?ACModel():Choice));
        Expect(32,P.UpgradeChoice==Choice && !P.UpgradeConfirm,TEXT("upgrade-selected"));
        if(Panel())
        {
            Press(48,solarupgrade::action);
            Expect(60,P.UpgradePlan==1 && !P.UpgradeConfirm && !G.panelPlanConfirmed() &&
                U.orders==0 && G.balanceCents==StartBalance,TEXT("panel-plan"));
            if(!Batch())
            {
                Press(77,solarfront::shopRight);
                Expect(86,P.ShopYaw>10.,TEXT("panel-orbit"));
                Press(98,solarfront::shopReset);
                Press(118,solarupgrade::planSite(solar::Site::Garden));
                Expect(135,G.panelSite()==solar::Site::Garden && P.ShopYaw==0. && !P.UpgradeError,TEXT("garden"));
                Press(177,solarupgrade::shiftRight);
                Expect(195,G.panelSite()==solar::Site::Garden && !P.UpgradeError && B.count==Before(),TEXT("panel-move"));
            }
            if(Batch())
            {
            // Use the physical +/- controls, including a deliberate correction, before reviewing.
            for(int I=0;I<9;++I)
            {
                const int Next=I<5?2+I:I;
                const int When=82+16*I;
                Press(When,I==5?solarupgrade::fewerPanels:solarupgrade::morePanels);
                if(F==When+6)
                {
                    Offer=G.upgradeOffer(Choice);
                    Expect(When+6,G.panelQuantity()==Next && Offer.addPanel() && Offer.quantity==Next &&
                        Offer.kits==Next && Offer.mountingCents>0 && Offer.priceCents==Offer.dueCents &&
                        Offer.dueCents==Offer.panelCents+Offer.mountingCents+Offer.cableCents+Offer.freightCents &&
                        G.balanceCents==StartBalance && !U.orders && !P.UpgradeConfirm,TEXT("panel-quantity"));
                }
            }
            }
            Press(250,solarupgrade::action);
            if(F==269)
            {
                const auto Q=G.upgradeOffer(Choice);
                UE_LOG(LogTemp,Display,TEXT("SolarPlan site=%d before=%.1fcm planned=%.1fcm qty=%d kits=%d cost=%d spare=%d wp=%d"),
                    int(Q.site),Offer.cableCm,Q.cableCm,int(Q.quantity),int(Q.kits),Q.dueCents,Q.spareInputs,Q.spareWp);
                Expect(269,P.UpgradePlan==2 && !P.UpgradeConfirm && G.panelPlanConfirmed() &&
                    Q.site==(Batch()?B.site:solar::Site::Garden) && Q.cableCm>0. &&
                    (Batch() || Q.cableCm!=Offer.cableCm) && Q.kits==Quantity() &&
                    G.balanceCents==StartBalance && !U.orders,TEXT("panel-quote"));
                Offer=Q;
            }
            if(F<360) return;
            Start+=340;
        }
        if(Compare)
        {
            // A panel order is comparable only after placement and quoting.
            // Leave time for the HUD's actual background forecast to arrive.
            Press(48,solarupgrade::catalog::compare);
            // The comparison opens on the two 3D views with the figures below.
            Expect(61,P.UpgradeComparing && !P.UpgradeConfirm && AtPhase(Phase::Idle),TEXT("upgrade-compare-open"));
            if(Age==Start+111)
            {
                const auto& Test=P.TestBench;
                const bool Paired=P.AppView==8 && P.UpgradeComparing && Test.upgradeView() &&
                    Test.finished() && Test.paused && Test.days==365 && Test.upgradeCents()==Offer.dueCents &&
                    Test.setup(0).count==B.count && Test.setup(1).count==B.count+(Panel()?Quantity():0) &&
                    G.balanceCents==StartBalance-Spent && U.orders==Order && Test.live().year==Test.live(1).year &&
                    (!SeparateAC() || (Test.setup(0).acStore==B.acStore && Test.setup(1).acStore==ACModel() &&
                     Test.setup(1).unit==B.unit && Test.columns[1].wh==Offer.afterWh && Test.renderSource(1)==1));
                Expect(111,Paired,TEXT("upgrade-compare-3d"));
                UE_LOG(LogTemp,Display,TEXT("SolarPreview order=%d dueCents=%d panels=%d/%d wh=%d/%d kWh=%.6f/%.6f euros=%.6f/%.6f"),
                    Order+1,Test.upgradeCents(),Test.setup(0).count,Test.setup(1).count,
                    Test.columns[0].wh,Test.columns[1].wh,Test.columns[0].pv,Test.columns[1].pv,
                    Test.columns[0].saved,Test.columns[1].saved);
            }
            Press(154,solartestui::stats);
            Expect(164,P.AppView==8 && P.LabStats,TEXT("upgrade-compare-chart"));
            Press(183,solartestui::period(0));
            Press(210,solartestui::jumpButton(4));
            Expect(224,P.AppView==8 && P.TestBench.days==1 && P.TestBench.elapsed>=28.*24. &&
                std::abs(P.TestBench.live().hour-P.TestBench.live(1).hour)<1.e-7,TEXT("upgrade-compare-month"));
            Expect(253,P.AppView==8 && P.UpgradeComparing && AtPhase(Phase::Idle),TEXT("upgrade-compare-balance"));
            Press(265,solartestui::origin);
            if(Age==Start+280)
            {
                const bool Same=AtPhase(Phase::Idle) && !P.UpgradeComparing && !P.UpgradeConfirm &&
                    P.UpgradeChoice==Choice && G.upgradeOffer(Choice)==Offer &&
                    U.orders==Order && U.spentCents==Spent && G.balanceCents==StartBalance-Spent &&
                    !L.running && L.days==StartDays && L.total.pv==PV && L.total.load==Load && L.stored==Stored &&
                    L.ev.total.input==Car && (!Panel() || (P.UpgradePlan==2 && G.panelPlanConfirmed()));
                Expect(280,Same,TEXT("upgrade-compare-return"));
                if(Same) ++Compared;
                UE_LOG(LogTemp,Display,TEXT("SolarCompare order=%d dueCents=%d balanceCents=%d unchanged=%d"),
                    Order+1,Offer.dueCents,G.balanceCents,int(Same));
            }
            if(Age<Start+CompareFrames+39) return;
            Start+=CompareFrames;
        }
        const int Time=Age-Start;
        Press(48,solarupgrade::action);
        Expect(54,P.UpgradeComparing && P.UpgradeConfirm && U.orders==Order &&
            G.balanceCents==StartBalance-Spent,TEXT("optimization-before-after"));
        Press(58,solartestui::origin);
        Expect(62,!P.UpgradeComparing && P.UpgradeConfirm && U.orders==Order,TEXT("upgrade-review"));
        Press(66,solarupgrade::action);
        Expect(72,!P.UpgradeConfirm && U.orders==Order && G.balanceCents==StartBalance-Spent,TEXT("upgrade-cancel"));
        Press(84,solarupgrade::action);
        Expect(92,P.UpgradeComparing && P.UpgradeConfirm && P.UpgradeChoice==Choice,TEXT("upgrade-reconfirm"));
        Press(96,solartestui::origin);
        Expect(101,!P.UpgradeComparing && P.UpgradeConfirm && U.orders==Order,TEXT("optimization-review"));
        Press(105,solarupgrade::pay);
        if(Time==113)
        {
            // Checkout resolves the preview's default meter to a specific compatible model.
            // Adding a pack to an existing AC system does not replace its meter.
            ExpectedMeter=Offer.commissionsMeter()?Offer.proposedMeter():B.meterId;
            if(Offer.commissionsMeter()) Offer.meterId=ExpectedMeter;
            Spent+=Offer.dueCents;
        }
        Expect(113,AtPhase(Phase::Mail) && !P.UpgradeConfirm && U.offer==Offer && U.orders==Order+1 &&
            U.spentCents==Spent && G.balanceCents==StartBalance-Spent,TEXT("upgrade-paid-once"));
        Press(198,solarupgrade::action);
        Press(230,solarupgrade::action); // Delivery cannot be skipped by extra clicks.
        Expect(246,AtPhase(Phase::Delivery) && P.UpgradeT>0. && P.UpgradeT<1.,TEXT("upgrade-delivery"));

        // Isolate's walk (task 0) is timed separately. The roof sequence
        // belongs to placement, including the last tile settling back.
        auto Duration=[&](Phase S){ return FMath::CeilToInt(24.*solarupgrade::taskSeconds(S,Offer,1)); };
        int At=198+Duration(Phase::Delivery)+18;
        auto Action=[&](Phase S,const TCHAR* Label,int Linked=0)
        {
            const bool Isolated=S!=Phase::Unpack && S!=Phase::Isolate;
            Expect(At-5,AtPhase(S) && P.UpgradeT==0. && L.isolated==Isolated &&
                U.links==Linked && B.storage()==Offer.beforeWh && (!Panel() || B.count==Before()),Label);
            Press(At,solarupgrade::action);
            Expect(At+6,AtPhase(S) && P.UpgradeT>0. && P.UpgradeT<1.,TEXT("upgrade-animation"));
            At+=Duration(S)+16;
        };
        Action(Phase::Unpack,TEXT("upgrade-unpack"));
        const bool Swap=Offer.includesMeter();
        if(Swap)
        {
            Action(Phase::Isolate,TEXT("walk-to-mount"));
            At+=96-Duration(Phase::Isolate);
        }
        Action(Phase::Isolate,TEXT("upgrade-isolate"));
        if(Swap)
        {
            Action(Phase::Remove,TEXT("unplug-ac"));
            for(int J=0;J<Offer.panels;++J) Action(Phase::Remove,TEXT("unplug-pv"));
            Action(Phase::Remove,TEXT("upgrade-remove"));
        }
        Action(Phase::Place,TEXT("upgrade-place"));
        if(Offer.addAC()) Action(Phase::Place,TEXT("ac-store-meter"));
        if(Swap)
        {
            Action(Phase::Place,TEXT("place-meter"));
            Action(Phase::Place,TEXT("replace-cables"));
        }
        const int Required=Offer.connections();
        for(int I=0;I<Required;++I) Action(Phase::Reconnect,TEXT("upgrade-connect"),I);
        if(Offer.commissionsMeter())
        {
            // The same physical input as commissioning. No confirmation click.
            Expect(At-5,G.acView() && U.links==Required && L.isolated,TEXT("plug-ac"));
            Expect(At+24,G.ac.seated() && !G.ac.tested() && L.isolated,TEXT("swap-ac-test"));
            At+=2*(Duration(Phase::Test)+16);
        }
        else Action(Phase::Test,TEXT("upgrade-test"),Required);
        if(Time==At-5)
        {
            const int S=Offer.station;
            bool Hardware=B.stationUnit(S)==Offer.unit && B.stationPacks(S)==int(Offer.expansion()) &&
                (!Offer.expansion() || B.stationPack(S)==Offer.pack) &&
                (!Offer.pair() || (B.unit==Offer.from && B.dock==Offer.dock && B.paired() && B.acLimitW()==800.));
            if(Panel())
            {
                Hardware=Hardware && B.count==Before()+Quantity() && G.index==B.count && G.links==G.routeCount() &&
                    B.panel==Offer.panel && B.watts()==Offer.watts && Offer.panels==Before() &&
                    Offer.kits==Quantity() && Offer.quantity==Quantity() && Offer.connections()==Quantity();
                for(int J=0;J<Before();++J) Hardware=Hardware && (B.center(J)-Original[J]).size()<.01;
                for(int J=0;J<Quantity();++J) Hardware=Hardware && B.stationFor(Before()+J)==Offer.panelStation(J) && B.panelSite(Before()+J)==Offer.site;
                UE_LOG(LogTemp,Display,TEXT("SolarPanelKits quantity=%d kits=%d rails=%d hooks=%d mid=%d end=%d panel=%d rack=%d cable=%d grams=%d"),
                    int(Offer.quantity),int(Offer.kits),int(Offer.rails),int(Offer.roofHooks),int(Offer.midClamps),int(Offer.endClamps),
                    int(Offer.panelCents),int(Offer.mountingCents),int(Offer.cableCents),int(Offer.grams));
                UE_LOG(LogTemp,Display,TEXT("SolarPanelReuse count=%d wp=%d station=%d port=%d price=%d oldFixed=%d"),
                       int(B.count),int(B.watts()*B.count),int(Offer.station),int(Offer.port),int(Offer.dueCents),int(Hardware));
            }
            if(SeparateAC())
            {
                Hardware=Hardware && B.acStore==ACModel() && B.meterId==ExpectedMeter && B.acStorePositionOK() && !Offer.creditCents &&
                    B.count==2 && B.unit==InitialUnit() && (B.unitPos()-OriginalUnit).size()<.01 && Required==1;
                for(int J=0;J<2 && Hardware;++J)
                {
                    const auto Current=B.route(J);
                    Hardware=Current.valid && PVLeads[J].valid && Current.size>0 && Current.size==PVLeads[J].size;
                    for(int K=0;K<Current.size && Hardware;++K)
                        Hardware=(Current.points[K]-PVLeads[J].points[K]).size()<.01;
                }
                UE_LOG(LogTemp,Display,TEXT("SolarACStore model=%d micro=%d offset=%d wh=%d pvUnchanged=%d meter=%d expected=%d"),
                    B.acStore,B.unit,B.acStoreOffset,int(B.storage()),int(Hardware),int(B.meterId),int(ExpectedMeter));
            }
            if(Triple())
            {
                Hardware=Hardware && B.stationCount()==Order/2+1;
                for(int I=0;I<B.stationCount();++I)
                    Hardware=Hardware && B.stationPacks(I)==int(2*I<Order);
                if(Order==5) Hardware=Hardware && B.storage()==(Kind==TEXT("FlowTrio")?30144:20800);
            }
            UE_LOG(LogTemp,Display,TEXT("SolarStations order=%d main=%d packs=%d/%d/%d wh=%d cost=%d"),Order+1,S+1,B.packs,B.peerPacks,B.thirdPacks,int(B.storage()),Spent);
            Expect(At-5,AtPhase(Phase::Done) && Hardware && B.storage()==Offer.afterWh &&
                U.links==Required && !L.isolated && L.currentBuild(B) && int(U.history.size())==Order+1 &&
                U.history.back()==Offer,TEXT("upgrade-commissioned"));
            Links+=U.links;
        }
        Press(At+60,solarupgrade::action);
        if(Time==At+68)
        {
            const bool OK=P.AppView==0 && U.phase==Phase::Idle && U.orders==Order+1 &&
                G.balanceCents==StartBalance-Spent && U.spentCents==Spent && L.days==StartDays &&
                L.total.pv==PV && L.total.load==Load && L.stored==Stored && L.ev.total.input==Car &&
                L.installed==7 && L.furnishings==1 && !L.running;
            Expect(At+68,OK,TEXT("upgrade-return-ledgers"));
            if(OK) ++Completed;
        }
    }
};

// Optional extension of the existing in-game lab run. All changes below
// come from actual pointer presses. No test-only setup or clock mutation.
struct FSolarLabTour
{
    static constexpr int Frames=708;
    int Added=0,Jumped=0;
    bool Restored=false;
    int Balance=0,Unit=0,Capacity=0,Days=0;
    double Hour=0.,PV=0.,Saved=0.,Stored=0.;
    int Station=0,Family=-1,Quantity=0,Limit=0,Initial=0,EmptyWh=0;
    int BeforeWh[3]{};
    double BeforePV[3]{},BeforeSaved[3]{};
    bool NeedDevice=false;
    struct Destination
    {
        int Y=0,M=0,D=0,Offset=0;
        double H=0.,Elapsed=0.;
        void Set(const solar::Life& L,double Before,int Button)
        {
            Y=L.year; M=L.month; D=L.day; H=L.hour;
            constexpr int Fixed[]={1,3,5,7};
            const int Months=Button==4?1:12;
            const int TargetYear=Y+(M-1+Months)/12,TargetMonth=(M-1+Months)%12+1;
            const int TargetDay=FMath::Min(D,solar::Life::monthLength(TargetYear,TargetMonth));
            // Count individual civil midnights independently of the lab's
            // period arithmetic, including leap days and month-end clamps.
            int N=0;
            do
            {
                if(++D>solar::Life::monthLength(Y,M))
                {
                    D=1;
                    if(++M>12) { M=1; ++Y; }
                }
                ++N;
            }
            while(Button<4?N<Fixed[Button]:Y!=TargetYear || M!=TargetMonth || D!=TargetDay);
            Offset=L.days+N;
            Elapsed=Before+24.*N;
        }
        bool Reached(const solar::TestBench& Bench) const
        {
            if(!Bench.paused || std::abs(Bench.elapsed-Elapsed)>1.e-7) return false;
            for(int I=0;I<3;++I)
            {
                const auto& L=Bench.live(I);
                const auto& R=Bench.columns[I];
                if(L.year!=Y || L.month!=M || L.day!=D || L.days!=Offset || std::abs(L.hour-H)>1.e-7 ||
                   !std::isfinite(R.pv+R.saved+R.demand) || R.pv<0. || R.demand<=0. ||
                   R.pv!=L.total.pv || R.saved!=L.total.euro() ||
                   std::abs(R.demand-R.used-R.imported-R.unmet)>1.e-5) return false;
            }
            return true;
        }
    } Target;
    bool Original(const ASolarPawn& P) const
    {
        const auto& L=P.Life;
        return !L.running && L.days==Days && L.hour==Hour && L.total.pv==PV &&
            L.total.euro()==Saved && L.stored==Stored && P.Session.balanceCents==Balance &&
            P.Session.cfg.unit==Unit && int(P.Session.cfg.storage())==Capacity;
    }

    template<class ClickFn,class CheckFn>
    void Play(const ASolarPawn& P,int Age,int Start,ClickFn Click,CheckFn Check)
    {
        const int F=Age-Start;
        if(F<0 || F>=Frames) return;
        const auto& B=P.TestBench;
        auto Press=[&](int At,solarfront::Rect R){ Click(Start+At,int(R.center()),int(R.mid())); };
        auto Expect=[&](int At,bool OK,const TCHAR* Label){ Check(Start+At,OK,Label); };
        if(!F)
        {
            Balance=P.Session.balanceCents; Unit=P.Session.cfg.unit; Capacity=int(P.Session.cfg.storage());
            Days=P.Life.days; Hour=P.Life.hour; PV=P.Life.total.pv; Saved=P.Life.total.euro(); Stored=P.Life.stored;
        }
        if(F<11) return;
        // End a single day first. The first jump must extend an already
        // completed period without resetting its counters or resuming play.
        Press(20,solartestui::period(0));
        Expect(29,P.AppView==8 && !P.LabAdvanced && !B.demo && B.days==1 && Original(P),TEXT("lab-one-day"));
        Press(39,solartestui::finish);
        Press(52,solartestui::advanced);
        Expect(56,P.LabAdvanced && B.finished() && B.paused,TEXT("lab-advanced-open"));
        Expect(50,B.finished() && B.paused && B.elapsed==24. &&
            B.columns[0].pv==B.columns[1].pv && B.columns[0].pv==B.columns[2].pv,TEXT("lab-identical-day"));
        if(F==50) UE_LOG(LogTemp,Display,TEXT("SolarLabOrigin date=%04d-%02d-%02d hour=%.8f elapsed=%.3f"),
            B.live().year,B.live().month,B.live().day,B.live().hour,B.elapsed);
        for(int I=0;I<3;++I)
        {
            const int At=66+98*I;
            if(F<At-9 || F>At+85) continue;
            if(F==At-9)
            {
                for(int J=0;J<3;++J)
                {
                    BeforeWh[J]=B.columns[J].wh; BeforePV[J]=B.columns[J].pv; BeforeSaved[J]=B.columns[J].saved;
                }
                NeedDevice=!B.canBattery(I);
                Station=NeedDevice?0:FMath::Min(I,B.setup(I).stationCount()-1);
            }
            // HMS must first be exchanged on this copy. In a multi-tower
            // project exercise different physical towers in A, B and C.
            if(NeedDevice) Press(At,solartestui::control(I,1,0));
            else for(int J=0;J<Station;++J) Press(At+15*J,solartestui::station(I));
            if(F==At+21)
            {
                Initial=B.batteryPacks(I,Station);
                Limit=B.batteryLimit(I,Station);
                Expect(At+21,P.LabStation[I]==Station && Limit>0,TEXT("lab-pack-ready"));
            }
            if(F<At+21) continue;
            if(Initial) Press(At+33,solartestui::packCount(I,0,Limit)); // clear the copy only
            if(B.batteryFamilies(I,Station)>1)
            {
                Family=I==1?2:1;
                Press(At+52,solartestui::packType(I,Family));
            }
            else Family=B.batteryPack(I,Station);
            if(F==At+60)
            {
                EmptyWh=B.columns[I].wh;
                Limit=B.batteryLimit(I,Station);
                Quantity=FMath::Min(Limit,Initial+I+1);
                Expect(At+60,!B.batteryPacks(I,Station) && B.batteryPack(I,Station)==Family &&
                    Quantity>0,TEXT("lab-pack-family"));
            }
            if(F<At+60) continue;
            Press(At+74,solartestui::packCount(I,Quantity,Limit));
            if(F==At+85)
            {
                bool OK=B.batteryPacks(I,Station)==Quantity && B.batteryPack(I,Station)==Family &&
                    B.columns[I].wh>EmptyWh && B.columns[I].wh==int(B.setup(I).storage()) &&
                    B.elapsed==24. && B.paused && Original(P);
                for(int J=0;J<3;++J) if(I!=J)
                    OK&=B.columns[J].wh==BeforeWh[J] && B.columns[J].pv==BeforePV[J] && B.columns[J].saved==BeforeSaved[J];
                Expect(At+85,OK,TEXT("lab-pack-independent"));
                if(OK) ++Added;
                UE_LOG(LogTemp,Display,TEXT("SolarLabPack column=%d tower=%d family=%d quantity=%d emptyWh=%d wh=%d independent=%d"),
                    I+1,Station+1,Family,Quantity,EmptyWh,B.columns[I].wh,int(OK));
            }
        }
        for(int I=0;I<6;++I)
        {
            const int At=369+35*I;
            Press(At,solartestui::jumpButton(I));
            if(F==At) Target.Set(B.live(),B.elapsed,I);
            if(F==At+12)
            {
                const bool OK=Target.Reached(B) && !B.finished() && B.speed==3600 && Original(P);
                Expect(At+12,OK,TEXT("lab-calendar-jump"));
                if(OK) ++Jumped;
                const auto& L=B.live();
                UE_LOG(LogTemp,Display,TEXT("SolarLabJump button=%d date=%04d-%02d-%02d hour=%.8f elapsed=%.3f pv=%.5f/%.5f/%.5f saved=%.5f/%.5f/%.5f synced=%d"),
                    I+1,L.year,L.month,L.day,L.hour,B.elapsed,B.columns[0].pv,B.columns[1].pv,B.columns[2].pv,
                    B.columns[0].saved,B.columns[1].saved,B.columns[2].saved,int(OK));
            }
        }
        Press(580,solartestui::stats); // Bilanz
        Press(600,solartestui::home);  // Jahresvergleich
        if(F==600) Target.Set(P.Life,0.,5);
        if(F==623) Expect(623,P.LabStats && B.days==365 && B.finished() &&
            B.intervals()==1 && Target.Reached(B),TEXT("lab-annual-comparison"));
        Press(659,solartestui::origin);
        Press(670,solartestui::advanced);
        Expect(678,!P.LabAdvanced && P.LabStats && B.finished(),TEXT("lab-advanced-close"));
        Press(682,solartestui::system);
        if(F==698)
        {
            Restored=Added==3 && Jumped==6 && !P.LabStats && !P.LabDevice && Original(P);
            for(int I=0;I<3;++I) Restored&=B.columns[I].wh==Capacity && B.columns[I].unit==Unit &&
                B.columns[I].pv==B.columns[0].pv && B.columns[I].saved==B.columns[0].saved && B.renderSource(I)==0;
            Expect(698,Restored,TEXT("lab-originals-restored"));
        }
    }
};

// Opt-in QA player. The Eco run starts with an explicit test entitlement.
// All gameplay uses the local player controller. No save reads or writes.
// -SolarRun=Park (24 fps capture), -SolarProbe -SolarSparse (stills), or
// -SolarTiming (no images). Interact only through the same buttons and keys as
// the player. A fresh tour gets the redemption price, never a funded save.
struct FSolarParkTour
{
    enum Phase { Training, Commission, Saving, Container, Expansion, Settlement };
    Phase Current=Training;
    int Opening=-1, YearsClosed=0;
    double Before=0., Charged=0., Output=0., Sales=0.;
    FString Ledger=TEXT("frame,phase,year,month,fields,cabinets,containers,batch,view,points,spent,revenue,capacity,stored,generated,sold,rssMiB\n");

    static bool Complete(const solar::Game& G)
    {
        const auto& F=G.farm;
        return G.finished() && F.month==12 && F.years>=2 && F.groups==13 && F.cabinets==2 && F.containers==1;
    }

    template<class TapFn,class ClickFn,class CheckFn>
    void Play(const solar::Game& G,int Frame,int A,int Batch,int View,TapFn Tap,ClickFn Click,CheckFn Check)
    {
        const auto& F=G.farm;
        if(A==0)
        {
            if(Opening<0) Opening=Frame;
            if(G.finished())
            {
                Current=Settlement;
                ++YearsClosed;
            }
            else
            {
                Current=F.years==0?Commission:!F.containers?
                    (F.budget>=F.cost(5)+F.cost(3)?Container:Saving):
                    (F.budget>=2.*F.cost(2)?Expansion:Saving);
                Check(0,G.phone && F.month==0 && F.years==YearsClosed && F.years<12 &&
                    F.generated==Output && F.sold==Sales,TEXT("park-rollover"));
            }
            UE_LOG(LogTemp,Display,TEXT("SolarPark phase=%d frame=%d year=%d month=%d groups=%d cabinets=%d containers=%d budget=%.2f sold=%.2f"),
                int(Current),Frame,F.years,F.month,F.groups,F.cabinets,F.containers,F.budget,F.sold);
        }
        // Keep one sample per frame, taking the heavier process memory reading
        // only once per second and at each new management screen.
        const double Memory=A%24==0?double(FPlatformMemory::GetStats().UsedPhysical)/1048576.:0.;
        Ledger+=FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.1f\n"),
            Frame,int(Current),F.years,F.month,F.groups,F.cabinets,F.containers,Batch,View,F.budget,F.spent,F.revenue,
            F.capacity(),F.stored,F.generated,F.sold,Memory);
        auto Hit=[&](int At,solarparkui::Area Button){Click(At,int(Button.center()),int(Button.mid()));};
        auto Buy=[&](int At,int Option,int Qty)
        {
            if(A==At)
            {
                Before=F.budget;
                Charged=F.cost(Option,Qty);
            }
            Hit(At,solarparkui::action(Option));
            Check(At+8,Charged>0. && F.month==0 && F.budget>=0. &&
                std::abs(Before-Charged-F.budget)<.01,TEXT("park-payment"));
        };
        switch(Current)
        {
        case Commission:
            Check(18,G.cfg.park() && G.cfg.count==4 && G.index==4 && G.links==G.routeCount() && G.boxes==4 &&
                G.paid && F.groups==1 && F.cabinets==1 && !F.containers && Batch==1 && View==0,TEXT("park-hand-built"));
            Tap(48,EKeys::B);
            Check(60,Batch==10,TEXT("park-batch"));
            Buy(88,2,10);
            Check(104,F.groups==11 && !F.sold,TEXT("park-fields"));
            // An unaffordable order must neither charge nor advance the month.
            Hit(132,solarparkui::action(2));
            Check(150,F.groups==11 && F.month==0 && std::abs(Before-Charged-F.budget)<.01,TEXT("park-no-credit"));
            Hit(174,solarparkui::quantity(0));
            Tap(200,EKeys::V);
            Check(220,Batch==1 && View==1,TEXT("park-equipment"));
            Buy(250,4,1);
            Check(270,F.cabinets==2 && F.capacity()==430.,TEXT("park-cabinet"));
            Hit(310,solarparkui::view(2));
            Check(336,View==2,TEXT("park-array"));
            Tap(376,EKeys::One);
            Check(394,F.month==1 && F.lastPV>0. && F.lastSold>0. && F.lastRevenue>0.,TEXT("park-month"));
            Hit(430,solarparkui::action(6));
            break;
        case Saving:
            // Weather, location and module power can change how many seasons
            // fund an expansion. Earn the deficit through normal settlements.
            Tap(48,EKeys::Six);
            break;
        case Container:
            Hit(32,solarparkui::view(1));
            Buy(72,3,1);
            Check(92,F.health==1.,TEXT("park-maintenance"));
            Buy(128,5,1);
            Check(148,View==1 && F.containers==1 && F.capacity()==2462.,TEXT("park-container"));
            Hit(206,solarparkui::action(1));
            Check(222,F.month==1 && F.lastRevenue>0.,TEXT("park-dispatch"));
            Tap(270,EKeys::Six);
            break;
        case Expansion:
            Hit(28,solarparkui::view(0));
            Buy(70,2,1);
            Check(90,View==0 && F.groups==12,TEXT("park-twelve"));
            Buy(130,2,1);
            Check(148,F.groups==13 && F.containers==1 && F.cabinets==2,TEXT("park-beyond-twelve"));
            Hit(180,solarparkui::view(2));
            Hit(240,solarparkui::view(0));
            Tap(304,EKeys::Six);
            break;
        case Settlement:
            if(A==16)
            {
                Check(16,G.finished() && F.month==12 && YearsClosed==F.years+1 &&
                    F.generated>Output && F.sold>Sales && F.revenue>0. && F.budget>=0.,TEXT("park-year"));
                Output=F.generated;
                Sales=F.sold;
            }
            if(!Complete(G))
            {
                if(YearsClosed==1) Tap(78,EKeys::Enter);
                else Hit(78,solarparkui::nextYear);
            }
            break;
        case Training: break;
        }
    }
};

struct FSolarTour
{
    bool SettingsTest=false, LanguageTest=false, PlacementTest=false;
    bool LoadTest=false,CityTest=false;
    int CityPicked=-1;
    double OriginalDemand=0.,EditedDemand=0.;
    int ComparisonUnit=-1;
    solar::Anchor BeforeMove{};
    int32 BendLine=-1, BendCount=0;
    double SettingsAt=0.;
    bool Estate=false,Career=false,Probe=false,Failed=false,Closed=false;
    bool Campaign=false, LogicOnly=false, MenuCheck=false;
    bool ArrayCheck=false, Timing=false, PointerTest=false, HouseTest=false, WeatherTest=false, GarageTest=false, RadioTest=false, SongTest=false, Jukebox=false;
    FSolarUpgradeTour Retrofit;
    FSolarLabTour Lab;
    bool LabControls=false,ArchiveVerified=false;
    double ReportStarted=0.;
    FString PreviousReport;
    bool ReportChecked=false;
    // -SolarRun=Free -SolarTiming -SolarMaxPanels=8 (or 20). Share the
    // normal order, installation, lab, save and reload controls.
    int MaxPanels=0;
    bool MaxReady(const solar::Game& G) const
    {
        const auto& B=G.cfg;
        const auto& Q=G.receipt;
        if(!B.solarbankMax() || !B.systemOK() || B.count!=MaxPanels || B.watts()!=500 ||
           B.storage()!=7000. || B.acLimitW()!=4600. || B.pvLimitW()!=10000. || !G.acProfessional() ||
           B.strings()!=(MaxPanels==8?2:3) || Q.schedule.runs!=B.strings() ||
           !B.validMeter() || !Q.hasMeter() || Q.meterModel()!=B.meterId ||
           Q.unit!=B.unit || Q.groups[2]!=solar::devicePrices[solar::solarbankMaxUnit]) return false;
        int Counts[3]{},Ends[3]{};
        for(int I=0;I<B.count;++I)
        {
            const int Pin=G.leadPort(I);
            if(Pin<0 || Pin>=B.strings() || B.inputFor(I)!=Pin) return false;
            ++Counts[Pin];
            if(solar::routing::tail(B,B.lines[I].port)) ++Ends[Pin];
        }
        for(int I=0;I<B.strings();++I)
            if(Counts[I]<3 || Counts[I]>10 || Ends[I]!=1) return false;
        for(int I=0;I<Q.size;++I) if(Q.rows[I].kind==solar::Supply::YBranch) return false;
        return true;
    }
    FSolarParkTour Park;
    double FixedPV=0.,FixedEuro=0.;
    double FrameStart=0.;
    // Save-free real-time endurance pass. It is never active in the public game.
    bool CalendarTest=false, ClockTest=false;
    int CalendarDays=730, FirstDay=-1, NextSample=0, NextAction=0, RoomAction=0;
    bool SnapTest=false, Apartment=false, ParkTest=false, TenStack=false, LabPassTest=false;
    FVector Source=FVector::ZeroVector, Along=FVector::ZeroVector;
    int MacroFrame=-1,ProbeFrom=-1,ProbeTo=-1;
    double BeginTime=0., PreviousPV=0., PreviousUsed=0., LargestResidual=0.;
    FString Durations;
    int Completed=0, LevelStart=0;
    FString Levels=TEXT("level,begin,last,score,boxes,panels,leads,wp,unit,paidCents,acKWh,localKWh,earned,unlocked\n");
    int Frame=-48,Prior=-1,Age=0,Requested=-1,Written=0,Last=-1;
    bool RestoreCheck=false,PickFirst=false,ParkRecovery=false;
    int RestoreWait=0;
    int FirstPanels=0, CrewFrames=0;
    FString Root,Csv;
    FDelegateHandle Handle;
    TArray<FKey> Held;
    void Grab(int32 W,int32 H,const TArray<FColor>& Pixels)
    {
        if(Requested<0 || Failed) return;
        TArray64<uint8> Encoded;
        const FString File=Root/FString::Printf(TEXT("frame-%06d.jpg"),Requested);
        if(Pixels.Num()!=W*H || !FImageUtils::CompressImage(Encoded,TEXT("jpg"),FImageView(Pixels.GetData(),W,H),94) ||
           !FFileHelper::SaveArrayToFile(Encoded,*File)) Failed=true;
        else {++Written; Last=Requested;}
        Requested=-1;
    }
};
bool ASolarPawn::StartTour()
{
    FString Which;
    if(!FParse::Value(FCommandLine::Get(),TEXT("SolarRun="),Which)) return false;
    if(Which==TEXT("Free") && FParse::Param(FCommandLine::Get(),TEXT("SolarParkTest"))) Which=TEXT("Park");
    if(Which!=TEXT("Free") && Which!=TEXT("Career") && Which!=TEXT("Estate") && Which!=TEXT("Campaign") && Which!=TEXT("Park")) return false;
    Tour=MakeShared<FSolarTour>();
    auto& T=*Tour;
    CanSave=false;
    T.Estate=Which==TEXT("Estate");
    T.ParkTest=Which==TEXT("Park");
    if(T.ParkTest) Profile.coins=250; // ephemeral CanSave=false profile for redemption coverage
    T.LabPassTest=Which==TEXT("Free") && FParse::Param(FCommandLine::Get(),TEXT("SolarLabPassTest"));
    if(T.LabPassTest) Profile.coins=20000; // disposable tour wallet, never persisted
    T.Campaign=Which==TEXT("Campaign");
    T.Career=T.Campaign || Which==TEXT("Career");
    if(FParse::Param(FCommandLine::Get(),TEXT("SolarUpgradeTest")))
    {
        auto& U=T.Retrofit;
        if(!FParse::Value(FCommandLine::Get(),TEXT("SolarUpgradeKind="),U.Kind)) U.Kind=TEXT("Replace");
        U.Orders=U.Triple()?6:U.Kind==TEXT("Full") || U.Kind==TEXT("EcoPlus")?3:U.Kind==TEXT("Eco") || U.MaxAC()?2:1;
        if(U.MaxAC()) U.Compare=true;
        if(Which!=TEXT("Free") || (!U.Triple() && !U.Panel() && !U.SeparateAC() && U.Kind!=TEXT("Replace") && U.Kind!=TEXT("Pack") &&
            U.Kind!=TEXT("Anker") && U.Kind!=TEXT("Full") && U.Kind!=TEXT("EcoPlus") && U.Kind!=TEXT("Eco")))
        {
            UE_LOG(LogTemp,Error,TEXT("SolarUpgradeTest requires -SolarRun=Free and -SolarUpgradeKind=Replace|Pack|Anker|Eco|Full|EcoPlus|DockTrio|FlowTrio|Panel|Panel8|StreamAC|FlowAC|FlowACPlus|MaxAC"));
            T.Failed=true;
        }
        else if(U.Kind==TEXT("FlowTrio") || U.Kind==TEXT("Eco") || U.Kind==TEXT("EcoPlus"))
        {
            for(int I=0;I<solar::deviceCount;++I)
                if(!Profile.deviceReady(I)) T.Failed=true;
            UE_LOG(LogTemp,Display,TEXT("SolarUpgradeTest devices available without achievements=%d"),int(!T.Failed));
        }
    }
    T.PointerTest=!T.ParkTest && !T.Career && (T.LabPassTest || FParse::Param(FCommandLine::Get(),TEXT("SolarPointerTour")) ||
        FParse::Param(FCommandLine::Get(),TEXT("SolarTrio")) || FParse::Param(FCommandLine::Get(),TEXT("SolarACTest")));
    if(FParse::Value(FCommandLine::Get(),TEXT("SolarMaxPanels="),T.MaxPanels) &&
       (Which!=TEXT("Free") || T.Retrofit.Orders || !solar::maxbank::accepts(T.MaxPanels)))
    {
        UE_LOG(LogTemp,Error,TEXT("SolarMaxPanels needs -SolarRun=Free, 8 to 20 panels and no SolarUpgradeTest"));
        T.Failed=true;
    }
    T.TenStack=Which==TEXT("Free") && !T.MaxPanels && !T.Retrofit.Orders && FParse::Param(FCommandLine::Get(),TEXT("SolarTen"));
    T.HouseTest=!T.ParkTest && !T.Career && !T.Estate && (T.MaxPanels || T.TenStack || T.Retrofit.Orders || FParse::Param(FCommandLine::Get(),TEXT("SolarHouseTest")));
    T.Apartment=!T.ParkTest && !T.Career && !T.Estate && !T.HouseTest && FParse::Param(FCommandLine::Get(),TEXT("SolarWohnung"));
    T.ArrayCheck=!T.ParkTest && !T.Career && !T.Estate && !T.Apartment && !T.Retrofit.Orders &&
        (T.MaxPanels || T.TenStack || FParse::Param(FCommandLine::Get(),TEXT("SolarArray")));
    T.PlacementTest=Which==TEXT("Free") && FParse::Param(FCommandLine::Get(),TEXT("SolarPlacementTest"));
    T.LoadTest=Which==TEXT("Free") && FParse::Param(FCommandLine::Get(),TEXT("SolarLabLoadCheck"));
    T.CityTest=Which==TEXT("Free") && FParse::Param(FCommandLine::Get(),TEXT("SolarCityCheck"));
    T.PointerTest|=T.PlacementTest || T.LoadTest || T.CityTest;
    T.PointerTest|=T.HouseTest || T.Apartment || T.ArrayCheck;
    T.GarageTest=T.HouseTest && FParse::Param(FCommandLine::Get(),TEXT("SolarGarageTest"));
    T.RadioTest=T.GarageTest && FParse::Param(FCommandLine::Get(),TEXT("SolarRadioTest"));
    T.SongTest=T.RadioTest && FParse::Param(FCommandLine::Get(),TEXT("SolarSongTest"));
    T.Jukebox=T.RadioTest && FParse::Param(FCommandLine::Get(),TEXT("SolarJukeboxTest"));
    T.WeatherTest=T.HouseTest && FParse::Param(FCommandLine::Get(),TEXT("SolarWeatherTest"));
    T.SnapTest=T.PointerTest && FParse::Param(FCommandLine::Get(),TEXT("SolarSnapTest"));
    T.LanguageTest=Which==TEXT("Free") && FParse::Param(FCommandLine::Get(),TEXT("SolarLanguageTest"));
    T.SettingsTest=T.LanguageTest || (Which==TEXT("Free") && FParse::Param(FCommandLine::Get(),TEXT("SolarSettingsTest")));
    TourPointer=T.PointerTest || T.ParkTest || T.SettingsTest;
    TourPoint=FVector2D(-50,-50);
    T.LogicOnly=T.Campaign && FParse::Param(FCommandLine::Get(),TEXT("SolarLogicTest"));
    T.MenuCheck=T.LogicOnly && FParse::Param(FCommandLine::Get(),TEXT("SolarMenuTest"));
    T.Probe=FParse::Param(FCommandLine::Get(),TEXT("SolarProbe"));
    if(T.Probe)
    {
        FParse::Value(FCommandLine::Get(),TEXT("SolarProbeFrom="),T.ProbeFrom);
        FParse::Value(FCommandLine::Get(),TEXT("SolarProbeTo="),T.ProbeTo);
    }
    // Benchmark the real viewport with the fixed input timeline but without
    // screenshot readback, JPEG compression or disk I/O in the measured loop.
    T.Timing=!T.LogicOnly && !T.Probe && FParse::Param(FCommandLine::Get(),TEXT("SolarTiming"));
    // Provide completed, unmodified game saves in Tours/RestoreQA, with
    // slot 10 the newest and slot 1 a different array. Start on the very
    // first input tick, not after the normal cinematic warm-up.
    T.ParkRecovery=Which==TEXT("Free") && T.Timing && FParse::Param(FCommandLine::Get(),TEXT("SolarParkRecoveryCheck"));
    T.RestoreCheck=T.ParkRecovery || (Which==TEXT("Free") && (T.Timing || T.Probe) &&
        FParse::Param(FCommandLine::Get(),TEXT("SolarRestoreCheck")));
    if(T.ParkRecovery)
    {
        Save=NewObject<USolarProgress>(this);
        Save->ParkMonth=3;
        Save->ParkRevision=2;
        Profile.restoreEquipment(0,3);
    }
    if(T.RestoreCheck)
    {
        T.PickFirst=FParse::Param(FCommandLine::Get(),TEXT("SolarRestorePick"));
        T.Frame=0;
    }
    T.ClockTest=T.Timing && T.HouseTest && FParse::Param(FCommandLine::Get(),TEXT("SolarClockTest"));
    T.CalendarTest=T.ClockTest || (T.Timing && T.HouseTest && FParse::Param(FCommandLine::Get(),TEXT("SolarCalendarTest")));
    if(FParse::Param(FCommandLine::Get(),TEXT("SolarControlsTest")))
    {
        T.Retrofit.Compare=T.Retrofit.Orders>0;
        T.LabControls=T.HouseTest && !T.CalendarTest && FParse::Param(FCommandLine::Get(),TEXT("SolarLabTest"));
        if(!T.Retrofit.Compare && !T.LabControls)
        {
            UE_LOG(LogTemp,Error,TEXT("SolarControlsTest needs -SolarRun=Free with -SolarUpgradeTest or -SolarHouseTest -SolarLabTest"));
            T.Failed=true;
        }
    }
    if(T.ClockTest)
    {
        int32 RequestedDays=730;
        FParse::Value(FCommandLine::Get(),TEXT("SolarDays="),RequestedDays);
        T.CalendarDays=FMath::Clamp(RequestedDays,90,4380);
    }
    if(T.Timing) T.Durations=TEXT("frame,wall_ms\n");
    T.Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Tours")/
        (Which+(T.LogicOnly?TEXT("-Logic-"):T.Timing?TEXT("-Timing-"):T.Probe?TEXT("-Probe-"):TEXT("-Run-"))+FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"))));
    if(!IFileManager::Get().MakeDirectory(*T.Root,true)) T.Failed=true;
    if(T.ClockTest)
    {
        // Only this isolated process is capped. Set it before the first tick:
        // the engine hands out a time-context snapshot to each actor task.
        if(GEngine) GEngine->SetMaxFPS(24.f);
    }
    else
    {
        FApp::SetUseFixedTimeStep(true);
        FApp::SetFixedDeltaTime(1./24.);
    }
    T.Csv=TEXT("frame,mode,stage,step,arrival,box,module,fixture,job,links,x,y,z,look,pitch,distance,power,days,usedKWh,events,keys,weather,snowLoss,snowWh,meterLan,smartPage\n");
    if(T.Campaign) T.Csv.ReplaceInline(TEXT("frame,mode,"),TEXT("frame,level,"));
    T.Handle=UGameViewportClient::OnScreenshotCaptured().AddSP(Tour.ToSharedRef(),&FSolarTour::Grab);
    UE_LOG(LogTemp,Display,TEXT("SolarTour start %s"),*T.Root);
    return true;
}
void ASolarPawn::TickTour(APlayerController* PC)
{
    using namespace solar;
    auto& T=*Tour;
    if(T.Closed) return;
    if(T.Frame<0) { ++T.Frame; return; }
    if(T.Timing)
    {
        const double Now=FPlatformTime::Seconds();
        const double WallMs=(Now-T.FrameStart)*1000.;
        if(T.Frame) T.Durations+=FString::Printf(TEXT("%d,%.4f\n"),T.Frame-1,WallMs);
        static const double HitchMs=[] { double Limit=50.;
            return (FParse::Value(FCommandLine::Get(),TEXT("SolarHitchMs="),Limit) ||
                FParse::Param(FCommandLine::Get(),TEXT("SolarHitch")))?FMath::Max(1.,Limit):0.; }();
        if(T.Frame && HitchMs>0. && WallMs>=HitchMs)
        {
            // Latest completed counters; GPU samples can lag the CPU frame.
            auto Ms=[](uint32 Cycles){ return FPlatformTime::ToMilliseconds(Cycles); };
            const auto Mem=FPlatformMemory::GetStats();
            UE_LOG(LogTemp,Display,TEXT("SolarHitch frame=%d wallMs=%.3f gameMs=%.3f gameWaitMs=%.3f renderMs=%.3f renderWaitMs=%.3f rhiMs=%.3f gpuLastMs=%.3f presentMs=%.3f rssMiB=%.1f freeMiB=%.1f gcAgo=%d"),
                T.Frame-1,WallMs,Ms(GGameThreadTime),Ms(GGameThreadWaitTime),Ms(GRenderThreadTime),Ms(GRenderThreadWaitTime),
                Ms(GRHIThreadTime),Ms(RHIGetGPUFrameCycles(0)),Ms(GSwapBufferTime),double(Mem.UsedPhysical)/1048576.,
                double(Mem.AvailablePhysical)/1048576.,GLastGCFrame && GLastGCFrame<=GFrameCounter?int(GFrameCounter-GLastGCFrame):-1);
        }
        T.FrameStart=Now;
    }
    const auto& G=Session;
    const auto& B=G.cfg;
    // The full-screen meter interaction blocks movement. Restart the normal
    // aiming / confirmation timer once the player has checked the reading.
    // A commissioned add-on changes the panel index and lead count in place.
    // Keep the ongoing monitoring session on its own timeline.
    const int Id=G.finished()?-100:G.cablePending()?-20-G.bench.phase:
        G.holdingLadder?-4:G.step==Step::Ladder && G.ladderSet?-5:
        int(G.meterPending())*400000000+int(G.step)*10000000+int(G.stage)*1000000+Arrival*100000+G.boxes*10000+G.index*100+G.fastener+G.links+G.rig.cursor*1000+int(G.holdingStone)*500000;
    const bool Change=T.Prior!=Id;
    if(Change)
    {
        T.Age=0; T.Prior=Id;
        UE_LOG(LogTemp,Display,TEXT("SolarTour %04d stage=%d step=%d panel=%d job=%d pos=%.0f/%.0f d=%.1f"),T.Frame,int(G.stage),int(G.step),G.index,G.rig.cursor,G.feet.x,G.feet.y,G.distance());
    }
    const bool DragExercise=T.SnapTest && G.editing && G.stage==Stage::BuildPlan;
    const bool ACExercise=T.PointerTest && FParse::Param(FCommandLine::Get(),TEXT("SolarACTest"));
    const bool TrioIntro=!T.ParkTest && G.step==Step::Select && T.Frame==T.Age &&
        (ACExercise || FParse::Param(FCommandLine::Get(),TEXT("SolarTrio")));
    // Hold the original trio timeline between its equipment and speed checks.
    constexpr int PassStart=224,PassSpan=144,PassGroups=(solar::labModelCount+2)/3;
    constexpr int PassEnd=PassStart+PassSpan*PassGroups;
    const int PassFrames=T.LabPassTest && G.step==Step::Select && T.Frame==T.Age?PassEnd+44:0;
    const int ACFrame=ACExercise && TrioIntro?T.Age-PassFrames-116:-1;
    const int Raw=T.Age-PassFrames-(DragExercise?132:0)-(TrioIntro?410:0)-FMath::Clamp(ACFrame,0,220);
    const bool TwinRoof=T.ArrayCheck && !T.TenStack && FParse::Param(FCommandLine::Get(),TEXT("SolarTwinRoof"));
    const int ArraySize=T.MaxPanels?T.MaxPanels:T.TenStack?10:TwinRoof?8:12;
    const bool RoofDemo=T.ArrayCheck && G.step==Step::Select && FParse::Param(FCommandLine::Get(),TEXT("SolarRoofTest"));
    const bool StudioTest=T.ArrayCheck && FParse::Param(FCommandLine::Get(),TEXT("SolarStudioTest"));
    const bool StudioAngles=StudioTest && FParse::Param(FCommandLine::Get(),TEXT("SolarHouseViews"));
    const bool QuickTest=!RoofDemo && !T.Campaign && FParse::Param(FCommandLine::Get(),TEXT("SolarQuickTest"));
    const bool ShortTest=T.SettingsTest || T.LoadTest || T.CityTest || T.ParkRecovery;
    const int A=ShortTest?T.Frame:Raw-(RoofDemo?FMath::Clamp(Raw-214,0,158+(StudioTest?1528:0)+(StudioAngles?494:0)):0);
    // Play six consecutive contracts. Pause and leave through the normal
    // post-installation UI; only the earned profile selects the next job.
    const int Level=int(B.site);
    const int Preview=T.PointerTest?418:0;
    auto& Retrofit=T.Retrofit;
    const bool LabRun=T.HouseTest && !T.CalendarTest && (T.MaxPanels || Retrofit.MaxAC() || FParse::Param(FCommandLine::Get(),TEXT("SolarLabTest")));
    const bool PhoneRun=LabRun && T.ArrayCheck && FParse::Param(FCommandLine::Get(),TEXT("SolarPhoneTest"));
    const int BackupFrames=PhoneRun && FParse::Param(FCommandLine::Get(),TEXT("SolarBackupDemo"))?208:0;
    const int LabFrames=T.LabControls?FSolarLabTour::Frames:0;
    const int LastAge=LabFrames+BackupFrames+(PhoneRun?1110:0)+(LabRun?620:0)+(T.Campaign?(Level==5?560:320):T.Estate?1820:T.Career?560:T.HouseTest?2100:1100)+Preview+(T.WeatherTest?493:0)+(T.GarageTest?704:0)+Retrofit.Frames()+Retrofit.Inspection();
    const bool CalendarReady=!T.CalendarTest ||
        (T.FirstDay>=0 && Life.days>=T.FirstDay+T.CalendarDays && !Life.faulted && Life.repaired>0);
    const bool EndCard=G.finished() && A>=LastAge && CalendarReady;
    const bool MeterReady=G.smartPage==(B.needsMeter()?4:0);
    const bool InPark=T.ParkTest && (G.step==Step::Manage || G.finished());
    const bool Done=T.ParkTest?(FSolarParkTour::Complete(G) && A>=105):
        EndCard && (!T.Campaign || Level==5) && (T.ReportStarted==0. || T.ReportChecked);
    if(EndCard && T.Campaign)
    {
        const bool Cleared=CareerMode && Level==T.Completed && Level<6 && Profile.best[Level]==G.score() &&
            Profile.unlocked()>=Level+1 && G.paid && MeterReady && Life.active && G.links==G.routeCount() &&
            G.bench.run==G.receipt.schedule.runs && (!B.roof() || G.ladderSet) &&
            G.boxes==4 && Life.total.pv>0. && Life.total.used>0.;
        if(!Cleared) T.Failed=true;
        else
        {
            ++T.Completed;
            T.Levels+=FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.4f,%.4f,%d,%d\n"),
                T.Completed,T.LevelStart,T.Frame-int(Done),G.score(),G.boxes,B.count,G.links,B.watts()*B.count,
                B.unit,G.budgetCents-G.balanceCents,Life.total.pv,Life.total.used,Award,Profile.unlocked());
            T.LevelStart=T.Frame+1;
            UE_LOG(LogTemp,Display,TEXT("SolarCampaign %d / 6   %d points   frame=%d   kWh=%.3f"),T.Completed,G.score(),T.Frame,Life.total.pv);
            if(!FFileHelper::SaveStringToFile(T.Levels,*(T.Root/TEXT("levels.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) T.Failed=true;
        }
    }
    const int FrameLimit=T.CalendarTest?60*(5400+FMath::Max(0,T.CalendarDays-730)*10):T.Campaign?24*1300:T.ParkTest?24*480:Retrofit.Batch()?24*850:T.ArrayCheck?24*600:24*(T.GarageTest?340:300);
    // Tile runs show one manual lift and one batch lift at 24 Hz. Budget
    // both scripted actions, keeping the per-step stall timeout intact.
    const int HookFrames=B.tile()?2*int(std::ceil(24.*solar::roofhook::seconds)):0;
    const int CatalogFrames=T.LabPassTest?PassEnd+44:0;
    // Account for actual one-second crew animations. Only credit the
    // normal timeline, with a finite cap and the same per-step watchdog.
    if(G.crewLeft>0. && T.CrewFrames<24*20) ++T.CrewFrames;
    const int Deadline=FrameLimit+LabFrames+HookFrames+CatalogFrames+Retrofit.Frames()+Retrofit.Inspection()+T.CrewFrames;
    if(T.Requested>=0 || T.Frame>Deadline || (A>440 && G.stage!=Stage::Delivery && !G.finished()))
    {
        UE_LOG(LogTemp,Error,TEXT("SolarTour stalled frame=%d deadline=%d age=%d endAge=%d pending=%d"),T.Frame,Deadline,A,LastAge,T.Requested);
        T.Failed=true;
    }
    // Optional unattended proof uses the same report writer as R in the HUD.
    // It never writes to a save slot.
    if(Done && !T.Failed && (StudioTest || (T.ClockTest && FParse::Param(FCommandLine::Get(),TEXT("SolarClockReport")))))
    {
        ExportReport(true);
        T.Failed=LatestReport.IsEmpty() || IFileManager::Get().FileSize(*LatestReport)<=0 ||
            IFileManager::Get().FileSize(*FPaths::ChangeExtension(LatestReport,TEXT("png")))<=0 ||
            IFileManager::Get().FileSize(*FPaths::ChangeExtension(LatestReport,TEXT("csv")))<=0;
        UE_LOG(LogTemp,Display,TEXT("SolarClockReport day=%d pv=%.5f load=%.5f used=%.5f grid=%.5f saved=%.5f payback=%d minute=%d costCents=%d residual=%.12f"),
            Life.days,Life.total.pv,Life.total.load,Life.total.used,Life.total.gridIn,Life.total.euro(),
            Life.paybackDay,Life.paybackMinute,Life.paybackInvestmentCents,T.LargestResidual);
    }
    if(T.RestoreCheck && T.Frame>=146+T.RestoreWait)
    {
        const bool OK=!T.Failed && !CanSave && AppView==0 && (T.ParkRecovery?
            B.park() && G.step==solar::Step::Manage && G.farm.month==3:
            G.finished() && Life.active);
        const FString Summary=FString::Printf(TEXT("SolarRestoreCheck %s picked=%d frames=%d first=%d final=%d"),
            OK?TEXT("PASS"):TEXT("FAIL"),int(T.PickFirst),T.Frame,T.FirstPanels,B.count);
        UE_LOG(LogTemp,Display,TEXT("%s"),*Summary);
        FFileHelper::SaveStringToFile(T.Csv,*(T.Root/TEXT("input.csv")));
        FFileHelper::SaveStringToFile(Summary,*(T.Root/TEXT("result.txt")));
        if(T.Timing) FFileHelper::SaveStringToFile(T.Durations,*(T.Root/TEXT("timings.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        T.Closed=true;
        UGameViewportClient::OnScreenshotCaptured().Remove(T.Handle);
        FPlatformMisc::RequestExitWithStatus(false,OK?0:8);
        return;
    }
    if(ShortTest && (T.Failed || A>=(T.CityTest?398:246)))
    {
        const bool OK=!T.Failed && !SettingsOpen && !SettingsWriteFailed && !CanSave && Front==Page::Home && AppView==0 &&
            (!(T.LoadTest || T.CityTest) || T.Timing || T.Written>=6);
        const FString Summary=FString::Printf(TEXT("%s %s frames=%d saved=%d"),T.CityTest?TEXT("SolarCityCheck"):T.LoadTest?TEXT("SolarLabLoadCheck"):T.LanguageTest?TEXT("SolarLanguageTest"):TEXT("SolarSettingsTest"),
            OK?TEXT("PASS"):TEXT("FAIL"),T.Frame,T.Written);
        UE_LOG(LogTemp,Display,TEXT("%s"),*Summary);
        FFileHelper::SaveStringToFile(T.Csv,*(T.Root/TEXT("input.csv")));
        FFileHelper::SaveStringToFile(Summary,*(T.Root/TEXT("result.txt")));
        T.Closed=true;
        UGameViewportClient::OnScreenshotCaptured().Remove(T.Handle);
        FPlatformMisc::RequestExitWithStatus(false,OK?0:8);
        return;
    }
    if(!T.RestoreCheck && (Done || T.Failed))
    {
        if(T.ParkTest && !FFileHelper::SaveStringToFile(T.Park.Ledger,*(T.Root/TEXT("park.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) T.Failed=true;
        const bool Operated=T.ParkTest?FSolarParkTour::Complete(G) && T.Park.YearsClosed==G.farm.years+1 && T.Park.Opening>0:
            Life.active && Life.days>0 && Life.total.pv>0. && Life.total.used>0.;
        const bool OK=!T.Failed && G.paid && Operated && MeterReady && G.finished() && G.links==G.routeCount() && G.boxes==4 &&
            G.bench.run==G.receipt.schedule.runs && (!B.roof() || G.ladderSet) &&
            (!T.Estate || (B.count==40 && Life.lastHailDay>0 && Life.lastSnowDay>0 && Life.snowWh>0. && !Life.incident())) &&
            (!Retrofit.Compare || Retrofit.Compared==Retrofit.Orders) && (!T.LabControls || (T.Lab.Restored && T.ArchiveVerified)) &&
            (!Retrofit.MaxAC() || T.ArchiveVerified) &&
            (!T.MaxPanels || (T.ArchiveVerified && T.MaxReady(G))) &&
            Retrofit.Completed==Retrofit.Orders && (!T.Campaign || T.Completed==6) && (T.LogicOnly || T.Timing || (T.Written>0 && (T.Probe || T.Written==T.Frame)));
        FString Report;
        if(T.ParkTest)
        {
            const auto& F=G.farm;
            Report=FString::Printf(TEXT("SolarTour %s mode=Park frames=%d saved=%d score=%d boxes=%d modules=%d leads=%d paid=%d opening=%d years=%d fields=%d panels=%lld cabinets=%d containers=%d capacity=%.1f generated=%.3f sold=%.3f points=%.2f"),
                OK?TEXT("PASS"):TEXT("FAIL"),T.Frame,T.Written,G.score(),G.boxes,B.count,G.links,int(G.paid),T.Park.Opening,T.Park.YearsClosed,
                F.groups,int64(F.groups)*solar::Farm::panelsPerGroup,F.cabinets,F.containers,F.capacity(),F.generated,F.sold,F.budget);
        }
        else Report=FString::Printf(TEXT("SolarTour %s mode=%s frames=%d saved=%d score=%d boxes=%d modules=%d leads=%d paid=%d days=%d solar=%.2f own=%.2f euros=%.2f events=%d repaired=%d stage=%d step=%d target=%.1f pos=(%.1f,%.1f,%.1f) yaw=%.1f pitch=%.1f note=%s"),
            OK?TEXT("PASS"):TEXT("FAIL"),T.Campaign?(T.LogicOnly?TEXT("Campaign-logic"):TEXT("Campaign")):T.Estate?TEXT("Estate"):T.Career?TEXT("Career"):TEXT("Free"),T.Frame,T.Written,G.score(),G.boxes,B.count,G.links,int(G.paid),Life.days,Life.total.pv,Life.total.used,Life.total.euro(),Life.incidents,Life.repaired,int(G.stage),int(G.step),G.distance(),G.feet.x,G.feet.y,G.feet.z,Heading,Elevation,*Notice);
        UE_LOG(LogTemp,Display,TEXT("%s"),*Report);
        if(Retrofit.Orders)
        {
            const FString Detail=FString::Printf(TEXT("SolarUpgradeTest %s kind=%s orders=%d completed=%d unit=%d pack=%d peer=%d dock=%d storageWh=%d links=%d spentCents=%d balanceCents=%d view=%d phase=%d progress=%.3f"),
                OK?TEXT("PASS"):TEXT("FAIL"),*Retrofit.Kind,G.upgrade.orders,Retrofit.Completed,B.unit,B.pack,
                B.peer,B.dock,int(B.storage()),Retrofit.Links,G.upgrade.spentCents,G.balanceCents,AppView,int(G.upgrade.phase),UpgradeT);
            UE_LOG(LogTemp,Display,TEXT("%s"),*Detail);
            Report+=TEXT("\n")+Detail;
        }
        if(T.MaxPanels)
        {
            const auto Detail=FString::Printf(TEXT("SolarMaxTest %s unit=%d modules=%d wp=%d strings=%d storageWh=%d acW=%d archive=%d"),
                OK?TEXT("PASS"):TEXT("FAIL"),B.unit,B.count,B.count*B.watts(),B.strings(),int(B.storage()),int(B.acLimitW()),int(T.ArchiveVerified));
            UE_LOG(LogTemp,Display,TEXT("%s"),*Detail);
            Report+=TEXT("\n")+Detail;
        }
        if(Retrofit.Compare || T.LabControls)
        {
            const FString Detail=FString::Printf(TEXT("SolarControlsTest %s compared=%d/%d batteries=%d/%d jumps=%d/%d originals=%d archive=%d"),
                OK?TEXT("PASS"):TEXT("FAIL"),Retrofit.Compared,Retrofit.Orders,T.Lab.Added,T.LabControls?3:0,
                T.Lab.Jumped,T.LabControls?6:0,int(T.Lab.Restored),int(T.ArchiveVerified));
            UE_LOG(LogTemp,Display,TEXT("%s"),*Detail);
            Report+=TEXT("\n")+Detail;
        }
        FFileHelper::SaveStringToFile(T.Csv,*(T.Root/TEXT("input.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        if(T.Timing) FFileHelper::SaveStringToFile(T.Durations,*(T.Root/TEXT("timings.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FFileHelper::SaveStringToFile(Report,*(T.Root/TEXT("result.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        T.Closed=true;
        UGameViewportClient::OnScreenshotCaptured().Remove(T.Handle);
        FPlatformMisc::RequestExitWithStatus(false,OK?0:8);
        return;
    }
    const bool UpgradeProbe=T.Probe && Retrofit.Orders && Retrofit.ProbeFrame(G.upgrade.phase,UpgradeT);
    if(UpgradeProbe) UE_LOG(LogTemp,Display,TEXT("SolarUpgradeTest probe frame=%d phase=%d progress=%.3f"),T.Frame,int(G.upgrade.phase),UpgradeT);
    // Optional sparse checks keep the output small while iterating on UI.
    const bool Sparse=T.Probe && FParse::Param(FCommandLine::Get(),TEXT("SolarSparse"));
    const bool Snap=Sparse?(Change || UpgradeProbe || (InPark?A%24==18:!(T.Frame%(RoofDemo || TrioIntro || G.finished()?21:85)))):
        !T.Probe || TrioIntro || RoofDemo || ((T.Apartment || LabRun) && T.Frame<=36) ||
        (Retrofit.Panel() && G.finished() && A>=(T.WeatherTest?2982:2490)+(T.GarageTest?704:0)-80) || Change || UpgradeProbe || !(T.Frame%18);
    // Inspect every pose during a short hand-off without retaining a whole film.
    const bool Detail=T.Probe && T.ProbeFrom>=0 && T.Frame>=T.ProbeFrom && T.Frame<=T.ProbeTo;
    const bool StackProbe=T.TenStack && T.Probe && G.stage==Stage::Unpack && G.boxes==4 && (A==99 || A==129 || A==148);
    const bool ACProbe=T.Probe && (ACFrame==21 || ACFrame==41 || ACFrame==65 || ACFrame==88 ||
        ACFrame==108 || ACFrame==141 || ACFrame==173 || ACFrame==219);
    const int PassOffset=(T.Age-PassStart)%PassSpan;
    const bool PassProbe=T.Probe && PassFrames && (T.Age==40 || T.Age==59 || T.Age==120 ||
        (T.Age>=PassStart && T.Age<PassEnd && (PassOffset==112 || PassOffset==133)));
    const bool BranchTest=T.PointerTest && G.branchView() && FParse::Param(FCommandLine::Get(),TEXT("SolarBranchTest"));
    const bool HookShot=G.placingRoofHook() && T.Probe && T.Frame%6==1;
    if(HookShot)
    {
        const double Time=1.-G.placement;
        const int Visible=Yard->OpenPans.Num();
        if((Time>.07 && Time<.8 && (Visible<=0 || Visible>G.movingHooks)) ||
           (Time>.83 && Visible!=0)) T.Failed=true;
        UE_LOG(LogTemp,Display,TEXT("SolarHook frame=%d t=%.4f hooks=%d pans=%d"),T.Frame,Time,G.movingHooks,Visible);
    }
    const bool TeamShot=T.Probe && G.crewLeft>0. && T.Frame%6==1;
    if(TeamShot) UE_LOG(LogTemp,Display,TEXT("SolarTeam frame=%d t=%.4f part=%d"),T.Frame,1.-G.crewLeft,G.rigging()?int(G.rig.active().type):-1);
    const bool TestShot=T.Probe && (HookShot || TeamShot || (BranchTest && (A==18 || A==32)) ||
        (T.CityTest && (A==11 || A==16 || A==193 || A==207 || A==237 || A==264 || A==281 ||
                        A==333 || A==352 || A==369 || A==381)) ||
        (T.LoadTest && (A==40 || A==49 || A==105 || A==121 || A==133 || A==148 || A==165 || A==206)) ||
        (T.PlacementTest && G.editing && (A==108 || A==201)) ||
        (T.SettingsTest && (A==12 || A==139 || A==177)) ||
        (T.LanguageTest && (A==8 || (A<192 && A%16==15) || A==218 || A==232)));
    if(!T.LogicOnly && !T.Timing && (TestShot || Snap || Detail || StackProbe || ACProbe || PassProbe || (T.Probe && ArrayReveal>0. && (A==6 || A==24 || A==39))))
    {
        T.Requested=T.Frame;
        FScreenshotRequest::RequestScreenshot(T.Root/TEXT("capture.png"),false,false,false);
    }
    TArray<FKey> Next;
    auto Key=[&](FKey K){ Next.AddUnique(K); };
    auto Tap=[&](int At,FKey K){ if(A==At) Key(K); };
    TourPulse=FMath::Max(0.f,TourPulse-.125f);
    auto Click=[&](int At,int X,int Y)
    {
        // Move the save-free replay cursor through the same hit regions the
        // player sees. Finish at the exact input coordinate before pressing.
        // Do not steer a queued press towards the next target on the same frame.
        if(A<At-9 || A>At || Next.Contains(EKeys::LeftMouseButton)) return;
        const FVector2D Goal(X,Y);
        if(TourPoint.X<0.) TourPoint=FVector2D(568.,406.);
        TourPoint+=(Goal-TourPoint)/double(At-A+1);
        if(A==At) { TourPoint=Goal; TourPulse=1.f; Key(EKeys::LeftMouseButton); }
    };
    auto Check=[&](int At,bool Passed,const TCHAR* View)
    {
        if(A!=At) return;
        if(!Passed) T.Failed=true;
        UE_LOG(LogTemp,Display,TEXT("SolarPointer %s %s at frame %d"),View,Passed?TEXT("OK"):TEXT("FAIL"),T.Frame);
    };
    if(T.ParkRecovery)
    {
        const bool Home=Front==Page::Home && G.step==solar::Step::Select && !B.park();
        Check(3,Home,TEXT("reject-newer-park"));
        Check(7,Home,TEXT("reject-overflow-park"));
        if(T.Frame==4)
        {
            Save->ParkRevision=1;
            Save->ParkStored=500.;
            Save->ParkCabinets=1;
        }
        if(T.Frame==8) { Save->ParkRevision=0; Save->ParkMonth=12; }
        Check(11,Home,TEXT("reject-park-month"));
        if(T.Frame==12) Save->ParkMonth=3;
        if(T.Frame==0 || T.Frame==4 || T.Frame==8 || T.Frame==12) Key(EKeys::P);
        if(T.Frame==16 && (!B.park() || G.step!=solar::Step::Manage || G.farm.month!=3)) T.Failed=true;
    }
    else if(T.RestoreCheck)
    {
        // The F9 request is issued on the first frame even on slow media.
        // Count real waiting frames but anchor checks to the completed scan.
        if(T.Frame>0 && StartupRequest && T.RestoreWait<600) ++T.RestoreWait;
        const int F=T.Frame-T.RestoreWait;
        const int Loaded=T.PickFirst?3:1;
        auto Verify=[&](bool OK,const TCHAR* Name)
        {
            if(!OK) T.Failed=true;
            UE_LOG(LogTemp,Display,TEXT("SolarRestore %s %s frame=%d slot=%d panels=%d weather=%d"),
                Name,OK?TEXT("OK"):TEXT("FAIL"),F,ArchiveRow,B.count,WeatherFX);
        };
        if(T.Frame==0)
        {
            Verify(Front==Page::Home && (ArchiveLatest==-2 || (ArchiveLatest==9 && SlotExists[0])),TEXT("home"));
            if(!T.PickFirst) Key(EKeys::LeftShift);
            Key(EKeys::F9);
        }
        if(T.PickFirst && F==2) {Verify(AppView==9,TEXT("picker"));Key(EKeys::One);}
        if(F==Loaded)
        {
            Verify(bArchiveRebuilt && G.finished() && Life.active && AppView==0 &&
                B.count==(T.PickFirst?2:8),TEXT("loaded"));
            T.FirstPanels=B.count;
            Key(EKeys::C);
        }
        if(F==Loaded+1) Verify(WholeHouse,TEXT("responsive"));
        if(F==24 || F==26 || F==28 || F==30) Key(EKeys::W);
        if(F==48)
        {
            Verify(WeatherFX!=0,TEXT("preview"));
            Key(EKeys::F9);
        }
        if(F==50) {Verify(AppView==9,TEXT("slots")); Key(T.PickFirst?EKeys::Zero:EKeys::One);}
        if(F==52 || F==54) Key(EKeys::Enter);
        if(F==54) Verify(ArchiveAction==2 && B.count==T.FirstPanels,TEXT("pinned"));
        if(F==55) Verify(bArchiveRebuilt && AppView==0 && G.finished() && Life.active &&
            B.count!=T.FirstPanels && WeatherFX==0 && !WholeHouse,TEXT("switched"));
        if(F==92) Key(EKeys::F9);
        if(F==94) Key(T.PickFirst?EKeys::One:EKeys::Zero);
        if(F==96 || F==98) Key(EKeys::Enter);
        if(F==99) Verify(bArchiveRebuilt && B.count==T.FirstPanels && WeatherFX==0 && AppView==0,TEXT("restored"));
    }
    else if(T.CityTest)
    {
        // -SolarRun=Free -SolarCityCheck -SolarProbe -SolarSparse
        auto HitCity=[&](int At,solarfront::Rect R){Click(At,int(R.center()),int(R.mid()));};
        HitCity(4,solarfront::entry(0));
        Check(11,Front==Page::Location && !CareerMode,TEXT("city-location"));
        if(A==11)
        {
            using Grid=solarcity::Coordinates;
            bool Mapped=weather::cityCount==1738 && Grid::regional(71.,-11.)==27 &&
                Grid::regional(71.,35.)==72 && Grid::regional(34.,-11.)==1683 && Grid::regional(34.,35.)==1728 &&
                Grid::regional(50.1,-2.000001)==955 && Grid::regional(50.1,-2.)==956 &&
                Grid::regional(51.000001,-2.)==910 && Grid::regional(51.,-2.)==956;
            for(int I=solarcity::presets;I<weather::cityCount && Mapped;++I)
                Mapped=Grid::regional(weather::latitudes[I],weather::longitudes[I])==I;
            Check(A,Mapped,TEXT("city-grid"));
        }
        for(int I=0;I<solarcity::total;++I)
        {
            const int At=14+6*I;
            HitCity(At,solarfront::city);
            Check(At+2,CityChoice>=0 && !CityCoordinates.entering,TEXT("city-open"));
            HitCity(At+3,solarcity::tile(I));
            Check(At+5,CityChoice<0 && B.city==solarcity::id(I),TEXT("city-pick"));
        }
        HitCity(201,solarfront::quickHouse);
        Check(207,Front==Page::Equipment && B.city==26,TEXT("city-equipment"));
        HitCity(211,solarcity::equipment);
        HitCity(218,solarcity::toggle);
        HitCity(222,solarcity::key(9));
        Tap(225,EKeys::Five); Tap(228,EKeys::Zero); Tap(231,EKeys::Tab);
        Tap(234,EKeys::Two);
        Check(237,CityCoordinates.outside && CityCoordinates.station<0,TEXT("city-outside"));
        HitCity(240,solarcity::apply);
        Check(243,CityChoice>=0 && B.city==26,TEXT("city-blocked"));
        HitCity(246,solarcity::input(0));
        HitCity(249,solarcity::key(9));
        Tap(251,EKeys::Comma); Tap(253,EKeys::One);
        HitCity(256,solarcity::input(1));
        Tap(260,EKeys::Hyphen);
        if(A==264)
        {
            // 50.1 N, 2 W is on the west edge of EU 0930 (row 20, col 9).
            T.CityPicked=CityCoordinates.station;
            Check(A,CityCoordinates.entering && T.CityPicked==956 &&
                weather::latitudes[T.CityPicked]==50.5 && weather::longitudes[T.CityPicked]==-1.5 &&
                CityCoordinates.distance>0.,TEXT("city-match"));
            UE_LOG(LogTemp,Display,TEXT("SolarCityCheck id=%d distanceKm=%.3f"),T.CityPicked,CityCoordinates.distance);
        }
        HitCity(272,solarcity::apply);
        Check(281,B.city==T.CityPicked && CityChoice<0 && CityCoordinates.values[0].empty(),TEXT("city-apply"));
        Tap(284,EKeys::Escape);
        Check(289,Front==Page::Location && !SettingsOpen && !G.houseEdit.active && B.city==T.CityPicked,TEXT("city-back"));
        Tap(292,EKeys::Escape);
        Check(298,Front==Page::Home && AppView==0 && !SettingsOpen,TEXT("city-home"));
        HitCity(305,solarfront::entry(3));
        HitCity(315,solartestui::period(0));
        HitCity(321,solartestui::control(1,1,0));
        HitCity(327,solartestui::finish);
        if(A==333)
        {
            T.ComparisonUnit=TestBench.columns[1].unit;
            Check(A,AppView==8 && TestBench.finished() && TestBench.elapsed==24.,TEXT("city-lab"));
        }
        HitCity(340,solartestui::city);
        Check(352,CityChoice>=0 && AppView==8,TEXT("city-lab-open"));
        HitCity(358,solarcity::tile(29));
        Check(369,TestBench.finished() && TestBench.elapsed==24. && TestBench.columns[1].unit==T.ComparisonUnit &&
            TestBench.setup(0).city==26 && TestBench.setup(1).city==26 && TestBench.setup(2).city==26 &&
            B.city==T.CityPicked,TEXT("city-lab-shared"));
        HitCity(372,solartestui::city);
        HitCity(377,solarcity::cancel);
        Check(381,CityChoice<0 && TestBench.city()==26,TEXT("city-lab-cancel"));
        Tap(387,EKeys::Escape);
        Check(394,Front==Page::Home && AppView==0 && !CanSave && B.city==T.CityPicked,TEXT("city-cleanup"));
    }
    else if(T.LoadTest)
    {
        // -SolarRun=Free -SolarLabLoadCheck -SolarProbe -SolarSparse
        // All changes go through the ordinary hit areas and player controller.
        using namespace solartestui;
        auto HitLoad=[&](int At,solarfront::Rect R){Click(At,int(R.center()),int(R.mid()));};
        Click(4,242,int(solarfront::entry(3).mid()));
        Check(12,AppView==8 && TestBench.demo && TestBench.loadCount()==solar::poweredKinds+1,TEXT("loads-entry"));
        HitLoad(18,period(0));
        HitLoad(26,control(1,1,0));
        HitLoad(35,finish);
        if(A==40)
        {
            T.OriginalDemand=TestBench.columns[0].demand;
            T.ComparisonUnit=TestBench.columns[1].unit;
            Check(A,TestBench.finished() && TestBench.days==1 && T.OriginalDemand>0. &&
                T.ComparisonUnit!=TestBench.columns[0].unit,TEXT("loads-baseline"));
        }
        HitLoad(44,household);
        Check(49,LabLoads.open() && LabLoads.pages()==9 && LabLoads.page==0,TEXT("loads-draft"));
        HitLoad(52,loadMode(1,-1));
        HitLoad(60,loadStep(2,0,1));
        HitLoad(68,loadStep(2,1,1));
        HitLoad(76,loadStep(2,2,-1));
        HitLoad(84,loadMode(0,1));
        HitLoad(92,loadStep(0,0,-1));
        HitLoad(100,loadStep(0,2,1));
        Check(105,LabLoads.open() && LabLoads.rows.back().start==1425 && LabLoads.rows.back().end==15 &&
            !TestBench.loadsChanged(),TEXT("loads-midnight"));
        HitLoad(108,loadNext);
        HitLoad(116,loadMode(1,0));
        Check(121,LabLoads.page==1 && LabLoads.index(1)==9 && LabLoads.rows[9].enabled(),TEXT("loads-catalogue"));
        HitLoad(124,loadPage(0));
        Check(133,LabLoads.open() && LabLoads.page==0 && !LabLoads.rows[0].enabled() &&
            LabLoads.rows[1].start==1155 && LabLoads.rows[1].duration()==225,TEXT("loads-clock"));
        HitLoad(138,loadApply);
        if(A==148)
        {
            const auto Vehicle=TestBench.loadAt(TestBench.loadCount()-1);
            bool Shared=!LabLoads.open() && TestBench.finished() && TestBench.loadsChanged() &&
                TestBench.columns[1].unit==T.ComparisonUnit && TestBench.loadAt(9).enabled() &&
                Vehicle.ev && Vehicle.mode==0 && Vehicle.start==1425 && Vehicle.end==15;
            for(int I=0;I<3;++I)
            {
                const auto& Trial=TestBench.live(I);
                Shared=Shared && Trial.apps[0].mode==-1 && Trial.apps[1].startMinute==15 &&
                    Trial.ev.cfg.enabled && std::abs(TestBench.columns[I].demand-T.OriginalDemand)>.001;
            }
            T.EditedDemand=TestBench.columns[0].demand;
            UE_LOG(LogTemp,Display,TEXT("SolarLabLoadCheck demand kWh before=%.5f A=%.5f B=%.5f C=%.5f"),
                T.OriginalDemand,T.EditedDemand,TestBench.columns[1].demand,TestBench.columns[2].demand);
            Check(A,Shared,TEXT("loads-shared-replay"));
        }
        HitLoad(152,household);
        HitLoad(160,loadReset);
        HitLoad(168,loadCancel);
        Check(174,!LabLoads.open() && TestBench.loadsChanged() && TestBench.columns[0].demand==T.EditedDemand,
            TEXT("loads-cancel"));
        HitLoad(182,household);
        HitLoad(190,loadReset);
        HitLoad(198,loadApply);
        Check(206,!TestBench.loadsChanged() && TestBench.finished() &&
            std::abs(TestBench.columns[0].demand-T.OriginalDemand)<1.e-7,TEXT("loads-restore"));
        HitLoad(212,household);
        Tap(220,EKeys::Escape);
        Check(228,!LabLoads.open() && AppView==8,TEXT("loads-escape"));
        Tap(236,EKeys::Escape);
        Check(243,AppView==0 && Front==Page::Home && !LabImages[0] && !CanSave,TEXT("loads-cleanup"));
    }
    else if(T.LanguageTest)
    {
        // Use the ordinary HUD hit targets and the tour's private preferences.
        // Exercise all 12 choices, including pt-PT, then the F10 keyboard path.
        auto HitLanguage=[&](int At,solarfront::Rect R){Click(At,int(R.center()),int(R.mid()));};
        for(int I=0;I<solartext::count;++I)
        {
            const int At=4+I*16,Pick=(I+1)%solartext::count;
            HitLanguage(At,solarsettings::homeLanguageRect());
            Check(At+4,SettingsOpen && LanguageOpen && LanguageDirect,TEXT("language-home"));
            HitLanguage(At+6,solarsettings::languageTile(Pick));
            if(A==At+10)
            {
                const bool Selected=!SettingsOpen && !LanguageOpen && Settings.language==Pick;
                Settings={};
                const bool Reloaded=LoadPreferences();
                Check(A,Selected && Reloaded && !SettingsWriteFailed && Settings.language==Pick,
                    UTF8_TO_TCHAR(solartext::codes[Pick]));
            }
        }
        Tap(198,EKeys::F10);
        HitLanguage(205,solarsettings::languageButton);
        Tap(208,EKeys::Up); Tap(210,EKeys::Left); Tap(212,EKeys::Enter);
        Check(218,SettingsOpen && !LanguageOpen && Settings.language==solartext::index("pl"),TEXT("language-keyboard"));
        Tap(220,EKeys::Escape);
        Tap(225,EKeys::F10);
        HitLanguage(230,solarsettings::languageButton);
        HitLanguage(236,solarsettings::languageTile(0));
        HitLanguage(241,solarsettings::done);
        Check(245,!SettingsOpen && !Settings.language,TEXT("language-restore"));
    }
    else if(T.SettingsTest)
    {
        auto HitSetting=[&](int At,solarfront::Rect R){Click(At,int(R.center()),int(R.mid()));};
        auto ScaleNear=[](float Value){
            const auto* Var=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
            return Var && FMath::Abs(Var->GetFloat()-Value)<.1f;
        };
        HitSetting(4,solarfront::homeGraphics());
        Check(8,SettingsOpen,TEXT("settings-home"));
        HitSetting(9,solarsettings::info);
        Check(11,InfoOpen && SettingsOpen,TEXT("settings-info"));
        Tap(13,EKeys::Escape);
        Check(15,!InfoOpen && SettingsOpen,TEXT("settings-back"));
        Click(16,880,222); Click(28,800,297); Click(40,720,372);
        Check(44,Settings.mainVolume==60 && Settings.effectVolume==40 && Settings.radioVolume==20,TEXT("settings-volume"));
        HitSetting(52,solarsettings::quality(0));
        Check(56,EcoGraphics() && ScaleNear(67.f),TEXT("settings-low"));
        HitSetting(64,solarsettings::scale(1));
        Check(69,Settings.scale==1 && ScaleNear(50.f),TEXT("settings-scale"));
        HitSetting(76,solarsettings::done);
        if(A==81)
        {
            const auto Saved=Settings;
            Settings={};
            const bool Reloaded=LoadPreferences();
            Check(81,!SettingsOpen && Reloaded && Settings==Saved && !SettingsWriteFailed,TEXT("settings-reread"));
        }
        Tap(86,EKeys::F10);
        HitSetting(98,solarsettings::scale(0));
        HitSetting(110,solarsettings::quality(1));
        Check(114,SettingsOpen && Settings.quality==1 && ScaleNear(80.f),TEXT("settings-medium"));
        HitSetting(122,solarsettings::quality(2));
        Check(126,Settings.quality==2 && ScaleNear(100.f),TEXT("settings-high"));
        HitSetting(134,solarsettings::quality(4));
        Check(138,Settings.quality==4 && !Settings.scale && ScaleNear(80.f),TEXT("settings-ultra-auto"));
        HitSetting(140,solarsettings::scale(5));
        Check(142,ScaleNear(120.f),TEXT("settings-ultra-fixed"));
        HitSetting(143,solarsettings::scale(0));
        HitSetting(146,solarsettings::quality(3));
        Check(150,Settings.quality==3 && !GraphicsProfile,TEXT("settings-auto"));
        HitSetting(158,solarsettings::reset);
        Check(162,Settings==solarsettings::Preferences{},TEXT("settings-defaults"));
        Tap(166,EKeys::Escape);
        Check(170,!SettingsOpen && !Paused,TEXT("settings-dismiss"));
        HitSetting(172,solarsettings::homeInfoRect());
        Check(175,InfoOpen && SettingsOpen,TEXT("home-info"));
        Tap(178,EKeys::Enter);
        Check(181,!InfoOpen && !SettingsOpen,TEXT("home-dismiss"));
        HitSetting(182,solarfront::entry(3));
        Check(187,AppView==8 && TestBench.demo,TEXT("settings-lab"));
        Tap(190,EKeys::F10);
        if(A==195) T.SettingsAt=TestBench.elapsed;
        Tap(199,EKeys::E);
        Check(209,SettingsOpen && AppView==8 && TestBench.elapsed==T.SettingsAt,TEXT("settings-freeze"));
        HitSetting(217,solarsettings::close);
        Check(222,!SettingsOpen && AppView==8,TEXT("settings-return"));
        Tap(230,EKeys::Escape);
        Check(241,AppView==0 && !SettingsOpen,TEXT("settings-escape"));
    }
    else if(T.ParkTest && G.step==Step::Select)
    {
        Tap(12,EKeys::P);
        Check(25,Front==Page::Wallet && Item==3 && !Profile.parkReady(),TEXT("park-locked"));
        Tap(37,EKeys::Enter);
        Check(56,Profile.parkReady() && Profile.coins==0,TEXT("park-redeemed"));
        Tap(73,EKeys::Enter);
        Check(91,Front==Page::Equipment && B.park() && B.count==4,TEXT("park-ready"));
        Tap(120,EKeys::Enter);
    }
    else if(PassFrames && T.Age<PassFrames)
    {
        auto When=[&](int Offset){ return A+Offset-T.Age; };
        auto Press=[&](int Offset,solarfront::Rect R){ Click(When(Offset),int(R.center()),int(R.mid())); };
        Press(14,solarfront::entry(2));
        Check(When(25),Front==Page::Wallet && Profile.coins==20000 && !CanSave,TEXT("passes-wallet"));
        Press(32,solarfront::product(4));
        Press(48,solarfront::buy);
        Check(When(59),Profile.coins==10000 && Profile.owns(Career::brandPass) &&
            !Profile.owns(Career::hallPass),TEXT("passes-brands"));
        Press(68,solarfront::buy);
        Check(When(78),Profile.coins==10000,TEXT("passes-no-repeat"));
        Press(90,solarfront::product(5));
        Press(108,solarfront::buy);
        Check(When(120),!Profile.coins && Profile.owns(Career::brandPass) && Profile.owns(Career::hallPass),
            TEXT("passes-hall"));
        Press(138,solarfront::back);
        Check(When(150),Front==Page::Home,TEXT("passes-return"));
        if(T.Age==155)
        {
            // Use this replay's unlocked wallet only, never the player's preferences.
            Library.keys.clear();
            for(int ModelId=0;ModelId<solar::Selection::count();++ModelId) Library.toggle(ModelId,Profile);
        }
        Press(165,solarfront::entry(3));
        Check(When(176),AppView==8 && TestBench.demo && TestBench.panels()==2,TEXT("passes-bench"));
        // A single 500 W module also fits the early 800 Wp DC buffers.
        Press(180,solartestui::less);
        Check(When(186),TestBench.panels()==1,TEXT("passes-small-array"));
        Press(188,solartestui::models);
        Check(When(193),LabPicker.open() && LabPicker.leftPages()>1 &&
            LabList.size==TestBench.choices()-TestBench.firstChoice(),TEXT("passes-list"));
        Press(196,solartestui::chosenModel(5));
        Press(201,solartestui::swapGroup(2));
        Press(206,solartestui::swapModel(0));
        Check(When(211),LabPicker.open() && LabPicker.list.size>5 && LabList.size>5 &&
            LabPicker.list.items[5]!=LabList.items[5],TEXT("passes-draft"));
        Press(213,solartestui::swapCancel);
        Check(When(220),!LabPicker.open() && TestBench.choice(0)==0,TEXT("passes-cancel"));
        if(T.Age>=PassStart && T.Age<PassEnd)
        {
            // Visit all compatible models through the paginated selection.
            // Every click must address the same visible row as a real player.
            int Eligible[labModelCount]{},N=0;
            for(int I=labModelCount-1;I>=0;--I)
                if(solar::TestBench::fitsLabModel(TestBench.originalSetup(),labModels[I])) Eligible[N++]=I;
            const int Group=(T.Age-PassStart)/PassSpan,Start=PassStart+Group*PassSpan;
            const int First=FMath::Min(3*Group,N-3);
            for(int Col=0;First>=0 && Col<3;++Col)
            {
                const int At=Start+Col*33;
                Press(At,solartestui::chooseModel(Col));
                if(T.Age<=At || T.Age>=At+33 || !LabPicker.open()) continue;
                const int EligibleId=Eligible[First+Col];
                int Index=0;
                while(Index<TestBench.choices() && TestBench.option(Index)!=deviceCount+EligibleId) ++Index;
                const int Existing=LabPicker.list.index(Index);
                const int TargetPage=Existing/ComparisonEditor::rows;
                if(Existing>=0 && LabPicker.leftPage!=TargetPage)
                {
                    const auto Arrow=LabPicker.leftPage<TargetPage?solartestui::chosenNext:solartestui::chosenBack;
                    for(int Offset=4;Offset<20;Offset+=4) Press(At+Offset,Arrow);
                }
                else if(Existing>=0) Press(At+20,solartestui::chosenModel(Existing-LabPicker.firstRow()));
                Check(When(At+24),Existing>=0 && LabPicker.slot==Existing,TEXT("passes-page-row"));
                Press(At+26,solartestui::swapApply);
            }
            if(!Group) Press(Start+100,solartestui::finish);
            Press(Start+117,solartestui::advanced);
            if(!Group) Press(Start+124,solartestui::storageCase);
            Press(Start+138,solartestui::advanced);
            if(PassOffset==112 || PassOffset==133)
            {
                bool Matched=AppView==8 && LabDevice && LabAdvanced==(PassOffset==133) && TestBench.finished() && N>=3;
                for(int Col=0;Col<3 && First>=0;++Col)
                {
                    const auto& Model=labModels[Eligible[First+Col]];
                    const auto& Data=TestBench.columns[Col];
                    Matched&=TestBench.setup(Col).labModel()==&Model && TestBench.renderSource(Col)==Col &&
                        Data.ac==(Model.coupling==1?800:FMath::Min(800,Model.ac)) && Data.wh==Model.wh &&
                        Data.pv>0. && (!Model.wh || Data.charge>0.);
                    if(PassOffset==133)
                    {
                        const auto Calibration=solar::storagecycle::forBuild(TestBench.setup(Col));
                        if(Calibration.count)
                            Matched&=TestBench.practice() && Data.cycle.calibrated &&
                                FMath::Abs(Data.cycle.roundTrip-solar::storagecycle::nominalCycle(Calibration))<1.e-8;
                        else if(Model.roundTrip>0.)
                            Matched&=TestBench.practice() && FMath::Abs(Data.cycle.roundTrip-Model.roundTrip*.01)<1.e-8;
                    }
                    if(!Matched)
                    {
                        const auto* Actual=TestBench.setup(Col).labModel();
                        UE_LOG(LogTemp,Warning,TEXT("Lab pass lane %d expected %s saw %s render=%d device=%d finished=%d advanced=%d practice=%d ac=%d Wh=%.1f pv=%.2f charge=%.2f cycle=%.4f"),
                            Col,UTF8_TO_TCHAR(Model.key),Actual?UTF8_TO_TCHAR(Actual->key):TEXT("installed"),
                            TestBench.renderSource(Col),int(LabDevice),int(TestBench.finished()),int(LabAdvanced),int(TestBench.practice()),
                            int(Data.ac),double(Data.wh),double(Data.pv),double(Data.charge),double(Data.cycle.roundTrip));
                    }
                }
                Check(A,Matched,PassOffset==112?TEXT("passes-models-3d"):TEXT("passes-models-energy"));
            }
        }
        Tap(When(PassEnd+9),EKeys::Escape);
        if(T.Age==PassEnd+24) Library=solar::Selection{};
        Check(When(PassEnd+25),Front==Page::Home && AppView==0 && !Profile.coins && !CanSave,TEXT("passes-close"));
    }
    else if(TrioIntro && A<0)
    {
        Click(-398,242,int(solarfront::entry(3).mid()));
        Check(-385,AppView==8 && LabImages[2] && TestBench.columns[0].pv==TestBench.columns[2].pv,TEXT("trio-same"));
        auto Trial=[&](int At,solarfront::Rect R){Click(At,int(R.center()),int(R.mid()));};
        Trial(-375,solartestui::period(3));
        Trial(-355,solartestui::control(1,1,0));
        Trial(-335,solartestui::control(2,1,0));
        Trial(-320,solartestui::control(2,1,0));
        Trial(-305,solartestui::control(1,1,1));
        Check(-297,TestBench.days==365 && TestBench.columns[1].wh>2688 && TestBench.columns[2].wh==5024 && TestBench.columns[0].wh==0,TEXT("trio-swap"));
        const bool CheckE2700=ACExercise && FParse::Param(FCommandLine::Get(),TEXT("SolarE2700Test"));
        if(CheckE2700) Trial(-282,solartestui::control(2,1,0));
        if(ACFrame>=0 && ACFrame<=220)
        {
            auto When=[&](int Offset){return A+Offset-ACFrame;};
            const auto& TrialC=TestBench.columns[2];
            const int ExpectedMax=CheckE2700?1200:2500;
            if(CheckE2700) Trial(When(1),solartestui::control(2,-1,0));
            Check(When(9),TestBench.acMaximum(2)==ExpectedMax && (!CheckE2700 ||
                (TrialC.unit==2 && !TrialC.extraPacks)),TEXT("ac-device-maximum"));
            const bool Peers=AppView==8 && TestBench.columns[0].ac==800 && TestBench.columns[1].ac==800;
            Click(When(12),1334,230);
            Check(When(21),Peers && ACLane==2 && ACStage==0 && ACDraft==800,TEXT("ac-open"));
            Click(When(31),865,365);
            Check(When(41),Peers && ACDraft==ExpectedMax && TrialC.ac==800,TEXT("ac-draft"));
            Click(When(54),890,575);
            Check(When(65),Peers && ACLane==2 && ACStage==1 && TrialC.ac==800 &&
                !TestBench.signedAC(2),TEXT("ac-unsigned"));
            Click(When(78),890,575);
            Check(When(88),Peers && ACLane==2 && ACStage==2 && TrialC.ac==ExpectedMax &&
                TestBench.signedAC(2),TEXT("ac-signed"));
            Click(When(98),890,575);
            Check(When(108),Peers && ACLane<0 && TrialC.ac==ExpectedMax,TEXT("ac-signed-close"));
            Click(When(119),1334,230);
            Click(When(134),560,365);
            Check(When(141),Peers && ACLane==2 && ACDraft==400 && TrialC.ac==ExpectedMax,TEXT("ac-lower-draft"));
            Click(When(149),890,575);
            Check(When(173),Peers && ACLane<0 && TrialC.ac==400 && !TestBench.signedAC(2),TEXT("ac-lowered"));
            Click(When(178),1334,230);
            Click(When(190),710,365);
            Click(When(201),890,575);
            Check(When(219),Peers && ACLane<0 && TrialC.ac==800 && !TestBench.signedAC(2),TEXT("ac-exit"));
        }
        for(int At:{-280,-266,-252}) Trial(At,solartestui::speed);
        Trial(-224,solartestui::system);
        Trial(-193,solartestui::finish);
        Check(-185,TestBench.finished() && TestBench.elapsed==366.*24. && TestBench.columns[0].pv>0. && TestBench.columns[2].saved>TestBench.columns[0].saved,TEXT("trio-year"));
        auto LogCycles=[&](int At)
        {
            if(A!=At) return;
            const auto& R=TestBench.columns;
            UE_LOG(LogTemp,Display,TEXT("SolarPractice enabled=%d hours=%.1f rateB=%.4f rateC=%.4f pv=%.4f/%.4f/%.4f saved=%.4f/%.4f/%.4f"),
                int(TestBench.practice()),TestBench.elapsed,R[1].cycle.roundTrip,R[2].cycle.roundTrip,R[0].pv,R[1].pv,R[2].pv,R[0].saved,R[1].saved,R[2].saved);
        };
        LogCycles(-174);
        Trial(-169,solartestui::advanced);
        Trial(-157,solartestui::storageCase);
        Check(-141,LabAdvanced && TestBench.practice() && TestBench.finished() && TestBench.columns[1].cycle.roundTrip==.833 &&
            TestBench.columns[2].cycle.roundTrip==.735,TEXT("practice-ac"));
        LogCycles(-137);
        Tap(-86,EKeys::P);
        Check(-72,!TestBench.practice() && TestBench.finished(),TEXT("practice-standard"));
        LogCycles(-69);
        Trial(-62,solartestui::advanced);
        Trial(-52,solartestui::stats);
        Trial(-31,solartestui::start);
        Check(-24,!LabAdvanced && LabStats && StartTime.open,TEXT("trio-calendar"));
        Tap(-20,EKeys::Escape); Tap(-9,EKeys::Escape);
        Check(-3,AppView==0 && !LabImages[0] && Front==Page::Home,TEXT("trio-cleanup"));
    }
    else if(G.step==Step::Select)
    {
        if(T.PointerTest)
        {
            if(FParse::Param(FCommandLine::Get(),TEXT("SolarEcoCheck")))
            {
                Tap(1,EKeys::LeftShift); Tap(1,EKeys::F10);
                Check(9,EcoGraphics(),TEXT("graphics-eco"));
                Tap(32,EKeys::LeftShift); Tap(32,EKeys::F10);
                Check(37,!EcoGraphics(),TEXT("graphics-auto"));
            }
            if(T.RadioTest)
            {
                if(T.SongTest)
                {
                    const int Index=Retrofit.Kind==TEXT("FlowTrio")?6:1;
                    Click(5,960,57);
                    Check(13,RadioList,TEXT("music-list"));
                    Click(28,1148,162+Index*46);
                    Check(38,!RadioList && RadioPlaying && RadioSong==Index && !RadioFailed,TEXT("radio-title"));
                    Check(96,RadioLoaded==Index && RadioPlayer!=nullptr,TEXT("radio-ready"));
                }
                else
                {
                    Click(13,1163,57);
                    Check(25,RadioPlaying && !RadioFailed,TEXT("radio-plays"));
                }
            }
            if((T.Apartment || LabRun) && !T.RadioTest)
            {
                Click(10,242,int(solarfront::entry(3).mid()));
                Check(14,AppView==8 && TestBench.demo && TestBench.panels()==2,TEXT("home-test-native"));
                Tap(16,EKeys::Up); Tap(20,EKeys::One); Tap(23,EKeys::E);
                Check(26,AppView==8 && TestBench.panels()==3 && TestBench.days==1,TEXT("home-test-adjust"));
                Tap(28,EKeys::Escape);
                Check(31,AppView==0 && Front==Page::Home && G.step==Step::Select,TEXT("home-test-return"));
            }
            Click(41,216,int(solarfront::entry(2).mid()));
            Check(54,Front==Page::Wallet && Profile.coins==0,TEXT("wallet"));
            Click(101,76,62);
            Check(115,Front==Page::Home,TEXT("title"));
            Click(135,int(solarfront::entry(0).center()),int(solarfront::entry(0).mid()));
            Check(143,Front==Page::Location && !CareerMode,TEXT("free"));
            if(T.WeatherTest)
            {
                Click(148,1171,680); Click(194,1354,680);
                Check(204,B.widthStep==1 && B.depthStep==1,TEXT("custom-footprint"));
            }
            if(T.Apartment)
            {
                const auto Home=solarfront::house(1);
                Click(160,int(Home.center()),int(Home.mid()));
                Check(184,B.style()==4 && B.balcony() && B.count==2,TEXT("apartment"));
            }
            else {Click(160,450,432); Click(180,454,510);}
            Click(208,QuickTest?148:389,664);
            if(QuickTest) Check(212,Front==Page::Equipment && !G.houseEdit.active && !B.design.changed(),TEXT("house-direct"));
            else Check(212,G.houseEdit.active,TEXT("house-planning"));
            if(RoofDemo && A==214)
            {
                const int Time=Raw-214;
                if(Time==7) Key(EKeys::One);
                if(Time==28) Key(EKeys::Two);
                if(Time==48) Key(EKeys::Three);
                if(Time>=60 && Time<=93)
                {
                    const double f=(Time-60)/33.;
                    TourPoint=FVector2D(896.+f*121.,395.+f*45.);
                    Key(EKeys::LeftMouseButton);
                }
                if(Time==116) Check(A,B.items>=2 && B.zones>0 && G.houseEdit.valid(B),TEXT("house-obstacles"));
#include "SolarStudioTour.inl"
            }
            if(!QuickTest && !StudioTest) Tap(216,EKeys::Enter);
            Check(223,Front==Page::Equipment,TEXT("kit"));
            if(!T.Apartment && !T.ArrayCheck) Click(232,T.Estate?86:450,249);
            if(T.Estate) { Tap(243,EKeys::Down); Tap(251,EKeys::End); }
            else if(T.Apartment)
            {
                Check(307,B.unit==0 && !B.needsMeter() && B.balcony(),TEXT("balcony-hms"));
            }
            else if(T.MaxPanels)
            {
                Tap(228,EKeys::Down);
                for(int I=0;I<T.MaxPanels-4;++I) Tap(234+I*4,EKeys::Right);
                const auto Kit=solarfront::stationChoice(T.MaxPanels==8?4:6,T.MaxPanels);
                Click(308,int(Kit.center()),int(Kit.mid()));
                Check(322,B.solarbankMax() && B.count==T.MaxPanels && B.systemOK() &&
                    B.meterId==solar::meterchoice::Id::Solix2,TEXT("max-kit"));
            }
            else if(T.ArrayCheck)
            {
                Tap(228,EKeys::Down);
                for(int I=0;I<ArraySize-4;++I) Tap(234+I*5,EKeys::Right);
                const auto Eco=solarfront::stationChoice(1,ArraySize),Pro=solarfront::stationChoice(0,ArraySize);
                Click(284,int(Eco.center()),int(Eco.mid()));
                Check(294,B.unit==16 && B.stationCount()==1 && B.strings()==4,T.TenStack?TEXT("stream-10"):TwinRoof?TEXT("stream-8"):TEXT("stream-12"));
                Click(306,int(Pro.center()),int(Pro.mid()));
                Check(317,B.unit==4 && B.stationCount()==1 && B.strings()==4,T.TenStack?TEXT("pro4-10"):TwinRoof?TEXT("pro4-8"):TEXT("pro4-12"));
            }
            else if(Retrofit.Batch())
            {
                Tap(243,EKeys::Down);
                for(int I=0;I<6;++I) Tap(251+I*8,EKeys::Right);
                Tap(296,EKeys::Down); Tap(300,EKeys::Down); Tap(304,EKeys::Right); Tap(309,EKeys::Right);
                Check(311,B.unit==8 && B.tile() && B.watts()==480,TEXT("string-inverter"));
            }
            else
            {
                Click(251,91,333); if(!Retrofit.Triple() && !Retrofit.Panel()) Click(268,91,333);
                if(!Retrofit.Orders || Retrofit.InitialUnit()==2) Click(288,442,429);
                if(Retrofit.Orders) Check(307,B.unit==Retrofit.InitialUnit(),TEXT("upgrade-initial-device"));
            }
            Check(312,B.count==(T.Estate?40:T.ArrayCheck?ArraySize:Retrofit.Batch()?10:(Retrofit.Triple() || Retrofit.Panel())?3:2),TEXT("count"));
            Click(340,398,662);
        }
        else if(T.MenuCheck && !T.Completed && A<38)
        {
            Tap(2,EKeys::Up); Tap(5,EKeys::Enter);
            Tap(8,EKeys::Down); Tap(11,EKeys::Enter);
            if(A==15 && (Front!=Page::Wallet || Item!=1 || Profile.coins || Profile.tools || NoticeTime<=0.f)) T.Failed=true;
            Tap(18,EKeys::BackSpace);
            Tap(21,EKeys::Down); Tap(24,EKeys::Enter);
            if(A==27 && (Front!=Page::Location || CareerMode)) T.Failed=true;
            Tap(30,EKeys::BackSpace);
            if(A==35)
            {
                if(Front!=Page::Home || Choice!=0) T.Failed=true;
                UE_LOG(LogTemp,Display,TEXT("SolarMenuTest return and empty-wallet check: %d"),!T.Failed);
            }
        }
        else if(Front==Page::Home)
        {
            if(T.Career) Tap(40,EKeys::Down);
            Tap(58,EKeys::Enter);
        }
        else if(T.Campaign)
        {
            Tap(100,EKeys::Enter);
            Tap(110,EKeys::Down); Tap(119,EKeys::Down); Tap(129,EKeys::Down);
            if(Level==1 || Level==3) { Tap(140,EKeys::Right); Tap(149,EKeys::Right); }
            if(Level==3) { Tap(158,EKeys::Right); Tap(167,EKeys::Right); }
            if(Level==5) Tap(143,EKeys::Right);
            Tap(197,EKeys::Enter);
        }
        else
        {
            if(!T.Career) Tap(64,EKeys::Down);
            Tap(72,EKeys::Down); Tap(80,EKeys::Down); Tap(88,EKeys::Down);
            Tap(96,EKeys::Right); Tap(101,EKeys::Down);
            Tap(108,EKeys::Left); Tap(113,EKeys::Left); Tap(126,EKeys::Enter);
            if(!T.Career) Tap(132,EKeys::Enter);
            if(!T.Career) Tap(139,T.Estate?EKeys::Left:EKeys::Right);
            Tap(147,EKeys::Down);
            if(T.Estate) Tap(154,EKeys::End);
            else if(!T.Career) {Tap(154,EKeys::Left); Tap(162,EKeys::Left);}
            Tap(170,EKeys::Down); Tap(178,EKeys::Down);
            if(!T.Career && !T.Estate) Tap(187,EKeys::Right);
            Tap(211,EKeys::Enter);
        }
    }
    else if(DragExercise && A<0)
    {
        // Replay the same viewport ray used by a real press, drag and release.
        // Use the outside edge of the final row, and never write a pose here.
        const int F=T.Age, K=B.count-1;
        if(F==27)
        {
            const auto v=B.center(K);
            T.Source=FVector(v.x,v.y,v.z);
            const double Radians=B.pitch()*solar::rad;
            T.Along=B.large() ? FVector(std::cos(Radians),0.,std::sin(Radians)) : FVector(0.,1.,0.);
        }
        if(F>=27 && F<=109)
        {
            const bool Out=F<=61;
            // A full ten-wide run has no space for an extra pair of end clamps.
            // Pull into the next vacant row, then return to the original seam.
            const double Pull=B.large() && B.tile()?B.height()+B.rowGap()/std::cos(B.pitch()*solar::rad):39.;
            const double Amount=Out?FMath::Clamp((F-34.)/23.,0.,1.)*Pull:
                Pull-FMath::Clamp((F-75.)/23.,0.,1.)*(Pull-7.);
            FVector2D Place;
            if(PC->ProjectWorldLocationToScreen(T.Source+T.Along*Amount,Place))
            {
                TourPoint=Place;
                if((F>=34 && F<=60)||(F>=74 && F<=100))Key(EKeys::LeftMouseButton);
                if(F==34||F==74)TourPulse=1.f;
            }
        }
        if(F==60||F==100)
            UE_LOG(LogTemp,Display,TEXT("SolarPointer drag goal=%.3f/%.3f got=%.3f/%.3f snapped=%d blocked=%d"),
                PanelMove.wanted.up,PanelMove.wanted.across,B.pose[K].up,B.pose[K].across,int(PanelMove.snapped),int(PanelMove.blocked));
        if(F==36||F==65||F==107)
        {
            const auto v=B.center(K);
            const double Drift=FVector::Distance(FVector(v.x,v.y,v.z),T.Source);
            const bool OK=F==36?(Dragging && G.selected==K):F==65?(Drift>20. && B.layoutOK()):(Drift<.01 && B.layoutOK());
            UE_LOG(LogTemp,Display,TEXT("SolarDrag %s frame=%d part=%d of %d distance=%.3f cm mouse=%.0f/%.0f"),
                OK?TEXT("OK"):TEXT("FAIL"),T.Frame,G.selected+1,B.count,Drift,TourPoint.X,TourPoint.Y);
            if(!OK)T.Failed=true;
        }
    }
    else if(T.PointerTest && G.editing)
    {
        if(B.needsMeter()) Click(12,296,510);
        Click(40,314,254);
        Check(51,G.selected==B.count,TEXT("device"));
        if(TwinRoof || (Retrofit.Panel() && !Retrofit.Batch()))
        {
            const auto Ground=solarfront::unitLocation(1);
            Click(66,int(Ground.center()),int(Ground.mid()));
            Check(84,B.unitAnchor().face==solar::Face::EG,TEXT("indoor-inverter"));
        }
        else if(!T.Estate && !T.ArrayCheck && !Retrofit.Batch() && !T.Apartment) {Tap(66,EKeys::R); Tap(88,EKeys::R);}
        if(T.PlacementTest)
        {
            if(A==90) T.BeforeMove=B.unitAnchor();
            if(A>=91 && A<99) Key(EKeys::Right);
            if(A==106)
            {
                const auto Moved=B.unitAnchor();
                const bool Shifted=FMath::Abs(Moved.v-T.BeforeMove.v)>1. || FMath::Abs(Moved.u-T.BeforeMove.u)>1.;
                UE_LOG(LogTemp,Display,TEXT("SolarPlacement face=%d from=%.1f,%.1f to=%.1f,%.1f valid=%d"),
                    int(Moved.face),T.BeforeMove.u,T.BeforeMove.v,Moved.u,Moved.v,int(B.unitOK()));
                Check(106,Shifted && B.unitOK(),TEXT("device-shift"));
            }
        }
        // Cycling roof positions may leave the inverter beyond the 15 m AC
        // lead. Take the same floor shortcut a player can use before checkout.
        if(A==102 && !T.PlacementTest && !B.acLeadsFit(B.outletAnchor()))
        {
            const auto Ground=solarfront::unitLocation(1);
            Click(102,int(Ground.center()),int(Ground.mid()));
        }
        Click(116,283,449);
        Check(126,G.wiring,TEXT("wire"));
        Click(149,122,446);
        if(T.PlacementTest)
        {
            if(A==159)
            {
                T.BendLine=G.selected; T.BendCount=B.lines[T.BendLine].bends;
            }
            Tap(165,EKeys::E);
            if(A>=176 && A<180) Key(EKeys::Left);
            if(A==198)
            {
                const auto& Wire=B.lines[T.BendLine];
                UE_LOG(LogTemp,Display,TEXT("SolarPlacement line=%d bends=%d->%d length=%.1f valid=%d"),
                    T.BendLine,T.BendCount,Wire.bends,B.wireLength(),int(B.layoutOK()));
                Check(198,Wire.bends>T.BendCount && B.layoutOK() && B.wireLength()>0.,TEXT("wire-bend"));
            }
        }
        Click(207,271,639);
    }
    else if(G.editing)
    {
        if(B.needsMeter()) Tap(12,EKeys::Z);
        Tap(32,EKeys::U);
        if((!T.Career && !T.Estate) || (T.Campaign && Level==5)) {Tap(48,EKeys::R); Tap(62,EKeys::R);}
        Tap(103,EKeys::C); Tap(127,EKeys::O); Tap(160,EKeys::Enter);
    }
    else if(G.stage==Stage::Order && T.PointerTest)
    {
        Click(24,266,326);
        Check(37,OrderDetail==2,TEXT("box"));
        if(T.MaxPanels && A==37) Check(37,T.MaxReady(G),TEXT("max-order"));
        Click(67,1179,315);
        if(B.needsMeter()) Click(96,367,479);
        Click(137,388,648);
    }
    else if(G.stage==Stage::Order) { if(B.needsMeter()) Tap(28,EKeys::Z); Tap(75,EKeys::Enter); }
    else if(Arrival && T.PointerTest)
    {
        if(Arrival==1) Click(34,930,712);
        else Click(56,312,604);
    }
    else if(Arrival==1) Tap(34,EKeys::M);
    else if(Arrival==2) Tap(56,EKeys::Enter);
    else if(G.stage==Stage::Unpack)
    {
        if(G.opening>=G.boxes && A>16)
        {
            if(G.boxes<4) Key(EKeys::E);
            else if(T.HouseTest || T.Apartment)
            {
                Tap(25,EKeys::E);
                Check(27,ReviewingFreight(),TEXT("last-lid-guard"));
                Check(87,!ReviewingFreight() && FreightBox==0 && FreightRow<0,TEXT("four-tray-overview"));
                Tap(110,EKeys::One); Check(127,FreightBox==1,TEXT("modules-view"));
                if(T.TenStack)
                {
                    const auto PanelLine=solarfront::contents(0);
                    Click(131,int(PanelLine.center()),int(PanelLine.mid()));
                    Check(144,FreightBox==1 && FreightRow>=0 && FreightRow<G.receipt.size &&
                        G.receipt.rows[FreightRow].kind==Supply::Panel &&
                        G.receipt.rows[FreightRow].amount==B.count && B.count==10,TEXT("ten-module-stack"));
                }
                Tap(151,EKeys::Two); Check(169,FreightBox==2,TEXT("rack-view"));
                const auto Expected=B.needsMeter()?Supply::SmartMeter:Supply::Device;
                int Rank=0;
                for(int J=0;J<G.receipt.size && G.receipt.rows[J].kind!=Expected;++J)
                    if(solartruck::Parcel(G.receipt.rows[J].kind)==3) ++Rank;
                Tap(188,EKeys::Three); Click(222,221,int(solarfront::contents(Rank).mid()));
                Check(238,FreightBox==3 && FreightRow>=0 && G.receipt.rows[FreightRow].kind==Expected,TEXT("equipment-view"));
                Tap(259,EKeys::F); Check(275,FreightRow<0 && FreightBox==3,TEXT("box-reset"));
                Tap(288,EKeys::Four);
                if(T.ArrayCheck)
                {
                    int ConnectorRank=0;
                    for(int J=0;J<G.receipt.size && G.receipt.rows[J].kind!=Supply::Connector;++J)
                        if(solartruck::Parcel(G.receipt.rows[J].kind)==4) ++ConnectorRank;
                    Click(313,220,int(solarfront::contents(ConnectorRank).mid()));
                    Check(342,FreightBox==4 && FreightRow>=0 && G.receipt.rows[FreightRow].kind==Supply::Connector,TEXT("mc4-view"));
                }
                else
                {
                    Click(313,220,224);
                    Check(342,FreightBox==4 && FreightRow>=0,TEXT("cable-view"));
                }
                Tap(355,EKeys::Zero);
                Click(407,1222,731);
            }
            else if(A>=54) Key(EKeys::E);
            else if(A==32) Key(EKeys::Zero);
        }
    }
    else if(G.stage==Stage::Delivery)
    {
        if(T.PointerTest && T.Estate)
        {
            Tap(42,EKeys::P);
            Check(54,Paused,TEXT("pause"));
            Click(78,720,385);
            Check(93,!Paused,TEXT("resume"));
        }
    }
    else if(G.cablePending())
    {
        if(T.HouseTest && G.bench.phase==CableBench::Tools)
        {
            Click(16,820,510); Tap(24,EKeys::E);
            Check(29,G.bench.die==4 && G.bench.phase==CableBench::Tools,TEXT("cable-tool-guard"));
            Click(44,994,510); Click(61,958,632);
        }
        else if(G.bench.crimping())
        {
            if(A>=14) Key(EKeys::E);
            if(T.HouseTest) Check(20,G.bench.pressure>0.,TEXT("cable-crimp"));
        }
        else if(T.PointerTest) Click(19,966,632);
        else Tap(19,EKeys::E);
    }
    else if(G.meterPending())
    {
        if(T.PointerTest)
        {
            Click(66,883,630); Click(144,889,630); Click(211,892,630); Click(297,749,630);
        }
        else { Tap(66,EKeys::E); Tap(144,EKeys::E); Tap(211,EKeys::E); Tap(297,EKeys::One); }
    }
    else if(G.acView() && !G.acUpgrade())
    {
        Tap(4,EKeys::Enter);
        Check(12,!G.ac.seated() && G.ac.slide==0.,TEXT("ac-no-button"));
        if(T.PointerTest)
        {
            Click(25,485,405);
            if(A>25 && A<=50)
            {
                const double U=double(A-25)/25.;
                TourPoint=FVector2D(485.+312.*U*U*(3.-2.*U),405.);
                Key(EKeys::LeftMouseButton);
            }
        }
        else if(A>=25 && !G.ac.seated()) Key(EKeys::Right);
        Check(42,G.ac.slide>0. && !G.ac.seated(),TEXT("ac-inserting"));
        Check(64,G.ac.seated() && !G.ac.tested(),TEXT("ac-self-test"));
    }
    else if(ShadeResult.visible)
    {
        if(T.PointerTest) Click(130,295,718);
        else Tap(130,EKeys::Enter);
    }
    else if(G.step==Step::Monitor && T.PointerTest) Click(82,295,546+(G.requiredReply()-1)*55);
    else if(G.step==Step::Monitor) Tap(82,G.requiredReply()==1?EKeys::One:G.requiredReply()==2?EKeys::Two:EKeys::Three);
    else if(InPark)
        T.Park.Play(G,T.Frame,A,ParkBatch,ParkView,Tap,Click,Check);
    else if(G.step==Step::Manage)
    {
        if(A==12) Key(EKeys::Two);
        else if(A>=30 && A%14==2) Key(EKeys::One);
    }
    else if(G.finished())
    {
        if(T.PointerTest)
        {
            Check(48,G.phone && ReviewPage==Report::Score,TEXT("score"));
            Click(129,158,626); Check(144,ReviewPage==Report::App,TEXT("app"));
            Click(161,499,545);
            Check(169,!G.review.running && G.meter.hour>23. && G.meter.pv<.001,TEXT("app-night"));
            Click(180,296,552);
            Check(189,G.meter.hour>11. && G.meter.hour<12. && G.meter.pv>0.,TEXT("app-day"));
            Click(199,180,725);
            Click(224,373,628); Check(241,ReviewPage==Report::Months,TEXT("year"));
            Click(306,1132,80);
            Click(323,242,571); Check(334,!G.phone,TEXT("sun"));
            Click(359,293,360); Check(370,!G.review.running,TEXT("scrub"));
            Click(388,407,78); Check(399,G.review.compare,TEXT("comparison"));
            Click(470,232,711); Check(488,G.phone && !G.review.compare,TEXT("return"));
            Click(551,270,506); Check(563,Life.active,TEXT("life"));
            for(const int Frame:{586,604})
                Click(Frame,int(solarfront::rateLive.center()),int(solarfront::rateLive.mid()));
            Check(622,Life.rate==3,TEXT("speed"));
        }
        else { Tap(133,EKeys::S); Tap(168,EKeys::N); Tap(186,EKeys::N); }
        auto LiveKey=[&](int At,FKey K){Tap(At+Preview,K);};
        if(T.HouseTest)
        {
            // Drive the same UI and calendar as the player, with save writes disabled.
            const int DeskSlot=StudioTest?7:6;
            if(StudioTest) Check(623,B.design.custom && B.design.roomWidth==1160 && B.design.roomDepth==1245 && Life.items()==32 && Life.installed==7 && Life.apps[6].floor==Face::OG && B.design.walls.size()==7,TEXT("studio-resident"));
            Click(644,87,752); Check(665,AppView==1,TEXT("home"));
            Click(675,872,687); Check(689,RoomYaw>15.,TEXT("room-orbit"));
            Tap(696,EKeys::Two); Check(707,Life.room.selected==1,TEXT("tv"));
            Click(721,699,685); Check(731,RoomYaw==0.,TEXT("recenter"));
            Tap(735,EKeys::V); Check(750,Life.room.zoom,TEXT("tv-zoom"));
            Tap(817,EKeys::V); Tap(845,EKeys::G);
            Check(857,Life.room.browsing,TEXT("catalogue"));
            Click(891,1241,508); Check(912,Life.room.placing() && Life.room.preview.kind==6,TEXT("desk"));
            Tap(937,EKeys::R);
            if(StudioTest) Check(959,Life.fits(B),TEXT("studio-desk-fit"));
            else Tap(962,EKeys::Right);
            Tap(994,EKeys::E); Check(1007,Life.installed==DeskSlot+1,TEXT("placed"));
            Tap(1038,EKeys::U); Tap(1064,EKeys::F); Tap(1099,EKeys::E);
            Check(1115,Life.apps[DeskSlot].floor==Face::OG && FloorUp && !Life.room.placing(),TEXT("moved-upstairs"));
            Click(1140,1348,373); Check(1157,Life.on(DeskSlot),TEXT("desk-on"));
            Tap(1184,EKeys::N); Check(1200,Life.rate==4,TEXT("10800x"));
            Click(1235,1251,374);
            Click(1273,1364,435);
            Check(1289,Life.apps[DeskSlot].mode==0 && Life.apps[DeskSlot].startMinute==15,TEXT("timer"));
            Tap(1325,EKeys::N); Check(1341,Life.rate==5,TEXT("36000x"));
            if(T.ArrayCheck) { Tap(1354,EKeys::N); Check(1362,Life.rate==6,TEXT("108000x")); }
            Tap(1380,EKeys::G); Click(1416,1320,202); Click(1458,1254,334);
            Check(1473,Life.room.placing() && Life.room.preview.kind==11,TEXT("table"));
            Tap(1502,EKeys::E); Check(1525,Life.furnishings==(StudioTest?26:1),TEXT("furnished"));
            Tap(1574,EKeys::A); Tap(1612,EKeys::Tab);
            Check(1630,AppView==2 && Life.room.page==1 && Life.total.app[DeskSlot]>0.,TEXT("schedule-energy"));
            Tap(1691,EKeys::A); Tap(1745,EKeys::H); Tap(1809,EKeys::F);
            Check(1826,AppView==1 && !FloorUp,TEXT("downstairs"));
            Click(1840,556,688); Click(1860,556,688);
            Check(1881,RoomYaw< -30.,TEXT("orbit-return"));
            Tap(1896,EKeys::H); Click(1948,705,752);
            Tap(2074,EKeys::T); Tap(2450,EKeys::K);
            if(T.ArrayCheck)
            {
                Click(2112,731,671); Check(2160,WholeHouse && LensMix>.99,TEXT("live-house"));
                Click(2190,863,671); Check(2230,YardTop && !WholeHouse,TEXT("live-top"));
                Click(2251,1024,671); Check(2288,YardZoom<.9,TEXT("live-zoom"));
                Click(2364,1113,671); Check(2398,!WholeHouse && !YardTop && YardZoom==1.,TEXT("live-reset"));
            }
            if(T.WeatherTest)
            {
                if(A==2470) { T.FixedPV=Life.total.pv; T.FixedEuro=Life.total.euro(); }
                Click(2490,1278,119); Check(2516,WeatherFX==1,TEXT("clear"));
                Click(2520,1278,119);
                Check(2558,WeatherFX==2 && CloudLevel>.65f && RainLevel==0.f &&
                      Life.weatherHours()==0.,TEXT("cloud-preview"));
                Click(2561,1278,161);
                Check(2567,Life.weatherHours()==24. && Life.weatherTest()==solar::energy::Irradiance::Cloudy &&
                      T.FixedPV==Life.total.pv && T.FixedEuro==Life.total.euro(),TEXT("cloud-test-paused"));
                Click(2570,1278,119); Click(2594,988,117);
                Check(2640,WeatherFX==3 && RainLevel>.95f && Life.weatherHours()==0.,TEXT("rain"));
                Check(2652,WholeHouse && LensMix>.99,TEXT("house-lens"));
                Click(2680,1278,119); Check(2770,WeatherFX==4 && DriftLevel>.85f,TEXT("snow"));
                Tap(2762,EKeys::C); Check(2800,!WholeHouse && LensMix<.01,TEXT("module-lens"));
                Tap(2828,EKeys::H); Check(2850,AppView==1 && FlakeLevel==0.f,TEXT("indoors-dry"));
                Tap(2862,EKeys::H); Tap(2926,EKeys::W);
                Check(2970,WeatherFX==0 && !Life.running && T.FixedPV==Life.total.pv &&
                      T.FixedEuro==Life.total.euro() && DriftLevel==0.f,TEXT("auto-meter-unchanged"));
                if(A==2970) UE_LOG(LogTemp,Display,TEXT("SolarWeather %02d.%02d hour=%.4f W=%.3f kWh=%.8f EUR=%.8f"),
                   Life.day,Life.month,Life.hour,Life.pv,Life.total.pv,Life.total.euro());
            }
            if(T.GarageTest)
            {
                const int S=T.WeatherTest?2982:2490;
                Click(S,836,115); Check(S+21,AppView==5,TEXT("garage"));
                Click(S+39,261,203); Check(S+57,Life.ev.cfg.enabled,TEXT("enable-car"));
                Click(S+82,1309,239); Check(S+92,Life.ev.cfg.mode==EVMode::Solar,TEXT("solar-only"));
                Click(S+129,1298,357); Check(S+153,Life.ev.cfg.phases==3,TEXT("three-phase"));
                Click(S+183,1324,287); Check(S+208,Life.ev.cfg.mode==EVMode::Cheap,TEXT("time-window"));
                Click(S+259,1123,239); Check(S+272,Life.ev.cfg.mode==EVMode::Immediate,TEXT("immediate"));
                Tap(S+285,EKeys::K);
                Tap(S+463,EKeys::K);
                Check(S+482,Life.ev.total.input>0. && Life.ev.total.trips>0,TEXT("drive-recharge"));
                Click(S+501,1114,278); Check(S+521,Life.ev.cfg.mode==EVMode::Reserve,TEXT("guarantee"));
                Click(S+540,1126,359); Check(S+556,Life.ev.cfg.phases==1,TEXT("one-phase"));
                if(T.RadioTest)
                {
                    Tap(S+540,EKeys::F7); Tap(S+558,EKeys::F6);
                    Check(S+568,!RadioPlaying && RadioLevel==2,TEXT("radio-pause"));
                    Tap(S+583,EKeys::F6); Tap(S+606,EKeys::F8);
                    Check(S+617,RadioPlaying && RadioLevel==3,TEXT("radio-resume"));
                }
                if(A==S+623) UE_LOG(LogTemp,Display,TEXT("SolarGarage ac=%.6f pv=%.6f grid=%.6f trips=%d km=%.6f soc=%.6f"),Life.ev.total.input,Life.ev.total.solar,Life.ev.total.grid,Life.ev.total.trips,Life.ev.total.km,Life.ev.soc());
                Tap(S+650,EKeys::G); Check(S+666,AppView==0,TEXT("return-to-yard"));
            }
            const int AfterGarage=(T.WeatherTest?2982:2490)+(T.GarageTest?704:0);
            if(T.Jukebox)
            {
                for(int Track=0;Track<10;++Track)
                {
                    const int TestAt=170+Track*165;
                    Check(TestAt,RadioLoaded==Track && !RadioFailed && RadioPlaying && RadioHead>0,TEXT("radio-ten"));
                    Tap(TestAt+20,EKeys::F5);
                }
                Check(1930,RadioLoaded==0 && RadioPlaying,TEXT("radio-wrap"));
            }
            // Optional tour fixture for a custom house across the truck lane.
            // Keep the paid installation, shade model and every later input live.
            if(Retrofit.Orders && A==AfterGarage-9 &&
               FParse::Param(FCommandLine::Get(),TEXT("SolarBlockedDelivery")))
            {
                auto& Plot=Session.cfg;
                Plot.customEnvironment=true;
                Plot.items=0;
                Plot.decor[Plot.items++]={solar::Item::House,{solar::Face::Ground,-1230.,0.},1,100};
                const bool Full=FParse::Param(FCommandLine::Get(),TEXT("SolarNoCurb"));
                if(Full) for(const double Y:{-2720.,-1050.,1050.,2720.})
                    Plot.decor[Plot.items++]={solar::Item::House,{solar::Face::Ground,-1230.,Y},1,250};
                Life.applyEnvironment(Plot);
                Surroundings->Additions(Session);
                const auto Pad=Retrofit.Offer.valid()?solartruck::UpgradeLanding(Plot,Retrofit.Offer):
                    solartruck::UpgradeLanding(Plot,Retrofit.Panel());
                bool Valid=Pad.pickup && Pad.offsite==Full;
                for(int I=0;I<Plot.items;++I) Valid=Valid && Plot.itemOK(I);
                Check(AfterGarage-9,Valid,TEXT("upgrade-blocked-delivery"));
            }
            if(Retrofit.Orders) Retrofit.Play(*this,A,AfterGarage,Click,Check);
            const int InspectAt=AfterGarage+Retrofit.Frames();
            if(Retrofit.Triple())
            {
                Tap(InspectAt,EKeys::B);
                Check(InspectAt+11,InspectTowers() && B.stationCount()==3 && UpgradeSpot<0,TEXT("inspection-start"));
                for(int S=0;S<3;++S)
                {
                    const int At=InspectAt+30+91*S;
                    const auto R=solarfront::inspectTower(S+1,3);
                    Click(At,int(R.center()),int(R.mid()));
                    if(A>=At+12 && A<At+66) Key(EKeys::Right);
                    Check(At+75,UpgradeSpot==S && UpgradeAngle>20. && B.stationPacks(S)==1 &&
                        G.upgradeOffer(UpgradeChoice).expansion() && G.upgradeOffer(UpgradeChoice).station==S &&
                        G.upgrade.orders==6 && G.balanceCents==Retrofit.StartBalance-Retrofit.Spent,
                        TEXT("inspection-tower"));
                }
                Tap(InspectAt+305,EKeys::Zero);
                Check(InspectAt+325,UpgradeSpot<0 && AppView==6,TEXT("inspection-overview"));
                Click(InspectAt+345,109,69);
                Check(InspectAt+355,AppView==0 && !Life.running && Life.total.pv==Retrofit.PV,TEXT("inspection-exit"));
                Tap(InspectAt+365,EKeys::K);
                Tap(InspectAt+378,EKeys::C);
                Tap(InspectAt+508,EKeys::K);
                Check(InspectAt+525,!Life.running && Life.total.pv>Retrofit.PV && Life.total.load>Retrofit.Load &&
                    Life.currentBuild(B) && Life.days>Retrofit.StartDays,TEXT("trio-live-generation"));
            }
            if(Retrofit.Panel())
            {
                Tap(InspectAt+4,EKeys::K);
                Tap(InspectAt+87,EKeys::T);
                Tap(InspectAt+202,EKeys::BackSpace);
                Tap(InspectAt+264,EKeys::K);
                Check(InspectAt+290,!Life.running && AppView==0 && B.count==Retrofit.Before()+Retrofit.Quantity() && G.links==G.routeCount() &&
                    Life.total.pv>Retrofit.PV && Life.total.load>Retrofit.Load && Life.currentBuild(B) &&
                    Life.days>Retrofit.StartDays,TEXT("added-panel-live"));
            }
            const int AfterUpgrade=InspectAt+Retrofit.Inspection();
            if(LabRun)
            {
                auto Button=[&](int At,solarfront::Rect R){Click(At,int(R.center()),int(R.mid()));};
                Button(AfterUpgrade,solarfront::labLive);
                Check(AfterUpgrade+11,AppView==8,TEXT("bench-in-game"));
                if(T.LabControls) T.Lab.Play(*this,A,AfterUpgrade,Click,Check);
                const int S=AfterUpgrade+LabFrames;
                Tap(S+14,EKeys::Three);
                Tap(S+27,EKeys::E);
                Tap(S+61,EKeys::Escape);
                Check(S+67,AppView==0 && (!T.LabControls || T.Lab.Original(*this)),TEXT("back-to-system"));
                Button(S+80,solarfront::liveTab(3));
                Check(S+87,AppView==7,TEXT("environment"));
                Button(S+95,solarfront::envAdd(0));
                Button(S+110,solarfront::envSize(1));
                Button(S+125,solarfront::envHeight(1));
                Button(S+139,solarfront::envApply);
                Check(S+145,AppView==0,TEXT("environment-applied"));
                if(A==S+146) { T.FixedPV=Life.total.pv; T.FixedEuro=Life.total.euro(); }
                Button(S+156,solarfront::leaveLive);
                Check(S+162,AppView==9,TEXT("archive"));
                Button(S+169,solarfront::archiveWrite(0));
                if(ArchiveAction==1) Button(S+182,solarfront::archiveWrite(0));
                Check(S+192,ArchiveAction==5 && ArchiveRow==0 && SlotExists[0] && !SlotBackup[0],TEXT("archive-written"));
                Tap(S+197,EKeys::Escape);
                // The high-speed run can already have an outstanding service request.
                // Complete it through the phone before asking the clock to jump.
                if(A==S+199 && Life.faulted && !Life.called) Key(EKeys::M);
                if(A==S+201 && AppView==3 && Life.faulted) Key(EKeys::E);
                if(A==S+203 && AppView==3) Key(EKeys::M);
                Tap(S+205,EKeys::O);
                Check(S+209,Life.total.pv>T.FixedPV,TEXT("month-forward"));
                Tap(S+216,EKeys::F9);
                Button(S+230,solarfront::archiveRead(0));
                Check(S+237,AppView==9 && ArchiveRow==0 && ArchiveAction==2 && Life.total.pv>T.FixedPV,TEXT("archive-confirm-read"));
                Button(S+244,solarfront::archiveRead(0));
                Check(S+256,AppView==0 && Life.total.pv==T.FixedPV && Life.total.euro()==T.FixedEuro &&
                      Life.currentBuild(B),TEXT("archive-restored"));
                if(T.LabControls && A==S+256)
                {
                    T.ArchiveVerified=T.Lab.Original(*this) && G.upgrade.orders==Retrofit.Orders &&
                        G.upgrade.spentCents==Retrofit.Spent && !SlotBackup[0];
                    Check(S+256,T.ArchiveVerified,TEXT("archive-retained-equipment"));
                }
                if(T.MaxPanels && A==S+256)
                {
                    T.ArchiveVerified=(!T.LabControls || T.ArchiveVerified) && !SlotBackup[0] &&
                        T.MaxReady(G) && G.links==G.routeCount() && Life.currentBuild(B) &&
                        Life.total.pv==T.FixedPV && Life.total.euro()==T.FixedEuro;
                    Check(S+256,T.ArchiveVerified,TEXT("max-archive"));
                }
                if(Retrofit.MaxAC() && A==S+256)
                {
                    // This is the ordinary in-game readback from Tours/ArchiveQA.
                    const auto& History=G.upgrade.history;
                    const int Expected=solar::acStores[solar::solarbankMaxAC].cents+
                        solar::meterprice::retail(solar::meterchoice::Id::Solix2).cents+solar::storagePacks[solar::bp7000Pack].cents;
                    T.ArchiveVerified=(!T.LabControls || T.ArchiveVerified) && !SlotBackup[0] &&
                        G.upgrade.orders==2 && History.size()==2 && History[0].addAC() && History[1].extendAC() &&
                        !History[0].creditCents && !History[1].creditCents && G.upgrade.spentCents==Expected &&
                        G.balanceCents==Retrofit.StartBalance-Expected && G.receipt.unit==Retrofit.InitialUnit() &&
                        B.solarbankMaxACStore() && B.unit==Retrofit.InitialUnit() && B.count==2 && B.acStorePositionOK() &&
                        B.pack==solar::bp7000Pack && B.packs==1 && B.storage()==14000. && B.validMeter() &&
                        B.meterId==History[0].meterId && !B.spec().dcInputW && !B.spec().dcChargeW;
                    UE_LOG(LogTemp,Display,TEXT("SolarMaxACArchive restored=%d micro=%d wh=%d packs=%d spentCents=%d"),
                        int(T.ArchiveVerified),B.unit,int(B.storage()),B.packs,G.upgrade.spentCents);
                    Check(S+256,T.ArchiveVerified,TEXT("max-ac-archive"));
                }
                if(A==S+270)
                {
                    T.PreviousReport=LatestReport;
                    T.ReportStarted=FPlatformTime::Seconds();
                }
                Button(S+270,solarfront::reportLive(false));
                // Check at the original frame or as soon as the worker
                // completes. Keep playing and timing every intervening frame.
                if(A>=S+283 && !T.ReportChecked)
                {
                    const double Elapsed=FPlatformTime::Seconds()-T.ReportStarted;
                    if(!ReportWrite || Elapsed>=5.)
                    {
                        const bool Written=T.ReportStarted>0. && !ReportWrite && !LatestReport.IsEmpty() &&
                            LatestReport!=T.PreviousReport && IFileManager::Get().FileSize(*LatestReport)>0 &&
                            IFileManager::Get().FileSize(*FPaths::ChangeExtension(LatestReport,TEXT("png")))>0 &&
                            IFileManager::Get().FileSize(*FPaths::ChangeExtension(LatestReport,TEXT("csv")))>0;
                        T.ReportChecked=true;
                        UE_LOG(LogTemp,Display,TEXT("SolarReport checkedMs=%.3f pending=%d"),Elapsed*1000.,int32(ReportWrite.IsValid()));
                        Check(A,Written,TEXT("report-on-disk"));
                    }
                }
                Tap(S+292,EKeys::I);
                Check(S+306,AppView==10,TEXT("investment"));
                Tap(S+344,EKeys::I);
                Check(S+355,AppView==0,TEXT("investment-close"));
                if(PhoneRun)
                {
                    // Inspect the restored ledger, including any unresolved event.
                    Click(S+376,int(solarphone::launch.center()),int(solarphone::launch.mid()));
                    Check(S+392,AppView==solarphone::liveView && !PhoneUI.page &&
                          Life.recent.count==FMath::Min(29,Life.days),TEXT("phone-restored"));
                    Click(S+414,216,489);
                    Check(S+430,PhoneUI.period==1 && Life.reading(6).load>0.,TEXT("phone-week"));
                    Click(S+460,298,489);
                    Check(S+476,PhoneUI.period==2 && Life.reading(29).load>0.,TEXT("phone-month"));
                    Click(S+516,380,489);
                    Check(S+531,PhoneUI.period==3 && !Life.running && Life.total.pv==T.FixedPV,TEXT("phone-all"));
                    Click(S+557,441,660);
                    Check(S+572,PhoneUI.page==2,TEXT("phone-devices"));
                    Click(S+592,300,580);
                    Check(S+608,AppView==3,TEXT("phone-service"));
                    if(A==S+636 && Life.communication()) Key(EKeys::D);
                    Check(S+654,!Life.communication() || Life.diagnosed,TEXT("phone-diagnose"));
                    if(A==S+677 && Life.communication()) Key(EKeys::E);
                    Check(S+696,!Life.communication(),TEXT("phone-reconnect"));
                    Click(S+706,int(solarfront::servicePhone.center()),int(solarfront::servicePhone.mid()));
                    Check(S+716,AppView==solarphone::liveView && !PhoneUI.page && !Life.communication(),TEXT("phone-back"));
                    Click(S+766,216,489);
                    Check(S+790,AppView==solarphone::liveView && PhoneUI.period==1 && !Life.communication(),TEXT("phone-week-online"));
                    if(A>=S+791 && A<=S+810)
                    {
                        TourPoint=FVector2D(409.-54.*(A-S-791)/19.,570.);
                        Key(EKeys::LeftMouseButton);
                    }
                    Check(S+795,PhoneUI.trend.index==1 && PhoneUI.trend.span==7 &&
                        PhoneUI.trend.days[1].pv==Life.reading(1).pv,TEXT("phone-week-yesterday"));
                    Check(S+810,PhoneUI.trend.index==2 && PhoneUI.trend.days[2].used==Life.reading(2).used,TEXT("phone-week-drag"));
                    Check(S+816,PhoneUI.trend.index==-1,TEXT("phone-week-release"));
                    Click(S+823,298,489);
                    Check(S+857,PhoneUI.period==2 && Life.recent.count==29 && Life.reading(29).pv>0.,TEXT("phone-month-online"));
                    if(A>=S+838 && A<=S+864)
                    {
                        TourPoint=FVector2D(472.-13.*(A-S-838)/26.,570.);
                        Key(EKeys::LeftMouseButton);
                    }
                    Check(S+841,PhoneUI.trend.span==30 && PhoneUI.trend.index==1 &&
                        PhoneUI.trend.days[1].savings==Life.reading(1).savings,TEXT("phone-month-yesterday"));
                    Check(S+864,PhoneUI.trend.index==2 && PhoneUI.trend.count==30,TEXT("phone-month-drag"));
                    Check(S+868,PhoneUI.trend.index==-1,TEXT("phone-month-release"));
                    Tap(S+872,EKeys::F9);
                    Check(S+888,AppView==9,TEXT("phone-archive"));
                    Tap(S+901,EKeys::Escape);
                    Check(S+917,AppView==solarphone::liveView && PhoneUI.period==2 &&
                        Life.total.pv==T.FixedPV && Life.total.euro()==T.FixedEuro,TEXT("phone-return-intact"));
                    Tap(S+934,EKeys::BackSpace);
                    Check(S+948,AppView==0,TEXT("phone-closed"));
                }
                const int TimeBase=S+104+(PhoneRun?600:0);
                if(T.ArrayCheck)
                {
                Click(TimeBase+270,150,115);
                Check(TimeBase+276,StartTime.open,TEXT("clock-editor"));
                Click(TimeBase+287,530,322); Click(TimeBase+301,902,322);
                Click(TimeBase+320,936,615);
                Check(TimeBase+329,StartTime.confirm,TEXT("restart-warning"));
                Click(TimeBase+345,936,487);
                Check(TimeBase+355,!StartTime.open && Life.total.pv<.001 && Life.days<=1 && Life.currentBuild(B),TEXT("restart-at-date"));
                    if(PhoneRun)
                    {
                        const int P=TimeBase+355;
                        Check(P+1,Life.recent.count==0 && !Life.running,TEXT("phone-clean-start"));
                        Tap(P+11,EKeys::Tab);
                        Check(P+19,AppView==solarphone::liveView && !PhoneUI.page,TEXT("phone-open"));
                        Click(P+50,300,660);
                        Check(P+72,PhoneUI.page==1 && solarphone::canAdjust(G,Life),TEXT("phone-settings"));
                        Click(P+91,300,349);
                        Check(P+112,G.settledPolicy==Policy::Reserve,TEXT("phone-hold"));
                        Click(P+142,264,492);
                        Check(P+157,Life.reservePercent==40,TEXT("phone-reserve-40"));
                        Click(P+190,480,492);
                        Check(P+209,Life.reservePercent==45,TEXT("phone-step"));
                        Click(P+226,120,492);
                        Click(P+259,300,420);
                        Check(P+274,G.settledPolicy==Policy::Direct,TEXT("phone-direct"));
                        Click(P+294,300,280);
                        Check(P+309,G.settledPolicy==Policy::Self,TEXT("phone-self"));
                        Click(P+330,300,349);
                        Check(P+347,G.settledPolicy==Policy::Reserve && Life.reservePercent==40,TEXT("phone-return-40"));
                        Click(P+360,161,660);
                        Check(P+372,!PhoneUI.page && !Life.running,TEXT("phone-home"));
                        Click(P+393,464,489);
                        Check(P+413,Life.running && Life.total.load>0.,TEXT("phone-running"));
                        // 12:16 is under the backup limit. At 13:31 household demand is 979 W.
                        Click(P+(BackupFrames?452:453),464,489);
                        Check(P+470,!Life.running && Life.recent.count>0,TEXT("phone-paused"));
                        if(BackupFrames)
                        {
                            Click(P+490,380,489);
                            Check(P+512,PhoneUI.period==3 && !Life.communication() && Life.total.pv>0. &&
                                !Life.running,TEXT("phone-all-online"));
                            Click(P+538,134,489);
                            Check(P+558,PhoneUI.period==0 && !Life.running,TEXT("phone-today-online"));
                            Click(P+586,300,660);
                            Check(P+606,PhoneUI.page==1 && !Life.running && Life.load>0. &&
                                !Life.overloaded() && Life.minutesLeft()>0.,TEXT("phone-backup-time"));
                            Click(P+661,161,660);
                            Check(P+677,!PhoneUI.page && !Life.running,TEXT("phone-overview-again"));
                        }
                        Tap(P+490+BackupFrames,EKeys::Tab);
                        Check(P+505+BackupFrames,AppView==0,TEXT("phone-close"));
                    }
                    const int ResumeAt=TimeBase+BackupFrames+(PhoneRun?510:0);
                    Tap(ResumeAt+367,EKeys::N);
                    Check(ResumeAt+376,Life.rate==7,TEXT("360000x"));
                    Tap(ResumeAt+391,EKeys::N);
                    Check(ResumeAt+400,Life.rate==8,TEXT("10800000x"));
                    Tap(ResumeAt+414,EKeys::K);
                    Check(ResumeAt+441,Life.days>1,TEXT("ultra-play"));
                }
            }
            Check(2470,!Life.running && Life.days>=10,TEXT("long-run"));
            // After the build walkthrough, run one simulated
            // year at each requested speed, recording the meter from the actual
            // game. Only physical player actions change its settings and state.
            // Weather, garage and retrofit can run together. Starting the calendar
            // before the last handoff would redirect a pending wallbox click.
            if(T.CalendarTest && A>=AfterUpgrade)
            {
                if(T.FirstDay<0)
                {
                    T.FirstDay=Life.days;
                    T.BeginTime=FPlatformTime::Seconds();
                    UE_LOG(LogTemp,Display,TEXT("SolarCalendar clock=%s fixed=%d startingHour=%.6f"),
                        T.ClockTest?TEXT("wall"):TEXT("frames"),int(FApp::UseFixedTimeStep()),Life.hour);
                }
                const int Days=Life.days-T.FirstDay;
                const auto& L=Life.total;
                const double Delta=std::abs(L.gridIn+L.used+L.unmet-L.load);
                T.LargestResidual=FMath::Max(T.LargestResidual,Delta);
                if(!std::isfinite(L.pv+L.load+L.used+Delta) || L.pv<T.PreviousPV || L.used<T.PreviousUsed ||
                   Delta>1.e-5 || !Life.active || Life.installed!=7 || Life.furnishings!=1) T.Failed=true;
                T.PreviousPV=L.pv; T.PreviousUsed=L.used;
                const double Seconds=FPlatformTime::Seconds()-T.BeginTime;
                if(Days>=T.NextSample || T.Failed)
                {
                    const auto Stats=FPlatformMemory::GetStats();
                    UE_LOG(LogTemp,Display,TEXT("SolarCalendar day=%d seconds=%.2f speed=%.0f pv=%.4f used=%.4f app=%.4f events=%d repaired=%d residual=%.12f rss=%llu view=%d"),
                        Days,Seconds,Life.speeds[Life.rate],L.pv,L.used,L.app[6],Life.incidents,Life.repaired,T.LargestResidual,
                        static_cast<unsigned long long>(Stats.UsedPhysical),AppView);
                    if(Life.recent.count!=FMath::Min(29,Life.days)) T.Failed=true;
                    for(int I=1;I<=Life.recent.count;++I)
                    {
                        const auto V=Life.reading(I);
                        if(!std::isfinite(V.pv+V.load+V.used+V.gridIn+V.gridOut+V.charge+V.discharge+V.unmet+V.savings) ||
                           std::abs(V.gridIn+V.used+V.unmet-V.load)>1.e-6 || V.pv<0. || V.load<0.) T.Failed=true;
                    }
                    T.NextSample=Days+10;
                }
                if(Seconds>4900.+FMath::Max(0,T.CalendarDays-730)*10. || (Days<1 && Seconds>30.) || (T.ClockTest && Days>60 && Seconds<130.)) T.Failed=true;
                if(A>=T.NextAction)
                {
                    T.NextAction=A+6;
                    if(!Life.running) Key(EKeys::K);
                    else if(Life.faulted && !Life.called)
                    {
                        if(AppView!=3) Key(EKeys::M);
                        else Key(EKeys::E);
                    }
                    else if(Life.rate!=(Days>=365?4:5))
                    {
                        // Return directly to 10800x after year one without running through 10800000x.
                        if(AppView==solarphone::liveView) Key(EKeys::BackSpace);
                        else if(Life.rate>(Days>=365?4:5))
                            Click(A,int(solarfront::slowerLive.center()),int(solarfront::slowerLive.mid()));
                        else Key(EKeys::N);
                    }
                    else if(Days>=T.RoomAction*10)
                    {
                        switch(T.RoomAction++%14)
                        {
                            case 0: if(AppView!=1) Key(EKeys::H); break;
                            case 1: if(AppView==1) Key(EKeys::F); break;
                            case 2: if(AppView!=2) Key(EKeys::A); break;
                            case 3: if(AppView!=0) Key(EKeys::BackSpace); break;
                            case 4: if(AppView!=4) Key(EKeys::T); break;
                            case 5: if(AppView!=1) Key(EKeys::H); break;
                            case 6: if(AppView!=3) Key(EKeys::M); break;
                            case 7: if(AppView!=0) Key(EKeys::BackSpace); break;
                            case 8: if(AppView==0) Key(EKeys::Tab); break;
                            case 9: if(AppView==solarphone::liveView) Click(A,216,489); break;
                            case 10: if(AppView==solarphone::liveView) Click(A,298,489); break;
                            case 11: if(AppView==solarphone::liveView) Click(A,441,660); break;
                            case 12: if(AppView==solarphone::liveView) Click(A,300,660); break;
                            default: if(AppView!=0) Key(EKeys::BackSpace); break;
                        }
                    }
                }
            }
        }
        else if(T.Apartment)
        {
            Click(650,87,752); Check(677,AppView==1,TEXT("apartment-home"));
            Tap(741,EKeys::BackSpace);
            Click(794,int(solarfront::upgradeLive.center()),int(solarfront::upgradeLive.mid()));
            Check(812,AppView==6,TEXT("balcony-shop"));
            Click(826,int(solarfront::shopLeft.center()),int(solarfront::shopLeft.mid()));
            Check(846,ShopYaw<0.,TEXT("rotate-shop"));
            Click(883,int(solarfront::shopReset.center()),int(solarfront::shopReset.mid()));
            Tap(917,EKeys::Escape);
            Check(946,AppView==0,TEXT("exit-shop"));
            Tap(981,EKeys::PageUp);
        }
        else if(T.Campaign && Level<5)
        {
            if(Level==1 || Level==3) { Tap(210,EKeys::H); Tap(255,EKeys::Two); }
            else Tap(209,EKeys::T);
            Tap(LastAge-8,EKeys::P); Tap(LastAge,EKeys::BackSpace);
        }
        else
        {
        if(T.PointerTest)
        {
            Click(640,87,752); Check(655,AppView==1,TEXT("interior")); Tap(672,EKeys::Two);
            Click(721,218,759); Check(737,AppView==2,TEXT("schedule")); Click(758,980,387);
            Click(790,218,759);
            Click(804,150,115); Check(810,StartTime.open,TEXT("jump")); Click(818,int(solarfront::startCancel.center()),int(solarfront::startCancel.mid()));
            Click(883,395,742); Check(896,AppView==3,TEXT("service")); Click(922,1003,618);
        }
        else
        {
            Tap(222,EKeys::H); Tap(254,EKeys::Two);
            Tap(303,EKeys::A); Tap(340,EKeys::Three);
            Tap(378,EKeys::A); Tap(400,EKeys::PageUp);
            Tap(465,EKeys::M); Tap(504,EKeys::E);
        }
        if(!T.Career)
        {
            LiveKey(566,EKeys::PageUp); LiveKey(613,EKeys::B); LiveKey(660,EKeys::E);
            if(T.Estate)
            {
                // Reach each seasonal incident using only player time controls.
                LiveKey(730,EKeys::N); LiveKey(752,EKeys::PageUp);
                LiveKey(847,EKeys::PageUp); LiveKey(896,EKeys::E);
                LiveKey(957,EKeys::PageUp); LiveKey(1012,EKeys::E);
                LiveKey(1070,EKeys::PageUp); LiveKey(1135,EKeys::E);
                LiveKey(1206,EKeys::PageUp);
                for(int H=0;H<12;++H) LiveKey(1270+H*5,EKeys::J);
                for(int H=0;H<5;++H) LiveKey(1435+H*36,EKeys::J);
                LiveKey(1688,EKeys::T); LiveKey(1771,EKeys::T);
            }
            else
            {
                LiveKey(752,EKeys::PageUp); LiveKey(821,EKeys::M);
                LiveKey(860,EKeys::A); LiveKey(917,EKeys::A); LiveKey(956,EKeys::T);
                LiveKey(1032,EKeys::T);
            }
        }
        }
    }
    else if(G.step==Step::Ladder && G.ladderSet)
    {
        if(A>=40 && DropAge>=1.26) Key(EKeys::E);
    }
    else if(G.step==Step::Climb)
    {
        if(A>9) Key(EKeys::W);
    }
    else if(G.step==Step::Rising) {}
    else if(G.canFinishPanels() && (T.ArrayCheck || Retrofit.Batch() || T.Estate || (T.Apartment && G.step==Step::Align)))
    {
        if(A==23) UE_LOG(LogTemp,Display,TEXT("SolarAuto remaining=%d after=%d step=%d"),B.count-G.index,G.index,int(G.step));
        if(A>=24 && A%8==0) Key(EKeys::X);
    }
    else if(G.step==Step::Align)
    {
        if(A>9)
        {
            if(std::abs(G.shiftU)>.355) Key(G.shiftU<0.?EKeys::Up:EKeys::Down);
            if(std::abs(G.shiftV)>.355) Key((G.shiftV<0.)!=B.balcony()?EKeys::Right:EKeys::Left);
            if(std::abs(G.skew)>.203) Key(G.skew<0.?EKeys::R:EKeys::Q);
            if(Next.IsEmpty() && A>31) Key(EKeys::E);
        }
    }
    else if(B.balcony() && (G.step==Step::Receive || G.step==Step::Carry))
    {
        if(A>=(G.step==Step::Receive?24:48) && A%8==0) Key(EKeys::E);
    }
    else if(T.Campaign && G.carrying() && A<20) {} // Let the player turn with the panel before walking.
    else if(G.wallTravel>0.) {}
    else if(G.linkView())
    {
        if(BranchTest)
        {
            // Use the real picking path. Alternate which polarity goes first.
            const int First=G.links%2?-1:1;
            const auto Pair=solar::routing::branchPair(B,G.leadPort(G.lead));
            const auto Tip=Pair.inlet(B.lines[G.lead].port,A<=20?First:-First);
            int32 Width=0,Height=0;
            PC->GetViewportSize(Width,Height);
            const double Scale=FMath::Min(Width/1440.,Height/810.);
            FVector2D Pixel;
            if(Scale>0. && PC->ProjectWorldLocationToScreen(FVector(Tip.x,Tip.y,Tip.z),Pixel))
                Click(A<=20?20:38,FMath::RoundToInt(720.+(Pixel.X-Width*.5)/Scale),
                    FMath::RoundToInt(405.+(Pixel.Y-Height*.5)/Scale));
            Check(29,G.branchPole==First && !G.linked(G.lead),TEXT("branch-first-pole"));
            // The second press must advance G.links, resetting A.
            Check(46,false,TEXT("branch-second-pole"));
        }
        else if(!T.ParkTest && G.batchable()) Tap(24,EKeys::X);
        else if(!G.plugging() && A>=20 && A%8==4) Key(EKeys::E);
    }
    else if(G.mountView()) Tap(40,EKeys::E);
    else if(G.placement>0.) {}  // Keep the full set-down action visible during replays.
    else if(G.batchable() && (T.Estate || Retrofit.Batch()))
    {
        // A 2.65 s tile lift outlasts the first tap. Press only when the
        // controls have been released for the next physical assembly.
        if(A>=24 && A%8==0) Key(EKeys::X);
    }
    else if(!T.ParkTest && G.batchable() && ((G.rigging() && !G.rig.finished() && G.rig.progress(false)>=(G.step==Step::Bolts?2:1))
           || ((G.step==Step::Clamp || G.step==Step::WallAnchor) && G.fastener>=2)))
        { if(A>=19) Key(EKeys::X); }
    else if(G.detail && T.MacroFrame>=0 && T.Frame<T.MacroFrame+56)
    {
        const int Age=T.Frame-T.MacroFrame;
        if(Age==7) Key(EKeys::MouseScrollUp);
        if(Age>=8 && Age<22) Key(EKeys::Right);
        if(Age==25 && (!G.driver || JointPan<10. || JointLens>.95 || G.torque>0.)) T.Failed=true;
        if(Age==32) Key(EKeys::F);
        if(Age==49)
        {
            if(std::abs(JointPan)>.001 || JointLens<.99) T.Failed=true;
            UE_LOG(LogTemp,Display,TEXT("SolarPointer joint-camera %s at frame %d"),T.Failed?TEXT("FAIL"):TEXT("OK"),T.Frame);
        }
    }
    else if(G.detail) Key(EKeys::E);
    else if(A>=5)
    {
        const auto D=G.target()-G.eye();
        const auto Wanted=FVector(D.x,D.y,D.z).Rotation();
        const double Turn=FRotator::NormalizeAxis(Wanted.Yaw-Heading);
        const double Up=FMath::Clamp(Wanted.Pitch,-86.,84.)-Elevation;
        const double Range=G.distance();
        if(std::abs(Turn)>2.) Key(Turn>0.?EKeys::Right:EKeys::Left);
        if(std::abs(Up)>1.5) Key(Up>0.?EKeys::Up:EKeys::Down);
        if(std::abs(Turn)<24. && (Range>186. || (G.step==Step::Ladder && Range>147.)))
        {
            if((B.roof() || B.ballast()) && G.upper())
            {
                // Step out to the clear eaves lane before crossing a row.
                // Choose among the eight normal walking directions using
                // the same collision test as the walking controller.
                double Best=1.e10;
                int Ahead=0,Aside=0;
                const double C=std::cos(Heading*rad),S=std::sin(Heading*rad);
                V Goal=G.target();
                if(std::abs(D.y)>95. && Range>244. && G.step!=Step::Receive)
                {
                    // Wide custom roofs can put the first frame across x=100.
                    // Walk down to the actual edge strip before crossing it.
                    Goal.x=B.roof()?50.:100.;
                    if(G.feet.x>173.) Goal.y=G.feet.y;
                }
                for(int H=-1;H<=1;++H) for(int R=-1;R<=1;++R)
                {
                    const double Dm=(G.carrying()?128.:214.)/(24.*std::max(1.,std::sqrt(double(H*H+R*R))));
                    double X=G.feet.x,Y=G.feet.y;
                    if(B.canWalk(X+(C*H-S*R)*Dm,Y,true,true)) X+=(C*H-S*R)*Dm;
                    if(B.canWalk(X,Y+(S*H+C*R)*Dm,true,true)) Y+=(S*H+C*R)*Dm;
                    const double Cost=FMath::Square(X-Goal.x)+FMath::Square(Y-Goal.y);
                    if(Cost<Best) {Best=Cost;Ahead=H;Aside=R;}
                }
                if(Ahead) Key(Ahead>0?EKeys::W:EKeys::S);
                if(Aside) Key(Aside>0?EKeys::D:EKeys::A);
            }
            else Key(EKeys::W);
        }
        if(G.fastening() && !B.fence() && !G.driver) Key(EKeys::Q);
        if(Range<G.range()-1. && std::abs(Turn)<6. && std::abs(Up)<6. && A>11 &&
           (Range<=190. || A>33) && (!G.fastening() || B.fence() || G.driver))
        {
            Next.Reset();
            if(T.HouseTest && T.MacroFrame<0 && G.step==Step::Bolts)
            {
                T.MacroFrame=T.Frame;
                Key(EKeys::SpaceBar);
            }
            else { Key(EKeys::F); Key(EKeys::E); }
        }
    }
    if(G.acUpgrade() && !G.ac.seated()) Key(EKeys::Right);
    auto* Client=GetWorld()->GetGameViewport();
    auto Set=[&](FKey K,bool Down)
    {
        PC->InputKey(FInputKeyEventArgs(Client->Viewport,FInputDeviceId::CreateFromInternalId(0),K,
           Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    FString Keys;
    for(const FKey& K:T.Held) if(!Next.Contains(K)) Set(K,false);
    for(const FKey& K:Next)
    {
        if(!T.Held.Contains(K)) Set(K,true);
        Keys+=K.ToString()+TEXT(" ");
    }
    // The multi-hour stability check keeps every frame duration, but
    // needs input rows only on transitions, actions and one-second samples.
    if(!T.ClockTest || T.FirstDay<0 || Change || !Next.IsEmpty() || !T.Held.IsEmpty() || !(T.Frame%24))
    T.Csv+=FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.2f,%d,%.3f,%d,%s,%s,%.4f,%.3f,%d,%d\n"),
        T.Frame,T.Campaign?(G.step==Step::Select?T.Completed+1:Level+1):int(CareerMode),int(G.stage),int(G.step),Arrival,G.boxes,G.index,G.fastener,G.rig.cursor,G.links,
        G.feet.x,G.feet.y,G.feet.z,Heading,Elevation,G.distance(),Life.pv,Life.days,Life.total.used,Life.incidents,*Keys,Life.snow?TEXT("snow"):Life.hail?TEXT("hail"):TEXT(""),Life.snowLoss(),Life.snowWh,int(B.meterLan),G.smartPage);
    T.Held=MoveTemp(Next);
    ++T.Age;
    ++T.Frame;
}
