// Both columns use the asynchronous, same-household forecast already used by
// checkout. Opening this view freezes the simulation and never orders a part.
#include "SolarBranchText.inl"
void ASolarHUD::UpgradeComparison(const ASolarPawn& Pawn)
{
    using namespace solarui;
    using namespace solarreturns;
    const auto& G=Pawn.Session;
    const auto& L=Pawn.Life;
    const bool Optimizer=Pawn.AppView==4 || Pawn.UpgradePlan==solarupgrade::catalog::tigo;
    Selection Q(Optimizer?Kind::Optimizer:Kind::Retrofit);
    Q.Exact=true;
    FString Project;
    if(Optimizer)
    {
        Q.Tigo=G.tigoQuote(L,Pawn.TigoPanel);
        Project=FString::Printf(TEXT("Modul %02d    ·    %d × Tigo TS4-A-O"),Pawn.TigoPanel+1,Q.Tigo.quantity);
    }
    else
    {
        Q.Offer=G.upgradeOffer(Pawn.UpgradeChoice);
        const auto& O=Q.Offer;
        if(O.addPanel())
            Project=FString::Printf(TEXT("%d × %s   ·   %s   ·   +%d Wp"),O.quantity,Modules[O.panel],
                                    Sites[int(O.site)],O.watts*O.quantity);
        else if(O.addAC())
            Project=FString(UTF8_TO_TCHAR(solar::acStores[O.acStore].name))+TEXT("   ·   ")+
                (G.cfg.dualHMS()?FString(TEXT("Beide Wechselrichter bleiben angeschlossen")):
                 FString(Units[O.from])+TEXT(" bleibt angeschlossen"));
        else if(O.extendAC()) Project=FString::Printf(TEXT("Solarbank Max AC   +   %d × BP7000"),O.newPacks());
        else if(O.valid())
        {
            Project=FString::Printf(TEXT("Gerät %d   ·   %s"),O.station+1,Units[O.unit]);
            if(O.newPacks()) Project+=FString::Printf(TEXT("   +   %d × %s"),O.newPacks(),solarupgrade::catalog::packTitle(O.newPack()));
            if(O.newDock()) Project+=FString(TEXT("   +   "))+UTF8_TO_TCHAR(O.dockName());
        }
    }
    if(!Optimizer && Q.Offer.addAC() && Q.Offer.newPacks())
        Project+=FString::Printf(TEXT("   +   %d × BP7000"),Q.Offer.newPacks());
    Box(0,0,1440,810,Panel);
    const auto Back=solarupgrade::catalog::back;
    const bool Checkout=Pawn.UpgradeConfirm || Pawn.TigoConfirm;
    Chip(Back.x,Back.y,Back.w,Back.h,Checkout?TEXT("Angebot prüfen"):TEXT("Zurück   ·   Esc"),false,true);
    Typeface(281,38,TEXT("Optimierung vergleichen"),32,Snow,475,false,1);
    Label(758,48,FString::Printf(TEXT("Modelljahr ab %02d.%02d.%04d"),L.day,L.month,L.year),21,Mint,312);
    const bool Branches=!Optimizer && Q.Offer.addPanel() && Q.Offer.yCents>0;
    Label(45,97,Project,22,Snow,Branches?465.f:980.f);
    if(Branches)
    {
        // Already included in the net investment and the payment below.
        Label(528,98,TEXT("Y-Paare (+ und −)"),19,Snow,166);
        Label(709,98,solarbranch::pairs(Q.Offer.y2,Q.Offer.y3),19,Snow,217);
        Label(1006,97,Euros(Q.Offer.yCents),21,Mint,133,true);
    }
    Box(1098,99,5,18,Gold);
    Box(1108,99,5,18,Gold);
    Label(1128,97,TEXT("Pausiert   ·   Kein Kauf"),22,Mint,262);
    const auto* E=Read(Pawn,Q);
    if(!E || !E->Change.valid)
    {
        Label(720,383,E?TEXT("Diese Variante ist derzeit nicht berechenbar."):
            TEXT("Beide Anlagen werden für dasselbe Jahr simuliert …"),24,Soft,1120,true);
        return;
    }
    const auto LiveButton=solarupgrade::catalog::compareLive;
    Chip(LiveButton.x,LiveButton.y,LiveButton.w,LiveButton.h,TEXT("3D-Vergleich   ·   L"),true);
    const auto& D=E->Change;
    // Pale coral reads on the dark panel only; on white it needs the darker warning tone.
    const auto Coral=Snow.R+Snow.G+Snow.B>1.5f?rgb(0xff9f73):rgb(0xc9501c);
    const double Original=G.receipt.total*.01+G.upgrade.spentCents*.01;
    const double Future=Original+D.cost;
    const bool Valid=Original>0. && Future>0.;
    const double Before=Valid?100.*D.before/Original:0.,After=Valid?100.*D.after/Future:0.;
    const auto Signed=[](double N)
    { return (N>=.005?FString(TEXT("+")):FString())+Num(std::abs(N)<.005?0.:N,2); };
    auto Summary=[&](int I,const TCHAR* Caption,const FString& Value,const FLinearColor& Tint)
    {
        const float X=44.f+341.f*I;
        Round(X,143,329,100,14,Ink);
        Label(X+18,157,Caption,21,Snow,293);
        Typeface(X+18,190,Value,30,Tint,293,false,1);
    };
    Summary(0,TEXT("Mehrinvestition netto"),Money(D.cost),Snow);
    Summary(1,TEXT("Mehrersparnis pro Jahr"),Money(D.annual,true),D.annual<-.005?Coral:Mint);
    Summary(2,TEXT("Amortisation der Optimierung"),D.years<0.?FString(TEXT("Nicht erreicht")):Duration(D.years),Mint);
    Summary(3,TEXT("Änderung der Jahresrendite"),Valid?Signed(After-Before)+TEXT(" Prozentpunkte"):FString(TEXT("–")),
            After<Before-.005?Coral:Mint);
    Round(44,262,1352,406,14,Ink);
    Label(67,276,TEXT("Jahresvergleich"),24,Snow,360);
    Label(579,276,TEXT("Vorher"),24,Snow,256,true);
    Label(901,276,TEXT("Nachher"),24,Mint,256,true);
    Label(1211,276,TEXT("Differenz"),24,Snow,290,true);
    auto Metric=[&](int I,const TCHAR* Caption,double A,double B,bool Currency=false,bool Lower=false,bool Neutral=false)
    {
        const float Y=314.f+38.f*I;
        const double Diff=B-A,Peak=std::max(A,B);
        auto Value=[&](double V,bool Sign=false)
        { return Currency?Money(V,Sign):(Sign?Signed(V):Num(V,2))+TEXT(" kWh"); };
        Label(67,Y+1,Caption,21,Snow,361);
        Label(579,Y,Value(A),23,Snow,268,true);
        Label(901,Y,Value(B),23,Mint,268,true);
        Label(1211,Y,Value(Diff,true),23,Neutral || std::abs(Diff)<.005?Soft:(Diff<0.)==Lower?Mint:Coral,290,true);
        if(Peak>.001)
        {
            if(A>.001) Box(470,Y+27,float(218.*A/Peak),3,Edge);
            if(B>.001) Box(792,Y+27,float(218.*B/Peak),3,Teal);
        }
    };
    Metric(0,TEXT("Investition gesamt"),Original,Future,true,true);
    Metric(1,TEXT("PV-Erzeugung"),D.prior.pv,D.planned.pv);
    Metric(2,TEXT("Selbst verbraucht"),D.prior.used,D.planned.used);
    Metric(3,TEXT("Netzbezug"),D.prior.gridIn,D.planned.gridIn,false,true);
    Metric(4,TEXT("Einspeisung ohne Vergütung"),D.prior.gridOut,D.planned.gridOut,false,false,true);
    Metric(5,TEXT("Stromrechnung"),D.billBefore,D.billAfter,true,true);
    Metric(6,TEXT("Gesparte Stromkosten"),D.before,D.after,true);
    Label(67,582,TEXT("Jahresrendite gesamt"),22,Snow,361);
    Label(579,581,Valid?Num(Before,2)+TEXT(" %"):FString(TEXT("–")),24,Snow,268,true);
    Label(901,581,Valid?Num(After,2)+TEXT(" %"):FString(TEXT("–")),24,Mint,268,true);
    Label(1211,581,Valid?Signed(After-Before)+TEXT(" %-Punkte"):FString(TEXT("–")),24,After<Before-.005?Coral:Mint,290,true);
    Box(67,615,1304,1,Edge);
    Label(67,629,TEXT("Saldo des Ausbaus nach dem ersten Jahr"),21,Snow,555);
    Label(874,629,TEXT("Mehrersparnis minus Zusatzkosten"),20,Soft,342,true);
    Label(1211,627,Money(D.net,true),25,D.net<-.005?Coral:Mint,290,true);
    Label(46,684,TEXT("Jahresrendite = jährliche Ersparnis ÷ Gesamtinvestition. Die Amortisation gilt hier nur für den Ausbau."),21,Snow,1341);
    const bool MoreStorage=!Optimizer && Q.Offer.afterWh>Q.Offer.beforeWh && G.settledPolicy!=solar::Policy::Direct;
    const int Reserve=G.settledPolicy==solar::Policy::Reserve?L.reservePercent:10;
    Label(46,719,MoreStorage?
        FString::Printf(TEXT("Startladung in Wh, Haushalt und Wetter bleiben gleich. %d %% Reserve entsprechen %.0f Wh vorher und %.0f Wh nachher."),
            Reserve,Q.Offer.beforeWh*(Reserve*.01),Q.Offer.afterWh*(Reserve*.01)):
        FString(TEXT("Beide Varianten starten mit derselben Energiemenge in Wh und nutzen denselben Haushalt und Wetterverlauf.")),20,Soft,1341);
    if(MoreStorage)
    {
        Label(46,749,TEXT("Mehr Speicher spart nur dann Stromkosten, wenn Überschüsse später Netzstrom ersetzen."),19,Soft,898);
        Label(1165,749,FString(TEXT("Entladung   "))+Num(D.prior.discharge,2)+TEXT(" › ")+Num(D.planned.discharge,2)+TEXT(" kWh"),18,Mint,410,true);
    }
    Label(46,MoreStorage?775.f:754.f,TEXT("Modell ohne Zufallsstörungen, Finanzierung, Alterung oder Wartung. Die tatsächlichen Erträge können abweichen."),19,Soft,1341);
}
