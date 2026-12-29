// The drawing uses actual wall and appliance envelopes from the household
// model. The same transform is used for picking, dragging and dimensions.
const solar::FloorDrawing PlanMap(Plan,Editor.view);
const float L=PlanMap.left,R=PlanMap.px(Plan.half()),T=PlanMap.top,D=PlanMap.py(solar::apartment::front);
const float Metre=float(100.*PlanMap.scale);
const auto Outline=rgb(0x0d2937),Faint=rgb(0x16242e,.12f);
const int GroundColour=solar::interior::floorTones[Plan.floorStyle[Storey]];
const auto WallColour=rgb(solar::interior::wallTones[Plan.wallStyle[Storey]]);
const bool Hovering=PlanMap.inside(HotX,HotY) && !Editor.drawing && Editor.grip==solar::HouseTools::Grip::None;
const int UnderMouse=!Hovering?-1:Rooms?Editor.wallAt(B,FloorId,PlanMap.x(HotY),PlanMap.y(HotX)):
    Editor.appAt(B,FloorId,PlanMap.x(HotY),PlanMap.y(HotX));
const bool Moving=Editor.inside && Editor.moved && (Editor.draggingApp() || Editor.draggingWall());
const bool Invalid=Moving && !Editor.valid;
const auto Mark=Invalid?Warn:Mint;
Box(510,106,896,614,Ink);
Typeface(530,115,Storey?TEXT("Obergeschoss"):TEXT("Erdgeschoss"),23,Snow,215,false,1);
Label(746,119,Num(Plan.roomWidth*.01,2)+TEXT(" × ")+Num(Plan.roomDepth*.01,2)+TEXT(" m    ·    ")+
    Num(Plan.roomWidth*Plan.roomDepth*.0001,1)+TEXT(" m²"),16,Soft,347);
