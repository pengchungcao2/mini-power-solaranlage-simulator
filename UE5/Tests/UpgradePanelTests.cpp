#include <memory>
#include "../Source/Solarwerk/SolarInstallView.h"
#include "../Source/Solarwerk/SolarEconomics.h"
#include "../Source/Solarwerk/SolarFreightRoute.h"
#include "../Source/Solarwerk/SolarSelection.h"
#include <cassert>
#include <cstdio>
#include <cwchar>
#include <cwctype>
#include <string>

// Record both HUD bounds and input with the real game and household.
// Only the UE text, rendering and pawn wrappers are stand-ins.
#define TEXT(S) L##S
#define UTF8_TO_TCHAR(S) FString(S)
using TCHAR=wchar_t;
using FLinearColor=int;
using FKey=int;
using int32=int;
namespace EKeys
{
enum Key { None,LeftMouseButton,RightMouseButton,Left,Right,A,D,Home,Escape,Enter,E };
}
struct APlayerController
{
    FKey key=EKeys::None;
    float x=0.f,y=0.f;
    bool down=false,cursor=true;
    bool IsInputKeyDown(FKey k) const {return key==k || (down && k==EKeys::LeftMouseButton);}
    bool WasInputKeyJustPressed(FKey k) const {return key==k;}
};
namespace solarrun
{
bool Pointer(APlayerController* p,float& x,float& y){ x=p->x; y=p->y; return p->cursor; }
}
#include "../Source/Solarwerk/SolarACInput.inl"
struct FString
{
    std::wstring s;
    FString()=default;
    FString(const TCHAR* input):s(input) {}
    FString(const char* input) {while(*input) s.push_back(*input++);}
    template<class... T> static FString Printf(const TCHAR* fmt,T... args)
    {
        TCHAR tmp[128];
        const int length=std::swprintf(tmp,128,fmt,args...);
        assert(length>0 && length<128);
        return tmp;
    }
    static FString FromInt(int num) {return Printf(L"%d",num);}
    bool operator==(const FString&) const=default;
    FString operator+(const FString& other) const {return (s+other.s).c_str();}
    FString& operator+=(const FString& other) {s+=other.s;return *this;}
    bool IsEmpty() const {return s.empty();}
    int Len() const {return int(s.size());}
    TCHAR operator[](int i) const {return s[std::size_t(i)];}
    FString Left(int n) const {return s.substr(0,std::size_t(n)).c_str();}
    FString Mid(int from) const {return s.substr(std::size_t(from)).c_str();}
    FString ToUpper() const
    {
        FString out=*this;
        for(auto& c:out.s) c=TCHAR(std::towupper(std::wint_t(c)));
        return out;
    }
};
#include "SolarTestCity.h"
FString SolarShout(const FString& text) {return text.ToUpper();}
// Only the few helpers the panels use. Rendering stays out of this test.
namespace FMath
{
template<class T> constexpr T Min(T a,T b) {return a<b?a:b;}
template<class T> constexpr T Max(T a,T b) {return a>b?a:b;}
template<class T> constexpr T Abs(T a) {return a<T(0)?-a:a;}
}
namespace solarfront
{
struct Rect
{
    float x,y,w,h;
    bool hit(float X,float Y) const {return X>=x && X<x+w && Y>=y && Y<y+h;}
    float center() const {return x+w*.5f;}
    float mid() const {return y+h*.5f;}
};
constexpr Rect optimizeAction(int i) {return {44.f+684.f*i,678,668,52};}
}
namespace solartestui
{
constexpr solarfront::Rect pairFigures(float lift) {return {24,620.f-lift,1392,198};}
}
namespace solarui
{
constexpr int Sub=1,Ink=2,Mint=3,Gold=4,Soft=6,Edge=7,Panel=8,Teal=9,Warn=10,OnAccent=11,Chalk=12;
struct MockTextColor
{
    float R=.08f,G=.14f,B=.18f;
    constexpr operator int() const { return 5; }
};
constexpr MockTextColor Snow{};
int rgb(int color,float=1.f) {return color;}
// Last word is the unit, as in the game ("12,50 €", "3 Jahre").
bool splitReading(const FString& text,FString& digits,FString& tail)
{
    const auto cut=text.s.find_last_of(L" \u00a0");
    if(cut==std::wstring::npos || !cut || cut+1>=text.s.size()) return false;
    for(auto k=cut+1;k<text.s.size();++k) if(std::iswdigit(std::wint_t(text.s[k]))) return false;
    digits.s=text.s.substr(0,cut);
    tail.s=text.s.substr(cut+1);
    return !digits.s.empty();
}
FString Num(double n,int digits) {return FString::Printf(digits?L"%.1f":L"%.0f",n);}
FString Euros(int c) {return FString::Printf(L"%.2f €",c*.01);}
struct Names
{
    const TCHAR* operator[](int i) const {assert(i>=0 && i<solar::deviceCount);return L"Modell";}
} Units;
struct ModuleNames
{
    const TCHAR* operator[](int i) const
    {
        assert(i>=0 && i<solar::panelCount);
        const TCHAR* models[]={L"Jolywood",L"AIKO",L"Ulica",L"RENEPV"};
        return models[i];
    }
} Modules;
constexpr const TCHAR* Mounts[]={L"Gartenzaun  /  Haltebänder",L"KSENG  /  Balkon 55103",L"LEVER Solar  /  LV-B094",
    L"KSENG  /  55102",L"KSENG  /  55102",L"KSENG  /  R059  55100"};
constexpr const TCHAR* Sites[]={L"Gartenzaun",L"Balkon",L"Fassade",L"Garten",L"Flachdach",L"Ziegeldach",L"Solarpark"};
}
struct ASolarPawn
{
    struct {int previousView=6;} TestBench;
    float PairLift=0.f;
    solar::InstallView WorkView;
    solar::Game Session;
    solar::Selection Library;
    solar::Life Life;
    int AppView=6,UpgradeChoice=0,UpgradeSpot=-1,UpgradePlan=0,UpgradePanelSlot=0,UpgradeTask=0;
    double UpgradeT=0.;
    bool UpgradeError=false,UpgradeConfirm=false,TigoConfirm=false,UpgradeDragging=false,UpgradeGuide=false;
    int TigoPanel=0;
};
struct ASolarHUD
{
    using Rect=solarfront::Rect;
    int DisplayLanguage=0;
    float HotX=-1.f,HotY=-1.f;
    std::vector<Rect> controls,occupied;
    std::vector<std::wstring> labels;
    void UpgradePanel(const ASolarPawn& Pawn);
    void UpgradeComparison(const ASolarPawn& Pawn);
    void UpgradeFigures(const ASolarPawn&,double,double,int,int);
    bool acPage=false,placementPage=false,comparing=false,waysPage=false;
    void connection(const ASolarPawn* PlayerView)
    {
        using namespace solarui;
        const auto& G=PlayerView->Session;
        acPage=true;
        HotX=485.f; HotY=405.f;
#include "../Source/Solarwerk/SolarACPanel.inl"
    }
    void bounds(Rect r) const
    {
        assert(r.w>0 && r.h>0);
        if(acPage || comparing || waysPage) {assert(r.x>=0 && r.x+r.w<=1440 && r.y>=0 && r.y+r.h<=810); return;}
        // The header bar ends at 124. Its soft shadow may reach into the gap above the tabs.
        if(r.y>=30 && r.y+r.h<=129) {assert(r.x>=30 && r.x+r.w<=1066);return;}
        if(r.y>=129 && r.y+r.h<=168) {assert(r.x>=30 && r.x+r.w<=1410);return;}
        assert(r.y>=173 && r.y+r.h<=700);
        if(placementPage && r.x>=364 && r.x+r.w<=1012) return;
        if(HotY==277.f && r.x>=369 && r.x+r.w<=1007 && r.y>=300 && r.y+r.h<=554) return;
        if(r.y>=176 && r.y+r.h<=293 && r.x>=369 && r.x+r.w<=1007) return;
        assert((r.x>=30 && r.x+r.w<=354) || (r.x>=1022 && r.x+r.w<=1410));
    }
    static bool overlap(Rect a,Rect b)
    {return a.x<b.x+b.w && b.x<a.x+a.w && a.y<b.y+b.h && b.y<a.y+a.h;}
    void Box(float x,float y,float w,float h,int) {bounds({x,y,w,h});}
    void Round(float x,float y,float w,float h,float,int) {bounds({x,y,w,h});}
    void Line(float x,float y,float u,float v,float width,int)
        {assert(width>0. && x>=0 && u>=0 && y>=0 && v>=0 && x<1440 && u<1440 && y<810 && v<810);}
    void Arrow(float x,float y,float r,int,bool=false) {assert(r>0 && x-r>=0 && x+r<1440 && y-r>=0 && y+r<810);}
    void Typeface(float x,float y,const FString& text,float h,int c,float w,bool center,int=0)
        {Label(x,y,text,h,c,w,center);}
    // Typography stand-ins: a caption is as wide as it was fitted to.
    int FaceTracking=0;
    FString Local(const FString& text) const {return text;}
    float FaceWidth(const FString& text,float h,int) const {return .56f*h*float(text.s.size());}
    void DrawFace(float x,float y,const FString& text,float h,int c,float w,bool center,int=0)
        {Label(x,y,text,h,c,w>0.f?w:FaceWidth(text,h,0),center);}
    void Hover(float x,float y,float w,float h,float=9.f)
    {
        const Rect r{x,y,w,h};
        bounds(r);
        for(auto q:controls) assert(!overlap(r,q));
        controls.push_back(r);
    }
    void Label(float x,float y,const FString& text,float h,int,float w,bool center=false)
    {
        const Rect r{x-(center?w*.5f:0.f),y,w,h};
        bounds(r);
        for(auto q:occupied) if(overlap(r,q))
        {
            std::fprintf(stderr,"Label collision at %.1f,%.1f and %.1f,%.1f\n",r.x,r.y,q.x,q.y);
            assert(false);
        }
        assert(!text.s.empty());
        occupied.push_back(r);
        labels.push_back(text.s);
    }
    void Chip(float x,float y,float w,float h,const FString& text,bool,bool=false)
    {
        Hover(x,y,w,h);
        Label(x,y,text,h,0,w);
    }
    bool has(const FString& text) const {return std::find(labels.begin(),labels.end(),text.s)!=labels.end();}
    int sidebarControls() const
    {
        int n=0;
        for(auto r:controls) if(r.y<124 || (r.y>=173 && (r.x<354 || r.x>=1022))) ++n;
        return n;
    }
};
#include "../Source/Solarwerk/UpgradePanel.inl"

