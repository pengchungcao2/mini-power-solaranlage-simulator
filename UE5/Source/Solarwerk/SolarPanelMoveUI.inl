// Inside ASolarHUD::UpgradePanel. Keep the two existing planning sidebars,
// the common camera strip and the separate review/payment buttons.
{
    const auto View=G.movePreview();
    const auto& Q=G.panelMove.offer;
    const int Slot=Pawn.UpgradePanelSlot;
    const auto Site=View.panelSite(Slot);
    const auto MPPT=solar::pvplan::plan(View);
    const auto Focus=solarpvtext::Focus(MPPT,MPPT.unsafe()?-1:Slot);
    const bool Review=Pawn.UpgradeConfirm;
    auto option=[&](solarfront::Rect R,bool Enabled,const FString& Title,bool Selected=false)
    {
        if(Enabled) key(R,Title,Selected);
        else
        {
            Round(R.x,R.y,R.w,R.h,14,Panel);
            Label(R.center(),R.mid()-9,Title,18,Soft,R.w-12,true);
        }
    };
    Round(30,30,1036,94,28,Ink);
    key(backTo,Review?TEXT("Plan ändern  ·  Esc"):TEXT("Verwerfen  ·  Esc"),false);
    DrawFace(294,43,Local(TEXT("Modul versetzen")),27,Snow,458,false,3);
    Label(294,82,TEXT("Ziehen oder Pfeiltasten zum Verschieben"),18,Soft,500);
    Label(880,45,TEXT("Guthaben"),17,Soft,156);
    Label(880,73,Euros(G.balanceCents),22,Mint,156);
    Box(30,173,324,527,Ink);
    Box(1022,173,388,527,Ink);
    Label(46,189,TEXT("Montagefläche  ·  F"),22,Snow,292);
    Label(46,219,Modules[B.panel],17,Soft,292);
    for(int K=0;K<int(solar::Site::Park);++K)
    {
        const auto Place=solar::Site(K);
        const bool Target=(Place==B.site || Place==B.panelSite(Slot) || Place==solar::Site::Balcony)
            && B.supportsPanelSite(Place);
        option(planSite(Place),!Review && Target,Sites[K],Site==Place);
    }
    Box(46,398,292,1,Edge);
    Label(46,416,TEXT("Vorher"),17,Soft,292);
    Label(46,439,Local(Sites[int(B.panelSite(Slot))])+TEXT("   ·   ")+
          Local(B.portrait(Slot)?TEXT("Hochkant"):TEXT("Quer")),20,Snow,292);
    Label(46,476,TEXT("Nachher"),17,Soft,292);
    Label(46,499,Local(Sites[int(Site)])+TEXT("   ·   ")+Local(View.portrait(Slot)?TEXT("Hochkant"):TEXT("Quer")),20,Mint,292);
    Box(46,541,292,1,Edge);
    auto price=[&](float Y,const TCHAR* Caption,int Amount,bool Total)
    {
        Label(46,Y,Caption,18,Total?Snow:Soft,165);
        Label(276,Y,Euros(Amount),19,Total?Mint:Snow,120,true);
    };
    price(560,TEXT("Montageset"),Q.mountingCents,false);
    price(592,TEXT("DC-Kabel"),Q.cableCents,false);
    price(642,TEXT("Kosten gesamt"),Q.dueCents,true);

    Label(1040,189,TEXT("Modul wählen  ·  Tab"),22,Snow,352);
    Label(1040,219,solarpvtext::Detail(MPPT,Focus),17,MPPT.unsafe()?Snow:Mint,352);
    option(fewerPanels,!Review && B.count>1,TEXT("‹"));
    option(morePanels,!Review && B.count>1,TEXT("›"));
    Label(1216,256,FString::Printf(TEXT("Modul %d von %d"),Slot+1,B.count),20,Snow,230,true);
    Label(1040,303,TEXT("Pfeile bewegen um 5 cm"),17,Soft,352);
    option(shiftUp,!Review && Site!=solar::Site::Balcony,TEXT("↑"));
    option(shiftDown,!Review && Site!=solar::Site::Balcony,TEXT("↓"));
    option(shiftLeft,!Review,TEXT("‹"));
    option(shiftRight,!Review,TEXT("›"));
    option(turnLeft,!Review && Site==B.site,TEXT("90° drehen  ·  R"));
    option(turnRight,!Review,TEXT("Zurücksetzen"));
    if(MPPT.unsafe()) Label(1040,502,solarpvtext::Advice(MPPT,Focus),17,Snow,352);
    else if(Pawn.UpgradeError) Label(1040,502,TEXT("Nicht möglich. Letzte Position bleibt."),17,Snow,352);
    else if(Q.dueCents>G.balanceCents) Label(1040,502,TEXT("Guthaben reicht nicht"),17,Snow,352);
    else if(Q.valid()) Label(1040,502,Mounts[int(Site)],17,Soft,352);
    if(Review)
    {
        option(pay,Q.dueCents<=G.balanceCents,TEXT("Kaufen & montieren"),true);
        key(action,TEXT("Plan ändern"),false);
    }
    else option(action,Q.valid() && !MPPT.unsafe(),TEXT("Optimierung vergleichen"),true);
}
