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
        if(O.movesPanel())
            Project=Local(TEXT("Modul versetzen"))+TEXT("   ·   ")+Local(Sites[int(O.site)]);
        else if(O.addPanel())
            Project=FString::Printf(TEXT("%d × %s   ·   %s   ·   +%d Wp"),O.quantity,Modules[O.panel],
                                    Sites[int(O.site)],O.watts*O.quantity);
        else if(O.addAC())
            Project=solarupgrade::catalog::acTitle(O)+TEXT("   ·   ")+
                (G.cfg.dualHMS()?FString(TEXT("Beide Wechselrichter bleiben angeschlossen")):
                 FString(Units[O.from])+TEXT(" bleibt angeschlossen"));
        else if(O.extendAC()) Project=UTF8_TO_TCHAR(solar::acStores[O.acStore].name);
        else if(O.valid())
        {
            Project=FString::Printf(TEXT("Gerät %d   ·   %s"),O.station+1,Units[O.unit]);
            if(O.newPacks()) Project+=FString::Printf(TEXT("   +   %d × %s"),O.newPacks(),solarupgrade::catalog::packTitle(O.newPack()));
            if(O.newDock()) Project+=FString(TEXT("   +   "))+UTF8_TO_TCHAR(O.dockName());
        }
    }
    if(!Optimizer && (Q.Offer.addAC() || Q.Offer.extendAC()) && !Q.Offer.legacyACSet() && Q.Offer.newPacks())
        Project+=FString::Printf(TEXT("   +   %d × "),Q.Offer.newPacks())+solarupgrade::catalog::packTitle(Q.Offer.newPack());
    Box(0,0,1440,810,Panel);
    const auto Back=solarupgrade::catalog::back;
    const bool Checkout=Pawn.UpgradeConfirm || Pawn.TigoConfirm;
    Chip(Back.x,Back.y,Back.w,Back.h,Checkout?TEXT("Angebot prüfen"):TEXT("Zurück   ·   Esc"),false,true);
    Typeface(281,38,TEXT("Optimierung vergleichen"),32,Snow,419,false,1);
    Label(904,48,FString::Printf(TEXT("%02d.%02d.%04d"),L.day,L.month,L.year),21,Mint,168);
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
    const bool MissingBefore=solar::meterprice::missingCost(G);
    const bool MissingAfter=MissingBefore || D.missingCost;
    const bool Valid=!MissingAfter && Original>0. && Future>0.;
    const FString OpenCost=Local(TEXT("Kosten offen"));
    const double Before=Valid?100.*D.before/Original:0.,After=Valid?100.*D.after/Future:0.;
    const auto Signed=[](double N)
    { return (N>=.005?FString(TEXT("+")):FString())+Num(std::abs(N)<.005?0.:N,2); };
    // Tracked caps over a figure in the display face, as on the live dashboard.
    auto Caps=[&](float X,float Y,const FString& Text,float Width,bool Center,const FLinearColor& Tint)
    {
        FaceTracking=95;
        DrawFace(X,Y,SolarShout(Local(Text)),13.5f,Tint,Width,Center,1);
        FaceTracking=0;
    };
    auto Summary=[&](int I,const TCHAR* Caption,const FString& Value,const FLinearColor& Tint)
    {
        const float X=44.f+341.f*I;
        Round(X,146,329,100,22,rgb(0x1e3c5a,.10f));
        Round(X,143,329,100,20,Ink);
        Caps(X+20,159,Caption,289,false,Soft);
        DrawFace(X+19,185,Local(Value),32,Tint,289,false,3);
    };
    Summary(0,TEXT("Mehrinvestition netto"),D.missingCost?OpenCost:Money(D.cost),Snow);
    Summary(1,TEXT("Mehrersparnis pro Jahr"),Money(D.annual,true),D.annual<-.005?Coral:Mint);
    Summary(2,TEXT("Amortisation der Optimierung"),D.missingCost?OpenCost:D.years<0.?FString(TEXT("Nicht erreicht")):Duration(D.years),Mint);
    Summary(3,TEXT("Änderung der Jahresrendite"),MissingAfter?OpenCost:Valid?Signed(After-Before)+TEXT(" Prozentpunkte"):FString(TEXT("–")),
            After<Before-.005?Coral:Mint);
    Round(44,265,1352,406,24,rgb(0x1e3c5a,.10f));
    Round(44,262,1352,406,22,Ink);
    Caps(67,277,TEXT("Jahresvergleich"),360,false,Soft);
    Caps(579,277,TEXT("Vorher"),256,true,Soft);
    Caps(901,277,TEXT("Nachher"),256,true,Mint);
    Caps(1211,277,TEXT("Differenz"),290,true,Soft);
    Box(67,299,1304,1,Edge);
    // One row per figure. An arrow shows the direction of the change, its
    // colour whether that direction helps the household.
    const float Pitch=26.5f;
    auto Row=[&](int I,const TCHAR* Caption,const FString& A,const FString& B,const FString& Change,int Direction,int Verdict)
    {
        const float Y=306.f+Pitch*I;
        const auto Tone=Verdict>0?Mint:Verdict<0?Coral:Soft;
        Label(67,Y+1,Caption,19,Snow,361);
        const bool CostRow=I==0 || I==10 || I==11;
        const bool OpenChange=I==0?D.missingCost:CostRow && MissingAfter;
        Label(579,Y,CostRow && MissingBefore?OpenCost:A,20,Soft,268,true);
        Typeface(901,Y,CostRow && MissingAfter?OpenCost:B,20,Snow,268,true,1);
        Typeface(1221,Y,OpenChange?OpenCost:Change,20,OpenChange?Soft:Tone,250,true,1);
        if(Direction && !OpenChange)
        {
            const float X=1084.f,Mid=Y+10.f,Tip=Mid-6.f*Direction;
            Line(X,Mid+6.f*Direction,X,Tip,2.2f,Tone);
            Line(X,Tip,X-4.5f,Tip+4.5f*Direction,2.2f,Tone);
            Line(X,Tip,X+4.5f,Tip+4.5f*Direction,2.2f,Tone);
        }
    };
    // Lower is better for costs and grid energy. Neutral rows only inform.
    auto Metric=[&](int I,const TCHAR* Caption,double A,double B,const TCHAR* UnitName,bool Lower=false,bool Neutral=false)
    {
        const bool Currency=!UnitName[0];
        const double Diff=B-A;
        auto Value=[&](double V,bool Sign=false)
        { return Currency?Money(V,Sign):(Sign?Signed(V):Num(V,2))+UnitName; };
        const bool Same=std::abs(Diff)<.005;
        Row(I,Caption,Value(A),Value(B),Value(Diff,true),Same?0:Diff>0.?1:-1,Neutral || Same?0:(Diff<0.)==Lower?1:-1);
    };
    const TCHAR* const Energy=TEXT(" kWh");
    Metric(0,TEXT("Investition gesamt"),Original,Future,TEXT(""),true);
    Metric(1,TEXT("PV-Erzeugung"),D.prior.pv,D.planned.pv,Energy);
    Metric(2,TEXT("Selbst verbraucht"),D.prior.used,D.planned.used,Energy);
    Metric(3,TEXT("Netzbezug"),D.prior.gridIn,D.planned.gridIn,Energy,true);
    Metric(4,TEXT("Einspeisung ohne Vergütung"),D.prior.gridOut,D.planned.gridOut,Energy,false,true);
    Metric(5,TEXT("Stromrechnung"),D.billBefore,D.billAfter,TEXT(""),true);
    Metric(6,TEXT("Gesparte Stromkosten"),D.before,D.after,TEXT(""));
    // Nameplate capacity of everything installed, before and after the order.
    const double StoreBefore=(Optimizer?G.cfg.storage():double(Q.Offer.beforeWh))*.001;
    const double StoreAfter=(Optimizer?G.cfg.storage():double(Q.Offer.afterWh))*.001;
    Metric(7,TEXT("Speicherkapazität"),StoreBefore,StoreAfter,Energy);
    {
        const bool Known=D.prior.load>.005 && D.planned.load>.005;
        const double A=Known?100.*D.prior.used/D.prior.load:0.,B=Known?100.*D.planned.used/D.planned.load:0.;
        const bool Same=std::abs(B-A)<.005;
        if(Known) Row(8,TEXT("Autarkie"),Num(A,1)+TEXT(" %"),Num(B,1)+TEXT(" %"),Signed(B-A)+TEXT(" %-Punkte"),
                      Same?0:B>A?1:-1,Same?0:B>A?1:-1);
        else Row(8,TEXT("Autarkie"),TEXT("–"),TEXT("–"),TEXT("–"),0,0);
    }
    Metric(9,TEXT("CO2 vermieden"),D.prior.used*solar::kgPerKWh,D.planned.used*solar::kgPerKWh,TEXT(" kg"));
    {
        // Whole installation: everything paid so far against one year's saving.
        const double A=solar::economics::payback(Original,D.before),B=solar::economics::payback(Future,D.after);
        const bool Known=A>=0. && B>=0.,Same=Known && std::abs(B-A)<.005;
        Row(10,TEXT("Amortisation gesamt"),A<0.?FString(TEXT("–")):Duration(A),B<0.?FString(TEXT("–")):Duration(B),
            Known?Signed(B-A)+TEXT(" Jahre"):FString(TEXT("–")),!Known || Same?0:B>A?1:-1,!Known || Same?0:B<A?1:-1);
    }
    {
        const bool Same=std::abs(After-Before)<.005;
        Row(11,TEXT("Jahresrendite gesamt"),Original>0.?Num(100.*D.before/Original,2)+TEXT(" %"):FString(TEXT("–")),
            Valid?Num(After,2)+TEXT(" %"):FString(TEXT("–")),Valid?Signed(After-Before)+TEXT(" %-Punkte"):FString(TEXT("–")),
            !Valid || Same?0:After>Before?1:-1,!Valid || Same?0:After>Before?1:-1);
    }
    Box(67,627,1304,1,Edge);
    Label(67,637,TEXT("Saldo des Ausbaus nach dem ersten Jahr"),20,Snow,555);
    Label(874,638,TEXT("Mehrersparnis minus Zusatzkosten"),19,Soft,342,true);
    Typeface(1221,635,D.missingCost?OpenCost:Money(D.net,true),23,D.missingCost?Soft:D.net<-.005?Coral:Mint,250,true,1);
    Label(46,678,TEXT("Jahresrendite = jährliche Ersparnis ÷ Gesamtinvestition. Die Amortisation gilt hier nur für den Ausbau."),18,Snow,1341);
    // Result of the per-input check for the planned array, when the order changes it.
    if(E->CheckInputs)
    {
        const int K=solarpvtext::Focus(E->Inputs);
        const bool Unsafe=E->Inputs.unsafe(),Lossy=!Unsafe && E->Loss.discourage();
        const FString Finding=solarpvtext::Detail(E->Inputs,K)+TEXT(" · ")+
            (Lossy?solarpvtext::Loss(E->Loss):solarpvtext::Advice(E->Inputs,K));
        Label(46,701,Unsafe?FString(TEXT("Nicht zulässig · "))+Finding:Lossy?FString(TEXT("Nicht empfohlen · "))+Finding:Finding,18,
              Unsafe || Lossy?Coral:Mint,1341);
    }
    const bool MoreStorage=!Optimizer && Q.Offer.afterWh>Q.Offer.beforeWh && G.settledPolicy!=solar::Policy::Direct;
    const auto ReserveText=[&](int Wh,double Share)
    {
        return Wh?Num(Share*100.,1)+TEXT(" %  (")+Num(Wh*Share,0)+TEXT(" Wh)"):FString(TEXT("–"));
    };
    Label(46,724,Q.Offer.replacesStorage() && L.backupStored()>Q.Offer.afterWh?
        FString(TEXT("Die Startladung ist auf die neue Kapazität begrenzt. Haushalt und Wetter bleiben gleich.")):MoreStorage?
        Local(TEXT("Reserve"))+TEXT("   ·   ")+Local(TEXT("Vorher"))+TEXT("   ")+ReserveText(Q.Offer.beforeWh,E->ReserveBefore)+
            TEXT("    →    ")+Local(TEXT("Nachher"))+TEXT("   ")+ReserveText(Q.Offer.afterWh,E->ReserveAfter):
        FString(TEXT("Beide Varianten starten mit derselben Energiemenge in Wh und nutzen denselben Haushalt und Wetterverlauf.")),18,Soft,1341);
    if(MoreStorage)
    {
        Label(46,748,TEXT("Mehr Speicher spart nur dann Stromkosten, wenn Überschüsse später Netzstrom ersetzen."),18,Soft,898);
        Label(1165,748,FString(TEXT("Entladung   "))+Num(D.prior.discharge,2)+TEXT(" › ")+Num(D.planned.discharge,2)+TEXT(" kWh"),18,Mint,410,true);
    }
    Label(46,MoreStorage?772.f:748.f,TEXT("Modell ohne Zufallsstörungen, Finanzierung, Alterung oder Wartung. Die tatsächlichen Erträge können abweichen."),18,Soft,1341);
}

