#include "../Source/Solarwerk/SolarEconomics.h"
#include "../Source/Solarwerk/SolarTestBench.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace solar;
constexpr auto self=Policy::Self;
void near(double actual,double expected)
{
    if(std::abs(actual-expected)>1.e-7) std::fprintf(stderr,"expected %.10f, got %.10f\n",expected,actual);
    assert(std::abs(actual-expected)<=1.e-7);
}
Build home(int style=2)
{
    Build b{Site::Garden,0,2,4};
    b.dwelling(style);
    assert(b.design.init(b));
    assert(b.design.custom && b.design.valid(b));
    return b;
}
int add(Build& b,RoomDevice a)
{
    auto& d=b.design;
    const int slot=a.furniture()?int(d.apps.size()):d.installed;
    assert(d.findSpot(b,a));
    assert(d.put(b,-1,a));
    assert(d.apps[slot]==a && d.valid(b));
    return slot;
}
void checkItems(const Life& l,const HouseDesign& d)
{
    assert(l.installed==d.installed && l.items()==int(d.apps.size()));
    for(int i=0;i<l.items();++i)
    {
        assert(l.apps[i]==d.apps[i]);
        assert((i>=l.installed)==l.apps[i].furniture());
    }
}
RoomDevice fan(Face floor)
{
    RoomDevice a{7,floor};
    a.watts=450;
    a.start=23; a.startMinute=15;
    a.end=0; a.endMinute=45;
    return a;
}
// A new plan must retain the exact approved placements on commissioning,
// including at the enlarged free-play limits for each building type.
void linkedRooms()
{
    int total=0;
    for(Site site:{Site::Garden,Site::Tile,Site::Flat,Site::Fence,Site::Wall,Site::Balcony})
    for(int model=0;model<=int(site==Site::Tile || site==Site::Flat);++model)
    {
        Build b{site,0,2,2};
        b.housePlanned=true;
        b.houseLarge=(b.roof() && model==0) || b.site==Site::Garden;
        for(int w:{b.minWidthStep(),0,b.widthLimit()})
        for(int z:{b.minDepthStep(),0,b.depthLimit()})
        {
            b.widthStep=w;
            b.depthStep=z;
            b.design={};
            assert(b.dimensionsOK() && b.design.init(b) && b.design.valid(b));
            if(b.style()!=4) assert(b.roomsFollowHouse());
            Life live;
            live.begin(b,self,2027,6,1,12.);
            checkItems(live,b.design);
            for(int i=0;i<live.items();++i)
                assert(roomFits(b,live.apps,live.items(),i,live.apps[i]));
            ++total;
        }
    }
    std::printf("HouseLife: %d layouts retain collision-free furniture from planning to operation.\n",total);
}
void previewAndMeter()
{
    for(const int style:{0,1,2,4})
    {
        auto b=home(style);
        Life preview;
        const auto level=livingFloor(b);
        auto classic=b;
        classic.design.classic();
        assert(preview.previewHouse(classic));
        assert(preview.installed==6 && !preview.furnishings);
        near(preview.scheduledKWh(),3200.);
        const double base=preview.backgroundKWh();
        assert(preview.previewHouse(b));
        checkItems(preview,b.design);
        near(preview.backgroundKWh(),base);
        const double planned=preview.scheduledKWh();

        auto& d=b.design;
        d.apps[0].watts+=120;
        d.apps[1].mode=-1;
        const int slot=add(b,fan(level));
        const double expected=planned+(.12*24.-.09*4.+.45*1.5)*365.;
        assert(preview.previewHouse(b,23.5));
        assert(preview.active && !preview.running && preview.on(slot));
        near(preview.scheduledKWh(),expected);
        near(preview.backgroundKWh(),base);
        const double previous=preview.load;
        add(b,RoomDevice{11,level});
        assert(preview.previewHouse(b,23.5));
        checkItems(preview,d);
        near(preview.load,previous);
        near(preview.scheduledKWh(),expected);

        Life live;
        live.begin(b,self,2027,12,31,23.5);
        checkItems(live,d);
        near(preview.load,live.load);
        live.autoEvents=false;
        live.advance(b,self,24.);
        near(live.total.load,expected/365.);
        near(live.total.app[slot],.45*1.5);
        near(live.total.app[1],0.);
        near(live.total.load,live.total.used+live.total.gridIn);
        live.advance(b,self,364.*24.);
        near(live.total.load,expected);
        assert(!live.removeDevice(0));
    }
    std::puts("HouseLife: four dwelling styles, original load share, furniture and midnight schedules OK");
}
void moveAndRestart()
{
    auto b=home();
    assert(twoStoreys(b));
    const int slot=add(b,fan(Face::OG));
    // Locate a valid placement on an otherwise empty part of the floor.
    // The new wall alone must invalidate it, even after commissioning.
    RoomDevice blocked=fan(Face::EG);
    bool found=false;
    for(int x=180;!found && x<960;x+=40) for(int y=-450;!found && y<480;y+=50)
    {
        blocked.x=x; blocked.y=y;
        if(!roomFits(b,b.design.apps.data(),int(b.design.apps.size()),slot,blocked)) continue;
        found=b.design.setWall(b,-1,Partition{Face::EG,blocked.x,blocked.y,120.,true,0.});
    }
    assert(found && b.design.valid(b));
    const auto plan=b.design;
    Life l;
    l.begin(b,self,2027,4,2,7.);
    assert(l.previewDevice(b,slot,7,Face::EG));
    const auto free=l.room.preview;
    l.room.preview=blocked;
    assert(!l.fits(b) && !l.placeDevice(b));
    assert(l.apps[slot].floor==Face::OG);
    l.room.preview=free;
    assert(l.placeDevice(b));
    assert(l.apps[slot].floor==Face::EG);
    l.setMode(slot,1);
    assert(l.setWatts(slot,341));
    assert(l.previewDevice(b,l.items(),11,Face::OG) && l.placeDevice(b));
    const int last=l.items()-1;
    const auto extra=l.apps[last];
    l.advance(b,self,17.);
    assert(l.restart(b,self,2028,2,29,4.));
    assert(l.apps[last]==extra && l.apps[slot].floor==Face::EG);
    assert(l.apps[slot].mode==1 && l.apps[slot].watts==341);
    near(l.total.load,0.);
    l.advance(b,self,2.);
    near(l.total.app[slot],.682);
    assert(l.removeDevice(slot) && l.restart(b,self,2029,1,1,0.));
    assert(l.installed==plan.installed-1 && l.apps[l.items()-1]==extra);
    assert(b.design==plan);
    std::puts("HouseLife: partition, floor change, move, added furnishing and removal survive time resets");
}
void compare()
{
    auto b=home();
    const int slot=add(b,fan(Face::OG));
    Life live;
    TestBench bench;
    bench.open(b,self,live,false,0);
    for(int i=0;i<3;++i) checkItems(bench.live(i),b.design);
    live.begin(b,self,2027,5,4,11.);
    live.autoEvents=false;
    live.setMode(slot,1);
    assert(live.setWatts(slot,135));
    assert(live.previewDevice(b,slot,7,Face::EG) && live.placeDevice(b));
    const auto changed=live.apps[slot];
    bench.open(b,self,live,false,0);
    assert(bench.cycle(1,1));
    assert(bench.restart(2028,2,29,22.75));
    bench.advance(24.);
    for(int i=0;i<3;++i)
    {
        const auto& homeCopy=bench.live(i);
        assert(homeCopy.apps[slot]==changed && !homeCopy.autoEvents);
        near(homeCopy.total.load,live.scheduledKWh()/365.);
        near(homeCopy.total.app[slot],.135*24.);
    }
    assert(live.total.load==0. && b.design.apps[slot].watts==450);
    std::puts("HouseLife: three clocks preserve the designed or independently edited household");
}
void projectedCosts()
{
    auto b=home();
    const auto q=quote(b,baseBudget);
    assert(q.valid());
    economics::Cache cache;
    const auto a=cache.initial(b,self,q);
    assert(a.valid);
    const auto previous=b;
    b.design.apps[0].watts=1750;
    assert(!Life::samePlanLoads(previous,b));
    const auto changed=cache.initial(b,self,q);
    assert(changed.valid && changed.annual>a.annual);
    Life live;
    live.begin(b,self,2027,1,1,0.);
    live.autoEvents=false;
    live.advance(b,self,365.*24.);
    near(changed.annual,live.total.euro());
    b.design.apps[0].mode=-1;
    assert(cache.initial(b,self,q).annual<changed.annual);
    b.design.classic();
    assert(!Life::samePlanLoads(previous,b));
    const auto classic=cache.initial(b,self,q);
    live.begin(b,self,2027,1,1,0.);
    live.autoEvents=false;
    live.advance(b,self,365.*24.);
    near(classic.annual,live.total.euro());
    std::puts("HouseLife: planned forecast invalidates on appliance changes and matches a full year");
}
void wallboxAndValidation()
{
    auto b=home();
    int kind=0;
    while(kind<roomKinds && std::string_view(roomIds[kind])!="wallbox") ++kind;
    assert(kind<roomKinds);
    Life l;
    assert(l.previewHouse(b));
    const double opening=l.scheduledKWh();
    RoomDevice wallbox{kind,Face::OG};
    wallbox.mode=1;
    const int slot=add(b,wallbox);
    l.begin(b,self,2027,6,1,13.);
    assert(l.on(slot) && l.wallbox(slot));
    near(l.scheduledKWh(),opening+.365*24.*wallbox.watts);
    EVConfig ev;
    ev.enabled=true;
    assert(l.setEV(ev) && !l.on(slot));
    near(l.scheduledKWh(),opening);
    l.advance(b,self,24.);
    near(l.total.app[slot],0.);
    ev.enabled=false;
    assert(l.setEV(ev) && l.on(slot));
    b.design.apps[slot].kind=roomKinds;
    assert(!l.previewHouse(b) && l.installed==roomDefaults);
    near(l.scheduledKWh(),3200.);
    std::puts("HouseLife: EV replaces scheduled wallbox draw and invalid plans cannot overrun the catalogue");
}
}
int main()
{
    // These checks follow the installation's exact trace: no ageing of storage or modules.
    solar::TestBench::agingDefault=false;

    // The reference figures below describe conversion alone. The storage's
    // own draw has its own test, StandbyTests.
    solar::storagecycle::setOwnDrawEnabled(false);
    linkedRooms();
    previewAndMeter();
    moveAndRestart();
    compare();
    projectedCosts();
    wallboxAndValidation();
}
