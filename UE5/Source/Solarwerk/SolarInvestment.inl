#include "SolarEconomics.h"
#include "SolarReserveDisplay.h"
#include "SolarAdvisor.h"
#include "SolarGridCharging.h"
#include "SolarTariffPlan.h"
#include "SolarPVStatus.h"
#include "Async/Async.h"
#include <cstddef>
#include <cstdint>
#include <cstring>

// The HUD never waits for a one-year simulation. One worker consumes a
// snapshot, including the quote, without reading actors on a pool thread.
// If the user changes a selection, only a matching result may be displayed.
namespace solarreturns
{
using solar::economics::Cache;
using solar::economics::Report;
using solar::economics::Delta;
enum class Kind { Plan, Household, Retrofit, Optimizer, Load, GridCharging, Auxiliary, Panels };
struct Selection
{
    explicit Selection(Kind K):Type(K) {}
    Kind Type;
    solar::UpgradeOffer Offer{};
    solar::TigoOffer Tigo{};
    solar::Life::Appliance App{};
    int Slot=-1;
    bool Exact=false;
    solar::gridcharge::Window Interval{};
    bool Temperature=solar::storagecycle::temperatureEnabled();
};
struct Estimate
{
    Report Totals{};
    solar::recommend::PanelYears Panels{};
    Delta Change{};
    double ReserveBefore=0.,ReserveAfter=0.;
    solar::pvplan::Plan Inputs{};
    solar::energy::InputYear Loss{};
    bool CheckInputs=false;
    solar::gridcharge::Comparison Charging{};

    // Run on the same worker as the household forecast. The selected
    // cable is not a cache key; selecting another panel reuses these totals.
    void Check(const solar::Build& B,solar::Policy Policy,const solar::Game* Study=nullptr)
    {
        if(B.park()) return;
        CheckInputs=true;
        auto Spec=B.spec();
        if(Study && Study->studyMode()) Spec.inputs=Study->inputPlan();
        Inputs=Spec.inputs;
        if(!Inputs.unsafe()) Loss=solar::energy::inputYear(Spec,B.column(Policy));
    }
};

struct Snapshot
{
    solar::Game G;
    solar::Life L;
    Selection Q;
    std::uint64_t Revision;
    unsigned PowerVersion=solar::powercontrol::revision();
    unsigned ContractVersion=solar::contract::revision();
    double Price=solar::contract::price(),Standing=solar::contract::fixedAnnual(),Feed=solar::contract::feedIn();
    // Keep the worker's input immutable. The static last-result cache must
    // not keep a customer's meter trace alive after closing the project.
    std::weak_ptr<const solar::usage::Timeline> Curve;
    bool Guided=false;
    static auto PlanLoads(const ASolarPawn& P)
    {
        if(P.CareerMode || P.Life.active || P.Session.studyMode()) return std::shared_ptr<const solar::usage::Timeline>{};
        return solaradvice::ui.planLoads(P.Session.cfg);
    }
    // Exclude the lazy annual cache. Other views can populate it while
    // the same layout is still being displayed.
    unsigned char LayoutBytes[offsetof(solar::Build,cache)]{};
    unsigned char CarBytes[sizeof(solar::EVConfig)]{};
    Snapshot(const ASolarPawn& P,const Selection& In):G(P.Session),L(P.Life),Q(In),Revision(P.ForecastRevision)
    {
        if(Q.Type==Kind::Plan || Q.Type==Kind::Panels)
        {
            Curve=PlanLoads(P);
            Guided=!Curve.expired();
        }
        // Keep the exact source bytes for the fast UI equality check.
        // Implicit memberwise copies may leave different padding behind.
        std::memcpy(LayoutBytes,&P.Session.cfg,sizeof(LayoutBytes));
        std::memcpy(CarBytes,&P.Life.ev.cfg,sizeof(CarBytes));
    }

