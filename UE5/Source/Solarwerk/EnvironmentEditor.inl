// The pre-existing roof objects are part of the installed system and aren't draggable.
namespace solarenvui
{
inline const TCHAR* Name(solar::Item Kind)
{
    return Kind==solar::Item::Maple?TEXT("Laubbaum"):Kind==solar::Item::Fir?TEXT("Tanne"):TEXT("Nachbarhaus");
}
// Name of the tree kind (solar::Decor::kind). Kind 0 keeps the old labels.
inline const TCHAR* KindName(const solar::Decor& D)
{
    static const TCHAR* Leaf[]={TEXT("Laubbaum"),TEXT("Birke"),TEXT("Spitzahorn"),TEXT("Kirsche"),TEXT("Linde"),TEXT("Apfelbaum"),
                                TEXT("Rotbuche"),TEXT("Stieleiche")};
    static_assert(sizeof(Leaf)/sizeof(Leaf[0])==solar::Decor::kinds(solar::Item::Maple));
    if(D.item==solar::Item::Maple) return Leaf[D.kind()];
    if(D.item==solar::Item::Fir) return D.kind()==1?TEXT("Kiefer"):TEXT("Tanne");
    return Name(D.item);
}
inline int Pick(const solar::Build& Draft,const FVector& Origin,const FVector& Ray,double& Height)
{
    // Test the whole object from the roof/crown down to the ground. A thin
    // tree still has a useful hit area when the entire neighbourhood is visible.
    int Found=-1;
    double Best=1.e7;
    for(int I=0;I<Draft.items;++I)
    {
        const auto& D=Draft.decor[I];
        if(D.rooftop()) continue;
        const double MinWidth=FMath::Max(1.,Origin.Z-D.height()*.5)*.012;
        const double Ground=Draft.surface(D.at).z;
        const FVector Low(D.at.u-FMath::Max(D.depth(),MinWidth),D.at.v-FMath::Max(D.width(),MinWidth),Ground);
        const FVector High(2.*D.at.u-Low.X,2.*D.at.v-Low.Y,Ground+D.height());
        double Near=0.,Far=Best;
        for(int Axis=0;Axis<3;++Axis)
        {
            if(FMath::Abs(Ray[Axis])<1.e-7)
            {
                if(Origin[Axis]<Low[Axis] || Origin[Axis]>High[Axis]) { Far=-1.; break; }
                continue;
            }
            const double A=(Low[Axis]-Origin[Axis])/Ray[Axis],B=(High[Axis]-Origin[Axis])/Ray[Axis];
            Near=FMath::Max(Near,FMath::Min(A,B));
            Far=FMath::Min(Far,FMath::Max(A,B));
        }
        if(Near<=Far && Near<Best) { Found=I; Best=Near; Height=Origin.Z+Ray.Z*Near; }
    }
    return Found;
}
}

