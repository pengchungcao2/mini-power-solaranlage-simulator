#include "../Source/Solarwerk/SolarLayout.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace solar;
constexpr Face ground=Face::EG,upper=Face::OG;

void checkFloor(const Build& b,const HouseDesign& before)
{
    const auto& d=b.design;
    assert(d.custom && d.changed() && d.valid(b));
    assert(d.rear()==45.+d.roomDepth && d.half()*2.==d.roomWidth && d.centre()==45.+d.roomDepth*.5);
    assert(d.apps.size()==before.apps.size() && d.installed==before.installed);
    for(int i=0;i<int(d.apps.size());++i)
    {
        const auto& a=d.apps[i];
        auto copy=before.apps[i];
        copy.x=a.x;
        copy.y=a.y;
        copy.turn=a.turn;
        assert(a==copy); // same type, floor, schedule, power and operating mode
        assert(a.dx()*a.dy()==before.apps[i].dx()*before.apps[i].dy());
        assert(roomFits(b,d.apps.data(),int(d.apps.size()),i,a));
        assert(a.x-a.dx()>=45.-1.e-7 && a.x+a.dx()<=d.rear()+1.e-7);
        assert(std::abs(a.y)+a.dy()<=d.half()+1.e-7);
    }
    const auto steps=apartment::stairs(d);
    assert(steps.left==65. && steps.right==324. && steps.hi==d.half()-16. && steps.hi-steps.lo==118.);
    assert(apartment::fixed(b,180.,d.half()-72.,15.,15.)==twoStoreys(b));
    assert(!roomClear(b,livingFloor(b),95.,25.));
    for(const auto& wall:d.walls) if(wall.door)
    {
        const double axis=wall.start()+wall.door;
        assert(wall.door>=60. && wall.length-wall.door>=60.-1.e-7 && Partition::opening==90.);
        RoomDevice a(7,wall.floor);
        a.x=wall.alongX?axis:wall.x;
        a.y=wall.alongX?wall.y:axis;
        assert(!roomFits(b,nullptr,0,0,a));
        assert(!roomClear(b,wall.floor,a.x,a.y));
    }
}

void shells()
{
    int total=0;
    for(Site site:{Site::Garden,Site::Tile,Site::Flat,Site::Fence,Site::Wall,Site::Balcony})
    for(int model=0;model<=int(site==Site::Tile || site==Site::Flat);++model)
    {
        Build b{site,0,2,2};
        b.housePlanned=true;
        b.houseLarge=(b.roof() && model==0) || b.site==Site::Garden;
        auto& d=b.design;
        assert(!d.changed() && d.valid(b));
        assert(d.roomWidth==1140 && d.roomDepth==1040);
        assert(d.init(b));
        if(b.style()==4) assert(d.roomWidth==1140 && d.roomDepth==1040 && !b.roomsFollowHouse());
        else assert(b.roomsFollowHouse() && d.roomWidth==d.shellWidth(b) && d.roomDepth==d.shellDepth(b));
        const auto original=d;
        for(int w=b.minWidthStep();w<=Build::maxWidthStep;++w)
        for(int z=b.minDepthStep();z<=Build::maxDepthStep;++z)
        {
            b.widthStep=w;
            b.depthStep=z;
            d=original;
            const auto h=b.house();
            HouseDesign fresh;
            assert(fresh.init(b) && fresh.valid(b));
            if(b.style()!=4)
            {
                assert(fresh.roomWidth==std::lround(2.*h.halfWidth-60.));
                assert(fresh.roomDepth==std::lround(h.back-h.front-60.));
            }
            else assert(fresh.roomWidth==1140 && fresh.roomDepth==1040);
            assert(d.matchShell(b));
            assert(d.roomWidth==std::lround(2.*h.halfWidth-60.));
            assert(d.roomDepth==std::lround(h.back-h.front-60.));
            auto matched=d;
            assert(d.matchShell(b) && d==matched);
            assert(h.back==b.house().back && h.halfWidth==b.house().halfWidth);
            checkFloor(b,original);
            for(Face floor:{ground,upper}) if(b.has(floor))
                for(int style:{0,1,2}) assert(d.preset(b,floor,style));
            assert(d.restore(b));
            assert(d.roomWidth==matched.roomWidth && d.roomDepth==matched.roomDepth);
            checkFloor(b,original);
            ++total;
        }
    }
    std::printf("Matched %d exterior sizes, including minimum, default and maximum on six sites.\n",total);
}

