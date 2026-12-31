#include "../Source/Solarwerk/SolarCalculation.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <limits>

using namespace solar;
static bool near(double a,double b) { return std::abs(a-b)<1.e-7; }

static void balance(const TestBench& test)
{
    const auto detail=calculation::trial(test,1234.);
    assert(detail.count==3 && !test.upgradeView());
    assert(detail.year==(test.days==365 && test.intervals()==1 && test.finished()));
    for(int col=0;col<3;++col)
    {
        const auto& row=detail.col[col];
        const auto& ledger=test.live(col).total;
        assert(near(row.raw()+row.creditCorrection(),ledger.euro()));
        assert(near(row.tariffCorrection(),ledger.evGridCorrection));
        assert(near(row.creditCorrection(),ledger.evRateCorrection));
        assert(near(row.bill,ledger.gridCost()));
        assert(near(row.coverage(),test.columns[col].coverage()));
        assert(near(row.storage.ownWh,test.live(col).ownDrawWh));
        assert(row.storageLoss()>-1.e-7);
        if(!detail.year) assert(row.years<0. && row.extraYears<0.);
        else if(row.priced) assert(near(row.years,economics::payback(row.price,test.columns[col].saved)));
        const auto& c=test.columns[col];
        const auto& s=test.live(col);
        const auto& b=test.setup(col);
        assert(c.cycle.calibrated==bool(b.spec().storage.count));
        if(c.cycle.calibrated)
        {
            assert(c.cycle.source==TestBench::StorageCycle::LabReference);
            assert(std::string_view(c.cycle.reference)==(b.spec().storage.path==storagecycle::Path::AC?"AC":"PV"));
        }
        assert(c.wh==b.storage() && c.ac==b.acLimitW() && c.unit==b.unit && c.stations==b.stationCount());
        assert(s.currentBuild(b) && s.stored>=0. && s.stored<=c.wh);
        assert(c.coverage()>=0. && c.coverage()<=100.001);
        assert(near(c.demand,c.used+c.imported+c.unmet));
        assert(near(c.pv+c.discharge,c.used+c.exported+c.charge));
        assert(near((c.startWh+s.acceptedWh-s.withdrawnWh)*.001,s.stored*.001));
        assert(s.acceptedWh<=c.charge*1000.+1.e-7 && s.withdrawnWh+1.e-7>=c.discharge*1000.);
        if(!b.spec().storage.count && !b.spec().storage.thermal)
        {
            const double leg=std::sqrt(c.cycle.roundTrip);
            // The generic leg holds on the way in, and on the way out from a
            // quarter of the discharge limit. Below that the awake draw of
            // the unit takes a share, so the cells give at least this much.
            assert(near(s.acceptedWh*.001,c.charge*leg));
            if(b.spec().storage.awakeW>0.) assert(s.withdrawnWh*.001+1.e-9>=c.discharge/leg);
            else assert(near(c.startWh*.001+c.charge*leg-c.discharge/leg,s.stored*.001));
        }
        double self=0.,grid=0.;
        for(int i=0;i<test.slices();++i)
        {
            self+=c.local[i];
            grid+=c.grid[i];
            assert(c.local[i]+c.grid[i]<=test.peak()+1.e-9);
        }
        assert(near(self,c.used) && near(grid,c.imported));
        assert(s.year==test.live().year && s.month==test.live().month && s.day==test.live().day &&
               s.days==test.live().days && near(s.hour,test.live().hour));
    }
}

static void followReference(const TestBench& test,const Life& start,int col)
{
    Life reference=start;
    const auto& b=test.setup(col);
    const auto& c=test.columns[col];
    const auto& s=test.live(col);
    reference.advance(b,c.policy,test.elapsed);
    const auto& a=reference.total;
    const auto& z=start.total;
    assert(near(c.startWh,std::min(start.stored,b.storage())));
    assert(near(c.pv,a.pv-z.pv) && near(c.used,a.used-z.used));
    assert(near(c.imported,a.gridIn-z.gridIn) && near(c.exported,a.gridOut-z.gridOut));
    assert(near(c.demand,a.load-z.load) && near(c.saved,a.euro()-z.euro()));
    assert(s.year==reference.year && s.month==reference.month && s.day==reference.day);
    assert(near(s.hour,reference.hour) && near(s.stored,reference.stored));
    assert(near(s.ev.stored,reference.ev.stored) && s.ev.home==reference.ev.home);
    assert(near(s.ev.total.km,reference.ev.total.km-start.ev.total.km));
}

