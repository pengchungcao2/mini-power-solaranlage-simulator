#include "../Source/Solarwerk/SolarLife.h"
#include "../Source/Solarwerk/SolarStartTime.h"
#include "../Source/Solarwerk/SolarReview.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using namespace solar;
constexpr Policy self=Policy::Self;
int samples=0;
void nearValue(double actual,double expected,double tolerance=1.e-7)
{
    if(std::abs(actual-expected)>tolerance)
        std::fprintf(stderr,"expected %.12f, got %.12f\n",expected,actual);
    assert(std::abs(actual-expected)<=tolerance);
}
void check(const Build& b,const Life& t,double initialWh=0.)
{
    ++samples;
    assert(t.hour>=0. && t.hour<24.);
    assert(t.stored>=0. && t.stored<=b.storage());
    assert(t.pv-t.charge+t.discharge<=(t.outage()?t.backupW():b.acLimitW())+1.e-7);
    assert(t.gridIn*t.gridOut==0. && t.charge*t.discharge==0.);
    if(t.sun().up<-.00001) assert(t.pv==0.);
    if(t.outage()) assert(t.gridIn==0. && t.gridOut==0. && t.pv==0. && t.charge==0.);
    nearValue(t.pv+t.discharge+t.gridIn+t.unmet,t.load+t.gridOut+t.charge);
    double w=0.,kWh=0.;
    for(int i=0;i<b.count;++i)
    {
        assert(t.module[i]>=0.);
        w+=t.module[i];
        kWh+=t.total.module[i];
    }
    nearValue(w,t.pv);
    nearValue(kWh,t.total.pv);
    const auto& a=t.total;
    nearValue(a.used+a.unmet+a.gridIn,a.load);
    nearValue(a.used+a.gridOut+a.charge,a.pv+a.discharge);
    nearValue(initialWh*.001+(t.acceptedWh-t.withdrawnWh)*.001,t.stored*.001);
    assert(t.acceptedWh<=a.charge*1000.+1.e-7 && t.withdrawnWh+1.e-7>=a.discharge*1000.);
    if(!b.spec().storage.count && !b.spec().storage.thermal) nearValue(initialWh*.001+a.charge*.95-a.discharge/.95,t.stored*.001);
    nearValue(a.euro(),a.used*.3797);
    nearValue(a.co2(),a.used*.344);
}

void dispatch()
{
    for(int n:{2,4,10,40}) for(int city=0;city<3;++city) for(int m=1;m<=12;++m)
    {
        Build b{Site::Flat,0,0,n};
        b.city=city;
        b.unit=n==2?0:n==4?2:b.hybrid(true);
        for(int i=0;i<n;++i) b.pose[i].yaw=i%2?-45:15;
        const auto day=energy::production(b.spec(),m-1,nullptr,energy::Irradiance::Typical,1);
        Life t;
        t.begin(b,self,2027,m,1,0.);
        for(int k=0;k<96;++k)
        {
            check(b,t);
            t.advance(b,self,.25);
        }
        Life direct;
        direct.begin(b,Policy::Direct,2027,m,1,0.);
        direct.advance(b,Policy::Direct,24.);
        nearValue(direct.total.pv,day.kWh());
        assert(t.total.pv+1.e-7>=direct.total.pv && t.total.pv<=direct.total.pv+t.total.charge+1.e-7);
        nearValue(t.total.load,3200./365.);
        nearValue(t.today.pv,0.);
        for(int i=0;i<n;++i)
        {
            double wh=0.;
            for(const auto& row:day.h) wh+=row.module[i];
            nearValue(direct.total.module[i],wh*.001);
            assert(t.total.module[i]+1.e-7>=direct.total.module[i]);
        }
        if(n==40 && m==6) assert(t.total.charge>9. && t.total.discharge>0.);
    }
    Build b{Site::Tile,0,15,40};
    Life t;
    t.begin(b,self,2027,1,1,0.);
    // Isolate telemetry from the separate weather and utility scenarios.
    assert(!t.autoEvents);
    assert(t.trigger(Fault::Offline));
    t.advance(b,self,365.*24.);
    assert(t.incidents==1 && t.faulted && t.fault==Fault::Offline);
    assert(t.year==2028 && t.month==1 && t.day==1);
    double expectedPV=0.;
    for(int m=0;m<12;++m)
    {
        const auto spec=b.spec();
        const energy::MonthShape shape(spec,m);
        for(int d=1;d<=weather::days[m];++d)
            expectedPV+=energy::production(spec,m,nullptr,energy::Irradiance::Typical,d,&shape).kWh();
    }
    nearValue(t.total.pv,expectedPV);
    nearValue(t.total.load,3200.);
    check(b,t);
    t.begin(b,self,2027,6,30,7.23);
    Life slow=t;
    t.advance(b,self,24.);
    for(int k=0;k<4320;++k) slow.advance(b,self,1./180.);
    nearValue(t.total.pv,slow.total.pv);
    nearValue(t.total.gridOut,slow.total.gridOut);
    nearValue(t.stored,slow.stored);
    nearValue(t.today.used,slow.today.used);
    const double start=t.stored;
    t.advance(b,Policy::Direct,12.);
    nearValue(t.stored,start);
    t.advance(b,Policy::Reserve,8.);
    assert(t.stored>=b.storage()*.8-1.e-7);
    check(b,t);
}

