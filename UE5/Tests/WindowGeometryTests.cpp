// Standalone C++20. Record the actual casement and cladding calls.
// The rays below inspect geometry only. They do not model temporal filtering.
#include "../Source/Solarwerk/SolarLayout.h"
#include "../Source/Solarwerk/SolarDrapery.h"
#include "../Source/Solarwerk/SolarExterior.h"
#include "../Source/Solarwerk/SolarRenderWork.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <map>
#include <vector>

namespace solarpaint
{
constexpr int White=0xe7e5df,WindowLit=0x2d4354,WindowCool=0x203446,WindowLate=0x263b4c,Rubber=0x18272a,
    Timber=0x825c43,Dark=0x29343a,Iron=0x59666c,Zinc=0x808689,Alloy=0xafbdc4,
    LeafA=0x608044,LeafB=0x496b36;
struct FVector
{
    double x,y,z;
    static const FVector ForwardVector,RightVector;
    FVector operator+(FVector v) const {return {x+v.x,y+v.y,z+v.z};}
    FVector operator-(FVector v) const {return {x-v.x,y-v.y,z-v.z};}
    FVector operator-() const {return {-x,-y,-z};}
    bool operator==(const FVector&) const=default;
};
const FVector FVector::ForwardVector{1.,0.,0.},FVector::RightVector{0.,1.,0.};
struct FQuat
{
    double pitch=0.,yaw=0.;
    FQuat()=default;
    FQuat(double p,double y):pitch(p),yaw(y){}
    FQuat(FVector axis,double d):pitch(-axis.y*d){assert(axis.x==0. || axis.y==0.);}
    bool operator==(const FQuat&) const=default;
    FVector RotateVector(FVector p) const
    {
        const double a=p.x*std::cos(pitch)-p.z*std::sin(pitch);
        return {a*std::cos(yaw)-p.y*std::sin(yaw),a*std::sin(yaw)+p.y*std::cos(yaw),
            p.x*std::sin(pitch)+p.z*std::cos(pitch)};
    }
    FVector local(FVector p) const
    {
        const double a=p.x*std::cos(yaw)+p.y*std::sin(yaw);
        return {a*std::cos(pitch)+p.z*std::sin(pitch),p.y*std::cos(yaw)-p.x*std::sin(yaw),
            p.z*std::cos(pitch)-a*std::sin(pitch)};
    }
};
struct FRotator
{
    double pitch,yaw,roll;
    FQuat Quaternion() const { assert(roll==0.);return {pitch*solar::rad,yaw*solar::rad}; }
};
FQuat Tilt(double pitch){return {pitch*solar::rad,0.};}
struct Piece
{
    FVector p,size;
    FQuat rot;
    int rgb;
    bool curved=false;
    bool operator==(const Piece&) const=default;
    bool glass() const {return rgb==WindowLit || rgb==WindowCool || rgb==WindowLate;}
    bool cloth() const {return rgb==0x777e7a || rgb==0x40525d || rgb==0x9d9e91 || rgb==0x5b6b70;}
    bool blocks(FVector start,FVector ray) const
    {
        const auto a=rot.local(start-p),v=rot.local(ray);
        double low=.001,high=40.;
        auto clip=[&](double u,double d,double span){
            if(std::abs(d)<1.e-9)return std::abs(u)<span*.5;
            const double mid=-u/d,r=span*.5/std::abs(d);
            low=std::max(low,mid-r);high=std::min(high,mid+r);
            return high>low;
        };
        return clip(a.x,v.x,size.x) && clip(a.y,v.y,size.y) && clip(a.z,v.z,size.z);
    }
};
using Groups=std::map<int,std::vector<Piece>>;
struct Capture
{
    Groups groups;
    bool lens=true;
    std::vector<Piece> sheets;
    bool FitWindowGlass(FVector p,FVector s,FQuat q)
    {
        if(lens) sheets.push_back({p,s,q,0});
        return lens;
    }
    void Part(FVector p,FVector s,int c,FQuat q={})
    {
        assert(std::isfinite(p.x+p.y+p.z+s.x+s.y+s.z) && s.x>0. && s.y>0. && s.z>0.);
        groups[c].push_back({p,s,q,c});
    }
    void Box(double x,double y,double z,double d,double w,double h,int c){Part({x,y,z},{d,w,h},c);}
    // Bounding boxes conservatively include even the air around flower heads.
    void Ellipsoid(FVector p,FVector s,int c){Part(p,s,c);groups[c].back().curved=true;}
    void Beam(FVector,FVector,double d,int,bool){assert(d>0.);}
    #include "../Source/Solarwerk/SolarExterior.inl"
    #include "../Source/Solarwerk/SolarWindows.inl"

