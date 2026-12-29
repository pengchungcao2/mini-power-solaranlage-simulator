#include "../Source/Solarwerk/SolarParkGeometry.h"
#include "../Source/Solarwerk/SolarParkControls.h"
#include <cassert>
#include <cstdio>
#include <cwchar>
#include <string>

// Drive the production HUD, pointer dispatcher and camera with a headless
// canvas. No rendering, game save, platform input or Unreal runtime required.
#define TEXT(S) L##S
using TCHAR=wchar_t;
using FLinearColor=int;
struct FString
{
    std::wstring s;
    FString()=default;
    FString(const TCHAR* input):s(input) {}
    template<class... T> static FString Printf(const TCHAR* fmt,T... args)
    {
        TCHAR tmp[256];
        std::wstring format(fmt);
#ifndef _WIN32
        for(size_t p=0;(p=format.find(L"%s",p))!=std::wstring::npos;p+=3) format.insert(p+1,L"l");
#endif
        const int n=std::swprintf(tmp,256,format.c_str(),args...);
        assert(n>0 && n<256);
        return tmp;
    }
    int Len() const { return int(s.size()); }
    void InsertAt(int i,TCHAR c) { s.insert(s.begin()+i,c); }
    static FString FromInt(int num) {return Printf(L"%d",num);}
    const TCHAR* operator*() const {return s.c_str();}
    friend FString operator+(const FString& a,const FString& b){return (a.s+b.s).c_str();}
};
namespace solarui
{
int rgb(int hex,float=1.f){return hex;}
constexpr int Ink=1,Teal=2,Snow=3,Gold=4,Mint=5,Warn=6,Soft=7,Edge=8,Sub=9,Panel=10,OnAccent=11;
FString Num(double n,int digits=1)
{
    auto t=FString::Printf(L"%.*f",digits,n);
    std::replace(t.s.begin(),t.s.end(),L'.',L',');
    return t;
}
}
#include "SolarTestCity.h"
struct FVector
{
    double x,y,z;
    static const FVector RightVector,UpVector;
    double Dot(FVector a) const {return x*a.x+y*a.y+z*a.z;}
    FVector operator-() const {return {-x,-y,-z};}
    FVector operator-(FVector a) const {return {x-a.x,y-a.y,z-a.z};}
    FVector operator*(double k) const {return {x*k,y*k,z*k};}
};
const FVector FVector::RightVector={0.,1.,0.},FVector::UpVector={0.,0.,1.};
struct FRotator
{
    double p=0.,a=0.;
    FRotator(double pitch=0.,double az=0.,double=0.):p(pitch*solar::rad),a(az*solar::rad){}
    static double NormalizeAxis(double x) {return std::remainder(x,360.);}
    FVector Vector() const {return {std::cos(p)*std::cos(a),std::cos(p)*std::sin(a),std::sin(p)};}
    FVector RotateVector(FVector v) const
    {
        return v.y?FVector{-std::sin(a),std::cos(a),0.}:
            FVector{-std::sin(p)*std::cos(a),-std::sin(p)*std::sin(a),std::cos(p)};
    }
};
enum class EKeys { None,LeftMouseButton,RightMouseButton,Escape,BackSpace,V,Home,
                   MouseScrollDown,MouseScrollUp,Enter,B,One,Two,Three,Four,Five,Six };
using FKey=EKeys;
struct APlayerController
{
    FKey key;
    float x,y;
    bool WasInputKeyJustPressed(FKey k) const {return key==k;}
    bool IsInputKeyDown(FKey k) const {return key==k;}
    void GetInputMouseDelta(float& dx,float& dy) {dx=40.f;dy=16.f;}
};
namespace solarrun
{
bool Pointer(APlayerController* p,float& x,float& y){x=p->x;y=p->y;return true;}
FVector WorldPoint(solar::V v){return {v.x,v.y,v.z};}
}
struct ASolarPawn
{
    solar::Game Session;
    solar::Career Profile;
    bool CareerMode=true,home=false;
    int ParkBatch=1,ParkView=0,Award=0,saves=0;
    double ParkTurn=0.,ParkTilt=0.,ParkZoom=1.,NoticeTime=0.;
    std::wstring notice;
    FRotator Look;
    FVector Eye{};
    void ParkInput(APlayerController*,double);
    void ParkCamera();
    void StoreProgress(){++saves;}
    void ResetMenu(){}
    void ReturnToMenu(){home=true;}
    void Message(const TCHAR* msg){notice=msg;NoticeTime=1.;}
};
struct ASolarHUD
{
    using Area=solarparkui::Area;
    float HotX=-1.f,HotY=-1.f;
    int frames=0,n=0;
    std::vector<std::wstring> values;
    std::vector<Area> controls,labels;
    static void bounds(Area a)
    {assert(a.x>=0 && a.y>=0 && a.w>=0 && a.h>=0 && a.x+a.w<=1440 && a.y+a.h<=810);}
    static void add(std::vector<Area>& boxes,Area b)
    {
        bounds(b);
        for(auto a:boxes) assert(a.x+a.w<=b.x || b.x+b.w<=a.x || a.y+a.h<=b.y || b.y+b.h<=a.y);
        boxes.push_back(b);
    }
    void Round(float x,float y,float w,float h,float,int){bounds({x,y,w,h});}
    void Line(float x,float y,float u,float v,float,int){bounds({x,y,0,0});bounds({u,v,0,0});}
    void Hover(float x,float y,float w,float h,float){add(controls,{x,y,w,h});}
    void Typeface(float x,float y,const FString& t,float h,int,float w,bool center,int)
    {
        assert(h>=16 && w>0 && !t.s.empty());
        add(labels,{center?x-w*.5f:x,y,w,h});
        values.push_back(t.s);
        ++n;
    }
    void Label(float x,float y,const FString& s,float h,int c,float w,bool center=false)
    {Typeface(x,y,s,h,c,w,center,0);}
    void ParkPanel(const ASolarPawn&);
    bool has(const std::wstring& part) const
    {
        for(const auto& v:values) if(v.find(part)!=v.npos) return true;
        return false;
    }
    bool button(Area hit) const
    {
        for(auto a:controls) if(a.hit(hit.center(),hit.mid())) return true;
        return false;
    }
    void draw(ASolarPawn& p)
    {
        controls.clear();labels.clear();values.clear();++frames;
        p.ParkCamera();
        ParkPanel(p);
        assert(button(solarparkui::leave) && button(solarparkui::reset));
        for(int i=0;i<3;++i) assert(button(solarparkui::view(i)));
        assert(std::isfinite(p.Eye.x) && p.Eye.z>0.);
    }
};