static void runningHousehold()
{
    TestBench test;
    Build b{Site::Garden,0,2,4};
    b.peer=4; b.third=2; b.dock=0;
    b.pack=1; b.packs=1; b.peerPack=2; b.peerPacks=3; b.thirdPack=1; b.thirdPacks=2;
    b.pose[1].yaw=21;
    b.headingDeg=-25;
    b.items=1;
    b.decor[0]={Item::Maple,{Face::Ground,180.,-75.},0};
    b.decor[0].heightCm=870.;
    Life home;
    home.begin(b,Policy::Self,2028,2,28,5.25);
    assert(home.setWatts(0,245));
    home.setMode(0,1);
    home.shiftMinutes(1,true,13);
    home.furnishings=1;
    home.apps[home.installed]=Life::Appliance(84,livingFloor(b));
    EVConfig car;
    car.enabled=true;
    car.mode=EVMode::Cheap;
    assert(home.setEV(car));
    home.advance(b,Policy::Self,8.);
    home.stored=7140.;
    home.snow=true; home.meltHours=12.;
    home.incidents=1;
    home.advance(b,Policy::Self,0.);
    const auto original=home;
    test.open(b,Policy::Self,home,false,4);
    assert(!test.demo && test.previousView==4 && test.days==30 && test.choices()>=3);
    assert(!test.period(15) && !test.cycle(-1,1) && !test.cycle(3,1) && !test.cycle(0,0));
    assert(test.city()==b.city && test.watts()==b.count*b.watts() && test.horizon()==720.);
    assert(test.day()==28 && test.month()==2 && test.year()==2028 && near(test.hour(),13.25));
    assert(test.progress()==0. && !test.paused && test.speed==3600 && !test.finished());
    for(int i=0;i<3;++i)
    {
        const auto& system=test.setup(i);
        const auto& sim=test.live(i);
        assert(system.storage()==b.storage() && system.stationCount()==3 && system.peerPacks==3);
        assert(system.pose[1].yaw==21 && system.headingDeg==-25 && system.decor[0].heightCm==870.);
        assert(sim.stored==7140. && sim.ev.stored==home.ev.stored && !sim.ev.home);
        assert(sim.snow && sim.meltHours==12. && sim.load==home.load && sim.pv==home.pv);
        assert(sim.installed==home.installed && sim.furnishings==1 && sim.apps[0].watts==245);
        assert(sim.apps[1].from()==home.apps[1].from() && sim.ev.cfg.mode==EVMode::Cheap);
        assert(sim.total.pv==0. && sim.ev.total.km==0.);
    }
    test.tick(.75);
    assert(near(test.elapsed,.75) && test.live().hour==14.);
    test.toggle();
    test.tick(50.);
    assert(test.paused && near(test.elapsed,.75));
    test.toggle();
    assert(test.faster()==21600 && test.faster(-1)==3600);
    test.tick(std::numeric_limits<double>::quiet_NaN());
    test.tick(-1.);
    test.advance(49.125);
    assert(near(test.elapsed,49.875) && test.live().month==3);
    for(int i=0;i<3;++i) followReference(test,original,i);
    assert(test.columns[0].saved==test.columns[2].saved);
    test.toggle();
    // Alter every station in different copies. The original and other
    // columns keep their own stacks, including the third head's packs.
    assert(test.battery(0,1,1) && test.setup(0).peerPacks==4);
    assert(test.battery(1,-1,2) && test.setup(1).thirdPacks==1);
    assert(test.battery(2,1) && test.setup(2).packs==2);
    assert(test.setup(1).peerPacks==3 && test.setup(0).thirdPacks==2 && test.setup(0).packs==1);
    assert(!test.canBattery(0,3) && !test.battery(1,1,-1));
    assert(test.policy(2) && test.columns[2].policy==Policy::Reserve);
    assert(test.cycle(0,1) && test.columns[0].stations==1 && test.setup(0).packs==0);
    assert(test.columns[0].startWh==test.setup(0).storage());
    assert(test.paused && near(test.elapsed,49.875));
    for(int i=0;i<3;++i) followReference(test,original,i);
    balance(test);
    assert(test.restore(0) && test.columns[0].stations==3 && test.columns[0].startWh==7140.);
    test.reset();
    assert(test.columns[2].policy==Policy::Reserve && test.setup(1).thirdPacks==1);
    assert(!test.paused && test.elapsed==0. && test.live().snow);
    for(int period:{1,7,30})
    {
        assert(test.period(period) && test.slices()==(period==1?24:period));
        test.finish();
        assert(test.finished() && test.progress()==1. && test.paused && test.elapsed==24.*period);
        for(int i=0;i<3;++i) followReference(test,original,i);
        balance(test);
        test.tick(2.);
        assert(test.finished());
        test.toggle();
        assert(!test.paused && test.elapsed==0.);
    }
    assert(test.period(365));
    assert(!test.restart(2027,1,1,std::numeric_limits<double>::quiet_NaN()));
    assert(test.restart(2027,2,31,9.75));
    assert(test.year()==2027 && test.month()==2 && test.day()==28 && test.hour()==9.75);
    assert(test.horizon()==365.*24. && test.elapsed==0. && !test.live().snow);
    assert(test.setup(1).thirdPacks==1 && test.columns[2].policy==Policy::Reserve);
    for(int col=0;col<3;++col)
    {
        const auto& s=test.live(col);
        assert(s.apps[0].watts==245 && s.furnishings==1 && s.stored==7140.);
        assert(s.ev.cfg.enabled && s.ev.stored==home.ev.stored);
        assert(s.year==2027 && s.month==2 && s.day==28 && s.hour==9.75);
    }
    test.advance(24.);
    assert(test.live().month==3 && test.live().day==1);
    assert(test.restart(2027,3,1,8.5) && test.horizon()==366.*24.);
    assert(test.restart(home.year,home.month,home.day,home.hour));
    assert(test.live().snow && test.live().meltHours==12.);
    test.advance(49.875);
    for(int i=0;i<3;++i) followReference(test,original,i);
    assert(home.stored==original.stored && home.ev.stored==original.ev.stored &&
           home.total.euro()==original.total.euro() && home.hour==original.hour && home.meltHours==12.);
    assert(b.unit==2 && b.packs==1 && b.peerPacks==3 && b.thirdPacks==2 && b.dock==0);
}

static void mapComparison()
{
    const int powers[]={5,6,8,10,12},maximum[]={9000,11000,14600,18000,22000};
    const int cost[]={77900,89900,94900,111900,122900},kits[]={0,334900,569900,804900};
    const double eu[]={.975,.977,.98,.981,.982};
    Life home;
    TestBench test;
    int checked=0;
    for(int n:{12,15,16,18,19,22,23,24,25,29,30,31,36,37,40})
    {
        Build b{Site::Tile,0,26,n};
        const int recommended=n<=15?5:n<=18?6:n<=24?8:n<=30?10:12;
        assert(b.systemOK() && b.map0KW()==recommended);
        test.open(b,Policy::Self,home,false,4);
        bool seen[5]{};
        for(int i=0;i<test.choices();++i)
        {
            const auto& trial=test.setup(1);
            if(trial.map0())
            {
                const int ix=trial.map0Index();
                assert(ix>=0 && ix<5 && !seen[ix] && trial.systemOK() && trial.strings()==2);
                seen[ix]=true;
                assert(test.acMaximum(1)==powers[ix]*1000 && test.batteryLimit(1)==3);
                if(trial.map0KW()!=recommended) assert(test.renderSource(1)==1); // different rating on the case
                assert(!test.setBattery(1,-1,4) && !test.setBattery(1,0,1));
                for(int q=0;q<4;++q)
                {
                    if(q!=trial.map0Modules()) assert(test.setBattery(1,-1,q));
                    const auto spec=trial.spec();
                    assert(trial.unit==26+q && trial.map0KW()==powers[ix] && trial.storage()==6900*q && test.columns[1].wh==6900*q);
                    assert(spec.dcInputW==maximum[ix] && spec.dcChargeW==3500*q && near(spec.conversion,.86*eu[ix]/.93888));
                    assert(devicePrice(trial)==cost[ix]+kits[q] && trial.systemOK() && test.batteryPacks(1)==q);
                    if(trial.acLimitW()!=1000*powers[ix]) assert(test.requestAC(1,1000*powers[ix]) && test.signAC(1,1000*powers[ix]));
                    assert(test.live(1).backupW()==std::min(3500*q,1000*powers[ix]));
                    ++checked;
                }
                assert(test.battery(1,1) && trial.unit==26 && test.columns[1].ac==800);
            }
            assert(test.cycle(1,1));
        }
        for(int ix=0;ix<5;++ix) assert(seen[ix]==(n*500<=maximum[ix]));
        assert(test.setup(0).map0KW()==recommended && test.setup(0).unit==26 && test.setup(1).map0KW()==recommended);
        test.advance(24.);
        balance(test);
    }
    std::printf("PASS MAP0: %d comparison configurations with module count, price, EU efficiency, charging and AC limits\n",checked);
}

