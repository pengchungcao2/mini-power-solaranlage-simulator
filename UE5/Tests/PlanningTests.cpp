#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <cstdio>

using namespace solar;

static void webPlannerExample()
{
    // https://miniminipower.com/blogs/mini-blog/wie-viele-solarmodule-passen-auf-mein-dach
    // Roof 960 x 520, side margins 50, top/bottom 26, chimney 60 x 60
    // at (450,230) with 10 cm clearance and 1 cm allowance. Width and
    // height in this fixture are measured on the slope, not in plan.
    packing::Sheet sheet{};
    sheet.bounds={0.,468.,0.,860.};
    sheet.gap=sheet.rowGap=2.;
    const packing::Row options[]={{196.,113.4,false},{113.4,196.,true}};
    assert(sheet.arrange(options,2,40).count==16);
    sheet.exclude({193.,275.,389.,471.});
    assert(sheet.arrange(options,1,40).count==12);
    assert(sheet.arrange(options+1,1,40).count==12);
    const auto mixed=sheet.arrange(options,2,40);
    assert(mixed.count==14);
    for(int i=0;i<14;++i)
    {
        const auto& p=mixed.slots[i];
        assert(p.turned==(i<4 || i>=10));
        if(!p.turned) assert(std::abs(p.v-430.)>=41.+56.7-.001);
    }
    sheet.used=0;
    sheet.exclude({193.,275.,139.,221.});
    assert(sheet.arrange(options+1,1,40).count==14);
    sheet.exclude(sheet.bounds);
    assert(sheet.arrange(options,2,40).count==0);
    std::puts("PASS: web roof fixture 12 portrait / 12 landscape / 14 mixed, open 16, offset 14");
}

static void webPlannerOnGameRoof()
{
    // Apply the same 860 x 468 usable rectangle to an actual sloped
    // shell. The game's R059 gap is 2.2 cm instead of the site's 2 cm.
    Build roof{Site::Tile,0,1,4};
    HouseEditor::selectHouse(roof);
    roof.roofAngle=32;
    roof.resetPose();
    const auto box=roof.panelBounds(roof.site);
    const double scale=std::cos(roof.pitch()*rad);
    const double edge=box.lo+468.*scale;
    assert(box.side>440. && box.hi>edge+10.);
    roof.zone[0]={{Face::Roof,.5*(box.hi+edge),0.},.5*(box.hi-edge),box.side};
    for(int k=0;k<2;++k)
        roof.zone[k+1]={{Face::Roof,.5*(box.lo+edge),(k-.5)*(box.side+430.)},
                        234.*scale,.5*(box.side-430.)};
    // The reserved patch includes the 11 cm clearance around the chimney.
    roof.zone[3]={{Face::Roof,box.lo+234.*scale,0.},41.*scale,41.};
    roof.zones=4;
    assert(roof.zonesOK());
    int area=0;
    packing::Result preview{};
    assert(roof.fillSurface(area,&preview)==4);
    assert(area==14 && preview.count==14);
    assert(preview.surface==14);
    for(int i=0;i<14;++i) assert(preview.slots[i].turned==(i<4 || i>=10));
    assert(roof.layoutOK() && roof.wireLength()>0.);
    std::puts("PASS: game roof 32 degrees, 14 footprints / 4 device inputs, real wiring");
}

