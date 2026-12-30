#include "../Source/Solarwerk/SolarModel.h"
#include "../Source/Solarwerk/SolarPhoto.h"
#include <cassert>
#include <cstdio>

using namespace solar;

static constexpr double eps=1.e-5;
static int routes=0,placements=0,neighbours=0;

void magneticPlacement()
{
    int seams=0,turns=0,rows=0;
    for(Site site:{Site::Fence,Site::Balcony,Site::Wall,Site::Garden,Site::Flat,Site::Tile})
    {
        Game g;
        auto& b=g.cfg;
        b.site=site;
        b.panel=b.fence()?3:1;
        g.plan(false);
        assert(!b.compactRows && b.gap()==(b.tile()?2.2:b.wall()?2.:12.));
        g.plan(true);
        assert(b.compactRows);
        for(int variant=0;variant<(b.balcony()?2:1);++variant)
        {
            b.wallAngle=variant?90:70;
            b.resetPose();
            const double gap=b.fence()?4.:b.tile()?2.2:variant?12.:2.;
            assert(b.layoutOK() && std::abs(b.across(1)-b.across(0)-b.width()-gap)<eps);
            const auto start=b.center(0), target=b.center(1);
            b.move(1,0.,-.1);
            assert(!b.layoutOK());
            b.move(1,6.,8.1);
            assert(b.snap(1) && b.layoutOK() && (b.center(1)-target).size()<eps);
            assert((b.center(0)-start).size()<eps && (b.neighbor(1,-1)==0)==b.tile());
            if(b.balcony()) assert(b.pose[1].up==0.);
            ++seams;
        }
        if(b.balcony() || b.fence()) continue;
        const double slope=std::cos(b.pitch()*rad);
        const double stride=b.wall()?b.height()+7.:(2.*b.halfRun()+(b.tile()?2.2*slope:5.))/slope;
        b.move(0,b.wall()?-36.:-94./slope,0.);
        b.move(1,b.pose[0].up+stride+6.,b.across(0)-b.across(1)-4.);
        assert(b.snap(1) && b.layoutOK() && std::abs(b.across(0)-b.across(1))<eps);
        assert(std::abs(b.pose[1].up-b.pose[0].up-stride)<eps);
        b.move(1,-.1,0.);
        assert(!b.layoutOK()); // preserve leg, rail and wall clearances
        ++rows;
    }

    // Both racks rotate in their own plane. A deliberate F/G join may also
    // adopt the reference rack's heading, unlike an ordinary drag.
    for(Site site:{Site::Flat,Site::Garden})
        for(int angle=0;angle<360;angle+=15)
        {
            Build b{site,1,0,2};
            b.compactRows=true;
            b.pose[0].yaw=b.pose[1].yaw=angle;
            const V mid{305.,0.,0.};
            const V half=b.sideAxis(0)*((b.width()+2.)*.5);
            const V a=mid-half,z=mid+half;
            b.move(0,a.x-b.center(0).x,a.y-b.across(0));
            b.move(1,z.x-b.center(1).x-7.,z.y-b.across(1)+6.);
            assert(b.snap(1) && b.layoutOK() && b.angle(1)==angle);
            assert(std::abs(b.center(1).x-z.x)+std::abs(b.across(1)-z.y)<eps);
            b.pose[1].yaw=(angle+180)%360;
            b.move(1,2.,-3.);
            assert(b.snap(1) && b.layoutOK() && b.angle(1)==(angle+180)%360);
            b.turn(1,1);
            assert(!b.snap(1) && b.angle(1)!=angle);
            assert(b.snap(1,1) && b.layoutOK() && b.angle(1)==angle);
            ++turns;
        }

    // The most recent pointer delta must not start from the snapped centre.
    Game g;
    auto& b=g.cfg;
    b.site=Site::Flat;
    b.panel=1;
    g.plan(true);
    g.snapshot();
    PanelMotion drag;
    for(int k=0;k<150;++k) assert(!drag.advance(b,1,0.,.1,false) && drag.snapped);
    assert(drag.advance(b,1,0.,.1,false) && !drag.snapped && std::abs(b.pose[1].across-15.1)<eps);
    assert(drag.advance(b,1,0.,-4.,false) && drag.snapped);
    assert(drag.advance(b,1,0.,.2,true) && !drag.snapped && std::abs(b.pose[1].across-.2)<eps);
    assert(!drag.advance(b,1,0.,-.3,true) && drag.blocked && b.layoutOK());
    assert(!drag.advance(b,1,0.,0.,false) && std::abs(b.pose[1].across-.2)<eps);
    g.undo();
    assert(b.compactRows && b.pose[1].across==0.);
    assert(g.reviewOrder() && g.reviseOrder());
    b.move(1,4.,51.);
    assert(b.snap(1) && std::abs(b.pose[1].up)<eps && std::abs(b.pose[1].across-51.)<eps);
    b.move(1,5.1,0.);
    assert(!b.snap(1) && std::abs(b.pose[1].up-5.1)<eps);
    b.resetPose();

    // A valid free position next to a blocked snap stays untouched.
    b.move(1,-10.,0.);
    b.items=1;
    b.decor[0]={Item::Chimney,{Face::Roof,403.,b.across(1)}};
    assert(b.layoutOK() && !b.snap(1));
    drag={};
    assert(!drag.advance(b,1,8.,0.,false) && drag.blocked && b.pose[1].up==-10.);
    b.items=0;
    b.mount={Face::Roof,374.,b.across(1)};
    assert(b.layoutOK() && !b.snap(1));
    b.mount={};
    assert(b.snap(1) && b.layoutOK());
    drag={};
    assert(!drag.advance(b,1,0.,360.,false) && drag.blocked && b.layoutOK());

    // Two valid seams are in reach. Choose the closer one even if it is
    // encountered last. A rejected candidate must leave no pose changes.
    Build wall{Site::Wall,0,1,3};
    wall.compactRows=true;
    wall.move(2,0.,10.);
    wall.move(1,0.,7.);
    assert(wall.snap(1) && std::abs(wall.across(1)-10.)<eps);
    assert(!wall.snap(-1) && !wall.snap(wall.count));

    // A last-row slot and a first-row slot do not share an offset origin.
    Build tile{Site::Tile,1,8,11};
    tile.compactRows=true;
    assert(std::abs(tile.across(10)-tile.across(0))<eps);
    tile.move(0,(tile.center(10).x-tile.center(0).x)/std::cos(tile.pitch()*rad)+6.,
                tile.across(10)-tile.across(0)+tile.width()+tile.gap()+4.);
    assert(tile.snap(0,1) && tile.neighbor(0,-1)==10 && tile.layoutOK());
    for(Site site:{Site::Tile,Site::Flat})
    {
        Build array{site,2,11,40};
        array.compactRows=true;
        array.roofAngle=45;
        assert(array.layoutOK());
        const auto pitch=array.pitch()*rad;
        const double stride=array.center(array.cols()).x-array.center(0).x;
        if(array.tile()) assert(std::abs(stride/std::cos(pitch)-array.height()-2.2)<eps);
        else assert(std::abs(stride-2.*array.halfRun()-5.)<eps);
        if(array.tile())
        {
            // Moving away from the last shared clamp leaves a diagonal
            // neighbour. Stay clear of its rails until the next row.
            PanelMotion motion;
            const double pitchStep=stride/std::cos(pitch);
            const auto cornerBefore=array.center(39);
            for(int j=0;j<23;++j) motion.advance(array,39,(pitchStep-9.)/23.,0.,false);
            assert(motion.snapped && array.layoutOK() && array.rowSize(39)==1);
            assert(std::abs((array.center(39)-cornerBefore).size()-pitchStep)<eps);
            motion={};
            for(int j=0;j<23;++j) motion.advance(array,39,-(pitchStep-7.)/23.,0.,false);
            assert(motion.snapped && array.layoutOK() && array.rowSize(39)==10);
            assert((array.center(39)-cornerBefore).size()<eps);
        }
        const auto corner=array.center(39)-array.center(0);
        const double up=corner.x/std::cos(array.pitch()*rad);
        array.move(39,-up,-corner.y);
        array.move(0,up+3.,corner.y-4.);
        assert(array.snap(0) && array.layoutOK() && array.wireLength()>0.);
        assert((array.center(0)-array.center(39)-corner).size()<eps);
        if(array.tile()) assert(array.neighbor(0,-1)==38 && array.rowSize(0)==10);
    }
    std::printf("PASS: %d edge gaps, %d row joins, %d rack angles, 1 mm release steps, Shift, obstacles, undo and 40-panel swaps\n",
                seams,rows,turns);
}

