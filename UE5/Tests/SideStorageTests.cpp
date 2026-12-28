#include "../Source/Solarwerk/SolarModel.h"
#include "PVLegacyCases.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using namespace solar;
int setups=0, contacts=0, bays=0,blocked=0;
bool same(V a,V b){ return (a-b).size()<1.e-6; }

// Exercise the actual drawing code with the same local frame and a primitive
// collector. No render worker, materials or user saves are required.
void enclosure(const Build& b,int n)
{
    const int Id=b.unit;
    const bool ShowPack=true,Ready=true,Powered=true;
    using FSolixPort=routing::SolixPort;
    constexpr int Screen=1,Light=2,Steel=3,Carbon=4,Seal=5,Graphite=6,White=7,Alloy=8;
    const bool sun=Sun500::supports(Id);
    const double Base=sun?Sun500::base:Flow2400::base;
    const double rise=n*(sun?Sun500::packHeight:Flow2400::packHeight);
    auto At=[&](double X,double Y,double Z){return b.unitAt(X,Y,Z+rise);};
    auto Block=[](double,double,double,double d,double w,double h,int){assert(d>0. && w>0. && h>0.);};
    auto Case=[](double,double,double,double d,double w,double h,double r,int){assert(std::min({d,w,h})>=2.*r);};
    auto Cap=[](double,double,double,double d,double w,double h,double r,int){assert(d>0. && w>=2.*r && h>=2.*r);};
    auto Disk=[](double,double,double,double d,double h,int){assert(d>0. && h>0.);};
    bool proLabel=false;
    auto Mark=[&](std::string_view text,double,double,double,double,double,int){
        if(text=="500 PRO") proLabel=true;
    };
    auto UsedInput=[](int){return true;};
    std::vector<V> ends;
    auto Beam=[&](V a,V v,double diameter,int,bool){
        assert((a-v).size()>0. && diameter>0.);
        ends.push_back(v);
    };
    auto draw=[&](){
        #include "../Source/Solarwerk/SolarSideStorage.inl"
        assert(false);
    };
    draw();
    assert(proLabel==(Id==Sun500::pro));
    auto found=[&](V p){
        return std::any_of(ends.begin(),ends.end(),[&](V v){return same(v,p);});
    };
    assert(found(sun?At(Sun500::gridX,Sun500::gridY,Base+Sun500::gridZ):
                     At(Flow2400::gridX,Flow2400::gridY,Base+Flow2400::gridZ)));
    for(int pin=0;pin<4;++pin)
    {
        const FSolixPort p{Id,pin,0,0,0.};
        for(int pole:{-1,1})
        {
            assert(found(p.seat(b,pole,0.,rise)));
            ++contacts;
        }
    }
    ++bays;
}

void exercise(int id,int count,Site site)
{
    Game g;
    Build& b=g.cfg;
    b.assignJob(int(site));
    b.panel=site==Site::Fence?3:0;
    if(count>b.maxCount())return;
    b.unit=id;
    b.count=count;
    b.configureStations();
    g.plan(true);
    assert(b.unit==id && b.count==count && b.layoutOK() && b.bestChannels());
    assert(routing::solix(b) && b.stationCount()==1);
    if(count>1)b.switchPort(0,1);
    if(Sun500::supports(id) && count>4)
    {
        pvlegacy::checkShort(b);
        assert(!g.reviewOrder() && !g.paid && g.stage==Stage::BuildPlan);
    }
    else assert(g.reviewOrder());
    for(const Face side:{Face::Auto,Face::Ground,Face::Facade,Face::Roof,Face::Rear,Face::Terrace,Face::EG,Face::OG})
    {
        const auto initial=b.mount;
        if(side!=Face::Auto && !b.placeUnit(side)) { b.mount=initial; continue; }
        // The editor permits pending placements across a blocked cable run.
        // Only a valid, priced path may enter the installation animation.
        if(b.wireLength()<0.) { assert(side!=Face::Auto); ++blocked; b.mount=initial; continue; }
        for(int i=0;i<count;++i)
        {
            const auto port=routing::solixPort(b,i);
            const auto pin=b.inputFor(i);
            assert(port.pin==pin && port.routedToClip());
            const auto end=port.seat(b);
            const auto run=b.branchCount(pin)>1?b.trunk(pin):b.route(i);
            assert(run.valid && run.size>=4);
            assert(same(run.points[run.size-4],port.foot(b)));
            if(port.sun()){
                // Service length remains based on the original floor clips.
                const double x=5.25-3.5*pin;
                assert(same(run.points[run.size-3],b.unitAt(x,-29.65,32.85)));
                assert(same(run.points[run.size-2],b.unitAt(x,-37.2,39.65)));
                assert(same(run.points[run.size-1],b.unitAt(x,-27.5,39.65)));
                assert(same(end,b.unitAt(15.65,-28.,41.85-5.9*pin)));
                assert(same(port.sleeve(b,0.),b.unitAt(15.65,-37.7,41.85-5.9*pin)));
            }else{
                assert(same(run.points[run.size-2],port.sleeve(b,0.)));
                assert(same(run.points[run.size-1],end));
            }
            assert(same(g.socketAt(i),end));
            const auto delta=g.socketAt(i,3.65)-end;
            assert(same(delta,V{0.,port.onRight()?3.65:-3.65,0.}));
            const auto camera=routing::solixView(b,i,false,false);
            assert(port.onRight()?camera.eye.y>end.y:camera.eye.y<end.y);
            const auto perPole=port.seat(b,1)-port.seat(b,-1);
            assert(std::abs(perPole.size()-(port.sun()?std::hypot(1.8,2.8):3.02))<1.e-6);
            const auto axis=port.sun()?b.unitAt(1.8,0.,2.8):b.unitAt(3.02,0.,0.);
            assert(same(perPole,axis-b.unitPos()));
        }
        for(int n:{0,1,5}) enclosure(b,n);
        ++setups;
        b.mount=initial;
    }
}
void facade(int id)
{
    Game g;
    Build& b=g.cfg;
    b.assignJob(int(Site::Tile));
    b.unit=id;
    b.count=4;
    b.panel=0;
    b.configureStations();
    g.plan(true);
    auto bounds=b.limits(Face::Facade);
    b.mount={Face::Facade,bounds.hi-41.,52.-bounds.side};
    assert(b.unitOK());
    b.pack=Sun500::supports(id)?Sun500::pack:Flow2400::pack;
    b.packs=5;
    assert(!b.unitOK());
    b.mount.u-=125.;
    assert(b.unitOK());
}
}

int main()
{
    for(int id:{Sun500::id,Sun500::pro,Flow2400::id}) facade(id);
    static_assert(stackLimit(Sun500::id,Sun500::pack)==5 && stackLimit(Sun500::pro,Sun500::pack)==5);
    static_assert(stackLimit(Flow2400::id,Flow2400::pack)==5);
    for(auto site:{Site::Fence,Site::Balcony,Site::Wall,Site::Garden,Site::Flat,Site::Tile})
    {
        for(int n=4;n<=8;++n) for(int id:{Sun500::id,Sun500::pro}) exercise(id,n,site);
        for(int n=1;n<=4;++n) exercise(Flow2400::id,n,site);
    }
    std::printf("PASS %d layouts, %d heads at 0/1/5 packs, %d PV contacts, %d grid sockets, %d blocked plans excluded\n",
        setups,bays,contacts,bays,blocked);
}