static void equipment()
{
    Build b{};
    Life home;
    TestBench test;
    for(int n:{1,2,3,4,5,6,7,8,9,11,12,13,21,30,40})
    {
        test.open(b,Policy::Reserve,home,true,0,n,2,7);
        assert(test.demo && test.panels()==n && test.city()==2 && test.days==7 && test.choices()>=3);
        assert(test.columns[0].unit==test.columns[1].unit && test.columns[0].unit==test.columns[2].unit);
        assert(test.live().year==2027 && test.previousView==0 && !home.active);
        bool seen[deviceCount]{};
        for(int i=0;i<test.choices();++i)
        {
            const int unit=test.setup(0).unit;
            seen[unit]=true;
            assert(test.setup(0).systemOK());
            if(unit==20 || unit==21) assert(n>=12 && test.columns[0].ac==800 && test.acMaximum(0)==15000);
            if(unit==18 || unit==19)
            {
                const auto& rig=test.setup(0);
                assert(n>=4 && n<=(unit==18?8:6) && test.columns[0].stations==2);
                // Only an independent AC tower can take packs. Neither
                // microinverter has a battery port of its own.
                assert(!test.canBattery(0,1));
                if(test.canBattery(0)) assert(rig.pricedACTrial() && rig.stationPackCapacity(0,test.batteryPack(0))>0);
            }
            if(unit==2) assert(n<=8 && test.columns[0].stations==1 && test.columns[0].wh==2688);
            assert(test.cycle(0,1));
        }
        assert(seen[0]==(n<=2) && seen[17]==(n<=4) && seen[2]==(n<=8));
        assert(seen[18]==(n>=4 && n<=8) && seen[19]==(n>=4 && n<=6));
        assert(seen[4]==(n<=12) && seen[16]==(n<=12));
        assert(seen[22]==(n>=4 && n<=8) && seen[24]==seen[22]);
        assert(seen[3]==(n<=4) && seen[23]==(n<=4));
        assert(seen[20]==(n>=12) && seen[21]==(n>=12));
        assert(test.cycle(1,1) && test.cycle(2,-1) && test.period(1));
        test.finish();
        for(const auto& row:test.columns) assert(row.pv>0.);
        balance(test);
    }
    for(int id:{2,3,4,5,6,16})
    {
        b=Build{Site::Tile,0,id,4};
        test.open(b,Policy::Self,home,false,4);
        int combinations=0;
        for(int pack=0;pack<storagePackCount;++pack)
            for(int j=1;j<=stackLimit(id,pack);++j)
            {
                ++combinations;
                assert(test.battery(2,1));
                assert(test.setup(2).pack==pack && test.setup(2).packs==j);
                assert(test.columns[2].wh==batteryWh[id]+extensionWh(id,pack,j));
                assert(!test.setup(0).packs && !test.setup(1).packs);
            }
        assert(combinations && test.battery(2,1) && !test.setup(2).packs);
    }
    b=Build{Site::Tile,0,20,30};
    test.open(b,Policy::Self,home,false,4);
    assert(test.battery(1,1) && test.setup(1).unit==21 && test.columns[1].wh==13800);
    assert(test.live(1).backupW()==800. && test.requestAC(1,15000) && test.signAC(1,15000));
    assert(test.live(1).backupW()==7000. && test.battery(1,-1) && test.setup(1).unit==20);
    assert(test.columns[1].ac==800 && !test.signedAC(1));
    b.unit=b.hybrid(false);
    b.tigoMask=1;
    test.open(b,Policy::Self,home,false,4);
    assert(test.battery(1,1) && test.setup(1).unit==b.hybrid(true));
    for(int i=0;i<test.choices();++i)
    {
        assert(test.cycle(2,-1));
        assert(!test.setup(2).huawei() && test.setup(2).optimized(0));
    }
}

