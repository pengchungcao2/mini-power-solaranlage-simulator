#include "../Source/Solarwerk/SolarModel.h"
#include "../Source/Solarwerk/SolarRatchet.h"
#include "../Source/Solarwerk/SolarAtlas.h"
#include <cassert>
#include <cstdio>
#include <queue>
#include <utility>
#include <vector>

using namespace solar;

static int actions=0, routes=0, climbs=0, holds=0, forecasts=0, pieces=0;
static constexpr double eps=1e-6;

// Discover the walkable component from the player's actual start, then follow
// a path one step at a time until the next object can be reached in first person.
void approach(Game& game)
{
    if(game.linkView()) return; // the device camera already frames the input
    using Cell=std::pair<int,int>;
    constexpr int n=160;
    const V origin=game.feet;
    std::queue<Cell> todo;
    std::vector<std::vector<Cell>> prev(n,std::vector<Cell>(n,{-1,-1}));
    const Cell start{n/2,n/2};
    prev[start.first][start.second]=start;
    todo.push(start);
    while(!todo.empty())
    {
        const Cell cur=todo.front(); todo.pop();
        const double x=origin.x+(cur.first-n/2)*20.;
        const double y=origin.y+(cur.second-n/2)*20.;
        const V v=game.target()-V{x,y,163.+(game.upper()?game.cfg.deck(x):0.)};
        if(v.size()<=game.range() && std::abs(v.z)<.995*v.size())
        {
            std::vector<Cell> path;
            for(Cell a=cur;a!=start;a=prev[a.first][a.second]) path.push_back(a);
            auto pos=start;
            for(auto it=path.rbegin();it!=path.rend();++it)
            {
                game.walk({20.*(it->first-pos.first),20.*(it->second-pos.second),0.});
                pos=*it;
            }
            if(!game.onTarget(v*(1./v.size())))
                std::fprintf(stderr,"unreachable site=%d panel=%d unit=%d count=%d step=%d index=%d bolt=%d feet %.1f/%.1f/%.1f vs %.1f/%.1f/%.1f\n",
                    int(game.cfg.site),game.cfg.panel,game.cfg.unit,game.cfg.count,int(game.step),game.index,game.fastener,
                    game.feet.x,game.feet.y,game.feet.z,x,y,game.cfg.deck(x));
            assert(game.onTarget(v*(1./v.size())));
            assert(!game.onTarget(v*(-1./v.size())));
            return;
        }
        for(int d=0;d<4;++d)
        {
            const int dx=(d==0)-(d==1), dy=(d==2)-(d==3);
            int i=cur.first+dx, j=cur.second+dy;
            if(i<0||j<0||i>=n||j>=n||prev[i][j].first>=0) continue;
            if(!game.cfg.canWalk(x+20.*dx,y+20.*dy,game.upper(),true)) continue;
            prev[i][j]=cur; todo.push({i,j});
        }
    }
    std::fprintf(stderr,"unreachable site=%d panel=%d unit=%d count=%d step=%d index=%d bolt=%d\n",
                 int(game.cfg.site),game.cfg.panel,game.cfg.unit,game.cfg.count,int(game.step),game.index,game.fastener);
    assert(false);
}