    static bool SameDevice(const solar::Life::Appliance& A,const solar::Life::Appliance& B)
    {
        return A.kind==B.kind && A.watts==B.watts && A.mode==B.mode && A.start==B.start &&
               A.startMinute==B.startMinute && A.end==B.end && A.endMinute==B.endMinute;
    }
    bool Matches(const ASolarPawn& P,const Selection& In) const
    {
        if(PowerVersion!=solar::powercontrol::revision()) return false;
        const auto& Game=P.Session;
        if(Q.Type!=In.Type || G.stage!=Game.stage || G.finished()!=Game.finished() || G.paid!=Game.paid || G.budgetCents!=Game.budgetCents ||
           G.balanceCents!=Game.balanceCents || G.receipt.total!=Game.receipt.total ||
           G.upgrade.spentCents!=Game.upgrade.spentCents || G.settledPolicy!=Game.settledPolicy ||
           std::memcmp(LayoutBytes,&Game.cfg,sizeof(LayoutBytes))!=0) return false;
        if(Q.Type==Kind::Plan || Q.Type==Kind::Panels)
        {
            const auto Current=PlanLoads(P);
            if(bool(Current)!=Guided || (Guided && (Current!=Curve.lock() ||
               ContractVersion!=solar::contract::revision() || Q.Temperature!=In.Temperature))) return false;
            return G.studyMode()==Game.studyMode() && G.meter.policy==Game.meter.policy && solar::Life::samePlanLoads(G.cfg,Game.cfg);
        }
        if(Q.Type==Kind::GridCharging && (Q.Interval!=In.Interval || Q.Temperature!=In.Temperature)) return false;
        if((Q.Type==Kind::Retrofit || Q.Type==Kind::Auxiliary) && !(Q.Offer==In.Offer)) return false;
        if(Q.Type==Kind::Optimizer && (Q.Tigo.mask!=In.Tigo.mask || Q.Tigo.priceCents!=In.Tigo.priceCents)) return false;
        if(Q.Type==Kind::Load && (Q.Slot!=In.Slot || !SameDevice(Q.App,In.App))) return false;
        const auto& Home=P.Life;
        if(Home.active!=L.active || Home.installed!=L.installed || Home.reservePercent!=L.reservePercent ||
           Home.backgroundKWh()!=L.backgroundKWh() || std::memcmp(CarBytes,&Home.ev.cfg,sizeof(CarBytes))!=0 ||
           Home.days<L.days || (Home.days==L.days && (Home.hour<L.hour || Home.month!=L.month ||
           Home.year!=L.year || Home.day!=L.day))) return false;
        if((In.Exact || !Home.running) && (Home.days!=L.days || Home.hour!=L.hour || Home.stored!=L.stored ||
           Home.ev.stored!=L.ev.stored)) return false;
        for(int I=0;I<L.installed;++I) if(!SameDevice(Home.apps[I],L.apps[I])) return false;
        return true;
    }
    Estimate Calculate(Cache& Model) const
    {
        Estimate E;
        switch(Q.Type)
        {
            case Kind::Panels:
            {
                const auto Loads=Curve.lock();
                if(!Guided || Loads)
                    E.Panels=solar::recommend::panelYears(G.cfg,G.settledPolicy,Loads.get(),Price,Standing,Feed);
                break;
            }
            case Kind::Plan:
                E.Check(G.cfg,G.finished()?G.settledPolicy:G.meter.policy,&G);
                if(Guided)
                {
                    if(const auto Loads=Curve.lock())
                        E.Totals=solar::recommend::plan(G.cfg,G.paid || G.stage==solar::Stage::Order?
                            G.receipt:solar::quote(G.cfg,G.budgetCents),*Loads,Price,Standing,Feed);
                }
                else if(G.finished() || G.paid)
                    E.Totals=Model.projection(G.cfg,G.finished()?G.settledPolicy:solar::Policy::Self);
                else
                    E.Totals=Model.initial(G.cfg,solar::Policy::Self,G.stage==solar::Stage::Order?
                        G.receipt:solar::quote(G.cfg,G.budgetCents));
                break;
            case Kind::Household: E.Totals=Model.live(G,G.settledPolicy,L);break;
            case Kind::Auxiliary:
            {
                auto Next=G.cfg;
                solar::auxiliary::configure(Next,Q.Offer);
                const auto Mode=!G.cfg.totalStorage() && Next.totalStorage()>0.?solar::Policy::Self:G.settledPolicy;
                E.Change=Model.auxiliary(G,Mode,L,Next,Q.Offer.dueCents);
                break;
            }
            case Kind::GridCharging:
            {
                if(!G.cfg.powerDock())
                {
                    E.Charging=solar::gridcharge::annual(G.cfg,L,Q.Interval);
                    break;
                }
                // A Dock's available heads and their efficiencies change with SOC.
                // Use the lab's hourly replay, not the single-head evening bids.
                const auto Year=solar::tariff::annual(G.cfg,L,solar::tariff::Plan::Awattar,Q.Interval);
                E.Charging.valid=Year.valid && Year.supported;
                E.Charging.window=Q.Interval;
                E.Charging.count=E.Charging.valid?solar::tariff::strategyCount:0;
                for(int I=0;I<E.Charging.count;++I) E.Charging.rows[I]=Year.rows[I].energy;
                break;
            }
            case Kind::Retrofit:
            {
                solar::Build Next;
                if(G.previewUpgrade(Q.Offer,Next))
                {
                    if(solar::pvplan::plan(Next)!=solar::pvplan::plan(G.cfg)) E.Check(Next,G.settledPolicy);
                    if(Q.Offer.afterWh>Q.Offer.beforeWh)
                    {
                        const bool Manual=G.settledPolicy==solar::Policy::Reserve;
                        E.ReserveBefore=solar::reserveui::limits(G.cfg.spec(),L.reservePercent).effective(Manual);
                        E.ReserveAfter=solar::reserveui::limits(Next.spec(),L.reservePercent).effective(Manual);
                    }
                }
                E.Change=Model.upgrade(G,G.settledPolicy,L,Q.Offer);
                break;
            }
            case Kind::Optimizer: E.Change=Model.tigo(G,G.settledPolicy,L,Q.Tigo);break;
            case Kind::Load: E.Change=Model.appliance(G,G.settledPolicy,L,Q.App,Q.Slot);break;
        }
        return E;
    }
};

inline const Estimate* Read(const ASolarPawn& P,const Selection& Q)
{
    static auto Model=std::make_shared<Cache>();
    static std::shared_ptr<const Snapshot> Last;
    static TFuture<Estimate> Pending;
    static Estimate Value;
    if(Pending.IsValid()){
        if(!Pending.IsReady()) return nullptr;
        Value=Pending.Get();
    }
    // A loaded game may have identical hardware and policy but a different
    // starting charge. Discard both the snapshot and the year's source before
    // accepting any result, including one submitted before a load or restart.
    if(Last && Last->Revision!=P.ForecastRevision)
    {
        Last.reset();
        Model=std::make_shared<Cache>();
    }
    if(Last && Last->Matches(P,Q)) return &Value;
    Last=std::make_shared<Snapshot>(P,Q);
    Pending=Async(EAsyncExecution::ThreadPool,[Copy=Last,Engine=Model](){return Copy->Calculate(*Engine);});
    return nullptr;
}
// One cached dispatch for the route, checkout and post-installation chart.
const Report* PlanningYear(const ASolarPawn& Pawn,const solar::energy::InputYear*& Loss)
{
    const auto* E=Read(Pawn,Selection(Kind::Plan));
    Loss=E && E->CheckInputs && E->Loss.reference>0.?&E->Loss:nullptr;
    return E && E->Totals.valid?&E->Totals:nullptr;
}
const Report* PlanningYear(const ASolarPawn& Pawn)
{
    const solar::energy::InputYear* Ignored=nullptr;
    return PlanningYear(Pawn,Ignored);
}
const solar::recommend::PanelYears* PanelComparison(const ASolarPawn& Pawn)
{
    const auto* E=Read(Pawn,Selection(Kind::Panels));
    return E?&E->Panels:nullptr;
}
inline FString Money(double Value,bool Sign=false)
{
    const auto Cents=FMath::RoundToInt(Value*100.);
    return (Sign && Cents>0?FString(TEXT("+")):FString())+solarui::Euros(Cents);
}
// Share the household estimate with the economics screen. Read returns
// nothing while a changed mode or reserve is being calculated.
bool HouseholdForecastReady(const ASolarPawn& Pawn)
{
    const auto* E=Read(Pawn,Selection(Kind::Household));
    return E && E->Totals.valid;
}
FString PhoneSavings(const ASolarPawn& Pawn)
{
    const auto* E=Read(Pawn,Selection(Kind::Household));
    if(!E) return TEXT("Berechnung …");
    if(!E->Totals.valid) return TEXT("Nicht verfügbar");
    return Money(E->Totals.annual);
}
const solar::gridcharge::Comparison* GridYear(const ASolarPawn& Pawn)
{
    Selection Query(Kind::GridCharging);
    Query.Interval=Pawn.PhoneUI.interval;
    const auto* E=Read(Pawn,Query);
    return E?&E->Charging:nullptr;
}
inline FString Duration(double Years)
{
    if(Years<0. || !std::isfinite(Years)) return TEXT("–");
    if(Years>999.) return TEXT("> 999 Jahre");
    if(Years<.05) return TEXT("< 0,1 Jahre");
    return solarui::Num(Years,1)+TEXT(" Jahre");
}
}

