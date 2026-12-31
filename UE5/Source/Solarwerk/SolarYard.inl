#pragma once
#include "SolarRooms.h"

// The rendered eaves, masonry openings and pickable surfaces share these
// dimensions. A plan uses centimetres independently of the UE camera.
namespace solar
{
inline Home Build::house() const
{
    if(park()) return {};
    const double side=widthStep*sizeStep*.5;
    if(roof())
    {
        const double end=roofRun()*(tile()?2.:1.);
        return {15.,end-(tile()?15.:10.),610.+side,0.,end,platform(),pitch()};
    }
    const double extension=depthStep*sizeStep;
    if(balcony()) return {180.,922.+extension,696.+side,146.,956.+extension,888.+extra(),29.};
    if(wall()) return {343.6,973.6+extension,645.+side,313.6,1003.6+extension,642.+extra(),34.};
    if(fence()) return {1145.,1895.+extension,485.+side,1109.,1931.+extension,568.+extra(),35.};
    return {749.,1499.+extension,485.+side,713.,1535.+extension,568.+extra(),35.};
}

inline bool Build::roomsFollowHouse() const
{
    return design.custom && !independentRooms && design.roomWidth==HouseDesign::shellWidth(*this) &&
           design.roomDepth==HouseDesign::shellDepth(*this);
}

// Called only on a proposed shell. Resize keeps wall junctions and door
// widths, then validates the complete furniture layout on both storeys.
inline bool Build::refitLinkedRooms(const Build& previous)
{
    if(!design.custom || (widthStep==previous.widthStep && depthStep==previous.depthStep)) return true;
    if(previous.roomsFollowHouse()) return design.matchShell(*this);
    independentRooms=true;
    return true;
}

inline bool Build::resizeHouse(int widthSteps,int depthSteps,bool* interiorBlocked)
{
    if(interiorBlocked) *interiorBlocked=false;
    if(park()) return false;
    // Test the complete proposal before touching the live scene. In particular
    // a point on the rear roof must never silently move to the front pitch.
    Build next=*this;
    next.widthStep=widthSteps;
    next.depthStep=depthSteps;
    if(!next.dimensionsOK() || !next.zonesOK()) return false;
    if(!next.refitLinkedRooms(*this))
    {
        if(interiorBlocked) *interiorBlocked=true;
        return false;
    }
    if(!next.layoutOK() || next.count>next.inputs()) return false;
    for(int i=0;i<next.count;++i)
        if(next.lines[i].bends<0 || next.lines[i].bends>3) return false;
    const double lengthCm=next.wireLength();
    if(!std::isfinite(lengthCm) || lengthCm<0.) return false;
    widthStep=widthSteps;
    depthStep=depthSteps;
    design=std::move(next.design);
    independentRooms=next.independentRooms;
    return true;
}

// Leave one centimetre inside each side of the plan. This reserves all
// usable ground without claiming a hand-drawn edge-to-edge exclusion.
inline int Build::gardenStrip() const
{
    if(!canTrimGarden() || zones<1 || zones>maxZones) return -1;
    for(int k=0;k<zones;++k)
    {
        const auto& z=zone[k];
        if(z.at.face==Face::Ground && z.at.v==0. && z.halfV==699. &&
           z.at.u-z.halfU==-740. && z.halfU>=10. && z.halfU<=gardenLimit()*10. &&
           std::fmod(z.halfU,10.)==0.) return k;
    }
    return -1;
}
inline int Build::gardenCut() const
{
    const int k=gardenStrip();
    return k<0?0:int(zone[k].halfU/10.);
}
inline bool Build::resizeGarden(int steps)
{
    if(!canTrimGarden() || steps<0 || steps>gardenLimit() || !zonesOK()) return false;
    if(steps==gardenCut()) return true;
    Build next=*this;
    int k=gardenStrip();
    if(!steps)
    {
        for(int i=k+1;i<zones;++i) next.zone[i-1]=zone[i];
        --next.zones;
    }
    else
    {
        if(k<0)
        {
            if(zones>=maxZones) return false;
            k=next.zones++;
        }
        const double half=steps*sizeStep*.5;
        next.zone[k]={{Face::Ground,-740.+half,0.},half,699.};
    }
    if(!next.layoutOK() || next.count>next.inputs()) return false;
    for(int i=0;i<next.count;++i)
    {
        if(next.lines[i].bends<0 || next.lines[i].bends>3) return false;
        for(int j=0;j<next.lines[i].bends;++j)
            if(next.lines[i].via[j].face==Face::Ground && next.lines[i].via[j].u<next.gardenEdge()) return false;
    }
    const double lengthCm=next.wireLength();
    if(!std::isfinite(lengthCm) || lengthCm<0.) return false;
    *this=std::move(next);
    return true;
}

inline int Build::openings(Opening (&panes)[8]) const
{
    int n=0;
    if(roof())
    {
        const auto h=house();
        for(int i=0;i<h.frontWindows();++i) panes[n++]={h.frontBay(i),154.,163.,181.};
        panes[n++]={h.doorY(),120.,145.,240.};
        if(upperFloor()) for(int i=0;i<=h.frontWindows();++i) panes[n++]={h.frontBay(i),438.,138.,158.};
    }
    else if(balcony())
    {
        for(double y:{-305.,0.,305.}) panes[n++]={y,456.+extra(),190.,249.};
        for(double y:{-305.,0.,305.}) panes[n++]={y,741.+extra(),152.,160.};
    }
    else if(wall())
    {
        for(double y:{-420.,-143.,132.,404.}) panes[n++]={y,460.,141.,165.};
    }
    else if(!park())
    {
        for(int level=0;level<2;++level)
            for(int i=-1;i<=1;++i)
            {
                if(!level && i==1) panes[n++]={Home::baySpacing,113.,121.,226.};
                else panes[n++]={i*Home::baySpacing,164.+284.*level,131.,152.};
            }
    }
    return n;
}

inline bool Build::has(Face f) const
{
    if(f==Face::EG) return !park() && style()!=4;
    if(f==Face::OG) return !park() && style()!=1;
    if(homeStyle==4 && f!=Face::Terrace && f!=Face::Facade) return false;
    if(f==Face::Ground) return true;
    if(f==Face::Terrace) return balcony() || retroBalcony();
    if(f==Face::Rear) return house().slope>0.;
    return !park() && (f==Face::Facade || f==Face::Roof);
}

inline Bounds Build::limits(Face f) const
{
    const auto h=house();
    // Same local origin as the floor editor and the furnished cutaway.
    // The equipment footprint is inset separately in unitOK().
    if(indoor(f)) return {h.front+apartment::front,h.front+design.rear(),design.half()};
    if(f==Face::Ground) return {gardenEdge(),park()?702.:balcony()?-4.:fence()?340.:h.front-4.,700.};
    if(f==Face::Terrace) return {balconyFront()+2.,h.front-4.,210.};
    if(f==Face::Facade) return {balcony()?platform()+3.:3.,h.edgeZ-32.,h.halfWidth-10.};
    if(f==Face::Rear) return {h.ridge()+14.,h.right-8.,h.halfWidth};
    return {h.left+8.,h.slope?h.ridge()-14.:h.right-8.,h.halfWidth};
}

inline double Build::inclination(Face f) const
{
    return f==Face::Roof?house().slope:f==Face::Rear?-house().slope:0.;
}
inline bool Build::supportsPanelSite(Site s) const
{
    if(s==site) return true;
    if(s==Site::Balcony) return canAddBalcony() && balconyUnit<0;
    if(park() || s<Site::Fence || s>=Site::Park || !has(siteFace(s))) return false;
    // A tenant may use their own terrace or its facade, not the communal
    // roof or the front lawn. A fence needs the actual game fence.
    if(balcony() || homeStyle==4) return s==Site::Wall;
    if(s==Site::Tile || s==Site::Flat) return (s==Site::Tile)==(house().slope>0.);
    return s==Site::Garden || s==Site::Wall;
}

inline Bounds Build::panelBounds(Site s) const
{
    if(s==site)
    {
        if(wall()) return {72.,245.,panelSide()};
        if(fence()) return {57.,114.,panelSide()};
        if(balcony()) return {platform(),platform()+152.,panelSide()};
        // The installer can use the former access strip after handover.
        // Stay inside the actual ridge guard, chimney and roof margins.
        if(originalSmallLot && tile()) return {56.,guardX()-23.,panelSide()};
        const double edge=large()?(roof()?roofRun()-33.:690.):tile()?guardX()-104.:508.;
        return {large()?85.:103.,edge,panelSide()};
    }
    if(s==Site::Balcony) return {balconyDeck(),balconyDeck()+152.,210.};
    if(s==Site::Garden) return {std::max(-665.,gardenEdge()),roof()?-90.:150.,410.};
    if(s==Site::Wall) return {balcony()?platform()+65.:66.,balcony()?platform()+230.:house().edgeZ-92.,
                             balcony()?204.:house().halfWidth-24.};
    const auto top=limits(Face::Roof);
    return {top.lo+22.,top.hi-20.,top.side-26.};
}

inline Bounds Build::zoneBounds(Face f) const
{
    // The full lot stays visible, including the reserved street strip.
    if(f==Face::Ground && canTrimGarden()) return {-740.,house().front-4.,700.};
    if(f==Face::Terrace && balcony()) return {platform()-36.,platform()+151.,210.};
    if(f==Face::Ground && fence()) return {0.,184.,436.};
    return limits(f);
}
inline bool Build::zonesOK() const
{
    if(zones<0 || zones>maxZones || (zones && !housePlanned)) return false;
    for(int k=0;k<zones;++k)
    {
        const auto& z=zone[k];
        const auto f=z.at.face;
        if(f<Face::Ground || f>Face::Rear || !has(f) ||
           !std::isfinite(z.at.u) || !std::isfinite(z.at.v) ||
           !std::isfinite(z.halfU) || !std::isfinite(z.halfV) ||
           z.halfU<5. || z.halfV<5. ||
           !zoneBounds(f).inside(z.at,z.halfU-.001,z.halfV-.001)) return false;
    }
    return true;
}
inline bool Build::blockedByZone(int i) const
{
    const auto at=panelAnchor(i);
    for(int k=0;k<zones && k<maxZones;++k)
    {
        const auto& z=zone[k];
        if(z.at.face!=at.face) continue;
        const double du=at.u-z.at.u,dv=at.v-z.at.v;
        if(panelVertical(i))
        {
            if(std::abs(du)<z.halfU+panelHeight(i)*.5*std::sin(panelTilt(i)*rad)-.001 &&
               std::abs(dv)<z.halfV+panelWidth(i)*.5-.001) return true;
            continue;
        }
        // Test both rectangles' axes so a yawed rack can still occupy a
        // free corner. Touching a marked edge without crossing it is legal.
        bool overlaps=true;
        for(V axis:{V{1.,0.,0.},V{0.,1.,0.},run(i),sideAxis(i)})
            if(std::abs(du*axis.x+dv*axis.y)+.001>=extent(i,axis)+
               z.halfU*std::abs(axis.x)+z.halfV*std::abs(axis.y)) { overlaps=false; break; }
        if(overlaps) return true;
    }
    return false;
}

// The added terrace can occupy a previously clear gap between windows.
// Test separately on either side of the slab so a cabinet can still sit
// on the decking or under it. Distances are measured out from the facade.
inline bool hitsRetroBalcony(const Build& b,double y,double halfY,double base,double top,
                             double nearWall,double farWall)
{
    const double deck=b.balconyDeck(),side=b.limits(Face::Terrace).side;
    const double depth=b.house().front-b.balconyFront();
    const double inner=std::abs(y)-halfY,outer=std::abs(y)+halfY;
    if(inner>=side+3.5 || nearWall>=depth+3.5) return false;
    if(base<deck && top>deck-30. && inner<side+1. && nearWall<depth+1.) return true;
    if(base<deck-26.5 && top>deck-111.5 && nearWall<depth*.63+4. &&
       std::abs(std::abs(y)-(side-b.braceInset))<halfY+7.) return true;
    if(top<=deck) return false;
    if(base<deck+129. && farWall>depth-3.5) return true;
    if(base>=deck+118.) return false;
    if(outer>side-3.5 && farWall>b.railReturnDepth-3.5) return true;
    return nearWall<b.railReturnDepth+3.5 && outer>side-b.railInset-3.5 &&
           (inner<side-b.railInset+3.5 || farWall>b.railReturnDepth-3.5);
}

inline bool Build::panelPositionOK(int i) const
{
    const auto s=panelSite(i);
    if(!supportsPanelSite(s) || !std::isfinite(pose[i].up) || !std::isfinite(pose[i].across)) return false;
    if(zones && blockedByZone(i)) return false;
    const auto at=panelAnchor(i);
    const auto bounds=panelBounds(s);
    const double halfY=extent(i,{0.,1.,0.}), halfX=panelVertical(i)?0.:extent(i,{1.,0.,0.});
    if(at.u-halfX<bounds.lo-.001 || at.u+halfX>bounds.hi+.001 || std::abs(at.v)+halfY>bounds.side+.001)
        return false;
    if(panelRoof(i) && (items || s!=site || (!large() && !emptyLot)) && hitsRoofObject(at.u,at.v,halfX,halfY))
        return false;
    // Too tall for the railing: the lower edge would pass the balcony floor.
    if(s==Site::Balcony && !balconyKept && !balconyFits(panelHeight(i))) return false;
    if(s==site) return true;
    if(s==Site::Wall)
    {
        Opening windows[8];
        const int n=openings(windows);
        const double halfZ=.5*panelHeight(i)*std::sin(panelTilt(i)*rad)+5.;
        if(retroBalcony() && hitsRetroBalcony(*this,at.v,halfY,at.u-halfZ,at.u+halfZ,
                                             0.,house().front-center(i).x+panelHalfRun(i)+5.)) return false;
        for(int k=0;k<n;++k)
        {
            const auto& w=windows[k];
            if(std::abs(at.v-w.y)<halfY+w.halfWidth() && at.u+halfZ>w.base() && at.u-halfZ<w.top()) return false;
        }
    }
    if(s==Site::Garden)
    {
        if(roof() && std::abs(at.u+323.)<halfX+42. && std::abs(at.v+436.)<halfY+48.) return false;
        if(!roof() && at.u+halfX>-36. && std::abs(at.v-liftY)<100.+halfY) return false;
        if(hasPlanters())
            for(double bed:planter::rows)
                if(planter::hits(at,bed,halfX,halfY+.5)) return false;
        for(int k=0;k<items;++k)
        {
            const auto& d=decor[k];
            const double gap=customEnvironment && d.item==Item::House?0.:8.;
            if(d.at.face==Face::Ground && std::abs(at.u-d.at.u)<halfX+d.groundDepth()+gap &&
               std::abs(at.v-d.at.v)<halfY+d.groundWidth()+gap) return false;
        }
    }
    return true;
}
// The lawn is level. Beyond it use the same smooth field profile as
// Tools/MakeHills.py (ground), evaluated at the centre of each house.
// The terrain mesh itself interpolates this profile over 4.3 m triangles.
inline double groundLevel(double cmX,double cmY)
{
    const double x=cmX*.01,y=cmY*.01;
    if(std::abs(x)<=47. && std::abs(y)<=48.) return 0.;
    auto fade=[](double lo,double hi,double value)
    {
        const double t=std::clamp((value-lo)/(hi-lo),0.,1.);
        return t*t*(3.-2.*t);
    };
    auto square=[](double value){ return value*value; };
    // Undo the gentle horizontal warping of the field grid.
    double u=x,v=y;
    for(int k=0;k<6;++k)
    {
        u=x-fade(55.,169.,std::abs(v))*(14.*std::sin(v/56.)+.093*v-3.1*std::cos(v/22.));
        v=y-fade(51.,135.,std::abs(u))*(11.8*std::sin(u/48.)+.124*u+3.1*std::sin(u/23.));
    }
    const double edge=std::max(std::abs(u)-47.,std::abs(v)-48.);
    const double r=std::hypot(x,y);
    const double hills=1.8+.012*r+1.23*std::sin(.023*x+.019*y)+1.6*std::cos(.038*x-.027*y)
        +.63*std::sin(.051*x+.066*y)+2.35*std::sin(.013*x-.017*y)
        +3.8*std::exp(-square((x-290.)/69.)-square((y-103.)/66.))
        +4.2*std::exp(-square((x-60.)/47.)-square((y-255.)/44.));
    const double verge=std::abs(u+12.3);
    const double ditch=(1.-fade(.18,.86,std::abs(verge-4.45)))*fade(48.,65.,std::abs(v));
    const double z=-.01+.015*(1.-fade(3.25,4.71,verge))-.146*ditch+.165*fade(0.,8.,edge)
        +std::max(.016*r,hills)*fade(0.,129.,edge)
        +fade(1.,29.,edge)*(.143*std::sin(.128*x+.057*y)+.087*std::cos(.171*y-.083*x));
    return std::max(0.,100.*z);
}
inline V Build::surface(Anchor a) const
{
    if(a.face==Face::Ground) return {a.u,a.v,groundLevel(a.u,a.v)};
    if(indoor(a.face)) return {a.u,a.v,a.face==Face::EG?4.:balcony()?platform():288.};
    if(a.face==Face::Facade) return {house().front,a.v,a.u};
    const bool top=a.face==Face::Roof || a.face==Face::Rear;
    return {a.u,a.v,top?house().roofZ(a.u):a.face==Face::Terrace?balconyDeck():0.};
}
inline V Build::out(Face f) const
{
    if(f==Face::Facade) return {-1.,0.,0.};
    const double r=inclination(f)*rad;
    return {-std::sin(r),0.,std::cos(r)};
}
inline bool Build::pickSurface(V origin,V ray,Anchor& hit,Face only) const
{
    double distance=1.e7;
    bool found=false;
    for(Face f:{Face::Ground,Face::Terrace,Face::Facade,Face::Roof,Face::Rear,Face::EG,Face::OG})
    {
        if(indoor(f) && f!=only) continue;
        if(!has(f) || (only!=Face::Auto && f!=only)) continue;
        const auto n=out(f);
        const double d=ray.dot(n);
        if(d>-.0001) continue;
        const auto bounds=limits(f);
        const double t=(surface({f,bounds.lo,0.})-origin).dot(n)/d;
        if(t<=0. || t>=distance) continue;
        const auto p=origin+ray*t;
        const Anchor point{f,f==Face::Facade?p.z:p.x,p.y};
        if(!bounds.inside(point)) continue;
        hit=point;
        distance=t;
        found=true;
    }
    return found;
}

inline Anchor Build::unitAnchor() const
{
    if(mount.face!=Face::Auto) return mount;
    if(large()) return {Face::Ground,std::max(-316.,gardenEdge()+36.),-245.};
    if(balcony()) return {Face::Terrace,122.,-153.};
    return {roof()?Face::Roof:Face::Ground,wall()||fence()?285.:516.,-460.};
}
// Use the nearest clear edge when dragging the rack. A narrow gap between
// neighbouring beds may fit the cursor but not the complete 60 x 98 cm stand.
inline Anchor Build::clearPlanters(Anchor at) const
{
    if(at.face!=Face::Ground || !hasPlanters()) return at;
    constexpr double dx=33.,dy=52.; // footprint plus the cable clearance
    for(double row:planter::rows) if(planter::hits(at,row,dx,dy))
    {
        const auto bounds=limits(at.face);
        auto best=at;
        double distance=1.e9;
        auto test=[&](Anchor edge)
        {
            if(!bounds.inside(edge,30.,49.)) return;
            for(double y:planter::rows) if(planter::hits(edge,y,dx,dy)) return;
            const double move=std::abs(edge.u-at.u)+std::abs(edge.v-at.v);
            if(move<distance) { best=edge; distance=move; }
        };
        for(double sign:{-1.,1.})
        {
            test({at.face,planter::x+sign*(planter::halfX+dx),at.v});
            test({at.face,at.u,row+sign*(planter::halfY+dy)});
        }
        return best;
    }
    return at;
}
// Old saved positions, existing extra stations and hand-drawn cable pins
// take priority over a decorative bed. Never invalidate a paid layout or
// rewrite its coordinates. Both the mesh and the cable graph use this test.
inline bool Build::showPlanter(double row) const
{
    if(!hasPlanters()) return false;
    auto anchor=unitAnchor();
    if(anchor.face==Face::Ground && std::abs(anchor.u-planter::x)<planter::halfX+33.)
    {
        for(int s=0;s<(luna()?2:stationCount());++s)
        {
            anchor.v=unitAnchor().v+stationOffset(s);
            if(planter::hits(anchor,row,33.,52.)) return false;
        }
    }
    for(int i=0;i<count && i<energy::maxPanels;++i)
        for(int j=0;j<lines[i].bends && j<3;++j)
            if(planter::hits(lines[i].via[j],row,3.,3.)) return false;
    return true;
}
inline V Build::unitAt(double x,double y,double z) const
{
    const auto a=unitAnchor();
    const auto foot=surface(a);
    // Keep MAX upright on both pitches. Its adjustable feet alone touch
    // the roof. Every visual, power and data connector uses this frame.
    if(a.face==Face::Facade) return foot+V{x-24.5,y,z-35.};
    if(solarbankMax()) return foot+V{x,y,z+maxbank::clearance(inclination(a.face),0.)};
    const double t=inclination(a.face)*rad;
    return foot+V{std::cos(t)*x,y,std::sin(t)*x}+out(a.face)*(z+(t==0.?.45:1.55));
}

// An AE111 on the Power Dock keeps its own level tray even though the
// original 4 Pro (and the dock) follow the roof. Wall brackets use the
// original 35 cm datum, with the offset measured along the facade.
inline V Build::maxDockAt(double x,double y,double z) const
{
    const auto at=unitAnchor();
    const double offset=stationOffset(1);
    if(at.face==Face::Facade) return unitAt(x,y+offset,z);
    return surface(at)+V{x,y+offset,z+maxbank::clearance(inclination(at.face),0.)};
}

// The AC retrofit is a separate rack. On either roof pitch only its
// levelling feet follow the slope. The original microinverters and all
// PV cable points stay in their original frame.
inline V Build::acAt(double x,double y,double z) const
{
    const auto at=acStoreAnchor();
    if(!solarbankMaxACStore()) return unitAt(x,y+acStoreOffset,z);
    return surface(at)+V{x,y,z+maxbank::clearance(inclination(at.face),0.)};
}

inline double Build::depthOf(const Decor& d) const
{
    if(d.item!=Item::Skylight) return d.depth();
    return d.depth()*std::cos(inclination(d.at.face)*rad);
}
inline bool Build::hitsRoofObject(double x,double y,double halfX,double halfY,int skip) const
{
    if(!emptyLot && !large())
    {
        if(tile() && std::abs(x-494.)<51.+halfX && std::abs(y-524.)<52.+halfY) return true;
        if(site==Site::Flat &&
           ((std::abs(x-926.)<47.+halfX && std::abs(y-237.)<53.+halfY) ||
            (std::abs(x-860.)<108.+halfX && std::abs(y+284.)<79.+halfY))) return true;
    }
    for(int k=0;k<items;++k)
    {
        const auto& d=decor[k];
        if(k!=skip && d.rooftop() && std::abs(x-d.at.u)<depthOf(d)+halfX && std::abs(y-d.at.v)<d.width()+halfY)
            return true;
    }
    return false;
}

inline double Build::equipmentHeight(int station) const
{
    if(solarbankMaxACStore() && station==acrack::acTower)
        return std::max(75.,acrack::top+maxbank::height(true,packs));
    if(hasACStore() && station==acrack::acTower)
    {
        const double head=acStore==0?48.9:acStore==1?28.2:acStore==2?29.4:acStore<=5?82.:85.585;
        const int n=streamACHeads(acStore)>1?streamPacksAt(acStore,packs,0):packs;
        return std::max(75.,acrack::top+head+packPitch(pack)*n);
    }
    if(hasACStore()) return 75.; // retained microinverter brackets
    if(station<0) return 75.; // original bare rack used when locating neighbours
    if(maxDocked() && station==1) return maxbank::base+maxbank::postHeight(0);
    if(luna() && station==1) return lunaHeight()+8.;
    if(solarbankMax()) return maxbank::base+std::max(maxbank::height(false,packs),maxbank::postHeight(packs));
    const int n=stationPacks(station);
    if(n<=0) return 75.;
    const int id=stationUnit(station);
    const double lift=n*packPitch(stationPack(station));
    // On the floor-mounted Solarbank and its peers the shelf stays below
    // the head. Other devices also raise the original cable rail.
    double top=75.;
    if(id==2 || id==4) top=(station?13.:id==4?15.65:19.65)+(id==4?33.85:26.25);
    else if(Sun500::supports(id)) top=Sun500::base+Sun500::height;
    else if(id==Flow2400::id) top=Flow2400::base+Flow2400::height+1.64;
    else if(id==16 && station && !multiPV()) top=13.+48.9;
    else if(id==6) top=59.;
    return std::max(75.,top+lift);
}
inline bool Build::unitOK() const
{
    const auto main=unitAnchor();
    if(!equipmentFits(main,0)) return false;
    for(int s=1;s<(luna()?2:stationCount());++s)
    {
        auto at=main;
        at.v+=stationOffset(s);
        if(!equipmentFits(at,s)) return false;
    }
    return true;
}
inline bool Build::legacyUnitOK() const
{
    if(count<1 || count>energy::maxPanels || unit<0 || unit>=deviceCount || items<0 || items>capacity ||
       !legacyStationFits(0.)) return false;
    if(separateRacks() || luna())
        for(int s=1;s<(luna()?2:stationCount());++s)
            if(!legacyStationFits(stationOffset(s,true))) return false;
    return true;
}
inline bool Build::equipmentFits(Anchor a,int station,bool previous) const
{
    const double c=std::cos(inclination(a.face)*rad);
    const bool wallMounted=a.face==Face::Facade;
    if(!previous && wallMounted && solarbankMax() && packs>maxbank::wallPacks) return false;
    const bool level=!previous && (solarbankMax() || (maxDocked() && station==1) ||
                                  (solarbankMaxACStore() && station==acrack::acTower));
    const double scale=level?1.:c;
    auto space=limits(a.face);
    // The fence's editable ground ends at the fence. A MAX AC tied to
    // the wall-mounted inverter instead stands on the house apron. Only
    // its derived support position may use that strip of ground.
    if(fence() && solarbankMaxACStore() && station==acrack::acTower &&
       a.face==Face::Ground && unitAnchor().face==Face::Facade)
    {
        space.hi=house().front;
        space.side=house().halfWidth;
    }
    if(!has(a.face) || !space.inside(a,wallMounted?40.:30.*scale,49.)) return false;
    // The top of the controller rises with every module. The wall anchor
    // is 35 cm above the bracket base, not halfway up the expanded stack.
    const double height=previous && solarbankMax()?maxbank::base+maxbank::height(false,packs):
        previous && !sunEnergyXT() && unit!=Flow2400::id?75.:equipmentHeight(station);
    if(wallMounted && height>75. && a.u+height-35.>limits(a.face).hi) return false;
    if(indoor(a.face) && !roomClear(*this,a.face,a.u-house().front,a.v)) return false;
    if(wallMounted || a.face==Face::Ground || (!previous && a.face==Face::Terrace))
    {
        const double wallGap=house().front-a.u;
        const double base=a.face==Face::Terrace?balconyDeck():0.;
        if(balconyUnit>=0 && a.face==Face::Terrace)
        {
            const auto occupied=balconyMount();
            if(std::abs(a.u-occupied.u)<60. && std::abs(a.v-occupied.v)<98.) return false;
        }
        if(retroBalcony() && hitsRetroBalcony(*this,a.v,49.,wallMounted?a.u-38.:base,
            wallMounted?a.u+std::max(38.,height-35.):base+height,
            wallMounted?0.:wallGap-30.,wallMounted?50.:wallGap+30.)) return false;
        Opening panes[8];
        const int n=openings(panes);
        for(int k=0;k<n;++k)
        {
            const auto o=panes[k];
            if(std::abs(a.v-o.y)>=o.halfWidth()+45.) continue;
            if(wallMounted && a.u+(height>75.?height-35.:38.)>o.base() && a.u-38.<o.top()) return false;
            if(!wallMounted && o.door() && wallGap<81.) return false;
            // A folded window sill projects 16.2 cm. Keep the 30 cm
            // half-depth of the stand clear only at the affected heights.
            if(!previous && !wallMounted && wallGap<46.2 && base<o.top() && base+height>o.base()) return false;
        }
    }
    if(a.face==Face::Roof || a.face==Face::Rear)
    {
        if(hitsRoofObject(a.u,a.v,33.*scale,51.)) return false;
        // The casing follows the roof, while the chimney stays vertical.
        // On a steep pitch its uphill side can hit the top of a device even
        // when the feet clear the flashing. Check the downhill overhang too.
        const double towardsRidge=a.face==Face::Roof?1.:-1.;
        const double reach=level?22.:22.*c+height*std::abs(out(a.face).x);
        auto crossesStack=[&](double x,double y,double capDepth,double capWidth)
        {
            const double uphill=towardsRidge*(a.u-x);
            return uphill>0. && uphill<reach+capDepth && std::abs(y-a.v)<49.+capWidth;
        };
        if(!large() && !emptyLot && tile() && crossesStack(494.,524.,40.,45.)) return false;
        for(int i=0;i<items;++i)
        {
            const auto& d=decor[i];
            if(d.item==Item::Chimney && d.at.face==a.face &&
               crossesStack(d.at.u,d.at.v,40.*d.roofLength()/102.,45.*d.roofWidth()/104.)) return false;
        }
        if(roof() && a.face==Face::Roof && a.u<101. && std::abs(a.v)>396.) return false;
        if(roof() && a.face==Face::Roof && !large() && std::abs(a.u-guardX())<35.) return false;
    }
    if(a.face==Face::Ground && roof())
    {
        if((a.u>-193. && std::abs(a.v)>409.) || (std::abs(a.u+323.)<68. && std::abs(a.v+436.)<85.))
            return false;
    }
    if((a.face==Face::Ground || a.face==Face::Terrace) && !roof() && a.u>-36. && a.u<257. && std::abs(a.v-liftY)<100.)
        return false;
    // The projected panel and equipment footprints can overlap in plan
    // when the two objects stand on entirely different floors.
    for(int i=0;i<count;++i)
    {
        const auto p=center(i);
        if(std::abs(p.y-a.v)>=extent(i,{0.,1.,0.})+51.) continue;
        if(wallMounted && panelSite(i)==Site::Wall && std::abs(p.z-a.u)<panelHeight(i)*.5+(p.z>a.u?height-32.:43.)) return false;
        if(a.face==Face::Ground && (panelSite(i)==Site::Fence || panelSite(i)==Site::Wall) &&
           a.u>p.x-extent(i,{1.,0.,0.})-32. && p.z-panelHeight(i)*.5<height) return false;
        if(!panelVertical(i) && a.face==panelFace(i) && std::abs(p.x-a.u)<extent(i,{1.,0.,0.})+32.*scale) return false;
        if(panelSite(i)==Site::Balcony && a.face==Face::Terrace && a.u<balconyFront()+39.) return false;
    }
    return true;
}

inline bool Build::placeUnit(Face f)
{
    if(f<Face::Ground || f>=Face::Auto || !has(f)) return false;
    const auto before=mount;
    const auto start=unitAnchor();
    bool hadSpace=false;
    auto clear=[&](){ return unitOK() && (!hasACStore() || acStorePositionOK()); };
    if(start.face==f && clear()) return true;
    const auto b=limits(f);
    auto ready=[&]()
    {
        if(!clear()) return false;
        if(!indoor(f)) return true;
        hadSpace=true;
        return wireLength()>=0.;
    };
    // Keep an existing position when moving to the other storey. Sample
    // the whole plan if its walls, stairs or furniture differ.
    if(indoor(start.face) && indoor(f))
    {
        mount={f,start.u,start.v};
        if(ready()) return true;
    }
    for(double u:{.5,.25,.75,.12,.88})
    {
        const double x=b.lo+(b.hi-b.lo)*u;
        for(int j=0;j<=2*int(b.side/10.);++j)
        {
            const double y=std::clamp(start.v,-b.side+51.,b.side-51.)+((j%2)?1.:-1.)*((j+1)/2)*20.;
            mount=clearPlanters({f,x,y});
            if(ready()) return true;
        }
    }
    // Furnished custom plans can leave only a narrow strip at a rear or
    // side wall. Do not reject that floor merely because a sample missed it.
    if(indoor(f) && design.custom && !hadSpace)
    {
        const int nx=std::max(1,int(std::ceil((b.hi-b.lo-60.)/10.)));
        const int ny=std::max(1,int(std::ceil((2.*b.side-98.)/10.)));
        for(int i=0;i<=nx && !hadSpace;++i) for(int j=0;j<=ny;++j)
        {
            mount={f,b.lo+30.+(b.hi-b.lo-60.)*i/nx,49.-b.side+(2.*b.side-98.)*j/ny};
            if(ready()) return true;
            if(hadSpace) break; // a blocked cable, not a narrow strip
        }
    }
    mount=before;
    return false;
}
inline bool Build::switchSurface(int by)
{
    const auto start=unitAnchor();
    for(int i=1;i<int(Face::Auto);++i)
    {
        const auto f=static_cast<Face>((int(start.face)+int(Face::Auto)+by*i)%int(Face::Auto));
        if(f!=start.face && placeUnit(f)) return true;
    }
    return false;
}

inline bool Build::itemOK(int i,bool beforePanels) const
{
    if(i<0 || i>=items) return false;
    const auto& d=decor[i];
    const auto p=d.at;
    if(d.item<Item::Maple || d.item>Item::Skylight || d.variant<0 || !d.sizeOK() ||
       !std::isfinite(p.u) || !std::isfinite(p.v)) return false;
    if(d.rooftop())
    {
        const double dx=depthOf(d),dy=d.width();
        if((p.face!=Face::Roof && p.face!=Face::Rear) || !has(p.face)) return false;
        if(!limits(p.face).inside(p,dx+6.,dy+6.) || hitsRoofObject(p.u,p.v,dx+8.,dy+8.,i)) return false;
        if(roof() && p.face==Face::Roof)
        {
            if(p.u-dx<95. || (!large() && std::abs(p.u-guardX())<dx+18.)) return false;
            if(!beforePanels) for(int k=0;k<count;++k)
                if(panelRoof(k) && std::abs(p.u-center(k).x)<extent(k,{1.,0.,0.})+dx+10. &&
                   std::abs(p.v-across(k))<extent(k,{0.,1.,0.})+dy+10.) return false;
        }
        return true;
    }
    if(p.face!=Face::Ground) return false;
    if(customEnvironment && d.item==Item::House)
    {
        // Neighbours are shading volumes, not building permits. Joined
        // houses, roads and vegetation do not reserve parts of the plot.
        if(std::abs(p.u)>neighbourRange || std::abs(p.v)>neighbourRange) return false;
        const auto h=house();
        const double x=d.depth(),y=d.width();
        if(p.u+x>h.front && p.u-x<h.back && std::abs(p.v)<h.halfWidth+y) return false;
        for(int j=0;j<count;++j)
        {
            const auto c=center(j);
            if(std::abs(c.x-p.u)<extent(j,{1.,0.,0.})+x &&
               std::abs(c.y-p.v)<extent(j,{0.,1.,0.})+y) return false;
        }
        for(int s=0;s<(luna()?2:stationCount());++s)
        {
            const auto m=unitAt(0.,stationOffset(s),0.);
            if(std::abs(m.x-p.u)<x+35. && std::abs(m.y-p.v)<y+50.) return false;
        }
        if(hasACStore())
        {
            const auto m=acAt(0.,0.,0.);
            if(std::abs(m.x-p.u)<x+35. && std::abs(m.y-p.v)<y+50.) return false;
        }
        return true;
    }
    if(std::abs(p.u)>3650. || std::abs(p.v)>2820.) return false;
    // During construction keep the full working clearance. The post-install
    // editor permits overhanging foliage, but preserves all solid footprints.
    const double dx=customEnvironment?d.groundDepth():d.depth();
    const double dy=customEnvironment?d.groundWidth():d.width();
    if(p.u+dx>-1720. && p.u-dx<-744.) return false;
    // Keep the construction lane free until commissioning. Afterwards
    // trees can also be planted in the garden, clear of the installed kit.
    if(p.u+dx>-735. && p.u-dx<(park()?3210.:1560.) && std::abs(p.v)<820.+dy)
    {
        if(!customEnvironment || d.item==Item::House || park()) return false;
        if(std::abs(std::abs(p.v)-fenceSide())<dy+10.) return false;
        if(p.u+dx>house().front-30. && std::abs(p.v)<house().halfWidth+dy) return false;
        if(balcony() && p.u+dx>0. && std::abs(p.v)<210.+dy) return false;
        if(fence() && std::abs(p.u-345.)<dx+15. && std::abs(p.v)<790.+dy) return false;
        for(int j=0;j<count;++j)
        {
            const auto c=center(j);
            if(std::abs(c.x-p.u)<extent(j,{1.,0.,0.})+dx+16. &&
               std::abs(c.y-p.v)<extent(j,{0.,1.,0.})+dy+16.) return false;
        }
        if(hasACStore())
        {
            const auto rack=acStoreAnchor();
            if(rack.face==Face::Ground && std::abs(rack.u-p.u)<dx+40. &&
               std::abs(rack.v-p.v)<dy+11.+streamACClearance(acStore)) return false;
        }
        const auto m=unitAnchor();
        if(m.face==Face::Ground && std::abs(m.u-p.u)<dx+40.)
        {
            for(int s=0;s<(luna()?2:stationCount());++s)
                if(std::abs(m.v+stationOffset(s)-p.v)<dy+60.) return false;
        }
    }
    if(!park())
    {
        // Deep roofs and duplexes can extend beyond the reserved work area.
        // Use the eaves as well as the walls when checking a tree or house.
        const auto h=house();
        const double side=h.halfWidth+20.+dy;
        const bool twin=homeStyle==2 && !wall() && !balcony();
        if(p.u+dx>h.left && p.u-dx<h.right &&
           (std::abs(p.v)<side || (twin && std::abs(p.v-twinY())<side))) return false;
    }
    for(int k=0;k<items;++k)
    {
        const auto& other=decor[k];
        if(k==i || other.rooftop() || (customEnvironment && other.item==Item::House)) continue;
        const double ox=customEnvironment?other.groundDepth():other.depth();
        const double oy=customEnvironment?other.groundWidth():other.width();
        if(std::abs(p.u-other.at.u)<dx+ox+25. && std::abs(p.v-other.at.v)<dy+oy+25.) return false;
    }
    return true;
}
inline bool Build::sceneOK() const
{
    if(items<0 || items>capacity) return false;
    for(int k=0;k<items;++k) if(!itemOK(k)) return false;
    return true;
}
inline bool Build::seedEnvironment()
{
    if(customEnvironment || park() || !sceneOK()) return false;
    customEnvironment=true;
    if(emptyLot) return true;
    // The local plots and trees in SolarNature::Neighbourhood become
    // individual objects. Existing custom scenery has placement priority.
    auto place=[&](Item kind,double x,double y,int id,double height=0.)
    {
        if(items>=capacity) return;
        decor[items++]={kind,{Face::Ground,x,y},id,100,height};
        if(!itemOK(items-1)) --items;
    };
    const bool pair=homeStyle==2;
    place(Item::House,-2475.,-1720.,0);
    place(Item::House,-2590.,-58.,2);
    place(Item::House,-2750.,1690.,3);
    place(Item::House,352.,-2065.,4);
    place(Item::House,564.,pair?2820.:2090.,6);
    place(Item::House,3070.+rearOffset(),0.,7);
    place(Item::House,3070.+rearOffset(),-1810.,8);
    place(Item::House,3070.+rearOffset(),1810.,9);
    place(Item::Maple,1076.,-1088.,14,694.);
    place(Item::Fir,1460.,-1415.,15,513.);
    // The cherry and the birch of the neighbours keep their kind as objects.
    if(!pair) place(Item::Maple,1276.,1165.,16+3*Decor::kindStep,627.);
    place(Item::Maple,-404.,pair?2115.:1365.,23,543.);
    place(Item::Maple,-2125.,-875.,24+Decor::kindStep,633.);
    place(Item::Fir,-3201.,720.,25,748.);
    place(Item::Fir,3649.+rearOffset(),-972.,28,900.);
    place(Item::Maple,2848.+rearOffset(),887.,29,672.);
    return true;
}
inline int Build::addItem(Item item)
{
    if(items>=(customEnvironment?capacity:buildPlanCapacity)) return -1;
    auto& d=decor[items++];
    d={item,{}};
    // The serial stays below the tree kind kept in the thousands.
    for(int k=0;k<items-1;++k) d.variant=std::max(d.variant,(decor[k].variant%Decor::kindStep+1)%Decor::kindStep);
    if(d.rooftop())
    {
        for(Face f:{Face::Roof,Face::Rear})
        {
            if(!has(f)) continue;
            const auto box=limits(f);
            for(double fraction:{.72,.38,.20,.89,.54,.11})
                for(double y:{.81,-.81,.5,-.5,0.,-.23,.23,.7,-.7})
                {
                    d.at={f,box.lo+(box.hi-box.lo)*fraction,y*box.side};
                    if(itemOK(items-1) && unitOK()) return items-1;
                }
        }
    }
    else
    {
        if(customEnvironment)
        {
            // Start a tree in front of the modules when there is a clear
            // patch of lawn. The normal editor still accepts any valid plot.
            if(item!=Item::House)
                for(double u:{-446.,-216.,-560.,76.})
                    for(double v:{0.,-356.,356.,-602.,602.})
                    {
                        d.at={Face::Ground,u,v};
                        if(itemOK(items-1)) return items-1;
                    }
            for(double u:{-2420.,-3375.,3050.,-350.,1770.,885.})
                for(double v:{0.,-1225.,1225.,-2600.,2600.,-1950.,1950.})
                {
                    d.at={Face::Ground,u,v};
                    // Spawn where the new house is easy to see. Once picked
                    // it can still be placed against or over another object.
                    bool hidden=false;
                    if(item==Item::House)
                        for(int k=0;k<items-1;++k)
                        {
                            const auto& o=decor[k];
                            if(!o.rooftop() && std::abs(o.at.u-u)<o.depth()+d.depth() &&
                               std::abs(o.at.v-v)<o.width()+d.width()) { hidden=true; break; }
                        }
                    if(hidden) continue;
                    if(itemOK(items-1)) return items-1;
                }
        }
        for(double y:{-1490.,1490.,0.,-860.,860.,-1850.,1850.})
            for(double x:{385.,-453.,1350.,-2530.,2240.,3150.,-3420.,1680.,-2950.,780.,45.})
            {
                d.at={Face::Ground,x,y};
                if(itemOK(items-1)) return items-1;
            }
    }
    --items;
    return -1;
}
inline void Build::removeItem(int i)
{
    if(i<0 || i>=items) return;
    for(int k=i+1;k<items;++k) decor[k-1]=decor[k];
    --items;
}
inline void Build::moveItem(int i,double du,double dv)
{
    if(i<0 || i>=items) return;
    auto& d=decor[i];
    const Bounds b=d.rooftop()?limits(d.at.face):customEnvironment && d.item==Item::House?
        Bounds{-neighbourRange,neighbourRange,neighbourRange}:Bounds{-3650.,3650.,2820.};
    d.at.u=std::clamp(d.at.u+du*std::cos(inclination(d.at.face)*rad),b.lo,b.hi);
    d.at.v=std::clamp(d.at.v+dv,-b.side,b.side);
}
inline bool Build::blocksWalk(double x,double y) const
{
    if(roof() && hitsRoofObject(x,y,15.,15.)) return true;
    const auto p=unitAnchor();
    if(p.face==Face::Facade)
        return (wall() || balcony()) && p.u-deck(x)<213. && std::abs(y-p.v)<64. && x>house().front-73.;
    if(p.face!=workFace() && !(wall() && p.face==Face::Ground)) return false;
    return std::abs(y-p.v)<65. && std::abs(x-p.u)<48.;
}
}
