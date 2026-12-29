#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <cstdio>

// "Fläche füllen" and the roof objects that it has to avoid. The web
// planner's worked example (12 / 12 / 14 / 16) is in PlanningTests.cpp.
// Here the surface count is checked against figures worked out by hand for
// an open roof, and the handles of a chimney, a roof window and a reserved
// patch against the edges they must keep.
using namespace solar;

static Build tiledRoof(int angle,int widthStep,int depthStep,int unit=2)
{
    Build roof{Site::Tile,0,unit,4};
    HouseEditor::selectHouse(roof);
    roof.roofAngle=angle;
    roof.widthStep=widthStep;
    roof.depthStep=depthStep;
    assert(roof.dimensionsOK());
    roof.resetPose();
    return roof;
}

// Rows of one orientation each on an open rectangle, by plain enumeration:
// a rows of portrait and b rows of landscape modules.
struct Hand { int portrait,landscape,mixed,areaBound; };
static Hand byHand(const Build& roof)
{
    const auto box=roof.panelBounds(roof.site);
    const double across=2.*box.side,up=box.hi-box.lo,scale=std::cos(roof.tilt()*rad);
    const double w=roof.width(),h=roof.height(),gap=roof.gap(),rowGap=roof.rowGap();
    const int columnsP=int(std::floor((across+gap+.0001)/(w+gap)));
    const int columnsL=int(std::floor((across+gap+.0001)/(h+gap)));
    const double depthP=h*scale,depthL=w*scale;
    Hand hand{};
    for(int a=0;a<80;++a) for(int b=0;b<80;++b)
    {
        if(!(a+b)) continue;
        if(a*depthP+b*depthL+(a+b-1)*rowGap>up+.0001) break;
        const int n=a*columnsP+b*columnsL;
        if(!b) hand.portrait=std::max(hand.portrait,n);
        if(!a) hand.landscape=std::max(hand.landscape,n);
        hand.mixed=std::max(hand.mixed,n);
    }
    // No arrangement can beat the area with one joint added on two sides.
    const double smallest=std::min((w+gap)*(depthP+rowGap),(h+gap)*(depthL+rowGap));
    hand.areaBound=int(std::floor((across+gap)*(up+rowGap)/smallest));
    return hand;
}

static void openRoofs()
{
    int checked=0,above=0;
    for(int angle:{20,30,35,45})
        for(int widthStep:{-2,0,4})
            for(int depthStep:{-2,0,2})
            {
                auto roof=tiledRoof(angle,widthStep,depthStep);
                const auto hand=byHand(roof);
                int area=0;
                packing::Result preview{};
                const int placed=roof.fillSurface(area,&preview);
                // The surface count is the hand count, even beyond the forty
                // modules one installation can take.
                assert(preview.surface==hand.mixed);
                assert(hand.mixed>=hand.portrait && hand.mixed>=hand.landscape && hand.mixed<=hand.areaBound);
                assert(area==std::min(hand.mixed,roof.maxCount()) && preview.count==area);
                assert(placed>0 && placed<=area && roof.count==placed && roof.layoutOK());
                above+=hand.mixed>roof.maxCount();
                ++checked;
            }
    assert(above>0);
    std::printf("PASS: %d open roofs, surface count equals the hand count, %d of them above the limit of 40\n",checked,above);
}

static void followsTheHouse()
{
    // A wider or deeper house and a steeper roof never take fewer modules.
    int last=0;
    for(int widthStep=-4;widthStep<=8;widthStep+=2)
    {
        Build roof{Site::Tile,0,2,4};
        HouseEditor::selectHouse(roof);
        roof.widthStep=widthStep;
        if(!roof.dimensionsOK()) continue;
        roof.resetPose();
        int area=0;
        packing::Result preview{};
        roof.fillSurface(area,&preview);
        assert(preview.surface>=last);
        last=preview.surface;
    }
    int first=0;
    last=0;
    for(int angle:{15,25,35,45})
    {
        auto roof=tiledRoof(angle,0,0);
        int area=0;
        packing::Result preview{};
        roof.fillSurface(area,&preview);
        if(!first) first=preview.surface;
        assert(preview.surface>=last);
        last=preview.surface;
    }
    assert(last>first);
    std::puts("PASS: house width and roof pitch change the surface count in the right direction");
}