// The same year in figures on the 3D comparison, below the two views: two
// blocks of six rows. The alternative tariff trial stays outside the bill,
// return and payback of this installation.
void ASolarHUD::UpgradeFigures(const ASolarPawn& Pawn,double GainBefore,double GainAfter,int OfferBefore,int OfferAfter)
{
    using namespace solarui;
    using namespace solarreturns;
    const auto& G=Pawn.Session;
    const auto& L=Pawn.Life;
    const int Source=Pawn.AppView==8?Pawn.TestBench.previousView:Pawn.AppView;
    const bool Optimizer=Source==4 || Pawn.UpgradePlan==solarupgrade::catalog::tigo;
    Selection Q(Optimizer?Kind::Optimizer:Kind::Retrofit);
    Q.Exact=true;
    if(Optimizer) Q.Tigo=G.tigoQuote(L,Pawn.TigoPanel);
    else Q.Offer=G.upgradeOffer(Pawn.UpgradeChoice);
    const auto Sheet=solartestui::pairFigures(Pawn.PairLift);
    Round(Sheet.x,Sheet.y+3,Sheet.w,Sheet.h,18,rgb(0x1e3c5a,.10f));
    Round(Sheet.x,Sheet.y,Sheet.w,Sheet.h,16,Ink);
    const auto* E=Read(Pawn,Q);
    if(!E || !E->Change.valid)
    {
        Label(720,Sheet.y+86,E?TEXT("Diese Variante ist derzeit nicht berechenbar."):
            TEXT("Beide Anlagen werden für dasselbe Jahr simuliert …"),20,Soft,1120,true);
        return;
    }
    const auto& D=E->Change;
    const auto Coral=Snow.R+Snow.G+Snow.B>1.5f?rgb(0xff9f73):rgb(0xc9501c);
    const double Original=G.receipt.total*.01+G.upgrade.spentCents*.01;
    const double Future=Original+D.cost;
    const bool MissingBefore=solar::meterprice::missingCost(G);
    const bool MissingAfter=MissingBefore || D.missingCost;
    const bool Valid=!MissingAfter && Original>0. && Future>0.;
    const FString OpenCost=Local(TEXT("Kosten offen"));
    const double SavedBefore=D.before,SavedAfter=D.after;
    const double Before=Valid?100.*SavedBefore/Original:0.,After=Valid?100.*SavedAfter/Future:0.;
    const auto Signed=[](double N)
    { return (N>=.005?FString(TEXT("+")):FString())+Num(std::abs(N)<.005?0.:N,2); };
    const float Pitch=23.f,BlockWidth=692.f;
    for(int Block=0;Block<2;++Block)
    {
        const float X=Sheet.x+22.f+BlockWidth*Block;
        FaceTracking=95;
        DrawFace(X,Sheet.y+10,SolarShout(Local(TEXT("Jahresvergleich"))),13.5f,Soft,230,false,1);
        DrawFace(X+322,Sheet.y+10,SolarShout(Local(TEXT("Vorher"))),13.5f,Soft,118,true,1);
        DrawFace(X+446,Sheet.y+10,SolarShout(Local(TEXT("Nachher"))),13.5f,Mint,118,true,1);
        DrawFace(X+596,Sheet.y+10,SolarShout(Local(TEXT("Differenz"))),13.5f,Soft,132,true,1);
        FaceTracking=0;
        Box(X,Sheet.y+29,662,1,Edge);
    }
    // One row per figure, six to a block. The arrow shows the direction of
    // the change, its colour whether that direction helps the household.
    auto Row=[&](int I,const TCHAR* Caption,const FString& A,const FString& B,const FString& Change,int Direction,int Verdict)
    {
        const float X=Sheet.x+22.f+BlockWidth*(I/6),Y=Sheet.y+34.f+Pitch*(I%6);
        const auto Tone=Verdict>0?Mint:Verdict<0?Coral:Soft;
        Label(X,Y+1,Caption,16,Snow,236);
        const bool CostRow=I==0 || I==10 || I==11;
        const bool OpenChange=I==0?D.missingCost:CostRow && MissingAfter;
        Label(X+322,Y,CostRow && MissingBefore?OpenCost:A,16.5f,Soft,118,true);
        Typeface(X+446,Y,CostRow && MissingAfter?OpenCost:B,16.5f,Snow,118,true,1);
        Typeface(X+596,Y,OpenChange?OpenCost:Change,16.5f,OpenChange?Soft:Tone,132,true,1);
        if(Direction && !OpenChange)
        {
            const float At=X+517.f,Mid=Y+9.f,Tip=Mid-5.f*Direction;
            Line(At,Mid+5.f*Direction,At,Tip,2.f,Tone);
            Line(At,Tip,At-4.f,Tip+4.f*Direction,2.f,Tone);
            Line(At,Tip,At+4.f,Tip+4.f*Direction,2.f,Tone);
        }
    };
    auto Metric=[&](int I,const TCHAR* Caption,double A,double B,const TCHAR* UnitName,bool Lower=false,bool Neutral=false)
    {
        const bool Currency=!UnitName[0];
        const double Diff=B-A;
        auto Value=[&](double V,bool Sign=false)
        { return Currency?Money(V,Sign):(Sign?Signed(V):Num(V,2))+UnitName; };
        const bool Same=std::abs(Diff)<.005;
        Row(I,Caption,Value(A),Value(B),Value(Diff,true),Same?0:Diff>0.?1:-1,Neutral || Same?0:(Diff<0.)==Lower?1:-1);
    };
    const TCHAR* const Energy=TEXT(" kWh");
    Metric(0,TEXT("Investition gesamt"),Original,Future,TEXT(""),true);
    Metric(1,TEXT("PV-Erzeugung"),D.prior.pv,D.planned.pv,Energy);
    Metric(2,TEXT("Selbst verbraucht"),D.prior.used,D.planned.used,Energy);
    Metric(3,TEXT("Netzbezug"),D.prior.gridIn,D.planned.gridIn,Energy,true);
    Metric(4,TEXT("Einspeisung ohne Vergütung"),D.prior.gridOut,D.planned.gridOut,Energy,false,true);
    Metric(5,TEXT("Stromrechnung"),D.billBefore,D.billAfter,TEXT(""),true);
    Metric(6,TEXT("Gesparte Stromkosten"),SavedBefore,SavedAfter,TEXT(""));
    const double StoreBefore=(Optimizer?G.cfg.storage():double(Q.Offer.beforeWh))*.001;
    const double StoreAfter=(Optimizer?G.cfg.storage():double(Q.Offer.afterWh))*.001;
    Metric(7,TEXT("Speicherkapazität"),StoreBefore,StoreAfter,Energy);
    {
        const bool Known=D.prior.load>.005 && D.planned.load>.005;
        const double A=Known?100.*D.prior.used/D.prior.load:0.,B=Known?100.*D.planned.used/D.planned.load:0.;
        const bool Same=std::abs(B-A)<.005;
        if(Known) Row(8,TEXT("Autarkie"),Num(A,1)+TEXT(" %"),Num(B,1)+TEXT(" %"),Signed(B-A)+TEXT(" %-Punkte"),
                      Same?0:B>A?1:-1,Same?0:B>A?1:-1);
        else Row(8,TEXT("Autarkie"),TEXT("–"),TEXT("–"),TEXT("–"),0,0);
    }
    Metric(9,TEXT("CO2 vermieden"),D.prior.used*solar::kgPerKWh,D.planned.used*solar::kgPerKWh,TEXT(" kg"));
    {
        const double A=solar::economics::payback(Original,SavedBefore),B=solar::economics::payback(Future,SavedAfter);
        const bool Known=A>=0. && B>=0.,Same=Known && std::abs(B-A)<.005;
        Row(10,TEXT("Amortisation gesamt"),A<0.?FString(TEXT("–")):Duration(A),B<0.?FString(TEXT("–")):Duration(B),
            Known?Signed(B-A)+TEXT(" Jahre"):FString(TEXT("–")),!Known || Same?0:B>A?1:-1,!Known || Same?0:B<A?1:-1);
    }
    {
        const bool Same=std::abs(After-Before)<.005;
        Row(11,TEXT("Jahresrendite gesamt"),Original>0.?Num(100.*D.before/Original,2)+TEXT(" %"):FString(TEXT("–")),
            Valid?Num(After,2)+TEXT(" %"):FString(TEXT("–")),Valid?Signed(After-Before)+TEXT(" %-Punkte"):FString(TEXT("–")),
            !Valid || Same?0:After>Before?1:-1,!Valid || Same?0:After>Before?1:-1);
    }
    Box(Sheet.x+22,Sheet.y+173,Sheet.w-44,1,Edge);
    if(OfferBefore>=0 || OfferAfter>=0)
    {
        constexpr const TCHAR* Tariffs[]={TEXT("aWATTar"),TEXT("Rheine"),TEXT("aWATTar *"),TEXT("Rheine *")};
        auto Share=[&](const TCHAR* Side,double Gain,int Offer)
        {
            return Local(Side)+TEXT("  ")+(Offer>=0 && Offer<4?FString(Tariffs[Offer])+TEXT("  ")+Money(Gain,true):FString(TEXT("–")));
        };
        DrawFace(Sheet.x+22,Sheet.y+178,Local(TEXT("Tarif separat"))+TEXT("   ·   ")+
            Share(TEXT("Vorher"),GainBefore,OfferBefore)+TEXT("   ·   ")+Share(TEXT("Nachher"),GainAfter,OfferAfter),15.5f,Soft,820,false,1);
    }
    const double Balance=D.net;
    Label(Sheet.x+1110,Sheet.y+178,TEXT("Saldo des Ausbaus nach dem ersten Jahr"),15.5f,Soft,340,true);
    Typeface(Sheet.x+1330,Sheet.y+176,D.missingCost?OpenCost:Money(Balance,true),17,D.missingCost?Soft:Balance<-.005?Coral:Mint,110,true,1);
}
