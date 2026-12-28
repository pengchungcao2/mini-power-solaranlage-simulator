#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <set>

using namespace solar;
int main()
{
    using namespace roofhook;
    int layouts=0, contacts=0;
    for(int count:{1,2,4,8,12,20})
    for(int angle:{15,25,30,35,45})
    for(int panel:{0,1,2,3})
    for(int offset:{-9,0,9})
    {
        Game g;
        auto& b=g.cfg;
        b.site=Site::Tile;
        b.count=count;
        b.roofAngle=angle;
        b.panel=panel;
        for(int i=0;i<count;++i){ b.pose[i].up=offset; b.pose[i].across=offset; }
        g.rig.plan(b);
        g.nextPiece();
        assert(g.rig.active().type==Part::RoofHook);
        const auto h=b.house();
        const Grid grid(h);
        std::set<int> keys;
        while(g.rig.active().type==Part::RoofHook)
        {
            const auto part=g.rig.active();
            const int i=part.panel;
            const auto joint=b.fixed(i,part.slot,Step::Bolts);
            const auto seat=locate(b,i,joint.row*.25*b.panelHeight(i),b.hookPosition(i,part.slot%2?1:-1));
            const V origin=b.local(i,seat.seam,seat.trough,-railPlane);
            const double pitch=h.slope*rad;
            assert(std::abs(origin.z-h.roofZ(origin.x))<1.e-6);
            assert(std::abs((origin.x-h.left)/std::cos(pitch)-seat.row*grid.depth)<1.e-6);
            const double mid=(seat.col+.5-.5*grid.cols)*grid.spacing;
            assert(std::abs(origin.y-mid)+6.7 < .5*grid.spacing-.10);
            assert(std::abs(mid-b.center(i).y)+.5*grid.spacing<=.5*b.panelWidth(i)+1.e-6);
            assert(seat.row>=0 && seat.row<grid.rows && seat.col>=0 && seat.col<grid.cols);
            assert(keys.insert(seat.key()).second);
            if(joint.row>0)assert(seat.seam+grid.depth<=.5*b.panelHeight(i)+1.e-6);
            const double upperX=b.center(i).x+b.extent(i,{1.,0.,0.});
            const int courses=joint.row>0?1:b.flex()?2:3;
            assert(h.left+(seat.row+courses)*grid.depth*std::cos(pitch)<=upperX+1.e-6);
            assert((part.point(b)-b.local(i,seat.seam,seat.trough,-8.3)).size()<1.e-6);
            assert(g.use(true,.01,true)==Result::Ok && g.placingRoofHook());
            g.tick(seconds/2.);
            assert(std::abs(g.placement-.5)<1.e-8);
            g.tick(seconds/2.+.001);
            assert(!g.placingRoofHook());
            ++contacts;
        }
        assert(g.rig.active().type==Part::Rail);
        ++layouts;
    }
    // On the 45 degree short-panel layout the two brackets used to
    // occupy courses 12 and 13. At t=.700 the returning lower plate
    // intersected the upper arm. Cover offsets across the whole seam.
    for(int panel:{0,1,2,3})
    for(int pitch:{15,25,30,35,40,45})
    for(int offset=-34;offset<=34;++offset)
    {
        Build b;
        b.site=Site::Tile; b.panel=panel; b.count=1;
        b.roofAngle=pitch; b.pose[0].up=offset;
        const Grid grid(b.house());
        for(int side:{-1,1})
        {
            const double at=b.hookPosition(0,side),rail=.25*b.panelHeight(0);
            const auto upper=locate(b,0,rail,at),lower=locate(b,0,-rail,at);
            const double bottom=(b.center(0).x-b.house().left)/std::cos(pitch*rad)-2.*rail;
            assert(lower.row*grid.depth>=bottom-1.e-6);
            assert(upper.row-lower.row>=(b.flex()?1:2));
            // Bound the hinge, including the roll. Even in a simultaneous
            // stroke the upper shank approaches downhill by at most 21 cm.
            for(int j=0;j<=100;++j)
            {
                const double t=j/100.;
                const auto p=motion(t);
                const double pan=(lower.row+1)*grid.depth-tileGap+p.slide+2.4*std::sin(p.angle);
                const double shank=upper.row*grid.depth-
                    (b.flex()?stemHalf:6.82)-(b.flex()?0.:approach(t));
                assert(pan<shank);
            }
        }
    }
    // A cross-site extension may sit just over a centimetre from the
    // flashing. Exercise actual order validation and the animated envelope.
    for(const bool fence:{false,true})
    {
        Game g;
        auto& b=g.cfg;
        b={fence?Site::Fence:Site::Garden,fence?3:2,0,1};
        if(!fence)b.depthStep=-2;
        b.resetPose(); g.budgetCents=g.balanceCents=baseBudget; g.plan(true);
        b.customEnvironment=b.emptyLot=true; b.roofAngle=35; b.items=1;
        auto& d=b.decor[0];
        d.item=fence?Item::Skylight:Item::Chimney;
        d.at={Face::Roof,fence?1283.:832.7,0.};
        if(!fence){d.roofLengthCm=30; d.roofWidthCm=104;}
        assert(b.itemOK(0) && b.layoutOK() && g.reviewOrder() && g.approveOrder());
        g.stage=Stage::Work; g.step=Step::Finish;
        assert(g.beginUpgrade() && g.setPanelSite(Site::Tile));
        assert(g.placePanel(0,fence?1389.:920.,0.));
        const auto q=g.panelOffer(1);
        auto v=b;
        assert(q.valid() && retrofit::verifyPanel(b,q) && retrofit::panelPreview(v,q));
        const int i=q.panels;
        const auto h=v.house();
        const double a=h.slope*rad;
        const Grid grid(h);
        const double rail=.25*v.panelHeight(i);
        for(int side:{-1,1})
        {
            const double at=v.hookPosition(i,side);
            const auto lower=locate(v,i,-rail,at),upper=locate(v,i,rail,at);
            const double along=lower.row*grid.depth;
            if(fence)
            {
                const double flashing=(d.at.u-h.left)/std::cos(a)+.5*(d.roofLength()-3.);
                assert(lower.row==9 && upper.row==10 && along-flashing>20.);
                // The old laminate in a second compact row at 1292 cm
                // reaches this point in the local slope coordinate.
                const double prior=(1292.-h.left)/std::cos(a)+railPlane*std::tan(a)+2.*rail;
                assert(along+tileGap-9.>prior);
            }
            else
            {
                const double shaft=d.at.u+32.*d.roofLength()/102.;
                for(int k=0;k<=1000;++k)
                {
                    const double t=insertion+(1.-insertion)*k/1000.;
                    const double tip=h.left+(along-6.82-approach(t))*std::cos(a)-
                        (8.22+approachHeight*motion(t).drop)*std::sin(a);
                    assert(tip-shaft>13.);
                }
            }
        }
    }
    // The full-size flashing on a steep 6.50 m pitch used to cut through
    // the moving clay. Exercise the exact affected build, not only end poses.
    Build steep;
    steep.site=Site::Tile;
    steep.count=1;
    steep.panel=1;
    steep.roofAngle=45;
    steep.depthStep=1;
    const auto top=locate(steep,0,.25*steep.panelHeight(0),steep.hookPosition(0,-1));
    const auto house=steep.house();
    const double upperEdge=(top.row+1)*Grid(house).depth-tileGap;
    const double flashing=(416.-house.left)/std::cos(house.slope*rad)-68.5;
    for(int k=0;k<=1000;++k)
    {
        const double t=k/1000.;
        const auto p=motion(t);
        assert(upperEdge+p.slide+3.5*std::sin(p.angle)<flashing);
        if(t>=.30 && t<=.59)assert(p.lift>=5.99 && p.slide< -8.99 && p.angle>.95);
        if(t>=.60)assert(!p.drop && p.fix==1.);
        if(p.cap>0.)assert(!p.lift && !p.slide && !p.angle);
        if(t==0. || t==1.)assert(!p.lift && !p.slide && !p.angle);
        // Clearance to both clay edges, including the 24 degree toe.
        assert(stemHalf+.18<tileGap);
        for(int qty:{1,2,4,8})
        {
            const auto s=sequence(t,qty,true);
            assert(std::abs(s.progress*rackDuration(qty)+s.hook*seconds-
                            t*(rackDuration(qty)+seconds))<1.e-7);
            if(s.hook>0. && s.hook<1.)assert(s.progress==pickupCut(qty));
            if(s.progress>pickupCut(qty))assert(s.hook==1.);
            assert(sequence(t,qty,false).progress==t);
        }
    }
    // A roof extension above a garden system can be placed close to the
    // side of a skylight. Keep the approved plan, move only the hook seat.
    for(int panel:{0,1})
    {
        Game g;
        auto& b=g.cfg;
        b={Site::Garden,panel,1,2};
        b.resetPose();
        g.budgetCents=g.balanceCents=baseBudget;
        g.plan(true);
        b.customEnvironment=b.emptyLot=true;
        b.items=1;
        b.decor[0].item=Item::Skylight;
        b.decor[0].at={Face::Roof,973.,103.};
        assert(g.reviewOrder() && g.approveOrder());
        g.stage=Stage::Work; g.step=Step::Finish;
        assert(g.beginUpgrade() && g.setPanelSite(Site::Tile) && g.placePanel(0,900.,-5.));
        const auto order=g.panelOffer(1);
        auto extended=b;
        assert(order.valid() && retrofit::verifyPanel(b,order) && retrofit::panelPreview(extended,order));
        const Grid grid(extended.house());
        const auto& window=extended.decor[0];
        for(double sign:{-1.,1.})for(int side:{-1,1})
        {
            const auto s=locate(extended,2,sign*.25*extended.panelHeight(2),extended.hookPosition(2,side));
            assert((s.col+1.-.5*grid.cols)*grid.spacing < window.at.v-.5*(window.roofWidth()-1.));
        }
    }
    // The garden extension can pass the survey with only 1.38 cm to the
    // window. The hinge used to overlap its lower flashing by 6.40 cm.
    {
        Game g;
        auto& b=g.cfg;
        b={Site::Garden,0,1,2};
        b.resetPose(); g.budgetCents=g.balanceCents=baseBudget; g.plan(true);
        b.customEnvironment=b.emptyLot=true;
        b.items=1;
        b.decor[0].item=Item::Skylight;
        b.decor[0].at={Face::Roof,1010.,0.};
        assert(b.itemOK(0) && b.layoutOK() && g.reviewOrder() && g.approveOrder());
        g.stage=Stage::Work; g.step=Step::Finish;
        assert(g.beginUpgrade() && g.setPanelSite(Site::Tile) && g.placePanel(0,871.,0.));
        const auto order=g.panelOffer(1);
        auto v=b;
        assert(order.valid() && retrofit::verifyPanel(b,order) && retrofit::panelPreview(v,order));
        const int i=order.panels;
        const auto& window=v.decor[0];
        const auto h=v.house();
        const Grid grid(h);
        const double distance=window.at.u-v.depthOf(window)-v.center(i).x-v.extent(i,{1.,0.,0.});
        assert(h.slope==35. && distance>1.38 && distance<1.39);
        const double sill=(window.at.u-h.left)/std::cos(h.slope*rad)-.5*(window.roofLength()-3.);
        for(int side:{-1,1})
        {
            const double at=v.hookPosition(i,side),rail=.25*v.panelHeight(i);
            const auto lower=locate(v,i,-rail,at),upper=locate(v,i,rail,at);
            assert(lower.row<upper.row);
            const double hinge=(upper.row+1)*grid.depth-tileGap;
            assert(hinge+grid.depth>sill);
            for(int k=0;k<=1000;++k)
            {
                const auto p=motion(k*.001);
                assert(hinge+p.slide+3.5*std::sin(p.angle)<sill);
            }
        }
    }
    // A tall chimney can stand between a legal eye position and the
    // lifted tile. The automatic close-up must keep both in view.
    {
        Game g;
        auto& b=g.cfg;
        b={Site::Tile,0,1,1};
        b.resetPose(); g.budgetCents=g.balanceCents=baseBudget; g.plan(true);
        b.roofAngle=45; b.customEnvironment=true; b.emptyLot=true;
        b.pose[0].up=-50;
        const Piece hook{Part::RoofHook,0,0};
        const auto aim=hook.point(b)+b.upAxis(0)*10.+b.normal(0)*6.;
        const auto originalEye=aim+b.normal(0)*86.-b.upAxis(0)*51.+b.sideAxis(0)*46.;
        assert((camera(b,0,aim)-originalEye).size()<1.e-6);
        auto& obstacle=b.decor[0];
        obstacle.item=Item::Chimney; obstacle.at={Face::Roof,164.,1.}; b.items=1;
        obstacle.roofLengthCm=30; obstacle.roofWidthCm=100;
        assert(b.layoutOK() && b.itemOK(0) && g.reviewOrder() && g.approveOrder());
        const auto eye=camera(b,0,aim);
        assert(obscures(b,obstacle,aim,originalEye) && !obscures(b,obstacle,aim,eye));
        assert(std::min(eye.x,aim.x)>b.surface(obstacle.at).x+30.);
        assert((eye-aim).size()>100. && (eye-aim).size()<112.);
    }
    // A garden-to-roof upgrade uses a tighter close-up. The same guard
    // must apply even when the shipped camera would enter the chimney.
    for(int pos:{960,970})
    {
        Game g;
        auto& b=g.cfg;
        b={Site::Garden,0,1,2};
        b.resetPose(); g.budgetCents=g.balanceCents=baseBudget; g.plan(true);
        b.customEnvironment=b.emptyLot=true; b.items=1;
        auto& ob=b.decor[0];
        ob.item=Item::Chimney;
        ob.at={Face::Roof,pos==960?857.:869.,pos==960?0.:-4.};
        ob.roofLengthCm=40; ob.roofWidthCm=pos==960?100:30;
        assert(b.itemOK(0) && b.layoutOK() && g.reviewOrder() && g.approveOrder());
        g.stage=Stage::Work; g.step=Step::Finish;
        assert(g.beginUpgrade() && g.setPanelSite(Site::Tile) && g.placePanel(0,pos,0.));
        const auto order=g.panelOffer(1);
        auto v=b;
        assert(order.valid() && retrofit::verifyPanel(b,order) && retrofit::panelPreview(v,order));
        assert(g.confirmPanelPlan());
        const int i=order.panels;
        const auto seat=locate(v,i,v.fixed(i,0,Step::Bolts).row*.25*v.panelHeight(i),v.hookPosition(i,-1));
        const auto aim=v.local(i,seat.seam+14.,seat.trough,-2.);
        const auto eye=camera(v,i,aim,true);
        const auto old=aim+v.normal(i)*69.-v.upAxis(i)*44.+v.sideAxis(i)*36.;
        assert(obscures(v,ob,aim,old) && !obscures(v,ob,aim,eye));
        // RoofDetail draws a vertical shaft, a wider cap and two inclined
        // flashing plates. Check both faces of the 30 mm aluminium frame
        // against the widest cap and the highest face of the flashing.
        const auto edge=v.local(i,-v.panelHeight(i)*.5,0.,0.);
        const auto base=v.surface(ob.at);
        const double halfCap=39.*ob.roofLength()/102.;
        for(int frame=0;frame<=1000;++frame)
        {
            const double t=.001*frame;
            // A lateral view can clear the chimney by passing beside it.
            const auto offset=aim+(eye-aim)*t-v.surface(ob.at);
            assert(std::abs(offset.x)>.5*ob.roofLength() || std::abs(offset.y)>.5*ob.roofWidth());
            const auto offsetCm=descent(v,i,93.*(1.-t));
            if(offsetCm.dot(v.normal(i))<3.1)
                assert(std::abs(offsetCm.dot(v.upAxis(i)))<.01);
            for(double face:{-1.5,1.5})
            {
                const auto corner=edge+offsetCm+v.normal(i)*face-base;
                assert(corner.x>halfCap+1.);
                assert(corner.dot(v.normal(i))>6.9+1.);
            }
        }
    }
    // Existing single-module rail gains a neighbour. Its four original
    // bolts and seats must be identical before, during and after extension.
    Build original;
    original.site=Site::Tile;
    original.count=1;
    auto next=original;
    retrofit::appendSlot(next,1);
    next.pose[1].up+=(next.center(0).x-next.center(1).x)/std::cos(next.pitch()*rad);
    next.pose[1].across+=next.across(0)+original.panelGap(0)+original.panelWidth(0)-next.across(1);
    assert(next.neighbor(0,1)==1);
    Upgrade history;
    UpgradeOffer order;
    order.panel=0; order.panels=1; order.quantity=1; order.site=Site::Tile;
    history.history.push_back(order);
    const int before=retrofit::hookBatch(history,0,next.count);
    assert(before==1 && retrofit::hookBatch(history,1,next.count)==2);
    assert(next.joints(0,Step::Bolts,before)==4 && next.joints(1,Step::Bolts)==2);
    for(int j=0;j<4;++j)
        assert((original.fixed(0,j,Step::Bolts).pos-next.fixed(0,j,Step::Bolts,before).pos).size()<1.e-6);

    // Check the entire hinge trajectory against both neighbouring frames,
    // including the rolls and raised nose. Dimensions in centimetres.
    for(int k=0;k<=1000;++k)
    {
        const double t=k/1000.;
        const auto p=motion(t);
        if(t>=insertion && t<=.34){
            assert(approachHeight*p.drop-2.98>railPlane+1.5);
            assert(approach(t)+6.82<31. && approach(t)>=0.);
        }
        for(double depth:{31.,32.,33.,34.,35.})
        for(int i=0;i<=120;++i)
        for(double n:{-1.6,2.4})
        {
            const double d=(depth-2.*tileGap)*i/120.;
            const double height=-1.+p.lift+d*std::sin(p.angle)+n*std::cos(p.angle);
            const double x=depth-tileGap+p.slide-d*std::cos(p.angle)+n*std::sin(p.angle);
            if(height>=railPlane-1.5 && height<=railPlane+1.5)
                assert(x<25.+2.2 && x> -10.);
        }
    }
    std::printf("Dachhaken: %d layouts, %d seats, 1001 motion and rack samples\n",layouts,contacts);
}
