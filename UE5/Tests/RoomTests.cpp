#include "../Source/Solarwerk/SolarLife.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using namespace solar;
constexpr Policy self=Policy::Self;

void closeEnough(double a,double b)
{
    if(std::abs(a-b)>1.e-7) std::fprintf(stderr,"expected %.10f, got %.10f\n",b,a);
    assert(std::abs(a-b)<1.e-7);
}

void physicalLayout()
{
    int placements=0,picks=0;
    for(int style:{0,1,2,4})
    {
        Build b;
        b.dwelling(style);
        b.unit=0;
        Life base;
        base.begin(b,self,2027,6,1,12.);
        for(int i=0;i<base.installed;++i)
        {
            assert(base.apps[i].floor==livingFloor(b));
            assert(roomFits(b,base.apps,base.installed,i,base.apps[i]));
        }
        for(auto floor:{Face::EG,Face::OG})
        {
            const bool available=floor==Face::EG?style!=4:style!=1;
            assert(roomAvailable(b,floor)==available);
            if(!available)
            {
                assert(!base.previewDevice(b,base.installed,7,floor));
                continue;
            }
            // The cabinet and household editors share the accessible storeys.
            assert(b.has(floor));
            for(int kind=0;kind<roomKinds;++kind) if(catalogue[kind].watts)
            {
                auto t=base;
                const int slot=t.installed;
                assert(t.previewDevice(b,slot,kind,floor) && t.fits(b));
                closeEnough(t.load,base.load);
                assert(t.installed==slot && t.placeDevice(b));
                assert(t.installed==slot+1 && t.apps[slot].kind==kind);
                assert(t.apps[slot].floor==floor && t.layoutDirty);
                for(int turn=0;turn<4;++turn)
                {
                    auto d=t.apps[slot];
                    d.turn=turn;
                    const auto p=d.base(b),front=d.front();
                    const auto eye=p+front*300.+V{0.,0.,d.model().height*.5};
                    double nearest=1.e7;
                    assert(d.pickBody(b,eye,front*(-1.),nearest));
                    closeEnough(nearest,300.-d.model().depth*.5);
                    assert(!d.pickBody(b,eye,front,nearest));
                    assert(!d.pickBody(b,eye,V{},nearest));
                    const auto side=V{-front.y,front.x,0.}*(d.model().width*.5+1.);
                    assert(!d.pickBody(b,eye+side,front*(-1.),nearest));
                    closeEnough((d.marker(b)-p).dot(front),d.model().depth*.5+7.);
                    nearest=1.e7;
                    assert(d.pickBody(b,p+V{0.,0.,300.},{0.,0.,-1.},nearest));
                    closeEnough(nearest,300.-d.model().height);
                    auto behind=d;
                    behind.x-=front.x*200.;
                    behind.y-=front.y*200.;
                    nearest=1.e7;
                    assert(behind.pickBody(b,eye,front*(-1.),nearest));
                    assert(d.pickBody(b,eye,front*(-1.),nearest));
                    assert(!behind.pickBody(b,eye,front*(-1.),nearest));
                    ++picks;
                }
                assert(!t.placeDevice(b));
                t.setMode(slot,1);
                closeEnough(t.load,base.load+catalogue[kind].watts);
                t.setMode(slot,-1);
                closeEnough(t.load,base.load);
                assert(t.previewDevice(b,t.installed,kind,floor));
                t.room.preview=t.apps[slot];
                assert(!t.fits(b) && !t.placeDevice(b));
                t.room.preview.x=-30.;
                assert(!t.placeDevice(b));
                t.room.preview.x=155.;
                t.room.preview.y=-138.; // dining table or bed
                assert(!t.placeDevice(b));
                t.room.close();
                assert(t.installed==slot+1 && t.removeDevice(slot));
                assert(t.installed==slot && !t.removeDevice(0));
                ++placements;
            }
        }
    }
    assert(placements==6*poweredKinds);
    std::printf("SolarRooms: %d model/floor placements and collisions, %d rotated selection tests OK\n",placements,picks);
}