void play(Build cfg)
{
    Game g;
    g.cfg=cfg;
    for(int city=0;city<3;++city)
    {
        g.cfg.city=city;
        const auto& b=g.cfg;
        const double direct=b.usedYear(Policy::Direct);
        const double reserve=b.usedYear(Policy::Reserve);
        const double automatic=b.usedYear(Policy::Self);
        assert(direct>0. && direct<=reserve+eps && reserve<=automatic+eps);
        assert(automatic<=atlas::annualDemandKWh);
        assert(b.storage()>0. || (direct==automatic && direct==reserve));
        for(int p=0;p<3;++p)
        {
            g.meter.policy=static_cast<Policy>(p);
            assert(g.usedYear()==b.usedYear(g.meter.policy));
            assert(g.usedYear()<=g.year()+.007);
            assert(std::abs(g.year()-b.forecast().generated(b.column(g.meter.policy)))<eps);
            const int expected=int(std::floor(g.usedYear()*.3797));
            Career wallet;
            assert(wallet.award(b.site,72,g.usedYear())==expected);
            assert(wallet.award(b.site,100,g.usedYear())==0 && wallet.coins==expected);
            assert(wallet.best[int(b.site)]==100);
            ++forecasts;
        }
    }
    g.cfg=cfg;
    assert(cfg.layoutOK());
    g.start();
    assert(g.step==(cfg.roof()?Step::Guard:cfg.fence()?Step::Receive:cfg.wall()?Step::Frame:Step::Assembly));
    int fastened=0, received=0, lifted=0;
    for(int steps=0;!g.live() && steps<150; ++steps)
    {
        g.tick(g.plugging()?1.:1./60.);
        if(g.step==Step::Climb)
        {
            assert(!g.carrying() && !g.driver && !g.upper());
            g.tool(); assert(!g.driver);
            g.climb(2); g.climb(-2); assert(g.rung==0.);
            for(int i=1;i<=rungCount;++i)
            {
                g.climb(1.);
                assert(g.rung==i && g.upper()==(i==rungCount));
            }
            ++climbs;
            continue;
        }
        if(g.step==Step::Rising)
        {
            assert(g.use(true,0.,true)==Result::Inactive);
            for(int i=0;i<36;++i) g.tick(.1);
            assert(g.step==Step::Receive && g.lift==1.);
            ++lifted;
            continue;
        }
        if(g.wallTravel>0.)
        {
            assert(g.step==Step::WallAnchor);
            assert(g.use(true,.1,true)==Result::Inactive);
            g.tick(1.);
        }
        if(g.step==Step::Align)
        {
            assert(!g.aligned() && g.use(true,0.,true)==Result::Adjust);
            g.adjust(-g.shiftU,-g.shiftV,-g.skew);
            assert(g.aligned());
        }
        else
        {
            assert(g.use(false,0.,true)==Result::OutOfReach);
            approach(g);
            ++actions;
        }
        if(g.rigging())
        {
            assert(!g.rig.finished() && g.rig.cursor<64);
            const auto part=g.rig.active();
            assert(!g.rig.done(part.type,part.panel,part.slot));
            if(g.fetchingStone())
            {
                assert(!g.holdingStone && part.type==Part::Stone);
                assert((part.point(cfg)-g.target()).size()>65.);
                assert((cfg.stoneDepot(g.index,g.fastener)-g.target()).size()<eps);
            }
            else
            {
                assert((part.point(g.working(g.index))-g.target()).size()<eps);
                if(cfg.balcony())
                {
                    const auto work=g.working(g.index);
                    assert(g.balconyPrep() && work.staged && g.index==received);
                    assert((work.center(g.index)-cfg.balconyStand(g.index)).size()<eps);
                    if(part.type==Part::HandrailHook || part.type==Part::Arm)
                    {
                        assert((g.target()-work.center(g.index)-(part.point(cfg)-cfg.center(g.index))).size()<eps);
                        assert(g.target().x>0.);
                    }
                    else assert((g.target()-part.point(cfg)).size()<eps);
                }
                assert(g.holdingStone==(part.type==Part::Stone));
            }
            assert(g.rig.progress(true)>g.rig.progress(false));
            assert(g.use(true,.1,false)==(g.fastening()&&!g.driver ? Result::NeedDriver:Result::Inactive));
            ++pieces;
        }
        if(g.fastening())
        {
            const int bolt=g.fastener, joints=g.jointCount();
            const auto part=g.currentJoint();
            assert(bolt<joints && std::abs(part.axis.size()-1.)<eps);
            if(g.step==Step::Clamp)
            {
                const auto working=g.working(g.index);
                const auto delta=part.pos-working.center(g.index);
                const double u=delta.dot(working.upAxis(g.index));
                const double v=delta.dot(working.sideAxis(g.index));
                const double n=delta.dot(working.normal(g.index));
                if(part.edge())
                {
                    assert(std::abs(v)>=cfg.width()*.5+1.09 && n>1.5);
                    if(part.type==Hardware::MidClamp)
                    {
                        assert(cfg.tile() && part.other<g.index && part.other>=0);
                        assert(std::abs(std::abs(part.pos.y-cfg.center(part.other).y)-cfg.width()*.5-1.1)<eps);
                    }
                }
                else if(part.rear())
                {
                    assert(n< -1.5 && part.axis.dot(cfg.normal(g.index))<-.999);
                    assert(std::abs(std::abs(v)-70.)<eps);
                    assert(std::abs(std::abs(u)-cfg.holeU())<eps);
                    if(cfg.wall()) assert(working.staged && part.type==Hardware::WallFrame);
                }
                else if(cfg.balcony())
                {
                    assert(!g.balconyPrep() && !working.staged && received==g.index+1);
                    assert(part.type==(bolt<2?Hardware::Hook:Hardware::Arm));
                    const auto seat=bolt<2?cfg.handrailHook(g.index,part.side):cfg.balconyRail(g.index,part.side);
                    assert((part.pos-seat).size()<7.);
                }
                else assert(cfg.fence() && part.type==Hardware::Strap && (std::abs(v)>cfg.width()*.5 || std::abs(u)>cfg.height()*.5));
            }
            if(g.step==Step::WallAnchor) assert(!g.working(g.index).staged && part.type==Hardware::Anchor);
            if(g.step==Step::Brace) assert(part.type==Hardware::Telescopic);
            if(!g.driver && !cfg.fence())
            {
                assert(g.use(true,.1,true)==Result::NeedDriver);
                g.tool();
            }
            g.use(true,.3,true);
            assert(g.torque>0.);
            assert(g.use(false,.3,false)==Result::OutOfReach && !g.torque);
            assert(g.use(true,1.,false)==Result::Inactive && bolt==g.fastener);
            const int frames=int(std::floor(60.*g.fasteningSeconds()))+1;
            for(int i=0;i<frames;++i) g.use(true,1./60.,i==0);
            assert(g.fastener==(bolt+1)%joints && !g.torque && !g.detail);
            ++fastened; ++holds;
        }
        else
        {
            if(g.step==Step::Receive)
            {
                if(cfg.balcony())
                {
                    assert(g.balconyPrep() && g.index==received);
                    assert((g.target()-cfg.balconyStand(g.index)).size()<eps);
                    for(int j:{0,1})
                    {
                        assert(g.rig.done(Part::HandrailHook,g.index,j));
                        assert(g.rig.done(Part::Arm,g.index,j)==(cfg.wallAngle!=90));
                        assert(!g.rig.done(Part::HandrailHook,g.index+1,j));
                    }
                    assert(g.rig.finished()==(received+1==cfg.count));
                }
                else assert(g.rig.finished());
                ++received;
            }
            assert(g.use(true,0.,true)==Result::Ok);
        }
    }
    assert(g.step==Step::Monitor && g.phone && g.index==cfg.count && g.links==g.routeCount());
    const int expected=cfg.tile()?(cfg.count==1?4:2*cfg.count)+2*(cfg.count+1):cfg.count*(cfg.fence()?12:cfg.balcony()?6:cfg.wall()?10:8);
    assert(received==cfg.count && lifted==(cfg.roof()?cfg.count:0) && fastened==expected);
    assert(g.reply(g.requiredReply()%3+1)==Result::Wrong && g.score()==95 && !g.finished());
    g.meter.policy=Policy::Reserve;
    const double settled=g.usedYear();
    assert(g.reply(g.requiredReply())==Result::Ok);
    if(cfg.park())
    {
        assert(g.step==Step::Manage && g.farm.month==0);
        for(int i=0;i<12;++i)
        {
            assert(g.manage(i%3==2 ? 3 : 2));
            assert(g.farm.month==i && g.manage(1));
        }
        assert(g.farm.month==12 && g.farm.groups>1 && g.farm.sold>g.year());
        assert(!g.manage(1));
    }
    assert(g.finished());
    assert(g.year()>0. && g.kWhMonth(11)<g.kWhMonth(5));
    for(int i=0;i<3;++i)
    {
        g.meter.policy=static_cast<Policy>(i);
        assert(g.usedYear()==settled);
        for(int t=0;t<1440;++t)
        {
            g.tick(7./60.);
            const auto& m=g.meter;
            assert(m.stored>=0. && m.stored<=cfg.storage());
            assert(std::abs(m.pv+m.gridIn+m.discharge-m.gridOut-m.load)<eps);
            assert(m.pv+m.discharge<=800.+eps);
            if(!cfg.storage() || m.policy==Policy::Direct) assert(m.charge==0. && m.discharge==0.);
        }
    }
    g.reset();
    assert(g.step==Step::Select && !g.driver && !g.phone && !g.index && !g.links && g.score()==100);
    ++routes;
}