void verifyLead(const Build& b,int i)
{
    const auto w=b.route(i);
    if(!w.valid)
    {
        const auto a=b.unitAnchor();
        std::fprintf(stderr,"broken wire: site=%d face=%d u=%g v=%g panel=%d\n",int(b.site),int(a.face),a.u,a.v,i);
    }
    assert(w.valid && w.size>=3);
    assert((b.wireStart(i)-w.points[0]).size()<eps);
    assert((b.wireFinish(i)-w.points[w.size-1]).size()<eps);
    double length=0.;
    for(int k=1;k<w.size;++k)
    {
        const double segment=(w.points[k]-w.points[k-1]).size();
        assert(segment>0. && std::isfinite(segment));
        length+=segment;
    }
    assert(std::abs(w.cm-length)<eps && w.cm+eps>=(w.points[w.size-1]-w.points[0]).size());
    if(!b.fence() && !b.wall()) assert(w.rail==2);
    ++routes;
}

void surfaces()
{
    for(int scene=0;scene<levelCount;++scene)
        for(int unit=0;unit<4;++unit)
            for(int angle:{20,35,45})
            {
                Build b{Site(scene),1,unit,unit && scene?4:2};
                b.count=std::min(b.count,b.maxCount());
                b.roofAngle=angle;
                b.emptyLot=true;
                assert(b.layoutOK());
                for(int i=0;i<b.count;++i) verifyLead(b,i);
                for(Face f:{Face::Ground,Face::Terrace,Face::Facade,Face::Roof,Face::Rear})
                {
                    if(!b.has(f)) continue;
                    const auto area=b.limits(f);
                    // A marker on the bottom edge of the facade must still
                    // resolve to the wall, above the 3 cm lawn/terrace run.
                    const routing::Strip strip(b);
                    for(double u:{area.lo,area.hi})
                    {
                        // Keep this surface round trip outside the 12 cm
                        // window margin (the centre bay ends at 83.5).
                        const Anchor boundary{f,u,84.};
                        b.lines[0].via[0]=boundary;
                        assert((strip.point(strip.pin(boundary))-b.bendPoint(0,0)).size()<eps);
                    }
                    int validOnFace=0;
                    for(double t:{.125,.36,.5,.75,.9})
                    {
                        for(double v:{-.87,-.46,-.2,0.,.42,.89})
                        {
                            const Anchor target{f,area.lo+(area.hi-area.lo)*t,area.side*v};
                            Anchor hit;
                            const V n=b.out(f);
                            assert(b.pickSurface(b.surface(target)+n*200.,n*(-1.),hit));
                            assert(f==hit.face && (b.surface(hit)-b.surface(target)).size()<eps);
                            b.mount=hit;
                            if(!b.layoutOK()) continue;
                            const auto x=b.unitAt(1.,0.,0.)-b.unitPos();
                            const auto z=b.unitAt(0.,0.,1.)-b.unitPos();
                            assert(std::abs(x.size()-1.)+std::abs(z.size()-1.)+std::abs(x.dot(z))<eps);
                            if(f==Face::Facade)
                                assert((b.unitAt(24.5,0.,35.)-b.surface(hit)).size()<eps);
                            else
                            {
                                assert((z-n).size()<eps);
                                const double separation=(b.unitPos()-b.surface(hit)).dot(n);
                                assert(separation>=0. && separation<1.6);
                                for(double side:{-1.,1.})
                                    assert(std::abs((b.unitAt(24.*side,-45.,0.)-b.surface(hit)).dot(n)-separation)<eps);
                            }
                            for(int i=0;i<b.count;++i) verifyLead(b,i);
                            ++validOnFace; ++placements;
                        }
                    }
                    assert(validOnFace>0);
                    b.mount={f,area.hi,area.side};
                    assert(!b.layoutOK());
                    if(!b.park()) assert(b.switchSurface(1) && b.layoutOK() && b.mount.face!=f);
                }
            }
}

