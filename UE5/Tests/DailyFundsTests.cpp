#include "../Source/Solarwerk/SolarModel.h"
#include "../Source/Solarwerk/SolarArchive.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <filesystem>

namespace
{
using namespace solar;
struct House
{
    Game g;
    Life l;
    House()
    {
        g.cfg.assignJob(int(Site::Garden));
        g.cfg.count=2; g.cfg.unit=2; g.cfg.panel=0; g.cfg.city=2;
        g.plan(true);
        assert(g.reviewOrder() && g.approveOrder() && g.skipInstallation());
        assert(g.finished() && g.beginUpgrade());
        g.phone=false;
        l.begin(g.cfg,g.settledPolicy,2027,5,29,0.);
        l.autoEvents=false;
        l.setInvestment(g.receipt.total,0);
    }
    daily::Account live() { return daily::project(g,true); }
    void advance(double hours) { l.advance(g.cfg,g.settledPolicy,hours,live()); }
    int closed() const { return int(std::llround(100.*(l.total.euro()-l.today.euro()))); }
};

void clockAndBudget()
{
    House h;
    auto& g=h.g;
    const auto grant=g.budgetCents, cash=g.balanceCents, invoice=g.receipt.total;
    h.advance(23.);
    assert(h.l.today.used>0. && g.balanceCents==cash);
    h.l.rate=3;
    h.l.tick(g.cfg,g.settledPolicy,1.,h.live());
    assert(h.l.days==1 && g.balanceCents==cash+h.closed() && g.balanceCents>cash);
    const int first=g.balanceCents;
    h.l.running=false;
    h.l.tick(g.cfg,g.settledPolicy,100.,h.live());
    h.advance(0.);
    assert(g.balanceCents==first);
    h.l.skipPeriod(g.cfg,g.settledPolicy,6,h.live());
    assert(h.l.days==7 && h.l.month==6 && g.balanceCents==cash+h.closed());
    auto preview=h.l;
    preview.skipDay(g.cfg,g.settledPolicy);
    preview.skipDay(g.cfg,g.settledPolicy,daily::project(g,false));
    assert(g.balanceCents==cash+h.closed());
    std::printf("PASS first date closes once, 7 days = %d cents, no preview payout.\n",h.closed());
    House single;
    single.advance(7*24.);
    assert(single.g.balanceCents==g.balanceCents);
    h.l.skipMonth(g.cfg,g.settledPolicy,h.live());
    h.l.skipPeriod(g.cfg,g.settledPolicy,90,h.live());
    assert(h.l.days==127 && g.balanceCents==cash+h.closed());
    assert(g.receipt.total==invoice && g.budgetCents==grant && g.receipt.start>baseBudget);
    assert(g.beginUpgrade() && daily::plausible(g,h.l));
    assert(h.l.restart(g.cfg,g.settledPolicy,2027,5,29,0.));
    daily::restart(g);
    assert(g.balanceCents==cash && g.receipt.start==grant);
    std::puts("PASS month/quarter skip beyond history, original grant, calendar reset.");
}

void outageAndLoss()
{
    House h;
    const auto cash=h.g.balanceCents;
    h.l.backup=false;
    assert(h.l.trigger(Fault::Trip));
    h.advance(24.);
    assert(h.l.total.unmet>0. && h.l.total.used==0. && h.g.balanceCents==cash);
    int funds=300,available=1;
    daily::Account a{&funds,&available};
    a.close(-.03,-.03);
    assert(!available && funds==299);
    a.close(.01,.04);
    assert(available==4 && funds==303);
    funds=daily::maxFunds;
    a.close(1.,.99);
    assert(available==4 && funds==daily::maxFunds);
    std::puts("PASS unmet load gives no credit, standby losses and cash limits.");
}

void spend()
{
    House h;
    auto& g=h.g;
    int index=-1;
    for(int i=0;i<g.upgradeCount();++i)
    {
        const auto q=g.upgradeOffer(i);
        if(!q.addAC() && !q.addPanel() && q.unit==2 && q.pack==1 && q.dock==-1)
        {index=i; break;}
    }
    assert(index>=0);
    const int due=g.upgradeOffer(index).dueCents;
    g.budgetCents=g.receipt.start=g.receipt.total+due-1;
    g.balanceCents=due-1;
    assert(!g.orderUpgrade(index));
    h.advance(24.);
    assert(g.balanceCents>=due && g.orderUpgrade(index));
    assert(g.balanceCents==h.closed()-1 && g.upgrade.spentCents==due && g.beginUpgrade());
    daily::restart(g);
    assert(!g.balanceCents && g.upgrade.spentCents==due && g.beginUpgrade());
    std::puts("PASS a purchase one cent out of reach can be paid after settlement.");
}

void roundTrip()
{
    namespace fs=std::filesystem;
    const auto name="solar-daily-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto dir=fs::temp_directory_path()/name;
    assert(fs::create_directory(dir));
    const auto old=dir/"old.swa", current=dir/"current.swa";
    House source;
    auto& g=source.g;
    // Simulate an existing project whose pre-update days did not pay out.
    source.l.advance(g.cfg,g.settledPolicy,72.);
    const int past=source.closed(), cash=g.balanceCents;
    assert(past>0 && archive::save(old.wstring().c_str(),g,source.l));
    House h;
    int award=0;
    assert(archive::load(old.wstring().c_str(),h.g,h.l,award));
    h.advance(0.);
    assert(h.g.balanceCents==cash);
    h.advance(37.);
    assert(h.g.balanceCents==cash+h.closed()-past);
    assert(archive::save(current.wstring().c_str(),h.g,h.l));
    assert(archive::load(current.wstring().c_str(),g,source.l,award));
    assert(g.balanceCents==h.g.balanceCents && g.beginUpgrade());
    source.advance(11.);
    assert(g.balanceCents==cash+source.closed()-past);
    ++g.balanceCents;
    assert(!archive::save(current.wstring().c_str(),g,source.l));
    --g.balanceCents;
    g.receipt.start+=1000000; g.balanceCents+=1000000;
    assert(!archive::save(current.wstring().c_str(),g,source.l));
    fs::remove(current);
    fs::remove(old);
    fs::remove(dir);
    std::puts("PASS legacy baseline, same-format round trip, no double credit and balance validation.");
}
}

int main()
{
    clockAndBudget();
    outageAndLoss();
    spend();
    roundTrip();
}