void freeLayout()
{
    Game g;
    g.cfg.site=Site::Garden; g.cfg.unit=1; g.cfg.count=4;
    g.start(true);
    assert(g.editing && g.freePlay);
    g.snapshot();
    g.cfg.move(0,0.,208.);
    assert(!g.cfg.layoutOK() && !g.commit(true));
    g.undo();
    assert(g.cfg.layoutOK());
    g.cfg.move(1,105.,0.);
    g.cfg.move(2,-105.,0.);
    g.cfg.turn(1,1);
    g.cfg.turn(2,-1);
    assert(g.cfg.angle(1)==15 && g.cfg.angle(2)==345);
    assert(g.cfg.layoutOK() && g.year()>0.);
    g.cfg.move(g.cfg.count,0.,214.);
    g.cfg.switchPort(3,1);
    assert(g.cfg.lines[3].port==0 && g.cfg.lines[0].port==3);
    for(int k=0;k<4;++k) g.cfg.addBend(3);
    assert(g.cfg.lines[3].bends==3);
    const auto old=g.cfg.bendPoint(3,1);
    g.cfg.moveBend(3,1,7.,-9.);
    assert((g.cfg.bendPoint(3,1)-old).size()>9.);
    assert(g.commit(true));
    g.beginLayout();
    g.cfg.move(1,-10.,0.);
    assert(g.commit(false) && g.cfg.pose[1].up==105.);
    g.step=Step::Link; g.index=g.cfg.count;
    for(int k:{2,0,3,1})
    {
        assert(g.chooseLead(k));
        approach(g);
        assert(g.use(true,0.,true)==Result::Ok && g.linked(k));
        assert(!g.chooseLead(k));
    }
    assert(g.linkedMask==15);
    g.beginLayout();
    assert(g.commit(true) && !g.links && !g.linkedMask);
    Build b{Site::Tile,0,1,4};
    assert(b.layoutOK() && b.neighbor(0,1)==1);
    for(int k=0;k<4;++k)
    {
        assert(b.rowSize(k)==4 && b.sleeve(k)==(k==1));
        assert(b.joints(k,Step::Bolts)==2);
        for(int j:{0,1}) assert(std::abs(b.fixed(k,j,Step::Bolts).pos.y-(k-1.5)*140.)<eps);
    }
    b.move(0,-20.,0.);
    assert(!b.layoutOK() && b.neighbor(0,1)==-1);
    b.move(0,20.,-45.);
    assert(b.layoutOK() && b.clampCount(0)==4 && b.rowSize(0)==1 && b.joints(0,Step::Bolts)==4);
    assert(b.snap(0,-1) && b.layoutOK() && b.clampCount(0)==2);
    b.move(0,0.,3.*115.6);
    b.move(3,0.,-3.*115.6);
    assert(b.layoutOK());
    int edges=0,mids=0;
    for(int i=0;i<4;++i)
    {
        for(int j=0;j<b.clampCount(i);++j)
        {
            const auto a=b.fixed(i,j,Step::Clamp);
            if(a.type==Hardware::EndClamp) ++edges;
            if(a.type==Hardware::MidClamp) ++mids;
            for(int k=0;k<i;++k)
                for(int l=0;l<b.clampCount(k);++l)
                    assert((a.pos-b.fixed(k,l,Step::Clamp).pos).size()>1.);
        }
    }
    assert(edges==4 && mids==6);
    {
        Game refit;
        refit.cfg.site=Site::Tile;
        refit.start(true);
        refit.step=Step::Clamp;
        refit.feet={67.,ladderY,refit.cfg.deck(67.)};
        refit.fastener=1;
        refit.beginLayout();
        refit.cfg.move(0,0.,-23.);
        assert(refit.commit(true) && refit.fastener==0 && refit.jointCount()==4);
        refit.step=Step::Bolts;
        refit.fastener=3;
        refit.beginLayout();
        assert(refit.cfg.snap(0,-1));
        assert(refit.commit(true) && refit.fastener==0 && refit.step==Step::Assembly);
        assert(refit.rig.active().type==Part::RoofHook);
    }
    for(double height:{-64.,109.})
    {
        Game staged;
        staged.cfg.site=Site::Wall;
        staged.start(true);
        staged.cfg.move(0,height,0.);
        assert(staged.commit(true));
        assert(std::abs(staged.working(0).center(0).z-107.)<eps);
        staged.step=Step::WallAnchor;
        staged.wallTravel=.5;
        staged.beginLayout();
        assert(!staged.editing);
        staged.wallTravel=0.;
        assert(std::abs(staged.working(0).center(0).z-136.-height)<eps);
    }
}

