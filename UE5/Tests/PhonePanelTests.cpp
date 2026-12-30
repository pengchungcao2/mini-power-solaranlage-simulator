#include "../Source/Solarwerk/SolarPhoneControls.h"
#include "../Source/Solarwerk/SolarTariffPlan.h"
#include "../Source/Solarwerk/SolarEconomics.h"
#include <cassert>
#include <cstdio>
#include <cwchar>
#include <string>

// Drive the actual phone renderer and dispatch. Record the text boxes, control
// areas and energy paths without requiring Unreal's fonts or GPU in the tests.
#define TEXT(S) L##S
using TCHAR=wchar_t;
using FLinearColor=int;
namespace FMath { constexpr float Min(float a,float b){return std::min(a,b);} }
struct FString
{
    std::wstring s;
    FString()=default;
    FString(const TCHAR* input):s(input) {}
    template<class... T> static FString Printf(const TCHAR* fmt,T... args)
    {
        TCHAR tmp[192];
        std::wstring format(fmt);
#ifndef _WIN32
        for(size_t p=0;(p=format.find(L"%s",p))!=std::wstring::npos;p+=3) format.insert(p+1,L"l");
#endif
        const int length=std::swprintf(tmp,192,format.c_str(),args...);
        assert(length>0 && length<192);
        return tmp;
    }
    static FString FromInt(int num) {return Printf(L"%d",num);}
    friend FString operator+(const FString& a,const FString& b){return (a.s+b.s).c_str();}
};
struct FVector2D
{
    double X,Y;
    FVector2D operator+(FVector2D b) const {return {X+b.X,Y+b.Y};}
    FVector2D operator-(FVector2D b) const {return {X-b.X,Y-b.Y};}
    FVector2D operator*(double k) const {return {X*k,Y*k};}
};
struct UTexture2D
{
    UTexture2D* Get(){return this;}
    explicit operator bool() const {return true;}
};
template<class T> T LoadObject(void*,const TCHAR*){return {};}
namespace solarfront
{
using Rect=solarphone::Area;
constexpr Rect appBack{95,93,42,42},policy{95,406,411,49},dismiss{95,697,412,45},appClock{95,500,411,89};
constexpr Rect answer(int i,bool park=false){return {95,(park?477.f:523.f)+55*i,412,47};}
}
enum class EKeys
{
    None,LeftMouseButton,Escape,BackSpace,Tab,A,M,S,One,Two,Three,Four,Enter,C,K,N,
    Left,Right,B,L,J,LeftShift,PageUp,PageDown,Up,Down
};
using FKey=EKeys;
struct APlayerController
{
    float x,y;
    bool WasInputKeyJustPressed(FKey k) const {return k==EKeys::LeftMouseButton;}
    bool IsInputKeyDown(FKey k) const {return WasInputKeyJustPressed(k);}
};
namespace solarrun
{
bool Pointer(APlayerController* c,float& x,float& y){x=c->x;y=c->y;return true;}
}
#include "../Source/Solarwerk/SolarPhoneInput.inl"
namespace solarui
{
struct FDarkSurface { ~FDarkSurface() {} };
int rgb(int hex,float=1.f){return hex;}
constexpr int Ink=0x071c2b,Teal=0x114443,Snow=0xf7fbff,Gold=0xffbf3f,Mint=0x67edc5;
constexpr int OnAccent=Ink;
constexpr int Panel=1,Edge=2,Soft=3,OnFill=4;
constexpr const TCHAR* Months[]={L"Jan",L"Feb",L"Mär",L"Apr",L"Mai",L"Jun",L"Jul",L"Aug",L"Sep",L"Okt",L"Nov",L"Dez"};
constexpr const TCHAR* Policies[]={L"Eigenverbrauch",L"Reserve",L"Direktversorgung"};
constexpr const TCHAR* Faults[]={L"Schatten auf der Modulfläche",L"Gateway offline",L"Temperaturwarnung",L"Schutzabschaltung"};
struct Model
{
    const TCHAR* operator[](int i) const
    {
        assert(i>=0 && i<solar::deviceCount);
        return i==16?L"EcoFlow STREAM 5000":L"Huawei SUN2000-15K-MB0 + LUNA2000-14-S1";
    }
} Units;
FString Num(double n,int digits=1)
{
    auto t=FString::Printf(L"%.*f",digits,n);
    std::replace(t.s.begin(),t.s.end(),L'.',L',');
    return t;
}
}
#include "SolarTestCity.h"
struct ASolarPawn
{
    solar::Game Session;
    solar::ShadeReadout ShadeResult;
    solar::Life Life;
    solarphone::State PhoneUI;
    bool Paused=false;
};
struct ASolarHUD
{
    using Area=solarphone::Area;
    UTexture2D FlowDay,FlowNight;
    float Unit=1.f,LeftMargin=0,TopMargin=0,HotX=-1.f,HotY=-1.f;
    int frames=0,wires=0,labels=0,DisplayLanguage=0;
    bool night=false;
    std::vector<Area> controls,boxes,rounded;
    std::vector<std::wstring> values;
    ASolarHUD* GetWorld(){return this;}
    double GetTimeSeconds() const {return .73;}
    static void bounds(Area r)
    {
        assert(r.x>=62 && r.y>=23 && r.w>=0 && r.h>=0 && r.x+r.w<=541 && r.y+r.h<=784);
    }
    static bool apart(Area a,Area r)
    {
        return a.x+a.w<=r.x || r.x+r.w<=a.x || a.y+a.h<=r.y || r.y+r.h<=a.y;
    }
    static void separate(std::vector<Area>& areas,Area r)
    {
        bounds(r);
        for(const auto a:areas) if(!apart(a,r))
        {
            std::fprintf(stderr,"Phone overlap: %.1f %.1f %.1f %.1f vs %.1f %.1f %.1f %.1f\n",
                a.x,a.y,a.w,a.h,r.x,r.y,r.w,r.h);
            assert(false);
        }
        areas.push_back(r);
    }
    void DrawTexture(UTexture2D* texture,float x,float y,float w,float h,int,int,int,int)
    {
        night=texture==&FlowNight;
        bounds({(x-LeftMargin)/Unit,(y-TopMargin)/Unit,w/Unit,h/Unit});
    }
    void Round(float x,float y,float w,float h,float,int)
    {
        bounds({x,y,w,h});
        rounded.push_back({x,y,w,h});
    }
    void HandsetStatus(float right,float mid,float size,int,int,bool wifi,float charge)
    {
        // SolarHUD.cpp: antenna bars, optional wifi arcs and battery.
        const float width=(1.89f+.45f+.98f+(wifi?1.47f:0.f))*size;
        assert(charge>=0 && charge<=1);
        separate(boxes,{right-width,mid-.54f*size,width,.96f*size});
    }
    void Box(float x,float y,float w,float h,int){bounds({x,y,w,h});}
    void Line(float x,float y,float xx,float yy,float thick,int)
    {
        bounds({x,y,0,0});bounds({xx,yy,0,0});
        if(thick==2.7f) ++wires;
    }
    void Hover(float x,float y,float w,float h,float){separate(controls,{x,y,w,h});}
    void Arrow(float x,float y,float radius,int,bool=false){bounds({x-radius,y-radius,2*radius,2*radius});}
    void Typeface(float x,float y,const FString& text,float h,int,float w,bool center,int)
    {
        const bool stamp=x==420 && y==49 && h==13.5f && w==64 && center;
        assert(!text.s.empty() && (stamp || h>=14) && w>0);
        separate(boxes,{center?x-w*.5f:x,y,w,h});
        values.push_back(text.s);
        ++labels;
    }
    void DrawFace(float x,float y,const FString& text,float h,int color,float w,bool center,int weight)
    {
        Typeface(x,y,text,h,color,w,center,weight);
    }
    void Label(float x,float y,const FString& text,float h,int color,float w,bool center=false)
    {
        Typeface(x,y,text,h,color,w,center,h>=22?1:0);
    }
    bool has(const std::wstring& label) const
    {
        for(const auto& s:values) if(s.find(label)!=s.npos) return true;
        return false;
    }
    bool button(Area hit) const
    {
        for(const auto a:controls) if(a.hit(hit.center(),hit.mid())) return true;
        return false;
    }
    // Buttons may contain their own caption, never a partial line from an
    // adjacent reading. Hover and input must use the exact same rectangle.
    void powerKey(Area key) const
    {
        assert(std::any_of(controls.begin(),controls.end(),[&](Area a){
            return a.x==key.x && a.y==key.y && a.w==key.w && a.h==key.h;
        }));
        int captions=0;
        for(const auto a:boxes)
        {
            if(apart(a,key)) continue;
            assert(a.x>=key.x && a.x+a.w<=key.x+key.w && a.y>=key.y && a.y+a.h<=key.y+key.h);
            ++captions;
        }
        assert(captions>0);
    }
    void powerSlider(int index,float fraction) const
    {
        const auto track=solarphone::powerTrack(index);
        const float x=track.x+fraction*track.w;
        const auto shape=[&](Area expected){
            assert(std::any_of(rounded.begin(),rounded.end(),[&](Area a){
                return std::abs(a.x-expected.x)<.01f && a.y==expected.y && a.w==expected.w && a.h==expected.h;
            }));
            for(const auto a:boxes) assert(apart(a,expected));
        };
        shape({track.x,track.mid()-3,track.w,6});
        shape({x-11,track.mid()-11,22,22});
    }
    void Phone(const ASolarPawn& pawn);
    void FlowDiagram(const ASolarPawn& pawn,bool offline);
    void FlowPlot(const ASolarPawn& pawn);
    void frame(const ASolarPawn& p)
    {
        controls.clear();boxes.clear();values.clear();rounded.clear();wires=0;
        Phone(p); ++frames;
        assert(button(solarfront::dismiss));
        if(p.PhoneUI.page==1 && !p.PhoneUI.power.visible &&
           (p.Life.active?solarphone::canAdjust(p.Session,p.Life):p.Session.finished() && p.Session.cfg.totalStorage()>0.))
            powerKey(solarphone::powerButton);
    }
};
#include "../Source/Solarwerk/SolarPhonePanel.inl"