void calendarWeather()
{
    static_assert(std::size(weather::daily)==weather::cityCount);
    static_assert(std::size(weather::sites)==weather::cityCount);
    static_assert(energy::calendarIndex(1,29)==58 && energy::calendarIndex(2,1)==59);
    int months=0,days=0,sky[5]{};
    for(int year:{2027,2028}) for(int city=0;city<weather::cityCount;++city)
    {
        Build b{Site::Flat,0,4,8};
        b.city=city;
        b.resetPose();
        const auto spec=b.spec();
        Life live;
        live.begin(b,Policy::Direct,year,1,1,0.);
        live.autoEvents=false;
        for(int m=0;m<12;++m)
        {
            const auto prior=live.total;
            const energy::MonthShape shape(spec,m);
            const int length=Life::monthLength(year,m+1);
            double monthly[8]{};
            for(int d=1;d<=length;++d)
            {
                const auto& input=energy::record(city,m,d);
                assert(input[0]>=input[1] && input[1]>=0 && input[3]>=0);
                assert(live.month==m+1 && live.day==d);
                ++sky[int(energy::visualWeather(city,m,d))];
                double ghi=0.,dhi=0.;
                for(int k=0;k<18;++k)
                {
                    const auto light=shape.radiation(d,k);
                    ghi+=light.ghi;
                    dhi+=light.dhi;
                    assert(light.ghi>=light.dhi && light.dhi>=0.);
                }
                nearValue(ghi,input[0]);
                nearValue(dhi,input[1]);
                const auto production=energy::production(spec,m,nullptr,energy::Irradiance::Typical,d,&shape);
                for(const auto& row:production.h)
                    for(int i=0;i<8;++i) monthly[i]+=row.module[i]*.001;
                const double start=live.total.pv;
                live.advance(b,Policy::Direct,24.);
                nearValue(live.total.pv-start,production.kWh());
                ++days;
            }
            for(int i=0;i<8;++i) nearValue(live.total.module[i]-prior.module[i],monthly[i]);
            ++months;
        }
        assert(live.year==year+1 && live.month==1 && live.day==1);
    }
    for(int n:sky) assert(n>0);
    std::printf("Calendar: %d months, %d dates, %d sites, daily GHI and DHI conserved, per-panel AC matched. Visual normal/bright/dim/rain/snow %d/%d/%d/%d/%d\n",
                months,days,weather::cityCount,sky[0],sky[1],sky[2],sky[3],sky[4]);
}

void fastPlayback()
{
    static_assert(Life::speeds[7]==360000. && Life::speeds[8]==10800000.);
    const Build b{Site::Garden,0,2,4};
    Life t;
    t.begin(b,self,2028,2,28,23.5);
    t.rate=7;
    Life reference=t;
    t.tick(b,self,.1);
    nearValue(t.effectiveSpeed(),360000.);
    assert(t.day==29 && t.month==2 && t.hour==9.5);
    t.rate=8;
    t.tick(b,self,.01);
    nearValue(t.effectiveSpeed(),10800000.);
    reference.advance(b,self,40.);
    assert(t.day==1 && t.month==3 && t.hour==15.5);
    nearValue(t.total.pv,reference.total.pv);
    nearValue(t.total.gridIn,reference.total.gridIn);
    nearValue(t.stored,reference.stored);
    t.tick(b,self,4.); // A stalled frame is bounded, with no deferred debt.
    const double moved=t.days*24.+t.hour-63.5;
    assert(moved>0. && moved<=PlaybackBudget::maxFrameHours);
    nearValue(t.effectiveSpeed(),(30.+moved)*3600./4.01);
    t.tick(b,self,.01);
    nearValue(t.days*24.+t.hour,93.5+moved);
    for(int m:{3,11})
    {
        t.begin(b,self,2027,m,1,8.);
        t.toggleEvents();
        t.rate=8;
        t.advance(b,self,59.*24.);
        t.tick(b,self,.016); // telemetry at exactly the first 48-hour chunk end
        assert(t.running && t.days==61 && t.hour==8. && t.communication() && t.effectiveSpeed()>0.);
        assert(t.repair(Fault::Offline));
        t.running=true;
        const int gridDay=m==3?122:121; // November crosses leap February.
        t.advance(b,self,(gridDay-61.)*24.);
        t.tick(b,self,.01);
        assert(!t.running && t.days==gridDay && t.hour==18. && t.outage() && t.repairMinutes==360.);
        check(b,t);
    }
}