void rigChecks()
{
    auto check=[&](Build cfg)
    {
        Rig plan;
        plan.plan(cfg);
        assert(plan.size<=64);
        int n[11]{};
        int prior=-1;
        while(!plan.finished())
        {
            const auto part=plan.active();
            assert(part.point(cfg).size()>0.);
            if(cfg.balcony())
            {
                if(part.type==Part::ShortRail) assert(plan.done(Part::HandrailHook,part.panel,1));
                if(part.type==Part::Arm) assert(plan.done(Part::Bolt,part.panel,1));
                if(part.type==Part::HandrailHook && part.panel) assert(plan.done(Part::Clip,part.panel-1,1));
            }
            else assert(int(part.type)>=prior);
            prior=int(part.type);
            ++n[prior];
            assert(!plan.done(part.type,part.panel,part.slot));
            ++plan.cursor;
            assert(plan.done(part.type,part.panel,part.slot));
            if(part.partner>=0) assert(plan.done(part.type,part.partner,part.slot));
        }
        auto count=[&](Part kind){return n[int(kind)];};
        if(cfg.tile())
        {
            assert(count(Part::RoofHook)==8 && count(Part::Rail)==4 && count(Part::Join)==2);
            assert(count(Part::Bolt)==8 && count(Part::Stone)==0);
            for(int i=0;i<4;++i)
                for(int row=0;row<2;++row) assert(plan.done(Part::Rail,i,row));
        }
        if(cfg.ballast())
        {
            assert(count(Part::Carrier)==8 && count(Part::Stone)==16 && count(Part::Bolt)==16);
            assert(count(Part::RoofHook)==0 && count(Part::Join)==0);
        }
        if(cfg.balcony())
        {
            assert(count(Part::HandrailHook)==2*cfg.count && count(Part::ShortRail)==2*cfg.count);
            assert(count(Part::Arm)==(cfg.wallAngle==90?0:2*cfg.count));
            assert(count(Part::Stone)==0 && count(Part::Join)==0);
        }
        assert(count(Part::Cable)==cfg.count && count(Part::Clip)==2*cfg.count);
    };
    for(auto scene:{Site::Garden,Site::Flat,Site::Park,Site::Tile,Site::Balcony})
    {
        Build b{scene,0,1,4};
        b.count=std::min(b.maxCount(),b.count);
        check(b);
        if(b.balcony()) { b.wallAngle=90; check(b); }
    }
}

