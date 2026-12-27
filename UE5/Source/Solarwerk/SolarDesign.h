#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

// The editable start layout and the household share one catalogue and the
// same centimetres from the facade. Scene geometry lives in SolarRooms.h.
namespace solar
{
struct Build;
struct V;
enum class Face { Ground, Terrace, Facade, Roof, Rear, EG, OG, Auto };
struct RoomSpot { double x, y, z; };
inline constexpr RoomSpot controls[]={
    {594.,-365.,124.}, {626.,191.,108.}, {595.,-245.,68.},
    {271.,-358.,48.}, {228.,354.,146.}, {626.,-65.,94.}
};

struct RoomModel
{
    int watts, start, end;
    double x,y,depth,width,height;
    int startMinute=0, endMinute=0;
};
// Mean power while running, in-game examples. The first six entries define
// the starter household. Later devices add load without reducing base demand.
inline constexpr RoomModel catalogue[]={
    {  32, 0, 0,627.,-365.,74., 60.,186.}, // refrigerator
    {  90,19,23,630., 191.,58.,150.,150.}, // TV
    { 480,13,15,624.,-245.,80., 60., 90.}, // dishwasher
    { 350,10,12,302.,-358.,74., 60., 85.}, // washing machine
    {  65,18,23,228., 354.,50., 50.,165.}, // floor lamp
    {1450,18,19,626., -65.,76., 60.,108.}, // oven and cooktop
    { 180, 9,17,  0.,   0.,70.,122.,125.}, // computer and desk
    {  45,14,18,  0.,   0.,44., 48.,138.}, // standing fan
    { 485,11,13,302.,-358.,74., 60., 85.}, // dryer
    {   0, 0, 0,  0.,   0.,96.,172., 90.}, // sofa
    {   0, 0, 0,  0.,   0.,40., 94.,172.}, // bookcase
    {   0, 0, 0,  0.,   0.,64., 82., 60.}, // side table
#define SOLAR_APPLIANCE(Key,Label,W,A,B,M,N,Width,Depth,Height) {W,A,B,0.,0.,Depth,Width,Height,M,N},
#include "SolarAppliances.inl"
#undef SOLAR_APPLIANCE
    {0,0,0,0.,0.,208.,160.,103.}, // double bed
    {0,0,0,0.,0., 80.,160.,206.}, // wardrobe
    {0,0,0,0.,0.,158.,184., 91.}, // dining table and chairs
#define SOLAR_DECOR(Key,Label,D,W,H) {0,0,0,0.,0.,D,W,H},
#include "SolarDecorList.inl"
#undef SOLAR_DECOR
};
// Permanent keys for saves and for the Web evaluation. Keep the original
// three unpowered models at slots 9–11 even as the catalogue grows.
inline constexpr const char* roomIds[]={
    "fridge","tv","dish","washer","lamp","oven","pc","fan","dryer","sofa","book","side",
#define SOLAR_APPLIANCE(Key,...) #Key,
#include "SolarAppliances.inl"
#undef SOLAR_APPLIANCE
    "bed","wardrobe","dining",
#define SOLAR_DECOR(Key,...) #Key,
#include "SolarDecorList.inl"
#undef SOLAR_DECOR
};
constexpr int roomKinds=int(sizeof(catalogue)/sizeof(catalogue[0]));
constexpr int roomDefaults=int(sizeof(controls)/sizeof(controls[0]));
constexpr int roomCapacity=24, furnitureCapacity=48, maxDeviceWatts=22000;
constexpr int roomObjects=roomCapacity+furnitureCapacity;
constexpr int roomRows=9, originalFurniture=3, extraStart=roomRows+originalFurniture;
constexpr int furnitureRows=6, furniturePages=4, furnitureKinds=furnitureRows*furniturePages;
constexpr int bedKind=roomKinds-furnitureKinds+originalFurniture, wardrobeKind=bedKind+1, diningKind=bedKind+2;
enum : int
{
    lastStandardKind=diningKind,
#define SOLAR_DECOR(Key,...) Key##Kind,
#include "SolarDecorList.inl"
#undef SOLAR_DECOR
};
constexpr int consoleKind=tvBenchKind, plantKind=greenKind;
static_assert(bedKind==84 && wcKind+1==roomKinds);
constexpr int poweredKinds=roomKinds-furnitureKinds, roomPages=poweredKinds/roomRows;
static_assert(sizeof(roomIds)/sizeof(roomIds[0])==roomKinds && poweredKinds%roomRows==0);
constexpr int roomKindAt(int page,int row,bool furniture)
{
    if(row<0 || row>=(furniture?furnitureRows:roomRows)) return -1;
    if(furniture)
    {
        if(page<0 || page>=furniturePages) return -1;
        const int index=page*furnitureRows+row;
        return index<originalFurniture?roomRows+index:bedKind+index-originalFurniture;
    }
    if(page<0 || page>=roomPages) return -1;
    return page*roomRows+row+(page?originalFurniture:0);
}

struct RoomDevice
{
    int kind=0, watts=0, start=0, end=0, mode=0; // -1 off, 0 scheduled, +1 on
    int startMinute=0, endMinute=0;
    Face floor=Face::EG;
    double x=0.,y=0.;
    int turn=0; // clockwise quarter turns

