#include "../Source/Solarwerk/SolarPhoneControls.h"
#include "../Source/Solarwerk/SolarTestBench.h"
#include "../Source/Solarwerk/SolarEconomics.h"
#include <cassert>
#include <cstdio>

// Keep the runtime key map and gesture handler. Only the controller and the
// four existing front-panel hit rectangles stand in for Unreal.
enum class EKeys
{
    None,LeftMouseButton,Escape,BackSpace,Tab,A,M,S,One,Two,Three,Enter,C,K,N,
    Left,Right,B,L,J,LeftShift,PageUp,PageDown,Up,Down,Four
};
using FKey=EKeys;
struct APlayerController
{
    FKey key=EKeys::None;
    float x=0.f,y=0.f;
    bool held=false;
    bool WasInputKeyJustPressed(FKey k) const { return key==k; }
    bool IsInputKeyDown(FKey k) const { return held && k==EKeys::LeftMouseButton; }
};
namespace solarrun
{
bool Pointer(APlayerController* c,float& x,float& y){x=c->x; y=c->y; return true;}
}
namespace solarfront
{
constexpr solarphone::Area appBack{95,93,42,42},policy{95,406,411,49},dismiss{95,697,412,45},appClock{95,500,411,89};
}
#include "../Source/Solarwerk/SolarPhoneInput.inl"

