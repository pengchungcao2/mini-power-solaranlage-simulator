#pragma once

#include <algorithm>
#include <atomic>
#include <cmath>
#include <string_view>
#include "SolarStandby.h"

namespace solar::storagecycle
{
// Generated from public evidence and class estimates. These defaults do
// not authorize grid power or change the device's technical discharge cutoff.
struct BatteryDefaults
{
    std::string_view key;
    int reservePct,dcIn,dcOut;
};
inline constexpr BatteryDefaults batteryDefaults[]={
#include "SolarBatteryDefaults.inl"
};
constexpr BatteryDefaults defaultsFor(std::string_view key)
{
    key=standby::trialBase(key);
    for(const auto& item:batteryDefaults) if(item.key==key && item.reservePct>=0) return item;
    return {"",10,0,0};
}
struct Record
{
    std::string_view id;
    double ac, low, pv, delivered;
    double pvLowW=0.,pvLow=0.; // paired PV -> cells -> AC test, below 800 W
    double pvCycle(double watts) const
    {
        if(pvLowW<=0. || watts>=800.) return pv;
        if(watts<=pvLowW) return pvLow;
        // Interpolate the input watts required for a given AC output.
        // This is a fixed loss plus a proportional loss between the two
        // readings. Above the last test point do not extrapolate gains.
        const double f=(watts-pvLowW)/(800.-pvLowW);
        return watts/((1.-f)*(pvLowW/pvLow)+f*(800./pv));
    }
};
// SMARTzone MS-A2 Dual, 10% -> 100%, grid charge and mixed/500 W draw.
// No paired load curve is known. Keep measured throughput for both anchors.
inline constexpr double msa2PairTrip=3930./4590.;
inline constexpr Record msa2Pair={"msa2",msa2PairTrip,msa2PairTrip,0.,3930./4480.};
inline constexpr Record records[]={
#include "SolarStorageData.inl"
};
// SMARTzone T27 tested AB2000, not AB2000X. Only the 400 W AC round
// trip is documented. Retain the family's estimated PV path and output
// share because the reported duration cannot establish usable capacity.
inline constexpr Record hyperAB2000={"hallhyper2000",.7923,.7923,.92,.882};
constexpr const Record* find(std::string_view id)
{
    if(id=="hallhyper2000") return &hyperAB2000;
    id=standby::trialBase(id);
    for(const auto& r:records) if(id==r.id) return &r;
    return nullptr;
}

// Session setting. ArraySpec captures the choice so that switching it also
// invalidates the annual cache, without adding anything to a save file.
inline std::atomic<bool> useTemperature{true};
inline void setTemperatureEnabled(bool on) { useTemperature.store(on); }
inline bool temperatureEnabled() { return useTemperature.load(); }
// Session switch for a before and after comparison. Captured by the profile
// like the temperature choice, never written to a save.
inline std::atomic<bool> useOwnDraw{true};
inline void setOwnDrawEnabled(bool on) { useOwnDraw.store(on); }
inline bool ownDrawEnabled() { return useOwnDraw.load(); }

enum class Path { DirectPV, AC };
struct Profile
{
    const Record* device[3]{};
    double share[3]{};
    int count=0,column=9;
    Path path=Path::DirectPV;
    bool thermal=false,indoor=false;
    double roomC=20.;
    // A lab unit can have cell data without a calibrated conversion record.
    // LabModel::key has static storage. No profile is written to a save.
    std::string_view thermalOnly{};
    // Own consumption of everything installed, W. Awake while switched on
    // without a flow, of which awakeGridW comes from the socket. Rest is
    // the draw at the floor. See SolarStandby.h.
    double awakeW=0.,awakeGridW=0.,restW=0.;
    // External PV port only. Never include a battery's own AC port twice.
    double nightW=0.;
    double inverterIdleW(double generation) const { return generation<=0.?nightW:0.; }
    // On the mixed Power Dock only the 4 Pro is wired to the modules.
    // Use the AE111's AC curve for its share of the common stock.
    bool acPeer=false;
    // A grid charge changes the input converter, never the cell-to-house
    // path. In particular a mixed dock keeps the remote head AC-coupled.
    bool gridInput=false;
    double chargeCeiling=1.e12,dischargeCeiling=1.e12;
    struct DockHead
    {
        double wh=0.,acW=0.,dcW=0.,awake=0.;
        bool operator==(const DockHead&) const = default;
    } dock[3]{};
    int parallelAC=1; // One AC bus and SOC, identical controllers sharing load.
    // PV surplus and clipped power are recorded in AC-equivalent W. This
    // is only the inverter part already charged by the production model.
    double pvInverter=1.;
    double reserveShare=.10;
    bool docked() const { return dock[0].wh>0.; }
    double dockWh() const { return dock[0].wh+dock[1].wh+dock[2].wh; }
    double nextDockEdge(double stored,double reserve=.1) const
    {
        double edge=reserve*dockWh();
        for(int i=0;i<count;++i)
        {
            edge+=(1.-reserve)*dock[i].wh;
            if(stored<edge-1.e-6) break;
        }
        return edge;
    }
    Path pathFor(int i) const { return i==1 && acPeer?Path::AC:path; }
    double awakeBatteryW() const { return awakeW-awakeGridW; }
    bool operator==(const Profile&) const = default;
};
constexpr const Record* installed(int unit)
{
    switch(unit)
    {
        case 2: return find("sb3pro");
        case 3: return find("sf800pro2");
        case 4: return find("sb4pro");
        case 5: return find("hb4020x");
        case 6: return find("hb4020ac");
        case 7: return find("streamultra");
        case 16: return find("stream5000");
        case 22: return find("sxt500");
        case 23: return find("sf2400pro");
        case 24: return find("sxt500pro");
        case 30: return find("sbmax");
        default: return nullptr; // Includes high voltage / rack equipment.
    }
}
// A profile without a cycle record still carries what the unit takes for itself.
template<class B> inline Profile ownDraw(const B& b,bool enabled=ownDrawEnabled())
{
    Profile p;
    if(!enabled) return p;
    const auto add=[&p](const standby::Draw* d,int units=1){
        if(!d || units<=0) return;
        p.awakeW+=units*d->awakeW;
        p.awakeGridW+=units*d->gridW();
        p.restW+=units*d->restW;
    };
    if(b.hasACStore())
    {
        add(standby::find(standby::acKey(b.acStore)));
        if(b.packs>0 && b.packs<=b.stationPackCapacity(0,b.pack)) add(standby::forPack(b.pack),b.packs);
    }
    else if(const auto* model=b.labModel())
    {
        if(standby::pairedMSA2(b)) { add(&standby::msa2Pair); return p; }
        add(standby::find(model->key));
        add(standby::trialExpansion(model->key));
        if(b.packs>0 && b.packs<=b.stationPackCapacity(0,b.pack)) add(standby::forPack(b.pack),b.packs);
    }
    else for(int s=0;s<b.stationCount();++s)
    {
        if(b.stationWh(s)<=0) continue;
        add(standby::forUnit(b.stationUnit(s)));
        add(standby::forPack(b.stationPack(s)),b.stationPacks(s));
    }
    return p;
}
template<class B> inline Profile forBuild(const B& b)
{
    const auto wh=b.storage();
    if(wh<=0) return {};
    Profile own=ownDraw(b);
    const auto* host=b.labModel();
    const auto hostKey=b.hasACStore()?standby::acKey(b.acStore):
        host?std::string_view(host->key):standby::unitId(b.unit);
    own.reserveShare=defaultsFor(hostKey).reservePct*.01;
    Profile p=own;
    if(b.hasACStore())
    {
        const auto key=standby::acKey(b.acStore);
        p.device[0]=find(key);
        if(!p.device[0]) return own;
        p.parallelAC=standby::streamHeads(key);
        p.path=Path::AC;
        p.count=1;
        p.share[0]=1.;
    }
    else if(const auto* model=b.labModel())
    {
        p.path=model->coupling==1?Path::AC:Path::DirectPV;
        p.parallelAC=standby::streamHeads(model->key);
        p.device[0]=standby::pairedMSA2(b)?&msa2Pair:model->coupling==2?nullptr:find(model->key);
        if(p.device[0])
        {
            p.count=1;
            p.share[0]=1.;
        }
        else p.thermalOnly=model->key;
    }
    else
    {
        // The simulation already has one shared SOC. Expansion Wh follow
        // their host. Split a multi-head load in proportion to installed Wh.
        p.acPeer=b.maxDocked();
        for(int s=0;s<b.stationCount();++s)
        {
            const int part=b.stationWh(s);
            if(part<=0) continue;
            const auto* r=installed(b.stationUnit(s));
            if(!r || p.count>=3) return own;
            if(b.powerDock())
            {
                auto& head=p.dock[p.count];
                head.wh=part;
                head.acW=b.dockStationW(s);
                head.dcW=b.stationUnit(s)==4?2500.:b.stationUnit(s)==2?
                    (b.stationPack(s)==1 && b.stationPacks(s)>0?3600.:1800.):0.;
                if(own.awakeW>0.)
                {
                    if(const auto* d=standby::forUnit(b.stationUnit(s))) head.awake+=d->awakeW;
                    if(const auto* d=standby::forPack(b.stationPack(s))) head.awake+=b.stationPacks(s)*d->awakeW;
                }
            }
            if(!r->pv) p.path=Path::AC;
            p.device[p.count]=r;
            p.share[p.count++]=double(part)/wh;
        }
    }
    if(p.count>1)
    {
        p.reserveShare=0.;
        for(int i=0;i<p.count;++i)
            p.reserveShare+=p.share[i]*defaultsFor(p.device[i]->id).reservePct*.01;
    }
    if((!p.count || !p.device[0]) && p.thermalOnly.empty()) return own;
    if(!b.hasACStore() && b.unit<12 && !b.packs && !b.paired())
        p.column=b.unit==2?1:b.unit==4?5:(b.unit==5 || b.unit==6)?7:3;
    using FaceType=decltype(b.unitAnchor().face);
    const auto face=b.unitAnchor().face;
    p.indoor=face==FaceType::EG || face==FaceType::OG;
    p.thermal=temperatureEnabled();
    return p;
}

inline double interpolate(double t,double a,double b,double low,double high)
{
    return low+(high-low)*std::clamp((t-a)/(b-a),0.,1.);
}
// The comparison label shows the nominal cycle of each unit. Actual
// discharges use the power at that head, including in multi-unit setups.
inline double nominalCycle(const Profile& p)
{
    double result=0.;
    for(int i=0;i<p.count;++i)
    {
        const auto& r=*p.device[i];
        result+=p.share[i]*(p.pathFor(i)==Path::DirectPV && r.pv>0.?r.pv:r.ac);
    }
    return result;
}
// Tweakers tested both legs at 200/500 W and full-rate charging
// with 200 W discharge on the same AC units. Keep the cross-source
// nominal cycle at 800 W. The two constant-output measurements constrain
// the discharge leg, the paired cycles determine the remaining inlet loss.
// https://tweakers.net/reviews/15692/hoymiles-hibattery-4020-x-nul-op-de-meter-maar-matig-rendement.html
struct ACMeasure
{
    double paired200=0.,paired500=0.,fastTo200=0.;
    double dischargeCycle(double watts,double nominal) const
    {
        const double w=std::clamp(watts,200.,800.),f=(w-200.)/600.;
        return w/((1.-f)*200./fastTo200+f*800./nominal);
    }
    double chargeRatio(double watts,double nominal) const
    {
        const auto half=paired500/dischargeCycle(500.,nominal);
        return watts<500.?interpolate(watts,200.,500.,paired200/fastTo200,half):
            interpolate(watts,500.,800.,half,1.);
    }
};
constexpr ACMeasure acMeasure(std::string_view id)
{
    if(id=="streamac5000") return {.515,.713,.653};
    if(id=="sf2400acplus") return {.704,.856,.830};
    if(id=="sbmaxac") return {.600,.793,.705};
    return {};
}
// For the remaining AC-only models the older 200..400 W band applies.
inline double roundTrip(const Profile& p,double demandW)
{
    double result=0.;
    for(int i=0;i<p.count;++i)
    {
        const auto& r=*p.device[i];
        const double w=demandW*p.share[i]/p.parallelAC;
        const auto ac=acMeasure(r.id);
        result+=p.share[i]*(p.pathFor(i)==Path::DirectPV && r.pv>0.?r.pvCycle(w):
            ac.fastTo200?ac.dischargeCycle(w,r.ac):interpolate(w,400.,500.,r.low,r.ac));
    }
    return result;
}

struct Climate
{
    double chargeW,dischargeW;
    double leg=1.,heatW=0.;
};
#include "SolarStorageTemperature.inl"

struct Point
{
    double chargeW,dischargeW,inLeg,outLeg,floor;
    double captureW=1.e12; // upper bound for recovery of surplus DC
    double chargeShare=1.; // active fraction when dock rates already include cell headroom
};
// Own draw in a step without charge or discharge, W at the AC side. Above
// the floor the unit stays awake, at the floor it rests. Units that feed
// their electronics from the cells have to put that energy back later. It
// is metered where it is paid for, so the stored energy keeps its exact
// step boundaries and a run does not depend on how it is cut into steps.
inline double idleW(const Profile& p,bool atFloor)
{
    return atFloor?p.restW:p.awakeW;
}
// The equipment and ambient temperature stay fixed within a model
// hour. Only cache those terms. The low-load efficiency, heater and
// delivered power still respond to the individual minute.
struct SingleSetup
{
    Climate climate;
    double inLeg=1.,floor=0.,solarIn=1.;
};
inline SingleSetup prepareSingle(const Profile& p,double outdoorC,double inLimit,double outLimit)
{
    Climate climate{inLimit,outLimit};
    if(p.thermal)
    {
        const double t=p.indoor?p.roomC:outdoorC;
        if(p.count && p.gridInput)
        {
            Profile inlet=p;
            inlet.path=Path::AC;
            climate=limits(inlet,t,inLimit,outLimit);
        }
        else if(p.count) climate=limits(p,t,inLimit,outLimit);
        else if(!p.thermalOnly.empty()) climate=singleClimate(p.thermalOnly,p.path,t,inLimit,outLimit);
    }
    if(!p.count) return {climate};
    double normal=0.,peak=0.,delivered=0.,directCycle=0.;
    for(int i=0;i<p.count;++i)
    {
        const auto& r=*p.device[i];
        const bool direct=p.pathFor(i)==Path::DirectPV && r.pv>0.;
        if(direct) directCycle+=p.share[i]*r.pv;
        normal+=p.share[i]*(direct?r.pv:r.ac);
        peak+=p.share[i]*(direct?r.pv:std::max(r.ac,r.low));
        delivered+=p.share[i]*r.delivered;
    }
    // Split the cycle only once. In the absence of independent leg tests
    // use a symmetric split constrained by usable <= nominal and both
    // legs <= 1, including the MS-A2 whose low-load result exceeds normal.
    // The full-to-technical-floor AC yield is calibrated at normal load:
    // (1-floor)*normalOut = delivered. Policy reserves overlap this floor.
    // Where the full-to-empty energy and the remaining SOC were reported
    // together, constrain the split by that window. Otherwise applying a
    // reserve after a symmetric split can withhold the same energy twice.
    // These are normal grid measurements, never a configurable minimum,
    // a paired system, the user's reserve setting or an EPS-only result.
    double inferred=std::sqrt(normal);
    if(p.count==1 && p.device[0]!=&msa2Pair)
    {
        const auto id=p.device[0]->id;
        if(id=="hb4020x" || id=="hb1920ac" || id=="msa2" ||
            id=="venusa" || id=="venusd" || id=="venuse3" || id=="jupitercplus")
            inferred=delivered/.90;
    }
    const double normalOut=std::clamp(inferred,std::max(normal,delivered),normal/peak);
    const double inLeg=normal/normalOut;
    // Direct measurements start at DC and include the inverter on the
    // way out. Undo the upstream inverter term once, only for this share.
    // Keep the physical discharge curve, floor and grid inlet unchanged.
    // For estimated cycles the split can imply more cell Wh than the
    // AC-equivalent surplus. Never credit more than the metered charge.
    double solarIn=inLeg;
    if(!p.gridInput && directCycle>0. && p.pvInverter>0. && p.pvInverter<1.)
        solarIn=std::min(1.,inLeg+directCycle*(1./p.pvInverter-1.)/normalOut);
    return {climate,inLeg,1.-delivered/normalOut,solarIn};
}
// Same cells and same inverter irrespective of the energy ledger. At
// nominal load, eta_grid_in / eta_pv_in = grid_cycle / pv_cycle. For
// explicitly paired, equal-power AC tests the remaining losses belong to
// the inlet at the measured charging power. A class estimate for a whole
// AC cycle is not a measurement of a second, less efficient inverter.
inline double gridInlet(const Profile& p,double watts,double solarIn)
{
    if(!p.gridInput || p.path==Path::AC || !p.count) return solarIn;
    double gridCycle=0.,solarCycle=0.;
    for(int i=0;i<p.count;++i)
    {
        const auto& r=*p.device[i];
        double grid=r.ac,solar=r.ac;
        if(p.pathFor(i)==Path::DirectPV && r.pv>0.)
        {
            solar=r.pv;
            // Measured whole cycles, storage-roundtrip.csv and lab-evidence.json.
            const double w=watts*p.share[i];
            if(r.id=="hb4020x")
            {
                grid=w<=500.?interpolate(w,200.,500.,.503,.807):interpolate(w,500.,800.,.807,.858);
                // Tweakers measured 80% for full-rate charging followed by
                // a 200 W discharge on the single head. Use its simulated
                // charge ceiling (2 kW), not the chart's generic 3.5 kW.
                if(w>800. && p.column==7) grid=interpolate(w,800.,2000.,.858,.800);
            }
            else if(r.id=="sf2400pro")
            {
                grid=interpolate(w,250.,800.,r.low,r.ac);
                solar=r.pvCycle(std::clamp(w,250.,800.));
            }
        }
        gridCycle+=p.share[i]*grid;
        solarCycle+=p.share[i]*solar;
    }
    return solarCycle>0.?std::min(1.,solarIn*gridCycle/solarCycle):solarIn;
}
inline Point singlePrepared(const Profile& p,const SingleSetup& base,double legacyLeg,
    double outLimit,double surplusW,double demandW)
{
    const auto& climate=base.climate;
    const double inLeg=base.inLeg;
    const double input=std::max(0.,std::min(surplusW,climate.chargeW));
    const double output=std::max(0.,std::min(demandW,climate.dischargeW));
    // Without a cycle record the generic leg holds from a quarter of the
    // discharge limit upwards. Below, the fixed draw takes a growing share.
    if(!p.count) return {input,output,legacyLeg*climate.leg,
        standby::smallLoadLeg(legacyLeg,p.awakeW,output,standby::rackFloorShare*outLimit)*climate.leg,0.};

    // Below the lowest test point the fixed draw of the electronics takes a
    // growing share of what leaves the cells.
    const double floorW=p.count==1 && p.path==Path::DirectPV && p.device[0]->pvLowW>0.?
        p.device[0]->pvLowW:standby::testFloorW*p.parallelAC;
    const double outLeg=standby::smallLoadLeg(roundTrip(p,output)/inLeg,p.awakeW,output,floorW);
    // Heater consumption belongs to the available charging supply. If there
    // is not enough surplus to sustain it, defer charging, never import silently.
    const bool charging=input>climate.heatW;
    const double net=charging?1.-climate.heatW/input:1.;
    double chargeLeg=p.gridInput?gridInlet(p,input,inLeg):base.solarIn;
    // A standalone AC store has the same physical inlet for both sources.
    if(p.count==1 && p.path==Path::AC)
    {
        const auto& r=*p.device[0];
        const auto ac=acMeasure(r.id);
        if(ac.fastTo200) chargeLeg*=ac.chargeRatio(input/p.parallelAC,r.ac);
    }
    return {charging?input:0.,output,chargeLeg*climate.leg*net,outLeg*climate.leg,base.floor};
}
inline Point singlePath(const Profile& p,double outdoorC,double legacyLeg,
    double inLimit,double outLimit,double surplusW,double demandW)
{
    return singlePrepared(p,prepareSingle(p,outdoorC,inLimit,outLimit),legacyLeg,outLimit,surplusW,demandW);
}
// The existing save contains one stock. Approximate the split by filling
// the heads in order. Discharge in proportion to the estimated cell Wh
// above reserve. Reassign a shortfall only to heads with remaining power.
// Sequential charging was observed with two 3 Pro units, not an AE111:
// https://basic-tutorials.de/tests/technik-gadgets/anker-solix-powerdock/
struct DockRequest
{
    double stored=-1.; // physical Wh, or -1 for a limit/efficiency query
    double extra=0.;   // clipped DC: can never cross an AC interconnect
    double hours=0.;   // zero for instantaneous power, positive for a replay slot
    double cellBudget=1.e12,occupiedW=0.;
    double reserve=.1;
    // During a chronological AC tariff replay the measured balance of
    // each head survives the next step. A single shared archive stock or
    // a forecast without that history keeps the sequential approximation.
    const double* usableWh=nullptr;
    double* addedW=nullptr;
    double* takenW=nullptr;
};
inline Point dispatch(const Profile& p,double outdoorC,double legacyLeg,
    double inLimit,double outLimit,double surplusW,double demandW,DockRequest state={})
{
    demandW=std::min(demandW,p.dischargeCeiling);
    if(!p.docked()) return singlePath(p,outdoorC,legacyLeg,inLimit,outLimit,std::min(surplusW,p.chargeCeiling),demandW);
    Point result{0.,0.,1.,1.,0.,0.};
    const double wanted=std::max(0.,std::min(demandW,outLimit));
    const bool grid=p.gridInput || p.path==Path::AC;
    double clipped=grid?0.:std::max(0.,std::min(state.extra,surplusW));
    double rest=std::max(0.,surplusW-clipped),budget=state.cellBudget,occupied=state.occupiedW;
    // Reserve belongs to each battery. The new head's reserve must
    // not consume any of the original head's usable DC charging space.
    const double reserve=state.reserve*p.dockWh();
    double stock[3]{},remaining[3]{},sent[3]{},cellIn=0.,cellOut=0.,base=reserve;
    bool next=false;
    Profile head[3];
    for(int i=0;i<p.count;++i)
    {
        const auto& d=p.dock[i];
        auto& one=head[i];
        one.count=1;
        one.device[0]=p.device[i];
        one.share[0]=1.;
        one.path=p.pathFor(i);
        one.gridInput=p.gridInput;
        one.pvInverter=p.pvInverter;
        one.thermal=p.thermal;
        one.indoor=p.indoor;
        one.roomC=p.roomC;
        one.awakeW=d.awake;
        const double usable=d.wh*(1.-state.reserve);
        const double stored=state.usableWh?state.reserve*d.wh+state.usableWh[i]:
            std::min(reserve,std::max(0.,state.stored))*p.share[i]+std::clamp(state.stored-base,0.,usable);
        base+=usable;
        const double limit=grid || one.path==Path::AC?d.acW:d.dcW;
        // A head without modules sees the surplus AC left by the home
        // and the local DC charger. No new inverter ceiling is assumed.
        const bool remote=!grid && d.dcW==0.;
        const double source=remote?std::min(rest,800.):rest+clipped;
        const auto point=singlePath(one,outdoorC,legacyLeg,limit,d.acW,source+occupied,d.acW);
        if(!next)
        {
            result.inLeg=point.inLeg;
            result.outLeg=point.outLeg;
            next=stored<d.wh-1.e-6;
        }
        result.floor+=p.share[i]*point.floor;
        const double room=state.hours>0.?(d.wh-stored)/state.hours:1.e12;
        const double free=std::max(0.,point.chargeW-occupied);
        occupied=std::max(0.,occupied-point.chargeW);
        const double rate=std::max(0.,std::min({free,source,
            std::min(p.chargeCeiling,inLimit+(remote?800.:0.))-result.chargeW}));
        const double input=std::max(0.,std::min({rate,room/point.inLeg,budget/point.inLeg}));
        if(input>0. && stored<d.wh-1.e-6)
        {
            if(result.chargeW<=0.) result.chargeShare=input/rate;
            else if(result.chargeShare<1.)
            {
                // Once the earlier heads have stopped, this head alone can
                // use its whole path. Convert the unused input to idle time
                // at that rate. Parallel charging must not count twice.
                const double alone=remote?std::min(800.,std::max(0.,surplusW-state.extra)):surplusW;
                const auto tail=singlePath(one,outdoorC,legacyLeg,limit,d.acW,alone,0.);
                const double last=std::min({tail.chargeW,p.chargeCeiling,inLimit+(remote?800.:0.)});
                result.chargeShare=std::max(result.chargeShare,1.-(rate-input)/std::max(rate,last));
            }
            // A full head stops capturing DC partway through this interval.
            const double dc=remote?0.:std::min(clipped,rate)*(input/rate);
            clipped-=dc;
            rest=std::max(0.,rest-(input-dc));
            result.captureW+=dc;
            result.chargeW+=input;
            cellIn+=input*point.inLeg;
            if(state.addedW) state.addedW[i]=input*point.inLeg;
            budget-=input*point.inLeg;
        }
        stock[i]=state.stored<0.?d.wh:std::max(0.,stored-std::max(state.reserve,point.floor)*d.wh);
        if(stock[i]<1.e-6) stock[i]=0.;
        remaining[i]=point.dischargeW;
    }
    for(int pass=0;pass<p.count && result.dischargeW<wanted;++pass)
    {
        double active=0.;
        for(int i=0;i<p.count;++i) if(remaining[i]>0.) active+=stock[i];
        if(active<=0.) break;
        const double need=wanted-result.dischargeW;
        for(int i=0;i<p.count;++i)
        {
            const double w=std::min(remaining[i],need*stock[i]/active);
            remaining[i]-=w;
            sent[i]+=w;
            result.dischargeW+=w;
        }
    }
    for(int i=0;i<p.count;++i) if(sent[i]>0.)
    {
        const auto outlet=singlePath(head[i],outdoorC,legacyLeg,0.,p.dock[i].acW,0.,sent[i]);
        if(state.usableWh && state.hours>0.)
        {
            const double deliver=std::min(sent[i],stock[i]*outlet.outLeg/state.hours);
            result.dischargeW-=sent[i]-deliver;
            sent[i]=deliver;
        }
        if(state.takenW) state.takenW[i]=sent[i]/outlet.outLeg;
        cellOut+=sent[i]/outlet.outLeg;
    }
    if(result.chargeW>0.) result.inLeg=cellIn/result.chargeW;
    if(cellOut>0.) result.outLeg=result.dischargeW/cellOut;
    return result;
}
// AC out per Wh taken from the cells at a steady output, 20 °C. For the
// data sheet view: 50, 100, 200 and 800 W show how the fixed draw weighs.
inline double outputLeg(const Profile& p,double outputW,double legacyLeg=.95)
{
    if(outputW<=0.) return 0.;
    Profile calm=p;
    calm.thermal=false;
    return dispatch(calm,20.,legacyLeg,0.,outputW,0.,outputW).outLeg;
}
// Hours a year in each state are counted by the caller. This is the plain
// arithmetic for a table: kWh a year for a draw in W over the given hours.
constexpr double yearKWh(double watts,double hours=8760.) { return watts*hours*.001; }
}