namespace solarreturns
{
// The frame chooses when to request a forecast. Keep its observed ready
// state deterministic here while using the production annual calculation.
bool waiting=false;
double annual=0.;
const solar::gridcharge::Comparison* GridYear(const ASolarPawn& p)
{
    assert(p.PhoneUI.canCompare(p.Session,&p.Life));
    if(waiting) return nullptr;
    static solar::gridcharge::Comparison result;
    if(p.Session.cfg.powerDock())
    {
        const auto year=solar::tariff::annual(p.Session.cfg,p.Life,solar::tariff::Plan::Awattar,p.PhoneUI.interval);
        assert(year.valid && year.supported);
        result={};
        result.valid=true;
        result.count=solar::tariff::strategyCount;
        result.window=p.PhoneUI.interval;
        for(int i=0;i<result.count;++i) result.rows[i]=year.rows[i].energy;
        assert(result.rows[2].gridChargeKWh>0.);
    }
    else result=solar::gridcharge::annual(p.Session.cfg,p.Life,p.PhoneUI.interval);
    return &result;
}
FString PhoneSavings(const ASolarPawn& p)
{
    assert(solarphone::canAdjust(p.Session,p.Life));
    if(waiting) return L"Berechnung …";
    static solar::economics::Cache model;
    const auto r=model.live(p.Session,p.Session.settledPolicy,p.Life);
    if(!r.valid) return L"Nicht verfügbar";
    annual=r.annual;
    return solarui::Num(r.annual,2)+L" €";
}
}

