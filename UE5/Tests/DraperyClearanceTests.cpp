// Curtain panels behind recessed and flat windows. Depths as in
// FSolarPainter::FurnishOpening and FSolarPainter::Window.
//   clang++ -std=c++20 -O0 -ISource/Solarwerk Tests/DraperyClearanceTests.cpp
#include "SolarDrapery.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

static void flatWindows()
{
    namespace d=solar::drapery;
    assert(d::FlatThickness>=2. && d::FlatBacking>0.);
    assert(d::FlatDepth-d::FlatThickness*.5>d::FlatBacking);
    assert(d::FlatDepth+d::FlatThickness*.5<d::SashGlass);
    int hung=0,open=0;
    // Side rooms, gables, dormers, detached and semi-detached houses.
    for(double w:{96.,103.,121.,131.,143.,144.,147.})
        for(double h:{88.,110.,112.,141.,152.,164.,230.})
            for(bool bar:{false,true})
                for(bool close:{false,true})
                    for(int room=0;room<200;++room)
                        for(double side:{-1.,1.})
                        {
                            const double clearH=h-15.,clearW=w-15.;
                            const double top=bar || h>216.?h*.253-4.2:clearH*.5;
                            const auto p=d::hangFlat(clearW,clearH,top,room,side,close);
                            assert((p.strips==0)==(close && room%5==1));
                            if(!p.strips) { ++open; continue; }
                            ++hung;
                            const int folds=2+(room+(side>0.?room/3:1))%(w<130.?3:5);
                            assert(p.strips==(close?2*folds:1));
                            assert(std::abs(p.strips*p.width-folds*5.2)<1.e-9);
                            assert(p.width>=2. && p.height>=2.);
                            assert(p.lift-p.height*.5>=-clearH*.5+d::Edge-1.e-9);
                            assert(p.lift+p.height*.5<=top-d::Edge+1.e-9);
                            double last=clearW*.5-d::Edge;
                            for(int j=0;j<p.strips;++j)
                            {
                                const double c=side*(p.centre+j*p.step);
                                assert(c+p.width*.5<=last+1.e-9);
                                last=c-p.width*.5;
                                assert(last>=d::Post-1.e-9);
                            }
                        }
    assert(!d::hangFlat(12.,60.,30.,2,1.,false).strips);
    assert(!d::hangFlat(80.,60.,-29.,2,1.,true).strips);
    std::printf("Flat windows: %d panels hung, %d drawn back; %.2f cm to glass, %.2f cm to backing\n",
                hung,open,d::SashGlass-d::FlatDepth-d::FlatThickness*.5,d::FlatDepth-d::FlatThickness*.5-d::FlatBacking);
}

int main()
{
    flatWindows();
    namespace d=solar::drapery;
    // The layers stand in this order, each with room for the folds.
    assert(d::GlassBack>d::FrameBack && d::FrameBack>d::Depth && d::Depth>d::LedgeDepth && d::LedgeDepth>d::SilhouetteFront);
    int hung=0,drawn=0,narrowed=0;
    double nearFrame=1.e9,nearSide=1.e9,nearHead=1.e9,nearSill=1.e9,nearPost=1.e9,nearLedge=1.e9,nearRear=1.e9;
    // Clear openings of every window and glazed door of the houses, and beyond.
    for(double w=52.;w<=320.;w+=3.5)
        for(double h=58.;h<=262.;h+=6.)
            for(int room=0;room<64;++room)
            {
                const bool tall=h+15.>216.;
                const bool sill=!tall && w>=114.;
                const bool planted=sill && room%3!=2;
                const double at=!sill?0.:planted?(room%2?.163:-.175)*w:(room%2?-.21:.19)*w;
                const double radius=!sill?0.:planted?d::PlantRadius:d::JugRadius;
                for(double side:{-1.,1.})
                {
                    const auto p=d::hang(w,h,room,side,tall,at,radius);
                    if(!p.hung) { ++drawn; continue; }
                    ++hung;
                    // On its own side, between lining and centre post.
                    assert(p.centre*side>0.);
                    const double sideGap=w*.5-p.outer(),postGap=p.inner()-5.;
                    assert(sideGap>=1.-1.e-9 && postGap>=1.-1.e-9);
                    // Under the head and above the sill, hem included.
                    const double headGap=h*.5-p.top(),sillGap=p.hem()+h*.5;
                    assert(headGap>=1.-1.e-9 && sillGap>=1.-1.e-9);
                    // At least 2 cm behind the deepest frame face, so further behind the glass.
                    const double frameGap=d::FrameBack-p.front();
                    assert(frameGap>=2. && d::GlassBack-p.front()>=2.);
                    // In front of the furniture silhouettes.
                    const double rearGap=p.back()-d::SilhouetteFront;
                    assert(rearGap>=2.);
                    // Clear of the pot or jug on the same side; the other side is past the post.
                    if(radius>0. && at*side>0.)
                    {
                        const double ledgeGap=p.inner()-(std::abs(at)+radius);
                        assert(ledgeGap>=d::Gap-1.e-9);
                        nearLedge=std::fmin(nearLedge,ledgeGap);
                        if(p.width<w*(.098+.021*(((room+(side>0.?room/3+5:1))%9+9)%9))-1.e-9) ++narrowed;
                    }
                    // Wide enough to read as cloth, and never wider than before.
                    assert(p.width>=w*d::Least-1.e-9 && p.width<=w*.2661);
                    assert(p.scale>=.87 && p.scale<=1.111);
                    nearFrame=std::fmin(nearFrame,frameGap); nearSide=std::fmin(nearSide,sideGap);
                    nearHead=std::fmin(nearHead,headGap); nearSill=std::fmin(nearSill,sillGap);
                    nearPost=std::fmin(nearPost,postGap); nearRear=std::fmin(nearRear,rearGap);
                }
            }
    // The two rooms in nine with one side open stay that way, glazed doors keep both.
    assert(!d::hang(150.,130.,0,-1.,false,0.,0.).hung && d::hang(150.,230.,0,-1.,true,0.,0.).hung);
    assert(hung>0 && drawn>0 && narrowed>0);
    std::printf("Drapery: %d panels hung, %d drawn back, %d narrowed for the sill; nearest frame %.2f, side %.2f, head %.2f, sill %.2f, post %.2f, pot %.2f, rear %.2f cm\n",
                hung,drawn,narrowed,nearFrame,nearSide,nearHead,nearSill,nearPost,nearLedge,nearRear);
    return 0;
}