void neighbourhood()
{
    for(int s=0;s<levelCount;++s)
    {
        Game g;
        g.cfg.site=Site(s);
        g.start(true);
        assert(g.cfg.emptyLot && !g.cfg.items);
        if(g.cfg.roof())
        {
            g.step=Step::Climb;
            g.climb(rungCount);
        }
        assert(g.editing);
        auto& b=g.cfg;
        for(Item item:{Item::Maple,Item::Fir,Item::House,Item::Skylight,Item::Chimney})
        {
            const int index=b.addItem(item);
            if(b.park() && (item==Item::Skylight || item==Item::Chimney))
            {
                assert(index<0);
                continue;
            }
            assert(index>=0 && b.layoutOK());
            assert(b.wireLength()>0.);
            ++neighbours;
        }
        g.snapshot();
        const int before=b.items;
        b.removeItem(1);
        assert(b.items==before-1);
        g.undo();
        assert(b.items==before && b.decor[1].item==Item::Fir);
        b.decor[0].at=b.decor[1].at;
        assert(!b.layoutOK() && !g.commit(true));
        assert(g.commit(false) && !g.cfg.items);
        g.start(false);
        assert(!b.emptyLot && !b.items && !g.editing);
    }
    Build roof{Site::Tile,1,1,4};
    assert(roof.hitsRoofObject(494.,524.,1.,1.));
    roof.emptyLot=true;
    assert(!roof.hitsRoofObject(494.,524.,1.,1.));
    const auto i=roof.addItem(Item::Skylight);
    assert(i==0 && roof.layoutOK());
    roof.decor[i].at={Face::Roof,roof.center(0).x,roof.center(0).y};
    assert(!roof.layoutOK());
    roof.decor[i].at=roof.unitAnchor();
    assert(!roof.layoutOK());
    roof.decor[i].at={Face::Roof,494.,524.};
    assert(roof.layoutOK() && !roof.canWalk(494.,524.,true,true));
    roof.roofAngle=45;
    for(auto face:{Face::Roof,Face::Rear})
    {
        const double x=face==Face::Roof?258.:955.,up=face==Face::Roof?1.:-1.;
        roof.decor[i]={Item::Chimney,{face,x,380.}};
        roof.mount={face,x+77.*up,380.};
        assert(!roof.hitsRoofObject(roof.mount.u,roof.mount.v,33.*std::cos(45.*rad),51.));
        assert(!roof.layoutOK()); // stand fits, tilted case would intersect the chimney
        roof.mount.u=x+114.*up;
        assert(roof.layoutOK());
        roof.mount.u=x+77.*up;
        roof.optimize(false);
        assert(!roof.layoutOK() && roof.mount.u==x+77.*up);
        roof.optimize(true);
        assert(roof.layoutOK() && roof.mount.face==face && roof.wireLength()>0.);
    }
    Build terrace{Site::Balcony,1,3,2};
    terrace.mount={Face::Facade,455.,0.};
    assert(!terrace.layoutOK());
    terrace.mount={Face::Facade,455.,152.5};
    assert(terrace.layoutOK());
    terrace.mount={Face::Terrace,310.,0.};
    assert(!terrace.layoutOK());
    terrace.mount={Face::Terrace,122.,-153.};
    assert(terrace.layoutOK());
}