    void build(const solar::Build& b)
    {
        const auto h=b.house();
        FExterior outer(b.design);
        const double height=h.edgeZ-(b.tile()?12.:20.);
        Box((h.front+h.back)*.5,0.,height*.5,h.back-h.front,2.*h.halfWidth,height,outer.Paint(0xe6dfd0));
        RoofWindows(b,h,2.*h.halfWidth,outer);
        outer.Aperture(false,false,468.,120.,145.,240.,true);
        solar::Opening openings[8];
        const int n=b.openings(openings);
        const auto& wall=outer.Walls[0];
        assert(wall.Count==(b.design.material?n:0));
        if(b.design.material) for(int i=0;i<n;++i)
            assert(wall.Open(openings[i].y,openings[i].z,0.));
        ExteriorDetails(b,outer);
    }
};
}

using namespace solarpaint;
static int rays=0,facades=0,panes=0;
static void checkLayouts()
{
    struct Opening {double w,h;bool transom;};
    constexpr Opening samples[]={{96.,141.,false},{103.,112.,true},{138.,158.,false},
        {163.,181.,true},{190.,249.,false},{131.,152.,false}};
    int total=0;
    for(auto spec:samples)for(bool end:{false,true})for(bool back:{false,true})
    for(bool close:{false,true})for(bool lens:{false,true}){
        Capture capture;
        capture.lens=lens;
        capture.Window(15.,-277.,154.,spec.w,spec.h,back,false,end,spec.transom,close);
        const bool divided=spec.transom || spec.h>216.;
        const bool drawn=lens && !(close && !back); // test positions give room 1 (front) or 4 (back)
        const double halfH=(spec.h-15.)*.5,top=divided?spec.h*.253-4.2:halfH;
        assert(capture.sheets.size()==size_t(drawn));
        if(drawn) {
            const auto& sheet=capture.sheets.front();
            const auto normal=sheet.rot.RotateVector({0.,0.,1.});
            assert(std::abs((end?normal.y:normal.x)-(back?1.:-1.))<1.e-8);
            assert(std::abs((end?sheet.p.y+277.:sheet.p.x-15.)*(back?1.:-1.)-3.05)<1.e-8);
            assert(std::abs(sheet.size.x-(top+halfH))<1.e-8 && sheet.size.y==spec.w-15.);
        }
        double area=0.;
        int n=0,strips=0;
        for(const auto& [key,items]:capture.groups)for(const auto& piece:items){
            const double a=end?piece.p.y+277.:piece.p.x-15.;
            const double inset=a*(back?1.:-1.)+(end?piece.size.y:piece.size.x)*.5;
            if(piece.cloth()){
                ++strips;
                const double across=std::abs(end?piece.p.x-15.:piece.p.y+277.);
                const double halfW=(end?piece.size.x:piece.size.y)*.5;
                assert(across-halfW>=6.5 && across+halfW<=(spec.w-15.)*.5-1.);
                assert(piece.p.z+piece.size.z*.5<=154.+top-1. && piece.p.z-piece.size.z*.5>=154.-halfH+1.);
                assert(inset<3.05 && inset-(end?piece.size.y:piece.size.x)>solar::drapery::FlatBacking);
            }
            if(!piece.glass())continue;
            const bool backing=drawn && (!divided || piece.p.z<154.);
            assert(std::abs(inset-(backing?solar::drapery::FlatBacking:3.05))<1.e-8);
            area+=(end?piece.size.x:piece.size.y)*piece.size.z;
            ++n;
        }
        assert(drawn?strips>=2:strips==0);
        assert(n==(divided?4:2));
        assert(std::abs(area-(spec.w-25.)*(spec.h-15.-(divided?8.4:0.)))<1.e-7);
        ++total;
    }
    std::printf("PASS: %d layouts with the expected visible glass area across four wall orientations\n",total);
}
static void checkFront(const Groups& groups,double front)
{
    std::vector<const Piece*> faces;
    for(const auto& [key,items]:groups)for(const auto& part:items){
        if(part.curved || part.rot!=FQuat{} || part.p.x-part.size.x*.5>front+.001 ||
           std::abs(part.p.y+277.)>part.size.y*.5+90.)continue;
        if(key==Timber || (key==Dark && part.p.z>357. && part.p.z<363.) || key==0x60432d)
            assert(part.p.x+part.size.x*.5<=front-17.5);
        for(const auto* other:faces){
            if(std::abs(part.p.y-other->p.y)>=(part.size.y+other->size.y)*.5-.0001 ||
               std::abs(part.p.z-other->p.z)>=(part.size.z+other->size.z)*.5-.0001)continue;
            const double a=part.p.x-part.size.x*.5,b=other->p.x-other->size.x*.5;
            assert(std::abs(a-b)>.0001);
        }
        faces.push_back(&part);
    }
}
static void checkGlass(const Groups& groups,double front,bool upper)
{
    const double z=upper?438.:154.;
    const int expected=upper?2:4,tint=upper?WindowCool:WindowLate;
    int count=0;
    for(const auto& [key,items]:groups)for(const auto& pane:items){
        if(!pane.glass() || pane.p.x>front || std::abs(pane.p.y+277.)>81.5 || std::abs(pane.p.z-z)>90.5)continue;
        ++count;++panes;
        assert(key==tint && std::abs(front-(pane.p.x-pane.size.x*.5)-3.05)<1.e-8);
        for(const auto& [tone,list]:groups)for(const auto& other:list){
            if(&other==&pane || other.rot!=FQuat{})continue;
            if(std::abs(pane.p.y-other.p.y)>=(pane.size.y+other.size.y)*.5-.0001 ||
               std::abs(pane.p.z-other.p.z)>=(pane.size.z+other.size.z)*.5-.0001)continue;
            // No frame, seal or other glass face behind the opening. The
            // wall itself is the nearest parallel surface behind the glass.
            const double offset=front-(other.p.x-other.size.x*.5);
            assert(offset<=.0001 || offset>=5.);
        }
        // Centre of each pane, then the four quadrants across the aperture.
        for(int i=0;i<5;++i){
            const auto eye=pane.p+FVector{-pane.size.x*.5,(i?i%2?.13:-.13:0.)*pane.size.y,
                (i?i<=2?.12:-.12:0.)*pane.size.z};
            for(int yaw=-60;yaw<=60;yaw+=5)for(int tilt=-24;tilt<=24;tilt+=8){
                const FVector ray{-1.,std::tan(yaw*solar::rad),std::tan(tilt*solar::rad)};
                for(const auto& [tone,list]:groups)for(const auto& other:list)
                    if(other.p.x<front+10. && std::abs(other.p.y-eye.y)<other.size.y*.5+80. &&
                        std::abs(other.p.z-eye.z)<other.size.z*.5+30.)
                        assert(!other.blocks(eye,ray));
                ++rays;
            }
        }
    }
    assert(count==expected);
}