// Synchronously read the same model as the game's one-worker queue. Only the
// scheduling machinery and typography depend on UE.
namespace solarreturns
{
enum class Kind { Retrofit, Optimizer };
struct Selection
{
    Kind Type;
    explicit Selection(Kind type):Type(type) {}
    solar::UpgradeOffer Offer{};
    solar::TigoOffer Tigo{};
    bool Exact=false;
};
struct Estimate
{
    solar::economics::Delta Change{};
    // The comparison prints the per-input finding when the order changes the array.
    bool CheckInputs=false;
    solar::pvplan::Plan Inputs{};
    solar::energy::InputYear Loss{};
};
Estimate estimate;
const Estimate* Read(const ASolarPawn& p,const Selection& q)
{
    assert(q.Exact);
    solar::economics::Cache model;
    const auto& g=p.Session;
    estimate.Change=q.Type==Kind::Optimizer?model.tigo(g,g.settledPolicy,p.Life,q.Tigo):
        model.upgrade(g,g.settledPolicy,p.Life,q.Offer);
    return &estimate;
}
FString Money(double value,bool sign=false)
{
    return FString(sign && value>=.005?L"+":L"")+solarui::Euros(int(std::lround(100.*value)));
}
FString Duration(double years){return solarui::Num(years,1)+L" Jahre";}
}
#include "../Source/Solarwerk/SolarUpgradeComparison.inl"

