#include "SolarSettingsScroll.inl"

void ASolarHUD::LanguageChip(const solarfront::Rect& Bounds,int Language,bool Focused)
{
    using namespace solarui;
    // A quiet frame keeps the white pill readable on a white sheet.
    const float Corner=FMath::Min(Bounds.h*.36f,16.f);
    Round(Bounds.x-1.2f,Bounds.y-1.2f,Bounds.w+2.4f,Bounds.h+2.4f,Corner+1.2f,Focused?FLinearColor(Mint.R,Mint.G,Mint.B,.45f):rgb(0x16242e,.18f));
    Round(Bounds.x,Bounds.y,Bounds.w,Bounds.h,Corner,Focused?Teal:rgb(0xffffff));
    Hover(Bounds.x,Bounds.y,Bounds.w,Bounds.h,Corner);
    // A globe remains identifiable even before the player can read the UI.
    const float X=Bounds.x+26,Y=Bounds.mid();
    for(int I=0;I<24;++I)
    {
        const float A=I*UE_TWO_PI/24.f,B=(I+1)*UE_TWO_PI/24.f;
        for(float R:{11.f,5.f}) Line(X+R*FMath::Cos(A),Y+11*FMath::Sin(A),
            X+R*FMath::Cos(B),Y+11*FMath::Sin(B),1.6f,Mint);
    }
    Box(X-11,Y-1,22,2,Mint);
    DrawFace(X+23,Y-11,UTF8_TO_TCHAR(solartext::names[Language]),22,Snow,Bounds.w-86,false,1);
    Arrow(Bounds.x+Bounds.w-22,Y,8,Mint,false);
}