static void rotateModules()
{
    Build roof{Site::Tile,0,1,4};
    HouseEditor::selectHouse(roof);
    roof.resetPose();
    const auto first=roof.center(0),third=roof.center(2);
    assert(roof.layoutOK() && roof.portrait(1));
    assert(roof.rotatePanel(1));
    assert(roof.layoutOK() && !roof.portrait(1) && roof.portrait(0));
    assert((roof.center(0)-first).size()<.001 && (roof.center(2)-third).size()<.001);
    assert(roof.neighbor(1,1)<0 && roof.panelWidth(1)==196. && roof.panelHeight(1)==113.4);
    assert(roof.pose[1].site==Site::Tile && roof.panelSite(1)==Site::Tile);
    assert(!roof.rotatePanel(-1) && !roof.rotatePanel(roof.count));

    Build yard{Site::Garden,0,0,1};
    yard.pose[0].yaw=21;
    const auto original=yard.panelAnchor(0);
    assert(yard.rotatePanel(0));
    assert(yard.angle(0)==21 && yard.portrait(0) && yard.panelWidth(0)==113.4);
    yard.turn(0,1);
    assert(yard.angle(0)==36 && yard.portrait(0));
    assert(yard.rotatePanel(0) && yard.angle(0)==36 && !yard.portrait(0));
    assert(yard.pose[0].site==Site::Park);
    assert(std::abs(yard.panelAnchor(0).u-original.u)<.001 && std::abs(yard.panelAnchor(0).v-original.v)<.001);
    std::puts("PASS: aspect independent of rack azimuth, mixed edges and untouched neighbours");
}

static void fillAndUndo()
{
    Game g;
    g.cfg=Build{Site::Tile,0,1,2};
    HouseEditor::selectHouse(g.cfg);
    g.plan(true);
    auto& roof=g.cfg;
    assert(roof.count==2);
    const double span=roof.roofRun();
    g.snapshot();
    int area=0;
    packing::Result preview{};
    const int placed=roof.fillSurface(area,&preview);
    assert(placed==4 && area>placed && roof.unit==1 && roof.roofRun()==span);
    assert(preview.count==area);
    for(int i=0;i<placed;++i)
    {
        assert(std::abs(preview.slots[i].u-roof.panelAnchor(i).u)<.001);
        assert(std::abs(preview.slots[i].v-roof.panelAnchor(i).v)<.001);
        assert(preview.slots[i].turned==roof.transposed(i));
    }
    assert(roof.layoutOK() && roof.wireLength()>0.);
    g.selected=3;
    g.undo();
    assert(roof.count==2 && g.selected==1);
    g.undo();
    assert(roof.count==4 && roof.layoutOK());
    const auto mark=roof.center(0);
    const auto box=roof.panelBounds(roof.site);
    roof.zones=1;
    roof.zone[0]={{Face::Roof,.5*(box.lo+box.hi),0.},.5*(box.hi-box.lo),box.side};
    assert(roof.zonesOK());
    assert(!roof.fillSurface(area) && area==0);
    assert(roof.count==4 && (roof.center(0)-mark).size()<.001);
    std::puts("PASS: area versus device limit, stable house, transactional undo and exclusion zones");
}

static void checkEquipmentLimits()
{
    int area=0;
    packing::Result preview{};
    Build roof{Site::Tile,0,Sun500::id,4};
    HouseEditor::selectHouse(roof);
    roof.resetPose();
    assert(roof.fillSurface(area,&preview)==4);
    assert(area>=8 && preview.count==area && !pvplan::plan(roof).unsafe());
    assert(roof.unit==Sun500::id && roof.panel==0);
    // The same space can take eight panels on a compatible device.
    roof.unit=2;
    assert(roof.fillSurface(area)==8 && !pvplan::plan(roof).unsafe());
    assert(roof.layoutOK() && roof.wireLength()>0.);

    // On a wide facade the four-panel cap leaves space on either side.
    // A row truncated on its right would hit the left-hand floor stand.
    Build facade{Site::Wall,3,1,2};
    HouseEditor::selectHouse(facade);
    facade.resetPose();
    assert(facade.fillSurface(area)==4 && facade.unitOK());
    assert(std::abs(facade.across(0)+facade.across(3))<.001);
    std::puts("PASS: MPPT-safe fill for SunEnergyXT / Jolywood, compatible parallel inputs and centred wall row");
}

int main()
{
    webPlannerExample();
    webPlannerOnGameRoof();
    rotateModules();
    fillAndUndo();
    checkEquipmentLimits();
}