    constexpr RoomDevice(int model=0,Face level=Face::EG):kind(model),floor(level)
    {
        if(model<0 || model>=roomKinds) return;
        const auto& item=catalogue[model];
        watts=item.watts;
        start=item.start;
        end=item.end;
        startMinute=item.startMinute;
        endMinute=item.endMinute;
        x=item.x;
        y=item.y;
    }
    bool furniture() const { return watts==0; }
    double from() const { return start+startMinute/60.; }
    double until() const { return end+endMinute/60.; }
    bool on(double hour) const
    {
        if(furniture()) return false;
        if(mode) return mode>0;
        const double a=from(), z=until();
        return a<z?hour>=a && hour<z:hour>=a || hour<z;
    }
    void adjust(bool first,int minutes)
    {
        auto& h=first?start:end;
        auto& m=first?startMinute:endMinute;
        const int time=(h*60+m+1440+minutes%1440)%1440;
        h=time/60;
        m=time%60;
    }
    const RoomModel& model() const { return catalogue[kind]; }
    double dx() const { return (turn%2?model().width:model().depth)*.5; }
    double dy() const { return (turn%2?model().depth:model().width)*.5; }
    bool operator==(const RoomDevice&) const=default;
    bool builtIn(const Build& b,int slot) const;
    V base(const Build& b) const;
    V front() const;
    V marker(const Build& b) const;
    bool pickBody(const Build& b,V origin,V direction,double& nearest) const;
};

constexpr int maxWalls=32;
struct Partition
{
    Face floor=Face::EG;
    double x=0.,y=0.,length=200.;
    bool alongX=true;
    double door=0.; // zero or distance from the lower end to opening centre
    static constexpr double width=14., opening=90., minLength=60.;
    double dx() const { return (alongX?length:width)*.5; }
    double dy() const { return (alongX?width:length)*.5; }
    double start() const { return (alongX?x:y)-length*.5; }
    double end() const { return start()+length; }
    bool operator==(const Partition&) const=default;
};

struct HouseDesign
{
    // Zero retains the original rendering. Exterior and finish choices
    // are independent of whether the user has replaced the fixed interior.
    int facade=0,material=0,roof=0,frame=0;
    int floorStyle[2]{},wallStyle[2]{};
    bool custom=false;
    static constexpr int standardWidth=1140,standardDepth=1040;
    int roomWidth=standardWidth,roomDepth=standardDepth;
    // Auto keeps the existing exterior connection (including old saves).
    // Explicit locations use floor-plan centimetres from the facade.
    Face acFloor=Face::Auto;
    double acX=0.,acY=0.;
    void resetOutlet() { acFloor=Face::Auto; acX=acY=0.; }
    bool outletOK(const Build& b,Face floor,double x,double y) const;
    bool wallOutlet(double x,double y) const
    {
        return x==45. || x==rear() || std::abs(y)==half();
    }
    double half() const { return roomWidth*.5; }
    double rear() const { return 45.+roomDepth; }
    double centre() const { return 45.+roomDepth*.5; }
    static bool allowed(int width,int depth)
    {
        return width>=600 && width<=1800 && depth>=550 && depth<=2400;
    }
    std::vector<Partition> walls;
    std::vector<RoomDevice> apps;
    int installed=0; // powered prefix, followed by unpowered furniture

    bool operator==(const HouseDesign&) const=default;
    bool changed() const
    {
        return facade || material || roof || frame || floorStyle[0] || floorStyle[1] ||
               wallStyle[0] || wallStyle[1] || custom || installed || !walls.empty() || !apps.empty() ||
               roomWidth!=standardWidth || roomDepth!=standardDepth || acFloor!=Face::Auto;
    }
    void classic()
    {
        walls.clear(); apps.clear();
        custom=false;
        resetOutlet();
        roomWidth=standardWidth;
        roomDepth=standardDepth;
        installed=floorStyle[0]=floorStyle[1]=wallStyle[0]=wallStyle[1]=0;
    }
    bool valid(const Build& b) const;
    static int shellWidth(const Build& b);
    static int shellDepth(const Build& b);
    bool resize(const Build& b,int width,int depth);
    bool matchShell(const Build& b);
    bool init(const Build& b);
    bool sync(const Build& b);
    bool restore(const Build& b);
    bool preset(const Build& b,Face floor,int style);
    bool setWall(const Build& b,int i,const Partition& wall);
    bool removeWall(int i);
    bool put(const Build& b,int i,const RoomDevice& app);
    bool remove(int i);
    bool findSpot(const Build& b,RoomDevice& app) const;
    void snap(const Build& b,int index,Partition& wall) const;
};
}
