#pragma once

// Plain C++ shared by the UE runtime and the native, engine-independent tests.
// Coordinates in cm. The simulated building faces -X. The ridge runs along Y.
#include <algorithm>
#include <cmath>
#include "SolarEnergy.h"
#include "SolarPeakScan.h"
#include "SolarPacking.h"
#include "SolarLabModels.h"
#include "SolarEfficiency.h"
#include "SolarMeterChoice.h"
#include "SolarUpgrade.h"
#include "SolarPowerSetting.h"
#include "SolarDesign.h"

namespace solar
{
constexpr double rad = 0.017453292519943295;
constexpr int rungCount = 13;
constexpr double eaves = 330.0;
constexpr double ladderY = -515.0;
constexpr double liftY = 513.0;

constexpr int panelCount=4, deviceCount=32;
// Append only. Existing projects store the numeric device id.
// Indices 0–3 retain the old equipment IDs for existing presets.
constexpr int batteryWh[deviceCount]={0,0,2688,1920,5024,4020,4020,1920,0,0,0,0,10000,10000,10000,10000,5024,
                                     0,0,0,0,13800,5024,2400,5024,0,0,6900,13800,20700,7000,0};
static_assert(hms400==31 && batteryWh[hms400]==0 && deviceCount<=32);
static_assert(batteryWh[solarbankMaxUnit]==7000 && storagePacks[bp7000Pack].wh==7000);

// Huawei FusionSolar DE, SUN2000-5..12K-MAP0 and LUNA2000-7/14/21-S1.
// European weighted efficiency, not peak. Prices and SKUs follow lab-catalog.json.
namespace mapSeries
{
    constexpr int first=26, models=5;
    struct Inverter { int kw,pv,discharge; double efficiency; int cents,sku; };
    inline constexpr Inverter model[models]={
        {5,9000,5500,97.5,77900,13040},{6,11000,6600,97.7,89900,13041},
        {8,14600,8800,98.,94900,13033},{10,18000,11000,98.1,111900,13022},
        {12,22000,12000,98.2,122900,13023}
    };
    inline constexpr int storageCents[]={0,334900,569900,804900};
    inline constexpr int storageSKU[]={0,13216,13241,13262};
    constexpr bool has(int unit) { return unit>=first && unit<first+4; }
    constexpr int recommend(int wp)
    {
        for(int i=0;i<models-1;++i) if(wp<=model[i].kw*1500) return i;
        return models-1;
    }
}
enum class Step
{
    Select, Guard, Ladder, Climb, Frame, Assembly, Bolts, Call, Rising, Receive,
    Carry, Align, Clamp, WallAnchor, Brace, Battery, Unit, Link, Check, Monitor, Manage, Finish
};
enum class Fault { Shade, Offline, Heat, Trip };
enum class Policy { Self, Reserve, Direct };
enum class Result { Ok, OutOfReach, NeedDriver, HandsFree, Adjust, Wrong, Inactive };

// Enclosure dimensions in cm, in the same W/H/D frame as the 500 series
// showroom. Connector centres are visual estimates from the manual, §3.5.
struct Sun500
{
    static constexpr int id=22,pro=24,pack=6;
    static constexpr bool supports(int model) { return model==id || model==pro; }
    static constexpr double width=53.6,height=30.7,depth=37.9,packHeight=24.2,packDepth=31.4;
    static constexpr double shelf=14.,base=shelf+1.65;
    // Manual §5.4.1: the eight sockets form four staggered rows at the rear.
    static constexpr double gridX=depth*.5-3.3,gridY=width*.5+1.3,gridZ=7.1;
    static constexpr double pvSide=-width*.5-1.2,poleX=.9,poleZ=1.4;
    static constexpr double row(int pin) { return height-4.5-5.9*pin; }
    // Preserve the measured service lead and the existing four floor clips.
    static constexpr double serviceSide=-27.5,serviceZ=24.;
    static constexpr double clipX(int pin) { return 5.25-3.5*pin; }
    static constexpr double packOffset=(packDepth-depth)*.5;
};
struct Flow2400
{
    static constexpr int id=23,pack=7;
    static constexpr double width=32.6,height=29.4,depth=25.1,packHeight=28.3,packDepth=25.7;
    static constexpr double shelf=18.,base=shelf+1.65;
    static constexpr double pvSide=19.4,pvX=5.85,gridX=6.18,gridY=-18.1,gridZ=19.17;
    static constexpr double pvZ(int pin) { return height*(.868-.116*pin); }
    static constexpr double packOffset=-1.+(packDepth-depth)*.5;
};
struct V
{
    double x = 0, y = 0, z = 0;
    V operator+(V b) const { return {x+b.x, y+b.y, z+b.z}; }
    V operator-(V b) const { return {x-b.x, y-b.y, z-b.z}; }
    V operator*(double k) const { return {x*k,y*k,z*k}; }
    double dot(V b) const { return x*b.x+y*b.y+z*b.z; }
    double size() const { return std::sqrt(dot(*this)); }
};

#include "SolarMaxDimensions.h"
namespace acrack
{
    inline constexpr int acTower=-2; // separate equipment, never a PV station
    inline constexpr double top=7.;
    inline constexpr double floorX=34.; // independent AC plinth in front of a facade
}

// Physical rise per installed battery in cm. Both the renderer and the
// placement checks use the pitch after the top connectors have nested.
constexpr double packPitch(int pack)
{
    // Installed rise in cm. AB2000L is 21.4 cm loose, including an
    // estimated 1.3 cm connector that nests in the module above.
    constexpr double heights[]={18.8,21.75,31.,20.1,27.5,51.9,Sun500::packHeight,Flow2400::packHeight,maxbank::pitch,19.4,20.2,45.7};
    static_assert(int(sizeof(heights)/sizeof(heights[0]))==storagePackCount);
    return pack>=0 && pack<storagePackCount?heights[pack]:0.;
}

enum class Hardware
{
    Strap, EndClamp, MidClamp, TileAdapter, FootPlate, BalconyRail,
    Hook, Arm, RearFrame, WallFrame, Anchor, Telescopic
};

struct Joint
{
    Hardware type=Hardware::Strap;
    V pos;       // centre of the socket or strap buckle
    V axis;      // tool approaches FROM this direction
    int side=0;
    int row=0;
    int other=-1;
    bool rear() const
    {
        return type==Hardware::RearFrame || type==Hardware::WallFrame;
    }
    bool edge() const { return type==Hardware::EndClamp || type==Hardware::MidClamp; }
};

struct Pose
{
    double up=0., across=0.;
    int yaw=0;
    // The original layout uses offsets from its preset slots. A retrofit
    // on another surface stores absolute X (wall Z) and Y on that surface.
    // Explicitly naming the original surface is the rotated aspect. Old
    // projects and same-face upgrades always used Park for those slots.
    Site site=Site::Park; // inherit the original installation surface
};

// Each anchor is a point on one real surface. Along the facade u is height,
// otherwise it is the horizontal X coordinate. v is always world Y in cm.
struct Anchor
{
    Face face=Face::Auto;
    double u=0., v=0.;
};
struct Bounds
{
    double lo=0., hi=0., side=0.;
    bool inside(Anchor p,double depth=0.,double width=0.) const
    {
        return p.u>=lo+depth && p.u<=hi-depth && std::abs(p.v)<=side-width;
    }
};
// Physical timber beds at the west side of a garden. The missing fourth
// bed at Y=-172 is the passage through to the unloading area.
namespace planter
{
constexpr double x=-495.,halfX=82.,halfY=114.5;
constexpr double rows[]={-488.,144.,460.};
inline bool hits(Anchor point,double row,double dx,double dy)
{
    return point.face==Face::Ground && std::abs(point.u-x)<halfX+dx && std::abs(point.v-row)<halfY+dy;
}
}
struct Opening
{
    double y=0., z=0., width=0., height=0.;
    bool door() const { return z<=height*.5; }
    double top() const { return z+height*.5+(door()?41.:6.); }
    double base() const { return z-height*.5-6.; }
    double halfWidth() const { return width*.5+(door()?15.:6.); }
};
struct Home
{
    static constexpr double baySpacing=287.;
    double front=0., back=0., halfWidth=0., left=0., right=0., edgeZ=0., slope=0.;
    // Roof houses keep their original bays at 11.80 m and above. On a
    // narrower frontage keep the entrance, lamp and ladder clear of the
    // corners, dropping the middle window only when it no longer fits.
    int frontWindows() const { return halfWidth<470.?2:3; }
    double doorY() const { return std::min(468.,halfWidth-122.); }
    double leftBay() const { return std::max(-277.,212.-halfWidth); }
    double rightBay() const { return doorY()-189.; }
    double frontBay(int i) const
    {
        if(i==0) return leftBay();
        if(i==frontWindows()) return doorY();
        if(i==frontWindows()-1) return rightBay();
        return std::min(12.,(leftBay()+rightBay())*.5+11.);
    }
    double rearBay() const { return std::max(-349.,112.-halfWidth); }
    double ridge() const { return (left+right)*.5; }
    double roofZ(double x) const { return edgeZ+std::min(x-left,right-x)*std::tan(slope*rad); }
};
enum class Item { Maple, Fir, House, Chimney, Skylight };
// A reserved patch is a drawing on a surface. It has no height, physical
// mass or shading and does not occupy a slot in the scenery list.
constexpr int maxZones=12;
struct NoPanelZone
{
    Anchor at{};
    double halfU=0.,halfV=0.;
};
constexpr int capacity=energy::maxScenery;
constexpr int buildPlanCapacity=16; // keep room for the existing neighbourhood after handover
constexpr double neighbourRange=10000.; // centimetres either side of the home
struct Decor
{
    Item item=Item::Maple;
    Anchor at{};
    int variant=0;
    int scalePct=100;
    double heightCm=0.;
    // Full centimetres. Zero retains the original size of each roof object.
    // Skylights follow the roof pitch. Stacks have a horizontal footprint.
    int roofWidthCm=0,roofLengthCm=0;
    static constexpr int minRoofSide=30,maxRoofSide=500;
    static bool validRoofSide(int cm) { return cm>=minRoofSide && cm<=maxRoofSide; }
    int roofWidth() const { return roofWidthCm?roofWidthCm:item==Item::Chimney?104:100; }
    int roofLength() const { return roofLengthCm?roofLengthCm:item==Item::Chimney?102:140; }
    double stackRise(double slope) const
    {
        // Keep the cap of a long stack clear of the uphill roof edge.
        return std::max(0.,roofLength()*(39./102.)*std::abs(std::tan(slope*rad))+10.-139.);
    }
    bool rooftop() const { return item==Item::Chimney || item==Item::Skylight; }
    bool tree() const { return item==Item::Fir || item==Item::Maple; }
    // Tree kind chosen in the surroundings editor. It sits in the thousands
    // of the variant, so every older save reads as kind 0 (habit by height).
    // Broadleaf: 0 by habit, 1 Birke, 2 Spitzahorn, 3 Kirsche, 4 Linde,
    // 5 Apfelbaum, 6 Rotbuche, 7 Stieleiche. Conifer: 0 Fichte, 1 Kiefer.
    // Diameter stays as measured by the player. The crown's vertical reach
    // is shared by the new meshes and their porous shade ellipsoids.
    static constexpr int kindStep=1000;
    static constexpr int beechKind=6,oakKind=7;
    static constexpr int kinds(Item i) { return i==Item::Fir?2:i==Item::Maple?oakKind+1:1; }
    int kind() const { const int k=tree()?variant/kindStep:0; return k>=0 && k<kinds(item)?k:0; }
    static constexpr double crownHalfHeight(int k) { return k==beechKind?.38:k==oakKind?.30:.34; }
    static constexpr int minScale=50;
    int maxScale() const { return tree()?400:item==Item::House?250:200; }
    double minHeight() const { return item==Item::House?300.:200.; }
    double maxHeight() const { return item==Item::House?3000.:2500.; }
    double baseHeight() const
    {
        if(rooftop()) return item==Item::Chimney?152.:9.;
        if(item!=Item::House) return 480.+57.*(variant%5);
        const double slope=variant%3==1 && variant%2?38.:variant%3?29.:41.;
        return (variant%3?568.:284.)+411.*std::tan(slope*rad);
    }
    double height() const { return heightCm>0.?heightCm:baseHeight(); }
    double eavesHeight() const { return (variant%3?568.:284.)*height()/baseHeight(); }
    static double crownRadius(bool fir,double base) { return (fir?.18:.23)*base; }
    double radius() const { return crownRadius(item==Item::Fir,baseHeight())*scalePct*.01; }
    double depth() const { return rooftop()?roofLength()*.5:item==Item::House?4.11*scalePct:radius(); }
    double width() const { return rooftop()?roofWidth()*.5:item==Item::House?5.05*scalePct:radius(); }
    // Crown size changes what the panel sees, not the footprint on the plot.
    double groundDepth() const { return tree()?energy::trunkRadiusCm:depth(); }
    double groundWidth() const { return tree()?energy::trunkRadiusCm:width(); }
    bool sizeOK() const
    {
        if((roofWidthCm || roofLengthCm) && (!rooftop() || !validRoofSide(roofWidth()) ||
            !validRoofSide(roofLength()))) return false;
        return scalePct>=minScale && scalePct<=maxScale() && std::isfinite(heightCm) &&
            (heightCm==0. || (heightCm>=minHeight() && heightCm<=maxHeight()));
    }
};

// Each lead terminates on a distinct virtual channel. Manual waypoints can
// live on different planes. The renderer and the meter use the same path.
struct Circuit
{
    int port=0, bends=0;
    Anchor via[3]{};
    bool reverse=false;
    int feed=0; // 0 rear, -1/+1 either side of the floor stand
};
struct Wire
{
    V points[192]{};
    int size=0;
    int rail=-1;
    int indoorFrom=-1; // First point inside the facade in the cutaway view.
    double cm=0.;
    bool valid=true;
    void add(V p)
    {
        if(size>=192) { valid=false; return; }
        if(size)
        {
            const double d=(p-points[size-1]).size();
            if(d<.00001) return;
            cm+=d;
        }
        points[size++]=p;
    }
};

struct Build;
inline bool tigoLayoutOK(const Build& b);
struct Build
{
    Site site=Site::Fence;
    int panel=0, unit=0, count=2;
    int wallAngle=70, city=0, roofAngle=30;
    Pose pose[40]{};
    Anchor mount{};
    bool emptyLot=false;
    int items=0;
    Decor decor[capacity]{};
    Circuit lines[40]={{0},{1},{2},{3},{4},{5},{6},{7},{8},{9},{10},{11},{12},{13},{14},{15},{16},{17},{18},{19},{20},{21},{22},{23},{24},{25},{26},{27},{28},{29},{30},{31},{32},{33},{34},{35},{36},{37},{38},{39}};
    bool staged=false;
    double standOffset=0.;
    // Keep azimuth separate from the local rotation of the rack and its cable endpoints.
    int headingDeg=0, homeStyle=-1, heightStep=0;
    // The meter choice only applies to the simulated storage and string kits.
    bool meterLan=false; // legacy save/replay field, not the identity of a named device
    meterchoice::Id meterId=meterchoice::Id::Legacy;
    bool compactRows=false; // free play only, retained by resetPose and undo
    // Scale the shell around the facade centre. Preserve old preset dimensions,
    // fitting locations and room coordinates when both offsets are zero.
    int widthStep=0, depthStep=0;
    int pack=-1, packs=0; // commissioned extensions in the live household
    int acStore=-1, acStoreOffset=0; // separate AC appliance, signed cm along the rack
    bool hasACStore() const { return acStore>=0 && acStore<acStoreCount; }
    bool solarbankMaxACStore() const { return acStore==solarbankMaxAC; }
    // On AC retrofits the existing pack fields describe the separate
    // battery tower. They never add storage to the microinverter itself.
    int stationPackCapacity(int s,int id) const
    {
        if(maxDocked() && s==1) return 0;
        if(const auto* model=labModel())
        {
            // Fixed AB3000X kits have distinct retail prices. Do not add a
            // loose pack to one of them via the microinverter's own selector.
            const std::string_view key=model->key;
            // SKU 14205 already contains one MST-E2.5ST-D. One controller
            // takes six batteries total, with no additional MPPT or AC stage.
            if(key=="venusd") return !s && id==venusDPack?5:0;
            if(key=="msa2") return !s && id==msa2Peer?1:0;
            if(s || model->coupling!=1) return 0;
            if(key=="sbmaxac") return acStackLimit(solarbankMaxAC,id);
            if(key=="streamac5000") return acStackLimit(0,id);
            if(key=="streamac5000x2") return acStackLimit(6,id);
            if(key=="streamac5000x3") return acStackLimit(7,id);
            if(key=="sf2400acplus") return acStackLimit(2,id);
            return 0;
        }
        return hasACStore()?(s==0?acStackLimit(acStore,id):0):stackLimit(stationUnit(s),id);
    }
    bool maxWallMount() const { return solarbankMax() && unitAnchor().face==Face::Facade; }
    bool maxSupportWarning() const { return maxWallMount() && packs>maxbank::wallPacks; }
    int stationPackLimit(int s,int id) const
    {
        // Count paid hardware independently of its support. A historical
        // four/five-pack wall tower must survive load and relocation.
        const int n=stationPackCapacity(s,id);
        return maxWallMount()?std::min(n,maxbank::wallPacks):n;
    }
    int acStorageWh() const
    {
        if(!hasACStore()) return 0;
        return acStores[acStore].wh+(packs>0 && packs<=acStackLimit(acStore,pack)?packs*storagePacks[pack].wh:0);
    }
    int peer=-1, dock=-1; // second, free-standing controller and its interconnect
    int peerPack=-1, peerPacks=0;
    int third=-1, thirdPack=-1, thirdPacks=0;
    // Independent circuits at the same meter. Rebuilt from the existing
    // purchase history on load, never folded into the main MPPT indices.
    int balconyUnit=-1, balconyPanels=0, balconyPanel=1, sharedStore=-1, sharedOffset=0;
    weather::LocalClimate localWeather{};
    double householdLimitW() const { return balconyUnit>=0?std::min(800.,acLimitW())+800.:acLimitW(); }
    int householdWp() const { return count*watts()+(balconyUnit>=0?balconyPanels*balconySystem().watts():0); }
    bool hasAuxiliary() const { return balconyUnit>=0 || sharedStore>=0; }
    double totalStorage() const
    {
        return storage()+(balconyUnit>=0 && balconyUnit<deviceCount?batteryWh[balconyUnit]:0)
            +(sharedStore>=0 && sharedStore<acStoreCount?acStores[sharedStore].wh:0);
    }
    Build balconySystem() const
    {
        Build aux=*this;
        aux.unit=balconyUnit;
        aux.panel=balconyPanel;
        aux.count=balconyPanels;
        aux.balconyUnit=aux.sharedStore=aux.acStore=aux.pack=aux.peerPack=aux.thirdPack=-1;
        aux.balconyPanels=aux.sharedOffset=aux.acStoreOffset=aux.packs=aux.peerPacks=aux.thirdPacks=0;
        aux.configureStations();
        aux.comparisonAC={};
        aux.meterId=meterchoice::Id::Legacy;
        aux.meterLan=false;
        aux.tigoMask=0;
        aux.mount=balconyMount();
        for(int i=0;i<aux.count;++i)
        {
            aux.pose[i]={0.,(i-.5*(aux.count-1))*(aux.length()+12.),0,Site::Balcony};
            aux.lines[i]={};
            aux.lines[i].port=i;
        }
        return aux;
    }
    bool customEnvironment=false;
    bool originalSmallLot=false; // keep the original shell and mount when upgrading beyond four modules
    bool housePlanned=false,houseLarge=false;
    int zones=0;
    NoPanelZone zone[maxZones]{};
    HouseDesign design{};
    // Editor intent, kept alongside the plan for undo. A manually chosen
    // footprint stays independent even if a later shell happens to match.
    bool independentRooms=false;
    bool roomsFollowHouse() const;
    bool refitLinkedRooms(const Build& previous);
    Bounds zoneBounds(Face f) const;
    bool zonesOK() const;
    bool blockedByZone(int i) const;
    bool placeHousePanels();
    void clearHousePlan()
    {
        housePlanned=houseLarge=false;
        zones=items=0;
        customEnvironment=false;
        independentRooms=false;
        design={};
    }
    unsigned long long tigoMask=0;
    bool optimized(int i) const { return i>=0 && i<count && i<energy::maxPanels && (tigoMask&(1ULL<<i))!=0; }
    bool seedEnvironment();
    static constexpr int maxWidthStep=12, maxDepthStep=15;
    static constexpr double sizeStep=20.; // centimetres across the whole house
    int minWidthStep() const
    {
        if(housePlanned && large() && roof()) return -21; // 8 m, 7.40 m clear inside
        return park()?0:balcony()?-6:wall()?-10:-2;
    }
    double ladderSide() const { return roof()?std::max(ladderY,75.-house().halfWidth):ladderY; }
    double liftSide() const { return roof()?std::min(liftY,house().halfWidth-77.):liftY; }
    // The existing wall scene already has the shortest house. Other floor
    // plans retain at least 680 cm for the fixed kitchen and rear cutaway.
    // Free play reserves the large roof before the number of panels is
    // known. Its 21 m shell must not impose the small preset's offset limit.
    int minDepthStep() const
    {
        if(housePlanned && large() && roof()) return tile()?-65:-34;
        return park() || wall()?0:tile()?-4:site==Site::Flat?-8:-3;
    }
    int widthLimit() const
    {
        if(!housePlanned || park()) return maxWidthStep;
        // The second half of a duplex occupies another full shell width.
        // Keep both roofs short of the adjoining house and its log store.
        if(homeStyle==2 && !wall() && !balcony()) return roof()?12:24;
        return roof()?30:balcony()?21:wall()?26:42;
    }
    int depthLimit() const
    {
        if(!housePlanned || park()) return maxDepthStep;
        // Stay within the linked 24 m interior and the rear access lane.
        if(roof()) return tile()?(large()?18:60):(large()?48:63);
        return fence()?27:wall()?72:balcony()?75:47;
    }
    bool dimensionsOK() const
    {
        return park()?widthStep==0 && depthStep==0:
            widthStep>=minWidthStep() && widthStep<=widthLimit() &&
            depthStep>=minDepthStep() && depthStep<=depthLimit();
    }
    void resetDimensions() { widthStep=depthStep=0; }
    bool resizeHouse(int widthSteps,int depthSteps,bool* interiorBlocked=nullptr);
    // A shortened front garden is a real reserved strip on the ground
    // plan. The street stays put. Equipment and the private fence retreat.
    bool canTrimGarden() const { return housePlanned && (roof() || wall() || site==Site::Garden); }
    int gardenLimit() const { return !canTrimGarden()?0:roof()?24:site==Site::Garden?38:33; }
    int gardenStrip() const;
    int gardenCut() const;
    double gardenEdge() const { return -740.+sizeStep*gardenCut(); }
    bool resizeGarden(int steps);
    double fenceSide() const { return std::max(789.,house().halfWidth+92.); }
    double rearLane() const
    {
        const double edge=house().right;
        // Keep the original framing while there is still room behind the
        // eaves. If the lot grows farther, move the whole neighbour row.
        return std::max(fence()?2130.:2050.,std::max(std::min(2312.,edge+212.),edge+182.));
    }
    double rearOffset() const { return std::max(0.,rearLane()-2312.); }
    bool solixMeter() const
    {
        return meterId==meterchoice::Id::Solix2 ||
            (meterId==meterchoice::Id::Legacy && !meterLan && (unit==2 || unit==4 || solarbankMax()));
    }
    bool dtsuMeter() const { return meterId==meterchoice::Id::Dtsu || unit==21; }
    const char* meterName() const { return meterchoice::name(unit,meterId,meterLan); }
    int meterProfile() const
    {
        if(const auto* model=labModel();model && model->cents>0)
        {
            // The AC battery, not its retained microinverter, selects the sensor.
            const auto key=standby::trialBase(model->key);
            if(key=="streamac5000" || key=="streamac5000x2" || key=="streamac5000x3") return 16;
            if(key=="venusd") return meterchoice::venusD;
            if(key=="msa2") return meterchoice::microStorage;
            if(key=="sbmaxac") return solarbankMaxUnit;
            if(key=="sf2400ac") return 3;
            return 23; // SolarFlow 2400 AC+ and Mix series
        }
        return meterchoice::profile(unit,acStore);
    }
    bool validMeter() const
    {
        return meterId==meterchoice::Id::Legacy ||
            (needsMeter() && meterchoice::allowed(meterProfile(),dock,meterId) &&
             meterLan==(meterId==meterchoice::Id::ShellyPro));
    }
    void chooseMeter(meterchoice::Id id)
    {
        meterId=id;
        meterLan=id==meterchoice::Id::ShellyPro;
    }
    void fitMeter()
    {
        if(!needsMeter() || hasACStore()) chooseMeter(meterchoice::Id::Legacy);
        else if(meterId==meterchoice::Id::Legacy || !validMeter()) chooseMeter(meterchoice::next(meterProfile(),dock));
    }
    bool meterSwitchable() const
    {
        return needsMeter() && !hasACStore() && meterchoice::next(meterProfile(),dock,meterId)!=meterId;
    }
    static bool supports(int style,Site place)
    {
        if(place<Site::Fence || place>=Site::Park) return false;
        return style==4?place==Site::Balcony:style==1?place==Site::Flat:style==0 || style==2;
    }
    int style() const
    {
        if(homeStyle==0 || homeStyle==1 || homeStyle==2 || homeStyle==4) return homeStyle;
        return balcony()?4:site==Site::Flat?1:0;
    }
    void assignJob(int level)
    {
        clearHousePlan();
        site=static_cast<Site>(std::clamp(level,0,5));
        homeStyle=site==Site::Flat?1:balcony()?4:site==Site::Garden?2:0;
        heightStep=0;
        resetDimensions();
    }
    bool upperFloor() const { return roof() && (homeStyle==0 || homeStyle==2); }
    static bool indoor(Face f) { return f==Face::EG || f==Face::OG; }
    double extra() const { return .0+10.*heightStep; }
    double platform() const { return eaves+extra()+(upperFloor()?284.:0.); }
    int rungs() const { return int(std::round(platform()/eaves*rungCount)); }
    void dwelling(int which)
    {
        clearHousePlan();
        constexpr Site preferred[]={Site::Tile,Site::Flat,Site::Garden,Site::Wall,Site::Balcony,Site::Flat};
        homeStyle=(which==1 || which==2 || which==4)?which:0;
        site=preferred[homeStyle];
        heightStep=0;
        resetDimensions();
    }