void ASolarHUD::SettingsPanel(const ASolarPawn& P)
{
    using namespace solarui;
    using namespace solarsettings;
    const auto& S=P.Settings;
    DrawRect(Dim,0,0,float(Canvas->SizeX),float(Canvas->SizeY));
    // Sheet in the card language of the art direction: round corners, a
    // soft shadow, the title in the display face, framed options.
    Round(248,70,944,724,30,rgb(0x1e3c5a,.14f));
    Round(248,64,944,722,28,rgb(0xffffff,.97f));
    Box(285,161,869,1,Edge);
    const bool ContractOpen=solar::contract::editor.visible;
    const bool MainSheet=!ContractOpen && !P.LanguageOpen && !P.InfoOpen;
    const bool Calculation=MainSheet && calculationPage(P.SettingsRow);
    DrawFace(285,93,Local(Calculation?TEXT("Berechnung"):ContractOpen?TEXT("Stromtarif"):P.LanguageOpen?TEXT("Sprache auswählen"):P.InfoOpen?TEXT("Spielhinweise"):TEXT("Einstellungen")),
        44,Snow,P.LanguageOpen || ContractOpen?656:365,false,3);
    const float EscapeX=MainSheet?1030.f:957.f;
    Round(EscapeX,109,48,26,7,rgb(0x16242e,.50f));
    Round(EscapeX+1.3f,110.3f,45.4f,23.4f,5.7f,rgb(0xffffff));
    DrawFace(EscapeX+24,114,TEXT("Esc"),15,Snow,40,true,1);
    const auto ExitButton=solarsettings::close;
    Round(ExitButton.x,ExitButton.y,ExitButton.w,ExitButton.h,ExitButton.h*.5f,Sub);
    Hover(ExitButton.x,ExitButton.y,ExitButton.w,ExitButton.h,ExitButton.h*.5f);
    // An option that is not chosen still has to read as a button.
    const auto Option=[&](const solarfront::Rect& Cell,const FString& Title,bool Chosen)
    {
        const float Corner=FMath::Min(Cell.h*.36f,16.f);
        Round(Cell.x-1.2f,Cell.y-1.2f,Cell.w+2.4f,Cell.h+2.4f,Corner+1.2f,Chosen?FLinearColor(Mint.R,Mint.G,Mint.B,.45f):rgb(0x16242e,.16f));
        Chip(Cell.x,Cell.y,Cell.w,Cell.h,Title,false,Chosen);
    };
    const auto Caps=[&](float X,float Y,const FString& Text,float Height,float Width)
    {
        FaceTracking=95;
        DrawFace(X,Y,SolarShout(Local(Text)),Height,Snow,Width,false,1);
        FaceTracking=0;
    };
    for(int D:{-1,1}) Line(ExitButton.center()-8,ExitButton.mid()-D*8,ExitButton.center()+8,ExitButton.mid()+D*8,2.4f,Snow);
    #include "SolarContractPanel.inl"
    if(P.LanguageOpen)
    {
        for(int I=0;I<solartext::count;++I)
        {
            const auto Tile=languageTile(I);
            const bool Current=I==S.language;
            Round(Tile.x,Tile.y,Tile.w,Tile.h,16,Current?Gold:Panel);
            Hover(Tile.x,Tile.y,Tile.w,Tile.h,16);
            if(I==P.LanguageFocus && !Current) Box(Tile.x,Tile.mid()-20,4,40,Mint);
            DrawFace(Tile.center(),Tile.mid()-13,UTF8_TO_TCHAR(solartext::names[I]),26,Current?OnAccent:Snow,Tile.w-24,true,1);
        }
        Option(done,TEXT("Zurück"),false);
        return;
    }
    if(P.InfoOpen)
    {
        auto Note=[&](float Y,const TCHAR* Copy,bool Heading=false)
        {
            Typeface(285,Y,Copy,Heading?23:20,Heading?Mint:Snow,869,false,Heading?1:0);
        };
        Note(179,TEXT("Sicher spielen"),true);
        Note(213,TEXT("Geld, Bestellungen und Freigaben gelten nur im Spiel. Alle Erträge sind Schätzungen."));
        Note(242,TEXT("Keine Montageanleitung. Reale Anlagen von einer Elektrofachkraft prüfen lassen."));
        Note(287,TEXT("Datenschutz   ·   Lokale Daten"),true);
        Note(321,TEXT("Einstellungen, Fortschritt und Spielstände bleiben lokal. Nutze Namen ohne private Daten."));
        Note(350,TEXT("Zum Löschen das Spiel schließen. Unter Solarwerk/Saved liegen SaveGames, Berichte"));
        Note(379,TEXT("und Config/SolarwerkPreferences.ini. Vor dem Löschen sichern. Exporte separat entfernen."));
        Note(408,TEXT("Technische Protokolle können lokale Pfade enthalten. Vor dem Teilen prüfen."));
        Note(454,TEXT("Impressum   ·   Mini Power"),true);
        Note(488,TEXT("New Power GmbH   ·   Aschauer Straße 32   ·   81549 München   ·   Deutschland"));
        Note(517,TEXT("Geschäftsführer Yun Zhou   ·   Amtsgericht München HRB 229456   ·   USt-IdNr. DE310927020"));
        Note(546,TEXT("info@miniminipower.com   ·   +49 89 940056911"));
        Note(589,TEXT("Hinweise zu Lizenzen und Quellen stehen in NOTICES.txt und QUELLEN.txt."));
        Option(replayFirst,Local(TEXT("Einführung wiederholen"))+TEXT("   ·   F1"),false);
        if(P.FirstGuide.saved.mode!=solarintro::Mode::New && !P.FirstGuide.open())
            Option(guideSwitch,Local(P.FirstGuide.saved.mode==solarintro::Mode::Guided?TEXT("Tipps ausschalten"):TEXT("Tipps einschalten"))+TEXT("   ·   G"),false);
        Label(285,done.y+15,TEXT("Solaranlage Simulator 2027   ·   1.014   ·   F2"),19,Soft,560);
        Chip(done.x,done.y,done.w,done.h,TEXT("Verstanden"),true,false);
        return;
    }
    Option(info,TEXT("Spielhinweise    ·    F2"),false);
    const auto Turn=[&](const solarfront::Rect& Cell,const TCHAR* Caption)
    {
        Round(Cell.x,Cell.y,Cell.w,Cell.h,12,Teal);
        Hover(Cell.x,Cell.y,Cell.w,Cell.h,12);
        Typeface(Cell.x+9,Cell.mid()-8,Caption,16,Mint,Cell.w-34,false,1);
        const float X=Cell.x+Cell.w-14,Y=Cell.mid(),D=Calculation?-1.f:1.f;
        Line(X-6,Y-3*D,X,Y+3*D,2.4f,Mint);
        Line(X,Y+3*D,X+6,Y-3*D,2.4f,Mint);
    };
    Turn(scrollButton,Calculation?TEXT("2/2"):TEXT("1/2"));
    const TCHAR* CalculationNames[calculationCount]={TEXT("Smart-Tarif"),TEXT("Akku-Alterung"),TEXT("Modul-Alterung"),
        TEXT("Akku-Temperatur"),TEXT("Rückseitenertrag")};
    const bool Enabled[calculationCount]={solar::TestBench::smartTariffOn,solar::TestBench::storageAgingOn,
        solar::TestBench::moduleAgingOn,solar::storagecycle::temperatureEnabled(),P.RearSetting()};
    const TCHAR* ThermalHint=P.ReportWrite?TEXT("Berechnung nach PDF-Ausgabe ändern"):TEXT("Berechnung gilt für diese Sitzung");
    if(Calculation)
    {
        // Keep the five explanations tied to their live switches. The
        // original model settings, including the PDF lock, are shared.
        static constexpr const TCHAR* Explanations[][2]={
            {TEXT("Im Jahresvergleich mit Speicher und Ladestrategie siehst du den Tarifvorteil separat."),
             TEXT("Die Stromrechnung bleibt unverändert. Grundlage sind die Strompreise von 2025.")},
            {TEXT("Im Vergleich sinkt die Kapazität mit den Jahren oder den Ladezyklen."),
             TEXT("Nur der größere Verlust zählt. Ohne Alterung bleibt die Kapazität gleich.")},
            {TEXT("Im Vergleich sinkt die Modulleistung im ersten Jahr stärker als danach."),
             TEXT("Die Werte sind Schätzungen nach Leistungsgarantien. Ohne Alterung entfällt der Abzug.")},
            {TEXT("Drinnen zählt die Raumtemperatur, draußen das Wetter am Standort."),
             TEXT("Je nach Akku begrenzen Kälte und Hitze die Lade- oder Entladeleistung.")},
            {TEXT("Nur an geeigneten Orten. Der Ertrag hängt von Modul, Lage, Neigung und Schatten ab."),
             TEXT("Umschalten in Ausstattung oder Planung. Bei der Empfehlung nach der Standortwahl R drücken.")},
        };
        static_assert(UE_ARRAY_COUNT(Explanations)==calculationCount);
        for(int I=0;I<calculationCount;++I)
        {
            const auto Toggle=calculationSwitch(I);
            if(P.SettingsRow==firstCalculationRow+I) Box(268,Toggle.mid()-13,4,26,Gold);
            Typeface(285,Toggle.mid()-11,I==4?TEXT("Bifaziale Module · Rückseitenertrag"):CalculationNames[I],22,Snow,590,false,1);
            const TCHAR* Status=Enabled[I]?TEXT("Ein"):TEXT("Aus");
            if(P.ReportWrite)
                Typeface(Toggle.center(),Toggle.mid()-9,Status,18,Soft,Toggle.w-16,true,1);
            else
                Option(Toggle,I==4?FString(Status)+TEXT("   ·   R"):I==3?FString(Status)+TEXT("   ·   T"):FString(Status),Enabled[I]);
            Typeface(285,Toggle.y+41,Explanations[I][0],18,Snow,869,false,0);
            Typeface(285,Toggle.y+65,Explanations[I][1],18,Soft,869,false,0);
            Box(285,Toggle.y+92,869,1,Edge);
        }
        Turn(reset,TEXT("Zurück"));
        Chip(done.x,done.y,done.w,done.h,TEXT("Fertig"),true,false);
        Label(footer.center(),footer.y,ThermalHint,17,Soft,footer.w,true);
        return;
    }
    const int32 Volumes[]={S.mainVolume,S.effectVolume,S.radioVolume};
    const TCHAR* Captions[]={TEXT("Gesamtlautstärke"),TEXT("Soundeffekte"),TEXT("Radio")};
    auto Cursor=[&](int Row,float Y)
    {
        if(P.SettingsRow==Row) Box(268,Y-13,4,26,Gold);
    };
    // Market order follows SolarMarket.h, independently of language and weather.
    static constexpr const TCHAR* Destinations[]={
        TEXT("Deutschland"),TEXT("Österreich"),TEXT("Belgien"),TEXT("Bulgarien"),TEXT("Kroatien"),
        TEXT("Tschechien"),TEXT("Dänemark"),TEXT("Estland"),TEXT("Spanien"),TEXT("Finnland"),
        TEXT("Frankreich"),TEXT("Griechenland"),TEXT("Ungarn"),TEXT("Irland"),TEXT("Italien"),
        TEXT("Litauen"),TEXT("Luxemburg"),TEXT("Lettland"),TEXT("Niederlande"),TEXT("Polen"),
        TEXT("Portugal"),TEXT("Rumänien"),TEXT("Schweden"),TEXT("Slowenien"),TEXT("Slowakei")
    };
    static_assert(UE_ARRAY_COUNT(Destinations)==solar::delivery::countryCount);
    Cursor(destinationRow,destination.mid());
    Caps(285,destination.mid()-8,TEXT("Lieferland"),15.5f,270);
    const int DestinationRate=solar::delivery::rateBps();
    const auto DestinationName=Local(Destinations[solar::delivery::countryIndex()])+TEXT("  ·  ")+
        UTF8_TO_TCHAR(solar::delivery::countryCode());
    const auto DestinationTax=Local(TEXT("MwSt."))+TEXT("  ")+
        Local(Num(DestinationRate*.01,DestinationRate%10?2:DestinationRate%100?1:0)+TEXT(" %"));
    Round(destination.x,destination.y,destination.w,destination.h,14,P.SettingsRow==destinationRow?Teal:Panel);
    if(!P.ReportWrite)
    {
        Hover(destination.x,destination.y,destination.w,destination.h,14);
        Arrow(destination.x+22,destination.mid(),8,Mint,true);
        Arrow(destination.x+destination.w-22,destination.mid(),8,Mint,false);
    }
    DrawFace(destination.x+51,destination.mid()-11,DestinationName,21,P.ReportWrite?Soft:Snow,300,false,1);
    DrawFace(destination.x+444,destination.mid()-10,DestinationTax,20,P.ReportWrite?Soft:Mint,170,true,1);
    for(int I=0;I<3;++I)
    {
        const auto Track=slider(I);
        const float Y=Track.mid(),Thumb=Track.x+Track.w*Volumes[I]*.01f;
        const auto Tone=Track.hit(HotX,HotY) || P.SettingsRow==I?Gold:Mint;
        Cursor(I,Y);
        Caps(285,Y-8,Captions[I],15.5f,270);
        Round(Track.x,Y-3,Track.w,6,3,rgb(0x16242e,.13f));
        if(Thumb-Track.x>0.f) Round(Track.x,Y-3,Thumb-Track.x,6,FMath::Min(3.f,(Thumb-Track.x)*.5f),Tone);
        Round(Thumb-11,Y-11,22,22,11,Tone);
        Round(Thumb-5,Y-5,10,10,5,rgb(0xffffff));
        for(int D:{-1,1})
        {
            const auto R=adjust(I,D);
            Round(R.x-1.2f,R.y-1.2f,R.w+2.4f,R.h+2.4f,R.h*.5f+1.2f,rgb(0x16242e,.16f));
            Round(R.x,R.y,R.w,R.h,R.h*.5f,Sub);
            Hover(R.x,R.y,R.w,R.h,R.h*.5f);
            Box(R.center()-8,Y-1,16,2,Snow);
            if(D>0) Box(R.center()-1,Y-8,2,16,Snow);
        }
        Typeface(1138,Y-11,FString::Printf(TEXT("%d %%"),Volumes[I]),21,Snow,71,true,1);
    }
    Box(285,381,869,1,Edge);
    Cursor(3,radioSwitch.mid());
    Caps(285,408,TEXT("Mini Power Radio"),15.5f,300);
    Label(600,405,P.RadioFailed?FString(TEXT("Keine Audioausgabe")):P.RadioLoading?FString(TEXT("Wird geladen …")):
        FString(solarfront::Tracks[P.RadioSong]),21,P.RadioFailed?Warn:Soft,274);
    Option(radioSwitch,P.RadioPlaying?TEXT("Pausieren    ·    F6"):TEXT("Abspielen    ·    F6"),P.RadioPlaying);
    Box(285,452,869,1,Edge);
    Cursor(4,488);
    Caps(285,480,TEXT("Grafik"),15.5f,104);
    for(int I=0;I<5;++I)
    {
        const auto R=quality(I);
        Option(R,Names[I],S.quality==I);
    }
    Cursor(5,541);
    Caps(285,533,TEXT("3D-Skala"),15.5f,106);
    for(int I=0;I<6;++I)
    {
        const auto R=scale(I);
        const auto Value=I?FString::Printf(TEXT("%d %%"),Percent[I]):
            S.quality==4?FString(TEXT("Auto · FPS")):
            Preset[S.quality]?FString::Printf(TEXT("Auto %d %%"),Preset[S.quality]):FString(TEXT("Auto"));
        Option(R,Value,S.scale==I);
    }
    Cursor(6,595);
    Caps(285,587,TEXT("Fenster"),15.5f,106);
    for(int I=0;I<6;++I)
    {
        const auto R=resolution(I);
        const FString Size=I?FString::Printf(TEXT("%d × %d"),Resolutions[I].w,Resolutions[I].h):FString(TEXT("Auto"));
        // Sizes larger than the display stay visible, but cannot be chosen.
        if(windowFits(I)) Option(R,Size,S.resolution==I);
        else DrawFace(R.x+R.w*.5f,R.y+(R.h-18.f)*.5f,Size,18,rgb(0x5d6f7b,.42f),R.w-22,true,0);
    }
    Caps(285,633,TEXT("Bildstil"),15.5f,106);
    Option(picture(0),TEXT("Wohnlicht"),S.look==0);
    Option(picture(1),TEXT("Miniatur"),S.look==1);
    Label(picture(1).x+picture(1).w+16,631,TEXT("Kräftige Farben wie im Modellbau"),17,Soft,370);
    Option(reset,TEXT("Standardwerte"),P.SettingsRow==7);
    LanguageChip(solarcontractui::language,S.language,P.SettingsRow==8);
    Option(solarcontractui::button,TEXT("Stromtarif"),P.SettingsRow==9);
    Chip(done.x,done.y,done.w,done.h,TEXT("Fertig"),true,P.SettingsRow==10);
    Turn(calculationCaption,TEXT("Berechnung"));
    for(int I=0;I<calculationCount;++I)
        Option(calculationQuick(I),CalculationNames[I],Enabled[I]);
    const TCHAR* FooterHint=P.SettingsWriteFailed?TEXT("Speichern fehlgeschlagen"):
        S.quality==4 && !S.scale?TEXT("3D dynamisch · Menüs in voller Auflösung"):TEXT("Menüs bleiben in voller Auflösung.");
    Label(footer.center(),footer.y,FString(FooterHint)+TEXT(" · ")+ThermalHint,
        17,P.SettingsWriteFailed?Warn:Soft,826,true);
}
