#include "../Source/Solarwerk/SolarModel.h"
#include <cstdio>

namespace
{
using namespace solar;
int passed=0,total=0;
void report(bool ok,const char* name,int model,int unit,int where,int offset)
{
    std::printf("%s %s model=%d micro=%d site=%d offset=%d\n",ok?"PASS":"FAIL",name,model,unit,where,offset);
    passed+=ok;
    ++total;
}
bool intact(const Build& a,const Build& b)
{
    if(a.unit!=b.unit || a.count!=b.count || (a.unitPos()-b.unitPos()).size()>.0001) return false;
    for(int i=0;i<a.count;++i)
    {
        const auto before=a.route(i),after=b.route(i);
        if(!before.valid || !after.valid || before.size!=after.size || !after.size) return false;
        for(int p=0;p<before.size;++p)
            if((before.points[p]-after.points[p]).size()>.0001) return false;
    }
    return true;
}
// Every candidate is evaluated, including the outermost slot. A Gateway
// may run out of floor space where the old single-cabinet test fits.
bool noRackSpace(Build b,int model)
{
    b.acStore=model;
    for(int step=1;step<=acrack::slots;++step) for(int sign:{-1,1})
    {
        b.acStoreOffset=step*sign*acrack::pitch;
        if(b.acStorePositionOK() && b.sceneOK()) return false;
    }
    return true;
}
void stock(int model,int unit,Site site)
{
    Game g;
    g.cfg={site,1,unit,unit>=18?4:2};
    g.plan(true);
    bool ok=g.cfg.unit==unit && g.reviewOrder() && g.approveOrder();
    g.stage=Stage::Work; g.step=Step::Finish;
    g.links=g.routeCount();
    g.linkedMask=(1ULL<<g.cfg.count)-1;
    Life home;
    home.begin(g.cfg,g.settledPolicy,2027,6,5,9.);
    ok=ok && g.beginUpgrade();
    const auto index=g.upgradeCount()-acStoreCount+model;
    const auto quote=g.upgradeOffer(index);
    Build after;
    if(streamACHeads(model)>1 && (site==Site::Fence || site==Site::Wall ||
       (site==Site::Balcony && streamACHeads(model)==3)))
    {
        const auto balance=g.balanceCents;
        ok=ok && !quote.acStoreOffset && noRackSpace(g.cfg,model) && !g.acStoreFits(index,&home) &&
            !g.previewUpgrade(quote,after) && !g.orderUpgrade(index,&home) &&
            g.balanceCents==balance && !g.cfg.hasACStore();
        report(ok,"no-space",model,unit,int(site),quote.acStoreOffset);
        return;
    }
    ok=ok && quote.valid() && quote.acStore==model && g.acStoreFits(index,&home) &&
       g.previewUpgrade(quote,after) && after.layoutOK() && after.acStorePositionOK() &&
       after.acStoreOffset==quote.acStoreOffset && intact(g.cfg,after);
    report(ok,"stock",model,unit,int(site),quote.acStoreOffset);
}

void reject(const Build& b,int model,int blocked,const char* name)
{
    auto candidate=b;
    candidate.acStore=model;
    candidate.acStoreOffset=blocked;
    const bool clear=b.layoutOK() && b.wireLength()>0.;
    const bool denied=!candidate.acStorePositionOK() && !candidate.layoutOK();
    const auto alternative=retrofit::acLocation(b,model);
    candidate.acStoreOffset=alternative;
    const bool narrow=streamACHeads(model)>1 && (b.unitAnchor().face==Face::Facade || Build::indoor(b.unitAnchor().face));
    const bool works=narrow?!alternative && noRackSpace(b,model):
        alternative && alternative!=blocked && candidate.acStorePositionOK() && candidate.layoutOK() && intact(b,candidate);
    if(!clear || !denied || !works)
        std::printf("  fixtureValid=%d conflictDenied=%d alternateSafe=%d blocked=%d\n",int(clear),int(denied),int(works),blocked);
    report(clear && denied && works,name,model,b.unit,int(b.site),alternative);
}

void displaced(int id)
{
    Build twin{Site::Garden,1,18,4};
    twin.mount={Face::Ground,565.,-390.};
    reject(twin,id,103,"second-HMS");

    Build wall{Site::Garden,1,1,2};
    wall.mount={Face::Facade,160.,-151.};
    if(id==solarbankMaxAC)
    {
        auto door=wall;
        door.mount.v=145.;
        reject(door,id,103,"floor-door");
    }
    else reject(wall,id,103,"window");

    wall.widthStep=4;
    wall.mount={Face::Facade,80.,-151.};
    reject(wall,id,-309,"exterior-outlet");

    Build room{Site::Garden,1,1,2};
    room.mount={Face::EG,room.house().front+80.,-190.};
    room.design.acFloor=Face::EG;
    room.design.acX=80.;
    room.design.acY=-87.;
    reject(room,id,103,"floor-outlet");

    Build pinned{Site::Garden,1,1,2};
    pinned.mount={Face::Ground,550.,-384.};
    pinned.lines[0].bends=1;
    pinned.lines[0].via[0]={Face::Ground,550.,-265.};
    reject(pinned,id,103,"pinned-PV");
}

bool checkMaxFrame()
{
    using namespace maxbank;
    // The original microinverter remains on the facade. The frame below
    // the window must not be approved once the added packs reach its sill.
    Build tall{Site::Garden,1,1,2};
    tall.mount={Face::Facade,160.,-151.};
    tall.acStore=solarbankMaxAC;
    tall.acStoreOffset=acrack::pitch;
    tall.packs=2;
    tall.pack=bp7000Pack;
    if(tall.acStorePositionOK()) return false;
    Build balcony{Site::Balcony,1,1,2};
    balcony.mount={Face::Facade,balcony.platform()+160.,-151.};
    balcony.acStore=solarbankMaxAC;
    balcony.acStoreOffset=acrack::pitch;
    if(balcony.acStoreAnchor().face!=Face::Terrace ||
       std::abs(balcony.acAt(0.,0.,0.).z-balcony.platform()-clearance(0.,0.))>1.e-6) return false;
    int checked=0;
    for(auto face:{Face::Ground,Face::Facade,Face::Roof,Face::Rear,Face::Terrace,Face::EG})
    {
        Build b{face==Face::Terrace?Site::Balcony:Site::Tile,1,0,2};
        const auto bounds=b.limits(face);
        b.mount={face,(bounds.lo+bounds.hi)*.5,-150.};
        const auto inverter=b.unitPos();
        b.acStore=solarbankMaxAC;
        b.acStoreOffset=acrack::pitch;
        const auto foot=b.acAt(0.,0.,0.);
        const double slope=b.inclination(face);
        if((b.unitPos()-inverter).size()>1.e-6 || std::abs(foot.y-inverter.y-acrack::pitch)>1.e-6) return false;
        if(face==Face::Facade && (b.acStoreAnchor().face!=Face::Ground ||
           std::abs(b.house().front-foot.x-acrack::floorX)>1.e-6 ||
           std::abs(foot.z-groundLevel(foot.x,foot.y)-clearance(0.,0.))>1.e-6)) return false;
        if(face==Face::Roof || face==Face::Rear)
        {
            if((face==Face::Roof?slope:-slope)<=0.) return false;
            for(double x:{-acrack::legX,acrack::legX}) for(double y:{-acrack::legY,acrack::legY})
            {
                const auto pad=b.acAt(x,y,-clearance(slope,x));
                if(std::abs(pad.z-b.house().roofZ(pad.x))>1.e-6) return false;
            }
        }
        for(int n=0;n<=5;++n)
        {
            b.packs=n;
            b.pack=n?bp7000Pack:-1;
            // Both the AC plug and the meter stay outboard of the two rails.
            const auto outlet=ac(true,n);
            const auto jack=b.acAt(outlet.x,outlet.y,acrack::top+outlet.z);
            if((jack-foot-outlet-V{0.,0.,acrack::top}).size()>1.e-6 ||
               outlet.y<postY+6. || acrack::maxPostY-6.25<=postY+3.) return false;
            const double rear=n?packOffset(true)+packDepth*.5:depth(true)*.5;
            const double gap=postFront(true,n)-rear;
            if(gap<(n?4.6:3.) || gap>(n?8.6:7.) || postBack>acrack::halfDepth) return false;
            if(supportRows(n)!=(n>=4?2:1) || supportLayer(n,0)!=n || (n>=4 && supportLayer(n,1)!=3)) return false;
            if(postHeight(n)<=supportZ(n) || postHeight(n)+acrack::top>b.equipmentHeight(acrack::acTower)) return false;
            ++checked;
        }
    }
    std::printf("PASS A17E2 frame: %d poses, BP7000 fixing levels, both pitches, plug and meter clearance\n",checked);
    return checked==36;
}
}
int main()
{
    if(!checkMaxFrame()) {std::puts("FAIL A17E2 frame"); return 1;}
    for(int id=0;id<solar::acStoreCount;++id)
    {
        for(int unit:{0,1,17,18,19}) stock(id,unit,solar::Site::Garden);
        for(auto site:{solar::Site::Fence,solar::Site::Balcony,solar::Site::Wall,solar::Site::Flat,solar::Site::Tile}) stock(id,0,site);
        displaced(id);
    }
    std::printf("layout total=%d/%d\n",passed,total);
    return int(passed!=total || total!=15*solar::acStoreCount);
}