void calendarAndLoads()
{
    const Build b{Site::Garden,0,2,4};
    Life t;
    assert(!t.active);
    for(int y:{2000,2024,2027,2100})
    {
        t.begin(b,self,y,2,28,23.75);
        t.running=false;
        t.tick(b,self,500.);
        nearValue(t.hour,23.75);
        nearValue(t.total.load,0.);
        t.skipDay(b,self);
        if(y==2024 || y==2000) assert(t.month==2 && t.day==29);
        else assert(t.month==3 && t.day==1);
        assert(!t.running && t.days==1);
        nearValue(t.hour,23.75);
    }
    // A one-month jump follows the calendar and keeps the selected time.
    for(int y:{2000,2027,2028,2100})
    {
        t.begin(b,self,y,1,31,16.75);
        t.running=false;
        const int last=(y==2000 || y==2028)?29:28;
        assert(!t.skipMonth(b,self));
        assert(t.year==y && t.month==2 && t.day==last && t.days==last && !t.running);
        nearValue(t.hour,16.75);
        check(b,t);
    }
    t.begin(b,self,2027,3,31,9.5);
    assert(!t.skipMonth(b,self) && t.month==4 && t.day==30 && t.days==30);
    t.begin(b,self,2027,12,17,11.25);
    t.toggleEvents();
    Life daily=t;
    for(int i=0;i<31;++i) daily.skipDay(b,self);
    assert(!t.skipMonth(b,self) && t.year==2028 && t.month==1 && t.day==17);
    nearValue(t.total.pv,daily.total.pv);
    nearValue(t.total.gridIn,daily.total.gridIn);
    nearValue(t.stored,daily.stored);
    assert(t.skipMonth(b,self) && t.communication() && t.days==62);
    nearValue(t.hour,11.25);
    assert(!t.skipMonth(b,self) && t.communication() && t.days==91);
    assert(!t.skipMonth(b,self) && t.communication() && t.days==122);
    assert(t.skipMonth(b,self) && t.pendingConnection() && t.outage() && t.days==122 && t.hour==18.);
    t.advance(b,self,6.);
    assert(t.communication() && t.days==123);
    static_assert(Life::speeds[4]==10800. && Life::speeds[5]==36000. && Life::speeds[6]==108000.);
    t.begin(b,self,2027,1,31,20.25);
    t.rate=6;
    Life minuteByMinute=t;
    t.tick(b,self,1.);
    for(int i=0;i<1800;++i) minuteByMinute.advance(b,self,1./60.);
    assert(t.month==2 && t.day==2 && t.days==2);
    nearValue(t.hour,2.25);
    nearValue(t.total.pv,minuteByMinute.total.pv);
    nearValue(t.total.gridIn,minuteByMinute.total.gridIn);
    nearValue(t.stored,minuteByMinute.stored);
    Review clock;
    clock.rate=6;
    clock.hour=20.25;
    clock.advance(1.);
    nearValue(clock.hour,2.25);
    for(int i=0;i<Life::speedCount;++i)
    {
        t.begin(b,self,2026,12,31,23.5);
        t.rate=i;
        t.tick(b,self,1800./Life::speeds[i]);
        assert(t.year==2027 && t.month==1 && t.day==1);
        nearValue(t.hour,0.);
        nearValue(t.today.load,0.);
    }
    t.begin(b,self,2027,5,1,22.5);
    for(int i=0;i<Life::applianceCount;++i)
    {
        t.cycle(i);
        const double w=t.load;
        assert(t.on(i));
        t.cycle(i);
        assert(!t.on(i));
        nearValue(w-t.load,t.apps[i].watts);
        t.cycle(i);
        assert(t.apps[i].mode==0);
    }
    t.shift(1,true,3);
    t.shift(1,false,3);
    assert(t.apps[1].start==22 && t.apps[1].end==2 && t.on(1));
    t.advance(b,self,3.5);
    assert(!t.on(1) && t.on(0));
    nearValue(t.total.app[1],3.5*.09);
    nearValue(t.today.app[1],2.*.09);
    check(b,t);
}