void mixedTiltChecks()
{
    // Same azimuth on all three modules. Two adjacent panels share a plane,
    // while the first one is pitched more steeply. Compare against the
    // independent single-module profiles before any common inverter limit.
    energy::ArraySpec layout{0,30,480,3};
    layout.acLimitW=2000.;
    energy::Annual result;
    result.update(layout);
    const double original=result.total;
    layout.panelTilt[0]=30;
    assert(layout==result.spec); // explicit default and legacy zero are equivalent
    layout.panelTilt[1]=layout.panelTilt[2]=20;
    assert(!(layout==result.spec));
    result.update(layout);
    assert(std::abs(result.total-original)>eps);
    const auto& roof=atlas::lookup(0,30,480);
    const auto& garden=atlas::lookup(0,20,480);
    for(int m=0;m<12;++m)
    {
        const double expected=roof.pvKWh[m]+2.*garden.pvKWh[m];
        assert(std::abs(result.pvKWh[m]-expected)<.00151);
    }
    // Check both the pre-limit review samples and the metered AC shares.
    layout.acLimitW=800.;
    energy::Raw raw;
    const auto day=energy::production(layout,5,&raw);
    energy::Daylight curves;
    curves.build(layout,5,raw);
    assert(std::abs(curves.at(curves.panels[0],13.)-curves.at(curves.panels[1],13.))>eps);
    assert(curves.panels[1]==curves.panels[2]);
    for(const auto& row:day.h)
    {
        assert(row.pv<=layout.acLimitW+eps);
        assert(std::abs(row.module[0]+row.module[1]+row.module[2]-row.pv)<eps);
        assert(row.module[1]==row.module[2]);
    }

    // Commission a garden panel after a morning with two roof modules.
    // A changed layout must refresh the readings without rewriting history.
    Build b{Site::Tile,1,2,2};
    Life live;
    live.begin(b,Policy::Self,2027,6,1,8.);
    live.advance(b,Policy::Self,5.);
    const auto prior=live.total;
    const double stored=live.stored;
    b.count=3;
    b.pose[2].site=Site::Garden;
    b.pose[2].up=-280.;
    assert(b.spec().inclination(0)==30 && b.spec().inclination(2)==20);
    live.commissionUpgrade(b);
    assert(live.currentBuild(b) && live.hour==13. && live.stored==stored);
    assert(live.total.pv==prior.pv && live.total.module[0]==prior.module[0] &&
           live.total.module[1]==prior.module[1] && live.total.module[2]==0.);
    layout.panelTilt[1]=30;
    layout.inputs=b.spec().inputs;
    // Same physical converter as the commissioned system, not the generic atlas.
    layout.conversion=b.spec().conversion;
    // This pack has room to recover the clipped DC. Compare each module
    // at 13:00, then integrate the changing output to 13:30. The former
    // hourly average is no longer the instantaneous noon reading.
    layout.dcChargeW=1800.;
    layout.dcInputW=3600.;
    energy::MinuteDay minutes;
    const auto mixedDay=energy::production(layout,5,nullptr,energy::Irradiance::Typical,live.day,nullptr,&minutes);
    const auto& noon=mixedDay.h[13];
    const auto expected=[&](int i,int minute){
        const auto& v=minutes[13*60+minute];
        return v.pv*noon.module[i]/noon.pv+(noon.captureW>0.?v.captureW*noon.capturePart[i]/noon.captureW:0.);
    };
    double gardenKWh=0.;
    for(int i=0;i<3;++i) assert(std::abs(live.module[i]-expected(i,0))<eps);
    for(int i=0;i<30;++i) gardenKWh+=expected(2,i)/60000.;
    const double gardenW=live.module[2];
    assert(std::abs(live.module[0]-gardenW)>eps);
    live.advance(b,Policy::Self,.5);
    assert(std::abs(live.total.module[2]-gardenKWh)<eps);
    const double mixed=b.forecast().total;
    b.pose[2].site=Site::Wall;
    b.pose[2].up=300.;
    b.pose[2].across=-440.;
    assert(!live.currentBuild(b));
    live.commissionUpgrade(b);
    assert(std::abs(live.module[2]-gardenW)>eps && std::abs(b.forecast().total-mixed)>eps);
    std::printf("PASS: roof + garden %.3f kWh/year, roof + wall %.3f, per-panel history preserved\n",
        mixed,b.forecast().total);
}

// Independent daily reference for the Solarbank 3 direct-PV path. Solve
// the overnight SOC by bisection. Do not call dispatchRows, Life, or the
// storage-cycle implementation for this calculation.
// Retain the published hourly atlas and browser fixtures as a reference.
// The game uses a separate minute dispatch tested against bisection below.
static energy::Annual hourlyReference(const energy::ArraySpec& spec,bool publishedAtlas=false)
{
    energy::Annual r;
    for(int m=0;m<12;++m)
    {
        auto source=spec;
        // The archived browser atlas applied the loss after clipping.
        // min(P,L)*f == min(P*f,L*f). Keep the original battery limit.
        if(publishedAtlas) source.acLimitW*=energy::yieldFactor;
        auto day=energy::production(source,m);
        day.acLimitW=spec.acLimitW;
        r.pvKWh[m]=day.kWh()*weather::days[m];
        r.total+=r.pvKWh[m];
        if(m==5) for(int h=0;h<24;++h) r.juneW[h]=day.h[h].pv;
        for(int q=0;q<5;++q)
        {
            r.usedKWh[q]+=energy::dispatch(day,q)*weather::days[m];
            for(const auto& row:day.h) r.capturedKWh[m][q]+=row.captured*.001*weather::days[m];
        }
    }
    return r;
}
struct PVReference { double generated=0.,used=0.; };
static PVReference solarbankReference(const energy::ArraySpec& spec)
{
    assert(spec.acLimitW==800. && spec.dcChargeW==1800. && spec.storageWh==2688.);
    const double leg=std::sqrt(.835), usable=2688.*.9;
    // This SB3 fixture has 93.6% PV inversion already included in the
    // AC-equivalent surplus. The measured 83.5% cycle starts at DC.
    const double inlet=leg/.936;
    PVReference result;
    for(int m=0;m<12;++m)
    {
        energy::MinuteDay minutes;
        energy::production(spec,m,nullptr,energy::Irradiance::Typical,0,nullptr,&minutes);
        auto simulate=[&](double soc,PVReference* reading)
        {
            for(int t=0;t<1440;++t)
            {
                const auto& row=minutes[t];
                const double load=energy::homeW(t/60);
                const double surplus=std::max(0.,row.pv-load)+row.captureW;
                const double charge=std::min({surplus,1800.,(usable-soc)*60./inlet});
                const double need=std::max(0.,std::min(load,800.)-row.pv);
                const double testW=std::clamp(need,150.,800.);
                const double input=150./.716+(testW-150.)*(800./.835-150./.716)/650.;
                const double outLeg=testW/input/leg;
                const double output=surplus>0.?0.:std::min(need,soc*outLeg*60.);
                const double extra=surplus>0.?charge*std::min(1.,row.captureW/std::min(surplus,1800.)):0.;
                soc=std::clamp(soc+(charge*inlet-output/outLeg)/60.,0.,usable);
                if(reading)
                {
                    reading->generated+=(row.pv+extra)/60000.*weather::days[m];
                    reading->used+=std::min(load,row.pv+extra-charge+output)/60000.*weather::days[m];
                }
            }
            return soc;
        };
        double lo=0.,hi=usable;
        for(int i=0;i<60;++i)
        {
            const double mid=(lo+hi)*.5;
            if(simulate(mid,nullptr)>mid) lo=mid;
            else hi=mid;
        }
        assert(std::abs(simulate(hi,&result)-hi)<1.e-7);
    }
    return result;
}

