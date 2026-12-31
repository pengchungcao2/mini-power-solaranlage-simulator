#include "../Source/Solarwerk/SolarApproach.h"
#include <cassert>
#include <cstdio>
#include <memory>

using namespace solar;

static void walkStraight(Game& g)
{
    for(int i=0;i<600 && g.distance()>g.range()*.92;++i)
    {
        const auto d=g.target()-g.eye();
        const double flat=std::sqrt(d.x*d.x+d.y*d.y);
        if(flat<1.) break;
        const auto before=g.feet;
        g.walk({6.*d.x/flat,6.*d.y/flat,0.});
        if((g.feet-before).size()<.01) break;
    }
}

int main()
{
    auto state=std::make_unique<Game>();
    auto& g=*state;
    g.cfg=Build{Site::Tile,0,0,2};
    g.cfg.dwelling(0);
    g.cfg.resetPose();
    g.stage=Stage::Work;
    g.step=Step::Clamp;
    g.index=0;
    int blocked=0,reachable=0;
    // A straight line to the clamp can end at the edge of a neighbouring
    // panel. Try both frame ends, starting from either side of the array.
    for(int joint=0;joint<2;++joint)
    {
        g.fastener=joint;
        for(int x=40;x<=400;x+=60) for(int y=-380;y<=380;y+=55)
        {
            if(!g.cfg.canWalk(x,y,true,true)) continue;
            g.feet={double(x),double(y),g.cfg.deck(x)};
            walkStraight(g);
            const auto before=g.feet;
            if(g.distance()<=g.range())
            {
                ++reachable;
                assert(!approachRoofClamp(g));
                assert((g.feet-before).size()==0.);
                continue;
            }
            assert(g.use(false,.1,true)==Result::OutOfReach);
            g.editing=true;
            assert(!approachRoofClamp(g) && (g.feet-before).size()==0.);
            g.editing=false;
            if(!approachRoofClamp(g))
            {
                assert((g.feet-before).size()==0.);
                continue;
            }
            ++blocked;
            assert(g.distance()<=g.range() && g.cfg.canWalk(g.feet.x,g.feet.y,true,true));
            assert(g.fastener==joint && g.step==Step::Clamp && !g.driver && !g.detail && g.torque==0.);
            assert(g.use(true,.1,true)==Result::NeedDriver);
        }
    }
    assert(blocked>0 && reachable>0);
    g.feet={9999.,9999.,0.};
    assert(!approachRoofClamp(g) && g.feet.x==9999. && g.feet.y==9999.);
    std::printf("PASS roof clamps: %d recovered, %d straight, no automatic fastening\n",blocked,reachable);
}
