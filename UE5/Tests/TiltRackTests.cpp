#include "../Source/Solarwerk/SolarLayout.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace solar;
void near(double a,double b) { assert(std::abs(a-b)<1.e-7); }
void surfaces()
{
    for(auto s:{Site::Flat,Site::Garden,Site::Tile,Site::Balcony,Site::Wall})
    {
        Build b{s,1,1,2};
        const auto initial=b.spec();
        const auto slope=b.house().slope;
        const auto first=b.mountTilt(s);
        const auto point=b.center(0);
        assert(b.layoutOK() && b.adjustTilt(s,1));
        assert(b.mountTilt(s)==first+5 && b.tilt()==b.panelTilt(0));
        assert(b.layoutOK() && b.spec().inclination(1)==first+5);
        near(b.house().slope,slope);
        near(b.upAxis(0).z,std::sin((first+5)*rad));
        near(b.normal(0).z,std::cos((first+5)*rad));
        near(b.upAxis(0).dot(b.normal(0)),0.);
        const auto winter=[](const energy::ArraySpec& x){ return energy::production(x,0).kWh(); };
        assert(std::abs(winter(initial)-winter(b.spec()))>1.e-5);
        assert(b.adjustTilt(s,-1,true) && b.mountTilt(s)==first+4);
        assert(b.adjustTilt(s,-4,true) && b.mountTilt(s)==first);
        near((b.center(0)-point).size(),0.);
        assert(b.spec()==initial);
        assert(b.adjustTilt(s,100));
        assert(!b.adjustTilt(s,1));
        assert(b.mountTilt(s)==(s==Site::Balcony?90:s==Site::Wall?75:45));
        assert(b.adjustTilt(s,-100) && !b.adjustTilt(s,-1));
        assert(b.mountTilt(s)==(s==Site::Balcony || s==Site::Wall?60:s==Site::Tile?15:10));
        if(s==Site::Flat || s==Site::Garden)
        {
            const auto prior=b.panelAnchor(0);
            b.turn(0,1);
            assert(b.angle(0)==15 && b.spec().azimuth[0]==15);
            near(b.panelAnchor(0).u,prior.u);
            for(int side:{-1,1})
            {
                const auto foot=b.foot(0,side,1);
                near(foot.z,b.deck(foot.x)+1.2);
                const auto low=b.local(0,-b.panelHeight(0)*.5,0.,-1.5);
                near(low.z-b.deck(low.x),5.);
            }
        }
    }
    Build fence;
    assert(!fence.adjustTilt(Site::Fence,-1) && fence.tilt()==90.);
    assert(!fence.adjustTilt(Site::Park,1));
}
void tileRoof()
{
    for(int slope:{20,30,45}) for(int sign:{-1,1})
    {
        Build b{Site::Tile,1,1,2};
        b.roofAngle=slope;
        assert(b.adjustTilt(Site::Tile,sign*10));
        const auto h=b.house();
        near(h.slope,slope);
        assert(b.panelTilt(0)==std::max(10,slope+sign*15));
        for(int i=0;i<2;++i)
        {
            double clearance=1.e3;
            for(double end:{-1.,1.})
            {
                const auto rim=b.local(i,end*.5*b.panelHeight(i),0.,0.);
                clearance=std::min(clearance,(rim.z-h.roofZ(rim.x))*std::cos(slope*rad));
                const auto seat=roofhook::locate(b,i,end*.25*b.panelHeight(i),0.);
                const auto base=roofhook::frame(b,i,seat.seam,seat.trough,-roofhook::railPlane);
                near(base.z,h.roofZ(base.x));
            }
            near(clearance,roofhook::railPlane);
        }
    }
}
void ballastClearance()
{
    for(int id=0;id<4;++id) for(bool turn:{false,true}) for(int deg=10;deg<=45;++deg)
    {
        Build b{Site::Garden,id,1,1};
        b.gardenTilt=deg;
        if(turn) b.locatePanel(0,294.,0.,true);
        b.turn(0,2);
        const auto front=b.ballastBlock(0,0),back=b.ballastBlock(0,2);
        assert((back-front).dot(b.run(0))>=29.-1.e-6);
        const auto edge=front-b.run(0)*13.75+V{0.,0.,4.06};
        assert((b.center(0)-edge).dot(b.normal(0))>1.5);
    }
}
void independent()
{
    Build b{Site::Flat,0,1,4};
    b.pose[1].site=Site::Garden;
    b.pose[2].site=Site::Balcony;
    b.pose[3].site=Site::Wall;
    assert(b.adjustTilt(Site::Garden,2));
    assert(b.adjustTilt(Site::Flat,-1));
    assert(b.adjustTilt(Site::Balcony,20));
    assert(b.panelTilt(0)==15. && b.panelTilt(1)==30. && b.panelTilt(2)==90. && b.panelTilt(3)==70.);
    assert(b.adjustTilt(Site::Wall,-1));
    assert(b.panelTilt(2)==90. && b.panelTilt(3)==65.);
    b.turn(1,1);
    b.turn(2,1);
    const auto system=b.spec();
    assert(system.azimuth[1]==15 && system.azimuth[2]==0);
    Build roof{Site::Tile,0,1,4};
    roof.balconyUnit=0;
    roof.balconyPanels=2;
    assert(roof.adjustTilt(Site::Balcony,3));
    const auto pair=roof.spec();
    assert(pair.balcony && pair.balcony->inclination(0)==85 && pair.inclination(0)==30);
    Build large{Site::Flat,0,4,8};
    const auto p=large.center(6);
    assert(large.adjustTilt(Site::Flat,2));
    near(p.x,large.center(6).x);
    near(p.y,large.center(6).y);
    assert(large.adjustTilt(Site::Flat,-2));
    near((p-large.center(6)).size(),0.);
}
}
int main()
{
    surfaces();
    tileRoof();
    ballastClearance();
    independent();
    std::puts("PASS tilt: independent mounts, angle stops, power, roof contacts, mixed and separate circuits");
}