    bool roof() const { return site==Site::Flat || site==Site::Tile; }
    bool tile() const { return site==Site::Tile; }
    bool balcony() const { return site==Site::Balcony; }
    // A projecting balcony on the upper floor shares a house with the
    // original roof. Apartment jobs already have their own fixed terrace.
    bool canAddBalcony() const { return upperFloor(); }
    bool retroBalcony() const { return canAddBalcony() && (balconyUnit>=0 || panelCountOn(Site::Balcony)>0); }
    double balconyFront() const { return balcony()?0.:house().front-180.; }
    double balconyDeck() const { return balcony()?platform():288.; }
    Anchor balconyMount() const { return {Face::Terrace,balconyFront()+85.,-145.}; }
    // The upper-storey window boxes stay in place behind the rail returns.
    static constexpr double railReturnDepth=52.,railInset=24.,braceInset=28.;
    bool wall() const { return site==Site::Wall; }
    bool fence() const { return site==Site::Fence; }
    bool flex() const { return panel==3; }
    bool park() const { return site==Site::Park; }
    bool hasPlanters() const { return !emptyLot && (wall() || site==Site::Garden) && gardenEdge()<=planter::x-planter::halfX-8.; }
    bool showPlanter(double row) const;
    Anchor clearPlanters(Anchor point) const;
    bool vertical() const { return wall() || balcony() || fence(); }
    bool ballast() const { return !vertical() && !tile(); }
    double gap() const
    {
        if(tile()) return 2.2;
        if(wall()) return 2.;
        // In the game the vertical balcony rails project 5.5 cm past each
        // frame. Fence straps extend roughly 1.8 cm beyond the short edge.
        if(!compactRows || park() || (balcony() && wallAngle==90)) return 12.;
        return fence()?4.:2.;
    }
    bool large() const { return housePlanned?houseLarge:count>4 && !originalSmallLot; }
    bool map0() const { return mapSeries::has(unit); }
    int map0Modules() const { return map0()?unit-mapSeries::first:0; }
    bool luna() const { return unit==21 || map0Modules()>0; }
    bool huawei() const { return unit==20 || unit==21 || map0(); }
    bool sunEnergyXT() const { return Sun500::supports(unit); }
    bool dualHMS() const { return unit==18 || unit==19; }
    bool nep() const { return unit==bdm600x; }
    int flexUnit() const
    {
        if(!flex() || park()) return -1;
        return count==2?bdm600x:fence() && count==1?hms400:-1;
    }
    bool microPV() const { return unit==0 || unit==1 || unit==6 || unit==17 || dualHMS() || nep() || unit==hms400; }
    bool solarbankMax() const { return unit==solarbankMaxUnit; }
    // Power Dock adds a storage station, not an array or string inverter.
    bool maxDocked() const { return maxDockPair(unit,peer) && dock==0; }
    bool powerDock() const { return dock==0 && paired(); }
    // Sum of the individual AC ratings, not a certified Power Dock
    // rating. The simulated household outlet keeps its own limit.
    double dockStationW(int s) const
    {
        if(!powerDock() || s<0 || s>=stationCount()) return 0.;
        const int id=stationUnit(s);
        return id==2?1200.:id==4?2500.:id==solarbankMaxUnit?3500.:0.;
    }
    double dockChargeW() const { return dockStationW(0)+dockStationW(1)+dockStationW(2); }
    double dockDischargeW() const { return dockChargeW(); }
    static constexpr double maxDockSpacing=132.;
    bool solarbankMaxFits() const
    {
        return maxbank::accepts(count) && !park() && !flex() && !tigoMask && count*watts()<=maxbank::maxPV;
    }
    bool stringInverter() const { return (unit>=8 && unit<16) || huawei() || solarbankMax(); }
    bool needsMeter() const { return stringInverter() || storage()>0.; }
    int maxCount() const { return roof()?40:site==Site::Garden?12:fence()?2:balcony()?(flex()?3:2):4; }
    int hybrid(bool withBattery) const
    {
        const int dc=count*watts();
        return 8+(withBattery?4:0)+(dc<=10000?0:dc<=12000?1:dc<=15000?2:3);
    }
    // Only the test bench can change this on a private trial copy. The
    // installed circuit, its DC hardware and the archive keep their ratings.
    class TrialLimit
    {
        friend struct TestBench;
        friend struct Build;
        int watts=0;
        int product=-1;
        int mapIndex=-1; // comparison only, never persisted
    } comparisonAC{};
    // A PV extension must keep the original inverter. Restore its rating
    // from the invoice, without another archive field or version.
    int commissionedMap0=-1;
    int map0Index() const
    {
        if(comparisonAC.mapIndex>=0) return comparisonAC.mapIndex;
        if(commissionedMap0>=0 && commissionedMap0<mapSeries::models) return commissionedMap0;
        return mapSeries::recommend(count*watts());
    }
    double mapEfficiency() const { return mapSeries::model[map0Index()].efficiency; }
    int map0KW() const { return map0()?mapSeries::model[map0Index()].kw:0; }
    int map0Price() const { return mapSeries::model[map0Index()].cents+mapSeries::storageCents[map0Modules()]; }
    bool map0Fits(int index) const
    {
        return count>=12 && count<=40 && !park() && !flex() && index>=0 && index<mapSeries::models &&
            count*watts()<=mapSeries::model[index].pv;
    }
    const LabModel* labModel() const
    {
        const int id=comparisonAC.product;
        return id>=0 && id<labModelCount?&labModels[id]:nullptr;
    }
    bool acCoupledTrial() const
    {
        const auto* model=labModel();
        return model && model->coupling==1;
    }
    bool pricedACTrial() const { return acCoupledTrial() && labModel()->cents>0; }
    double installedACW() const
    {
        // A DC buffer has no grid converter. Its output feeds the retained
        // microinverter and cannot raise the latter's AC nameplate.
        if(const auto* model=labModel();model && model->coupling==0) return model->ac;
        constexpr double ac[]={10000.,12000.,15000.,20000.};
        if(unit==hms400) return 400.;
        if(nep()) return 600.; // EU continuous rating, not the 650 VA peak
        if(map0()) return map0KW()*1000.;
        if(solarbankMax()) return maxbank::acW;
        return huawei()?15000.:stringInverter()?ac[(unit-8)%4]:800.;
    }
    static constexpr int e2700MaxACW=1200;
    bool singleE2700() const { return unit==2 && !paired() && !labModel(); }
    // HB-4020-X manual §4 and §7. The stack, four PV inputs and AC ports
    // have different ratings. The installed plug remains at 800 W.
    static constexpr int hb4020PVW=4*1000,hb4020ACW=2500;
    bool hiBatteryX() const { return unit==5 && !labModel(); }
    bool hiBatteryAC() const { return unit==6 && !labModel() && !hasACStore(); }
    double hiBatteryStackW(bool charging) const
    {
        const int n=extensionWh(unit,pack,packs)>0?packs:0;
        return std::min(2000.*(1+n),charging?6500.:double(hb4020ACW));
    }
    // Firmware 2.0 dual operation, one cascaded master/slave chain.
    // Two independently grid-connected units do not form this arrangement.
    bool dynamicMSA2Pair() const
    {
        return standby::pairedMSA2(*this) && microPV() && !paired() && !hasACStore() &&
               (meterId==meterchoice::Id::ShellyPro || meterId==meterchoice::Id::TrackerIR) && validMeter();
    }
    static constexpr int msa2DualW=2000;
    double msa2ConverterW() const
    {
        // Higher power is opt-in. The comparison draft is never stored in watts.
        return comparisonAC.watts>1000 && comparisonAC.watts<=msa2DualW && dynamicMSA2Pair()?
            double(comparisonAC.watts):1000.;
    }
    double acLimitW() const
    {
        if(comparisonAC.watts>1000 && labModel() && std::string_view(labModel()->key)=="msa2" &&
           (!dynamicMSA2Pair() || comparisonAC.watts>msa2DualW)) return installedACW();
        if(singleE2700() && comparisonAC.watts>e2700MaxACW) return installedACW();
        if((hiBatteryX() || hiBatteryAC()) && comparisonAC.watts>hb4020ACW) return installedACW();
        return comparisonAC.watts?comparisonAC.watts:installedACW();
    }
    double pvLimitW() const
    {
        if(const auto* model=labModel();model && model->coupling!=1) return model->pv;
        if(unit==hms400) return 540.; // upper end of typical module sizes, not an electrical rating
        if(nep()) return 900.; // two recommended 450 Wp inputs
        if(map0()) return mapSeries::model[map0Index()].pv;
        if(solarbankMax()) return maxbank::maxPV;
        if(hiBatteryX()) return hb4020PVW;
        if(unit==3 || unit==23) return unit==3?2640.:3000.;
        return huawei()?22500.:sunEnergyXT()?2500.:unit==2?3600.:unit==4 || unit==16?5000.:installedACW();
    }
    // Keep an installed legacy fleet on its existing direct cable runs.
    // New systems use a single head and four parallel collection groups.
    bool directStations=false;
    bool multiPV() const { return directStations && count>4 && count<=12 && (unit==4 || unit==16); }
    bool groupedPV() const { return !directStations && count>4 &&
        ((count<=12 && (unit==4 || unit==16)) || (count<=8 && (unit==2 || sunEnergyXT()))); }
    // A branch pair represents both polarities of one parallel input.
    // Direct microinverter ports and series strings never use these parts.
    int branchCount(int channel) const
    {
        if(!groupedPV() || channel<0 || channel>=4) return 0;
        int n=0;
        for(int i=0;i<count;++i) n+=int(lines[i].port%4==channel);
        return n;
    }
    int branchPairs(int ways) const
    {
        if(!groupedPV() || (ways!=2 && ways!=3)) return 0;
        int pairs=0;
        for(int ch=0;ch<4;++ch) pairs+=int(branchCount(ch)==ways);
        return pairs;
    }
    // The first slot on a channel owns its trunk and its manual waypoints.
    // Every other slot ends at the panel-side Y, never at another module.
    int branchLead(int channel) const
    {
        if(!groupedPV() || channel<0 || channel>=4) return -1;
        for(int i=0;i<count;++i) if(lines[i].port==channel) return i;
        return -1;
    }
    static constexpr double suppliedBranchCm=100.; // game allowance per panel lead
    V branchPoint(int channel) const;
    Wire trunk(int channel) const;
    void groupNearby();
    bool separateRacks() const { return multiPV() || dualHMS(); }
    bool grouped() const { return groupedPV() || stringInverter(); }
    void configureStations()
    {
        peer=third=dock=-1;
        directStations=false;
    }
    bool systemOK() const
    {
        if(acStore!=-1 && (!hasACStore() || !acceptsACStore(unit,acStore) || peer!=-1 || third!=-1 ||
           packs<0 || packs>acStackLimit(acStore,pack) || (!packs && pack!=-1) ||
           peerPacks || thirdPacks || dock!=-1 || directStations)) return false;
        if(acStore==-1 && acStoreOffset) return false;
        if(const auto* model=labModel();model && std::string_view(model->key)=="msa2")
            return !directStations && !paired() && !hasACStore() && !peerPacks && !thirdPacks &&
                   microPV() && count>=1 && count<=inputs() &&
                   (packs==0?pack==-1:packs==1 && pack==msa2Peer);
        if(const auto* model=labModel();model && std::string_view(model->key)=="venusd")
            return !directStations && !paired() && !hasACStore() && !peerPacks && !thirdPacks &&
                   count>=1 && count<=model->inputs && (packs==0?pack==-1:packs>0 && packs<=stationPackCapacity(0,pack));
        if(const auto* model=labModel();model && std::string_view(model->key)=="sf4000mixpro")
            return !directStations && !paired() && !packs && !tigoMask && pvplan::mixSeries(*this).groups>0;
        if(third==solarbankMaxUnit) return false;
        if(peer==solarbankMaxUnit)
            return maxDocked() && !directStations && !park() && count>=1 && count<=inputs() &&
                   third==-1 && peerPack==-1 && !peerPacks && thirdPack==-1 && !thirdPacks &&
                   (packs==0?pack==-1:packs>0 && packs<=stackLimit(unit,pack));
        if(nep() || unit==hms400) return flexUnit()==unit && !directStations && peer==-1 &&
            third==-1 && dock==-1 && (!packs || hasACStore() ||
                (pricedACTrial() && packs>0 && packs<=stationPackCapacity(0,pack))) && !peerPacks && !thirdPacks;
        if(sunEnergyXT()) return count>=4 && count<=8 && !directStations && peer==-1 && third==-1 && dock==-1;
        if(dualHMS()) return count>=4 && count<=inputs() && peer==-1 && third==-1 && dock==-1 && !directStations;
        if(solarbankMax()) return solarbankMaxFits() && !directStations && peer==-1 &&
            third==-1 && dock==-1 && !peerPacks && !thirdPacks &&
            (packs==0?pack==-1:packs>0 && packs<=stackLimit(unit,pack));
        if(map0()) return map0Fits(map0Index()) && !directStations && peer==-1 &&
            third==-1 && dock==-1 && !packs && !peerPacks && !thirdPacks && !tigoMask;
        if(huawei()) return count>=12 && count<=40 && !directStations;
        if(!directStations) return groupedPV() || ((count>4)==stringInverter());
        if(!multiPV()) return false;
        return peer==unit && dock==connectionFor(unit,unit) &&
               (third==unit || (third==-1 && count<=8)) && count<=inputs();
    }
    // Capacity counts panels. strings() counts physical MPPT inputs.
    int inputs() const
    {
        if(solarbankMax()) return maxbank::maxPanels;
        if(stringInverter()) return 40;
        if(groupedPV()) return unit==2 || sunEnergyXT()?8:12;
        if(dualHMS()) return unit==18?8:6;
        if(unit==hms400) return 1;
        return multiPV()?4*stationCount():(unit==0 || nep())?2:4;
    }
    // Per head, never a single 8- or 12-input enclosure.
    int strings() const { return solarbankMax()?maxbank::strings(count):map0()?2:stringInverter()?(count+9)/10:std::min(inputs(),4); }
    int cols() const
    {
        if(!large()) return count;
        int span=tile()?10:site==Site::Garden?4:5;
        // A narrow free-play roof can have fewer slots than the old
        // preset row. Wrap its base positions instead of pushing the two
        // outer frames into the 26 cm edge margin. Legacy widths and
        // manually entered offsets retain their original coordinates.
        if(housePlanned && compactRows && roof() && widthStep< -2)
            span=std::min(span,std::max(1,int((2.*panelSide()+gap())/(width()+gap()))));
        return std::min(span,count);
    }
    int rows() const { return (count+cols()-1)/cols(); }
    double roofRun() const
    {
        const double base=!large()?(tile()?640.:1215.):tile()?1065.:1510.;
        return base+(roof()?depthStep*sizeStep*(tile()?.5:1.):0.);
    }
    // The small flat roof keeps its work zone in front of the fixed skylight.
    double guardX() const { return large()?roofRun()-7.:tile()?roofRun()-28.:612.; }
    double panelSide() const
    {
        if(balcony()) return 204.;
        if(roof()) return house().halfWidth-(large()?26.:178.);
        return large()?584.:432.;
    }
    double rowX(int i) const
    {
        if(!large()) return 294.;
        const double half=halfRun();
        // Match the corresponding drop target exactly. The tile gap is
        // measured on the slope, while the placement plane uses its run.
        const double advance=compactRows?rowGap():(tile()?62.:59.);
        return 95.+half+(i/cols())*(half*2.+advance);
    }
    double mapMid() const { return (rowX(0)+rowX(count-1))*.5; }
    int watts() const { return flex()?250:panel==0?500:panel==1?480:450; }
    bool paired() const { return dock>=0 && connectionFor(unit,peer)==dock; }
    int stationCount() const
    {
        if(dualHMS()) return 2;
        if(maxDocked()) return 2;
        if(!paired()) return 1;
        return stationLimit(dock)==3 && connectionFor(unit,third)==dock?3:2;
    }
    int pvStations() const { return maxDocked()?1:stationCount(); }
    int stationUnit(int s) const
    {
        if(dualHMS()) return s==0?17:s==1?(unit==18?17:0):-1;
        return s==0?unit:s==1?peer:s==2?third:-1;
    }
    int stationPack(int s) const { return s==0?pack:s==1?peerPack:s==2?thirdPack:-1; }
    int stationPacks(int s) const { return s==0?packs:s==1?peerPacks:s==2?thirdPacks:0; }
    // Alternate original modules between independent controllers.
    // Preserve the planner's globally unique cable IDs for edits and undo.
    // Both microinverters must have work even with just four panels.
    // A mixed pair uses the two inputs of the smaller unit first.
    int stationForSlot(int slot) const
    {
        if(dualHMS()) return unit==19 && slot>=4?0:slot%2;
        return multiPV()?slot/4:0;
    }
    int localInput(int slot) const
    {
        if(solarbankMax()) return count>0?slot*strings()/count:0;
        if(dualHMS()) return unit==19 && slot>=4?slot-2:slot/2;
        return slot%4;
    }
    int stationInputs(int s) const { return maxDocked() && s==1?0:stationUnit(s)==0?2:strings(); }
    int stationFor(int i) const
    {
        return separateRacks()?stationForSlot(lines[i].port):(groupedPV()?lines[i].port%4:i)%pvStations();
    }
    int unitFor(int i) const { return stationUnit(stationFor(i)); }
    int inputFor(int i) const
    {
        if(solarbankMax()) return localInput(lines[i].port);
        if(groupedPV()) return lines[i].port%4/pvStations();
        return separateRacks()?localInput(lines[i].port):pvStations()>1?i/pvStations():lines[i].port;
    }
    int stationWh(int s) const
    {
        if(const auto* model=labModel())
        {
            if(s) return 0;
            const int extra=packs>0 && packs<=stationPackCapacity(0,pack)?packs*storagePacks[pack].wh:0;
            return model->wh+extra;
        }
        const int id=stationUnit(s);
        if(s<0 || s>=stationCount() || id<0 || id>=deviceCount) return 0;
        return batteryWh[id]+extensionWh(id,stationPack(s),stationPacks(s));
    }
    double storage() const
    {
        int wh=acStorageWh();
        for(int s=0;s<stationCount();++s) wh+=stationWh(s);
        return wh;
    }
    double length() const { return flex()?115.9:panel==0?196.:176.2; }
    double width() const { return tile()?(flex()?100.9:113.4):length(); }
    double height() const { return tile()?length():flex()?100.9:113.4; }
    double flange() const { return panel==0 ? 3.3 : panel==1 ? 2.85 : 2.8; }
    double holeU() const { return balcony() && flex()?48.5:panel==0 ? 54.5 : panel==1 ? 54.75 : 54.7; }
    double hookV(int i) const { return std::min(70.,.5*panelWidth(i)-9.5); }
    // Surface settings are shared by all the modules on that support, never
    // by a different rack behind the same inverter. The roof itself retains
    // its original slope. Legacy installations used wallAngle for both the
    // wall and the balcony until either is adjusted separately.
    int flatTilt=20,gardenTilt=20,tileOffset=0,facadeTilt=0;
    bool rearEnabled=true;
    static constexpr bool tiltAdjustable(Site s)
    {
        return s==Site::Balcony || s==Site::Wall || s==Site::Flat || s==Site::Garden || s==Site::Tile;
    }
    bool mountAnglesOK() const
    {
        return flatTilt>=10 && flatTilt<=45 && gardenTilt>=10 && gardenTilt<=45 &&
            tileOffset>=-15 && tileOffset<=15 && (!facadeTilt || (facadeTilt>=60 && facadeTilt<=90));
    }
    int tilePitch() const { return tile()?roofAngle:int(house().slope); }
    int mountTilt(Site s) const
    {
        if(s==Site::Tile) return std::max(10,tilePitch()+tileOffset);
        if(s==Site::Wall) return facadeTilt?facadeTilt:wallAngle;
        if(s==Site::Balcony) return wallAngle;
        if(s==Site::Flat) return flatTilt;
        if(s==Site::Garden) return gardenTilt;
        return s==Site::Fence?90:20;
    }
    bool adjustTilt(Site s,int by,bool fine=false)
    {
        if(!tiltAdjustable(s) || !by || park()) return false;
        const int before=mountTilt(s);
        const int low=s==Site::Tile?std::max(10,tilePitch()-15):s==Site::Wall || s==Site::Balcony?60:10;
        const int high=s==Site::Tile?tilePitch()+15:s==Site::Wall?75:s==Site::Balcony?90:45;
        const int after=std::clamp(before+std::clamp(by,-90,90)*(fine?1:5),low,high);
        if(before==after || (by>0 && after<before)) return false;
        // Multi-row centres normally follow the initial packing preset.
        // A rack adjustment must not move any installed anchor horizontally.
        const bool pin=s==site && large() && !vertical();
        double prior[energy::maxPanels]{};
        if(pin) for(int i=0;i<count && i<energy::maxPanels;++i) prior[i]=rowX(i);
        if(s==Site::Flat) flatTilt=after;
        else if(s==Site::Garden) gardenTilt=after;
        else if(s==Site::Tile) tileOffset=after-tilePitch();
        else if(s==Site::Wall && (balcony() || balconyUnit>=0 || panelCountOn(Site::Balcony)>0))
            facadeTilt=after==wallAngle?0:after;
        else
        {
            const int wallBefore=mountTilt(Site::Wall);
            wallAngle=after;
            facadeTilt=s==Site::Balcony && after!=wallBefore?wallBefore:0;
        }
        if(pin) for(int i=0;i<count && i<energy::maxPanels;++i)
            if(pose[i].site==Site::Park) pose[i].up+=(prior[i]-rowX(i))/std::cos(pitch()*rad);
        return true;
    }
    double tilt() const { return mountTilt(site); }
    double pitch() const { return tile()?roofAngle:0.; }
    Site panelSite(int i) const { return pose[i].site==Site::Park?site:pose[i].site; }
    static Face siteFace(Site s)
    {
        return s==Site::Tile || s==Site::Flat?Face::Roof:s==Site::Wall?Face::Facade:
               s==Site::Balcony?Face::Terrace:Face::Ground;
    }
    Face panelFace(int i) const { return siteFace(panelSite(i)); }
    bool panelRoof(int i) const { return panelFace(i)==Face::Roof; }
    bool panelVertical(int i) const
    {
        const auto s=panelSite(i);
        return s==Site::Wall || s==Site::Balcony || s==Site::Fence;
    }
    bool panelBallast(int i) const { return !panelVertical(i) && panelSite(i)!=Site::Tile; }
    bool transposed(int i) const { return !park() && pose[i].site==site; }
    bool portrait(int i) const { return (panelSite(i)==Site::Tile)!=transposed(i); }
    double panelWidth(int i) const { return portrait(i)?(flex()?100.9:113.4):length(); }
    double panelHeight(int i) const { return portrait(i)?length():flex()?100.9:113.4; }
    double rackV(int i) const { return transposed(i)?hookV(i):70.; }
    void locatePanel(int i,double u,double v,bool turned);
    bool rotatePanel(int i);
    int fillSurface(int& areaCount,packing::Result* preview=nullptr);
    double panelTilt(int i) const { return mountTilt(panelSite(i)); }
    double panelGap(int i) const
    {
        const auto s=panelSite(i);
        return s==site?gap():s==Site::Tile?2.2:s==Site::Wall || compactRows?2.:12.;
    }
    double panelHalfRun(int i) const { return panelHeight(i)*.5*std::cos(panelTilt(i)*rad); }
    double panelRowGap(int i) const
    {
        return panelVertical(i)?7.:panelSite(i)==Site::Tile?(compactRows?2.2*std::cos(panelTilt(i)*rad):12.):5.;
    }
    int angle(int i) const { return panelBallast(i)?pose[i].yaw:0; }
    Bounds panelBounds(Site s) const;
    bool supportsPanelSite(Site s) const;
    bool panelPositionOK(int i) const;
    Anchor panelAnchor(int i) const
    {
        const auto p=center(i);
        return {panelFace(i),panelVertical(i)?p.z:p.x,p.y};
    }
    int panelCountOn(Site s) const
    {
        int n=0;
        for(int i=0;i<count;++i) n+=int(panelSite(i)==s);
        return n;
    }
    static int sitePanelLimit(Site s)
    {
        return s==Site::Tile || s==Site::Flat?40:s==Site::Garden?12:s==Site::Fence?2:4;
    }
    void resetPose()
    {
        mount={};
        int kept=0;
        if(housePlanned)
            for(int i=0;i<items;++i) if(decor[i].rooftop()) decor[kept++]=decor[i];
        items=kept;
        customEnvironment=false;
        originalSmallLot=false;
        tigoMask=0;
        staged=false;
        standOffset=0.;
        for(int i=0;i<40;++i)
        {
            pose[i]={};
            lines[i]=Circuit{};
            lines[i].port=i;
        }
        if(groupedPV()) groupNearby();
    }
    // Opaque walls and flush tile roofs have no exposed rear surface.
    // Normalise all lengths by the panel chord, including rotated racks.
    energy::RearView rearView(int i) const
    {
        const auto place=panelSite(i);
        const double chord=panelHeight(i);
        if(place==Site::Balcony)
        {
            const auto p=center(i);
            const auto shell=house();
            return energy::RearView::rack((p.z-balconyDeck())/chord,std::max(0.,shell.front-p.x)/chord,
                    std::max(0.,shell.edgeZ-p.z)/chord,panelTilt(i));
        }
        if(place==Site::Garden || place==Site::Flat)
            return energy::RearView::rack(.5*std::sin(panelTilt(i)*rad)+(5.+1.5*std::cos(panelTilt(i)*rad))/chord,
                                          0.,0.,panelTilt(i));
        return {};
    }
    bool rearApplicable() const
    {
        if(energy::bifaciality(panel,watts())>0.)
            for(int i=0;i<count;++i) if(rearView(i).clearance>0.) return true;
        return balconyUnit>=0 && balconyPanels>0 && (balconyPanel==0 || balconyPanel==2);
    }
    // A standalone inverter is powered by AC when its PV input is asleep.
    // Tower and hybrid system readings already include their grid port.
    struct NightDraw
    {
        double watts=0.;
        bool upper=false;
        int meanBasis=0;
    };
    NightDraw inverterNight() const
    {
        NightDraw result;
        const auto add=[&](const standby::Draw* d)
        {
            if(!d) return;
            result.watts+=d->restW;
            if(d->source()==standby::Basis::BrandMean) result.meanBasis=std::max(result.meanBasis,2);
            if(d->source()==standby::Basis::GroupMean) result.meanBasis=3;
            const auto key=d->id;
            result.upper|=key.starts_with("hms") || key.starts_with("sun2000") ||
                key=="ez1m" || key.starts_with("sunm") || key=="evt800b";
        };
        if(const auto* model=labModel();model && model->coupling==0)
        {
            if(!model->wh) add(standby::find(model->key));
            return result;
        }
        // AC additions and external DC buffers keep the installed inverter.
        for(int s=0;s<pvStations();++s)
        {
            const int id=stationUnit(s);
            if(id>=0 && id<deviceCount && !batteryWh[id]) add(standby::forUnit(id));
        }
        return result;
    }
    energy::ArraySpec spec() const
    {
        energy::ArraySpec values{city,int(tilt()),watts(),count};
        if(localWeather.active(city)) values.localWeather=localWeather;
        // Shadows act on the cell groups of each module and on its MPPT input.
        values.cellStrings=true;
        values.module=panel;
        // An AC-coupled comparison storage leaves the modules on the inverter.
        if(const auto* model=labModel();model && model->coupling!=1) values.peakScan=peakscan::sweeps(std::string_view(model->key));
        else values.peakScan=peakscan::sweeps(unit);
        for(int i=0;i<count;++i)
        {
            values.azimuth[i]=(angle(i)+headingDeg+540)%360-180;
            values.panelTilt[i]=int(panelTilt(i));
            if(rearEnabled) values.rear[i]=rearView(i);
        }
        values.conversion=efficiency::systemFactor(*this);
        values.acLimitW=acLimitW();
        values.storageWh=storage();
        if(const auto* model=labModel())
        {
            // Configured stack limits override single-device or class estimates.
            // The common production path already applies yieldFactor once.
            values.backupLimitW=model->backupLimit;
            if(model->coupling==1)
            {
                // An AC battery sees only the microinverter's AC surplus.
                // Its own bidirectional limit never caps PV generation.
                const std::string_view key=model->key;
                const bool dedicated=key=="sbmaxac" && comparisonAC.watts>800;
                const int stream=streamACPowerW();
                const int inW=stream?stream:model->chargeLimit>0?model->chargeLimit:model->ac;
                const int outW=stream?stream:model->dischargeLimit>0?model->dischargeLimit:model->ac;
                if(key=="sbmaxac") values.backupLimitW=maxbank::backupW;
                // Independent converter and battery paths. A 400 W micro
                // remains a 400 W PV source after increasing the AC limit.
                values.acLimitW=std::min(acLimitW(),installedACW());
                values.batteryLimitW=std::min(acLimitW(),double(dedicated?maxACDedicatedW:outW));
                values.acChargeW=dedicated?maxACDedicatedW:inW;
                if(key=="hb1920ac") values.gridPortW=acLimitW();
                if(key=="msa2")
                {
                    values.acChargeW=msa2ConverterW();
                    values.batteryLimitW=std::min(acLimitW(),values.acChargeW);
                }
                if(key=="sf3000mixacplus" || key=="sf4000mixacplus")
                    values.acChargeW=std::min(acLimitW(),values.acChargeW);
            }
            else if(model->wh)
            {
                values.dcInputW=model->pv;
                const auto limits=storagecycle::defaultsFor(model->key);
                const double dcIn=model->chargeLimit>0?model->chargeLimit:limits.dcIn>0?limits.dcIn:model->wh*.5;
                values.dcChargeW=model->pv>0?std::min(double(model->pv),dcIn):dcIn;
                // Integrated VENUS D uses its grid-charge profile. acChargeW
                // is reserved for a separate AC-coupled inverter.
                if(model->coupling==2)
                {
                    values.batteryLimitW=model->ac;
                    values.batteryLeg=std::sqrt(efficiency::bufferTrip(model->key).percent*.01);
                }
                if(model->dischargeLimit>0) values.batteryLimitW=model->dischargeLimit;
                else if(limits.dcOut>0) values.batteryLimitW=std::min(double(model->ac),double(limits.dcOut));
            }

        }
        else
        {
        if(unit==21) values.batteryLimitW=7000.;
        if(map0())
        {
            const auto& inverter=mapSeries::model[map0Index()];
            values.dcInputW=inverter.pv;
            values.dcChargeW=3500.*map0Modules();
            values.batteryLimitW=std::min(values.dcChargeW,double(inverter.discharge));

        }
        // Per-head battery acceptance is independent of PV input and grid AC.
        // Only documented pack combinations raise it (research/spec/storage-aging-filled.md).
        if(singleE2700() && values.acLimitW>800)
        {
            // Expansion packs add capacity, not grid output.
            values.batteryLimitW=values.acLimitW;
            values.backupLimitW=1200.; // Separate off-grid socket.
        }
        // The docked MAX shares the stock and conversion profile below.
        // Only the original 4 Pro supplies PV inputs and power limits.
        for(int s=0;s<pvStations();++s)
        {
            const int id=stationUnit(s);
            const int installedPack=extensionWh(id,stationPack(s),stationPacks(s))>0?stationPack(s):-1;
            switch(id)
            {
                case solarbankMaxUnit:
                    values.dcInputW=maxbank::maxPV;
                    values.dcChargeW=maxbank::charge(packs);
                    values.batteryLimitW=maxbank::discharge(packs);
                    values.backupLimitW=maxbank::backupW;
                    break;
                case 2: values.dcInputW+=3600.; values.dcChargeW+=installedPack==1?3600.:1800.; break;
                case 3: values.dcInputW+=2640.; values.dcChargeW+=installedPack==3?2000.:1440.; break;
                case 4: values.dcInputW+=5000.; values.dcChargeW+=2500.; break;
                case 5:
                    values.dcInputW=hb4020PVW;
                    values.dcChargeW=std::min(values.dcInputW,hiBatteryStackW(true));
                    values.batteryLimitW=hiBatteryStackW(false);
                    // Outages run without PV. The independent 2500 W port
                    // cannot draw more than 2000 W from a single battery.
                    values.backupLimitW=values.batteryLimitW;
                    break;
                case 6:
                    // The 4020 AC retains its HMS-800. The signed grid port
                    // may pass that PV plus up to 2 kW from one battery.
                    values.acLimitW=std::min(acLimitW(),installedACW());
                    values.gridPortW=acLimitW();
                    values.acChargeW=hiBatteryStackW(false);
                    values.batteryLimitW=hiBatteryStackW(false);
                    values.backupLimitW=values.batteryLimitW;
                    break;
                case 7:
                    values.dcInputW+=2000.;
                    values.dcChargeW+=storagecycle::defaultsFor("streamultra").dcIn;
                    values.backupLimitW=1200.;
                    break;
                case 16: values.dcInputW+=5000.; values.dcChargeW+=installedPack==5?4000.:2500.; break;
                // SunEnergyXT 500 (standard). Grid-tied AC is 800 W.
                // Its 2400 W backup socket is not a second grid output.
                case 22: case 24: values.dcInputW=2500.; values.dcChargeW=2400.; break;
                // SolarFlow 2400 Pro. Only a signed trial may use the higher AC setting.
                case 23: values.dcInputW=3000.; values.dcChargeW=2400.; values.batteryLimitW=2400.; break;
                case 12: case 13: case 14: case 15:
                    values.dcInputW+=2.*installedACW(); values.dcChargeW+=5000.; break;
                case 21: values.dcInputW+=22500.; values.dcChargeW+=7000.; break;
                default: break;
            }
        }
        }
        if(groupedPV() || sunEnergyXT() || unit==23)
        {
            values.inputLimitW=sunEnergyXT()?625:unit==23?750:unit==2?900:1250;
            for(int i=0;i<std::min(count,12);++i)
                values.mppt[i]=static_cast<unsigned char>((lines[i].port<0?i:lines[i].port)%4);
        }
        if(stringInverter() && count>4)
        {
            values.strings=strings();
            if(count<=energy::maxPanels && values.strings>0)
                for(int i=0;i<count;++i)
                    values.seriesSlot[i]=static_cast<unsigned char>(1+std::clamp(lines[i].port,0,count-1));
            if(tigoLayoutOK(*this)) values.optimized=tigoMask;
            if(values.optimized && storagecycle::ownDrawEnabled()) values.optimizerW=standby::optimizerW();
        }
        // A rack can cast a shadow in an otherwise empty garden. Skip the
        // geometry entirely when every panel lies on the same flat plane.
        bool casts=items>0 && items<=capacity;
        if(!casts && count>1)
        {
            const auto first=center(0), facing=normal(0);
            for(int i=1;i<count && !casts;++i)
                casts=values.azimuth[i]!=values.azimuth[0] || values.panelTilt[i]!=values.panelTilt[0] ||
                    std::abs((center(i)-first).dot(facing))>1.e-6;
        }
        if(casts && items>=0 && items<=capacity)
        {
            auto& field=values.shadows;
            field.c=std::cos(headingDeg*rad);
            field.s=std::sin(headingDeg*rad);
            field.items=items;
            field.objects.resize(items);
            field.panels.resize(count);
            for(int i=0;i<items;++i)
            {
                const auto& d=decor[i];
                const auto p=surface(d.at);
                const double slope=d.item==Item::Skylight?std::tan(inclination(d.at.face)*rad):0.;
                const double rise=d.item==Item::Chimney?d.stackRise(inclination(d.at.face)):0.;
                field.objects[i]={int(d.item),p.x,p.y,p.z,depthOf(d),d.width(),d.height()+rise,d.eavesHeight(),slope};
                if(d.item==Item::Maple) field.objects[i].broadleafHalfHeight=Decor::crownHalfHeight(d.kind());
            }
            for(int i=0;i<count;++i)
            {
                const auto p=center(i)+normal(i)*(flex()?.125:1.5);
                const auto u=upAxis(i)*(panelHeight(i)/5.),v=sideAxis(i)*(panelWidth(i)/5.);
                field.panels[i]={p.x,p.y,p.z,u.x,u.y,u.z,v.x,v.y};
            }
        }
        if(hasACStore())
        {
            values.batteryLeg=std::sqrt(acStores[acStore].roundTrip);
            values.acLimitW=std::min(acLimitW(),installedACW());
            values.acChargeW=acStores[acStore].acIn;
            values.batteryLimitW=std::min(acLimitW(),double(acStores[acStore].acOut));
            if(const int stream=streamACPowerW())
            {
                values.acChargeW=stream;
                values.batteryLimitW=std::min(acLimitW(),double(stream));
            }
            else if(acStore==4 || acStore==5)
            {
                // German Mix AC+ settings apply to both directions.
                values.acChargeW=std::min(acLimitW(),values.acChargeW);
            }
            else if(solarbankMaxACStore())
            {
                // Raising a signed trial limit never raises the retained PV
                // inverter's nameplate. The AC battery sees surplus only.
                values.acChargeW=comparisonAC.watts>800?maxACDedicatedW:acStores[acStore].acIn;
                values.batteryLimitW=std::min(acLimitW(),double(maxACDedicatedW));
                values.backupLimitW=maxbank::backupW;
            }
        }
        values.storage=storagecycle::forBuild(*this);
        if(values.storage.count && values.storage.path==storagecycle::Path::DirectPV)
            values.storage.pvInverter=efficiency::conversion(*this).percent*.01;
        if(storagecycle::ownDrawEnabled()) values.storage.nightW=inverterNight().watts;
        if(!park()) values.inputs=pvplan::plan(*this);
        if(values.inputs.id(0)=="sf4000mixpro") values.strings=values.inputs.groups;
        if(balconyUnit>=0 && balconyUnit<deviceCount && balconyPanels>0 && balconyPanels<=2)
        {
            auto second=balconySystem().spec();
            values.acLimitW=std::min(values.acLimitW,energy::limitW);
            second.acLimitW=std::min(second.acLimitW,energy::limitW);
            values.balcony=std::make_shared<const energy::ArraySpec>(std::move(second));
        }
        const int acId=hasACStore()?acStore:sharedStore;
        if(values.balcony && acCoupledTrial())
        {
            // The trial's capacity is already in storageWh. Dispatch it
            // once on the common AC bus, behind both microinverters.
            values.acBranch={values.storageWh,values.acChargeW,values.batteryLimitW,
                values.batteryLeg,values.storage,true};
        }
        else if(hasAuxiliary() && acId>=0 && acId<acStoreCount)
        {
            const auto& model=acStores[acId];
            // Reuse the installed AC profile and its extensions where possible.
            // A new AC appliance has no share in the main unit's DC packs.
            auto& ac=values.acBranch;
            ac={hasACStore()?double(acStorageWh()):double(model.wh),double(model.acIn),
                double(model.acOut),std::sqrt(model.roundTrip),values.storage,hasACStore()};
            if(!hasACStore())
            {
                Build rack;
                rack.unit=0;
                rack.acStore=acId;
                rack.mount=unitAnchor();
                ac.profile=storagecycle::forBuild(rack);
                // Sharing the meter with two PV inverters does not double
                // the default plug setting of the separate AC battery.
                ac.outW=std::min(ac.outW,energy::limitW);
                if(acId==4 || acId==5) ac.inW=std::min(ac.inW,energy::limitW);
            }
            else
            {
                ac.inW=values.acChargeW;
                ac.outW=values.batteryLimitW;
            }
        }
        if(values.totalWh()>0.)
        {
            values.storage.chargeCeiling=powercontrol::charge(1.e12);
            values.storage.dischargeCeiling=powercontrol::discharge(1.e12);
        }
        return values;
    }
    // Distribute packs across controllers before applying the common
    // single-phase Gateway ceiling. A second pack adds capacity only.
    int streamACPowerW() const
    {
        int id=acStore;
        if(const auto* model=labModel()) id=standby::streamStore(model->key);
        const int heads=streamACHeads(id);
        if(!heads) return 0;
        const int n=pack==5 && packs>0 && packs<=acStackLimit(id,pack)?packs:0;
        int sum=0;
        for(int i=0;i<heads;++i) sum+=streamPacksAt(id,n,i)>0?3000:2500;
        return std::min(sum,7400);
    }
    // Slider endpoints are equipment sums before the operating setting,
    // temperature, available surplus or the separate household outlet cap.
    double storagePowerW(bool charging) const
    {
        double result=0.;
        if(const int stream=streamACPowerW()) result=stream;
        else if(solarbankMaxACStore() && comparisonAC.watts>800) result=maxACDedicatedW;
        else if(hasACStore()) result=charging?acStores[acStore].acIn:acStores[acStore].acOut;
        else if(powerDock()) result=charging?dockChargeW():dockDischargeW();
        else if(hiBatteryX() || hiBatteryAC()) result=hiBatteryStackW(charging && hiBatteryX());
        else if(storage()>0.)
        {
            const auto s=spec();
            if(unit==4 && !paired()) result=2500.;
            else if(unit==2 && !paired() && !charging) result=1200.;
            else if(charging && s.dcChargeW>0.) result=s.dcChargeW;
            else if(charging && s.acChargeW>0.) result=s.acChargeW;
            else if(s.batteryLimitW>0.) result=s.batteryLimitW;
            else result=std::min(s.busLimitW(),s.storageWh*.5);
            if(charging && !paired())
            {
                // Include documented AC input for units with a separate
                // grid-charging mode. Never add AC to their DC rating.
                struct Input { bool supported=false; double chargeW=0.; };
                const auto grid=[&]() -> Input {
                    if(s.storage.count!=1 || !s.storage.device[0]) return {};
                    const auto id=s.storage.device[0]->id;
                    const auto& b=*this;
#include "SolarGridDevices.inl"
                    return {};
                };
                result=std::max(result,grid().chargeW);
            }
        }
        if(balconyUnit>=0 && balconyUnit<deviceCount) result+=balconySystem().storagePowerW(charging);
        if(sharedStore>=0 && sharedStore<acStoreCount && !hasACStore())
            result+=charging?acStores[sharedStore].acIn:acStores[sharedStore].acOut;
        return result;
    }
    double storageChargeW() const { return storagePowerW(true); }
    double storageDischargeW() const { return storagePowerW(false); }
    int column(Policy mode) const
    {
        if(!storage() || mode==Policy::Direct) return 0;
        if(hasACStore() || labModel() || unit>=12 || packs>0 || paired()) return mode==Policy::Reserve?10:9;
        const int base=unit==2?1:unit==4?5:(unit==5 || unit==6)?7:3;
        return base+(mode==Policy::Reserve?1:0);
    }
    mutable energy::Annual cache{};
    const energy::Annual& forecast() const
    {
        cache.update(spec());
        return cache;
    }
    double usedYear(Policy mode) const { return forecast().usedKWh[column(mode)]; }
    double kWhMonth(int month,Policy mode=Policy::Direct) const
    {
        const auto& projection=forecast();
        const int m=std::clamp(month,0,11);
        return projection.pvKWh[m]+projection.capturedKWh[m][column(mode)];
    }
    double juneW(int h) const { return forecast().juneW[h]; }
    double deck(double x) const
    {
        if(!roof() && !balcony()) return 0.;
        return platform()+std::max(0.,x)*std::tan(pitch()*rad);
    }
    V run(int i) const { return {std::cos(angle(i)*rad),std::sin(angle(i)*rad),0.}; }
    V sideAxis(int i) const { const auto a=run(i); return {-a.y,a.x,0.}; }
    V upAxis(int i) const { return run(i)*std::cos(panelTilt(i)*rad)+V{0.,0.,std::sin(panelTilt(i)*rad)}; }
    V normal(int i) const { return run(i)*(-std::sin(panelTilt(i)*rad))+V{0.,0.,std::cos(panelTilt(i)*rad)}; }
    double across(int i) const {
        if(pose[i].site!=Site::Park) return pose[i].across;
        // The small terrace has no spare width on either side of a
        // centred rigid panel. Leave one full bay clear for a later order.
        if(balcony() && compactRows && count==1 && !flex()) return .5*(width()+gap())+pose[i].across;
        const int span=cols();
        const int used=compactRows?span:std::min(span,count-(i/span)*span);
        return (i%span-.5*(used-1))*(width()+gap())+pose[i].across; }
    V balconyStand(int i) const { return {92.,across(i),platform()+85.}; }
    // A balcony module hangs from the handrail, 126.1 cm above the deck
    // boards. Its lower edge stays balconyClear above the boards, so it never
    // reaches the slab or its fascia and a gap shows from every camera. The
    // seat is raised for that where needed, at most until the upper edge
    // stands 2 cm above the handrail.
    static constexpr double balconyClear=12.;
    double balconyReach(double high,double seat) const
    {
        const double s=std::sin(wallAngle*rad), c=std::cos(wallAngle*rad);
        const double half=.5*high, thick=flex()?.125:1.5;
        const double wanted=(126.1-balconyClear+(4.2-thick)*c)/s-half;
        return std::min(seat,std::max(wanted,half-2.));
    }
    // Lower edge above the deck boards for a module of this height.
    double balconyLowEdge(double high,double seat) const
    {
        const double s=std::sin(wallAngle*rad), c=std::cos(wallAngle*rad);
        const double thick=flex()?.125:1.5;
        return 126.1-(balconyReach(high,seat)+.5*high)*s+(4.2-thick)*c;
    }
    // False for a module that is too tall for the railing, such as a framed
    // module turned upright: it would hang past the balcony floor.
    bool balconyFits(double high) const { return balconyLowEdge(high,1.e9)>=balconyClear-.01; }
    V balconySeat(int i) const
    {
        const double s=std::sin(panelTilt(i)*rad), c=std::cos(panelTilt(i)*rad);
        const double reach=balconyReach(panelHeight(i),64.2+(transposed(i)?.5*(panelHeight(i)-height()):0.));
        return {balconyFront()-reach*c-4.2*s,across(i),balconyDeck()+126.1-reach*s+4.2*c};
    }
    // Maintain the 14.8 cm minimum distance along the roof normal at
    // the closer frame edge. The two rail elevations differ on a tilted rack.
    double tileLift(int i) const
    {
        const double slope=tilePitch();
        return (14.8+.5*panelHeight(i)*std::abs(std::sin((panelTilt(i)-slope)*rad)))/std::cos(slope*rad);
    }
    V center(int i) const
    {
        const double s=std::sin(panelTilt(i)*rad), c=std::cos(panelTilt(i)*rad), y=across(i);
        if(pose[i].site!=Site::Park)
        {
            const auto location=panelSite(i);
            const double x=pose[i].up;
            if(location==Site::Balcony) return staged?balconyStand(i):balconySeat(i);
            if(transposed(i))
            {
                if(wall()) return {341.-55.7*c-3.3*s-standOffset,y,x-(x-107.)*standOffset/124.};
                if(fence()) return {338.7,y,x};
            }
            if(location==Site::Wall) return {house().front-2.6-55.7*c-3.3*s,y,x};
            const double floor=panelRoof(i)?house().roofZ(x):0.;
            return {x,y,floor+(location==Site::Tile?tileLift(i):5.+.5*panelHeight(i)*s+1.5*c)};
        }
        if(wall()) return {341.-55.7*c-3.3*s-standOffset, y, 136.+pose[i].up-(29.+pose[i].up)*standOffset/124.};
        if(fence()) return {338.7,y,92.+pose[i].up};
        if(balcony()) return staged?balconyStand(i):balconySeat(i);
        const double x=rowX(i)+pose[i].up*std::cos(pitch()*rad);
        return {x,y,deck(x)+(tile()?tileLift(i):5.+.5*panelHeight(i)*s+1.5*c)};
    }
    V local(int i,double u,double v,double n) const
    {
        return center(i)+upAxis(i)*u+sideAxis(i)*v+normal(i)*n;
    }
    Home house() const;
    double twinY() const { return 2.*house().halfWidth+(roof()?4.:8.); }
    int openings(Opening (&panes)[8]) const;
    Face workFace() const { return roof()?Face::Roof:balcony()?Face::Terrace:wall()?Face::Facade:Face::Ground; }
    bool has(Face f) const;
    Bounds limits(Face f) const;
    double inclination(Face f) const;
    double unitInclination() const { return solarbankMax()?0.:inclination(unitAnchor().face); }
    V surface(Anchor a) const;
    V out(Face f) const;
    bool pickSurface(V origin,V ray,Anchor& hit,Face only=Face::Auto) const;
    Anchor unitAnchor() const;
    Anchor acStoreAnchor() const
    {
        auto at=unitAnchor();
        at.v+=acStoreOffset;
        // A17E2 is floor-standing even when the microinverter is on
        // the wall. The wall brackets prevent tipping and carry no shelf.
        // https://www.ankersolix.com/de/products/a17e23z1-90
        if(solarbankMaxACStore() && at.face==Face::Facade)
        {
            at.face=balcony()?Face::Terrace:Face::Ground;
            at.u=house().front-acrack::floorX;
        }
        return at;
    }
    V unitAt(double x,double y,double z) const;
    V maxDockAt(double x,double y,double z) const;
    V acAt(double x,double y,double z) const;
    V unitPos() const { return unitAt(0.,0.,0.); }
    Face outletFloor() const
    {
        return design.acFloor!=Face::Auto?design.acFloor:has(Face::EG)?Face::EG:Face::OG;
    }
    Anchor outletAnchor() const { return {design.acFloor,design.acX,design.acY}; }
    V homeOutlet(Anchor point) const
    {
        if(!indoor(point.face))
            return {park()?590.:house().front,balcony()?-158.:roof()?std::max(-460.,26.-house().halfWidth):-460.,balcony()?platform()+80.:80.};
        const auto base=surface({point.face,house().front+point.u,point.v});
        return base+V{0.,0.,design.wallOutlet(point.u,point.v)?80.:3.};
    }
    V homeOutlet() const { return homeOutlet(outletAnchor()); }
    V exteriorSocket() const
    {
        // The backplate clears the rainwater pipe even on a narrow shell.
        auto at=homeOutlet();
        at.y=std::max(at.y,26.-house().halfWidth);
        at.x-=7.28;
        return at;
    }
    V acOrigin() const;
    V acStoreOrigin() const;
    aclead::Rule acRule() const;
    aclead::Result acLead(Anchor point,bool owns15=false) const;
    aclead::Result acStoreLead(Anchor point,bool owns15=false) const;
    bool acLeadsFit(Anchor point) const;
    bool seedACLead();
    // Pre-formed lead rules must never change historic half-metre invoices.
    V legacyACOrigin() const
    {
        if(!solarbankMax()) return unitAt(-3.,0.,48.);
        const auto socket=maxbank::ac(false,packs);
        return unitAt(socket.x,socket.y,maxbank::base+socket.z);
    }
    double acDistance(Anchor point) const
    {
        const auto d=acOrigin()-homeOutlet(point);
        return std::abs(d.x)+std::abs(d.y)+std::abs(d.z);
    }
    int legacyACHalfMetres(Anchor point) const
    {
        const auto d=legacyACOrigin()-homeOutlet(point);
        const double cm=std::abs(d.x)+std::abs(d.y)+std::abs(d.z);
        if(!std::isfinite(cm) || cm>1.e7) return 0;
        return std::max(2,int(std::ceil(cm/50.)));
    }
    int acHalfMetres(Anchor point) const
    {
        const double cm=acDistance(point);
        if(!std::isfinite(cm) || cm>1.e7) return 0;
        return std::max(2,int(std::ceil(cm/50.)));
    }
    bool setOutlet(Anchor point)
    {
        if(!design.outletOK(*this,point.face,point.u,point.v) || !acLeadsFit(point)) return false;
        design.acFloor=point.face;
        design.acX=point.u;
        design.acY=point.v;
        return true;
    }
    // Transient archive status. Only a read of an existing paid layout may
    // request its historic footprint, never a new order or placement.
    bool legacyEquipment=false, equipmentAdjusted=false;
    // Transient archive status. A layout paid for before the railing check
    // may hold a framed module upright on the balcony. It keeps its place;
    // no new placement or rotation may produce one.
    bool balconyKept=false;
    // LUNA S1 enclosure only. The secondary stand contributes another 3 cm.
    double lunaHeight() const { return luna()?15.+36.*(unit==21?2:map0Modules()):0.; }
    double equipmentHeight(int station) const;
    bool equipmentFits(Anchor at,int station,bool previous=false) const;
    bool unitOK() const;
    bool legacyUnitOK() const;
    Anchor unitInsideFloor(Anchor at) const
    {
        if(at.face==Face::Ground) return clearPlanters(at);
        if(indoor(at.face))
        {
            const auto room=limits(at.face);
            at.u=std::clamp(at.u,room.lo+30.,room.hi-30.);
            at.v=std::clamp(at.v,49.-room.side,room.side-49.);
        }
        return at;
    }
    // Shared by native placement and the portable 3D experiment.
    bool stationFits(double offset) const
    {
        auto at=unitAnchor();
        at.v+=offset;
        // Locate each original bare stand independently of later packs.
        // Never slide a paid station elsewhere to make a taller stack fit.
        return equipmentFits(at,-1);
    }
    bool legacyStationFits(double offset) const
    {
        auto at=unitAnchor();
        at.v+=offset;
        return equipmentFits(at,0,true);
    }
    double peerSide(bool previous=false) const
    {
        const auto anchor=unitAnchor();
        const double inward=anchor.v<0.?1.:-1.;
        for(double direction:{inward,-inward})
        {
            const double offset=direction*(dualHMS() || luna()?74.:dock==2?72.:maxDocked()?maxDockSpacing:103.);
            if(previous || legacyEquipment?legacyStationFits(offset):stationFits(offset)) return direction;
        }
        return inward;
    }
    double stationOffset(int s,bool previous=false) const
    {
        if(s<1 || s>2) return 0.;
        const double step=peerSide(previous)*(dualHMS() || luna()?74.:dock==2?72.:maxDocked()?maxDockSpacing:103.);
        if(s==1) return step;
        // Keep the installed pair and hub in place. Try the adjoining
        // slots first, then skip obstructions such as a window or lift.
        for(int slot:{2,-1,-2,3,-3,4,-4})
            if(previous || legacyEquipment?legacyStationFits(slot*step):stationFits(slot*step)) return slot*step;
        return 2.*step; // no free slot, rejected before billing
    }
    bool acStorePositionOK() const;
    bool legacyACStorePositionOK() const;
    bool sceneOK() const;
    bool placeUnit(Face f);
    bool switchSurface(int by);
    int addItem(Item item);
    void removeItem(int i);
    void moveItem(int i,double du,double dv);
    bool itemOK(int i,bool beforePanels=false) const;
    double depthOf(const Decor& d) const;
    bool hitsRoofObject(double x,double y,double halfX,double halfY,int skip=-1) const;
    bool blocksWalk(double x,double y) const;
    V liftPos(double t) const
    {
        if(balcony()) return {108.,120.,platform()+93.};
        const double x=roof()?-26.:101.;
        const double z=roof()?(tile()?114.:93.)+platform()*t:deck(x)+93.;
        return {x,liftSide(),z};
    }