namespace
{
using namespace solarupgrade;
ASolarHUD screen(const ASolarPawn& p)
{
    ASolarHUD h;
    h.placementPage=p.UpgradePlan==placement::screen;
    h.waysPage=p.UpgradeGuide && p.Session.upgrade.phase==Stage::Idle;
    if(p.Session.acView()) h.connection(&p);
    else h.UpgradePanel(p);
    return h;
}
void press(ASolarPawn& p,solarfront::Rect r)
{
    assert(handle(p,0.,true,r.center(),r.mid(),false,false,0));
}
void enter(ASolarPawn& p)
{
    assert(handle(p,0.,false,0,0,true,false,0));
}
void escape(ASolarPawn& p)
{
    assert(handle(p,0.,false,0,0,false,true,0));
}
void mate(ASolarPawn& p,bool keyboard)
{
    auto& g=p.Session;
    const bool upgrade=g.acUpgrade();
    assert(g.acView() && !g.ac.seated() && screen(p).controls.empty());
    assert(screen(p).has(g.acProfessional()?L"Schieber":L"Haussteckdose"));
    auto frame=[&](APlayerController device,double dt=.1)
    {
        const bool ok=g.operateAC(dt,solarrun::ReadAC(&device,p.WorkView),upgrade?&p.Life:nullptr);
        assert(ok==!g.acView());
        if(!ok) assert(screen(p).controls.empty());
        return ok;
    };
    using namespace EKeys;
    for(int key:{E,Enter}) assert(!frame({key},10.));
    assert(!frame({LeftMouseButton,935,405}) && !frame({None,935,405,true}));
    assert(g.ac.slide==0. && !g.ac.dragging);
    assert(!frame({D}) && g.ac.slide>0. && !frame({Left}) && g.ac.slide==0.);
    assert(!frame({LeftMouseButton,485,405}) && g.ac.dragging);
    assert(!frame({None,890,110,true}) && g.ac.offAxis && !g.ac.slide);
    assert(!frame({None,650,405,true}) && g.ac.slide>0.);
    assert(!frame({Escape}) && !g.ac.dragging && g.ac.slide==0.);
    if(keyboard)
    {
        for(int i=0;i<11;++i) assert(!frame({Right}));
    }
    else
    {
        assert(!frame({LeftMouseButton,485,405}));
        assert(!frame({None,810,405,true}));
        assert(!g.ac.seated());
        assert(!frame({None,810,405}));
        for(int i=0;i<4 && !g.ac.seated();++i) assert(!frame({}));
    }
    assert(g.ac.seated() && !g.ac.tested() && screen(p).has(L"Selbsttest läuft"));
    assert(!frame({Enter},3600.) && g.ac.test<.1);
    for(int i=0;i<22 && g.acView();++i)
    {
        if(upgrade) assert(p.Life.isolated && g.upgrade.phase==Stage::Test);
        else assert(!g.phone && !g.live());
        frame({});
    }
    assert(g.ac.tested() && !g.acView() && !g.operateAC(.1,{},&p.Life));
}
void connectNew()
{
    using namespace solar;
    for(int k=0;k<6;++k)
    {
        auto pOwner=std::make_unique<ASolarPawn>();
        auto& p=*pOwner;
        auto& g=p.Session;
        g.cfg=k<2?Build{Site::Garden,0,k?2:0,2}:k==2?Build{Site::Park,0,1,4}:
            k==3?Build{Site::Garden,0,18,4}:Build{Site::Tile,0,k==4?8:21,14};
        g.cfg.resetPose();
        g.freePlay=bool(k%2);
        g.paid=true;
        g.stage=solar::Stage::Work;
        g.step=Step::Link;
        for(int i=0;i<48 && g.linkView();++i)
        {
            assert(!g.acView() && !g.operateAC(.1,{}));
            assert(g.use(true,1.,true)==Result::Ok);
        }
        assert(g.step==Step::Check && g.links==g.routeCount());
        if(g.cfg.needsMeter())
        {
            for(int j=0;j<4;++j)
            {
                assert(!g.acView() && !g.operateAC(.1,{}));
                if(j==3) assert(!g.meterAction(2) && !g.acView());
                assert(g.meterAction(1));
            }
        }
        assert(g.acProfessional()==(k>=2));
        mate(p,g.freePlay);
        assert(g.live() && g.phone && g.step==Step::Monitor);
    }
}
void prepare(ASolarPawn& p,int unit,int funds=solar::baseBudget,int panels=2,int model=0,solar::Site site=solar::Site::Garden)
{
    auto& g=p.Session;
    g.cfg={site,model,unit,panels};
    g.cfg.resetPose();
    // Mirror Game::plan for an initial invoice, before simulating installation.
    assert(g.cfg.seedACLead());
    g.step=solar::Step::Finish;
    g.budgetCents=g.balanceCents=funds;
    assert(g.beginUpgrade());
    p.Life.begin(g.cfg,g.settledPolicy,2027,1,1,9.);
}
void animate(ASolarPawn& p,bool keyboard=false)
{
    const auto& u=p.Session.upgrade;
    const auto s=u.phase;
    const int link=u.links,paid=p.Session.balanceCents;
    const int task=p.UpgradeTask;
    const double duration=taskSeconds(s,u.offer,task);
    assert(duration>0.);
    if(s!=Stage::Delivery)
    {
        // The driver never continues through a work step. Even a long
        // idle frame must leave the carton or the next lead untouched.
        assert(handle(p,3600.,false,0,0,false,false,0));
        assert(!p.UpgradeT && u.phase==s && u.links==link && p.UpgradeTask==task);
        if(keyboard) enter(p);
        else press(p,action);
    }
    if(s==Stage::Delivery)
    {
        const auto hud=screen(p);
        assert(hud.controls.size()==1 && hud.controls.front().hit(skipTransport.center(),skipTransport.mid()));
        assert(hud.has(L"Lieferung überspringen   ·   Leertaste"));
        for(bool space:{false,true})
        {
            auto alt=std::make_unique<ASolarPawn>(p);
            alt->UpgradeT=space?.9999:0.;
            auto skip=[&](){
                return handle(*alt,20.,!space,skipTransport.center(),skipTransport.mid(),false,false,0,
                              false,0,false,false,false,false,false,space);
            };
            assert(skip() && skip()); // A double-click cannot open a carton.
            const auto& job=alt->Session.upgrade;
            assert(!alt->UpgradeError && !alt->UpgradeT && !alt->UpgradeTask && job.phase==Stage::Unpack);
            assert(job.orders==u.orders && job.links==link && alt->Session.balanceCents==paid);
            assert(!alt->Life.isolated && screen(*alt).has(L"Selbst auspacken    ·    Enter"));
        }
    }
    else assert(screen(p).controls.empty());
    // Click spam, escape and a lost frame must not skip animation or cables.
    assert(handle(p,3600.,true,action.center(),action.mid(),true,true,1));
    assert(p.UpgradeT>0. && p.UpgradeT<1. && u.phase==s);
    assert(std::abs(p.UpgradeT-.25/duration)<1.e-7);
    assert(screen(p).controls.size()==(s==Stage::Delivery?1u:0u));
    for(int frame=0;frame<100 && u.phase==s && u.links==link && p.UpgradeTask==task;++frame)
        assert(handle(p,.25,true,action.center(),action.mid(),true,true,-1));
    assert(!p.UpgradeError && p.UpgradeT==0. && p.AppView==6);
    assert(p.Session.balanceCents==paid && (u.phase!=s || u.links==link+1 || p.UpgradeTask==task+1));
    if(u.phase!=s) assert(!p.UpgradeTask);
}
void reviewPlan(ASolarPawn& p,bool keyboard=false)
{
    auto& g=p.Session;
    const int start=g.balanceCents;
    const int index=p.UpgradeChoice;
    assert(!p.UpgradePlan && !p.UpgradeConfirm && !g.panelPlanConfirmed());
    assert(screen(p).has(L"Standort planen  ·  Enter") && !screen(p).has(L"Zu zahlen"));
    assert(!g.orderUpgrade(index) && g.balanceCents==start);
    if(keyboard) enter(p); else press(p,action);
    assert(p.UpgradePlan==1 && !p.UpgradeConfirm && !g.panelPlanConfirmed());
    assert(screen(p).has(L"Angebot berechnen  ·  Enter") && !screen(p).has(L"Zu zahlen"));
    press(p,pay);
    assert(p.UpgradePlan==1 && !g.orderUpgrade(index) && g.balanceCents==start);
    if(keyboard) enter(p); else press(p,action);
    assert(p.UpgradePlan==2 && !p.UpgradeConfirm && g.panelPlanConfirmed());
    const auto quote=screen(p);
    const auto q=g.upgradeOffer(index);
    assert(quote.has(L"Zu zahlen") && quote.has(solarui::Sites[int(q.site)]));
    assert(quote.has(FString(L"Plus und Minus je   ")+solarui::Num(q.cableCm*.01,2)+L" m"));
    assert(quote.has(FString(L"Gesamtlänge   ")+solarui::Num(q.cableCm*.02,2)+L" m"));
    assert(quote.has(FString::Printf(L"Freie Modulplätze   ·   %d",q.spareInputs)));
    assert(quote.has(FString::Printf(L"PV-Reserve im Spiel   ·   %d Wp",q.spareWp)));
    press(p,pay);
    press(p,morePanels);
    assert(g.balanceCents==start && g.upgradeOffer(index)==q && !p.UpgradeConfirm);
}
// The AC tab occupies the same screen rows as the existing catalog. Its
// offer indices follow the previous last item, including the PV option.
int ordinaryCount(const solar::Game& g)
{
    const int n=g.upgradeCount();
    int i=0;
    while(i<n && !g.upgradeOffer(i).addAC()) ++i;
    assert(i<=9 && (n==i || n-i==solar::acStoreCount));
    for(int j=i;j<n;++j) assert(g.upgradeOffer(j).acStore==j-i);
    return i;
}
void compareQuote(const ASolarPawn& p,int cents);
// The mouse path in complete() advances the meter once before paying.
// All quoted wiring, coordinates and trade-in credit must stay unchanged.
solar::UpgradeOffer afterMeterPick(solar::UpgradeOffer offer)
{
    if(offer.commissionsMeter())
    {
        const int prior=solar::meterprice::exchange(offer).extra;
        offer.meterId=solar::meterchoice::next(offer.meterProfile(),-1,offer.proposedMeter());
        const int change=solar::meterprice::exchange(offer).extra-prior;
        offer.priceCents+=change;
        offer.dueCents+=change;
    }
    return offer;
}
void complete(ASolarPawn& p,int index,bool keyboard=false,bool expectRefusal=false)
{
    auto& g=p.Session;
    auto& u=g.upgrade;
    auto q=g.upgradeOffer(index);
    const int start=g.balanceCents,orders=u.orders;
    const bool branches=q.y2 || q.y3;
    const auto yPairs=FString(L"Y-Paare (+/−)   ")+solarbranch::pairs(q.y2,q.y3);
    assert(q.valid() && q.dueCents<=start);
    const auto target=q.extendAC()?FString(catalog::rackTitle(q.acStore)):FString::Printf(L"Gerät %d",q.station+1);
    if(q.addAC())
    {
        const int first=catalog::first(g,1);
        assert(first==ordinaryCount(g) && index==first+q.acStore);
        catalog::select(p,first);
        assert(screen(p).has(L"AC-Speicher ergänzen"));
        assert(screen(p).sidebarControls()==solar::acStoreCount+2);
        press(p,product(q.acStore));
    }
    else if(keyboard)
    {
        assert(p.UpgradeChoice==0);
        for(int i=0;i<index;++i) assert(handle(p,0.,false,0,0,false,false,1));
        assert(p.UpgradeChoice==index);
        press(p,product((index+1)%ordinaryCount(g)));
        press(p,product(index));
    }
    else press(p,product(index));
    assert(p.UpgradeChoice==index);
    if(q.commissionsMeter())
    {
        const auto initial=q.proposedMeter();
        if(!keyboard)
        {
            press(p,meterPick);
            q=g.upgradeOffer(index);
            assert(q.meterId==solar::meterchoice::next(q.meterProfile(),-1,initial));
        }
        else q.meterId=initial;
        assert(q.valid() && q.meterId!=solar::meterchoice::Id::Legacy);
        ASolarHUD detail;
        detail.HotX=meterPick.center();
        detail.HotY=meterPick.mid();
        detail.UpgradePanel(p);
        const auto choice=solar::meterchoice::evidence(q.unit,q.acStore,-1,q.proposedMeter());
        assert(detail.has(FString(solar::meterchoice::status(choice))));
        assert(detail.has(FString(solar::meterchoice::path(q.meterProfile(),-1,q.proposedMeter()))));
        if(q.meterProfile()==2)
            assert(detail.has(L"Shelly Pro 3EM-400") && detail.has(L"Shelly Pro 3EM-3CT63") &&
                   detail.has(L"Nicht kompatibel"));
    }
    if(q.addPanel()) reviewPlan(p,keyboard);
    const auto shopping=screen(p);
    assert(shopping.has(solarui::Euros(q.dueCents)));
    if(!q.panelCents) assert(!q.freightCents);
    assert(shopping.has(solarui::Euros(q.freightCents)));
    if(q.pair() && solar::maxDockPair(q.from,q.unit)) assert(shopping.has(L"Simulation · Dock-Firmware prüfen"));
    if(q.addAC())
    {
        assert(shopping.has(FString(solar::acStores[q.acStore].name)) && shopping.has(L"Smart Meter"));
        assert(shopping.has(L"Die PV-Kabel bleiben angeschlossen.") && !shopping.has(L"Altgerät   ·   50 %"));
        assert(shopping.has(g.cfg.dualHMS()?L"Beide Wechselrichter bleiben.":L"Dein Wechselrichter bleibt."));
        auto rack=g.cfg;
        rack.acStore=q.acStore;
        rack.acStoreOffset=q.acStoreOffset;
        const auto lead=rack.acStoreLead(rack.outletAnchor(),solar::retrofit::owns15(g,true));
        assert(!shopping.has(L"Standort wählen   ·   P") && !q.creditCents && lead.allowed());
        assert(q.cableCents==lead.cents && q.dueCents==solar::acStores[q.acStore].cents+lead.cents+q.meterCents());
        if(lead.state==solar::aclead::State::Unavailable)
            assert(shopping.has(FString(L"AC ")+solarui::Num(.01*lead.cm,2)+L" m · Keine fertige Leitung in dieser Länge"));
    }
    if(q.addPanel())
    {
        assert(q.panel==g.cfg.panel && q.watts==g.cfg.watts() && q.panels==g.cfg.count);
        assert(q.pallet() && q.connections()==q.quantity && q.beforeWh==q.afterWh);
        assert(q.kits==q.quantity && q.mountingCents>0 && q.quantity>=1 && q.quantity<=8);
        assert(q.freightCents==(q.panel==3?(q.quantity<8?7900:0):9900));
        assert(shopping.has(L"Solarmodule ergänzen"));
        const auto summary=FString::FromInt(q.quantity)+(q.quantity==1?L" Solarmodul":L" Solarmodule");
        assert(shopping.has(solarui::Modules[q.panel]) && shopping.has(summary+FString::Printf(L"  ·  +%d Wp",q.watts*q.quantity)));
        assert(shopping.has(FString::Printf(L"%d Wp   auf   %d Wp",q.panels*q.watts,(q.panels+q.quantity)*q.watts)));
        assert(shopping.has(q.kits==1?L"Montageset":L"Montagesets"));
        const auto mount=FString::Printf(L"%d × ",q.kits)+solarui::Mounts[int(q.site)];
        assert(shopping.has(mount));
        if(q.stones) assert(shopping.has(mount+FString::Printf(L"  ·  %d Ballaststeine",q.stones)));
        if(q.roofHooks) assert(shopping.has(mount+FString::Printf(L"  ·  %d Dachhaken",q.roofHooks)));
        assert(shopping.has(solarui::Euros(q.panelCents)) && shopping.has(solarui::Euros(q.mountingCents)));
        assert(shopping.has(solarui::Euros(q.cableCents-q.yCents)) && q.dueCents==q.panelCents+q.mountingCents+q.cableCents+q.freightCents);
        assert(shopping.has(L"Y-Paare (+ und −)")==branches);
        if(branches)
        {
            assert(shopping.has(yPairs) && shopping.has(solarui::Euros(q.yCents)));
            assert(shopping.has(solarbranch::notice(q.y3>0)) && !shopping.has(L"Im Spiel ausreichend"));
            const auto term=[](int n,int cents){return FString::Printf(L"%d × ",n)+solarui::Euros(cents);};
            const auto rates=q.y2 && q.y3?term(q.y2,990)+L"   +   "+term(q.y3,1490):
                q.y2?term(q.y2,990):term(q.y3,1490);
            assert(shopping.has(rates));
            compareQuote(p,q.dueCents);
        }
        assert(!shopping.has(L"Altgerät   ·   50 %"));
    }
    if(q.expansion() && q.newPacks()==1)
        assert(shopping.has(target+FString::Printf(L"  ·  Zusatzakku %d von %d",g.cfg.stationPacks(q.station)+1,q.maxPacks)));
    if(q.pair())
    {
        assert(shopping.has(q.newDock()?L"Zweites Hauptgerät":L"Drittes Hauptgerät"));
        assert(shopping.has(L"vorhanden")==!q.newDock());
        if(!q.newDock()) assert(q.connections()==1 && q.dueCents==solar::devicePrices[q.unit]+q.packCents());
    }
    press(p,action);
    assert(p.UpgradeConfirm && screen(p).controls.size()==3);
    if(q.commissionsMeter()) assert(screen(p).has(FString(solar::meterchoice::name(q.meterProfile(),q.meterId))));
    if(q.addPanel())
    {
        press(p,morePanels);
        press(p,fewerPanels);
        assert(handle(p,0.,false,0,0,false,false,0,false,1));
        assert(g.panelQuantity()==q.quantity && g.upgradeOffer(index)==q && p.UpgradeConfirm);
        assert(screen(p).has(solarui::Euros(q.mountingCents)));
        if(branches) assert(screen(p).has(yPairs) && screen(p).has(solarui::Euros(q.yCents)));
    }
    press(p,action);
    assert(!p.UpgradeConfirm && g.balanceCents==start);
    enter(p);
    escape(p);
    assert(p.AppView==6 && !p.UpgradeConfirm);
    if(keyboard)
    {
        enter(p);
        // The confirmation is bound to the reviewed device, even during key repeat.
        assert(handle(p,0.,false,0,0,false,false,1));
        assert(p.UpgradeChoice==index && p.UpgradeConfirm);
        enter(p);
    }
    else {press(p,action);press(p,pay);}
    if(expectRefusal)
    {
        assert(q.addPanel() && g.cfg.count==q.panels && p.UpgradeError && !p.UpgradeConfirm);
        assert(g.balanceCents==start && u.phase==Stage::Idle && u.orders==orders);
        assert(int(u.history.size())==orders && g.upgradeOffer(index)==q);
        auto next=g.cfg;
        assert(solar::retrofit::prepare(next,q));
        const auto connections=solar::pvplan::plan(next);
        assert(connections.unsafe());
        bool reason=false;
        for(int i=0;i<connections.groups;++i)
            reason|=connections.reason(i)==(next.huawei()?"unequalStrings":"shortCircuit");
        assert(reason);
        return;
    }
    assert(g.balanceCents==start-q.dueCents && u.offer==q && u.phase==Stage::Mail && u.orders==orders+1);
    assert(screen(p).has(L"1 neu"));
    if(q.addAC()) assert(screen(p).has(L"AC-Speicher mit Smart Meter") && !screen(p).has(L"Altgerät abnehmen"));
    if(q.addPanel())
    {
        const auto mail=screen(p);
        assert(mail.has(solarui::Modules[q.panel]) && mail.has(branches?yPairs:FString(L"Mit Kabeln und Steckern")));
        assert(mail.has(FString::Printf(L"%d × ",q.kits)+solarui::Mounts[int(q.site)]));
        assert(mail.has(L"Spedition mit Palette") && !mail.has(L"Altgerät abnehmen"));
    }
    if(q.pair() || q.expansion()) assert(screen(p).has(target));
    if(q.pair()) assert(screen(p).has(FString(q.dockName()))==q.newDock());
    escape(p);
    press(p,pay);
    assert(u.phase==Stage::Mail && p.AppView==6 && g.balanceCents==start-q.dueCents);
    enter(p);
    assert(u.phase==Stage::Delivery);
    if(q.pair() && !q.newDock() && !q.pallet()) assert(screen(p).has(L"Das Paket wird zugestellt."));
    animate(p,keyboard);
    assert(u.phase==Stage::Unpack);
    assert(screen(p).has(L"Selbst auspacken    ·    Enter"));
    if(q.addPanel()) assert(screen(p).has(FString::FromInt(q.quantity)+(q.quantity==1?
        L" Solarmodul und Zubehör prüfen.":L" Solarmodule und Zubehör prüfen.")));
    if(q.pair())
    {
        assert(screen(p).has(L"Beide Komponenten auspacken.")==q.newDock());
        assert(screen(p).has(L"Gewicht je Teil · ca.")==q.newDock());
    }
    animate(p,keyboard);
    assert(u.phase==Stage::Isolate);
    if(q.includesMeter()){
        assert(screen(p).has(L"Zum Montageort") && !p.UpgradeTask);
        animate(p,keyboard);
        assert(u.phase==Stage::Isolate && p.UpgradeTask==1 && !p.Life.isolated);
    }
    animate(p,keyboard);
    assert(p.Life.isolated);
    if(q.includesMeter())
    {
        assert(u.phase==Stage::Remove);
        for(int i=0;i<=q.panels;++i){
            assert(p.UpgradeTask==i && screen(p).has(L"Alte Kabel lösen"));
            animate(p,keyboard);
            assert(u.phase==Stage::Remove && p.Life.isolated && g.cfg.unit==q.from);
        }
        assert(screen(p).has(L"Altgerät abnehmen"));
        animate(p,keyboard);
    }
    assert(u.phase==Stage::Place);
    if(q.addPanel()) assert(screen(p).has(L"Montage bestätigen    ·    Enter"));
    if(q.expansion()) assert(screen(p).has(FString(L"Unter ")+target));
    if(q.pair()) assert(screen(p).has(target+L" aufstellen"));
    if(q.addAC()) assert(screen(p).has(L"Separater AC-Speicher"));
    animate(p,keyboard);
    if(q.addAC())
    {
        assert(u.phase==Stage::Place && screen(p).has(L"Zählerschrank") && q.connections()==1);
        animate(p,keyboard);
        assert(u.phase==Stage::Reconnect && screen(p).has(L"Eigener AC-Anschluss"));
    }
    if(q.includesMeter()){
        assert(u.phase==Stage::Place && screen(p).has(L"Smart Meter"));
        animate(p,keyboard);
        assert(u.phase==Stage::Place && screen(p).has(q.relocated?L"Kabelweg anpassen":L"Neue Kabel"));
        animate(p,keyboard);
    }
    for(int i=0;i<q.connections();++i)
    {
        assert(u.phase==Stage::Reconnect && u.links==i);
        if(q.addPanel())
        {
            const auto link=screen(p);
            auto next=g.cfg;
            assert(solar::retrofit::panelPreview(next,q));
            const int channel=solar::routing::channel(next,q.panelLinePort(i));
            const int ways=next.branchCount(channel);
            if(ways>1)
            {
                assert(link.has(FString::Printf(L"PV %d   ·   Y-Stecker %d auf 1",channel+1,ways)));
                assert(link.has(FString::Printf(L"Modul %d   ·   Y-Paar (+/−) am Feld",q.panels+i+1)));
                assert(link.has(solarbranch::notice(q.y3>0)));
            }
            else
            {
                assert(link.has(FString::Printf(L"Gerät %d",q.panelStation(i)+1)+
                    (g.cfg.stringInverter()?L"  ·  String ":L"  ·  Eingang ")+FString::FromInt(q.panelPort(i)+1)));
                assert(link.has(FString::Printf(L"Neue Leitung für Modul %d",q.panels+i+1)));
            }
            assert(g.cfg.count==q.panels && u.orders==orders+1 && g.balanceCents==start-q.dueCents);
        }
        if(q.pair())
        {
            assert(screen(p).has(FString::Printf(L"Gerät %d koppeln",q.newDock()?i+1:q.station+1)));
            assert(screen(p).has(L"Stecker anklicken oder E drücken."));
        }
        if(q.extendAC()) assert(screen(p).has(L"Eigener AC-Anschluss"));
        else if(q.expansion()) assert(screen(p).has(FString(q.newPacks()>1?L"Zusatzakkus mit ":L"Zusatzakku mit ")+target+L" verbinden"));
        animate(p,keyboard);
    }
    assert(u.phase==Stage::Test && g.cfg.storage()==q.beforeWh);
    if(q.commissionsMeter())
    {
        assert(g.acUpgrade() && g.acView() && p.Life.isolated && u.links==q.connections());
        if(q.addAC()) assert(screen(p).has(L"AC-Speicher   ·   Letzter Schritt"));
        enter(p); press(p,action);
        assert(g.acView() && !g.ac.slide && !p.UpgradeT);
        const auto balance=g.balanceCents;
        mate(p,keyboard || (index%2));
        assert(g.balanceCents==balance && g.smartPage==4 && int(u.history.size())==u.orders);
    }
    else
    {
        if(q.addPanel()) assert(g.cfg.count==q.panels && screen(p).has(L"PV-Leistung und Anschlüsse prüfen."));
        animate(p,keyboard);
    }
    assert(u.phase==Stage::Done && g.cfg.storage()==q.afterWh && !p.Life.isolated);
    assert(screen(p).has(L"Test bestanden"));
    if(q.commissionsMeter()) assert(g.cfg.meterId==q.meterId && g.cfg.validMeter());
    if(q.addAC()) assert(g.cfg.acStore==q.acStore && g.cfg.unit==q.from && screen(p).has(L"AC-Speicher und Smart Meter aktiv."));
    if(q.addPanel())
    {
        assert(g.cfg.count==q.panels+q.quantity && g.cfg.panel==q.panel && p.Life.currentBuild(g.cfg));
        assert(u.orders==orders+1 && int(u.history.size())==u.orders && u.history.back()==q);
        assert(screen(p).has(FString::Printf(L"%d Wp",g.cfg.count*q.watts)));
        assert(screen(p).has(FString::Printf(L"+%d Wp",q.watts*q.quantity)));
        if(branches) assert(screen(p).has(solarbranch::inputs(g.cfg)));
    }
    auto again=p;
    press(again,backTo);
    assert(again.AppView==6 && again.Session.upgrade.phase==Stage::Idle);
    press(again,backTo);
    assert(!again.AppView);
    if(q.pair()) assert(g.cfg.paired() && g.cfg.stationUnit(q.station)==q.unit && g.cfg.dock==q.dock);
    if(keyboard)
    {
        assert(handle(p,0.,false,0,0,false,false,0,true));
        assert(p.AppView==6 && !p.UpgradeChoice && u.phase==Stage::Idle);
        return;
    }
    enter(p);
    assert(u.phase==Stage::Idle && p.AppView==0 && g.balanceCents==start-q.dueCents);
}

int storageChoices(const solar::Game& g)
{
    const int n=ordinaryCount(g);
    return n-int(n>0 && g.upgradeOffer(n-1).addPanel());
}
void addModules()
{
    auto pOwner=std::make_unique<ASolarPawn>();
    auto& p=*pOwner;
    prepare(p,2);
    auto& g=p.Session;
    const auto& b=g.cfg;
    auto append=[&]()
    {
        const int n=ordinaryCount(g);
        assert(n>0 && g.upgradeOffer(n-1).addPanel());
        assert(screen(p).sidebarControls()==n+2+int(n==1 && g.panelLimit()>1)+int(g.upgradeOffer(0).includesMeter()));
        const int before=b.count;
        complete(p,n-1,true);
        assert(b.count==before+1 && !p.UpgradeConfirm && p.AppView==6);
    };
    auto head=[&]()
    {
        for(int i=0;i<g.upgradeCount();++i)
        {
            const auto q=g.upgradeOffer(i);
            if(q.pair() && q.unit==4) {complete(p,i,true);return;}
        }
        assert(false && "No additional head offered");
    };
    head();
    assert(screen(p).has(L"Gerät 3 ab 3 PV-Modulen"));
    append();
    assert(!screen(p).has(L"Gerät 3 ab 3 PV-Modulen") && g.upgradeCount()==7);
    head();
    assert(b.stationCount()==3 && g.upgradeCount()==7);
    append();
    assert(b.count==4 && g.upgradeCount()==7 && g.panelLimit()==4);
    assert(g.upgrade.orders==4 && b.stationCount()==3);
    assert(g.upgradeOffer(0).expansion());
    complete(p,0,true);
    assert(b.packs==1 && g.upgrade.orders==5 && b.count==4);

    // Alternate module types keep their own Wp, model and price. A free spot
    // stays visible even if the remaining balance is one cent too low.
    for(int model:{1,2})
    {
        p=std::move(*std::make_unique<ASolarPawn>());
        prepare(p,1,solar::baseBudget,2,model);
        const auto q=g.upgradeOffer(ordinaryCount(g)-1);
        assert(q.addPanel() && q.watts==(model==1?480:450));
        const int funds=g.receipt.total+q.dueCents-1;
        append();
        p=std::move(*std::make_unique<ASolarPawn>());
        prepare(p,1,funds,2,model);
        press(p,product(ordinaryCount(g)-1));
        reviewPlan(p);
        assert(screen(p).has(L"Guthaben reicht nicht") && screen(p).has(L"Solarmodule ergänzen"));
        enter(p);
        assert(!p.UpgradeConfirm && !g.upgrade.orders && b.count==2);
    }
    p=std::move(*std::make_unique<ASolarPawn>());
    prepare(p,0,solar::baseBudget,1,3,solar::Site::Fence);
    append();
    assert(b.watts()==250 && screen(p).has(L"Alle PV-Plätze belegt"));
    assert(g.upgrade.history.back().grams<40000 && g.upgrade.history.back().freightCents==7900);
    p=std::move(*std::make_unique<ASolarPawn>());
    prepare(p,8,solar::baseBudget,5);
    append();
    assert(b.stringInverter() && b.count==6);
    for(int unit:{2,4,16,18,19})
    {
        p=std::move(*std::make_unique<ASolarPawn>());
        prepare(p,unit,solar::baseBudget,4);
        append();
        assert(b.count==5 && b.originalSmallLot && b.unit==unit);
        assert(b.dualHMS()==(unit==18 || unit==19));
        assert(g.receipt.hasMeter()==!b.dualHMS() && b.needsMeter()==!b.dualHMS());
        if(b.dualHMS()) assert(storageChoices(g)==0);
    }
    for(int unit:{20,21})
    {
        p=std::move(*std::make_unique<ASolarPawn>());
        prepare(p,unit,solar::baseBudget,30,0,solar::Site::Flat);
        // 31 panels cannot form two equal-length pairs on an MB0.
        complete(p,ordinaryCount(g)-1,true,true);
        assert(b.count==30 && !g.upgrade.orders);
        p=std::move(*std::make_unique<ASolarPawn>());
        prepare(p,unit,solar::baseBudget,30,0,solar::Site::Flat);
        assert(g.setPanelQuantity(2));
        complete(p,ordinaryCount(g)-1,true);
        assert(b.count==32 && b.huawei() && b.count*b.watts()>b.acLimitW());
    }
    std::printf("PV panel OK: 7 rows, 4 module models, 3 stations, string inverter, budget and site limits\n");
}
void batchOrders()
{
    using solar::Site;
    auto adjust=[](ASolarPawn& p,int delta)
    {assert(handle(p,0.,false,0,0,false,false,0,false,delta));};
    for(auto site:{Site::Flat,Site::Tile})
    {
        auto baseOwner=std::make_unique<ASolarPawn>();
        auto& base=*baseOwner;
        prepare(base,15,solar::baseBudget,10,0,site);
        assert(base.Session.panelLimit()==8 && base.Session.upgradeCount()==1);
        for(int count=1;count<=8;++count)
        {
            auto p=base;
            auto& g=p.Session;
            const int balance=g.balanceCents;
            press(p,fewerPanels);
            assert(g.panelQuantity()==1);
            for(int i=1;i<count;++i)
            {
                if(i%2) press(p,morePanels);
                else adjust(p,1);
                assert(g.panelQuantity()==i+1);
            }
            if(count==8)
            {
                press(p,morePanels);
                assert(g.panelQuantity()==8 && screen(p).has(L"Maximal 8 Module pro Bestellung"));
            }
            if(count>1)
            {
                adjust(p,-1);
                assert(g.panelQuantity()==count-1);
                press(p,morePanels);
            }
            const auto q=g.upgradeOffer(0);
            assert(q==g.panelOffer(count) && q.quantity==count && q.kits==count);
            assert(q.site==site && (site==Site::Flat?q.stones==4*count:q.stones==0));
            assert(g.balanceCents==balance && !g.upgrade.orders && g.cfg.count==10);
            complete(p,0,count%2==0);
            assert(g.balanceCents==balance-q.dueCents && g.upgrade.orders==1 && g.cfg.count==10+count);
            assert(g.panelQuantity()==1);
        }
    }
    auto pOwner=std::make_unique<ASolarPawn>();
    auto& p=*pOwner;
    prepare(p,1);
    auto& g=p.Session;
    assert(g.panelLimit()==2);
    const int funds=g.receipt.total+g.panelOffer(2).dueCents-1;
    p=std::move(*std::make_unique<ASolarPawn>());
    prepare(p,1,funds);
    const int panelIndex=ordinaryCount(g)-1;
    press(p,product(panelIndex));
    press(p,morePanels);
    press(p,morePanels);
    assert(g.panelQuantity()==2 && screen(p).has(L"Danach sind alle PV-Eingänge belegt."));
    reviewPlan(p);
    assert(screen(p).has(L"Guthaben reicht nicht") && screen(p).has(solarui::Euros(1)));
    enter(p);
    assert(!p.UpgradeConfirm && !g.upgrade.orders);
    escape(p);
    assert(p.UpgradePlan==1 && !g.panelPlanConfirmed());
    press(p,fewerPanels);
    assert(g.panelQuantity()==1 && !screen(p).has(L"Guthaben reicht nicht"));
    escape(p);
    complete(p,panelIndex);
    std::printf("PV batch panel OK: 1-8 modules per order on flat and tiled roofs, one payment and test, 72 individual connections, budget recovery\n");
}
void branchOrders()
{
    for(int id:{2,4,16})
    {
        auto pOwner=std::make_unique<ASolarPawn>();
        auto& p=*pOwner;
        prepare(p,id,solar::baseBudget,4,0,solar::Site::Tile);
        auto& g=p.Session;
        assert(g.setPanelQuantity(4) && g.panelOffer(4).y2==4 && !g.panelOffer(4).y3);
        complete(p,g.upgradeCount()-1,true);
        assert(g.cfg.branchPairs(2)==4);
        if(id==2) continue;
        auto full=p;
        auto& next=full.Session;
        assert(next.setPanelQuantity(4));
        const auto all=next.panelOffer(4);
        assert(all.y2==0 && all.y3==4 && all.yCents==5960);
        const int before=next.balanceCents;
        complete(full,next.upgradeCount()-1,false,true);
        assert(next.cfg.count==8 && next.cfg.branchPairs(2)==4 && !next.cfg.branchPairs(3));
        assert(next.balanceCents==before && next.upgrade.history.size()==1);
        assert(next.upgrade.history[0].yCents==3960);
        const auto q=g.panelOffer(1);
        assert(!q.y2 && q.y3==1 && q.yCents==solar::yPairCents(3));
        complete(p,g.upgradeCount()-1,true,true);
        assert(g.cfg.branchPairs(2)==4 && !g.cfg.branchPairs(3));
    }
    auto mixedOwner=std::make_unique<ASolarPawn>();
    auto& mixed=*mixedOwner;
    prepare(mixed,4,solar::baseBudget,6,0,solar::Site::Tile);
    auto& g=mixed.Session;
    assert(g.setPanelQuantity(3) && g.panelOffer(3).y2==1 && g.panelOffer(3).y3==1);
    complete(mixed,g.upgradeCount()-1,false,true);
    assert(g.cfg.count==6 && !g.upgrade.orders);
    std::puts("Y-Stecker panel OK: 4 to 8 paid, short-circuit risk blocks 8 to 9, 8 to 12 and 6 to 9.");
}
void locationPlan()
{
    using solar::Site;
    auto pOwner=std::make_unique<ASolarPawn>();
    auto& p=*pOwner;
    prepare(p,1,solar::baseBudget,2,0,Site::Tile);
    auto& g=p.Session;
    const int initial=g.balanceCents;
    const int i=ordinaryCount(g)-1;
    const auto original=g.upgradeOffer(i);
    assert(original.site==Site::Tile && g.panelSiteAvailable(Site::Garden));
    press(p,product(i));
    press(p,action);
    assert(p.UpgradePlan==1 && !p.UpgradeConfirm);
    press(p,planSite(Site::Flat));
    assert(g.panelSite()==Site::Tile && !g.panelPlanConfirmed());
    press(p,planSite(Site::Garden));
    const auto garden=g.upgradeOffer(i);
    assert(garden.site==Site::Garden && garden.stones==4 && garden.cableCm!=original.cableCm);
    assert(g.cfg.site==Site::Tile && g.cfg.count==2 && !g.upgrade.orders);
    press(p,morePanels);
    assert(g.panelQuantity()==2);
    press(p,planSlot(1));
    assert(p.UpgradePanelSlot==1);
    assert(handle(p,0.,false,0,0,false,false,0,false,0,true));
    assert(!p.UpgradePanelSlot);
    press(p,planSlot(1));
    const auto initialPlan=g.upgradeOffer(i);
    for(auto button:{shiftUp,shiftDown,shiftLeft,shiftRight})
    {
        press(p,button);
        if(!p.UpgradeError) break;
        assert(initialPlan==g.upgradeOffer(i));
    }
    const auto moved=g.upgradeOffer(i);
    assert(!p.UpgradeError && moved.panelSlots[0]==initialPlan.panelSlots[0]);
    assert(moved.panelSlots[1]!=initialPlan.panelSlots[1]);
    press(p,alignPanels);
    assert(!p.UpgradeError && g.upgradeOffer(i)==initialPlan && g.panelSite()==Site::Garden);
    press(p,action);
    assert(p.UpgradePlan==2 && g.panelPlanConfirmed());
    assert(screen(p).has(L"Garten") && screen(p).has(L"2 × KSENG  /  55102"));
    press(p,backTo);
    assert(p.UpgradePlan==1 && !g.panelPlanConfirmed() && !g.orderUpgrade(i));
    assert(handle(p,0.,false,0,0,false,false,0,false,0,false,false,true));
    assert(g.panelSite()!=Site::Garden);
    press(p,planSite(Site::Garden));
    if(g.panelQuantity()==1) press(p,morePanels);
    press(p,backTo);
    assert(!p.UpgradePlan && p.AppView==6 && g.balanceCents==initial);
    complete(p,i);
    assert(g.cfg.count==4 && g.cfg.panelCountOn(Site::Garden)==2 && g.cfg.panelCountOn(Site::Tile)==2);
    assert(g.upgrade.orders==1 && g.balanceCents==initial-initialPlan.dueCents);
    std::printf("PV planning OK: tile to garden, per-module placement, reset, quote unlock, retained original roof and one payment\n");
}
int threeStations(int first,int second,int third)
{
    auto pOwner=std::make_unique<ASolarPawn>();
    auto& p=*pOwner;
    prepare(p,first,solar::baseBudget,3);
    auto& g=p.Session;
    const auto& b=g.cfg;
    const bool anker=first==2;
    auto purchase=[&](int station,int unit,int pack=-1)
    {
        const int n=g.upgradeCount();
        assert(n>0 && n<=7 && screen(p).sidebarControls()==n+2);
        for(int i=0;i<n;++i)
        {
            const auto q=g.upgradeOffer(i);
            if(q.addPanel() || q.station!=station || q.unit!=unit || q.pack!=pack) continue;
            complete(p,i,true);
            return;
        }
        assert(false && "Missing station-specific offer");
    };
    purchase(1,second);
    assert(storageChoices(g)==(anker?6:3));
    purchase(2,third);
    assert(b.stationCount()==3 && storageChoices(g)==(anker?6:3));
    const auto full=screen(p);
    assert(full.has(L"3 von 3 Hauptgeräten"));
    for(int s=0;s<3;++s)
    {
        const auto title=FString::Printf(L"Gerät %d  ·  ",s+1);
        if(anker)
        {
            assert(full.has(title+L"Anker SOLIX BP2700"));
            assert(full.has(title+L"Anker SOLIX BP5000"));
        }
        else assert(full.has(title+L"STREAM Akku 5000"));
    }
    for(int i=0;i<(anker?5:2);++i)
        for(int s:{2,0,1})
        {
            const int pack=anker?(s==1?1:2):5;
            const auto before=b;
            purchase(s,b.stationUnit(s),pack);
            assert(b.stationPack(s)==pack && b.stationPacks(s)==i+1);
            if(i+1==(anker?5:2) && g.upgradeCount()>0)
            {
                p.UpgradeSpot=s;
                const auto inspected=screen(p);
                assert(inspected.has(L"Hier passt kein weiterer Zusatzakku."));
                assert(inspected.has(L"Gesamtansicht  ·  Enter"));
                p.UpgradeSpot=-1;
            }
            for(int j=0;j<3;++j) if(s!=j)
                assert(b.stationPacks(j)==before.stationPacks(j) && b.stationPack(j)==before.stationPack(j));
        }
    assert(!storageChoices(g) && screen(p).has(L"Alle Batterieplätze sind belegt."));
    assert(screen(p).has(FString::Printf(L"%d Wh",int(b.storage()))));
    if(g.upgradeCount()) escape(p);
    else enter(p);
    assert(!p.AppView);
    return g.upgrade.orders;
}
void replacementPlan()
{
    using solar::Face;
    auto pOwner=std::make_unique<ASolarPawn>();
    auto& p=*pOwner;
    prepare(p,0);
    auto& g=p.Session;
    const auto original=g.cfg.unitAnchor();
    const auto initial=g.balanceCents;
    assert(screen(p).has(L"Standort wählen   ·   P"));
    press(p,placement::open);
    assert(p.UpgradePlan==placement::screen && g.replacement.active && screen(p).has(L"Bisheriger Standort möglich"));
    press(p,placement::surface(Face::OG));
    assert(g.replacement.draft.unitAnchor().face==Face::OG && screen(p).has(L"Neuer Standort möglich"));
    press(p,placement::reset);
    assert(g.replacement.draft.unitAnchor().face==original.face);
    press(p,placement::surface(Face::EG));
    escape(p);
    assert(!p.UpgradePlan && !g.replacement.active && !g.replacement.confirmed && !g.upgradeOffer(0).relocated);
    assert(handle(p,0.,false,0,0,false,false,0,false,0,false,false,false,true));
    assert(p.UpgradePlan==placement::screen);
    press(p,placement::surface(Face::EG));
    const placement::Map map(g.replacement.draft);
    auto move=[&](double x,double y,bool click)
    {
        assert(handle(p,0.,click,map.x(y),map.y(g.cfg.house().front+x),false,false,0,false,0,false,false,false,false,true));
        assert(p.UpgradeDragging && g.cfg.unitAnchor().face==original.face && g.balanceCents==initial);
    };
    move(672.,20.,true);
    assert(!g.replacement.valid && screen(p).has(L"Platz oder Kabelweg blockiert"));
    move(966.,470.,false);
    assert(!g.replacement.valid); // More than 15 m to the existing outlet.
    move(966.,-315.,false);
    assert(g.replacement.valid && screen(p).has(L"AC zum Anschluss"));
    press(p,placement::up);
    assert(std::abs(g.replacement.draft.unitAnchor().u-g.cfg.house().front-971.)<.01);
    const auto proposal=g.replacementQuote();
    assert(proposal.relocated && proposal.targetFace==Face::EG && proposal.cableCm>0. && proposal.acHalfMetres==30 && proposal.bought15());
    assert(proposal.dueCents==g.upgradeOffer(0).dueCents-g.upgradeOffer(0).cableCents+proposal.cableCents);
    enter(p);
    assert(!p.UpgradePlan && !p.UpgradeConfirm && g.replacement.confirmed && g.upgradeOffer(0)==proposal);
    assert(g.cfg.unitAnchor().face==original.face && g.balanceCents==initial && screen(p).has(L"Standort ändern   ·   P"));
    const auto reviewed=afterMeterPick(proposal);
    complete(p,0);
    assert(g.cfg.unitAnchor().face==Face::EG && g.balanceCents==initial-reviewed.dueCents);
    assert(g.upgrade.history.size()==1 && g.upgrade.history.back()==reviewed);
    assert(std::abs(g.cfg.unitAnchor().u-proposal.targetU)<.01 && std::abs(g.cfg.unitAnchor().v-proposal.targetV)<.01);

    auto tenantOwner=std::make_unique<ASolarPawn>();
    auto& tenant=*tenantOwner;
    prepare(tenant,0,solar::baseBudget,2,0,solar::Site::Balcony);
    press(tenant,placement::open);
    assert(screen(tenant).has(L"Balkon"));
    for(auto denied:{Face::EG,Face::Ground,Face::Roof,Face::Rear})
    {
        press(tenant,placement::surface(denied));
        assert(tenant.Session.replacement.draft.unitAnchor().face==Face::Terrace);
    }
    press(tenant,placement::surface(Face::OG));
    assert(tenant.Session.replacement.draft.unitAnchor().face==Face::OG && screen(tenant).has(L"Neuer Standort möglich"));
    escape(tenant);
}
void compareQuote(const ASolarPawn& p,int cents)
{
    const auto& g=p.Session;
    const int balance=g.balanceCents;
    const double stored=p.Life.stored;
    ASolarHUD review;
    review.comparing=true;
    review.UpgradeComparison(p);
    const auto& d=solarreturns::estimate.Change;
    assert(d.valid && g.balanceCents==balance && p.Life.stored==stored);
    assert(review.controls.size()==2 && review.has(L"3D-Vergleich   ·   L"));
    assert(review.has(L"Optimierung vergleichen"));
    // Column heads and card captions are tracked capitals since the s5 dashboard.
    assert(review.has(L"VORHER") && review.has(L"NACHHER") && review.has(L"DIFFERENZ"));
    assert(review.has(L"PV-Erzeugung") && review.has(L"Selbst verbraucht") && review.has(L"Gesparte Stromkosten"));
    assert(review.has((p.UpgradeConfirm || p.TigoConfirm)?L"Angebot prüfen":L"Zurück   ·   Esc"));
    assert(review.has(L"Jahresrendite gesamt") && review.has(L"AMORTISATION DER OPTIMIERUNG"));
    // Storage, self-sufficiency, CO2 and the payback of the whole installation, before and after.
    assert(review.has(L"Netzbezug") && review.has(L"Speicherkapazität") && review.has(L"Autarkie"));
    assert(review.has(L"CO2 vermieden") && review.has(L"Amortisation gesamt"));
    {
        const bool optimizer=p.AppView==4 || p.UpgradePlan==solarupgrade::catalog::tigo;
        const auto q=optimizer?solar::UpgradeOffer{}:g.upgradeOffer(p.UpgradeChoice);
        const double before=(optimizer?g.cfg.storage():double(q.beforeWh))*.001,after=(optimizer?g.cfg.storage():double(q.afterWh))*.001;
        assert(review.has(solarui::Num(before,2)+L" kWh") && review.has(solarui::Num(after,2)+L" kWh"));
        assert(d.prior.load>0. && d.planned.load>0.);
        assert(review.has(solarui::Num(100.*d.prior.used/d.prior.load,1)+L" %"));
    }
    if(p.UpgradePlan==2)
    {
        const auto q=g.upgradeOffer(p.UpgradeChoice);
        assert(review.has(L"Y-Paare (+ und −)")==bool(q.yCents));
        if(q.yCents) assert(review.has(solarbranch::pairs(q.y2,q.y3)) && review.has(solarui::Euros(q.yCents)));
    }
    assert(std::abs(d.cost-.01*cents)<.00001 && std::abs(d.net-(d.after-d.before-d.cost))<.00001);
    assert(std::abs(d.annual-d.planned.savings+d.prior.savings)<.00001);
    assert(std::abs(d.billDelta-d.billAfter+d.billBefore)<.00001);
    assert(d.prior.pv>0. && d.planned.pv>0.);
    const double paid=.01*g.receipt.total+.01*g.upgrade.spentCents;
    const double delta=100.*d.after/(paid+d.cost)-100.*d.before/paid;
    const auto points=FString(delta>=.005?L"+":L"")+solarui::Num(std::abs(delta)<.005?0.:delta,2)+L" %-Punkte";
    assert(review.has(points));
    std::printf("Comparison: %.2f EUR invested, %.2f -> %.2f EUR/year saved, ROI %+.2f pp, payback %.2f y\n",
                d.cost,d.before,d.after,delta,d.years);
}
// The overview groups every offer of the shop into the ways a household can
// change its system. Each open card leads to the matching offer, planner or
// Tigo list. Nothing is ordered and no offer index moves.
void waysOverview()
{
    using namespace solarupgrade;
    using solar::Site;
    int reached[ways::count]{},pages=0;
    struct Case { int unit,panels; Site site; };
    for(Case c:{Case{0,2,Site::Garden},Case{1,2,Site::Tile},Case{2,2,Site::Garden},Case{16,2,Site::Garden},
                Case{7,2,Site::Garden},Case{0,2,Site::Balcony},Case{8,10,Site::Flat},Case{4,6,Site::Tile}})
    {
        auto owner=std::make_unique<ASolarPawn>();
        auto& p=*owner;
        prepare(p,c.unit,solar::baseBudget,c.panels,0,c.site);
        const auto& g=p.Session;
        const int n=g.upgradeCount(),balance=g.balanceCents;
        p.UpgradeGuide=true;
        const auto page=screen(p);
        ++pages;
        assert(page.has(L"Optimieren") && page.has(L"Was möchtest du ändern?") && page.has(L"DEINE ANLAGE"));
        assert(page.has(L"Solarmodule ergänzen") && page.has(L"Weitere Fläche belegen") && page.has(L"Tigo-Optimierer"));
        const bool canSwap=ways::state(g,ways::Storage).exchange;
        assert(page.has(canSwap?L"Speicher tauschen":L"AC-Speicher ergänzen") && page.has(L"Zusatzakkus") &&
               page.has(L"ERZEUGUNG") && page.has(L"SPEICHER"));
        int open=0,sorted=0;
        for(int k=0;k<ways::count;++k)
        {
            const auto w=ways::state(g,k);
            open+=int(w.open);
            if(k==ways::MovePanel || k==ways::Balcony) continue;
            if(w.exchange)
            {
                assert(k==ways::Storage && w.choices<=9 && w.open==(w.choices>0));
                continue;
            }
            if(k!=ways::Surface && k!=ways::Shade) sorted+=w.choices;
            assert(w.open?k==ways::Shade || (w.offer>=0 && w.offer<n):k==ways::Shade || k==ways::Surface || k==ways::Modules || w.offer<0);
        }
        // Every offer belongs to exactly one way. One control per open card and the way back.
        assert(sorted==n && int(page.controls.size())==open+1);
        for(int k=0;k<ways::count;++k)
        {
            auto copy=std::make_unique<ASolarPawn>(p);
            auto& q=*copy;
            const auto w=ways::state(g,k);
            const auto r=ways::card(k);
            // Number keys and clicks reach the same card.
            const int picked=k%2?ways::input(q,false,0,0,false,k+1):ways::input(q,true,r.center(),r.mid(),false,0);
            if(!w.open)
            {
                assert(picked==-2 && q.UpgradeGuide && q.AppView==6);
                continue;
            }
            assert(picked==k && !q.UpgradeGuide && q.AppView==6 && !q.UpgradeConfirm);
            assert(q.Session.balanceCents==balance && !q.Session.upgrade.orders);
            if(k==ways::MovePanel)
            {
                assert(q.UpgradePlan==solar::movePanelScreen && q.UpgradeChoice==solar::moveOfferIndex);
                assert(screen(q).has(L"Modul versetzen"));
                press(q,turnLeft);
                const auto proposal=q.Session.panelMove.offer;
                screen(q);
                if(proposal.valid())
                {
                    assert(proposal.movesPanel());
                    press(q,action);
                    assert(q.UpgradeConfirm && screen(q).has(L"Kaufen & montieren"));
                    press(q,action);
                    assert(!q.UpgradeConfirm && q.Session.balanceCents==balance);
                }
                press(q,backTo);
                assert(q.UpgradeGuide && !q.UpgradePlan && !q.Session.panelMove.offer.valid());
            }
            else if(k!=ways::Shade && k!=ways::Balcony)
            {
                const auto offer=q.Session.upgradeOffer(q.UpgradeChoice);
                assert(offer.valid());
                if(k==ways::Modules) assert(offer.addPanel() && !q.UpgradePlan);
                if(k==ways::Surface)
                    assert(offer.addPanel() && q.UpgradePlan==1 && !q.UpgradeError &&
                           q.Session.panelSite()==w.site && w.site!=g.panelSite() && g.panelSiteAvailable(w.site));
                if(k==ways::Storage)
                {
                    assert(!q.UpgradePlan && (w.exchange?offer.replacesStorage():offer.addAC()));
                    if(w.exchange)
                    {
                        assert(q.Session.upgradeCount()==w.choices);
                        const auto shop=screen(q);
                        assert(shop.has(L"Speicher tauschen") && !shop.has(L"Altgerät   ·   50 %"));
                        for(int row=0;row<w.choices;++row)
                        {
                            press(q,product(row));
                            const auto choice=q.Session.upgradeOffer(q.UpgradeChoice);
                            assert(q.UpgradeChoice==row && choice.replacesStorage() && !choice.creditCents);
                            assert(screen(q).has(solarui::Euros(choice.dueCents)));
                        }
                    }
                }
                if(k==ways::Packs) assert(offer.expansion() && !q.UpgradePlan);
                if(k==ways::Device) assert(!offer.addPanel() && !offer.addAC() && !offer.expansion() && !q.UpgradePlan);
                screen(q);
            }
            ++reached[k];
        }
        // Outside the page the input is not consumed. Escape returns to the installation.
        auto idle=std::make_unique<ASolarPawn>(p);
        idle->UpgradeGuide=false;
        assert(ways::input(*idle,true,ways::card(0).center(),ways::card(0).mid(),false,0)==-2 && idle->AppView==6);
        auto leave=std::make_unique<ASolarPawn>(p);
        assert(ways::input(*leave,false,0,0,true,0)==-1 && !leave->AppView && !leave->UpgradeGuide);
        auto back=std::make_unique<ASolarPawn>(p);
        assert(ways::input(*back,true,catalog::back.center(),catalog::back.mid(),false,0)==-1 && !back->AppView);
    }
    for(int k=0;k<=ways::MovePanel;++k) assert(reached[k]>0);
    std::printf("Optimieren overview OK: %d systems, ways reached %d/%d/%d/%d/%d/%d (modules, AC storage, device, surface, packs, Tigo)\n",
                pages,reached[0],reached[1],reached[2],reached[3],reached[4],reached[5]);
}
void batteryBundles()
{
    using namespace solarupgrade::catalog;
    // Both purchasing paths must retain the selected battery count and the
    // corresponding single invoice through the full installation sequence.
    for(int mode=0;mode<4;++mode)
    {
        auto pOwner=std::make_unique<ASolarPawn>();
        auto& p=*pOwner;
        const int unit=mode==0?0:mode==3?16:2;
        prepare(p,unit,solar::baseBudget,2);
        auto& g=p.Session;
        const int category=mode==1?1:0;
        const int index=first(g,category);
        assert(index>=0 && screen(p).has(L"Tigo   ·   Modul wählen"));
        press(p,product(index));
        const auto initial=g.upgradeOffer(index);
        assert(initial.valid() && !initial.addPanel());
        const int type=mode==3?5:mode==1?initial.pack:2;
        if(mode==0 || mode==2) press(p,model(type));
        const int quantity=mode==3?2:3;
        press(p,amount(quantity));
        auto offer=g.upgradeOffer(index);
        assert(offer.newPack()==type && offer.newPacks()==quantity);
        assert(offer.packCents()==quantity*solar::storagePacks[type].cents);
        assert(offer.dueCents==initial.dueCents-initial.packCents()+offer.packCents()
            -initial.cableCents+offer.cableCents);
        assert(screen(p).has(solarui::Euros(offer.dueCents)));
        assert(screen(p).has(solarui::Euros(offer.packCents())));
        compareQuote(p,offer.dueCents);
        offer=afterMeterPick(offer);
        const int balance=g.balanceCents;
        complete(p,index);
        assert(g.cfg.stationPacks(offer.station)==quantity && g.cfg.stationPack(offer.station)==type);
        assert(g.balanceCents==balance-offer.dueCents && g.upgrade.history.size()==1 && g.upgrade.history.back()==offer);
    }
    auto pOwner=std::make_unique<ASolarPawn>();
    auto& p=*pOwner;
    prepare(p,8,solar::baseBudget,10,0,solar::Site::Flat);
    p.UpgradePlan=catalog::tigo;
    const auto t=p.Session.tigoQuote(p.Life,0);
    assert(t.ready());
    compareQuote(p,t.priceCents);
    p.TigoConfirm=true;
    compareQuote(p,t.priceCents);
    assert(p.TigoConfirm && !p.Session.upgrade.orders && !p.Session.cfg.optimized(0));
    p=std::move(*std::make_unique<ASolarPawn>());
    prepare(p,2);
    const int pv=first(p.Session,2);
    assert(pv>=0);
    press(p,product(pv));
    press(p,action);
    enter(p);
    assert(p.UpgradePlan==2 && p.Session.panelPlanConfirmed());
    compareQuote(p,p.Session.upgradeOffer(pv).dueCents);
    press(p,action);
    assert(p.UpgradeConfirm);
    compareQuote(p,p.Session.upgradeOffer(pv).dueCents);
    assert(p.UpgradeConfirm && !p.Session.upgrade.orders && p.Session.panelPlanConfirmed());
    escape(p);
    assert(!p.UpgradeConfirm && !p.Session.upgrade.orders);
    std::puts("Upgrade comparison: 4 battery orders, 1 Tigo selection and 1 PV layout; net investment, annual savings and ROI delta OK");
}
void libraryQuotes()
{
    using namespace solar;
    auto owner=std::make_unique<ASolarPawn>();
    auto& p=*owner;
    prepare(p,0);
    auto& g=p.Session;
    const int first=catalog::first(g,1),balance=g.balanceCents;
    const auto baseline=auxiliary::initial(g.cfg);
    assert(first>=0 && addon::initial(g.cfg,p.Library)==baseline);
    auto trial=[&](std::vector<std::string> tokens,int expected,int extra=0)
    {
        g.clearUpgradePacks();
        p.Library.restore(tokens,Career{});
        assert(p.Library.keys==tokens);
        p.UpgradeGuide=true;
        const auto page=screen(p);
        assert(ways::choose(p,ways::Storage));
        const auto q=g.upgradeOffer(p.UpgradeChoice);
        assert(q.addAC() && q.acStore==expected && q.extraPacks==extra && !p.UpgradeError);
        assert(page.has(solarui::Euros(q.dueCents)));
        assert(g.balanceCents==balance && !g.upgrade.orders && !p.UpgradeConfirm && g.cfg.acStore<0);
        screen(p);
        return q;
    };
    for(int id=0;id<acStoreCount;++id)
    {
        const auto q=trial({std::string(addon::storeKeys[id])},id);
        const auto choice=addon::initial(g.cfg,p.Library);
        assert(choice.store==id && !choice.quantity && q.afterWh==acStores[id].wh);
        auto b=g.cfg;
        b.sharedStore=3;
        assert(addon::initial(b,p.Library).store==3);
        b.sharedStore=-1;
        b.acStore=0;
        assert(addon::initial(b,p.Library).store<0);
    }
    for(int n=2;n<=4;++n)
    {
        const auto key="sf2400ac"+std::to_string(n);
        const auto q=trial({"streamac5000",key},1,n-1);
        assert(q.extraPack==addon::ab3000x && q.afterWh==2880*n && q.legacyACSet());
        assert(q.extraCents+acStores[1].cents==labModels[labIndex(key)].cents);
        assert(screen(p).has(FString::Printf(L"Zendure 2400 AC + %d × AB3000X",n)));
        assert(addon::initial(g.cfg,p.Library).store<0 && addon::kitShortcut(g,p.Library)==n);
        press(p,catalog::amount(0));
        catalog::openGroup(p,first);
        assert(!g.upgradeOffer(p.UpgradeChoice).extraPacks && g.balanceCents==balance && !g.upgrade.orders);
    }
    trial({"pack-9"},1);
    trial({"dock-1"},6);
    trial({"dock-1","streamac5000x3","streamac5000"},7);
    assert(addon::initial(g.cfg,p.Library).store==7);
    for(int n=0;n<=6;++n)
    {
        press(p,catalog::amount(n,6));
        const auto q=g.upgradeOffer(p.UpgradeChoice);
        assert(q.valid() && q.extraPacks==n && q.afterWh==(3+n)*5024);
        assert(g.balanceCents==balance && !g.upgrade.orders && screen(p).has(solarui::Euros(q.dueCents)));
    }
    trial({},0);
    trial({"pack-6","dock-0"},0);
    assert(addon::initial(g.cfg,p.Library)==baseline);
    auto extra=std::make_unique<ASolarPawn>();
    prepare(*extra,4);
    extra->Library.restore({"pack-2","dock-0"},Career{});
    assert(addon::initial(extra->Session.cfg,p.Library)==auxiliary::initial(extra->Session.cfg));
    assert(addon::initial(extra->Session.cfg,Selection{{"sf2400ac4"}})==auxiliary::initial(extra->Session.cfg));
    assert(ways::choose(*extra,ways::Packs) && extra->Session.upgradeOffer(extra->UpgradeChoice).pack==2);
    assert(ways::choose(*extra,ways::Device) && extra->Session.upgradeOffer(extra->UpgradeChoice).dock==0);
    assert(!extra->Session.upgrade.orders && extra->Session.cfg.unit==4 && !extra->Session.cfg.packs);
    std::puts("Library quotes OK: eight AC models, three multi-pack kits, 0-6 pack controls, Gateway, fallback, no purchases");
}
void acStorage()
{
    for(int id=0;id<solar::acStoreCount;++id)
    {
        auto pOwner=std::make_unique<ASolarPawn>();
        auto& p=*pOwner;
        const int unit=id==0?1:id==1?18:19;
        prepare(p,unit,solar::baseBudget,4);
        p.Session.cfg.mount={solar::Face::Ground,p.Session.cfg.house().front-65.,-460.};
        p.Life.begin(p.Session.cfg,p.Session.settledPolicy,2027,1,1,9.);
        auto& g=p.Session;
        const auto before=g.cfg;
        const int first=catalog::first(g,1),index=first+id;
        assert(first==ordinaryCount(g) && first>=0);
        if(unit==1)
        {
            assert(first==9);
            for(int j=0;j<first;++j)
            {
                press(p,product(j));
                assert(p.UpgradeChoice==j && g.upgradeOffer(j).includesMeter());
                assert(screen(p).sidebarControls()==first+3);
            }
        }
        catalog::select(p,first);
        press(p,product(id));
        const auto quote=g.upgradeOffer(index);
        assert(p.UpgradeChoice==index && quote.addAC() && quote.valid());
        assert(g.acStoreFits(index,&p.Life));
        if(id==solar::solarbankMaxAC)
        {
            const auto budget=g.balanceCents;
            for(int n:{5,2,0})
            {
                press(p,catalog::amount(n));
                const auto offer=g.upgradeOffer(index);
                assert(offer.valid() && offer.newPacks()==n && offer.afterWh==7000*(1+n));
                assert(n?offer.newPack()==solar::bp7000Pack:offer==quote);
                assert(offer.dueCents==148900+7390+n*126634 && !offer.creditCents && !offer.freightCents);
                assert(screen(p).has(solarui::Euros(offer.dueCents)));
                if(n) assert(screen(p).has(solarui::Euros(offer.packCents())));
                assert(g.balanceCents==budget && !g.upgrade.orders);
            }
        }
        compareQuote(p,quote.dueCents);
        assert(!p.UpgradeConfirm && g.upgrade.phase==Stage::Idle);
        complete(p,index,true);
        assert(g.cfg.unit==before.unit && g.cfg.count==before.count && g.cfg.wireLength()==before.wireLength());
        for(int i=0;i<before.count;++i)
        {
            const auto& a=before.lines[i];
            const auto& b=g.cfg.lines[i];
            assert(a.port==b.port && a.bends==b.bends && a.reverse==b.reverse && a.feed==b.feed);
            for(int j=0;j<a.bends;++j)
                assert(a.via[j].u==b.via[j].u && a.via[j].v==b.via[j].v && a.via[j].face==b.via[j].face);
        }
        const bool expandable=id!=4 && id!=5;
        assert((catalog::first(g,1)>=0)==expandable);
        assert((catalog::first(g,0)>=0)==(id==0 || id==6));
        assert(screen(p).has(FString(solar::acStores[id].name)));
        if(id==0 || id==6)
        {
            const int cash=g.balanceCents;
            p.Library.restore({"dock-1","streamac5000x3"},solar::Career{});
            assert(ways::choose(p,ways::Device));
            const auto add=g.upgradeOffer(p.UpgradeChoice);
            assert(add.streamACUpgrade() && add.acStore==7 && !add.commissionsMeter() && !add.replacesStorage());
            assert(add.quantity==(id==0?2:1) && add.streamACGateway()==(id==0));
            assert(add.dueCents==add.quantity*129900+(id==0?39900:0)+add.cableCents);
            assert(screen(p).has(catalog::acTitle(add)) && g.balanceCents==cash && g.cfg.acStore==id);
            assert(ways::choose(p,ways::Packs) && g.upgradeOffer(p.UpgradeChoice).pack==5);
            assert(ways::choose(p,ways::Storage) && g.upgradeOffer(p.UpgradeChoice).replacesStorage());
        }
        if(id==solar::solarbankMaxAC)
        {
            const auto meter=g.cfg.meterId;
            const int extension=catalog::first(g,1);
            assert(extension==0 && g.upgradeOffer(extension).extendAC());
            press(p,catalog::amount(2));
            assert(screen(p).has(solarui::Euros(253268)));
            press(p,catalog::amount(1));
            compareQuote(p,126634);
            complete(p,extension,true);
            assert(g.cfg.unit==before.unit && g.cfg.wireLength()==before.wireLength() && g.cfg.meterId==meter);
            assert(g.cfg.packs==1 && g.cfg.pack==solar::bp7000Pack && g.cfg.storage()==14000.);
            assert(g.upgrade.orders==2 && g.upgrade.spentCents==275534+7390);
            assert(screen(p).has(L"Max AC   ·   1 × BP7000"));
        }
    }
    auto blockedOwner=std::make_unique<ASolarPawn>();
    auto& blocked=*blockedOwner;
    prepare(blocked,0);
    auto& g=blocked.Session;
    const int first=catalog::first(g,1),balance=g.balanceCents;
    assert(first>=0);
    catalog::select(blocked,first);
    g.upgrade.acStoreOffset=0;
    assert(screen(blocked).has(L"Kein Platz neben dem Wechselrichter."));
    enter(blocked);
    assert(!blocked.UpgradeConfirm && !g.orderUpgrade(first,&blocked.Life) && g.balanceCents==balance);
    auto lowOwner=std::make_unique<ASolarPawn>();
    auto& low=*lowOwner;
    prepare(low,0,g.receipt.total+solar::acStores[0].cents-1);
    catalog::select(low,catalog::first(low.Session,1));
    assert(screen(low).has(L"Guthaben reicht nicht") && screen(low).has(solarui::Euros(1)));
    enter(low);
    assert(!low.UpgradeConfirm && !low.Session.upgrade.orders);
    std::puts("AC tab OK: 9 replacement rows, eight models, Max AC bundle and BP7000 upgrade, single and dual HMS, preserved DC routes, no space and one cent short");
}
void limits()
{
    auto pOwner=std::make_unique<ASolarPawn>();
    auto& p=*pOwner;
    prepare(p,0);
    assert(screen(p).has(L"Alle PV-Eingänge belegt"));
    const int n=p.Session.upgradeCount();
    assert(n==ordinaryCount(p.Session)+solar::acStoreCount);
    assert(handle(p,.1,false,0,0,false,false,-1) && p.UpgradeChoice==n-1);
    assert(handle(p,.1,false,0,0,false,false,1) && p.UpgradeChoice==0);
    assert(!handle(p,.1,true,720,420,false,false,0));
    escape(p);
    assert(!p.AppView && !handle(p,.1,false,0,0,true,false,0));
    auto lowOwner=std::make_unique<ASolarPawn>();
    auto& low=*lowOwner;
    prepare(low,0,p.Session.receipt.total);
    assert(!low.Session.balanceCents && screen(low).has(L"Guthaben reicht nicht"));
    enter(low);
    press(low,action);
    assert(!low.UpgradeConfirm && !low.Session.upgrade.orders);
    auto fresh=p;
    fresh.AppView=6;
    assert(fresh.Session.beginUpgrade(solar::Career{}));
    bool found=false;
    for(int i=0;i<n;++i) if(fresh.Session.upgradeOffer(i).unit==16)
    {
        found=true;
        press(fresh,product(i));
        assert(!screen(fresh).has(L"Gerät gesperrt") && !fresh.Session.upgradeOffer(i).locked);
        enter(fresh);
        assert(fresh.UpgradeConfirm && !fresh.Session.upgrade.orders);
        press(fresh,action);
        assert(!fresh.UpgradeConfirm && !fresh.Session.upgrade.orders);
    }
    assert(found);
    auto blockedOwner=std::make_unique<ASolarPawn>();
    auto& blocked=*blockedOwner;
    prepare(blocked,0);
    enter(blocked);
    enter(blocked);
    blocked.Life.active=false;
    enter(blocked);
    assert(blocked.UpgradeError && blocked.Session.upgrade.phase==Stage::Mail);
    blocked.Life.active=true;
    assert(handle(blocked,10.,false,0,0,false,false,0));
    assert(blocked.Session.upgrade.phase==Stage::Mail && screen(blocked).controls.size()==1);
    enter(blocked);
    assert(!blocked.UpgradeError && blocked.Session.upgrade.phase==Stage::Delivery);
}
}

