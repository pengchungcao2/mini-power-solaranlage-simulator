void ASolarHUD::FirstPanel(const ASolarPawn& Pawn)
{
    using namespace solarui;
    using Topic=solarintro::Page;
    const auto& Intro=Pawn.FirstGuide;
    const auto TopicId=Intro.page;
    if(!Intro.open()) return;
    static constexpr const TCHAR* Copy[][7]={
        {TEXT("Willkommen bei Mini Power"),
         TEXT("Mit F10 öffnest du die Einstellungen."),
         TEXT("Mit F2 findest du die Spielhinweise und die Einführung.")},
        {TEXT("Was bringt dir eine Solaranlage?"),
         TEXT("Vergleiche, welche Anlage zu deinem Zuhause passt."),
         TEXT("Plane die Montage und prüfe, wie viel Strom und Geld du sparst."),
         TEXT("Geld, Bestellungen und Freigaben gelten nur im Spiel. Alle Erträge sind Schätzungen."),
         TEXT("Keine Montageanleitung. Reale Anlagen von einer Elektrofachkraft prüfen lassen.")},
        {TEXT("Deine Anlage in drei Schritten"),
         TEXT("Planen"),
         TEXT("Wähle Standort und Technik."),
         TEXT("Installieren"),
         TEXT("Montiere und verbinde die Geräte."),
         TEXT("Betreiben"),
         TEXT("Beobachte Ertrag und Kosten.")},
        {TEXT("Wie möchtest du spielen?"),
         TEXT("Mit Einführung"),
         TEXT("Bei neuen Funktionen bekommst du einmalig einen Tipp."),
         TEXT("Ohne Einführung"),
         TEXT("Du spielst direkt weiter, ohne zusätzliche Tipps."),
         TEXT("Du kannst deine Wahl unter F2 jederzeit ändern.")},
        {TEXT("Geräteauswahl"),
         TEXT("Öffne die Geräteauswahl im Hauptmenü mit K."),
         TEXT("Klicke auf die Bilder der Geräte, die du nutzen möchtest."),
         TEXT("Ein Häkchen zeigt die Auswahl. Mit Enter speicherst du sie.")},
        {TEXT("Wo soll deine Anlage stehen?"),
         TEXT("Wähle den Standort für die Wetterdaten und richte das Haus am Kompass aus."),
         TEXT("Lege fest, ob die Module aufs Dach, an den Balkon oder in den Garten kommen."),
         TEXT("Prüfe Neigung und Schatten. Beides verändert den Ertrag.")},
        {TEXT("Richte dein Zuhause ein"),
         TEXT("Wähle unter Einrichten zuerst die Etage, dann Möbel oder Elektrogeräte."),
         TEXT("Füge Geräte hinzu und verschiebe sie im Grundriss oder in der 3D-Ansicht."),
         TEXT("Prüfe Leistung und Nutzungszeiten der Geräte für deinen Verbrauch.")},
        {TEXT("Welche Anlage passt zu dir?"),
         TEXT("Lass passende Kombinationen berechnen oder wähle deine Anlage selbst."),
         TEXT("Nutze deinen Jahresverbrauch oder schätze ihn mit Geräten und Nutzungszeiten."),
         TEXT("Prüfe vor der Berechnung den Stromtarif und die verfügbare Fläche.")},
        {TEXT("Empfehlungen eingrenzen"),
         TEXT("Die kürzeste Amortisationszeit steht zuerst. Dein Budget filtert die Liste nicht."),
         TEXT("Filtere nach Modulzahl, Speichergröße und Amortisationszeit."),
         TEXT("Öffne eine Zeile für Kosten und Ersparnis. Vergleiche auch ohne Speicher.")},
        {TEXT("Deine Anlage im Betrieb"),
         TEXT("Verfolge Stromfluss, Guthaben und Ersparnis. Mit K hältst du die Zeit an."),
         TEXT("Öffne die Hausansicht für deine Geräte und prüfe ihre Nutzungszeiten."),
         TEXT("Prüfe einzelne Module auf Schatten und vergleiche ihre Leistung.")},
        {TEXT("Was lohnt sich nachträglich?"),
         TEXT("Mit Optimieren kannst du Module versetzen und Speicher nachrüsten."),
         TEXT("Vergleiche Jahresertrag und Kosten vor und nach der Änderung."),
         TEXT("Übernimm den Vorschlag erst, wenn er zu dir passt."),
         TEXT("Hier prüfst du passende Speicher. Erst nach deiner Bestätigung wird im Spiel bestellt.")},
        {TEXT("Anlagen fair vergleichen"),
         TEXT("Lass A als Referenz. Wechsle das Gerät in B mit Q und E. Für C klickst du auf die Pfeile."),
         TEXT("Mit J öffnest du die Jahresbilanz. B und C zeigen, wann sich der Aufpreis gegenüber A lohnt."),
         TEXT("Unter Rechenweg findest du die Annahmen und die Berechnung."),
         TEXT("Mit L oder dem Pfeil kommst du zurück. Der Test ändert deine Anlage nicht."),
         TEXT("Wähle zuerst ein Jahr. Sonst endet der Test schon nach dem gewählten kürzeren Zeitraum."),
         TEXT("Klicke auf „Zum Ende“, um das ganze Jahr zu berechnen. Öffne danach die Bilanz.")},
        {TEXT("Schatten prüfen"),
         TEXT("Platziere Bäume und Gebäude dort, wo sie in Wirklichkeit stehen."),
         TEXT("Passe Höhe und Abstand an. Prüfe die Schatten zu verschiedenen Tageszeiten."),
         TEXT("Vergleiche den Ertrag mit und ohne Hindernis.")},
        {TEXT("Leistung je Modul"),
         TEXT("Wähle ein Modul und prüfe seine aktuelle Leistung."),
         TEXT("Achte auf Tageszeit, Ausrichtung und Schatten, wenn sich die Werte unterscheiden.")},
        {TEXT("Geräte im Haushalt"),
         TEXT("Stelle für jedes Gerät Leistung und Nutzungszeiten ein."),
         TEXT("Verschiebe den Verbrauch in sonnige Stunden und beobachte den Netzbezug.")},
        {TEXT("Modul, Wechselrichter und Speicher"),
         TEXT("Wp ist die Nennleistung der Module. Der Wechselrichter begrenzt die AC-Leistung."),
         TEXT("Ein Speicher kann Überschüsse für später aufheben. Vergleiche auch die Mehrkosten."),
         TEXT("Bei geeigneten Modulen kannst du den Ertrag der Rückseite ein- und ausschalten.")},
        {TEXT("Vom Modul zur Steckdose"),
         TEXT("Verschiebe die Module auf der freien Fläche. Prüfe auch die Neigung."),
         TEXT("Unter Technik platzierst du Wechselrichter und Speicher nahe der AC-Steckdose."),
         TEXT("Prüfe unter Leitungen die Kabellänge, bevor du das Material bestellst.")},
        {TEXT("Was zeigt die Solar-App?"),
         TEXT("Prüfe Erzeugung, Verbrauch und Netzbezug für denselben Zeitraum."),
         TEXT("Bei erreichter Entladegrenze behält der Speicher seine Reserve."),
         TEXT("Auch bei Sonne kann das Haus Strom zukaufen, etwa bei hoher Last oder Netzladung.")},
        {TEXT("Wann rechnet sich die Anlage?"),
         TEXT("Die jährliche Ersparnis ist die Differenz der Stromkosten mit und ohne Anlage."),
         TEXT("Für die einfache Amortisation teilst du die Investition durch die jährliche Ersparnis."),
         TEXT("Fehlen Preise oder ist die Ersparnis nicht positiv, ist keine verlässliche Zeit verfügbar.")},
        {TEXT("Das E-Auto laden"),
         TEXT("Prüfe, wann das Auto zu Hause ist und wie viel Energie es braucht."),
         TEXT("Vergleiche das Laden bei Sonne mit dem Strombezug am Abend.")},
        {TEXT("Störungen erkennen"),
         TEXT("Prüfe zuerst die Meldung. Ein WLAN-Ausfall ist kein Stromausfall."),
         TEXT("Bei verschmutzten Modulen kannst du die Wirkung der Reinigung vergleichen.")},
        {TEXT("Deine Verbrauchsdaten"),
         TEXT("Kennst du den Jahresverbrauch, zähle bereits enthaltene Geräte nicht doppelt."),
         TEXT("Ohne Jahreswert kannst du Geräte wählen und Leistung und Laufzeiten ändern."),
         TEXT("Alternativ kannst du passende Messwerte aus einer CSV-Datei einlesen.")},
        {TEXT("Dein Stromtarif"),
         TEXT("Der Arbeitspreis gilt für jede bezogene Kilowattstunde."),
         TEXT("Der Grundpreis fällt unabhängig vom Verbrauch an. Prüfe beide Werte auf deiner Rechnung."),
         TEXT("Nutze beim Vergleich für alle Anlagen denselben Tarif.")},
        {TEXT("Dauerbetrieb starten"),
         TEXT("Klicke hier oder drücke Enter. Im Dauerbetrieb siehst du die tägliche Ersparnis und kannst optimieren und vergleichen.")}
    };
    static_assert(UE_ARRAY_COUNT(Copy)==int(Topic::Count));
    const auto& Text=Copy[int(TopicId)];
    const auto button=[&](solarfront::Rect R,const FString& Title,bool Primary)
    {
        Chip(R.x,R.y,R.w,R.h,Title,Primary,false);
    };
    static constexpr const TCHAR* Help[]={
        TEXT("Unter Standort wählst du die Wetterdaten für deinen Wohnort."),
        TEXT("Richte die Hausfront am Kompass aus. Die Ausrichtung bestimmt, wann Sonne auf die Module fällt."),
        TEXT("Unter Haus kannst du Möbel und Stromverbraucher hinzufügen."),
        TEXT("Unter Geräte stellst du Leistung und Nutzungszeiten ein."),
        TEXT("Unter Module siehst du Leistung und Schatten für jedes einzelne Modul."),
        TEXT("Unter Optimieren kannst du deine bestehende Anlage erweitern oder Module versetzen."),
        TEXT("Mit Testen & vergleichen prüfst du bis zu drei Anlagen unter gleichen Bedingungen."),
        TEXT("Unter Wirtschaftlichkeit siehst du, wann sich deine Investition rechnen kann."),
        TEXT("Die Solar-App zeigt dir Erzeugung, Verbrauch und den Ladezustand."),
        TEXT("Mit dem Bericht erhältst du PDF, Tabelle und ein Bild zum Teilen."),
        TEXT("Mit dem Speicherfilter kannst du auch Anlagen ohne Batterie anzeigen."),
        TEXT("Wähle die Anzahl der Module, die auf deine Fläche passen."),
        TEXT("Begrenze die Rückzahlungszeit oder lass alle Laufzeiten zu."),
        TEXT("Wähle den Montageort. Dach, Balkon und Garten brauchen unterschiedliche Halterungen."),
        TEXT("Wähle die Neigung passend zur Halterung. Sie beeinflusst den Ertrag."),
        TEXT("In der Umgebung kannst du Bäume und Gebäude platzieren und ihre Schatten prüfen."),
        TEXT("Über den Verbrauch erhältst du Vorschläge. Du kannst die Auswahl später ändern."),
        TEXT("Wähle selbst, wenn du schon weißt, welche Komponenten du möchtest."),
        TEXT("Hier siehst du, wie viel direktes Sonnenlicht die Hindernisse abfangen."),
        TEXT("Wähle die Laufzeit. Ein einzelner Sonnentag sagt wenig über das ganze Jahr aus."),
        TEXT("Die Berechnung zeigt, welche Preise, Wetterdaten und Verluste berücksichtigt sind.")
    };
    const auto OriginalDock=solarfront::dockPlan;
    solarfront::dockPlan={};
    ON_SCOPE_EXIT { solarfront::dockPlan=OriginalDock; };
    const auto shade=[&](float A,float B,float C,float D)
    {
        if(C>0.f && D>0.f) DrawRect(FLinearColor(Panel.R,Panel.G,Panel.B,.48f),LeftMargin+A*Unit,TopMargin+B*Unit,C*Unit,D*Unit);
    };
    const auto light=[&](solarintro::Area Target)
    {
        const float L=Target.x-5,T=Target.y-5,R=L+Target.w+10,B=T+Target.h+10;
        const float X0=-LeftMargin/Unit,Y0=-TopMargin/Unit,X1=1440-X0,Y1=810-Y0;
        shade(X0,Y0,X1-X0,T-Y0); shade(X0,B,X1-X0,Y1-B);
        shade(X0,T,L-X0,B-T); shade(R,T,X1-R,B-T);
        const auto Stroke=[&](float X,float Y,float XX,float YY)
        {
            Line(X,Y,XX,YY,6,Ink);
            Line(X,Y,XX,YY,3,Mint);
        };
        for(float DX:{-1.f,1.f}) for(float DY:{-1.f,1.f})
        {
            const float X=DX<0?L:R,Y=DY<0?T:B;
            Stroke(X,Y,X-DX*17,Y); Stroke(X,Y,X,Y-DY*14);
        }
    };
    const auto pointer=[&](float X,float Y,float DX,float DY)
    {
        const float Wave=GetWorld()?2.f*FMath::Sin(float(GetWorld()->GetTimeSeconds())*3.f):0.f;
        X+=DX*Wave; Y+=DY*Wave;
        for(int I=0;I<2;++I)
        {
            const float Width=I?4.f:8.f;
            const auto Tint=I?Mint:Ink;
            Line(X,Y,X+DX*19,Y+DY*19,Width,Tint);
            for(float S:{-1.f,1.f}) Line(X,Y,X+DX*9+S*DY*9,Y+DY*9-S*DX*9,Width,Tint);
        }
    };
    if(!Intro.tour())
    {
        using Path=solarintro::Path;
        const auto Route=Pawn.GuideTargets(OriginalDock);
        if(!Route.count) return;
        const int Pick=FMath::Clamp(Intro.point,0,Route.count-1);
        const auto& Stop=Route.stops[Pick];
        const auto& A=Stop.target;
        const auto R=Route.sheet(Pick);
        light(A);
        Round(R.x,R.y+4,R.w,R.h,20,Edge);
        Round(R.x,R.y,R.w,R.h,20,Panel);
        Round(R.x,R.y,R.w,R.h,20,Ink);
        if(R.x>A.x+A.w) pointer(A.x+A.w+9,A.mid(),1,0);
        else if(R.x+R.w<A.x) pointer(A.x-9,A.mid(),-1,0);
        else if(R.y>A.y+A.h) pointer(A.center(),A.y+A.h+9,0,1);
        else pointer(A.center(),A.y-9,0,-1);
        const auto ExitBox=Path::close(R);
        Round(ExitBox.x,ExitBox.y,40,40,16,Sub);
        Hover(ExitBox.x,ExitBox.y,40,40,16);
        for(float S:{-1.f,1.f})
            Line(ExitBox.center()-7,ExitBox.mid()-S*7,ExitBox.center()+7,ExitBox.mid()+S*7,2,Snow);
        DrawFace(R.x+22,R.y+22,FString::Printf(TEXT("%d / %d"),Pick+1,Route.count),18,Mint,54,false,1);
        Typeface(R.x+87,R.y+19,Text[0],23,Snow,R.w-155,false,1);
        const FString Message=Local(Stop.text>=101?Help[Stop.text-101]:Text[Stop.text]);
        TArray<FString> Words;
        Message.ParseIntoArrayWS(Words);
        TArray<FString> Lines;
        float Size=21.f;
        for(;Size>=15.f;Size-=1.f)
        {
            Lines.Reset();
            FString Row;
            for(const FString& Word:Words)
            {
                const FString Candidate=Row.IsEmpty()?Word:Row+TEXT(" ")+Word;
                if(!Row.IsEmpty() && FaceWidth(Candidate,Size,0)>R.w-45)
                { Lines.Add(Row); Row=Word; }
                else Row=Candidate;
            }
            if(!Row.IsEmpty()) Lines.Add(Row);
            if(Lines.Num()*(Size+5)<=93.f) break;
        }
        for(int I=0;I<Lines.Num();++I)
            DrawFace(R.x+22,R.y+61+I*(Size+5),Lines[I],Size,Snow,R.w-44,false,0);
        const auto Back=Path::back(R),Mute=Path::mute(R),Next=Path::next(R);
        if(Pick>0) Chip(Back.x,Back.y,Back.w,Back.h,TEXT("Zurück"),false,false);
        Typeface(Mute.center(),Mute.mid()-9,TEXT("Tipps ausschalten"),17,Mute.hit(HotX,HotY)?Mint:Soft,Mute.w-7,true,0);
        Chip(Next.x,Next.y,Next.w,Next.h,Pick+1==Route.count?TEXT("Verstanden"):TEXT("Weiter"),true,false);
        return;
    }
    const bool Welcome=TopicId==Topic::Welcome && Pawn.Front==ASolarPawn::Page::Home &&
        Pawn.Session.step==solar::Step::Select && !Pawn.Session.houseEdit.active;
    if(Welcome)
    {
        const auto F=solarfront::homeGraphics();
        light({F.x,F.y,F.w,F.h});
        pointer(F.center(),F.y+F.h+9,0,1);
    }
    else shade(-LeftMargin/Unit,-TopMargin/Unit,Canvas->SizeX/Unit,Canvas->SizeY/Unit);
    const float X=206.f,Y=116.f,W=1028.f,H=578.f;
    Round(X,Y+6,W,H,30,Edge);
    Round(X,Y,W,H,30,Panel);
    Round(X,Y,W,H,30,Ink);
    const float L=X+42;
    Typeface(L,Y+33,TEXT("Einführung"),21,Mint,385,false,1);
    for(int I=0;I<4;++I)
        Round(918+I*70,Y+36,62,8,4,I<=int(TopicId)?Gold:Sub);
    DrawFace(L,Y+72,Local(Text[0]),42,Snow,W-84,false,3);
    if(TopicId==Topic::LibraryTip)
    {
        // Draw a sample of the menu card without loading a draft or binding any inputs.
        constexpr int Example=2;
        static_assert(solar::Selection::unit(Example)==2);
        if(LibraryPhotos.Num()!=solar::Selection::count()) LibraryPhotos.SetNum(solar::Selection::count());
        auto& Photo=LibraryPhotos[Example];
        if(!Photo)
        {
            const auto Token=solar::Selection::key(Example);
            const FString File=FString(UTF8_TO_TCHAR(Token.c_str()))+TEXT(".png");
            Photo=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Products")/File);
        }
        Round(L,268,944,274,19,Panel);
        Round(L+24,292,342,226,18,Gold);
        Round(L+27,295,336,220,16,Ink);
        if(Photo)
            DrawTexture(Photo.Get(),LeftMargin+Unit*(L+40),TopMargin+Unit*305,310*Unit,155*Unit,0,0,1,1);
        DrawFace(L+195,476,Local(solarui::Units[Example]),19,Snow,312,true,1);
        Round(L+318,307,32,32,8,Mint);
        Line(L+325,323,L+331,329,3,Chalk);
        Line(L+331,329,L+343,316,3,Chalk);
        pointer(L+335,348,0,1);
        Round(L+402,310,55,47,10,Teal);
        DrawFace(L+430,321,TEXT("K"),23,Mint,44,true,1);
        Typeface(L+472,322,Text[1],22,Snow,448,false,1);
        Label(L+402,391,Text[2],21,Snow,517);
        Label(L+402,443,Text[3],21,Snow,517);
        button(solarintro::forward,TEXT("Verstanden"),true);
        return;
    }
    if(TopicId==Topic::Stages)
    {
        // Original in-game captures, using only the section without menu
        // text. Keep both sets in the local package. No runtime web calls.
        if(GuidePhotos.Num()!=6) GuidePhotos.SetNum(6);
        const TCHAR* Names[]={TEXT("Plan"),TEXT("Install"),TEXT("Live")};
        constexpr float U[]={.315f,.168f,.32f},V[]={.135f,.207f,.21f},DU[]={.56f,.64f,.575f};
        for(int I=0;I<3;++I)
        {
            const float CardX=L+I*320;
            const bool Mini=solarlook::Picture==1;
            auto& Texture=GuidePhotos[(Mini?3:0)+I];
            if(!Texture)
            {
                const FString Name=FString(Mini?TEXT("Miniatur-"):TEXT("Wohnlicht-"))+Names[I]+TEXT(".png");
                Texture=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Guide")/Name);
            }
            Round(CardX,267,304,285,18,Panel);
            if(Texture)
                DrawTexture(Texture.Get(),LeftMargin+Unit*(CardX+9),TopMargin+Unit*276,
                    286*Unit,164*Unit,U[I],V[I],DU[I],DU[I]*164.f/286*16/9);
            Round(CardX+16,457,36,36,18,Gold);
            DrawFace(CardX+34,465,FString::FromInt(I+1),19,OnFill,30,true,1);
            Typeface(CardX+64,462,Text[1+2*I],24,Snow,226,false,1);
            Label(CardX+15,508,Text[2+2*I],18,Soft,274);
        }
    }
    else if(TopicId==Topic::Choice)
    {
        Label(L,260,Text[5],21,Soft,940);
        for(int I=0;I<2;++I)
        {
            const auto& R=I?solarintro::expert:solarintro::guided;
            const bool Pick=(I==int(Intro.expertFocus));
            Round(R.x,R.y,R.w,R.h,19,Pick?Teal:Panel);
            Hover(R.x,R.y,R.w,R.h,19);
            Round(R.x+27,R.mid()-13,26,26,13,Pick?Mint:Soft);
            Round(R.x+30,R.mid()-10,20,20,10,Ink);
            if(Pick) Round(R.x+34,R.mid()-6,12,12,6,Mint);
            Typeface(R.x+79,R.y+22,Text[1+I*2],25,Pick?Mint:Snow,798,false,1);
            Label(R.x+79,R.y+61,Text[2+I*2],20,Snow,798);
            Arrow(R.x+R.w-42,R.mid(),11,Mint);
        }
    }
    else if(TopicId==Topic::Welcome)
    {
        const TCHAR* Keys[]={TEXT("F10"),TEXT("F2")};
        for(int I=0;I<2;++I)
        {
            const float Top=310.f+115.f*I,Height=93.f,Mid=Top+Height*.5f;
            Round(L,Top,944,Height,17,Panel);
            Round(L+25,Mid-23.5f,86,47,10,Teal);
            DrawFace(L+68,Mid-11.5f,Keys[I],23,Mint,77,true,1);
            Typeface(L+137,Mid-11.5f,Text[1+I],23,Snow,773,false,1);
        }
        button(solarintro::prefs,TEXT("Einstellungen öffnen"),false);
        const auto R=solarintro::languages;
        LanguageChip(R,Pawn.Settings.language,false);
    }
    else
    {
        Label(L,290,Text[1],26,Snow,940);
        Label(L,344,Text[2],24,Snow,940);
        Round(L,411,944,141,17,Panel);
        Typeface(L+24,430,TEXT("Sicher spielen"),21,Mint,890,false,1);
        Label(L+24,470,Text[3],20,Snow,890);
        Label(L+24,506,Text[4],20,Snow,890);
    }
    if(TopicId!=Topic::Welcome) button(solarintro::previous,TEXT("Zurück"),false);
    if(TopicId!=Topic::Choice) button(solarintro::forward,TEXT("Weiter"),true);
}
