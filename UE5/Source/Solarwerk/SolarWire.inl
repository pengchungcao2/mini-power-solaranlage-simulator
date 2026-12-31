#pragma once

namespace solar
{
// Unfold the continuous exterior of the house to (s, y). The folds include
// the balcony edge, fascia, soffit and ridge. Straight lines in this plane
// become polylines lying on the actual 3D surfaces when folded back.
namespace routing
{
// Measured from the outside of the frame, including the lintel and sill.
constexpr double openingGap=12.;
constexpr double sideLane=32.;
// The MAX shares the household's AC dock only. The original 4 Pro
// retains its DC inlets, facade clips and surveyed cable lengths.
inline bool pairedPV(const Build& b) { return b.paired() && !b.maxDocked(); }
// A trial AC tower can have expansion packs without carrying a purchased
// acStore ID. Neither its weight nor its lift belongs to the PV rack.
inline double pvStackRise(const Build& b,int station)
{
    const auto* trial=b.labModel();
    if(b.hasACStore() || (trial && trial->coupling==1))return 0.;
    return packPitch(b.stationPack(station))*b.stationPacks(station);
}
inline bool sideEntry(const Build& b)
{
    return b.microPV() || b.solarbankMax() || b.sunEnergyXT() || b.unit==Flow2400::id ||
           (!pairedPV(b) && (b.unit==2 || b.unit==4));
}
struct Pin
{
    double s=0., y=0.;
    double distance(Pin b) const { return std::hypot(s-b.s,y-b.y); }
};
struct Rect
{
    double lo, hi, left, right;
    bool cuts(Pin a,Pin b) const
    {
        constexpr double margin=1.e-5;
        double entry=0.,exit=1.;
        auto clip=[&](double p,double d,double first,double last)
        {
            if(std::abs(d)<1.e-8) return p>first+margin && p<last-margin;
            double nearT=(first+margin-p)/d, farT=(last-margin-p)/d;
            if(nearT>farT) std::swap(nearT,farT);
            entry=std::max(entry,nearT);
            exit=std::min(exit,farT);
            return entry<exit;
        };
        return clip(a.s,b.s-a.s,lo,hi) && clip(a.y,b.y-a.y,left,right);
    }
};
struct Strip
{
    static constexpr int maxRects=capacity+19; // including the outlet and MAX anti-tip rails
    static constexpr int maxPins=4*maxRects+2+2*8; // two eave exits per opening
    struct Fold { V p{}; double s=0.; };
    Fold knots[16]{};
    int edges=0,wallEnd=0;
    bool wallBracket=false,wallMount=false;
    int first[int(Face::Auto)]{};
    int endOf(Face f) const { return f==Face::Facade?wallEnd:first[int(f)]+1; }
    double span=700.;
    Rect blocks[maxRects]{};
    int count=0;
    int firstOpening=0,afterOpenings=0;
    Rect previousOpenings[8]{};
    double inletFloor=-1.e9,inletCeiling=1.e9;

    void extend(Face face,double x,double z)
    {
        if(face!=Face::Auto) first[int(face)]=edges;
        const V p{x,0.,z};
        const auto start=knots[edges];
        knots[++edges]={p,start.s+(p-start.p).size()};
    }
    Pin pin(Anchor a) const
    {
        int i=first[int(a.face)];
        if(a.face==Face::Facade)
            while(i+1<wallEnd && a.u>knots[i+1].p.z) ++i;
        const auto& start=knots[i];
        const auto& end=knots[i+1];
        const auto diff=end.p-start.p;
        const bool vertical=a.face==Face::Facade;
        const double t=vertical?(a.u-start.p.z)/diff.z:(a.u-start.p.x)/diff.x;
        return {start.s+t*(end.s-start.s),a.v};
    }
    V point(Pin p) const
    {
        int i=0;
        while(i+1<edges && p.s>knots[i+1].s) ++i;
        const auto& a=knots[i];
        const auto& b=knots[i+1];
        return a.p+(b.p-a.p)*((p.s-a.s)/(b.s-a.s))+V{0.,p.y,0.};
    }
    void block(Anchor p,double depth,double width)
    {
        const double a=pin({p.face,p.u-depth,p.v}).s;
        const double b=pin({p.face,p.u+depth,p.v}).s;
        const int i=first[int(p.face)];
        blocks[count++]={std::max(a,knots[i].s),std::min(b,knots[endOf(p.face)].s),p.v-width,p.v+width};
    }
    // One unfolded plane for a short visible run in equipment-local cm.
    // The full house graph below remains the basis for measuring cables.
    Strip()
    {
        extend(Face::Auto,1.,0.);
    }
    explicit Strip(const Build& b)
    {
        const auto h=b.house();
        const auto yard=b.limits(Face::Ground);
        span=std::max({span,yard.side,h.halfWidth});
        knots[0]={{std::min(-760.,yard.lo-20.),0.,3.},0.};
        const auto mount=b.unitAnchor();
        wallMount=mount.face==Face::Facade;
        if(b.park())
        {
            extend(Face::Ground,std::max(746.,yard.hi+44.),3.);
            if(mount.face==Face::Ground) block(mount,25.,45.);
            return;
        }
        // A separate balcony inverter and both of its leads live on the
        // deck alone. Leave the primary roof's facade graph intact.
        if(b.retroBalcony() && mount.face==Face::Terrace && b.panelCountOn(Site::Balcony)==b.count)
        {
            knots[0]={{b.balconyFront()-4.,0.,b.balconyDeck()+3.},0.};
            extend(Face::Terrace,h.front-3.,b.balconyDeck()+3.);
            block(mount,25.,45.);
            return;
        }
        extend(Face::Ground,b.balcony()?-4.:h.front-3.,3.);
        if(b.balcony())
        {
            extend(Face::Auto,-4.,b.platform()+3.);
            extend(Face::Terrace,h.front-3.,b.platform()+3.);
        }
        // The metal belt between floors projects up to 8 cm. Survey the
        // same short depth changes as the existing trim guard, so neither
        // a straight installed drop nor its price cuts through the belt.
        if(b.upperFloor())
        {
            extend(Face::Facade,h.front-3.,269.);
            extend(Face::Auto,h.front-11.,279.);
            extend(Face::Auto,h.front-11.,298.);
            extend(Face::Auto,h.front-3.,308.);
        }
        extend(b.upperFloor()?Face::Auto:Face::Facade,h.front-3.,h.edgeZ-29.);
        wallEnd=edges;
        extend(Face::Auto,h.left-16.,h.edgeZ-29.);
        const double gap=3./std::cos(h.slope*rad);
        extend(Face::Auto,h.left-16.,h.edgeZ+gap);
        extend(Face::Auto,h.left,h.edgeZ+gap);
        if(h.slope>0.)
        {
            // A raised ridge cap is wider than the mathematical peak.
            extend(Face::Roof,h.ridge()-12.,h.roofZ(h.ridge()-12.)+gap);
            extend(Face::Auto,h.ridge()-6.,h.roofZ(h.ridge())+9.);
            extend(Face::Auto,h.ridge()+6.,h.roofZ(h.ridge())+9.);
            extend(Face::Auto,h.ridge()+12.,h.roofZ(h.ridge()+12.)+gap);
            extend(Face::Rear,h.right,h.edgeZ+gap);
        }
        else extend(Face::Roof,h.right,h.edgeZ+gap);

        // A wide lawn may meet a narrower building or balcony.
        auto restrictWidth=[&](int from,int to,double y)
        {
            blocks[count++]={knots[from].s,knots[to].s,-span-500.,-y};
            blocks[count++]={knots[from].s,knots[to].s,y,span+500.};
        };
        if(b.balcony()) restrictWidth(1,first[int(Face::Facade)],b.limits(Face::Terrace).side);
        restrictWidth(first[int(Face::Facade)],edges,h.halfWidth-8.);
        Opening panes[8];
        const int windows=b.openings(panes);
        firstOpening=count;
        for(int i=0;i<windows;++i)
        {
            const auto o=panes[i];
            previousOpenings[i]={pin({Face::Facade,o.base()-2.,o.y}).s,pin({Face::Facade,o.top()+2.,o.y}).s,
                                 o.y-o.halfWidth()-2.,o.y+o.halfWidth()+2.};
            // The two upper window boxes have supporting arms at 328.5 cm.
            const bool trough=b.upperFloor() && o.z==438. && (o.y==h.leftBay() || o.y==h.rightBay());
            const double bottom=trough?324.:o.base()-openingGap,top=o.top()+openingGap;
            // A previously paid bracket can be immediately below the sill.
            // Carry the short final rise on the bracket, not on the plaster
            // inside the reserved band or through the flower-box arms.
            if(mount.face==Face::Facade && std::abs(mount.v-o.y)<o.halfWidth()+openingGap+sideLane)
            {
                if(mount.u<o.base()) inletCeiling=std::min(inletCeiling,bottom);
                if(mount.u>o.top()) inletFloor=std::max(inletFloor,top);
            }
            block({Face::Facade,(top+bottom)*.5,o.y},(top-bottom)*.5,o.halfWidth()+openingGap);
            // A door runs right down to the ground. Its clipped lower edge
            // must not become a free horizontal route across the threshold.
            if(o.door()) blocks[count-1].lo-=openingGap;
            if(o.top()+openingGap>h.edgeZ-29.) blocks[count-1].hi+=openingGap;
        }
        afterOpenings=count;
        // The surface-mounted socket and its strain relief occupy the
        // same wall plane as the DC drop. An indoor outlet has no box here.
        if(b.outletAnchor().face==Face::Auto)
        {
            const auto outlet=b.exteriorSocket();
            if(mount.face!=Face::Facade || std::abs(mount.v-outlet.y)>56. ||
               std::abs(mount.u-outlet.z)>80.+pvStackRise(b,0))
                block({Face::Facade,outlet.z-2.,outlet.y},21.,10.);
        }
        if(mount.face==Face::Facade)
        {
            // Side sockets have a clear lane outside the bracket. A top
            // socket is 68 cm above the foot (33 above the mount centre).
            if(sideEntry(b))
            {
                // An expanded rack's back posts can stand above the PV
                // plugs. Reserve their full height in the surveyed graph.
                // Otherwise the renderer alone goes diagonally over them.
                double height=70.5;
                if(!b.solarbankMax() && pvStackRise(b,0)>0.)
                {
                    const double post=b.unit==6?54.:b.unit==2?19.65+26.25-6.:
                        b.unit==4?15.65+33.85-6.:b.sunEnergyXT()?Sun500::base+Sun500::height-6.:
                        b.unit==Flow2400::id?Flow2400::base+Flow2400::height-6.:46.;
                    height=std::max(height,post+pvStackRise(b,0)+3.6);
                }
                const double bottom=mount.u-35.5,top=mount.u-35.+height;
                block({mount.face,(bottom+top)*.5,mount.v},(top-bottom)*.5,sideLane);
            }
            else
            {
                // Top-entry cabinets rise with the installed packs too.
                // The rail is an obstacle for the entire riser, including
                // where a two-storey facade steps out over the trim.
                const double lift=(!b.hasACStore() && (b.unit==3 || b.unit==5 || b.unit==16))?
                    packPitch(b.pack)*b.packs:0.;
                const double bottom=mount.u-35.5,top=std::min(mount.u+33.+lift,inletCeiling);
                block({mount.face,(bottom+top)*.5,mount.v},(top-bottom)*.5,42.);
            }
            if(b.solarbankMax() && !b.legacyEquipment)
            {
                // Reserve the two upper tie lanes up front. A later third
                // pack must not put its backing plates through a paid lead.
                constexpr double lo=35.5,hi=maxbank::base+maxbank::postHeight(maxbank::wallPacks)+3.-35.;
                for(double y:{-maxbank::postY,maxbank::postY})
                    block({mount.face,mount.u+(lo+hi)*.5,mount.v+y},(hi-lo)*.5,5.);
            }
        }
        else if(!Build::indoor(mount.face) && b.has(mount.face))
            block(mount,25.*std::cos((b.legacyEquipment?b.inclination(mount.face):b.unitInclination())*rad),45.);
        // A ground lead runs 3 cm above the lawn. The 48 cm walls are
        // solid even when a straight line would pass between the plants.
        if(b.hasPlanters())
            for(double y:planter::rows) if(b.showPlanter(y))
                block({Face::Ground,planter::x,y},planter::halfX+3.,planter::halfY+3.);
        for(int k=0;k<b.items;++k)
        {
            const auto& d=b.decor[k];
            if(d.rooftop()) block(d.at,b.depthOf(d)+3.,d.width()+3.);
        }
        if(!b.emptyLot && !b.large())
        {
            if(b.tile()) block({Face::Roof,494.,524.},54.,55.);
            if(b.site==Site::Flat)
            {
                block({Face::Roof,926.,237.},50.,56.);
                block({Face::Roof,860.,-284.},111.,82.);
            }
        }
    }