void restartClock()
{
    using Draft=StartTimeDraft;
    Draft form;
    for(int i=0;i<1440;++i)
    {
        form.show(2027,1,1,i/60.);
        assert(form.valid() && Life::minuteOfDay(form.time())==i);
    }
    form.show(2027,1,1,9.);
    for(int n:{2,9,0,2,2,0,2,8,2,3,5,9}) form.digit(n);
    assert(form.valid() && form.value[Draft::Day]==29 && form.value[Draft::Month]==2 &&
        form.value[Draft::Year]==2028 && form.time()==1439/60.);
    form.step(Draft::Year,1);
    assert(form.valid() && form.value[Draft::Day]==28);
    form.step(Draft::Minute,1);
    assert(!form.value[Draft::Minute]);
    form.select(Draft::Hour);
    form.digit(2); form.digit(4);
    assert(!form.valid());
    form.erase(); form.digit(3);
    assert(form.valid() && form.time()==23.);
    form.show(2027,1,31,9.);
    form.step(Draft::Month,1);
    assert(form.valid() && form.value[Draft::Day]==28);

    const Build b{Site::Garden,0,2,4};
    Life t;
    assert(!t.restart(b,self,2028,2,29,12.));
    t.begin(b,self,2027,6,6,8.);
    t.rate=6; t.running=false; t.backup=true;
    t.setMode(0,1);
    assert(t.setWatts(0,155));
    t.shiftMinutes(1,true,13);
    EVConfig cfg;
    cfg.enabled=true;
    cfg.initial=63.;
    assert(t.setEV(cfg));
    t.advance(b,self,38.);
    assert(t.total.pv>0. && t.stored>0. && t.ev.total.trips>0);
    assert(!t.autoEvents);
    t.toggleEvents();
    assert(t.trigger(Fault::Trip) && t.callRepair());
    const auto old=t;
    assert(!t.restart(b,self,2100,2,29,12.) && !t.restart(b,self,2028,4,31,12.) &&
        !t.restart(b,self,2027,13,1,12.) && !t.restart(b,self,2027,1,1,24.) &&
        !t.restart(b,self,2027,1,1,-1.) && !t.restart(b,self,0,1,1,12.));
    assert(t.year==old.year && t.hour==old.hour && t.called && t.total.pv==old.total.pv && t.stored==old.stored);
    t.isolateUpgrade();
    assert(!t.restart(b,self,2028,2,29,12.));
    t.commissionUpgrade(b);
    assert(t.restart(b,self,2028,2,29,1439/60.));
    assert(t.active && !t.running && t.rate==6 && t.backup && t.day==29 && t.month==2 && t.year==2028);
    assert(t.days==0 && !t.incident() && !t.called && !t.incidents && !t.repaired && !t.repairMinutes);
    assert(t.lastHailDay==-1 && t.lastSnowDay==-1 && !t.snowWh && !t.stored);
    assert(t.apps[0].watts==155 && t.apps[0].mode==1 && t.apps[1].startMinute==13);
    assert(!t.today.pv && !t.total.pv && !t.total.load && !t.total.app[0] && !t.total.module[0]);
    assert(t.ev.cfg.enabled && t.ev.cfg.initial==63. && !t.ev.total.trips && !t.ev.total.input);
    nearValue(t.ev.stored,cfg.capacity*.63);
    assert(t.ev.total.start==t.ev.stored && !t.pv);
    t.advance(b,self,1./60.);
    assert(t.year==2028 && t.month==3 && t.day==1 && t.days==1);
    nearValue(t.hour,0.);
    assert(t.autoEvents && t.skipPeriod(b,self,121) && t.days==121 && t.incidents==2 && t.outage() && t.pendingConnection());
    nearValue(t.hour,18.);
    t.advance(b,self,6.);
    assert(t.communication());
    assert(t.restart(b,self,2000,2,29,12.5) && t.pv>0. && !t.incident());
    assert(t.restart(b,self,2027,12,31,23.5));
    t.advance(b,self,.5);
    assert(t.year==2028 && t.month==1 && t.day==1 && t.hour==0.);
    std::puts("Start time OK: 1440 minutes, leap dates, first event, EV, schedules, invalid dates");
}