void ASolarHUD::InvestmentPreview(const ASolarPawn& Pawn)
{
    using namespace solarui;
    using namespace solarreturns;
    const auto& G=Pawn.Session;
    const auto* E=Read(Pawn,Selection(Kind::Plan));
    // Keep the roof and the cable route visible. The device shortcuts end at
    // y=651 and the order sheet at x=525. The floor preview with leads
    // extends to y=689 on the same 1440 × 810 canvas.
    constexpr float X=545.f,Y=696.f,Width=842.f,Pitch=202.f;
    Round(X,Y,Width,94,15,Ink);
    FString Heading=G.cfg.park()?TEXT("Pro Musterfeld   ·   Simulation"):TEXT("Wirtschaftlichkeit   ·   Simulation");
    FString Note=Snapshot::PlanLoads(Pawn)?TEXT("Dein Verbrauch und Tarif   ·   Planung"):
        TEXT("Modellhaushalt   ·   keine Ertragsgarantie");
    if(E && E->CheckInputs)
    {
        const auto& Routes=E->Inputs;
        const int K=solarpvtext::Focus(Routes);
        if(Routes.unsafe())
        {
            Heading=TEXT("Nicht zulässig · ")+solarpvtext::Advice(Routes,K);
            Note=solarpvtext::Detail(Routes,K);
        }
        else
        {
            if(E->Loss.discourage())
                Heading=TEXT("Nicht empfohlen · ")+solarpvtext::Advice(Routes,K);
            else if(Routes.limited() || Routes.unknown())
                Heading=solarpvtext::Detail(Routes,K);
            if(E->Loss.discourage() || E->Loss.lost()>.001 || Routes.limited())
            {
                Note=solarpvtext::Loss(E->Loss);
                if(E->Loss.discourage()) Note+=TEXT(" · ")+solarpvtext::Detail(Routes,K);
                else if(Routes.unknown()) Note+=TEXT(" · Daten fehlen");
            }
        }
    }
    Typeface(X+21,Y+8,Heading,19,Mint,385,false,1);
    Label(X+437,Y+9,Note,16,Soft,381);
    if(!E || !E->Totals.valid){
        Label(X+21,Y+45,E?TEXT("Bitte die Planung prüfen."):TEXT("Jahreswerte werden berechnet …"),20,Soft,Width-42);
        return;
    }
    const auto& S=E->Totals;
    auto Metric=[&](int Column,const TCHAR* Caption,const FString& Reading,bool Strong=false){
        const float OriginX=X+21+Column*Pitch;
        if(Column) Box(OriginX-14,Y+37,1,42,Edge);
        Label(OriginX,Y+34,Caption,17,Soft,Pitch-21);
        Typeface(OriginX,Y+54,Reading,27,Strong?Mint:Snow,Pitch-22,false,1);
    };
    Metric(0,S.missingCost?TEXT("Zwischensumme"):TEXT("Investition"),Money(S.invested));
    Metric(1,TEXT("Erzeugung / Jahr"),Num(S.generated,0)+TEXT(" kWh"));
    Metric(2,TEXT("Ersparnis / Jahr"),Money(S.annual),true);
    Metric(3,TEXT("Amortisation ca."),S.missingCost?Local(TEXT("Kosten offen")):Duration(S.years));
}