    // Only coplanar R059 neighbours with a 22 mm gap form a shared seam.
    // The greater index owns the seam, so both panels are present when it is fixed.
    int neighbor(int i,int side) const
    {
        if(panelSite(i)!=Site::Tile) return -1;
        for(int k=0;k<count;++k)
            if(k!=i && panelSite(k)==Site::Tile && portrait(k)==portrait(i) && std::abs(center(k).x-center(i).x)<.001 &&
               std::abs(across(k)-across(i)-side*(panelWidth(i)+panelGap(i)))<.001) return k;
        return -1;
    }
    int clampCount(int i) const
    {
        if(panelSite(i)==Site::Fence) return 12;
        if(panelSite(i)!=Site::Tile) return 4;
        return (neighbor(i,-1)<i?2:0)+(neighbor(i,1)<i?2:0);
    }
    // The sample four-module R059 drawing has four hooks per rail, spaced
    // 140 cm apart. The ordering is spatial, even after a drag or swap.
    int adjacentCount(int i,int side,int before=energy::maxPanels) const
    {
        int n=0;
        while(n<count-1 && (i=neighbor(i,side))>=0 && i<before) ++n;
        return n;
    }
    int rowSize(int i,int before=energy::maxPanels) const { return 1+adjacentCount(i,-1,before)+adjacentCount(i,1,before); }
    bool sharedHooks(int i,int before=energy::maxPanels) const { return portrait(i) && rowSize(i,before)>1; }
    // Rails always run across the slope. One stock length carries two
    // portrait modules side by side but only one landscape module, which is
    // about 1.5 times as wide. A landscape module therefore starts its own
    // pair of rails and every landscape seam gets a connector.
    bool railStart(int i) const { return panelSite(i)==Site::Tile && (!portrait(i) || adjacentCount(i,-1)%2==0); }
    bool sleeve(int i) const { return neighbor(i,1)>=0 && (!portrait(i) || adjacentCount(i,-1)%2==1); }
    // Coupling an extension rail does not move a hook already fixed to
    // a rafter. Traverse only the neighbours present at installation.
    double hookPosition(int i,int side,int before=energy::maxPanels) const
    {
        const int n=rowSize(i,before);
        if(n==1 || !portrait(i)) return side*.31*panelWidth(i);
        return (adjacentCount(i,-1,before)-.5*(n-1))*std::min(140.-panelWidth(i)-panelGap(i),73.2/(n-1));
    }
    int joints(int i,Step phase,int before=energy::maxPanels) const
    {
        if(phase==Step::Clamp) return clampCount(i);
        if(phase==Step::Brace) return 2;
        if(phase==Step::WallAnchor) return 4;
        if(phase!=Step::Bolts || panelSite(i)==Site::Wall || panelSite(i)==Site::Fence) return 0;
        return panelSite(i)==Site::Balcony || (panelSite(i)==Site::Tile && sharedHooks(i,before)) ? 2 : 4;
    }
    V wallTop(int i,int side) const { return local(i,55.7,side*rackV(i),-3.3); }
    V wallBottom(int i,int side) const { return wallTop(i,side)+V{0,0,-88.8}; }
    V foot(int i,int row,int side) const
    {
        auto p=local(i,row*holeU(),side*rackV(i),-1.5)+run(i)*(row<0 ? 5.8 : -8.3);
        p.z=(panelRoof(i)?house().roofZ(p.x):0.)+1.2;
        return p;
    }
    V balconyRail(int i,int side) const
    {
        return {balconyFront()-3.,across(i)+side*(wallAngle==90 ? .5*panelWidth(i)-9.5 : hookV(i)),balconyDeck()+34.2};
    }
    V handrailHook(int i,int side) const
    {
        const V at{balconyFront(),across(i)+side*hookV(i),balconyDeck()+128.8};
        return staged?at+(balconyStand(i)-balconySeat(i)):at;
    }
    V armEnd(int i,int side) const
    {
        const V at=balconyRail(i,side);
        return staged?at+(balconyStand(i)-balconySeat(i)):at;
    }
    Joint fixed(int i,int j,Step phase,int before=energy::maxPanels) const
    {
        int side=(j%2)?1:-1;
        // Once the panel is hung, secure both hooks before the lower ends.
        const int firstRow=panelSite(i)==Site::Balcony?1:-1;
        const int row=j<2?firstRow:-firstRow;
        const V n=normal(i);
        if(phase==Step::WallAnchor)
            return {Hardware::Anchor,wallBottom(i,side)+V{1.4,0.,row<0?12.:78.5},{-1.,0.,0.},side,row};
        if(phase==Step::Brace)
        {
            const V arm=local(i,-35.3,side*rackV(i),-3.3);
            const V start=wallBottom(i,side)+V{0.,0.,1.8};
            const double len=(arm-start).size();
            return {Hardware::Telescopic,start+(arm-start)*(std::min(23.,len*.72)/len)+V{0.,side*1.6,0.},
                    {0.,double(side),0.},side,0};
        }
        if(phase==Step::Bolts)
        {
            if(panelSite(i)==Site::Balcony) return {Hardware::BalconyRail,balconyRail(i,side)+V{6.,0.,0.},{1.,0.,0.},side,0};
            if(panelSite(i)==Site::Tile)
            {
                const int rail=sharedHooks(i,before) ? (j==0?-1:1) : row;
                return {Hardware::TileAdapter,local(i,rail*.25*panelHeight(i)+4.1,hookPosition(i,side,before),-4.385),n,side,rail};
            }
            return {Hardware::FootPlate,foot(i,row,side)+V{0.,0.,2.2},{0.,0.,1.},side,row};
        }
        if(panelSite(i)==Site::Fence)
        {
            if(j<8)
            {
                const double cols[]={-panelWidth(i)*.5+3.5,-panelWidth(i)*.16,panelWidth(i)*.16,panelWidth(i)*.5-3.5};
                const int edge=j<4?-1:1;
                return {Hardware::Strap,local(i,edge*(panelHeight(i)*.5+.5),cols[j%4],.75),n,0,edge};
            }
            const int edge=j<10?-1:1;
            return {Hardware::Strap,local(i,side*panelHeight(i)*.18,edge*(panelWidth(i)*.5+.5),.75),n,edge,0};
        }
        if(panelSite(i)==Site::Tile)
        {
            side=(neighbor(i,-1)<i && j<2)?-1:1;
            const int other=neighbor(i,side);
            const int rail=(j%2)?1:-1;
            return {other<0?Hardware::EndClamp:Hardware::MidClamp,
                local(i,rail*panelHeight(i)*.25,side*(panelWidth(i)*.5+(other<0?1.5:1.1)),2.9),n,side,rail,other};
        }
        if(panelSite(i)==Site::Balcony && wallAngle==90 && row<0)
            return {Hardware::EndClamp,local(i,-27.7,side*(panelWidth(i)*.5+1.5),2.9),n,side,row};
        if(panelSite(i)==Site::Balcony)
        {
            if(row>0) return {Hardware::Hook,handrailHook(i,side)+V{3.5,0.,-5.},{1.,0.,0.},side,row};
            return {Hardware::Arm,armEnd(i,side)+V{0.,side*2.,0.},{0.,double(side),0.},side,row};
        }
        const auto kind=panelSite(i)==Site::Wall?Hardware::WallFrame:Hardware::RearFrame;
        return {kind,local(i,row*holeU(),side*rackV(i),-3.2),n*(-1.),side,row};
    }
    V access(int i,int j,Step phase) const
    {
        const Joint a=fixed(i,j,phase);
        // A visible pick point outside the glass opens the rear service view.
        if(a.rear() || phase==Step::WallAnchor || phase==Step::Brace)
            return local(i,(a.row>0?1.:-1.)*(panelHeight(i)*.5+4.),a.side*rackV(i),0.);
        return a.pos;
    }