void customSizes()
{
    for(Site site:{Site::Garden,Site::Tile,Site::Flat,Site::Fence,Site::Wall,Site::Balcony})
    {
        Build b{site,0,2,2};
        auto& d=b.design;
        assert(d.init(b));
        d.apps[0].watts=324;
        d.apps[1].startMinute=29;
        d.apps[4].mode=-1;
        d.floorStyle[0]=4;
        d.wallStyle[1]=3;
        d.material=2;
        const auto old=d;
        assert(d.resize(b,1140,1040) && old==d);
        for(int w:{600,887,1800}) for(int z:{550,733,2400})
        {
            d=old;
            assert(d.resize(b,w,z));
            assert(d.roomWidth==w && d.roomDepth==z && d.walls.size()==old.walls.size());
            assert(d.floorStyle[0]==4 && d.wallStyle[1]==3 && d.material==2);
            checkFloor(b,old);
            for(Face floor:{ground,upper}) if(b.has(floor))
                for(int style:{0,1,2}) assert(d.preset(b,floor,style));
            checkFloor(b,old);
            assert(d.restore(b) && d.valid(b) && d.roomWidth==w && d.roomDepth==z);
            Partition moving{livingFloor(b),3000.,2000.,160.,true,0.};
            d.snap(b,-1,moving);
            assert(moving.x+moving.dx()==d.rear() && moving.y+moving.dy()==d.half());
        }
        RoomDevice a(7,livingFloor(b));
        a.x=2300.;
        a.y=800.;
        assert(d.findSpot(b,a) && a.x>apartment::rear && a.y>apartment::half);
        assert(d.put(b,-1,a));
        d.classic();
        assert(!d.custom && d.valid(b) && d.roomWidth==1140 && d.roomDepth==1040);
        d.roomWidth=1141;
        assert(d.changed() && !d.valid(b));
    }
}

void kitchen()
{
    Build b{Site::Tile,0,2,2};
    auto& d=b.design;
    auto check=[&]()
    {
        assert(d.valid(b));
        double back=0.,edge=0.;
        constexpr int row[]={0,drawerKind,2,sinkKind,5};
        for(int kind:row)
        {
            const auto part=std::find_if(d.apps.begin(),d.apps.end(),[&](const RoomDevice& a)
            { return a.floor==ground && a.kind==kind; });
            assert(part!=d.apps.end() && !part->turn);
            if(!kind) back=part->x+part->dx();
            else
            {
                assert(std::abs(back-part->x-part->dx())<1.e-6);
                const double space=part->y-part->dy()-edge;
                assert(space>=2. && space<=3.);
            }
            edge=part->y+part->dy();
        }
    };
    for(int width:{910,1000,1140,1160})
    {
        d.classic();
        assert(d.resize(b,width,1040));
        check();
        auto fridge=d.apps.front();
        fridge.x-=90.;
        assert(d.put(b,0,fridge) && d.init(b) && d.apps.front()==fridge);
        assert(d.restore(b));
        check();
    }
    d.classic();
    assert(d.resize(b,600,550) && d.valid(b));
    assert(d.restore(b) && d.valid(b));
}