static void calendarJumps()
{
    using Jump=TestBench::Jump;
    TestBench test;
    assert(!test.jump(Jump::Day));
    Build b{Site::Garden,0,2,4};
    Life home;
    home.begin(b,Policy::Self,2027,2,12,13.+17./60.);
    for(int range:{1,7,30,365})
    {
        test.open(b,Policy::Self,home,false,4,2,0,range);
        assert(!test.jump(Jump(6)) && test.elapsed==0.);
        assert(test.cycle(1,1) && test.cycle(2,-1));
        const int speed=test.faster();
        if(range==1 || range==365) test.toggle();
        const bool paused=test.paused;
        auto check=[&](Jump jump,int y,int m,int d)
        {
            assert(test.jump(jump) && test.paused==paused && test.speed==speed);
            assert(!test.finished() && test.horizon()>test.elapsed && test.days==range);
            assert(test.slices()>=1 && test.slices()<=30);
            assert(test.live().year==y && test.live().month==m && test.live().day==d);
            assert(near(test.live().hour,home.hour));
            balance(test);
        };
        check(Jump::Day,2027,2,13);
        if(range==1) assert(test.intervals()==2 && test.horizon()==48.);
        check(Jump::ThreeDays,2027,2,16);
        check(Jump::FiveDays,2027,2,21);
        check(Jump::Week,2027,2,28);
        check(Jump::Month,2027,3,28);
        check(Jump::Year,2028,3,28);
        assert(test.elapsed==(16.+28.+366.)*24. && test.intervals()>1);
        for(int i=0;i<3;++i) followReference(test,home,i);
        const auto before=test.columns[0].pv;
        assert(test.restore(1) && test.columns[0].pv==test.columns[1].pv && near(test.columns[0].pv,before));
        balance(test);
        test.reset();
        assert(test.elapsed==0. && test.intervals()==1 && !test.paused && test.speed==speed);
        assert(test.live().day==12 && test.horizon()==range*24.);
    }
    assert(home.day==12 && home.total.pv==0.);
    assert(test.restart(2028,1,31,23.75) && test.period(1));
    test.finish();
    assert(test.finished() && test.paused && test.live().month==2);
    assert(test.jump(Jump::Month) && !test.finished() && test.paused);
    assert(test.live().month==3 && test.live().day==1 && near(test.live().hour,23.75));
    assert(test.toggle());
    test.tick(.125);
    assert(test.elapsed>30.*24.);
    assert(test.restart(2028,1,31,23.75) && test.jump(Jump::Month));
    assert(test.live().month==2 && test.live().day==29 && test.elapsed==29.*24.);
    assert(test.jump(Jump::Year) && test.live().year==2029 && test.live().month==2 && test.live().day==28);
    assert(test.restart(2027,12,31,7.25) && test.jump(Jump::Month));
    assert(test.live().year==2028 && test.live().month==1 && test.live().day==31);
    assert(test.restart(2099,12,31,0.) && test.period(365) && test.jump(Jump::Year));
    assert(test.live().year==2100 && test.live().day==31 && test.elapsed==365.*24.);
    assert(test.intervals()==2 && test.slices()==24 && test.sliceMonth(12)==12);
    assert(test.jump(Jump::Year) && test.intervals()==3 && test.sliceWidth()==2);
    balance(test);
    assert(test.period(365) && test.intervals()==1 && !test.elapsed);
    std::puts("TestBench jumps: 6 civil steps, 4 playback periods, retained speed, replay, 3 independent balances and leap rules.");
}

static void sharedViews()
{
    using Test=solar::TestBench;
    static_assert(Test::previewSize(960,540).height==240);
    static_assert(Test::previewSize(1280,720).width==582);
    static_assert(Test::previewSize(1920,720).height==320);
    static_assert(Test::previewSize(1440,810).width==654);
    static_assert(Test::previewSize(3840,2160).height==360);
    static_assert(Test::previewSize(0,0,240).height==240);
    int height=0,allocations=0;
    for(int width:{640,959,961,960,959,961,1280,1281,1280,1281,640,3840})
    {
        const auto size=Test::previewSize(width,1080,height);
        assert(size.height>=height && size.width>=std::min(width/1440.,1.)*654.);
        if(height!=size.height) ++allocations;
        height=size.height;
    }
    assert(allocations==3);
    TestBench test;
    assert(test.renderSource(0)==-1);
    Build b{Site::Garden,0,2,4};
    Life home;
    test.open(b,Policy::Self,home,false,0);
    auto plan=[&](int B,int C)
    {
        assert(test.renderSource(0)==0 && test.renderSource(1)==B && test.renderSource(2)==C);
        for(int i=0;i<3;++i) assert(test.renderSource(test.renderSource(i))==test.renderSource(i));
    };
    plan(0,0);
    assert(test.policy(2));
    plan(0,0); // different charge strategies do not change the mesh
    test.advance(24.);
    assert(test.columns[2].policy!=test.columns[0].policy);
    assert(test.cycle(0,1));
    plan(1,1); // B must now own a camera even though only A was edited
    assert(test.battery(2,1));
    plan(1,2);
    assert(test.battery(1,1));
    plan(1,1);
    auto annual=std::make_unique<TestBench>(test);
    annual->period(365);
    annual->finish();
    auto batch=std::make_unique<TestBench>(*annual);
    for(int col=0;col<3;++col) assert(annual->restore(col));
    assert(batch->restoreAll() && batch->elapsed==annual->elapsed && batch->finished() && batch->paused);
    balance(*batch);
    for(int col=0;col<3;++col)
    {
        const auto& a=annual->columns[col];
        const auto& b2=batch->columns[col];
        assert(a.pv==b2.pv && a.saved==b2.saved && a.charge==b2.charge && a.discharge==b2.discharge);
        assert(batch->live(col).stored==annual->live(col).stored && batch->renderSource(col)==0);
        for(int s=0;s<annual->slices();++s) assert(a.local[s]==b2.local[s] && a.grid[s]==b2.grid[s]);
    }
    assert(test.restore(0));
    plan(1,1);
    assert(test.restore(1));
    plan(0,2);
    assert(test.restore(2));
    plan(0,0);
    b.peer=4; b.third=2; b.dock=0;
    test.open(b,Policy::Self,home,false,0);
    assert(test.battery(2,1,2));
    plan(0,2);
    assert(test.battery(1,1,0));
    plan(1,2); // same total capacity, pack installed on a different tower
    assert(test.restore(1) && test.battery(1,1,2));
    plan(1,1);
    std::puts("TestBench rendering: 1 capture for 3 clones, 2 for a matching pair, 3 for distinct installations.");
}