void energyChecks()
{
    mixedTiltChecks();
    int profiles=0;
    for(int city=0;city<3;++city)
    {
        auto compare=[&](int tilt,int watts,int yaw)
        {
            const auto& reference=atlas::lookup(city,tilt,watts,yaw);
            const auto result=hourlyReference({city,tilt,watts,1,{yaw}},true);
            for(int m=0;m<12;++m) assert(std::abs(result.pvKWh[m]-reference.pvKWh[m])<.000501);
            for(int h=0;h<24;++h) assert(std::abs(result.juneW[h]-reference.juneW[h])<.05001);
            for(int q=0;q<5;++q)
            {
                assert(std::abs(result.usedKWh[q]-reference.usedKWh[q])<.000501);
                assert(wholeEuros(result.usedKWh[q])==wholeEuros(reference.usedKWh[q]));
            }
            ++profiles;
        };
        compare(90,250,0);
        for(int tilt:{20,25,30,35,40,45,60,65,70,75,90})
            for(int wp:{450,480,500,900,960,1000,1350,1440,1500,1800,1920,2000})
                for(int az=0;az<(tilt==20?360:1);az+=15) compare(tilt,wp,az);
    }
    assert(profiles==1227);
    // Isolate conversion against the original atlas; temperature has its own tests.
    storagecycle::setTemperatureEnabled(false);
    Game g;
    g.cfg=Build{Site::Garden,0,2,4};
    // The independently computed atlas below is front-only. Rear production
    // is exercised separately against exposed and opaque mounting surfaces.
    g.cfg.rearEnabled=false;
    const int az[]={270,90,0,180};
    for(int i=0;i<4;++i) g.cfg.pose[i].yaw=az[i];
    const double closeRows=g.cfg.forecast().total;
    // The independent orientation-only atlas assumes four isolated faces.
    // Space these synthetic probes beyond even the longest modelled shadow.
    for(int i=0;i<4;++i) g.cfg.pose[i].across=(i-1.5)*1200.;
    assert(closeRows<g.cfg.forecast().total);
    g.finish();
    auto& r=g.review;
    // Independent simulate() and dayModel() references: München, four
    // orientations, 20°, normal weather, 800 W limit, 2.688 kWh, 3200 kWh load.
    // The generation series retain 94.5% before clipping. Re-run dispatch
    // for self-consumption, since the battery and load do not scale with PV.
    const double pv[]={1655.4838453107,1610.8992637808,1539.5123363009,891.6984640371};
    // Hourly reference integrates the 800 and 3600 W branches separately.
    // Recover surplus only while charging (1800 W max, 95% per leg).
    const double generated[]={1766.8590744419,1704.0026855665,1603.2312367537,891.6984640371};
    const double used[]={1652.0684206943,1615.2920410617,1542.3600505421,888.4076637286};
    const double day[]={7.5938795295,7.4421922379,7.1927605084,4.3306420348};
    const double overnight[]={1.3884156658,1.3331889569,1.2498646471,0.6943692484};
    const double live[]={724.6450972531,719.6975708750,712.2762813077,481.4142191279};
    const double single[]={238.9304862970,244.6234802906,266.2978081997,212.9766634684};
    PVReference referenceYear[4]{};
    r.hour=803./60.;
    r.display(g.cfg,g.meter);
    for(int j=0;j<4;++j)
    {
        auto oldSpec=r.estimate[j].spec;
        assert(oldSpec.inputs.moduleIndex==j);
        oldSpec.conversion=.86; // Archived reference before model-specific inverter losses.
        oldSpec.storage={};
        oldSpec.inputs={};
        const auto before=hourlyReference(oldSpec);
        assert(std::abs(before.total-pv[j])<eps);
        energy::Raw legacySamples;
        const auto legacyDay=energy::production(oldSpec,r.month,&legacySamples);
        energy::Daylight old;
        old.build(oldSpec,r.month,legacySamples);
        assert(std::abs(old.wattHours(old.ac,0.,24.)*.001-day[j])<eps);
        assert(std::abs(old.at(old.ac,r.hour)-live[j])<eps);
        if(j==0) for(int k=0;k<4;++k) assert(std::abs(old.at(old.panels[k],r.hour)-single[k])<eps);
        assert(std::abs(old.wattHours(old.ac,18.75,14.5)*.001-overnight[j])<eps);
        if(!j)
        {
            assert(std::abs(legacyDay.h[9].pv-616.5114972931)<eps);
            assert(std::abs(legacyDay.h[17].pv-512.0537527030)<eps);
        }
        assert(std::abs(before.generated(1)-generated[j])<eps && std::abs(before.usedKWh[1]-used[j])<eps);
        referenceYear[j]=solarbankReference(r.estimate[j].spec);
        assert(std::abs(r.estimate[j].generated(1)-referenceYear[j].generated)<eps);
        assert(std::abs(r.estimate[j].usedKWh[1]-referenceYear[j].used)<eps);
        const auto& clock=r.curves[j];
        assert(std::abs(r.windowWh[j]-clock.wattHours(clock.ac,0.,24.))<eps);
        assert(std::abs(r.now[j]-clock.at(clock.ac,r.hour))<eps);
        assert(std::abs(r.module[j]-r.curves[0].at(r.curves[0].panels[j],r.hour))<eps);
        assert(r.estimate[j].spec.count==4 && r.estimate[j].spec.watts==Review::nameplate[j]);
    }
    assert(std::abs(g.year()-referenceYear[0].generated)<eps && std::abs(g.usedYear()-referenceYear[0].used)<eps);
    assert(r.days[0].h[9].module[0]>r.days[0].h[9].module[1]);
    assert(r.days[0].h[17].module[0]<r.days[0].h[17].module[1]);
    r.start=75; r.end=37; // 18:45 to 09:15
    r.display(g.cfg,g.meter);
    for(int j=0;j<4;++j) assert(std::abs(r.windowWh[j]-r.curves[j].wattHours(r.curves[j].ac,18.75,14.5))<eps);
    r.hour=22.; r.mark(true);
    r.scrub(16); r.mark(false);
    assert(r.length()==4. && r.hour==22. && r.running);
    r.advance(7.*4.5);
    assert(std::abs(r.hour-22.5)<eps);
    r.play(); r.advance(7.);
    assert(std::abs(r.hour-22.5)<eps);
    r.display(g.cfg,g.meter);
    assert(r.now[0]==0. && r.sun().up<0.);
    r.start=r.end=0;
    for(int m=0;m<12;++m)
    {
        r.month=m;
        for(int t=0;t<96;++t)
        {
            r.hour=t*.25;
            r.display(g.cfg,g.meter);
            double sum=0.;
            for(double value:r.module) { assert(value>=0.); sum+=value; }
            assert(r.now[0]<800.+eps && std::abs(sum-r.now[0]-r.limited-r.captured)<eps && r.limited>=0.);
            assert(std::abs(g.meter.pv+g.meter.charge-r.now[0]-r.captured)<eps);
            if(r.sun().up<=0.) assert(sum==0.);
        }
    }
    assert(std::abs(g.usedYear()-referenceYear[0].used)<eps);
    storagecycle::setTemperatureEnabled(true);
    std::printf("PASS: %d independent annual curves, mixed orientation, four products, 1152 clock samples\n",profiles);
}