static void powerGestures(ASolarPawn& p,ASolarHUD& h)
{
    using namespace solarphone;
    auto& ui=p.PhoneUI;
    auto& g=p.Session;
    auto& l=p.Life;
    solar::powercontrol::set(0,0,false);
    auto point=[&](float x,float y)
    {
        APlayerController c{x,y};
        h.HotX=x;h.HotY=y;
        assert(input(ui,g,&l,&c)==Destination::Stay);
        h.frame(p);
    };
    auto tap=[&](Area a){h.powerKey(a); point(a.center(),a.mid());};
    for(bool dock:{false,true})
    {
        g.cfg={solar::Site::Garden,0,dock?2:16,4};
        if(dock){g.cfg.peer=2;g.cfg.dock=0;}
        l.begin(g.cfg,solar::Policy::Self,2028,7,1,12.);
        ui.open();ui.select(1);
        h.frame(p);
        assert(h.has(L"Leistung · 4"));
        tap(powerButton);
        assert(ui.power.visible && h.has(L"Ladeleistung") && h.has(L"Entladeleistung") && h.has(L"Automatisch"));
        assert(h.button(powerDock)==dock);
        h.powerSlider(0,1);h.powerSlider(1,1);
        const auto in=powerTrack(0),out=powerTrack(1);
        point(in.x,in.mid());
        assert(ui.power.limit[0]==200 && !ui.power.limit[1]);
        h.powerSlider(0,0);h.powerSlider(1,1);
        point(out.x,out.mid());
        assert(ui.power.limit[1]==200 && !h.has(L"Automatisch"));
        h.powerSlider(0,0);h.powerSlider(1,0);
        tap(powerCancel);
        assert(!ui.power.visible && !solar::powercontrol::input() && !solar::powercontrol::output());
        tap(savings);
        assert(ui.compareGrid && h.has(dock?L"aWATTar 2025":L"Spotmarkt 2025"));
        assert(h.has(L"Bruttopreise")==dock && h.has(L"Intelligent · abends")!=dock);
        tap(powerButton);
        if(dock)
        {
            assert(h.has(L"2400 W") && !ui.power.dock);
            tap(powerDock);assert(ui.power.dock && !solar::powercontrol::tariffDock());
            point(in.center(),in.mid());
            h.powerSlider(0,.5f);assert(h.has(L"1300 W"));
        }
        tap(powerApply);
        assert(!ui.power.visible && ui.compareGrid && solar::powercontrol::tariffDock()==dock);
        if(dock) assert(solar::powercontrol::input()==1300 && g.cfg.acLimitW()==800.);
        tap(powerButton);tap(powerReset);tap(powerApply);
        assert(!solar::powercontrol::tariffDock() && !solar::powercontrol::input());
        assert(l.trigger(solar::Fault::Trip));
        h.frame(p);
        assert(!h.button(powerButton) && !h.has(L"Leistung · 4"));
    }
    std::puts("Phone HUD power: real click targets, both slider thumbs, tariff replay, reset/cancel/apply, outage OK");
}