const auto* MeasuredWall=Rooms?(Moving?&Editor.wall:Editor.selected>=0?&Plan.walls[Editor.selected]:nullptr):nullptr;
const auto* MeasuredApp=!Rooms?(Moving?&Editor.app:Editor.selected>=0?&Plan.apps[Editor.selected]:nullptr):nullptr;
const solar::FloorMarker Guides(PlanMap,MeasuredWall,MeasuredApp);
const bool ShowMeasures=Editor.dimensions && Guides.shown;
auto PlanBox=[&](float U,float V,float W,float H,const auto& InkColour)
{
    if(PlanMap.crop(U,V,W,H)) Round(U,V,W,H,0.f,InkColour);
};
auto PlanRound=[&](float U,float V,float W,float H,float Radius,const auto& InkColour)
{
    if(PlanMap.crop(U,V,W,H)) Round(U,V,W,H,std::min(Radius,.5f*std::min(W,H)),InkColour);
};
auto PlanLine=[&](float U,float V,float EndU,float EndV,float Pen,const auto& InkColour)
{
    if(PlanMap.clip(U,V,EndU,EndV)) Line(U,V,EndU,EndV,Pen,InkColour);
};
PlanBox(L-6,T-6,R-L+12,D-T+12,WallColour);
PlanBox(L-2,T-2,R-L+4,D-T+4,Outline);
PlanBox(L,T,R-L,D-T,rgb(GroundColour));
// A pale wash keeps the chosen floor tone readable under dark lines and labels.
PlanBox(L,T,R-L,D-T,rgb(0xffffff,.45f));
// Rulers stay in the margins when the plan is zoomed. Translucent fills
// keep even a dense grid behind the walls and the furniture.
const float FrameLeft=std::max(L,PlanMap.L),FrameRight=std::min(R,PlanMap.R);
const float FrameTop=std::max(T,PlanMap.T),FrameBottom=std::min(D,PlanMap.D);
const int Divisions=Metre>=125.f?10:Metre>=62.f?2:1;
const int LabelEvery=Metre<35.f?2:1;
for(int I=0;I<=Plan.roomWidth*Divisions/100;++I)
{
    const float X=L+I*Metre/Divisions;
    if(X<FrameLeft || X>FrameRight) continue;
    const bool Whole=I%Divisions==0;
    if(I && Editor.showGrid) PlanBox(X-.5f,FrameTop,1.f,FrameBottom-FrameTop,Whole?Faint:rgb(0x16242e,.06f));
    if(!Whole) continue;
    Line(X,FrameTop-5,X,FrameTop-9,1.f,Soft);
    if(!(I/Divisions%LabelEvery) && (!ShowMeasures || std::abs(X-Guides.horizontal.center())>55.f))
        Label(X,FrameTop-30,FString::Printf(TEXT("%d"),I/Divisions),14,Soft,30,true);
}
for(int I=0;I<=Plan.roomDepth*Divisions/100;++I)
{
    const float Y=D-I*Metre/Divisions;
    if(Y<FrameTop || Y>FrameBottom) continue;
    const bool Whole=I%Divisions==0;
    if(I && Editor.showGrid) PlanBox(FrameLeft,Y-.5f,FrameRight-FrameLeft,1.f,Whole?Faint:rgb(0x16242e,.06f));
    if(!Whole) continue;
    Line(FrameLeft-5,Y,FrameLeft-10,Y,1.f,Soft);
    if(!(I/Divisions%LabelEvery) && (!ShowMeasures || std::abs(Y-Guides.vertical.mid())>22.f))
        Label(FrameLeft-27,Y-8,FString::Printf(TEXT("%d"),I/Divisions),14,Soft,26,true);
}
if(ShowMeasures)
{
    Line(Guides.u,FrameTop-8,Guides.u,Guides.v,1.f,Mark);
    Line(FrameLeft-5,Guides.v,Guides.u,Guides.v,1.f,Mark);
}
if(solar::twoStoreys(B))
{
    const auto Stairs=solar::apartment::stairs(Plan);
    const float U=PlanMap.px(Stairs.lo),V=PlanMap.py(Stairs.right);
    const float W=PlanMap.px(Stairs.hi)-U,H=PlanMap.py(Stairs.left)-V;
    PlanBox(U,V,W,H,Outline);
    for(int I=0;I<11;++I) PlanBox(U+2,V+2+I*(H-3)/11.f,W-4,(H-3)/11.f-1.6f,rgb(0x617785));
    const float Middle=U+W*.5f;
    PlanLine(Middle,V+.8f*H,Middle,V+.2f*H,1.8f,Snow);
    for(int I:{-1,1}) PlanLine(Middle,V+.8f*H,Middle+I*5,V+.8f*H-7,2.f,Snow);
}
const auto& Entry=solar::living[9];
const float DoorX=PlanMap.px(Entry.lo),DoorY=PlanMap.py(Entry.right),DoorW=PlanMap.px(Entry.hi)-DoorX;
PlanBox(DoorX,DoorY,DoorW,D-DoorY+6,Outline);
PlanLine(DoorX,D,DoorX,DoorY,2.f,Mint);
for(int I=0;I<12;++I)
{
    const double A=I*7.5*solar::rad,Z=A+7.5*solar::rad;
    PlanLine(DoorX+DoorW*float(std::cos(A)),D-DoorW*float(std::sin(A)),
         DoorX+DoorW*float(std::cos(Z)),D-DoorW*float(std::sin(Z)),1.4f,Soft);
}
if(Rooms && Editor.dimensions && !Invalid)
{
#include "SolarDoorPaths.inl"
    // A dark edge keeps the light swing readable over pale floors and grids.
    // Paint below the jambs, handles and measurements, using the same clip.
    auto SketchDoor=[&](double X,double Y,double EndX,double EndY,double Pen)
    {
        const float U=PlanMap.px(Y),V=PlanMap.py(X),U2=PlanMap.px(EndY),V2=PlanMap.py(EndX);
        const float Width=float(Pen*std::clamp(PlanMap.scale,.52,.78));
        PlanLine(U,V,U2,V2,Width+1.8f,Outline);
        PlanLine(U,V,U2,V2,Width,Snow);
    };
    DrawDoorPaths(Plan,FloorId,SketchDoor,Moving?&Editor.wall:nullptr,Editor.selected);
}
auto DrawWall=[&](const solar::Partition& W,int Id,bool Live)
{
    if(W.floor!=FloorId || W.length<=0.) return;
    const bool Chosen=Live || (Rooms && Id==Editor.selected);
    const bool Over=Rooms && Id==UnderMouse;
    const auto Tint=Chosen?(Live?Mark:Mint):Over?Gold:WallColour;
    auto Stroke=[&](double Start,double End)
    {
        if(End<=Start) return;
        const float X1=PlanMap.px(W.alongX?W.y:Start),Y1=PlanMap.py(W.alongX?Start:W.x);
        const float X2=PlanMap.px(W.alongX?W.y:End),Y2=PlanMap.py(W.alongX?End:W.x);
        const float Thickness=float(solar::Partition::width*PlanMap.scale);
        const float U=W.alongX?X1-Thickness*.5f:X1,V=W.alongX?Y2:Y1-Thickness*.5f;
        const float Span=W.alongX?Thickness:X2-X1,Rise=W.alongX?Y1-Y2:Thickness;
        PlanBox(U-1.5f,V-1.5f,Span+3,Rise+3,Outline);
        PlanBox(U,V,Span,Rise,Tint);
    };
    if(W.door>0. && W.door<=W.length)
    {
        const double Centre=W.start()+W.door;
        const double HalfOpening=solar::Partition::opening*.5;
        Stroke(W.start(),Centre-HalfOpening);
        Stroke(Centre+HalfOpening,W.end());
        const float DX=PlanMap.px(W.alongX?W.y:Centre),DY=PlanMap.py(W.alongX?Centre:W.x);
        const float Half=float(HalfOpening*PlanMap.scale);
        if(W.alongX)
        {
            PlanBox(DX-Half,DY-Half,2*Half,2*Half,FLinearColor(Gold.R,Gold.G,Gold.B,.14f));
            PlanLine(DX,DY-Half,DX,DY+Half,1.f,Soft);
            for(int K:{-1,1}) PlanLine(DX-6,DY+K*Half,DX+6,DY+K*Half,3.f,Tint);
        }
        else
        {
            PlanBox(DX-Half,DY-Half,2*Half,2*Half,FLinearColor(Gold.R,Gold.G,Gold.B,.14f));
            PlanLine(DX-Half,DY,DX+Half,DY,1.f,Soft);
            for(int K:{-1,1}) PlanLine(DX+K*Half,DY-6,DX+K*Half,DY+6,3.f,Tint);
        }
        if(Chosen || Over)
        {
            PlanRound(DX-7,DY-7,14,14,7,Outline);
            PlanRound(DX-4,DY-4,8,8,4,Gold);
        }
    }
    else Stroke(W.start(),W.end());
    if(Chosen || Over)
    {
        for(double End:{W.start(),W.end()})
        {
            const float X=PlanMap.px(W.alongX?W.y:End),Y=PlanMap.py(W.alongX?End:W.x);
            PlanRound(X-7,Y-7,14,14,7,Outline);
            PlanRound(X-4,Y-4,8,8,4,Tint);
        }
    }
};
auto DrawApp=[&](const solar::RoomDevice& A,int Id,bool Live)
{
    if(A.floor!=FloorId) return;
    const bool Chosen=Live || (!Rooms && Id==Editor.selected);
    const bool Over=!Rooms && Id==UnderMouse;
    const auto Material=A.kind==solar::plantKind?rgb(0xa6c68b):
        A.kind>=solar::vanityKind?rgb(0xcfe8e8):A.furniture()?rgb(0xe4c6a0):rgb(0x9fc3d0);
    const auto Tint=Chosen?(Live?Mark:Mint):Over?Gold:Material;
    const float X=PlanMap.px(A.y-A.dy()),Y=PlanMap.py(A.x+A.dx());
    const float W=PlanMap.px(A.y+A.dy())-X,H=PlanMap.py(A.x-A.dx())-Y;
    if(X+W<PlanMap.L-7 || X>PlanMap.R+7 || Y+H<PlanMap.T-7 || Y>PlanMap.D+7) return;
    const float CX=X+W*.5f,CY=Y+H*.5f;
    const float Radius=std::min(5.f,.16f*std::min(W,H));
    PlanRound(X-1,Y-1,W+2,H+2,Radius+1,Chosen?Tint:Outline);
    PlanRound(X+1,Y+1,W-2,H-2,Radius,Tint);
    // Local front, back and sides rotate together with the item.
    auto Point=[&](double Along,double Across)
    {
        const double P1=A.model().depth*Along,P2=A.model().width*Across;
        const double DX=A.turn==0?P1:A.turn==1?-P2:A.turn==2?-P1:P2;
        const double DY=A.turn==0?P2:A.turn==1?P1:A.turn==2?-P2:-P1;
        return solar::V{PlanMap.px(A.y+DY),PlanMap.py(A.x+DX),0.};
    };
    auto Detail=[&](double U,double V,double U2,double V2,float Pen)
    {
        const auto One=Point(U,V),Two=Point(U2,V2);
        PlanLine(float(One.x),float(One.y),float(Two.x),float(Two.y),Pen,Outline);
    };
    // All details are relative to the local length and width. A sink,
    // cupboard or chair keeps its front edge through all four rotations.
    auto Inset=[&](double U,double V,double Depth,double Width,float Corner)
    {
        const auto Near=Point(U-Depth*.5,V-Width*.5),Far=Point(U+Depth*.5,V+Width*.5);
        const float Left=float(std::min(Near.x,Far.x)),Top=float(std::min(Near.y,Far.y));
        const float SpanX=float(std::abs(Near.x-Far.x)),SpanY=float(std::abs(Near.y-Far.y));
        const float Curve=std::min(Corner,std::min(SpanX,SpanY)*.5f);
        PlanRound(Left,Top,SpanX,SpanY,Curve,Outline);
        if(SpanX>4 && SpanY>4)
            PlanRound(Left+1.6f,Top+1.6f,SpanX-3.2f,SpanY-3.2f,std::max(.1f,Curve-1.6f),Tint);
    };
    auto DotAt=[&](double U,double V,float Size)
    {
        const auto At=Point(U,V);
        PlanRound(float(At.x)-Size,float(At.y)-Size,2*Size,2*Size,Size,Outline);
    };
    if(A.kind==9 || A.kind==solar::bedKind || A.kind==solar::singleBedKind || A.kind==solar::armchairKind)
    {
        Detail(.29,-.42,.29,.42,2.f);
        for(int I:{-1,1}) Detail(.38,I*.41,-.38,I*.41,2.f);
        if(A.kind==solar::bedKind || A.kind==solar::singleBedKind)
        {
            if(A.kind==solar::bedKind) Detail(.29,0.,.42,0.,2.f);
            Detail(.07,-.41,.07,.41,2.f);
        }
        else if(A.kind==9) for(int I:{-1,1}) Detail(.28,I*.14,-.38,I*.14,1.3f);
        else Inset(-.04,0.,.45,.57,4.f);
    }
    else if(A.kind==solar::diningKind)
    {
        Inset(0.,0.,.86,.44,4.f);
        for(int I:{-1,1}) for(int J:{-1,1})
        {
            Inset(I*.215,J*.345,.28,.20,3.f);
            Detail(I*.215-.11,J*.46,I*.215+.11,J*.46,1.8f);
            DotAt(I*.215,J*.12,3.2f);
        }
    }
    else if(A.kind==solar::sinkKind || A.kind==solar::vanityKind)
    {
        const bool Kitchen=A.kind==solar::sinkKind;
        const double Centre=Kitchen?-.14:0.;
        Inset(0.,Centre,.51,Kitchen?.48:.73,Kitchen?3.f:8.f);
        Detail(.39,Centre,.15,Centre,2.f);
        DotAt(-.05,Centre,1.4f);
        if(Kitchen) for(double V:{.19,.28,.37}) Detail(.23,V,-.23,V,1.3f);
    }
    else if(A.kind==solar::drawerKind || A.kind==solar::dresserKind || A.kind==solar::nightstandKind)
    {
        const bool Split=A.kind==solar::dresserKind;
        if(Split) Detail(-.31,0.,.38,0.,1.4f);
        for(double U:{-.1,.20})
        {
            Detail(U,-.4,U,.4,1.3f);
            if(Split) for(int I:{-1,1}) DotAt(U+.1,I*.22,1.2f);
            else DotAt(U+.10,0.,1.2f);
        }
    }
    else if(A.kind==solar::counterKind || A.kind==solar::islandKind)
    {
        Inset(0.,0.,.72,.87,2.f);
        if(A.kind==solar::islandKind)
        {
            Inset(.05,-.21,.49,.30,3.f);
            for(double U:{-.08,.16}) for(double V:{.16,.30}) DotAt(U,V,3.3f);
        }
    }
    else if(A.kind==solar::diningChairKind)
    {
        Inset(-.05,0.,.54,.70,4.f);
        Detail(.33,-.37,.33,.37,2.6f);
    }
    else if(A.kind==solar::plantKind)
    {
        DotAt(0.,0.,2.8f);
        for(int I=0;I<6;++I)
        {
            const double Angle=I*60.*solar::rad;
            Detail(.15*std::cos(Angle),.15*std::sin(Angle),.31*std::cos(Angle),.31*std::sin(Angle),2.6f);
        }
    }
    else if(A.kind==solar::rugTableKind) Inset(0.,0.,.70,.82,8.f);
    else if(A.kind==solar::consoleKind || A.kind==solar::sideboardKind)
    {
        if(A.kind==solar::consoleKind) Detail(.18,-.34,.18,.34,3.f);
        for(int I:{-1,1}) Detail(-.32,I*.18,A.kind==solar::consoleKind?.16:.37,I*.18,1.5f);
    }
    else if(A.kind==solar::coatKind)
    {
        Detail(.27,-.38,.27,.38,2.f);
        for(double V:{-.28,0.,.28}) { Detail(.22,V,-.11,V,1.8f); DotAt(-.11,V,2.f); }
    }
    else if(A.kind==solar::showerKind)
    {
        for(int I:{-1,1}) for(int J:{-1,1}) Detail(I*.34,J*.34,I*.08,J*.08,1.1f);
        DotAt(0.,0.,2.8f);
        Detail(.40,-.40,.40,.4,2.f);
    }
    else if(A.kind==solar::bathKind)
    {
        Inset(0.,0.,.73,.87,12.f);
        DotAt(0.,.30,1.8f);
        Detail(0.,.44,0.,.35,2.4f);
    }
    else if(A.kind==solar::wcKind)
    {
        Inset(-.09,0.,.58,.65,7.f);
        Inset(.31,0.,.20,.76,1.5f);
    }
    else if(A.kind==4 || A.kind==7)
    {
        const float Dot=std::min(W,H)*.27f;
        PlanRound(CX-Dot,CY-Dot,2*Dot,2*Dot,Dot,Outline);
        PlanRound(CX-2,CY-2,4,4,2,Tint);
    }
    else if(A.kind==5)
        for(int I:{-1,1}) for(int J:{-1,1}) PlanRound(CX+I*W*.19f-3,CY+J*H*.19f-3,6,6,3,Outline);
    else if(A.kind==solar::wardrobeKind || A.kind==10)
        for(int I:{-1,0,1}) Detail(.4,.22*I,-.4,.22*I,1.5f);
    else if(A.kind==1 || A.kind==6) Detail(.15,-.36,.15,.36,4.f);
    else Detail(.16,-.37,.16,.37,1.4f);
    Detail(-.35,-.24,-.35,.24,2.4f);
    if(Chosen)
    {
        const auto FrontEdge=Point(-.44,0.);
        PlanRound(float(FrontEdge.x)-4,float(FrontEdge.y)-4,8,8,4,Outline);
        PlanRound(float(FrontEdge.x)-2,float(FrontEdge.y)-2,4,4,2,Gold);
    }
};
for(int I=0;I<int(Plan.walls.size());++I)
    if(!Rooms || I!=Editor.selected) DrawWall(Plan.walls[I],I,false);
