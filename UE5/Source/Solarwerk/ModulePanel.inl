void ASolarHUD::ModulePanel(const ASolarPawn& Pawn)
{
    using namespace solarfront;
    using namespace solarui;
    using solar::TigoStatus;
    const auto& G=Pawn.Session;
    const auto& L=Pawn.Life;
    const auto& B=G.cfg;
    if(B.count<1) return;
    const int Selected=FMath::Clamp(Pawn.TigoPanel,0,B.count-1);
    const int Base=(Selected/20)*20;
    const bool Wide=B.count-Base<=10;
    const auto Q=G.tigoQuote(L,Selected);
    auto Key=[&](solarfront::Rect R,const FString& Title,bool Main=false)
    { Chip(R.x,R.y,R.w,R.h,Title,Main,false); };
    Box(29,172,916,523,Ink);
    Label(49,193,L.communication()?TEXT("Module   ·   Lokale Simulation"):TEXT("Module   ·   Leistung jetzt und Ertrag seit Beginn"),22,Mint,630);
    if(B.count>20)
    {
        Key(tigoPage(-1),TEXT("‹"));
        Key(tigoPage(1),TEXT("›"));
        Label(816,195,Base?TEXT("2 / 2"):TEXT("1 / 2"),18,Snow,100,true);
    }
    const float Power=Wide?140.f:56.f,Total=Wide?306.f:141.f;
    const float Shade=Wide?535.f:255.f, Kit=Wide?733.f:360.f;
    for(int K=0;K<(Wide?1:2);++K)
    {
        const float X=tigoRow(10*K).x;
        Label(X+11,236,Wide?TEXT("Modul"):TEXT("Nr."),16,Soft,100);
        Label(X+Power,236,TEXT("Jetzt"),16,Soft,76);
        Label(X+Total,236,TEXT("Ertrag"),16,Soft,94);
        Label(X+Shade,236,TEXT("Schatten"),16,Soft,100);
        Label(X+Kit,236,TEXT("Tigo"),16,Soft,60);
    }
    const auto Sun=L.sun();
    for(int I=Base;I<B.count && I<Base+20;++I)
    {
        const solarfront::Rect R=tigoRow(I-Base,Wide);
        const double Covered=L.coveredBySun(I,Sun);
        const bool Chosen=I==Selected;
        Box(R.x,R.y,R.w,R.h,Chosen?Teal:Sub);
        if(Chosen) Box(R.x,R.y,4,R.h,Mint);
        Hover(R.x,R.y,R.w,R.h,0);
        const float Y=R.y+8;
        Label(R.x+11,Y,FString::Printf(TEXT("%02d"),I+1),17,Chosen?Mint:Snow,37);
        Label(R.x+Power,Y,FString::Printf(TEXT("%.0f W"),L.module[I]),17,Snow,76);
        Label(R.x+Total,Y,Num(L.total.module[I],1)+TEXT(" kWh"),17,Snow,108);
        Label(R.x+Shade,Y,FString::Printf(TEXT("%.0f %%"),100.*Covered),17,Covered>.005?Mint:Soft,86);
        Label(R.x+Kit,Y,B.optimized(I)?TEXT("Aktiv"):(Q.mask&(1ULL<<I))?TEXT("Plan"):TEXT("–"),16,B.optimized(I)?Mint:Soft,68);
    }
    Box(962,172,449,523,Ink);
    Label(985,204,FString::Printf(TEXT("Modul %02d"),Selected+1),24,Mint,158);
    Key(moduleBack,TEXT("Zurück  ·  T"));
    Typeface(985,271,TEXT("Tigo TS4-A-O 725 W"),29,Snow,394,false,1);
    Label(985,315,TEXT("Simulation   ·   keine Anschlussfreigabe"),18,Soft,390);
    Box(985,353,396,1,Edge);
    const bool Offer=Q.ready() || Q.status==TigoStatus::Funds;
    if(Offer)
    {
        Label(985,363,Q.quantity>1?TEXT("Optimierer für den gemischten String"):TEXT("Nur das gewählte Modul erhält Tigo"),18,Mint,396);
        Label(985,387,FString::Printf(TEXT("%d × Tigo    ·    Gesamtpreis   %s"),Q.quantity,*Euros(Q.priceCents)),20,Snow,396);
        Label(985,411,TEXT("Ohne Versand und Montagekosten"),16,Soft,396);
        Label(985,434,FString::Printf(TEXT("Jetzt    %.0f W auf %.0f W     (%+.0f W)"),Q.beforeW,Q.afterW,Q.gainW()),18,Snow,396);
        OptimizerReturns(Pawn,Q);
        Label(985,522,Q.quantity>1?TEXT("Bei gemischten Modulen oder Winkeln"):TEXT("Einzelmontage bei gleicher Ausrichtung"),17,Soft,396);
        Label(985,543,Q.quantity>1?TEXT("erhält im Spiel jedes Modul im String Tigo."):TEXT("und Neigung im String mit eigenem MPPT."),17,Soft,396);
        Label(985,575,Euros(G.balanceCents)+TEXT(" frei"),17,Soft,199);
        Key(solarupgrade::catalog::optimizer,TEXT("Vergleichen   ·   V"));
        if(Q.ready()) Key(tigoBuy,TEXT("Tigo nachrüsten"),true);
        else Label(985,629,FString::Printf(TEXT("Es fehlen   %s"),*Euros(Q.priceCents-G.balanceCents)),21,Mint,396);
    }
    else
    {
        const TCHAR* Title=Q.status==TigoStatus::Installed?TEXT("Tigo ist installiert"):
            Q.status==TigoStatus::Micro?TEXT("Tigo im Spiel nur für Strings"):
            Q.status==TigoStatus::Clear?TEXT("Aktuell kein Schatten"):
            Q.status==TigoStatus::Incompatible?TEXT("String nicht kompatibel"):
            TEXT("Nachrüstung derzeit nicht möglich");
        const TCHAR* Why=Q.status==TigoStatus::Installed?TEXT("Die Wirkung ist bereits eingerechnet."):
            Q.status==TigoStatus::Micro?TEXT("Am Mikrowechselrichter mit eigenem MPPT"):
            Q.status==TigoStatus::Clear?TEXT("Ein verschattetes Modul auswählen."):
            Q.status==TigoStatus::Incompatible?TEXT("Modultyp oder Stringspannung passen"):
            TEXT("Anlagenstatus in der App prüfen.");
        Label(985,391,Title,22,Q.status==TigoStatus::Installed?Mint:Gold,397);
        Label(985,440,Why,18,Snow,397);
        if(Q.status==TigoStatus::Micro){
            Label(985,462,TEXT("je Modul gibt es keine Stringverluste"),18,Snow,397);
            Label(985,484,TEXT("durch schwächere Module in Reihe."),18,Snow,397);
            Label(985,516,TEXT("Am Y-Stecker teilen sich parallel"),18,Snow,397);
            Label(985,538,TEXT("geschaltete Module einen MPPT."),18,Snow,397);
        }
        if(Q.status==TigoStatus::Incompatible) Label(985,468,TEXT("in der Simulation nicht zum Optimierer."),18,Snow,397);
        Label(985,580,FString::Printf(TEXT("Verfügbar   %s"),*Euros(G.balanceCents)),18,Soft,396);
    }
    if(!Pawn.TigoConfirm) return;
    Box(0,0,1440,810,Dim);
    Box(383,229,674,359,Ink);
    Typeface(412,254,TEXT("Nachrüstung bestätigen"),30,Mint,616,false,1);
    Label(412,310,FString::Printf(TEXT("Modul %02d    ·    %d × Tigo TS4-A-O 725 W"),Selected+1,Q.quantity),22,Snow,616);
    Label(412,349,Q.quantity>1?TEXT("Alle mit „Plan“ markierten Module im String erhalten einen Tigo."):
        TEXT("Der Optimierer wird am ausgewählten Modul montiert."),18,Soft,616);
    Label(412,403,FString::Printf(TEXT("Gesamtpreis   %s"),*Euros(Q.priceCents)),24,Mint,616);
    Label(412,446,FString::Printf(TEXT("Restbudget danach   %s"),*Euros(G.balanceCents-Q.priceCents)),19,Snow,615);
    Key(tigoBack,TEXT("Abbrechen"));
    Key(tigoPay,TEXT("Kaufen & montieren"),true);
}
