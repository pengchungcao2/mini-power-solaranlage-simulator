#include "../Source/Solarwerk/SolarLife.h"
#include <cassert>
#include <cstdio>
#include <cwchar>
#include <string>
#include <vector>

// Draw through the real panel into a small recording canvas, without UE.
// Check the maximum label widths and hit areas even for long meter values.
#define TEXT(S) L##S
using TCHAR=wchar_t;
using FLinearColor=int;
struct FString
{
    std::wstring s;
    FString(const TCHAR* input):s(input) {}
    template<class... T> static FString Printf(const TCHAR* fmt,T... args)
    {
        TCHAR tmp[128];
        const int length=std::swprintf(tmp,128,fmt,args...);
        assert(length>0 && length<128);
        return tmp;
    }
    FString Replace(const TCHAR* a,const TCHAR* b)
    {
        std::replace(s.begin(),s.end(),a[0],b[0]);
        return *this;
    }
    FString operator+(const FString& other) const {return (s+other.s).c_str();}
};
namespace solarfront
{
struct Rect
{
    float x,y,w,h;
    bool hit(float X,float Y) const {return X>=x && X<x+w && Y>=y && Y<y+h;}
    float center() const {return x+w*.5f;}
    float mid() const {return y+h*.5f;}
};
}
namespace solarui
{
constexpr int Sub=1,Ink=2,Mint=3,Gold=4,Snow=5,Soft=6,Edge=7;
int rgb(int color) {return color;}
}
struct ASolarHUD
{
    using Rect=solarfront::Rect;
    int DisplayLanguage=0;
    std::vector<Rect> controls,occupied;
    std::vector<std::wstring> labels;
    void GaragePanel(const solar::Life&);
    static void bounds(Rect r)
    {
        assert(r.w>0 && r.h>0 && r.y>=173 && r.y+r.h<=700);
        assert((r.x>=30 && r.x+r.w<=354) || (r.x>=1022 && r.x+r.w<=1410));
    }
    static bool overlap(Rect a,Rect b)
    {return a.x<b.x+b.w && b.x<a.x+a.w && a.y<b.y+b.h && b.y<a.y+a.h;}
    void Box(float x,float y,float w,float h,int) {bounds({x,y,w,h});}
    void Hover(float x,float y,float w,float h)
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
    void Chip(float x,float y,float w,float h,const FString& text,bool,bool)
    {
        Hover(x,y,w,h);
        Label(x,y,text,h,0,w);
    }
    bool has(const TCHAR* text) const {return std::find(labels.begin(),labels.end(),text)!=labels.end();}
};
#include "../Source/Solarwerk/GaragePanel.inl"