void blackout()
{
    Build b{Site::Garden,0,0,2};
    Life t;
    t.begin(b,self,2027,6,1,12.);
    assert(t.pv>0. && t.trigger(Fault::Trip));
    t.backup=true;
    t.advance(b,self,.5);
    nearValue(t.total.unmet,t.total.load);
    assert(t.total.used==0. && t.total.euro()==0. && t.minutesLeft()==0.);
    check(b,t);
    b.unit=2;
    b.count=4;
    t.begin(b,self,2027,6,1,18.);
    t.stored=b.storage();
    assert(t.trigger(Fault::Trip) && t.overloaded());
    assert(t.unmet==t.load && t.minutesLeft()==0.);
    t.cycle(5); t.cycle(5); // shed cooker
    assert(!t.overloaded() && t.unmet==t.load);
    t.backup=true;
    const double start=.1*b.storage()+t.load*.25/t.dischargeEfficiency();
    t.stored=start;
    t.tick(b,self,0.);
    nearValue(t.minutesLeft(),15.);
    assert(t.unmet==0. && t.discharge==t.load);
    t.advance(b,self,.5);
    nearValue(t.total.unmet,t.total.load*.5);
    nearValue(t.stored,b.storage()*.1);
    check(b,t,start);
    assert(!t.repair(Fault::Offline));
    assert(t.repair(Fault::Trip) && !t.callRepair() && t.called);
    t.running=false;
    t.tick(b,self,999.);
    nearValue(t.repairMinutes,90.);
    t.advance(b,self,1.25);
    nearValue(t.repairMinutes,15.);
    assert(t.outage());
    t.advance(b,self,.25);
    assert(!t.outage() && !t.called && t.repaired==1 && t.unmet==0.);
    check(b,t,start);
}

void maxBackup()
{
    // Exercise the equipment nameplate without weather-dependent throttling.
    storagecycle::setTemperatureEnabled(false);
    for(int id:{solarbankMaxUnit,0,bdm600x}) for(int packs=0;packs<=5;++packs)
    {
        const bool ac=id!=solarbankMaxUnit;
        Build b{ac?Site::Garden:Site::Tile,0,id,ac?2:8};
        if(ac) b.acStore=solarbankMaxAC;
        if(packs) { b.pack=bp7000Pack; b.packs=packs; }
        b.resetPose();
        const double capacityWh=(packs+1)*7000.,leg=std::sqrt(ac?.838:.915);
        const double grid=ac?(id==bdm600x?600.:800.):packs?4600.:3500.;
        assert(b.storage()==capacityWh && b.spec().backupLimitW==3500.);
        auto other=b.spec();
        other.backupLimitW=0.;
        assert(!(b.spec()==other));
        Life t;
        t.begin(b,self,2027,6,1,0.);
        t.autoEvents=false;
        for(int i=0;i<t.installed;++i) t.setMode(i,-1);
        const double base=t.load;
        t.stored=capacityWh;
        t.setMode(0,1);
        assert(t.setWatts(0,int(std::lround(4000.-base))));
        nearValue(t.load,4000.,.51);
        assert(t.gridBatteryW()==grid && t.dedicatedBackup() && t.backupW()==3500.);
        nearValue(t.discharge,std::min(grid,t.load));
        nearValue(t.gridIn,t.load-t.discharge);
        assert(t.overloaded() && t.minutesLeft()==0.);
        // Check the exact continuous rating before resampling the house.
        t.load=3500.;
        assert(!t.overloaded());
        nearValue(t.minutesLeft(),.9*capacityWh*leg*60./3500.);
        t.load+=.01;
        assert(t.overloaded() && t.minutesLeft()==0.);
        assert(t.trigger(Fault::Trip) && t.toggleBackup());
        assert(t.overloaded() && t.discharge==0. && t.unmet==t.load);
        t.advance(b,self,.25);
        nearValue(t.stored,capacityWh);
        nearValue(t.total.unmet,t.total.load);
        assert(t.total.used==0. && t.total.app[0]==0. && !t.powered(0));
        assert(t.setWatts(0,int(std::lround(1500.-base))));
        nearValue(t.load,1500.,.51);
        assert(!t.overloaded() && t.powered(0) && t.discharge==t.load && !t.unmet);
        const double demand=t.load;
        nearValue(t.minutesLeft(),.9*capacityWh*leg*60./demand);
        t.advance(b,self,.25);
        nearValue(t.total.used,demand*.00025);
        nearValue(t.total.app[0],t.apps[0].watts*.00025);
        nearValue(t.stored,capacityWh-demand*.25/leg);
        nearValue(t.total.unmet+t.total.used,t.total.load);
        assert(!t.total.gridIn && !t.total.gridOut && !t.total.charge);
        t.stored=.1*capacityWh+demand*.125/leg;
        t.advance(b,self,.25);
        nearValue(t.stored,.1*capacityWh);
        nearValue(t.total.used,demand*.000375);
        nearValue(t.total.unmet+t.total.used,t.total.load);
        assert(!t.discharge && !t.minutesLeft());
        t.isolated=true;
        t.stored=capacityWh;
        t.advance(b,self,0.);
        assert(!t.backupW() && !t.discharge && !t.minutesLeft());
        if(packs==1)
        {
            t.begin(b,self,2027,6,1,13.);
            t.stored=.5*capacityWh;
            t.advance(b,self,0.);
            assert(t.pv>0. && t.trigger(Fault::Trip) && t.toggleBackup());
            assert(!t.pv && !t.charge && !t.gridIn && !t.gridOut);
            assert(t.discharge==t.load && !t.unmet);
            assert(t.setWatts(0,4000));
            t.setMode(0,1);
            assert(t.overloaded() && t.unmet==t.load && !t.discharge);
            t.advance(b,self,.25);
            nearValue(t.stored,.5*capacityWh);
            nearValue(t.total.unmet,t.total.load);
        }
    }

    // A connected EV can exceed 3.5 kW but is never a socket load.
    Build b{Site::Garden,0,0,2};
    b.acStore=solarbankMaxAC;
    Life t;
    t.begin(b,self,2027,6,1,0.);
    t.stored=b.storage();
    EVConfig cfg;
    cfg.enabled=true;
    cfg.mode=EVMode::Immediate;
    assert(t.setEV(cfg) && t.ev.watts==3680.);
    const double home=t.backupLoad(),minutes=t.minutesLeft();
    assert(t.load>3500. && !t.overloaded() && minutes>0.);
    assert(t.trigger(Fault::Trip) && t.toggleBackup() && !t.ev.watts);
    nearValue(t.discharge,home);
    nearValue(t.minutesLeft(),minutes);
    storagecycle::setTemperatureEnabled(true);
    std::puts("MAX backup OK: AE111 / A17E2, 0-5 packs, separate grid, socket, overload, reserve and EV");
}

