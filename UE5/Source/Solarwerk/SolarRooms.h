#pragma once
#include "SolarDesign.h"

// Centimetres from the facade, shared by the floor planner and the cutaway.
// Call before the layout header too, so SolarYard.inl can use roomClear().
namespace solar
{
inline bool roomClear(const Build& b,Face floor,double x,double y);

struct Furniture
{
    double left,right,lo,hi;
    bool overlaps(double x,double y,double dx,double dy) const
    {
        return x+dx>left && x-dx<right && y+dy>lo && y-dy<hi;
    }
};
// The cutaway and equipment planner use the same local floor coordinates.
// X runs from the entrance to the back wall, Y from dining to living room.
namespace apartment
{
inline constexpr double front=45., rear=1085., half=570., centre=(front+rear)*.5;
// Keep the edge of the studio beyond the corner rays of the off-centre
// editor and the orbit camera. Distances scale with the floor diagonal.
// The extra 20 m per side covers the vertical offset and small-room zoom.
inline double studioSpan(double depth,double width)
{
    return 24.*std::hypot(depth,width)+4000.;
}
inline constexpr double spine=672.5, jamb=412., wallTop=122.;
inline constexpr Furniture dividers[]={
    {665.,680.,-jamb,jamb}, {144.,309.,-7.,7.}, {545.,665.,-7.,7.},
    {680.,805.,-7.,7.}, {913.,rear,-7.,7.}
};
inline constexpr Furniture stair={65.,324.,436.,554.};
inline Furniture stairs(const HouseDesign& plan)
{
    return {stair.left,stair.right,plan.half()-134.,plan.half()-16.};
}
// On the independent upper floor the bedroom and study change sides.
// Furnishing bounds share the half turn used by the mesh painter.
inline constexpr Furniture suites[]={
    {764.,930.,-550.,-336.}, // bed
    {1003.,1084.,-379.,-217.}, // wardrobe
    {705.,760.,-535.,-477.}, // bedside table and lamp
    {703.,818.,105.,310.}, // desk
    {844.,911.,148.,217.}, // chair
    {1013.,1084.,65.,299.}, // shelves
    {973.,1081.,309.,401.} // plant
};
inline constexpr double mirrorX=680.+rear;
inline bool wall(double x,double y,double dx,double dy)
{
    for(const auto& r:dividers) if(r.overlaps(x,y,dx,dy)) return true;
    return false;
}
}
// Include the built-in bays. They remain reserved if their appliance moves out.
inline constexpr Furniture living[]={
    {582.,664.,-404.,-30.},   // kitchen
    {594.,664.,55.,312.},     // media console
    {532.,664.,313.,404.},    // potted tree
    {76.,362.,-405.,-246.},   // utility corner
    {110.,270.,-246.,-35.},   // dining table and chairs
    {65.,203.,75.,337.},      // sofa
    {238.,340.,126.,297.},    // coffee table
    {190.,267.,317.,400.},    // lamp
    {362.,528.,375.,405.},    // radiator
    {45.,140.,-19.,69.}       // front door
};
}

#include "SolarLayout.h"

