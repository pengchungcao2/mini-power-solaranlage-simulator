#include "../Source/Solarwerk/SolarPhoto.h"
#include <cassert>
#include <cstdio>

using namespace solar;
static int sizes=0;
static bool near(double a,double b) { return std::abs(a-b)<.00001; }

static void buildings()
{
    constexpr double widths[]={970.,1392.,1290.,970.,1220.,1220.};
    constexpr double depths[]={750.,742.,630.,750.,1190.,1250.};
    for(int site=0;site<int(Site::Park);++site)
    {
        Build b;
        b.assignJob(site);
        b.unit=b.fence()?0:2;
        b.panel=b.fence()?3:1;
        const auto initial=b.house();
        const auto panel=b.center(0),battery=b.unitPos();
        const auto front=b.surface({Face::Facade,121.,-288.});
        assert(near(initial.halfWidth*2.,widths[site]));
        assert(near(initial.back-initial.front,depths[site]));
        Opening old[8];
        const int n=b.openings(old);
        for(int w=b.minWidthStep();w<=Build::maxWidthStep;++w)
            for(int d=b.minDepthStep();d<=Build::maxDepthStep;++d)
            {
                assert(b.resizeHouse(w,d));
                const auto h=b.house();
                if(b.balcony())
                {
                    // Resizing the block cannot give a tenant extra rail.
                    const auto terrace=b.limits(Face::Terrace);
                    assert(near(h.front,180.) && near(terrace.side*2.,420.));
                    assert(b.maxCount()==2 && b.panelSide()<terrace.side);
                }
                assert(near(h.front,initial.front) && near(h.left,initial.left));
                assert(near(h.back-h.front,depths[site]+d*20.));
                assert(near(h.halfWidth*2.,widths[site]+w*20.));
                assert(near(h.right,initial.right+d*20.));
                assert(near(h.ridge(),initial.ridge()+d*10.));
                assert(near(b.twinY(),2.*h.halfWidth+(b.roof()?4.:8.)));
                assert(near((front-b.surface({Face::Facade,121.,-288.})).size(),0.));
                assert(near((panel-b.center(0)).size(),0.) && near((battery-b.unitPos()).size(),0.));
                assert(b.layoutOK() && b.wireLength()>0.);
                Opening panes[8];
                assert(b.openings(panes)==n);
                for(int k=0;k<n;++k)
                {
                    const auto& a=panes[k];
                    assert(a.y==old[k].y && a.z==old[k].z && a.width==old[k].width && a.height==old[k].height);
                    assert(std::abs(a.y)+a.halfWidth()<=h.halfWidth);
                }
                const auto face=b.has(Face::Roof)?Face::Roof:Face::Terrace;
                const auto ceiling=b.limits(face);
                const Anchor anchor{face,ceiling.hi-1.,ceiling.side-2.};
                const auto point=b.surface(anchor);
                Anchor pick;
                assert(b.pickSurface(point+V{0.,0.,500.},{0.,0.,-1.},pick,face));
                assert(near(pick.u,anchor.u) && near(pick.v,anchor.v));
                assert(!b.pickSurface({point.x,ceiling.side+1.,point.z+500.},{0.,0.,-1.},pick,face));
                assert(h.halfWidth>420. && (b.wall() || h.back-h.front>=680.));
                RoomDevice fridge(0,livingFloor(b));
                assert(roomFits(b,nullptr,0,0,fridge));
                if(b.roof())
                {
                    assert(b.guardX()<b.roofRun() && near(b.deck(b.guardX()),h.roofZ(b.guardX())));
                    assert(b.canWalk(b.guardX()-19.,0.,true,false));
                    assert(!b.canWalk(b.guardX(),0.,true,false));
                    assert(!b.canWalk(200.,h.halfWidth+1.,true,false));
                }
                ++sizes;
            }
        assert(!b.resizeHouse(Build::maxWidthStep+1,0) && !b.resizeHouse(0,b.minDepthStep()-1));
        assert(b.widthStep==Build::maxWidthStep && b.depthStep==Build::maxDepthStep);
        b.resetPose();
        assert(b.widthStep==Build::maxWidthStep && b.depthStep==Build::maxDepthStep);
        b.dwelling(2);
        assert(!b.widthStep && !b.depthStep && b.resizeHouse(3,4));
        b.assignJob(site);
        assert(!b.widthStep && !b.depthStep);
    }
    Build park{Site::Park};
    assert(!park.resizeHouse(1,1) && park.house().halfWidth==0.);
}