void firstRecovery()
{
    const Build b{Site::Tile,0,4,4};
    Life t;
    t.begin(b,self,2028,6,1,11.25);
    t.setInvestment(1,0);
    assert(t.historyComplete && t.startMinute==675 && t.paybackDay==-1 && t.paybackMinute==-1);
    const double rate=std::min(t.load,t.pv)*.001*Life::tariff;
    assert(rate>.02);
    const int expected=Life::minuteOfDay(t.hour+.01/rate);
    Life slow=t;
    t.advance(b,self,.5);
    for(int i=0;i<30;++i) slow.advance(b,self,1./60.);
    assert(t.paybackDay==0 && t.paybackMinute==expected && t.paybackInvestmentCents==1);
    assert(slow.paybackDay==t.paybackDay && slow.paybackMinute==expected);
    nearValue(t.total.euro(),slow.total.euro());
    t.setInvestment(1,999);
    t.advance(b,self,1.);
    assert(t.paybackDay==0 && t.paybackMinute==expected && t.paybackInvestmentCents==1);
    assert(t.restart(b,self,2028,6,1,11.25) && t.paybackDay==-1);
    t.advance(b,self,1.);
    assert(t.paybackDay==-1 && t.total.euro()<10.);
    t.advance(b,self,30.*24.);
    assert(t.paybackDay>0 && t.paybackInvestmentCents==1000);
    std::puts("PASS first recovery: same minute at two step sizes, first-day timeline, upgrade, restart");
}