static bool overlaps(const Build& roof,const packing::Slot& slot,const NoPanelZone& area,double clearance)
{
    const double scale=std::cos(roof.tilt()*rad);
    const double halfU=.5*(slot.turned?roof.width():roof.height())*scale;
    const double halfV=.5*(slot.turned?roof.height():roof.width());
    return std::abs(slot.u-area.at.u)<halfU+area.halfU+clearance-.001 &&
           std::abs(slot.v-area.at.v)<halfV+area.halfV+clearance-.001;
}

static void roofObjects()
{
    auto roof=tiledRoof(30,0,0);
    int area=0;
    packing::Result open{};
    roof.fillSurface(area,&open);
    roof=tiledRoof(30,0,0);

    HouseEditor editor;
    editor.active=true;
    editor.face=Face::Roof;
    assert(editor.add(roof,Item::Chimney) && editor.roofObject(roof));
    const int stack=editor.selected;
    const HouseMap map(roof,Face::Roof);
    auto pointer=[&](int k)
    {
        const auto at=HouseEditor::handleAt(editor.rect(roof,editor.selected),k);
        return std::pair<float,float>{map.x(at.v),map.y(at.u)};
    };
    // Every handle is found under its own square, corners before edges.
    for(int k=0;k<8;++k)
    {
        const auto [x,y]=pointer(k);
        assert(roofHandle(editor,roof,map,x,y)==k);
    }
    const auto middle=editor.rect(roof,stack).at;
    assert(roofHandle(editor,roof,map,map.x(middle.v),map.y(middle.u))<0);

    // Pull the right edge out by 63 cm: 104 + 63 = 167, taken as 165.
    auto before=editor.rect(roof,stack);
    assert(editor.grab(roof,3));
    editor.drag(roof,{Face::Roof,before.at.u,before.at.v+before.halfV+63.});
    assert(editor.release(roof) && editor.handle<0);
    auto now=editor.rect(roof,stack);
    assert(roof.decor[stack].roofWidth()==165 && roof.decor[stack].roofLength()==102);
    assert(std::abs((now.at.v-now.halfV)-(before.at.v-before.halfV))<.001);
    assert(std::abs(now.at.u-before.at.u)<.001 && roof.itemOK(stack,true));

    // Pull the lower left corner inwards past the smallest size.
    before=now;
    assert(editor.grab(roof,6));
    editor.drag(roof,{Face::Roof,before.at.u+before.halfU-3.,before.at.v+before.halfV-3.});
    editor.release(roof);
    now=editor.rect(roof,stack);
    assert(roof.decor[stack].roofWidth()==Decor::minRoofSide && roof.decor[stack].roofLength()==Decor::minRoofSide);
    assert(std::abs((now.at.v+now.halfV)-(before.at.v+before.halfV))<.001);
    assert(std::abs((now.at.u+now.halfU)-(before.at.u+before.halfU))<.001);

    // Far outside the roof the size stops at the edge distance or at 5 m.
    before=now;
    assert(editor.grab(roof,2));
    editor.drag(roof,{Face::Roof,before.at.u+5000.,before.at.v+5000.});
    editor.release(roof);
    now=editor.rect(roof,stack);
    assert(roof.itemOK(stack,true));
    assert(roof.decor[stack].roofWidth()%5==0 && roof.decor[stack].roofLength()%5==0);
    assert(roof.decor[stack].roofWidth()<=Decor::maxRoofSide && roof.decor[stack].roofLength()<=Decor::maxRoofSide);
    assert(roof.decor[stack].roofWidth()>Decor::minRoofSide && roof.decor[stack].roofLength()>Decor::minRoofSide);
    assert(std::abs((now.at.v-now.halfV)-(before.at.v-before.halfV))<.001);
    assert(std::abs((now.at.u-now.halfU)-(before.at.u-before.halfU))<.001);

    // A roof window lies on the slope: its length is a true length.
    assert(editor.resizeObject(roof,0,120) && editor.resizeObject(roof,1,110));
    assert(editor.add(roof,Item::Skylight));
    const int window=editor.selected;
    before=editor.rect(roof,window);
    const double along=std::cos(roof.inclination(Face::Roof)*rad);
    assert(editor.grab(roof,1));
    editor.drag(roof,{Face::Roof,before.at.u+before.halfU+22.*along,before.at.v});
    editor.release(roof);
    now=editor.rect(roof,window);
    assert(roof.decor[window].roofLength()==160 && roof.decor[window].roofWidth()==100);
    assert(std::abs(now.halfU-80.*along)<.001);
    assert(std::abs((now.at.u-now.halfU)-(before.at.u-before.halfU))<.001);

    // A size that would run into the stack is refused and the last valid
    // size stays.
    const auto other=editor.rect(roof,stack);
    const auto kept=roof.decor[window];
    const int towards=other.at.v>now.at.v?3:7;
    assert(editor.grab(roof,towards));
    editor.drag(roof,{Face::Roof,now.at.u,other.at.v});
    editor.release(roof);
    if(std::abs(other.at.u-now.at.u)<other.halfU+now.halfU+8.)
        assert(roof.decor[window].roofWidth()==kept.roofWidth() && roof.itemOK(window,true));
    assert(roof.itemOK(window,true) && roof.itemOK(stack,true));

    // Reserved patch: same handles, 5 cm steps of true length, inside the roof.
    const auto limits=roof.zoneBounds(Face::Roof);
    roof.zone[0]={{Face::Roof,limits.lo+120.,-limits.side+90.},30.,40.};
    roof.zones=1;
    assert(roof.zonesOK());
    editor.selected=capacity;
    assert(editor.grab(roof,2));
    editor.drag(roof,{Face::Roof,limits.lo+120.+30.+41.*along,-limits.side+90.+40.+18.});
    editor.release(roof);
    const auto patch=roof.zone[0];
    const double trueLength=2.*patch.halfU/along;
    assert(std::abs(trueLength/5.-std::round(trueLength/5.))<.0001);
    assert(std::abs(2.*patch.halfV-100.)<.001 && roof.zonesOK());
    assert(std::abs((patch.at.v-patch.halfV)-(-limits.side+50.))<.001);
    assert(editor.grab(roof,7));
    editor.drag(roof,{Face::Roof,patch.at.u,-limits.side-900.});
    editor.release(roof);
    assert(roof.zonesOK() && std::abs((roof.zone[0].at.v-roof.zone[0].halfV)+limits.side)<5.001);

    // The fill keeps the 11 cm of the web planner around both objects and
    // stays off the reserved patch. Fewer modules fit than on the open roof.
    assert(editor.valid(roof));
    packing::Result preview{};
    const int placed=roof.fillSurface(area,&preview);
    assert(placed>0 && roof.layoutOK());
    assert(preview.surface<open.surface && preview.surface>=area);
    for(int i=0;i<preview.count;++i)
    {
        assert(!overlaps(roof,preview.slots[i],editor.rect(roof,stack),11.));
        assert(!overlaps(roof,preview.slots[i],editor.rect(roof,window),11.));
        assert(!overlaps(roof,preview.slots[i],roof.zone[0],0.));
    }
    std::printf("PASS: handles in 5 cm steps with a fixed opposite edge, limits and refusal; fill %d of %d (open roof %d)\n",
        placed,preview.surface,open.surface);
}

static void otherSurfaces()
{
    // A facade row and a flat roof report their own surface count.
    Build facade{Site::Wall,3,1,2};
    HouseEditor::selectHouse(facade);
    facade.resetPose();
    int area=0;
    packing::Result preview{};
    assert(facade.fillSurface(area,&preview)==4);
    assert(preview.surface>=area && preview.surface>4);
    Build flat{Site::Flat,0,2,4};
    HouseEditor::selectHouse(flat);
    flat.resetPose();
    const int placed=flat.fillSurface(area,&preview);
    assert(placed>0 && preview.surface>=area && flat.layoutOK());
    std::printf("PASS: facade %d and flat roof %d modules on the surface\n",4,preview.surface);
}

int main()
{
    openRoofs();
    followsTheHouse();
    roofObjects();
    otherSurfaces();
}