static void retainedObjects()
{
    Build b{Site::Tile,1,2,2};
    b.mount={Face::Roof,550.,300.};
    assert(b.layoutOK() && !b.resizeHouse(0,-4)); // a shorter roof would bring the guard into the stand
    b.mount={Face::Rear,740.,-220.};
    assert(b.layoutOK() && b.wireLength()>0.);
    assert(!b.resizeHouse(4,15) && !b.widthStep && !b.depthStep);
    b.mount={Face::Rear,955.,-220.};
    b.lines[0].bends=1;
    b.lines[0].via[0]={Face::Rear,695.,-150.};
    assert(b.layoutOK() && b.wireLength()>0.);
    assert(!b.resizeHouse(0,15) && b.lines[0].via[0].u==695.);
    b.resetPose();
    b.items=1;
    b.decor[0]={Item::Skylight,{Face::Rear,750.,230.}};
    assert(b.layoutOK() && !b.resizeHouse(12,15));
    b.resetPose();
    assert(b.resizeHouse(12,15));
    b.move(1,(465.-b.center(1).x)/std::cos(b.pitch()*rad),480.-b.across(1));
    assert(!b.layoutOK()); // the built-in chimney now lies inside the enlarged workspace
    b.emptyLot=true;
    assert(b.layoutOK() && !b.resizeHouse(0,0) && b.widthStep==12);
    b.resetPose();
    b.mount={Face::Facade,154.,-277.};
    assert(!b.unitOK());
    b.mount={Face::EG,b.house().front+440.,0.};
    assert(b.unitOK() && b.resizeHouse(0,0) && b.mount.face==Face::EG);

    Build yard{Site::Garden};
    yard.items=1;
    yard.decor[0]={Item::Maple,{Face::Ground,1740.,0.}};
    assert(yard.layoutOK() && !yard.resizeHouse(0,15));
    yard.homeStyle=2;
    yard.decor[0].at={Face::Ground,1000.,1730.};
    assert(yard.layoutOK() && !yard.resizeHouse(12,0));
    for(auto site:{Site::Tile,Site::Flat})
    {
        Build large{site,0,11,40};
        large.compactRows=true;
        assert(large.resizeHouse(12,15));
        assert(large.layoutOK() && large.wireLength()>0.);
        assert(near(large.guardX(),large.roofRun()-7.));
        if(large.tile()) assert(!large.resizeHouse(-2,0)); // ten columns no longer fit
    }
}

