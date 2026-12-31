#include "SolarArchive.h"
#include "SolarModel.h"
#include "SolarAuxiliary.h"

#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <type_traits>
#include <utility>
#ifdef _WIN32
#include <io.h>
#if __has_include("Windows/WindowsHWrapper.h")
#include "Windows/WindowsHWrapper.h"
#else
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#else
#include <sys/stat.h>
#endif

namespace solar
{
namespace archive
{
constexpr std::uint32_t magic=0x41574c53u; // SLWA
constexpr std::uint32_t baseVersion=1,branchVersion=2,planningVersion=3,historyVersion=4,parallelVersion=5,designVersion=6;
constexpr std::uint32_t reserveVersion=7,trendVersion=8,detailVersion=9,relocationVersion=10;
// Version 11 names a slot and wraps an independent inner format.
constexpr std::uint32_t titleVersion=11,extraVersion=12,acStoreVersion=13,meterVersion=14;
bool validTitle(std::wstring_view title)
{
    if(title.empty() || title.size()>maxTitle || title.front()==L' ' || title.back()==L' ') return false;
    for(unsigned c:title)
        if(c<32 || (c>=127 && c<=159) || (c>=0x200b && c<=0x200f) || (c>=0x2028 && c<=0x202e) ||
           (c>=0x2066 && c<=0x2069) || (c>=0xd800 && c<=0xdfff) || c==0xfeff || c>0xfffd) return false;
    return true;
}
// V1-V5 have 24 furniture slots. The wardrobe closed their catalogue.
// Do not append empty history slots to unchanged V4/V5 households.
constexpr int legacyRoomKinds=86,legacyFurnitureCapacity=24;
static_assert(wardrobeKind+1==legacyRoomKinds && diningKind==legacyRoomKinds &&
              legacyFurnitureCapacity<=furnitureCapacity);
constexpr std::size_t header=16, maxBytes=256*1024;
constexpr int maxOrders=128;
static_assert(sizeof(int)==4 && sizeof(unsigned)==4 && sizeof(double)==8 &&
              sizeof(unsigned long long)==8 && std::endian::native==std::endian::little);

// Layout is explicit. Never persist object representations of the model,
// pointer addresses, allocator state, struct padding or a vector's capacity.
template<bool Reading>
struct Stream
{
    Bytes& data;
    std::size_t offset=0;
    bool ok=true;
    bool branchRecords=false;
    bool planningRecords=false;
    bool historyRecords=false;
    bool parallelRecords=false;
    bool designRecords=false;
    bool detailRecords=false;
    bool relocationRecords=false;
    bool extraRecords=false;
    bool acStoreRecords=false;
    bool meterRecords=false;
    int catalogSize() const { return designRecords?roomKinds:legacyRoomKinds; }
    template<class Value> void scalar(Value& field,double limit=1.e14)
    {
        using T=std::remove_cv_t<Value>;
        if(!ok) return;
        if constexpr(std::is_same_v<T,bool>)
        {
            std::uint8_t byte=field?1:0;
            scalar(byte);
            if constexpr(Reading) { if(byte>1) ok=false; field=byte==1; }
        }
        else if constexpr(std::is_enum_v<T>)
        {
            int number=int(field);
            scalar(number);
            if constexpr(Reading) field=static_cast<T>(number);
        }
        else
        {
            static_assert(std::is_same_v<T,int> || std::is_same_v<T,unsigned> ||
                std::is_same_v<T,std::uint8_t> || std::is_same_v<T,unsigned long long> || std::is_same_v<T,double>);
            if constexpr(Reading)
            {
                if(offset+sizeof(T)>data.size()) { ok=false; return; }
                std::memcpy(&field,data.data()+offset,sizeof(T));
            }
            else
            {
                data.resize(offset+sizeof(T));
                std::memcpy(data.data()+offset,&field,sizeof(T));
            }
            offset+=sizeof(T);
            if constexpr(std::is_same_v<T,double>)
            {
                // All model quantities fit comfortably within this guard.
                // Inspect exponent bits first even under a fast-math build.
                if(((std::bit_cast<std::uint64_t>(field)>>52)&2047u)==2047u || std::abs(field)>limit) ok=false;
            }
        }
    }
    template<class... Ts> void operator()(Ts&... values) { (scalar(values),...); }
    bool count(int n,int limit)
    {
        if(n<0 || n>limit) ok=false;
        return ok;
    }
    void anchor(auto& a) { (*this)(a.face,a.u,a.v); }
    void roomItem(auto& a)
    {
        (*this)(a.kind,a.watts,a.start,a.end,a.mode,a.startMinute,a.endMinute,a.floor,a.x,a.y,a.turn);
    }
    void design(auto& d)
    {
        // The original furnishing plan is separate from the current Life
        // inventory. Both floors share the same clear dimensions, independent
        // of the exterior shell. Validate them before rebuilding any geometry.
        if(!ok || d.walls.size()>std::size_t(maxWalls) || d.apps.size()>std::size_t(roomObjects))
        { ok=false; return; }
        int walls=int(d.walls.size()),items=int(d.apps.size());
        (*this)(d.facade,d.material,d.roof,d.frame,d.floorStyle[0],d.floorStyle[1],
            d.wallStyle[0],d.wallStyle[1],d.custom,d.installed,walls,items,d.roomWidth,d.roomDepth);
        if(detailRecords)
        {
            (*this)(d.acFloor,d.acX,d.acY);
            if(d.acFloor==Face::Auto?(d.acX!=0. || d.acY!=0.):!Build::indoor(d.acFloor))
            { ok=false; return; }
        }
        if(!HouseDesign::allowed(d.roomWidth,d.roomDepth) ||
           !count(walls,maxWalls) || !count(items,roomObjects) || !count(d.installed,roomCapacity) ||
           !count(items-d.installed,furnitureCapacity) ||
           (d.custom?d.installed<roomDefaults:(walls || items)))
        { ok=false; return; }
        if constexpr(Reading)
        {
            d.walls.resize(walls);
            d.apps.resize(items);
        }
        for(auto& w:d.walls) (*this)(w.floor,w.x,w.y,w.length,w.alongX,w.door);
        for(auto& a:d.apps) roomItem(a);
    }
    void layout(auto& b)
    {
        auto& io=*this;
        // Layout is validated from the portable bytes *before* a site's
        // weather companion is available. Keep both angle slots and their
        // exact legacy integers for unmodified mounts. A tagged angle keeps
        // non-default supports in the same CRC, undo and backup transaction.
        // Old readers reject the tagged range rather than load a wrong pose.
        constexpr unsigned wallTag=0x57000000u,roofTag=0x54000000u;
        unsigned wall=0,roof=0;
        if constexpr(!Reading)
        {
            if(!b.mountAnglesOK() || b.wallAngle<60 || b.wallAngle>90 || b.roofAngle<20 || b.roofAngle>45)
            { ok=false; return; }
            wall=unsigned(b.wallAngle);
            roof=unsigned(b.roofAngle);
            if(b.facadeTilt || !b.rearEnabled)
                wall=wallTag | wall | (unsigned(b.facadeTilt)<<7) | (unsigned(!b.rearEnabled)<<14);
            if(b.flatTilt!=20 || b.gardenTilt!=20 || b.tileOffset)
                roof=roofTag | unsigned(b.roofAngle-20) | (unsigned(b.tileOffset+15)<<5) |
                    (unsigned(b.gardenTilt-10)<<10) | (unsigned(b.flatTilt-10)<<16);
        }
        io(b.site,b.panel,b.unit,b.count,wall,b.city,roof,b.emptyLot,b.items,
           b.staged,b.standOffset,b.headingDeg,b.homeStyle,b.heightStep,b.meterLan,b.compactRows,
           b.widthStep,b.depthStep,b.pack,b.packs,b.peer,b.dock,b.peerPack,b.peerPacks,
           b.third,b.thirdPack,b.thirdPacks,b.customEnvironment,b.tigoMask);
        if constexpr(Reading)
        {
            if((wall&0xffff8000u)==wallTag)
            {
                b.facadeTilt=int((wall>>7)&127u);
                b.rearEnabled=(wall&(1u<<14))==0;
                wall&=127u;
                if(!b.facadeTilt && b.rearEnabled) { ok=false; return; }
            }
            if((roof&0xffc00000u)==roofTag)
            {
                b.flatTilt=int((roof>>16)&63u)+10;
                b.gardenTilt=int((roof>>10)&63u)+10;
                b.tileOffset=int((roof>>5)&31u)-15;
                roof=(roof&31u)+20;
                if(b.flatTilt==20 && b.gardenTilt==20 && !b.tileOffset) { ok=false; return; }
            }
            if(wall<60 || wall>90 || roof<20 || roof>45 || !b.mountAnglesOK()) { ok=false; return; }
            b.wallAngle=int(wall);
            b.roofAngle=int(roof);
        }
        if(acStoreRecords) io(b.acStore,b.acStoreOffset);
        if(!count(b.count,energy::maxPanels) || !count(b.items,capacity)) return;
        anchor(b.mount);
        for(int i=0;i<b.count;++i)
        {
            auto& p=b.pose[i];
            auto& c=b.lines[i];
            io(p.up,p.across,p.yaw,p.site,c.port,c.bends,c.reverse,c.feed);
            if(!count(c.bends,3)) return;
            for(int j=0;j<c.bends;++j) anchor(c.via[j]);
        }
        for(int i=0;i<b.items;++i)
        {
            auto& d=b.decor[i];
            io(d.item,d.variant,d.scalePct,d.heightCm);
            anchor(d.at);
            if(detailRecords) io(d.roofWidthCm,d.roofLengthCm);
        }
        if(planningRecords)
        {
            io(b.housePlanned,b.houseLarge,b.zones);
            if(!count(b.zones,maxZones)) return;
            for(int i=0;i<b.zones;++i)
            {
                auto& z=b.zone[i];
                anchor(z.at);
                io(z.halfU,z.halfV);
            }
        }
    }
    void invoice(auto& q)
    {
        auto& io=*this;
        io(q.size,q.start,q.total,q.unit,q.panel,q.meterLan,q.measured);
        if(!count(q.size,int(std::size(q.rows)))) return;
        for(int i=0;i<q.size;++i)
        {
            auto& row=q.rows[i];
            io(row.kind,row.number,row.amount,row.cents);
        }
        for(auto& cents:q.groups) io(cents);
        auto& s=q.schedule;
        io(s.runs,s.rolls);
        for(int j=0;j<maxDCRuns;++j) io(s.cutRoll[j],s.rollM[j],s.cutCm[j]);
    }
    void order(auto& o)
    {
        (*this)(o.from,o.unit,o.pack,o.panels,o.maxPacks,o.priceCents,o.creditCents,o.dueCents,
            o.beforeWh,o.afterWh,o.grams,o.dock,o.dockCents,o.dockGrams,o.locked,o.station,
            o.panel,o.watts,o.port,o.linePort,o.quantity,o.site,o.cableCm,o.spareInputs,o.spareWp,
            o.panelCents,o.mountingCents,o.cableCents,o.freightCents,o.kits,o.stones,o.straps,
            o.rails,o.midClamps,o.endClamps,o.roofHooks,o.railJoins);
        for(auto& p:o.panelSlots) (*this)(p.up,p.across,p.yaw,p.linePort,p.station,p.port);
        if(branchRecords) (*this)(o.y2,o.y3,o.yCents);
        if(relocationRecords)
        {
            (*this)(o.relocated);
            if(o.relocated) (*this)(o.targetFace,o.targetU,o.targetV);
            // Paid MAX extension leads share the existing cable detail
            // fields. Legacy pack-only orders have no such record.
            if(o.relocated || (o.maxExpansion() && o.cableCents))
                (*this)(o.acHalfMetres,o.acCents,o.newRuns);
        }
        if(extraRecords) (*this)(o.extraPack,o.extraPacks,o.extraCents);
        if(acStoreRecords) (*this)(o.acStore,o.acStoreOffset);
        if(meterRecords) (*this)(o.meterId);
    }
    void game(auto& g)
    {
        auto& io=*this;
        layout(g.cfg);
        invoice(g.receipt);
        io(g.freePlay,g.paid,g.budgetCents,g.balanceCents,g.settledPolicy,g.fault,g.deductions,
           g.elapsed,g.smartPage,g.seatedPorts,g.ladderSet,g.fastLift,g.fastTool,g.guide,
           g.feet.x,g.feet.y,g.feet.z,g.rung,g.lift);
        auto& m=g.meter;
        io(m.policy,m.hour,m.pv,m.load,m.gridIn,m.gridOut,m.charge,m.discharge,m.stored,m.total,m.used,m.exported);
        auto& r=g.review;
        io(r.month,r.start,r.end,r.hour,r.rate,r.running,r.compare);
        auto& f=g.farm;
        // A large industrial park can exceed the household ledger limit.
        // Preserve the five historical fields in their original order.
        io(f.month,f.groups);
        const double parkLimit=detailRecords?1.e30:1.e14;
        scalar(f.budget,parkLimit);
        io(f.health);
        scalar(f.sold,parkLimit);
        if(detailRecords)
        {
            io(f.cabinets,f.containers,f.years);
            auto ledger=[&](auto&... entries) { (scalar(entries,parkLimit),...); };
            ledger(f.generated,f.stored,f.revenue,f.spent,f.lastSold,f.lastPV,f.lastRevenue,
                   f.lastDischarge,f.lastLoss);
            if(!f.valid()) ok=false;
        }
        auto& u=g.upgrade;
        io(u.phase,u.ready,u.lockedUnits,u.spentCents,u.tigoCents,u.orders);
        if(!count(u.orders,maxOrders)) return;
        if constexpr(Reading) u.history.resize(u.orders);
        if(u.history.size()!=std::size_t(u.orders)) { ok=false; return; }
        for(auto& o:u.history) order(o);
    }
    void totals(auto& t)
    {
        (*this)(t.pv,t.load,t.used,t.gridIn,t.gridOut,t.charge,t.discharge,t.unmet,t.evRateCorrection,t.evGridCorrection);
        for(auto& value:t.module) scalar(value);
        for(auto& value:t.app) scalar(value);
    }
    // Archive complete previous days in logical order. Today's partial
    // reading already lives in Life::today and must not be added twice.
    void trend(auto& l)
    {
        auto& history=l.recent;
        scalar(history.count);
        if(!ok || history.count<(detailRecords?0:1) || history.count>Life::RecentDays::capacity || history.count>l.days ||
           history.next<0 || history.next>=Life::RecentDays::capacity) { ok=false; return; }
        for(int i=1;i<=history.count && ok;++i) dailyReading(history.ago(i));
    }
    void dailyReading(auto& t)
    {
        (*this)(t.pv,t.load,t.used,t.gridIn,t.gridOut,t.charge,t.discharge,t.unmet,t.savings);
        // Standby draw counts as demand and is deducted from the day's
        // benefit. On a dark day it can outweigh all avoided purchases.
        if(!ok || t.pv<0. || t.load<0. || t.used<0. || t.gridIn<0. || t.gridOut<-.00001 ||
           t.charge<0. || t.discharge<0. || t.unmet<0. || t.savings< -t.load*Life::tariff-.00001 ||
           std::abs(t.load-t.used-t.gridIn-t.unmet)>.00001 ||
           std::abs(t.pv+t.discharge-t.charge-t.used-t.gridOut)>.00001) ok=false;
    }
    void trips(auto& t)
    {
        (*this)(t.start,t.adjustment,t.input,t.solar,t.grid,t.loss,t.charged,t.drive,t.missed,t.targetMiss,t.cost,t.km,t.trips);
    }
    void household(auto& l)
    {
        auto& io=*this;
        io(l.installed,l.furnishings,l.running,l.year,l.month,l.day,l.days,l.rate,l.hour,
           l.pv,l.load,l.gridIn,l.gridOut,l.charge,l.discharge,l.stored,l.unmet,
           l.faulted,l.called,l.backup,l.snow,l.hail,l.fault,l.snowWh,l.lastSnowDay,l.lastHailDay,
           l.affected,l.repaired,l.incidents,l.repairMinutes,l.meltHours,l.hailMinutes);
        if(!count(l.installed,roomCapacity) ||
           !count(l.furnishings,designRecords?furnitureCapacity:legacyFurnitureCapacity)) return;
        for(int i=0;i<l.items();++i) roomItem(l.apps[i]);
        for(auto& value:l.module) scalar(value);
        totals(l.today);
        totals(l.total);
        auto& v=l.ev;
        auto& c=v.cfg;
        io(c.enabled,c.mode,c.capacity,c.initial,c.target,c.km,c.consumption,c.eff,c.days,c.leave,
           c.back,c.phases,c.limit,c.cheapFrom,c.cheapTo,c.cheapRate);
        io(v.home,v.stored,v.watts,v.solarW,v.gridW);
        trips(v.today);
        trips(v.total);
        if(planningRecords) io(l.autoEvents,l.connection,l.diagnosed);
        if(historyRecords)
        {
            io(l.historyComplete,l.startMinute,l.paybackDay,l.paybackMinute,l.paybackInvestmentCents);
            // Catalog indices are stable. Future appended kinds default
            // to zero when reading a smaller historic catalog.
            int kinds=catalogSize();
            io(kinds);
            if(!count(kinds,catalogSize()) || !kinds) { ok=false; return; }
            for(int i=0;i<kinds;++i)
                io(l.removedCount[i],l.removedKWh[i],l.removedTodayKWh[i]);
        }
    }
};
}

// Preserve event scheduling and trip debits across midnight. Irradiance
// tables can be rebuilt from the physical layout without advancing the clock.
struct ArchiveAccess
{
    static void state(auto& io,auto& l)
    {
        io(l.policy,l.baseShare,l.nextFault,l.lastWinter,l.lastHail,l.due,
           l.ev.initialized,l.ev.lastTrip,l.ev.nextBoundary);
        if(io.parallelRecords) io(l.heldConnection,l.skippedService);
    }
    static void resumeCalendar(Life& l)
    {
        // Versions 1–4 never booked the next event while telemetry was
        // unavailable. Book it from the restored date, without replaying it.
        if(l.communication()) l.schedule();
    }
    static bool valid(const Life& l)
    {
        return l.policy>=Policy::Self && l.policy<=Policy::Direct &&
            l.baseShare>=0. && l.baseShare<=1. && l.nextFault>=0. && l.nextFault<1.e9 &&
            l.lastWinter>=0 && l.lastWinter<=l.year+1 && l.lastHail>=0 && l.lastHail<=l.year &&
            l.due>=Life::Due::Service && l.due<=Life::Due::Hail &&
            (!l.heldConnection || ((l.outage() || l.snow || l.hail) && l.incidents-l.repaired>=2)) &&
            l.skippedService>=0 && l.skippedService<8 && (!l.skippedService || l.pendingConnection()) &&
            (!l.ev.cfg.enabled || l.ev.initialized) && l.ev.lastTrip>=-1 && l.ev.lastTrip<=l.days &&
            l.ev.nextBoundary>=l.hour && l.ev.nextBoundary<=24.;
    }
    static void restore(Life& l,const Build& b)
    {
        l.active=true;
        l.layoutDirty=true;
        l.spec=b.spec();
        l.batteryLeg=l.spec.batteryLeg;
        l.prepare();
    }
};

namespace archive
{
namespace
{
bool within(int n,int lo,int hi) { return n>=lo && n<=hi; }
bool coord(double value) { return std::abs(value)<=5000.; }
bool point(const Anchor& a) { return a.face>=Face::Ground && a.face<=Face::Auto && coord(a.u) && coord(a.v); }
bool price(int cents) { return within(cents,0,baseBudget); }

meterchoice::Id installedMeter(const Game& g)
{
    for(auto at=g.upgrade.history.rbegin();at!=g.upgrade.history.rend();++at)
        if(at->station>=0 && at->commissionsMeter()) return at->meterId;
    return g.receipt.meterModel();
}

// Version 1 records both facts in the original invoice. A dual HMS line
// and a controller bought later in the shop are not legacy storage fleets.
void restoreTopology(Game& g)
{
    auto& b=g.cfg;
    for(const auto& order:g.upgrade.history)
        if(order.auxiliary()) auxiliary::configure(b,order);
    // Meter numbers 0/1 retain the original legacy radio/LAN presentation.
    b.meterId=installedMeter(g);
    // A docked Solarbank 4 order now has one kit (with meter) and one
    // separate line for the remaining heads. Old invoices used one line.
    // Count only heads on this invoice, never a later retrofit or a dock.
    std::int64_t heads=0;
    for(int i=0;i<g.receipt.size;++i)
    {
        const auto& row=g.receipt.rows[i];
        if(row.kind==Supply::Device)
        {
            heads+=row.amount;
            if(b.map0()) for(int model=0;model<mapSeries::models;++model)
                if(mapSeries::model[model].kw==row.number) b.commissionedMap0=model;
        }
        if(row.kind==Supply::Panel)
            b.originalSmallLot=row.amount<=4 && b.count>4 && !b.stringInverter() && !b.houseLarge;
    }
    b.directStations=heads>1 && (g.receipt.unit==4 || g.receipt.unit==16);
}

bool validLayout(Build& b,bool allowLegacy)
{
    if(b.site<Site::Fence || b.site>Site::Park || !within(b.count,1,energy::maxPanels) ||
       !within(b.panel,0,panelCount-1) || !within(b.unit,0,deviceCount-1) || !within(b.city,0,weather::cityCount-1) ||
       !within(b.headingDeg,0,359) || !within(b.heightStep,-2,8) ||
       !within(b.wallAngle,60,90) || !within(b.roofAngle,20,45) || !b.dimensionsOK() ||
       !within(b.homeStyle,-1,4) || b.homeStyle==3 || !point(b.mount) || b.staged || b.standOffset!=0. ||
       !within(b.items,0,capacity) || (b.tigoMask>>b.count)!=0 ||
       (b.houseLarge && !b.housePlanned) || !b.zonesOK() ||
       (b.originalSmallLot && (b.count<=4 || !(b.groupedPV() || b.dualHMS()))) ||
       !within(b.acStore,-1,acStoreCount-1) || !within(b.acStoreOffset,-412,412) ||
       !b.validMeter() || ((b.unit==21 || (b.hasACStore() && b.meterId==meterchoice::Id::Legacy)) && b.meterLan) ||
       !within(b.peer,-1,deviceCount-1) || !within(b.third,-1,deviceCount-1) || !within(b.dock,-1,2)) return false;
    for(int s=0;s<3;++s)
        if(!within(b.stationPack(s),-1,storagePackCount-1) || !within(b.stationPacks(s),0,s==0 && streamACHeads(b.acStore)==3?6:5)) return false;
    for(int i=0;i<b.count;++i)
    {
        const auto& p=b.pose[i];
        const auto& c=b.lines[i];
        if(!coord(p.up) || !coord(p.across) || !within(p.yaw,0,359) ||
           p.site<Site::Fence || p.site>Site::Park ||
           (p.site!=Site::Park && !b.supportsPanelSite(p.site)) ||
           !within(c.port,0,energy::maxPanels-1) || !within(c.bends,0,3) || !within(c.feed,-1,1)) return false;
        for(int j=0;j<c.bends;++j) if(!point(c.via[j]) || c.via[j].face==Face::Auto) return false;
    }
    for(int i=0;i<b.items;++i)
    {
        const auto& d=b.decor[i];
        const bool neighbour=b.customEnvironment && d.item==Item::House && d.at.face==Face::Ground;
        const bool position=neighbour?std::abs(d.at.u)<=neighbourRange && std::abs(d.at.v)<=neighbourRange:point(d.at);
        if(!within(d.variant,0,1000000) || !position || !d.sizeOK()) return false;
    }
    if(!b.design.valid(b) || (!b.park() && !retrofit::portsIntact(b)) || !tigoLayoutOK(b)) return false;
    // An earlier version let a framed module hang upright on the balcony.
    // Such a paid layout still opens with its module where it was.
    b.balconyKept=false;
    if(b.balcony() && !b.layoutOK())
    {
        b.balconyKept=true;
        if(!b.layoutOK()) b.balconyKept=false;
    }
    if(b.layoutOK())
    {
        if(b.wireLength()>0.) return true;
        // A previously valid pinned lead could cross the new vertical
        // footprint or a wall tie. Retain the old route until relocation.
        if(!b.solarbankMax() || (!b.maxWallMount() && b.inclination(b.unitAnchor().face)==0.)) return false;
    }
    // Preserve previously paid positions and bends only when the old
    // envelope AND cable path validate. New orders never use this path.
    if(!allowLegacy) return false;
    b.legacyEquipment=true;
    return b.layoutOK(true) && b.wireLength()>0.;
}

bool validPurchases(const Game& g)
{
    const auto& b=g.cfg;
    const auto& q=g.receipt;
    const auto& u=g.upgrade;
    const int limit=u.ready?daily::maxFunds:baseBudget;
    if(!price(g.budgetCents) || !within(g.balanceCents,0,limit) || !within(u.spentCents,0,limit) || !price(u.tigoCents) ||
       bool(b.tigoMask)!=bool(u.tigoCents) ||
       (u.phase!=UpgradePhase::Idle && u.phase!=UpgradePhase::Done) ||
       (u.phase==UpgradePhase::Done && !u.orders) || std::uint64_t(u.lockedUnits)>>deviceCount) return false;
    if(!q.size) return !g.paid && !u.ready && !u.orders && !u.spentCents && !q.total && !b.tigoMask && !b.hasACStore();
    if(!within(q.unit,0,deviceCount-1) || q.panel!=b.panel || !within(q.start,0,limit) ||
       (!u.ready && q.start!=g.budgetCents) ||
       !price(q.total) || !q.affordable() || q.measured<=0. || q.measured>1.e6 ||
       q.remaining()-u.spentCents!=g.balanceCents || (!u.ready && (u.orders || u.spentCents))) return false;
    Build issued{};
    issued.unit=q.unit;
    // NEP eligibility and the MAP0 power class depend on the original panel.
    // Recover it from the original invoice without changing the saved format.
    issued.panel=q.panel;
    issued.site=b.site;
    const bool swapped=std::any_of(u.history.begin(),u.history.end(),
        [](const UpgradeOffer& order){ return order.station>=0 && order.replacesStorage(); });
    int groups[4]{},count=0,devices=0,meters=0,docks=0,yPairs[4]{},issuedKW=0;
    int legacyAC=0;
    bool acLine=false,rackLine=false,paid15=false,rack15=false;
    for(int i=0;i<q.size;++i)
    {
        const auto& row=q.rows[i];
        if(row.kind<Supply::Panel || row.kind>Supply::YBranch || !within(row.amount,1,100000) ||
           !within(row.number,0,100000) || !price(row.cents)) return false;
        const int group=row.kind==Supply::Panel?0:row.kind<Supply::Device?1:row.cable()?3:2;
        groups[group]+=row.cents;
        if(row.kind==Supply::Panel) count+=row.amount;
        if(row.kind==Supply::AC || row.kind==Supply::BatteryAC)
        {
            const bool rack=row.kind==Supply::BatteryAC;
            bool& seen=rack?rackLine:acLine;
            auto rule=rack?aclead::storeRule(b.acStore):aclead::unitRule(row.number==15?b.unit:q.unit);
            // A paid cable can belong to a head replaced in a later order.
            if(swapped && row.number==15 && !rule.longLead)
            {
                if(!rack && aclead::unitRule(q.unit).longLead) rule=aclead::unitRule(q.unit);
                for(const auto& order:u.history)
                    if(order.station>=0 && (rack?order.addAC():order.includesMeter()))
                    {
                        const auto prior=rack?aclead::storeRule(order.acStore):aclead::unitRule(order.unit);
                        if(prior.longLead) rule=prior;
                    }
            }
            // An old by-length row stays on the bill when a later move adds
            // the first 15 m lead. Never allow two purchases for one plug.
            const bool afterCut=!rack && legacyAC && row.number==15 && !paid15;
            if((seen && !afterCut) || !aclead::invoice(rule,row.number,row.amount,row.cents)) return false;
            seen=true;
            if(!rack && !row.number) legacyAC=row.amount;
            if(row.number==15) (rack?rack15:paid15)=true;
            if(row.number && u.history.empty() && !b.legacyEquipment)
            {
                const auto lead=rack?b.acStoreLead(b.outletAnchor()):b.acLead(b.outletAnchor());
                const bool keptLong=row.number==15 && lead.state==aclead::State::Supplied;
                if(!lead.allowed() || (!keptLong && (lead.number()!=row.number || lead.cents+rule.initialCents!=row.cents))) return false;
            }
        }
        if(row.kind==Supply::Device)
        {
            if(issued.map0()) issuedKW=row.number;
            if(issued.dualHMS())
            {
                if(devices+row.amount>issued.stationCount()) return false;
                for(int s=devices;s<devices+row.amount;++s)
                    if(row.number!=issued.stationUnit(s)) return false;
            }
            devices+=row.amount;
        }
        if(row.kind==Supply::SmartMeter)
        {
            // The invoice identifies the first meter. The latest exchange
            // identifies the active one; both must match their own devices.
            issued.meterId=q.meterModel();
            issued.meterLan=q.meterLan;
            // Before the DE price refresh all meter rows were zero. Keep
            // those paid invoices unchanged and validate new paid sensors.
            if((row.cents && row.cents!=meterprice::lookup(q.unit,issued.meterId).separate()) || row.amount!=1 ||
               row.number!=(issued.meterId==meterchoice::Id::Legacy?int(q.meterLan):int(issued.meterId)) ||
               !issued.validMeter() || (!swapped && (q.unit!=b.unit || q.meterLan!=b.meterLan || issued.meterId!=b.meterId))) return false;
            meters+=row.amount;
        }
        if(row.kind==Supply::YBranch)
        {
            if(!within(row.number,2,3) || yPairs[row.number] || !row.cents) return false;
            yPairs[row.number]=row.amount;
        }
        if(row.kind==Supply::Dock)
        {
            if(row.number!=b.dock) return false;
            docks+=row.amount;
        }
    }
    int total=0;
    for(int i=0;i<4;++i)
    {
        if(groups[i]!=q.groups[i]) return false;
        total+=groups[i];
    }
    issued.count=count;
    if(!within(count,1,b.count) || !issued.systemOK() || count>issued.inputs() || issuedKW!=issued.map0KW() ||
       !within(devices,1,b.stationCount()) || (!b.multiPV() && devices!=issued.stationCount()) ||
       meters!=int(issued.needsMeter()) || docks!=int(b.multiPV()) ||
       (b.multiPV() && (q.unit!=b.unit || devices<2 || count<=4 || devices*4<count)) ||
       q.charges().shipping<0 ||
       (q.meterLan && (!meters || q.unit==21))) return false;
    // Systems commissioned before Y pairs were itemised keep their invoice.
    // Once present, both sizes must match the initial input groups exactly.
    issued.directStations=b.directStations;
    if((yPairs[2] || yPairs[3]) &&
       (yPairs[2]!=issued.branchPairs(2) || yPairs[3]!=issued.branchPairs(3))) return false;
    const auto& s=q.schedule;
    // Older panel-side harnesses were invoiced as one full run per
    // module. Preserve their original cuts and amounts on reload.
    const bool oldCuts=issued.groupedPV() && s.runs==count;
    if(!within(s.runs,1,maxDCRuns) || !within(s.rolls,1,s.runs) ||
       (!oldCuts && s.runs!=(issued.grouped()?issued.strings():count))) return false;
    for(int i=0;i<s.runs;++i)
        if(!within(s.cutRoll[i],0,s.rolls-1) || s.cutCm[i]<=0. || s.cutCm[i]>20000.) return false;
    for(int i=0;i<s.rolls;++i) if(!within(s.rollM[i],1,200)) return false;

    // Check the sequence against the original bill without repricing it.
    int cents=u.tigoCents,unit=q.unit,wh=devices*batteryWh[unit],stations=devices;
    // The last paid mounting order determines the occupied surface.
    // A module added earlier need no longer stand on its delivery site.
    Site paidSurface[energy::maxPanels];
    std::fill_n(paidSurface,energy::maxPanels,Site::Park);
    int acStore=-1,rackOffset=0;
    int packs[3]{},packIds[3]={-1,-1,-1};
    const UpgradeOffer* lastMove=nullptr;
    Build circuits;
    for(const auto& order:u.history) if(order.station>=0 && order.relocated) lastMove=&order;
    for(const auto& o:u.history)
    {
        if(o.auxiliary())
        {
            const int prior=streamACHeads(circuits.sharedStore),target=streamACHeads(o.acStore);
            if(target && prior>target) return false;
            if(target>1 && (!price(o.dockCents) || bool(o.dockCents)!=(prior<2))) return false;
            if(o.from!=unit || o.panels!=count || o.locked || o.creditCents || o.relocated ||
               o.pack!=-1 || o.dock!=-1 || o.extraPacks || o.meterId!=meterchoice::Id::Legacy ||
               !within(o.quantity,0,2) || !within(o.acStore,-1,acStoreCount-1) ||
               (o.acStore>=0 && (acStore>=0 || !o.acStoreOffset || !within(o.acStoreOffset,-412,412) ||
                 o.acStoreOffset%acrack::pitch)) || (o.acStore<0 && (o.acStoreOffset || circuits.sharedStore>=0)) ||
               (o.quantity && (!auxiliary::supported(o.unit) || !within(o.panel,0,2))) ||
               (!o.quantity && (o.panel!=-1 || o.unit!=unit || o.acStore<0)) ||
               (circuits.balconyPanels && (o.panel!=circuits.balconyPanel || o.quantity!=circuits.balconyPanels)) ||
               (o.acStore==circuits.sharedStore && (!o.quantity || o.unit==circuits.balconyUnit)) ||
               o.beforeWh!=wh+circuits.totalStorage() || !price(o.dueCents) || !o.dueCents ||
               o.dueCents!=o.priceCents || !price(o.panelCents) || !price(o.mountingCents) || !price(o.cableCents) ||
               !price(o.freightCents) || !o.valid() ||
               o.panelCents+o.mountingCents+o.cableCents+o.freightCents>=o.priceCents) return false;
            auxiliary::configure(circuits,o);
            if(o.afterWh!=wh+circuits.totalStorage()) return false;
            cents+=o.dueCents;
            continue;
        }
        if(o.from!=unit || o.panels!=count || o.beforeWh!=wh || o.locked ||
           (circuits.sharedStore>=0 && (o.relocated || o.addAC())) ||
           !within(o.unit,0,deviceCount-1) || !within(o.station,0,2) ||
           !within(o.pack,-1,storagePackCount-1) || !within(o.dock,-1,2) ||
           !within(o.panel,-1,panelCount-1) || !within(o.afterWh,0,1000000) ||
           !price(o.priceCents) || !price(o.creditCents) || !price(o.dueCents) ||
           !price(o.panelCents) || !price(o.mountingCents) || !price(o.cableCents) ||
           !price(o.freightCents) || !price(o.dockCents) || !o.valid() ||
           !within(o.y2,0,4) || !within(o.y3,0,4) || !within(o.yCents,0,o.cableCents) ||
           bool(o.y2 || o.y3)!=bool(o.yCents)) return false;
        if(o.bought15())
        {
            bool& owned=o.acStore>=0?rack15:paid15;
            if(owned) return false;
            owned=true;
        }
        if(o.relocated)
        {
            const auto at=(&o==lastMove)?b.unitAnchor():Anchor{o.targetFace,o.targetU,o.targetV};
            if(!o.includesMeter() || o.targetFace!=at.face || o.targetU!=at.u || o.targetV!=at.v ||
               !retrofit::legalSwapPoint(b,at) || !within(o.newRuns,0,count) ||
               !(o.cableCm>0. && o.cableCm<=1.e6) || !within(o.acCents,0,o.cableCents) ||
               o.cableCents>=o.priceCents || bool(o.newRuns)!=(o.cableCents>o.acCents)) return false;
            if(o.historicAC())
            {
                // Recreate the connector and tariff used by the original save.
                // A later expansion must not alter this paid relocation.
                auto placed=b;
                placed.mount=at;
                placed.unit=o.unit;
                placed.packs=o.extraPacks;
                if(!within(o.acHalfMetres,2,100000) ||
                   o.acHalfMetres!=placed.legacyACHalfMetres(placed.outletAnchor()) ||
                   (legacyAC && o.acCents!=(o.acHalfMetres>legacyAC?50*o.acHalfMetres:0)) ||
                   (o.acCents && o.acCents!=50*o.acHalfMetres)) return false;
            }
            else
            {
                auto placed=b;
                placed.mount=at;
                placed.unit=o.unit;
                placed.pack=o.extraPack;
                placed.packs=o.extraPacks;
                placed.peer=placed.third=placed.dock=-1;
                const auto lead=placed.acLead(placed.outletAnchor(),paid15 && !o.bought15());
                // Earlier pending bundles had no stock length, fee or cap.
                // Keep their paid relocations readable. New swaps use exchange().
                const auto rule=placed.acRule();
                const bool pendingHistory=lead.state==aclead::State::TooLong && !rule.suppliedCm &&
                    !rule.fixed && !o.acCents && !o.acHalfMetres;
                if((!lead.allowed() && !pendingHistory) || lead.cents!=o.acCents) return false;
            }
        }
        if(o.yCents)
        {
            if(!o.addPanel() || count+o.quantity>b.count) return false;
            issued.unit=unit;
            issued.count=count;
            const int two=issued.branchPairs(2),three=issued.branchPairs(3);
            issued.count+=o.quantity;
            if(o.y2!=std::max(0,issued.branchPairs(2)-two) ||
               o.y3!=std::max(0,issued.branchPairs(3)-three)) return false;
        }
        if(o.addPanel())
        {
            if(o.site<Site::Fence || o.site>=Site::Park || o.panel!=b.panel || o.watts!=b.watts() ||
               count+o.quantity>b.count || o.station>=stations || (b.maxDocked() && o.station!=0) || o.cableCm<0.) return false;
            if(o.movesPanel())
            {
                const int moved=retrofit::moveIndex(b,o.linePort);
                if(moved<0 || moved>=count || !within(o.port,0,maxDCRuns-1) ||
                   (o.site!=b.site && o.site!=Site::Balcony && !b.supportsPanelSite(o.site))) return false;
                paidSurface[moved]=o.site;
            }
            for(int j=0;j<o.quantity;++j)
            {
                const auto& p=o.panelSlots[j];
                if(!coord(p.up) || !coord(p.across) || !within(p.yaw,0,359) || !within(p.station,0,stations-1) ||
                   (b.maxDocked() && p.station!=0) || !within(p.linePort,0,energy::maxPanels-1) ||
                   !within(p.port,0,maxDCRuns-1)) return false;
                paidSurface[count+j]=o.site;
            }
            count+=o.quantity;
        }
        else
        {
            if(o.dueCents!=o.priceCents-o.creditCents) return false;
            if(o.addAC())
            {
                if(acStore==o.acStore || (acStore!=-1)!=(o.replacesStorage() || o.streamACUpgrade()) ||
                   unit!=q.unit || !o.acStoreOffset || !within(o.acStoreOffset,-412,412) || g.smartPage!=4) return false;
                if(o.streamACUpgrade())
                {
                    if(streamACHeads(acStore)!=o.streamACPrevious() || (packs[0] && packIds[0]!=5)) return false;
                    wh+=o.quantity*acStores[0].wh;
                }
                else
                {
                    if(streamACHeads(acStore) && streamACHeads(o.acStore)) return false;
                    packs[0]=0;
                    packIds[0]=-1;
                    wh=acStores[o.acStore].wh;
                }
                acStore=o.acStore;
                rackOffset=o.acStoreOffset;
            }
            else if(o.extendAC())
            {
                if(acStore!=o.acStore || rackOffset!=o.acStoreOffset || unit!=q.unit) return false;
            }
            else if(acStore!=-1) return false;
            else if(o.pair())
            {
                if(o.expansion() || o.station!=stations || o.unit!=b.stationUnit(stations) ||
                   o.dock!=b.dock || connectionFor(unit,o.unit)!=o.dock) return false;
                if(o.unit==solarbankMaxUnit && (!b.maxDocked() || stations!=1 || !o.newDock())) return false;
                ++stations;
                wh+=batteryWh[o.unit];
            }
            else if(o.expansion())
            {
                if(o.station>=stations || (b.maxDocked() && o.station!=0) ||
                   o.unit!=(o.station==0?unit:b.stationUnit(o.station))) return false;
            }
            else
            {
                if(!o.includesMeter() || stations!=1 || o.station!=0 || !retrofit::storageHead(o.unit)) return false;
                packs[0]=0;
                packIds[0]=-1;
                unit=o.unit;
                wh=batteryWh[unit];
            }
            if(o.newPacks())
            {
                const int id=o.newPack(),n=o.newPacks();
                if(o.station>=stations || !within(id,0,storagePackCount-1) ||
                   (packIds[o.station]>=0 && packIds[o.station]!=id) || packs[o.station]+n>
                       (acStore!=-1?acStackLimit(acStore,id):stackLimit(o.unit,id)) ||
                   (!o.legacyACSet() && o.packCents()%n) || (!o.expansion() && o.priceCents-o.dockCents-o.cableCents-o.freightCents<=o.extraCents))
                    return false;
                packIds[o.station]=id;
                packs[o.station]+=n;
                wh+=storagePacks[id].wh*n;
            }
        }
        if(o.afterWh!=wh) return false;
        cents+=o.dueCents;
    }
    for(int i=0;i<3;++i) if(packs[i]!=b.stationPacks(i) || packIds[i]!=b.stationPack(i)) return false;
    if(rackOffset!=b.acStoreOffset) return false;
    for(int i=0;i<b.count;++i)
        if(paidSurface[i]!=Site::Park && b.panelSite(i)!=paidSurface[i]) return false;
    if(auxiliary::current(circuits)!=auxiliary::current(b) || circuits.sharedOffset!=b.sharedOffset ||
       (b.sharedStore>=0 && b.hasACStore()) ||
       (b.balconyUnit>=0 && (!auxiliary::balconyFree(b) || !b.balconySystem().layoutOK()))) return false;
    return u.spentCents==cents && b.unit==unit && b.count==count &&
           stations==b.stationCount() && wh==b.storage() && acStore==b.acStore;
}

bool validTotals(const Life::Totals& t)
{
    if(t.load<0. || t.pv<0. || t.used<0. || t.gridIn<0. || t.gridOut<-.00001 ||
       t.charge<0. || t.discharge<0. || t.unmet<0.) return false;
    for(double value:t.module) if(value<0.) return false;
    for(double value:t.app) if(value<0.) return false;
    return true;
}
bool validTrips(const ElectricVehicle::Ledger& t)
{
    return within(t.trips,0,10000000) && t.start>=0. && t.input>=0. && t.solar>=0. &&
        t.grid>=0. && t.loss>=-.00001 && t.charged>=0. && t.drive>=0. && t.missed>=0. &&
        t.targetMiss>=0. && t.cost>=0. && t.km>=0.;
}
bool validHistory(const Life& l,const Game& g)
{
    if(!within(l.startMinute,-1,1439) || l.historyComplete!=(l.startMinute>=0) ||
       (l.days==0 && l.startMinute>Life::minuteOfDay(l.hour))) return false;
    auto hasPaybackBasis=[&]()
    {
        const int value=l.paybackInvestmentCents;
        if(!g.receipt.total) return false;
        if(within(value,g.receipt.total,g.receipt.total+g.upgrade.spentCents)) return true;
        // A 15 m lead bought during free placement may postdate payback.
        // Match an actual earlier subtotal, never an arbitrary discount.
        int total=g.receipt.total;
        for(int i=g.receipt.size-1;i>=0;--i)
        {
            const auto& row=g.receipt.rows[i];
            if((row.kind!=Supply::AC && row.kind!=Supply::BatteryAC) ||
               row.number!=15 || row.cents!=aclead::item10108) break;
            total-=row.cents;
            if(value==total) return true;
            int prior=total;
            for(const auto& item:g.upgrade.history)
            {
                prior+=item.dueCents;
                if(value==prior) return true;
            }
        }
        return false;
    };
    if(l.paybackDay<0)
    {
        if(l.paybackDay!=-1 || l.paybackMinute!=-1 || l.paybackInvestmentCents) return false;
    }
    else if(l.paybackDay>l.days || !within(l.paybackMinute,0,1439) ||
            (!l.paybackDay && l.paybackMinute<l.startMinute) ||
            (l.paybackDay==l.days && l.paybackMinute>Life::minuteOfDay(l.hour)) ||
            !hasPaybackBasis() ||
            l.total.euro()+1.e-7<l.paybackInvestmentCents*.01) return false;
    double kWh=0.,today=0.;
    for(int i=0;i<roomKinds;++i)
    {
        if(!within(l.removedCount[i],0,10000000) || l.removedKWh[i]<0. ||
           l.removedTodayKWh[i]<0. || l.removedTodayKWh[i]>l.removedKWh[i]+1.e-7 ||
           bool(l.removedCount[i])!=(l.removedKWh[i]>0.) ||
           ((!l.removedCount[i] || !catalogue[i].watts) && (l.removedKWh[i] || l.removedTodayKWh[i]))) return false;
        kWh+=l.removedKWh[i];
        today+=l.removedTodayKWh[i];
    }
    for(int i=0;i<l.installed;++i)
    {
        kWh+=l.total.app[i];
        today+=l.today.app[i];
    }
    return kWh<=l.total.load+1.e-6 && today<=l.today.load+1.e-6;
}
bool validHouse(const Life& l,const Build& b,int kinds)
{
    const auto& v=l.ev;
    if(!within(l.year,1,99999) || !within(l.month,1,12) || !within(l.day,1,Life::monthLength(l.year,l.month)) ||
       !within(l.days,0,10000000) || l.hour<0. || l.hour>=24. || !within(l.rate,0,Life::speedCount-1) ||
       !within(l.installed,roomDefaults,roomCapacity) || !within(l.furnishings,0,furnitureCapacity) ||
       !within(l.affected,0,b.count-1) || !within(l.incidents,0,10000000) || !within(l.repaired,0,l.incidents) ||
       !within(l.lastSnowDay,-1,l.days) || !within(l.lastHailDay,-1,l.days) ||
       int(l.faulted)+int(l.snow)+int(l.hail)>1 || (l.incident() && !l.incidents) ||
       (l.called && !l.outage()) || l.fault<Fault::Shade || l.fault>Fault::Trip ||
       l.connection<Life::Connection::Wifi || l.connection>Life::Connection::Api ||
       (!l.pendingConnection() && (l.diagnosed || l.connection!=Life::Connection::Wifi)) ||
       l.repairMinutes<0. || l.repairMinutes>(!l.outage()?0.:l.called?90.:360.) ||
       l.meltHours<0. || l.meltHours>17. ||
       l.hailMinutes<0. || l.hailMinutes>30. || l.stored<0. || l.stored>b.totalStorage()+1.e-7 ||
       !v.cfg.valid() || v.stored<0. || v.stored>v.cfg.capacity+1.e-7 ||
       !validTotals(l.today) || !validTotals(l.total) || !validTrips(v.today) || !validTrips(v.total) ||
       !ArchiveAccess::valid(l)) return false;
    // Validate every live catalogue ID before collision checks dereference
    // the other items. Their number and layout can differ from b.design.
    for(int i=0;i<l.items();++i)
    {
        const auto& a=l.apps[i];
        if(!within(a.kind,0,kinds-1) || !apartment::fields(a) || !Build::indoor(a.floor) ||
           (i<roomDefaults && a.kind!=i) || (i>=l.installed)!=a.furniture()) return false;
    }
    for(int i=0;i<l.items();++i)
        if(!l.apps[i].builtIn(b,i) && !roomFits(b,l.apps,l.items(),i,l.apps[i])) return false;
    return true;
}

std::uint32_t checksum(const Bytes& data,std::size_t start=header)
{
    std::uint32_t crc=0xffffffffu;
    for(std::size_t i=start;i<data.size();++i)
    {
        crc^=data[i];
        for(int bit=0;bit<8;++bit) crc=(crc>>1)^((crc&1u)?0xedb88320u:0u);
    }
    return ~crc;
}
Bytes encode(const Game& g,const Life& l,int award)
{
    Bytes result(header);
    Stream<false> out{result,header};
    if(!out.count(l.installed,roomCapacity) || !out.count(l.furnishings,furnitureCapacity)) return {};
    const auto& design=g.cfg.design;
    // A house with only classic furniture can still exceed the old
    // inventory bound, even if the user never entered the floor editor.
    // V7 stores a custom target and V8 adds daily readings. An untouched
    // V1–V6 installation retains its original layout and implicit 80%.
    // V9 carries both roof axes, AC location and the industrial ledger. Retain
    // older formats byte-for-byte until new data actually needs the fields.
    const auto& f=g.farm;
    // V10 adds the destination of a moved inverter. V12 records an
    // explicitly chosen stack or a standalone multi-pack order. V13
    // preserves a separate AC appliance and its fixed physical position.
    // V14 stores the model of a meter acquired after the original purchase.
    out.acStoreRecords=g.cfg.acStore!=-1 || g.cfg.acStoreOffset!=0;
    for(const auto& order:g.upgrade.history)
    {
        if(order.acStore!=-1 || order.acStoreOffset) out.acStoreRecords=true;
        if(order.meterId!=meterchoice::Id::Legacy) out.meterRecords=true;
        if(order.extraPack>=0 || (order.expansion() && order.quantity>1)) out.extraRecords=true;
        if(order.relocated || (order.maxExpansion() && order.cableCents) || out.extraRecords) out.relocationRecords=true;
    }
    if(out.meterRecords) out.acStoreRecords=true;
    if(out.acStoreRecords) out.extraRecords=out.relocationRecords=true;
    out.detailRecords=out.relocationRecords || design.acFloor!=Face::Auto || design.acX!=0. || design.acY!=0. ||
        g.cfg.park() || f.cabinets!=1 || f.containers || f.years ||
        f.generated || f.stored || f.revenue || f.spent || f.lastSold || f.lastPV ||
        f.lastRevenue || f.lastDischarge || f.lastLoss;
    if(!out.count(g.cfg.items,capacity)) return {};
    for(int i=0;i<g.cfg.items;++i)
        if(g.cfg.decor[i].roofWidthCm || g.cfg.decor[i].roofLengthCm) out.detailRecords=true;
    const bool withTrend=out.detailRecords || l.recent.count!=0;
    const bool withReserve=withTrend || l.reservePercent!=80;
    out.designRecords=withReserve || design.changed() || l.furnishings>legacyFurnitureCapacity;
    for(int i=0;i<l.items();++i)
        if(l.apps[i].kind>=legacyRoomKinds) out.designRecords=true;
    for(int i=legacyRoomKinds;i<roomKinds;++i)
        if(l.removedCount[i] || l.removedKWh[i] || l.removedTodayKWh[i]) out.designRecords=true;
    // Keep unmodified older households byte-identical. An itemised Y
    // purchase enables the extended order fields for the whole history.
    for(const auto& row:g.receipt.rows)
        if(row.kind==Supply::YBranch) out.branchRecords=true;
    for(const auto& o:g.upgrade.history)
        if(o.y2 || o.y3 || o.yCents) out.branchRecords=true;
    out.parallelRecords=out.designRecords || l.pendingConnection();
    out.historyRecords=out.parallelRecords || l.historyComplete || l.startMinute!=-1 || l.paybackDay!=-1 ||
                       l.paybackMinute!=-1 || l.paybackInvestmentCents;
    for(int i=0;i<roomKinds && !out.historyRecords;++i)
        if(l.removedCount[i] || l.removedKWh[i] || l.removedTodayKWh[i]) out.historyRecords=true;
    out.planningRecords=out.historyRecords || g.cfg.housePlanned || g.cfg.houseLarge || g.cfg.zones ||
                        !l.autoEvents || l.connection!=Life::Connection::Wifi || l.diagnosed ||
                        (l.outage() && !l.called && l.repairMinutes>0.);
    if(out.planningRecords) out.branchRecords=true;
    out(award);
    out.game(g);
    out.household(l);
    ArchiveAccess::state(out,l);
    if(out.designRecords) out.design(design);
    if(withReserve) out(l.reservePercent);
    if(withTrend) out.trend(l);
    if(!out.ok || result.size()>maxBytes) return {};
    const auto format=out.meterRecords?meterVersion:out.acStoreRecords?acStoreVersion:out.extraRecords?extraVersion:out.relocationRecords?relocationVersion:out.detailRecords?detailVersion:withTrend?trendVersion:withReserve?reserveVersion:out.designRecords?designVersion:out.parallelRecords?parallelVersion:
                      out.historyRecords?historyVersion:out.planningRecords?planningVersion:
                      out.branchRecords?branchVersion:baseVersion;
    const std::uint32_t fields[]={magic,format,
                                  std::uint32_t(result.size()-header),checksum(result)};
    static_assert(sizeof(fields)==header);
    std::memcpy(result.data(),fields,header);
    return result;
}
struct Snapshot
{
    Game g;
    Life l;
    int award=0;
    unsigned revision=0;
    std::wstring title;
};
// A V11 envelope keeps the exact inner format intact. Renaming does not
// advance the household or rewrite an older ledger in a newer format.
bool readTitle(Stream<true>& in,unsigned& format,std::wstring& title)
{
    unsigned length=0;
    in(format,length);
    if(!in.ok || format<baseVersion || format>meterVersion || format==titleVersion || !length || length>maxTitle) return false;
    for(unsigned i=0;i<length;++i)
    {
        unsigned value=0;
        in(value);
        if(!in.ok || value>0xffff) return false;
        title.push_back(wchar_t(value));
    }
    return validTitle(title);
}
Bytes titled(Bytes& data,std::wstring_view title)
{
    if(data.size()<header || !validTitle(title)) return {};
    Stream<true> in{data};
    unsigned id=0,format=0,size=0,crc=0;
    in(id,format,size,crc);
    std::wstring previous;
    if(format==titleVersion && !readTitle(in,format,previous)) return {};
    Bytes result(header);
    Stream<false> out{result,header};
    const unsigned length=unsigned(title.size());
    out(format,length);
    for(unsigned value:title) out(value);
    result.insert(result.end(),data.begin()+in.offset,data.end());
    const std::uint32_t fields[]={magic,titleVersion,std::uint32_t(result.size()-header),checksum(result)};
    std::memcpy(result.data(),fields,header);
    return result;
}
std::unique_ptr<Snapshot> decode(Bytes& data,bool allowLegacy=true)
{
    if(data.size()<header || data.size()>maxBytes) return {};
    Stream<true> in{data};
    unsigned id=0,format=0,size=0,crc=0;
    in(id,format,size,crc);
    if(id!=magic || (format<baseVersion || format>meterVersion) ||
       size!=data.size()-header || crc!=checksum(data)) return {};
    auto snapshot=std::make_unique<Snapshot>();
    snapshot->revision=crc;
    if(format==titleVersion && !readTitle(in,format,snapshot->title)) return {};
    in.branchRecords=format>=branchVersion;
    in.planningRecords=format>=planningVersion;
    in.historyRecords=format>=historyVersion;
    in.parallelRecords=format>=parallelVersion;
    in.designRecords=format>=designVersion;
    in.detailRecords=format>=detailVersion;
    in.relocationRecords=format>=relocationVersion;
    in.extraRecords=format>=extraVersion;
    in.acStoreRecords=format>=acStoreVersion;
    in.meterRecords=format>=meterVersion;
    auto& g=snapshot->g;
    auto& l=snapshot->l;
    in(snapshot->award);
    in.game(g);
    in.household(l);
    // V1/V2 had no opt-in flag and always ran the event calendar.
    if(!in.planningRecords) l.autoEvents=true;
    ArchiveAccess::state(in,l);
    if(in.designRecords) in.design(g.cfg.design);
    if(format>=reserveVersion) in(l.reservePercent);
    if(format>=trendVersion) in.trend(l);
    if(!in.ok || in.offset!=data.size() || !within(l.reservePercent,10,90)) return {};
    restoreTopology(g);
    const auto& r=g.review;
    if(!within(snapshot->award,0,maxLevelCoins) ||
       !within(g.deductions,0,100000000) || g.elapsed<0. || !within(g.smartPage,0,4) ||
       g.fault<Fault::Shade || g.fault>Fault::Trip || g.settledPolicy<Policy::Self ||
       g.settledPolicy>Policy::Direct || g.meter.policy<Policy::Self || g.meter.policy>Policy::Direct ||
       !within(r.month,0,11) || !within(r.rate,0,Review::rateCount-1) || r.hour<0. || r.hour>=24. ||
       !within(r.start,0,Review::quarterCount-1) || !within(r.end,0,Review::quarterCount-1) ||
       !within(g.farm.month,0,12) || !within(g.farm.groups,1,Farm::maxGroups) ||
       !validLayout(g.cfg,allowLegacy) || !validPurchases(g) || !validHouse(l,g.cfg,in.catalogSize()) ||
       !validHistory(l,g) || !daily::plausible(g,l)) return {};
    if(!in.parallelRecords) ArchiveAccess::resumeCalendar(l);
    l.setInvestment(g.receipt.total,g.upgrade.spentCents);
    return snapshot;
}

namespace fs=std::filesystem;
using Path=fs::path;

std::FILE* openFile(const Path& path,bool writing)
{
#ifdef _WIN32
    std::FILE* file=nullptr;
    return _wfopen_s(&file,path.c_str(),writing?L"wb":L"rb")==0?file:nullptr;
#else
    return std::fopen(path.c_str(),writing?"wb":"rb");
#endif
}
// A missing file is a successful observation. A lock, size limit or failed
// read is not: never select an older backup on those grounds.
bool readImage(const Path& path,std::optional<Bytes>& image,std::size_t limit=maxBytes)
{
    image.reset();
    std::error_code error;
    const auto size=fs::file_size(path,error);
    if(error) return error==std::errc::no_such_file_or_directory;
    if(size>limit) return false;
    auto* file=openFile(path,false);
    if(!file) return false;
    Bytes bytes(static_cast<std::size_t>(size));
    const bool complete=(bytes.empty() || std::fread(bytes.data(),1,bytes.size(),file)==bytes.size()) &&
        std::fgetc(file)==EOF && !std::ferror(file);
    if(std::fclose(file)!=0 || !complete) return false;
    image=std::move(bytes);
    return true;
}
Bytes readFile(const Path& path)
{
    std::optional<Bytes> data;
    return readImage(path,data) && data?std::move(*data):Bytes{};
}

bool matchesFile(const Path& path,const Bytes* expected)
{
    std::optional<Bytes> data;
    return readImage(path,data,expected?expected->size():0) && (expected?data==*expected:!data);
}

bool newerFormat(Bytes& bytes)
{
    Stream<true> in{bytes};
    unsigned id=0,format=0;
    in(id,format);
    if(!in.ok || id!=magic) return false;
    if(format==titleVersion)
    {
        in.offset=header;
        in(format);
    }
    return in.ok && format>meterVersion;
}

// Save and rename share the staging names. Acquire the slot exclusively
// across processes, and never wait for another writer on the game thread.
auto lockSlot(const Path& dest)
{
    const Path lock=Path(dest).concat(L".lock");
    std::FILE* file=nullptr;
#ifdef _WIN32
    // Delete on close, including process exit.
    _wfopen_s(&file,lock.c_str(),L"wbxD");
    auto release=[](std::FILE* f){ std::fclose(f); };
#else
    file=std::fopen(lock.c_str(),"wbx");
    auto release=[lock](std::FILE* f){ std::fclose(f); std::remove(lock.c_str()); };
#endif
    return std::unique_ptr<std::FILE,decltype(release)>(file,release);
}

bool publish(const Path& temp,const Path& dest,bool replace)
{
    std::error_code error;
    if(replace)
    {
        fs::rename(temp,dest,error);
        return !error;
    }
    // An empty slot must stay create-only even after the last check.
#ifdef _WIN32
    return _wrename(temp.c_str(),dest.c_str())==0;
#else
    fs::create_hard_link(temp,dest,error);
    if(error) return false;
    fs::remove(temp,error);
    return true;
#endif
}

// Write and verify a sibling first. A failed write, flush, readback or
// rename leaves the last good destination intact, including its backup.
bool stageFile(const Path& temp,const Bytes& data)
{
    auto* file=openFile(temp,true);
    if(!file) return false;
    bool ok=(data.empty() || std::fwrite(data.data(),1,data.size(),file)==data.size()) && std::fflush(file)==0;
#ifdef _WIN32
    if(ok) ok=_commit(_fileno(file))==0;
#endif
    if(std::fclose(file)!=0) ok=false;
    if(ok && matchesFile(temp,&data)) return true;
    std::error_code error;
    fs::remove(temp,error);
    return false;
}

// The caller holds the slot lock. Recheck the file after the slow flush.
bool replaceChecked(const Path& dest,const Bytes* expected,const Bytes& next)
{
    const Path temp=Path(dest).concat(L".tmp");
    if(!stageFile(temp,next)) return false;
    if(matchesFile(dest,expected) && publish(temp,dest,expected!=nullptr)) return true;
    std::error_code error;
    fs::remove(temp,error);
    return false;
}

// Windows' ordinary rename refuses to replace even a delete-sharing
// reader's file. Keep that reader on the old image, while publishing the
// displaced primary under the backup name. Explicitly require delete
// sharing first so an exclusive reader still forces the normal rollback.
bool publishBackup(const Path& pending,const Path& backup,bool replace)
{
#ifdef _WIN32
    if(replace)
    {
        // UE targets an older NTDDI than the standalone test. The Win32
        // class number is stable even when the SDK hides the RS1 names.
        constexpr auto renameEx=static_cast<FILE_INFO_BY_HANDLE_CLASS>(22);
#if NTDDI_VERSION >= NTDDI_WIN10_RS1
        static_assert(renameEx==FileRenameInfoEx);
#endif
        std::error_code error;
        const auto name=fs::absolute(backup,error).native();
        if(error) return false;
        const auto bytes=name.size()*sizeof(wchar_t);
        std::vector<unsigned char> storage(sizeof(FILE_RENAME_INFO)+bytes);
        auto* info=reinterpret_cast<FILE_RENAME_INFO*>(storage.data());
        info->Flags=FILE_RENAME_FLAG_REPLACE_IF_EXISTS|FILE_RENAME_FLAG_POSIX_SEMANTICS;
        info->FileNameLength=static_cast<DWORD>(bytes);
        std::memcpy(info->FileName,name.data(),bytes);
        const auto guard=CreateFileW(backup.c_str(),DELETE,FILE_SHARE_READ|FILE_SHARE_DELETE,
                                     nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(guard==INVALID_HANDLE_VALUE) return false;
        const auto source=CreateFileW(pending.c_str(),DELETE,FILE_SHARE_READ|FILE_SHARE_DELETE,
                                      nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        const bool ok=source!=INVALID_HANDLE_VALUE &&
            SetFileInformationByHandle(source,renameEx,info,static_cast<DWORD>(storage.size()));
        if(source!=INVALID_HANDLE_VALUE) CloseHandle(source);
        CloseHandle(guard);
        return ok;
    }
#endif
    return publish(pending,backup,replace);
}

// Keep the existing .bak untouched until the new primary is in place.
// The displaced primary stays on disk throughout, including on a failed
// rotation. Never reuse a pending copy left by an interrupted operation.
bool replaceAndRotate(const Path& temp,const Path& dest,const Path& backup,
                      const Bytes& previous,const Bytes* recovery,const Bytes& next)
{
    const Path pending=Path(backup).concat(L".tmp");
    if(!matchesFile(pending,nullptr)) return false;
#ifdef _WIN32
    const auto attributes=GetFileAttributesW(dest.c_str());
    if(attributes==INVALID_FILE_ATTRIBUTES || (attributes&FILE_ATTRIBUTE_READONLY)) return false;
    // A short-lived reader can allow verification but still deny DELETE.
    // Retry only an unchanged rotation under our existing slot lock. A
    // partially completed rename belongs to the recovery path below.
    bool swapped=false;
    for(unsigned attempt=0;;++attempt)
    {
        swapped=ReplaceFileW(dest.c_str(),temp.c_str(),pending.c_str(),0,nullptr,nullptr)!=0;
        if(swapped) break;
        const auto failure=GetLastError();
        if(attempt==4 || (failure!=ERROR_SHARING_VIOLATION && failure!=ERROR_LOCK_VIOLATION)) break;
        ::Sleep(2u<<attempt);
        if(!matchesFile(pending,nullptr) || !matchesFile(temp,&next) ||
           !matchesFile(backup,recovery) || !matchesFile(dest,&previous)) break;
    }
#else
    std::error_code error;
    fs::create_hard_link(dest,pending,error);
    if(error) return false;
    const bool swapped=matchesFile(pending,&previous) && publish(temp,dest,true);
    if(!swapped && fs::equivalent(dest,pending,error)) fs::remove(pending,error);
#endif
    if(swapped && matchesFile(pending,&previous) && matchesFile(dest,&next) &&
       matchesFile(backup,recovery) && publishBackup(pending,backup,recovery!=nullptr)) return true;

    // ReplaceFileW can leave the old file under the pending name even on
    // failure. Restore by rename only, never by rewriting bytes on a full disk.
    // Leave the pending file intact if another writer took the primary.
    if(swapped && matchesFile(dest,&next)) publish(pending,dest,true);
    else if(matchesFile(dest,nullptr) && matchesFile(pending,&previous)) publish(pending,dest,false);
    return false;
}

#include "SolarDayHistory.inl"
#include "SolarLocalArchive.inl"
}

bool replaceProgress(const wchar_t* path,const Bytes& expected,const Bytes& next)
{
    if(!path || !*path || next.empty()) return false;
    const Path dest(path);
    std::error_code error;
    if(dest.has_parent_path()) fs::create_directories(dest.parent_path(),error);
    if(error) return false;
    const auto lock=lockSlot(dest);
    const Bytes* previous=expected.empty()?nullptr:&expected;
    if(!lock || !matchesFile(dest,previous)) return false;
    return expected==next || replaceChecked(dest,previous,next);
}

bool canSave(const Game& game,const Life& life)
{
    const auto phase=game.upgrade.phase;
    return within(game.cfg.city,0,weather::cityCount-1) && game.cfg.validMeter() && game.cfg.meterId==installedMeter(game) &&
        game.finished() && game.stage==Stage::Work && !game.editing && !game.environment.active && !game.replacement.active &&
        life.active && !life.isolated && (phase==UpgradePhase::Idle || phase==UpgradePhase::Done);
}
bool available(const wchar_t* path)
{
    if(!path || !*path) return false;
    auto data=readFile(Path(path));
    return bool(decode(data));
}
static bool describe(Bytes& data,Details& info)
{
    auto snapshot=decode(data);
    if(!snapshot) return false;
    const auto& b=snapshot->g.cfg;
    info={std::move(snapshot->title),snapshot->revision,b.count,b.watts()*b.count,snapshot->l.days+1,snapshot->l.total.pv};
    return true;
}
bool inspect(const wchar_t* path,Details& info,Bytes* source)
{
    if(source) source->clear();
    if(!path || !*path) return false;
    auto data=readFile(Path(path));
    if(!describe(data,info)) return false;
    if(source) *source=std::move(data);
    return true;
}
Selection inspectSlot(const wchar_t* path,const Selection& previous)
{
    if(!path || !*path) return {};
    std::optional<Bytes> main;
    if(!readImage(Path(path),main) || (main && newerFormat(*main))) return {};
    if(previous && !previous->backup && previous->source==main) return previous;
    auto slot=std::make_shared<Slot>();
    const bool rejected=previous && previous->backup && previous->other==main;
    if(!rejected && main && describe(*main,slot->info))
    {
        slot->source=std::move(*main);
        return slot;
    }
    auto copy=readFile(Path(path).concat(L".bak"));
    if(rejected && previous->source==copy) return previous;
    if(!describe(copy,slot->info)) return {};
    slot->backup=true;
    slot->other=std::move(main);
    slot->source=std::move(copy);
    return slot;
}
static Bytes readSelection(const wchar_t* path,const Selection& selected)
{
    std::optional<Bytes> data;
    if(!readImage(Path(path),data)) return {};
    if(selected && selected->backup)
    {
        if(data!=selected->other) return {};
        if(!readImage(Path(path).concat(L".bak"),data)) return {};
    }
    // Compare the entire selected version, including header, revision and
    // title. The caller adopts these very bytes, never a later re-open.
    if(selected && data!=selected->source) return {};
    return std::move(data).value_or(Bytes{});
}
bool currentSlot(const wchar_t* path,const Selection& selected)
{
    return path && *path && selected && !readSelection(path,selected).empty();
}
Selection confirmOverwrite(const wchar_t* path,const Selection& selected)
{
    if(!path || !*path || !selected) return {};
    if(selected->backup) return selected;
    auto target=std::make_shared<Slot>(*selected);
    if(!readImage(Path(path).concat(L".bak"),target->other) ||
       (target->other && newerFormat(*target->other))) return {};
    return target;
}
bool renameSlot(const wchar_t* path,unsigned revision,std::wstring_view title,const Selection& selected)
{
    if(!path || !*path || !validTitle(title)) return false;
    const Path dest(path);
    const auto lock=lockSlot(dest);
    if(!lock) return false;
    auto old=readFile(dest);
    if(selected && (selected->backup || old!=selected->source)) return false;
    const auto snapshot=decode(old);
    if(!snapshot || revision!=snapshot->revision) return false;
    if(snapshot->title==title) return true;
    auto data=titled(old,title);
    if(!decode(data)) return false;
    // Keep the last gameplay backup when only the title changed.
    const auto local=readLocal(localImage(dest,dest),old);
    if(!local.active(snapshot->g.cfg.city)) return replaceChecked(dest,&old,data);
    const Path temp=Path(dest).concat(L".tmp");
    if(!stageFile(temp,data)) return false;
    if(withLocal(dest,temp,data,local,dest,[&]{ return matchesFile(dest,&old) && publish(temp,dest,true); }))
        return true;
    std::error_code error;
    fs::remove(temp,error);
    return false;
}
bool save(const wchar_t* path,const Game& game,const Life& life,int award,std::wstring_view title)
{
    return save(path,game,life,award,title,confirmOverwrite(path,inspectSlot(path)));
}
bool save(const wchar_t* path,const Game& game,const Life& life,int award,std::wstring_view title,const Selection& target)
{
    if(!path || !*path || !canSave(game,life)) return false;
    // Trials are session-only. Save their accumulated Wh unchanged, with the
    // instantaneous readings the user will see once normal weather resumes.
    Bytes data;
    if(life.weatherHours()>0.)
    {
        auto normal=life;
        if(!normal.setWeatherTest(energy::Irradiance::Typical)) return false;
        data=encode(game,normal,award);
    }
    else data=encode(game,life,award);
    if(!title.empty()) data=titled(data,title);
    const auto verified=decode(data,game.cfg.legacyEquipment);
    if(!verified || verified->title!=title || verified->g.cfg.directStations!=game.cfg.directStations ||
       verified->g.cfg.originalSmallLot!=game.cfg.originalSmallLot || !life.currentBuild(game.cfg)) return false;
    const Path dest(path);
    std::error_code error;
    if(dest.has_parent_path()) fs::create_directories(dest.parent_path(),error);
    if(error) return false;
    const auto lock=lockSlot(dest);
    if(!lock) return false;
    const Path backup=Path(dest).concat(L".bak");
    // Map the selected bytes and their companion back to the two filenames.
    const Bytes* previous=target?&target->source:nullptr;
    const Bytes* recovery=target && target->other?&*target->other:nullptr;
    if(target && target->backup) std::swap(previous,recovery);
    const bool rotate=target && !target->backup;
    // Unknown or damaged data without a verified recovery copy is never
    // an empty slot. A stale selection must fail even for an identical save.
    if(!matchesFile(dest,previous) || !matchesFile(backup,recovery)) return false;
    const Local local=game.cfg.localWeather.active(game.cfg.city)?game.cfg.localWeather:Local{};
    if(rotate && *previous==data && readLocal(localImage(dest,dest),data)==local)
        return saveDays(dest,data,life);
    const Path temp=Path(dest).concat(L".tmp");
    if(!stageFile(temp,data)) return false;
    const Path retired=rotate?backup:dest;
    if(saveDays(dest,data,life) && withLocal(dest,temp,data,local,retired,[&]{
        return matchesFile(backup,recovery) && matchesFile(dest,previous) &&
            (rotate?replaceAndRotate(temp,dest,backup,*previous,recovery,data):
                    publish(temp,dest,previous!=nullptr));
    }))
    {
        if(rotate && recovery) retireDays(dest,*recovery,data,*previous);
        return true;
    }
    fs::remove(temp,error);
    return false;
}
// Old rooms may retain a grandfathered position. A new mount must clear
// the actual furniture, even when it differs from the original floor plan.
static bool validMovedMount(Build& b,const Life& home)
{
    if(!validLayout(b,false) || !validHouse(home,b,roomKinds)) return false;
    const auto at=b.unitAnchor();
    if(!Build::indoor(at.face)) return true;
    auto clear=[&](double offset)
    {
        return apartment::deviceFits(home.apps,home.items(),-1,
            at.face,at.u-b.house().front,at.v+offset,30.,49.);
    };
    for(int s=0;s<(b.luna()?2:b.stationCount());++s)
        if(!clear(b.stationOffset(s))) return false;
    return !b.hasACStore() || apartment::deviceFits(home.apps,home.items(),-1,
        at.face,at.u-b.house().front,at.v+b.acStoreOffset,30.,streamACClearance(b.acStore));
}

// Only an old paid installation rejected by the current clearance model
// reaches this search. Retain the mounting face, cable pins, panel poses,
// spacing of linked units and all invoice lines. A recorded move is itself
// a paid destination, so never overwrite that historical choice.
static void recoverEquipment(Game& g,const Life& home)
{
    const auto& original=g.cfg;
    if(!original.legacyEquipment || original.hasACStore() || original.maxSupportWarning() || original.park() || original.unitOK()) return;
    for(const auto& order:g.upgrade.history) if(order.relocated) return;
    const auto anchor=original.unitAnchor();
    const int stations=original.luna()?2:original.stationCount();
    double offsets[3]{},lengths[energy::maxPanels]{},trunks[4]{};
    for(int s=1;s<stations;++s) offsets[s]=original.stationOffset(s);
    for(int i=0;i<original.count;++i)
    {
        lengths[i]=original.route(i).cm;
        if(!original.groupedPV() && i<g.receipt.schedule.runs)
            lengths[i]=std::max(lengths[i],double(g.receipt.schedule.cutCm[i]));
    }
    if(original.groupedPV())
        for(int i=0;i<4;++i) if(original.branchCount(i)>1) trunks[i]=original.trunk(i).cm;
    int ac=original.legacyACHalfMetres(original.outletAnchor());
    for(int i=0;i<g.receipt.size;++i)
        if(g.receipt.rows[i].kind==Supply::AC && !g.receipt.rows[i].number) ac=std::max(ac,g.receipt.rows[i].amount);
    auto candidate=original;
    candidate.legacyEquipment=false;
    auto fits=[&](int du,int dv)
    {
        candidate.mount={anchor.face,anchor.u+du,anchor.v+dv};
        if(!candidate.unitOK() || candidate.legacyACHalfMetres(candidate.outletAnchor())>ac) return false;
        for(int s=1;s<stations;++s) if(candidate.stationOffset(s)!=offsets[s]) return false;
        for(int i=0;i<original.count;++i)
        {
            const auto lead=candidate.route(i);
            if(!lead.valid || !(lead.cm>0.) || lead.cm>lengths[i]+1.e-7) return false;
        }
        for(int i=0;i<4;++i) if(trunks[i]>0. && candidate.trunk(i).cm>trunks[i]+1.e-7) return false;
        return validMovedMount(candidate,home);
    };
    // Sample a local neighbourhood in increasing distance, then refine the
    // nearest feasible spot to centimetres. A failed search leaves the
    // original scene readable in compatibility mode without changing it.
    struct Shift { int u,v,distance; };
    std::vector<Shift> probes;
    for(int u=-225;u<=225;u+=5) for(int v=-225;v<=225;v+=5)
        if(const int d=u*u+v*v;d && d<=225*225) probes.push_back({u,v,d});
    std::sort(probes.begin(),probes.end(),[](Shift a,Shift b)
    {
        if(a.distance!=b.distance) return a.distance<b.distance;
        return a.u!=b.u?a.u<b.u:a.v<b.v;
    });
    for(const auto& p:probes)
    {
        if(!fits(p.u,p.v)) continue;
        auto best=p;
        for(int u=p.u-4;u<=p.u+4;++u) for(int v=p.v-4;v<=p.v+4;++v)
            if(const int d=u*u+v*v;d && d<best.distance && fits(u,v)) best={u,v,d};
        candidate.mount={anchor.face,anchor.u+best.u,anchor.v+best.v};
        candidate.equipmentAdjusted=true;
        g.cfg=std::move(candidate);
        return;
    }
}
static bool restore(Bytes& data,Game& game,Life& life,int& award,bool* adjustedAC,const Local& local={})
{
    auto snapshot=decode(data);
    if(!snapshot) return false;
    auto& g=snapshot->g;
    if(local.active(g.cfg.city)) g.cfg.localWeather=local;
    recoverEquipment(g,snapshot->l);
    bool moved=false;
    if(g.cfg.legacyEquipment && g.cfg.hasACStore())
    {
        // Try the closest legal slot on the same support first. The source
        // file, invoice, PV wiring and household state remain untouched.
        auto candidate=g.cfg;
        candidate.legacyEquipment=false;
        const int offset=g.cfg.acStoreOffset;
        const int toward=offset>0?-1:1;
        for(int d=1;d<=2*acrack::slots && !moved;++d)
        {
            for(int sign:{toward,-toward})
            {
                candidate.acStoreOffset=offset+sign*d*acrack::pitch;
                if(!candidate.acStoreOffset || std::abs(candidate.acStoreOffset)>acrack::pitch*acrack::slots) continue;
                if(candidate.dualHMS() && candidate.stationOffset(1)!=g.cfg.stationOffset(1)) continue;
                if(!validMovedMount(candidate,snapshot->l)) continue;
                g.cfg=std::move(candidate);
                for(auto& order:g.upgrade.history)
                    if(order.addAC() || order.extendAC()) order.acStoreOffset=g.cfg.acStoreOffset;
                moved=true;
                break;
            }
        }
    }
    g.step=Step::Finish;
    g.stage=Stage::Work;
    g.index=g.cfg.count;
    g.links=g.routeCount();
    g.linkedMask=(1ULL<<g.cfg.count)-1;
    g.rig.plan(g.cfg);
    g.rig.cursor=g.rig.size;
    g.bench.run=g.receipt.schedule.runs;
    if(g.paid) { g.boxes=4; g.opening=4.; g.freightT=1.; }
    g.original=g.cfg;
    if(g.upgrade.phase==UpgradePhase::Done)
    {
        g.upgrade.offer=g.upgrade.history.back();
        g.upgrade.links=g.upgrade.offer.connections();
    }
    if(g.upgrade.ready) g.refreshPanelOffer();
    auto scratch=g.meter;
    g.review.display(g.cfg,scratch);
    ArchiveAccess::restore(snapshot->l,g.cfg);
    // No writes to the running session until all validation and rebuilds
    // have succeeded. Career rewards are deliberately never granted here.
    game=std::move(g);
    life=std::move(snapshot->l);
    award=snapshot->award;
    if(adjustedAC) *adjustedAC=moved;
    return true;
}

struct Prepared
{
    Bytes source;
    Game game;
    Life life;
    int award=0;
    bool adjustedAC=false;
};

Preview prepare(Bytes source)
{
    auto staged=std::make_shared<Prepared>();
    if(!restore(source,staged->game,staged->life,staged->award,&staged->adjustedAC)) return {};
    staged->source=std::move(source);
    return staged;
}

bool load(const wchar_t* path,Game& game,Life& life,int& award,bool* adjustedAC,
          const Preview& preview,bool* reused,const Selection& selected)
{
    if(reused) *reused=false;
    if(!path || !*path) return false;
    auto data=readSelection(path,selected);
    if(data.empty()) return false;
    if(preview && preview->source!=data) return false;
    const Path image=selected && selected->backup?Path(path).concat(L".bak"):Path(path);
    const auto local=readLocal(localImage(Path(path),image),data);
    if(!preview)
    {
        if(!restore(data,game,life,award,adjustedAC,local)) return false;
        restoreDays(Path(path),data,life);
        return true;
    }
    game=preview->game;
    life=preview->life;
    // prepare() has only the portable bytes. Its geometry is for the city,
    // so rebuild the cached profiles with this slot's weather before use.
    if(local.active(game.cfg.city))
    {
        game.cfg.localWeather=game.original.localWeather=local;
        auto scratch=game.meter;
        game.review.display(game.cfg,scratch);
        ArchiveAccess::restore(life,game.cfg);
    }
    restoreDays(Path(path),data,life);
    award=preview->award;
    if(adjustedAC) *adjustedAC=preview->adjustedAC;
    if(reused) *reused=true;
    return true;
}

static bool clearMount(Build& trial,const Life& home,const MountChoice& choice,int paidAC)
{
    const Anchor at{choice.face,choice.u,choice.v};
    if(!retrofit::legalSwapPoint(trial,at) || (!trial.hasACStore() && choice.acOffset)) return false;
    trial.mount=at;
    trial.legacyEquipment=false;
    trial.acStoreOffset=choice.acOffset;
    if(paidAC && trial.legacyACHalfMetres(trial.outletAnchor())!=paidAC) return false;
    return validMovedMount(trial,home);
}
static int relocationLength(const Game& g)
{
    // Keep an itemised relocation and its AC cable charge internally
    // consistent. A confirmed proposal may not rewrite paid line items.
    for(const auto& order:g.upgrade.history) if(order.relocated && order.historicAC()) return order.acHalfMetres;
    return 0;
}

std::vector<MountChoice> mountChoices(const Game& game,const Life& life)
{
    const auto& b=game.cfg;
    std::vector<MountChoice> choices;
    if(!b.legacyEquipment || !life.currentBuild(b)) return choices;
    auto trial=b;
    const auto old=b.unitAnchor();
    const int paidAC=relocationLength(game);
    auto surface=[&](Face face)
    {
        if(face==Face::Facade && b.maxSupportWarning()) return;
        if(!retrofit::replacementSurface(b,face)) return;
        const auto bounds=retrofit::replacementBounds(b,face);
        const double edge=face==Face::Facade?40.:30.,low=bounds.lo+edge,high=bounds.hi-edge;
        const double side=bounds.side-49.;
        if(high<low || side<0.) return;
        const double u=face==old.face?std::clamp(old.u,low,high):(low+high)*.5;
        const double v=std::clamp(old.v,-side,side);
        auto test=[&](double x,double y)
        {
            if(x<low || x>high || std::abs(y)>side) return false;
            MountChoice p{face,x,y,b.acStoreOffset};
            if(!clearMount(trial,life,p,paidAC)) return false;
            choices.push_back(p);
            return true;
        };
        // First offer the same face and retain the distance between the
        // controller and its AC stand. Test nearby points before wider rings.
        if(test(u,v))return;
        for(int radius=20;radius<=std::max(high-low,2.*side)+20.;radius+=20)
            for(int t=-radius;t<=radius;t+=20)
                for(int sign:{-1,1})
                    if(test(u+t,v+radius*sign) || (std::abs(t)<radius && test(u+radius*sign,v+t)))return;
    };
    surface(old.face);
    for(Face f:{Face::Ground,Face::Terrace,Face::Facade,Face::Roof,Face::Rear,Face::EG,Face::OG})
        if(f!=old.face)surface(f);
    return choices;
}

bool confirmMount(Game& game,Life& life,const MountChoice& choice)
{
    if(!game.cfg.legacyEquipment || !life.currentBuild(game.cfg) ||
       choice.acOffset!=game.cfg.acStoreOffset) return false;
    auto candidate=std::make_unique<Game>(game);
    auto& b=candidate->cfg;
    if(!clearMount(b,life,choice,relocationLength(game))) return false;
    for(auto& order:candidate->upgrade.history) if(order.relocated)
    {
        order.targetFace=choice.face;
        order.targetU=choice.u;
        order.targetV=choice.v;
    }
    if(!validPurchases(*candidate)) return false;
    if(candidate->upgrade.phase==UpgradePhase::Done) candidate->upgrade.offer=candidate->upgrade.history.back();
    candidate->original=b;
    candidate->rig.plan(b);
    candidate->rig.cursor=candidate->rig.size;
    if(candidate->upgrade.ready) candidate->refreshPanelOffer();
    ArchiveAccess::restore(life,b);
    game=std::move(*candidate);
    return true;
}
}
}
