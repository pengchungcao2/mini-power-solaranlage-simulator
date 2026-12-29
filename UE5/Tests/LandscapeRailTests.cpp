#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <cstdio>

// Rails always run across the slope. A stock length carries two portrait
// modules or one landscape module. Count the mounting parts for rows of
// one to four modules in both orientations on the tiled roof.
using namespace solar;
struct Parts { int rails=0,hooks=0,joins=0; };
static Parts row(int count,bool landscape,bool& adjacent)
{
    Game g;
    auto& b=g.cfg;
    b.site=Site::Tile;
    b.count=count;
    b.roofAngle=30;
    b.panel=0;
    if(landscape)
    {
        // A pose on the build's own site is a turned module. Same course,
        // one module width plus the seam apart.
        for(int i=0;i<count;++i) b.pose[i].site=Site::Tile;
        const double pitch=b.panelWidth(0)+b.panelGap(0);
        for(int i=0;i<count;++i)
        {
            b.pose[i].up=300.;
            b.pose[i].across=(i-.5*(count-1))*pitch;
        }
    }
    adjacent=true;
    for(int i=0;i+1<count;++i) adjacent&=b.neighbor(i,1)==i+1;
    for(int i=0;i<count;++i) assert(b.portrait(i)!=landscape);
    g.rig.plan(b);
    Parts p;
    for(int k=0;k<g.rig.size;++k)
    {
        p.rails+=g.rig.pieces[k].type==Part::Rail;
        p.hooks+=g.rig.pieces[k].type==Part::RoofHook;
        p.joins+=g.rig.pieces[k].type==Part::Join;
        // A landscape rail never spans two modules.
        if(landscape && g.rig.pieces[k].type==Part::Rail) assert(g.rig.pieces[k].partner<0);
    }
    return p;
}
int main()
{
    double rails=0.,hooks=0.;
    for(int count=1;count<=4;++count)
    {
        bool sideBySide=false,turned=false;
        const auto upright=row(count,false,sideBySide);
        assert(sideBySide);
        const auto flat=row(count,true,turned);
        assert(turned);
        // Portrait rule from the R059 drawing: one rail pair per two
        // modules, one hook per rail and module in a row, four when alone.
        assert(upright.rails==2*((count+1)/2));
        assert(upright.hooks==(count==1?4:2*count));
        assert(upright.joins==2*((count-1)/2));
        // Landscape: one rail pair and four hooks per module and a
        // connector pair at every seam.
        assert(flat.rails==2*count);
        assert(flat.hooks==4*count);
        assert(flat.joins==2*(count-1));
        std::printf("%d modules  portrait %d rails %d hooks %d joins   landscape %d rails %d hooks %d joins\n",
            count,upright.rails,upright.hooks,upright.joins,flat.rails,flat.hooks,flat.joins);
        rails+=double(flat.rails)/upright.rails;
        hooks+=double(flat.hooks)/upright.hooks;
    }
    std::printf("PASS: landscape rows use %.2f times the rails and %.2f times the hooks of portrait rows on average\n",rails/4.,hooks/4.);
    return 0;
}
