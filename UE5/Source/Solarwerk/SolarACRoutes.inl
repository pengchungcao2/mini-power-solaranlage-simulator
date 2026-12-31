#pragma once

namespace solar
{
// Device-local origins mirror ACEquipmentLead and ACStorePort. The
// three orthogonal planner segments include height, even on a sloped roof.
inline V Build::acOrigin() const
{
    const double lift=hasACStore()?0.:packPitch(pack)*packs;
    switch(unit)
    {
        case 0: case 1: case 17: case 18: case 19: case bdm600x: case hms400: return unitAt(14.,16.,4.18);
        case 2: return unitAt(6.75,23.9,19.65+26.25*.692+lift);
        case 4: return unitAt(9.55,23.9,15.65+33.85*.847+lift);
        case 3: return unitAt(3.9,-19.55,19.65+17.31+4.25+lift);
        case 5: case 6: return unitAt(-2.83,26.91,(unit==5?15.65:5.15)+18.36+11.+lift);
        case 7: return unitAt(12.50,-8.52,9.65+40.70+lift);
        case 16: return unitAt(13.78,10.,8.+45.13+lift);
        case Sun500::id: case Sun500::pro: return unitAt(Sun500::gridX,Sun500::gridY,Sun500::base+Sun500::gridZ+lift);
        case Flow2400::id: return unitAt(Flow2400::gridX,Flow2400::gridY,Flow2400::base+Flow2400::gridZ+lift);
        default: return legacyACOrigin(); // Includes level MAX and fixed plant.
    }
}
inline V Build::acStoreOrigin() const
{
    switch(acStore)
    {
        case 0: return acAt(14.35+acrack::streamShift,10.1,acrack::top+45.1+packs*packPitch(5));
        case 1: return acAt(-4.9,-20.5,acrack::top+23.62+packs*packPitch(9));
        case 2: return acAt(7.18,-16.3,acrack::top+19.17+packs*packPitch(7));
        case 4: case 5:
        {
            const auto& model=labModels[labIndex(acStore==4?"sf3000mixacplus":"sf4000mixacplus")];
            const auto port=labGridPort(model);
            return acAt(port.x,.5*model.width,acrack::top+port.height);
        }
        case 6: case 7:
            return acAt(4.3,16.4,acrack::top+68.+streamPacksAt(acStore,packs,0)*packPitch(5));
        case solarbankMaxAC:
        {
            const auto socket=maxbank::ac(true,packs);
            return acAt(socket.x,socket.y,acrack::top+socket.z);
        }
        default: return {};
    }
}
inline aclead::Rule Build::acRule() const
{
    if(park() || paired()) return aclead::hardwired; // Fixed system or dock, not an individual Schuko.
    if(const auto* model=labModel();model && model->coupling!=2) return aclead::labRule(model->key);
    return aclead::unitRule(unit);
}
inline aclead::Result Build::acLead(Anchor point,bool owns15) const
{
    if(unit<0 || unit>=deviceCount) return {};
    return aclead::choose(acRule(),acDistance(point),owns15);
}
inline aclead::Result Build::acStoreLead(Anchor point,bool owns15) const
{
    if(!hasACStore()) return {};
    const auto d=acStoreOrigin()-homeOutlet(point);
    return aclead::choose(aclead::storeRule(acStore),std::abs(d.x)+std::abs(d.y)+std::abs(d.z),owns15);
}
inline bool Build::acLeadsFit(Anchor point) const
{
    return acLead(point).allowed() && (!hasACStore() || acStoreLead(point).allowed());
}

// Initial planning only. Never invoke from restore, drag, validation or
// payment. Keep the existing outlet whenever any nearby position works.
inline bool Build::seedACLead()
{
    const auto point=outletAnchor();
    // A warning-only route is editable, but has no priced cable for an
    // order. For an automatic free-play layout, try the supplied lead at
    // the same socket before leaving that warning to the player. Planning
    // a selected recommendation must reproduce the very same quote.
    const bool seekSupplied=compactRows && mount.face==Face::Auto && !hasACStore() && !park() &&
        acLead(point).state==aclead::State::Unavailable;
    if(!seekSupplied)
    {
        if(acLeadsFit(point)) return true;
        if(mount.face!=Face::Auto || point.face!=Face::Auto || hasACStore() || park()) return false;
    }
    Build candidate=*this;
    const auto wallPoint=homeOutlet(point);
    auto fits=[&](Face face,double u,double v,bool wallOutlet)
    {
        candidate.mount={face,u,v};
        Anchor socket=point;
        if(wallOutlet)
        {
            // Front wall of an actual room, 45 cm inside the outer shell.
            // The cabinet is outside. Do not invent a socket at the device.
            socket={outletFloor(),apartment::front,v};
            if(!design.wallOutlet(socket.u,socket.v) ||
               !design.outletOK(*this,socket.face,socket.u,socket.v)) return false;
        }
        if(seekSupplied && candidate.acLead(socket).state!=aclead::State::Supplied) return false;
        if(!candidate.acLeadsFit(socket) || !candidate.setOutlet(socket) ||
           !candidate.layoutOK()) return false;
        const double dc=candidate.wireLength();
        if(!std::isfinite(dc) || dc<=0.) return false;
        mount=candidate.mount;
        if(wallOutlet)
        {
            design.acFloor=socket.face;
            design.acX=socket.u;
            design.acY=socket.v;
        }
        return true;
    };
    // Place to the inside of the corner, without hiding the socket behind
    // the rack. Check windows, doors, roof obstructions, cables and panels.
    // At a fence the ground placement area ends before the house, and the
    // usable facade slots between the windows can be far from the corner.
    // Search them again with a real, legal front-wall socket as a last resort.
    for(bool wallOutlet:{false,true})
    {
    // A three-metre fence kit can miss the corner outlet even though
    // another legal wall position exists. Never move a chosen socket.
    if(wallOutlet && seekSupplied && (!fence() || !nep() || point.face!=Face::Auto)) break;
    if(fence() && nep() && seekSupplied)
    {
        // Try the closest clear wall strip first. Repeating plan() with
        // an already selected interior outlet must yield the same cost.
        for(int i=0;i<=120;++i)
        for(double sign:{1.,-1.})
        {
            const double v=wallPoint.y+sign*(5.*i);
            if(std::abs(v)>house().halfWidth-59.) continue;
            for(double z:{80.,50.,43.,120.,160.,190.})
                if(fits(Face::Facade,z,v,wallOutlet)) return true;
        }
    }
    for(double dv:{60.,70.,90.,120.,150.,200.,250.,287.,300.,360.})
    for(double sign:{1.,-1.})
    {
        const double v=wallPoint.y+dv*sign;
        for(double dz:{0.,-35.,35.,75.,120.,165.})
            if(fits(Face::Facade,wallPoint.z+dz,v,wallOutlet)) return true;
        const Face face=balcony()?Face::Terrace:Face::Ground;
        for(double dx:{55.,85.,120.})
            if(fits(face,house().front-dx,v,wallOutlet)) return true;
    }
    }
    return seekSupplied;
}
}