static void historyGestures(ASolarPawn& p,ASolarHUD& h)
{
    using namespace solarphone;
    using namespace solar;
    auto& l=p.Life;
    auto& g=p.Session;
    auto& ui=p.PhoneUI;
    ui.open();
    l.begin(g.cfg,g.settledPolicy,2028,2,28,21.);
    l.autoEvents=false;
    l.advance(g.cfg,g.settledPolicy,30.);
    assert(l.running && l.month==3 && l.day==1 && l.recent.count==2);
    auto point=[&](float x,bool press,bool held,float y=570.f)
    {
        const auto dest=ui.pointer(g,&l,press,held,x,y,solarfront::appClock,false);
        assert(dest==Destination::Stay);
        h.HotX=x;h.HotY=y;
        h.frame(p);
    };
    const auto yesterday=l.reading(1);
    ui.period=1;
    point(409,true,true);
    assert(ui.trend.index==1 && ui.trend.count==3 && h.has(L"29.02.2028"));
    assert(h.has(L"Ertrag  "+solarui::Num(yesterday.pv,2).s+L" kWh"));
    assert(h.has(L"Eigennutzung  "+solarui::Num(yesterday.used,2).s+L" kWh"));
    assert(h.has(L"Gespart  "+solarui::Num(yesterday.savings,2).s+L" €"));
    // Advance the actual game beyond all 30 records during the same hold.
    l.advance(g.cfg,g.settledPolicy,35.*24.);
    assert(l.running && l.month==4 && l.recent.count==29);
    point(409,false,true);
    assert(h.has(L"29.02.2028") && h.has(L"Gespart  "+solarui::Num(yesterday.savings,2).s+L" €"));
    point(355,false,true);assert(h.has(L"28.02.2028") && ui.trend.index==2);
    point(-40,false,true);assert(ui.trend.index==6 && h.has(L"fehlen Aufzeichnungen") && !h.has(L"Gespart"));
    point(1000,false,true);assert(ui.trend.index==0 && h.has(L"01.03.2028"));
    point(409,false,false);
    assert(!ui.trend.active() && h.has(L"7 von 7 Tagen") && !h.has(L"Gespart"));
    for(int range:{1,2})
    {
        ui.period=range;
        const int days=windowDays(range);
        for(int i=0;i<days;++i)
        {
            // Round to the real pixel grid of a 960-wide display.
            const float x=std::round(dayCenter(i,days)*2.f/3.f)*1.5f;
            point(x,i==0,true);
            assert(ui.trend.index==i && ui.trend.count==days);
            assert(h.has(L"Gespart  "+solarui::Num(l.reading(i).savings,2).s+L" €"));
        }
        point(0,false,false);
        assert(!ui.trend.active() && h.has(L"Halten & ziehen"));
    }
    point(472,true,true);assert(ui.trend.index==1);
    point(459,false,true);assert(ui.trend.index==2);
    assert(l.trigger(Fault::Offline));
    h.frame(p);
    assert(!h.has(L"Gespart") && h.has(L"Keine aktuellen Daten") && !h.button(history));
    point(472,false,true);assert(!ui.trend.active());
    point(472,true,true);assert(!ui.trend.active() && !h.has(L"kWh"));
    l.begin(g.cfg,g.settledPolicy,2027,1,1,12.);
    point(472,true,true);assert(h.has(L"31.12.2026") && h.has(L"fehlen Aufzeichnungen") && !h.has(L"Gespart"));
    point(472,false,false);assert(h.has(L"1 von 30 Tagen"));
}