void furnishings()
{
    int placements=0;
    for(int style:{0,1,2,4})
    {
        Build b;
        b.dwelling(style);
        for(auto floor:{Face::EG,Face::OG}) if(roomAvailable(b,floor))
            for(int kind=0;kind<roomKinds;++kind) if(!catalogue[kind].watts)
            {
                Life t;
                t.begin(b,self,2027,6,1,12.);
                const auto load=t.load;
                assert(t.previewDevice(b,t.items(),kind,floor) && t.fits(b));
                assert(t.placeDevice(b) && t.furnishings==1 && t.installed==6);
                assert(t.apps[6].kind==kind && !t.on(6));
                t.setMode(6,1);
                closeEnough(t.load,load);
                assert(t.previewDevice(b,t.items(),kind,floor));
                t.room.preview=t.apps[6];
                assert(!t.placeDevice(b));
                assert(t.previewDevice(b,t.items(),6,floor) && t.placeDevice(b));
                assert(t.installed==7 && t.apps[6].kind==6 && t.apps[7].kind==kind);
                closeEnough(t.load,load+180.);
                assert(t.removeDevice(6) && t.apps[6].kind==kind);
                assert(t.previewDevice(b,6,kind,floor));
                t.room.preview.turn=1;
                t.room.preview.x=426.;
                t.room.preview.y=0.;
                assert(t.placeDevice(b));
                assert(t.apps[6].turn==1 && t.removeDevice(6));
                assert(t.installed==6 && t.furnishings==0);
                closeEnough(t.load,load);
                ++placements;
            }
    }
    assert(placements==6*furnitureKinds);
    std::printf("SolarRooms: %d unmetered furniture/floor placements OK\n",placements);
}

void cutaway()
{
    static_assert(furnitureCapacity==48 && roomObjects==72);
    for(int page=0;page<furniturePages;++page)
        for(int row=0;row<furnitureRows;++row)
        {
            const int k=roomKindAt(page,row,true);
            assert(k>=0 && k<roomKinds && !catalogue[k].watts);
            for(int i=0;i<k;++i) assert(std::string_view(roomIds[i])!=roomIds[k]);
        }
    static_assert(roomKindAt(0,3,true)==bedKind && roomKindAt(0,4,true)==wardrobeKind);
    static_assert((apartment::rear-apartment::front)*2.*apartment::half==1185600.);
    Build b;
    b.dwelling(2);
    b.unit=0;
    assert(twoStoreys(b));
    Life t;
    t.begin(b,self,2027,6,1,12.);
    const double initial=t.load;
    auto place=[&](Face floor,int kind,int x,int y)
    {
        assert(t.previewDevice(b,t.items(),kind,floor));
        auto& d=t.room.preview;
        d.x=x; d.y=y;
        return t.placeDevice(b);
    };
    for(auto floor:{Face::EG,Face::OG})
    {
        for(const auto& r:apartment::dividers)
            assert(!place(floor,7,int((r.left+r.right)*.5),int((r.lo+r.hi)*.5)));
        assert(!place(floor,7,192,486)); // stair bay
        assert(!place(floor,7,870,560)); // outside floor
        const bool low=floor==Face::EG;
        assert(!place(floor,7,low?847:918,low?-443:443)); // fixed bed
        assert(!place(floor,7,low?1044:721,low?-298:298)); // built-in wardrobe
        assert(place(floor,11,490,-481)); // same coordinates on separate floors
        assert(!place(floor,11,490,-481));
        assert(place(floor,11,low?822:943,low?-214:214));
    }
    // Both storeys retain their own objects after repeated additions.
    while(t.canAdd(true))
    {
        const auto floor=t.furnishings%2?Face::EG:Face::OG;
        assert(t.previewDevice(b,t.items(),11,floor) && t.placeDevice(b));
    }
    assert(t.furnishings==furnitureCapacity && !t.canAdd(true));
    assert(t.installed==6 && t.apps[6].floor==Face::EG && t.apps[8].floor==Face::OG);
    closeEnough(initial,t.load);
    b.dwelling(4);
    assert(!twoStoreys(b) && !roomAvailable(b,Face::EG) && roomAvailable(b,Face::OG));
    t.begin(b,self,2027,6,1,12.);
    assert(place(Face::OG,11,192,486)); // no stairs in a single apartment
    std::puts("SolarRooms: four zones, stairs, two storeys, apartment and 48 furniture slots OK");
}