static void gardenBedClearance()
{
    for(auto site:{Site::Garden,Site::Wall})
    {
        Build b{site,0,2,2};
        b.resetPose();
        assert(b.hasPlanters());
        for(double y:{-488.,144.,460.})
        {
            // Both the mouse and the movement keys use the same clamp.
            b.mount=b.unitInsideFloor({Face::Ground,-495.,y});
            assert(b.mount.u==-610. && b.mount.v==y && b.unitOK());
            b.move(b.count,1.,0.);
            assert(b.mount.u==-610. && b.showPlanter(y));
            const auto across=b.unitInsideFloor({Face::Ground,-414.,y});
            assert(across.u==-380. && across.v==y);
            // A forced cable crossing from the right to the left of the
            // timber frame must actually pass around the physical obstacle.
            b.mount={Face::Ground,-680.,y};
            const routing::Strip strip(b);
            const auto start=strip.pin({Face::Ground,-340.,y});
            const auto end=strip.pin({Face::Ground,-640.,y});
            assert(!strip.visible(start,end));
            Wire w;
            w.add(strip.point(start));
            assert(strip.connect(w,start,end) && w.valid && w.size>=4 && w.cm>300.);
            const routing::Rect timber{-577.,-413.,y-114.5,y+114.5};
            for(int i=1;i<w.size;++i)
                assert(!timber.cuts({w.points[i-1].x,w.points[i-1].y},{w.points[i].x,w.points[i].y}));
            // Preserve explicit pins and prior saved equipment. Only the
            // corresponding decorative bed yields, then returns on undo.
            assert(b.insertBend(0,{Face::Ground,-495.,y})==0);
            assert(!b.showPlanter(y) && b.route(0).valid && b.lines[0].via[0].u==-495.);
            b.eraseBend(0,0);
            assert(b.showPlanter(y));
            b.mount={Face::Ground,-495.,y};
            assert(!b.showPlanter(y) && b.unitOK() && b.unitAnchor().u==-495.);
        }
        const auto lane=b.unitInsideFloor({Face::Ground,-495.,-172.});
        assert(lane.u==-495. && lane.v==-172.);
        // The narrow gap between the last two beds cannot fit this stand.
        const auto tight=b.unitInsideFloor({Face::Ground,-495.,302.});
        assert(tight.u==-610. && tight.v==302.);
        assert(b.unitInsideFloor({Face::Roof,-495.,144.}).u==-495.);
        b.emptyLot=true;
        assert(!b.hasPlanters() && b.unitInsideFloor({Face::Ground,-495.,144.}).u==-495.);
    }
    for(auto site:{Site::Fence,Site::Balcony,Site::Flat,Site::Tile,Site::Park})
    {
        const Build b{site};
        assert(!b.hasPlanters() && b.unitInsideFloor({Face::Ground,-495.,144.}).u==-495.);
    }
}

static void historyAndOrders()
{
    Game g;
    g.cfg.dwelling(0);
    assert(g.cfg.resizeHouse(3,2));
    g.plan(true);
    g.snapshot();
    assert(g.cfg.resizeHouse(7,5) && g.installationChanged());
    g.undo();
    assert(g.cfg.widthStep==3 && g.cfg.depthStep==2 && !g.installationChanged());
    g.undo();
    assert(g.cfg.widthStep==7 && g.cfg.depthStep==5 && g.reviewOrder());
    assert(g.cfg.resizeHouse(7,6) && !g.approveOrder());
    assert(g.cfg.resizeHouse(7,5) && g.approveOrder());
    for(int i=0;i<int(photo::View::Count);++i)
    {
        Game legacy;
        assert(photo::arrange(legacy,photo::View(i)));
        assert(!legacy.cfg.widthStep && !legacy.cfg.depthStep);
    }
}

