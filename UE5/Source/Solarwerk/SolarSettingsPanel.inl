void ASolarHUD::LanguageChip(const solarfront::Rect& Bounds,int Language,bool Focused)
{
    using namespace solarui;
    Round(Bounds.x,Bounds.y,Bounds.w,Bounds.h,9,Focused?Teal:Ink);
    Hover(Bounds.x,Bounds.y,Bounds.w,Bounds.h);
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
    Round(248,64,944,680,16,Ink);
    Box(285,161,869,1,Edge);
    Typeface(285,94,P.LanguageOpen?TEXT("Sprache auswählen"):P.InfoOpen?TEXT("Spielhinweise"):TEXT("Einstellungen"),
        45,Snow,P.LanguageOpen?656:365,false,1);
    Label(981,112,TEXT("Esc"),18,Soft,82,true);
    const auto ExitButton=solarsettings::close;
    Hover(ExitButton.x,ExitButton.y,ExitButton.w,ExitButton.h,7);
    for(int D:{-1,1}) Line(ExitButton.center()-10,ExitButton.mid()-D*10,ExitButton.center()+10,ExitButton.mid()+D*10,2.4f,Snow);
    if(P.LanguageOpen)
    {
        for(int I=0;I<solartext::count;++I)
        {
            const auto Tile=languageTile(I);
            const bool Current=I==S.language;
            Round(Tile.x,Tile.y,Tile.w,Tile.h,10,Current?Gold:Panel);
            Hover(Tile.x,Tile.y,Tile.w,Tile.h,10);
            if(I==P.LanguageFocus && !Current) Box(Tile.x,Tile.mid()-20,4,40,Mint);
            DrawFace(Tile.center(),Tile.mid()-13,UTF8_TO_TCHAR(solartext::names[I]),26,Current?OnAccent:Snow,Tile.w-24,true,1);
        }
        Chip(done.x,done.y,done.w,done.h,TEXT("Zurück"),false,false);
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
        Label(285,667,TEXT("Solaranlage Simulator 2027   ·   1.008   ·   F2"),19,Soft,560);
        Chip(done.x,done.y,done.w,done.h,TEXT("Verstanden"),true,false);
        return;
    }
    Chip(info.x,info.y,info.w,info.h,TEXT("Spielhinweise    ·    F2"),false,false);
    const int32 Volumes[]={S.mainVolume,S.effectVolume,S.radioVolume};
    const TCHAR* Captions[]={TEXT("Gesamtlautstärke"),TEXT("Soundeffekte"),TEXT("Radio")};
    auto Cursor=[&](int Row,float Y)
    {
        if(P.SettingsRow==Row) Box(268,Y-13,4,26,Gold);
    };
    for(int I=0;I<3;++I)
    {
        const auto Track=slider(I);
        const float Y=Track.mid(),Thumb=Track.x+Track.w*Volumes[I]*.01f;
        const auto Tone=Track.hit(HotX,HotY) || P.SettingsRow==I?Gold:Mint;
        Cursor(I,Y);
        Typeface(285,Y-13,Captions[I],26,Snow,280,false,1);
        Box(Track.x,Y-3,Track.w,6,Sub);
        if(Volumes[I]) Box(Track.x,Y-3,Thumb-Track.x,6,Tone);
        Round(Thumb-7,Y-14,14,28,5,Tone);
        for(int D:{-1,1})
        {
            const auto R=adjust(I,D);
            Round(R.x,R.y,R.w,R.h,6,Panel);
            Hover(R.x,R.y,R.w,R.h,6);
            Box(R.center()-8,Y-1,16,2,Snow);
            if(D>0) Box(R.center()-1,Y-8,2,16,Snow);
        }
        Typeface(1138,Y-11,FString::Printf(TEXT("%d %%"),Volumes[I]),21,Snow,71,true,1);
    }
    Box(285,381,869,1,Edge);
    Cursor(3,radioSwitch.mid());
    Typeface(285,403,TEXT("Mini Power Radio"),26,Snow,310,false,1);
    Label(600,405,P.RadioFailed?FString(TEXT("Keine Audioausgabe")):P.RadioLoading?FString(TEXT("Wird geladen …")):
        FString(solarfront::Tracks[P.RadioSong]),21,P.RadioFailed?Warn:Soft,274);
    Chip(radioSwitch.x,radioSwitch.y,radioSwitch.w,radioSwitch.h,
        P.RadioPlaying?TEXT("Pausieren    ·    F6"):TEXT("Abspielen    ·    F6"),false,P.RadioPlaying);
    Box(285,452,869,1,Edge);
    Cursor(4,488);
    Typeface(285,476,TEXT("Grafik"),24,Snow,104,false,1);
    for(int I=0;I<5;++I)
    {
        const auto R=quality(I);
        Chip(R.x,R.y,R.w,R.h,Names[I],false,S.quality==I);
    }
    Cursor(5,541);
    Typeface(285,530,TEXT("3D-Skala"),22,Snow,106,false,1);
    for(int I=0;I<6;++I)
    {
        const auto R=scale(I);
        const auto Value=I?FString::Printf(TEXT("%d %%"),Percent[I]):
            S.quality==4?FString(TEXT("Auto · FPS")):
            Preset[S.quality]?FString::Printf(TEXT("Auto %d %%"),Preset[S.quality]):FString(TEXT("Auto"));
        Chip(R.x,R.y,R.w,R.h,Value,false,S.scale==I);
    }
    Cursor(6,595);
    Typeface(285,584,TEXT("Fenster"),22,Snow,106,false,1);
    for(int I=0;I<6;++I)
    {
        const auto R=resolution(I);
        const FString Size=I?FString::Printf(TEXT("%d × %d"),Resolutions[I].w,Resolutions[I].h):FString(TEXT("Auto"));
        // Sizes larger than the display stay visible, but cannot be chosen.
        if(windowFits(I)) Chip(R.x,R.y,R.w,R.h,Size,false,S.resolution==I);
        else DrawFace(R.x+R.w*.5f,R.y+(R.h-18.f)*.5f,Size,18,rgb(0x5d6f7b,.42f),R.w-22,true,0);
    }
    Chip(reset.x,reset.y,reset.w,reset.h,TEXT("Standardwerte"),false,P.SettingsRow==7);
    LanguageChip(languageButton,S.language,P.SettingsRow==8);
    Chip(done.x,done.y,done.w,done.h,TEXT("Fertig"),true,P.SettingsRow==9);
    const TCHAR* ThermalHint=P.ReportWrite?TEXT("Akku-Temperaturmodell nach PDF-Ausgabe ändern"):
        solar::storagecycle::temperatureEnabled()?TEXT("[T/Klick] Akku-Temperaturmodell an (Sitzung)"):
                                                 TEXT("[T/Klick] Akku-Temperaturmodell aus (Sitzung)");
    const TCHAR* FooterHint=P.SettingsWriteFailed?TEXT("Speichern fehlgeschlagen"):
        S.quality==4 && !S.scale?TEXT("3D dynamisch · Menüs in voller Auflösung"):TEXT("Menüs bleiben in voller Auflösung.");
    Label(720,713,FString(FooterHint)+TEXT(" · ")+ThermalHint,
        17,P.SettingsWriteFailed?Warn:Soft,826,true);
}