void toolChecks()
{
    for(bool fast:{false,true}) for(int type=0;type<3;++type)
    {
        const bool anchor=type==1,clamp=type==2;
        auto prior=solarwork::Ratchet(0.,fast,anchor,clamp);
        for(int i=1;i<=1000;++i)
        {
            const double t=i*.001;
            const auto pose=solarwork::Ratchet(t,fast,anchor,clamp);
            assert(pose.Drilling==(anchor && t<.48));
            if(pose.Drilling)
            {
                assert(pose.Bore>=prior.Bore && pose.Bore<=1.);
                assert(pose.Tip>=-4.60-eps && pose.Bridge==0.);
            }
            else
            {
                assert(pose.Tip>=pose.Head && pose.Head>=pose.Bridge);
                assert(pose.Bridge>=0. && (clamp || pose.Bridge==0.));
                assert(pose.Bore==(anchor?1.:0.));
                if(!prior.Drilling)
                {
                    assert(pose.Spin>=prior.Spin && pose.Head<=prior.Head);
                    if(pose.Spin>prior.Spin) assert(std::abs(pose.Tip-pose.Head)<eps);
                }
            }
            prior=pose;
        }
        assert(prior.Tip>4. && prior.Head==0. && prior.Bridge==0.);
    }
}

void crewChecks()
{
    int shortcuts=0,alignments=0;
    for(auto scene:{Site::Fence,Site::Balcony,Site::Wall,Site::Garden,Site::Tile,Site::Flat,Site::Park})
    {
        Game g;
        g.cfg={scene,scene==Site::Fence?3:1,scene==Site::Tile?8:2,
               scene==Site::Tile?10:scene==Site::Balcony || scene==Site::Fence?2:4};
        g.start();
        g.paid=true;
        g.receipt.schedule.runs=1;
        int completed=0,aligned=0;
        auto check=[&]()
        {
            if(!completed)
            {
                assert(!g.canFinishPanels());
                if(!g.rigging() && !g.fastener) assert(!g.batchable() && !g.crew());
                return;
            }
            assert(g.canFinishPanels() && g.batchable() && g.index==completed);
            Game team=g;
            const int remaining=team.cfg.count-completed;
            assert(team.beginCrewMotion() && !team.beginCrewMotion() && !team.crew());
            assert(!team.advanceCrewMotion(0.) && team.crewProgress(0,remaining)==0.);
            assert(!team.advanceCrewMotion(.5) && team.crewProgress(0,remaining)>0.);
            assert(team.crewProgress(remaining-1,remaining)<1. && team.index==completed);
            assert(!team.advanceCrewMotion(.49) && !team.crew() && team.index==completed);
            assert(team.advanceCrewMotion(.01) && !team.advanceCrewMotion(1.));
            assert(team.crew()==remaining && team.index==team.cfg.count && team.rig.finished());
            assert(team.step==(team.cfg.storage()>0.?Step::Battery:Step::Unit));
            assert(!team.driver && !team.carrying() && !team.detail && !team.fastener);
            assert(!team.torque && !team.wallTravel && !team.placement && team.aligned());
            assert(!team.linkedMask && !team.seatedPorts && !team.links && team.score()==g.score());
            assert(!team.canFinishPanels() && !team.crew() && !team.cablePending());
            if(team.step==Step::Battery) assert(team.use(true,1.,true)==Result::Ok);
            assert(team.step==Step::Unit && team.use(true,1.,true)==Result::Ok);
            assert(team.cablePending() && !team.crew() && !team.links);
            ++shortcuts;
            if(g.step==Step::Align) ++alignments;
        };
        for(int tick=0;tick<800 && g.step<Step::Battery;++tick)
        {
            check(); // including the transient lift, tray and wall animations
            if(g.wallTravel>0.) g.tick(1.);
            if(g.step==Step::Climb) { g.climb(g.cfg.rungs()); continue; }
            if(g.step==Step::Rising) { g.tick(4.); continue; }
            const bool handling=!g.rigging() && g.step>=Step::Frame && g.step<=Step::Brace;
            const auto prior=g.index;
            if(g.step==Step::Align)
            {
                assert(!g.aligned());
                ++aligned;
                g.adjust(-g.shiftU,-g.shiftV,-g.skew);
            }
            if(g.fastening())
            {
                if(!g.driver && !g.cfg.fence()) g.tool();
                assert(g.use(true,.1,true)==Result::Ok && g.detail);
                check();
                assert(g.use(true,4.,false)==Result::Ok);
            }
            else assert(g.use(true,0.,true)==Result::Ok);
            if(handling && g.index!=prior) ++completed;
        }
        assert(completed==g.cfg.count && aligned==completed && !g.canFinishPanels());
    }
    assert(alignments>=levelCount);
    std::printf("PASS: %d mechanical shortcuts across seven sites including %d alignments, cable work retained\n",
                shortcuts,alignments);
}