void moveAndAdd()
{
    {
        Build plan{Site::Tile,0,4,4};
        assert(plan.design.init(plan));
        Life current;
        current.begin(plan,self,2027,6,1,7.);
        const auto n=current.items();
        assert(current.previewDevice(plan,n,6,Face::EG));
        auto& desk=current.room.preview;
        // The aligned kitchen now leaves this point clear in both
        // orientations. rotatePreview reports a slide, not a turn.
        desk.x=540.; desk.y=-359.;
        assert(current.fits(plan) && !current.rotatePreview(plan));
        assert(desk.turn==1 && current.fits(plan) && desk.x==540. && desk.y==-359.);

        // Place the narrow side 10 cm from the actual refrigerator. The
        // wide side must collide there before the preview can slide clear.
        const auto& fridge=current.apps[0];
        desk.turn=0;
        const double start=fridge.x-fridge.dx()-desk.dx()-10.;
        desk.x=start; desk.y=fridge.y;
        auto turned=desk;
        turned.turn=1;
        assert(!roomFits(plan,current.apps,n,n,turned));
        assert(current.fits(plan) && current.rotatePreview(plan));
        assert(desk.turn==1 && current.fits(plan) && desk.x<start && desk.y==fridge.y);
        assert(std::abs(desk.x-start)<=30. && desk.x+desk.dx()+2.<=fridge.x-fridge.dx());
        assert(current.items()==n && current.placeDevice(plan) && current.items()==n+1);
    }
    Build b{Site::Garden,0,2,4};
    b.homeStyle=2;
    b.mount={Face::EG,b.house().front+440.,0.};
    assert(b.unitOK());
    Life t;
    t.begin(b,self,2027,2,1,11.);
    t.shiftMinutes(3,false,30);
    assert(t.powered(3));
    const auto load=t.load;
    assert(t.previewDevice(b,3,3,Face::EG));
    auto& d=t.room.preview;
    d.x=440.; d.y=0.; d.turn=1;
    assert(!t.placeDevice(b)); // indoor battery
    d.floor=Face::OG;
    assert(t.placeDevice(b));
    assert(t.apps[3].floor==Face::OG && t.apps[3].turn==1 && t.apps[3].endMinute==30);
    closeEnough(t.load,load);
    t.advance(b,self,1.5);
    assert(!t.powered(3));
    closeEnough(t.total.app[3],.525);
    assert(t.previewDevice(b,3,3,Face::EG));
    t.room.preview.x=t.room.preview.model().x;
    t.room.preview.y=t.room.preview.model().y;
    t.room.preview.turn=0;
    assert(t.placeDevice(b) && t.apps[3].builtIn(b,3));
    closeEnough(t.total.app[3],.525);

    for(int kind:{6,7,8,1,4,0})
    {
        assert(t.previewDevice(b,t.installed,kind,Face::EG));
        assert(t.fits(b) && t.placeDevice(b));
        t.setMode(t.installed-1,1);
    }
    while(t.installed<roomCapacity)
    {
        assert(t.previewDevice(b,t.installed,7,Face::EG) && t.placeDevice(b));
        t.setMode(t.installed-1,1);
    }
    assert(t.installed==roomCapacity && !t.previewDevice(b,t.installed,5,Face::EG));
    t.advance(b,self,.5);
    closeEnough(t.total.app[6],.090);
    closeEnough(t.total.app[7],.0225);
    const double before=t.total.load,instant=t.load;
    assert(t.removeDevice(6));
    closeEnough(t.load,instant-180.);
    closeEnough(t.total.load,before);
    assert(t.apps[6].kind==7);
    closeEnough(t.total.app[6],.0225);
    assert(t.previewDevice(b,t.installed,8,Face::OG) && t.placeDevice(b));
    closeEnough(t.total.app[roomCapacity-1],0.);
    t.begin(b,self,2027,2,1,11.);
    assert(t.installed==roomDefaults && t.apps[3].endMinute==0 && !t.room.placing());
    std::puts("SolarRooms: battery, return to niche, capacity and ledger continuity OK");
}

