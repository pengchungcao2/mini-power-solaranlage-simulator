#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <cstdio>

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
    for(int k=0;k<count;++k){
        const int i=g.lead;
        assert(!g.linked(i) && g.links==k);
        if(g.branchView()){
            const int pole=k%2?-1:1;
            assert(g.canMateBranch(i,pole) && !g.canMateBranch(i,0));
            assert(g.use(true,.01,true,pole)==Result::Ok);
            assert(g.branchPole==pole && !g.linked(i) && g.links==k);
            assert(g.use(true,.01,true,pole)==Result::Inactive);
            assert(!g.chooseLead((i+1)%count));
            assert(!g.canMateBranch((i+1)%count,-pole));
            assert(!g.canMateBranch(i,pole) && g.canMateBranch(i,-pole));
            assert(g.use(true,.01,true,-pole)==Result::Ok);
        } else assert(g.use(true,.01,true)==Result::Ok);
        assert(g.linked(i) && !g.branchPole && g.links==k+1);
    }
    for(int c=0;c<4;++c){ assert(g.beginPlug());g.advancePlug(1.); }
    assert(g.step==Step::Check && g.links==count+1);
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
    assert(g.use(true,.01,true)==Result::Ok && !g.branchPole && g.links==1);
    assert(g.use(true,.01,true,-1)==Result::Ok && g.branchPole==-1);
    assert(g.crew()==7 && !g.branchPole && g.linkedMask==255);
    std::printf("23 layouts + reassignment, %d jacket pairs (%d across inputs), min %.3f cm, %d collisions; polarity gates and crew OK\n",combinations,neighbours,closest,problems);
    return problems?1:0;
}
