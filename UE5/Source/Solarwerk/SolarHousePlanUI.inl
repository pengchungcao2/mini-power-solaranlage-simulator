// Shared site editor. All controls are expressed in the same 1440 × 810
// coordinates as ASolarPawn::Config, including the floor-plan projection.
namespace hp=solar::houseui;
const auto& Design=P.Session.houseEdit;
const auto& Editor=Design.tools;
if(Editor.outlet.active)
{
    const auto& ACPicker=Editor.outlet;
    const bool ACPreview=true;
#include "SolarOutletPanel.inl"
}
const auto& Plan=B.design;
const bool Ready=Design.valid(B);
const bool Inside=Design.page>=2;
const bool Rooms=Design.page==2;
const int Storey=Design.floor;
const auto FloorId=Storey?solar::Face::OG:solar::Face::EG;
const bool Preview=Design.page==1 || (Inside && Editor.preview);
auto Button=[&](hp::Button R,const FString& Title,bool On=false,bool Disabled=false)
{
    Pick({R.x,R.y,R.w,R.h},Title,On,Disabled);
};
auto Counter=[&](hp::Button R,const FString& Value,bool Enabled=true)
{
    Round(R.x,R.y,R.w,R.h,12,Enabled?Edge:Sub);
    Round(R.x+1,R.y+1,R.w-2,R.h-2,11,Panel);
    if(Enabled) Hover(HotX<R.center()?R.x:R.center(),R.y,R.w*.5f,R.h,11);
    for(int I:{-1,1})
    {
        const float X=R.center()+I*(R.w*.5f-15);
        Line(X,R.mid(),X-I*4,R.mid()-5,2.f,Enabled?Mint:Edge);
        Line(X,R.mid(),X-I*4,R.mid()+5,2.f,Enabled?Mint:Edge);
    }
    Typeface(R.center(),R.mid()-9.7f,Value,19,Enabled?Snow:Soft,R.w-55,true,1);
};
const TCHAR* Tabs[]={TEXT("Haus"),TEXT("Außen"),TEXT("Räume"),TEXT("Einrichten")};
for(int I=0;I<4;++I)
{
    const auto R=hp::tab(I);
    const bool Active=Design.page==I;
    Round(R.x,R.y,R.w,R.h,12,Active?Teal:Panel);
    if(Active) Round(R.x+14,R.y+R.h-4,R.w-28,3,1,Mint);
    Hover(R.x,R.y,R.w,R.h,12);
    Typeface(R.center(),R.mid()-11,Tabs[I],18.5f,Active?Mint:Snow,R.w-10,true,Active?1:0);
}
Button(hp::undo,TEXT("Rückgängig"),false,Editor.past.empty());
Button(hp::redo,TEXT("Wiederholen"),false,Editor.future.empty());
if(Inside)
{
    Button(hp::view,TEXT("3D-Ansicht"),Preview);
    Button(hp::colourPlan,TEXT("2D-Ansicht"),!Preview && !Editor.technical);
    Button(hp::blueprint,TEXT("Bauplan"),!Preview && Editor.technical);
}
if(Inside && !Preview)
{
    const bool Busy=Editor.number>=0 || Editor.grip!=solar::HouseTools::Grip::None;
    Button(hp::grid,TEXT("Raster"),Editor.showGrid,Busy);
    Button(hp::dimensions,TEXT("Bemaßung"),Editor.dimensions,Busy);
    Button(hp::minus,TEXT("−"),false,Busy || Editor.view.zoom<=1.);
    Button(hp::plus,TEXT("+"),false,Busy || Editor.view.zoom>=5.);
    Round(hp::fit.x,hp::fit.y,hp::fit.w,hp::fit.h,2,Ink);
    Label(hp::fit.center(),hp::fit.mid()-10,Num(100.*Editor.view.zoom,0)+TEXT(" %"),18,Snow,hp::fit.w-4,true);
    Button(hp::overview,TEXT("Einpassen"),false,Busy || Editor.view.zoom<=1.);
}
if(!Design.page)
{
#include "SolarHouseRoofUI.inl"
}
else
{
#include "SolarHousePalette.inl"
    if(Preview)
    {
        const TCHAR* Views[]={TEXT("Vorne"),TEXT("Seitlich"),TEXT("Hinten"),TEXT("Draufsicht")};
        for(int I=0;I<4;++I)
        {
            const double TargetYaw=I==3?0.:I*90.;
            const double TargetTilt=I==3?87.:Inside?58.:24.;
            const bool Current=std::abs(std::remainder(double(P.Look.Yaw)-TargetYaw,360.))<.25 &&
                               std::abs(double(P.Look.Pitch)+TargetTilt)<.25;
            Button(hp::angle(I),Views[I],Current);
        }
        Round(516,666,750,54,11,Ink);
        const TCHAR* Controls[]={TEXT("Links"),TEXT("Rechts"),TEXT("Zurücksetzen"),TEXT("Zoom −"),TEXT("Zoom +")};
        for(int I=0;I<5;++I) Button(hp::camera(I),Controls[I]);
        Round(519,101,Inside?742.f:435.f,43,9,Ink);
        Label(535,113,Inside?TEXT("Objekt anklicken zum Bearbeiten   ·   Rechts ziehen zum Drehen   ·   Mausrad zum Zoomen"):
            TEXT("Rechte Maustaste zum Drehen   ·   Mausrad zum Zoomen"),16,Soft,Inside?710.f:404.f);
    }
    else
    {
#include "SolarHouseFloorUI.inl"
    }
}
#include "SolarHouseShapeUI.inl"
if(Ready) Round(go.x,go.y+3,go.w,go.h+2,16,rgb(0x1e3c5a,.10f));
Round(go.x,go.y,go.w,go.h,14,Ready?Gold:Sub);
if(Ready) Hover(go.x,go.y,go.w,go.h,14);
Typeface(go.x+17,go.mid()-12,Ready?TEXT("Weiter zur Anlagenwahl"):TEXT("Positionen prüfen"),22,Ready?OnAccent:Warn,327,false,1);
if(Ready) Arrow(go.x+go.w-28,go.mid(),8,OnAccent);