namespace solar
{
inline Face livingFloor(const Build& b) { return b.style()==4?Face::OG:Face::EG; }
inline bool twoStoreys(const Build& b) { return b.has(Face::EG) && b.has(Face::OG); }
inline bool roomAvailable(const Build& b,Face f)
{
    return Build::indoor(f) && b.has(f);
}
inline int HouseDesign::shellWidth(const Build& b)
{
    return int(std::lround(2.*b.house().halfWidth-60.));
}
inline int HouseDesign::shellDepth(const Build& b)
{
    const auto h=b.house();
    return int(std::lround(h.back-h.front-60.));
}
inline bool RoomDevice::builtIn(const Build& b,int slot) const
{
    return !b.design.custom && slot==kind && kind<roomDefaults && floor==livingFloor(b) &&
           turn==0 && x==model().x && y==model().y;
}
inline V RoomDevice::base(const Build& b) const { return b.surface({floor,b.house().front+x,y}); }
inline V RoomDevice::front() const
{
    constexpr V directions[]={{-1.,0.,0.},{0.,-1.,0.},{1.,0.,0.},{0.,1.,0.}};
    return directions[turn];
}
inline V RoomDevice::marker(const Build& b) const
{
    // Keep the number just in front of the casing, rather than over its face.
    return base(b)+front()*(model().depth*.5+7.)+V{0.,0.,12.};
}
// Test the same rotated envelope as the placement preview. Furniture
// and appliances can occlude each other, so keep the nearest positive hit.
inline bool RoomDevice::pickBody(const Build& b,V origin,V direction,double& nearest) const
{
    const auto p=base(b);
    double lo=0.,hi=nearest;
    auto slab=[&](double start,double dir,double low,double high)
    {
        if(std::abs(dir)<1.e-8) return start>=low && start<=high;
        const double a=(low-start)/dir,z=(high-start)/dir;
        lo=std::max(lo,std::min(a,z));
        hi=std::min(hi,std::max(a,z));
        return hi>=lo;
    };
    if(direction.dot(direction)<1.e-12 ||
       !slab(origin.x,direction.x,p.x-dx(),p.x+dx()) ||
       !slab(origin.y,direction.y,p.y-dy(),p.y+dy()) ||
       !slab(origin.z,direction.z,p.z,p.z+model().height)) return false;
    nearest=lo;
    return true;
}

namespace apartment
{
inline double roomMinElevation(double aspect,double arm,double height,double depth,double width)
{
    // At a shallow angle the top corner ray can pass above the studio.
    // Its horizontal reach is bounded by the two projected components
    // below divided by sin(elevation - vertical half FOV). Reserve the
    // half-diagonal for targets near a room corner, plus 5 cm at the edge.
    const double right=std::tan(32.5*rad),up=right/std::max(.5,aspect);
    const double scale=std::hypot(1.,up);
    const double reach=std::hypot(arm*up/scale+height,(arm+height)*right/scale);
    const double available=(studioSpan(depth,width)-std::hypot(depth,width))*.5-5.;
    return (std::atan(up)+std::asin(std::clamp(reach/available,0.,1.)))/rad;
}
// The same floor footprint is used by the drag preview, the saved layout,
// furniture placed after commissioning and the indoor electrical equipment.
inline Furniture box(double x,double y,double dx,double dy)
{
    return {x-dx,x+dx,y-dy,y+dy};
}
inline bool fixed(const Build& b,const HouseDesign& plan,double x,double y,double dx,double dy)
{
    constexpr double eps=1.e-7;
    return living[9].overlaps(x,y,dx-eps,dy-eps) ||
        (twoStoreys(b) && stairs(plan).overlaps(x,y,dx-eps,dy-eps));
}
inline bool fixed(const Build& b,double x,double y,double dx,double dy)
{
    return fixed(b,b.design,x,y,dx,dy);
}
inline bool blocked(const Partition& w,double x,double y,double dx,double dy)
{
    if(box(w.x,w.y,w.dx(),w.dy()).overlaps(x,y,dx,dy)) return true;
    if(!w.door) return false;
    // Keep an approach clear on both sides, including the opening itself.
    const double doorAt=w.start()+w.door;
    return box(w.alongX?doorAt:w.x,w.alongX?w.y:doorAt,Partition::opening*.5,Partition::opening*.5)
        .overlaps(x,y,dx,dy);
}
inline bool inside(double x,double y,double dx,double dy)
{
    return x-dx>=front && x+dx<=rear && std::abs(y)+dy<=half;
}
inline bool inside(const HouseDesign& plan,double x,double y,double dx,double dy)
{
    // A scaled endpoint can differ by a rounding bit at the exterior edge.
    constexpr double epsilon=1.e-7;
    return x-dx>=front-epsilon && x+dx<=plan.rear()+epsilon && std::abs(y)+dy<=plan.half()+epsilon;
}
inline bool hasSpace(const Build& b,const HouseDesign& plan,Face floor,double x,double y,double dx,double dy)
{
    if(!inside(plan,x,y,dx,dy) || fixed(b,plan,x,y,dx,dy)) return false;
    for(const auto& wall:plan.walls)
        if(floor==wall.floor && blocked(wall,x,y,dx+2.,dy+2.)) return false;
    return true;
}
inline bool deviceFits(const RoomDevice* devices,int count,int skip,Face floor,
                       double x,double y,double dx,double dy)
{
    for(int i=0;i<count;++i)
    {
        if(i==skip || devices[i].floor!=floor) continue;
        const auto& a=devices[i];
        if(a.kind<0 || a.kind>=roomKinds ||
           (std::abs(a.x-x)<a.dx()+dx+2. && std::abs(a.y-y)<a.dy()+dy+2.)) return false;
    }
    return true;
}
inline bool collisionWithUnit(const Build& b,Face floor,double x,double y,double dx,double dy)
{
    const auto unit=b.unitAnchor();
    if(unit.face!=floor || std::abs(unit.u-b.house().front-x)>=30.+dx) return false;
    if(std::abs(unit.v-y)<49.+dy ||
       (b.hasACStore() && std::abs(b.acStoreAnchor().v-y)<streamACClearance(b.acStore)+dy) ||
       (b.sharedStore>=0 && std::abs(unit.v+b.sharedOffset-y)<streamACClearance(b.sharedStore)+dy)) return true;
    const int stations=b.luna()?2:b.stationCount();
    for(int j=1;j<stations;++j)
        if(std::abs(unit.v+b.stationOffset(j)-y)<49.+dy) return true;
    return false;
}
inline bool fields(const RoomDevice& d)
{
    return d.kind>=0 && d.kind<roomKinds && d.turn>=0 && d.turn<=3 &&
        d.start>=0 && d.start<24 && d.end>=0 && d.end<24 &&
        d.startMinute>=0 && d.startMinute<60 && d.endMinute>=0 && d.endMinute<60 &&
        d.mode>=-1 && d.mode<=1 && d.watts>=0 && d.watts<=maxDeviceWatts &&
        d.furniture()==(catalogue[d.kind].watts==0) && std::isfinite(d.x) && std::isfinite(d.y);
}
inline bool fits(const Build& b,const HouseDesign& plan,const RoomDevice* devices,int count,
                 int slot,const RoomDevice& d)
{
    return fields(d) && roomAvailable(b,d.floor) &&
        hasSpace(b,plan,d.floor,d.x,d.y,d.dx(),d.dy()) &&
        deviceFits(devices,count,slot,d.floor,d.x,d.y,d.dx(),d.dy()) &&
        !collisionWithUnit(b,d.floor,d.x,d.y,d.dx()+2.,d.dy()+2.);
}

// The default apartment has fixed cabinetry and mirrored rear suites.
// Keep their footprints identical for equipment and movable furniture.
inline bool presetSpace(const Build& b,Face floor,double x,double y,double dx,double dy,double gap)
{
    const double ex=dx+gap,ey=dy+gap;
    if(wall(x,y,ex,ey) || (twoStoreys(b) && stair.overlaps(x,y,ex,ey))) return false;
    const bool main=floor==livingFloor(b);
    for(int i=0;i<int(sizeof(living)/sizeof(living[0]));++i)
    {
        if(i==8 || (!main && (i==0 || i==3 || i==7))) continue;
        if(living[i].overlaps(x,y,ex,ey)) return false;
    }
    if(Furniture{362.,528.,540.,570.}.overlaps(x,y,ex,ey)) return false;
    if(main && Furniture{642.,665.,-19.,43.}.overlaps(x,y,dx,dy)) return false;
    for(const auto& r:suites)
        if(r.overlaps(main?x:mirrorX-x,main?y:-y,ex,ey)) return false;
    return true;
}
}

inline bool roomClear(const Build& b,Face floor,double x,double y)
{
    if(!roomAvailable(b,floor)) return false;
    if(!b.design.custom)
        return apartment::inside(b.design,x,y,30.,49.) && apartment::presetSpace(b,floor,x,y,30.,49.,0.);
    return apartment::hasSpace(b,b.design,floor,x,y,30.,49.) &&
        apartment::deviceFits(b.design.apps.data(),int(b.design.apps.size()),-1,floor,x,y,30.,49.);
}

inline bool roomFits(const Build& b,const RoomDevice* devices,int count,int slot,const RoomDevice& d)
{
    if(slot<0 || slot>count || slot>=roomObjects || d.kind<0 || d.kind>=roomKinds ||
       !roomAvailable(b,d.floor) || d.turn<0 || d.turn>3 ||
       !std::isfinite(d.x) || !std::isfinite(d.y)) return false;
    if(b.design.custom) return apartment::fits(b,b.design,devices,count,slot,d);
    const double dx=d.dx(),dy=d.dy();
    if(d.x-dx<apartment::front || d.x+dx>apartment::rear || std::abs(d.y)+dy>apartment::half) return false;
    const auto unit=b.unitAnchor();
    if(unit.face==d.floor && std::abs(unit.u-b.house().front-d.x)<30.+dx &&
       std::abs(unit.v-d.y)<49.+dy) return false;
    // Keep untouched old layouts readable. New or moved items must also
    // clear the neighbouring cabinets and the separate AC rack.
    if((b.stationCount()>1 || b.luna() || b.hasACStore()) && unit.face==d.floor &&
       (slot==count || devices[slot].floor!=d.floor || devices[slot].x!=d.x ||
        devices[slot].y!=d.y || devices[slot].turn!=d.turn || devices[slot].kind!=d.kind) &&
       apartment::collisionWithUnit(b,d.floor,d.x,d.y,dx,dy)) return false;
    for(int i=0;i<count;++i)
    {
        if(i==slot || devices[i].floor!=d.floor) continue;
        const auto& a=devices[i];
        if(std::abs(a.x-d.x)<a.dx()+dx+2. && std::abs(a.y-d.y)<a.dy()+dy+2.) return false;
    }
    if(d.builtIn(b,slot)) return true;
    return apartment::presetSpace(b,d.floor,d.x,d.y,dx,dy,2.);
}

namespace apartment
{
inline bool wallFields(const Build& b,const HouseDesign& plan,const Partition& w)
{
    if(!roomAvailable(b,w.floor) || !std::isfinite(w.length) ||
       w.length<Partition::minLength || !inside(plan,w.x,w.y,w.dx(),w.dy()) ||
       fixed(b,plan,w.x,w.y,w.dx(),w.dy()) || collisionWithUnit(b,w.floor,w.x,w.y,w.dx()+2.,w.dy()+2.))
        return false;
    if(w.door==0.) return true;
    if(!std::isfinite(w.door) || w.door<60. || w.door>w.length-60.) return false;
    const double x=w.alongX?w.start()+w.door:w.x;
    const double y=w.alongX?w.y:w.start()+w.door;
    const double r=Partition::opening*.5;
    return inside(plan,x,y,r,r) && !fixed(b,plan,x,y,r,r) && !collisionWithUnit(b,w.floor,x,y,r+2.,r+2.);
}
inline bool wallFields(const Build& b,const Partition& w)
{
    return wallFields(b,b.design,w);
}
inline bool wallPair(const Partition& a,const Partition& b)
{
    if(a.floor!=b.floor) return true;
    auto doorway=[](const Partition& w,const Partition& other)
    {
        const double r=Partition::opening*.5, doorAt=w.start()+w.door;
        return w.door && box(w.alongX?doorAt:w.x,w.alongX?w.y:doorAt,r,r)
            .overlaps(other.x,other.y,other.dx(),other.dy());
    };
    if(doorway(a,b) || doorway(b,a)) return false;
    if(!box(a.x,a.y,a.dx(),a.dy()).overlaps(b.x,b.y,b.dx()-1.e-7,b.dy()-1.e-7)) return true;
    if(a.alongX==b.alongX) return false;
    // At right angles, allow a corner or T, not two through-walls.
    auto endsAt=[](const Partition& wall,const Partition& other)
    {
        const double axis=wall.alongX?other.x:other.y;
        return axis<=wall.start()+Partition::width*.5 || axis>=wall.end()-Partition::width*.5;
    };
    return endsAt(a,b) || endsAt(b,a);
}

// Scale anchors, not physical objects. Wall endpoints stay joined and the
// entrance remains fixed. A door always retains two 15 cm jambs and 90 cm
// of clear opening, even when a short wall has to keep its original span.
inline void transform(Partition& w,const HouseDesign& plan,double sx,double sy)
{
    const double scale=w.alongX?sx:sy;
    const double stop=w.alongX?plan.rear():plan.half();
    const double begin=w.alongX?front:-plan.half();
    const double low=w.alongX?front+(w.start()-front)*scale:w.start()*scale;
    const double high=low+w.length*scale;
    double axis=w.alongX?w.y*sy:front+(w.x-front)*sx;
    const double minAxis=w.alongX?-plan.half():front;
    const double maxAxis=w.alongX?plan.half():plan.rear();
    const double span=w.door?Partition::opening*.5:Partition::width*.5;
    axis=std::clamp(axis,minAxis+span,maxAxis-span);
    // At the front, scaling a partition across the fixed entrance would
    // obstruct access. Keep the end flush with the entrance instead.
    const auto& entry=living[9];
    const double minStart=w.alongX && axis>entry.lo-Partition::width*.5 &&
        axis<entry.hi+Partition::width*.5 && high>entry.right?entry.right:begin;
    const double length=std::max(w.door?120.:Partition::minLength,high-std::max(minStart,low));
    double a=std::max(minStart,low);
    if(a+length>stop) a=stop-length;
    w.length=length;
    w.x=w.alongX?a+length*.5:axis;
    w.y=w.alongX?axis:a+length*.5;
    if(w.door) w.door=std::clamp(low+w.door*scale-a,60.,length-60.);
}
inline void transform(RoomDevice& a,double sx,double sy)
{
    a.x=front+(a.x-front)*sx;
    a.y*=sy;
}

// A staircase, a doorway and a wall's physical thickness do not scale.
// Prefer sliding a door in its existing wall, then move the partition to
// the closest available half-centimetre without breaking an old junction.
inline bool fitPartitions(const Build& b,HouseDesign& plan,const HouseDesign& before)
{
    auto touching=[](const Partition& a,const Partition& c)
    {
        return std::abs(a.x-c.x)<=a.dx()+c.dx()+1.e-7 &&
               std::abs(a.y-c.y)<=a.dy()+c.dy()+1.e-7;
    };
    for(int i=0;i<int(plan.walls.size());++i)
    {
        auto& current=plan.walls[i];
        auto clear=[&](const Partition& w)
        {
            if(!wallFields(b,plan,w)) return false;
            for(int j=0;j<int(plan.walls.size());++j)
            {
                if(i==j || w.floor!=plan.walls[j].floor) continue;
                if(!wallPair(w,plan.walls[j]) ||
                   (touching(before.walls[i],before.walls[j]) && !touching(w,plan.walls[j])))
                    return false;
            }
            return true;
        };
        if(clear(current)) continue;
        bool moved=false;
        const double extent=std::max(plan.roomDepth,plan.roomWidth);
        for(double by=.5;by<=extent && !moved;by+=.5)
        {
            for(int direction:{-1,1})
            {
                auto trial=current;
                if(current.door)
                {
                    trial.door=std::clamp(current.door+direction*by,60.,current.length-60.);
                    if(trial.door!=current.door && clear(trial)) { current=trial; moved=true; break; }
                }
                trial=current;
                (trial.alongX?trial.y:trial.x)+=direction*by;
                if(clear(trial)) { current=trial; moved=true; break; }
                trial=current;
                (trial.alongX?trial.x:trial.y)+=direction*by;
                if(clear(trial)) { current=trial; moved=true; break; }
            }
        }
        if(!moved) return false;
    }
    return true;
}

inline void floorPlan(HouseDesign& plan,Face floor,int style)
{
    auto partition=[&](bool alongX,double axis,double lo,double hi,double opening)
    {
        const double mid=(lo+hi)*.5;
        plan.walls.push_back({floor,alongX?mid:axis,alongX?axis:mid,
                              hi-lo,alongX,opening?opening-lo:0.});
        transform(plan.walls.back(),plan,plan.roomDepth/double(HouseDesign::standardDepth),
                  plan.roomWidth/double(HouseDesign::standardWidth));
    };
    if(style==1)
    {
        // An open kitchen and living area with two independent rear rooms.
        partition(false,730.,-half,0.,-490.);
        partition(false,730.,0.,half,164.);
        partition(true,0.,730.,rear,0.);
    }
    else if(style==2)
    {
        // Offset thresholds and a separate utility corner.
        partition(false,720.,-half,half,-490.);
        partition(true,25.,245.,720.,424.);
        partition(true,60.,720.,rear,895.);
        partition(false,390.,-half,-310.,-417.);
    }
    else
    {
        partition(false,700.,-half,half,-490.);
        partition(true,0.,140.,700.,400.);
        partition(true,0.,700.,rear,895.);
    }
}
inline void furnish(HouseDesign& plan,Face floor,bool main)
{
    auto add=[&](int kind,double x,double y,int turn=0)
    {
        RoomDevice a(kind,floor);
        a.x=x; a.y=y; a.turn=turn;
        transform(a,plan.roomDepth/double(HouseDesign::standardDepth),
                  plan.roomWidth/double(HouseDesign::standardWidth));
        plan.apps.push_back(a);
    };
    add(diningKind,190.,-165.);
    add(9,146.,198.,2);
    add(11,306.,198.);
    // Keep tall pieces off the glazed rear wall. In the standard plan
    // the wardrobe opens into an 80 cm aisle alongside the double bed.
    const double bedroomSide=main?-1.:1.;
    add(bedKind,866.,324.*bedroomSide);
    add(wardrobeKind,914.,524.*bedroomSide,main?3:1);
    add(10,main?995.:615.,main?538.:-220.,main?1:0);
    // The rear passage is outside the kitchen line. All listed pieces are
    // real objects, so the player can rearrange them or clear them away.
    add(nightstandKind,921.,216.*bedroomSide);
    add(plantKind,615.,413.);
    add(sideboardKind,main?853.:624.,main?532.:-405.,main?1:0);
    if(main)
    {
        add(sinkKind,630.,-155.);
        add(drawerKind,630.,-305.);
        add(armchairKind,907.,334.,1);
    }
    else
    {
        // Keep the wet fixtures together behind a separate door.
        add(vanityKind,1046.,-344.);
        add(showerKind,1030.,-503.);
        add(wcKind,1030.,-231.);
    }
}

// Each piece keeps the dimensions in the catalogue. For a fixed orientation
// the closest free centre is either the requested coordinate or flush with
// a room/obstacle edge on each axis. Trying those coordinates also finds
// narrow clearances that would fall between the editor's 10 cm grid lines.
struct FloorSpace
{
    const HouseDesign& plan;
    std::vector<Furniture> occupied;
    FloorSpace(const Build& b,const HouseDesign& design,Face floor):plan(design)
    {
        occupied.reserve(roomObjects+2*maxWalls+5);
        occupied.push_back(living[9]);
        if(twoStoreys(b)) occupied.push_back(stairs(plan));
        for(const auto& w:plan.walls) if(w.floor==floor)
        {
            occupied.push_back(box(w.x,w.y,w.dx()+2.,w.dy()+2.));
            if(!w.door) continue;
            const double axis=w.start()+w.door,r=Partition::opening*.5+2.;
            occupied.push_back(box(w.alongX?axis:w.x,w.alongX?w.y:axis,r,r));
        }
        const auto unit=b.unitAnchor();
        if(unit.face==floor)
            for(int i=0;i<(b.luna()?2:b.stationCount());++i)
                occupied.push_back(box(unit.u-b.house().front,unit.v+b.stationOffset(i),32.,51.));
        if(unit.face==floor && b.hasACStore())
            occupied.push_back(box(unit.u-b.house().front,b.acStoreAnchor().v,32.,streamACClearance(b.acStore)+2.));
        if(unit.face==floor && b.sharedStore>=0)
            occupied.push_back(box(unit.u-b.house().front,unit.v+b.sharedOffset,32.,streamACClearance(b.sharedStore)+2.));
    }
    void add(const RoomDevice& a)
    {
        occupied.push_back(box(a.x,a.y,a.dx()+2.,a.dy()+2.));
    }
    bool freeAt(double x,double y,double dx,double dy) const
    {
        for(const auto& r:occupied) if(r.overlaps(x,y,dx,dy)) return false;
        return true;
    }
    bool place(RoomDevice& a,bool turn) const
    {
        if(inside(plan,a.x,a.y,a.dx(),a.dy()) && freeAt(a.x,a.y,a.dx(),a.dy())) return true;
        double best=1.e20;
        auto proposal=a;
        std::vector<double> xs,ys;
        for(int pass=0;pass<=(turn?1:0);++pass)
        {
            auto candidate=a;
            candidate.turn=(a.turn+pass)%4;
            const double dx=candidate.dx(),dy=candidate.dy();
            const double xl=front+dx,xh=plan.rear()-dx,yl=-plan.half()+dy,yh=plan.half()-dy;
            if(xl>xh || yl>yh) continue;
            xs={std::clamp(a.x,xl,xh),xl,xh};
            ys={std::clamp(a.y,yl,yh),yl,yh};
            for(const auto& r:occupied)
            {
                constexpr double eps=1.e-6;
                for(double x:{r.left-dx-eps,r.right+dx+eps}) if(x>=xl && x<=xh) xs.push_back(x);
                for(double y:{r.lo-dy-eps,r.hi+dy+eps}) if(y>=yl && y<=yh) ys.push_back(y);
            }
            auto sortNear=[](std::vector<double>& coords,double origin)
            {
                std::sort(coords.begin(),coords.end(),[origin](double x,double y)
                {
                    if(std::abs(x-origin)==std::abs(y-origin)) return x<y;
                    return std::abs(x-origin)<std::abs(y-origin);
                });
                coords.erase(std::unique(coords.begin(),coords.end()),coords.end());
            };
            sortNear(xs,a.x);
            sortNear(ys,a.y);
            for(double x:xs)
            {
                const double distance=(x-a.x)*(x-a.x)+pass*900.;
                if(distance>=best) break;
                for(double y:ys)
                {
                    const double score=distance+(y-a.y)*(y-a.y);
                    if(score>=best) break;
                    if(!freeAt(x,y,dx,dy)) continue;
                    best=score;
                    proposal=candidate;
                    proposal.x=x;
                    proposal.y=y;
                    break;
                }
            }
        }
        if(best==1.e20) return false;
        a=proposal;
        return true;
    }
};

inline bool arrange(const Build& b,HouseDesign& plan,Face floor)
{
    std::vector<int> order;
    for(int i=0;i<int(plan.apps.size());++i) if(plan.apps[i].floor==floor)
    {
        if(!fields(plan.apps[i])) return false;
        order.push_back(i);
    }
    // Reserve the largest footprints first. Do not rotate any item unless
    // the entire floor cannot be arranged with all original orientations.
    std::stable_sort(order.begin(),order.end(),[&](int i,int j)
    {
        const auto& a=plan.apps[i];
        const auto& c=plan.apps[j];
        return a.dx()*a.dy()>c.dx()*c.dy();
    });
    for(int pass=0;pass<3;++pass)
    {
        FloorSpace space(b,plan,floor);
        auto trial=plan.apps;
        bool complete=true;
        if(pass==2) std::sort(order.begin(),order.end());
        for(int i:order)
        {
            auto& a=trial[i];
            if(!space.place(a,pass!=0)) { complete=false; break; }
            space.add(a);
        }
        if(complete)
        {
            plan.apps=std::move(trial);
            return true;
        }
    }
    return false;
}

inline bool refit(const Build& b,HouseDesign& plan,Face only=Face::Auto)
{
    if(plan.valid(b)) return true;
    for(Face floor:{Face::EG,Face::OG})
        if((only==Face::Auto || only==floor) && roomAvailable(b,floor) && !arrange(b,plan,floor))
            return false;
    return plan.valid(b);
}

// Only the freshly furnished template has this kitchen. Scaling its centres
// separately can push the narrow drawer unit into the aisle. Try the entire
// run against the cross wall, then just in front of the doorway clearance.
// Keep the already valid individual placement if either end is obstructed.
inline void alignNewKitchen(const Build& b,HouseDesign& plan)
{
    const Face floor=livingFloor(b);
    const auto wall=std::find_if(plan.walls.begin(),plan.walls.end(),[&](const Partition& w)
    { return w.floor==floor && !w.alongX; });
    if(wall==plan.walls.end()) return;
    constexpr int row[]={0,drawerKind,2,sinkKind,5};
    constexpr double gap=2.5;
    double span=-gap;
    for(int kind:row) span+=catalogue[kind].width+gap;
    const double limit=-Partition::width*.5-gap-span;
    const double doorClearance=wall->start()+wall->door+Partition::opening*.5+gap;
    if(limit < -plan.half()+gap) return;
    auto trial=plan;
    for(double clearance:{wall->dx(),Partition::opening*.5})
    {
        const double back=wall->x-clearance-gap;
        double edge=std::min(limit,std::max(-35.-span,doorClearance));
        for(int kind:row)
        {
            const auto part=std::find_if(trial.apps.begin(),trial.apps.end(),[&](const RoomDevice& a)
            { return a.floor==floor && a.kind==kind; });
            if(part==trial.apps.end()) return;
            part->turn=0;
            part->x=back-part->dx();
            part->y=edge+part->dy();
            edge+=part->model().width+gap;
        }
        if(trial.valid(b)) { plan.apps=std::move(trial.apps); return; }
    }
}
}

inline bool HouseDesign::outletOK(const Build& b,Face floor,double x,double y) const
{
    if(floor==Face::Auto) return x==0. && y==0.;
    if(!roomAvailable(b,floor) || !(x>=apartment::front && x<=rear() && std::abs(y)<=half())) return false;
    return !apartment::fixed(b,*this,x,y,6.,6.);
}

inline bool HouseDesign::valid(const Build& b) const
{
    if(!outletOK(b,acFloor,acX,acY)) return false;
    for(int finish:{facade,material,roof,frame,floorStyle[0],floorStyle[1],wallStyle[0],wallStyle[1]})
        if(finish<0 || finish>5) return false;
    if(!custom) return !installed && walls.empty() && apps.empty() &&
                      roomWidth==standardWidth && roomDepth==standardDepth;
    if(!allowed(roomWidth,roomDepth)) return false;
    if(installed<roomDefaults || installed>roomCapacity || apps.size()>roomObjects ||
       int(apps.size())<installed || int(apps.size())-installed>furnitureCapacity ||
       walls.size()>maxWalls) return false;
    const auto unit=b.unitAnchor();
    if(Build::indoor(unit.face))
        for(int i=0;i<(b.luna()?2:b.stationCount());++i)
            if(!apartment::hasSpace(b,*this,unit.face,unit.u-b.house().front,
                                    unit.v+b.stationOffset(i),30.,49.)) return false;
    // Validate every catalogue key before looking up the neighbouring
    // devices' rotated dimensions. Save data may be incomplete.
    for(int i=0;i<int(apps.size());++i)
        if(!apartment::fields(apps[i]) || (i<roomDefaults && apps[i].kind!=i) ||
           apps[i].furniture()!=(i>=installed)) return false;
    for(int i=0;i<int(walls.size());++i)
    {
        if(!apartment::wallFields(b,*this,walls[i])) return false;
        for(int j=0;j<i;++j)
            if(!apartment::wallPair(walls[i],walls[j])) return false;
    }
    for(int i=0;i<int(apps.size());++i)
        if(!apartment::fits(b,*this,apps.data(),int(apps.size()),i,apps[i])) return false;
    return true;
}

inline bool HouseDesign::resize(const Build& b,int width,int depth)
{
    if(!allowed(width,depth) || !valid(b)) return false;
    if(custom && width==roomWidth && depth==roomDepth) return true;
    auto next=*this;
    // Always scale the original template exactly once. First entry may
    // already be asking for a shell match via init().
    if(!next.custom && !next.restore(b)) return false;
    const double sx=depth/double(roomDepth),sy=width/double(roomWidth);
    next.roomWidth=width;
    next.roomDepth=depth;
    if(acFloor!=Face::Auto)
    {
        next.acX=acX==rear()?next.rear():apartment::front+(acX-apartment::front)*sx;
        next.acY=std::abs(acY)==half()?std::copysign(next.half(),acY):acY*sy;
    }
    for(auto& w:next.walls) apartment::transform(w,next,sx,sy);
    if(custom && !apartment::fitPartitions(b,next,*this)) return false;
    for(auto& a:next.apps) apartment::transform(a,sx,sy);
    if(!apartment::refit(b,next)) return false;
    if(!custom) apartment::alignNewKitchen(b,next);
    *this=std::move(next);
    return true;
}
inline bool HouseDesign::matchShell(const Build& b)
{
    return b.dimensionsOK() && !b.park() && resize(b,shellWidth(b),shellDepth(b));
}

inline bool HouseDesign::restore(const Build& b)
{
    if(!allowed(roomWidth,roomDepth)) return false;
    auto next=*this;
    next.walls.clear();
    next.apps.clear();
    next.custom=true;
    next.installed=roomDefaults;
    for(int i=0;i<roomDefaults;++i)
    {
        next.apps.emplace_back(i,livingFloor(b));
        if(i==3)
        {
            auto& washer=next.apps.back();
            washer.x=200.; washer.y=-528.; washer.turn=3;
        }
        apartment::transform(next.apps.back(),roomDepth/double(standardDepth),roomWidth/double(standardWidth));
    }
    for(Face floor:{Face::EG,Face::OG}) if(roomAvailable(b,floor))
    {
        apartment::floorPlan(next,floor,0);
        apartment::furnish(next,floor,floor==livingFloor(b));
    }
    if(!apartment::refit(b,next)) return false;
    apartment::alignNewKitchen(b,next);
    *this=std::move(next);
    return true;
}
inline bool HouseDesign::init(const Build& b)
{
    if(custom) return valid(b) || sync(b);
    // A flat occupies only part of its building. A new whole-house plan
    // uses the same clear footprint on every floor, with two 30 cm walls.
    if(b.housePlanned && b.style()!=4 && !b.independentRooms) return matchShell(b);
    return restore(b);
}
inline bool HouseDesign::preset(const Build& b,Face floor,int style)
{
    if(!allowed(roomWidth,roomDepth) || !roomAvailable(b,floor) || style<0 || style>2) return false;
    auto next=*this;
    if(!next.custom && !next.init(b)) return false;
    std::erase_if(next.walls,[floor](const Partition& w){ return w.floor==floor; });
    apartment::floorPlan(next,floor,style);
    if(!apartment::refit(b,next,floor)) return false;
    *this=std::move(next);
    return true;
}
inline bool HouseDesign::setWall(const Build& b,int i,const Partition& wall)
{
    if(!custom || i<-1 || i>=int(walls.size()) || (i<0 && walls.size()>=maxWalls)) return false;
    auto next=*this;
    if(i<0) next.walls.push_back(wall);
    else next.walls[i]=wall;
    if(!next.valid(b)) return false;
    *this=std::move(next);
    return true;
}
inline bool HouseDesign::removeWall(int i)
{
    if(!custom || i<0 || i>=int(walls.size())) return false;
    walls.erase(walls.begin()+i);
    return true;
}
inline bool HouseDesign::put(const Build& b,int i,const RoomDevice& app)
{
    if(!custom || !apartment::fields(app) || i<-1 || i>=int(apps.size()) ||
       installed<roomDefaults || installed>int(apps.size()) || (i>=0 && app.kind!=apps[i].kind))
        return false;
    auto next=*this;
    if(i>=0) next.apps[i]=app;
    else if(app.furniture()) next.apps.push_back(app);
    else
    {
        next.apps.insert(next.apps.begin()+installed,app);
        ++next.installed;
    }
    if(!next.valid(b)) return false;
    *this=std::move(next);
    return true;
}
inline bool HouseDesign::remove(int i)
{
    if(!custom || i<roomDefaults || i>=int(apps.size())) return false;
    if(i<installed) --installed;
    apps.erase(apps.begin()+i);
    return true;
}

namespace apartment
{
inline bool nearestSpace(const Build& b,const HouseDesign& plan,RoomDevice& result,int skip)
{
    if(!plan.custom || !HouseDesign::allowed(plan.roomWidth,plan.roomDepth) ||
       !fields(result) || !roomAvailable(b,result.floor)) return false;
    RoomDevice a=result;
    const double x0=a.x>=front && a.x<=plan.rear()?a.x:front+400.*plan.roomDepth/HouseDesign::standardDepth;
    const double y0=std::clamp(a.y,-plan.half(),plan.half());
    for(int pass=0;pass<2;++pass)
    {
        double best=1.e12;
        for(int x=50;x<plan.rear();x+=10) for(int y=10-int(plan.half());y<plan.half();y+=10)
        {
            const double distance=(x-x0)*(x-x0)+(y-y0)*(y-y0);
            if(distance>=best) continue;
            a.x=x; a.y=y;
            if(fits(b,plan,plan.apps.data(),int(plan.apps.size()),skip,a))
            {
                best=distance;
                result=a;
            }
        }
        if(best<1.e12) return true;
        a.turn=(a.turn+1)%4;
    }
    // At a tight fit, a non-grid position may be the only available one.
    FloorSpace space(b,plan,result.floor);
    for(int i=0;i<int(plan.apps.size());++i) if(i!=skip && plan.apps[i].floor==result.floor)
    {
        if(!fields(plan.apps[i])) return false;
        space.add(plan.apps[i]);
    }
    a=result;
    a.x=x0;
    a.y=y0;
    if(!space.place(a,true)) return false;
    result=a;
    return true;
}
}
inline bool HouseDesign::findSpot(const Build& b,RoomDevice& app) const
{
    if(app.furniture()?int(apps.size())-installed>=furnitureCapacity:installed>=roomCapacity)
        return false;
    return apartment::nearestSpace(b,*this,app,-1);
}
inline bool HouseDesign::sync(const Build& b)
{
    if(!custom) return valid(b);
    if(!allowed(roomWidth,roomDepth) || b.park() || installed<roomDefaults || installed>roomCapacity ||
       installed>int(apps.size()) || apps.size()>roomObjects || walls.size()>maxWalls)
        return false;
    auto next=*this;
    if(acFloor!=Face::Auto && !roomAvailable(b,acFloor)) next.acFloor=livingFloor(b);
    auto present=[&](Face floor)
    {
        for(const auto& a:next.apps) if(a.floor==floor) return true;
        for(const auto& w:next.walls) if(w.floor==floor) return true;
        return false;
    };
    if(twoStoreys(b))
    {
        for(Face floor:{Face::EG,Face::OG}) if(!present(floor))
        {
            apartment::floorPlan(next,floor,0);
            if(int(next.apps.size())-installed+12<=furnitureCapacity)
                apartment::furnish(next,floor,floor==livingFloor(b));
        }
    }
    else
    {
        // A flat and an apartment occupy different building levels. Transfer
        // a single-floor layout intact; when dropping a storey, retain the
        // remaining rooms and relocate any of the six mandatory appliances.
        const Face target=livingFloor(b);
        if(!present(target))
        {
            for(auto& a:next.apps) a.floor=target;
            for(auto& w:next.walls) w.floor=target;
            std::swap(next.floorStyle[0],next.floorStyle[1]);
            std::swap(next.wallStyle[0],next.wallStyle[1]);
        }
        else
        {
            std::erase_if(next.walls,[target](const Partition& w){return w.floor!=target;});
            for(int i=int(next.apps.size())-1;i>=roomDefaults;--i)
                if(next.apps[i].floor!=target) next.remove(i);
            for(int i=0;i<roomDefaults;++i) next.apps[i].floor=target;
        }
    }
    if(!apartment::refit(b,next)) return false;
    *this=std::move(next);
    return true;
}
inline void HouseDesign::snap(const Build& b,int index,Partition& w) const
{
    if(!roomAvailable(b,w.floor) || !std::isfinite(w.x) || !std::isfinite(w.y) ||
       !std::isfinite(w.length) || w.length<Partition::minLength ||
       w.length>(w.alongX?roomDepth:roomWidth)) return;
    // Keep length fixed while moving. Snap the two ends to the room edge
    // or a neighbouring wall, and the centreline to a parallel segment.
    const double lo=w.alongX?apartment::front:-half();
    const double hi=w.alongX?rear():half();
    double& along=w.alongX?w.x:w.y;
    double& across=w.alongX?w.y:w.x;
    double centre=std::round(along*.1)*10.,axis=std::round(across*.1)*10.;
    double alongTolerance=8.,acrossTolerance=8.;
    auto align=[](double candidate,double wanted,double& value,double& threshold)
    {
        if(std::abs(candidate-wanted)>threshold) return;
        value=candidate;
        threshold=std::abs(candidate-wanted);
    };
    align(lo+w.length*.5,along,centre,alongTolerance);
    align(hi-w.length*.5,along,centre,alongTolerance);
    for(int j=0;j<int(walls.size());++j)
    {
        const auto& other=walls[j];
        if(index==j || other.floor!=w.floor) continue;
        const double line=w.alongX?other.x:other.y;
        const double normal=w.alongX?other.y:other.x;
        if(other.alongX==w.alongX)
        {
            align(normal,across,axis,acrossTolerance);
            align(other.start()-w.length*.5,along,centre,alongTolerance);
            align(other.end()+w.length*.5,along,centre,alongTolerance);
        }
        else
        {
            align(line+w.length*.5,along,centre,alongTolerance);
            align(line-w.length*.5,along,centre,alongTolerance);
        }
    }
    along=std::clamp(centre,lo+w.length*.5,hi-w.length*.5);
    across=w.alongX?std::clamp(axis,-half()+w.dy(),half()-w.dy()):
                    std::clamp(axis,apartment::front+w.dx(),rear()-w.dx());
}
}