static void packSelection()
{
    TestBench t;
    Build b{Site::Garden,0,2,4};
    b.peer=4; b.third=2; b.dock=0;
    Life h;
    h.begin(b,Policy::Self,2028,2,28,8.);
    h.stored=1100.;
    t.open(b,Policy::Self,h,false,0);
    t.toggle();
    assert(t.jump(TestBench::Jump::ThreeDays));
    const auto left=t.columns[0],right=t.columns[2];
    assert(t.batteryFamilies(1)==2 && t.batteryPack(1)==1 && t.batteryLimit(1)==5);
    assert(t.batteryFamily(1,1) && t.batteryPack(1)==2 && t.batteryPack(0)==1);
    assert(t.setup(1).pack==-1 && !t.columns[1].extraPacks && t.renderSource(1)==0);
    assert(!t.setBattery(1,3,2) && !t.setBattery(1,2,-1) && !t.setBattery(1,1,6) && !t.setBattery(1,2,1,3));
    assert(t.setBattery(1,2,5) && t.setBattery(1,1,4,1) && t.setBattery(1,2,3,2));
    assert(t.columns[1].extraPacks==12 && t.columns[1].wh==int(b.storage())+8*5024+4*2688);
    assert(t.columns[1].startWh==1100. && t.renderSource(1)==1 && t.renderSource(2)==0);
    assert(t.paused && t.elapsed==72. && t.columns[0].saved==left.saved && t.columns[2].saved==right.saved);
    balance(t);
    const auto result=t.columns[1].saved;
    t.reset(); t.advance(72.);
    assert(near(t.columns[1].saved,result) && t.batteryPacks(1)==5 && t.columns[1].extraPacks==12);
    for(int s=0;s<3;++s) assert(t.setBattery(1,-1,0,s));
    assert(!t.columns[1].extraPacks && t.batteryPack(1)==2 && t.setup(1).pack==-1);
    assert(t.columns[1].saved==t.columns[0].saved && t.restore(1) && t.batteryPack(1)==1);
    assert(!b.packs && !b.peerPacks && !b.thirdPacks && h.stored==1100. && !h.days);
    for(int id:{0,2,3,4,5,6,7,16,17})
    {
        Build setup{Site::Garden,0,id,2};
        t.open(setup,Policy::Self,Life{},false,0);
        for(int p=0;p<storagePackCount;++p)
        {
            const int limit=stackLimit(id,p);
            assert(!t.setBattery(1,p,limit+1));
            if(!limit) continue;
            assert(t.setBattery(1,p,limit) && t.columns[1].extraPacks==limit);
            assert(t.columns[1].wh==batteryWh[id]+limit*storagePacks[p].wh && t.setBattery(1,p,0));
        }
    }
    for(int unit:{10,20})
    {
        Build setup{Site::Tile,0,unit,18};
        t.open(setup,Policy::Self,Life{},false,0);
        assert(t.batteryLimit(2)==1 && t.batteryPack(2)==-1 && t.setBattery(2,-1,1));
        assert(t.columns[2].extraPacks==1 && t.columns[2].wh==(unit==20?13800:10000));
        assert(t.setBattery(2,-1,0) && !t.columns[2].wh);
    }
    std::puts("TestBench storage: direct limits, 3 heads, 3 isolated columns, fixed bundles and repeatable restart.");
}

static void trialRecovery()
{
    Build b{Site::Tile,0,20,18};
    b.widthStep=3;
    b.depthStep=2;
    b.meterLan=true;
    b.resetPose();
    Life home;
    home.begin(b,Policy::Self,2028,2,27,6.25);
    home.autoEvents=false;
    // A small threshold reaches payback before the trial opens.
    home.setInvestment(20,0);
    assert(home.previewDevice(b,home.items(),6,livingFloor(b)) && home.placeDevice(b));
    const int slot=home.installed-1;
    home.setMode(slot,1);
    home.advance(b,Policy::Self,50.);
    assert(home.removeDevice(slot) && home.removedTodayKWh[6]>0.);
    assert(home.recent.count==2 && home.paybackDay==0);
    TestBench t;
    t.open(b,Policy::Self,home,false,0);
    auto empty=[&]()
    {
        for(int i=0;i<3;++i)
        {
            const auto& trial=t.live(i);
            assert(!trial.recent.count && !trial.total.euro() && !trial.today.load);
            assert(!trial.removedCount[6] && !trial.removedKWh[6] && !trial.removedTodayKWh[6]);
            assert(trial.startMinute==Life::minuteOfDay(t.hour()) && trial.historyComplete);
            assert(trial.paybackDay==-1 && trial.paybackMinute==-1 && !trial.paybackInvestmentCents);
        }
    };
    empty();
    assert(t.setup(1).meterLan && t.renderSource(1)==0);
    assert(t.setBattery(1,-1,1) && t.setup(1).unit==21 && !t.setup(1).meterLan);
    assert(t.restart(2029,4,30,7.25));
    empty();
    assert(t.setBattery(1,-1,0) && t.setup(1).unit==20 && t.setup(1).meterLan);
    assert(t.renderSource(1)==0 && t.columns[1].ac==800);
    assert(t.restore(1) && t.installedAC(1) && t.restart(home.year,home.month,home.day,home.hour));
    empty();
    t.advance(24.);
    assert(t.live().recent.count==1 && t.live().paybackDay==-1);
    assert(t.columns[0].saved==t.columns[1].saved && home.recent.count==2 && home.paybackDay==0);
    assert(b.meterLan && home.removedCount[6] && home.removedTodayKWh[6]>0.);
    std::puts("TestBench recovery: household history isolated and original LAN meter restored after LUNA removal.");
}