void continuity()
{
    const Build b{Site::Tile,0,4,4};
    using Link=Life::Connection;
    for(auto link:{Link::Wifi,Link::App,Link::Api})
    {
        Life t;
        t.begin(b,self,2027,7,1,8.);
        assert(!t.autoEvents);
        Life reference=t;
        assert(t.trigger(Fault::Offline,link) && !t.needsService());
        t.rate=8;
        t.tick(b,self,.01);
        assert(t.running && t.communication() && t.connection==link);
        assert(t.days==1 && t.hour==14.);
        assert(!t.skipPeriod(b,self,365));
        reference.advance(b,self,365.*24.+30.);
        nearValue(t.total.pv,reference.total.pv);
        nearValue(t.total.gridIn,reference.total.gridIn);
        nearValue(t.total.used,reference.total.used);
        nearValue(t.stored,reference.stored);
        assert(!reference.incident() && t.incidents==1 && t.repaired==0);
        assert(t.repair(Fault::Offline) && !t.communication() && t.repaired==1);
        reference.toggleEvents();
        reference.advance(b,self,61.*24.);
        assert(!reference.incident());
        reference.advance(b,self,24.);
        assert(reference.communication() && reference.incidents==1);
    }
    Life t;
    t.begin(b,self,2027,7,1,8.);
    t.toggleEvents();
    t.advance(b,self,62.*24.);
    assert(t.repair(Fault::Offline));
    t.advance(b,self,61.*24.);
    t.rate=8;
    t.tick(b,self,.01);
    assert(!t.running && t.outage() && t.needsService() && t.month==11 && t.day==1 && t.hour==18.);
    assert(!t.called && t.repairMinutes==360.);
    Life delayed=t;
    delayed.running=true;
    delayed.tick(b,self,.002);
    assert(!delayed.incident() && delayed.running && delayed.days==124 && delayed.hour==0.);
    assert(t.callRepair() && t.repairMinutes==90.);
    t.advance(b,self,1.5);
    assert(!t.incident());
    assert(t.trigger(Fault::Trip));
    t.advance(b,self,24.);
    assert(t.outage() && !t.called);
    assert(t.callRepair() && t.repairMinutes==90.);
    t.advance(b,self,1.5);
    assert(!t.incident());
    t.toggleEvents();
    assert(t.restart(b,self,2027,7,1,8.) && !t.autoEvents);
    std::puts("PASS Wi-Fi, app, API: uninterrupted year, matching production and self-use; automatic vs manual outages");
}

void parallelEvents()
{
    const Build b{Site::Tile,0,4,12};
    using Link=Life::Connection;
    for(auto link:{Link::Wifi,Link::App,Link::Api})
    {
        Life t;
        t.begin(b,self,2027,1,1,9.);
        t.toggleEvents();
        t.setInvestment(80000,0);
        Life normal=t;
        normal.advance(b,self,59.*24.);
        assert(normal.communication() && normal.repair(Fault::Offline));
        if(link==Link::Wifi) t.advance(b,self,59.*24.);
        else
        {
            t.toggleEvents();
            t.advance(b,self,59.*24.);
            t.toggleEvents();
            assert(t.trigger(Fault::Offline,link));
        }
        t.diagnosed=true;
        Life unattended=t;
        int outages=0,snow=0,hail=0;
        for(int i=0;i<(677-59)*24;++i)
        {
            const bool dark=t.outage(),cold=t.snow,ice=t.hail;
            t.advance(b,self,1.);
            normal.advance(b,self,1.);
            // A second, fully attended reference resolves non-utility
            // tickets immediately. The physical calendars must match.
            if(normal.faulted && !normal.outage()) assert(normal.repair(normal.fault));
            assert(t.pendingConnection() && t.connection==link && t.diagnosed);
            assert(t.outage()==normal.outage() && t.snow==normal.snow && t.hail==normal.hail);
            if(t.outage() && !dark) { ++outages; assert(t.repairMinutes==360. && t.fault==Fault::Trip); }
            if(t.snow && !cold) { ++snow; assert(t.month==12 || t.month<=2); }
            if(t.hail && !ice) { ++hail; assert(t.month>=5 && t.month<=8); }
            if(!t.snow && !t.hail && !t.outage()) assert(t.communication());
        }
        unattended.advance(b,self,(677-59)*24.);
        assert(t.communication() && t.days==677 && t.repaired==outages);
        assert(outages>0 && snow>0 && hail>0 && t.incidents==1+outages+snow+hail);
        assert(t.incidents==unattended.incidents && unattended.communication() && unattended.diagnosed);
        assert(t.lastSnowDay==unattended.lastSnowDay && t.lastHailDay==unattended.lastHailDay);
        assert(t.paybackDay==normal.paybackDay && t.paybackMinute==normal.paybackMinute);
        nearValue(t.total.pv,normal.total.pv);
        nearValue(t.total.used,normal.total.used);
        nearValue(t.total.pv,unattended.total.pv);
        nearValue(t.total.used,unattended.total.used);
        std::printf("PASS 12 panels / day %d link %d: %d incidents (%d outages, %d snow, %d hail), %.4f kWh, first recovery day %d minute %d\n",
            t.days,int(link),t.incidents,outages,snow,hail,t.total.pv,t.paybackDay,t.paybackMinute);
        t.toggleEvents();
        const int before=t.incidents;
        t.advance(b,self,370.*24.);
        assert(t.communication() && t.incidents==before);
        t.toggleEvents();
        t.advance(b,self,365.*24.);
        assert(t.pendingConnection() && t.incidents>before);
        t.advance(b,self,18.);
        assert(t.communication() && t.repair(Fault::Offline) && !t.pendingConnection());
    }
}

