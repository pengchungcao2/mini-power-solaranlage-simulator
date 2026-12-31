#include "../Source/Solarwerk/SolarModel.h"
#include "../Source/Solarwerk/SolarStepHold.h"
#include "../Source/Solarwerk/SolarExterior.h"
#include "../Source/Solarwerk/SolarInteriorFinish.h"
#include "../Source/Solarwerk/SolarFloorPlacement.h"
#include <cassert>
#include <cstdio>
#include <cwchar>
#include <string>

// Use the runtime input and drawing code. Only Canvas, Unreal strings and
// the outer menu are stand-ins in this small headless regression test.
#define TEXT(S) L##S
using TCHAR=wchar_t;
using FKey=int;
struct FString
{
    std::wstring s;
    FString()=default;
    FString(const TCHAR* input):s(input) {}
    template<class... T> static FString Printf(const TCHAR* format,T... args)
    {
        TCHAR buf[200];
        const int n=std::swprintf(buf,200,format,args...);
        assert(n>0 && n<200);
        return buf;
    }
    const TCHAR* operator*() const { return s.c_str(); }
    FString operator+(const FString& other) const {return (s+other.s).c_str();}
};
struct FMath
{
    static float Min(float a,float b){return std::min(a,b);}
    static double Min(double a,double b){return std::min(a,b);}
    static float Max(float a,float b){return std::max(a,b);}
    static double Max(double a,double b){return std::max(a,b);}
};
namespace EKeys
{
enum Key { None,LeftMouseButton,Enter,Tab,LeftShift,RightShift,F,R,V,Delete,BackSpace,Escape,Hyphen,Subtract,
           Comma,Decimal,Period,Zero,One,Two,Three,Four,Five,Six,Seven,Eight,Nine,NumPadZero,NumPadOne,
           NumPadTwo,NumPadThree,NumPadFour,NumPadFive,NumPadSix,NumPadSeven,NumPadEight,NumPadNine,PageUp,PageDown };
}
namespace solarfront
{
using Rect=solar::houseui::Button;
constexpr Rect go{76,640,388,55},homeWidth{76,209,190,40},homeDepth{274,209,190,40};
constexpr Rect homeHeight{76,277,190,40},homeHeading{274,277,190,40},homeFace{76,344,388,40};
constexpr Rect homeChimney{76,397,190,42},homeWindow{274,397,190,42},homeZone{76,449,388,42};
constexpr Rect homePick{76,501,190,42},homeRemove{274,501,190,42};
}
namespace solarhome
{
struct Names
{
    int count;
    const TCHAR* operator[](int i) const {assert(i>=0 && i<count);return L"Einrichtung";}
} names{solar::roomKinds},categories{solar::roomPages};
}
namespace solarui
{
constexpr int Sub=1,Ink=2,Mint=3,Soft=6,Edge=7,Panel=8,Teal=9,Warn=10,OnAccent=11,OnFill=13;
struct FLinearColor
{
    float R,G,B,A;
    int role=0;
    constexpr operator int() const { return role; }
};
constexpr FLinearColor Gold{0.f,.66f,.92f,1.f,4},Snow{.08f,.14f,.18f,1.f,5};
constexpr FLinearColor Chalk{1.f,1.f,1.f,1.f,12};
int rgb(int color,float=1.f) {return color;}
FString Num(double n,int digits){return FString::Printf(L"%.*f",digits,n);}
constexpr const TCHAR* Sites[]={L"Zaun",L"Balkon",L"Fassade",L"Garten",L"Flachdach",L"Ziegeldach"};
constexpr const TCHAR* Surfaces[]={L"Grund",L"Balkon",L"Wand",L"Dach",L"Rückseite"};
constexpr const TCHAR* Objects[]={L"1",L"2",L"3",L"Schornstein",L"Dachfenster"};
}
struct Pointer
{
    int key=0;
    bool down=false;
    float time=0.f;
    bool shift=false;
    bool IsInputKeyDown(FKey k) const {return k==key || (k==EKeys::LeftMouseButton && down) || (k==EKeys::LeftShift && shift);}
    float GetInputKeyTimeDown(FKey) const {return time;}
};
struct Pawn
{
    solar::StepHold ParameterHold;
    solar::Game Session;
    solar::Life DesignLife;
    enum class Page { Location, Equipment };
    Page Front=Page::Location;
    int Row=0;
    double StudioTilt=0.;
    struct { double Yaw=0.,Pitch=0.; } Look;
    float NoticeTime=0.f;
    void RefreshHouseModel(){if(Session.houseEdit.page>=2) assert(DesignLife.previewHouse(Session.cfg));}
    void Rebuild(){}
    int placements=0,refusals=0;
    void PlacementFeedback(bool placed){++(placed?placements:refusals);}
    void Message(const TCHAR*){NoticeTime=1.f;}
    static int Cycle(int x,int step,int n){return (x+step+n)%n;}
    void config(Pointer* PC,float X,float Y,int Vertical=0,int By=0)
    {
        using namespace solarfront;
        auto& B=Session.cfg;
        auto Press=[&](int k){return k==PC->key;};
        const bool Cursor=true,Click=Press(EKeys::LeftMouseButton),Accept=Press(EKeys::Enter);
#include "../Source/Solarwerk/SolarHousePlanInput.inl"
    }
};
struct Hud
{
    using Rect=solarfront::Rect;
    float HotX=0.f,HotY=0.f;
    int activeView=-1;
    std::vector<Rect> labels,controls;
    std::vector<std::wstring> captions;
    bool shows(const TCHAR* phrase) const
    {
        return std::any_of(captions.begin(),captions.end(),[&](const auto& text)
            { return text.find(phrase)!=std::wstring::npos; });
    }
    static void bounds(Rect r)
    {
        assert(r.x>=0 && r.y>=0 && r.w>0 && r.h>0 && r.x+r.w<=1440 && r.y+r.h<=810);
    }
    static void add(std::vector<Rect>& list,Rect r)
    {
        bounds(r);
        for(const auto& q:list)
            if(r.x<q.x+q.w && q.x<r.x+r.w && r.y<q.y+q.h && q.y<r.y+r.h)
            {
                std::fprintf(stderr,"Overlap %.1f,%.1f vs %.1f,%.1f\n",r.x,r.y,q.x,q.y);
                assert(false);
            }
        list.push_back(r);
    }
    void Box(float x,float y,float w,float h,int) {bounds({x,y,w,h});}
    void Round(float x,float y,float w,float h,float,int) {bounds({x,y,w,h});}
    void Hover(float x,float y,float w,float h,float=0) {add(controls,{x,y,w,h});}
    void Label(float x,float y,const FString& text,float h,int,float w,bool center=false)
    {
        assert(!text.s.empty());
        captions.push_back(text.s);
        add(labels,{x-(center?w*.5f:0.f),y,w,h});
    }
    void Typeface(float x,float y,const FString& s,float h,int tint,float w,bool center,int=0)
        {Label(x,y,s,h,tint,w,center);}
    void Input(Rect r,int,const TCHAR* title,const FString& value)
    {
        Label(r.x+1,r.y-24,title,16,0,r.w-3);
        Label(r.center(),r.mid()-10,value,19,0,r.w-53,true);
        add(controls,r);
    }
    void Pick(Rect r,const FString& value,bool active,bool disabled)
    {
        if(active && r.w==solar::houseui::angle(0).w) for(int i=0;i<4;++i)
            if(solar::houseui::angle(i).hit(r.center(),r.mid()))
            {
                assert(activeView<0);
                activeView=i;
            }
        Label(r.center(),r.mid()-10,value,19,0,r.w-14,true);
        if(!disabled) add(controls,r);
    }
    void Arrow(float,float,float,int){}
    void Line(float x,float y,float u,float v,float pen,int)
    {
        assert(pen>0.f && x>=0 && y>=0 && u>=0 && v>=0 && x<=1440 && u<=1440 && y<=810 && v<=810);
    }
    void FloorView(const solar::Build&,const solar::Life*,solar::Face,bool,float,float,float,float);
    void menu(const Pawn& P)
    {
        using namespace solarfront;
        using namespace solarui;
        const auto& B=P.Session.cfg;
        labels.clear(); controls.clear(); captions.clear(); activeView=-1;
#include "../Source/Solarwerk/SolarHousePlanUI.inl"
    }
};
using ASolarHUD=Hud;
#include "../Source/Solarwerk/SolarFloorView.inl"
namespace housefixture
{
namespace hp=solar::houseui;
Pawn p;
Hud ui;
auto& g=p.Session;
auto& editorBuild=g.cfg;
auto& e=g.houseEdit;
auto& d=editorBuild.design;
void input(float x,float y,int key,bool held=false)
{
    Pointer pc{key,held};
    ui.HotX=x; ui.HotY=y;
    p.config(&pc,x,y);
    p.Look.Yaw=(e.tools.preview?0.:27.)+e.tools.yaw;
    p.Look.Pitch=-(e.tools.preview?58.:24.)-p.StudioTilt;
    if(e.active) ui.menu(p);
}
void hit(hp::Button r,int side=0)
{
    const float x=r.center()+side*72;
    input(x,r.mid(),EKeys::LeftMouseButton);
    input(x,r.mid(),EKeys::None);
}
void type(std::initializer_list<int> keys)
{
    for(int key:keys) input(0,0,key);
    assert(e.active && p.Front==Pawn::Page::Location);
}
void drag(float x,float y,float u,float v)
{
    input(x,y,EKeys::LeftMouseButton);
    input(u,v,EKeys::None,true);
    input(u,v,EKeys::None);
}
void begin(int style)
{
    g.reset();
    p.Front=Pawn::Page::Location;
    editorBuild.dwelling(style); editorBuild.count=2; editorBuild.panel=0; editorBuild.unit=1;
    e.begin(editorBuild);
    ui.menu(p);
}
void connection()
{
    using solar::Face;
    begin(0);
    editorBuild.unit=2; // The cross-storey test needs an available 15 m lead.
    editorBuild.fitMeter();
    const auto legacy=editorBuild.homeOutlet();
    hit(hp::tab(2)); hit(hp::outletHouse);
    auto& picker=e.tools.outlet;
    assert(picker.active && picker.floor==Face::EG && !picker.changed(editorBuild));
    const solar::FloorDrawing map(d);
    auto move=[&](double x,double y)
    {
        drag(map.px(100.),map.py(200.),map.px(y),map.py(x));
    };
    move(90.,0.); hit(hp::outletApply);
    assert(picker.active && !picker.valid(editorBuild) && d.acFloor==Face::Auto);
    move(460.,-315.);
    assert(picker.valid(editorBuild) && picker.draft.u==460. && picker.draft.v==-315.);
    assert(d.acFloor==Face::Auto && (legacy-editorBuild.homeOutlet()).size()==0.);
    hit(hp::outletCancel);
    assert(d.acFloor==Face::Auto && !picker.active);
    hit(hp::outletHouse); move(460.,-315.); hit(hp::outletFloor(1));
    assert(picker.floor==Face::OG && d.acFloor==Face::Auto);
    type({EKeys::Enter});
    assert(!picker.active && d.acFloor==Face::OG && e.floor==1 && e.valid(editorBuild));
    const auto floor=editorBuild.surface({Face::OG,editorBuild.house().front+460.,-315.});
    assert((editorBuild.homeOutlet()-floor-solar::V{0.,0.,3.}).size()<1.e-7);
    hit(hp::undo); assert(d.acFloor==Face::Auto && !e.floor);
    hit(hp::redo); assert(d.acFloor==Face::OG && e.floor==1);
    input(map.px(-315.),map.py(460.),EKeys::LeftMouseButton);
    assert(picker.active);
    move(d.rear()-2.,-215.); hit(hp::outletApply);
    assert(picker.active && !picker.valid(editorBuild) && editorBuild.acLead(picker.draft).shortenCm()>0);
    hit(hp::outletCancel);
    // Keep the rear wall within the 15 m route even after the second
    // resize. The original, deeper floor above must remain unreachable.
    assert(d.resize(editorBuild,1200,600));
    hit(hp::outletHouse);
    const solar::FloorDrawing compact(d);
    drag(compact.px(-315.),compact.py(460.),compact.px(-220.),compact.py(d.rear()-2.));
    assert(picker.valid(editorBuild) && editorBuild.acLead(picker.draft).state==solar::aclead::State::Purchase);
    hit(hp::outletApply);
    assert(d.acX==d.rear() && d.wallOutlet(d.acX,d.acY));
    assert(editorBuild.homeOutlet().z==floor.z+80.);
    assert(!editorBuild.setOutlet({Face::Ground,100.,0.}) && !editorBuild.setOutlet({Face::EG,d.rear()+1.,0.}));
    assert(!editorBuild.setOutlet({Face::OG,90.,d.half()-70.}));
    assert(d.resize(editorBuild,1200,650) && d.acX==d.rear());
    // Keep the head at the same legal spot for both quotes so that the
    // DC cuts, rolls and connector charges cannot mask an AC price error.
    const solar::Anchor head{Face::Ground,editorBuild.house().front-90.,-239.};
    editorBuild.mount=head;
    const auto source=editorBuild.acOrigin(),delta=source-editorBuild.homeOutlet();
    const int half=std::max(2,int(std::ceil((std::abs(delta.x)+std::abs(delta.y)+std::abs(delta.z))/50.)));
    assert(half==editorBuild.acHalfMetres(editorBuild.outletAnchor()));
    hit(solarfront::go);
    assert(!e.active && d.acFloor==Face::OG);
    editorBuild.mount=head; // the equipment screen resets the layout
    const auto quote=solar::quote(editorBuild,10000000);
    assert(quote.valid());
    int rows=0;
    const auto lead=editorBuild.acLead(editorBuild.outletAnchor());
    assert(lead.cm>300. && lead.cm<=1500. && lead.number()==15 && lead.cents==solar::aclead::item10108);
    for(int i=0;i<quote.size;++i) if(quote.rows[i].kind==solar::Supply::AC)
    {
        ++rows;
        assert(!quote.rows[i].byLength() && quote.rows[i].amount==1 && quote.rows[i].number==lead.number());
        assert(lead.allowed() && quote.rows[i].cents==lead.cents);
    }
    assert(rows==1);
    g.budgetCents=1000000;
    g.plan(true);
    editorBuild.mount=head;
    assert(d.acFloor==Face::OG && g.reviewOrder() && g.receipt.total==quote.total);
    // Re-picking at the same price still requires a new order review.
    const auto reviewed=editorBuild.outletAnchor();
    auto shift=reviewed;
    shift.v+=1.;
    if(editorBuild.acHalfMetres(shift)!=half) shift.v-=2.;
    assert(editorBuild.acHalfMetres(shift)==half && editorBuild.setOutlet(shift));
    assert(!g.approveOrder() && !g.paid);
    assert(g.reviseOrder());
    g.snapshot();
    // The front wall is now within the included 3 m lead.
    assert(editorBuild.setOutlet({Face::EG,45.,-215.}));
    assert(editorBuild.layoutOK() && editorBuild.acLead(editorBuild.outletAnchor()).state==solar::aclead::State::Supplied);
    g.undo(); assert(d.acFloor==Face::OG && d.acY==shift.v);
    g.undo(); assert(d.acFloor==Face::EG && d.acY==-215.);
    assert(g.reviewOrder() && g.approveOrder());
    assert(g.receipt.measured==quote.measured && g.receipt.total==quote.total-solar::aclead::item10108);
    assert(g.balanceCents==g.budgetCents-g.receipt.total && !g.approveOrder());
    // Same picker can run with the classic plan in the cable editor.
    begin(4);
    picker.begin(editorBuild);
    assert(!d.custom && picker.active && picker.floor==Face::OG && !editorBuild.has(Face::EG));
    auto key=[&](int dy,int dx,bool cycle,bool reset,bool apply){return picker.input(editorBuild,0,0,false,false,false,false,dy,dx,cycle,reset,apply,false);};
    key(0,0,true,false,false); assert(picker.floor==Face::OG);
    key(-1,1,false,false,false);
    assert(key(0,0,false,false,true)==solar::OutletPicker::Result::Apply);
    assert(editorBuild.setOutlet(picker.draft) && d.acFloor==Face::OG && d.acX==55. && d.valid(editorBuild));
    assert(!editorBuild.setOutlet({Face::EG,55.,100.}));
    picker.begin(editorBuild); key(0,0,false,true,false);
    assert(key(0,0,false,false,true)==solar::OutletPicker::Result::Apply);
    assert(editorBuild.setOutlet(picker.draft) && !d.changed());
    std::puts("AC: placement, storeys, undo, validity, order review and one complete AC lead OK");
}
void zendureConnection()
{
    using solar::Face;
    begin(0);
    editorBuild.unit=3;
    editorBuild.fitMeter();
    editorBuild.mount={Face::Ground,editorBuild.house().front-90.,-239.};
    auto& picker=e.tools.outlet;
    picker.begin(editorBuild);
    const auto source=editorBuild.acOrigin();
    solar::Anchor point{Face::EG,600.,source.y};
    const double drop=std::abs(source.z-editorBuild.homeOutlet(point).z);
    point.u=source.x-editorBuild.house().front+800.-drop;
    picker.draft=point;
    ui.menu(p);
    const auto available=editorBuild.acLead(point);
    assert(std::abs(available.cm-800.)<1.e-7 && picker.valid(editorBuild));
    assert(available.state==solar::aclead::State::Unavailable && !available.cents && !available.number());
    assert(ui.shows(L"Keine fertige Leitung") && ui.shows(L"kein Aufpreis"));
    hit(hp::outletApply);
    assert(!picker.active && d.acFloor==Face::EG && d.acX==point.u && d.acY==point.v);
    picker.begin(editorBuild);
    picker.draft.v+=800.;
    assert(d.outletOK(editorBuild,Face::EG,picker.draft.u,picker.draft.v));
    ui.menu(p);
    const auto over=editorBuild.acLead(picker.draft);
    assert(std::abs(over.cm-1600.)<1.e-7 && !picker.valid(editorBuild));
    assert(over.state==solar::aclead::State::TooLong && ui.shows(L"zu lang") && !ui.shows(L"kein Aufpreis"));
    hit(hp::outletApply);
    assert(picker.active && d.acX==point.u && d.acY==point.v);
    hit(hp::outletCancel);
}
void roofAndColour()
{
    using namespace solarfront;
    begin(0);
    hit(homeWidth,1); hit(homeDepth,1); hit(homeHeight,1); hit(homeHeading,1);
    assert(editorBuild.widthStep==1 && editorBuild.depthStep==1 && editorBuild.heightStep==1 && editorBuild.headingDeg==5);
    input(0,0,EKeys::One); input(0,0,EKeys::Two); input(0,0,EKeys::Three);
    drag(885,392,1020,456);
    assert(e.valid(editorBuild) && editorBuild.items==2 && editorBuild.zones==1);
    hit(hp::undo); assert(!editorBuild.zones);
    hit(hp::redo); assert(editorBuild.zones==1);
    hit(homeRemove); assert(!editorBuild.zones); hit(hp::undo);
    hit(hp::tab(1));
    for(int row=0;row<4;++row) for(int i=0;i<6;++i) hit(hp::sample(i,row));
    assert(d.material==5 && d.facade==5 && d.roof==5 && d.frame==5 && !d.custom);
    hit(hp::camera(1)); hit(hp::camera(4)); assert(e.tools.yaw>0. && e.tools.zoom>1.);
    hit(hp::camera(2)); assert(e.tools.yaw==0. && e.tools.zoom==1.);
    hit(hp::outsideReset); assert(!d.changed()); hit(hp::undo); assert(d.changed());
    assert(e.tools.past.size()<=24);
}
void roofDimensions()
{
    using namespace EKeys;
    for(int style:{0,1,2}) for(auto kind:{solar::Item::Chimney,solar::Item::Skylight})
    {
        begin(style);
        for(auto face:{solar::Face::Roof,solar::Face::Rear})
        {
            if(!editorBuild.has(face)) continue;
            e.face=face;
            kind==solar::Item::Skylight?hit(solarfront::homeWindow):hit(solarfront::homeChimney);
            assert(e.roofObject(editorBuild));
            const int i=e.selected;
            const auto prior=editorBuild.decor[i];
            const auto height=prior.height();
            const auto loc=prior.at;
            hit(hp::roofSize(0),1);
            assert(editorBuild.decor[i].roofWidth()==prior.roofWidth()+10 && editorBuild.decor[i].roofLength()==prior.roofLength());
            hit(hp::roofEntry(1)); type({One,Comma,Seven,Three,Enter});
            hit(hp::roofEntry(0)); type({Zero,Period,Eight,Five}); hit(solarfront::homePick);
            const auto& object=editorBuild.decor[i];
            assert(object.roofLength()==173 && object.roofWidth()==85 && object.height()==height);
            assert(object.at.face==loc.face && object.at.u==loc.u && object.at.v==loc.v);
            const auto r=e.rect(editorBuild,i);
            const double cosPitch=std::cos(editorBuild.inclination(face)*solar::rad);
            const double dx=86.5*(kind==solar::Item::Skylight?cosPitch:1.);
            assert(std::abs(r.halfU-dx)<.00001 && r.halfV==42.5);
            assert(editorBuild.hitsRoofObject(loc.u+dx-.1,loc.v+42.4,0.,0.));
            assert(!editorBuild.hitsRoofObject(loc.u+dx+.1,loc.v,0.,0.) && !editorBuild.hitsRoofObject(loc.u,loc.v+42.6,0.,0.));
            auto image=editorBuild.spec().shadows.objects[i];
            assert(std::abs(image.dx-dx)<.00001 && image.dy==42.5);
            assert(image.opacity(image.x+dx-.1,image.y+42.4,image.z-200.,0.,0.,1.)>0.);
            assert(!image.opacity(image.x+dx+.1,image.y,image.z-200.,0.,0.,1.));
            assert(!image.opacity(image.x,image.y+42.6,image.z-200.,0.,0.,1.));
            hit(hp::undo); assert(editorBuild.decor[i].roofLength()==173 && editorBuild.decor[i].roofWidth()==prior.roofWidth()+10);
            hit(hp::redo); assert(editorBuild.decor[i].roofLength()==173 && editorBuild.decor[i].roofWidth()==85);
            const auto undoCount=e.tools.past.size();
            hit(hp::roofEntry(1)); type({Five,Comma,Zero,One,Enter});
            assert(e.tools.numberError && editorBuild.decor[i].roofLength()==173);
            type({Escape});
            hit(hp::roofEntry(0)); type({Zero,Comma,Two,Nine,Enter});
            assert(e.tools.numberError && editorBuild.decor[i].roofWidth()==85);
            hit(solarfront::homeRemove);
            assert(editorBuild.items==i+1 && e.tools.past.size()==undoCount);
            e.place(editorBuild,{face,loc.u,10000.});
            hit(hp::roofSize(0),1);
            assert(p.NoticeTime>0.f && editorBuild.decor[i].roofWidth()==85 && e.tools.past.size()==undoCount);
            hit(hp::roofSize(1),-1);
            assert(editorBuild.decor[i].roofLength()==163 && editorBuild.decor[i].roofWidth()==85);
        }
    }
    std::puts("Roof dimensions OK: independent controls, cm, projections, shade, margins and undo");
}
// Handles and position counters, through the same pointer code as the game.
void roofHandles()
{
    using namespace solarfront;
    for(auto kind:{solar::Item::Chimney,solar::Item::Skylight})
    {
        begin(0);
        kind==solar::Item::Skylight?hit(homeWindow):hit(homeChimney);
        assert(e.roofObject(editorBuild));
        const int i=e.selected;
        const solar::HouseMap map(editorBuild,e.face);
        const auto first=editorBuild.decor[i];
        auto r=e.rect(editorBuild,i);
        const auto steps=e.tools.past.size();
        // Right edge, 61 cm outwards: the width grows by 60, the length stays.
        auto grip=solar::HouseEditor::handleAt(r,3);
        drag(map.x(grip.v),map.y(grip.u),map.x(grip.v+61.),map.y(grip.u));
        assert(e.selected==i && e.handle<0 && !e.dragging);
        assert(editorBuild.decor[i].roofWidth()==(first.roofWidth()+61)/5*5 && editorBuild.decor[i].roofLength()==first.roofLength());
        assert(e.tools.past.size()==steps+1 && e.valid(editorBuild));
        auto now=e.rect(editorBuild,i);
        assert(std::abs((now.at.v-now.halfV)-(r.at.v-r.halfV))<.001);
        hit(hp::undo); assert(editorBuild.decor[i].roofWidth()==first.roofWidth() && editorBuild.decor[i].at.v==first.at.v);
        hit(hp::redo); assert(editorBuild.decor[i].roofWidth()==(first.roofWidth()+61)/5*5);
        // A click on the body still moves, and a click that does not move
        // adds no undo step.
        r=e.rect(editorBuild,i);
        const auto before=e.tools.past.size();
        drag(map.x(r.at.v),map.y(r.at.u),map.x(r.at.v),map.y(r.at.u));
        assert(e.tools.past.size()==before && e.selected==i);
        // The two counters move by 10 cm: to the right and down the slope.
        hit(hp::roofPlace(0),1);
        assert(std::abs(e.rect(editorBuild,i).at.v-r.at.v-10.)<.001);
        hit(hp::roofPlace(1),1);
        assert(std::abs(e.rect(editorBuild,i).at.u-(r.at.u-10.*map.cosine))<.001);
        hit(hp::roofPlace(0),-1); hit(hp::roofPlace(1),-1);
        assert(std::abs(e.rect(editorBuild,i).at.v-r.at.v)<.001 && std::abs(e.rect(editorBuild,i).at.u-r.at.u)<.001);
        assert(ui.shows(L"Von links") && ui.shows(L"Von oben"));
    }
    // Reserved patch: drawn, then widened by its left edge.
    begin(0);
    input(0,0,EKeys::Three);
    drag(885,392,1020,456);
    assert(editorBuild.zones==1 && e.selected==solar::capacity);
    const solar::HouseMap map(editorBuild,e.face);
    const auto patch=editorBuild.zone[0];
    const auto grip=solar::HouseEditor::handleAt(patch,7);
    drag(map.x(grip.v),map.y(grip.u),map.x(grip.v-42.),map.y(grip.u));
    const auto wide=editorBuild.zone[0];
    assert(editorBuild.zonesOK() && wide.halfV>patch.halfV+15. && wide.halfU==patch.halfU);
    assert(std::abs((wide.at.v+wide.halfV)-(patch.at.v+patch.halfV))<.001);
    assert(std::abs(2.*wide.halfV/5.-std::round(2.*wide.halfV/5.))<.0001);
    hit(hp::undo); assert(editorBuild.zone[0].halfV==patch.halfV);
    std::puts("Roof handles OK: edge drag in 5 cm steps, fixed opposite edge, undo, body drag and position counters");
}
void rooms()
{
    hit(hp::tab(2)); assert(d.custom && d.valid(editorBuild) && !e.floor);
    assert(editorBuild.roomsFollowHouse());
    hit(hp::undo); assert(!d.custom && e.page==1); hit(hp::redo);
    // The following fixed-coordinate wall edits use the measured template.
    hit(hp::standardSize); assert(editorBuild.independentRooms && !editorBuild.roomsFollowHouse());
    for(int i:{1,2,0}) hit(hp::preset(i));
    hit(hp::storey(1)); assert(e.floor==1);
    hit(hp::sample(3,4)); hit(hp::sample(4,5));
    assert(!d.floorStyle[0] && d.floorStyle[1]==3 && d.wallStyle[1]==4);
    hit(hp::view); assert(e.tools.preview); hit(hp::view); assert(!e.tools.preview);
    hit(hp::storey(0));
    const solar::FloorDrawing map(d);
    assert(map.left==562.f && map.top==176.f && map.px(570.)==1075.f && map.py(45.)==644.f);
    const auto prior=d;
    hit(hp::draw);
    drag(map.px(80.),map.py(450.),map.px(350.),map.py(450.));
    assert(d.walls.size()==prior.walls.size()+1 && e.tools.selected==int(d.walls.size())-1);
    hit(hp::transfer); assert(d.walls.back().door==135.);
    using namespace EKeys;
    hit(hp::prop(0)); assert(e.tools.number==0);
    type({Two,Comma,Five,Two,BackSpace,Three,Enter});
    assert(e.tools.number<0 && d.walls.back().length==253.);
    hit(hp::prop(3)); type({One,Period,Two,Five,Enter});
    assert(e.tools.number<0 && d.walls.back().door==125.);
    hit(hp::prop(0)); type({Two,Period,One,Five,Nine,Enter});
    assert(e.tools.numberError && d.walls.back().length==253.);
    type({EKeys::Escape}); assert(e.tools.number<0);
    hit(hp::prop(3)); type({Zero,Enter});
    assert(e.tools.numberError && d.walls.back().door==125.);
    type({Delete,NumPadOne,Decimal,NumPadThree,NumPadFive}); hit(hp::turn);
    assert(e.tools.number<0 && d.walls.back().door==135.);
    hit(hp::undo); assert(d.walls.back().door==125.);
    hit(hp::redo); assert(d.walls.back().door==135.);
    hit(hp::prop(3),1); assert(d.walls.back().door==145.);
    hit(hp::prop(1),1); assert(d.walls.back().x==460.);
    const auto valid=d;
    drag(map.px(310.),map.py(460.),map.px(310.),map.py(135.));
    assert(d==valid && p.NoticeTime>0.f);
    hit(hp::remove); assert(d==prior);
    hit(hp::undo); assert(d==valid);
    hit(hp::redo); assert(d==prior);
    hit(hp::snap); assert(!e.tools.snap);
}
void furnishings()
{
    hit(hp::tab(3));
    const solar::FloorDrawing map(d);
    const auto prior=d;
    hit(hp::object(2,true));
    assert(d.apps.size()==prior.apps.size()+1 && d.apps.back().furniture());
    hit(hp::transfer); assert(e.floor==1 && d.apps.back().floor==solar::Face::OG);
    hit(hp::remove); assert(d==prior); hit(hp::storey(0));
    hit(hp::electric);
    for(int i=0;i<solar::roomPages;++i) hit(hp::category,1);
    assert(e.tools.category==0);
    const auto start=p.DesignLife.scheduledKWh();
    const auto lamp=hp::object(4,false);
    drag(lamp.center(),lamp.mid(),500,370);
    assert(d.installed==6);
    drag(lamp.center(),lamp.mid(),map.px(180.),map.py(460.));
    assert(d.installed==7 && d.apps[6].kind==4 && p.DesignLife.scheduledKWh()>start);
    using namespace EKeys;
    hit(hp::prop(1)); type({Four,Comma,One,Eight,Enter});
    assert(d.apps[6].x==463.);
    hit(hp::prop(2)); type({Seven,Decimal,Five,One,Enter});
    assert(d.apps[6].y==181.);
    hit(hp::prop(1)); type({Hyphen,Two,Enter});
    assert(e.tools.numberError && d.apps[6].x==463.);
    hit(hp::remove); assert(e.tools.number<0 && d.installed==7);
    hit(hp::prop(0)); type({Two,Three,Zero,Zero,Zero,Enter});
    assert(e.tools.numberError && d.apps[6].watts==65);
    type({Delete,Six,Five,Enter}); assert(e.tools.number<0);
    hit(hp::turn); assert(d.apps[6].turn==1);
    hit(hp::prop(0),1); assert(d.apps[6].watts==75);
    hit(hp::prop(3),-1); assert(d.apps[6].mode==-1);
    hit(hp::undo); assert(d.apps[6].mode==0);
    const auto& fridge=d.apps[0];
    drag(map.px(fridge.y),map.py(fridge.x),map.px(fridge.y),map.py(fridge.x));
    assert(e.tools.selected==0); hit(hp::remove); assert(d.installed==7 && e.tools.selected==0);
    hit(solarfront::go); assert(!e.active && p.Front==Pawn::Page::Equipment);
    g.plan(true);
    assert(editorBuild.zones==1 && editorBuild.items==2 && d.installed==7 && d.valid(editorBuild) && g.reviewOrder());
}
void cutawayAdd()
{
    using namespace EKeys;
    for(int storey:{0,1})
    for(bool furniture:{false,true})
    {
        begin(0); hit(hp::tab(3));
        if(storey) hit(hp::storey(1));
        if(!furniture) hit(hp::electric);
        hit(hp::view);
        auto& t=e.tools;
        const auto row=hp::object(furniture?2:4,furniture);
        const auto original=d;
        const auto history=t.past.size();
        const auto consumption=p.DesignLife.scheduledKWh();
        const int feedback=p.placements;
        assert(t.preview && e.floor==storey);
        // The visible plus is drawn 368 logical pixels from the row's left edge.
        input(row.x+368,row.mid(),LeftMouseButton);
        assert(t.preview && t.grip==solar::HouseTools::Grip::None);
        input(row.x+368,row.mid(),None,true);
        input(row.x+368,row.mid(),None);
        assert(t.preview && e.page==3 && e.floor==storey && t.past.size()==history+1);
        assert(p.placements==feedback+1 && d.apps.size()==original.apps.size()+1);
        assert(d.valid(editorBuild) && d.installed==original.installed+int(!furniture));
        assert(t.selected==(furniture?int(d.apps.size())-1:d.installed-1));
        const auto& item=d.apps[t.selected];
        assert(item.floor==(storey?solar::Face::OG:solar::Face::EG) && item.kind==(furniture?11:4));
        if(furniture) assert(p.DesignLife.scheduledKWh()==consumption);
        else assert(p.DesignLife.scheduledKWh()>consumption);
        const auto placed=d;
        hit(hp::undo); assert(d==original && p.DesignLife.scheduledKWh()==consumption);
        hit(hp::redo); assert(d==placed && d.valid(editorBuild));
    }
}
void furnitureTurns()
{
    using namespace EKeys;
    for(int style:{0,1,2,3,4})
    {
        begin(style); hit(hp::tab(3));
        const auto furnished=d;
        hit(hp::object(4,true));
        assert(d.apps.size()==furnished.apps.size()+1 && d.apps.back().kind==solar::wardrobeKind);
        const auto initialPlacement=d;
        if(style==2)
        {
            // In the furnished duplex the new cupboard would rotate into
            // the fitted kitchen. Refuse that turn, then drag to the open
            // space beside the table before exercising the same control.
            const auto history=e.tools.past.size();
            const auto cupboard=d.apps.back();
            auto turned=cupboard;
            turned.turn=(turned.turn+1)%4;
            assert(!solar::apartment::deviceFits(d.apps.data(),int(d.apps.size()),e.tools.selected,
                turned.floor,turned.x,turned.y,turned.dx(),turned.dy()));
            hit(hp::prop(3),1);
            assert(d==initialPlacement && p.NoticeTime>0.f && e.tools.past.size()==history);
            const solar::FloorDrawing map(d,e.tools.view);
            drag(map.px(cupboard.y),map.py(cupboard.x),map.px(-275.),map.py(270.));
            assert(d!=initialPlacement && d.valid(editorBuild) && e.tools.past.size()==history+1);
        }
        const auto placed=d;
        hit(hp::prop(3),1);
        assert(d.apps.back().turn==(placed.apps.back().turn+1)%4 && d.valid(editorBuild));
        hit(hp::undo); assert(d==placed);
        if(style==2) {hit(hp::undo); assert(d==initialPlacement);}
        hit(hp::undo); assert(d==furnished);
        if(style==2)
        {
            e.tools.furniturePage=2;
            hit(hp::object(5,true));
            const auto bed=d.apps.back();
            assert(bed.kind==solar::singleBedKind);
            hit(hp::turn);
            assert(d.apps.back().turn==(bed.turn+1)%4 && d.valid(editorBuild));
            hit(hp::undo); assert(d.apps.back()==bed);
        }
    }
    begin(0); hit(hp::tab(3));
    d.walls.clear(); d.apps.resize(solar::roomDefaults);
    assert(d.valid(editorBuild) && !e.floor);
    auto& t=e.tools;
    const auto arrows=hp::prop(3);
    hit(hp::object(4,true));
    assert(t.selected==solar::roomDefaults && d.apps.back().kind==solar::wardrobeKind);
    hit(hp::input(2)); type({Four,Comma,Four,Five,Enter});
    hit(hp::input(1)); type({Two,Comma,One,Enter});
    const auto initial=d;
    const auto cabinet=d.apps.back();
    assert(cabinet.x==solar::apartment::front+210. && cabinet.y==445.-d.half());
    assert(cabinet.turn==0 && cabinet.dy()==80. && cabinet.dx()==40.);
    assert(std::any_of(ui.controls.begin(),ui.controls.end(),[&](hp::Button b)
        { return b.hit(arrows.x+15,arrows.mid()) || b.hit(arrows.x+arrows.w-15,arrows.mid()); }));
    hit(arrows,-1);
    const auto left=d;
    assert(d.apps.back().turn==3 && d.apps.back().dx()==80. && d.apps.back().dy()==40.);
    hit(hp::undo); assert(d==initial);
    hit(hp::redo); assert(d==left);
    hit(arrows,1); assert(d==initial);
    hit(hp::turn); assert(d.apps.back().turn==1);
    type({R}); assert(d.apps.back().turn==2);
    hit(arrows,1); assert(d==left);
    type({R}); assert(d==initial);
    hit(hp::input(1)); type({Four,Comma,Four,Five,Enter});
    hit(hp::input(2)); type({Two,Comma,One,Enter});
    assert(d.apps.back().x==solar::apartment::front+445. && d.apps.back().y==210.-d.half());
    const auto reversed=d;
    hit(arrows,1); assert(d.apps.back().turn==1);
    hit(arrows,-1); assert(d==reversed);

    // At the exterior wall, the cabinet moves inward by exactly 40 cm.
    auto tight=cabinet;
    tight.x=solar::apartment::front+40.; tight.y=-220.;
    assert(d.put(editorBuild,t.selected,tight));
    const auto edge=d;
    hit(arrows,1);
    assert(d.valid(editorBuild) && d.apps.back().x==tight.x+40. && d.apps.back().turn==1);
    hit(hp::undo); assert(d==edge);
    // A partition creates a pocket too shallow to turn. A free spot on
    // the other side must not steal the selected object or alter history.
    assert(d.setWall(editorBuild,-1,{tight.floor,tight.x+80.,tight.y,320.,false,0.}));
    const auto pocket=d;
    const auto past=t.past.size(),future=t.future.size();
    hit(arrows,-1); hit(hp::turn); type({R});
    assert(d==pocket && t.past.size()==past && t.future.size()==future && p.NoticeTime>0.f);
    assert(d.removeWall(0) && d.remove(t.selected)); t.selected=-1;

    // R while the pointer is held changes the ghost, not the saved house.
    const solar::FloorDrawing map(d);
    const auto row=hp::object(4,true);
    const auto x=map.px(-125.),y=map.py(260.);
    const auto empty=d;
    input(row.center(),row.mid(),LeftMouseButton);
    input(x,y,None,true); input(x,y,R,true);
    assert(t.app.turn==1 && t.valid && d==empty);
    input(x,y,None);
    assert(d.apps.back().turn==1 && d.valid(editorBuild));
    const auto placed=d;
    input(x,y,LeftMouseButton); input(x,y,R,true);
    assert(t.app.turn==2 && t.valid && d==placed);
    input(x,y,None);
    assert(d.apps.back().turn==2);
    hit(hp::undo); assert(d==placed);
    hit(hp::undo); assert(d==empty);
    hit(hp::redo); assert(d==placed);
    hit(hp::remove);
    for(int page=0;page<solar::furniturePages;++page)
    {
        for(int i=0;i<solar::furnitureRows;++i)
        {
            hit(hp::object(i,true));
            const auto before=d.apps.back();
            assert(before.kind==solar::roomKindAt(page,i,true));
            hit(arrows,1); assert(d.apps.back().turn==(before.turn+1)%4 && d.valid(editorBuild));
            hit(arrows,-1); assert(d.apps.back()==before);
            hit(hp::remove);
        }
        hit(hp::category,1);
    }
    std::printf("Furniture OK: %d catalogue models, five furnished houses, 160 x 80 at 210/445 and 445/210 cm, arrows, button, R, drag, edge, blocked pocket, undo/redo\n",
                solar::furnitureKinds);
}
// Inspect the same cutaway geometry used by the 3D preview. A door
// threshold should never bridge the two highlighted wall caps.
void doorOpening()
{
    constexpr int OutlineObject=1,Timber=2,Iron=3,Shell=4,White=5,Oak=6;
    int cases=0;
    for(int SelectedItem:{-1,0}) for(auto Floor:{solar::Face::EG,solar::Face::OG})
    for(bool MarkSections:{true,false}) for(int SelectedWall:{-1,0})
    for(int FloorStyle:{0,3}) for(bool along:{false,true})
    for(double centre:{60.,125.,210.}) for(bool joined:{false,true})
    {
        solar::HouseDesign Design;
        Design.walls={{Floor,300.,100.,270.,along,centre}};
        if(joined)
            Design.walls.push_back({Floor,along?165.:300.,along?100.:-35.,180.,!along,0.});
        const auto& wall=Design.walls.front();
        int caps=0,sills=0,cores=0,jambs=0;
        struct Solid {double x,y,z,d,w,h;};
        std::vector<Solid> parts;
        double volume=0.;
        auto Block=[&](double x,double y,double z,double depth,double width,double height,int tint)
        {
            constexpr double eps=1.e-6;
            for(const auto& prevBox:parts)
                assert(std::abs(x-prevBox.x)>=(depth+prevBox.d)*.5-eps ||
                       std::abs(y-prevBox.y)>=(width+prevBox.w)*.5-eps ||
                       std::abs(z-prevBox.z)>=(height+prevBox.h)*.5-eps);
            parts.push_back({x,y,z,depth,width,height});
            if(joined && (along?x:y)<wall.start()+solar::Partition::width*.5-eps) return;
            const double offset=(along?x:y)-wall.start()-wall.door;
            const double span=along?depth:width;
            const double wallHeight=SelectedItem>=0?(along?35.:38.):along?68.:81.;
            assert(std::abs(along?y-wall.y:x-wall.x)+.5*(along?width:depth)<=solar::Partition::width*.5+eps);
            if(std::abs(offset)<.5*(span+solar::Partition::opening)-.001)
            {
                assert(z+.5*height<=.5 && tint!=(int)OutlineObject);
                ++sills;
            }
            else if(z<wallHeight+2.)
            {
                volume+=depth*width*height;
                if(std::abs(offset)==47.5 && span==5. && height==wallHeight)
                {
                    assert(z==height*.5 && tint==(SelectedWall==0?OutlineObject:Timber));
                    ++jambs;
                }
            }
            if(tint==OutlineObject && height==2. && std::abs(offset)>50.) ++caps;
            if(tint==Iron && z>2. && height<.4)
            {
                assert((along?width:depth)==8.);
                ++cores;
            }
        };
#include "../Source/Solarwerk/SolarPartitions.inl"
        assert(sills==1 && jambs==2 && caps==(SelectedWall==0?2:0));
        assert(cores==(MarkSections && SelectedWall<0?2:0));
        // The entire section, excluding the opening and optional T junction,
        // must be filled once, with no gaps at the jamb or skirting.
        const double top=SelectedItem>=0?(along?37.:40.):along?70.:83.;
        assert(std::abs(volume-(270.-90.-(joined?7.:0.))*14.*top)<1.e-5);
        ++cases;
    }
    std::printf("Door frames OK: %d clipped partitions, solid joins, no overlap, 90 cm openings\n",cases);
}
void doorClearance()
{
    namespace Plan=solar::apartment;
    constexpr int White=1,Graphite=2;
    for(const auto Floor:{solar::Face::EG,solar::Face::OG}) for(bool along:{false,true})
    {
        solar::Build B{};
        B.dwelling(0);
        auto& Design=B.design;
        Design.walls={{Floor,450.,215.,270.,along,125.}};
        const int FloorStyle=along?2:0;
        auto draw=[&](int direction)
        {
            int count=0;
            auto DoorStroke=[&](double x,double y,double x2,double y2,double pen,int tone)
            {
                if(!count++) assert((along?y2-y:x2-x)==direction*86.);
                assert(tone==(along?White:Graphite));
                for(int j=0;j<=10;++j)
                {
                    const double u=x+(x2-x)*j*.1,v=y+(y2-y)*j*.1;
                    assert(Plan::inside(Design,u,v,pen*.5,pen*.5));
                    assert(!Plan::fixed(B,Design,u,v,pen*.5,pen*.5));
                    assert(Plan::deviceFits(Design.apps.data(),int(Design.apps.size()),-1,Floor,u,v,pen*.5,pen*.5));
                }
            };
#include "../Source/Solarwerk/SolarDoorSweep.inl"
            assert(count==(direction?11:0));
        };
        draw(-1);
        for(double side:{-1.,1.})
        {
            auto& cabinet=Design.apps.emplace_back(solar::nightstandKind,Floor);
            cabinet.x=along?420.:450.+82.*side;
            cabinet.y=along?215.+82.*side:185.;
            draw(side<0.?1:0);
        }
    }
}
void floorViews()
{
    for(int style:{0,4})
    {
        begin(style);
        const auto level=solar::livingFloor(editorBuild);
        for(bool custom:{false,true})
        {
            if(custom)
            {
                hit(hp::tab(3));
                const auto before=d;
                const auto count=e.tools.past.size();
                hit(hp::colourPlan);
                assert(!e.tools.preview && !e.tools.technical && ui.shows(L"2D-Ansicht"));
                hit(hp::plus);
                hit(hp::blueprint);
                assert(!e.tools.preview && e.tools.technical && ui.shows(L"Bauplan"));
                const solar::FloorDrawing drawing(d,e.tools.view);
                const auto& item=d.apps[0];
                if(drawing.inside(drawing.px(item.y),drawing.py(item.x)))
                {
                    input(drawing.px(item.y),drawing.py(item.x),EKeys::LeftMouseButton);
                    input(drawing.px(item.y),drawing.py(item.x),EKeys::None);
                    assert(e.tools.selected==0);
                }
                hit(hp::view); assert(e.tools.preview);
                hit(hp::colourPlan);
                assert(!e.tools.preview && !e.tools.technical && e.tools.view.zoom>1.);
                assert(e.tools.past.size()==count && before==d);
            }
            assert(d.custom==custom);
            const solar::FloorViewport map(d,320,207,774,490);
            assert(!map.inside(map.L-2,map.T) && map.inside(map.R,map.D));
            solar::Life live;
            assert(live.previewHouse(editorBuild));
            for(int i=0;i<live.items();++i)
            {
                const auto& app=live.apps[i];
                assert(map.inside(map.px(app.y),map.py(app.x)));
                assert(std::abs(map.x(map.py(app.x))-app.x)<.001 && std::abs(map.y(map.px(app.y))-app.y)<.001);
            }
            // Move the fridge in the live household only. The marker must
            // follow its new position, not the original plan or built-in bay.
            const auto prior=live.apps[0];
            assert(live.previewDevice(editorBuild,live.items(),prior.kind,level));
            const auto moved=live.room.preview;
            assert(live.fits(editorBuild));
            assert(live.previewDevice(editorBuild,0,prior.kind,level));
            live.room.preview=moved;
            assert(live.placeDevice(editorBuild));
            assert(live.apps[0].x!=prior.x || live.apps[0].y!=prior.y);
            for(bool technical:{false,true})
            {
                ui.labels.clear(); ui.captions.clear();
                ui.FloorView(editorBuild,&live,level,technical,320,207,774,490);
                assert(!ui.labels.empty());
                const auto& item=live.apps[0];
                const auto badge=std::find(ui.captions.begin(),ui.captions.end(),L"1");
                assert(badge!=ui.captions.end());
                assert(ui.labels[badge-ui.captions.begin()].hit(map.px(item.y),map.py(item.x)));
                ui.labels.clear(); ui.captions.clear();
                ui.FloorView(editorBuild,nullptr,level,technical,100,200,370,230);
                if(!technical) assert(ui.labels.empty());
                else
                {
                    assert(ui.shows(*solarui::Num(d.roomWidth*.01,2)));
                    assert(ui.shows(*solarui::Num(d.roomDepth*.01,2)));
                    assert(ui.shows(custom?L"Eiche":L"Bestand"));
                    for(auto r:ui.labels)
                        assert(r.x>=100 && r.x+r.w<=470 && r.y>=200 && r.y+r.h<=430);
                }
            }
            if(!custom)
            {
                assert(live.previewDevice(editorBuild,0,prior.kind,level));
                live.room.preview.turn=1;
                const double u=map.x(map.py(prior.x+4.)),v=map.y(map.px(prior.y-7.));
                solarhome::pointAtFloor(editorBuild,live.room,u,v);
                assert(live.room.preview.builtIn(editorBuild,0) && live.placeDevice(editorBuild));
                assert(live.previewDevice(editorBuild,live.items(),prior.kind,level));
                solarhome::pointAtFloor(editorBuild,live.room,u,v);
                assert(!live.fits(editorBuild) && !live.placeDevice(editorBuild));
            }
        }
    }
    // At either aspect extreme the scale must still reflect the same
    // centimetres-to-pixels transform as the floor and stay inside its strip.
    for(int width:{600,1800}) for(int depth:{550,2400}) for(int finish:{0,3,5})
    {
        solar::Build sample=editorBuild;
        auto& plan=sample.design;
        plan.roomWidth=width; plan.roomDepth=depth;
        plan.floorStyle[0]=finish;
        plan.apps.clear(); plan.walls.clear();
        const solar::FloorViewport map(plan,24,252,456,203);
        ui.labels.clear(); ui.captions.clear();
        ui.FloorView(sample,nullptr,solar::Face::EG,true,24,252,456,203);
        assert(ui.shows(*solarui::Num(width*.01,2)) && ui.shows(*solarui::Num(depth*.01,2)));
        assert(ui.shows(finish==0?L"Eiche":finish==3?L"Kalkstein":L"Terrakotta"));
        bool scale=false;
        for(size_t i=0;i<ui.labels.size();++i)
        {
            const auto r=ui.labels[i];
            assert(r.x>=24 && r.x+r.w<=480 && r.y>=252 && r.y+r.h<=455);
            if(r.y<=map.D || r.x>=252) continue;
            const double metres=std::stod(ui.captions[i]);
            assert(std::abs(r.x-6.-(252.-124.)-100.*map.scale*metres)<.01);
            scale=true;
        }
        assert(scale);
    }
    std::puts("Floor views OK: 3D, colour, construction, zoom, hit mapping, occupied layouts and comparison thumbnails");
}
void planNavigation()
{
    using namespace EKeys;
    using solar::FloorDrawing;
    using solar::FloorMarker;
    using solar::FloorHit;
    using solar::V;
    begin(0); hit(hp::tab(2));
    hit(hp::standardSize);
    auto& t=e.tools;
    const auto initial=d;
    const auto history=t.past.size();
    hit(hp::grid); hit(hp::dimensions); assert(!t.showGrid && !t.dimensions);
    hit(hp::grid); hit(hp::dimensions); assert(t.showGrid && t.dimensions);
    const FloorDrawing fit(d);
    fit.magnify(t.view,1,750.,377.);
    const FloorDrawing closer(d,t.view);
    assert(std::abs(closer.x(377)-fit.x(377))<.001 && std::abs(closer.y(750)-fit.y(750))<.001);
    closer.pan(t.view,12.,-8.);
    const FloorDrawing shifted(d,t.view);
    assert(std::abs(shifted.x(369)-fit.x(377))<.001 && std::abs(shifted.y(762)-fit.y(750))<.001);
    for(int i=0;i<10;++i) hit(hp::plus);
    assert(t.view.zoom==5.);
    for(double dx:{-5000.,0.,5000.}) for(double dy:{-5000.,0.,5000.})
    {
        t.view.offsetU=dx; t.view.offsetV=dy;
        const FloorDrawing zoomed(d,t.view);
        assert(zoomed.inside(563,177) && zoomed.inside(1074,643));
        ui.menu(p);
    }
    hit(hp::minus); assert(t.view.zoom==4.);
    hit(hp::overview); assert(t.view.zoom==1. && d==initial && t.past.size()==history);
    // Identical coordinates to the automated studio tour.
    hit(hp::draw); drag(855,462,976,462);
    assert(d.walls.size()==initial.walls.size()+1);
    hit(hp::transfer); hit(hp::prop(3)); type({One,Comma,Two,Five,Enter});
    assert(d.walls.back().door==125.);
    hit(hp::prop(3));
    assert(t.number==3);
    for(auto line:ui.labels) assert(!line.hit(1260.f,464.f));
    type({Eight}); input(1150,464,LeftMouseButton); assert(t.replaceDigits);
    type({Escape}); assert(d.walls.back().door==125.);
    const int id=int(d.walls.size())-1;
    const auto origin=editorBuild.surface({solar::Face::EG,editorBuild.house().front,0.});
    auto ray=[&](double x,double y){return FloorHit::pick(editorBuild,solar::Face::EG,origin+V{x,y,360.},{0.,0.,-1.},false);};
    const auto& wall=d.walls[id];
    assert(ray(wall.x,wall.start()+wall.door).index<0);
    hit(hp::view);
    for(int i=0;i<4;++i)
    {
        hit(hp::angle(i));
        assert(t.yaw==(i==3?0.:90.*i) && p.StudioTilt==(i==3?29.:0.));
        assert(ui.activeView==i);
    }
    t.hit=ray(wall.x,wall.start()+5.);
    input(800,360,LeftMouseButton);
    assert(!t.preview && e.page==2 && t.selected==id);
    hit(hp::plus);
    const FloorDrawing map(d,t.view);
    const FloorMarker marker(map,&d.walls[id],nullptr);
    assert(marker.shown);
    hit(marker.length); assert(t.number==0);
    type({Two,Comma,Five,Three,Enter}); assert(d.walls[id].length==253.);
    hit(marker.vertical); assert(t.number==1);
    type({Four,Comma,One,Five,Enter}); assert(d.walls[id].x==460.);
    hit(hp::view);
    for(int i=0;i<int(d.apps.size());++i)
    {
        const auto& a=d.apps[i];
        t.hit=FloorHit::pick(editorBuild,a.floor,a.base(editorBuild)+V{0.,0.,360.},{0.,0.,-1.},true);
        assert(t.hit.page==3 && t.hit.index==i);
    }
    t.hit=ray(d.apps[0].x,d.apps[0].y);
    input(800,360,LeftMouseButton);
    assert(!t.preview && t.view.zoom==1. && e.page==3 && t.selected==0);
    hit(FloorMarker(fit,nullptr,&d.apps[0]).horizontal); assert(t.number==2); type({Escape});
    hit(hp::electric); hit(hp::plus); hit(hp::plus);
    const FloorDrawing detail(d,t.view);
    const auto lamp=hp::object(4,false);
    hit(hp::tab(2)); hit(hp::overview);
    input(fit.px(d.walls[id].start()+10.),fit.py(d.walls[id].x),LeftMouseButton);
    input(fit.px(d.walls[id].start()+10.),fit.py(d.walls[id].x),None);
    assert(t.selected==id); hit(hp::remove);
    hit(hp::tab(3)); hit(hp::plus); hit(hp::plus);
    const auto before=d.installed;
    drag(lamp.center(),lamp.mid(),detail.px(180.),detail.py(460.));
    assert(d.installed==before+1 && d.apps[before].x==460. && d.apps[before].y==180.);
    input(detail.px(180.),detail.py(460.),LeftMouseButton);
    input(detail.px(181.),detail.py(463.),LeftShift,true);
    input(detail.px(181.),detail.py(463.),LeftShift);
    assert(d.apps[before].x==463. && d.apps[before].y==181. && t.snap);
    hit(hp::undo); assert(d.apps[before].x==460. && d.apps[before].y==180.);
    for(int i=0;i<8;++i) hit(hp::plus);
    for(int i=0;i<int(d.apps.size());++i)
    {
        type({Tab});
        const auto& item=d.apps[t.selected];
        const FloorDrawing visible(d,t.view);
        assert(t.view.zoom==5. && visible.inside(visible.px(item.y),visible.py(item.x)));
    }
    hit(hp::fit); assert(t.view.zoom==1. && d.valid(editorBuild));
}
void linkedShell()
{
    using namespace EKeys;
    using namespace solarfront;
    begin(0); input(0,0,Three); drag(885,392,1020,456);
    assert(editorBuild.zones==1);
    const auto reserved=editorBuild.zone[0];
    auto intact=[&](){
        const auto& z=editorBuild.zone[0];
        return editorBuild.zones>=1 && z.at.face==reserved.at.face && z.at.u==reserved.at.u &&
               z.at.v==reserved.at.v && z.halfU==reserved.halfU && z.halfV==reserved.halfV;
    };
    hit(hp::tab(2)); hit(hp::matchShell); assert(editorBuild.roomsFollowHouse());
    hit(hp::tab(0)); const auto first=d;
    hit(homeWidth,1); hit(homeDepth,-1);
    assert(d.roomWidth==first.roomWidth+20 && d.roomDepth==first.roomDepth-20 &&
           d.valid(editorBuild) && editorBuild.roomsFollowHouse() && intact());
    assert(d.walls.size()==first.walls.size() && d.apps.size()==first.apps.size());
    for(auto level:{solar::Face::EG,solar::Face::OG})
    {
        bool moved=false;
        for(int i=0;i<int(d.apps.size());++i)
        {
            assert(d.apps[i].floor==first.apps[i].floor && d.apps[i].kind==first.apps[i].kind);
            moved|=d.apps[i].floor==level && d.apps[i]!=first.apps[i];
        }
        assert(moved);
    }
    const auto changed=d;
    hit(hp::undo); hit(hp::undo); assert(d==first && !editorBuild.widthStep && !editorBuild.depthStep && intact());
    hit(hp::redo); hit(hp::redo); assert(d==changed && editorBuild.widthStep==1 && editorBuild.depthStep==-1 && intact());

    // A second exclusion reaches the eave. Shrinking past it must not
    // trim the patch, move any furniture or consume a history entry.
    const solar::HouseMap roof(editorBuild,e.face);
    const auto box=roof.area;
    input(0,0,Three);
    drag(roof.x(box.side-45.),roof.y(box.lo+75.),roof.x(box.side-2.),roof.y(box.lo+135.));
    assert(editorBuild.zones==2 && editorBuild.zonesOK());
    const auto edge=editorBuild.zone[1];
    const auto entries=e.tools.past.size();
    hit(homeWidth,-1);
    assert(p.NoticeTime>0.f && d==changed && editorBuild.widthStep==1 && e.tools.past.size()==entries &&
           intact() && editorBuild.zones==2 && editorBuild.zone[1].at.v==edge.at.v && editorBuild.zone[1].halfV==edge.halfV);
    hit(hp::undo); assert(editorBuild.zones==1 && intact());
    hit(hp::redo); assert(editorBuild.zones==2 && editorBuild.zone[1].at.v==edge.at.v && d==changed);

    // Independent rooms should stay independent even when an exterior
    // change happens to align the two sizes. Undo also restores the link.
    begin(0); hit(hp::tab(2)); hit(hp::matchShell);
    auto fromLocation=editorBuild;
    bool blockedByRooms=false;
    assert(fromLocation.resizeHouse(1,1,&blockedByRooms) && !blockedByRooms &&
           fromLocation.roomsFollowHouse() && fromLocation.design.valid(fromLocation));
    assert(fromLocation.design.roomWidth==d.roomWidth+20 && fromLocation.design.roomDepth==d.roomDepth+20);
    assert(fromLocation.resizeHouse(0,0) && fromLocation.roomsFollowHouse());
    hit(hp::prop(0),1); hit(hp::prop(0),1);
    const auto manual=d;
    hit(hp::tab(0)); hit(homeWidth,1);
    assert(d==manual && d.roomWidth==d.shellWidth(editorBuild) && !editorBuild.roomsFollowHouse());
    hit(homeWidth,1); assert(d==manual && !editorBuild.roomsFollowHouse());
    hit(hp::undo); hit(hp::tab(2)); hit(hp::matchShell); assert(editorBuild.roomsFollowHouse());
    hit(hp::undo); assert(d==manual && !editorBuild.roomsFollowHouse());
    hit(hp::redo); assert(editorBuild.roomsFollowHouse());
    hit(hp::input(0)); type({One,Two,Enter}); assert(d.roomWidth==1200 && !editorBuild.roomsFollowHouse());
    hit(hp::tab(0)); hit(homeWidth,1); hit(homeWidth,1);
    assert(d.roomWidth==1200 && !editorBuild.roomsFollowHouse());
    hit(hp::tab(2)); hit(hp::classic); assert(!editorBuild.independentRooms && !d.custom);

    // Fill only the upper floor. When it cannot be narrowed further the
    // lower floor and the outer walls must stay at the last accepted size.
    begin(0); editorBuild.site=solar::Site::Garden; editorBuild.widthStep=editorBuild.maxWidthStep; e.begin(editorBuild);
    hit(hp::tab(2)); d.walls.clear(); d.apps.resize(solar::roomDefaults);
    hit(hp::matchShell); assert(editorBuild.roomsFollowHouse());
    for(int row=0;row<3;++row) for(int col=0;col<6;++col)
    {
        solar::RoomDevice bed(solar::bedKind,solar::Face::OG);
        bed.x=151.+row*211.; bed.y=-d.half()+82.+col*163.;
        d.put(editorBuild,-1,bed);
    }
    assert(d.apps.size()>=solar::roomDefaults+15 && d.valid(editorBuild));
    hit(hp::tab(0));
    bool blocked=false;
    for(int i=editorBuild.maxWidthStep;i>editorBuild.minWidthStep();--i)
    {
        const auto good=d;
        const auto oldHistory=e.tools.past.size();
        hit(homeWidth,-1);
        assert(d.valid(editorBuild) && editorBuild.roomsFollowHouse());
        if(editorBuild.widthStep==i)
        {
            assert(p.NoticeTime>0.f && good==d && oldHistory==e.tools.past.size());
            bool interior=false;
            assert(!editorBuild.resizeHouse(i-1,editorBuild.depthStep,&interior) && interior && good==d && editorBuild.widthStep==i);
            blocked=true;
            break;
        }
    }
    assert(blocked);
    std::printf("House shell OK: linked EG + OG, independent sizes, location reset, exclusions and undo; %d beds on OG, last valid width %d cm.\n",
                int(d.apps.size())-solar::roomDefaults,d.roomWidth);
}
void floorSize()
{
    using namespace EKeys;
    begin(0); hit(hp::tab(2));
    assert(editorBuild.roomsFollowHouse() && d.roomWidth==1160 && d.roomDepth==2040);
    hit(hp::storey(1)); assert(e.floor==1 && d.roomWidth==1160 && d.roomDepth==2040);
    hit(hp::storey(0));
    hit(hp::standardSize); assert(!editorBuild.roomsFollowHouse() && editorBuild.independentRooms);
    const auto first=d;
    const auto kwh=p.DesignLife.scheduledKWh();
    hit(hp::matchShell);
    assert(d.roomWidth==int(std::lround(2.*editorBuild.house().halfWidth-60.)));
    assert(d.roomDepth==int(std::lround(editorBuild.house().back-editorBuild.house().front-60.)));
    assert(d.apps.size()==first.apps.size() && d.walls.size()==first.walls.size() && d.valid(editorBuild));
    const auto shell=d;
    const auto undoCount=e.tools.past.size();
    hit(hp::matchShell); assert(e.tools.past.size()==undoCount);
    hit(hp::undo); assert(d==first); hit(hp::redo); assert(d==shell);
    hit(hp::standardSize); assert(d.roomWidth==1140 && d.roomDepth==1040 && d.valid(editorBuild));
    hit(hp::prop(0),1); assert(d.roomWidth==1150);
    hit(hp::snap); hit(hp::prop(1),1); assert(d.roomDepth==1041); hit(hp::snap);
    hit(hp::input(0)); type({One,Three,Comma,Five,Seven,Enter});
    hit(hp::input(1)); type({One,Four,Period,Five,Three}); hit(hp::turn);
    assert(d.roomWidth==1357 && d.roomDepth==1453 && d.valid(editorBuild));
    assert(p.DesignLife.scheduledKWh()==kwh);
    const auto odd=d;
    const auto history=e.tools.past.size();
    hit(hp::input(0)); type({One,Eight,Period,Zero,One,Enter});
    assert(e.tools.numberError && d==odd); type({EKeys::Escape});
    hit(hp::input(1)); type({Five,Comma,Four,Nine,Enter});
    assert(e.tools.numberError && d==odd); hit(hp::remove);
    hit(hp::input(0)); type({Six,EKeys::Escape});
    assert(d==odd && e.tools.past.size()==history);
    hit(hp::storey(1)); hit(hp::input(0)); type({One,Eight,Enter});
    hit(hp::storey(0)); hit(hp::input(1)); type({Two,Four,Enter});
    assert(d.roomWidth==1800 && d.roomDepth==2400 && d.valid(editorBuild));
    const auto largest=d;
    hit(hp::prop(1),1); assert(p.NoticeTime>0.f && d==largest);
    hit(hp::undo); assert(d.roomDepth==1453); hit(hp::redo); assert(d==largest);
    // Check both axes at each extreme aspect ratio as well as an odd width.
    for(int width:{600,1357,1800}) for(int depth:{550,1453,2400})
    {
        auto test=d; test.roomWidth=width; test.roomDepth=depth;
        const solar::FloorDrawing map(test);
        assert(map.left>=562 && map.top>=176 && map.px(test.half())<=1075 && map.py(45.)<=644);
        assert(!map.inside(map.left-1,map.top) && !map.inside(map.left,map.top-1));
        const auto stair=solar::apartment::stairs(test);
        assert(stair.hi==test.half()-16.);
        for(double x:{45.,stair.right,test.centre(),test.rear()})
            for(double y:{-test.half(),0.,stair.lo,stair.hi,test.half()})
                assert(map.inside(map.px(y),map.py(x)) && std::abs(map.x(map.py(x))-x)<.001 &&
                       std::abs(map.y(map.px(y))-y)<.001);
    }
    // Place a wall and a lamp beyond the old right/rear limits, then pick
    // both back up by their visible positions and query left-wall offsets.
    d.walls.clear(); d.apps.resize(solar::roomDefaults);
    assert(d.valid(editorBuild));
    const solar::FloorDrawing map(d);
    hit(hp::draw);
    drag(map.px(-750.),map.py(2000.),map.px(-750.),map.py(2300.));
    assert(d.walls.size()==1 && d.walls[0].length==300. && d.walls[0].y==-750.);
    hit(hp::input(2)); assert(e.tools.digits=="1,50"); type({One,Period,Seven,Three,Enter});
    assert(d.walls[0].y==-727.);
    drag(map.px(-727.),map.py(2150.),map.px(-650.),map.py(2150.));
    assert(e.tools.selected==0 && d.walls[0].y==-650.);
    hit(hp::tab(3)); hit(hp::electric);
    const auto lamp=hp::object(4,false);
    drag(lamp.center(),lamp.mid(),map.px(750.),map.py(2200.));
    assert(d.installed==7 && d.apps[6].x==2200. && d.apps[6].y==750.);
    drag(map.px(750.),map.py(2200.),map.px(670.),map.py(2250.));
    assert(e.tools.selected==6 && d.apps[6].x==2250. && d.apps[6].y==670.);
    hit(hp::input(2)); assert(e.tools.digits=="15,70"); type({One,Five,Comma,Six,Nine,Enter});
    assert(d.apps[6].y==669. && d.valid(editorBuild));

    // The upper floor has enough room for these beds when the floor is
    // long, but their total area alone exceeds the smallest legal footprint.
    hit(hp::tab(2)); d.walls.clear(); d.apps.resize(solar::roomDefaults); d.installed=solar::roomDefaults;
    for(int i=0;i<11;++i)
    {
        solar::RoomDevice bed(solar::bedKind,solar::Face::OG);
        bed.x=300.+250.*(i/2); bed.y=(i%2?180.:-180.);
        assert(d.put(editorBuild,-1,bed));
    }
    hit(hp::input(0)); type({Six,Enter}); assert(d.roomWidth==600 && d.valid(editorBuild));
    const auto crowded=d;
    const auto before=e.tools.past.size();
    hit(hp::input(1)); type({Five,Comma,Five,Enter});
    assert(e.tools.numberError && d==crowded && e.tools.past.size()==before);
    type({EKeys::Escape}); d.apps.resize(solar::roomDefaults);
    hit(hp::input(1)); type({Five,Comma,Five,Enter});
    assert(d.roomWidth==600 && d.roomDepth==550 && d.valid(editorBuild));
    hit(hp::prop(0),-1); assert(p.NoticeTime>0.f && d.roomWidth==600);
    hit(hp::undo); assert(d.roomDepth==2400); hit(hp::redo); assert(d.roomDepth==550);
}
}
int main()
{
    using namespace housefixture;
    connection();
    zendureConnection();
    roofDimensions();
    roofHandles();
    roofAndColour(); rooms(); furnishings();
    cutawayAdd();
    furnitureTurns();
    doorOpening(); doorClearance(); floorViews(); planNavigation();
    linkedShell();
    floorSize();
    for(int style:{4,1,2})
    {
        begin(style); hit(hp::tab(3));
        assert(d.custom && d.valid(editorBuild) && editorBuild.roomsFollowHouse()==(style!=4));
        if(style==4) assert(d.roomWidth==1140 && d.roomDepth==1040);
        hit(hp::tab(2)); hit(hp::storey(style==4?0:1));
        assert(e.floor==(style==1?0:1));
        hit(hp::classic); assert(!d.custom && !e.page);
    }
    begin(0);
    type({EKeys::PageUp});
    assert(e.page==3 && d.custom && d.valid(editorBuild));
    type({EKeys::PageDown});
    assert(e.page==0 && ui.shows(L"Weiter zur Anlagenwahl"));
    type({EKeys::PageDown,EKeys::PageDown});
    assert(e.page==2 && d.valid(editorBuild));
    std::puts("House editor OK: zoom, pan, dimensions, 3D hits and one-click additions on both floors, room sizes, doors, catalogue, power, undo, roof and order");
    return 0;
}
