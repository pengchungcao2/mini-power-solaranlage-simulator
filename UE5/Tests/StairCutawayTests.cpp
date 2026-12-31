// Inspect the real cutaway boxes at the stair opening, including floor finishes.
#include "../Source/Solarwerk/SolarLayout.h"
#include "../Source/Solarwerk/SolarExterior.h"
#include "../Source/Solarwerk/SolarInteriorFinish.h"
#include <cassert>
#include <cstdio>

namespace
{
struct FVector { double x,y,z; };
namespace FMath
{
double Min(double x,double y) { return std::min(x,y); }
double Max(double x,double y) { return std::max(x,y); }
int RoundToInt(double v) { return int(std::lround(v)); }
}

// Intersect the top corner ray with the studio surface at -24.6 cm.
// The radius check covers every yaw, including reverse and diagonal views.
void orbit(double width,double depth)
{
    const double radius=solar::apartment::studioSpan(depth,width)*.5;
    const double corner=std::hypot(depth*.5+15.,width*.5+15.,156.);
    auto cornerRay=[&](double angle,double arm,double up,double right,double shift,double height)
    {
        const double s=std::sin(angle*solar::rad),c=std::cos(angle*solar::rad);
        assert(s>up*c);
        const double t=(arm*s+height+24.6)/(s-up*c);
        assert(shift+std::hypot(t*(c+up*s)-arm*c,t*right)<radius);
    };
    // Bound the fit of all eight room corners. The projected extents
    // and the forward offset are perpendicular components of one vector.
    const double tangent=std::tan(32.*solar::rad);
    const double fit=corner*std::hypot(1.,720./(260.*tangent))/(1.14*.75);
    const double arm=corner*std::hypot(1.,1./.207)*(.87*1.23);
    double tallest=0.;
    for(auto& d:solar::catalogue) tallest=std::max(tallest,d.height);
    const double closeArm=std::max(304.,2.05*tallest+82.)*1.23;
    for(double aspect:{1.,5./4.,4./3.,16./10.,16./9.,21./9.,32./9.})
    {
        const double side=std::tan(32.5*solar::rad);
        for(double pitch:{43.,58.,87.})
            cornerRay(pitch,fit,tangent*1.04444/aspect,tangent*1.33056,0.,72.);
        // Both orbit radius and target change during a device close-up.
        for(int frame=0;frame<=100;++frame)
        {
            const double t=frame*.01;
            const double distance=arm+(closeArm-arm)*t;
            const double height=72.+(tallest*.5-72.)*t;
            const double limit=solar::apartment::roomMinElevation(aspect,distance,height+24.6,depth,width);
            const double pitch=39.+(23.-39.)*t;
            if(aspect>=16./9.) assert(limit<=pitch);
            cornerRay(std::max(pitch,limit),distance,side/aspect,side,std::hypot(depth,width)*.5*t,height);
            // A window resized while inspecting a device must also clear
            // the studio edge immediately, without awaiting camera easing.
            cornerRay(limit,distance,side/aspect,side,std::hypot(depth,width)*.5,height);
        }
    }
}

void joins()
{
    constexpr int OutlineObject=1,Timber=2,Iron=3,Shell=4,White=5,Oak=6,FloorStyle=0;
    constexpr double offsets[]={-7.,-4.25,0.,4.25,7.,70.};
    int cases=0;
    for(auto Floor:{solar::Face::EG,solar::Face::OG}) for(int SelectedItem:{-1,0})
    for(bool MarkSections:{false,true}) for(int SelectedWall:{-1,0,1})
    for(double sx:{-1.,1.}) for(double sy:{-1.,1.}) for(bool reverse:{false,true})
    for(double xIn:offsets) for(double yIn:offsets)
    {
        // Signed distance from the intersection to the end of each wall.
        // Include partial overlaps, centre-line Ls and flush T junctions.
        if(xIn>7. && yIn>7.) continue;
        solar::HouseDesign Design;
        Design.walls={{Floor,380.+sx*(135.-xIn),0.,270.,true,xIn>7.?0.:sx>0.?60.:210.},
                      {Floor,380.,sy*(135.-yIn),270.,false,yIn>7.?0.:sy>0.?60.:210.}};
        if(reverse) std::swap(Design.walls[0],Design.walls[1]);
        assert(solar::apartment::wallPair(Design.walls[0],Design.walls[1]));
        struct Solid { double x,y,z,d,w,h; };
        std::vector<Solid> parts;
        double base=0.,body=0.;
        auto Block=[&](double x,double y,double z,double d,double w,double h,int)
        {
            constexpr double eps=1.e-6;
            for(const auto& part:parts)
                assert(std::abs(x-part.x)>=(d+part.d)*.5-eps ||
                       std::abs(y-part.y)>=(w+part.w)*.5-eps ||
                       std::abs(z-part.z)>=(h+part.h)*.5-eps);
            parts.push_back({x,y,z,d,w,h});
            if(std::abs(z-.2)<h*.5) base+=d*w;
            if(std::abs(z-12.)<h*.5) body+=d*w;
        };
#include "../Source/Solarwerk/SolarPartitions.inl"
        const double overlap=std::min(14.,xIn+7.)*std::min(14.,yIn+7.);
        const double doors=(int(xIn<=7.)+int(yIn<=7.))*90.*14.;
        assert(std::abs(base-(2.*270.*14.-overlap))<.0001);
        assert(std::abs(body-(base-doors))<.0001);
        ++cases;
    }
    std::printf("Checked %d wall corners with skirting, linings, clear doorways and isolated solids.\n",cases);
}

void check(const solar::Build& B,solar::Face Floor,int FloorStyle)
{
    const auto& Design=B.design;
    const bool Custom=Design.custom,Upper=Floor==solar::Face::OG,Living=Floor==solar::livingFloor(B);
    const auto opening=Custom?solar::apartment::stairs(Design):solar::apartment::stair;
    const bool steps=solar::twoStoreys(B);
    const double centreY=(opening.lo+opening.hi)*.5;
    constexpr double eps=1.e-6;
    int posts=0,rails=0,sides=0,treads=0,noses=0;
    int backdrops=0,stairBases=0;
    double lastTop=-100.,studioTop=0.,stairBottom=0.;
    const double span=solar::apartment::studioSpan(Design.roomDepth,Design.roomWidth);
    auto Block=[&](double x,double y,double z,double d,double w,double h,int ink)
    {
        if(ink==0xdfe5ea)
        {
            ++backdrops;
            assert(std::abs(d-span)<eps && std::abs(w-span)<eps);
            studioTop=z+h*.5;
            assert(std::abs(studioTop+24.6)<eps);
        }
        // Every wall fitting remains outside the usable room, including
        // blinds and skirting where the wardrobe can sit flush to the wall.
        const double rear=Custom?Design.rear():solar::apartment::rear;
        const double half=Custom?Design.half():solar::apartment::half;
        if(z>0. && x>=rear-7.) assert(x-d*.5>=rear-eps);
        if(z>0. && std::abs(y)>=half && x<rear-7. && x>solar::apartment::front)
            assert(std::abs(y)-w*.5>=half-eps);
        // A tall backing behind the kitchen used to stand above the
        // cutaway and obscure the bed, on the far side of the partition.
        if(!Custom && y<-40. && y>-340. && std::abs(x-solar::apartment::spine)<eps)
            assert(z+h*.5<=solar::apartment::wallTop+2.+eps);
        if(!steps || !opening.overlaps(x,y,d*.5-eps,w*.5-eps)) return;
        const double top=z+h*.5,base=z-h*.5;
        if(Upper && std::abs(top+22.5)<eps)
        {
            ++stairBases;
            assert(std::abs(x-d*.5-opening.left)<eps && std::abs(x+d*.5-opening.right)<eps);
            assert(std::abs(y-w*.5-opening.lo)<eps && std::abs(y+w*.5-opening.hi)<eps);
            stairBottom=base;
        }
        if(top<=(Upper?-22.5:0.)+eps) return;
        // No part of the surrounding floor, wall or finish may span this opening.
        assert(x-d*.5>=opening.left-eps && x+d*.5<=opening.right+eps);
        assert(y-w*.5>=opening.lo-eps && y+w*.5<=opening.hi+eps);
        if(std::abs(y-centreY)<eps)
        {
            assert(w==105.);
            if(d==2.) { ++noses; return; }
            assert(top>lastTop && (Upper?top<=eps:base==0.));
            lastTop=top;
            ++treads;
            return;
        }
        // Side stringers and guard posts must clear the full width of every step.
        assert(std::abs(y-centreY)-w*.5>52.5);
        if(base<0.) { assert(Upper && top==0.); ++sides; }
        else { assert(base==0.); ++posts; }
    };
    auto At=[](double x,double y,double z){ return FVector{x,y,z}; };
    auto Beam=[&](FVector a,FVector b,double diameter,int,bool)
    {
        assert(a.y==b.y && std::abs(a.y-centreY)+diameter*.5<=(opening.hi-opening.lo)*.5);
        ++rails;
    };
    struct { struct { int page=2; struct { bool dimensions=true; double yaw=0.; } tools; } houseEdit; } G;
    constexpr bool Editing=true;
    constexpr int SelectedItem=-1,SelectedWall=-1;
    constexpr int White=0,Graphite=1,Timber=2,Oak=3,Flint=4,Iron=5,Shell=6,Oat=7,Linen=8,Sand=9,OutlineObject=10;
    // The full 3D section must not emit the floor plan's rotated swing marks.
#include "../Source/Solarwerk/SolarApartment.inl"
    assert(backdrops==1 && stairBases==int(steps && Upper));
    if(stairBases) assert(studioTop<stairBottom-eps);
    assert(posts==12*steps && rails==2*steps && sides==2*(steps && Upper));
    assert(treads==11*steps && noses==treads);
    if(steps && Upper) assert(lastTop==0.);
}
}

int main()
{
    joins();
    int floors=0;
    for(int width:{600,740,1140,1800})
        for(int depth:{550,740,1040,2040,2400}) orbit(width,depth);
    std::puts("Studio coverage OK: 20 dimensions, 7 viewport ratios, full orbit and close-up transitions.");
    for(int style:{0,1,2,4})
    for(int width:{0,600,1140,1800})
    {
        solar::Build b;
        b.dwelling(style);
        if(width)
        {
            b.design.custom=true;
            b.design.roomWidth=width;
            b.design.roomDepth=width==600?550:width==1800?2400:1040;
        }
        for(auto f:{solar::Face::EG,solar::Face::OG}) if(b.has(f))
            for(int finish=0;finish<6;++finish) { check(b,f,finish); ++floors; }
    }
    std::printf("Checked %d floor cutaways, including classic and edited stair openings, six finishes.\n",floors);
}