#include "../Source/Solarwerk/SolarParkRuntime.inl"
#include "../Source/Solarwerk/SolarParkPanel.inl"

int main()
{
    using namespace solarparkui;
    ASolarPawn p;
    ASolarHUD h;
    auto& g=p.Session;
    auto& f=g.farm;
    g.cfg=solar::Build{solar::Site::Park};
    g.start(false);
    g.phone=true;
    g.step=solar::Step::Monitor;
    assert(g.reply(g.requiredReply())==solar::Result::Ok && g.step==solar::Step::Manage);
    h.draw(p);
    assert(h.has(L"600 Module") && h.has(L"1.800.000") && h.has(L"Januar") && !h.button(action(3)));
    assert(h.has(L"München"));
    auto command=[&](FKey key,Area a=Area{})
    {
        APlayerController pc{key,a.center(),a.mid()};
        h.HotX=pc.x;h.HotY=pc.y;
        p.ParkInput(&pc,1./60.);
        h.draw(p);
    };
    auto click=[&](Area a){command(EKeys::LeftMouseButton,a);};
    command(EKeys::B);assert(p.ParkBatch==10 && h.has(L"1.500.000 Pkt."));
    click(action(2));assert(f.groups==11 && !f.month && h.has(L"6.600 Module"));
    command(EKeys::V);assert(p.ParkView==1 && h.has(L"LUNA2000-215-2S10"));
    const int saves=p.saves;
    click(action(5));assert(!f.containers && p.saves==saves && p.notice.find(L"Zu wenig")!=p.notice.npos);
    click(quantity(0));click(action(4));assert(f.cabinets==2 && !f.month);
    click(view(2));assert(p.ParkView==2 && h.has(L"SUN2000"));
    command(EKeys::RightMouseButton);command(EKeys::MouseScrollUp);
    assert(p.ParkTurn!=0. && p.ParkTilt!=0. && p.ParkZoom<1.);
    click(reset);assert(!p.ParkTurn && !p.ParkTilt && p.ParkZoom==1.);
    command(EKeys::One);assert(f.month==1 && h.has(L"Februar") && h.button(action(3)));
    click(action(3));assert(f.health==1. && f.month==1);
    click(action(6));assert(g.finished() && h.has(L"Nächstes Jahr") && h.has(L"Dezember"));
    const double earned=f.revenue;
    command(EKeys::Enter);assert(!g.finished() && f.years==1 && f.month==0 && p.ParkView==2 && f.revenue==earned);
    command(EKeys::Five);assert(f.containers==1 && f.month==0);
    click(view(1));assert(h.has(L"1 × LUNA2000-2.0MWH-2H1"));
    click(quantity(3));assert(p.ParkBatch==1000);
    for(int count:{1,3,11,36,37,solar::Farm::maxGroups})
    {
        f.groups=count;
        for(int i=0;i<3;++i) click(view(i));
        click(view(0));
        assert(h.has(L"3D-Ausschnitt")==(count>36));
        const auto plan=solar::parkart::plan(g);
        for(double x:{-.5,.5}) for(double y:{-.5,.5}) for(double z:{-160.,190.})
        {
            const auto corner=solarrun::WorldPoint(plan.center)-p.Eye-FVector{-x*plan.spanX,-y*plan.spanY,-z};
            const double scale=955.47/corner.Dot(p.Look.Vector());
            assert(scale>0. && std::abs(corner.Dot(p.Look.RotateVector(FVector::RightVector))*scale)<461.);
            assert(std::abs(corner.Dot(p.Look.RotateVector(FVector::UpVector))*scale)<173.);
        }
    }
    assert(h.has(L"600.000.000.000 Module"));
    click(leave);assert(p.home);
    std::printf("Park: %d frames, %d labels, 3 camera presets, purchases, monthly ledger, rollover and exit OK\n",h.frames,h.n);
}