void clearances()
{
    int pairs=0;
    Build b{Site::Tile,0,2,2};
    auto& d=b.design;
    d.custom=true;
    for(int width:{600,887,1800})
    {
        d.roomWidth=width;
        d.roomDepth=width==600?550:width==887?733:2400;
        for(Face floor:{ground,upper})
        for(int i=0;i<roomKinds;++i) for(int turn=0;turn<4;++turn)
        {
            RoomDevice a(i,floor);
            a.turn=turn;
            const auto stair=apartment::stairs(d);
            a.x=stair.right+a.dx();
            a.y=stair.lo-a.dy();
            assert(roomFits(b,nullptr,0,0,a));
            a.x-=.1;
            a.y+=.1;
            assert(!roomFits(b,nullptr,0,0,a));
            a.x=d.rear()-a.dx();
            a.y=0.;
            assert(roomFits(b,nullptr,0,0,a));
            a.x+=.1;
            assert(!roomFits(b,nullptr,0,0,a));

            // A wall's opening must stay clear on both sides of the leaf.
            a.y=-130.;
            d.walls.push_back({floor,330.,a.y,240.,false,120.});
            for(double sign:{-1.,1.})
            {
                a.x=330.+sign*(Partition::opening*.5+a.dx()+2.);
                assert(roomFits(b,nullptr,0,0,a));
                a.x-=sign*.1;
                assert(!roomFits(b,nullptr,0,0,a));
            }
            d.walls.clear();

            // At the minimum room size place every ordered pair on each
            // axis with the exact two centimetre gap, then encroach.
            if(width!=600) continue;
            for(int j=0;j<roomKinds;++j) for(int spin=0;spin<4;++spin)
            for(bool alongX:{false,true})
            {
                RoomDevice other(j,floor);
                other.turn=spin;
                a.x=alongX?144.+a.dx():435.;
                a.y=alongX?0.:-d.half()+5.+a.dy();
                other.x=alongX?a.x+a.dx()+other.dx()+2.:a.x;
                other.y=alongX?a.y:a.y+a.dy()+other.dy()+2.;
                assert(roomFits(b,nullptr,0,0,a));
                assert(roomFits(b,&a,1,1,other));
                (alongX?other.x:other.y)-=.25;
                assert(!roomFits(b,&a,1,1,other));
                other.floor=floor==ground?upper:ground;
                assert(roomFits(b,&a,1,1,other));
                ++pairs;
            }
        }
    }
    std::printf("Checked %d rotated item pairs, two axes, both storeys and three room sizes for doors, walls and stairs.\n",pairs);
}

void transactions()
{
    Build b{Site::Garden,0,2,2};
    auto& d=b.design;
    assert(d.init(b));
    while(int(d.apps.size())>roomDefaults) assert(d.remove(roomDefaults));
    d.walls.clear();
    assert(d.setWall(b,-1,{ground,420.,480.,150.,true,75.}));
    auto first=d;
    assert(d.resize(b,800,720)); // The raw scaled wall would cross the stairs.
    assert(d.walls.size()==1 && d.walls[0].door>0.);
    checkFloor(b,first);
    auto compact=d;
    for(int w:{-1,599,1801}) assert(!d.resize(b,w,700) && d==compact);
    for(int z:{-1,549,2401}) assert(!d.resize(b,900,z) && d==compact);
    b.widthStep=Build::maxWidthStep+1;
    assert(!d.matchShell(b) && d==compact);
    b.widthStep=0;
    d.walls.clear();
    assert(d.resize(b,1800,2400));
    // The aligned refrigerator and dishwasher now occupy the first 30 cm
    // of the old bed grid. Occupied drops must still leave the plan intact.
    const auto appliances=d;
    for(int slot:{0,2})
    {
        RoomDevice blocked(bedKind,ground);
        blocked.x=d.apps[slot].x;
        blocked.y=d.apps[slot].y;
        assert(!d.put(b,-1,blocked) && d==appliances);
    }
    for(int i=0;i<16;++i)
    {
        RoomDevice bed(bedKind,ground);
        bed.x=1600.+(i%4)*216.;
        bed.y=-755.+(i/4)*176.;
        assert(d.put(b,-1,bed));
    }
    const auto crowded=d;
    assert(!d.resize(b,600,550) && d==crowded && d.valid(b));
    assert(d.restore(b) && d.resize(b,600,550));
    b.homeStyle=1;
    assert(d.sync(b) && d.valid(b) && d.apps.size()==18 && d.roomDepth==550);
    b.homeStyle=4;
    assert(d.sync(b) && d.valid(b) && d.apps[0].floor==upper);
    b.homeStyle=2;
    assert(d.sync(b) && d.valid(b) && d.apps.size()==30 && d.roomWidth==600);
}
}

int main()
{
    kitchen();
    clearances();
    shells();
    customSizes();
    transactions();
    std::puts("Room dimensions OK: fixed furniture sizes, 90 cm doors, stair alignment, presets, level changes and atomic rejection.");
}