for(int I=0;I<int(Plan.apps.size());++I)
    if(Rooms || I!=Editor.selected) DrawApp(Plan.apps[I],I,false);
if(Moving)
{
    if(Rooms) DrawWall(Editor.wall,-1,true);
    else DrawApp(Editor.app,-1,true);
}
else if(Editor.selected>=0)
{
    if(Rooms) DrawWall(Plan.walls[Editor.selected],Editor.selected,false);
    else DrawApp(Plan.apps[Editor.selected],Editor.selected,false);
}
if(Rooms && Plan.acFloor==FloorId && !Moving && !Editor.drawing)
{
    const float U=PlanMap.px(Plan.acY),V=PlanMap.py(Plan.acX);
    if(PlanMap.inside(U,V))
    {
        const auto Tone=std::hypot(U-HotX,V-HotY)<=15.?Mint:Gold;
        PlanRound(U-12,V-12,24,24,12,Outline);
        PlanRound(U-9,V-9,18,18,9,Tone);
        for(int I:{-1,1}) PlanRound(U+3*I-1.6f,V-2,3.2f,4,1.6f,Outline);
    }
}
if(Editor.drawing && !Moving && PlanMap.inside(HotX,HotY))
{
    PlanLine(HotX-8,HotY,HotX+8,HotY,1.6f,Mint);
    PlanLine(HotX,HotY-8,HotX,HotY+8,1.6f,Mint);
}
if(ShowMeasures)
{
    auto Dimension=[&](hp::Button Tag,const FString& Title,int Field)
    {
        const auto Caption=Editor.number==Field?Gold:Mark;
        Round(Tag.x,Tag.y,Tag.w,Tag.h,5,Caption);
        Round(Tag.x+1,Tag.y+1,Tag.w-2,Tag.h-2,4,Outline);
        if(!Moving && Editor.number<0) Hover(Tag.x,Tag.y,Tag.w,Tag.h,5);
        Label(Tag.center(),Tag.mid()-8,Title,15,Caption,Tag.w-4,true);
    };
    if(MeasuredWall && MeasuredWall->length>0.)
    {
        const float Offset=float(MeasuredWall->length*.5*PlanMap.scale);
        const float U=Guides.length.center(),V=Guides.length.mid();
        if(MeasuredWall->alongX)
        {
            PlanLine(U,Guides.v-Offset,U,Guides.v+Offset,1.f,Mark);
            for(int I:{-1,1}) PlanLine(U-4,Guides.v+I*Offset-4,U+4,Guides.v+I*Offset+4,1.5f,Mark);
        }
        else
        {
            PlanLine(Guides.u-Offset,V,Guides.u+Offset,V,1.f,Mark);
            for(int I:{-1,1}) PlanLine(Guides.u+I*Offset-4,V-4,Guides.u+I*Offset+4,V+4,1.5f,Mark);
        }
        Dimension(Guides.length,Num(MeasuredWall->length*.01,2)+TEXT(" m"),0);
    }
    Dimension(Guides.horizontal,Num(Guides.fromLeft*.01,2)+TEXT(" m"),2);
    Dimension(Guides.vertical,Num(Guides.fromFront*.01,2),1);
}
const auto Hint=Invalid?TEXT("Kein Platz. Die letzte gültige Position bleibt erhalten."):
    Editor.drawing?TEXT("Startpunkt halten und Wand ziehen   ·   Umschalt für 1 cm"):
    Rooms && Editor.selected>=0 && Plan.walls[Editor.selected].door>0.?
        TEXT("Endpunkte ändern die Länge. Am goldenen Punkt die Tür verschieben."):
    Editor.view.zoom>1.?TEXT("Rechts ziehen verschiebt den Plan   ·   Mittelklick passt ein"):
    Rooms?TEXT("Wände ziehen   ·   Mausrad zoomt   ·   Umschalt für 1 cm"):
    ShowMeasures?TEXT("Maß anklicken zum Ändern   ·   R dreht   ·   Umschalt für 1 cm"):
    TEXT("Objekt ziehen   ·   R dreht   ·   Mausrad zoomt");
