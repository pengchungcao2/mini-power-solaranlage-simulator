#include "../Source/Solarwerk/SolarLayout.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace solar;
int positions=0;
void checkSite(Build b,Face floor,double localX,double y)
{
    const double front=b.house().front;
    const auto area=b.limits(floor);
    assert(area.lo==front+apartment::front && area.hi==front+b.design.rear() && area.side==b.design.half());
    const V origin=b.surface({floor,front+localX,y})+V{0.,0.,5000.};
    Anchor hit;
    assert(b.pickSurface(origin,{0.,0.,-1.},hit,floor));
    assert(hit.face==floor && hit.u==origin.x && hit.v==origin.y);
    b.mount=hit;
    if(!b.unitOK() || !b.route(0).valid || b.wireLength()<=0.)
        std::fprintf(stderr,"site %d, floor %d, position (%.1f, %.1f): placement %d, route %d, length %.1f\n",
            int(b.site),int(floor),localX,y,b.unitOK(),b.route(0).valid,b.wireLength());
    assert(b.unitOK() && b.endsIndoors(0));
    const auto path=b.route(0);
    assert(path.valid && path.indoorFrom>0 && path.indoorFrom<path.size-1);
    const auto a=path.points[path.indoorFrom-1],z=path.points[path.indoorFrom];
    assert(std::abs((z-a).size()-6.)<1.e-6);
    assert(std::abs(z.z-b.surface(b.mount).z-3.)<1.e-6 && std::abs(z.z-a.z)<1.e-6);
    assert((a.x==front-3. && z.x==front+3.) ||
           (a.x==b.house().back+3. && z.x==b.house().back-3.) ||
           (std::abs(a.y)==b.house().halfWidth+3. && std::abs(z.y)==b.house().halfWidth-3.));
    assert(b.wireLength()>0.);
    b.addBend(0,floor);
    assert(b.lines[0].bends==1 && b.lines[0].via[0].face==floor && b.route(0).valid);
    b.moveBend(0,0,5000.,y<0.?-5000.:5000.);
    const auto last=b.lines[0].via[0];
    assert(last.u==area.hi-4. && std::abs(last.v)==area.side-9. && b.route(0).valid);
    assert(b.insertBend(0,b.panelAnchor(0))==0);
    assert(!b.indoor(b.lines[0].via[0].face) && b.lines[0].via[1].face==floor);
    b.eraseBend(0,0);
    b.eraseBend(0,0);
    b.move(b.count,5000.,5000.);
    assert(b.mount.u==area.hi-30. && b.mount.v==area.side-49.);
    b.move(b.count,-5000.,-5000.);
    assert(b.mount.u==area.lo+30. && b.mount.v==49.-area.side);
    assert(!b.pickSurface({area.hi+1.,0.,origin.z},{0.,0.,-1.},hit,floor));
    assert(!b.pickSurface({area.lo,area.side+1.,origin.z},{0.,0.,-1.},hit,floor));
    ++positions;
}

void legacy(const Build& b,Face floor)
{
    // Sample all previously eligible parts of the old front-room mask.
    // Existing coordinates, not only the new rear positions, must work.
    for(int x=90;x<=620;x+=5) for(int y=-350;y<=350;y+=5)
    {
        bool clear=!apartment::wall(x,y,30.,49.);
        for(const auto& r:living) if(r.overlaps(x,y,30.,49.)) clear=false;
        if(clear) assert(roomClear(b,floor,x,y));
    }
}
}

int main()
{
    for(const auto site:{Site::Garden,Site::Tile,Site::Flat,Site::Wall,Site::Fence,Site::Balcony})
    {
        Build b{site,0,2,2};
        b.resetPose();
        for(Face floor:{Face::EG,Face::OG})
        {
            auto placed=b;
            if((floor==Face::EG && site==Site::Balcony) || (floor==Face::OG && site==Site::Flat))
            {
                Anchor hit;
                assert(!b.has(floor) && !placed.placeUnit(floor));
                assert(!b.pickSurface({b.house().front+966.,470.,2000.},{0.,0.,-1.},hit,floor));
                continue;
            }
            assert(b.has(floor) && placed.placeUnit(floor) && placed.unitOK());
            legacy(b,floor);
            const bool main=floor==livingFloor(b);
            const double x=main?966.:apartment::mirrorX-966.;
            for(double y:{-470.,470.}) checkSite(b,floor,x,y);
            assert(!roomClear(b,floor,apartment::spine,30.));
            assert(!roomClear(b,floor,main?847.:apartment::mirrorX-847.,main?-443.:443.));
            if(twoStoreys(b)) assert(!roomClear(b,floor,170.,491.));
        }
        assert(b.design.init(b));
        while(int(b.design.apps.size())>roomDefaults) assert(b.design.remove(roomDefaults));
        b.design.walls.clear();
        assert(b.design.resize(b,1800,2400));
        for(Face floor:{Face::EG,Face::OG}) if(b.has(floor))
        {
            for(double y:{-810.,810.}) checkSite(b,floor,b.design.rear()-76.,y);
            auto furnished=b;
            assert(furnished.design.setWall(furnished,-1,{floor,2010.,740.,235.,true,0.}));
            furnished.mount={floor,b.house().front+2010.,740.};
            assert(!furnished.unitOK());
            if(twoStoreys(b))
            {
                furnished.mount.face=floor==Face::EG?Face::OG:Face::EG;
                assert(furnished.unitOK());
            }
        }
        assert(b.design.resize(b,600,550));
        for(Face floor:{Face::EG,Face::OG}) if(b.has(floor))
        {
            auto small=b;
            assert(small.placeUnit(floor) && small.unitOK() && small.wireLength()>0.);
            small.mount={floor,b.house().front+900.,0.};
            assert(!small.unitOK());
        }
    }
    std::printf("Indoor equipment: %d rear/side placements, 6 homes, tenant/floor restrictions, old mask, walls and routes OK\n",positions);
}