static void storageCycles()
{
    using Cycle=TestBench::StorageCycle;
    struct Point { int unit,pack,packs; Cycle::Source source; double rate; };
    const Point points[]={
        {2,-1,0,Cycle::LabReference,.835}, {4,-1,0,Cycle::LabReference,.843},
        {5,-1,0,Cycle::LabReference,.899}, {7,-1,0,Cycle::LabReference,.826},
        {16,-1,0,Cycle::LabReference,.799}, {2,1,1,Cycle::LabReference,.835},
        {4,2,1,Cycle::LabReference,.843}, {2,2,1,Cycle::LabReference,.835},
        {4,1,1,Cycle::LabReference,.843}, {4,2,2,Cycle::LabReference,.843},
        {16,5,1,Cycle::LabReference,.799}, {6,-1,0,Cycle::LabReference,.838},
        {21,-1,0,Cycle::Standard,.9025}
    };
    for(const auto& item:points)
    {
        Build setup{Site::Garden,0,item.unit,4};
        setup.pack=item.pack;
        setup.packs=item.packs;
        const auto cycle=TestBench::measuredCycle(setup);
        assert(cycle.source==item.source && near(cycle.roundTrip,item.rate));
        assert(cycle.calibrated==(item.source==Cycle::LabReference));
        if(cycle.calibrated) assert(std::string_view(cycle.reference)==(item.unit==6?"AC":"PV"));
    }

    TestBench test;
    Build b{Site::Garden,0,2,4};
    Life home;
    home.begin(b,Policy::Self,2027,6,1,6.);
    home.autoEvents=false;
    home.stored=.1*b.storage();
    home.advance(b,Policy::Self,0.);
    test.open(b,Policy::Self,home,false,0,2,0,7);
    test.advance(49.125);
    test.toggle();
    const auto standard=test.columns[0];
    assert(!test.practice() && near(standard.cycle.roundTrip,.835));
    followReference(test,home,0);
    test.togglePractice();
    assert(test.practice() && test.paused && test.elapsed==49.125);
    for(const auto& row:test.columns)
    {
        assert(row.cycle.source==Cycle::LabReference && near(row.cycle.roundTrip,.835));
        // A mapped device uses the same measured path with practice on and off.
        assert(near(row.pv,standard.pv) && near(row.demand,standard.demand) && row.startWh==standard.startWh);
        assert(row.charge>0. && row.discharge>0. && near(row.discharge,standard.discharge));
        assert(row.used==test.columns[0].used && row.saved==test.columns[0].saved);
    }
    balance(test);
    test.togglePractice();
    assert(!test.practice() && test.paused && test.elapsed==49.125);
    for(int col=0;col<3;++col)
    {
        followReference(test,home,col);
        assert(test.columns[col].saved==standard.saved && test.columns[col].charge==standard.charge);
    }
    test.finish();
    test.togglePractice();
    assert(test.practice() && test.finished() && test.paused);
    assert(test.battery(0,1) && test.columns[0].cycle.source==Cycle::LabReference);
    assert(test.cycle(1,1) && test.setup(1).unit==4 && near(test.columns[1].cycle.roundTrip,.843));
    assert(test.battery(2,1) && test.battery(2,1));
    assert(test.columns[2].cycle.source==Cycle::LabReference && near(test.columns[2].cycle.roundTrip,.835));
    followReference(test,home,2);
    balance(test);
    test.togglePractice();
    for(int col=0;col<3;++col) followReference(test,home,col);
    assert(home.stored==.1*b.storage() && home.hour==6. && home.total.pv==0.);

    // Neither a direct path nor a station group inherits a single unit's loss.
    test.open(b,Policy::Direct,home,false,0,2,0,1);
    test.finish();
    test.togglePractice();
    assert(test.columns[0].charge==0. && test.columns[0].discharge==0.);
    followReference(test,home,0);
    b.peer=4; b.dock=0;
    test.open(b,Policy::Self,home,false,0,2,0,1,true);
    test.finish();
    for(int col=0;col<3;++col)
    {
        assert(test.columns[col].cycle.source==Cycle::LabReference);
        assert(near(test.columns[col].cycle.roundTrip,(2688.*.835+5024.*.843)/(2688.+5024.)));
        followReference(test,home,col);
    }
    // A new session always starts in Standard, including the free demo.
    test.open(b,Policy::Self,home,true,0);
    assert(!test.practice() && !test.columns[0].wh);
    test.togglePractice();
    assert(test.cycle(1,1) && test.cycle(2,1) && test.cycle(2,1));
    assert(test.restart(2027,6,5,9.) && test.period(1));
    test.finish();
    assert(test.practice() && !test.columns[0].wh && near(test.columns[1].cycle.roundTrip,.835)
           && near(test.columns[2].cycle.roundTrip,.843));
    balance(test);
}

static void clippedYield()
{
    // Independent simulate() reference: 12 south-facing 500 W modules in
    // Munich, June 13:00 to 14:00. All three weather classes hit 800 W.
    // A loss applied before the AC cap would still produce 800 W here.
    TestBench test;
    Build b{Site::Garden,0,4,12};
    Life home;
    home.begin(b,Policy::Self,2027,6,1,13.);
    test.open(b,Policy::Self,home,false,0,2,0,1);
    assert(test.cycle(1,1) && test.setup(1).unit==16);
    assert(test.policy(2));
    for(int pass=0;pass<2;++pass)
    {
        if(pass) test.togglePractice();
        else test.advance(1.);
        for(int col=0;col<3;++col)
        {
            const auto& setup=test.setup(col);
            assert(setup.watts()==500 && setup.acLimitW()==800.);
            const auto& row=test.columns[col];
            assert(near(setup.juneW(13),800.) && row.pv>.800 && row.pv<=.800+row.charge+1.e-7);
            assert(row.charge>0. && row.charge<=setup.spec().dcChargeW*.001+1.e-7);
            double sum=0.;
            for(int i=0;i<setup.count;++i) sum+=test.live(col).module[i];
            assert(sum>800. && near(test.live(col).pv,sum) && sum-test.live(col).charge<=800.+1.e-7);
        }
        balance(test);
    }
    test.open(b,Policy::Direct,home,false,0,2,0,1);
    test.advance(1.);
    assert(near(test.columns[0].pv,.800) && test.columns[0].charge==0.);
}

