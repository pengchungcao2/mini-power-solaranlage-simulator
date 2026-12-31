// The drawing uses actual wall and appliance envelopes from the household
// model. The same transform is used for picking, dragging and dimensions.
const solar::FloorDrawing PlanMap(Plan,Editor.view);
const float L=PlanMap.left,R=PlanMap.px(Plan.half()),T=PlanMap.top,D=PlanMap.py(solar::apartment::front);
const float Metre=float(100.*PlanMap.scale);
const bool Technical=Editor.technical;
const int Selection=Editor.selected;
auto Faint=Snow,Subdivision=Snow;
Faint.A=.12f;
Subdivision.A=.06f;
const bool Hovering=PlanMap.inside(HotX,HotY) && !Editor.drawing && Editor.grip==solar::HouseTools::Grip::None;
const int UnderMouse=!Hovering?-1:Rooms?Editor.wallAt(B,FloorId,PlanMap.x(HotY),PlanMap.y(HotX)):
    Editor.appAt(B,FloorId,PlanMap.x(HotY),PlanMap.y(HotX));
const bool Moving=Editor.inside && Editor.moved && (Editor.draggingApp() || Editor.draggingWall());
const bool Invalid=Moving && !Editor.valid;
const auto Mark=Invalid?Warn:Mint;
Box(510,106,584,44,Ink);
Box(510,660,584,60,Ink);
Box(1097,106,309,614,Ink);
Round(514,153,46,502,8,Ink);
Round(562,151,514,23,6,Ink);
Typeface(530,115,Storey?TEXT("Obergeschoss"):TEXT("Erdgeschoss"),23,Snow,Technical?158.f:215.f,false,1);
Label(Technical?696.f:746.f,119,Num(Plan.roomWidth*.01,2)+TEXT(" × ")+Num(Plan.roomDepth*.01,2)+TEXT(" m    ·    ")+
    Num(Plan.roomWidth*Plan.roomDepth*.0001,1)+TEXT(" m²"),16,Soft,Technical?244.f:347.f);
const auto* MeasuredWall=Rooms?(Moving?&Editor.wall:Editor.selected>=0?&Plan.walls[Editor.selected]:nullptr):nullptr;
const auto* MeasuredApp=!Rooms?(Moving?&Editor.app:Editor.selected>=0?&Plan.apps[Editor.selected]:nullptr):nullptr;
const solar::FloorMarker Guides(PlanMap,MeasuredWall,MeasuredApp);
const bool ShowMeasures=Editor.dimensions && Guides.shown;
#include "SolarFloorObjects.inl"
#include "SolarFloorCad.inl"
if(Technical) CadScale(954,127,132);
// Rulers stay in the margins when the plan is zoomed. Translucent fills
// keep even a dense grid behind the walls and the furniture.
const float FrameLeft=std::max(L,PlanMap.L),FrameRight=std::min(R,PlanMap.R);
const float FrameTop=std::max(T,PlanMap.T),FrameBottom=std::min(D,PlanMap.D);
// Never dimension a cropped edge as though it were the outer wall.
// The editable offset tags keep the original ruler positions when active.
const bool Overall=Technical && Editor.dimensions && !ShowMeasures && T>=PlanMap.T-.01f && L>=PlanMap.L-.01f;
const bool AcrossPlan=Overall && L>=PlanMap.L-.01f && R<=PlanMap.R+.01f && R-L>=80.f;
const bool DownPlan=Overall && T>=PlanMap.T-.01f && D<=PlanMap.D+.01f && D-T>=40.f;
const int Divisions=Metre>=125.f?10:Metre>=62.f?2:1;
const int LabelEvery=Metre<35.f?2:1;
for(int I=0;I<=Plan.roomWidth*Divisions/100;++I)
{
    const float X=L+I*Metre/Divisions;
    if(X<FrameLeft || X>FrameRight) continue;
    const bool Whole=I%Divisions==0;
    if(I && Editor.showGrid)
    {
        const bool Major=Technical && I%(5*Divisions)==0;
        PlanBox(X-.5f,FrameTop,Major?1.8f:1.f,FrameBottom-FrameTop,
            Major?CadMajor:Technical && Whole?CadGrid:Whole?Faint:Subdivision);
    }
    if(!Whole || AcrossPlan) continue;
    Line(X,FrameTop-5,X,FrameTop-9,1.f,Soft);
    if(!(I/Divisions%LabelEvery) && (!ShowMeasures || std::abs(X-Guides.horizontal.center())>55.f))
        Label(X,FrameTop-30,FString::Printf(TEXT("%d"),I/Divisions),14,Soft,30,true);
}
for(int I=0;I<=Plan.roomDepth*Divisions/100;++I)
{
    const float Y=D-I*Metre/Divisions;
    if(Y<FrameTop || Y>FrameBottom) continue;
    const bool Whole=I%Divisions==0;
    if(I && Editor.showGrid)
    {
        const bool Major=Technical && I%(5*Divisions)==0;
        PlanBox(FrameLeft,Y-.5f,FrameRight-FrameLeft,Major?1.8f:1.f,
            Major?CadMajor:Technical && Whole?CadGrid:Whole?Faint:Subdivision);
    }
    if(!Whole || DownPlan) continue;
    Line(FrameLeft-5,Y,FrameLeft-10,Y,1.f,Soft);
    if(!(I/Divisions%LabelEvery) && (!ShowMeasures || std::abs(Y-Guides.vertical.mid())>22.f))
        Label(FrameLeft-27,Y-8,FString::Printf(TEXT("%d"),I/Divisions),14,Soft,26,true);
}
if(Overall) CadExtents(AcrossPlan,DownPlan,L-513.f,14.f);
if(ShowMeasures)
{
    Line(Guides.u,FrameTop-8,Guides.u,Guides.v,1.f,Mark);
    Line(FrameLeft-5,Guides.v,Guides.u,Guides.v,1.f,Mark);
}
DrawStructure();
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
        PlanLine(U,V,U2,V2,Width,Chalk);
    };
    DrawDoorPaths(Plan,FloorId,SketchDoor,Moving?&Editor.wall:nullptr,Editor.selected);
}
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
        Round(Tag.x+1,Tag.y+1,Tag.w-2,Tag.h-2,4,Chalk);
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