namespace
{
using namespace solar;
using namespace solargarage;
const Build house{};
Life household(int d=6,double time=12.)
{
    Life l;
    l.begin(house,Policy::Self,2027,6,d,time);
    return l;
}
bool press(Life& l,int id,int step=15)
{
    const auto r=control(id);
    return click(l,r.center(),r.mid(),step);
}
ASolarHUD screen(const Life& l)
{
    ASolarHUD hud;
    hud.GaragePanel(l);
    const int n=count(l.ev.cfg.mode);
    assert(int(hud.controls.size())==n);
    for(int id=0;id<count(EVMode::Cheap);++id)
    {
        const auto r=control(id);
        int hits=0;
        for(auto q:hud.controls) if(q.hit(r.center(),r.mid())) ++hits;
        assert(hits==int(id<n));
        auto copy=l;
        assert(press(copy,id)==(id<n));
        assert(copy.ev.cfg.valid());
    }
    return hud;
}
void checkInputs()
{
    Life inactive;
    assert(!press(inactive,0));
    auto l=household();
    assert(!click(l,720,450,15) && !click(l,410,725,15));
    assert(screen(l).has(TEXT("Aktivieren")));
    assert(screen(l).has(TEXT("Laden")));
    ASolarHUD local;
    local.DisplayLanguage=1;
    local.GaragePanel(l);
    assert(local.has(TEXT("Batterieladung")) && !local.has(TEXT("Laden")));
    for(int id=1;id<=4;++id)
    {
        assert(press(l,id) && int(l.ev.cfg.mode)==id-1);
        assert(screen(l).has(TEXT("Tarif bis"))==(id==4));
    }
    for(int i=0;i<Count;++i)
    {
        auto trial=l;
        const int left=minusId(i);
        assert(press(trial,left));
        const auto& c=trial.ev.cfg;
        switch(i)
        {
        case Power: assert(c.limit==3450); break;
        case Goal: assert(c.target==75.); break;
        case Days: assert(c.days==4); break;
        case Distance: assert(c.km==35.); break;
        case Leave: assert(c.leave==435); break;
        case Return: assert(c.back==1035); break;
        case Capacity: assert(c.capacity==55.); break;
        case Level: assert(c.initial==45.); break;
        case Consumption: assert(c.consumption==17.); break;
        case Efficiency: assert(c.eff==89.); break;
        case CheapFrom: assert(c.cheapFrom==1305); break;
        case CheapTo: assert(c.cheapTo==345); break;
        case Price: assert(std::abs(c.cheapRate-.22)<1.e-9); break;
        }
        assert(press(trial,left+1));
        assert(screen(trial).labels==screen(l).labels);
        for(int dir:{0,1}) for(int pass=0;pass<320;++pass)
            assert(press(trial,left+dir,60) && c.valid());
    }
    assert(!l.ev.cfg.enabled && l.ev.total.input==0.);
    assert(press(l,6) && l.ev.cfg.phases==3 && l.ev.cfg.limit==11000);
    assert(press(l,minusId(Power)) && l.ev.cfg.limit==9660);
    assert(press(l,6) && l.ev.cfg.limit==9660);
    assert(press(l,5) && l.ev.cfg.phases==1 && l.ev.cfg.limit==3680);
    for(int id:{5,6})
    {
        assert(press(l,id));
        for(int sign:{0,1}) for(int step=0;step<20;++step)
        {
            assert(press(l,minusId(Power)+sign));
            const auto& c=l.ev.cfg;
            assert(c.limit==0 || (c.limit>=c.minW() && c.limit==c.maxW()));
            if(step==19) assert(c.limit==(sign?(id==5?3680:22000):0));
        }
    }
    auto cfg=l.ev.cfg;
    cfg.cheapFrom=0;
    cfg.leave=1439;
    assert(l.setEV(cfg));
    assert(press(l,minusId(CheapFrom),1) && l.ev.cfg.cheapFrom==1439);
    assert(press(l,minusId(Leave)+1,1) && l.ev.cfg.leave==0);
    assert(press(l,minusId(Leave),60) && l.ev.cfg.leave==1380);
}
void checkReadings()
{
    auto l=household(6,21.);
    assert(press(l,4) && press(l,0));
    assert(screen(l).has(TEXT("Wartet auf Niedrigtarif")));
    l.advance(house,Policy::Self,1.);
    assert(screen(l).has(TEXT("Lädt zu Hause")));
    assert(screen(l).has(TEXT("Netz   3,68 kW")));
    l.advance(house,Policy::Self,1.);
    assert(screen(l).has(TEXT("0,85 €")));
    assert(std::abs(l.ev.total.input-3.68)<1.e-9);
    const double level=l.ev.stored;
    assert(press(l,0) && l.ev.watts==0.);
    assert(press(l,0) && l.ev.stored==level);
    assert(press(l,2) && l.ev.watts==0.);
    assert(screen(l).has(TEXT("Zu wenig PV-Überschuss")));
    assert(press(l,1) && l.trigger(Fault::Offline));
    assert(screen(l).has(TEXT("Netz   –")));
    assert(l.repair(Fault::Offline) && l.trigger(Fault::Trip));
    assert(l.ev.watts==0. && screen(l).has(TEXT("Stromausfall")));
    auto away=household(7,12.);
    assert(press(away,0) && screen(away).has(TEXT("Unterwegs")));
    auto full=household();
    for(int k=0;k<6;++k) assert(press(full,minusId(Level)+1));
    assert(press(full,0) && screen(full).has(TEXT("Ladeziel erreicht")));
    assert(press(full,minusId(Level)) && full.ev.stored==45.);
    assert(full.ev.total.adjustment==-3. && full.ev.total.input==0.);
    full.ev.sample(2027,6,6,0,12.,2100.,false);
    assert(screen(full).has(TEXT("PV   2,10 kW")));
    auto old=household();
    for(int kind=0;kind<poweredKinds;++kind)
        if(std::string_view(roomIds[kind])=="wallbox") old.apps[old.installed++]=RoomDevice(kind);
    assert(old.wallbox(old.installed-1));
    assert(press(old,0) && !old.on(old.installed-1));
    assert(screen(old).has(TEXT("Separate Wallbox in Geräteliste pausiert")));
    assert(press(old,4) && screen(old).has(TEXT("Separate Wallbox")));
}
}

int main()
{
    checkInputs();
    checkReadings();
    std::puts("Garage panel OK: 33 controls, 4 modes, bounds, schedules, live readouts and outages");
}
