#pragma once
// Shared by the offline geometry audit and the report-only capture presets.
// No save or player profile is loaded or written.
#include "SolarTestBench.h"
namespace productcheck
{
inline bool setup(solar::Game& g,int unit,int lab,int pack,int packs,int ac,int house,int mount,int map=-1)
{
    using namespace solar;
    if(unit<0 || unit>=deviceCount || lab>=labModelCount || ac>=acStoreCount ||
       house<0 || house>1 || mount<0 || mount>2) return false;
    auto blank=std::make_unique<Game>();
    g=std::move(*blank);
    auto& b=g.cfg;
    b.site=unit==hms400?Site::Fence:house?Site::Tile:Site::Flat;
    b.panel=unit==hms400 || unit==bdm600x || lab>=0?3:0;
    b.unit=unit;
    b.count=unit==hms400?1:unit==0 || b.nep() || lab>=0?2:b.solarbankMax()?8:b.stringInverter()?12:4;
    if(map>=0) b.commissionedMap0=map;
    HouseEditor::selectHouse(b);
    b.resetPose();
    if(lab>=0)
    {
        Career pass;
        pass.restoreEquipment((1<<Career::brandPass)|(1<<Career::hallPass),-1);
        auto bench=std::make_unique<TestBench>();
        bench->setLabPasses(pass);
        bench->open(b,Policy::Self,Life{},false,0,2,0,1);
        for(int i=1;i<bench->choices();++i)
        {
            if(!bench->cycle(0,1)) return false;
            if(bench->setup(0).labModel()!=&labModels[lab]) continue;
            b=bench->setup(0);
            break;
        }
        if(!b.labModel()) return false;
    }
    b.pack=pack;
    b.packs=packs;
    b.acStore=ac;
    b.acStoreOffset=ac<0?0:streamACHeads(ac)>1?206:103;
    b.fitMeter();
    const Face face=mount==0?Face::Roof:mount==1?Face::Facade:Face::EG;
    if(mount==0) b.mount={face,735.,-145.};
    else if(mount==1) b.mount={face,67.,-180.};
    if(!b.placeUnit(face)) return false;
    g.original=b;
    g.freePlay=true;
    g.stage=Stage::Work;
    g.step=Step::Finish;
    g.index=b.count;
    g.linkedMask=(1ULL<<b.count)-1;
    g.links=g.routeCount();
    g.paid=true;
    g.review.hour=13.;
    g.review.running=false;
    g.rig.plan(b);
    g.rig.cursor=g.rig.size;
    return true;
}
}