static void backupEstimates(ASolarPawn& p,ASolarHUD& h)
{
    using namespace solarphone;
    using namespace solar;
    using solarui::BackupDuration;
    assert(BackupDuration(0.).s==L"0 min" && BackupDuration(.6).s==L"< 1 min");
    assert(BackupDuration(42.4).s==L"ca. 42 min" && BackupDuration(59.7).s==L"ca. 1 h");
    assert(BackupDuration(127.).s==L"ca. 2 h 07 min" && BackupDuration(7200.).s==L"ca. 120 h");
    auto& l=p.Life;
    auto& g=p.Session;
    auto& ui=p.PhoneUI;
    l.begin(g.cfg,g.settledPolicy,2028,7,1,2.);
    l.autoEvents=false;
    const auto cap=g.cfg.storage();
    ui.open();ui.select(1);
    // The live model starts empty. Presetting 90% does not add charge.
    assert(ui.reserve(g,l,90) && l.load>0. && !l.overloaded());
    h.frame(p);assert(h.has(L"0 min") && h.has(L"Schutzgrenze 10 %"));
    l.stored=.6*cap;
    l.advance(g.cfg,g.settledPolicy,0.);
    // Idle storage draws power from the grid. A switch between discharging
    // and holding the reserve can therefore change the load in this preview.
    const auto duration=[&](){return BackupDuration(l.minutesLeft()).s;};
    const double settled=l.total.euro();
    assert(l.minutesLeft()>1.);
    for(int reserve:{10,40,90})
    {
        assert(ui.reserve(g,l,reserve));h.frame(p);
        assert(h.has(duration()) && h.has(L"Ohne PV") && h.has(L"Notstrom bei"));
        assert(h.has(L"Ersparnis pro Jahr") && l.stored==.6*cap && l.total.euro()==settled);
    }
    for(int modeIndex:{0,2})
    {
        assert(ui.setMode(g,&l,modeIndex));h.frame(p);
        assert(h.has(duration()) && h.has(L"Ohne PV") && l.stored==.6*cap && l.total.euro()==settled);
    }
    // Editing the fixture's instantaneous load exercises the unsupported,
    // overloaded and exact-limit states without changing the simulation.
    l.load=0.;h.frame(p);assert(h.has(L"Keine Last") && !h.has(L"ca. "));
    l.load=l.backupW()+.2;h.frame(p);
    assert(h.has(L"Überlast") && h.has(L"bei > 800 W") && h.has(L"Grenze 800 W") && !h.has(L"ca. "));
    l.load=l.backupW();h.frame(p);
    assert(!h.has(L"Überlast") && h.has(BackupDuration(l.minutesLeft()).s));
    l.stored=.1*cap;h.frame(p);assert(h.has(L"0 min") && !h.has(L"ca. "));
    l.isolated=true;h.frame(p);
    assert(h.has(L"Speicher getrennt") && !h.button(slider) && !h.has(L"ca. ") && !h.has(L"Ersparnis pro Jahr"));
    l.isolated=false;
    l.stored=.6*cap;
    assert(l.trigger(Fault::Trip));h.frame(p);
    assert(h.has(L"Notstrom ist ausgeschaltet") && !h.has(L"ca. ") && h.button(action));
    assert(l.toggleBackup());h.frame(p);
    assert(h.has(duration()) && h.has(L"Ohne PV bis 10 %") && h.button(action));
    l.load=l.backupW()+1.;h.frame(p);assert(h.has(L"Überlast") && !h.has(L"ca. "));
    l.load=0.;h.frame(p);assert(h.has(L"Keine Last") && !h.has(L"ca. "));
    l.begin(g.cfg,g.settledPolicy,2028,7,1,2.);
    assert(l.trigger(Fault::Offline));h.frame(p);
    assert(h.has(L"offline nicht verfügbar") && !h.has(L"ca. ") && !h.has(L"Notstrom bei"));
    assert(l.trigger(Fault::Trip) && l.toggleBackup());h.frame(p);
    assert(h.has(L"offline nicht verfügbar") && !h.has(L"ca. ") && h.button(action));
}

