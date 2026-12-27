#include "../Source/Solarwerk/SolarHousePlan.h"
#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
using namespace solar;
constexpr Face ground=Face::EG, upper=Face::OG;
constexpr double bad=std::numeric_limits<double>::quiet_NaN();

void checkPositions(const Build& b)
{
    const auto& d=b.design;
    assert(d.custom && d.changed() && d.valid(b));
    for(int i=0;i<int(d.apps.size());++i)
    {
        const auto& a=d.apps[i];
        assert(!a.builtIn(b,i) && a.furniture()==(i>=d.installed));
        assert(roomFits(b,d.apps.data(),int(d.apps.size()),i,a));
        const auto point=a.base(b);
        assert(point.x==b.house().front+a.x && point.y==a.y);
    }
}
void templates()
{
    for(Site site:{Site::Garden,Site::Tile,Site::Flat,Site::Fence,Site::Wall,Site::Balcony})
    {
        Build b{site,0,2,2};
        auto& d=b.design;
        const auto bill=quote(b,baseBudget);
        assert(bill.valid() && !d.changed() && d.valid(b));
        assert(RoomDevice(0,livingFloor(b)).builtIn(b,0));
        d.roof=1;
        d.frame=2;
        d.material=3;
        d.facade=4;
        d.wallStyle[1]=5;
        d.floorStyle[0]=4;
        assert(d.changed() && d.valid(b) && !d.custom);
        assert(d.init(b));
        checkPositions(b);
        const auto first=d;
        assert(d.installed==6 && d.apps.size()==(twoStoreys(b)?30u:18u));
        assert(d.walls.size()==(twoStoreys(b)?6u:3u));
        assert(d.init(b) && d==first);
        for(Face floor:{ground,upper}) for(int style:{0,1,2})
        {
            const auto prior=d;
            if(!roomAvailable(b,floor))
            {
                assert(!d.preset(b,floor,style) && prior==d);
                continue;
            }
            assert(d.preset(b,floor,style) && d.apps==first.apps);
            for(const auto& wall:prior.walls) if(wall.floor!=floor)
                assert(std::find(d.walls.begin(),d.walls.end(),wall)!=d.walls.end());
            checkPositions(b);
        }
        assert(d.restore(b) && d==first);
        assert(quote(b,baseBudget).total==bill.total);
        b.resetPose();
        assert(d==first);
        d.classic();
        assert(!d.custom && d.valid(b) && d.facade==4 && !d.floorStyle[0] && !d.wallStyle[1]);
        b.clearHousePlan();
        assert(!d.changed() && d.valid(b));
    }
    Build park{Site::Park,0,0,2};
    assert(!park.design.init(park) && !park.design.changed());
}

void wallsAndDoors()
{
    Build b{Site::Garden,0,2,3};
    auto& d=b.design;
    assert(d.init(b));
    const auto initial=d;
    for(auto invalid:{Partition{ground,300.,-89.,20.,true,0.},  // too short
                      Partition{ground,300.,-89.,180.,true,123.}, // short jamb
                      Partition{ground,300.,-89.,180.,true,bad},
                      Partition{ground,bad,-89.,180.,true,0.},
                      Partition{Face::Roof,300.,-89.,180.,true,0.},
                      Partition{ground,1020.,0.,200.,true,0.}, // outside
                      Partition{ground,190.,490.,120.,true,0.}, // stairs
                      Partition{ground,112.,50.,70.,true,0.}, // entry
                      Partition{ground,628.,-350.,120.,false,0.}, // refrigerator
                      Partition{ground,700.,-160.,200.,true,0.}, // blocked door
                      Partition{ground,400.,-60.,120.,false,0.}, // T into door
                      Partition{ground,500.,0.,160.,false,0.}, // cross
                      initial.walls[0]})
        assert(!d.setWall(b,-1,invalid) && d==initial);
    Partition w{ground,900.,120.,160.,true,80.};
    assert(d.setWall(b,-1,w));
    const auto last=int(d.walls.size())-1;
    w.y=143.;
    d.snap(b,last,w);
    assert(w.y==140. && d.setWall(b,last,w));
    assert(d.setWall(b,-1,{upper,900.,140.,160.,true,80.}));
    auto fan=RoomDevice(7,ground);
    fan.x=900.; fan.y=183.;
    assert(!d.put(b,-1,fan)); // free of wall, but directly in doorway approach
    w.door=0.;
    assert(d.setWall(b,last,w) && d.put(b,-1,fan));
    assert(!d.setWall(b,last,{ground,900.,140.,160.,true,80.}));
    assert(d.remove(roomDefaults));
    Partition extension{ground,1031.,143.,100.,true,0.};
    d.snap(b,-1,extension);
    assert(extension.y==140. && extension.start()==w.end() && d.setWall(b,-1,extension));
    assert(d.removeWall(last) && !d.removeWall(99));
    checkPositions(b);
}