static void acLimits()
{
    TestBench t;
    assert(!t.requestAC(0,800) && !t.signAC(0,900) && !t.acMaximum(0));
    Build b{Site::Garden,0,4,12};
    Life home;
    home.begin(b,Policy::Direct,2027,6,1,13.);
    assert(home.setWatts(0,3000));
    home.setMode(0,1);
    t.open(b,Policy::Direct,home,false,0,2,0,1);
    t.advance(1.);
    const auto ref=t.columns[0];
    assert(near(ref.pv,.800) && t.acMaximum(0)==2500 && t.acMaximum(-1)==0);
    for(int watts:{-100,0,99,150,800,2501,2600}) assert(!t.requestAC(1,watts));
    assert(!t.requestAC(-1,900) && !t.requestAC(3,900));
    assert(t.requestAC(1,2500) && t.pendingColumn()==1 && t.pendingAC()==2500);
    assert(!t.signAC(0,2500) && !t.signAC(1,2400) && !t.signedAC(1));
    assert(t.columns[1].ac==800 && near(t.columns[1].pv,ref.pv) && near(t.columns[1].saved,ref.saved));
    t.cancelAC();
    assert(!t.signAC(1,2500) && t.pendingColumn()==-1 && !t.pendingAC());
    assert(t.requestAC(1,2500) && t.signAC(1,2500) && !t.signAC(1,2500));
    assert(t.signedAC(1) && t.columns[1].ac==2500 && !t.installedAC(1));
    assert(t.requestAC(2,400) && !t.pendingAC() && t.columns[2].ac==400);
    const auto& a=t.columns[0]; const auto& high=t.columns[1]; const auto& low=t.columns[2];
    assert(t.elapsed==1. && a.ac==800 && near(a.pv,ref.pv) && near(a.saved,ref.saved));
    assert(near(low.pv,.400) && high.pv>a.pv && high.saved>a.saved && low.saved<a.saved);
    assert(t.renderSource(1)==0 && t.renderSource(2)==0);
    std::printf("AC A/B/C %d/%d/%d W: %.4f/%.4f/%.4f kWh and %.4f/%.4f/%.4f EUR.\n",
        a.ac,high.ac,low.ac,a.pv,high.pv,low.pv,a.saved,high.saved,low.saved);
    t.advance(4.);
    balance(t);
    for(int i=0;i<3;++i) followReference(t,home,i);
    assert(t.requestAC(1,1400) && t.columns[1].ac==2500 && t.signAC(1,1400));
    assert(t.requestAC(1,800) && !t.signedAC(1) && near(high.saved,a.saved));
    assert(t.requestAC(0,100) && a.ac==100 && t.restore(0) && a.ac==800);
    assert(t.requestAC(0,2300) && t.requestAC(1,2300) && !t.signAC(0,2300));
    assert(t.signAC(1,2300) && t.batteryFamily(1,1) && high.ac==800 && !t.signedAC(1));
    assert(t.requestAC(1,2500) && t.setBattery(1,2,1) && !t.pendingAC() && !t.signAC(1,2500));
    assert(t.acMaximum(1)==2500 && t.requestAC(1,2500) && t.signAC(1,2500));
    assert(t.setBattery(1,1,1) && !t.signedAC(1) && high.ac==800);
    assert(t.requestAC(1,2000) && t.cycle(1,1) && !t.signAC(1,2000));
    assert(t.setup(1).unit==16 && t.acMaximum(1)==2500 && !t.requestAC(1,3000));
    assert(t.setBattery(1,5,1) && t.acMaximum(1)==3000);
    assert(t.requestAC(1,3000) && t.signAC(1,3000) && high.ac==3000);
    assert(t.setBattery(1,5,2) && !t.signedAC(1) && high.ac==800 && t.acMaximum(1)==3000);
    assert(t.requestAC(1,3000) && t.setBattery(1,-1,0) && !t.signAC(1,3000) && t.acMaximum(1)==2500);
    assert(t.requestAC(1,2200) && t.restore(1) && !t.signAC(1,2200));
    assert(t.requestAC(1,2500));
    t.open(b,Policy::Direct,home,false,0);
    assert(!t.signAC(1,2500) && !t.signedAC(1) && !t.pendingAC());
    assert(b.acLimitW()==800 && home.total.pv==0. && home.hour==13. && home.currentBuild(b));
    Build pro{Site::Tile,0,15,40};
    home.begin(pro,Policy::Self,2027,6,1,13.);
    t.open(pro,Policy::Self,home,false,0);
    assert(t.installedAC(0) && !t.signedAC(0) && a.ac==20000);
    assert(t.requestAC(0,800) && !t.installedAC(0) && t.setup(0).spec().dcInputW==40000.);
    assert(t.requestAC(0,20000) && a.ac==800 && t.signAC(0,20000) && t.signedAC(0));
    assert(t.restore(0) && t.installedAC(0) && !t.signedAC(0));
    assert(t.cycle(1,1) && high.ac==800 && !t.installedAC(1));
    assert(t.requestAC(1,t.acMaximum(1)) && t.signAC(1,t.acMaximum(1)));
    assert(t.cycle(1,1) && high.ac==800 && !t.signedAC(1));
    t.open(pro,Policy::Direct,home,true,0,40);
    assert(t.acMaximum(0)==12000 && t.setup(0).map0KW()==12 && !t.installedAC(0) && a.ac==800 && t.restore(0) && a.ac==800);
    assert(home.currentBuild(pro) && pro.acLimitW()==20000.);
}

static void e2700Comparison()
{
    TestBench t;
    Build b{Site::Garden,0,2,8};
    Life home;
    for(bool night:{false,true})
    {
        const auto mode=night?Policy::Self:Policy::Direct;
        home.begin(b,mode,2027,6,1,night?0.:13.);
        home.stored=b.storage();
        assert(home.setWatts(0,3000));
        home.setMode(0,1);
        t.open(b,mode,home,false,0,2,0,1);
        t.advance(.5);
        const auto& a=t.columns[0]; const auto& c=t.columns[2];
        assert(c.unit==2 && !c.extraPacks && c.ac==800 && t.acMaximum(2)==1200);
        assert(!t.requestAC(2,1500) && !t.requestAC(2,1300) && t.requestAC(2,1200));
        assert(c.ac==800 && near(c.saved,a.saved) && !t.signAC(2,1500));
        assert(t.signAC(2,1200) && c.ac==1200 && t.live(2).gridBatteryW()==1200.);
        assert(t.live(2).backupW()==1200. && t.setup(2).installedACW()==800.);
        assert(t.requestAC(1,1000) && t.signAC(1,1000));
        const auto& mid=t.columns[1];
        assert(a.ac==800 && a.saved<mid.saved && mid.saved<c.saved && c.imported<mid.imported);
        if(night) assert(near(a.discharge,.4) && near(mid.discharge,.5) && near(c.discharge,.6));
        else assert(a.pv<mid.pv && mid.pv<c.pv);
        balance(t);
        assert(t.setBattery(2,1,1) && c.ac==800 && !t.signedAC(2) && t.acMaximum(2)==1200);
        assert(!t.requestAC(2,1500) && t.requestAC(2,1200) && t.signAC(2,1200) && t.restore(2) && c.ac==800);
        assert(b.acLimitW()==800. && home.currentBuild(b) && b.spec().batteryLimitW==0.);
    }
}