static void sitePlan()
{
    for(auto site:{Site::Tile,Site::Flat,Site::Garden,Site::Wall,Site::Fence,Site::Balcony})
    {
        Game g;
        auto& b=g.cfg;
        auto& e=g.houseEdit;
        b.assignJob(int(site));
        b.panel=b.fence()?3:0;
        b.unit=b.fence()?0:1;
        b.count=b.fence()?1:b.roof()?4:2;
        e.begin(b);
        assert(e.active && b.housePlanned && e.face==b.workFace() && e.valid(b));
        const auto initial=b.house();
        const HouseMap drawing(b,e.face);
        auto a=drawing.pick(958.f,405.f);
        assert(near(drawing.x(a.v),958.) && near(drawing.y(a.u),405.));
        if(b.roof())
        {
            assert(e.add(b,Item::Chimney) && e.add(b,Item::Skylight) && e.valid(b));
            const auto glass=b.decor[1].at;
            e.start(b,glass);
            assert(e.dragging && e.selected==1);
            e.drag(b,b.decor[0].at);
            assert(!e.valid(b));
            e.drag(b,glass);
            assert(e.release(b) && e.valid(b));
            assert(e.remove(b) && b.items==1 && e.add(b,Item::Skylight));
            assert(b.spec().shadows.items==2);
            if(b.tile())
            {
                e.nextFace(b,1);
                assert(e.face==Face::Rear && e.add(b,Item::Chimney));
                e.nextFace(b,-1);
                assert(e.face==Face::Roof && b.items==3);
            }
        }
        const auto spot=b.panelAnchor(0);
        const auto shade=b.spec().shadows;
        e.drawing=true;
        e.start(b,{e.face,spot.u-15.,spot.v-20.});
        e.drag(b,{e.face,spot.u+15.,spot.v+20.});
        assert(e.release(b) && b.zones==1 && b.zonesOK() && b.blockedByZone(0));
        assert(!b.layoutOK() && shade==b.spec().shadows);
        if(b.balcony())
        {
            assert(!b.placeHousePanels());
            assert(e.remove(b) && !b.zones);
        }
        b.widthStep=1;
        b.depthStep=1;
        b.headingDeg=90;
        assert(e.valid(b));
        const int n=b.items;
        g.plan(true);
        assert(!g.houseEdit.active && b.housePlanned && b.headingDeg==90);
        assert(b.house().halfWidth==initial.halfWidth+10. && b.items==n);
        assert(b.zones==int(!b.balcony()) && b.layoutOK() && b.wireLength()>0.);
        for(int i=0;i<b.count;++i) assert(!b.blockedByZone(i));
        assert(g.reviewOrder() && g.approveOrder());
        if(!b.roof()) continue;
        const double depth=b.roofRun();
        b.unit=8;
        b.count=12;
        b.resetPose();
        assert(b.roofRun()==depth && b.items==n && b.zones==1);
        assert(b.placeHousePanels() && b.layoutOK() && b.wireLength()>0.);
        const auto add=retrofit::panelQuote(b);
        assert(add.valid());
        Build next=b;
        assert(retrofit::prepare(next,add) && !next.blockedByZone(12));
        const auto bounds=b.zoneBounds(Face::Roof);
        b.zone[0]={{Face::Roof,(bounds.hi+bounds.lo)*.5,0.},(bounds.hi-bounds.lo)*.5,bounds.side};
        assert(b.zonesOK() && !b.placeHousePanels() && !retrofit::panelQuote(b).valid());
        b.zone[0].halfU+=1.;
        assert(!b.zonesOK());
    }
    std::puts("House plan OK: 6 sites, projected edits, shadow-free exclusions, auto layout, order and retrofit");
}

static void narrowRoofHouse()
{
    for(auto site:{Site::Tile,Site::Flat}) for(int style:{0,1,2})
    {
        if(!Build::supports(style,site)) continue;
        Build b{site,0,1,4};
        b.homeStyle=style;
        assert(b.minWidthStep()==-2); // unchanged challenge and photo scenes
        HouseEditor edit;
        edit.begin(b);
        assert(b.minWidthStep()==-21);
        for(int w=-2;w>=b.minWidthStep();--w)
        {
            assert(b.resizeHouse(w,b.minDepthStep()) && b.layoutOK() && b.wireLength()>0.);
            const auto h=b.house();
            Opening panes[8];
            const int count=b.openings(panes);
            assert(count==(1+h.frontWindows())*(b.upperFloor()?2:1));
            for(int i=0;i<count;++i)
            {
                const auto& a=panes[i];
                assert(std::abs(a.y)+a.halfWidth()<h.halfWidth);
                if(i && (panes[i-1].z<300.)==(a.z<300.))
                    assert(panes[i-1].y+panes[i-1].halfWidth()<a.y-a.halfWidth());
            }
            assert(h.doorY()+95.<h.halfWidth && h.rearBay()-80.>-h.halfWidth);
            assert(b.homeOutlet().y==b.exteriorSocket().y && b.homeOutlet().y>=26.-h.halfWidth);
            assert(b.ladderSide()-58.>-h.halfWidth && b.liftSide()+36.<h.halfWidth);
            assert(b.canWalk(67.,b.ladderSide(),true,true));
            assert(b.canWalk(67.,b.liftSide(),true,true));
        }
        assert(b.house().halfWidth==400. && !b.resizeHouse(-22,0) && b.widthStep==-21);
        assert(b.design.init(b) && b.roomsFollowHouse() && b.design.roomWidth==740);
        assert(b.resizeHouse(0,0) && b.roomsFollowHouse());
        b.zone[b.zones++]={{Face::Roof,225.,510.},25.,20.};
        assert(b.zonesOK() && !b.resizeHouse(-21,0));
        assert(b.widthStep==0 && b.zone[0].at.v==510. && b.roomsFollowHouse());
    }
}