namespace
{
using namespace solar;
using namespace solarphone;
bool near(double x,double y) { return std::abs(x-y)<1.e-7; }
struct Play
{
    Game g;
    Life l;
    State ui;
    explicit Play(int unit=16)
    {
        g.cfg={Site::Garden,0,unit,4};
        g.budgetCents=g.balanceCents=baseBudget;
        g.plan(true);
        assert(g.reviewOrder() && g.approveOrder());
        g.stage=Stage::Work; g.step=Step::Monitor; g.phone=true;
        assert(g.reply(g.requiredReply())==Result::Ok && g.finished());
        assert(g.beginUpgrade());
    }
    void start()
    {
        startClock(g,l);
        l.running=false;
        l.autoEvents=false;
        ui.open();
    }
    Destination hit(EKeys key,float x=0,float y=0,bool held=false)
    {
        APlayerController controller{key,x,y,held};
        return input(ui,g,l.active?&l:nullptr,&controller);
    }
    Destination click(Area a) { return hit(EKeys::LeftMouseButton,a.center(),a.mid()); }
};
void review()
{
    Play p;
    const auto settled=p.g.usedYear();
    assert(p.hit(EKeys::Enter)==Destination::Stay);
    p.hit(EKeys::LeftMouseButton,499,545,true);
    assert(!p.g.review.running && p.g.review.hour>23.);
    p.hit(EKeys::None,296,552,true);
    assert(p.g.review.hour>11. && p.g.review.hour<12.);
    const double day=p.g.review.hour;
    p.hit(EKeys::L);
    assert(p.g.review.hour==day+.25);
    p.hit(EKeys::J);
    p.click(solarfront::policy);
    p.click(mode(1));
    assert(p.ui.page==1 && p.g.meter.policy==Policy::Reserve);
    assert(p.g.settledPolicy==Policy::Self && p.g.usedYear()==settled);
    p.hit(EKeys::LeftMouseButton,499,545);
    assert(p.g.review.hour==day);
    assert(p.click(action)==Destination::Start);
    p.click(status);
    assert(p.ui.page==2 && p.hit(EKeys::Enter)==Destination::Sun);
    assert(p.click(solarfront::dismiss)==Destination::Close);
    p.start();
    assert(p.g.settledPolicy==Policy::Reserve && p.l.reservePercent==80);
    p.l.advance(p.g.cfg,p.g.settledPolicy,4.);
    const auto kwh=p.l.total.pv;
    startClock(p.g,p.l);
    assert(kwh>0. && p.l.total.pv==kwh);
}
void firstTrial()
{
    TestBench bench;
    for(auto selected:{Policy::Reserve,Policy::Direct})
    {
        Play p;
        const auto settled=p.g.usedYear();
        const auto funds=p.g.balanceCents;
        p.click(solarfront::policy);
        p.click(mode(int(selected)));
        assert(p.click(solarfront::dismiss)==Destination::Close);
        bench.openSession(p.g,p.l,0);
        assert(!bench.demo && !p.l.active && !p.g.cfg.customEnvironment);
        assert(p.g.settledPolicy==Policy::Self && p.g.usedYear()==settled && p.g.balanceCents==funds);
        assert(p.g.initializeEnvironment());
        p.start();
        assert(bench.year()==p.l.year && bench.month()==p.l.month && bench.day()==p.l.day && bench.hour()==p.l.hour);
        bench.advance(48.);
        p.l.advance(p.g.cfg,p.g.settledPolicy,48.);
        for(int i=0;i<3;++i)
        {
            const auto& a=bench.columns[i];
            assert(a.policy==selected && bench.live(i).currentBuild(p.g.cfg));
            assert(near(a.pv,p.l.total.pv) && near(a.saved,p.l.total.euro()));
            assert(near(a.charge,p.l.total.charge) && near(a.discharge,p.l.total.discharge));
            if(selected==Policy::Direct) assert(!a.charge && !a.discharge);
        }
    }
    Game menu;
    Life empty;
    menu.step=Step::Select;
    bench.openSession(menu,empty,0);
    assert(bench.demo && bench.month()==6 && bench.hour()==8.);
    assert(bench.period(365) && bench.horizon()==366.*24.);
}
void dispatch()
{
    Play p;
    p.start();
    auto& l=p.l;
    auto& g=p.g;
    l.advance(g.cfg,g.settledPolicy,15.);
    const auto cap=g.cfg.storage();
    // At least 3 kWh of demand in six dark hours so every reachable
    // target is actually exercised, even on a quiet default household.
    assert(l.setWatts(0,500));
    l.setMode(0,1);
    l.stored=cap*.6;
    l.advance(g.cfg,g.settledPolicy,0.);
    const auto snapshot=l;
    assert(l.pv==0. && l.discharge>0.);
    for(int i=0;i<4;++i) { p.click(period(i)); assert(p.ui.period==i); }
    p.hit(EKeys::Right);
    assert(!p.ui.period);
    p.click(pause);
    assert(l.running);
    p.hit(EKeys::K);
    p.click(nav(1));
    p.click(mode(1));
    assert(!l.running && near(l.discharge,0.) && near(l.gridIn,l.load));
    p.hit(EKeys::LeftMouseButton,264,492,true);
    assert(l.reservePercent==40 && l.discharge>0.);
    p.hit(EKeys::None,900,650,true);
    assert(l.reservePercent==90 && !l.discharge && p.ui.page==1);
    p.hit(EKeys::None,0,1,true);
    assert(l.reservePercent==10 && l.discharge>0.);
    p.click(adjust(1));
    p.hit(EKeys::Left);
    assert(l.reservePercent==14);
    p.hit(EKeys::Right);
    p.click(adjust(-1));
    assert(l.reservePercent==10);
    p.click(mode(2));
    assert(g.settledPolicy==Policy::Direct && !l.charge && !l.discharge);
    p.hit(EKeys::C);
    assert(g.settledPolicy==Policy::Self && l.discharge>0.);
    assert(l.stored==snapshot.stored && l.total.pv==snapshot.total.pv && l.total.euro()==snapshot.total.euro());
    assert(l.days==snapshot.days && l.hour==snapshot.hour && l.installed==snapshot.installed);
    for(int pct:{10,40,90})
    {
        l=snapshot;
        assert(p.ui.reserve(g,l,pct));
        // Resolve the changing efficiency independently at hourly boundaries.
        auto split=l;
        double deliveredWh=0.;
        for(int h=0;h<6;++h)
        {
            const double before=split.stored, leg=split.dischargeEfficiency();
            split.advance(g.cfg,g.settledPolicy,1.);
            deliveredWh+=(before-split.stored)*leg;
        }
        l.advance(g.cfg,g.settledPolicy,6.);
        const auto output=std::max(0.,snapshot.stored-cap*pct*.01);
        assert(near(l.stored,snapshot.stored-output));
        assert(near(l.total.discharge-snapshot.total.discharge,deliveredWh/1000.));
        assert(near(l.total.pv+l.total.discharge,l.total.used+l.total.gridOut+l.total.charge));
    }
    assert(l.restart(g.cfg,g.settledPolicy,2028,2,29,6.) && l.reservePercent==90);
    assert(l.setWatts(0,227));
    l.tick(g.cfg,g.settledPolicy,.5);
    assert(l.apps[0].watts==227 && l.reservePercent==90);
    TestBench t;
    t.openSession(g,l,0);
    assert(t.month()==2 && t.day()==29 && t.live().apps[0].watts==227);
    assert(t.restart(2027,1,1,7.));
    for(int col=0;col<3;++col) assert(t.live(col).reservePercent==90);
    assert(p.hit(EKeys::Tab)==Destination::Close && p.hit(EKeys::Escape)==Destination::Close);
}
void incidents()
{
    Play p; p.start();
    auto& g=p.g;
    auto& l=p.l;
    l.stored=g.cfg.storage()*.6;
    p.hit(EKeys::Two);
    for(auto link:{Life::Connection::Wifi,Life::Connection::Api,Life::Connection::App})
    {
        assert(l.trigger(Fault::Offline,link));
        p.click(mode(1));
        p.click(slider);
        p.hit(EKeys::C);
        assert(l.communication() && l.connection==link && !l.diagnosed && g.settledPolicy==Policy::Self);
        assert(!p.ui.reserve(g,l,10) && l.reservePercent==80);
        p.hit(EKeys::Three);
        assert(p.click(action)==Destination::Service && l.communication());
        assert(l.repair(Fault::Offline));
        p.hit(EKeys::Two);
    }
    assert(l.trigger(Fault::Trip) && !l.backup && l.unmet>0.);
    p.click(action);
    assert(l.backup && l.discharge>0. && !l.unmet && l.outage() && !l.called);
    assert(!p.ui.reserve(g,l,40));
    p.hit(EKeys::B);
    assert(!l.backup && !l.discharge && l.unmet>0. && l.outage());
    assert(p.hit(EKeys::M)==Destination::Service && l.outage());
    assert(l.callRepair());
    p.ui.open();
    assert(l.repairMinutes==90. && l.called);
    p.click(nav(1));
    p.click(mode(2));
    assert(g.settledPolicy==Policy::Self && l.called);
    Play micro(1); micro.start();
    micro.click(nav(1)); micro.click(mode(1)); micro.click(slider);
    assert(!micro.g.cfg.storage() && !canAdjust(micro.g,micro.l) && micro.l.reservePercent==80);
    assert(micro.l.trigger(Fault::Trip));
    micro.click(action);
    assert(!micro.l.backup && micro.l.outage());
}
void rollingHistory()
{
    Play p; p.start();
    auto& l=p.l;
    auto& b=p.g.cfg;
    assert(l.restart(b,Policy::Self,2028,2,28,21.5));
    assert(!l.recent.count && !l.reading(0).load);
    // Compare each day with the change in the independent running total.
    // Includes first and last partial days, leap day and two ring rollovers.
    Life::Reading book[69]{};
    for(int i=0;i<69;++i)
    {
        const auto before=l.total;
        l.advance(b,Policy::Self,i?24.:2.5);
        if(!i) assert(l.day==29 && l.month==2);
        if(i==1) assert(l.day==1 && l.month==3);
        assert(l.recent.count==std::min(i+1,29) && !l.reading(0).load);
        auto& row=book[i];
        row.pv=l.total.pv-before.pv;
        row.load=l.total.load-before.load;
        row.savings=l.total.euro()-before.euro();
        row.gridIn=l.total.gridIn-before.gridIn;
        assert(l.recent.size()==i+1);
        for(int j=1;j<=l.recent.size();++j)
        {
            const auto v=l.reading(j);
            const auto& want=book[i-j+1];
            assert(near(v.pv,want.pv) && near(v.load,want.load) && near(v.savings,want.savings));
            assert(near(v.gridIn,want.gridIn) && near(v.pv+v.discharge,v.used+v.charge+v.gridOut));
        }
    }
    p.click(period(2));
    p.click(historyPage(-1));
    assert(p.ui.historyOffset(l)==30);
    p.hit(EKeys::PageUp);
    assert(p.ui.historyOffset(l)==60);
    p.hit(EKeys::PageDown);
    assert(p.ui.historyOffset(l)==30);
    p.click(period(2));
    assert(!p.ui.historyOffset(l));
    const auto yesterday=l.reading(1);
    const auto before=l.total;
    l.advance(b,Policy::Self,15.25);
    assert(near(l.reading(1).pv,yesterday.pv) && !l.reading(70).load &&
           near(l.reading(0).pv,l.total.pv-before.pv) && near(l.reading(0).savings,l.total.euro()-before.euro()));
    assert(l.restart(b,Policy::Self,2029,1,1,0.) && !l.recent.count && !l.reading(1).pv && !l.reading(0).load);
}
void gridReplay()
{
    Play p; p.start(); p.click(nav(1));
    assert(p.hit(EKeys::Enter)==Destination::Stay && p.ui.compareGrid);
    p.hit(EKeys::Right); p.hit(EKeys::Right); p.hit(EKeys::Right);
    assert(p.ui.interval.from==16 && p.ui.interval.until==15);
    p.hit(EKeys::PageUp); p.hit(EKeys::Right);
    assert(p.ui.interval.until==17 && p.l.reservePercent==80);
    p.click(mode(2));
    assert(p.ui.gridRow==2 && p.g.settledPolicy==Policy::Self);
    p.click(nav(0)); assert(!p.ui.compareGrid);
    Play bare(1); bare.start(); bare.click(nav(1)); bare.hit(EKeys::Enter);
    assert(!bare.ui.compareGrid);
}
void storageControls()
{
    powercontrol::set(0,0,false);
    {
        Play bare(1); bare.start(); bare.hit(EKeys::Two); bare.hit(EKeys::Four);
        assert(!bare.ui.power.visible);
    }
    Play p;
    p.start(); p.hit(EKeys::Two);
    auto& b=p.g.cfg;
    auto& edit=p.ui.power;
    const auto left=powerTrack(0),right=powerTrack(1);
    const auto before=powercontrol::revision();
    p.click(powerButton);
    assert(edit.visible && !edit.dock && !edit.limit[0] && !edit.limit[1]);
    p.hit(EKeys::LeftMouseButton,left.x,left.mid(),true);
    assert(edit.limit[0]==200 && !edit.limit[1]);
    p.hit(EKeys::None,left.x+left.w+10,right.mid(),true);
    assert(!edit.limit[0] && !edit.limit[1] && edit.held==0);
    p.hit(EKeys::None,left.x-20,powerApply.mid(),true);
    p.hit(EKeys::None,left.x,powerApply.mid(),false);
    assert(edit.limit[0]==200 && edit.held==-1 && powercontrol::revision()==before);
    p.hit(EKeys::Right); p.hit(EKeys::Down);
    p.hit(EKeys::LeftMouseButton,right.x,right.mid()); p.hit(EKeys::Right); p.hit(EKeys::Right);
    assert(edit.limit[0]==201 && edit.limit[1]==202);
    p.hit(EKeys::Up); assert(edit.focus==0);
    p.click(powerCancel);
    assert(!edit.visible && powercontrol::revision()==before);
    p.hit(EKeys::Four); p.click(powerDock); assert(!edit.dock);
    p.hit(EKeys::LeftMouseButton,left.x,left.mid());
    p.hit(EKeys::LeftMouseButton,right.x,right.mid()); p.hit(EKeys::Right);
    const auto stored=p.l.stored,hour=p.l.hour,euros=p.l.total.euro();
    p.hit(EKeys::Enter);
    assert(!edit.visible && powercontrol::revision()==before+1);
    assert(powercontrol::charge(b.storageChargeW())==200. && powercontrol::discharge(b.storageDischargeW())==201.);
    assert(p.l.currentBuild(b) && near(stored,p.l.stored) && near(hour,p.l.hour) && near(euros,p.l.total.euro()));
    assert(b.storageChargeW()>200. && b.storageDischargeW()>201.);
    p.hit(EKeys::Enter); assert(p.ui.compareGrid);
    p.click(powerButton); p.click(powerReset); p.hit(EKeys::Escape);
    assert(p.ui.compareGrid && powercontrol::input()==200 && powercontrol::output()==201);
    p.hit(EKeys::Four); p.click(powerReset); p.click(powerApply);
    assert(p.ui.compareGrid && !powercontrol::input() && !powercontrol::output());
    assert(p.l.currentBuild(b) && powercontrol::revision()==before+2);
    p.hit(EKeys::Four);
    assert(p.click(solarfront::dismiss)==Destination::Close && !edit.visible);
    // Power Dock's higher AC ceiling is an opt-in replay, independent of
    // both slider positions. Even this replay never raises the home outlet.
    b.unit=2; b.peer=2; b.dock=0;
    p.l.applyEnvironment(b);
    assert(b.powerDock() && b.storageChargeW()==2400. && b.storageDischargeW()==2400.);
    assert(gridcharge::device(b).chargeW==800.);
    p.hit(EKeys::Four); p.click(powerDock);
    assert(edit.dock && !powercontrol::tariffDock());
    p.click(powerApply);
    assert(powercontrol::tariffDock() && gridcharge::device(b).chargeW==2400.);
    assert(gridcharge::device(b).tariffBusW==2400. && b.acLimitW()==800.);
    p.hit(EKeys::Four); p.click(powerReset); p.click(powerApply);
    assert(!powercontrol::tariffDock() && gridcharge::device(b).chargeW==800.);
    b.unit=4; b.peer=solarbankMaxUnit;
    assert(b.storageChargeW()==6000. && b.storageDischargeW()==6000.);
    p.hit(EKeys::Four); p.hit(EKeys::Left);
    assert(edit.limit[0]==5999 && !edit.dock);
    p.hit(EKeys::Escape);
    std::puts("Phone power OK: independent drags, keys, cancel, defaults, live refresh, Power Dock opt-in, 800 W outlet");
}
void payback()
{
    Play p; p.start();
    economics::Cache cache;
    double prior=0.;
    for(int pct:{10,40,90,10})
    {
        assert(p.ui.reserve(p.g,p.l,pct));
        const auto report=cache.live(p.g,p.g.settledPolicy,p.l);
        Life annual=p.l;
        annual.advance(p.g.cfg,p.g.settledPolicy,365.*24.);
        assert(report.valid && near(report.annual,annual.total.euro()));
        assert(!near(prior,report.annual) && near(report.years,report.invested/report.annual));
        prior=report.annual;
        std::printf("Reserve %d%%  annual saving %.2f EUR  recovery %.2f years\n",pct,report.annual,report.years);
    }
}
}
int main()
{
    // These checks follow the installation's exact trace: no ageing of storage or modules.
    solar::TestBench::agingDefault=false;
    solar::TestBench::storageAgingOn=solar::TestBench::moduleAgingOn=false;
    review();
    firstTrial();
    dispatch();
    incidents();
    rollingHistory();
    gridReplay();
    storageControls();
    payback();
    std::puts("Phone OK: preview, touch and keys, reserve, storage, backup, pending service, shared bench and payback");
}
