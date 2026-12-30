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

void check(const solar::Build& B,solar::Face Floor,int FloorStyle)
{
    const auto& Design=B.design;
    const bool Custom=Design.custom,Upper=Floor==solar::Face::OG,Living=Floor==solar::livingFloor(B);
    const auto opening=Custom?solar::apartment::stairs(Design):solar::apartment::stair;
    const bool steps=solar::twoStoreys(B);
    const double centreY=(opening.lo+opening.hi)*.5;
    constexpr double eps=1.e-6;
    int posts=0,rails=0,sides=0,treads=0,noses=0;
    double lastTop=-100.;
    auto Block=[&](double x,double y,double z,double d,double w,double h,int)
    {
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
    assert(posts==12*steps && rails==2*steps && sides==2*(steps && Upper));
    assert(treads==11*steps && noses==treads);
    if(steps && Upper) assert(lastTop==0.);
}
}

int main()
{
    int floors=0;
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
