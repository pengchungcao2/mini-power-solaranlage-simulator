// Build alongside ../Source/Solarwerk/SolarArchive.cpp, like ACStoreTests.
#include "../Source/Solarwerk/SolarArchive.h"
#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace solar;
namespace fs=std::filesystem;
using Bytes=std::vector<char>;
Bytes bytes(const std::wstring& name)
{
    std::ifstream file(fs::path(name),std::ios::binary);
    assert(file);
    return {std::istreambuf_iterator<char>(file),{}};
}

void check(const fs::path& dir,int id,bool balcony)
{
    Game g;
    Life h;
    auto& b=g.cfg;
    b={balcony?Site::Balcony:Site::Garden,1,0,2};
    g.plan(true);
    const auto front=b.house().front;
    // Multi-head Gateway installations never shipped under the old rules.
    // Even the archive escape hatch must reject a colliding 103 cm slot.
    if(streamACHeads(id)>1)
    {
        if(!balcony) b.mount={Face::Ground,front-65.,-460.};
        const auto offset=retrofit::acLocation(b,id);
        assert(bool(offset)==(!balcony || streamACHeads(id)==2));
        b.acStore=id;
        b.acStoreOffset=offset;
        if(offset) assert(b.acStorePositionOK() && b.legacyACStorePositionOK());
        b.acStoreOffset=acrack::pitch;
        b.legacyEquipment=true;
        assert(!b.acStorePositionOK() && !b.legacyACStorePositionOK() && !b.layoutOK(true));
        std::printf("PASS model=%d %s, no unsafe legacy slot\n",id,balcony?"balcony":"garden");
        return;
    }
    if(!balcony)
    {
        b.mount={Face::EG,front+710.,360.};
        assert(!b.design.custom);
        // The default exterior socket is 16.31 m away after this forced
        // move. Retain the exact rack position and use a legal floor socket.
        assert(!b.acLeadsFit(b.outletAnchor()) && !g.reviewOrder());
        assert(b.setOutlet({Face::EG,430.,260.}) && b.acLeadsFit(b.outletAnchor()));
    }
    assert(g.reviewOrder() && g.approveOrder());
    g.stage=Stage::Work;
    g.step=Step::Finish;
    g.links=g.routeCount();
    g.linkedMask=3;
    h.begin(b,g.settledPolicy,2027,6,5,9.);
    h.setInvestment(g.receipt.total,0);
    assert(g.beginUpgrade());
    const int choice=g.upgradeCount()-acStoreCount+id;
    const auto q=g.upgradeOffer(choice);
    const int balance=g.balanceCents-q.dueCents;
    assert(g.orderUpgrade(choice,&h));
    while(g.upgrade.phase!=UpgradePhase::Done) assert(g.nextUpgrade(h));
    assert(g.nextUpgrade(h));
    auto nightstand=[&](Face floor,double x,double y)
    {
        assert(h.previewDevice(b,h.items(),nightstandKind,floor));
        h.room.preview.x=x;
        h.room.preview.y=y;
        return h.placeDevice(b);
    };
    if(!balcony)
    {
        assert(b.acStoreOffset==103);
        assert(!nightstand(Face::EG,710.,463.));
        h.room.close();
        auto direct=b,cycle=b;
        assert(direct.placeUnit(Face::OG) && direct.layoutOK());
        assert(cycle.switchSurface(1) && cycle.unitAnchor().face==Face::OG && cycle.layoutOK());
        // A pre-existing indoor AC rack is now too close to a floor socket.
        // The one remaining same-floor spot contains a live nightstand.
        b.mount={Face::EG,front+80.,-190.};
        b.design.acFloor=Face::EG;
        b.design.acX=80.;
        b.design.acY=-87.;
        assert(nightstand(Face::EG,80.,-499.));
    }
    else
    {
        // Old hand-drawn leads force a floor change. Occupy the original
        // upstairs suggestion with furniture added after commissioning.
        b.lines[0].bends=2;
        b.lines[0].via[0]={Face::Terrace,122.,-34.};
        b.lines[0].via[1]={Face::Terrace,122.,156.};
        assert(nightstand(Face::OG,545.,-70.));
    }
    b.acStoreOffset=g.upgrade.history.back().acStoreOffset=103;
    assert(!b.layoutOK() && b.layoutOK(true));
    const auto file=(dir/(std::to_string(id)+(balcony?"-balcony.swa":"-room.swa"))).wstring();
    assert(!archive::save(file.c_str(),g,h,17));
    b.legacyEquipment=true;
    assert(archive::save(file.c_str(),g,h,17));
    const auto original=bytes(file);
    int award=0;
    bool moved=false;
    assert(archive::load(file.c_str(),g,h,award,&moved));
    assert(!moved && b.legacyEquipment && award==17 && g.balanceCents==balance);
    const auto options=archive::mountChoices(g,h);
    assert(!options.empty());
    const auto& item=h.apps[h.items()-1];
    const archive::MountChoice blocked{item.floor,front+item.x,item.y-103.,103};
    assert(!archive::confirmMount(g,h,blocked) && b.legacyEquipment);
    auto selected=options.front();
    for(const auto& option:options)
    {
        if(option.face!=item.floor) continue;
        assert(std::abs(option.u-front-item.x)>=30.+item.dx() ||
               std::abs(option.v+option.acOffset-item.y)>=49.+item.dy());
        selected=option;
    }
    if(balcony) assert(selected.face==Face::OG);
    assert(archive::confirmMount(g,h,selected) && !b.legacyEquipment && b.layoutOK());
    assert(g.balanceCents==balance && h.currentBuild(b) && b.acStore==id);
    const auto resolved=file+L".resolved";
    assert(archive::save(resolved.c_str(),g,h,award));
    assert(archive::load(resolved.c_str(),g,h,award,&moved) && !moved && !b.legacyEquipment);
    assert(g.balanceCents==balance && h.currentBuild(b) && h.furnishings==1 && bytes(file)==original);
    assert(fs::remove(file) && fs::remove(resolved));
    std::printf("PASS model=%d %s options=%zu confirmed=%d\n",id,
        balcony?"furnished upper floor":"furnished automatic target",options.size(),int(selected.face));
}
}

int main()
{
    const auto dir=fs::temp_directory_path()/("ACMount-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directory(dir));
    for(int id=0;id<acStoreCount;++id)
        for(bool balcony:{false,true}) check(dir,id,balcony);
    assert(fs::remove(dir));
}