int main()
{
    using namespace solarphone;
    using namespace solar;
    ASolarPawn p;
    auto& g=p.Session;
    auto& l=p.Life;
    auto& ui=p.PhoneUI;
    ASolarHUD h;
    g.cfg={Site::Garden,0,16,4};
    {
        const auto before=g.meter;
        g.meter.charge=100.;
        g.meter.discharge=0.;
        ASolarHUD german,local;
        german.FlowDiagram(p,false);
        local.DisplayLanguage=1;
        local.FlowDiagram(p,false);
        assert(german.has(L"Laden") && local.has(L"Batterieladung") && !local.has(L"Laden"));
        g.meter=before;
    }
    g.budgetCents=g.balanceCents=baseBudget;
    g.plan(true);
    assert(g.reviewOrder() && g.approveOrder());
    g.stage=Stage::Work; g.step=Step::Monitor; g.phone=true;
    const auto question=g.fault;
    for(int f=0;f<4;++f)
    {
        g.fault=Fault(f); h.frame(p);
        assert(h.has(solarui::Faults[f]) && !h.has(L"Übersicht"));
        for(int i=0;i<3;++i) assert(h.button(solarfront::answer(i)));
    }
    {
        g.fault=Fault::Shade;
        const auto initial=g.meter;
        const auto money=g.balanceCents;
        auto& comparison=p.ShadeResult;
        comparison.show(g.cfg,g.meter);
        h.frame(p);
        assert(h.has(L"Schatten gewichen") && h.has(L"Vorher") && h.has(L"Nachher") && h.has(L"Zur Bilanz"));
        assert(h.has(L"Tagesertrag") && h.has(L"Juni") && !h.button(solarfront::answer(0)));
        assert(comparison.afterW()>comparison.beforeW && comparison.afterKWh>comparison.beforeKWh);
        assert(g.meter.hour==initial.hour && g.meter.stored==initial.stored && g.meter.total==initial.total);
        assert(g.step==Step::Monitor && g.balanceCents==money);
        auto midnight=initial;
        midnight.hour=0.;
        comparison.show(g.cfg,midnight);
        assert(comparison.beforeW==0. && comparison.afterW()==0. && comparison.afterKWh>comparison.beforeKWh);
        comparison={};
    }
    g.fault=question;
    // The operating park has its own HUD and input test in ParkPanelTests.
    assert(g.reply(g.requiredReply())==Result::Ok && g.finished());
    auto click=[&](Area a)
    {
        h.HotX=a.center();h.HotY=a.mid();
        const auto dest=ui.pointer(g,l.active?&l:nullptr,true,false,h.HotX,h.HotY,solarfront::appClock,
                                   solarfront::policy.hit(h.HotX,h.HotY));
        if(!l.active) g.review.display(g.cfg,g.meter);
        h.frame(p);
        return dest;
    };
    click(solarfront::appClock);
    assert(h.has(L"Mustertag") && h.has(L"Tagesertrag") && h.has(L"12:00") && !h.night);
    click(solarfront::policy);
    assert(h.has(L"Wertung") && h.button(action));
    click(mode(1));
    assert(h.has(L"80 bis 100 %") && h.has(L"weiterspielen"));
    click(status);
    assert(h.has(L"Sonnenlauf") && click(action)==Destination::Sun);
    l.begin(g.cfg,g.settledPolicy,2028,6,6,9.);
    l.autoEvents=false;
    l.advance(g.cfg,g.settledPolicy,3.);
    ui.open();
    h.frame(p);
    assert(l.pv>0 && h.wires>0 && h.has(L"Solarertrag") && h.has(L"06.06.2028"));
    assert(h.has(FString::Printf(L"%.0f W",l.pv).s));
    click(solarphone::pause); assert(h.has(L"Weiter") && !l.running);
    click(period(3));assert(h.has(solarui::Num(l.total.pv,2).s));
    click(period(1));assert(h.has(L"1 von 7 Tagen") && h.has(solarui::Num(l.today.pv,2).s));
    l.advance(g.cfg,g.settledPolicy,24.*3.);
    click(period(2));assert(h.has(L"4 von 30 Tagen") && h.has(solarui::Num(l.total.pv,2).s));
    l.advance(g.cfg,g.settledPolicy,24.*31.);
    assert(l.month==7);
    for(int idx:{1,2})
    {
        const int n=idx==1?7:30;
        double total=0.,used=0.;
        for(int i=0;i<n;++i){total+=l.reading(i).pv; used+=l.reading(i).used;}
        click(period(idx));
        assert(h.has(idx==1?L"7 von 7 Tagen":L"30 von 30 Tagen"));
        assert(h.has(solarui::Num(total,2).s) && h.has(solarui::Num(used,2).s));
    }
    click(nav(1));
    assert(h.button(slider) && h.has(L"10 bis 100 %") && h.has(L"Vorgabe  80 %"));
    const double own=solarreturns::annual;
    assert(own>0 && h.has(L"Netzladen vergleichen") && h.has(solarui::Num(own,2).s) && h.button(savings));
    const double chargeBefore=l.stored;
    solarreturns::waiting=true;
    click(savings);
    assert(ui.compareGrid && h.has(L"Berechnung") && !h.has(L"€"));
    solarreturns::waiting=false;
    click(mode(2));
    assert(h.has(L"Spotmarkt 2025") && h.has(L"Intelligent") && h.has(L"Δ Zyklen") && h.has(L"keine Ertragsgarantie"));
    click(adjust(-1));
    assert(h.has(L"11:00 – 15:00") && ui.gridRow==1);
    click(slider); click(adjust(1));
    assert(h.has(L"11:00 – 16:00") && h.has(L"Ende"));
    click(action);
    assert(!ui.compareGrid && l.stored==chargeBefore && l.reservePercent==80 && h.has(L"Vorgabe  80 %"));
    solarreturns::waiting=true;
    click(slider);
    assert(h.has(L"Berechnung") && !h.has(L"€"));
    solarreturns::waiting=false;
    h.frame(p);
    assert(l.reservePercent==50 && h.has(L"50 bis 100 %") && h.has(L"Reserve  50 %"));
    const double half=solarreturns::annual;
    click(adjust(1)); assert(h.has(L"55 bis 100 %"));
    const double higher=solarreturns::annual;
    click(mode(2)); assert(h.has(L"Akku pausiert") && h.has(L"Vorgabe  55 %"));
    const double direct=solarreturns::annual;
    assert(own>half && half>higher && higher>direct && direct>0);
    std::printf("Projected EUR (fixture only): self %.2f, 50%% %.2f, 55%% %.2f, direct %.2f\n",own,half,higher,direct);
    for(int value:{10,40,90})
    {
        assert(ui.reserve(g,l,value));
        h.frame(p);
        assert(h.button(adjust(-1))==(value>10) && h.button(adjust(1))==(value<90));
    }
    click(nav(2)); assert(h.has(L"Keine Störung") && h.has(L"2000 Wp") && h.has(L"München"));
    assert(l.trigger(Fault::Offline,Life::Connection::Api));
    click(nav(0)); assert(!h.wires && h.has(L"Keine aktuellen Daten") && !h.has(L"0 W"));
    click(nav(1)); assert(h.has(L"Steuerung offline") && !h.button(slider) && !h.button(mode(0)));
    click(status); assert(h.has(L"API-Limit") && click(action)==Destination::Service);
    assert(l.trigger(Fault::Trip));
    click(nav(1)); assert(h.button(action) && h.has(L"Notstrom einschalten") && !h.button(mode(1)));
    click(action); assert(h.has(L"Notstrom ausschalten"));
    click(status); assert(h.has(L"Stromausfall") && h.has(L"weiterhin gestört"));
    assert(l.callRepair());
    l.advance(g.cfg,g.settledPolicy,2.);
    h.frame(p); assert(h.has(L"API-Limit") && l.communication());
    for(auto fault:{Fault::Heat,Fault::Shade,Fault::Trip,Fault::Offline})
    {
        l.begin(g.cfg,g.settledPolicy,2028,2,29,23.);
        assert(l.trigger(fault));
        for(auto scale:{2.f/3,1.f,1.5f,8.f/3})
        {
            h.Unit=scale;h.LeftMargin=55;h.TopMargin=23;
            for(int i=0;i<3;++i)
            {
                click(nav(i));
                assert(h.has(L"29.02.2028") && h.night && h.button(nav(0)) && h.button(nav(1)) && h.button(nav(2)));
            }
        }
    }
    historyGestures(p,h);
    {
        ASolarPawn sample;
        powerGestures(sample,h);
    }
    backupEstimates(p,h);
    l.begin(g.cfg,g.settledPolicy,2028,7,1,2.);
    assert(l.trigger(Fault::Trip) && !l.overloaded());
    click(nav(0));assert(h.has(L"Notstrom aus"));
    click(nav(1));click(action);click(nav(0));assert(h.has(L"Notstrom reicht nicht"));
    l.stored=g.cfg.storage()*.6;
    l.advance(g.cfg,g.settledPolicy,0.);
    h.frame(p);assert(h.has(L"Notstrom aktiv") && l.discharge>0.);
    g.cfg={Site::Garden,0,0,2};
    l.begin(g.cfg,g.settledPolicy,2028,12,31,22.);
    click(nav(0));assert(h.has(L"Kein Akku"));
    click(nav(1));assert(h.has(L"Kein Speicher installiert") && !h.button(slider));
    click(nav(2));assert(h.has(L"Ohne Speicher"));
    assert(l.trigger(Fault::Trip));
    click(nav(0));assert(h.has(L"Kein Notstrom ohne Speicher"));
    click(nav(1));assert(h.has(L"Kein Notstrom verfügbar.") && !h.has(L"Überschüsse"));
    // Both MAX variants use the separate 3.5 kW socket. The grid-tied
    // limit of the original microinverter must never appear here.
    for(bool ac:{false,true})
    {
        g.cfg=ac?Build{Site::Garden,0,0,2}:Build{Site::Tile,0,solarbankMaxUnit,8};
        if(ac) g.cfg.acStore=solarbankMaxAC;
        g.cfg.pack=bp7000Pack;
        g.cfg.packs=1;
        g.cfg.resetPose();
        g.settledPolicy=Policy::Self;
        l.begin(g.cfg,g.settledPolicy,2028,7,1,1.);
        l.stored=g.cfg.storage();
        for(int i=0;i<l.installed;++i) l.setMode(i,-1);
        const double base=l.load;
        l.setMode(0,1);
        assert(l.setWatts(0,int(std::lround(1500.-base))));
        EVConfig cfg;
        cfg.enabled=true;
        cfg.mode=EVMode::Immediate;
        assert(l.setEV(cfg) && l.load>3500.);
        click(nav(1));
        assert(h.has(L"Notstromanschluss") && h.has(L"3.500 W im Spiel") && h.has(L"Notstrom bei 1500 W"));
        assert(!h.has(L"Überlast") && h.has(solarui::BackupDuration(l.minutesLeft()).s));
        assert(l.trigger(Fault::Trip) && l.toggleBackup());
        h.frame(p);
        assert(h.has(L"Notstromanschluss aktiv.") && h.has(L"Grenze 3500 W") && !h.has(L"versorgt das Haus"));
        assert(l.setWatts(0,4000));
        h.frame(p);
        assert(h.has(L"Überlast · Geräte ausschalten") && !h.has(L"ca. ") && !h.has(L"Notstromanschluss aktiv."));
    }
    std::printf("Phone HUD: %d frames, %d text boxes, no overlaps, 4 display scales, live + preview + tutorials OK\n",h.frames,h.labels);
}
