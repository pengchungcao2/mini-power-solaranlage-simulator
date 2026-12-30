#include "../Source/Solarwerk/SolarModel.h"
#include "../Source/Solarwerk/SolarJackets.h"
#include <cassert>
#include <cstdio>
#include <vector>

using namespace solar;
namespace {
double separation(V a,V b,V c,V d)
{
    const V u=b-a,v=d-c,w=a-c;
    const auto clamp=[](double t){return std::clamp(t,0.,1.);};
    const double A=u.dot(u),B=u.dot(v),C=v.dot(v),D=u.dot(w),E=v.dot(w),det=A*C-B*B;
    double s=det<1.e-10?0.:clamp((B*E-C*D)/det);
    const double t=clamp((B*s+E)/std::max(1.e-10,C));
    s=clamp((B*t-D)/std::max(1.e-10,A));
    return (w+u*s-v*t).size();
}
struct Strand { V p[21]{}; int slot=0,pole=0; };
Strand path(const Build& b,const routing::BranchPair& pair,int i,int pole,double gap)
{
    const int slot=b.lines[i].port;
    const auto line=b.route(i);
    const auto w=pair.approach(line.points[line.size-2],slot,pole,gap,pole>0?3.35:4.34);
    Strand r;
    r.slot=slot;r.pole=pole;
    int n=0;
    w.trace([&](V p){assert(n<21);r.p[n++]=p;});
    assert(n==21 && (r.p[n-1]-w.tail).size()<1.e-6);
    const auto source=line.points[line.size-2]+pair.jacket(slot,pole);
    const auto gland=pair.inlet(slot,pole,gap)+pair.axis*(pole>0?3.35:4.34);
    assert((r.p[0]-source).size()<1.e-6 && (r.p[n-1]-gland).size()<1.e-6);
    return r;
}
int combinations=0,neighbours=0,problems=0;
double closest=1.e9;
void geometry(const Build& b)
{
    for(int state:{0,-1,1,2,3,4,5,6,7,8}){
        Strand group[24]{};
        int n=0;
        for(int c=0;c<4;++c){
            const auto pair=routing::branchPair(b,c);
            if(pair.ways<2)continue;
            const int first=n;
            for(int i=0;i<b.count;++i)if(b.lines[i].port%4==c){
                for(int pole:{-1,1}){
                    const bool open=state>=3?state==3+2*(b.lines[i].port/4)+int(pole>0):state!=0 && state!=pole;
                    const double gap=open?pair.travel:0.;
                    const auto current=path(b,pair,i,pole,gap);
                    for(int j=0;j<n;++j){
                        const auto& other=group[j];
                        if(j>=first)assert((pair.inlet(current.slot,current.pole)-pair.inlet(other.slot,other.pole)).size()>2.06);
                        else ++neighbours;
                        double nearest=1.e9;
                        for(int a=1;a<21;++a)for(int z=1;z<21;++z){
                            const auto d=separation(current.p[a-1],current.p[a],other.p[z-1],other.p[z]);
                            nearest=std::min(nearest,d);
                        }
                        closest=std::min(closest,nearest);
                        if(nearest<.85){
                            if(problems<8)std::printf("collision n=%d c=%d state=%d slot %d/%d and %d/%d d=%.3f\n",
                                b.count,c,state,current.slot,current.pole,other.slot,other.pole,nearest);
                            ++problems;
                        }
                        ++combinations;
                    }
                    group[n++]=current;
                }
            }
            assert(n-first==2*pair.ways);
        }
    }
}
Game build(int count,int unit)
{
    Game g;
    auto& b=g.cfg;
    b.assignJob(int(Site::Tile));
    b.panel=0;b.count=count;b.unit=unit;b.configureStations();
    g.plan(true);
    assert(b.placeUnit(Face::EG));
    b.optimize(false);
    assert(b.layoutOK() && b.unitOK());
    g.stage=Stage::Work;g.step=Step::Link;g.editing=false;
    g.index=b.count;g.links=0;
    return g;
}
void operate(Game g)
{
    const int count=g.cfg.count;
    bool byHand=false;
    while(g.links<count){
        const int k=g.links;
        const int i=g.lead;
        assert(!g.linked(i) && g.links==k);
        if(g.branchView()){
            // Only one Y pair is seated by hand. The crew seats all others.
            assert(!byHand);
            byHand=true;
            int open=0;
            for(int j=0;j<count;++j) open+=int(g.cfg.branchCount(g.leadPort(j))>1);
            const int pole=k%2?-1:1;
            assert(g.canMateBranch(i,pole) && !g.canMateBranch(i,0));
            assert(g.use(true,.01,true,pole)==Result::Ok);
            assert(g.branchPole==pole && !g.linked(i) && g.links==k);
            assert(g.use(true,.01,true,pole)==Result::Inactive);
            assert(!g.chooseLead((i+1)%count));
            assert(!g.canMateBranch((i+1)%count,-pole));
            assert(!g.canMateBranch(i,pole) && g.canMateBranch(i,-pole));
            assert(g.use(true,.01,true,-pole)==Result::Ok);
            assert(g.linked(i) && !g.branchPole && g.links==k+open);
            for(int j=0;j<count;++j) assert(g.linked(j) || g.cfg.branchCount(g.leadPort(j))<2);
            continue;
        }
        assert(g.use(true,.01,true)==Result::Ok);
        assert(g.linked(i) && !g.branchPole && g.links==k+1);
    }
    for(int c=0;c<4;++c){ assert(g.beginPlug());g.advancePlug(1.); }
    assert(g.step==Step::Check && g.links==count+1);
}
struct VisibleRun
{
    struct Segment { V a,b; };
    std::vector<Segment> spans;
    V lo{1.e9,1.e9,1.e9},hi{-1.e9,-1.e9,-1.e9};
    void put(V a,V b)
    {
        if((b-a).dot(b-a)<=1.e-6) return;
        spans.push_back({a,b});
        for(V p:{a,b}){
            lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
            hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
        }
    }
    double nearest(const VisibleRun& r,double d) const
    {
        if(lo.x>r.hi.x+d || lo.y>r.hi.y+d || lo.z>r.hi.z+d ||
           r.lo.x>hi.x+d || r.lo.y>hi.y+d || r.lo.z>hi.z+d) return d;
        for(const auto& a:spans)for(const auto& b:r.spans)
            d=std::min(d,separation(a.a,a.b,b.a,b.b));
        return d;
    }
};
struct VisibleLead
{
    VisibleRun fixed,flex[11];
    void make(const Build& b,int i,const routing::BranchPair& pair,int pole,
              const routing::JacketClearance& clearance)
    {
        // Match YLeg's beam overlap and the actual support detours. The first
        // 12 segments stay fixed even when the gland slides into its socket.
        for(int tick=0;tick<=10;++tick){
            const auto s=path(b,pair,i,pole,pair.travel*tick/10.);
            for(int j=tick?12:0;j<20;++j){
                const V a=s.p[j],z=s.p[j+1],v=z-a;
                if(v.dot(v)<=.00001) continue;
                const V extra=v*(.045/v.size());
                auto& run=j<12?fixed:flex[tick];
                clearance.span(a-extra,z+extra,[&](V from,V to){ run.put(from,to); });
            }
        }
    }
    double nearest(const VisibleLead& b) const
    {
        double d=fixed.nearest(b.fixed,1.e9);
        for(int tick=0;tick<=10;++tick){
            d=fixed.nearest(b.flex[tick],d);
            d=flex[tick].nearest(b.fixed,d);
            d=flex[tick].nearest(b.flex[tick],d);
            if(tick){
                d=flex[tick].nearest(b.flex[0],d);
                d=flex[0].nearest(b.flex[tick],d);
            }
        }
        return d;
    }
};
int visiblePairs=0;
double visibleMin=1.e9;
void visibleGeometry(const Build& b)
{
    routing::JacketClearance clearance(b);
    std::vector<VisibleLead> leads;
    leads.reserve(2*b.count);
    for(int i=0;i<b.count;++i){
        const int group=b.lines[i].port%4;
        if(b.branchCount(group)<2) continue;
        const auto pair=routing::branchPair(b,group);
        for(int pole:{-1,1}){
            VisibleLead lead;
            lead.make(b,i,pair,pole,clearance);
            for(const auto& other:leads){
                const double d=lead.nearest(other);
                if(d<.85) ++problems;
                visibleMin=std::min(visibleMin,d);
                visiblePairs+=31; // both seated, then either one or both moving
            }
            leads.push_back(std::move(lead));
        }
    }
}
void manualPorts()
{
    // switchPort takes a relative step, including an unchanged control case.
    // Test every possible destination, including swaps with occupied inputs.
    int layouts=0,original=0;
    const int before=combinations;
    for(int unit:{2,4,16,22,24})for(int count=5;count<=((unit==4 || unit==16)?12:8);++count){
        const auto initial=build(count,unit);
        for(int panel=0;panel<count;++panel)for(int by=0;by<count;++by){
            auto b=initial.cfg;
            b.switchPort(panel,by);
            if(!b.layoutOK() || !b.unitOK() || !quote(b,baseBudget).valid()) continue;
            const auto length=b.purchasedWireLength();
            const int old=problems;
            if(unit<=16 && by<4){ geometry(b); ++original; }
            visibleGeometry(b);
            if(problems!=old)
                std::printf("unit=%d n=%d switchPort(%d,%d) contacts=%d\n",unit,count,panel,by,problems-old);
            assert(length==b.purchasedWireLength());
            ++layouts;
        }
    }
    assert(original==648 && layouts==1762 && visiblePairs==8014616);
    std::printf("%d manual cases, %d more jacket pairs, min %.6f cm\n",original,combinations-before,closest);
    std::printf("%d cases after support clearance, %d pairs, min %.6f cm, %d collisions total\n",
                layouts,visiblePairs,visibleMin,problems);
}
}
int main()
{
    for(int unit:{2,4,16})for(int count=4;count<=(unit==2?8:12);++count){
        Game g=build(count,unit);
        geometry(g.cfg);operate(g);
    }
    auto g=build(8,2);
    auto reassigned=g.cfg;
    reassigned.switchPort(0,1);
    geometry(reassigned);
    g.paid=true;
    assert(g.use(true,.01,true)==Result::Ok && g.branchPole==1 && g.links==0);
    // The crew may also take over between the two poles of the first pair.
    { auto team=g; assert(team.crew()==8 && !team.branchPole && team.linkedMask==255); }
    int branched=0;
    for(int j=0;j<8;++j) branched+=int(g.cfg.branchCount(g.leadPort(j))>1);
    assert(branched>1);
    assert(g.use(true,.01,true)==Result::Ok && !g.branchPole && g.links==branched);
    assert(g.crew()==8-branched && !g.branchPole && g.linkedMask==255);
    std::printf("23 layouts + reassignment, %d jacket pairs (%d across inputs), min %.3f cm, %d collisions; polarity gates and crew OK\n",combinations,neighbours,closest,problems);
    manualPorts();
    return problems?1:0;
}
