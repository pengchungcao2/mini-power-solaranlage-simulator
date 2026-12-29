// Standalone, no engine runtime. All distances below are in centimetres.
#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <source_location>

namespace
{
using namespace solar;
constexpr double eps=1.e-6;
void near(double a,double b,std::source_location at=std::source_location::current())
{
    if(std::abs(a-b)>=eps) std::fprintf(stderr,"line %u: %.9f != %.9f\n",at.line(),a,b);
    assert(std::abs(a-b)<eps);
}
void same(V a,V b) { near((a-b).size(),0.); }
Build roof(int count,int unit)
{
    Game g;
    auto& b=g.cfg;
    b.assignJob(int(Site::Tile));
    b.panel=0;
    b.count=count;
    b.unit=unit;
    b.configureStations();
    g.plan(true);
    assert(b.placeUnit(Face::EG));
    b.optimize(false);
    assert(b.layoutOK() && b.unitOK());
    return b;
}
double distance(const Wire& w)
{
    assert(w.valid && w.size>=2);
    double cm=0.;
    for(int k=1;k<w.size;++k) cm+=(w.points[k]-w.points[k-1]).size();
    near(cm,w.cm);
    return cm;
}
void check(const Build& b)
{
    const auto bill=quote(b,baseBudget);
    assert(bill.valid() && bill.schedule.runs==4);
    int extensions=0,connectors=0,through=0;
    double physical=0.,paid=0.,cuts[4]{};
    for(int i=0;i<b.count;++i)
    {
        const auto w=b.route(i);
        const int c=b.lines[i].port%4;
        physical+=distance(w);
        same(w.points[0],b.wireStart(i));
        if(b.branchCount(c)>1)
        {
            same(w.points[w.size-1],b.branchPoint(c));
            assert(w.indoorFrom<0);
            if(w.cm>100.) { cuts[c]+=w.cm-100.; ++extensions; }
        }
        else { cuts[c]+=w.cm; through+=int(w.indoorFrom>=0); }
    }
    for(int c=0;c<4;++c)
    {
        const auto w=b.trunk(c);
        if(b.branchCount(c)>1)
        {
            same(w.points[0],b.branchPoint(c));
            same(w.points[w.size-1],routing::terminal(b,c));
            physical+=distance(w);
            through+=int(w.indoorFrom>=0);
            cuts[c]+=w.cm;
            for(int j=0;j<c;++j) if(b.branchCount(j)>1)
                assert((b.branchPoint(j)-b.branchPoint(c)).size()>21.);
        }
        else assert(!w.valid);
        near(cuts[c],bill.schedule.cutCm[c]);
        paid+=cuts[c];
    }
    for(int i=0;i<bill.size;++i)
        if(bill.rows[i].kind==Supply::Connector) connectors+=bill.rows[i].amount;
    assert(through==4 && connectors==2*(4+extensions));
    near(bill.measured,paid);
    near(b.purchasedWireLength(),paid);
    near(b.wireLength(),physical);
    double unchanged=-1.;
    if(b.groupedPV())
    {
        assert(retrofit::panelWiring(b,b,unchanged)==0);
        near(unchanged,0.);
    }
}
void eight()
{
    auto b=roof(8,2);
    assert(b.branchPairs(2)==4 && b.branchPairs(3)==0);
    check(b);
    const auto h=b.house();
    double main=0.,supplied=0.;
    for(int i=0;i<8;++i)
    {
        const int c=i/2;
        assert(b.lines[i].port%4==c);
        const auto w=b.route(i);
        assert(w.cm<100. && w.cm>55.);
        supplied+=w.cm;
        for(int p=1;p<w.size;++p)
        {
            const auto v=w.points[p];
            near((v.z-h.roofZ(v.x))*std::cos(h.slope*rad),3.);
        }
        if(i%2==0)
        {
            const auto t=b.trunk(c);
            main+=t.cm;
            // Each run follows both folds of the eave and the facade
            // rather than stretching from an elevated panel to the floor.
            assert(t.indoorFrom>=5);
            near(t.points[t.indoorFrom-1].x,h.front-3.);
            near(t.points[t.indoorFrom].x,h.front+3.);
            bool lip=false;
            for(int p=0;p<t.indoorFrom;++p) lip|=std::abs(t.points[p].x-(h.left-16.))<eps;
            assert(lip);
        }
    }
    near(main,b.purchasedWireLength());
    near(main+supplied,b.wireLength());
    std::printf("8 x 500W, 4 inputs: 8 leads %.3f m included, 4 trunks %.3f m billed, EUR %.2f\n",
                supplied*.01,main*.01,quote(b,baseBudget).total*.01);

    // Reproduce a diagonal reassignment of the first two pairs.
    // The projected centres coincide; both fittings must remain usable.
    for(int n:{7,8})
    {
        auto shifted=roof(n,2);
        shifted.switchPort(0,1);
        assert((shifted.branchPoint(0)-shifted.branchPoint(1)).size()>21.);
        assert(shifted.route(0).cm>100.);
        check(shifted);
    }

    // A cabinet beside the right wall prefers a short side drop.
    b.mount={Face::EG,580.,520.};
    if(!b.acLeadsFit(b.outletAnchor()))
    {
        assert(!quote(b,10000000).valid());
        assert(b.setOutlet({Face::EG,430.,260.}));
    }
    assert(b.layoutOK());
    const int c=3,lead=b.branchLead(c);
    const auto side=b.trunk(c);
    assert(side.valid && side.indoorFrom>=2);
    const auto entry=side.points[side.indoorFrom];
    near(entry.y,h.halfWidth-3.);
    near(side.points[side.indoorFrom-1].y,h.halfWidth+3.);
    near(side.points[side.indoorFrom-2].y,h.halfWidth+3.);
    near(entry.z,b.surface(b.mount).z+3.);
    Game trial;
    trial.original=trial.cfg=b;
    assert(!trial.installationChanged());
    assert(trial.cfg.addBend(lead,Face::EG)==0);
    near(trial.cfg.lines[lead].via[0].v,std::min(b.limits(Face::EG).side-9.,(entry.y+b.mount.v)*.5));
    trial.cfg.moveBend(lead,0,-72.,-97.);
    assert(trial.cfg.trunk(c).valid && trial.installationChanged());
    near(trial.cfg.route(lead).cm,b.route(lead).cm);
    check(trial.cfg);
}
void addPanels()
{
    auto original=roof(4,4);
    const auto options=retrofit::panelOptions(original,4,Site::Garden);
    assert(options.size()==4);
    const auto& q=options.back();
    auto next=original;
    assert(retrofit::panelPreview(next,q) && retrofit::verifyPanel(original,q));
    int runs=0;
    double cm=0.,cuts[4]{};
    auto add=[&](int c,double extra)
    {
        if(extra>.001){ ++runs; cuts[c]+=extra; cm+=extra; }
    };
    for(int i=0;i<8;++i)
    {
        const int c=next.lines[i].port%4;
        if(i<4)
        {
            same(original.center(i),next.center(i));
            assert(original.lines[i].port==next.lines[i].port);
            add(c,next.trunk(c).cm-original.route(i).cm);
        }
        add(c,next.route(i).cm-100.);
    }
    near(cm,q.cableCm);
    assert(q.y2==4 && q.y3==0);
    assert(q.cableCents==cablePlan(cuts,4).cents+2*runs*mc4Pair+q.yCents);
    std::printf("4 roof + 4 garden: %.3f m new lead, original trunks retained, %d extension sets\n",cm*.01,runs);
}
}
int main()
{
    eight();
    addPanels();
    int cases=0;
    for(int unit:{2,4,16}) for(int n=4;n<=(unit==2?8:12);++n)
    {
        const auto b=roof(n,unit);
        check(b);
        ++cases;
    }
    auto b=roof(8,2);
    int total=0;
    const auto start=std::chrono::steady_clock::now();
    for(int n=0;n<100;++n)
    {
        b.mount.v=-465.+(n%10);
        total+=quote(b,baseBudget).total;
    }
    assert(total>0);
    std::printf("PASS: %d layouts, 4 wall crossings each; 100 recalculated quotes in %.1f ms\n",
        cases,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
}