void ASolarHUD::InvestmentPanel(const ASolarPawn& Pawn)
{
    using namespace solarui;
    using namespace solarreturns;
    const auto* E=Read(Pawn,Selection(Kind::Household));
    Round(30,173,1380,523,14,Ink);
    Typeface(58,194,TEXT("Wirtschaftlichkeit"),31,Snow,580,false,1);
    // The global message would cover this caption after exporting a PDF.
    // Reserve its own line in the header without moving the data cards.
    const bool WithNotice=Pawn.NoticeTime>0.f;
    if(WithNotice) Label(660,184,Pawn.Notice,20,Mint,716);
    Label(WithNotice?660.f:772.f,WithNotice?214.f:200.f,
        TEXT("Spielsimulation   ·   Beträge in Euro   ·   I zum Schließen"),18,Soft,598);
    if(!E || !E->Totals.valid){
        Label(58,292,E?TEXT("Für diese Anlage fehlt eine vollständige Rechnung."):TEXT("Jahresvergleich wird berechnet …"),21,Soft,900);
        return;
    }
    const auto& R=E->Totals;
    // Accumulated amounts continue ticking independently from the forecast.
    const double Saved=Pawn.Life.total.euro(),Net=Saved-R.invested;
    const double Remaining=std::max(0.,-Net);
    const double Left=solar::economics::payback(Remaining,R.annual);
    const bool Paid=!R.missingCost && Net>=0.;
    const double Ratio=R.invested>0.?std::clamp(Saved/R.invested,0.,1.):1.;
    const auto Coral=rgb(0xff9f73);
    Round(56,249,650,319,11,Panel);
    Round(723,249,660,319,11,Panel);
    auto Row=[&](float X,float Y,const TCHAR* Caption,const FString& Value,const FLinearColor& Tone){
        Label(X,Y,Caption,20,Soft,350);
        Label(X+478,Y-2,Value,24,Tone,243,true);
    };
    Label(80,268,TEXT("Seit Simulationsbeginn"),22,Mint,579);
    Row(80,311,TEXT("Erstkauf"),Money(R.initial),Snow);
    Row(80,346,TEXT("Nachrüstungen abzüglich Gutschriften"),Money(R.upgrades),Snow);
    Row(80,381,R.missingCost?TEXT("Zwischensumme"):TEXT("Gesamtinvestition"),Money(R.invested),Mint);
    Row(80,416,TEXT("Stromkosten gespart"),Money(Saved),Mint);
    Row(80,451,TEXT("Strom aus dem Netz bezahlt"),Money(Pawn.Life.total.gridCost()),Snow);
    Box(80,489,600,1,Edge);
    const auto PendingCost=Local(TEXT("Kosten offen"));
    Row(80,511,TEXT("Netto nach Investition"),R.missingCost?PendingCost:Money(Net,true),Paid?Mint:Coral);
    Label(747,268,TEXT("Prognose mit heutigen Einstellungen"),22,Mint,595);
    Row(747,311,TEXT("Ersparnis im Modelljahr"),Money(R.annual),Snow);
    Row(747,346,TEXT("Amortisation bei gleicher Ersparnis"),R.missingCost?PendingCost:Duration(R.years),Snow);
    Row(747,381,TEXT("Noch zu decken"),R.missingCost?PendingCost:Money(Remaining),Snow);
    Row(747,416,TEXT("Voraussichtliche Restzeit"),R.missingCost?PendingCost:Paid?FString(TEXT("Bereits amortisiert")):Duration(Left),Paid?Mint:Gold);
    Row(747,451,TEXT("Verfügbares Projektbudget"),Money(R.balance),Snow);
    if(R.missingCost)
    {
        Label(747,510,TEXT("Zählerpreis offen · Kosten unvollständig"),19,Gold,590);
        Label(59,625,TEXT("Prognose über zwölf Monate mit aktuellem Verbrauch und Tarif. Keine Vergütung für Einspeisung, keine Finanzierung oder Preissteigerung."),17,Soft,1310);
        return;
    }
    Round(747,500,594,11,5,Sub);
    if(Ratio>.001) Round(747,500,float(594.*Ratio),11,float(std::min(5.,297.*Ratio)),Mint);
    Label(747,525,Paid?FString(TEXT("Investition vollständig gedeckt")):
        Num(100.*Ratio,1)+TEXT(" % der Investition gedeckt"),18,Paid?Mint:Snow,590);
    Label(59,591,TEXT("Netto = eingesparte Stromkosten minus Investition. Die Netzrechnung ist in der Ersparnis bereits berücksichtigt."),18,Snow,1310);
    Label(59,625,TEXT("Prognose über zwölf Monate mit aktuellem Verbrauch und Tarif. Keine Vergütung für Einspeisung, keine Finanzierung oder Preissteigerung."),17,Soft,1310);
    const auto& L=Pawn.Life;
    if(L.paybackDay>=0 && L.paybackDay<=L.days && L.paybackMinute>=0 && L.paybackInvestmentCents>0)
    {
        const auto Day=FDateTime(L.year,L.month,L.day)-FTimespan::FromDays(L.days-L.paybackDay);
        const auto Stamp=Day.ToString(TEXT("%d.%m.%Y"))+FString::Printf(TEXT(" um %02d:%02d Uhr"),L.paybackMinute/60,L.paybackMinute%60);
        Label(59,658,TEXT("Erstmals amortisiert am ")+Stamp+TEXT("   ·   damalige Investition ")+Money(L.paybackInvestmentCents*.01),18,Mint,1310);
    }
    else Label(59,658,Paid?TEXT("Die damaligen Zeitdaten sind im Spielstand nicht enthalten."):
        TEXT("Die Restzeit bezieht sich auf den offenen Betrag. Ohne positive Ersparnis lässt sich keine Amortisation angeben."),17,Soft,1310);
}