void unfolding()
{
    Build b{Site::Tile,1,2,2};
    b.emptyLot=true;
    const auto h=b.house();
    const routing::Strip sheet(b);
    const auto left=sheet.pin({Face::Roof,430.,-63.});
    const auto right=sheet.pin({Face::Rear,845.,114.});
    Wire wire;
    wire.add(sheet.point(left));
    assert(sheet.connect(wire,left,right));
    assert(wire.size==6 && std::abs(wire.points[2].x-h.ridge()+6.)<eps);
    assert(std::abs(wire.points[2].z-h.roofZ(h.ridge())-9.)<eps);
    const double gap=3./std::cos(b.pitch()*rad);
    const double cap=2.*std::hypot(6.,12.*std::tan(b.pitch()*rad)+9.-gap)+12.;
    assert(std::abs(wire.cm-std::hypot((845.-430.-24.)/std::cos(b.pitch()*rad)+cap,177.))<eps);
    const auto lawn=sheet.pin({Face::Ground,-355.,120.});
    wire=Wire{};
    wire.add(sheet.point(right));
    assert(sheet.connect(wire,right,lawn) && wire.size>=7);
    // The descent is plumb all the way from the front eave. Only the
    // remaining section on the lawn may take the diagonal to the stand.
    const auto foot=sheet.pin({Face::Facade,3.,right.y});
    assert((wire.points[wire.size-2]-sheet.point(foot)).size()<eps);
    assert(std::abs(wire.cm-right.distance(foot)-foot.distance(lawn))<eps);
    const auto faceLeft=sheet.pin({Face::Facade,143.,-139.});
    const auto faceRight=sheet.pin({Face::Facade,143.,146.});
    wire=Wire{};
    wire.add(sheet.point(faceLeft));
    assert(!sheet.visible(faceLeft,faceRight));
    assert(sheet.connect(wire,faceLeft,faceRight) && wire.cm>faceLeft.distance(faceRight)+20.);
    assert(!sheet.connect(wire,faceLeft,sheet.pin({Face::Facade,150.,0.})));

    b.items=1;
    b.decor[0]={Item::Chimney,{Face::Roof,390.,315.}};
    b.mount={Face::Rear,963.,360.};
    assert(b.layoutOK());
    const routing::Strip reroute(b);
    const auto start=reroute.pin({Face::Roof,130.,315.});
    const auto end=reroute.pin({Face::Roof,570.,315.});
    assert(!reroute.visible(start,end));
    wire=Wire{}; wire.add(reroute.point(start));
    assert(reroute.connect(wire,start,end) && wire.size==4);
    assert(std::abs(wire.points[1].y-315.)>=55.-eps && std::abs(wire.points[2].y-315.)>=55.-eps);
    b.addBend(0);
    b.lines[0].via[0]={Face::Roof,390.,315.};
    assert(!b.route(0).valid && b.wireLength()<0.);
    b.eraseBend(0,0);
    b.addBend(0); b.addBend(0); b.addBend(0);
    b.lines[0].via[0]={Face::Roof,274.,-283.};
    b.lines[0].via[1]={Face::Facade,263.,-185.};
    b.lines[0].via[2]={Face::Ground,-106.,150.};
    verifyLead(b,0);
    const auto w=b.route(0);
    for(int k=0;k<3;++k)
    {
        bool seen=false;
        for(int j=0;j<w.size;++j) if((w.points[j]-b.bendPoint(0,k)).size()<eps) seen=true;
        assert(seen);
    }
    b.eraseBend(0,1);
    assert(b.lines[0].bends==2 && b.lines[0].via[1].face==Face::Ground);
}