static void compactGarden()
{
    for(auto site:{Site::Tile,Site::Flat,Site::Wall,Site::Garden})
    {
        Build b{site,0,1,site==Site::Tile?4:2};
        b.homeStyle=0;
        HouseEditor edit;
        edit.begin(b);
        const auto initial=b.house();
        assert(b.resizeHouse(b.widthLimit(),b.depthLimit()));
        assert(b.house().halfWidth+45.<b.fenceSide());
        assert(b.house().right+160.<b.rearLane());
        assert(!b.resizeHouse(b.widthLimit()+1,0) && !b.resizeHouse(0,b.depthLimit()+1));
        if(b.tile()) assert(near(b.house().halfWidth*2.,1820.) && near(b.house().back-initial.front,2460.));
        assert(b.resizeHouse(0,b.minDepthStep()));
        if(b.tile()) assert(near(b.house().back-initial.front,800.));
        assert(b.resizeHouse(0,0));
        b.zone[b.zones++]={{Face::Ground,-730.,0.},10.,700.};
        assert(b.gardenCut()==0);
        for(int cut=1;cut<=b.gardenLimit();++cut)
        {
            assert(b.resizeGarden(cut));
            assert(b.layoutOK() && b.gardenCut()==cut && b.zones==2 && b.zone[0].halfV==700.);
            assert(b.unitAnchor().u>=b.gardenEdge()+30. && b.limits(Face::Ground).lo==b.gardenEdge());
            assert(near(b.house().halfWidth,initial.halfWidth) && near(b.house().back,initial.back));
        }
        assert(!b.resizeGarden(b.gardenLimit()+1));
        if(b.tile()) assert(near(b.house().front-b.gardenEdge(),275.));
        assert(b.resizeGarden(0) && b.gardenCut()==0 && b.zones==1);
        assert(b.zone[0].at.u==-730. && b.zone[0].halfV==700.);
        while(b.zones<maxZones) { b.zone[b.zones]=b.zone[0]; ++b.zones; }
        assert(!b.resizeGarden(1) && b.zones==maxZones && b.gardenCut()==0);
        b.zones=0;
        b.mount={Face::Ground,-655.,-245.};
        assert(b.layoutOK() && !b.resizeGarden(b.gardenLimit()));
        assert(b.gardenCut()==0 && b.mount.u==-655.);
        b.mount={};
        b.lines[0].port=b.inputs();
        assert(b.wireLength()<0. && !b.resizeGarden(1) && b.gardenCut()==0);
    }
    Build crowded{Site::Tile,0,11,40};
    HouseEditor editor;
    editor.begin(crowded);
    assert(!crowded.resizeHouse(0,crowded.minDepthStep()));
    assert(!crowded.depthStep && crowded.count==40);
}

int main()
{
    narrowRoofHouse();
    compactGarden();
    gardenBedClearance();
    sitePlan();
    buildings();
    retainedObjects();
    historyAndOrders();
    std::printf("Passed %d house sizes, installation conflicts, order review, undo and legacy photo scenes.\n",sizes);
}