// Both scene editors keep the camera and the ground anchor fixed during a
// resize. Releasing either half of the chord never turns it into a move.
bool ASolarPawn::ScaleTreeInput(APlayerController* PC,float X,float Y,bool Cursor,bool View,bool DraftMode)
{
    using namespace solarfront;
    using Mode=solar::TreeScale::Mode;
    using Result=solar::TreeScale::Result;
    auto& G=Session;
    auto& Size=TreeSizing;
    auto Held=[&](FKey Key){ return PC->IsInputKeyDown(Key); };
    auto Press=[&](FKey Key){ return PC->WasInputKeyJustPressed(Key); };
    if((Held(EKeys::LeftControl) || Held(EKeys::RightControl)) && Press(EKeys::Z))
    {
        Size.stop();
        if(!DraftMode) return false;
        if(Size.undoDraft(G)) { EnvGrip=0; EnvNote.Reset(); Surroundings->Additions(G); }
        return true;
    }
    if(Size.active() && (Size.live!=DraftMode || !Held(TreeSizeKey) ||
       (Size.mode==Mode::Drag && (!Held(EKeys::L) || !Cursor)))) Size.stop();
    if(!Size.active())
    {
        const auto& B=DraftMode?G.environment.draft:G.cfg;
        const int K=DraftMode?G.environment.selected:G.prop;
        if(K<0 || K>=B.items || !B.decor[K].tree()) return false;
        const bool Click=Cursor && Press(EKeys::LeftMouseButton);
        Mode Action=Mode::None;
        int Sign=0;
        if(Click && View && Held(EKeys::L))
        {
            Action=Mode::Drag;
            TreeSizeKey=EKeys::LeftMouseButton;
        }
        else if(Click && DraftMode)
        {
            for(int Dir:{-1,1})
            {
                if(envSize(Dir).hit(X,Y)) { Action=Mode::Crown; Sign=Dir; }
                if(envHeight(Dir).hit(X,Y)) { Action=Mode::Height; Sign=Dir; }
            }
            TreeSizeKey=EKeys::LeftMouseButton;
        }
        else if(!Click)
        {
            auto Match=[&](FKey Key,Mode Axis,int Dir)
            {
                if(Press(Key)) { Action=Axis; Sign=Dir; TreeSizeKey=Key; }
            };
            Match(EKeys::Add,Mode::Both,1); Match(EKeys::Subtract,Mode::Both,-1);
            Match(EKeys::Equals,Mode::Both,1); Match(EKeys::Hyphen,Mode::Both,-1);
            if(DraftMode)
            {
                Match(EKeys::R,Mode::Crown,1); Match(EKeys::Q,Mode::Crown,-1);
                Match(EKeys::PageUp,Mode::Height,1); Match(EKeys::PageDown,Mode::Height,-1);
            }
        }
        if(Action==Mode::None || !Size.begin(G,DraftMode,Action,Y,Sign)) return false;
        EnvGrip=0;
        Dragging=Nudging=false;
        EnvNote.Reset();
    }
    const auto Feedback=Size.update(G,Y,GetWorld()->GetDeltaSeconds());
    if(Feedback==Result::Changed)
    {
        EnvNote.Reset();
        Surroundings->Additions(G);
    }
    else if(DraftMode && Feedback==Result::Blocked) EnvNote=TEXT("Stamm braucht Platz. Baum versetzen.");
    else if(DraftMode && Feedback==Result::Limit)
    {
        const auto& D=G.environment.draft.decor[Size.index];
        EnvNote=Size.mode==Mode::Height?FString::Printf(TEXT("Höhengrenze bei %.1f m erreicht."),D.height()*.01):
            FString::Printf(TEXT("Größengrenze bei %d %% erreicht."),D.scalePct);
    }
    return true;
}

