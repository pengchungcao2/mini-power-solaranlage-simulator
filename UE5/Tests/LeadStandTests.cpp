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
int checkWall(const Build& b,const Wire& w)
{
    assert(w.valid);
    Opening panes[8];
    const int count=b.openings(panes);
    const auto h=b.house();
    const routing::Strip sheet(b);
    auto onWall=[&](V p){
        const auto q=sheet.point(sheet.pin({Face::Facade,p.z,p.y}));
        return (q-p).size()<1.e-6 && p.z>=3. && p.z<=h.edgeZ-29.;
    };
    int wallRuns=0;
    for(int k=1;k<w.size;++k)
    {
        const auto a=w.points[k-1],z=w.points[k];
        if(!onWall(a) || !onWall(z)) continue;
        ++wallRuns;
        assert(std::abs(a.y-z.y)<1.e-6 || std::abs(a.z-z.z)<1.e-6);
        for(int j=0;j<count;++j)
        {
            const auto o=panes[j];
            const routing::Rect keepOut{o.base()-12.,o.top()+12.,o.y-o.halfWidth()-12.,o.y+o.halfWidth()+12.};
            assert(!keepOut.cuts({a.z,a.y},{z.z,z.y}));
        }
    }
    return wallRuns;
}

void wallTurns()
{
    Build b{Site::Tile,0,3,4};
    b.homeStyle=0;
    b.resetPose();
    b.mount={Face::Facade,147.,-473.};
    assert(b.layoutOK());
    // This clear lane must not start shifting sideways on the fascia.
    // It turns in front of the rack at the height of the actual PV port.
    assert(b.insertBend(0,{Face::Roof,60.,-425.})==0);
    const auto w=b.route(0);
    assert(checkWall(b,w)>=2);
    const auto port=b.wireFinish(0);
    const double wall=b.house().front-3.;
    bool turned=false,lip=false,belt=false;
    for(int k=2;k<w.size;++k)
    {
        const auto a=w.points[k-2],z=w.points[k-1],e=w.points[k];
        if((z-V{wall,-425.,b.house().edgeZ-29.}).size()<1.e-6) lip=true;
        if(!turned && lip) assert(std::abs(z.y+425.)<1.e-6);
        if((z-V{wall-8.,-425.,298.}).size()<1.e-6) belt=true;
        if((z-V{wall,-425.,port.z}).size()>1.e-6) continue;
        assert(a.z>z.z && std::abs(a.y-z.y)<1.e-6);
        assert((e-V{wall,port.y,port.z}).size()<1.e-6);
        turned=true;
    }
    assert(turned && lip && belt);
    // Obstructed drops above each of the window bays and the front door.
    for(double y:{-277.,12.,279.,468.})
    {
        b.lines[0].via[0].v=y;
        assert(checkWall(b,b.route(0))>=3);
    }
    // A pin in the old, narrower clearance band is retained in the save
    // but its visible handle and the route now meet at the 12 cm limit.
    b.lines[0].via[0]={Face::Facade,150.,105.};
    const auto snapped=b.bendPoint(0,0);
    assert(snapped.y==111.5 && b.lines[0].via[0].v==105.);
    const auto pinned=b.route(0);
    assert(checkWall(b,pinned)>=2);
    bool found=false;
    for(int i=0;i<pinned.size;++i) found|=(pinned.points[i]-snapped).size()<1.e-6;
    assert(found);
    b.lines[0].via[0].v=12.;
    assert(!b.route(0).valid);
    b.eraseBend(0,0);
    // A cabinet can fit immediately below a flower box. Approach it
    // under the arms, instead of invalidating a paid wall position.
    b.mount={Face::Facade,299.,-291.};
    assert(b.layoutOK());
    for(int i=0;i<b.count;++i) assert(checkWall(b,b.route(i))>0);

    // A side-mounted input is below the top of the case. Its flexible
    // tail must not drag the long horizontal span up to the lid.
    for(int model:{0,2,4,6})
    {
        b.unit=model;
        b.count=model?4:2;
        b.resetPose();
        b.mount={Face::Facade,147.,-473.};
        assert(b.insertBend(0,{Face::Roof,60.,-540.})==0);
        const auto side=b.route(0);
        assert(checkWall(b,side)>=2);
        const auto inlet=b.microPV()?b.wireFinish(0):routing::solixPort(b,0).seat(b);
        assert((side.points[side.size-1]-inlet).size()<1.e-6);
        const auto level=inlet.z;
        bool horizontal=false;
        for(int j=1;j<side.size;++j)
        {
            const auto a=side.points[j-1],z=side.points[j];
            if(onWallRun(b.house(),a) && onWallRun(b.house(),z) && std::abs(a.y-z.y)>10. &&
               std::abs(a.z-level)<1.e-6 && std::abs(z.z-level)<1.e-6) horizontal=true;
        }
        assert(horizontal);
    }
}
}

int main()
{
    wallTurns();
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
                const auto order=quote(b,baseBudget);
                assert(order.schedule.runs==b.count);
                double measured=0.;
                for(int i=0;i<b.count;++i)
                {
                    const auto w=b.route(i);
                    assert(w.valid);
                    checkWall(b,w);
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
                    assert(std::abs(cm-order.schedule.cutCm[i])<1.e-6);
                    measured+=cm;
                }
                assert(std::abs(measured-order.measured)<1.e-6);
                assert(std::abs(measured-b.purchasedWireLength())<1.e-6);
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
    std::printf("lead stand-off: %d roof, %d wall, %d other points; square drops, 12 cm clearance and surveyed lengths OK\n",
                roofPoints,wallPoints,others);
    return 0;
}
