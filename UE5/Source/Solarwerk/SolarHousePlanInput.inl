// Inside ASolarPawn::Config. Mouse and keyboard mutate the same plan.
// Only a completed edit is added to history, regardless of the drag length.
namespace hp=solar::houseui;
auto& SiteEdit=Session.houseEdit;
auto& Editor=SiteEdit.tools;
auto& Plan=B.design;
const bool Held=PC->IsInputKeyDown(EKeys::LeftMouseButton);
const bool Precise=PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
// Arm only the pressed half of the visible counter. Numeric text fields,
// switches and actions must not fire repeatedly when the pointer is held.
int StepArrow=0,StepJump=1;
auto WatchCounter=[&](auto R,int Id,int Jump)
{
    if(Cursor && R.hit(X,Y)) { StepArrow=X<R.center()?-Id:Id; StepJump=Jump; }
};
if(Editor.number<0 && !Editor.outlet.active && !SiteEdit.dragging && !SiteEdit.shell.active() &&
   Editor.grip==solar::HouseTools::Grip::None)
{
    if(SiteEdit.page==0)
    {
        WatchCounter(homeWidth,101,5); WatchCounter(homeDepth,102,5);
        WatchCounter(homeHeight,103,2); WatchCounter(homeHeading,104,5);
        for(int Axis=0;Axis<2;++Axis)
        {
            if(SiteEdit.roofObject(B) && !hp::roofEntry(Axis).hit(X,Y))
                WatchCounter(hp::roofSize(Axis),105+Axis,5);
            if(SiteEdit.selected>=0 && !SiteEdit.drawing) WatchCounter(hp::roofPlace(Axis),107+Axis,5);
        }
    }
    else if(SiteEdit.page==1 || Editor.preview)
    {
        for(int I=0;I<5;++I) if(I!=2) WatchCounter(hp::camera(I),120+I,1);
    }
    else
    {
        WatchCounter(hp::minus,130,1); WatchCounter(hp::plus,131,1);
        for(int I=0;I<4;++I)
            if(!hp::input(I).hit(X,Y)) WatchCounter(hp::prop(I),140+10*SiteEdit.page+I,I==3?1:5);
    }
}
const int StepCount=ParameterHold.poll(StepArrow,Click,Held,PC->GetInputKeyTimeDown(EKeys::LeftMouseButton),StepJump);
if(Click || !Held || !StepArrow) Editor.heldStepRecorded=false;
auto Tapped=[&](auto R){ return Click && R.hit(X,Y); };
auto Stepped=[&](auto R){ return (Click || StepCount) && R.hit(X,Y); };
auto Change=[&](auto R){ return !Stepped(R)?0:(X<R.center()?-1:1)*std::max(1,StepCount); };
auto SaveState=[&](){ return Editor.capture(B,SiteEdit); };
auto ChangeHouse=[&](auto Mutate,const TCHAR* Error)
{
    auto Before=SaveState();
    if(!Mutate()) { if(Error) Message(Error); return false; }
    Editor.reveal(Plan,SiteEdit.page);
    if(!StepCount || !Editor.heldStepRecorded) Editor.remember(std::move(Before));
    if(StepCount) Editor.heldStepRecorded=true;
    NoticeTime=0.f;
    RefreshHouseModel();
    return true;
};
if(Editor.number>=0)
{
#include "SolarHouseNumber.inl"
    return;
}
if(Editor.outlet.active)
{
    const auto Result=Editor.outlet.input(B,X,Y,Cursor,Click,Held,Precise,Vertical,By,
        Press(EKeys::F) || Press(EKeys::Tab),Press(EKeys::Delete),Accept,Press(EKeys::Escape) || Press(EKeys::BackSpace));
    if(Result==solar::OutletPicker::Result::Apply)
        ChangeHouse([&]()
        {
            if(!B.setOutlet(Editor.outlet.draft)) return false;
            SiteEdit.floor=int(B.outletFloor()==solar::Face::OG);
            Editor.resetSelection();
            Editor.view={};
            return true;
        },TEXT("Bitte einen freien Anschlusspunkt wählen."));
    return;
}
const solar::HouseMap Drawing(B,SiteEdit.face);
#include "SolarHouseShapeInput.inl"
if(SiteEdit.dragging)
{
    if(Cursor) SiteEdit.drag(B,Drawing.pick(X,Y));
    if(!Held)
    {
        if(!SiteEdit.release(B)) Message(TEXT("Bitte eine Fläche von mindestens 10 × 10 cm ziehen."));
        else if(!Editor.roofDrag.empty())
        {
            auto& Saved=Editor.roofDrag[0];
            const auto Was=SiteEdit.rect(Saved.build,SiteEdit.selected),Now=SiteEdit.rect(B,SiteEdit.selected);
            if(Saved.build.zones!=B.zones || Was.at.u!=Now.at.u || Was.at.v!=Now.at.v ||
               Was.halfU!=Now.halfU || Was.halfV!=Now.halfV)
            {
                Editor.remember(std::move(Saved));
                RefreshHouseModel();
            }
        }
        Editor.roofDrag.clear();
    }
    return;
}
if(Editor.grip!=solar::HouseTools::Grip::None)
{
    if(Cursor) Editor.drag(B,X,Y,Precise,Press(EKeys::R));
    if(!Held)
    {
        const bool Attempt=Editor.moved || Editor.grip==solar::HouseTools::Grip::AddApp;
        if(!Cursor) { Editor.cancel(); return; }
        const bool Placed=ChangeHouse([&](){return Editor.drop(B);},!Attempt?nullptr:Editor.draggingWall()?
            TEXT("Die Wand braucht 60 cm Länge und freien Platz."):
            TEXT("Kein Platz. Türen, Treppe und andere Objekte freihalten."));
        if(Attempt) PlacementFeedback(Placed);
    }
    return;
}
if(Tapped(hp::undo) || Tapped(hp::redo))
{
    if(Editor.recall(B,SiteEdit,Tapped(hp::redo)))
    {
        Editor.reveal(Plan,SiteEdit.page);
        NoticeTime=0.f;
        RefreshHouseModel();
    }
    return;
}
if(Accept || Tapped(go))
{
    if(!SiteEdit.valid(B))
    {
        SiteEdit.page=0;
        Editor.resetSelection();
        Message(TEXT("Bitte die markierten Bauteile im Hausplan prüfen."));
        return;
    }
    SiteEdit={};
    B.resetPose();
    const bool Fit=B.placeHousePanels();
    Front=Page::Equipment; Row=5; NoticeTime=0.f;
    Rebuild();
    if(!Fit) Message(TEXT("Für diese Anordnung die Modulzahl verringern."));
    return;
}
const int TabStep=int(Press(EKeys::PageDown))-int(Press(EKeys::PageUp));
for(int I=0;I<4;++I) if(Tapped(hp::tab(I)) || (TabStep && I==(SiteEdit.page+TabStep+4)%4))
{
    if(SiteEdit.page==I) return;
    if(I>=2 && !Plan.custom)
    {
        auto Before=SaveState();
        if(!Plan.init(B)) { Message(TEXT("Für diese Etage ist kein Grundriss verfügbar.")); return; }
        Editor.remember(std::move(Before));
        SiteEdit.floor=int(solar::livingFloor(B)==solar::Face::OG);
    }
    SiteEdit.page=I;
    SiteEdit.drawing=false;
    Editor.resetSelection();
    Editor.zoom=1.; Editor.yaw=0.; StudioTilt=0.;
    NoticeTime=0.f;
    RefreshHouseModel();
    return;
}
if(SiteEdit.page>=2 && (Tapped(hp::view) || Tapped(hp::colourPlan) || Tapped(hp::blueprint)))
{
    // Both drawings use the same floor, edit history and cursor transform.
    // Leaving the cutaway via its active button returns to the last drawing.
    Editor.preview=Tapped(hp::view) && !Editor.preview;
    if(!Tapped(hp::view)) Editor.technical=Tapped(hp::blueprint);
    Editor.hit={};
    Editor.drawing=false;
    RefreshHouseModel();
    return;
}
if(SiteEdit.page==1 || Editor.preview)
{
    for(int I=0;I<4;++I) if(Tapped(hp::angle(I)))
    {
        Editor.yaw=(I==3?0.:I*90.)-(Editor.preview?0.:27.);
        StudioTilt=I==3?(Editor.preview?29.:63.):0.;
        Editor.zoom=1.;
        return;
    }
    for(int I=0;I<5;++I) if(Stepped(hp::camera(I)))
    {
        if(I==2) { Editor.yaw=0.; Editor.zoom=1.; StudioTilt=0.; }
        else if(I<2) Editor.yaw=std::remainder(Editor.yaw+(I?20.:-20.),360.);
        else Editor.zoom=std::clamp(Editor.zoom+(I==3?-.1:.1),.75,1.4);
        return;
    }
}
if(SiteEdit.page==1)
{
    int* Surfaces[]={&Plan.material,&Plan.facade,&Plan.roof,&Plan.frame};
    for(int R=0;R<4;++R) for(int I=0;I<6;++I) if(Tapped(hp::sample(I,R)))
    {
        if(*Surfaces[R]!=I) ChangeHouse([&](){*Surfaces[R]=I; return true;},nullptr);
        return;
    }
    if(Tapped(hp::outsideReset) && (Plan.material || Plan.facade || Plan.roof || Plan.frame))
        ChangeHouse([&](){ Plan.material=Plan.facade=Plan.roof=Plan.frame=0; return true; },nullptr);
    return;
}
if(SiteEdit.page>=2)
{
#include "SolarHouseInteriorInput.inl"
    return;
}
if(Tapped(homeChimney) || Tapped(homeWindow) || Press(EKeys::One) || Press(EKeys::Two))
{
    if(!SiteEdit.roofFace()) { Message(TEXT("Bitte eine Dachfläche wählen.")); return; }
    const auto Type=Tapped(homeWindow) || Press(EKeys::Two)?solar::Item::Skylight:solar::Item::Chimney;
    ChangeHouse([&](){return SiteEdit.add(B,Type);},TEXT("Auf dieser Dachseite ist kein Platz mehr."));
    return;
}
if(Tapped(homeZone) || Press(EKeys::Three))
{
    if(B.zones>=solar::maxZones) { Message(TEXT("Alle zwölf Sperrflächen sind vergeben.")); return; }
    SiteEdit.drawing=!SiteEdit.drawing;
    SiteEdit.selected=-1;
    return;
}
if(Tapped(homeRemove) || Press(EKeys::Delete)) { ChangeHouse([&](){return SiteEdit.remove(B);},nullptr); return; }
if(Tapped(homePick) || Press(EKeys::Tab)) { SiteEdit.drawing=false; SiteEdit.cycle(B); return; }
if(Tapped(homeFace) || Press(EKeys::V))
{
    SiteEdit.nextFace(B,Tapped(homeFace) && X<homeFace.center()?-1:1);
    return;
}
if(SiteEdit.roofObject(B)) for(int Axis=0;Axis<2;++Axis) if(Stepped(hp::roofSize(Axis)))
{
    const auto& Object=B.decor[SiteEdit.selected];
    const int Cm=Axis?Object.roofLength():Object.roofWidth();
    if(Tapped(hp::roofEntry(Axis)))
    {
        Editor.number=Axis;
        Editor.digits=std::to_string(Cm/100)+","+(Cm%100<10?"0":"")+std::to_string(Cm%100);
        Editor.replaceDigits=true;
        Editor.numberError=false;
        NoticeTime=0.f;
        return;
    }
    const int Next=std::clamp(Cm+Change(hp::roofSize(Axis))*(Precise?1:10),
        solar::Decor::minRoofSide,solar::Decor::maxRoofSide);
    if(Next==Cm) Message(TEXT("Maßgrenze erreicht (0,30 bis 5,00 m)."));
    else ChangeHouse([&](){return SiteEdit.resizeObject(B,Axis,Next);},
        TEXT("Nicht genug Platz. Dachobjekt zuerst verschieben."));
    return;
}
// The two counters below the drawing move the selection by 10 cm, or by
// 1 cm with Shift, like the arrow keys.
if(SiteEdit.selected>=0 && !SiteEdit.drawing)
    for(int Axis=0;Axis<2;++Axis)
        if(const int Step=Change(hp::roofPlace(Axis)))
        {
            auto At=SiteEdit.rect(B,SiteEdit.selected).at;
            if(At.face!=SiteEdit.face) break;
            const double Delta=Precise?1.:10.;
            if(Axis) At.u-=Step*Delta*Drawing.cosine;
            else At.v+=Step*Delta;
            ChangeHouse([&](){SiteEdit.place(B,At); return true;},nullptr);
            return;
        }
