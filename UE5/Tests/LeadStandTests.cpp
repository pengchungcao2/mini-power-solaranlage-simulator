// Standalone, no engine runtime. All distances below are in centimetres.
// The drawn lead against the tiles and against the front wall: the paid
// route stays where it was surveyed, routing::stand moves only what is drawn.
#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace solar;
Build roofJob(int count,int unit,Face seat)
{
    Game g;
    auto& b=g.cfg;
    b.assignJob(int(Site::Tile));
    b.panel=0;
    b.count=count;
    b.unit=unit;
    b.configureStations();
    g.plan(true);
    assert(b.placeUnit(seat));
    b.optimize(false);
    assert(b.layoutOK() && b.unitOK());
    return b;
}
// Height of a point over the pitched roof plane, along its normal.
double overRoof(const Home& h,V q)
{
    return (q.z-h.roofZ(q.x))*std::cos(h.slope*rad);
}
bool onRoofRun(const Home& h,V q)
{
    return h.slope>0. && q.x>=h.left-.01 && q.x<=h.right+.01 && std::abs(q.z-h.roofZ(q.x)-3./std::cos(h.slope*rad))<.08;
}
bool onWallRun(const Home& h,V q)
{
    return std::abs(q.x-(h.front-3.))<.08 && q.z<=h.edgeZ-28.92;
}
}

int main()
{
    // The widest jacket drawn on a finished run, and the thin pair of a
    // module inverter with its offset of 0.27 cm towards the surface.
    constexpr double jacket=.63,pairLow=.27+.31;
    int roofPoints=0,wallPoints=0,others=0;
    for(Face seat:{Face::EG,Face::Facade,Face::Ground})
        for(int unit:{0,3})
            for(int count:{2,4})
            {
                Game probe;
                probe.cfg.assignJob(int(Site::Tile));
                if(!probe.cfg.has(seat)) continue;
                const Build b=roofJob(count,unit,seat);
                const auto h=b.house();
                for(int i=0;i<b.count;++i)
                {
                    const auto w=b.route(i);
                    assert(w.valid);
                    for(int k=0;k<w.size;++k)
                    {
                        const V q=w.points[k],d=routing::stand(h,q);
                        if(onRoofRun(h,q))
                        {
                            ++roofPoints;
                            // Along the normal only, by the lift.
                            assert(std::abs(overRoof(h,d)-3.-routing::leadRoofLift)<1.e-6);
                            assert(std::abs((d-q).size()-routing::leadRoofLift)<1.e-9 && d.y==q.y);
                            // Centre a jacket radius and 4 mm over the crest of the rolls.
                            assert(overRoof(h,d)-std::max(jacket,pairLow)>=routing::tileCrest+.4);
                        }
                        else if(onWallRun(h,q))
                        {
                            ++wallPoints;
                            assert(std::abs(d.x-(h.front-3.-routing::leadWallOut))<1.e-9 && d.y==q.y && d.z==q.z);
                            // A jacket radius and 3 mm off the deepest cladding.
                            assert(h.front-d.x-std::max(jacket,pairLow)>=routing::claddingDepth+.3);
                        }
                        else
                        {
                            ++others;
                            assert((d-q).size()==0.);
                        }
                        // A moved point is not moved again.
                        assert((routing::stand(h,d)-d).size()==0.);
                    }
                    // Two neighbours on the same run keep their straight line:
                    // the segment between them is lifted as a whole.
                    for(int k=1;k<w.size;++k)
                    {
                        const V a=w.points[k-1],z=w.points[k];
                        if(onRoofRun(h,a) && onRoofRun(h,z) && (a.x<h.ridge())==(z.x<h.ridge()))
                        {
                            const V mid=(routing::stand(h,a)+routing::stand(h,z))*.5;
                            assert(std::abs(overRoof(h,mid)-3.-routing::leadRoofLift)<1.e-6);
                        }
                        if(onWallRun(h,a) && onWallRun(h,z))
                            assert(std::abs(routing::stand(h,a).x-routing::stand(h,z).x)<1.e-9);
                    }
                    // The paid length is the surveyed one.
                    double cm=0.;
                    for(int k=1;k<w.size;++k) cm+=(w.points[k]-w.points[k-1]).size();
                    assert(std::abs(cm-w.cm)<1.e-6);
                }
            }
    assert(roofPoints>0 && wallPoints>0 && others>0);
    // A flat roof has no rolls to clear: nothing rises there.
    {
        Home flat;
        flat.left=0.; flat.right=800.; flat.front=20.; flat.back=780.; flat.edgeZ=300.; flat.slope=0.;
        const V q{400.,0.,303.};
        assert((routing::stand(flat,q)-q).size()==0.);
        const V wall{17.,50.,120.};
        assert(std::abs(routing::stand(flat,wall).x-(17.-routing::leadWallOut))<1.e-9);
    }
    std::printf("lead stand-off: %d roof, %d wall, %d other points; drawn jacket clear of tile crest and cladding, paid route unchanged\n",
                roofPoints,wallPoints,others);
    return 0;
}