void household()
{
    Build b{Site::Garden,0,2,3};
    auto& d=b.design;
    assert(d.init(b));
    const auto first=d;
    const auto refrigerator=d.apps[0];
    auto a=refrigerator;
    a.floor=upper;
    a.turn=1;
    a.watts=212;
    a.startMinute=13;
    assert(!d.put(b,0,a) && d==first); // upstairs sideboard
    a.x=503.;
    assert(d.put(b,0,a) && d.apps[0].floor==upper && d.apps[0].startMinute==13);
    assert(!d.remove(0));
    auto existing=d;
    a.floor=ground;
    a.x=700.;
    assert(!d.put(b,0,a) && existing==d);
    auto invalid=RoomDevice(roomKinds);
    assert(!d.put(b,-1,invalid));
    for(int kind:{6,diningKind,10,7,9,bedKind,wardrobeKind})
    {
        RoomDevice item(kind,ground);
        assert(d.findSpot(b,item) && d.put(b,-1,item));
        const int index=item.furniture()?int(d.apps.size())-1:d.installed-1;
        assert(d.apps[index]==item);
        assert(!d.put(b,-1,item)); // collision with placed copy
        assert(d.remove(index) && d==existing);
    }
    for(int i=0;i<roomCapacity-roomDefaults;++i)
    {
        RoomDevice fan(7,i%2?ground:upper);
        assert(d.findSpot(b,fan) && d.put(b,-1,fan));
    }
    RoomDevice extra(7,ground);
    assert(!d.findSpot(b,extra));
    while(int(d.apps.size())<roomObjects)
    {
        RoomDevice table(11,d.apps.size()%2?ground:upper);
        assert(d.findSpot(b,table) && d.put(b,-1,table));
    }
    assert(d.installed==roomCapacity && d.apps.size()==roomObjects && d.valid(b));
    assert(first.apps.size()==30 && first.apps[0]==refrigerator);
    assert(d.restore(b) && d==first);
    b.homeStyle=1;
    assert(!d.valid(b) && d.sync(b) && d.apps.size()==18);
    d.floorStyle[0]=3;
    b.homeStyle=4;
    assert(d.sync(b) && d.floorStyle[1]==3 && d.apps.front().floor==upper);
    b.homeStyle=2;
    assert(d.sync(b) && d.apps.size()==30);
    checkPositions(b);
}

void boundsAndEquipment()
{
    Build b{Site::Garden,0,2,3};
    auto& d=b.design;
    assert(d.init(b));
    const auto original=d;
    HouseEditor editor;
    for(int i=0;i<9;++i)
    {
        d=original;
        switch(i)
        {
            case 0: d.facade=6; break;
            case 1: d.floorStyle[1]=-1; break;
            case 2: d.apps.back().kind=roomKinds; break;
            case 3: d.apps[1].startMinute=60; break;
            case 4: d.apps[1].watts=0; break;
            case 5: d.apps[1].turn=4; break;
            case 6: d.installed=int(d.apps.size())+1; break;
            case 7: d.walls[0].door=bad; break;
            case 8: d.walls.resize(maxWalls+1); break;
        }
        assert(!d.valid(b) && !editor.valid(b) && !b.layoutOK() && !quote(b,baseBudget).valid());
    }
    d=original;
    assert(editor.valid(b));
    assert(b.placeUnit(ground) && b.unitOK());
    const auto unit=b.unitAnchor();
    RoomDevice fan(7,ground);
    fan.x=unit.u-b.house().front;
    fan.y=unit.v;
    assert(!d.put(b,-1,fan));
    assert(!d.setWall(b,-1,{ground,fan.x,fan.y,80.,true,0.}));
    b.mount={ground,b.house().front+400.,0.};
    assert(!b.unitOK()); // reserved door
    const auto& washer=d.apps[3];
    assert(washer.floor==ground && washer.kind==3);
    b.mount={ground,b.house().front+washer.x,washer.y};
    assert(!b.unitOK()); // collision follows the installed appliance after a layout change
    b.mount={};
    for(int row=0;row<5 && d.walls.size()<maxWalls;++row)
        for(int col=0;col<7 && d.walls.size()<maxWalls;++col)
            assert(d.setWall(b,-1,{ground,110.+80.*col,-463.+19.*row,60.,true,0.}));
    assert(d.walls.size()==maxWalls && !d.setWall(b,-1,{ground,900.,120.,160.,true,0.}));
    checkPositions(b);
}
void laterStation()
{
    for(bool custom:{false,true})
    {
        Game g;
        auto& b=g.cfg;
        b={Site::Garden,0,2,3};
        b.resetPose();
        if(custom) assert(b.design.init(b));
        b.mount={ground,b.house().front+475.,-240.};
        assert(b.layoutOK() && b.unitOK());
        g.step=Step::Finish;
        g.budgetCents=g.balanceCents=baseBudget;
        assert(g.beginUpgrade());
        Life l;
        l.begin(b,Policy::Self,2027,4,12,10.);
        for(int s=1;s<=2;++s)
        {
            int offer=-1;
            for(int i=0;i<g.upgradeCount();++i)
                if(g.upgradeOffer(i).pair() && g.upgradeOffer(i).unit==2) { offer=i; break; }
            const auto q=g.upgradeOffer(offer);
            auto next=b;
            assert(offer>=0 && q.station==s && retrofit::prepare(next,q));
            const int slot=l.installed;
            assert(l.previewDevice(b,l.items(),7,ground));
            l.room.preview.x=b.mount.u-b.house().front;
            l.room.preview.y=b.mount.v+next.stationOffset(s);
            assert(l.placeDevice(b));
            const auto cash=g.balanceCents;
            assert(!g.orderUpgrade(offer,&l) && cash==g.balanceCents && g.upgrade.phase==UpgradePhase::Idle);
            const auto fan=l.apps[slot];
            assert(l.removeDevice(slot) && g.orderUpgrade(offer,&l));
            for(int k=0;k<32 && g.upgrade.phase!=UpgradePhase::Idle;++k) assert(g.nextUpgrade(l));
            assert(g.upgrade.phase==UpgradePhase::Idle && b.stationCount()==s+1);
            assert(!roomFits(b,l.apps,l.items(),l.items(),fan));
        }
    }
}
}

int main()
{
    templates();
    wallsAndDoors();
    household();
    boundsAndEquipment();
    laterStation();
    std::puts("Design OK: 6 sites, 3 presets, 32 walls, 72 items, doorway, stairs, floors, equipment, invalid data and purchase checks");
}
