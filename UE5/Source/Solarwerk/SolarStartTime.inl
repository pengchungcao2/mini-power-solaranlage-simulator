#pragma once

void ASolarPawn::OpenStartTime()
{
    if(AppView==8)
        StartTime.show(TestBench.year(),TestBench.month(),TestBench.day(),TestBench.hour());
    else if(AppView==0 && Life.active && !Life.isolated)
        StartTime.show(Life.year,Life.month,Life.day,Life.hour);
    else return;
    YardGrip=0;
    NoticeTime=0.f;
}

void ASolarPawn::StartTimeInput(APlayerController* PC)
{
    using namespace solarfront;
    using Form=solar::StartTimeDraft;
    auto& F=StartTime;
    auto Press=[&](FKey Key){ return PC->WasInputKeyJustPressed(Key); };
    float X=0.f,Y=0.f;
    const bool Cursor=solarrun::Pointer(PC,X,Y);
    const bool Click=Cursor && Press(EKeys::LeftMouseButton);
    auto On=[&](solarfront::Rect R){return Click && R.hit(X,Y);};
    if(On(startCancel) || Press(EKeys::Escape)) { F={}; return; }
    if(F.confirm)
    {
        if(On(startEdit) || Press(EKeys::BackSpace)) { F.confirm=false; F.select(Form::Day); return; }
        if(!On(startApply) && !Press(EKeys::Enter)) return;
        const int D=F.value[Form::Day],M=F.value[Form::Month],Y0=F.value[Form::Year];
        const bool Trial=AppView==8;
        if(!F.valid() || !(Trial?TestBench.restart(Y0,M,D,F.time()):
            AppView==0 && Life.restart(Session.cfg,Session.settledPolicy,Y0,M,D,F.time())))
        {
            F.confirm=false;
            F.failed=true;
            return;
        }
        if(Trial) { LabLight=-999; LabDrag=-1; }
        else
        {
            if(!Tour.IsValid() && CaptureIndex<0) solar::daily::restart(Session);
            ++ForecastRevision; CarStamp=-1; LastCover=-1;
        }
        F={};
        return;
    }
    if(On(startReview) || Press(EKeys::Enter))
    {
        if(F.valid()) F.confirm=true;
        else for(int I=0;I<Form::Fields;++I) if(!F.valid(I)) { F.select(I); break; }
        return;
    }
    // The shortcut strip advances the original clock, never the draft.
    // It is intentionally absent from the restart confirmation and the lab.
    if(AppView==0)
    {
        for(int I=0;I<4;++I) if(On(advance(I)))
        {
            F={};
            const auto& B=Session.cfg;
            const auto Mode=Session.settledPolicy;
            const auto Funds=solar::daily::project(Session,!Tour.IsValid() && CaptureIndex<0);
            if(!I) Life.advance(B,Mode,1.,Funds);
            else if(Life.needsService()) AppView=3;
            else if(I==2) Life.skipMonth(B,Mode,Funds);
            else Life.skipPeriod(B,Mode,I==1?1:90,Funds);
            return;
        }
    }
    const int Wheel=int(Press(EKeys::MouseScrollUp))-int(Press(EKeys::MouseScrollDown));
    for(int I=0;I<Form::Fields;++I)
    {
        const auto Field=startField(I),Plus=startAdjust(I,1),Minus=startAdjust(I,-1);
        if(Cursor && (Plus.hit(X,Y) || Minus.hit(X,Y)))
        {
            const int Direction=Plus.hit(X,Y)?1:-1;
            const int N=RepeatStep(PC,Direction*(1100+I),4);
            if(N) { F.step(I,N*Direction); return; }
        }
        if(On(Field)) { F.select(I); return; }
        if(Wheel && Cursor && (Field.hit(X,Y) || Plus.hit(X,Y) || Minus.hit(X,Y)))
        { F.step(I,Wheel); return; }
    }
    if(Press(EKeys::Left) || Press(EKeys::Right) || Press(EKeys::Tab))
    {
        const bool Shift=PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
        F.select(F.focus+(Press(EKeys::Left) || (Shift && Press(EKeys::Tab))?-1:1));
        return;
    }
    if(Press(EKeys::Up) || Press(EKeys::Down)) { F.step(F.focus,Press(EKeys::Up)?1:-1); return; }
    if(Press(EKeys::BackSpace)) { F.erase(); return; }
    static const FKey Digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,
        EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
    static const FKey Pad[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,
        EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
    for(int N=0;N<10;++N) if(Press(Digits[N]) || Press(Pad[N])) { F.digit(N); return; }
}

void ASolarHUD::StartTimePanel(const ASolarPawn& Pawn)
{
    using namespace solarui;
    using namespace solarfront;
    using Form=solar::StartTimeDraft;
    const auto& F=Pawn.StartTime;
    const bool Trial=Pawn.AppView==8;
    const auto Coral=rgb(0xff9f73);
    const int Year=F.value[Form::Year],Month=F.value[Form::Month],Day=F.value[Form::Day];
    const auto When=FString::Printf(TEXT("%02d.%02d.%04d     ·     %02d:%02d Uhr"),
        Day,Month,Year,F.value[Form::Hour],F.value[Form::Minute]);
    auto Button=[&](solarfront::Rect R,const TCHAR* Caption,bool Main=false)
    {
        Chip(R.x,R.y,R.w,R.h,Caption,Main,false);
    };
    Box(0,0,1440,810,Dim);
    Round(307,139,826,539,30,rgb(0x1e3c5a,.14f));
    Round(307,131,826,539,28,rgb(0xffffff));
    FaceTracking=95;
    DrawFace(350,165,SolarShout(Local(Trial?TEXT("TESTSTAND    /    PAUSIERT"):TEXT("DAUERBETRIEB    /    PAUSIERT"))),14,Mint,440,false,1);
    FaceTracking=0;
    DrawFace(349,193,Local(F.confirm?(Trial?TEXT("Vergleich neu starten?"):TEXT("Wieder bei Tag 1 starten?")):
        TEXT("Startzeit festlegen")),36,Snow,738,false,3);
    Box(350,563,737,1,Edge);
    Button(startCancel,TEXT("Abbrechen · Esc"));
    if(F.confirm)
    {
        Round(350,260,737,104,20,Teal);
        FaceTracking=95;
        DrawFace(376,279,SolarShout(Local(Trial?TEXT("NEUER TESTBEGINN"):TEXT("TAG 1"))),14,Mint,645,false,1);
        FaceTracking=0;
        DrawFace(375,305,Local(When),32,Snow,685,false,3);
        Label(350,388,Trial?TEXT("Alle Testreihen starten gemeinsam mit leeren Zählern."):
            TEXT("Die Zähler starten bei null. Ereignisse werden neu geplant."),21,Snow,737);
        Label(350,423,Trial?TEXT("Dein laufender Haushalt und die Spielstände bleiben unverändert."):
            TEXT("Anlage, Umgebung, Gerätepläne und Käufe bleiben erhalten."),19,Soft,737);
        if(!Trial)
        {
            Label(350,466,Pawn.Session.cfg.storage()>0.?TEXT("Der Hausspeicher startet leer."):
                TEXT("Der bisherige Verlauf wird zurückgesetzt."),18,Mint,417);
            Label(350,496,Pawn.Life.ev.cfg.enabled?TEXT("Für das Auto gilt die eingestellte Startladung."):
                TEXT("Deine Spielstände bleiben unverändert."),17,Soft,417);
        }
        else Label(350,480,TEXT("Die gewählten Geräte bleiben im Vergleich."),18,Mint,417);
        Button(startApply,Trial?TEXT("Test starten · Enter"):TEXT("Neu starten · Enter"),true);
        Button(startEdit,TEXT("Startzeit ändern"));
        return;
    }
    const TCHAR* Captions[]={TEXT("Tag"),TEXT("Monat"),TEXT("Jahr"),TEXT("Stunde"),TEXT("Minute")};
    for(int I=0;I<Form::Fields;++I)
    {
        const auto R=startField(I);
        const bool Chosen=F.focus==I;
        const auto Accent=F.valid(I)?Mint:Coral;
        FaceTracking=95;
        DrawFace(R.center(),270,SolarShout(Local(Captions[I])),13.5f,Chosen?Accent:Soft,R.w,true,1);
        FaceTracking=0;
        for(int Sign:{1,-1})
        {
            const auto K=startAdjust(I,Sign);
            const float Bend=FMath::Min(K.h*.5f,14.f);
            Round(K.x,K.y,K.w,K.h,Bend,Sub);
            Hover(K.x,K.y,K.w,K.h,Bend);
            Label(K.center(),K.y+6,Sign>0?TEXT("+"):TEXT("−"),23,Snow,K.w,true);
        }
        if(Chosen || !F.valid(I)) Round(R.x-2,R.y-2,R.w+4,R.h+4,16,Accent);
        Round(R.x,R.y,R.w,R.h,14,Chosen?Teal:Panel);
        Hover(R.x,R.y,R.w,R.h,14);
        const FString Value=I==Form::Year?FString::Printf(TEXT("%04d"),Year):FString::Printf(TEXT("%02d"),F.value[I]);
        DrawFace(R.center(),R.y+12,Value,36,F.valid(I)?Snow:Coral,R.w-12,true,3);
    }
    Label(467,369,TEXT("."),26,Soft,13,true);
    Label(592,369,TEXT("."),26,Soft,13,true);
    Box(798,299,1,168,Edge);
    Label(967,368,TEXT(":"),26,Soft,16,true);
    if(F.failed) Label(350,491,TEXT("Startzeit konnte nicht übernommen werden."),19,Coral,737);
    else if(!F.valid())
    {
        const auto Hint=!F.valid(Form::Year)?TEXT("Bitte ein Jahr von 0001 bis 9998 eingeben."):
            !F.valid(Form::Month)?TEXT("Bitte einen Monat von 01 bis 12 eingeben."):
            !F.valid(Form::Day)?TEXT("Dieser Tag liegt außerhalb des gewählten Monats."):
            TEXT("Bitte eine Uhrzeit zwischen 00:00 und 23:59 eingeben.");
        Label(350,491,Hint,19,Coral,737);
    }
    else Label(350,491,FString(Trial?TEXT("Testbeginn     ·     "):TEXT("Tag 1     ·     "))+When,19,Mint,737);
    Label(350,526,TEXT("Ziffern eingeben oder mit + / − und dem Mausrad einstellen. Tab wechselt das Feld."),16,Soft,737);
    if(F.valid()) Button(startReview,TEXT("Weiter · Enter"),true);
    else
    {
        Round(startReview.x,startReview.y,startReview.w,startReview.h,FMath::Min(startReview.h*.36f,16.f),Sub);
        Label(startReview.center(),602,TEXT("Eingabe prüfen"),20,Soft,startReview.w-12,true);
    }
    if(!Trial)
    {
        Round(307,680,826,107,17,rgb(0xffffff));
        Label(350,693,TEXT("Ab der aktuellen Uhrzeit weiterrechnen   ·   Zähler behalten"),18,Mint,737);
        const TCHAR* Steps[]={TEXT("+1 Stunde"),TEXT("+1 Tag"),TEXT("+1 Monat · O"),TEXT("+90 Tage")};
        for(int I=0;I<4;++I) Button(advance(I),Steps[I]);
    }
}
