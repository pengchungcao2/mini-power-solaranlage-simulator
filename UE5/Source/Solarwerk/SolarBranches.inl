// Compact the balanced groups while keeping all previously installed
// ports fixed. This also handles a short last row or a second surface.
inline void pairNewSlots(Build& b,int first)
{
    if(!b.groupedPV() || first+1>=b.count) return;
    double cost[12][12]{};
    for(int i=0;i<b.count;++i)
        for(int j=0;j<i;++j)
        {
            const auto v=b.wireStart(i)-b.wireStart(j);
            cost[i][j]=cost[j][i]=v.dot(v)+(b.panelFace(i)!=b.panelFace(j)?1.e9:0.);
        }
    // At most eight additions, twelve panels in all. Never reorder the
    // modules themselves or the saved panel indices in the order.
    for(int pass=0;pass<b.count;++pass)
    {
        double best=.001;
        int a=-1,z=-1;
        for(int i=first;i<b.count;++i) for(int j=i+1;j<b.count;++j)
        {
            const int c=b.lines[i].port%4,d=b.lines[j].port%4;
            if(c==d) continue;
            double saving=0.;
            for(int k=0;k<b.count;++k) if(k!=i && k!=j)
            {
                const int port=b.lines[k].port%4;
                if(port==c) saving+=cost[k][i]-cost[k][j];
                if(port==d) saving+=cost[k][j]-cost[k][i];
            }
            if(saving>best) { best=saving; a=i; z=j; }
        }
        if(a<0) break;
        std::swap(b.lines[a].port,b.lines[z].port);
    }
}

// The junction sits on the same supported cable plane as the trunk.
// A mixed-surface order stays on the channel owner's surface. Never
// average 3D points in mid-air or put the junction inside a chimney.
inline Pin branchSource(const Build& b,const Strip& sheet,int i)
{
    return sheet.pin(panelEntry(b,i,b.wireStart(i)));
}
inline Pin junction(const Build& b,const Strip& sheet,int c)
{
    if(c<0 || c>=4 || b.branchLead(c)<0) return {};
    Pin placed[4]{};
    bool occupied[4]{};
    // Resolve in stable channel order. A reassignment can put two
    // midpoints in exactly the same place, even on a single row.
    for(int id=0;id<=c;++id)
    {
        const int first=b.branchLead(id);
        if(first<0 || b.branchCount(id)<2) continue;
        const auto origin=branchSource(b,sheet,first);
        const auto face=b.panelFace(first);
        Pin mid{};
        int n=0;
        for(int i=0;i<b.count;++i)
        {
            if(b.lines[i].port%4!=id || b.panelFace(i)!=face) continue;
            const auto p=branchSource(b,sheet,i);
            mid.s+=p.s;
            mid.y+=p.y;
            ++n;
        }
        const auto surface=panelEntry(b,first,b.wireStart(first)).face;
        const int k=sheet.first[int(surface)];
        // The soft Y can face either way. Reserve its body on both
        // sides, including the approach of the plug being inserted.
        constexpr double reach=20.,halfWidth=11.,pitch=38.;
        const double lo=sheet.knots[k].s+reach;
        const double hi=std::max(lo,sheet.knots[sheet.endOf(surface)].s-reach);
        mid.s=std::clamp(mid.s/n-12.,lo,hi);
        mid.y/=n;
        auto fit=[&](Pin p)
        {
            if(p.s<lo || p.s>hi) return false;
            for(int j=0;j<id;++j)
                if(occupied[j] && std::abs(p.s-placed[j].s)<pitch && std::abs(p.y-placed[j].y)<2.*halfWidth) return false;
            // Keep the full twin fitting clear of roof objects and edges,
            // including the downhill tips and the plug's approach.
            for(int j=0;j<sheet.count;++j)
            {
                const auto& r=sheet.blocks[j];
                if(p.s+reach>r.lo && p.s-reach<r.hi && p.y+halfWidth>r.left && p.y-halfWidth<r.right) return false;
            }
            placed[id]=p;
            occupied[id]=true;
            return true;
        };
        auto nearby=[&](Pin p)
        {
            return fit(p) || fit({p.s+pitch+1.,p.y}) || fit({p.s-pitch-1.,p.y}) ||
                   fit({p.s,p.y-23.}) || fit({p.s,p.y+23.});
        };
        if(nearby(mid)) continue;
        for(double f:{.75,.5,.25,0.})
            if(nearby({origin.s+(mid.s-origin.s)*f,origin.y+(mid.y-origin.y)*f})) break;
        // Tight custom crossings may use all four central candidates.
        // Use the nearest free lane before falling back to the original
        // module clip on a legacy surface with no available footprint.
        for(int lane=2;lane<=4 && !occupied[id];++lane)
            for(double sign:{-1.,1.})
                if(nearby({mid.s,mid.y+sign*lane*23.})) break;
        if(!occupied[id]) { placed[id]=origin; occupied[id]=true; }
    }
    return placed[c];
}