if(!Rooms && UnderMouse>=0)
{
    const auto& A=Plan.apps[UnderMouse];
    Label(530,663,FString::Printf(TEXT("%s   ·   %.0f × %.0f cm   ·   Zum Verschieben ziehen"),
        solarhome::names[A.kind],2.*A.dy(),2.*A.dx()),17,Mint,562);
}
else Label(530,663,Hint,17,Invalid?Warn:Soft,562);
if(Rooms)
{
    const auto Measure=Moving?FString::Printf(TEXT("Länge   %s m"),*Num(Editor.wall.length*.01,2)):
        FString::Printf(TEXT("%d von %d Wänden im Haus"),int(Plan.walls.size()),solar::maxWalls);
    Label(530,687,Measure,16,Mark,280);
    Label(813,687,ShowMeasures && !Moving?TEXT("Maß anklicken zum Ändern"):TEXT("Türbreite   90 cm"),16,Soft,268);
}
else
{
    Label(530,687,Num(P.DesignLife.scheduledKWh(),0)+TEXT(" kWh/Jahr   ·   Haushalt ohne E-Auto"),16,Mint,365);
    Label(902,687,FString::Printf(TEXT("%d von %d Geräten"),Plan.installed,solar::roomCapacity),16,Soft,187);
}
#include "SolarHouseInspector.inl"
