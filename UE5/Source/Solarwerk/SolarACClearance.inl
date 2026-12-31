#pragma once

// Centimetres in the same frame as the original HMS, even on a pitched roof.
// These limits cover the AC appliances. Picking the offer must not move
// the quoted rack or cause the installed cable graph to be regenerated.
namespace solar::acrack
{
inline constexpr double halfDepth=21.,halfShelf=26.5,postY=34.7;
inline constexpr double halfWidth=postY+6.25,postTop=61.5,wallX=24.5;
inline constexpr double maxPostY=41.5,maxHalfWidth=maxPostY+6.25;
inline constexpr double legX=16.5,legY=16.;
inline constexpr double streamShift=-3.5;
inline constexpr int pitch=103,slots=4;

// Segment against a closed box. A manual bend can be clear at both ends yet
// put the middle of a long diagonal directly through a rack or its meter.
inline bool crosses(V p,V q,V lo,V hi)
{
    double first=0.,last=1.;
    auto clip=[&](double a,double b,double low,double high)
    {
        const double delta=b-a;
        if(std::abs(delta)<1.e-8) return a>=low && a<=high;
        const double t1=(low-a)/delta,t2=(high-a)/delta;
        first=std::max(first,std::min(t1,t2));
        last=std::min(last,std::max(t1,t2));
        return first<=last;
    };
    return clip(p.x,q.x,lo.x,hi.x) && clip(p.y,q.y,lo.y,hi.y) && clip(p.z,q.z,lo.z,hi.z);
}
}

// Only the archive reader may admit a rack placed under the R33 rules.
inline bool solar::Build::legacyACStorePositionOK() const
{
    if(!hasACStore()) return !acStoreOffset;
    if(streamACHeads(acStore)>1) return acStorePositionOK();
    if(acStoreOffset< -412 || acStoreOffset>412 || acStoreOffset%103 || !acStoreOffset) return false;
    if(dualHMS() && std::abs(acStoreOffset-stationOffset(1,true))<98.) return false;
    const auto at=acStoreAnchor();
    if(at.face==Face::Ground && hasPlanters())
        for(double row:planter::rows) if(planter::hits(at,row,33.,52.)) return false;
    return legacyStationFits(acStoreOffset);
}

inline bool solar::Build::acStorePositionOK() const
{
    using namespace acrack;
    if(!hasACStore()) return !acStoreOffset;
    if((sharedStore!=acStore && !acceptsACStore(unit,acStore)) || count<1 || count>energy::maxPanels || items<0 || items>capacity ||
       acStoreOffset< -slots*acrack::pitch || acStoreOffset>slots*acrack::pitch || acStoreOffset%acrack::pitch || !acStoreOffset) return false;
    const int heads=std::max(1,streamACHeads(acStore));
    const auto at=acStoreAnchor();
    // A Gateway uses separate level towers, never an inclined stack.
    if(heads>1 && std::abs(inclination(at.face))>1.e-6) return false;
    for(int i=0;i<heads;++i)
    {
        const double offset=(i-.5*(heads-1))*55.;
        if(heads>1 && std::abs(acStoreOffset+offset)<98.) return false;
        if(dualHMS() && std::abs(acStoreOffset+offset-stationOffset(1))<98.) return false;
        auto slot=at;
        slot.v+=offset;
        if(slot.face==Face::Ground && hasPlanters())
            for(double row:planter::rows) if(planter::hits(slot,row,33.,52.)) return false;
        if(!equipmentFits(slot,acTower)) return false;
    }
    const double side=heads>1?31.+27.5*(heads-1):solarbankMaxACStore()?maxHalfWidth:halfWidth;
    const double height=solarbankMaxACStore()?std::max(postTop,top+maxbank::height(true,packs)):
        packs || acStore>=4?equipmentHeight(acTower):postTop;

    const auto origin=acAt(0.,0.,0.);
    const auto forward=acAt(1.,0.,0.)-origin;
    const auto up=acAt(0.,0.,1.)-origin;
    auto localPoint=[&](V world)
    {
        const auto relative=world-origin;
        return V{relative.dot(forward),relative.y,relative.dot(up)};
    };
    // Socket dimensions include the seated plug, hinge and visible cable
    // loop. Floor boxes on a different storey do not reserve this floor.
    if(design.acFloor==Face::Auto && !dualHMS())
    {
        const auto socket=localPoint(exteriorSocket());
        // Keep service access above the low MAX AC meter when its rack
        // sits directly below a facade-mounted socket.
        const double serviceTop=solarbankMaxACStore()?equipmentHeight(acTower):height;
        if(at.face!=Face::Roof && at.face!=Face::Rear &&
           socket.x>=-halfDepth-9. && socket.x<=wallX+20. &&
           std::abs(socket.y)<=side+8. && socket.z>=-15. && socket.z<=serviceTop+17.) return false;
    }
    else if(indoor(at.face) && at.face==design.acFloor)
    {
        const auto socket=localPoint(homeOutlet());
        if(std::abs(socket.x)<halfDepth+14. && std::abs(socket.y)<side+14.) return false;
    }

    // Treat the rack as a fixed obstacle for the existing wires, not the
    // other way round. Include the branch trunk, ferrules and rounded bends.
    const bool wallRack=at.face==Face::Facade;
    const bool tied=solarbankMaxACStore() && unitAnchor().face==Face::Facade;
    // Include the downhill legs below the level MAX AC plinth.
    const double slope=inclination(at.face);
    const double drop=solarbankMaxACStore() && slope!=0.?
        maxbank::clearance(slope,slope>0.?-halfDepth:halfDepth):0.;
    const V lo{-halfDepth-3.,-side-3.,-drop-3.};
    const V hi{(tied?floorX:wallRack?wallX:halfDepth)+3.,side+3.,height+3.};
    auto clear=[&](const Wire& wire)
    {
        if(!wire.valid || wire.size<2) return false;
        auto previous=localPoint(wire.points[0]);
        for(int p=1;p<wire.size;++p)
        {
            const auto next=localPoint(wire.points[p]);
            if(acrack::crosses(previous,next,lo,hi)) return false;
            previous=next;
        }
        return true;
    };
    for(int i=0;i<count;++i)
    {
        if(!clear(route(i))) return false;
        if(groupedPV() && lines[i].port<4 && branchCount(lines[i].port)>1 &&
           !clear(trunk(lines[i].port))) return false;
    }
    return true;
}