void optimization()
{
    for(int scene=0;scene<levelCount;++scene)
    {
        Build b{Site(scene),1,scene?2:0,scene?4:2};
        b.count=std::min(b.count,b.maxCount());
        b.emptyLot=true;
        b.addBend(0);
        b.lines[0].via[0]={Face::Ground,-615.,606.};
        b.switchPort(0,1);
        const auto before=b.wireLength();
        const auto at=b.unitPos();
        const auto saved=b.optimize(false);
        const auto after=b.wireLength();
        assert(after>0. && saved>1. && std::abs(before-after-saved)<eps);
        assert((at-b.unitPos()).size()<eps && b.lines[0].bends==0);
        assert(b.optimize(false)==0.);
        const auto face=b.unitAnchor().face;
        b.optimize(true);
        assert(b.unitAnchor().face==face && b.layoutOK() && b.wireLength()<=after+eps);
        int mask=0;
        for(int i=0;i<b.count;++i)
        {
            const int port=b.lines[i].port;
            assert(port>=0 && port<b.inputs() && !(mask&(1<<port)));
            mask|=1<<port;
            verifyLead(b,i);
        }
    }
    Game g;
    g.cfg=Build{Site::Balcony,1,2,2};
    g.start(true);
    g.step=Step::Battery;
    g.cfg.mount={Face::Facade,455.,152.};
    assert(g.commit(true) && g.mountView());
    assert(g.use(true,.01,true)==Result::Ok && g.step==Step::Unit && g.mountView());
    assert(g.use(true,.01,true)==Result::Ok && g.linkView());
    for(int k=0;k<2;++k) assert(g.use(true,.01,true)==Result::Ok);
    for(int k=0;k<2;++k)
    {
        assert(g.mountView() && g.links==2 && !g.batchable() && !g.crew());
        const int port=g.leadPort(g.socketLead());
        assert(!g.portSeated(port) && g.use(true,.01,false)==Result::Inactive);
        assert(g.use(true,.01,true)==Result::Ok && g.plugging());
        g.tick(.38);
        assert(g.plugTravel()>0. && g.plugTravel()<1. && !g.meterPending());
        assert(g.use(true,.01,true)==Result::Inactive && !g.crew());
        g.tick(.55);
        assert(g.portSeated(port) && !g.plugging());
    }
    assert(g.step==Step::Check && g.links==g.routeCount());
    assert(g.acView() && !g.operateAC(.1,{485.,405.,true,true,true}));
    assert(!g.operateAC(.1,{935.,405.,true,false,false}));
    for(int frame=0;frame<60 && !g.live();++frame) g.operateAC(.05,{});
    assert(g.ac.tested() && g.phone && g.live());
    assert(g.reply(g.requiredReply())==Result::Ok && g.finished());
    g.phone=false;
    g.beginLayout();
    assert(g.cfg.addItem(Item::Maple)>=0 && g.commit(true));
    assert(g.finished() && g.links==g.routeCount());
    g.beginLayout();
    g.cfg.move(g.cfg.count,10.,0.);
    assert(g.commit(true) && g.step==Step::Link && !g.links && !g.seatedPorts);
}