// Match the renderer's static group update, including empty old batches.
static void refresh(Groups& prior,const Groups& now)
{
    for(auto& [key,parts]:prior)if(!now.contains(key))parts.clear();
    for(const auto& [key,parts]:now){
        auto& old=prior[key];
        const int n=int(old.size()),m=int(parts.size());
        if(solar::render::incremental(n,m)){
            const auto span=solar::render::changes(n,m,[&](int i){return old[i]==parts[i];});
            for(int i=span.first;i<span.end;++i)old[i]=parts[i];
            if(m>n)old.insert(old.end(),parts.begin()+n,parts.end());
            else old.resize(m);
        }else old=parts;
    }
    for(const auto& [key,parts]:prior)assert(now.contains(key)?parts==now.at(key):parts.empty());
    ++facades;
}
int main()
{
    checkLayouts();
    solar::Build b;
    b.assignJob(int(solar::Site::Flat));
    b.homeStyle=2;
    b.design.material=2;b.design.facade=3;b.design.frame=3;
    assert(b.upperFloor() && b.house().front==15.);
    Capture initial;initial.build(b);
    checkFront(initial.groups,b.house().front);
    checkGlass(initial.groups,b.house().front,true);
    checkGlass(initial.groups,b.house().front,false);
    assert(initial.groups.at(0x60432d).size()==2);
    Groups old;
    refresh(old,initial.groups);
    for(int material=0;material<=5;++material)for(int frame=0;frame<=5;++frame){
        auto other=b;other.design.material=material;other.design.frame=frame;
        Capture temp;temp.build(other);
        checkFront(temp.groups,other.house().front);
        refresh(old,temp.groups);
        Capture again;again.build(b);
        assert(initial.groups==again.groups);
        refresh(old,again.groups);
    }
    std::printf("PASS: %d clear left panes, %d view rays, %d facade updates with no stale batches\n",panes,rays,facades);
    auto one=b;one.homeStyle=1;
    Capture single;single.build(one);
    refresh(old,single.groups);
    assert(!single.groups.contains(0x60432d));
    refresh(old,initial.groups);
    std::puts("PASS: upstairs planter removal and restoration");
    return 0;
}