int main()
{
    libraryQuotes();
    connectNew();
    waysOverview();
    limits();
    acStorage();
    replacementPlan();
    batteryBundles();
    addModules();
    batchOrders();
    branchOrders();
    locationPlan();
    int swaps=0,packs=0,pairs=0,panels=0,pallets=0,parcels=0,ac=0;
    for(int unit:{0,1,2,3,4,5,6,7,16,17})
    {
        auto baseOwner=std::make_unique<ASolarPawn>();
        auto& base=*baseOwner;
        prepare(base,unit);
        const int n=base.Session.upgradeCount();
        const int ordinary=ordinaryCount(base.Session);
        assert(screen(base).sidebarControls()==ordinary+2+int(base.Session.upgradeOffer(0).includesMeter()));
        for(int i=0;i<n;++i)
        {
            auto pOwner=std::make_unique<ASolarPawn>(base);
            auto& p=*pOwner;
            auto q=p.Session.upgradeOffer(i);
            ++(q.addAC()?ac:q.addPanel()?panels:q.pair()?pairs:q.expansion()?packs:swaps);
            ++(q.pallet()?pallets:parcels);
            complete(p,i);
            p.AppView=6;
            const auto after=screen(p);
            if(q.pair()) assert(after.has(q.dock==2?
                (p.Session.upgradeCount()?L"2 Geräte am Parallelkabel":L"Das Parallelkabel verbindet zwei Geräte."):
                p.Session.cfg.maxDocked()?L"2 Geräte am Power Dock":L"Gerät 3 ab 3 PV-Modulen"));
            if(p.Session.cfg.maxDocked()) assert(!after.has(L"Gerät 3 ab 3 PV-Modulen"));
        }
    }
    assert(swaps && packs && pairs && panels && pallets && parcels && ac==3*solar::acStoreCount);
    const int anker=threeStations(2,4,2),eco=threeStations(16,16,16);
    assert(anker==17 && eco==8);
    std::printf("Three-station panel OK: %d Anker and %d STREAM orders through full capacity\n",anker,eco);
    std::printf("Upgrade panel OK: %d swaps, %d add-ons, %d pairs, %d PV modules, %d pallets, %d parcels\n",
                swaps,packs,pairs,panels,pallets,parcels);
}
