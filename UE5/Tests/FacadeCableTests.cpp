// Standalone MSVC regression for the facade jacket after a battery upgrade.
#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <cstdio>

namespace {
using namespace solar;
int layouts=0,lines=0,sharedLeads=0,waypoints=0;
int wallSpans=0;

// The front wall includes the eight-centimetre belt. Testing only the
// plaster plane misses a shifted corner at either end of this fold.
void checkDrop(const Build& b,const Wire& w)
{
    const auto h=b.house();
    auto attached=[&](V p){
        const double depth=h.front-p.x;
        return depth>=2.99 && depth<=11.01 && p.z<h.edgeZ-28.9;
    };
    for(int k=1;k<w.size;++k)
    {
        const auto a=w.points[k-1],z=w.points[k];
        if(!attached(a) || !attached(z)) continue;
        assert(std::abs(a.y-z.y)<1.e-6 || std::abs(a.z-z.z)<1.e-6);
        ++wallSpans;
    }
}

// Use the wall frame of SolarDevices.inl. Inflate the structural envelope
// for the jacket and the small diagonal offset of the two conductors.
bool crosses(V a,V b,V low,V high)
{
    double lo=0.,hi=1.;
    auto axis=[&](double p,double q,double first,double last) {
        first-=1.; last+=1.;
        if(std::abs(q-p)<1.e-8)return p>first && p<last;
        double t=(first-p)/(q-p),u=(last-p)/(q-p);
        if(t>u)std::swap(t,u);
        lo=std::max(lo,t);hi=std::min(hi,u);
        return lo<hi;
    };
    return axis(a.x,b.x,low.x,high.x)&&axis(a.y,b.y,low.y,high.y)&&axis(a.z,b.z,low.z,high.z);
}

void check(const Build& b,int i)
{
    const int channel=b.lines[i].port%4;
    const bool shared=b.branchCount(channel)>1;
    if(shared && i!=b.branchLead(channel))return;
    const auto paid=shared?b.trunk(channel):b.route(i);
    assert(paid.valid && paid.size>=4);
    const auto origin=b.unitPos();
    const double lift=packPitch(b.pack)*b.packs;
    auto visible=paid;
    // Same post-processing as the installed Harness. The final section
    // of an HMS or Y connection is drawn by its own flexible plug.
    for(int k=visible.size-2;k<visible.size;++k) visible.points[k].z+=lift;
    if(b.microPV())--visible.size;
    else if(shared){
        visible.points[visible.size-2]=visible.points[visible.size-1]+V{0.,0.,16.69};
        --visible.size;
        ++sharedLeads;
    }
    const auto socket=visible.points[visible.size-1];
    routing::clearSidePosts(b,visible,i,lift);
    assert(visible.valid && (visible.points[visible.size-1]-socket).size()<1.e-7);
    checkDrop(b,paid);
    checkDrop(b,visible);
    bool foundPin=false;
    for(int k=1;k<visible.size;++k)
    {
        const auto a=visible.points[k-1]-origin,z=visible.points[k]-origin;
        if(b.lines[i].bends && (visible.points[k]-b.bendPoint(i,0)).size()<1.e-6)foundPin=true;
        if(k==visible.rail)continue;
        for(double side:{-16.,16.})
        {
            assert(!crosses(a,z,{21.1,side-1.9,2.},{24.5,side+1.9,lift+(b.microPV()?54.:64.)}));
            if(b.unit==16)
                assert(!crosses(a,z,{-3.,side-1.1,lift+62.6},{22.8,side+1.1,lift+64.2}));
        }
        if(b.unit==16)
            assert(!crosses(a,z,{-16.9,-14.75,8.},{12.9,14.75,lift+56.9}));
    }
    if(b.lines[i].bends){assert(foundPin);++waypoints;}
    const auto again=shared?b.trunk(channel):b.route(i);
    assert(paid.size==again.size && paid.cm==again.cm);
    for(int k=0;k<paid.size;++k) assert((paid.points[k]-again.points[k]).size()<1.e-7);
    ++lines;
}
}