    // Positioning constraints are for game collision and clipping only.
    double halfRun() const { return height()*.5*std::cos(tilt()*rad); }
    double rowGap() const { return vertical()?7.:tile()?(compactRows?2.2*std::cos(tilt()*rad):12.):5.; }
    bool parallel(int i,int k) const { return (angle(i)-angle(k))%180==0; }
    double extent(int i,V axis) const
    {
        return std::abs(axis.dot(run(i)))*panelHalfRun(i)+std::abs(axis.dot(sideAxis(i)))*.5*panelWidth(i);
    }
    bool separated(int i,int k,double extra) const
    {
        const auto diff=center(k)-center(i);
        for(V axis:{run(i),run(k),sideAxis(i),sideAxis(k)})
            if(std::abs(diff.dot(axis))+.001>=extent(i,axis)+extent(k,axis)+extra) return true;
        return false;
    }
    bool layoutOK(bool legacy=false) const
    {
        if(!mountAnglesOK() || !dimensionsOK() || count<1 || count>energy::maxPanels || unit<0 || unit>=deviceCount ||
           !systemOK() || !zonesOK() || !sceneOK() || !(legacy?legacyUnitOK():unitOK()) ||
           !design.valid(*this)) return false;
        if(hasACStore() && !(legacy?legacyACStorePositionOK():acStorePositionOK())) return false;
        int used[int(Site::Park)+1]{};
        for(int i=0;i<count;++i)
        {
            const auto s=panelSite(i);
            if(s<Site::Fence || s>Site::Park || ++used[int(s)]>sitePanelLimit(s) || !panelPositionOK(i)) return false;
            const auto c=center(i);
            const int left=neighbor(i,-1), right=neighbor(i,1);
            for(int k=0;k<i;++k)
            {
                if(s!=panelSite(k)) continue;
                if(s==Site::Tile && (left==k || right==k)) continue;
                if(panelVertical(i))
                {
                    if(std::abs(c.y-center(k).y)+.001<.5*(panelWidth(i)+panelWidth(k))+panelGap(i) &&
                       std::abs(c.z-center(k).z)+.001<.5*(panelHeight(i)+panelHeight(k))+panelRowGap(i)) return false;
                }
                else if(compactRows && s==Site::Tile)
                {
                    // Independent rails need space at their left and right
                    // ends. Rows along the pitch can sit much closer.
                    if(std::abs(c.x-center(k).x)+.001<panelHalfRun(i)+panelHalfRun(k)+panelRowGap(i) &&
                       std::abs(c.y-center(k).y)+.001<.5*(panelWidth(i)+panelWidth(k))+12.) return false;
                }
                else if(!separated(i,k,panelRowGap(i)))
                {
                    // Parallel racks can close the side gap. Front/rear feet
                    // and racks at different angles retain the full clearance.
                    if(!compactRows || !panelBallast(i) || !parallel(i,k) ||
                       std::abs((c-center(k)).dot(sideAxis(i)))+.001<.5*(panelWidth(i)+panelWidth(k))+panelGap(i)) return false;
                }
            }
        }
        return true;
    }
    void move(int i,double du,double dv)
    {
        if(i==count)
        {
            mount=unitAnchor();
            const auto edges=limits(mount.face);
            mount.u=std::clamp(mount.u+du*std::cos(inclination(mount.face)*rad),edges.lo,edges.hi);
            mount.v=std::clamp(mount.v+dv,-edges.side,edges.side);
            mount=unitInsideFloor(mount);
            return;
        }
        if(transposed(i))
        {
            const auto edges=panelBounds(site);
            pose[i].across=std::clamp(pose[i].across+dv,-edges.side,edges.side);
            if(!balcony()) pose[i].up=std::clamp(pose[i].up+du*std::cos(pitch()*rad),edges.lo,edges.hi);
            return;
        }
        // Offsets are relative to each module's preset slot, not the site
        // centre. On a large array even opposite corners must be reachable.
        const double span=compactRows && large()?panelSide()*2.:820.+(roof()?std::max(0,widthStep)*sizeStep:0.);
        const double depth=compactRows && large()?roofRun()/std::cos(pitch()*rad):
            270.+(tile()?std::max(0,depthStep)*sizeStep*.5/std::cos(pitch()*rad):0.);
        pose[i].across=std::clamp(pose[i].across+dv,-span,span);
        if(!balcony()) pose[i].up=std::clamp(pose[i].up+du,-depth,depth);
    }
    void turn(int i,int direction)
    {
        if(i>=count) return;
        if(panelBallast(i)) pose[i].yaw=(pose[i].yaw+360+15*direction)%360;
    }
    // side = +/-1 is the explicit F/G command. A drag (0) only considers
    // nearby matches and never changes the chosen module orientation.
    bool snap(int i,int side=0)
    {
        if(i<0 || i>=count || count<2) return false;
        constexpr double reach=15.; // cm, measured on the working surface
        const double slope=std::cos(pitch()*rad);
        const auto origin=center(i);
        const auto initial=pose[i];
        double best=side?1.e12:reach*reach+.000001;
        Pose result=initial;
        bool found=false;
        auto consider=[&](V correction,int yaw)
        {
            const double distance=correction.dot(correction);
            if(distance>=best) return;
            const Pose candidate{initial.up+correction.x*(transposed(i)?slope:1.),initial.across+correction.y,yaw,initial.site};
            pose[i]=candidate;
            const bool valid=layoutOK();
            pose[i]=initial;
            if(!valid) return;
            best=distance;
            result=candidate;
            found=true;
        };
        constexpr double guide=5.;
        double along=guide,acrossGuide=guide;
        const auto forward=run(i),right=sideAxis(i);
        for(int k=0;k<count;++k)
        {
            if(k==i || (!side && !parallel(i,k))) continue;
            const auto delta=center(k)-origin;
            // Use world centres so slots from different preset rows align.
            const V offset{vertical()?delta.z:delta.x/slope,delta.y,0.};
            const int yaw=side?angle(k):initial.yaw;
            const double stride=vertical()?.5*(panelHeight(i)+panelHeight(k))+rowGap():
                (panelHalfRun(i)+panelHalfRun(k)+rowGap())/slope;
            const double spacing=.5*(panelWidth(i)+panelWidth(k))+(tile() && portrait(i)!=portrait(k)?12.:gap());
            for(int sign:{-1,1})
            {
                if(!side || side==sign) consider(offset+sideAxis(k)*(sign*spacing),yaw);
                if(!side && !balcony() && !fence()) consider(offset+run(k)*(sign*stride),yaw);
                // The first module of a new row may have only a diagonal
                // neighbour. Continue that grid without linking the rails.
                if(!side && tile() && large() && compactRows &&
                   std::abs(std::abs(offset.x)-stride)<=reach &&
                   std::abs(offset.y+sign*spacing)<=reach)
                    consider({offset.x-std::copysign(stride,offset.x),offset.y+sign*spacing,0.},yaw);
            }
            if(std::abs(offset.dot(forward))<std::abs(along)) along=offset.dot(forward);
            if(std::abs(offset.dot(right))<std::abs(acrossGuide)) acrossGuide=offset.dot(right);
        }
        // Away from a joint, straighten one line without forcing a gap or
        // changing rows. Only fall back to a single axis if the crossing fails.
        if(!side && !found)
        {
            const bool u=along!=guide && std::abs(along)>.00001;
            const bool v=acrossGuide!=guide && std::abs(acrossGuide)>.00001;
            if(u && v) consider(forward*along+right*acrossGuide,initial.yaw);
            if(!found)
            {
                if(u) consider(forward*along,initial.yaw);
                if(v) consider(right*acrossGuide,initial.yaw);
            }
        }
        pose[i]=result;
        return found;
    }
    void switchPort(int i,int by)
    {
        if(i<0 || i>=count) return;
        const int n=grouped()?count:inputs();
        const int dst=(lines[i].port+n+by)%n;
        for(int j=0;j<count;++j) if(lines[j].port==dst) lines[j].port=lines[i].port;
        lines[i].port=dst;
    }
    V ballastBlock(int i,int slot) const
    {
        const int row=slot<2?-1:1, side=slot%2?1:-1;
        // The 20 degree kit uses offsets +29/-20 cm. At steep tilts the
        // shoes approach each other, so separate the two 27.5 cm blocks.
        // At shallow tilts the near corner also needs headroom below glass.
        double off=row<0?29.:-20.;
        if(panelBallast(i) && panelTilt(i)!=20.)
        {
            const double a=panelTilt(i)*rad;
            const double spacing=2.*holeU()*std::cos(a)-5.8-8.3;
            const double rear=std::min(20.,(spacing-29.)*.5);
            const double low=13.75+5.2/std::tan(a)-5.8-(.5*panelHeight(i)-holeU())*std::cos(a);
            off=row<0?std::clamp(29.,low,spacing-rear-29.):-rear;
        }
        return foot(i,row,side)+run(i)*off+V{0.,0.,4.14};
    }
    V stoneDepot(int i,int slot) const
    {
        const double x=roof()?55.:39.;
        return {x,across(i),deck(x)+14.4+(3-slot)*7.9};
    }
    V cableSeat(int i,int side) const
    {
        if(panelSite(i)==Site::Tile) return local(i,-.25*panelHeight(i)+2.92,side*panelWidth(i)*.24,-3.44);
        if(panelSite(i)==Site::Balcony) return balconyRail(i,side)+V{1.6,0.,2.8};
        return foot(i,1,side)-run(i)*3.35+V{0.,0.,1.36};
    }
    V wireStart(int i) const { return local(i,0.,0.,panelSite(i)==Site::Fence?-1.:-5.); }
    V wireFinish(int i) const;
    V bendPoint(int i,int index) const;
    bool endsIndoors(int i) const;
    int insertBend(int i,Anchor point);
    int addBend(int i,Face floor=Face::Auto);
    void moveBend(int i,int k,double du,double dv);
    void eraseBend(int i,int k);
    Wire route(int i) const;
    double wireLength() const;
    double purchasedWireLength() const;
    bool bestChannels();
    double optimize(bool moveUnit);
    bool canWalk(double x,double y,bool upper,bool installedZone) const
    {
        const double side=balcony()?192.:roof() && upper?house().halfWidth-(large()?5.:25.):large()?605.:585.;
        if(std::abs(y)>side) return false;
        if(!upper && roof()) return x>=-660. && x<=-65.;
        if(blocksWalk(x,y)) return false;
        const double end=roof()?guardX()-(large()?17.:18.):wall()||fence()?245.:balcony()?150.:large()?688.:594.;
        if(x<(roof()||balcony()?36.:-355.) || x>end) return false;
        if(!roof() && std::abs(y-liftY)<59. && std::abs(x-101.)<122.) return false;
        if(installedZone && !vertical())
            for(int i=0;i<count;++i)
            {
                const V d=V{x,y,0.}-center(i);
                if(std::abs(d.dot(run(i)))<panelHalfRun(i)+17. && std::abs(d.dot(sideAxis(i)))<.5*panelWidth(i)+17.) return false;
            }
        return true;
    }
};

// Keep the requested position separate from the displayed one. Incremental
// mouse deltas and repeated key taps must be able to leave a snapped edge,
// cross an occupied slot and reach another free slot without moving a neighbour.
struct PanelMotion
{
    int panel=-1;
    Pose wanted{};
    bool snapped=false, blocked=false, fine=false;
    bool advance(Build& b,int i,double du,double dv,bool precision)
    {
        if(i<0 || i>=b.count || std::abs(du)+std::abs(dv)<.00001) return false;
        const auto previous=b.pose[i];
        if(panel!=i || (precision && !fine)) wanted=previous;
        panel=i;
        fine=precision;
        b.pose[i]=wanted;
        b.move(i,du,dv);
        wanted=b.pose[i];
        snapped=!precision && b.snap(i);
        blocked=!snapped && !b.layoutOK();
        if(blocked) b.pose[i]=previous;
        return std::abs(b.pose[i].up-previous.up)+std::abs(b.pose[i].across-previous.across)>.000001;
    }
};

}

#include "SolarYard.inl"
#include "SolarRoofSeat.inl"
#include "SolarJackets.h"
#include "SolarWire.inl"
#include "SolarACClearance.inl"
#include "SolarACRoutes.inl"
#include "SolarShade.inl"
#include "SolarAutoLayout.inl"