inline Wire shortBranch(const Build& b,const Strip& sheet,int i,const Circuit& lead,
                        Strip::Search* search,Strip::Visibility* visibility)
{
    Wire w;
    w.add(b.wireStart(i));
    deckBend(b,w,i,b.wireStart(i).y);
    Pin a=branchSource(b,sheet,i);
    w.add(sheet.point(a));
    const auto c=channel(b,lead.port);
    // The primary circuit edits the trunk. Older plans can have interior
    // waypoints on a secondary lead; they no longer require a second drop.
    if(!tail(b,lead.port)) for(int k=0;k<lead.bends;++k)
    {
        const auto to=lead.via[k];
        if(Build::indoor(to.face)) continue;
        if(!b.has(to.face) || !b.limits(to.face).inside(to)) { w.valid=false; return w; }
        const Pin next=sheet.waypoint(to);
        if(!sheet.connect(w,a,next,search,visibility)) { w.valid=false; return w; }
        a=next;
    }
    if(!sheet.connect(w,a,junction(b,sheet,c),search,visibility)) w.valid=false;
    return w;
}

// Choose the shortest complete drop, including the floor section, not
// merely the nearest point to the inverter on the front elevation.
inline bool enterHouse(const Build& b,const Strip& sheet,Wire& wire,Pin start,Anchor unit,Anchor to,
                       Strip::Search* search,Strip::Visibility* visibility)
{
    const auto h=b.house();
    const double z=b.surface(unit).z+3.;
    const V target{to.u,to.v,z};
    double best=1.e30;
    Wire winner;
    auto accept=[&](Wire& path)
    {
        const auto last=path.points[path.size-1];
        const double total=path.cm+(target-last).size();
        if(path.valid && total<best-.001) { best=total; winner=path; }
    };
    const double insideX=std::min(b.limits(unit.face).lo+15.,unit.u-28.);
    auto considerFront=[&](Anchor gate)
    {
        if(gate.face==Face::Auto) return;
        const auto pin=sheet.pin(gate);
        const double lower=wire.cm+start.distance(pin)+insideX-h.front+3.+std::hypot(target.x-insideX,target.y-gate.v);
        if(lower>=best) return;
        Wire front=wire;
        if(sheet.connect(front,start,pin,search,visibility))
        {
            front.add({h.front-3.,gate.v,z});
            front.add({h.front+3.,gate.v,z});
            front.indoorFrom=front.size-1;
            front.add({insideX,gate.v,z});
            accept(front);
        }
    };
    const auto gate=inlet(b,unit);
    considerFront(gate);
    if(gate.face!=Face::Auto && start.s>sheet.pin(gate).s)
    {
        // A plumb drop can enter directly below the eave and run across
        // the floor indoors. A weighted diagonal no longer minimises the
        // sum of an orthogonal facade run and a straight floor section.
        auto below=unit;
        below.v=start.y;
        const auto drop=inlet(b,below);
        if(drop.v!=gate.v) considerFront(drop);
        for(int i=sheet.firstOpening;i<sheet.afterOpenings;++i)
        {
            const auto& r=sheet.blocks[i];
            if(start.y<=r.left || start.y>=r.right || r.hi<=sheet.pin(gate).s || r.lo>=start.s) continue;
            for(double y:{r.left,r.right})
            {
                below.v=y;
                const auto edge=inlet(b,below);
                if(edge.v!=gate.v && edge.v!=drop.v) considerFront(edge);
            }
        }
    }
    // A roof may also drop over its verge or rear eave. Fold tight to
    // the fascia, then follow the outside wall until the floor penetration.
    if(b.has(Face::Roof) && start.s>=sheet.knots[sheet.first[int(Face::Roof)]].s)
    {
        const auto from=sheet.point(start);
        const double lo=h.front+25.,hi=h.back-25.;
        const double bay=(h.back-h.front)*.231;
        // Same framed widths as the side and rear windows in the scene.
        constexpr auto gap=[](double width){ return width*.5+6.+openingGap; };
        for(int sign:{-1,1})
        {
            if(b.homeStyle==2 && sign>0) continue; // party wall
            const double wall=sign*h.halfWidth;
            // Underestimate this drop before paying for roof visibility.
            if(wire.cm+std::abs(from.y-wall)+std::abs(wall-target.y)+h.edgeZ-z>=best) continue;
            const auto consider=[&](double x)
            {
                if(x<lo || x>hi || std::abs(x-h.ridge()+bay)<gap(121.)) return;
                if((sign>0 || b.upperFloor()) && std::abs(x-h.ridge()-bay)<gap(96.)) return;
                if(h.slope>0. && std::abs(x-h.ridge())<68.) return;
                const auto f=h.slope>0. && x>h.ridge()?Face::Rear:Face::Roof;
                const Pin pin=sheet.pin({f,x,wall-sign*8.});
                if(wire.cm+start.distance(pin)+h.roofZ(x)-z+std::hypot(target.x-x,target.y-wall)>=best) return;
                Wire path=wire;
                if(!sheet.connect(path,start,pin,search,visibility)) return;
                const double lip=wall+sign*24.;
                const double upper=sheet.point(pin).z;
                if(h.slope<=0.)
                {
                    path.add({x,wall+sign*2.,upper});
                    path.add({x,wall+sign*2.,upper+24.});
                    path.add({x,lip,upper+24.});
                }
                else path.add({x,lip,upper});
                path.add({x,lip,upper-32.});
                path.add({x,wall+sign*3.,upper-32.});
                path.add({x,wall+sign*3.,z});
                path.add({x,wall-sign*3.,z});
                path.indoorFrom=path.size-1;
                accept(path);
            };
            consider(std::clamp(from.x,lo,hi));
            consider(std::clamp(target.x,lo,hi));
            consider(std::clamp((target.x+from.x)*.5,lo,hi));
            for(double x:{lo,hi,h.ridge()-bay-gap(121.)-1.,h.ridge()-bay+gap(121.)+1.,
                          h.ridge()+bay-gap(96.)-1.,h.ridge()+bay+gap(96.)+1.,h.ridge()-69.,h.ridge()+69.})
                consider(x);
        }
        if(wire.cm+std::abs(from.x-h.back)+std::abs(h.back-target.x)+h.edgeZ-z<best)
        {
            const auto consider=[&](double y)
            {
                if(std::abs(y)>h.halfWidth-12. || std::abs(y-h.rearBay())<gap(147.) ||
                   std::abs(y+77.)<gap(147.) || std::abs(y-246.)<gap(188.)) return;
                const auto f=h.slope>0.?Face::Rear:Face::Roof;
                const auto edge=sheet.pin({f,h.right,y});
                if(wire.cm+start.distance(edge)+h.edgeZ-z+std::hypot(target.x-h.back,target.y-y)>=best) return;
                Wire path=wire;
                if(!sheet.connect(path,start,edge,search,visibility)) return;
                path.add({h.right+16.,y,sheet.point(edge).z});
                path.add({h.right+16.,y,h.edgeZ-29.});
                path.add({h.back+3.,y,h.edgeZ-29.});
                path.add({h.back+3.,y,z});
                path.add({h.back-3.,y,z});
                path.indoorFrom=path.size-1;
                accept(path);
            };
            for(double y:{from.y,target.y,(from.y+target.y)*.5,
                          h.rearBay()-gap(147.),h.rearBay()+gap(147.),-77.-gap(147.),-77.+gap(147.),
                          246.-gap(188.),246.+gap(188.)})
                consider(y);
        }
    }
    if(best>=1.e30) return false;
    wire=winner;
    return true;
}
