// Inside ASolarHUD::UpgradePanel. A physical move keeps its quote. Site and
// orientation changes have a separate, zero-cost confirmation.
{
    const auto View=G.movePreview();
    const auto& Q=G.panelMove.offer;
    const int Slot=Pawn.UpgradePanelSlot;
    const auto Site=View.panelSite(Slot);
    const auto MPPT=solar::pvplan::plan(View);
    const auto Focus=solarpvtext::Focus(MPPT,MPPT.unsafe()?-1:Slot);
    const bool Review=Pawn.UpgradeConfirm;
    const bool Adjusting=G.panelMove.adjusted();
    const bool Moving=Q.valid();
    auto option=[&](solarfront::Rect R,bool Enabled,const FString& Title,bool Selected=false)
    {
        if(Enabled) key(R,Title,Selected);
        else
        {
            Round(R.x,R.y,R.w,R.h,14,Panel);
            Label(R.center(),R.mid()-9,Title,18,Soft,R.w-12,true);
        }
    };
    const TCHAR* Fields[]={TEXT("Neigung der Montagefläche"),TEXT("Hausausrichtung"),TEXT("Standort"),
                           TEXT("Modulausrichtung"),TEXT("Rückseitenertrag")};
    const auto ValueAt=[&](const solar::Build& Layout,int Field)->FString
    {
        const auto Surface=Layout.panelSite(Slot);
        if(Field==0) return FString::Printf(TEXT("%d°"),Layout.mountTilt(Surface));
        if(Field==2)
        {
            const auto& Point=Layout.localWeather;
            if(Point.active(Layout.city))
                return FString::Printf(TEXT("%.4f° N  %.4f° E"),Point.latitude,Point.longitude);
            return solarcity::place(Layout.city,Point);
        }
        if(Field==1 || Field==3)
        {
            // Same north-based bearing and eight directions as the home editor.
            const int Bearing=(Layout.headingDeg+(Field==3?Layout.angle(Slot):0)+540)%360;
            const TCHAR* Directions[]={TEXT("Nord"),TEXT("Nordost"),TEXT("Ost"),TEXT("Südost"),
                TEXT("Süd"),TEXT("Südwest"),TEXT("West"),TEXT("Nordwest")};
            return Local(Directions[((Bearing+22)/45)%8])+FString::Printf(TEXT("  %03d°"),Bearing);
        }
        if(!Layout.rearApplicable()) return Local(TEXT("Nicht verfügbar"));
        return Local(Layout.rearEnabled?TEXT("Ein"):TEXT("Aus"));
    };
    Round(30,30,1036,94,28,Ink);
    key(backTo,Review?TEXT("Plan ändern  ·  Esc"):TEXT("Verwerfen  ·  Esc"),false);
    DrawFace(294,43,Local(TEXT("Standort und Module ändern")),27,Snow,540,false,3);
    Label(294,82,Adjusting?Local(TEXT("Jahresvergleich"))+TEXT("  ·  Enter"):
          Local(TEXT("Ziehen oder Pfeiltasten zum Verschieben")),18,Soft,500);
    Label(880,45,TEXT("Guthaben"),17,Soft,156);
    Label(880,73,Euros(G.balanceCents),22,Mint,156);
    Box(30,173,324,527,Ink);
    Box(1022,173,388,527,Ink);
    if(Adjusting && Review)
    {
        Label(46,189,TEXT("Jahresvergleich"),22,Snow,292);
        Label(46,219,TEXT("PV ohne zusätzliche DC-Ladung"),16,Soft,292);
        const auto& Yield=G.panelMove.annualKWh;
        const double Delta=Yield[1]-Yield[0];
        auto Readout=[&](float Y,const TCHAR* Caption,double Amount,bool Signed)
        {
            Label(46,Y,Caption,17,Soft,116);
            const FString Prefix=Signed && Amount>=.05?TEXT("+"):TEXT("");
            Label(252,Y,Prefix+Num(Amount,1)+TEXT(" kWh"),18,Signed?Mint:Snow,170,true);
        };
        Readout(249,TEXT("Vorher"),Yield[0],false);
        Readout(279,TEXT("Nachher"),Yield[1],false);
        Readout(309,TEXT("Differenz"),Delta,true);
        Box(46,340,292,1,Edge);
        Label(46,352,TEXT("Kosten gesamt"),18,Snow,175);
        Label(276,352,Euros(0),19,Mint,120,true);
    }
    else
    {
        Label(46,189,TEXT("Montagefläche  ·  F"),22,Snow,292);
        Label(46,219,Modules[B.panel],17,Soft,292);
        for(int K=0;K<int(solar::Site::Park);++K)
        {
            const auto Place=solar::Site(K);
            const bool Target=(Place==B.site || Place==B.panelSite(Slot) || Place==solar::Site::Balcony)
                && B.supportsPanelSite(Place);
            option(planSite(Place),!Review && !Adjusting && Target,Sites[K],Site==Place);
        }
    }
    if(Moving)
    {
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
    }
    else
    {
        for(int Field=0;Field<4;++Field)
        {
            const bool Editable=!Review && installedField(View,Slot,Field);
            const auto Less=installedStep(Field,-1);
            option(Less,Editable,TEXT("−"));
            option(installedStep(Field,1),Editable,TEXT("+"));
            if(Field==2 && Editable)
            {
                const auto R=installedLocation;
                Round(R.x,R.y,R.w,R.h,10,Teal);
                Hover(R.x,R.y,R.w,R.h,10);
                Arrow(R.x+R.w-14,R.mid(),6,Mint);
            }
            const bool LocalPoint=Field==2 && View.localWeather.active(View.city);
            const FString Title=LocalPoint?solarcity::place(View.city,View.localWeather):Local(Fields[Field]);
            const FString KeyHint=Editable && Field==2?TEXT("  ·  K"):Editable && Field==1?TEXT("  ·  Q/E"):TEXT("");
            const float CX=Editable && Field==2?183.f:192.f;
            const float Width=Editable && Field==2?165.f:192.f;
            Label(CX,Less.y+2,Title+KeyHint,15,Soft,Width,true);
            Label(CX,Less.y+20,ValueAt(View,Field),18,Editable?Mint:Snow,Width,true);
        }
        const bool Applicable=installedField(View,Slot,4);
        option(installedRear,!Review && Applicable,Local(Fields[4])+TEXT("  ·  ")+ValueAt(View,4),
               Applicable && View.rearEnabled);
        Label(192,660,!Applicable?TEXT("Nur bei freier, bifazialer Rückseite."):
              Review?TEXT("Vorschau ohne Kauf"):TEXT("Gedrückt halten oder kurz antippen"),16,Soft,292,true);
    }

    Label(1040,189,TEXT("Modul wählen  ·  Tab"),22,Snow,352);
    Label(1040,219,solarpvtext::Detail(MPPT,Focus),17,MPPT.unsafe()?Snow:Mint,352);
    option(fewerPanels,!Review && !Adjusting && B.count>1,TEXT("‹"));
    option(morePanels,!Review && !Adjusting && B.count>1,TEXT("›"));
    Label(1216,256,FString::Printf(TEXT("Modul %d von %d"),Slot+1,B.count),20,Snow,230,true);
    if(Adjusting)
    {
        Label(1040,302,TEXT("Vorher"),18,Soft,352);
        for(int Field=0;Field<5;++Field)
        {
            const float Y=331.f+27.f*Field;
            const bool LocalPoint=Field==2 && B.localWeather.active(B.city);
            const bool Changed=Field==2?B.city!=View.city || B.localWeather!=View.localWeather:ValueAt(B,Field)!=ValueAt(View,Field);
            Label(1040,Y,LocalPoint?solarcity::place(B.city,B.localWeather):Local(Fields[Field]),16,Soft,192);
            Label(1316,Y,ValueAt(B,Field),17,Changed?Mint:Snow,151,true);
        }
        if(!Review)
        {
            option(alignPanels,true,TEXT("Zurücksetzen"));
            Label(1216,573,TEXT("Vor dem Versetzen übernehmen oder zurücksetzen."),16,Soft,352,true);
        }
    }
    else
    {
        Label(1040,303,TEXT("Pfeile bewegen um 5 cm"),17,Soft,352);
        option(shiftUp,!Review && Site!=solar::Site::Balcony,TEXT("↑"));
        option(shiftDown,!Review && Site!=solar::Site::Balcony,TEXT("↓"));
        option(shiftLeft,!Review,TEXT("‹"));
        option(shiftRight,!Review,TEXT("›"));
        option(turnLeft,!Review && Site==B.site,TEXT("90° drehen  ·  R"));
        option(turnRight,!Review,TEXT("Zurücksetzen"));
    }
    const float MessageY=Adjusting && !Review?541.f:502.f;
    if(MPPT.unsafe()) Label(1040,MessageY,solarpvtext::Advice(MPPT,Focus),17,Snow,352);
    else if(Pawn.UpgradeError) Label(1040,MessageY,Adjusting?TEXT("Keine Änderung möglich."):TEXT("Nicht möglich. Letzte Position bleibt."),17,Snow,352);
    else if(Moving && Q.dueCents>G.balanceCents) Label(1040,502,TEXT("Guthaben reicht nicht"),17,Snow,352);
    else if(Moving) Label(1040,502,Mounts[int(Site)],17,Soft,352);
    if(Review)
    {
        option(pay,Adjusting || Q.dueCents<=G.balanceCents,Adjusting?TEXT("Änderungen übernehmen"):TEXT("Kaufen & montieren"),true);
        key(action,TEXT("Plan ändern"),false);
    }
    else option(action,(Moving || Adjusting) && !MPPT.unsafe(),Adjusting?TEXT("Jahresvergleich"):TEXT("Vergleichen"),true);
}
