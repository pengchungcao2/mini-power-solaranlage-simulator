#include "../Source/Solarwerk/SolarArchive.h"
#include "../Source/Solarwerk/SolarModel.h"
#include "PVLegacyCases.h"
#include "../Source/Solarwerk/SolarPhoneControls.h"
#include "../Source/Solarwerk/SolarEconomics.h"
#include "../Source/Solarwerk/SolarTestBench.h"
#include <cassert>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <crtdbg.h>
#include <thread>
#endif
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <string>

namespace
{
using namespace solar;
namespace fs=std::filesystem;
using Bytes=std::vector<unsigned char>;
Bytes read(const fs::path& path)
{
    std::ifstream file(path,std::ios::binary);
    assert(file);
    return {std::istreambuf_iterator<char>(file),{}};
}
void write(const fs::path& path,const Bytes& data)
{
    std::ofstream file(path,std::ios::binary|std::ios::trunc);
    file.write(reinterpret_cast<const char*>(data.data()),std::streamsize(data.size()));
    assert(file);
}
void repairCRC(Bytes& data)
{
    unsigned crc=~0u;
    for(std::size_t i=16;i<data.size();++i)
    {
        crc^=data[i];
        for(int bit=0;bit<8;++bit) crc=(crc>>1)^((crc&1u)?0xedb88320u:0u);
    }
    crc=~crc;
    std::memcpy(data.data()+12,&crc,4);
}
struct HomeState
{
    Game g;
    Life l;
    int award=156;
    // Recreates a layout paid for before the railing check.
    bool keepUpright=false;
    bool store(const fs::path& p) const { return archive::save(p.wstring().c_str(),g,l,award); }
    bool open(const fs::path& p) { return archive::load(p.wstring().c_str(),g,l,award); }
    void start(Site site,int unit,int panels,bool freePlay=true,int panel=1,bool legacyDirect=false,
               bool planned=false,bool custom=false,bool outlet=false,double acRouteCm=0.,bool shortMount=false,
               bool turnFirst=false)
    {
        g.cfg.assignJob(int(site));
        g.cfg.count=panels;
        g.cfg.unit=unit;
        g.cfg.panel=panel;
        g.cfg.city=2;
        g.cfg.headingDeg=25;
        if(site==Site::Tile) { g.cfg.widthStep=3; g.cfg.depthStep=2; }
        if(planned)
        {
            g.cfg.housePlanned=g.cfg.houseLarge=true;
            g.cfg.zones=1;
            g.cfg.zone[0]={{Face::Roof,600.,0.},30.,70.};
        }
        if(outlet)
        {
            g.cfg.design.acFloor=Face::EG;
            g.cfg.design.acX=45.;
            g.cfg.design.acY=-215.;
        }
        g.plan(freePlay);
        if(turnFirst) assert(g.cfg.rotatePanel(0));
        if(keepUpright)
        {
            assert(!g.cfg.rotatePanel(0) && !g.cfg.transposed(0));
            g.cfg.balconyKept=true;
            const auto at=g.cfg.panelAnchor(0);
            g.cfg.locatePanel(0,at.u,at.v,true);
            assert(g.cfg.transposed(0) && g.cfg.layoutOK());
        }
        if(custom)
        {
            auto& d=g.cfg.design;
            assert(d.init(g.cfg));
            d.facade=2; d.material=3; d.roof=4; d.frame=5;
            d.floorStyle[0]=5; d.floorStyle[1]=4;
            d.wallStyle[0]=2; d.wallStyle[1]=3;
            assert(d.setWall(g.cfg,-1,Partition{Face::EG,430.,460.,160.,true,80.}));
            auto first=d.apps[0];
            first.watts=42;
            first.startMinute=17;
            first.endMinute=29;
            assert(d.put(g.cfg,0,first));
            RoomDevice fan{7,Face::OG};
            fan.mode=1;
            fan.turn=3;
            assert(d.findSpot(g.cfg,fan) && d.put(g.cfg,-1,fan));
            assert(d.valid(g.cfg));
        }
        if(legacyDirect)
        {
            // Recreate an already commissioned pre-grouping order.
            g.cfg.directStations=true;
            g.cfg.peer=unit;
            g.cfg.third=panels>8?unit:-1;
            g.cfg.dock=connectionFor(unit,unit);
        }
        if(shortMount)
        {
            g.cfg.mount={Face::Ground,g.cfg.house().front-90.,-440.};
            assert(g.cfg.layoutOK() && g.cfg.acLead(g.cfg.outletAnchor()).state==aclead::State::Supplied);
        }
        if(acRouteCm>0.)
        {
            // Hold the device and DC routes fixed, varying only the floor socket.
            Anchor at{Face::EG,300.,0.};
            const auto from=g.cfg.acOrigin(),to=g.cfg.homeOutlet(at);
            at.v=from.y+acRouteCm-std::abs(from.x-to.x)-std::abs(from.z-to.z);
            assert(g.cfg.setOutlet(at) && std::abs(g.cfg.acDistance(at)-acRouteCm)<1.e-7);
        }
        if(pvlegacy::overCurrent(g.cfg))
        {
            pvlegacy::reviewOld(g);
            pvlegacy::deliverOld(g);
        }
        else assert(g.reviewOrder() && g.approveOrder());
        g.tick(freightSeconds);
        for(int i=0;i<4;++i){ assert(g.openBox()); g.tick(boxSeconds); }
        assert(g.beginInstallation());
        for(int k=0;k<200 && !g.live();++k)
        {
            if(g.meterPending()) assert(g.meterAction(1));
            else if(g.step==Step::Climb) g.climb(g.cfg.rungs());
            else if(g.step==Step::Rising) g.tick(3.5);
            else if(g.batchable()) assert(g.crew()>0);
            else
            {
                if(g.wallTravel>0.) g.tick(1.);
                if(g.step==Step::Align) g.adjust(-g.shiftU,-g.shiftV,-g.skew);
                if(g.fastening() && !g.driver && !g.cfg.fence()) g.tool();
                assert(g.use(true,1.,true)==Result::Ok);
            }
        }
        assert(g.reply(g.requiredReply())==Result::Ok && g.finished());
        if(legacyDirect) g.upgrade.ready=true;
        assert(g.beginUpgrade());
        g.phone=false;
        l.begin(g.cfg,g.settledPolicy,2027,1,1,9.);
        l.setInvestment(g.receipt.total,g.upgrade.spentCents);
        assert(archive::canSave(g,l));
    }
    void buy(int unit,int pack=-1,int dock=-1)
    {
        if(g.upgrade.phase==UpgradePhase::Done) assert(g.nextUpgrade(l));
        int choice=-1;
        for(int i=0;i<g.upgradeCount();++i)
        {
            const auto o=g.upgradeOffer(i);
            if(unit<0?o.addPanel():!o.addPanel() && o.unit==unit && o.pack==pack && o.dock==dock)
            { choice=i; break; }
        }
        assert(choice>=0);
        if(unit<0) assert(g.confirmPanelPlan());
        if(unit<0 && g.cfg.unit==16 && g.cfg.count==8 && g.cfg.panel==0)
            pvlegacy::mailOld(g,choice);
        else assert(g.orderUpgrade(choice));
        assert(!archive::canSave(g,l));
        for(int k=0;k<60 && g.upgrade.phase!=UpgradePhase::Done;++k)
            assert(g.nextUpgrade(l));
        assert(g.upgrade.phase==UpgradePhase::Done && archive::canSave(g,l));
    }
};

void editedShade(const fs::path& dir)
{
    HomeState a,b;
    a.start(Site::Garden,0,2);
    auto& g=a.g;
    auto& life=a.l;
    g.cfg.emptyLot=true;
    assert(g.initializeEnvironment() && g.cfg.items==0);
    const energy::Sky sky(g.cfg.city,2,15,g.cfg.localWeather);
    life.begin(g.cfg,g.settledPolicy,2027,3,15,12.+sky.offset);
    life.setInvestment(g.receipt.total,g.upgrade.spentCents);
    const auto sun=life.sun();
    const auto clear=directShade(g.cfg.spec(),sun);
    const auto original=life.pv;
    assert(clear.panels==2 && !clear.affected && clear.incident>0. && original>0.);
    assert(g.beginEnvironment(life) && g.addEnvironment(Item::Maple));
    const auto p=g.cfg.center(0);
    // At local solar noon the engine rotates the incoming south ray by
    // -heading. Put the tree upstream, then test both directions of travel.
    const double yaw=g.cfg.headingDeg*rad,x=std::cos(yaw),y=-std::sin(yaw);
    assert(g.placeEnvironment(p.x-320.*x,p.y-320.*y));
    const auto tree=directShade(g.environment.draft.spec(),sun);
    const auto preview=g.environmentPreview(life);
    assert(tree.affected>0 && tree.fraction()>0. && preview<original);
    assert(g.applyEnvironment(life) && life.pv==preview);
    const auto file=dir/"MeasuredShade.swa";
    assert(a.store(file) && b.open(file));
    const auto loaded=directShade(b.g.cfg.spec(),b.l.sun());
    assert(loaded.affected==tree.affected && std::abs(loaded.fraction()-tree.fraction())<1.e-8);
    assert(std::abs(b.l.pv-preview)<1.e-6);
    assert(g.beginEnvironment(life));
    g.environment.selected=0;
    assert(g.removeEnvironment() && g.addEnvironment(Item::House));
    assert(g.placeEnvironment(-1680.*x,-1680.*y) && g.resizeEnvironment(0,40));
    const auto house=directShade(g.environment.draft.spec(),sun);
    const auto shaded=g.environmentPreview(life);
    assert(house.affected==2 && house.fraction()>.99 && shaded<original);
    assert(g.applyEnvironment(life) && life.pv==shaded && a.store(file) && b.open(file));
    assert(directShade(b.g.cfg.spec(),b.l.sun()).fraction()>.99 && std::abs(b.l.pv-shaded)<1.e-6);
    assert(g.beginEnvironment(life));
    g.environment.selected=0;
    assert(g.placeEnvironment(2750.*x,2750.*y));
    assert(!directShade(g.environment.draft.spec(),sun).affected);
    assert(std::abs(g.environmentPreview(life)-original)<1.e-5);
    g.cancelEnvironment();
    assert(life.pv==shaded);
    std::printf("PASS archive: clear %.2f W, tree %.2f W (%.2f%%), house %.2f W (%.2f%%), restore and cancel\n",
                original,preview,tree.fraction()*100.,shaded,house.fraction()*100.);
}

void relocatedModule(const fs::path& dir)
{
    HomeState a,b;
    a.start(Site::Tile,1,4);
    auto& g=a.g;
    const auto slot=dir/"MovedPanel.swa",copy=dir/"MovedPanelCopy.swa";
    assert(a.store(slot));
    const auto version=read(slot)[4];
    const auto original=g.receipt.total;
    assert(g.rotateInstalled(0) && g.commitInstalled(a.l));
    assert(g.cfg.transposed(0));
    assert(a.store(slot) && read(slot)[4]==version && b.open(slot));
    assert(b.g.cfg.transposed(0) && b.g.upgrade.history==g.upgrade.history);
    assert(g.switchInstalled(0,Site::Balcony) && g.commitInstalled(a.l));
    assert(g.receipt.total==original && g.upgrade.orders==2 && g.cfg.count==4);
    for(const auto& move:g.upgrade.history) assert(!move.freightCents);
    assert(a.store(slot) && read(slot)[4]==version && b.open(slot));
    assert(b.g.cfg.retroBalcony() && b.g.cfg.panelSite(0)==Site::Balcony);
    assert(b.g.upgrade.history==g.upgrade.history && b.g.balanceCents==g.balanceCents);
    assert(b.store(copy) && read(copy)==read(slot));
    assert(b.g.switchInstalled(0,Site::Tile) && b.g.commitInstalled(b.l));
    assert(b.store(copy) && a.open(copy) && !g.cfg.retroBalcony());
    std::puts("PASS archive: rotation and roof/balcony moves preserve format, invoice and ledger");
}

void repairIfNeeded(HomeState& state)
{
    if(state.l.faulted && !state.l.called) assert(state.l.repair(state.l.fault));
}

void household(const fs::path& dir)
{
    HomeState a,b;
    const auto primary=dir/"House.swa",copy=dir/"Copy.swa",backup=dir/"House.swa.bak";
    assert(!a.store(primary) && !archive::available(primary.wstring().c_str()) && !a.open(primary));
    a.start(Site::Garden,0,2);
    auto& l=a.l;
    auto& g=a.g;
    assert(a.store(primary) && archive::available(primary.wstring().c_str()));
    assert(b.open(primary) && !b.g.cfg.needsMeter() && !b.g.receipt.hasMeter() && b.g.freePlay);
    const auto first=read(primary);
    a.buy(2);
    a.buy(4,-1,0);
    a.buy(4,2);
    a.buy(-1);
    assert(g.nextUpgrade(l) && g.upgrade.history.size()==4 && g.cfg.count==3);
    assert(g.beginEnvironment(l) && !archive::canSave(g,l));
    assert(g.addEnvironment(Item::Fir));
    const int fir=g.environment.selected;
    assert(g.placeEnvironment(-317.,912.) && g.resizeEnvironment(30,3) && g.applyEnvironment(l));
    assert(g.cfg.customEnvironment && g.cfg.items>0);
    assert(g.beginEnvironment(l) && g.addEnvironment(Item::House));
    const int farHouse=g.environment.selected;
    assert(g.placeEnvironment(-10000.,10000.) && g.resizeEnvironment(15,0) && g.applyEnvironment(l));
    assert(l.previewDevice(g.cfg,l.items(),bedKind,livingFloor(g.cfg)) && l.placeDevice(g.cfg));
    assert(l.previewDevice(g.cfg,l.items(),6,livingFloor(g.cfg)) && l.placeDevice(g.cfg));
    assert(l.setWatts(6,413));
    l.setMode(6,1);
    l.shiftMinutes(1,true,13);
    EVConfig ev;
    ev.enabled=true;
    ev.mode=EVMode::Cheap;
    assert(l.setEV(ev));
    l.advance(g.cfg,g.settledPolicy,34.75);
    assert(!l.autoEvents);
    l.toggleEvents();
    assert(l.trigger(Fault::Trip) && l.callRepair());
    l.advance(g.cfg,g.settledPolicy,.5);
    l.running=false;
    l.rate=6;
    g.review.rate=6;
    l.backup=true;
    assert(a.store(primary) && read(backup)==first && b.open(primary));
    const auto& tree=b.g.cfg.decor[fir];
    assert(tree.item==Item::Fir && tree.at.u==-317. && tree.at.v==912. && tree.scalePct==400);
    assert(tree.width()==g.cfg.decor[fir].width() && tree.height()==g.cfg.decor[fir].height());
    assert(b.g.cfg.spec().shadows.objects[fir]==g.cfg.spec().shadows.objects[fir]);
    const auto& home=b.g.cfg.decor[farHouse];
    assert(home.at.u==-10000. && home.at.v==10000. && home.scalePct==250);
    assert(b.g.cfg.spec().shadows.objects[farHouse]==g.cfg.spec().shadows.objects[farHouse]);
    assert(b.g.finished() && b.g.rig.finished() && b.l.currentBuild(b.g.cfg) && b.g.upgrade.history==g.upgrade.history);
    assert(b.g.receipt.total==g.receipt.total && b.g.balanceCents==g.balanceCents && !b.g.receipt.hasMeter());
    assert(b.g.cfg.needsMeter() && b.g.smartPage==4 && b.g.cfg.storage()==g.cfg.storage());
    assert(b.g.upgradeCount()==g.upgradeCount() && b.l.installed==7 && b.l.furnishings==1);
    assert(b.l.apps[6].watts==413 && b.l.apps[7].kind==bedKind && b.l.apps[1].startMinute==13);
    assert(b.l.called && b.l.repairMinutes==60. && !b.l.running && b.l.rate==6 && b.l.backup);
    assert(b.g.review.rate==6 && Life::speeds[b.l.rate]==108000.);
    assert(b.l.ev.total.trips==l.ev.total.trips && b.l.ev.stored==l.ev.stored && b.l.total.euro()==l.total.euro());
    assert(b.store(copy) && read(primary)==read(copy));
    const auto fastSlot=dir/"FastClock.swa";
    for(int rate:{7,8})
    {
        l.rate=rate;
        assert(a.store(fastSlot) && b.open(fastSlot));
        assert(b.l.rate==rate && Life::speeds[b.l.rate]==(rate==7?360000.:10800000.));
        assert(b.l.hour==l.hour && b.l.days==l.days && b.l.stored==l.stored && b.l.called);
        assert(b.store(copy) && read(fastSlot)==read(copy));
    }
    l.rate=6;
    assert(b.open(primary) && b.l.rate==6);
    for(int i=0;i<450;++i)
    {
        repairIfNeeded(a);
        repairIfNeeded(b);
        l.advance(g.cfg,g.settledPolicy,24.);
        b.l.advance(b.g.cfg,b.g.settledPolicy,24.);
        assert(l.stored==b.l.stored && l.total.used==b.l.total.used && l.total.pv==b.l.total.pv);
        assert(l.ev.total.km==b.l.ev.total.km && l.ev.total.trips==b.l.ev.total.trips);
        assert(l.fault==b.l.fault && l.incidents==b.l.incidents && l.snowWh==b.l.snowWh);
    }
    assert(l.incidents>5 && l.ev.total.trips>250);
    assert(a.store(primary) && b.store(copy) && read(primary)==read(copy));
    b.buy(-1);
    assert(b.store(copy) && a.open(copy) && a.g.cfg.count==4 && a.g.upgrade.phase==UpgradePhase::Done);
    assert(a.g.nextUpgrade(a.l) && a.g.upgrade.phase==UpgradePhase::Idle);
    std::printf("PASS archive: byte-exact round trip, 450 days continued, %d incidents, %d trips, 5 upgrades, room, outage, weather and EV\n",
        a.l.incidents,a.l.ev.total.trips);

    // Load the installation with its complete purchase history, then start a
    // fresh clock in memory. Only an explicit save writes the new timeline.
    const auto oldSlot=read(copy);
    const auto resetSlot=dir/"NewClock.swa";
    const auto funds=g.balanceCents;
    const auto history=g.upgrade.history;
    assert(l.restart(g.cfg,g.settledPolicy,2028,2,29,1439/60.));
    assert(!l.total.pv && !l.today.load && !l.incidents && !l.days);
    assert(read(copy)==oldSlot && a.store(resetSlot) && read(copy)==oldSlot && b.open(resetSlot));
    assert(b.g.balanceCents==funds && b.g.upgrade.history==history && b.award==a.award);
    assert(b.g.cfg.spec()==g.cfg.spec() && b.g.cfg.customEnvironment && b.g.cfg.items==g.cfg.items);
    assert(b.l.furnishings==1 && b.l.installed==7 && b.l.apps[6].watts==413 && b.l.apps[1].startMinute==13);
    assert(!b.l.running && b.l.rate==6 && b.l.backup && b.l.ev.cfg.mode==EVMode::Cheap && !b.l.ev.total.trips);
    assert(b.l.year==2028 && b.l.month==2 && b.l.day==29 && !b.l.days && Life::minuteOfDay(b.l.hour)==1439);
    assert(b.l.skipPeriod(b.g.cfg,b.g.settledPolicy,122) && b.l.days==121 && b.l.pendingConnection() && b.l.outage());
    b.l.advance(b.g.cfg,b.g.settledPolicy,6.);
    assert(b.l.communication());
    assert(a.open(copy) && a.l.days>400 && a.l.incidents>5 && a.l.total.pv>0.);
    std::puts("PASS archive: date reset, leap day, installations, original save, first incident after reload");
}

void planning(const fs::path& dir)
{
    HomeState a,b;
    const auto slot=dir/"Plan.swa",copy=dir/"PlanCopy.swa";
    auto& roof=a.g.cfg;
    a.start(Site::Tile,4,4,true,1,false,true);
    assert(roof.large() && roof.zonesOK() && roof.zones==1);
    a.buy(-1);
    auto& l=a.l;
    assert(!roof.originalSmallLot && roof.count==5);
    l.toggleEvents();
    assert(l.autoEvents && l.trigger(Fault::Offline,Life::Connection::Api));
    l.diagnosed=true;
    l.toggleEvents();
    assert(a.store(slot) && read(slot)[4]==5 && b.open(slot));
    const auto& restored=b.g.cfg;
    const auto& z=restored.zone[0];
    assert(restored.housePlanned && restored.houseLarge && !restored.originalSmallLot);
    assert(restored.zones==1 && z.at.face==Face::Roof && z.at.u==600. && z.at.v==0.);
    assert(z.halfU==30. && z.halfV==70. && b.g.upgrade.history==a.g.upgrade.history);
    assert(b.l.communication() && b.l.diagnosed && b.l.connection==Life::Connection::Api && !b.l.autoEvents);
    assert(b.store(copy) && read(slot)==read(copy));
    assert(b.l.repair(Fault::Offline) && !b.l.diagnosed);
    b.l.advance(restored,b.g.settledPolicy,366.*24.);
    assert(!b.l.incident() && b.l.incidents==1 && b.l.total.pv>0.);
    b.l.toggleEvents();
    b.l.advance(restored,b.g.settledPolicy,60.*24.);
    assert(b.l.outage() && !b.l.called && b.l.repairMinutes==360.);
    assert(b.store(copy) && a.open(copy));
    a.l.advance(a.g.cfg,a.g.settledPolicy,6.);
    assert(!a.l.incident() && a.l.repaired==2);
    const auto old=read(slot);
    roof.zone[0].halfV=0.;
    assert(!a.store(slot) && read(slot)==old);
    roof.zones=maxZones+1;
    assert(!a.store(slot) && read(slot)==old);
    std::puts("PASS archive: planned large roof and exclusion, 4 to 5 panels, API diagnosis, event toggle and restoration");
}

void independentRoofObjects(const fs::path& dir)
{
    HomeState a,b;
    const auto slot=dir/"Roof.swa",copy=dir/"RoofCopy.swa",bad=dir/"BadRoof.swa";
    a.start(Site::Tile,4,4,true,1,false,true);
    auto& home=a.g.cfg;
    HouseEditor editor;
    editor.face=Face::Rear;
    assert(editor.add(home,Item::Chimney));
    const int stack=editor.selected;
    assert(editor.add(home,Item::Skylight));
    const int skylight=editor.selected;
    a.l.applyEnvironment(home);
    assert(a.store(slot) && read(slot)[4]<9 && b.open(slot));
    const auto& loaded=b.g.cfg;
    assert(loaded.decor[stack].roofWidth()==104 && loaded.decor[stack].roofLength()==102);
    assert(loaded.decor[skylight].roofWidth()==100 && loaded.decor[skylight].roofLength()==140);
    assert(editor.resizeObject(home,0,85) && editor.resizeObject(home,1,173));
    editor.selected=stack;
    assert(editor.resizeObject(home,0,138) && editor.resizeObject(home,1,62));
    a.l.applyEnvironment(home);
    assert(!a.l.recent.count && a.store(slot) && read(slot)[4]==9 && b.open(slot));
    assert(loaded.decor[stack].roofWidth()==138 && loaded.decor[stack].roofLength()==62);
    assert(loaded.decor[skylight].roofWidth()==85 && loaded.decor[skylight].roofLength()==173);
    assert(loaded.spec().shadows==home.spec().shadows && b.store(copy) && read(copy)==read(slot));
    const auto clean=read(slot);
    home.decor[stack].roofLengthCm=501;
    assert(!a.store(slot) && clean==read(slot));
    home.decor[stack].roofLengthCm=62;
    const int marker[]={138,62};
    const auto bytes=reinterpret_cast<const unsigned char*>(marker);
    auto broken=clean;
    auto where=std::search(broken.begin(),broken.end(),bytes,bytes+sizeof(marker));
    assert(where!=broken.end());
    *where=18;
    repairCRC(broken);
    write(bad,broken);
    assert(!b.open(bad) && loaded.decor[stack].roofWidth()==138);
    auto& farm=a.g.farm;
    assert(farm.operate(4,0.) && farm.operate(5,0.) && farm.operate(1,1400.));
    farm.years=2;
    a.l.advance(home,a.g.settledPolicy,42.);
    assert(a.l.recent.count && a.store(slot) && b.open(slot) && b.store(copy) && read(copy)==read(slot));
    assert(b.g.farm.valid() && b.g.farm.cabinets==2 && b.g.farm.containers==1 && b.g.farm.years==2);
    assert(b.g.farm.generated==farm.generated && b.g.farm.stored==farm.stored);
    assert(b.l.recent.count==a.l.recent.count && b.l.total.pv==a.l.total.pv);
    std::puts("PASS archive: default roof compatibility, V9 roof sizes, shading, invalid records, park ledgers and readings");
}

void historicLead(const fs::path& dir)
{
    HomeState a,b;
    const auto slot=dir/"BeforeLeads.swa",copy=dir/"BeforeLeadsCopy.swa";
    a.start(Site::Tile,2,4,true,0);
    auto& g=a.g;
    auto& d=g.cfg.design;
    // A prior installer paid for a cut longer than the current 15 m maximum.
    // Construct the old invoice directly without going through modern Apply.
    d.acFloor=Face::EG;
    d.acX=d.rear();
    d.acY=d.half()-15.;
    assert(d.outletOK(g.cfg,d.acFloor,d.acX,d.acY));
    const auto point=g.cfg.outletAnchor();
    assert(!g.cfg.acLead(point).allowed());
    const int half=g.cfg.legacyACHalfMetres(point);
    auto& bill=g.receipt;
    int index=-1;
    for(int i=0;i<bill.size;++i) if(bill.rows[i].kind==Supply::AC) index=i;
    assert(index>=0 && half>30);
    auto& row=bill.rows[index];
    const int difference=half*50-row.cents;
    row={Supply::AC,0,half,half*50};
    bill.total+=difference;
    bill.groups[3]+=difference;
    g.balanceCents-=difference;
    a.l.setInvestment(bill.total,g.upgrade.spentCents);
    assert(a.store(slot) && b.open(slot));
    assert(b.g.receipt.rows[index].byLength() && b.g.receipt.rows[index].amount==half);
    assert(b.g.receipt.total==bill.total && b.g.balanceCents==g.balanceCents);
    assert(b.store(copy) && read(slot)==read(copy));
    ++row.amount;
    assert(!a.store(slot) && read(slot)==read(copy));
    std::puts("PASS archive: historic overlength AC lead, exact old billing, no repricing");
}

void paidMove(const fs::path& dir)
{
    const auto slot=dir/"PaidMove.swa";
    for(int id:{2,3})
    {
        HomeState a,b;
        a.start(Site::Garden,id,2,true,0,false,false,false,false,0.,true);
        auto& g=a.g;
        const int before=g.receipt.total;
        const auto initial=g.cfg.mount;
        for(double delta:{700.,0.,700.})
        {
            g.beginLayout();
            assert(g.editing);
            g.cfg.mount=initial;
            g.cfg.mount.v+=delta;
            assert(g.commit(true));
            // Skip the repeated installation animation for the same wiring.
            g.step=Step::Finish;
            a.l.applyEnvironment(g.cfg);
            a.l.setInvestment(g.receipt.total,g.upgrade.spentCents);
            const int due=id==2?3790:0;
            assert(g.receipt.total==before+due && g.balanceCents==g.budgetCents-before-due);
            assert(a.store(slot) && b.open(slot));
            assert(b.g.receipt.total==before+due && retrofit::owns15(b.g)==(id==2));
        }
    }
    std::puts("PASS archive: paid Anker and Zendure position changes, zero duplicate charges");
}

void rackAngles(const fs::path& dir)
{
    HomeState a,b;
    a.start(Site::Tile,1,4);
    const auto old=dir/"BeforeTilt.swa",changed=dir/"RackTilt.swa",copy=dir/"RackTiltAgain.swa";
    assert(a.store(old));
    const auto original=read(old);
    // Header, career award, site, panel, inverter, count, wall, city, roof.
    constexpr int wall=36,roof=44;
    assert(original[wall]==70 && original[roof]==30);
    assert(b.open(old) && b.g.cfg.rearEnabled && b.g.cfg.tileOffset==0);
    auto& cfg=a.g.cfg;
    assert(cfg.adjustTilt(Site::Tile,1));
    assert(cfg.adjustTilt(Site::Flat,-1));
    assert(cfg.adjustTilt(Site::Garden,2));
    assert(cfg.adjustTilt(Site::Balcony,1));
    cfg.rearEnabled=false;
    a.l.begin(cfg,a.g.settledPolicy,2027,1,1,9.);
    a.l.setInvestment(a.g.receipt.total,a.g.upgrade.spentCents);
    assert(a.store(changed));
    const auto bytes=read(changed);
    assert(bytes.size()==original.size() && bytes[4]==original[4]);
    assert(b.open(changed));
    const auto& restored=b.g.cfg;
    assert(restored.spec()==cfg.spec() && !restored.rearEnabled && restored.roofAngle==30);
    assert(restored.mountTilt(Site::Tile)==35 && restored.mountTilt(Site::Flat)==15 &&
        restored.mountTilt(Site::Garden)==30 && restored.mountTilt(Site::Balcony)==75 &&
        restored.mountTilt(Site::Wall)==70);
    assert(b.store(copy) && read(copy)==bytes);
    for(int offset:{wall+1,roof+2,roof+3})
    {
        auto damaged=bytes;
        damaged[offset]=255;
        repairCRC(damaged);
        assert(!archive::prepare(damaged));
    }
    std::puts("PASS archive: legacy and independently adjusted mounts, rear switch, invalid angles");
}

void mixedOrientation(const fs::path& dir)
{
    HomeState created,restored;
    created.start(Site::Garden,3,2,true,0,false,false,false,false,0.,false,true);
    const auto slot=dir/"MixedOrientation.swa",copy=dir/"MixedOrientationCopy.swa";
    assert(created.store(slot) && restored.open(slot));
    const auto& b=restored.g.cfg;
    assert(b.count==2 && b.transposed(0) && !b.transposed(1) && b.layoutOK());
    for(int i=0;i<2;++i)
    {
        assert((b.center(i)-created.g.cfg.center(i)).size()<.001);
        assert(b.angle(i)==created.g.cfg.angle(i) && b.angle(i)==0);
    }
    assert(restored.store(copy) && read(slot)==read(copy));
    std::puts("PASS archive: mixed aspects retained, unchanged yaw and byte-identical resave");
}

void uprightBalcony(const fs::path& dir)
{
    // Framed modules no longer turn upright on the balcony: the lower edge
    // would hang past the floor. A layout paid for earlier still opens.
    HomeState paid,opened;
    paid.keepUpright=true;
    paid.start(Site::Balcony,3,1,true,1);
    const auto slot=dir/"UprightBalcony.swa",copy=dir/"UprightBalconyCopy.swa";
    assert(paid.store(slot) && opened.open(slot));
    auto& b=opened.g.cfg;
    assert(b.balconyKept && !b.legacyEquipment && b.transposed(0) && b.layoutOK());
    assert((b.center(0)-paid.g.cfg.center(0)).size()<.001);
    assert(opened.store(copy) && read(slot)==read(copy));
    auto fresh=b;
    fresh.balconyKept=false;
    assert(!fresh.layoutOK());
    std::puts("PASS archive: upright framed balcony module from an earlier layout retained, byte-identical resave");
}

void unavailableLead(const fs::path& dir)
{
    HomeState a,b;
    const auto slot=dir/"NoShopLead.swa",copy=dir/"NoShopLeadCopy.swa",expanded=dir/"NoShopLeadExpanded.swa";
    a.start(Site::Garden,3,2,true,0,false,false,false,false,800.);
    const auto paid=a.g.receipt.total;
    auto verify=[&](const Game& g)
    {
        const auto lead=g.cfg.acLead(g.cfg.outletAnchor());
        assert(std::abs(lead.cm-800.)<1.e-7 && lead.state==aclead::State::Unavailable);
        assert(lead.allowed() && !lead.cents && !lead.number() && !retrofit::owns15(g));
        assert(g.paid && g.receipt.total==paid && g.balanceCents==g.budgetCents-paid-g.upgrade.spentCents);
        for(int i=0;i<g.receipt.size;++i)
            assert(g.receipt.rows[i].kind!=Supply::AC && g.receipt.rows[i].kind!=Supply::BatteryAC);
    };
    verify(a.g);
    assert(a.store(slot) && b.open(slot));
    verify(b.g);
    assert(b.store(copy) && read(slot)==read(copy));
    // A forged, free 3 m line cannot make an 8 m route valid as a stock kit.
    a.g.receipt.add(3,Supply::AC,1,0,3);
    assert(!a.store(slot) && read(slot)==read(copy));
    b.buy(-1);
    assert(b.g.cfg.count==3 && b.g.upgrade.history.size()==1 && b.g.upgrade.history.front().addPanel());
    verify(b.g);
    assert(b.store(expanded) && a.open(expanded) && a.g.upgrade.history==b.g.upgrade.history);
    verify(a.g);
    std::puts("PASS archive: Zendure 8 m without a finished lead, forged line refused, identical save and panel addition");
}

void pendingRelocation(const fs::path& dir)
{
    HomeState a,b;
    const auto slot=dir/"BeforePendingLimit.swa",copy=dir/"BeforePendingLimitCopy.swa";
    a.start(Site::Garden,0,2,true,0);
    auto& g=a.g;
    auto issued=g.cfg;
    int index=-1;
    for(int i=0;i<g.upgradeCount();++i)
        if(g.upgradeOffer(i).unit==16 && g.upgradeOffer(i).includesMeter()) index=i;
    assert(index>=0 && g.beginReplacement(index,&a.l));
    const Anchor target{Face::Ground,-480.,-240.};
    assert(g.moveReplacement(target,&a.l) && g.confirmReplacement(&a.l));
    const auto offer=g.upgradeOffer(index);
    assert(offer.relocated && !offer.acCents && !offer.acHalfMetres && !offer.historicAC());
    a.buy(16);
    assert(g.upgrade.history.front()==offer && g.cfg.acLead(g.cfg.outletAnchor()).state==aclead::State::Pending);
    // Reconstruct a pre-limit case. The wall socket is still within the old
    // inverter's 5 m reach. Only the replacement's unpriced AC route is 16 m.
    Anchor at{Face::EG,45.,0.};
    const auto from=g.cfg.acOrigin(),to=g.cfg.homeOutlet(at);
    at.v=from.y-(1600.-std::abs(from.x-to.x)-std::abs(from.z-to.z));
    assert(issued.setOutlet(at) && issued.acLead(at).state==aclead::State::Supplied);
    assert(std::abs(g.cfg.acDistance(at)-1600.)<1.e-7);
    assert(!g.cfg.setOutlet(at) && g.cfg.acLead(at).state==aclead::State::TooLong);
    auto& d=g.cfg.design;
    d.acFloor=at.face; d.acX=at.u; d.acY=at.v;
    assert(g.cfg.layoutOK() && !quote(g.cfg,g.budgetCents).valid());
    assert(a.store(slot) && b.open(slot) && b.store(copy) && read(copy)==read(slot));
    assert(b.g.upgrade.history==g.upgrade.history && b.g.balanceCents==g.balanceCents);
    assert(b.g.cfg.design==d && b.g.cfg.acLead(at).state==aclead::State::TooLong);
    ++g.upgrade.history.front().acCents;
    assert(!a.store(slot) && read(slot)==read(copy));
    std::puts("PASS archive: historical 16 m Pending relocation retained, new order and altered AC charge refused");
}

void relocatedOutlet(const fs::path& dir)
{
    HomeState a,b;
    const auto slot=dir/"Outlet.swa",copy=dir/"OutletCopy.swa";
    a.start(Site::Tile,4,4,true,1,false,true,false,true);
    auto& d=a.g.cfg.design;
    assert(d.acFloor==Face::EG && d.acX==45. && d.acY==-215.);
    assert(a.store(slot) && read(slot)[4]==9 && b.open(slot));
    assert(b.g.cfg.design==d && b.g.receipt.total==a.g.receipt.total);
    assert(b.store(copy) && read(slot)==read(copy));
    d.acFloor=Face::Roof;
    assert(!a.store(slot) && read(slot)==read(copy));
    d.acFloor=Face::EG;
    d.acX=-1.;
    assert(!a.store(slot) && read(slot)==read(copy));
    std::puts("PASS archive: independent V9 indoor AC outlet and invalid positions");
}

void retainedConnection(const fs::path& dir)
{
    HomeState a,b;
    const auto slot=dir/"Offline.swa",copy=dir/"Overlap.swa",legacy=dir/"OfflineV4.swa";
    a.start(Site::Tile,4,12,true,0);
    const auto& roof=a.g.cfg;
    const auto mode=a.g.settledPolicy;
    auto& l=a.l;
    l.toggleEvents();
    l.advance(roof,mode,59.*24.);
    assert(l.communication());
    l.diagnosed=true;
    l.recent={}; // Recreate a pre-trend V5 export for the V4 migration.
    assert(a.store(slot) && read(slot)[4]==5);
    // V4 had only the frozen service date. A still-open connection gets
    // a new seasonal appointment without replaying the old downtime.
    auto bytes=read(slot);
    bytes.resize(bytes.size()-5);
    bytes[4]=4;
    const unsigned size=unsigned(bytes.size()-16);
    std::memcpy(bytes.data()+8,&size,sizeof(size));
    repairCRC(bytes);
    write(legacy,bytes);
    assert(b.open(legacy) && b.l.communication() && b.l.diagnosed && b.l.days==59);
    b.l.advance(roof,mode,61.*24.+9.);
    assert(b.l.outage() && b.l.pendingConnection() && b.l.diagnosed && b.l.repairMinutes==360.);
    assert(b.store(slot) && a.open(slot) && a.store(copy) && read(slot)==read(copy));
    assert(l.outage() && l.pendingConnection() && !l.communication() && l.diagnosed);
    assert(l.callRepair());
    l.advance(roof,mode,1.5);
    assert(l.communication() && l.diagnosed && !l.called);
    b.l.advance(roof,mode,6.);
    assert(b.l.communication() && b.l.diagnosed);
    assert(b.l.skipPeriod(roof,mode,90) && b.l.hail && b.l.pendingConnection());
    assert(b.store(slot) && a.open(slot) && l.hail && l.diagnosed);
    l.advance(roof,mode,.5);
    assert(l.communication() && !l.hail && l.diagnosed);
    for(int i=0;i<8 && !l.snow;++i)
    {
        l.skipPeriod(roof,mode,90);
        if(l.outage()) l.advance(roof,mode,6.);
    }
    assert(l.snow && l.pendingConnection() && l.diagnosed);
    assert(a.store(slot) && b.open(slot) && b.l.snow && b.l.pendingConnection());
    l.advance(roof,mode,17.);
    b.l.advance(roof,mode,17.);
    assert(l.communication() && b.l.communication() && l.diagnosed && b.l.diagnosed);
    const double hours=(677-l.days)*24.+9.-l.hour;
    l.advance(roof,mode,hours);
    b.l.advance(roof,mode,hours);
    assert(l.days==677 && l.communication() && l.diagnosed && l.incidents==5 && l.repaired==1);
    assert(a.store(slot) && b.store(copy) && read(slot)==read(copy));
    l.recent={}; // The following two corruptions target the V5 tail.
    assert(a.store(slot) && read(slot)[4]==5);
    bytes=read(slot);
    bytes[bytes.size()-5]=1; // no concurrent physical event
    repairCRC(bytes);
    write(copy,bytes);
    assert(!b.open(copy) && b.l.diagnosed && b.l.days==677);
    bytes=read(slot);
    bytes[bytes.size()-4]=8; // invalid phase in an eight-window calendar
    repairCRC(bytes);
    write(copy,bytes);
    assert(!b.open(copy) && b.l.communication());
    assert(l.repair(Fault::Offline) && !l.pendingConnection() && !l.diagnosed);
    std::puts("PASS archive: V4 offline migration, outage + service, hail, snow, 677-day continuation, invalid suspended cases rejected");
}

void consumptionHistory(const fs::path& dir)
{
    HomeState a,b;
    const auto slot=dir/"Consumption.swa",copy=dir/"Continued.swa",legacy=dir/"BeforeHistory.swa";
    a.start(Site::Garden,0,2);
    auto& l=a.l;
    const auto& roof=a.g.cfg;
    const auto mode=a.g.settledPolicy;
    assert(l.restart(roof,mode,2028,2,29,1337/60.) && l.startMinute==1337);
    assert(!l.autoEvents);
    auto add=[&](int kind)
    {
        assert(l.previewDevice(roof,l.items(),kind,livingFloor(roof)) && l.placeDevice(roof));
        if(catalogue[kind].watts) l.setMode(l.installed-1,1);
    };
    add(6);
    add(7);
    add(bedKind);
    l.advance(roof,mode,.5);
    const double demand=l.total.load;
    const double first=l.total.app[6],second=l.total.app[7];
    assert(first>0. && second>0. && l.removeDevice(6) && l.removeDevice(7));
    assert(l.removedCount[6]==1 && l.removedKWh[6]==first && l.removedTodayKWh[6]==first);
    assert(!l.removedCount[bedKind] && l.total.app[6]==second && l.apps[6].kind==7 && l.total.load==demand);
    add(6);
    assert(!l.total.app[7] && l.removeDevice(7) && l.removedCount[6]==1);
    add(6);
    l.advance(roof,mode,.5);
    assert(l.removeDevice(7) && l.removedCount[6]==2 && l.removedKWh[6]==2.*first);
    assert(a.store(slot) && b.open(slot) && b.store(copy) && read(copy)==read(slot));
    assert(b.l.historyComplete && b.l.startMinute==1337 && b.l.removedCount[6]==2 &&
           b.l.removedTodayKWh[6]==2.*first && b.l.removedKWh[6]==2.*first);
    // V3 contained all other fields but no itemised removals, original
    // minute or crossover stamp. Its remaining balance is not labelled.
    auto bytes=read(slot);
    constexpr int scheduleBytes=45,historyBytes=21+20*(wardrobeKind+1);
    bytes.erase(bytes.end()-scheduleBytes-historyBytes,bytes.end()-scheduleBytes);
    bytes[4]=3;
    const unsigned size=unsigned(bytes.size()-16);
    std::memcpy(bytes.data()+8,&size,sizeof(size));
    repairCRC(bytes);
    write(legacy,bytes);
    assert(b.open(legacy) && !b.l.historyComplete && b.l.startMinute==-1 &&
           !b.l.removedCount[6] && b.l.paybackDay==-1 && b.l.total.load==l.total.load);
    assert(b.store(copy) && read(copy)==bytes);
    assert(b.l.removeDevice(6) && b.store(copy) && b.open(copy) && !b.l.historyComplete &&
           b.l.removedCount[7]==1 && !b.l.removedCount[6]);
    assert(b.open(slot));
    b.l.advance(roof,mode,1.);
    assert(!b.l.removedTodayKWh[6] && b.l.removedKWh[6]==2.*first && b.l.day==1 && b.l.month==3);
    assert(b.l.removeDevice(6) && b.l.removedTodayKWh[7]>0. && b.l.removedTodayKWh[7]<b.l.removedKWh[7]);
    const int initial=b.g.receipt.total;
    for(int year=0;year<30 && b.l.paybackDay<0;++year) b.l.advance(roof,mode,365.*24.);
    assert(b.l.total.euro()>=initial*.01 && b.l.paybackDay>0 && b.l.paybackMinute>=0);
    const int paidDay=b.l.paybackDay,paidMinute=b.l.paybackMinute;
    b.buy(2);
    assert(b.g.upgrade.spentCents>0 && b.store(copy) && a.open(copy));
    assert(l.paybackDay==paidDay && l.paybackMinute==paidMinute && l.paybackInvestmentCents==initial);
    l.removedTodayKWh[6]=100.;
    assert(!a.store(copy));
    l.removedTodayKWh[6]=0.;
    ++l.paybackDay;
    l.paybackMinute=1440;
    assert(!a.store(copy) && a.open(copy) && l.paybackMinute==paidMinute);
    assert(l.restart(roof,mode,2029,4,3,7.25) && l.historyComplete && l.startMinute==435 &&
           !l.removedCount[6] && !l.removedKWh[7] && l.paybackDay==-1 && !l.paybackInvestmentCents);
    std::printf("PASS archive: retired loads, day rollover, V3 migration, start minute 1337, first recovery day %d minute %d, upgrade and reset\n",paidDay,paidMinute);
}

void legacyRooms(const fs::path& dir)
{
    const auto slot=dir/"BeforeDesign.swa",copy=dir/"BeforeDesignCopy.swa";
    for(int version=1;version<=5;++version)
    {
        HomeState a,b;
        a.start(Site::Tile,4,version==2?7:4,true,1,false,version==3);
        if(version==2) a.buy(-1);
        auto& l=a.l;
        const auto& g=a.g;
        assert(l.previewDevice(g.cfg,l.items(),bedKind,Face::OG) && l.placeDevice(g.cfg));
        assert(l.previewDevice(g.cfg,l.items(),6,Face::EG) && l.placeDevice(g.cfg));
        l.setMode(6,1);
        assert(l.setWatts(6,145));
        l.advance(g.cfg,g.settledPolicy,2.25);
        if(version<=3) { l.historyComplete=false; l.startMinute=-1; }
        else assert(l.removeDevice(6));
        if(version<3) l.autoEvents=true; // V1/V2 had no event flag.
        if(version==5)
        {
            assert(l.trigger(Fault::Offline,Life::Connection::Api));
            l.diagnosed=true;
        }
        assert(a.store(slot) && read(slot)[4]==version);
        b.g.cfg.design.facade=3;
        b.g.cfg.design.roomWidth=1800;
        b.g.cfg.design.roomDepth=2400;
        assert(b.open(slot) && !b.g.cfg.design.changed() && !b.g.original.design.changed());
        assert(b.g.cfg.design.roomWidth==1140 && b.g.cfg.design.roomDepth==1040);
        assert(l.items()==b.l.items() && b.g.upgrade.history==g.upgrade.history);
        assert(std::equal(l.apps,l.apps+l.items(),b.l.apps) && b.l.total.euro()==l.total.euro());
        assert(b.store(copy) && read(slot)==read(copy));
    }
    std::puts("PASS archive: V1-V5 preserve older room catalogues, original bytes and live positions");
}

void optionalDesign(const fs::path& dir)
{
    HomeState a,b;
    const auto slot=dir/"Finish.swa",copy=dir/"FinishCopy.swa";
    a.start(Site::Flat,1,2);
    auto& roof=a.g.cfg;
    auto& d=roof.design;
    d.frame=2; d.floorStyle[0]=4; d.wallStyle[0]=3;
    assert(!d.custom && d.changed() && d.valid(roof));
    assert(a.store(slot) && read(slot)[4]==6 && b.open(slot) && b.g.cfg.design==d);
    assert(b.store(copy) && read(slot)==read(copy));
    d.roomDepth+=10;
    assert(!a.store(slot) && read(slot)==read(copy));
    d={};
    auto& l=a.l;
    assert(l.previewDevice(roof,l.items(),diningKind,Face::EG) && l.placeDevice(roof));
    assert(a.store(slot) && read(slot)[4]==6 && b.open(slot) && !b.g.cfg.design.changed());
    assert(b.l.furnishings==1 && b.l.apps[b.l.installed].kind==diningKind);
    assert(b.store(copy) && read(slot)==read(copy));
    assert(b.l.removeDevice(b.l.installed) && b.store(copy) && read(copy)[4]==4);
    std::puts("PASS archive: independent finish choices and dining furniture without custom walls");
}

void expandedInventory(const fs::path& dir)
{
    HomeState a,b;
    const auto slot=dir/"Inventory.swa",copy=dir/"InventoryCopy.swa";
    a.start(Site::Tile,4,4);
    auto& l=a.l;
    auto& roof=a.g.cfg;
    // Even the original side table needs V6 once the old room is full.
    for(int i=0;i<25;++i)
    {
        assert(l.previewDevice(roof,l.items(),11,i%2?Face::OG:Face::EG) && l.placeDevice(roof));
        if(i==23) assert(a.store(slot) && read(slot)[4]==4);
    }
    const auto classic=read(slot);
    assert(a.store(slot) && read(slot)[4]==6 && b.open(slot));
    assert(b.l.furnishings==25 && std::equal(l.apps,l.apps+l.items(),b.l.apps));
    assert(b.store(copy) && read(slot)==read(copy));
    assert(b.l.removeDevice(b.l.items()-1) && b.store(copy) && read(copy)==classic);

    // Exercise every furniture ID, once per floor. Fill both inventories
    // without depending on the objects supplied by a particular preset.
    auto& d=roof.design;
    assert(d.init(roof));
    while(int(d.apps.size())>d.installed) assert(d.remove(int(d.apps.size())-1));
    std::vector<int> kinds;
    for(int i=0;i<roomKinds;++i) if(!catalogue[i].watts) kinds.push_back(i);
    assert(kinds.size()==furnitureKinds);
    std::sort(kinds.begin(),kinds.end(),[](int i,int j)
        { return catalogue[i].width*catalogue[i].depth>catalogue[j].width*catalogue[j].depth; });
    auto add=[&](int kind,Face floor)
    {
        RoomDevice item{kind,floor};
        item.turn=int(d.apps.size()/2%4);
        assert(d.findSpot(roof,item) && d.put(roof,-1,item));
    };
    for(int kind:kinds) for(Face floor:{Face::EG,Face::OG}) add(kind,floor);
    while(d.installed<roomCapacity) add(7,d.installed%2?Face::EG:Face::OG);
    assert(d.valid(roof) && d.apps.size()==roomObjects);
    l.begin(roof,a.g.settledPolicy,2028,2,29,9.25);
    l.setInvestment(a.g.receipt.total,a.g.upgrade.spentCents);
    assert(l.installed==roomCapacity && l.furnishings==furnitureCapacity && !l.canAdd(true) && !l.canAdd(false));
    assert(a.store(slot) && read(slot)[4]==6 && b.open(slot));
    assert(b.g.cfg.design==d && b.g.original.design==d && b.l.items()==roomObjects);
    assert(std::equal(d.apps.begin(),d.apps.end(),b.l.apps) && b.store(copy) && read(slot)==read(copy));
    assert(b.l.removeDevice(b.l.installed) && b.l.removeDevice(b.l.installed-1));
    assert(b.store(copy) && a.open(copy));
    assert(a.g.cfg.design==b.g.cfg.design && a.g.cfg.design.apps.size()==roomObjects);
    assert(l.installed==roomCapacity-1 && l.furnishings==furnitureCapacity-1);
    assert(std::equal(l.apps,l.apps+l.items(),b.l.apps));
    const auto valid=read(copy);
    l.furnishings=furnitureCapacity+1;
    assert(!a.store(copy) && read(copy)==valid);
    b.g.cfg.design.apps.push_back(b.g.cfg.design.apps.back());
    assert(!b.store(copy) && read(copy)==valid);
    std::printf("PASS archive: classic slot 24/25 boundary, %d furniture types, %d appliances and %d furnishings\n",
                furnitureKinds,roomCapacity,furnitureCapacity);
}

void roomDimensions(const fs::path& dir)
{
    HomeState a,b;
    const auto slot=dir/"Dimensions.swa",copy=dir/"DimensionsCopy.swa";
    a.start(Site::Tile,4,4);
    auto& roof=a.g.cfg;
    auto& d=roof.design;
    auto& l=a.l;
    assert(d.init(roof));
    auto roundTrip=[&](int width,int depth)
    {
        assert(d.valid(roof) && d.roomWidth==width && d.roomDepth==depth);
        l.begin(roof,a.g.settledPolicy,2028,2,29,9.25);
        l.setInvestment(a.g.receipt.total,a.g.upgrade.spentCents);
        assert(a.store(slot) && read(slot)[4]==6 && b.open(slot));
        const auto& restored=b.g.cfg.design;
        assert(restored==d && b.g.original.design==d);
        assert(restored.half()==width*.5 && restored.rear()==apartment::front+depth);
        assert(apartment::stairs(restored).hi==width*.5-16.);
        assert(std::equal(d.apps.begin(),d.apps.end(),b.l.apps));
        assert(b.store(copy) && read(copy)==read(slot));
    };
    // Keep the entire two-floor plan, including moved walls and doors.
    const auto shell=roof.house();
    assert(d.matchShell(roof));
    roundTrip(int(2.*shell.halfWidth-60.),int(shell.back-shell.front-60.));
    assert(d.resize(roof,1381,1563));
    roundTrip(1381,1563);
    // Use a minimal household to test both extremes independently of
    // which furniture happens to be included with the house preset.
    while(int(d.apps.size())>roomDefaults) assert(d.remove(int(d.apps.size())-1));
    d.walls.clear();
    assert(d.resize(roof,600,550));
    roundTrip(600,550);
    assert(d.resize(roof,1800,2400));
    roundTrip(1800,2400);
    // Both live floors may now hold furniture beyond the classic bounds.
    for(Face floor:{Face::EG,Face::OG})
    {
        assert(l.previewDevice(roof,l.items(),nightstandKind,floor));
        l.room.preview.x=d.rear()-52.;
        l.room.preview.y=d.half()-51.;
        assert(l.placeDevice(roof));
    }
    assert(a.store(slot) && b.open(slot) && b.g.cfg.design==d);
    assert(b.l.furnishings==2 && std::equal(l.apps,l.apps+l.items(),b.l.apps));
    assert(b.store(copy) && read(copy)==read(slot));
    // A smaller room cannot be saved over this file while those objects
    // still stand outside it. The original, unfurnished design still fits.
    d.roomWidth-=100;
    assert(d.valid(roof) && !a.store(slot) && read(copy)==read(slot));
    std::puts("PASS archive: room limits, matched shell, centimetres and independent live furniture on both floors");
}

void advancedRooms(const fs::path& dir)
{
    HomeState a,b;
    const auto slot=dir/"Design.swa",copy=dir/"DesignCopy.swa",bad=dir/"BrokenDesign.swa";
    a.start(Site::Tile,4,4,true,1,false,true,true);
    auto& l=a.l;
    auto& roof=a.g.cfg;
    const auto design=roof.design;
    assert(design.custom && design.installed==7 && !design.walls.empty());
    assert(std::find_if(design.apps.begin(),design.apps.end(),[](auto& d){return d.kind==diningKind;})!=design.apps.end());
    assert(l.installed==design.installed && l.items()==int(design.apps.size()));
    assert(std::equal(design.apps.begin(),design.apps.end(),l.apps));
    assert(a.store(slot) && read(slot)[4]==6);
    const auto first=read(slot);
    // The live household changes the layout, settings and appliance count.
    // Loading the original design into Life again would erase those changes.
    l.advance(roof,a.g.settledPolicy,3.);
    assert(l.total.app[6]>0. && l.removeDevice(6) && l.removedCount[7]==1);
    assert(l.removeDevice(l.items()-1));
    assert(l.previewDevice(roof,0,0,Face::OG) && l.placeDevice(roof));
    assert(l.setWatts(0,177));
    l.shiftMinutes(0,true,9);
    assert(l.trigger(Fault::Offline,Life::Connection::Api));
    l.diagnosed=true;
    assert(a.store(slot) && read(dir/"Design.swa.bak")==first && b.open(slot));
    const auto data=read(slot);
    assert(data[4]==6 && b.g.cfg.design==design && b.g.original.design==design);
    assert(b.g.cfg.zones==1 && b.g.cfg.zone[0].at.u==600.);
    assert(b.l.diagnosed && b.l.communication() && b.l.installed==6 && b.l.furnishings==l.furnishings);
    assert(std::equal(l.apps,l.apps+l.items(),b.l.apps) && b.l.removedKWh[7]==l.removedKWh[7]);
    assert(b.l.apps[0].floor==Face::OG && b.l.apps[0].watts==177 && b.l.apps[0].startMinute==26);
    assert(b.store(copy) && read(copy)==data);
    assert(b.l.restart(b.g.cfg,b.g.settledPolicy,2028,2,29,6.5));
    assert(b.l.items()==l.items() && std::equal(l.apps,l.apps+l.items(),b.l.apps));
    assert(b.g.cfg.design==design && !b.l.removedCount[7] && b.store(copy) && b.open(copy));
    assert(b.g.cfg.design==design && std::equal(l.apps,l.apps+l.items(),b.l.apps));
    assert(b.open(slot));

    // V6 appends 8 finish IDs, a flag, 3 counts, 2 dimensions, each wall and
    // start-layout item. Recompute the checksum to exercise field checks.
    constexpr std::size_t layoutHeader=53,wallBytes=37,itemBytes=52;
    const auto objects=data.size()-design.apps.size()*itemBytes;
    const auto walls=objects-design.walls.size()*wallBytes;
    const auto begin=walls-layoutHeader;
    int cases=0;
    auto reject=[&](Bytes bytes)
    {
        const auto size=unsigned(bytes.size()-16);
        std::memcpy(bytes.data()+8,&size,4);
        repairCRC(bytes);
        write(bad,bytes);
        assert(!archive::available(bad.wstring().c_str()) && !b.open(bad));
        assert(b.l.communication() && b.g.cfg.design==design && b.l.apps[0]==l.apps[0]);
        ++cases;
    };
    auto corrupt=[&](std::size_t pos,auto value)
    {
        auto bytes=data;
        assert(pos+sizeof(value)<=bytes.size());
        std::memcpy(bytes.data()+pos,&value,sizeof(value));
        reject(std::move(bytes));
    };
    for(int k=0;k<8;++k) corrupt(begin+4*k,99);
    corrupt(begin+32,std::uint8_t(2));
    corrupt(begin+32,std::uint8_t(0));
    corrupt(begin+33,roomCapacity+1);
    corrupt(begin+37,maxWalls+1);
    corrupt(begin+41,-1);
    corrupt(begin+41,roomObjects+1);
    corrupt(begin+45,599);
    corrupt(begin+45,1801);
    corrupt(begin+49,549);
    corrupt(begin+49,2401);
    corrupt(walls,int(Face::Roof));
    corrupt(walls+4,std::numeric_limits<double>::quiet_NaN());
    corrupt(walls+12,1.e6);
    corrupt(walls+20,-1.);
    corrupt(walls+28,std::uint8_t(2));
    corrupt(walls+29,1.e6);
    corrupt(objects,roomKinds);
    corrupt(objects+4,0);
    corrupt(objects+20,60);
    corrupt(objects+28,int(Face::Auto));
    corrupt(objects+32,99999.);
    corrupt(objects+48,4);
    corrupt(data.size()-itemBytes,-1);
    corrupt(4u,5u);
    auto truncated=data;
    truncated.pop_back();
    reject(std::move(truncated));
    roof.design.walls.resize(maxWalls+1);
    assert(!a.store(slot) && read(slot)==data && read(dir/"Design.swa.bak")==first);
    roof.design=design;
    // A bad live position is invalid even with an intact original plan.
    l.apps[0]=l.apps[1]; l.apps[0].kind=0;
    assert(!a.store(slot) && read(slot)==data);
    assert(a.open(dir/"Design.swa.bak") && a.l.installed==7 && a.g.cfg.design==design);
    std::printf("PASS archive: independent V6 plan and live rooms, restored calendar, backup and %d damaged designs refused\n",cases);
}

void protect(const fs::path& dir)
{
    HomeState a,b;
    a.start(Site::Tile,12,10,false);
    assert(a.g.installTigo(a.l,5));
    const auto primary=dir/"Roof.swa",backup=dir/"Roof.swa.bak",bad=dir/"broken.swa";
    assert(a.store(primary));
    const auto data=read(primary);
    a.l.advance(a.g.cfg,a.g.settledPolicy,2.);
    assert(a.store(primary) && read(backup)==data);
    assert(b.open(primary) && !b.g.freePlay && b.g.cfg.optimized(5) && b.g.upgrade.tigoCents>0);
    assert(!b.g.installTigo(b.l,5) && b.g.cfg.widthStep==3 && b.g.cfg.depthStep==2);
    const auto now=read(primary);
#ifdef _WIN32
    // A reader may allow verification while denying rename. A persistent
    // lock must leave both files untouched, a brief one may be retried.
    const auto transient=dir/"ShortReader.swa";
    const auto previous=dir/"ShortReader.swa.bak";
    assert(a.store(transient));
    assert(a.store(transient) && read(transient)==now);
    auto held=CreateFileW(transient.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,
                          nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    assert(held!=INVALID_HANDLE_VALUE);
    a.award=77;
    assert(!a.store(transient) && read(transient)==now && !fs::exists(previous));
    std::thread release([held](){ ::Sleep(9); assert(CloseHandle(held)); });
    const auto saved=a.store(transient);
    release.join();
    assert(saved && read(transient)!=now && read(previous)==now);
    a.award=b.award;
#endif
    const auto money=b.g.balanceCents;
    const auto total=b.l.total.pv;
    b.award=55;
    int cases=0;
    auto reject=[&](Bytes bytes)
    {
        write(bad,bytes);
        assert(!archive::available(bad.wstring().c_str()) && !b.open(bad));
        assert(b.g.balanceCents==money && b.g.cfg.optimized(5) && b.l.total.pv==total && b.award==55);
        ++cases;
    };
    for(auto offset:{0u,4u,8u,12u,49u,unsigned(data.size()-1)})
    {
        auto bytes=data;
        bytes[offset]^=0x40;
        reject(bytes);
    }
    auto bytes=data;
    bytes.pop_back();
    reject(bytes);
    bytes=data; bytes.push_back(1); reject(bytes);
    reject(Bytes(512*1024));
    // Invalid enum, panel count and boolean even with an otherwise valid checksum.
    for(auto offset:{20u,24u,28u,32u,48u})
    {
        bytes=data;
        bytes[offset]=255;
        repairCRC(bytes);
        reject(bytes);
    }
    // The full 32-bit city index starts at byte 40. Changing just its
    // low byte to 255 now selects a valid grid cell.
    for(int invalidCity:{-1,weather::cityCount})
    {
        bytes=data;
        std::memcpy(bytes.data()+40,&invalidCity,sizeof(invalidCity));
        repairCRC(bytes);
        reject(bytes);
    }
    auto& g=a.g;
    ++g.balanceCents;
    assert(!a.store(primary) && read(primary)==now && read(backup)==data);
    --g.balanceCents;
    a.l.hour=std::numeric_limits<double>::quiet_NaN();
    assert(!a.store(primary) && read(primary)==now);
    assert(b.open(backup) && b.l.hour==9. && b.g.cfg.optimized(5));
    assert(fs::create_directory(dir/"Roof.swa.tmp"));
    assert(!b.store(primary) && read(primary)==now && read(backup)==data);
    assert(fs::remove(dir/"Roof.swa.tmp"));
    write(primary,Bytes(7));
    assert(!b.open(primary) && b.open(backup) && b.store(primary));
    assert(read(primary)==data && read(backup)==data && b.open(primary));
    std::printf("PASS archive: %d damaged files refused, no live-state changes, backup and failed writes, Tigo billing\n",cases);
}

void layouts(const fs::path& dir)
{
    const auto slot=dir/"Layouts.swa";
    for(int i=0;i<6;++i)
    {
        HomeState a,b;
        a.start(Site(i),i==0?0:1,2,i%2==0);
        assert(a.store(slot) && b.open(slot));
        assert(b.g.cfg.site==Site(i) && b.l.currentBuild(b.g.cfg) && b.g.score()==a.g.score());
    }
    for(int count:{5,12}) for(bool direct:{false,true})
    {
        HomeState a,b;
        a.start(Site::Tile,count==5?4:16,count,true,direct?1:0,direct);
        assert(a.store(slot) && b.open(slot));
        const auto& cfg=b.g.cfg;
        assert(cfg.directStations==direct && cfg.multiPV()==direct && cfg.groupedPV()!=direct && !cfg.originalSmallLot);
        assert(cfg.stationCount()==(direct?(count==5?2:3):1));
        assert(b.g.receipt.schedule.runs==(direct?count:4) && b.g.seatedPorts==a.g.seatedPorts);
        assert(b.g.seatedPorts==(direct?(1u<<count)-1:15u));
        assert(a.g.balanceCents==b.g.balanceCents && a.g.cfg.storage()==b.g.cfg.storage());
        if(!direct)
        {
            assert(cfg.dock==-1 && cfg.strings()==4 && cfg.storage()==batteryWh[cfg.unit]);
            int perInput[4]{};
            for(int i=0;i<cfg.count;++i)
            {
                assert(cfg.inputFor(i)>=0 && cfg.inputFor(i)<4);
                ++perInput[cfg.inputFor(i)];
            }
            for(int n:perInput) assert(n>=1 && n<=3);
            // Legacy receipts used separate cuts for every module. Split
            // each kit on its own roll to exercise that older layout,
            // without altering the purchased rolls, lengths or price.
            auto& schedule=a.g.receipt.schedule;
            const auto prior=schedule;
            schedule.runs=count;
            for(int i=0;i<count;++i)
            {
                const int c=cfg.inputFor(i);
                schedule.cutCm[i]=prior.cutCm[c]/perInput[c];
                schedule.cutRoll[i]=prior.cutRoll[c];
            }
            assert(a.store(slot) && b.open(slot));
            assert(b.g.receipt.schedule.runs==count && b.g.receipt.total==a.g.receipt.total);
            assert(b.g.balanceCents==a.g.balanceCents && b.g.receipt.measured==a.g.receipt.measured);
            for(int i=0;i<count;++i)
                assert(b.g.receipt.schedule.cutCm[i]==schedule.cutCm[i]);
        }
    }
    HomeState four,five;
    four.start(Site::Tile,4,4);
    const auto oldHouse=four.g.cfg.house();
    const auto oldUnit=four.g.cfg.unitPos();
    four.buy(-1);
    assert(four.store(slot) && five.open(slot));
    const auto& cfg=five.g.cfg;
    assert(cfg.count==5 && cfg.originalSmallLot && !cfg.large() && cfg.groupedPV());
    assert(cfg.house().right==oldHouse.right && (cfg.unitPos()-oldUnit).size()<1.e-7);
    assert(five.g.upgrade.history==four.g.upgrade.history);
    const auto& order=five.g.upgrade.history.back();
    assert(order.y2==1 && !order.y3 && order.yCents==yPairCents(2));
    std::puts("PASS archive: six surfaces, 4 to 5 expansion, four input groups, legacy two and three storage heads");
}

void equipment(const fs::path& dir)
{
    const auto slot=dir/"Equipment.swa",copy=dir/"EquipmentCopy.swa";
    struct Kit { int unit,count; };
    constexpr Kit kits[]={{2,5},{2,8},{4,9},{16,12},{17,4},{18,4},{18,8},{19,4},{19,6},{20,13},{21,40}};
    for(auto kit:kits)
    {
        HomeState a,b;
        a.start(Site::Tile,kit.unit,kit.count,true,0);
        a.l.advance(a.g.cfg,a.g.settledPolicy,2.);
        assert(a.store(slot) && b.open(slot) && b.store(copy) && read(slot)==read(copy));
        const auto& g=b.g;
        const auto& cfg=g.cfg;
        assert(cfg.unit==kit.unit && cfg.count==kit.count && !cfg.directStations && !cfg.originalSmallLot);
        assert(g.balanceCents==a.g.balanceCents && cfg.storage()==batteryWh[kit.unit]);
        assert(g.receipt.hasMeter()==(kit.unit<17 || kit.unit>19));
        assert(g.receipt.schedule.runs==(cfg.grouped()?cfg.strings():kit.count));
        int pairs[4]{};
        for(int i=0;i<g.receipt.size;++i)
        {
            const auto& row=g.receipt.rows[i];
            if(row.kind!=Supply::YBranch) continue;
            assert((row.number==2 || row.number==3) && row.cents==row.amount*yPairCents(row.number));
            pairs[row.number]+=row.amount;
        }
        assert(pairs[2]==cfg.branchPairs(2) && pairs[3]==cfg.branchPairs(3));
        assert(g.seatedPorts==a.g.seatedPorts && cfg.dock==-1 && cfg.peer==-1);
        for(int i=0;i<cfg.count;++i)
        {
            assert(g.portSeated(g.leadPort(i)));
            assert(cfg.stationFor(i)==a.g.cfg.stationFor(i) && cfg.inputFor(i)==a.g.cfg.inputFor(i));
        }
        if(cfg.dualHMS())
        {
            assert(cfg.stationCount()==2 && cfg.stationUnit(0)==17 && cfg.stationUnit(1)==(kit.unit==18?17:0));
            assert(g.seatedPorts==(1u<<kit.count)-1);
            for(int i=0;i<a.g.receipt.size;++i)
                if(a.g.receipt.rows[i].kind==Supply::Device)
                {
                    a.g.receipt.rows[i].number=1;
                    assert(!a.store(slot) && read(slot)==read(copy));
                    break;
                }
        }
        if(kit.unit==17 || (cfg.dualHMS() && cfg.count==4))
        {
            const bool swap=kit.unit==17;
            b.buy(swap?2:-1);
            assert(b.store(slot) && a.open(slot));
            const auto& next=a.g.cfg;
            assert(next.unit==(swap?2:kit.unit) && next.count==(swap?4:5));
            assert(next.needsMeter()==swap && next.originalSmallLot==!swap && !next.large());
            assert(a.g.upgrade.history==b.g.upgrade.history && a.g.seatedPorts==b.g.seatedPorts);
        }
    }
    std::puts("PASS archive: Solarbank 3, Pro 4, STREAM, single and dual HMS, Huawei with and without LUNA");
}

void phoneReserve(const fs::path& dir)
{
    const auto slot=dir/"Phone.swa",copy=dir/"PhoneCopy.swa",bad=dir/"BrokenReserve.swa";
    HomeState a,b;
    a.start(Site::Tile,16,4);
    auto& l=a.l;
    auto& g=a.g;
    l.advance(g.cfg,g.settledPolicy,5.);
    l.running=false;
    solarphone::State ui;
    const auto oldPV=l.total.pv,oldCharge=l.stored;
    assert(a.store(slot) && read(slot)[4]<=6 && b.open(slot) && b.l.reservePercent==80 && !b.l.recent.count);
    for(int pct:{10,40,90,80})
    {
        assert(ui.reserve(g,l,pct));
        assert(l.trigger(Fault::Offline,Life::Connection::Api));
        l.diagnosed=true;
        assert(a.store(slot) && b.open(slot) && b.store(copy));
        auto bytes=read(slot);
        assert(bytes==read(copy) && (pct==80?bytes[4]<=6:bytes[4]==7));
        assert(b.l.reservePercent==pct && b.g.settledPolicy==Policy::Reserve);
        assert(b.l.communication() && b.l.diagnosed && b.l.connection==Life::Connection::Api);
        assert(!b.l.running && b.l.total.pv==oldPV && b.l.stored==oldCharge);
        if(pct!=80)
            for(int invalid:{9,91})
            {
                std::memcpy(bytes.data()+bytes.size()-sizeof(int),&invalid,sizeof(int));
                repairCRC(bytes);
                write(bad,bytes);
                assert(!b.open(bad) && b.l.reservePercent==pct && b.l.communication());
            }
        assert(l.repair(Fault::Offline));
        auto expected=l;
        assert(b.l.repair(Fault::Offline));
        expected.advance(g.cfg,g.settledPolicy,24.*3.);
        b.l.advance(b.g.cfg,b.g.settledPolicy,24.*3.);
        assert(expected.stored==b.l.stored && expected.total.euro()==b.l.total.euro());
    }
    std::puts("PASS archive: phone reserve 10/40/90, legacy 80, unchanged ledgers, open cases and continuation");
}

void phoneTrend(const fs::path& dir)
{
    HomeState a,b;
    const auto slot=dir/"Readings.swa",copy=dir/"ReadingsCopy.swa",bad=dir/"DamagedReadings.swa";
    a.start(Site::Tile,16,6);
    auto& l=a.l;
    auto& g=a.g;
    EVConfig car;
    car.enabled=true;
    car.mode=EVMode::Cheap;
    car.cheapRate=.13;
    assert(l.setEV(car));
    solarphone::State ui;
    assert(ui.reserve(g,l,40));
    l.advance(g.cfg,g.settledPolicy,34.*24.);
    assert(l.recent.count==29 && l.recent.next!=0);
    assert(l.trigger(Fault::Offline,Life::Connection::Wifi) && l.trigger(Fault::Trip));
    l.advance(g.cfg,g.settledPolicy,16.);
    assert(l.reading(1).unmet>0. && l.pendingConnection() && l.outage());
    assert(a.store(slot) && read(slot)[4]==8 && b.open(slot) && b.store(copy) && read(slot)==read(copy));
    assert(b.l.reservePercent==40 && b.l.pendingConnection() && b.l.outage());
    auto compare=[&]()
    {
        assert(b.l.recent.count==29 && b.l.recent.size()==l.recent.size() && l.recent.size()==l.days);
        for(int i=0;i<=l.recent.size();++i)
        {
            const auto x=l.reading(i),y=b.l.reading(i);
            assert(x.pv==y.pv && x.load==y.load && x.used==y.used && x.gridIn==y.gridIn &&
                   x.gridOut==y.gridOut && x.charge==y.charge && x.discharge==y.discharge &&
                   x.unmet==y.unmet && x.savings==y.savings);
        }
    };
    compare();
    const auto legacy=dir/"ShortV8.swa";
    write(legacy,read(slot));
    assert(b.open(legacy) && b.l.recent.size()==29 && !b.l.reading(30).load);
    assert(b.open(slot));
    compare();
    assert(l.callRepair() && b.l.callRepair());
    l.advance(g.cfg,g.settledPolicy,49.);
    b.l.advance(b.g.cfg,b.g.settledPolicy,49.);
    compare();
    assert(l.communication() && b.l.communication());
    const auto original=read(slot);
    const auto offset=original.size()-29*9*sizeof(double);
    auto reject=[&](std::size_t pos,auto value)
    {
        auto bytes=original;
        std::memcpy(bytes.data()+pos,&value,sizeof(value));
        repairCRC(bytes);
        write(bad,bytes);
        assert(!b.open(bad) && b.l.communication());
        compare();
    };
    reject(offset-sizeof(int),30);
    reject(offset-sizeof(int),0);
    reject(offset,-1.);
    reject(offset,43.);
    reject(offset+sizeof(double),std::numeric_limits<double>::quiet_NaN());
    reject(offset+8*sizeof(double),-l.reading(1).load*Life::tariff-1.);
    assert(l.restart(g.cfg,g.settledPolicy,2028,2,29,8.) && !l.recent.count);
    assert(a.store(slot) && read(slot)[4]==7 && b.open(slot) && !b.l.recent.count);
    std::puts("PASS archive: V8 daily history, EV, outage, suspended Wi-Fi, rollover, corruption and date reset");
}

void relocatedInverter(const fs::path& dir)
{
    HomeState a,b;
    const auto slot=dir/"Exchange.swa",copy=dir/"ExchangeCopy.swa";
    a.start(Site::Garden,0,2,true,0);
    auto& g=a.g;
    auto& l=a.l;
    const auto old=g.cfg.unitAnchor();
    const int initial=g.balanceCents;
    assert(g.beginReplacement(0,&l) && !archive::canSave(g,l));
    assert(g.replacementFloor(Face::OG,&l) && g.confirmReplacement(&l));
    const auto offer=g.upgradeOffer(0);
    assert(offer.unit==2 && offer.relocated && offer.targetFace==Face::OG);
    assert(g.cfg.unitAnchor().face==old.face && g.balanceCents==initial);
    a.buy(2);
    assert(g.upgrade.history.back()==offer && g.cfg.unitAnchor().face==Face::OG);
    assert(g.balanceCents==initial-offer.dueCents && !g.receipt.hasMeter());
    assert(a.store(slot) && read(slot)[4]==10 && b.open(slot));
    assert(b.g.upgrade.offer==offer && b.g.upgrade.history==g.upgrade.history && b.l.currentBuild(b.g.cfg));
    assert(b.g.cfg.unitAnchor().face==Face::OG && b.g.cfg.unitAnchor().u==offer.targetU &&
           b.g.cfg.unitAnchor().v==offer.targetV && b.store(copy) && read(slot)==read(copy));
    auto& order=g.upgrade.history.front();
    order.targetU+=1.;
    assert(!a.store(slot) && read(slot)==read(copy));
    order=offer;
    ++order.acCents;
    assert(!a.store(slot) && read(slot)==read(copy));
    b.buy(2,1);
    assert(b.store(copy) && a.open(copy) && a.g.upgrade.history.front()==offer);
    std::puts("PASS archive: V10 exchange, secondary battery, no repeat debit, tampered position and AC charge refused");
}

void combinedStacks(const fs::path& dir)
{
    HomeState a,b;
    const auto slot=dir/"Towers.swa",copy=dir/"TowersCopy.swa",named=dir/"TowersNamed.swa";
    economics::Cache forecast;
    a.start(Site::Garden,1,4,true,0);
    auto& g=a.g;
    auto& l=a.l;
    l.autoEvents=false;
    EVConfig car;
    car.enabled=true;
    assert(l.setEV(car));
    auto equip=[&](int unit,int family,int count,int station,bool main)
    {
        if(g.upgrade.phase==UpgradePhase::Done) assert(g.nextUpgrade(l));
        int i=-1;
        const int pack=main?-1:family,dock=main && station?0:-1;
        for(int j=0;j<g.upgradeCount();++j)
        {
            const auto o=g.upgradeOffer(j);
            if(o.unit==unit && o.pack==pack && !o.addPanel() && o.station==station && o.dock==dock) i=j;
        }
        assert(i>=0 && g.setUpgradePacks(i,family,count));
        const auto order=g.upgradeOffer(i);
        const auto before=g.balanceCents;
        const auto soc=l.stored;
        const auto saved=l.total.euro();
        const auto initial=forecast.live(g,g.settledPolicy,l);
        const auto delta=forecast.upgrade(g,g.settledPolicy,l,order);
        assert(initial.valid && delta.valid && delta.before==initial.annual &&
               std::abs(delta.cost-.01*order.dueCents)<1.e-7);
        a.buy(unit,pack,dock);
        assert(g.balanceCents==before-order.dueCents && g.upgrade.history.back()==order);
        assert(l.stored==soc && l.total.euro()==saved);
        assert(a.store(slot) && read(slot)[4]==12 && b.open(slot) && b.store(copy));
        assert(read(slot)==read(copy) && g.upgrade.history==b.g.upgrade.history);
        assert(b.g.cfg.storage()==g.cfg.storage() && b.g.balanceCents==g.balanceCents);
        assert(b.g.cfg.stationPacks(station)==g.cfg.stationPacks(station));
        const auto readback=economics::Cache{}.live(b.g,b.g.settledPolicy,b.l);
        assert(readback.valid && std::abs(readback.invested-initial.invested-delta.cost)<1.e-7);
        assert(std::abs(readback.annual-delta.after)<1.e-7 &&
               std::abs(readback.annual-initial.annual-delta.annual)<1.e-7);
        assert(readback.saved==initial.saved && std::abs(readback.balance-.01*g.balanceCents)<1.e-7);
        std::printf("Tower %d +%d packs: %.3f kWh, %.2f EUR invested, forecast %.6f->%.6f, restored %.6f EUR/year\n",
                    station+1,count,.001*g.cfg.storage(),readback.invested,delta.before,delta.after,readback.annual);
        for(auto* h:{&a,&b}) h->l.advance(h->g.cfg,h->g.settledPolicy,25.25);
        assert(l.stored==b.l.stored && l.ev.stored==b.l.ev.stored && l.total.charge==b.l.total.charge);
        assert(l.total.pv==b.l.total.pv && l.total.gridIn==b.l.total.gridIn && l.total.euro()==b.l.total.euro());
        // Continue upgrading from the saved copy, not an uninterrupted simulation.
        assert(b.store(copy) && a.open(copy));
    };
    equip(2,1,2,0,true);
    equip(2,1,3,0,false);
    equip(4,2,2,1,true);
    equip(4,2,3,1,false);
    equip(2,1,5,2,true);
    assert(g.cfg.packs==5 && g.cfg.peerPacks==5 && g.cfg.thirdPacks==5);
    assert(g.upgrade.history.size()==5 && g.upgrade.history[2].newDock() && !g.upgrade.history[4].newDock());
    // Raising the first tower eventually exhausts its 3 m lead. The same
    // complete 15 m accessory must survive reload without a second debit.
    int paidLeads=0;
    for(const auto& item:g.upgrade.history) if(item.bought15())
    {
        assert(item.station==0 && item.cableCents==3790);
        ++paidLeads;
    }
    assert(paidLeads==1 && retrofit::owns15(g));
    const int net=2*devicePrices[2]+7390+devicePrices[4]+interconnects[0].cents+3790+
                  10*storagePacks[1].cents+5*storagePacks[2].cents-retrofit::deviceCents(g.receipt)/2;
    assert(net==g.upgrade.spentCents && g.balanceCents==g.receipt.remaining()-net);
    assert(archive::save(named.wstring().c_str(),g,l,a.award,L"Drei Speicher"));
    archive::Details info;
    assert(read(named)[4]==11 && archive::inspect(named.wstring().c_str(),info) && info.title==L"Drei Speicher");
    assert(b.open(named) && b.store(slot) && read(slot)==read(copy));
    ++g.upgrade.history.front().extraPacks;
    assert(!a.store(slot) && read(slot)==read(copy));
    --g.upgrade.history.front().extraPacks;
    ++g.upgrade.history[1].quantity;
    assert(!a.store(slot) && read(slot)==read(copy));
    std::puts("PASS archive: V12 batched packs, repeated reloads, single dock, V11 title, EV and earnings continuity");
}

void namedSlots(const fs::path& dir)
{
    HomeState a,b;
    a.start(Site::Tile,4,8,true,1,false,true,true,true);
    auto file=[&](int i){ return dir/("Anlage-"+std::to_string(i)+".swa"); };
    const auto legacy=dir/"Before.swa";
    assert(a.store(legacy));
    const auto old=read(legacy);
    archive::Details info;
    archive::Bytes source;
    assert(archive::inspect(legacy.wstring().c_str(),info,&source) && info.title.empty() && source==old);
    auto preview=archive::prepare(std::move(source));
    bool reused=false;
    auto restore=[&](const fs::path& path)
    {
        return archive::load(path.wstring().c_str(),b.g,b.l,b.award,nullptr,preview,&reused);
    };
    assert(preview && restore(legacy) && reused && b.l.total.pv==a.l.total.pv);
    assert(archive::renameSlot(legacy.wstring().c_str(),info.revision,L"München • 屋面"));
    assert(!restore(legacy) && !reused && b.open(legacy) && b.store(file(1)) && read(file(1))==old);
    for(int i=1;i<=archive::slotCount;++i)
    {
        a.l.advance(a.g.cfg,a.g.settledPolicy,24.5);
        const auto title=L"Haus am See "+std::to_wstring(i);
        const auto slot=file(i);
        assert(archive::save(slot.wstring().c_str(),a.g,a.l,a.award,title));
        assert(read(slot)[4]==11 && archive::inspect(slot.wstring().c_str(),info));
        assert(info.title==title && info.pv==a.l.total.pv && info.panels==8 && info.day==a.l.days+1);
        assert(b.open(slot) && b.g.cfg.design.custom && b.g.cfg.design.acX==45. && b.g.cfg.zones==1);
        assert(b.g.cfg.unit==4 && b.g.cfg.design.apps[0].watts==42 && b.l.total.pv==a.l.total.pv);
    }
    const auto slot=file(10),backup=dir/"Anlage-10.swa.bak",bad=dir/"BadName.swa";
    assert(!restore(slot) && !reused && b.open(slot) && b.l.days==10);
    assert(!restore(bad) && !reused && b.l.days==10);
    const auto before=read(slot);
    assert(archive::save(slot.wstring().c_str(),a.g,a.l,a.award,L"Grünes Haus"));
    assert(read(backup)==before && !archive::renameSlot(slot.wstring().c_str(),info.revision,L"Old view"));
    assert(archive::inspect(slot.wstring().c_str(),info) && info.title==L"Grünes Haus");
    const std::wstring limit(archive::maxTitle,L'x');
    assert(archive::renameSlot(slot.wstring().c_str(),info.revision,limit));
    assert(archive::inspect(slot.wstring().c_str(),info) && info.title==limit && read(backup)==before);
    const auto named=read(slot);
    assert(!archive::save(slot.wstring().c_str(),a.g,a.l,0,limit+L"x"));
    assert(!archive::renameSlot(slot.wstring().c_str(),info.revision,L"\n"));
    assert(!archive::renameSlot(slot.wstring().c_str(),info.revision,L""));
    assert(!archive::renameSlot(slot.wstring().c_str(),info.revision,L"\u202eTest"));
    assert(read(slot)==named && read(backup)==before);
    assert(archive::inspect(backup.wstring().c_str(),info) && info.title==L"Haus am See 10");
    for(int offset:{16,20,24})
    {
        auto broken=named;
        std::fill_n(broken.begin()+offset,4,std::uint8_t(255));
        repairCRC(broken);
        write(bad,broken);
        source=old;
        assert(!archive::inspect(bad.wstring().c_str(),info,&source) && source.empty() && !archive::prepare(broken));
        assert(!restore(bad) && !reused && b.l.total.pv==a.l.total.pv);
    }
    for(int i=1;i<=archive::slotCount;++i)
        assert(b.open(file(i)) && b.l.days==i && b.g.cfg.design.custom);
    // Another instance can change the same slot between selection and
    // confirmation, even when the file timestamp is preserved.
    const auto concurrent=dir/"Concurrent.swa",copy=dir/"Concurrent.swa.bak";
    const auto path=concurrent.wstring();
    const auto first=read(file(1)),second=read(file(2));
    write(concurrent,first);
    auto chosen=archive::inspectSlot(path.c_str());
    assert(chosen && !chosen->backup && archive::inspectSlot(path.c_str(),chosen)==chosen);
    auto ready=archive::prepare(chosen->source);
    assert(ready);
    auto confirm=[&](bool warm)
    {
        return archive::load(path.c_str(),b.g,b.l,b.award,nullptr,warm?ready:archive::Preview{},&reused,chosen);
    };
    auto changed=[&]()
    {
        assert(!archive::currentSlot(path.c_str(),chosen));
        assert(!confirm(false) && !reused && !confirm(true) && !reused && b.l.days==10);
    };
    const auto stamp=fs::last_write_time(concurrent);
    write(concurrent,second);
    fs::last_write_time(concurrent,stamp);
    changed();
    chosen=archive::inspectSlot(path.c_str(),chosen);
    assert(chosen && !chosen->backup && chosen->source==second);
    assert(!confirm(true) && !reused && b.l.days==10); // late result for slot 1
    assert(archive::renameSlot(path.c_str(),chosen->info.revision,L"Neu"));
    changed();
    write(copy,second);
    auto damaged=first;
    damaged.back()^=1;
    write(concurrent,damaged);
    changed();
    chosen=archive::inspectSlot(path.c_str(),chosen);
    assert(chosen && chosen->backup && archive::inspectSlot(path.c_str(),chosen)==chosen);
    ready=archive::prepare(chosen->source);
    assert(ready && archive::currentSlot(path.c_str(),chosen));
    write(concurrent,second); // identical payload now on the primary
    changed();
    write(concurrent,damaged);
    write(copy,first);
    changed();
    write(copy,second);
    assert(fs::remove(concurrent));
    changed();
    chosen=archive::inspectSlot(path.c_str(),chosen);
    assert(chosen && chosen->backup && confirm(true) && reused && b.l.days==2);
    assert(confirm(false) && !reused && b.l.days==2);
    std::puts("PASS archive: stale primary, rename, late preview and changed backup leave the live household intact");
    std::puts("PASS archive: 10 named V11 slots, custom house and AC, equipment, PV, legacy bytes, rename, recovery and invalid names");
}

void protectedWrites(const fs::path& dir)
{
    HomeState a;
    a.start(Site::Garden,0,2);
    const auto main=dir/"Guard.swa",backup=dir/"Guard.swa.bak",lock=dir/"Guard.swa.lock";
    const auto path=main.wstring();
    auto select=[&](){ return archive::confirmOverwrite(path.c_str(),archive::inspectSlot(path.c_str())); };
    auto save=[&](const archive::Selection& target)
    {
        return archive::save(path.c_str(),a.g,a.l,a.award,L"New",target);
    };
    assert(save({}));
    const auto first=read(main);
    auto selected=select();
    a.l.advance(a.g.cfg,a.g.settledPolicy,2.);
    assert(save(selected));
    const auto second=read(main);
    assert(first!=second && read(backup)==first);
    // Another writer won after the UI checked an empty or occupied row.
    // Even saving identical bytes must reject a stale confirmation.
    assert(!save({}) && !save(selected));
    const auto current=select();
    assert(current && !current->backup);
    assert(!archive::renameSlot(path.c_str(),current->info.revision,L"Old view",selected));
    assert(read(main)==second && read(backup)==first);
    a.l.advance(a.g.cfg,a.g.settledPolicy,1.);
    write(backup,second);
    assert(!save(current) && read(main)==second && read(backup)==second);
    write(backup,first);
    write(lock,first);
    assert(!save(current) && !archive::renameSlot(path.c_str(),current->info.revision,L"Busy",current));
    assert(read(lock)==first && fs::remove(lock));
    const auto pending=dir/"Guard.swa.bak.tmp";
    assert(fs::create_directory(pending));
    assert(!save(current) && fs::remove(pending));
    // A previous process may have stopped after replacing the primary.
    // Its displaced original is not disposable scratch space.
    write(pending,first);
    assert(!save(current) && read(pending)==first && fs::remove(pending));
#ifdef _WIN32
    {
        // A reader allows validation but prevents the final replacement.
        std::ifstream held(main,std::ios::binary);
        assert(held && !save(current));
    }
    const auto access=fs::status(main).permissions();
    fs::permissions(main,fs::perms::owner_write|fs::perms::group_write|fs::perms::others_write,fs::perm_options::remove);
    assert(!save(current) && read(main)==second && read(backup)==first);
    fs::permissions(main,access);
    {
        // The new primary can be installed but the backup cannot be
        // replaced. The displaced file must return without another write.
        std::ifstream held(backup,std::ios::binary);
        assert(held && !save(current));
    }
#endif
    assert(read(main)==second && read(backup)==first);
    assert(!fs::exists(lock) && !fs::exists(dir/"Guard.swa.tmp") && !fs::exists(dir/"Guard.swa.bak.tmp"));
    assert(fs::remove(main));
    assert(!save({}) && !save(current) && !fs::exists(main) && read(backup)==first);
    selected=select();
    assert(selected && selected->backup);
#ifdef _WIN32
    std::FILE* held=nullptr;
    assert(_wfopen_s(&held,path.c_str(),L"wb+")==0 && held);
    assert(std::fwrite(second.data(),1,second.size(),held)==second.size() && std::fflush(held)==0);
    assert(!select() && !archive::currentSlot(path.c_str(),selected) && !save(selected) && !a.store(main));
    assert(std::fclose(held)==0 && read(main)==second && read(backup)==first && fs::remove(main));
#endif
    write(backup,second);
    assert(!save(selected) && !fs::exists(main) && read(backup)==second);
    write(backup,first);
    write(main,first); // Same bytes, no longer a recovery.
    assert(!save(selected) && read(main)==first && read(backup)==first);
    write(main,Bytes(7));
    selected=select();
    write(main,Bytes(7,1));
    assert(!save(selected) && read(main)==Bytes(7,1) && read(backup)==first);
    assert(save(select()) && read(backup)==first);
    assert(fs::remove(backup));
    auto future=first,damaged=first;
    future[4]=255;
    damaged.back()^=1;
    for(const auto& bad:{future,damaged,Bytes(16),Bytes(256*1024)})
    {
        write(main,bad);
        // A second confirmation must not authorize destroying the only copy.
        assert(!select() && !save({}) && !a.store(main) && !a.store(main));
        assert(read(main)==bad && !fs::exists(backup));
    }
    write(backup,second);
    auto newerInner=first;
    newerInner[16]=255;
    repairCRC(newerInner);
    for(const auto& unknown:{future,newerInner,Bytes(256*1024+1)})
    {
        write(main,unknown);
        assert(!select() && !save({}) && !a.store(main));
        assert(read(main)==unknown && read(backup)==second);
    }
    write(main,damaged);
    selected=select();
    assert(selected && selected->backup && save(selected) && read(backup)==second);
    std::puts("PASS archive: stale writes, busy slot, rollback, recovery and sole unknown or corrupt files protected");
}

void progressWrites(const fs::path& dir)
{
    const auto main=dir/"Career.sav",backup=dir/"Career.sav.bak",lock=dir/"Career.sav.lock",temp=dir/"Career.sav.tmp";
    const auto path=main.wstring();
    const Bytes old={1,0,2},next={1,0,3},large(256*1024+1,7);
    auto replace=[&](const Bytes& expected,const Bytes& data)
    {
        return archive::replaceProgress(path.c_str(),expected,data);
    };
    assert(!replace({},{}) && !replace(old,next) && !fs::exists(main));
    assert(replace({},old) && read(main)==old && !fs::exists(backup));
    write(backup,next);
    assert(!replace({},next) && !replace(next,next) && !replace(old,{}));
    write(lock,old);
    assert(!replace(old,next) && fs::remove(lock));
    assert(fs::create_directory(temp) && !replace(old,next) && fs::remove(temp));
    assert(read(main)==old && replace(old,next) && replace(next,next) && !replace(old,old));
    assert(replace(next,large) && read(main)==large && replace(large,old));
    assert(read(main)==old && read(backup)==next && !fs::exists(lock) && !fs::exists(temp));
    std::ofstream(main,std::ios::binary|std::ios::trunc).close();
    assert(!replace({},next) && fs::file_size(main)==0);
    std::puts("PASS career: create only, exact replacement, stale and failed writes, no backup rotation");
}

void branches(const fs::path& dir)
{
    HomeState a,b;
    const auto slot=dir/"Branches.swa",copy=dir/"BranchCopy.swa";
    a.start(Site::Tile,16,8,true,0);
    const auto before=a.g.balanceCents;
    a.buy(-1);
    assert(a.store(slot) && b.open(slot) && b.store(copy) && read(slot)==read(copy));
    auto& order=a.g.upgrade.history.back();
    assert(order.y2==0 && order.y3==1 && order.yCents==yPairCents(3));
    assert(b.g.cfg.branchPairs(2)==3 && b.g.cfg.branchPairs(3)==1);
    assert(b.g.balanceCents==before-order.dueCents && b.g.upgrade.history==a.g.upgrade.history);
    assert(a.g.receipt.freightCents()==9900 && order.freightCents==9900);
    // Both purchases in a pre-freight save were free to ship. Loading
    // those receipts must not apply today's price to either purchase.
    auto& old=b.g.upgrade.history.back();
    old.priceCents-=old.freightCents;
    old.dueCents-=old.freightCents;
    old.freightCents=0;
    b.g.upgrade.offer=old;
    b.g.upgrade.spentCents-=9900;
    b.g.receipt.total-=9900;
    b.g.balanceCents+=2*9900;
    b.l.setInvestment(b.g.receipt.total,b.g.upgrade.spentCents);
    const auto legacy=dir/"BeforeFreight.swa";
    assert(b.store(legacy) && b.open(legacy));
    assert(!b.g.receipt.freightCents() && !b.g.upgrade.history.back().freightCents);
    assert(b.g.balanceCents==a.g.balanceCents+2*9900 && b.g.upgrade.spentCents==order.dueCents-9900);
    ++order.y2;
    assert(!a.store(slot) && read(slot)==read(copy));
    --order.y2;
    order.yCents=order.cableCents+1;
    assert(!a.store(slot) && read(slot)==read(copy));
    std::puts("PASS archive: branch pairs, 8 to 9 panels, invalid count and duplicate charge refused");
}
void integratedStorage(const fs::path& dir)
{
    const auto slot=dir/"Storage.swa",copy=dir/"Storage-copy.swa";
    for(int unit:{3,22,23,24}) for(int panels=1;panels<=9;++panels)
    {
        const bool available=unit==22 || unit==24?panels>=4 && panels<=8:panels<=4;
        Build setup{Site::Garden,0,unit,panels};
        setup.resetPose();
        assert(setup.systemOK()==available);
        if(!available) { assert(!quote(setup,baseBudget).size); continue; }
        HomeState a,b;
        a.start(Site::Garden,unit,panels,true,0);
        auto& g=a.g;
        const int cents=unit==22?129900:unit==24?134900:unit==23?64900:47900;
        const int pack=setup.sunEnergyXT()?6:unit==23?7:3;
        assert(g.receipt.unit==unit && retrofit::deviceCents(g.receipt)==cents);
        assert(g.cfg.strings()==4 && g.cfg.branchPairs(2)==std::max(0,panels-4));
        assert(a.store(slot) && b.open(slot) && b.store(copy) && read(slot)==read(copy));
        assert(b.g.cfg.unit==unit && b.g.receipt.total==g.receipt.total);
        if(setup.sunEnergyXT())
        {
            const auto rated=g.cfg.spec();
            assert(rated.inputLimitW==625 && rated.dcInputW==2500.);
            assert(rated.tracked() && rated.inputs.unsafe()==(panels>4));
            assert(b.g.cfg.spec().inputs==rated.inputs);
            double power[12]{};
            std::fill_n(power,panels,500.);
            rated.capInputs(power);
            const double perInput=625.*rated.conversion;
            for(int i=0;i<panels;++i)
            {
                const int ways=g.cfg.branchCount(g.cfg.inputFor(i));
                const double expected=ways==2?perInput/2.:500.;
                assert(std::abs(power[i]-expected)<1.e-8);
            }
            if(panels>=5)
            {
                // Saturate one input only, leaving the total below 2500 W.
                const int lead=g.cfg.branchLead(0);
                assert(lead>=0 && g.cfg.branchCount(0)==2);
                std::fill_n(power,panels,100.);
                power[lead]=800.;
                rated.capInputs(power);
                for(int i=0;i<panels;++i)
                {
                    const double expected=g.cfg.inputFor(i)?100.:perInput*(i==lead?8.:1.)/9.;
                    assert(std::abs(power[i]-expected)<1.e-8);
                }
            }
            // Pre-MPPT control retains the old aggregate-clipping assertions.
            auto spec=rated;
            spec.inputs={};
            assert(!spec.tracked());
            std::fill_n(power,panels,500.);
            spec.capInputs(power);
            double total=0.;
            for(int i=0;i<panels;++i) total+=power[i];
            assert(std::abs(total-std::min(2500.,500.*panels))<1e-8);
            // Shading may leave one branch above its nominal share while
            // the simulated array is below the aggregate limit.
            if(panels>=5)
            {
                std::fill_n(power,panels,100.);
                power[0]=800.;
                spec.capInputs(power);
                assert(power[0]==800. && power[1]==100.);
            }
        }
        if(panels==4)
        {
            const int amount=setup.sunEnergyXT()?99900:unit==23?46900:storagePacks[3].cents;
            a.buy(unit,pack);
            assert(g.upgrade.spentCents==amount && g.cfg.packs==1 && g.cfg.pack==pack);
            assert(a.store(slot) && b.open(slot) && b.store(copy) && read(slot)==read(copy));
            assert(b.g.cfg.storage()==batteryWh[unit]+storagePacks[pack].wh && b.g.upgrade.history==g.upgrade.history);
        }
    }
    std::puts("PASS archive: 18 integrated systems, cabinet prices, expansions, MPPT caps and unsupported sizes.");
}

void solarbankMax(const fs::path& dir)
{
    static_assert(solarbankMaxUnit==30 && bp7000Pack==8 && devicePrices[solarbankMaxUnit]==191900);
    using meterchoice::Id;
    for(int panel=0;panel<panelCount;++panel) for(int n=1;n<=40;++n)
    {
        Build probe{Site::Tile,panel,solarbankMaxUnit,n};
        const bool available=panel!=3 && n>=8 && n<=20;
        assert(probe.systemOK()==available);
        if(!available) continue;
        probe.fitMeter();
        assert(probe.solixMeter() && probe.meterId==Id::Solix2 && probe.validMeter());
        const auto bill=quote(probe,baseBudget);
        assert(bill.valid() && bill.groups[2]==191900+7390 && bill.schedule.runs==(n==8?2:3));
        assert(probe.inputs()==20 && !probe.branchPairs(2) && !probe.branchPairs(3) && probe.stringInverter());
        int panels[3]{},tails[3]{};
        for(int i=0;i<n;++i)
        {
            const int track=probe.inputFor(i);
            assert(track>=0 && track<probe.strings() && track==routing::channel(probe,probe.lines[i].port));
            ++panels[track];
            if(!routing::tail(probe,probe.lines[i].port)) continue;
            const auto port=routing::solixPort(probe,i);
            assert(port.pin==track && (port.seat(probe)-probe.wireFinish(i)).size()<.001);
            ++tails[track];
        }
        for(int k=0;k<probe.strings();++k) assert(tails[k]==1 && panels[k]>=3 && panels[k]<=10 && panels[k]*probe.watts()<=5000);
    }
    for(auto id:{Id::Solix,Id::Solix2,Id::Shelly,Id::ShellyPro}) assert(meterchoice::allowed(solarbankMaxUnit,-1,id));
    assert(!meterchoice::allowed(solarbankMaxUnit,-1,Id::TrackerIR));
    Build probe{Site::Tile,0,solarbankMaxUnit,8};
    assert(!tigoMaskFor(probe,0) && connectionFor(probe.unit,4)==-1 && !acceptsACStore(probe.unit));
    const auto ordered=probe.spec();
    probe.switchPort(0,4);
    const auto crossed=probe.spec();
    assert(!(ordered==crossed));
    double samples[]={100.,500.,500.,500.,500.,500.,500.,500.};
    crossed.applyStrings(samples);
    assert(samples[1]==500. && samples[4]==500. && samples[5]<500.);
    {
        const auto full=dir/"Max20.swa";
        HomeState twenty;
        twenty.start(Site::Tile,solarbankMaxUnit,20,true,0);
        assert(twenty.g.panelLimit()==0 && twenty.store(full));
        assert(twenty.open(full) && twenty.g.cfg.solarbankMax() && twenty.g.cfg.count==20 &&
               twenty.g.receipt.schedule.runs==3 && twenty.g.cfg.storage()==7000.);
    }
    const auto slot=dir/"Max.swa",copy=dir/"MaxCopy.swa";
    HomeState a,b;
    a.start(Site::Tile,solarbankMaxUnit,8,true,0);
    auto& g=a.g;
    assert(g.acProfessional() && g.cfg.storage()==7000 && g.cfg.spec().dcChargeW==3500. && g.cfg.spec().batteryLimitW==3500.);
    assert(g.receipt.schedule.runs==2 && g.receipt.hasMeter() && g.cfg.pvLimitW()==10000. && g.cfg.acLimitW()==4600.);
    // Raising a MAX head moves the grid lead and the three points above
    // each floor clip. Price each string once, even after changing quantity.
    {
        auto sale=std::make_unique<HomeState>(a);
        auto& current=sale->g;
        int offer=-1;
        for(int i=0;i<current.upgradeCount();++i)
            if(current.upgradeOffer(i).maxExpansion()) offer=i;
        assert(offer>=0);
        const auto initial=current.receipt;
        const int before=current.balanceCents;
        for(int qty:{5,1,3,5})
        {
            assert(current.setUpgradePacks(offer,bp7000Pack,qty));
            const auto o=current.upgradeOffer(offer);
            auto raised=current.cfg;
            assert(retrofit::prepare(raised,o) && raised.packs==qty);
            const auto required=quote(raised,baseBudget);
            const auto ac=raised.acLead(raised.outletAnchor(),retrofit::owns15(current));
            assert(ac.allowed() && o.valid() && o.acHalfMetres==(ac.cents?30:0) && o.acCents==ac.cents);
            assert(o.packCents()==qty*storagePacks[bp7000Pack].cents && o.newRuns==2);
            assert(std::abs(required.measured-initial.measured-2*qty*maxbank::pitch)<1.e-6);
            assert(std::abs(required.measured-raised.wireLength())<1.e-6);
            assert(std::abs(o.cableCm-required.measured)<1.e-6);
            assert(o.cableCents==cablePlan(required.schedule.cutCm,2).cents+4*mc4Pair+o.acCents);
            assert(!o.freightCents && o.dueCents==o.packCents()+o.cableCents && current.balanceCents==before);
            const auto port=maxbank::ac(false,qty);
            assert((raised.acOrigin()-raised.unitAt(port.x,port.y,maxbank::base+port.z)).size()<1.e-6);
            for(int i=0;i<raised.count;++i)
            {
                const auto r=raised.route(i);
                assert((r.points[r.size-1]-raised.wireFinish(i)).size()<1.e-6);
                if(!routing::tail(raised,raised.lines[i].port)) continue;
                const auto pv=maxbank::pv(raised.inputFor(i),qty);
                assert((raised.wireFinish(i)-raised.unitAt(pv.x,pv.y,maxbank::base+pv.z)).size()<1.e-6);
            }
        }
        const auto chosen=current.upgradeOffer(offer);
        sale->buy(solarbankMaxUnit,bp7000Pack);
        assert(current.cfg.packs==5 && current.balanceCents==before-chosen.dueCents);
        assert(current.receipt.total==initial.total && current.receipt.measured==initial.measured);
        const auto paid=dir/"MaxLeads.swa";
        assert(sale->store(paid) && sale->open(paid));
        assert(current.upgrade.history.back()==chosen && current.balanceCents==before-chosen.dueCents);
        // Existing surplus on both conductors and the AC lead is reusable.
        auto spare=std::make_unique<Game>(g);
        for(int i=0;i<spare->receipt.schedule.runs;++i)
            spare->receipt.schedule.cutCm[i]+=5.*maxbank::pitch;
        assert(retrofit::owns15(*spare)); // A finished cable has amount one regardless of route length.
        const auto item=retrofit::describe(*spare,solarbankMaxUnit,bp7000Pack);
        const auto reused=retrofit::bundle(spare->cfg,item,bp7000Pack,5,spare.get());
        assert(reused.valid() && !reused.cableCents && !reused.newRuns && !reused.acCents);
    }
    a.buy(-1);
    assert(g.cfg.count==9 && g.cfg.strings()==3 && g.receipt.schedule.runs==2);
    for(int n=1;n<=5;++n)
    {
        a.buy(solarbankMaxUnit,bp7000Pack);
        const auto spec=g.cfg.spec();
        assert(g.cfg.storage()==7000*(n+1) && spec.dcChargeW==(n==1?7000.:10000.) && spec.batteryLimitW==4600.);
        assert(economics::equipmentCents(g.cfg)==191900+7390+126634*n);
    }
    assert(a.store(slot) && b.open(slot) && b.store(copy) && read(slot)==read(copy));
    assert(b.g.cfg.unit==solarbankMaxUnit && b.g.cfg.packs==5 && b.g.cfg.storage()==42000.);
    assert(b.g.nextUpgrade(b.l) && b.g.upgrade.history.size()==6);
    for(int i=0;i<b.g.upgradeCount();++i) assert(!b.g.upgradeOffer(i).expansion());
    TestBench lab;
    lab.open(b.g.cfg,Policy::Self,b.l,false,0);
    assert(lab.batteryPack(1)==bp7000Pack && lab.batteryLimit(1)==5 && !lab.setBattery(1,bp7000Pack,6));
    assert(!lab.setBattery(1,2,1) && lab.setBattery(1,bp7000Pack,0));
    assert(lab.setup(1).solarbankMax() && lab.setup(1).storage()==7000. && lab.acMaximum(1)==4600);
    assert(lab.setup(0).storage()==42000. && b.g.cfg.packs==5);
    for(int count:{7,8,9,12,20,21})
    {
        lab.open({},Policy::Self,{},true,0,count);
        bool seen=false;
        for(int k=0;k<lab.choices();++k)
        {
            if(lab.setup(1).solarbankMax()) seen=true;
            assert(lab.cycle(1,1));
        }
        assert(seen==(count>=8 && count<=20));
    }
    // The full stack stays upright on both roof pitches. Clearance is a
    // vertical leg length, not a distance along the roof normal.
    for(Face face:{Face::Roof,Face::Rear}) for(int deg:{20,31,45})
    {
        auto roof=g.cfg;
        roof.roofAngle=deg;
        assert(roof.placeUnit(face));
        const auto foot=roof.unitPos(),top=roof.unitAt(0.,0.,roof.equipmentHeight(0));
        assert(roof.unitInclination()==0. && top.x==foot.x && top.y==foot.y);
        assert(std::abs(top.z-foot.z-176.1)<1.e-6 && roof.stationPackLimit(0,bp7000Pack)==5);
        for(double x:{-14.,14.})
        {
            auto pad=roof.unitAnchor();
            pad.u+=x;
            assert(std::abs(roof.surface(pad).z+maxbank::clearance(roof.inclination(face),x)-foot.z)<1.e-6);
        }
    }
    const auto wallFile=dir/"MaxWall.swa";
    const auto price=g.receipt.total,spent=g.upgrade.spentCents,balance=g.balanceCents;
    g.cfg.mount={Face::Facade,53.,-579.};
    assert(g.cfg.maxSupportWarning() && !g.cfg.unitOK() && g.cfg.legacyUnitOK());
    assert(g.cfg.stationPackLimit(0,bp7000Pack)==3 && !a.store(wallFile));
    for(int n=1;n<=5;++n)
    {
        auto wall=g.cfg;
        wall.packs=n;
        assert(wall.unitOK()==(n<=3) && wall.maxSupportWarning()==(n>3));
        assert(maxbank::supportRows(n)==(n<4?1:2) && maxbank::supportLayer(n,0)==n);
        if(n>=4) assert(maxbank::supportLayer(n,1)==3);
        if(n!=3) continue;
        // The last permitted wall extension raises its ties above the
        // original cable entry. The purchased downleads must still clear it.
        for(int i=0;i<wall.count;++i) if(routing::tail(wall,wall.lines[i].port))
        {
            const auto lead=wall.route(i);
            assert(lead.valid && lead.size>4);
            for(double y:{-maxbank::postY,maxbank::postY}) for(int k=1;k<lead.size;++k)
            {
                const auto p=lead.points[k-1]-wall.unitPos(),q=lead.points[k]-wall.unitPos();
                const double top=maxbank::base+maxbank::postHeight(n);
                assert(!acrack::crosses(p,q,{maxbank::postFront(false,n)-.6,y-2.5,2.4},
                    {maxbank::postBack+.6,y+2.5,top+.6}));
                assert(!acrack::crosses(p,q,{maxbank::postBack-.6,y-3.6,top-5.1},{25.1,y+3.6,top+1.1}));
            }
        }
    }
    // Only the archive reader may retain an over-limit wall position.
    // Moving the tower must preserve all five paid batteries and payments.
    g.cfg.legacyEquipment=true;
    assert(a.store(wallFile) && b.open(wallFile) && b.g.cfg.maxSupportWarning());
    const auto before=read(wallFile);
    const auto choices=archive::mountChoices(b.g,b.l);
    assert(!choices.empty());
    for(const auto& place:choices) assert(place.face!=Face::Facade);
    assert(archive::confirmMount(b.g,b.l,choices.front()));
    assert(b.g.cfg.unitOK() && b.g.cfg.packs==5 && b.g.cfg.storage()==42000.);
    assert(b.g.receipt.total==price && b.g.upgrade.spentCents==spent && b.g.balanceCents==balance);
    assert(before==read(wallFile));
    std::puts("PASS MAX: 160 eligibility checks, 39 quotes, serial routes, meter, 8/20-panel orders, PV extension, 5 BP7000, archive and comparison");
}

void mapStorage(const fs::path& dir)
{
    const auto slot=dir/"Huawei.swa",copy=dir/"HuaweiCopy.swa";
    int checked=0;
    for(int n:{12,15,16,19,25,31,40}) for(int packs=0;packs<=3;++packs)
    {
        HomeState a,b;
        a.start(Site::Tile,26+packs,n,true,0);
        const auto& cfg=a.g.cfg;
        assert(cfg.map0Modules()==packs && cfg.luna()==bool(packs) && cfg.storage()==6900*packs);
        assert(a.g.receipt.hasMeter() && a.g.receipt.groups[2]==cfg.map0Price()+12990 && a.g.receipt.schedule.runs==2);
        int inputs[2]{};
        for(int p=0;p<n;++p) ++inputs[routing::channel(cfg,p)];
        assert(inputs[0]==(n+1)/2 && inputs[1]==n/2);
        assert(a.store(slot) && b.open(slot) && b.store(copy) && read(slot)==read(copy));
        assert(b.g.cfg.map0KW()==cfg.map0KW() && b.g.cfg.unit==26+packs && b.g.cfg.storage()==6900*packs);
        for(auto& line:b.g.receipt.rows) if(line.kind==Supply::Device)
        {
            assert(line.amount==1 && line.cents==cfg.map0Price() && line.number==cfg.map0KW());
            line.number=15;
            assert(!b.store(copy) && read(slot)==read(copy));
            ++checked;
        }
    }
    assert(checked==28);
    HomeState primary,reloaded;
    primary.start(Site::Tile,27,15,true,0);
    const int original=primary.g.receipt.groups[2]-12990; // 13103, retained through the extension
    for(int n=16;n<=18;++n)
    {
        primary.buy(-1);
        assert(primary.g.cfg.count==n && primary.g.cfg.map0KW()==5 && primary.g.cfg.map0Price()==original);
        assert(primary.store(slot) && reloaded.open(slot) && reloaded.g.cfg.map0KW()==5);
        assert(reloaded.g.cfg.pvLimitW()==9000 && reloaded.g.cfg.map0Price()==original);
    }
    assert(reloaded.g.nextUpgrade(reloaded.l) && !reloaded.g.panelLimit());
    TestBench lab;
    lab.open(reloaded.g.cfg,Policy::Self,reloaded.l,false,0);
    assert(lab.setup(1).map0KW()==5 && lab.acMaximum(1)==5000);
    reloaded.g.reset();
    assert(reloaded.g.cfg.map0KW()==6);
    std::puts("PASS MAP0: commissioned 5K retained from 15 to 18 panels through upgrades, reload and trial, stops at 9 kWp");
    std::printf("PASS MAP0: %d orders through wiring, commissioning, save/load, identical re-save and invalid power rejection\n",checked);
}

void nepFlex(const fs::path& dir)
{
    static_assert(bdm600x==25 && batteryWh[bdm600x]==0 && devicePrices[bdm600x]==4900);
    int checked=0;
    for(int panel=0;panel<panelCount;++panel) for(int n=1;n<=40;++n)
    {
        Build probe{Site::Fence,panel,bdm600x,n};
        const bool available=panel==3 && n==2;
        assert((probe.flexUnit()==bdm600x)==available && probe.systemOK()==available);
        ++checked;
    }
    for(bool freePlay:{false,true})
    {
        HomeState a,b;
        a.start(Site::Fence,bdm600x,2,freePlay,3);
        const auto& g=a.g;
        const auto& cfg=g.cfg;
        assert(cfg.nep() && cfg.count*cfg.watts()==500 && cfg.microPV() && cfg.inputs()==2 && cfg.strings()==2);
        assert(!cfg.storage() && !cfg.needsMeter() && !g.receipt.hasMeter() && g.receipt.groups[2]==4900);
        assert(cfg.installedACW()==600. && cfg.spec().acLimitW==600. && cfg.pvLimitW()==900.);
        const auto left=routing::hmsTail(cfg,0),right=routing::hmsTail(cfg,1);
        assert(left.sign()<0. && right.sign()>0. && left.edge()==11.35 && left.face()<right.face());
        const auto slot=dir/"BDM600X.swa",copy=dir/"BDM600XCopy.swa";
        assert(a.store(slot) && b.open(slot) && b.g.cfg.nep() && !b.g.receipt.hasMeter());
        assert(b.store(copy) && read(slot)==read(copy));
        TestBench lab;
        lab.open(cfg,g.settledPolicy,a.l,false,0);
        assert(lab.acMaximum(1)==600 && !lab.requestAC(1,800));
        assert(lab.cycle(1,1) && !lab.setup(1).nep() && lab.restore(1) && lab.setup(1).acLimitW()==600.);
    }
    std::printf("PASS NEP BDM-600X: %d combinations, career and free play through order, wiring, bench and save/load\n",checked);
}

void meterIdentities(const fs::path& dir)
{
    using meterchoice::Id;
    const auto slot=dir/"Meter.swa",copy=dir/"MeterCopy.swa";
    for(const auto device:{Id::Solix2,Id::TrackerIR,Id::Shelly,Id::ShellyPro,Id::Legacy,Id::LegacyLan})
    {
        HomeState a,b;
        a.start(Site::Garden,4,4);
        auto& g=a.g;
        const bool legacy=device==Id::Legacy || device==Id::LegacyLan;
        g.cfg.chooseMeter(legacy?Id::Legacy:device);
        if(legacy) g.cfg.meterLan=device==Id::LegacyLan;
        g.receipt.meterLan=g.cfg.meterLan;
        for(auto& line:g.receipt.rows) if(line.kind==Supply::SmartMeter) line.number=int(device);
        assert(a.store(slot) && b.open(slot) && b.store(copy) && read(slot)==read(copy));
        assert(b.g.cfg.meterId==g.cfg.meterId && b.g.cfg.meterLan==g.cfg.meterLan &&
               b.g.receipt.meterNumber()==int(device));
        g.cfg.chooseMeter(Id::ZenD0);
        assert(!archive::canSave(g,a.l));
    }
    for(int steps:{1,3})
    {
        HomeState a,b;
        a.start(Site::Garden,0,2);
        auto& g=a.g;
        const auto device=steps==1?Id::ShellyPro:Id::TrackerIR;
        assert(g.upgradeOffer(0).unit==2);
        for(int i=0;i<steps;++i) assert(g.switchUpgradeMeter(0));
        assert(g.upgradeOffer(0).meterId==device);
        a.buy(2);
        assert(!g.receipt.hasMeter() && g.cfg.meterId==device && g.upgrade.history.back().meterId==device);
        assert(a.store(slot) && read(slot)[4]==14 && b.open(slot) && b.g.cfg.meterId==device);
        assert(!b.g.receipt.hasMeter() && b.store(copy) && read(copy)==read(slot));
        if(device==Id::TrackerIR)
            for(int i=0;i<b.g.upgradeCount();++i) assert(b.g.upgradeOffer(i).dock!=0);
    }
    std::puts("PASS archive: named and legacy smart meters, V14 replacement orders and unsupported combinations");
}

void temporaryWeather(const fs::path& dir)
{
    HomeState a,b;
    a.start(Site::Garden,0,2);
    auto& l=a.l;
    const auto slot=dir/"Weather.swa",copy=dir/"WeatherCopy.swa";
    assert(l.setWeatherTest(energy::Irradiance::Snow));
    l.advance(a.g.cfg,a.g.settledPolicy,3.);
    l.running=false;
    auto normal=l;
    assert(normal.setWeatherTest(energy::Irradiance::Typical) && normal.pv!=l.pv);
    assert(a.store(slot) && b.open(slot) && std::abs(l.weatherHours()-21.)<1.e-8 && b.l.weatherHours()==0.);
    assert(!b.l.running && b.l.pv==normal.pv && b.l.total.pv==l.total.pv &&
           b.l.total.euro()==l.total.euro() && b.l.hour==l.hour);
    assert(b.store(copy) && read(slot)==read(copy));
    std::puts("PASS archive: temporary weather keeps energy history and restores automatic readings");
}
}

int main(int argc,char** argv)
{
    // These checks follow the installation's exact trace: no ageing of storage or modules.
    solar::TestBench::agingDefault=false;
    const auto unique=std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir=fs::temp_directory_path()/("SolarArchiveTests-"+std::to_string(unique))/"saves";
#ifdef _WIN32
    if(argc==2 && std::strcmp(argv[1],"--map-loop")==0)
    {
        _set_error_mode(_OUT_TO_STDERR);
        _CrtSetReportMode(_CRT_ASSERT,_CRTDBG_MODE_FILE);
        _CrtSetReportFile(_CRT_ASSERT,_CRTDBG_FILE_STDERR);
        assert(fs::create_directories(dir));
        for(int pass=0;pass<10;++pass)
        {
            mapStorage(dir);
            const auto path=dir/"Huawei.swa",backup=dir/"Huawei.swa.bak";
            // Hold a compatible background reader across load and re-save.
            auto reader=CreateFileW(backup.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                                    nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
            assert(reader!=INVALID_HANDLE_VALUE);
            HomeState loaded;
            assert(loaded.open(path));
            const auto prior=read(path);
            loaded.start(Site::Tile,26,12,true,0);
            assert(loaded.store(path));
            assert(read(backup)==prior);
            assert(CloseHandle(reader));
        }
        fs::remove_all(dir.parent_path());
        return 0;
    }
#else
    (void)argc;
    (void)argv;
#endif
    editedShade(dir);
    household(dir);
    relocatedModule(dir);
    protect(dir);
    layouts(dir);
    equipment(dir);
    branches(dir);
    relocatedInverter(dir);
    combinedStacks(dir);
    phoneReserve(dir);
    phoneTrend(dir);
    planning(dir);
    independentRoofObjects(dir);
    relocatedOutlet(dir);
    historicLead(dir);
    paidMove(dir);
    rackAngles(dir);
    mixedOrientation(dir);
    uprightBalcony(dir);
    unavailableLead(dir);
    pendingRelocation(dir);
    retainedConnection(dir);
    consumptionHistory(dir);
    legacyRooms(dir);
    optionalDesign(dir);
    expandedInventory(dir);
    roomDimensions(dir);
    advancedRooms(dir);
    namedSlots(dir);
    protectedWrites(dir);
    progressWrites(dir);
    integratedStorage(dir);
    solarbankMax(dir);
    mapStorage(dir);
    nepFlex(dir);
    meterIdentities(dir);
    temporaryWeather(dir);
    for(const auto& item:fs::directory_iterator(dir)) assert(fs::remove(item.path()));
    assert(fs::remove(dir) && fs::remove(dir.parent_path()));
}
