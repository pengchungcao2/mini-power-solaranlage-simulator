#include "SolarParkControls.h"
#include "SolarParkGeometry.h"

void ASolarPawn::ParkInput(APlayerController* PC,double Dt)
{
    namespace UI=solarparkui;
    auto& G=Session;
    const auto& F=G.farm;
    G.tick(Dt);
    auto Press=[&](FKey Key){ return PC->WasInputKeyJustPressed(Key); };
    float X=0.f,Y=0.f;
    const bool Click=Press(EKeys::LeftMouseButton) && solarrun::Pointer(PC,X,Y);
    auto On=[&](UI::Area R){ return Click && R.hit(X,Y); };
    if(On(UI::leave) || Press(EKeys::Escape) || Press(EKeys::BackSpace))
    {
        StoreProgress();
        ResetMenu();
        ReturnToMenu();
        return;
    }

    int View=Press(EKeys::V)?(ParkView+1)%3:-1;
    for(int I=0;I<3;++I) if(On(UI::view(I))) View=I;
    if(View>=0 || On(UI::reset) || Press(EKeys::Home))
    {
        if(View>=0) ParkView=View;
        ParkTurn=ParkTilt=0.;
        ParkZoom=1.;
        return;
    }
    if(PC->IsInputKeyDown(EKeys::RightMouseButton))
    {
        float DX=0.f,DY=0.f;
        PC->GetInputMouseDelta(DX,DY);
        ParkTurn=FRotator::NormalizeAxis(ParkTurn+DX*.27);
        ParkTilt=std::clamp(ParkTilt+DY*.21,-28.,65.);
    }
    const int Zoom=int(Press(EKeys::MouseScrollDown))-int(Press(EKeys::MouseScrollUp));
    if(Zoom) ParkZoom=std::clamp(ParkZoom*(Zoom>0?1.14:1./1.14),.48,1.65);

    if(G.finished())
    {
        if((On(UI::nextYear) || Press(EKeys::Enter)) && G.nextParkYear())
        {
            Award=0;
            NoticeTime=0.f;
            StoreProgress();
        }
        return;
    }
    if(Press(EKeys::B)) { ParkBatch=UI::nextSize(ParkBatch); return; }
    for(int I=0;I<4;++I)
        if(On(UI::quantity(I))) { ParkBatch=UI::sizes[I]; return; }

    int Option=Click?UI::orderAt(X,Y):0;
    const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
    for(int I=0;I<6;++I) if(Press(Keys[I])) Option=I+1;
    if(!Option) return;
    if(!G.manage(Option,ParkBatch))
    {
        if(Option==3 && F.health>=1.) Message(TEXT("Der Park ist bereits in bestem Zustand."));
        else if(F.cost(Option,ParkBatch)>F.budget)
            Message(Option!=3 && ParkBatch>1?TEXT("Zu wenig Guthaben. Wähle eine kleinere Menge."):
                                       TEXT("Zu wenig Guthaben. Verkaufe zuerst Strom."));
        else Message(TEXT("Die Aktion ist derzeit nicht möglich."));
        return;
    }
    NoticeTime=0.f;
    if(Option==3) Message(TEXT("Wartung abgeschlossen   ·   Zustand 100 %"));
    if(Option==2 || Option==4 || Option==5)
    {
        const TCHAR* ItemName=Option==2?(ParkBatch==1?TEXT("PV-Feld"):TEXT("PV-Felder")):
            Option==4?(ParkBatch==1?TEXT("Speicherschrank"):TEXT("Speicherschränke")):TEXT("Speichercontainer");
        Message(*FString::Printf(TEXT("+ %d %s   ·   in Betrieb"),ParkBatch,ItemName));
    }
    if(G.finished() && (CareerMode || G.paid))
        Award=Profile.award(G.cfg.site,G.score(),G.usedYear(),G.freePlay);
    StoreProgress();
}

void ASolarPawn::ParkCamera()
{
    using solarrun::WorldPoint;
    const auto Plan=solar::parkart::plan(Session);
    const bool Detail=ParkView!=0,Equipment=ParkView==1;
    const auto Target=WorldPoint(!Detail?Plan.center:Equipment?Plan.equipment:Plan.array);
    const bool LargePad=Plan.containers>0;
    const double Azimuth=(Equipment?(LargePad?15.:24.):20.)+ParkTurn;
    const double ElevationAngle=std::clamp((Equipment?(LargePad?15.:17.):Detail?23.:36.)+ParkTilt,9.,84.);
    Look=FRotator(-ElevationAngle,Azimuth,0.);
    double Range=Equipment?(LargePad?1640.:800.):1570.;
    if(!Detail)
    {
        // Fit the visible footprint, not the book value of the full park.
        // At 74 degrees the area between the controls is about 920 × 344 px.
        const auto Right=Look.RotateVector(FVector::RightVector);
        const auto Up=Look.RotateVector(FVector::UpVector);
        const auto Back=-Look.Vector();
        constexpr double Focal=955.47; // 720 / tan(37°)
        for(double X:{-.5,.5}) for(double Y:{-.5,.5}) for(double Z:{-160.,190.})
        {
            const FVector Offset(X*Plan.spanX,Y*Plan.spanY,Z);
            const double Width=std::abs(Offset.Dot(Right))/460.;
            const double Height=std::abs(Offset.Dot(Up))/172.;
            Range=std::max(Range,Focal*std::max(Width,Height)+Offset.Dot(Back));
        }
    }
    Eye=Target-Look.Vector()*(Range*ParkZoom);
}