void ASolarHUD::UpgradeReturns(const ASolarPawn& Pawn)
{
    using namespace solarui;
    using namespace solarreturns;
    const auto& G=Pawn.Session;
    const int Count=G.upgradeCount();
    if(Count<1) return;
    Selection Q(Kind::Retrofit);
    Q.Offer=G.upgradeOffer(std::clamp(Pawn.UpgradeChoice,0,Count-1));
    if(!Q.Offer.valid() || (Q.Offer.addPanel() && Pawn.UpgradePlan!=2) ||
       (Pawn.UpgradeSpot>=0 && (!Q.Offer.expansion() || Q.Offer.station!=Pawn.UpgradeSpot)) ||
       (Q.Offer.includesMeter() && !G.replacementFits(Pawn.UpgradeChoice,&Pawn.Life))) return;
    const auto* E=Read(Pawn,Q);
    Round(369,571,638,128,26,rgb(0x1e3c5a,.10f));
    Round(369,568,638,126,24,Ink);
    const auto R=solarupgrade::catalog::compare;
    Chip(R.x,R.y,R.w,R.h,TEXT("Vergleichen   ·   V"),false,true);
    if(E && E->CheckInputs && E->Inputs.unsafe())
    {
        const int K=solarpvtext::Focus(E->Inputs);
        Label(389,603,TEXT("Nicht zulässig · ")+solarpvtext::Detail(E->Inputs,K)+TEXT(" · ")+
              solarpvtext::Advice(E->Inputs,K),21,Soft,595);
        return;
    }
    if(!E || !E->Change.valid){
        Label(389,603,E?TEXT("Kein Vergleich für diese Konfiguration."):TEXT("Jahresvergleich wird berechnet …"),21,Soft,595);
        return;
    }
    const auto& D=E->Change;
    const auto Tone=D.annual<-.005?rgb(0xff9f73):Mint;
    auto Column=[&](float X,const TCHAR* Caption,const FString& Value,const FLinearColor& Tint){
        // Tracked caps over a figure in the display face, as on the cards.
        FaceTracking=95;
        DrawFace(X,580,SolarShout(Local(Caption)),13.5f,Soft,190,true,1);
        FaceTracking=0;
        DrawFace(X,600,Local(Value),26,Tint,190,true,3);
    };
    Column(477,D.missingCost?TEXT("Zwischensumme"):TEXT("Nettokosten"),Money(D.cost),Snow);
    Column(686,TEXT("Mehrersparnis/Jahr"),Money(D.annual,true),Tone);
    Column(894,TEXT("Amortisation"),D.missingCost?Local(TEXT("Kosten offen")):D.years<0.?FString(TEXT("Nicht erreicht")):Duration(D.years),Mint);
    Box(390,633,595,1,Edge);
    const bool WarnLoss=E->CheckInputs && E->Loss.discourage();
    const int K=solarpvtext::Focus(E->Inputs);
    Label(477,639,WarnLoss?TEXT("Nicht empfohlen"):TEXT("Vorher gespart/Jahr"),18,Soft,190,true);
    Label(686,639,WarnLoss?solarpvtext::Advice(E->Inputs,K):FString(TEXT("Nachher gespart/Jahr")),18,Soft,190,true);
    Label(477,662,WarnLoss?solarpvtext::Detail(E->Inputs,K):Money(D.before),23,Snow,190,true);
    Label(686,662,WarnLoss?solarpvtext::Loss(E->Loss):Money(D.after),23,Mint,190,true);
}

