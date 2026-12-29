// Curtain panels behind the recessed windows: SolarDrapery.h against the
// layers of the opening. Depths as in FSolarPainter::FurnishOpening.
//   clang++ -std=c++20 -O0 -ISource/Solarwerk Tests/DraperyClearanceTests.cpp
#include "SolarDrapery.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

int main()
{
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