void denseRoof()
{
    Build b{Site::Tile,1,2,4};
    b.emptyLot=true;
    const auto first=b.wireLength();
    b.optimize(false);
    const auto fixed=b.wireLength();
    b.optimize(true);
    const auto moved=b.wireLength();
    assert(first>fixed && fixed>moved && b.layoutOK() && b.unitAnchor().face==Face::Roof);
    std::printf("AIKO x4, 30 degrees: %.2f m, fixed mount %.2f m, same surface %.2f m\n",
        first*.01,fixed*.01,moved*.01);
    b.resetPose();
    for(int k=0;k<buildPlanCapacity;++k) assert(b.addItem(k%2?Item::Skylight:Item::Chimney)>=0);
    assert(b.addItem(Item::Maple)<0);
    assert(b.seedEnvironment());
    for(int k=buildPlanCapacity;k<capacity;++k) assert(b.addItem(Item::Maple)>=0);
    assert(b.items==capacity && b.addItem(Item::Fir)<0 && b.spec().shadows.items==capacity);
    b.mount={Face::Rear,b.limits(Face::Rear).lo+82.,-78.};
    assert(b.layoutOK());
    const routing::Strip sheet(b);
    routing::Strip::Visibility visibility;
    for(int i=0;i<4;++i)
    {
        routing::Strip::Search origins[2];
        for(int port=0;port<4;++port)
            for(int side=0;side<2;++side)
                for(int direction=-1;direction<=1;++direction)
                {
                    Circuit lead{};
                    lead.port=port;
                    lead.reverse=side==1;
                    lead.feed=direction;
                    const auto uncached=routing::path(b,sheet,i,lead);
                    const auto cached=routing::path(b,sheet,i,lead,&origins[side],&visibility);
                    assert(uncached.valid && cached.valid && std::abs(uncached.cm-cached.cm)<eps);
                }
    }
}