#include "SolarLabControls.h"

namespace solarreturns
{
// Reuse Read and its exact selection key, including Tigo and AC add-ons.
// A preceding selection may still be in flight, never show its figures.
const Delta* TraceUpgrade(const ASolarPawn& Pawn,solar::Build& Next)
{
    const auto& G=Pawn.Session;
    const bool Auxiliary=Pawn.AppView==6 && Pawn.AuxiliaryOpen;
    const int Source=Pawn.AppView==8?Pawn.TestBench.previousView:Pawn.AppView;
    const bool Tigo=Source==4 || Pawn.UpgradePlan==solarupgrade::catalog::tigo;
    Selection Q(Auxiliary?Kind::Auxiliary:Tigo?Kind::Optimizer:Kind::Retrofit);
    Q.Exact=true;
    if(Auxiliary)
    {
        const auto Draft=solar::auxiliary::plan(G,Pawn.AuxiliaryChoice,&Pawn.Life);
        if(!Draft.ready()) return nullptr;
        Q.Offer=Draft.order;
        Next=G.cfg;
        solar::auxiliary::configure(Next,Q.Offer);
    }
    else if(Tigo)
    {
        Q.Tigo=G.tigoQuote(Pawn.Life,Pawn.TigoPanel);
        if(!G.previewTigo(Q.Tigo,Next)) return nullptr;
    }
    else
    {
        Q.Offer=G.upgradeOffer(Pawn.UpgradeChoice);
        if(!G.previewUpgrade(Q.Offer,Next)) return nullptr;
    }
    const auto* E=Read(Pawn,Q);
    return E?&E->Change:nullptr;
}
}
#include "SolarUpgradeComparison.inl"

