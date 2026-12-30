#include "../Source/Solarwerk/SolarModel.h"
#include <cstdio>

namespace
{
using namespace solar;
int checks=0,passed=0;
void check(const char* label,const Build& b,bool expected,bool accepted)
{
    ++checks;
    passed+=accepted==expected;
    const auto at=b.unitAnchor();
    std::printf("%s %02d %-19s site=%d home=%d az=%d tilt=%d unit=%d pack=%d x%d station2=%d station3=%d face=%d u=%.2f v=%.2f expected=%d actual=%d\n",
        expected==accepted?"PASS":"FAIL",checks,label,int(b.site),b.style(),b.headingDeg,b.roofAngle,
        b.unit,b.pack,b.packs,b.peerPacks,b.thirdPacks,int(at.face),at.u,at.v,int(expected),int(accepted));
}
Build project(Site site,int unit=4,int count=2)
{
    Build b;
    b.assignJob(int(site));
    b.unit=unit;
    b.count=count;
    b.panel=1;
    b.resetPose();
    return b;
}
void buildings()
{
    for(auto site:{Site::Fence,Site::Balcony,Site::Wall,Site::Garden,Site::Flat,Site::Tile})
        for(int heading:{0,90,225})
        {
            auto b=project(site,1);
            b.headingDeg=heading;
            check("original-site",b,true,b.layoutOK());
        }
    // The top of the bracket is clear at first. The upper cabinet crosses
    // the lower edge of the eave when the requested pack stack is fitted.
    for(auto [unit,pack]:{std::pair{2,1},{4,2},{3,3},{5,4},{6,4},{16,5},{22,6},{23,7},{24,6}})
    {
        auto b=project(Site::Garden,unit,4);
        b.mount={Face::Facade,b.limits(Face::Facade).hi-59.,-425.};
        check("before-eave",b,true,b.unitOK());
        b.pack=pack; b.packs=stackLimit(unit,pack);
        check("expanded-eave",b,false,b.unitOK());
        b.mount.u-=186.;
        check("clear-of-eave",b,true,b.unitOK());
    }
}
void wallsAndNeighbours()
{
    for(int heading:{0,79,180,359})
    {
        auto b=project(Site::Garden);
        b.headingDeg=heading;
        b.mount={Face::Facade,298.,0.};
        check("between-windows",b,true,b.layoutOK());
        b.pack=2; b.packs=5;
        check("window-above",b,false,b.layoutOK());
        b.mount.v=-425.;
        check("window-beside",b,true,b.layoutOK());
        b.mount={Face::Ground,b.house().front-34.,0.};
        check("window-sill",b,false,b.layoutOK());
        b.mount.u-=42.;
        check("sill-clear",b,true,b.layoutOK());
        b.mount.v=Home::baySpacing;
        check("front-door",b,false,b.layoutOK());
        b.mount.u-=40.;
        check("door-clear",b,true,b.layoutOK());
    }
    for(int station:{1,2})
    {
        auto b=project(Site::Garden,2,station+1);
        b.mount={Face::Facade,298.,-103.*station};
        b.peer=4; b.dock=0;
        if(station==2) b.third=4;
        check("peer-before",b,true,b.layoutOK());
        if(station==1) { b.peerPack=2; b.peerPacks=5; }
        else { b.thirdPack=2; b.thirdPacks=5; }
        check("peer-window",b,false,b.layoutOK());
        b.mount.u=44.; b.mount.v=-425.;
        check("peer-beside",b,false,b.layoutOK());
        b.mount.u=298.; b.mount.v=-425.;
        if(station==1) { b.peerPacks=1; }
        else { b.thirdPacks=1; }
        check("peer-short",b,true,b.layoutOK());
    }
    auto b=project(Site::Wall);
    b.mount={Face::Ground,285.,b.center(0).y};
    check("below-panel",b,true,b.layoutOK());
    b.pack=2; b.packs=5;
    check("wall-panel",b,false,b.layoutOK());
    b.mount.u=206.;
    check("panel-clear",b,true,b.layoutOK());
    b=project(Site::Balcony);
    b.mount={Face::Facade,b.platform()+121.,0.};
    check("balcony-window",b,false,b.layoutOK());
    b.mount={Face::Terrace,122.,-153.};
    check("balcony-stand",b,true,b.layoutOK());
    b=project(Site::Tile,2,4);
    b.homeStyle=0;
    b.mount={Face::Facade,b.balconyDeck(),145.};
    check("before-retrofit",b,true,b.unitOK());
    b.balconyUnit=0;
    b.balconyPanels=2;
    check("retrofit-slab",b,false,b.unitOK());
    b.mount.u-=84.;
    check("retrofit-brace",b,false,b.unitOK());
    b.mount={Face::Ground,-96.,-141.};
    check("under-retrofit",b,true,b.unitOK());
    auto other=b.balconySystem();
    check("retrofit-unit",other,true,other.layoutOK());
    b.mount=other.mount;
    check("second-unit-slot",b,false,b.unitOK());
    b.mount.v=-b.mount.v;
    check("free-deck-slot",b,true,b.unitOK());
    other.mount.u=other.house().front-52.;
    check("retrofit-return",other,false,other.unitOK());
    other.mount.v=0.;
    check("inside-return",other,true,other.unitOK());
}
void roofAndGround()
{
    for(auto face:{Face::Roof,Face::Rear}) for(int pitch:{20,35,45})
    {
        auto b=project(Site::Tile);
        b.roofAngle=pitch;
        b.emptyLot=true;
        b.items=1;
        const double x=face==Face::Roof?260.:b.house().ridge()+230.;
        b.decor[0]={Item::Chimney,{face,x,458.}};
        b.mount={face,x+(face==Face::Roof?112.:-112.),458.};
        check("bare-chimney",b,true,b.unitOK());
        b.pack=2; b.packs=5;
        check("leaning-stack",b,false,b.unitOK());
        b.mount.v-=137.;
        check("chimney-beside",b,true,b.unitOK());
    }
    auto b=project(Site::Garden);
    b.mount={Face::Ground,235.,370.};
    b.customEnvironment=true;
    b.items=1;
    b.decor[0]={Item::Fir,b.mount};
    check("trunk",b,false,b.layoutOK());
    b.decor[0].at.v=633.;
    check("trunk-clear",b,true,b.layoutOK());
}
void maxPowerDock()
{
    for(auto face:{Face::Ground,Face::Facade,Face::Roof,Face::Rear,Face::Terrace})
    for(int count:{0,1})
    {
        auto b=project(face==Face::Terrace?Site::Balcony:Site::Tile,4,face==Face::Terrace?2:4);
        if(face==Face::Ground)b.mount={face,-250.,-96.};
        if(face==Face::Facade)b.mount={face,298.,-425.};
        if(face==Face::Terrace)b.mount={face,94.,-151.};
        if(face==Face::Roof || face==Face::Rear)
        {
            const auto range=b.limits(face);
            b.mount={face,(range.lo+range.hi)*.5,-379.};
        }
        if(count){ b.pack=2; b.packs=count; }
        const auto first=b.unitPos();
        const auto original=b.wireFinish(0);
        const double length=b.wireLength();
        b.peer=solarbankMaxUnit;
        b.dock=0;
        check("max-stand",b,true,b.unitOK());
        check("max-retain-4pro",b,true,(b.unitPos()-first).size()<1.e-6 &&
              (b.wireFinish(0)-original).size()<1.e-6 && std::abs(b.wireLength()-length)<1.e-6);
        const auto tray=b.maxDockAt(0.,0.,maxbank::base);
        const auto other=b.maxDockAt(14.,0.,maxbank::base);
        // 22.45 cm is the dock half-width including the round covers.
        // The right-hand outlet also needs room for its attached plug.
        check("max-level-tray",b,true,std::abs(tray.z-other.z)<1.e-6 &&
              std::abs(tray.y-first.y)*.5>22.45+maxbank::ac(false).y+4.2);
        if(face==Face::Roof || face==Face::Rear)
            for(double x:{-14.,14.})
            {
                const auto foot=b.maxDockAt(x,0.,-maxbank::clearance(b.inclination(face),x));
                check("max-level-feet",b,true,std::abs(foot.z-b.house().roofZ(foot.x))<1.e-6);
            }
    }
}
void transaction()
{
    Game g;
    g.cfg=project(Site::Garden,1);
    g.plan(true);
    g.cfg.mount={Face::Facade,298.,0.};
    const bool ready=g.reviewOrder() && g.approveOrder();
    g.stage=Stage::Work; g.step=Step::Finish;
    Life h;
    h.begin(g.cfg,Policy::Self,2027,6,1,11.);
    check("paid-micro",g.cfg,true,ready && g.beginUpgrade());
    int item=0;
    while(item<g.upgradeCount() && g.upgradeOffer(item).unit!=4) ++item;
    check("swap-only",g.cfg,true,g.replacementFits(item,&h));
    check("select-stack",g.cfg,true,g.setUpgradePacks(item,2,5));
    const auto q=g.upgradeOffer(item);
    Build next;
    check("swap-preview",g.cfg,false,g.previewUpgrade(q,next));
    check("swap-window",g.cfg,false,g.replacementFits(item,&h));
    const auto balance=g.balanceCents;
    check("swap-billing",g.cfg,true,!g.orderUpgrade(item,&h) && g.balanceCents==balance && !g.upgrade.orders);
    check("swap-move",g.cfg,true,g.beginReplacement(item,&h) && g.moveReplacement({Face::Facade,298.,-425.},&h) &&
          g.confirmReplacement(&h) && g.orderUpgrade(item,&h));
    for(int step=0;step<24 && g.upgrade.phase!=UpgradePhase::Done;++step)
        if(!g.nextUpgrade(h)) break;
    check("swap-done",g.cfg,true,g.upgrade.phase==UpgradePhase::Done && g.cfg.unit==4 &&
        g.cfg.packs==5 && g.cfg.mount.v==-425. && g.cfg.layoutOK());
}
}
int main()
{
    buildings();
    wallsAndNeighbours();
    roofAndGround();
    maxPowerDock();
    transaction();
    std::printf("YardClearance %d/%d (%.2f%%)\n",passed,checks,100.*passed/checks);
    return passed==checks?0:1;
}