void ASolarPawn::EditEnvironment(APlayerController* PC)
{
    using namespace solarfront;
    auto& G=Session;
    auto& Env=G.environment;
    if(!Env.active) { AppView=0; return; }
    const auto& Draft=Env.draft;
    auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    auto Held=[&](FKey K){return PC->IsInputKeyDown(K);};
    float X=0.f,Y=0.f;
    const bool Cursor=solarrun::Pointer(PC,X,Y);
    const bool Click=Cursor && Press(EKeys::LeftMouseButton);
    auto On=[&](solarfront::Rect R){return Click && R.hit(X,Y);};
    const bool Apply=Press(EKeys::Enter) || On(envApply);
    if(Apply || Press(EKeys::Escape) || Press(EKeys::BackSpace) || On(envCancel))
    {
        TreeSizing.stop();
        EnvGrip=0;
        if(Apply)
        {
            if(!G.applyEnvironment(Life)) { EnvNote=TEXT("Bitte die markierte Position prüfen."); return; }
            Yard->Environment(G.cfg);
            LastCover=-1;
        }
        else
        {
            G.cancelEnvironment();
            if(!G.cfg.customEnvironment) Yard->Environment(G.cfg);
        }
        Surroundings->Additions(G);
        AppView=0;
        return;
    }
    auto Refresh=[&](bool OK,const TCHAR* Error)
    {
        if(OK) { EnvNote.Reset(); Surroundings->Additions(G); }
        else EnvNote=Error;
    };
    if(ScaleTreeInput(PC,X,Y,Cursor,Cursor && envViewport.hit(X,Y),true)) return;
    auto ResetView=[&]()
    {
        EnvYaw=-90.; EnvPitch=64.; EnvZoom=1.; EnvGrip=0; EnvCenter=FVector2D::ZeroVector;
        double Reach=0.;
        for(int I=0;I<Draft.items;++I)
        {
            const auto& D=Draft.decor[I];
            if(D.item!=solar::Item::House) continue;
            Reach=FMath::Max(Reach,FMath::Max(FMath::Abs(D.at.u)+D.depth(),FMath::Abs(D.at.v)+D.width()));
        }
        if(Reach>4000.) EnvZoom=FMath::Clamp((Reach+500.)/2550.,1.,4.8);
    };
    // Scenery of the neighbourhood. It is not part of the draft: it changes
    // no shadow and no yield and is kept with the preferences.
    for(int I=0;I<2;++I) if(On(envScenery(I)))
    {
        ChooseSurroundings(SurroundingsKind()==I+1?0:I+1);
        if(!G.cfg.customEnvironment) Yard->Environment(Draft);
        return;
    }
    if(On(envReset) || Press(EKeys::Home)) { ResetView(); return; }
    if(On(envTop) || Press(EKeys::V)) { EnvPitch=EnvPitch>89.?64.:89.9; EnvGrip=0; return; }
    const bool InView=Cursor && envViewport.hit(X,Y);
    const int Zoom=int(On(envZoom(-1)) || (InView && Press(EKeys::MouseScrollDown)))-
                   int(On(envZoom(1)) || (InView && Press(EKeys::MouseScrollUp)));
    if(Zoom) { EnvZoom=FMath::Clamp(EnvZoom*std::pow(1.16,Zoom),.36,4.8); return; }
    const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three};
    for(int I=0;I<3;++I) if(On(envAdd(I)) || Press(Keys[I]))
    {
        const bool OK=G.addEnvironment(static_cast<solar::Item>(I));
        if(OK) TreeSizing.undoIndex=-1;
        if(OK) ResetView();
        Refresh(OK,TEXT("Kein freier Platz für dieses Objekt."));
        return;
    }
    const int Cycle=On(envPick(-1))?-1:On(envPick(1)) || Press(EKeys::Tab)?1:0;
    if(Cycle)
    {
        int K=Env.selected;
        if(K<0 && Cycle<0) K=0;
        for(int I=0;I<Draft.items;++I)
        {
            K=(K+Cycle+Draft.items)%Draft.items;
            if(Draft.decor[K].rooftop()) continue;
            Env.selected=K;
            ResetView();
            const auto& D=Draft.decor[K];
            if(EnvZoom>1.) { EnvCenter=FVector2D(D.at.u,D.at.v); EnvZoom=.85; }
            Refresh(true,TEXT(""));
            break;
        }
        return;
    }
    if(Env.selected>=0)
    {
        const auto& D=Draft.decor[Env.selected];
        if(On(envFocus) || Press(EKeys::F))
        {
            EnvCenter=FVector2D(D.at.u,D.at.v);
            const double Span=FMath::Max(D.width(),D.depth())*2.;
            EnvZoom=FMath::Clamp(FMath::Max(D.height()+1400.,Span+600.)/6200.,.39,.8);
            EnvGrip=0;
            return;
        }
        if(On(envRemove) || Press(EKeys::Delete))
        {
            TreeSizing.undoIndex=-1;
            EnvGrip=0;
            Refresh(G.removeEnvironment(),TEXT("Dieses Objekt bleibt bestehen."));
            return;
        }
        // Change the crown profile in place.
        const int Kind=D.tree()?int(On(envKind(1)) || Press(EKeys::K))-int(On(envKind(-1))):0;
        if(Kind)
        {
            Refresh(G.kindEnvironment(Kind),TEXT(""));
            return;
        }
        const int Size=int(On(envSize(1)) || Press(EKeys::R))-int(On(envSize(-1)) || Press(EKeys::Q));
        const int Height=int(On(envHeight(1)) || Press(EKeys::PageUp))-int(On(envHeight(-1)) || Press(EKeys::PageDown));
        if(Size || Height)
        {
            const bool Limit=(Size>0 && D.scalePct>=D.maxScale()) ||
                             (Size<0 && D.scalePct<=solar::Decor::minScale) ||
                             (Height>0 && D.height()>=D.maxHeight()) ||
                             (Height<0 && D.height()<=D.minHeight());
            if(G.resizeEnvironment(Size,Height)) Refresh(true,TEXT(""));
            else if(Limit) EnvNote=Size?FString::Printf(TEXT("Größengrenze bei %d %% erreicht."),D.scalePct):
                FString::Printf(TEXT("Höhengrenze bei %.1f m erreicht."),D.height()*.01);
            else EnvNote=D.tree()?TEXT("Stamm braucht Platz. Baum versetzen."):
                                  TEXT("Zu wenig Platz. Haus verschieben.");
            return;
        }
        const int Across=int(Press(EKeys::Right))-int(Press(EKeys::Left));
        const int Forward=int(Press(EKeys::Up))-int(Press(EKeys::Down));
        if(Across || Forward)
        {
            const double Cm=Held(EKeys::LeftShift)||Held(EKeys::RightShift)?5.:25.;
            const FVector Delta=FRotator(0.,EnvYaw,0.).RotateVector(FVector(Forward*Cm,Across*Cm,0.));
            Refresh(G.moveEnvironment(Delta.X,Delta.Y),TEXT("Position belegt oder außerhalb."));
            return;
        }
    }
    if(EnvGrip && !Held(EnvGrip==1?EKeys::LeftMouseButton:EnvGrip==2?EKeys::RightMouseButton:EKeys::MiddleMouseButton))
        EnvGrip=0;
    if(!InView) return;
    const FVector2D Pointer(X,Y);
    if(Press(EKeys::RightMouseButton) || Press(EKeys::MiddleMouseButton))
    {
        EnvGrip=Press(EKeys::RightMouseButton)?2:3;
        EnvPointer=Pointer;
        return;
    }
    if(EnvGrip>=2)
    {
        const FVector2D Delta=Pointer-EnvPointer;
        EnvPointer=Pointer;
        if(EnvGrip==2)
        {
            EnvYaw=FMath::UnwindDegrees(EnvYaw-Delta.X*.28);
            EnvPitch=FMath::Clamp(EnvPitch+Delta.Y*.23,40.,89.9);
        }
        else
        {
            const FVector Pan=FRotator(0.,EnvYaw,0.).RotateVector(FVector(Delta.Y,-Delta.X,0.))*EnvZoom*10.;
            EnvCenter.X=FMath::Clamp(EnvCenter.X+Pan.X,-solar::neighbourRange,solar::neighbourRange);
            EnvCenter.Y=FMath::Clamp(EnvCenter.Y+Pan.Y,-solar::neighbourRange,solar::neighbourRange);
        }
        return;
    }
    if(!Click && EnvGrip!=1) return;
    int32 W=0,H=0;
    PC->GetViewportSize(W,H);
    const float Scale=FMath::Min(W/1440.f,H/810.f);
    FVector Origin,Ray;
    if(!PC->DeprojectScreenPositionToWorld(W*.5f+(X-720.f)*Scale,H*.5f+(Y-405.f)*Scale,Origin,Ray) || Ray.Z>-.01) return;
    if(Click)
    {
        EnvGrip=0;
        const int Hit=solarenvui::Pick(Draft,Origin,Ray,EnvGrabZ);
        if(Env.selected!=Hit)
        {
            Env.selected=Hit;
            Refresh(true,TEXT(""));
        }
        if(Hit<0) return;
        EnvPointer=Pointer;
        EnvGrip=1;
    }
    if(Env.selected<0) return;
    const auto At=Origin+Ray*((EnvGrabZ-Origin.Z)/Ray.Z);
    const auto& Pos=Draft.decor[Env.selected].at;
    if(Click) EnvOffset=FVector2D(Pos.u-At.X,Pos.v-At.Y);
    else if((Pointer-EnvPointer).SizeSquared()>1.)
    {
        EnvPointer=Pointer;
        Refresh(G.placeEnvironment(At.X+EnvOffset.X,At.Y+EnvOffset.Y,true),TEXT("Position belegt oder außerhalb."));
    }
}