void ASolarHUD::OptimizerReturns(const ASolarPawn& Pawn,const solar::TigoOffer& Offer)
{
    using namespace solarui;
    using namespace solarreturns;
    Selection Q(Kind::Optimizer);
    Q.Tigo=Offer;
    const auto* E=Read(Pawn,Q);
    if(!E || !E->Change.valid){
        Label(985,468,E?TEXT("Kein Jahresvergleich verfügbar."):TEXT("Jahresvergleich wird berechnet …"),20,Soft,396);
        return;
    }
    const auto& D=E->Change;
    Label(985,460,TEXT("Mehrersparnis/Jahr"),19,Soft,189);
    Label(1280,458,Money(D.annual,true),23,D.annual<-.005?rgb(0xff9f73):Mint,191,true);
    Label(985,488,TEXT("Amortisation Tigo"),19,Soft,189);
    Label(1280,486,D.years<0.?FString(TEXT("Nicht erreicht")):Duration(D.years),23,Mint,191,true);
}

void ASolarHUD::ApplianceReturns(const ASolarPawn& Pawn)
{
    using namespace solarui;
    using namespace solarreturns;
    const auto& L=Pawn.Life;
    const auto& R=L.room;
    Selection Q(Kind::Load);
    if(R.editWatts && R.selected>=0 && R.selected<L.installed){
        if(R.draftWatts<=0 || R.draftWatts>solar::maxDeviceWatts) return;
        Q.Slot=R.selected;
        Q.App=L.apps[Q.Slot];
        Q.App.watts=R.draftWatts;
    }else if(R.placing() && R.slot==L.items() && !R.preview.furniture()){
        Q.App=R.preview;
    }else return;
    const auto* E=Read(Pawn,Q);
    Box(30,564,275,137,Ink);
    Label(45,573,TEXT("Änderung im Modelljahr"),17,Mint,245);
    if(!E || !E->Change.valid){
        Label(45,612,E?TEXT("Kein Vergleich möglich."):TEXT("Berechnung läuft …"),16,Soft,245);
        return;
    }
    const auto& D=E->Change;
    auto Row=[&](float Y,const TCHAR* Caption,const FString& Value,const FLinearColor& Tint){
        Label(45,Y,Caption,15,Soft,112);
        Label(225,Y,Value,16,Tint,125,true);
    };
    Row(599,TEXT("Verbrauch"),(D.loadDelta>=.05?FString(TEXT("+")):FString())+Num(D.loadDelta,1)+TEXT(" kWh"),Snow);
    Row(623,TEXT("PV-Ersparnis"),Money(D.annual,true),Snow);
    Row(647,TEXT("Stromrechnung"),Money(D.billDelta,true),D.billDelta>0.?Mint:Mint);
    Label(45,675,TEXT("Ohne Kaufpreis des Geräts"),15,Soft,245);
}