// A handle of the selection changes its size. It may lie on the edge of the
// drawing, so test it before the surface itself.
if(Click && SiteEdit.selected>=0 && !SiteEdit.drawing)
    if(const int Handle=solar::roofHandle(SiteEdit,B,Drawing,X,Y);Handle>=0 && SiteEdit.grab(B,Handle))
    {
        Editor.roofDrag.clear();
        Editor.roofDrag.push_back(SaveState());
        return;
    }
if(Click && Drawing.inside(X,Y))
{
    SiteEdit.start(B,Drawing.pick(X,Y));
    if(SiteEdit.dragging) { Editor.roofDrag.clear(); Editor.roofDrag.push_back(SaveState()); }
    return;
}
if((Vertical || By) && SiteEdit.selected>=0)
{
    auto At=SiteEdit.rect(B,SiteEdit.selected).at;
    const double Delta=Precise?1.:10.;
    At.u-=Vertical*Delta*Drawing.cosine;
    At.v+=By*Delta;
    ChangeHouse([&](){SiteEdit.place(B,At); return true;},nullptr);
    return;
}
const int WidthBy=Change(homeWidth),DepthBy=Change(homeDepth),RiseBy=Change(homeHeight),TurnBy=Change(homeHeading);
if(WidthBy || DepthBy || RiseBy || TurnBy)
{
    auto Trial=B;
    Trial.widthStep=std::clamp(B.widthStep+WidthBy*(Precise && Click?5:1),B.minWidthStep(),B.widthLimit());
    Trial.depthStep=std::clamp(B.depthStep+DepthBy*(Precise && Click?5:1),B.minDepthStep(),B.depthLimit());
    Trial.heightStep=std::clamp(B.heightStep+RiseBy,-2,8);
    Trial.headingDeg=Cycle(B.headingDeg,TurnBy*(Precise?1:5),360);
    if(!Trial.dimensionsOK() || (Trial.widthStep==B.widthStep && Trial.depthStep==B.depthStep &&
        Trial.heightStep==B.heightStep && Trial.headingDeg==B.headingDeg))
        Message(TEXT("Grenze für diesen Haustyp erreicht."));
    else if(!Trial.zonesOK()) Message(TEXT("Sperrfläche reicht über den Rand."));
    else if(!Trial.refitLinkedRooms(B))
        Message(solar::HouseDesign::allowed(Plan.shellWidth(Trial),Plan.shellDepth(Trial))?
            TEXT("Zu eng für Wände oder Möbel."):TEXT("Innenmaße außerhalb des Bereichs."));
    else if(!SiteEdit.valid(Trial))
        Message(TEXT("Ein Bauteil oder eine Sperrfläche liegt außerhalb."));
    else ChangeHouse([&](){B=std::move(Trial); return true;},nullptr);
}