int main()
{
    using namespace solar;
    // The string run across a two-storey roof facade skirts both the
    // flower trough brackets and the horizontal belt below the windows.
    for(const double center:{-277.,279.}) for(const double sign:{-1.,1.})
    {
        Build b{Site::Tile,0,1,10};
        b.homeStyle=0;
        b.resetPose();
        assert(b.upperFloor());
        const routing::JacketClearance clearance(b);
        const auto anchor=center+53.*sign;
        const V first{12.,center+77.*sign,351.},end{12.,center-89.5*sign,252.5};
        const V low{10.5,anchor-2.5,329.05},high{15.5,anchor+2.5,352.55};
        assert(crosses(first,end,low,high));
        const auto checkTrim=[&](V a,V c){
            for(double y:{center-53.,center+53.}){
                assert(!crosses(a,c,{10.5,y-2.5,329.05},{15.5,y+2.5,352.55}));
                assert(!crosses(a,c,{-26.,y-2.5,328.5},{14.,y+2.5,331.5}));
            }
            assert(!crosses(a,c,{7.,-620.,282.},{17.,620.,295.}));
        };
        for(V target:{end,V{12.,center-77.*sign,351.},V{12.,first.y,252.5}}){
            V previous=first;
            clearance.span(first,target,[&](V a,V c){
                assert((a-previous).size()<1.e-6);
                checkTrim(a,c);previous=c;
            });
            assert((previous-target).size()<1.e-6);
            for(int pole:{-1,1})clearance.pair(first,target,{.4,.42,0.},pole,checkTrim);
        }
    }
    for(int id:{6,16})for(int count:{4,5,8,12})for(int pitch:{20,25,30,35,40,45})
    for(int stack=1;stack<=(id==6?3:2);++stack)for(double edge:{-1.,1.})for(bool pin:{false,true})
    {
        if(id==6 && count>4)continue;
        Build b{Site::Tile,0,id,count};
        b.roofAngle=pitch;
        b.resetPose();
        b.pack=id==6?4:5;
        b.packs=stack;
        if(count>4)b.groupNearby();
        const auto bounds=b.limits(Face::Facade);
        b.mount={Face::Facade,bounds.lo+40.1,edge*(bounds.side-49.1)};
        if(pin)for(int i=0;i<b.count;++i)if(b.lines[i].port<4)
            assert(b.insertBend(i,{Face::Facade,b.mount.u,b.mount.v-edge*42.1})==0);
        // The default tiled house obstructs the far right corner. A
        // rejected installation cannot be used to pass a clearance test.
        if(edge>0.){
            assert(!b.layoutOK() || b.wireLength()<0.);
            continue;
        }
        assert(b.systemOK() && b.layoutOK() && b.wireLength()>0.);
        const auto priced=b.purchasedWireLength();
        for(int i=0;i<b.count;++i)check(b,i);
        assert(priced==b.purchasedWireLength());
        ++layouts;
    }
    assert(layouts==132 && lines==528 && sharedLeads==216 && waypoints==264);
    // In the installed scene a rack correction used to add two sloping
    // spans at the posts, even when the planner showed a level turn.
    for(int id:{3,5,6,16,Sun500::id,Flow2400::id})
    for(double z:{147.,238.}) for(bool via:{false,true})
    {
        Build b{Site::Tile,0,id,4};
        b.homeStyle=0;
        b.resetPose();
        b.mount={Face::Facade,z,-480.};
        for(int p=0;p<storagePackCount;++p)
            if(stackLimit(id,p)>=2){ b.pack=p; b.packs=2; break; }
        assert(b.packs==2 && b.layoutOK());
        double sum=0.;
        for(int i=0;i<b.count;++i)
        {
            if(via) assert(b.insertBend(i,{Face::Facade,133.,-402.})==0);
            auto line=b.route(i);
            assert(line.valid);
            for(int j=1;j<line.size;++j) sum+=(line.points[j]-line.points[j-1]).size();
            checkDrop(b,line);
            const double rise=packPitch(b.pack)*b.packs;
            if(routing::solix(b))line.size-=3;
            else
            {
                for(int j=line.size-2;j<line.size;++j)line.points[j].z+=rise;
                if(b.microPV())--line.size;
            }
            routing::clearSidePosts(b,line,i,rise);
            checkDrop(b,line);
        }
        assert(std::abs(sum-b.wireLength())<1.e-6);
    }
    assert(wallSpans>0);
    std::printf("PASS %d orthogonal wall spans, including upgraded racks and two-storey trim\n",wallSpans);
    std::printf("PASS %d layouts, %d runs including %d shared, %d waypoints, unchanged lengths\n",
        layouts,lines,sharedLeads,waypoints);
}