int main()
{
    // The reference figures below describe conversion alone. The storage's
    // own draw has its own test, StandbyTests.
    solar::storagecycle::setOwnDrawEnabled(false);
    toolChecks();
    rigChecks();
    crewChecks();
    energyChecks();
    freeLayout();
    Career career;
    assert(career.unlocked()==0 && !career.purchase(0));
    assert(career.award(Site::Fence,90,1000.)==379 && career.unlocked()==1);
    assert(career.award(Site::Fence,100,900.)==0 && career.award(Site::Fence,80,1200.)==76);
    assert(career.best[0]==100 && career.credited[0]==455);
    assert(career.purchase(1) && !career.purchase(1) && career.coins==335 && career.owns(1));
    assert(career.award(Site::Fence,100,1200.)==0 && career.coins==335);
    assert(career.award(Site::Balcony,85,1000.)==379 && career.coins==714);
    assert(wholeEuros(0.)==0 && wholeEuros(-1.)==0);
    const double referencePV[]={1116.7*.945,1032.5*.945,965.3*.945};
    const int referenceCredit[]={367,344,328};
    for(int i=0;i<3;++i)
    {
        Game ref;
        ref.cfg.site=Site::Tile;
        ref.cfg.city=i;
        auto legacy=ref.cfg.spec();
        legacy.conversion=.86; // Published atlas predates brand-specific losses.
        legacy.inputs={};
        const auto prior=hourlyReference(legacy,true);
        assert(std::abs(prior.total-referencePV[i])<.1);
        assert(wholeEuros(prior.usedKWh[0])==referenceCredit[i]);
        assert(ref.year()==ref.cfg.forecast().total && ref.year()>0.);
        assert(ref.usedYear()==ref.cfg.forecast().usedKWh[0]);
    }
    for(int scene=0;scene<levelCount;++scene)
        for(int panel=0;panel<3;++panel)
            for(int unit=0;unit<4;++unit)
                for(int count:{1,2,3,4})
                {
                    Build cfg{static_cast<Site>(scene),panel,unit,count};
                    if(cfg.fence() && (unit!=0 || count>2 || panel!=0)) continue;
                    if(cfg.park() && (unit!=1 || count!=4)) continue;
                    if(count>cfg.inputs() || count>cfg.maxCount())
                    {
                        Game g; g.cfg=cfg; assert(!g.siteAvailable()); g.start(); assert(g.cfg.count==2);
                        continue;
                    }
                    if(cfg.wall()) for(int angle:{60,65,70,75})
                    {
                        cfg.wallAngle=angle;
                        if(cfg.count>1) assert(std::abs(cfg.center(1).y-cfg.center(0).y-cfg.width()-2.)<eps);
                        play(cfg);
                    }
                    else if(cfg.tile()) for(int angle:{20,25,30,35,40,45}) { cfg.roofAngle=angle; play(cfg); }
                    else if(cfg.balcony()) for(int angle:{60,65,70,75,90}) { cfg.wallAngle=angle; play(cfg); }
                    else play(cfg);
                }
    std::printf("PASS: %d rig placements and fasteners before panel handling\n",pieces);
    std::printf("PASS: %d routes, %d reachability checks, %d fasteners, %d climbs, %d simulated minutes\n",
                routes,actions,holds,climbs,routes*3*1440);
    std::printf("PASS: %d site / station / policy forecasts, prior-credit deltas and purchases\n",forecasts);
}