    bool visible(Pin a,Pin b) const
    {
        for(int i=0;i<count;++i) if(blocks[i].cuts(a,b)) return false;
        return true;
    }
    // Saved 1.008 handles could sit 2–12 cm from a frame. Keep the saved
    // coordinate, but snap its effective handle and the measured line to
    // the same nearest clear edge. A point in the opening is still invalid.
    Pin waypoint(Anchor handle) const
    {
        const auto p=pin(handle);
        if(handle.face!=Face::Facade) return p;
        const int wall=first[int(Face::Facade)];
        for(int i=firstOpening;i<afterOpenings;++i)
        {
            const auto& r=blocks[i];
            if(!r.cuts(p,p)) continue;
            if(previousOpenings[i-firstOpening].cuts(p,p)) return p;
            Pin best=p;
            double distance=1.e9;
            for(Pin q:{Pin{r.lo,p.y},Pin{r.hi,p.y},Pin{p.s,r.left},Pin{p.s,r.right}})
                if(q.s>=knots[wall].s && q.s<=knots[wallEnd].s && p.distance(q)<distance && visible(q,q))
                {
                    best=q;
                    distance=p.distance(q);
                }
            return best;
        }
        return p;
    }
    // On the wall, drop straight from the eave and turn at the lower
    // fitting's height. For an outdoor stand the turn is at ground level.
    // Use the same elbow in both directions so the shared edge cache, the
    // channel optimiser and the drawn, measured polyline all agree.
    Pin elbow(Pin a,Pin b) const
    {
        const int wall=first[int(Face::Facade)];
        if(a.y==b.y || a.s==b.s) return a;
        const Pin high=a.s>b.s?a:b,low=a.s>b.s?b:a;
        if(wallBracket) return {low.s,high.y};
        if(!wall) return a; // field or equipment-local strip
        // When an opening moves the exit sideways, collect the leads
        // across the roof first. Turn into the fall line before the lip
        // instead of drawing a fan of diagonals into a single eave clip.
        const double lip=knots[first[int(Face::Roof)]].s;
        if(wallMount && low.s>=knots[wallEnd].s && low.s<=lip && high.s>lip)
            return {high.s,low.y};
        if(low.s>=knots[wallEnd].s || high.s<=knots[wall].s) return a;
        return {std::max(low.s,knots[wall].s),high.y};
    }
    double run(Pin a,Pin b) const
    {
        const auto turn=elbow(a,b);
        if(turn.s==a.s && turn.y==a.y) return a.distance(b);
        return a.distance(turn)+turn.distance(b);
    }
    bool clearRun(Pin a,Pin b) const
    {
        const auto turn=elbow(a,b);
        return (turn.y==a.y && turn.s==a.s) ? visible(a,b) : visible(a,turn) && visible(turn,b);
    }
    void segment(Wire& w,Pin a,Pin b) const
    {
        const int step=b.s>=a.s?1:-1;
        for(int i=step>0?1:edges-1;i>0 && i<edges;i+=step)
        {
            const auto s=knots[i].s;
            if(s<=std::min(a.s,b.s) || s>=std::max(a.s,b.s)) continue;
            w.add(point({s,a.y+(b.y-a.y)*(s-a.s)/(b.s-a.s)}));
        }
        w.add(point(b));
    }
    void trace(Wire& w,Pin a,Pin b) const
    {
        const auto turn=elbow(a,b);
        if(turn.s!=a.s || turn.y!=a.y) segment(w,a,turn);
        segment(w,turn,b);
    }
    // One mount trial considers the same obstacle corners for every port.
    // Reuse visibility between corners and the settled search from each
    // cable clip. All caches are local to the trial and die when it moves.
    struct Visibility
    {
        unsigned char edges[maxPins][maxPins]{};
    };
    struct Search
    {
        Pin nodes[maxPins]{};
        int parent[maxPins]{};
        bool settled[maxPins]{};
        double dist[maxPins]{};
        int n=0;
    };
    bool connect(Wire& w,Pin a,Pin b,Search* reuse=nullptr,Visibility* visibility=nullptr) const
    {
        if(clearRun(a,b)) { trace(w,a,b); return true; }
        constexpr double inf=1.e9;
        Search local;
        auto& search=reuse?*reuse:local;
        auto& nodes=search.nodes;
        auto& dist=search.dist;
        auto& settled=search.settled;
        auto& parent=search.parent;
        int& n=search.n;
        if(!n || nodes[0].distance(a)>.00001)
        {
            n=1;
            nodes[0]=a;
            for(int i=0;i<count;++i)
            {
                const auto r=blocks[i];
                for(double s:{r.lo,r.hi})
                    for(double y:{r.left,r.right})
                        if(std::abs(y)<=span) nodes[n++]={s,y};
                // A window under a module need not force a zigzag across
                // the plaster. Allow the lead to reach either clear edge
                // while still on the roof, then turn down over the lip.
                if(i>=firstOpening && i<afterOpenings)
                    for(double y:{r.left,r.right})
                        if(std::abs(y)<=span) nodes[n++]={knots[first[int(Face::Roof)]].s,y};
            }
            for(int k=0;k<n;++k) { dist[k]=k?inf:0.; settled[k]=false; }
        }
        auto edge=[&](int i,int j)
        {
            if(!visibility || !i || !j) return clearRun(nodes[i],nodes[j]);
            auto& flag=visibility->edges[std::min(i,j)][std::max(i,j)];
            if(!flag) flag=clearRun(nodes[i],nodes[j])?2:1;
            return flag==2;
        };
        double best=inf;
        int last=-1;
        auto finish=[&](int k)
        {
            const double trial=dist[k]+run(nodes[k],b);
            if(trial+1.e-7<best && clearRun(nodes[k],b)) { best=trial; last=k; }
        };
        for(int k=0;k<n;++k) if(settled[k]) finish(k);
        for(;;)
        {
            int k=-1;
            for(int j=0;j<n;++j) if(!settled[j] && (k<0 || dist[j]<dist[k])) k=j;
            if(k<0 || dist[k]>=best) break;
            settled[k]=true;
            finish(k);
            for(int j=1;j<n;++j)
            {
                if(settled[j]) continue;
                const double trial=dist[k]+run(nodes[k],nodes[j]);
                if(trial+1.e-7>=dist[j] || !edge(k,j)) continue;
                dist[j]=trial;
                parent[j]=k;
            }
        }
        if(last<0) return false;
        int order[maxPins]{},len=0;
        for(int j=last;j!=0;j=parent[j]) order[len++]=j;
        for(int i=len-1;i>=0;--i)
        {
            const int j=order[i];
            trace(w,nodes[parent[j]],nodes[j]);
        }
        trace(w,nodes[last],b);
        return true;
    }
};

// Game abstraction: a slot is a position in a balanced string, not an
// additional physical inverter input or a real-world electrical design.
inline int channel(const Build& b,int slot)
{
    return b.groupedPV()?slot%4:b.stringInverter()?slot*b.strings()/b.count:slot;
}
inline int downlead(const Build& b,int panel)
{
    if(panel<0 || panel>=b.count || !b.groupedPV())return panel;
    const int first=b.branchLead(channel(b,b.lines[panel].port));
    return first>=0?first:panel;
}
inline bool tail(const Build& b,int slot)
{
    if(b.groupedPV()) return slot<4;
    return !b.stringInverter() || channel(b,slot)!=channel(b,slot+1);
}
inline int successor(const Build& b,int slot)
{
    // Parallel collection never passes a lead to another module.
    if(b.groupedPV() || tail(b,slot)) return -1;
    for(int k=0;k<b.count;++k) if(b.lines[k].port==slot+1) return k;
    return -2;
}
// HMS-400-1T, EU datasheet V202402. The mounting tab and short leads
// project beyond the enclosure. The rack datum is in game centimetres.
// https://www.hoymiles.com/uploadfile/1/202506/58fe515e9a.pdf
struct HMSOne
{
    // With the hanger up the 182 mm edge runs vertically. Looking at the
    // silver cover, the AC lead and the only PV pair both exit on the right.
    static constexpr double width=16.4,height=18.2,depth=3.,centre=43.7;
    static constexpr double pv=centre-(.5-.146)*height,ac=centre+.366*height;
};
// One PV input on an HMS is a pair of opposed inline couplers on short
// tails, not a connection on top of the inverter. Measurements are cm
// in the equipment frame. The compact wire bends are a game drawing.
struct HMSTail
{
    int model, pin;
    double offset;
    constexpr bool twin() const { return model==0 || model==bdm600x; }
    constexpr double sign() const { return model==hms400?1.:pin<(twin()?1:2)?-1.:1.; }
    constexpr double edge() const { return model==hms400?HMSOne::width*.5:model==bdm600x?11.35:model==0?13.05:16.55; }
    constexpr double level() const
    {
        if(model==hms400) return HMSOne::pv;
        return model==bdm600x?39.68:model==0?40.6:(model==6?48.2:37.95)+(pin%2)*5.25;
    }
    double face(int pole=0) const { return offset+sign()*(edge()+9.18+pole*.89); }
    double z(int pole=0) const { return level()+pole*1.25; }
    V at(const Build& b,int pole=0,double gap=0.,double lift=0.) const
    {
        return b.unitAt(-3.,face(pole)+sign()*gap,z(pole)+lift);
    }
    V tie(const Build& b,double lift=0.) const
    {
        // The extra service loop turns below the mating faces.
        const double lane=twin() || model==hms400?0.:(pin%2?1.05:-1.05);
        return b.unitAt(5.6,offset+sign()*(edge()+15.4+lane),level()-12.1+lift);
    }
};
static_assert(HMSOne::height==18.2 && HMSOne::width==16.4 && HMSOne::depth==3. &&
              HMSTail{hms400,0,0.}.sign()==1. && HMSTail{hms400,0,0.}.level()<HMSOne::centre &&
              HMSTail{0,0,0.}.sign()==-1. && HMSTail{0,1,0.}.sign()==1.);
inline HMSTail hmsTail(const Build& b,int slot)
{
    const int s=b.stationForSlot(slot);
    return {b.stationUnit(s),b.localInput(slot),b.stationOffset(s)};
}
inline double socketY(const Build& b,int slot)
{
    if(b.microPV())return hmsTail(b,slot).face();
    if(b.separateRacks())
    {
        const int s=b.stationForSlot(slot);
        return b.stationOffset(s)+(b.localInput(slot)-.5*(b.stationInputs(s)-1))*9.;
    }
    return (channel(b,slot)-.5*(b.strings()-1))*9.;
}
// The paid route ends at the original service point. Its final flexible
// section, the fingers and the click targets all meet at the enclosure.
// The offset of a peer is different from the height of the first stand.
struct SolixPort
{
    int model, pin, station, ways;
    double offset;
    static constexpr double separation=1.51;
    static constexpr double travel=3.65,face=-24.61;
    static constexpr double height(int unit){
        return unit==solarbankMaxUnit?maxbank::height(false):Sun500::supports(unit)?Sun500::height:unit==Flow2400::id?Flow2400::height:unit==4?33.85:26.25;
    }
    static constexpr double axis(int unit){ return unit==solarbankMaxUnit?maxbank::pv(0).x:unit==Flow2400::id?Flow2400::pvX:unit==4?9.72:6.92; }
    static constexpr double row(int unit,int input){
        if(unit==solarbankMaxUnit)return maxbank::pv(input).z;
        if(Sun500::supports(unit))return Sun500::row(input);
        if(unit==Flow2400::id)return Flow2400::pvZ(input);
        return height(unit)*(unit==4?.725-input*.147:.804-input*.192);
    }
    bool sun() const { return Sun500::supports(model); }
    bool onRight() const { return model==Flow2400::id; }
    bool routedToClip() const { return model==solarbankMaxUnit || sun() || onRight(); }
    double x() const { return sun()?Sun500::gridX:axis(model); }
    double z() const { return (model==solarbankMaxUnit?maxbank::base:station?13.:sun()?Sun500::base:model==4?15.65:19.65)+row(model,pin); }
    // Each occupied cabinet row receives just one positive/negative pair.
    static constexpr double channelY=-30.85;
    V seat(const Build& b,int pole=0,double gap=0.,double lift=0.) const {
        if(model==solarbankMaxUnit)return b.unitAt(x()+pole*maxbank::pvSpread,offset+maxbank::pv(pin).y-gap,z()+lift);
        if(sun())return b.unitAt(x()+pole*Sun500::poleX,offset+Sun500::pvSide-gap,z()+pole*Sun500::poleZ+lift);
        if(onRight())return b.unitAt(x()+pole*separation,offset+Flow2400::pvSide+gap,z()+lift);
        return b.unitAt(x()+pole*separation,offset+face-gap,z()+lift);
    }
    V inlet(const Build& b,int pole=0,double gap=0.,double lift=0.) const {
        return seat(b,pole,gap,lift);
    }
    V sleeve(const Build& b,double lift) const { return seat(b,0,9.7,lift); }
    V foot(const Build& b) const {
        // Keep the drop outside the folded 56 cm tray, also on a short
        // peer stand. Each row has its own lane down to the floor clip.
        if(model==solarbankMaxUnit)return b.unitAt(16.2-pin*1.62,offset-38.4,4.35);
        if(onRight())return b.unitAt(12.1-pin*1.62,offset+29.65,4.35);
        return b.unitAt(sun()?Sun500::clipX(pin):14.86-pin*1.62,offset-29.65,4.35);
    }
};
// Shared side plug animation, independent of smart meter brand.
inline bool solix(const Build& b){ return b.solarbankMax() || b.unit==2 || b.unit==4 || Sun500::supports(b.unit) || b.unit==Flow2400::id; }
inline SolixPort solixPort(const Build& b,int i)
{
    const int station=b.stationFor(i);
    return {b.stationUnit(station),b.inputFor(i),station,b.groupedPV()?1:0,b.stationOffset(station)};
}
struct SolixView { V eye,aim; };
inline SolixView solixView(const Build& b,int i,bool overview,bool inlet,double lift=0.)
{
    const auto port=solixPort(b,i);
    const auto mount=b.unitAnchor();
    const double sign=port.onRight()?-1.:1.;
    const bool branches=overview || (inlet && port.ways>1);
    auto aim=branches?port.inlet(b,0,1.3,lift):port.seat(b,0,3.8,lift);
    if(overview){
        const double midZ=.5*(SolixPort::row(port.model,0)+SolixPort::row(port.model,b.solarbankMax()?maxbank::mppts-1:3));
        aim=b.unitAt(port.x()-12.7,port.offset+sign*SolixPort::channelY,
            port.z()-SolixPort::row(port.model,port.pin)+midZ+lift);
    }
    // On a side balcony stay inside the guard. On an indoor cutaway the
    // cabinet and its service floor are drawn without nearby furniture.
    const auto move=[&](double x,double y,double z){ return b.unitAt(x,y,z)-b.unitPos(); };
    const double limit=mount.face==Face::Terrace?std::min(0.,-b.limits(mount.face).side+6.-sign*aim.y):-200.;
    // Keep a stable view of the four rows while engaging the cabinet plugs.
    // A close side guard leaves room only for the individual-row shot.
    if(!inlet && !overview && limit<=-47.){
        const double midZ=.5*(SolixPort::row(port.model,0)+SolixPort::row(port.model,b.solarbankMax()?maxbank::mppts-1:3));
        const auto center=aim+move(-6.9,0.,midZ-SolixPort::row(port.model,port.pin)-.62);
        const double depth=b.inclination(mount.face)==0.?58.3:70.;
        const auto camera=center+move(-34.,sign*std::max(limit,-depth),4.2);
        if(mount.face!=Face::Terrace || camera.x>=14.)return {camera,center};
    }
    const double dy=std::max(limit,branches?-20.:-43.);
    V eye;
    if(branches)eye=aim+move(overview?-80.:-45.,sign*dy,overview?20.:11.);
    else eye=aim+move(dy>-29.?-8.:-19.,sign*dy,dy>-29.?15.:10.);
    if(mount.face==Face::Terrace && eye.x<14.)
        eye=aim+move(-std::max(3.,aim.x-14.),sign*dy,overview?72.:36.);
    return {eye,aim};
}
// In the facade view a post extends nearly to the top of a stack.
// The drawing follows the two free edges on the wall. Keep the paid
// strip, entry bends and terminal identifiers on the original circuit.
inline void clearSidePosts(const Build& b,Wire& wire,int i,double rise)
{
    const bool rail=b.unit==3 || b.unit==5 || b.unit==16;
    const bool hms=b.unit==6;
    // Harness ends at a shared Y tail one point earlier than a single
    // plug. Raise the wall entry, never the player's preceding waypoint.
    const bool shared=b.unit==16 && b.branchCount(b.lines[i].port%4)>1;
    const int entry=wire.size-(shared?2:3);
    if((!rail && !hms && !b.sunEnergyXT() && b.unit!=Flow2400::id) ||
       b.unitAnchor().face!=Face::Facade || wire.size<(hms||shared?3:4)) return;
    const auto base=b.unitPos();
    const auto port=solixPort(b,i);
    const double high=rise+(rail?64.:hms?54.:port.sun()?Sun500::base+Sun500::height-6.:
        Flow2400::base+Flow2400::height-6.);
    Strip posts;
    posts.wallBracket=true;
    for(double side:{-16.,16.})
        posts.blocks[posts.count++]={-1.6,high+3.6,side-5.8,side+5.8};
    auto pin=[&](V v){ return Pin{v.z-base.z,v.y-base.y}; };
    auto nearWall=[&](V v){ return std::abs(v.x-base.x-21.5)<.51; };
    const double side=(port.onRight()?1.:-1.)*(30.3+port.pin*1.12);
    Wire safe;
    for(int k=0;k<wire.size;++k)
    {
        auto point=wire.points[k];
        if(nearWall(point))
        {
            // The HMS tie already sits outside the posts, on the side
            // selected by its input. Do not send both pairs to one side.
            if(wire.valid && !rail && !hms && k>=wire.size-3 && std::abs(point.y-base.y)<sideLane-.01)
                point.y=base.y+side;
            if(wire.valid && rail && k==entry)
                point.z=base.z+73.+rise;
            // A bend hidden directly behind the post leaves through its
            // nearest edge. Never change the handle stored in b.lines.
            if(!posts.visible(pin(point),pin(point))){
                const double y=point.y-base.y;
                point.y=base.y+std::copysign(std::abs(y)>16.?22.3:9.7,y);
            }
            if(safe.size && nearWall(safe.points[safe.size-1]))
            {
                const auto a=pin(safe.points[safe.size-1]),z=pin(point);
                if(!posts.clearRun(a,z) || (a.y!=z.y && a.s!=z.s)){
                    Wire around;
                    if(posts.connect(around,a,z))
                        for(int j=0;j+1<around.size;++j)
                            safe.add(b.unitAt(21.5,around.points[j].y,around.points[j].x));
                }
            }
        }
        safe.add(point);
        if(k==wire.rail) safe.rail=safe.size-1;
        if(k==wire.indoorFrom) safe.indoorFrom=safe.size-1;
    }
    if(safe.valid){
        // A partly traced red preview still has to clear the bracket.
        // Detouring a visible section cannot certify an invalid route.
        safe.valid=wire.valid;
        wire=safe;
    }
}

// The two Y bodies sit side by side at the measured collection point.
// The camera, click targets and moulded sleeves share the same local axes.
struct BranchPair
{
    V center,axis,side,normal;
    int ways;
    struct Bypass { double slide=0.,extend=0.,rise=0.; };
    Bypass bypass[6]{};
    static constexpr double spacing=5., travel=3.65;
    static constexpr double armReach=10.12;
    static constexpr double fan(int n) { return n==2?2.36:3.25; }
    V outlet(int pole) const { return center+side*(spacing*pole); }
    V inlet(int slot,int pole=0,double gap=0.) const {
        const double leg=fan(ways)*(2.*(slot/4)/(ways-1)-1.);
        return outlet(pole)+side*leg+axis*(armReach+gap);
    }
    // Keep leads in separate planes as they fan across the two Y bodies.
    // These are display clearances only. Never change the paid route.
    V jacket(int slot,int pole) const {
        return normal*(.64*pole+.13*(slot/4));
    }
    struct Approach {
        V start,lift,turn,knee,bend,guide,tail;
        // The native clearance test and the renderer walk the same jacket.
        template<class Emit> void trace(Emit emit) const {
            emit(start);
            auto corner=[&](V a,V b,V c){
                const V left=a-b,right=c-b;
                const double radius=std::min({2.8,left.size()*.36,right.size()*.36});
                const V entry=b+left*(radius/std::max(.01,left.size()));
                const V q=b+right*(radius/std::max(.01,right.size()));
                for(int k=0;k<=3;++k){
                    const double t=k/3.,s=1.-t;
                    emit(entry*(s*s)+b*(2.*s*t)+q*(t*t));
                }
                return q;
            };
            corner(start,lift,turn);
            corner(lift,turn,knee);
            const V a=corner(turn,knee,bend);
            for(int k=1;k<=8;++k){
                const double t=k/8.,s=1.-t;
                emit(a*(s*s*s)+bend*(3.*s*s*t)+guide*(3.*s*t*t)+tail*(t*t*t));
            }
        }
    };
    Approach approach(V from,int slot,int pole,double gap,double gland) const {
        const V start=from+jacket(slot,pole);
        const V tail=inlet(slot,pole,gap)+axis*gland;
        const int lane=slot/4+(pole>0?ways:0);
        const auto offset=lane>=0 && lane<6?bypass[lane]:Bypass{};
        const double level=1.55+1.01*lane+offset.rise;
        const V bend=inlet(slot,pole)+axis*10.+normal*level;
        const V knee=bend+axis*(10.5-1.05*lane);
        // Bring each plane past the plugs before turning back into its gland.
        // In particular a lead arriving from a second row must not cut
        // across the nearer plug as the latter slides into its socket.
        // Spread the fan sideways before it dips below a low frame.
        // Leave the surveyed mounting plane and the plug centres unchanged.
        const double split=normal.z==1.?(inlet(slot,pole)-center).dot(side)+pole:0.;
        const V turn=center+axis*(34.+offset.extend)+side*(std::clamp((start-center).dot(side),-18.,18.)+split)+normal*level;
        const V delta=turn-start;
        const V plane=delta-normal*delta.dot(normal);
        const V lift=turn+axis*offset.slide-plane*(1.-std::min(.36,6./std::max(.01,plane.size())));
        return {start,lift,turn,knee,bend,tail+axis*2.35,tail};
    }
    SolixView view() const {
        const V down{-normal.z,0.,normal.x};
        const auto aim=center+axis*(axis.dot(down)>0.?4.9:.45);
        return {aim+normal*108.+down*46.5-side*1.6,aim};
    }
    // Clip only the sheets in front of this detail shot. Keep the rack
    // visible so the player can still locate both fittings on the array.
    bool cuts(const Build& b,int i) const {
        if(ways<2)return false;
        const auto d=view().aim-b.center(i);
        return std::abs(d.dot(b.normal(i)))<115. &&
               std::abs(d.dot(b.upAxis(i)))<b.panelHeight(i)*.5+54. &&
               std::abs(d.dot(b.sideAxis(i)))<b.panelWidth(i)*.5+49.;
    }
};
inline BranchPair branchBody(const Build& b,int port)
{
    const int lead=b.branchLead(port);
    if(lead<0 || b.branchCount(port)<2)return {};
    const auto n=b.out(b.panelFace(lead));
    const V down{-n.z,0.,n.x};
    // Turn the single gland towards the first run. A trunk leaving for
    // the front wall must not cross the short plugs leading uphill.
    const auto path=b.trunk(port);
    const auto origin=path.size?path.points[0]:b.branchPoint(port);
    const bool descends=path.size>1 && (path.points[1]-origin).dot(down)>0.;
    // Two manually crossed groups can sit one short lead apart. Offset
    // adjacent housings in depth so an unplugged collar clears its neighbour.
    // Keep both the mounting plane coordinates and the paid route intact.
    double lift=0.;
    for(int other=0;other<port;++other){
        if(b.branchCount(other)<2)continue;
        const auto d=b.branchPoint(other)-origin;
        if(std::abs(d.y)<19. && std::abs(d.dot(down))<37. && std::abs(d.dot(n))<1.){
            lift=2.6;
            break;
        }
    }
    return {origin+n*lift,descends?down*(-1.):down,{0.,1.,0.},n,b.branchCount(port)};
}

// Keep the full twin fitting and its unplug stroke in a clear strip.
// The survey point stays in the invoice. The mating targets, flexible
// leads and common jacket all use the same installed connector.
inline void seatPairs(const Build& b,BranchPair (&pairs)[4],const JacketClearance& supports)
{
    if(!supports.hasBallast() && !supports.hasTileClips())return;
    const Strip sheet(b);
    for(int i=0;i<4;++i){
        auto& pair=pairs[i];
        if(pair.ways<2)continue;
        const int lead=b.branchLead(i);
        const bool tile=b.panelSite(lead)==Site::Tile;
        if(!tile && (pair.normal.z!=1. || !supports.hasBallast()))continue;
        const V at=pair.center;
        auto clear=[&](V p){
            return tile?JacketClearance::freeTileSeat(b,p,pair.axis):supports.freeSeat(p,p+pair.axis*34.);
        };
        if(clear(at))continue;
        const auto face=b.panelFace(lead);
        const int index=sheet.first[int(face)];
        auto fits=[&](V p){
            if(!clear(p))return false;
            for(int j=0;j<4;++j){
                if(j==i || pairs[j].ways<2)continue;
                const V d=p-pairs[j].center;
                if(std::abs(d.dot(pair.axis))<38. && std::abs(d.y)<22. && std::abs(d.dot(pair.normal))<2.5)return false;
            }
            const auto point=sheet.pin({face,p.x,p.y});
            if(point.s<sheet.knots[index].s+20. || point.s>sheet.knots[sheet.endOf(face)].s-20.)return false;
            for(int j=0;j<sheet.count;++j){
                const auto& r=sheet.blocks[j];
                if(point.s+20.>r.lo && point.s-20.<r.hi && point.y+11.>r.left && point.y-11.<r.right)return false;
            }
            return std::abs(p.y)<sheet.span-11.;
        };
        for(double d=4.;d<=100.;d+=4.){
            bool done=false;
            for(V side:{pair.side,pair.side*(-1.),pair.axis,pair.axis*(-1.),
                        pair.axis+pair.side,pair.axis-pair.side,pair.side-pair.axis,(pair.axis+pair.side)*(-1.)}){
                const auto p=at+side*d;
                if(fits(p)){pair.center=p;done=true;break;}
            }
            if(done)break;
        }
    }
}

// Manually swapped inputs can send a lead across a neighbouring splitter.
// Solve together in panel order, independent of which plug the player picks.
// Only the free jacket bends move. The rail, socket, gland and quote stay put.
struct BranchHarness
{
    BranchPair body[4]{};
    struct Lead { V from; int slot; };
    Lead leads[12]{};
    int count=0;
    bool same(const BranchHarness& other) const
    {
        auto equal=[](V a,V b){ return a.x==b.x && a.y==b.y && a.z==b.z; };
        if(count!=other.count) return false;
        for(int i=0;i<4;++i){
            const auto& a=body[i]; const auto& b=other.body[i];
            if(a.ways!=b.ways || !equal(a.center,b.center) || !equal(a.axis,b.axis) ||
               !equal(a.normal,b.normal)) return false;
        }
        for(int i=0;i<count;++i)
            if(leads[i].slot!=other.leads[i].slot || !equal(leads[i].from,other.leads[i].from)) return false;
        return true;
    }

