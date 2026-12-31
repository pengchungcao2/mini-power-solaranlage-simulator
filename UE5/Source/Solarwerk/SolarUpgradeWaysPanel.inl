// Drawn inside ASolarHUD::UpgradePanel while Pawn.UpgradeGuide is set.
// Rectangles and availability come from SolarUpgradeWays.inl, shared with
// the input. The page covers the paused scene like the comparison does.
{
    Box(0,0,1440,810,Panel);
    const auto Back=catalog::back;
    Chip(Back.x,Back.y,Back.w,Back.h,TEXT("Zur Anlage    ·    Esc"),false,true);
    DrawFace(281,35,Local(TEXT("Optimieren")),33,Snow,420,false,3);
    Label(282,78,TEXT("Was möchtest du ändern?"),19,Soft,560);
    auto Caps=[&](float X,float Y,const FString& Text,float Width,const FLinearColor& Tint)
    {
        FaceTracking=95;
        DrawFace(X,Y,SolarShout(Local(Text)),13.5f,Tint,Width,false,1);
        FaceTracking=0;
    };
    // Break a translated sentence at spaces. Measured at spaces only.
    auto Wrap=[&](float X,float Y,const FString& Text,float Height,const FLinearColor& Tint,float Width,int Rows)
    {
        FString Rest=Local(Text);
        for(int Row=0;Row<Rows && !Rest.IsEmpty();++Row)
        {
            int32 Cut=Rest.Len();
            if(Row+1<Rows && FaceWidth(Rest,Height,0)>Width)
            {
                int32 Fit=0;
                for(int32 K=1;K<Rest.Len();++K)
                    if(Rest[K]==TEXT(' ') && FaceWidth(Rest.Left(K),Height,0)<=Width) Fit=K;
                if(Fit) Cut=Fit;
            }
            DrawFace(X,Y+Row*(Height+5.f),Rest.Left(Cut),Height,Tint,Width,false,0);
            Rest=Cut<Rest.Len()?Rest.Mid(Cut+1):FString();
        }
    };
    // What the household owns today: modules by surface, main unit, storage.
    const auto Strip=ways::summary;
    Round(Strip.x,Strip.y+3,Strip.w,Strip.h+2,22,rgb(0x1e3c5a,.10f));
    Round(Strip.x,Strip.y,Strip.w,Strip.h,20,Ink);
    Caps(Strip.x+23,Strip.y+13,TEXT("Deine Anlage"),300,Mint);
    {
        const float Y=Strip.y+38;
        Caps(Strip.x+23,Y,TEXT("PV-Module"),200,Soft);
        const int Panels=B.count+B.balconyPanels;
        const FString Array=FString::FromInt(Panels)+(Panels==1?TEXT(" Modul  ·  "):TEXT(" Module  ·  "))+
            FString::Printf(TEXT("%d Wp"),B.householdWp());
        FString Places;
        for(int J=0;J<int(solar::Site::Park);++J)
        {
            const int Here=B.panelCountOn(solar::Site(J))+(solar::Site(J)==solar::Site::Balcony?B.balconyPanels:0);
            if(!Here) continue;
            if(!Places.IsEmpty()) Places+=TEXT("  ·  ");
            Places+=FString(Sites[J])+FString::Printf(TEXT(" %d"),Here);
        }
        Label(Strip.x+23,Y+20,Places.IsEmpty()?Array:Array+TEXT("  ·  ")+Places,19,Snow,560);
        Caps(Strip.x+640,Y,TEXT("Hauptgerät"),200,Soft);
        const int Stations=B.stationCount();
        Label(Strip.x+640,Y+20,Stations>1?FString::Printf(TEXT("%d × "),Stations)+Units[B.unit]:FString(Units[B.unit]),19,Snow,330);
        Caps(Strip.x+1010,Y,TEXT("Speicher"),200,Soft);
        const int Stored=int(B.totalStorage());
        Label(Strip.x+1010,Y+20,B.hasACStore() && !B.hasAuxiliary()?FString(UTF8_TO_TCHAR(solar::acStores[B.acStore].name)):
            Stored>0?FString::Printf(TEXT("%d Wh"),Stored):FString(TEXT("–")),19,Stored>0 || B.hasACStore()?Snow:Soft,318);
    }
    const TCHAR* const Groups[]={TEXT("Erzeugung"),TEXT("Speicher"),TEXT("Geräte")};
    const TCHAR* const Titles[]={TEXT("Solarmodule ergänzen"),TEXT("AC-Speicher ergänzen"),
        solar::streamACHeads(B.acStore)?TEXT("Hauptgerät und Gateway"):solar::replaceableHMS(B.unit)?TEXT("Wechselrichter tauschen"):
        B.unit==16?TEXT("Hauptgerät und Gateway"):B.unit==2 || B.unit==4?TEXT("Hauptgerät und Dock"):TEXT("Hauptgerät und Verbund"),
        TEXT("Weitere Fläche belegen"),TEXT("Zusatzakkus"),TEXT("Tigo-Optimierer")};
    const TCHAR* const Purposes[]={
        TEXT("Mehr Module am vorhandenen Gerät, solange Eingänge und Fläche frei sind."),
        TEXT("Lädt Überschuss über die Steckdose und gibt ihn abends ab. Der Wechselrichter bleibt."),
        solar::streamACHeads(B.acStore)?TEXT("Die PV-Kabel bleiben angeschlossen."):TEXT("Neues Hauptgerät, wenn Speicher, Leistung oder Eingänge fehlen."),
        TEXT("Garten, Fassade oder Dach dazunehmen, mit eigener Ausrichtung und eigenem Montageset."),
        TEXT("Mehr Kapazität am vorhandenen Speicher für Abend und Nacht."),
        TEXT("Holt mehr aus Modulen, die zeitweise im Schatten liegen.")};
    for(int K=0;K<ways::MovePanel;++K)
    {
        const auto R=ways::card(K);
        const auto W=ways::state(G,K);
        Round(R.x,R.y+3,R.w,R.h+2,24,rgb(0x1e3c5a,.10f));
        Round(R.x,R.y,R.w,R.h,22,W.open?Ink:Sub);
        if(W.open) Hover(R.x,R.y,R.w,R.h,22);
        Caps(R.x+24,R.y+20,Groups[K%3],240,W.open?Mint:Soft);
        // Shortcut 1 to 6 in an outlined key cap.
        Round(R.x+R.w-50,R.y+16,26,24,6,rgb(0x16242e,W.open?.50f:.22f));
        Round(R.x+R.w-48.6f,R.y+17.4f,23.2f,21.2f,4.8f,W.open?rgb(0xffffff):rgb(0xe6edf3));
        DrawFace(R.x+R.w-37,R.y+20.5f,FString::FromInt(K+1),15,W.open?Snow:Soft,20,true,1);
        DrawFace(R.x+23,R.y+44,Local(W.exchange?TEXT("Speicher tauschen"):Titles[K]),26,W.open?Snow:Soft,R.w-48,false,3);
        Wrap(R.x+24,R.y+84,W.exchange?TEXT("Andere Marke oder Kapazität wählen. Alte Zusatzakkus werden mit dem Speicher entfernt."):Purposes[K],17,Soft,R.w-48,3);
        Box(R.x+24,R.y+154,R.w-48,1,Edge);
        FString Status;
        int QuoteCents=0;
        if(!W.open)
            Status=K==ways::Modules || K==ways::Surface?
                FString(B.park()?TEXT("Kein Zubau im Solarpark"):TEXT("Kein passender PV-Platz")):
                K==ways::Shade?FString(TEXT("Nicht verfügbar")):FString(TEXT("Für diese Anlage ist kein Ausbau verfügbar."));
        else if(K==ways::Modules)
        {
            const int Free=G.panelLimit();
            Status=(Free==1?FString(TEXT("PV-Montageplatz frei")):FString::Printf(TEXT("Bis zu %d weitere Module"),Free))+
                TEXT("  ·  ")+Sites[int(W.site)];
        }
        else if(K==ways::Surface)
        {
            for(int J=0;J<int(solar::Site::Park);++J)
            {
                if(!(W.sites&(1u<<J))) continue;
                if(!Status.IsEmpty()) Status+=TEXT("  ·  ");
                Status+=Sites[J];
            }
        }
        else if(K==ways::Shade) Status=TEXT("Modul wählen");
        else if(W.exchange) Status=TEXT("Ohne Anrechnung des Altgeräts");
        else
        {
            const auto Q=solar::addon::preview(G,Pawn.Library,W.offer);
            QuoteCents=Q.dueCents;
            Status=Q.addAC()?catalog::acTitle(Q):
                Q.expansion()?FString(catalog::packTitle(Q.newPack())):FString(Units[Q.unit]);
            if(W.choices>1) Status+=FString::Printf(TEXT("  ·  +%d"),W.choices-1);
        }
        Label(R.x+24,R.y+164,Status,18,W.open?Snow:Soft,R.w-48);
        if(QuoteCents>0) Label(R.x+24,R.y+189,Euros(QuoteCents),18,Mint,170);
        // The whole card is the button. The arrow marks the ones that lead on.
        if(W.open) Arrow(R.x+R.w-38,R.y+R.h-28,8,Mint);
    }
    for(int K=ways::MovePanel;K<ways::count;++K)
    {
        const auto R=ways::card(K);
        const bool Open=ways::state(G,K).open;
        Round(R.x,R.y,R.w,R.h,20,Open?Ink:Sub);
        if(Open) Hover(R.x,R.y,R.w,R.h,20);
        Round(R.x+20,R.mid()-13,28,26,6,Panel);
        DrawFace(R.x+34,R.mid()-8,FString::FromInt(K+1),16,Open?Mint:Soft,22,true,1);
        const FString Caption=K==ways::MovePanel?
            Local(TEXT("Standort"))+TEXT("  ·  ")+Local(TEXT("Hausausrichtung"))+TEXT("  ·  ")+Local(TEXT("Modul versetzen")):
            Local(TEXT("Balkonkraftwerk und AC-Speicher"));
        DrawFace(R.x+62,R.mid()-11,Caption,22,Open?Snow:Soft,R.w-120,false,3);
        if(Open) Arrow(R.x+R.w-32,R.mid(),8,Mint);
    }
    Label(46,744,TEXT("Änderungen lassen sich kombinieren. Erst eine abschließen, dann die nächste wählen."),19,Snow,1341);
    Label(46,773,TEXT("Jede Bestellung zeigt vor dem Bezahlen den Vergleich Vorher und Nachher."),18,Soft,1341);
}