void incidents()
{
    const Build b{Site::Tile,0,15,40};
    Life t;
    t.begin(b,self,2026,12,31,9.);
    assert(!t.autoEvents && !t.skipPeriod(b,self,365) && !t.incident());
    t.toggleEvents();
    assert(!t.skipPeriod(b,self,59) && t.month==2 && t.day==28);
    assert(t.skipPeriod(b,self,1) && t.day==29 && t.communication());
    t.begin(b,self,2026,12,24,10.5);
    t.toggleEvents();
    assert(!t.skipPeriod(b,self,30));
    double prior=10.5;
    bool snowy=false,icy=false,shaded=false,trip=false,hot=false;
    for(int k=0;k<16;++k)
    {
        for(int i=0;i<126 && !t.incident();++i) t.skipPeriod(b,self,1);
        assert(t.incident());
        const double now=t.days*24.+t.hour;
        assert(now-prior>=58.*24. && now-prior<=126.*24.);
        if(k==0) nearValue(now-prior,62.*24.);
        prior=now;
        const char* type=t.snow?"snow":t.hail?"hail":t.outage()?"outage":
            t.fault==Fault::Offline?"wifi":t.fault==Fault::Heat?"heat":"shade";
        std::printf("Day %3d  %04d-%02d-%02d %05.2f  %s\n",t.days,t.year,t.month,t.day,t.hour,type);
        Life reference;
        reference.begin(b,self,t.year,t.month,t.day,t.hour);
        if(t.snow)
        {
            snowy=true;
            assert((t.month==12 || t.month<=2) && t.hour==22. && t.snowCover()>0.);
            const double beforeSnow=t.total.pv;
            t.advance(b,self,12.);
            reference.advance(b,self,12.);
            assert(t.snow && t.pv>0. && t.pv<reference.pv && t.pv>=.85*reference.pv);
            nearValue(t.pv/reference.pv,1.-.15*5./7.);
            t.advance(b,self,5.);
            reference.advance(b,self,5.);
            assert(!t.snow && t.snowCover()==0. && t.snowWh>0.);
            nearValue(t.total.pv-beforeSnow+t.snowWh*.001,reference.total.pv);
            nearValue(t.pv,reference.pv);
        }
        else if(t.hail)
        {
            icy=true;
            nearValue(t.pv,reference.pv);
            const double beforeHail=t.total.pv;
            t.advance(b,self,.5);
            // Compare at the same clock minute and over the same half hour.
            // An undamaged array still follows the moving sun during hail.
            reference.advance(b,self,.5);
            assert(!t.hail);
            nearValue(t.pv,reference.pv);
            nearValue(t.total.pv-beforeHail,reference.total.pv);
        }
        else
        {
            if(t.fault==Fault::Offline) nearValue(t.pv,reference.pv);
            if(t.fault==Fault::Shade)
            {
                shaded=true;
                for(int i=0;i<b.count;++i)
                    nearValue(t.module[i],reference.module[i]*(t.affected==i?.55:1.));
            }
            if(t.fault==Fault::Heat) { hot=true; nearValue(t.pv,reference.pv*.7); }
            if(!t.communication()) assert(t.skipPeriod(b,self,30));
            nearValue(t.days*24.+t.hour,now);
            assert(t.repair(t.fault));
            if(t.called) { trip=true; t.advance(b,self,1.5); }
            assert(!t.incident());
        }
        check(b,t);
    }
    assert(snowy && icy && shaded && trip && hot);
}
}

int main(int argc,char** argv)
{
    // The reference figures below describe conversion alone. The storage's
    // own draw has its own test, StandbyTests.
    solar::storagecycle::setOwnDrawEnabled(false);
    dispatch();
    // The full suite includes a separate all-station weather audit.
    if(argc==2 && std::string_view(argv[1])=="--faults")
        std::puts("Fault scenarios: separate all-station weather audit skipped");
    else calendarWeather();
    fastPlayback();
    calendarAndLoads();
    restartClock();
    blackout();
    maxBackup();
    firstRecovery();
    continuity();
    parallelEvents();
    incidents();
    std::printf("SolarLife OK: %d balance checks\n",samples);
}