void ASolarHUD::EnvironmentPanel(const ASolarPawn& Pawn)
{
    using namespace solarui;
    using namespace solarfront;
    const auto& G=Pawn.Session;
    const auto& L=Pawn.Life;
    const auto& Env=G.environment;
    const auto& B=Env.draft;
    const bool OK=G.environmentOK();
    int Count=0,Pick=0;
    for(int I=0;I<B.items;++I) if(!B.decor[I].rooftop())
    {
        ++Count;
        if(I==Env.selected) Pick=Count;
    }
    auto Key=[&](solarfront::Rect R,const FString& Title,bool Main=false,bool Active=false)
    { Chip(R.x,R.y,R.w,R.h,Title,Main,Active); };
    Box(29,25,971,64,Ink);
    const int Minute=FMath::Clamp(int(L.hour*60.),0,1439);
    Label(49,30,FString::Printf(TEXT("Pause   ·   %02d.%02d.   %02d:%02d"),L.day,L.month,Minute/60,Minute%60),20,Soft,238);
    Box(305,39,1,37,Edge);
    Label(331,30,FString::Printf(TEXT("Bisher   %.0f W"),L.pv),22,Snow,214);
    const double Preview=OK?G.environmentPreview(L):0.;
    Label(558,30,OK?FString::Printf(TEXT("Vorschau   %.0f W"),Preview):FString(TEXT("Vorschau   –")),22,Mint,248);
    if(OK) Label(827,30,FString::Printf(TEXT("%+.0f W"),Preview-L.pv),22,Mint,151);
    const auto Sun=L.sun();
    const auto Before=solar::directShade(G.cfg.spec(),Sun);
    if(Before.incident>0.)
    {
        Label(49,61,TEXT("Direktlicht blockiert"),17,Soft,238);
        Label(331,61,Num(Before.fraction()*100.,1)+TEXT(" %"),18,Snow,214);
        if(OK)
        {
            const auto After=solar::directShade(B.spec(),Sun);
            Label(558,61,Num(After.fraction()*100.,1)+TEXT(" %"),18,Mint,248);
            Label(827,61,FString::Printf(TEXT("%d / %d  "),After.affected,After.panels)+Local(TEXT("Module")),17,Soft,151);
        }
    }
    else Label(49,61,TEXT("Kein direktes Sonnenlicht"),17,Soft,238);
    Box(1018,25,393,758,Ink);
    Typeface(1038,42,TEXT("Umgebung"),31,Snow,350,false,1);
    Label(1039,89,TEXT("Objekt hinzufügen"),17,Soft,352);
    for(int I=0;I<3;++I) Key(envAdd(I),FString(TEXT("+ "))+solarenvui::Name(static_cast<solar::Item>(I)),false,true);
    Box(1039,186,351,1,Edge);
    if(Count)
    {
        Key(envPick(-1),TEXT("‹"));
        Key(envPick(1),TEXT("›"));
    }
    if(Pick)
    {
        const auto& D=B.decor[Env.selected];
        Label(1214,218,FString::Printf(TEXT("%s   %d / %d"),*Local(solarenvui::KindName(D)),Pick,Count),20,Snow,240,true);
        Label(1039,277,FString::Printf(TEXT("%s   ·   %d–%d %%"),D.tree()?TEXT("Kronendurchmesser"):
            TEXT("Breite × Tiefe"),solar::Decor::minScale,D.maxScale()),17,Soft,346);
        Key(envSize(-1),TEXT("−"),false,D.scalePct>solar::Decor::minScale);
        Key(envSize(1),TEXT("+"),false,D.scalePct<D.maxScale());
        const auto Size=D.tree()?Num(D.width()*.02,1):Num(D.width()*.02,1)+TEXT(" × ")+Num(D.depth()*.02,1);
        Label(1214,315,FString::Printf(TEXT("%s m    ·    %d %%"),*Size,D.scalePct),20,Snow,236,true);
        Label(1039,363,FString::Printf(TEXT("Höhe   ·   %.0f–%.0f m"),D.minHeight()*.01,D.maxHeight()*.01),17,Soft,346);
        Key(envHeight(-1),TEXT("−"),false,D.height()>D.minHeight());
        Key(envHeight(1),TEXT("+"),false,D.height()<D.maxHeight());
        Label(1214,401,Num(D.height()*.01,1)+TEXT(" m"),21,Snow,236,true);
        if(D.tree())
        {
            // One line for the place, the row below changes the kind of tree.
            Label(1039,452,FString::Printf(TEXT("X   %s m          Y   %s m"),*Num(D.at.u*.01,2),*Num(D.at.v*.01,2)),18,Soft,348);
            Key(envKind(-1),TEXT("‹"));
            Key(envKind(1),TEXT("›"));
            Label(1214,493,solarenvui::KindName(D),21,Snow,236,true);
        }
        else
        {
            Label(1039,454,TEXT("Position   ·   bis ±100 m"),17,Soft,350);
            Label(1039,482,FString::Printf(TEXT("X   %s m          Y   %s m"),*Num(D.at.u*.01,2),*Num(D.at.v*.01,2)),20,Snow,348);
        }
        Key(envFocus,TEXT("Zentrieren  ·  F"));
        Key(envRemove,TEXT("Entfernen"));
    }
    else
    {
        Label(1214,218,Count?TEXT("Objekt wählen"):TEXT("Keine Objekte"),20,Snow,236,true);
        Label(1214,330,Count?TEXT("Baum oder Haus anklicken"):TEXT("Oben ein Objekt hinzufügen"),21,Mint,348,true);
        Label(1214,370,TEXT("Dann mit der Maus verschieben."),18,Soft,349,true);
    }
    Box(1039,601,351,1,Edge);
    {
        const TCHAR* Sceneries[]={TEXT("Lindenallee"),TEXT("Streuobstwiese")};
        for(int I=0;I<2;++I) Key(envScenery(I),Sceneries[I],false,Pawn.SurroundingsKind()==I+1);
    }
    Label(1039,653,!OK?FString(TEXT("Eigenes Haus und Anlage freihalten.")):
        !Pawn.EnvNote.IsEmpty()?Pawn.EnvNote:Pick?FString(TEXT("Pfeiltasten   ·   25 cm verschieben")):
        FString(TEXT("1 – 3   ·   Objekt hinzufügen")),17,!OK || !Pawn.EnvNote.IsEmpty()?Mint:Mint,351);
    Label(1039,679,Pick?TEXT("Umschalt   ·   5 cm   /   Tab   ·   Wechsel"):TEXT("Tab   ·   Nächstes Objekt wählen"),16,Soft,351);
    Key(envCancel,TEXT("Abbrechen"));
    if(OK) Key(envApply,TEXT("Übernehmen"),true);
    else Label(envApply.center(),723,TEXT("Übernehmen"),20,Soft,175,true);
    Box(29,701,971,82,Ink);
    Key(envTop,Pawn.EnvPitch>89.?TEXT("Schrägsicht"):TEXT("Draufsicht"));
    Key(envReset,TEXT("Gesamtansicht"));
    Key(envZoom(-1),TEXT("−")); Key(envZoom(1),TEXT("+"));
    const bool TreePicked=Pick && B.decor[Env.selected].tree();
    Label(500,718,TreePicked?TEXT("L + links ziehen   ·   Baum skalieren"):
        TEXT("Links ziehen   ·   Objekt bewegen      Rechts   ·   Drehen"),17,Snow,480);
    Label(500,745,TEXT("Mittlere Maustaste   ·   Ansicht verschieben     Rad   ·   Zoom"),16,Soft,480);
}