void indoorStrings()
{
    Build b{Site::Tile,2,15,40};
    b.resetPose();
    b.homeStyle=0;
    b.mount={Face::EG,b.house().front+355.,0.};
    assert(b.layoutOK() && b.wireLength()>0.);
    auto& line=b.lines[39];
    line.bends=1;
    line.via[0]={Face::EG,b.house().front+130.,115.};
    verifyLead(b,39);
    line.via[0].face=Face::OG;
    assert(!b.route(39).valid);
    line.via[0].face=Face::EG;
    line.bends=2;
    line.via[1]={Face::Roof,150.,0.};
    assert(!b.route(39).valid);
    line.bends=0;
    line.port=0;
    assert(!quote(b,baseBudget).valid());
    line.port=39;
    b.switchPort(39,1);
    assert(b.lines[0].port==39 && line.port==0);
    const double length=b.wireLength();
    const double saved=b.optimize(false);
    assert(length>0. && saved>=0. && std::abs(length-saved-b.wireLength())<eps);
    assert(quote(b,baseBudget).valid());
    for(int i=0;i<b.count;++i) verifyLead(b,i);
}

void photos()
{
    using photo::View;
    Game g;
    const auto reference=photo::camera(View::House);
    double length=0.;
    for(int i=0;i<int(View::Count);++i)
    {
        const auto v=View(i);
        const auto camera=photo::camera(v);
        assert(photo::arrange(g,v) && g.freePlay && g.live());
        const auto& b=g.cfg;
        assert(b.emptyLot && b.layoutOK() && b.wireLength()>0.);
        assert((v==View::Empty)==(b.items==0));
        assert(b.panel==1 && g.linkedMask==(1ULL<<b.count)-1);
        assert((v==View::Plan)==(g.editing && g.wiring));
        assert((v==View::Dusk)==g.finished());
        if(g.finished()) assert(!g.review.running && g.review.sun().up<0.);
        if(v==View::Empty) length=b.wireLength();
        if(v==View::Roof) assert(b.unitAnchor().face==Face::Roof);
        else if(v==View::Balcony) assert(b.unitAnchor().face==Face::Facade);
        else assert(b.unitAnchor().face==Face::Ground && std::abs(b.wireLength()-length)<eps);
        if(v==View::Empty || v==View::Dusk)
            assert((camera.eye-reference.eye).size()+(camera.aim-reference.aim).size()<eps &&
                   camera.horizontalFov==reference.horizontalFov);
    }
    assert(!photo::arrange(g,View::Count));
    std::puts("PASS: seven photo presets, valid placements, shared camera and paused dusk");
}

int main()
{
    magneticPlacement();
    surfaces();
    neighbourhood();
    unfolding();
    optimization();
    denseRoof();
    indoorStrings();
    photos();
    std::printf("PASS: %d mount placements, %d 3D routes, %d scene additions across seven sites\n",placements,routes,neighbours);
    std::puts("PASS: roof folds, window and chimney detours, manual pins, channel assignment and placement refinement");
}