static void integratedStorage()
{
    TestBench t;
    Career profile{};
    t.setLabPasses(profile);
    for(int count=1;count<=9;++count)
    {
        t.open(Build{},Policy::Self,Life{},true,0,count,0,1);
        bool seen[deviceCount]{};
        for(int i=0;i<t.choices();++i)
        {
            const auto& trial=t.setup(1);
            const int unit=trial.unit;
            if(trial.sunEnergyXT() || unit==23 || unit==3)
            {
                assert(!seen[unit] && !trial.labModel() && profile.deviceReady(unit));
                seen[unit]=true;
                const int pack=trial.sunEnergyXT()?6:unit==23?7:3;
                const int limit=unit==23 || unit==24?2400:800;
                const auto spec=trial.spec();
                assert(t.acMaximum(1)==limit && t.columns[1].ac==800);
                assert(spec.dcInputW==(trial.sunEnergyXT()?2500.:unit==23?3000.:2640.));
                assert(spec.dcChargeW==(unit==3?1440.:2400.));
                assert(t.batteryLimit(1)==5 && t.batteryPack(1)==pack);
                assert(!t.setBattery(1,pack,6) && !t.setBattery(1,pack==7?6:7,1));
                assert(!t.requestAC(1,limit+100));
                if(limit==2400)
                {
                    assert(t.requestAC(1,2400) && t.columns[1].ac==800);
                    assert(t.signAC(1,2400) && t.columns[1].ac==2400 && t.live(1).backupW()==2400.);
                }
                assert(t.setBattery(1,pack,5) && t.columns[1].ac==800 && !t.signedAC(1));
                assert(t.columns[1].wh==batteryWh[unit]+5*storagePacks[pack].wh);
            }
            assert(t.cycle(1,1));
        }
        assert(seen[22]==(count>=4 && count<=8) && seen[24]==seen[22] && seen[3]==(count<=4) && seen[23]==(count<=4));
    }
    std::puts("Integrated storage: SXT500 at 4-8 panels, both SolarFlow units at 1-4, no pass, AC approval and five packs.");
}

static void annual()
{
    using Clock=std::chrono::steady_clock;
    Build b{Site::Tile,0,15,40};
    b.items=capacity;
    for(int i=0;i<b.items;++i)
        b.decor[i]={Item::Maple,{Face::Ground,-300.+20.*i,95.*(i-16)},i%5};
    Life home;
    home.begin(b,Policy::Self,2027,12,31,16.125);
    home.stored=3100.;
    home.advance(b,Policy::Self,0.);
    TestBench test;
    test.open(b,Policy::Self,home,false,0,2,1,365);
    assert(test.days==365 && test.slices()==12 && test.horizon()==366.*24.);
    assert(test.sliceMonth(0)==12 && test.sliceMonth(1)==1 && test.sliceMonth(11)==11);
    test.advance(31.*24.);
    assert(test.live().month==1 && test.live().day==31 && near(test.live().hour,16.125));
    test.advance(29.*24.);
    assert(test.live().month==2 && test.live().day==29 && test.columns[0].local[2]==0.);
    test.advance(31.*24.);
    assert(test.live().month==3 && test.live().day==31);
    assert(test.cycle(1,1) && test.cycle(2,-1));
    const auto start=Clock::now();
    test.finish();
    const auto end=Clock::now();
    const double ms=std::chrono::duration<double,std::milli>(end-start).count();
    assert(test.live().year==2028 && test.live().month==12 && test.live().day==31);
    assert(test.finished() && near(test.live().hour,home.hour));
    balance(test);
    for(int col=0;col<3;++col) followReference(test,home,col);
    const auto before=Clock::now();
    assert(test.battery(1,1));
    const auto done=Clock::now();
    const double replay=std::chrono::duration<double,std::milli>(done-before).count();
    assert(test.finished() && test.paused);
    balance(test);
    test.reset();
    for(int k=0;k<test.speedCount && test.speed!=360000;++k) test.faster();
    assert(test.speed==360000);
    for(int k=0;k<60;++k) test.tick(1./60.);
    assert(near(test.elapsed,100.) && near(test.effectiveSpeed(),360000.));
    test.reset();
    for(int k=0;k<test.speedCount && test.speed!=10800000;++k) test.faster();
    assert(test.speed==10800000);
    test.tick(1.);
    assert(test.elapsed>0. && test.elapsed<=PlaybackBudget::maxFrameHours);
    assert(near(test.effectiveSpeed(),3600.*test.elapsed));
    test.reset();
    double worst=0.;
    int frames=0;
    const auto all=Clock::now();
    while(!test.finished() && frames<1000)
    {
        const auto frame=Clock::now();
        test.tick(1./60.);
        ++frames;
        assert(test.effectiveSpeed()<=test.speed && (test.finished() || test.effectiveSpeed()>0.));
        worst=std::max(worst,std::chrono::duration<double,std::milli>(Clock::now()-frame).count());
    }
    const double animated=std::chrono::duration<double,std::milli>(Clock::now()-all).count();
    assert(test.finished() && test.elapsed==366.*24.);
    for(int col=0;col<3;++col) followReference(test,home,col);
    balance(test);
    std::printf("40 panels, 32 obstacles, 3 clocks: last 275 days %.2f ms, full replay %.2f ms, stepped year %.2f ms total, longest frame %.2f ms. TestBench %zu bytes.\n",
                ms,replay,animated,worst,sizeof(test));
    std::printf("360000x: 100 hours in 60 ticks. 10800000x: 366 days in %d ticks at 60 fps (%.0fx including partial final tick).\n",
                frames,test.elapsed*3600.*60./frames);
    home.begin(b,Policy::Self,2028,2,29,8.);
    test.open(b,Policy::Self,home,false,0,2,0,365);
    assert(test.horizon()==365.*24.);
    test.finish();
    assert(test.live().year==2029 && test.live().month==2 && test.live().day==28);
    assert(test.period(7) && test.period(365) && !test.elapsed);
}

int main()
{
    // These checks follow the installation's exact trace: no ageing of storage or modules.
    solar::TestBench::agingDefault=false;
    runningHousehold();
    mapComparison();
    equipment();
    calendarJumps();
    sharedViews();
    packSelection();
    trialRecovery();
    storageCycles();
    clippedYield();
    acLimits();
    e2700Comparison();
    integratedStorage();
    annual();
    std::puts("TestBench passed synchronized copies, retained EV, weather, AC storage scenarios, exact civil years and independent replay.");
}