    // Include a little extra clearance beyond the 0.85 cm preview jacket.
    static constexpr double clearance=.92;
    struct Bounds {
        V lo{1.e9,1.e9,1.e9},hi{-1.e9,-1.e9,-1.e9};
        void add(V p){
            lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
            hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
        }
        bool apart(const Bounds& b) const {
            return lo.x>b.hi.x+clearance || lo.y>b.hi.y+clearance || lo.z>b.hi.z+clearance ||
                   b.lo.x>hi.x+clearance || b.lo.y>hi.y+clearance || b.lo.z>hi.z+clearance;
        }
    };
    struct Jacket {
        // The first twelve segments are fixed. Only the last eight flex
        // with the plug, so test both ends and the middle of the stroke.
        V p[21]{};
        Bounds box[20],all;
        struct Section { V start,end; Bounds box; bool moves; };
        std::vector<Section> sections;
        Bounds shaped;
        void set(const BranchPair::Approach& route,const JacketClearance& fixtures){
            int n=0;
            route.trace([&](V v){
                p[n]=v; all.add(v);
                if(n){ box[n-1].add(p[n-1]); box[n-1].add(v); }
                ++n;
            });
            sections.reserve(24);
            for(int j=1;j<n;++j){
                const V d=p[j]-p[j-1];
                if(d.dot(d)<=.00001)continue;
                const V overlap=d*(.045/d.size());
                fixtures.span(p[j-1]-overlap,p[j]+overlap,[&](V a,V b){
                    if((a-b).dot(a-b)<=1.e-6)return;
                    Bounds bounds;
                    bounds.add(a);bounds.add(b);
                    shaped.add(a);shaped.add(b);
                    sections.push_back({a,b,bounds,j>12});
                });
            }
        }
        static bool near(V a,V b,V c,V d){
            const V u=b-a,v=d-c,w=a-c;
            const double uu=u.dot(u),uv=u.dot(v),vv=v.dot(v),uw=u.dot(w),vw=v.dot(w);
            const double det=uu*vv-uv*uv;
            double s=det<1.e-10?0.:std::clamp((uv*vw-vv*uw)/det,0.,1.);
            const double t=std::clamp((uv*s+vw)/std::max(1.e-10,vv),0.,1.);
            s=std::clamp((uv*t-uw)/std::max(1.e-10,uu),0.,1.);
            const auto distance=w+u*s-v*t;
            return distance.dot(distance)<clearance*clearance;
        }
        bool touches(const Jacket& other,bool movingOnly) const {
            // Moving aside for a rail changes the three-dimensional
            // separation. Check the finished jackets as well as the raw fan.
            if(!shaped.apart(other.shaped)){
                for(const auto& a:sections){
                    if(a.box.apart(other.shaped))continue;
                    for(const auto& b:other.sections){
                        if(movingOnly && !a.moves && !b.moves)continue;
                        if(!a.box.apart(b.box) && near(a.start,a.end,b.start,b.end))return true;
                    }
                }
            }
            if(all.apart(other.all)) return false;
            for(int i=0;i<20;++i){
                if(box[i].apart(other.all)) continue;
                for(int j=movingOnly && i<12?12:0;j<20;++j)
                    if(!box[i].apart(other.box[j]) && near(p[i],p[i+1],other.p[j],other.p[j+1])) return true;
            }
            return false;
        }
    };
    struct Strand {
        Jacket seated,open,half;
        Strand(const BranchPair& pair,Lead lead,int pole,const JacketClearance& fixtures){
            const double gland=pole>0?3.35:4.34;
            seated.set(pair.approach(lead.from,lead.slot,pole,0.,gland),fixtures);
            half.set(pair.approach(lead.from,lead.slot,pole,BranchPair::travel*.5,gland),fixtures);
            open.set(pair.approach(lead.from,lead.slot,pole,BranchPair::travel,gland),fixtures);
        }
        bool touches(const Strand& b) const {
            return seated.touches(b.seated,false) || seated.touches(b.open,true) ||
                   open.touches(b.seated,true) || open.touches(b.open,true) ||
                   half.touches(b.seated,true) || seated.touches(b.half,true) || half.touches(b.half,true);
        }
    };
    int resolve(int order,const JacketClearance& fixtures)
    {
        const int n=count*2;
        std::vector<Strand> lines;
        lines.reserve(n);
        bool contact[24][24]{};
        for(int i=0;i<n;++i){
            const auto lead=leads[i/2];
            lines.emplace_back(body[lead.slot%4],lead,i%2?1:-1,fixtures);
            for(int j=0;j<i;++j) contact[i][j]=contact[j][i]=lines[i].touches(lines[j]);
        }
        for(int pass=0;pass<3;++pass){
            bool changed=false;
            for(int index=0;index<n;++index){
                const int i=order==1?n-1-index:(index+order)%n;
                int current=0;
                for(int j=0;j<n;++j) current+=contact[i][j];
                if(!current) continue;
                const auto lead=leads[i/2];
                auto& pair=body[lead.slot%4];
                const int pole=i%2?1:-1, lane=lead.slot/4+(pole>0?pair.ways:0);
                auto& offset=pair.bypass[lane];
                auto best=offset;
                // Prefer a small move of the lift point to a higher loop.
                // Accept only strict reductions in the number of contacts.
                for(double extend:{0.,4.,8.,12.,16.})
                for(int k=0;k<8 && current;++k) for(int sign:{1,-1}){
                    if(!current || (sign<0 && (k==0 || k>lane))) continue;
                    for(double slide:{0.,-3.,3.,-6.,6.,-9.,9.}){
                        offset={slide,extend,sign*k*1.01};
                        const Strand candidate(pair,lead,pole,fixtures);
                        int hits=0;
                        bool trial[24]{};
                        for(int j=0;j<n && hits<current;++j)
                            if(i!=j && candidate.touches(lines[j])){ trial[j]=true; ++hits; }
                        if(hits>=current) continue;
                        current=hits;
                        best=offset;
                        lines[i]=candidate;
                        changed=true;
                        for(int j=0;j<n;++j) contact[i][j]=contact[j][i]=trial[j];
                        if(!hits) break;
                    }
                }
                offset=best;
            }
            if(!changed) break;
        }
        int remaining=0;
        for(int i=0;i<n;++i)for(int j=0;j<i;++j) remaining+=contact[i][j];
        return remaining;
    }
    void separate(const JacketClearance& fixtures)
    {
        int remaining=resolve(0,fixtures);
        // Repeated manual swaps can lock the earliest jacket between two others.
        // On unresolved layouts only, start at the far end, then the next panel.
        for(int order=1;order<=2 && remaining;++order){
            BranchHarness trial=*this;
            for(auto& branch:trial.body) for(auto& offset:branch.bypass) offset={};
            const int next=trial.resolve(order,fixtures);
            if(next<remaining){ *this=trial; remaining=next; }
        }
    }
};
inline BranchPair branchPair(const Build& b,int port,const JacketClearance& fixtures)
{
    if(b.branchCount(port)<2) return {};
    const bool single=b.branchPairs(2)+b.branchPairs(3)<2;
    BranchHarness layout;
    for(int c=0;c<4;++c) layout.body[c]=branchBody(b,c);
    seatPairs(b,layout.body,fixtures);
    if(single)return layout.body[port];
    for(int i=0;i<b.count;++i){
        const int slot=b.lines[i].port;
        if(slot<0 || slot>=12) continue;
        const auto& pair=layout.body[slot%4];
        if(pair.ways<2 || pair.ways>3 || slot/4>=pair.ways) continue;
        const auto line=b.route(i);
        if(line.valid && line.size>1) layout.leads[layout.count++]={line.points[line.size-2],slot};
    }
    // Reuse only identical, fully resolved geometry. This also invalidates
    // on a manual reroute or a different roof face without a game-state key.
    static thread_local BranchHarness previous;
    static thread_local JacketClearance oldSupports;
    if(!previous.same(layout) || !fixtures.same(oldSupports)){
        layout.separate(fixtures);
        oldSupports=fixtures;
        previous=layout;
    }
    return previous.body[port];
}
inline BranchPair branchPair(const Build& b,int port)
{
    if(b.branchCount(port)<2)return {};
    return branchPair(b,port,JacketClearance(b));
}
inline V branchPoint(const Build& b,int slot,double gap=0.)
{
    const auto pair=branchPair(b,channel(b,slot));
    return pair.ways>1?pair.inlet(slot,0,gap):V{};
}
inline V terminal(const Build& b,int slot,double lift=0.)
{
    if(b.microPV())return hmsTail(b,slot).at(b,0,0.,lift);
    if(b.solarbankMax())return SolixPort{b.unit,b.localInput(slot),0,0,0.}.seat(b,0,0.,lift+b.packs*maxbank::pitch);
    // The wall route now includes the side clip and sleeve. Stop at
    // their mating face rather than charging a return to the old top plug.
    if((b.unit==2 || b.unit==4) && !pairedPV(b) && b.unitAnchor().face==Face::Facade)
        return SolixPort{b.unit,b.localInput(slot),0,0,0.}.seat(b,0,0.,lift);
    if(Sun500::supports(b.unit))return b.unitAt(Sun500::clipX(b.localInput(slot)),Sun500::serviceSide,Sun500::base+Sun500::serviceZ+lift);
    if(b.unit==Flow2400::id)return b.unitAt(Flow2400::pvX,Flow2400::pvSide,Flow2400::base+Flow2400::pvZ(b.localInput(slot))+lift);
    const double y=socketY(b,slot);
    if(b.groupedPV() && !tail(b,slot)) return b.unitAt(5.,y,72.+lift);
    return b.unitAt(-3.,y,68.+lift);
}

// Find the closest unobstructed facade entry on the requested storey.
// The interior slab is never included in the outdoor visibility graph.
inline Anchor inlet(const Build& b,Anchor unit)
{
    const auto facade=b.limits(Face::Facade);
    const double z=std::clamp(b.surface(unit).z+3.,facade.lo,facade.hi);
    const double side=std::min(facade.side,b.limits(unit.face).side);
    Opening panes[8];
    const int n=b.openings(panes);
    Anchor best;
    auto consider=[&](double v)
    {
        if(std::abs(v)>side || (best.face!=Face::Auto && std::abs(v-unit.v)>=std::abs(best.v-unit.v))) return;
        for(int i=0;i<n;++i)
        {
            const auto o=panes[i];
            if(z>=o.base()-openingGap && z<=o.top()+openingGap && std::abs(v-o.y)<o.halfWidth()+openingGap) return;
        }
        best={Face::Facade,z,v};
    };
    // A wide plan (including a detached custom floor) can extend past the
    // facade. Route to its nearest reachable point, then turn indoors.
    consider(std::clamp(unit.v,-side,side));
    if(best.face==Face::Auto)
        for(int i=0;i<n;++i)
            for(double sign:{-1.,1.}) consider(panes[i].y+sign*(panes[i].halfWidth()+openingGap));
    return best;
}

// The upper deck branches off the wall, so it must not replace the
// ground-floor facade in the unfolded roof path. Route a moved module
// along its rail and across the deck to the wall at the same Y.
inline bool deckToWall(const Build& b)
{
    return b.retroBalcony() && b.unitAnchor().face!=Face::Terrace;
}
inline Anchor panelEntry(const Build& b,int i,V start)
{
    const auto face=b.panelFace(i);
    if(face==Face::Terrace)
    {
        if(deckToWall(b)) return {Face::Facade,b.balconyDeck()+3.,start.y};
        return {face,b.balconyFront()+5.,start.y};
    }
    return {face,face==Face::Facade?start.z:start.x,start.y};
}
inline void deckBend(const Build& b,Wire& wire,int i,double y)
{
    if(b.panelSite(i)==Site::Balcony && deckToWall(b))
        wire.add({b.balconyFront()+5.,y,b.balconyDeck()+3.});
}

#include "SolarBranches.inl"

// Stand-off of the drawn lead, display only. The paid route runs 3 cm off
// the roof plane and 3 cm off the front wall. The tile rolls rise to
// 1.35 cm at the toe of a course, boards and corner returns of a clad wall
// to 1.65 cm: thin leads at 3 cm dipped between the rolls from a low
// camera and sat in the cladding. A point of the route on the pitched roof
// plane rises along the roof normal, one on the front wall moves out. Any
// other point comes back as it is, and so does a point already moved.
// Lengths, handles and saved routes keep the surveyed line.
constexpr double leadRoofLift=.9, leadWallOut=1.;
constexpr double tileCrest=1.35, claddingDepth=1.65;
inline V stand(const Home& h,V q)
{
    if(h.slope>0. && q.x>=h.left-.01 && q.x<=h.right+.01)
    {
        const double tilt=h.slope*rad;
        if(std::abs(q.z-h.roofZ(q.x)-3./std::cos(tilt))<.08)
        {
            const double toFront=q.x<h.ridge()?-1.:1.;
            return q+V{toFront*std::sin(tilt)*leadRoofLift,0.,std::cos(tilt)*leadRoofLift};
        }
    }
    if(std::abs(q.x-(h.front-3.))<.08 && q.z<=h.edgeZ-28.92)
        return q+V{-leadWallOut,0.,0.};
    return q;
}

inline Wire path(const Build& b,const Strip& sheet,int i,const Circuit& lead,
                 Strip::Search* search=nullptr,Strip::Visibility* visibility=nullptr,bool trunk=false)
{
    Wire w;
    const auto unit=b.unitAnchor();
    if(!b.has(unit.face) || lead.bends<0 || lead.bends>3 ||
       lead.port<0 || lead.port>=(b.grouped()?b.count:b.inputs())) { w.valid=false; return w; }
    const int target=successor(b,lead.port);
    if(target==-2 || target==i) { w.valid=false; return w; }
    const int c=channel(b,lead.port);
    if(b.branchCount(c)>1 && !trunk) return shortBranch(b,sheet,i,lead,search,visibility);
    if(!trunk) w.add(b.wireStart(i));
    if(!trunk && b.panelSite(i)!=Site::Wall && b.panelSite(i)!=Site::Fence)
    {
        const int sign=lead.reverse?-1:1;
        w.add(b.cableSeat(i,-sign));
        w.add(b.cableSeat(i,sign));
        w.rail=w.size-1; // already a part of the installed harness
    }
    Pin current;
    if(trunk) current=junction(b,sheet,c);
    else
    {
        const auto start=w.points[w.size-1];
        deckBend(b,w,i,start.y);
        current=sheet.pin(panelEntry(b,i,start));
    }
    w.add(sheet.point(current));
    const double offset=socketY(b,lead.port);
    const bool wall=unit.face==Face::Facade;
    const bool room=target<0 && Build::indoor(unit.face);
    const auto socket=terminal(b,lead.port);
    // Keep leads clear of the indicator and covers on the front. A floor
    // stand has three possible approaches, a bracket takes leads from above.
    const double x=lead.feed?-3.:room?-28.:28.;
    const double station=lead.feed && b.separateRacks()?b.stationOffset(b.stationForSlot(lead.port)):0.;
    // The two HMS stands are 74 cm apart. The inner side feed of the
    // second one would land 18 cm inside the first stand's exclusion.
    const bool between=b.dualHMS() && !room && !wall && station*lead.feed<0.;
    const double y=lead.feed?lead.feed*(between?26.:47.)+station:offset;
    const auto entry=b.unitAt(x,y,73.);
    const auto foot=b.unitAt(x,y,0.);
    const double height=std::min({unit.u+38.,b.limits(unit.face).hi,sheet.inletCeiling});
    Anchor last{unit.face,wall?height:foot.x,unit.v+(wall?offset:y)};
    if(wall && target<0 && !pairedPV(b))
    {
        const int rack=b.stationForSlot(lead.port);
        const double lift=pvStackRise(b,rack);
        // The wall turns level with the actual inlet. The last few cm on
        // the bracket are the service loop, not a diagonal across the wall.
        V input=terminal(b,lead.port,lift);
        if(solix(b))
        {
            const SolixPort port{b.stationUnit(rack),b.localInput(lead.port),rack,0,b.stationOffset(rack)};
            input=port.seat(b,0,0.,lift);
        }
        last.u=std::min({input.z,b.limits(unit.face).hi,sheet.inletCeiling});
        if(sideEntry(b))
        {
            const double axis=unit.v+b.stationOffset(rack);
            last.v=axis+std::copysign(sideLane,input.y-axis);
        }
    }
    // A paid pre-levelling rack could sit within 28 cm of a roof edge.
    // Validate its original cable entry until a supported point is chosen.
    if(b.legacyEquipment && b.solarbankMax() && b.inclination(unit.face)!=0.)
    {
        const double tilt=b.inclination(unit.face)*rad;
        last.u=unit.u+std::cos(tilt)*x-1.55*std::sin(tilt);
    }
    if(target>=0)
    {
        const auto p=b.wireStart(target);
        last=panelEntry(b,target,p);
    }
    bool inside=false;
    for(int k=0;k<=lead.bends;++k)
    {
        const auto to=k<lead.bends?lead.via[k]:last;
        if(!b.has(to.face) || !b.limits(to.face).inside(to))
        {
            w.valid=false;
            return w;
        }
        if(Build::indoor(to.face))
        {
            if(!room || to.face!=unit.face) { w.valid=false; return w; }
            if(!inside)
            {
                if(!enterHouse(b,sheet,w,current,unit,to,search,visibility))
                { w.valid=false; return w; }
                inside=true;
            }
            // A side approach skirts the stand before turning in.
            if(k==lead.bends && lead.feed)
                w.add({unit.u-28.,to.v,b.surface(unit).z+3.});
            w.add(b.surface(to)+V{0.,0.,3.});
            continue;
        }
        if(inside) { w.valid=false; return w; }
        const Pin next=k<lead.bends?sheet.waypoint(to):sheet.pin(to);
        if(!sheet.connect(w,current,next,search,visibility)) { w.valid=false; return w; }
        current=next;
    }
    if(target>=0)
    {
        deckBend(b,w,target,b.wireStart(target).y);
        w.add(b.wireStart(target));
        return w;
    }
    if(b.solarbankMax() || Sun500::supports(b.unit) || b.unit==Flow2400::id ||
       (wall && !pairedPV(b) && solix(b)))
    {
        // The final three points price the flexible lead. SolixTail draws
        // that section in the installed scene and follows any added stores.
        const int rack=b.stationForSlot(lead.port);
        const SolixPort port{b.stationUnit(rack),b.localInput(lead.port),rack,0,b.stationOffset(rack)};
        if(wall)
        {
            const double level=std::max(sheet.inletFloor,b.unitPos().z+4.35);
            sheet.trace(w,current,sheet.pin({Face::Facade,level,last.v}));
        }
        if(b.solarbankMax())
        {
            // Enter the PV clips outside the rear anti-tip posts. A wall
            // base has only a narrow passage between its rails and the fins.
            const double lane=-38.4;
            if(wall)
            {
                w.add(b.unitAt(18.35,last.v-unit.v,4.35));
                w.add(b.unitAt(18.35,lane,4.35));
            }
            else if(lead.feed>=0)
            {
                const double back=room?-23.5:23.5;
                if(lead.feed>0) w.add(b.unitAt(back,y,4.35));
                w.add(b.unitAt(back,lane,4.35));
            }
        }
        w.add(port.foot(b));
        // The last three points are replaced by the flexible tail at draw
        // time. Keep their surveyed length for current and saved orders.
        // The fixed floor clip stays put on the MAX. Raise the complete
        // flexible section to the installed head for quoting AND export.
        const double rise=b.solarbankMax()?b.packs*maxbank::pitch:0.;
        const double serviceZ=port.sun()?Sun500::base+Sun500::serviceZ:port.z()+rise;
        w.add(port.foot(b)+b.unitAt(0.,0.,serviceZ-6.8-4.35)-b.unitPos());
        w.add(port.sun()?b.unitAt(Sun500::clipX(port.pin),Sun500::serviceSide-9.7,serviceZ):port.sleeve(b,rise));
        w.add(socket);
        return w;
    }
    if(b.microPV())
    {
        const auto jack=hmsTail(b,lead.port);
        const auto guide=jack.tie(b);
        if(wall) w.add({guide.x,last.v,last.u});
        else w.add(b.unitAt(5.6,guide.y-b.unitAnchor().v,3.8));
        w.add(guide);
        w.add(socket);
        return w;
    }
    if(!wall) w.add(entry);
    else if(!pairedPV(b))
    {
        if(last.u+5.>sheet.inletCeiling) w.add({b.unitPos().x-3.,last.v,last.u});
        else sheet.trace(w,current,sheet.pin({Face::Facade,last.u+5.,last.v}));
    }
    if(b.groupedPV() && !tail(b,lead.port)) w.add(b.unitAt(5.,offset,75.));
    else w.add(b.unitAt(-3.,offset,73.));
    w.add(socket);
    return w;
}
}

inline V Build::wireFinish(int i) const
{
    if(i<0 || i>=count) return {};
    const int slot=lines[i].port;
    if(branchCount(slot%4)>1) return branchPoint(slot%4);
    const int next=routing::successor(*this,slot);
    return next>=0?wireStart(next):routing::terminal(*this,slot);
}

inline V Build::bendPoint(int i,int index) const
{
    const auto a=lines[i].via[index];
    if(!has(a.face)) return {};
    if(a.face==Face::Facade)
    {
        const routing::Strip sheet(*this);
        return sheet.point(sheet.waypoint(a));
    }
    return surface(a)+V{0.,0.,3./std::cos(inclination(a.face)*rad)};
}

inline bool Build::endsIndoors(int i) const
{
    return i>=0 && i<count && indoor(unitAnchor().face) && routing::tail(*this,lines[i].port);
}
inline int Build::insertBend(int i,Anchor point)
{
    if(i<0 || i>=count || lines[i].bends>=3) return -1;
    auto& line=lines[i];
    // Outside waypoints precede the facade crossing, even if a player
    // adds them after drawing the indoor section.
    int index=line.bends++;
    while(!indoor(point.face) && index && indoor(line.via[index-1].face))
    {
        line.via[index]=line.via[index-1];
        --index;
    }
    line.via[index]=point;
    return index;
}
inline int Build::addBend(int i,Face floor)
{
    if(i<0 || i>=count || lines[i].bends>=3) return -1;
    auto& line=lines[i];
    if(indoor(floor) && endsIndoors(i) && floor==unitAnchor().face)
    {
        const auto station=unitAnchor();
        const auto previous=line.bends?line.via[line.bends-1]:Anchor{};
        const auto wire=branchCount(line.port)>1?trunk(line.port):route(i);
        const auto entry=wire.valid && wire.indoorFrom>=0?wire.points[wire.indoorFrom]:
            V{limits(floor).lo,routing::inlet(*this,station).v,0.};
        const double x=previous.face==floor?previous.u:entry.x;
        const double y=previous.face==floor?previous.v:entry.y;
        const int index=insertBend(i,{floor,(x+station.u-28.)*.5,(y+station.v)*.5});
        moveBend(i,index,0.,0.);
        return index;
    }
    const bool shared=branchCount(line.port)>1;
    const auto start=shared?branchPoint(line.port):wireStart(i);
    const auto end=shared?routing::terminal(*this,line.port):wireFinish(i);
    const double fraction=.38+.2*line.bends;
    const auto p=start+(end-start)*fraction;
    const auto face=panelFace(i);
    const int index=insertBend(i,{face,face==Face::Facade?p.z:p.x,p.y});
    moveBend(i,index,0.,0.);
    return index;
}
inline void Build::moveBend(int i,int k,double du,double dv)
{
    if(i<0 || i>=count || k<0 || k>=lines[i].bends) return;
    auto& a=lines[i].via[k];
    const auto b=limits(a.face);
    a.u=std::clamp(a.u+du*std::cos(inclination(a.face)*rad),b.lo+4.,b.hi-4.);
    a.v=std::clamp(a.v+dv,-b.side+9.,b.side-9.);
}
inline void Build::eraseBend(int i,int k)
{
    if(i<0 || i>=count || k<0 || k>=lines[i].bends) return;
    auto& line=lines[i];
    for(int j=k+1;j<line.bends;++j) line.via[j-1]=line.via[j];
    --line.bends;
}
inline void Build::groupNearby()
{
    if(!groupedPV()) return;
    bool used[12]{};
    for(int c=0;c<4;++c)
    {
        const int ways=1+(count-1-c)/4;
        V sum{};
        Face surfaceType=Face::Auto;
        for(int pos=0;pos<ways;++pos)
        {
            int chosen=-1;
            double best=1.e30;
            for(int j=0;j<count;++j) if(!used[j])
            {
                if(!pos) { chosen=j; break; }
                const auto d=wireStart(j)*double(pos)-sum;
                const double cost=d.dot(d)+(surfaceType==panelFace(j)?0.:1.e9);
                if(cost<best) { best=cost; chosen=j; }
            }
            if(chosen<0) return;
            if(!pos) surfaceType=panelFace(chosen);
            sum=sum+wireStart(chosen);
            used[chosen]=true;
            lines[chosen]={};
            lines[chosen].port=c+4*pos;
        }
    }
    routing::pairNewSlots(*this,0);
}

inline V Build::branchPoint(int channel) const
{
    if(branchCount(channel)<2 || branchLead(channel)<0) return {};
    const routing::Strip sheet(*this);
    return sheet.point(routing::junction(*this,sheet,channel));
}
inline Wire Build::trunk(int channel) const
{
    const int first=branchLead(channel);
    if(first<0 || branchCount(channel)<2) { Wire missing; missing.valid=false; return missing; }
    return routing::path(*this,routing::Strip(*this),first,lines[first],nullptr,nullptr,true);
}

inline Wire Build::route(int i) const
{
    if(i<0 || i>=count || count>energy::maxPanels) { Wire invalid; invalid.valid=false; return invalid; }
    return routing::path(*this,routing::Strip(*this),i,lines[i]);
}
inline double Build::wireLength() const
{
    if(count<1 || count>energy::maxPanels || count>inputs()) return -1.;
    const routing::Strip sheet(*this);
    double total=0.;
    for(int k=0;k<count;++k)
    {
        const auto w=routing::path(*this,sheet,k,lines[k]);
        if(!w.valid) return -1.;
        total+=w.cm;
        if(groupedPV() && lines[k].port<4 && branchCount(lines[k].port)>1)
        {
            const auto common=routing::path(*this,sheet,k,lines[k],nullptr,nullptr,true);
            if(!common.valid) return -1.;
            total+=common.cm;
        }
    }
    return total;
}
inline double Build::purchasedWireLength() const
{
    double total=wireLength();
    if(total<0. || !groupedPV()) return total;
    for(int i=0;i<count;++i)
        if(branchCount(lines[i].port%4)>1) total-=std::min(suppliedBranchCm,route(i).cm);
    return total;
}

inline bool Build::bestChannels()
{
    if(count<1 || count>energy::maxPanels || count>inputs()) return false;
    const routing::Strip sheet(*this);
    constexpr double inf=1.e10;
    routing::Strip::Visibility visibility;
    if(count>4 || dualHMS())
    {
        // Grow each string from the inverter backwards through nearby
        // modules. This keeps placement search quadratic in panel count.
        Build trial=*this;
        bool used[energy::maxPanels]{};
        V from{};
        if(groupedPV()) trial.groupNearby();
        else for(int slot=count-1;slot>=0;--slot)
        {
            if(routing::tail(*this,slot)) from=routing::terminal(*this,slot);
            int chosen=-1;
            double best=inf;
            for(int j=0;j<count;++j) if(!used[j])
            {
                const auto d=wireStart(j)-from;
                if(d.dot(d)<best) { best=d.dot(d); chosen=j; }
            }
            if(chosen<0) return false;
            used[chosen]=true;
            trial.lines[chosen]=Circuit{};
            trial.lines[chosen].port=slot;
            from=wireStart(chosen);
        }
        for(int i=0;i<count;++i)
        {
            Circuit lead=trial.lines[i];
            const bool branch=trial.branchCount(lead.port%4)>1;
            if(branch && !routing::tail(trial,lead.port)) continue;
            const int feeds=routing::tail(trial,lead.port) && unitAnchor().face!=Face::Facade?1:0;
            double best=inf;
            for(int r=0;r<(branch || fence() || wall()?1:2);++r)
            {
                routing::Strip::Search search;
                for(int f=-feeds;f<=feeds;++f)
                {
                    lead.reverse=r==1;
                    lead.feed=f;
                    const auto w=routing::path(trial,sheet,i,lead,&search,&visibility,branch);
                    if(w.valid && w.cm<best) { best=w.cm; trial.lines[i]=lead; }
                }
            }
            if(best>=inf) return false;
        }
        for(int i=0;i<count;++i) lines[i]=trial.lines[i];
        return true;
    }
    if(inputs()>4) return false;
    double cost[4][4]{};
    Circuit candidates[4][4]{};
    for(int i=0;i<count;++i)
    {
        routing::Strip::Search fromClip[2];
        for(int port=0;port<inputs();++port)
        {
            cost[i][port]=inf;
            const int feeds=unitAnchor().face==Face::Facade?0:1;
            for(int feed=-feeds;feed<=feeds;++feed)
                for(int r=0;r<(fence() || wall()?1:2);++r)
                {
                    Circuit trial{};
                    trial.port=port;
                    trial.reverse=r==1;
                    trial.feed=feed;
                    const auto w=routing::path(*this,sheet,i,trial,&fromClip[r],&visibility);
                    if(w.valid && w.cm<cost[i][port])
                    {
                        cost[i][port]=w.cm;
                        candidates[i][port]=trial;
                    }
                }
        }
    }
    // At most four inputs. Enumerate all assignments, including unused ports.
    int order[]={0,1,2,3};
    double best=inf;
    do
    {
        double total=0.;
        for(int i=0;i<count;++i) total+=cost[i][order[i]];
        if(total<best)
        {
            best=total;
            for(int i=0;i<count;++i) lines[i]=candidates[i][order[i]];
        }
    }
    while(std::next_permutation(order,order+inputs()));
    return best<inf;
}
inline double Build::optimize(bool moveUnit)
{
    const double before=layoutOK()?wireLength():-1.;
    double best=before;
    Build winner=*this;
    auto attempt=[&](Anchor at)
    {
        if(!has(at.face)) return;
        auto candidate=*this;
        candidate.mount=moveUnit?clearPlanters(at):at;
        if(!candidate.layoutOK() || !candidate.bestChannels()) return;
        const double cm=candidate.wireLength();
        if(cm>=0. && (best<0. || cm+.001<best))
        {
            best=cm;
            winner=candidate;
        }
    };
    attempt(unitAnchor());
    if(moveUnit)
    {
        // Keep the user's choice of support. Sample across it first, then
        // refine near the shortest valid placement, down to a centimetre.
        const auto f=unitAnchor().face;
        const auto area=limits(f);
        for(int i=1;i<=5;++i)
            for(int j=-4;j<=4;++j)
                attempt({f,area.lo+(area.hi-area.lo)*i/6.,j*area.side*.219});
        for(double step:{52.,22.,9.,4.,2.,1.})
        {
            const auto centerPoint=winner.unitAnchor();
            for(int x=-1;x<=1;++x)
                for(int y=-1;y<=1;++y)
                    if(x||y) attempt({f,centerPoint.u+step*x,centerPoint.v+step*y});
        }
    }
    *this=winner;
    return best<0. || before<0.?0.:std::max(0.,before-best);
}
}