void catalogueEnergy()
{
    static_assert(poweredKinds==81 && roomPages==9 && roomCapacity==24);
    static_assert(roomKindAt(0,6,false)==6 && roomKindAt(0,2,true)==11);
    static_assert(roomKindAt(-1,0,false)<0 && roomKindAt(roomPages,0,false)<0);
    static_assert(roomKindAt(0,roomRows,false)<0 && roomKindAt(0,furnitureKinds,true)<0);
    static_assert(std::string_view(roomIds[54])=="wallbox" && catalogue[54].watts==11000);
    static_assert(std::string_view(roomIds[55])=="ebike" && std::string_view(roomIds[56])=="pump");
    static_assert(std::string_view(roomIds[roomKindAt(6,0,false)])=="gardenpump");
    static_assert(std::string_view(roomIds[roomKindAt(7,0,false)])=="drillpress");
    static_assert(std::string_view(roomIds[roomKindAt(8,0,false)])=="blanket");
    static_assert(std::string_view(roomIds[roomKindAt(8,8,false)])=="waffle");
    Build b;
    b.dwelling(2);
    b.unit=0;
    Life base;
    base.begin(b,self,2027,1,1,0.);
    Life control=base;
    control.advance(b,self,24.);
    double assigned=0.;
    for(int i=0;i<base.installed;++i) assigned+=control.total.app[i];
    closeEnough(base.backgroundKWh()+assigned*365.,energy::annualDemandKWh);
    bool seen[roomKinds]{};
    for(int page=0;page<roomPages;++page) for(int row=0;row<roomRows;++row)
    {
        const int kind=roomKindAt(page,row,false);
        assert(kind>=0 && kind<roomKinds && !seen[kind] && catalogue[kind].watts>0);
        seen[kind]=true;
        auto t=base;
        const int slot=t.installed;
        assert(t.previewDevice(b,slot,kind,Face::EG) && t.placeDevice(b));
        assert(t.room.selected==slot && t.room.page==slot/Life::applianceCount);
        const auto& d=t.apps[slot];
        const double duration=d.until()-d.from()+(d.until()<=d.from()?24.:0.);
        t.advance(b,self,24.);
        const double expected=duration*d.watts*.001;
        closeEnough(t.total.app[slot],expected);
        closeEnough(t.total.load,control.total.load+expected);
        closeEnough(t.total.load,t.total.used+t.total.gridIn);
        t.setMode(slot,1);
        const double rest=t.load-d.watts;
        assert(!t.setWatts(slot,0) && !t.setWatts(slot,maxDeviceWatts+1));
        assert(t.setWatts(slot,1));
        closeEnough(t.backgroundKWh(),base.backgroundKWh());
        closeEnough(t.load,rest+1.);
        t.advance(b,self,.5);
        closeEnough(t.total.app[slot],expected+.0005);
        assert(t.setWatts(slot,maxDeviceWatts));
        closeEnough(t.load,rest+maxDeviceWatts);
        assert(t.previewDevice(b,slot,kind,Face::OG) && t.placeDevice(b));
        assert(t.apps[slot].watts==maxDeviceWatts);
    }
    for(int i=0;i<roomKinds;++i)
    {
        assert(seen[i]==(catalogue[i].watts>0));
        for(int j=0;j<i;++j) assert(std::string_view(roomIds[i])!=roomIds[j]);
    }
    std::printf("SolarRooms: %d scheduled loads, custom watts, group IDs and metering OK\n",poweredKinds);
}

void metering()
{
    Build b{Site::Garden,0,2,4};
    Life t;
    t.begin(b,self,2027,12,31,23.);
    const auto initial=t;
    assert(t.previewDevice(b,6,7,Face::EG) && t.placeDevice(b));
    t.shiftMinutes(6,true,9*60+15);
    t.shiftMinutes(6,false,6*60+45);
    assert(!t.on(6) && t.apps[6].from()==23.25 && t.apps[6].until()==.75);
    Life jump=t;
    t.advance(b,self,.25);
    assert(t.powered(6));
    t.advance(b,self,1.5);
    assert(!t.on(6));
    closeEnough(t.total.app[6],1.5*.045);
    closeEnough(t.today.app[6],.75*.045);
    t.advance(b,self,22.25);
    jump.advance(b,self,24.);
    auto control=initial;
    control.advance(b,self,24.);
    closeEnough(t.total.load,control.total.load+1.5*.045);
    closeEnough(jump.total.load,t.total.load);
    closeEnough(jump.total.gridIn,t.total.gridIn);
    closeEnough(jump.total.app[6],t.total.app[6]);
    closeEnough(jump.stored,t.stored);

    // Midnight, sunrise and switching points can all lie within a single tick.
    auto fast=jump;
    fast.rate=Life::speedCount-1;
    fast.tick(b,self,3600.*10./Life::speeds[fast.rate]);
    for(int i=0;i<600;++i) jump.advance(b,self,1./60.);
    closeEnough(fast.total.gridIn,jump.total.gridIn);
    closeEnough(fast.total.app[6],jump.total.app[6]);
    closeEnough(fast.stored,jump.stored);

    // At 15 minutes of battery reserve only the supplied fraction is metered.
    t.begin(b,self,2027,6,1,15.);
    assert(t.previewDevice(b,6,7,Face::OG) && t.placeDevice(b));
    assert(t.powered(6) && t.trigger(Fault::Trip));
    assert(t.on(6) && !t.powered(6));
    t.advance(b,self,.25);
    closeEnough(t.total.app[6],0.);
    t.stored=b.storage()*.1+t.load*.25/t.dischargeEfficiency();
    t.backup=true;
    t.advance(b,self,0.);
    assert(t.powered(6));
    t.advance(b,self,.5);
    assert(!t.powered(6));
    closeEnough(t.total.app[6],.045*.25);
    closeEnough(t.total.used+t.total.unmet+t.total.gridIn,t.total.load);
    std::puts("SolarRooms: quarter hours, overnight, time-lapse and partial backup OK");
}
}

int main()
{
    physicalLayout();
    furnishings();
    cutaway();
    moveAndAdd();
    catalogueEnergy();
    metering();
}
