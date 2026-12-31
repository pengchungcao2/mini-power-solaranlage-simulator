#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

namespace
{
using namespace solar;

struct Owner
{
    Game g;
    Life home;

    Owner(Site site,int model,int unit,int count,bool local=false)
    {
        g.cfg={site,model,unit,count};
        if(site==Site::Tile) g.cfg.homeStyle=0;
        if(g.cfg.roof()) g.cfg.widthStep=g.cfg.depthStep=1;
        if(local)
        {
            // Deliberately synthetic grid. Never load a save or a private address.
            g.cfg.city=27;
            auto& w=g.cfg.localWeather;
            w.source=27; w.cell=900; w.year=2025;
            w.latitude=51.; w.longitude=10.;
            for(int m=0;m<12;++m) {w.ghi[m]=65.+m; w.dhi[m]=41.;}
            assert(w.valid());
        }
        g.cfg.resetPose();
        g.plan(true);
        assert(g.reviewOrder() && g.approveOrder());
        g.stage=Stage::Work;
        g.step=Step::Finish;
        assert(g.beginUpgrade());
        home.begin(g.cfg,g.settledPolicy,2027,5,16,7.25);
        home.setInvestment(g.receipt.total,0);
        home.advance(g.cfg,g.settledPolicy,5.);
        assert(home.currentBuild(g.cfg) && home.total.pv>0. && retrofit::balanced(g));
    }
};

struct Snapshot
{
    int balance,spent,orders;
    double hour,stored;
    Life::Totals totals;
    explicit Snapshot(const Owner& o):balance(o.g.balanceCents),spent(o.g.upgrade.spentCents),
        orders(o.g.upgrade.orders),hour(o.home.hour),stored(o.home.stored),totals(o.home.total) {}
    void verify(const Owner& o,int cost=0) const
    {
        const auto& g=o.g;
        const auto& h=o.home;
        assert(g.balanceCents==balance-cost && g.upgrade.spentCents==spent+cost && retrofit::balanced(g));
        assert(g.upgrade.orders==orders+(cost>0) && int(g.upgrade.history.size())==g.upgrade.orders);
        assert(h.hour==hour && h.stored==stored && h.total.pv==totals.pv && h.total.load==totals.load);
        assert(h.total.used==totals.used && h.total.gridIn==totals.gridIn && h.total.gridOut==totals.gridOut);
        assert(h.total.charge==totals.charge && h.total.discharge==totals.discharge && h.total.euro()==totals.euro());
        for(int i=0;i<g.cfg.count;++i) assert(h.total.module[i]==totals.module[i]);
    }
};

void near(double a,double b)
{
    if(!(std::abs(a-b)<1.e-7)) std::fprintf(stderr,"observed %.12f expected %.12f\n",a,b);
    assert(std::abs(a-b)<1.e-7);
}

// Independent accounting boundary for the UI's annual energy value. Add the
// inverter's metered minute powers, excluding unused DC and stored energy.
double annualAC(const Build& b)
{
    const auto spec=b.spec();
    assert(!spec.balcony);
    energy::MinuteDay minutes;
    double wh=0.;
    for(int m=0;m<12;++m)
    {
        const energy::MonthShape shape(spec,m);
        for(int d=1;d<=weather::days[m];++d)
        {
            energy::production(spec,m,nullptr,energy::Irradiance::Typical,d,&shape,&minutes);
            for(const auto& row:minutes)
            {
                assert(row.pv>=0. && row.pv<=spec.acLimitW+1.e-6);
                wh+=row.pv/60.;
            }
        }
    }
    return wh*.001;
}

void anchors(const Build& a,const Build& b)
{
    assert(a.count==b.count);
    for(int i=0;i<a.count;++i)
    {
        const auto x=a.panelAnchor(i),y=b.panelAnchor(i);
        assert(x.face==y.face && a.lines[i].port==b.lines[i].port);
        near(x.u,y.u);
        near(x.v,y.v);
    }
}

void adjustAndCancel()
{
    Owner owner(Site::Garden,0,0,2);
    auto& g=owner.g;
    auto& home=owner.home;
    const auto orig=g.cfg;
    const Snapshot saved(owner);
    assert(orig.rearApplicable() && orig.rearEnabled);
    assert(!g.adjustInstalled(-1,0,1) && !g.adjustInstalled(orig.count,0,1));
    assert(!g.adjustInstalled(0,-1,1) && !g.adjustInstalled(0,5,1) && !g.adjustInstalled(0,0,0));
    assert(!g.panelMove.adjusted() && !g.commitInstalled(home));
    assert(g.adjustInstalled(0,1,-1) && g.movePreview().headingDeg==355);
    assert(g.adjustInstalled(0,1,1) && !g.panelMove.adjusted());
    assert(g.adjustInstalled(0,1,-1,true) && g.movePreview().headingDeg==359);
    assert(g.adjustInstalled(0,1,2,true) && g.movePreview().headingDeg==1);
    assert(g.adjustInstalled(0,0,1,true) && g.movePreview().mountTilt(Site::Garden)==21);
    assert(g.adjustInstalled(0,2,-1) && g.movePreview().city==26);
    assert(!g.adjustInstalled(1,1,1));
    const auto at=orig.panelAnchor(0);
    assert(!g.moveInstalled(0,at.u,at.v-50.) && !g.rotateInstalled(0) && !g.switchInstalled(0,Site::Balcony));
    assert(!g.panelMove.offer.valid() && g.panelMove.adjusted());
    Build draft;
    assert(g.previewUpgrade(g.panelMove.offer,draft));
    assert(draft.headingDeg==1 && draft.city==26 && draft.mountTilt(Site::Garden)==21);
    anchors(orig,draft);
    assert(g.cfg.spec()==orig.spec() && home.currentBuild(orig));
    g.panelMove={}; // Reset or leave the draft through Esc.
    assert(!g.commitInstalled(home) && g.movePreview().spec()==orig.spec());
    saved.verify(owner);

    assert(g.adjustInstalled(0,4,1) && !g.movePreview().rearEnabled);
    const double before=g.adjustmentEnergy(home,false),after=g.adjustmentEnergy(home,true);
    near(before,annualAC(orig));
    near(after,annualAC(g.movePreview()));
    assert(before>after);
    assert(g.adjustInstalled(0,4,1) && !g.panelMove.adjusted());
    assert(g.adjustInstalled(0,4,1) && g.adjustInstalled(0,0,1) &&
           g.adjustInstalled(0,1,4) && g.adjustInstalled(0,2,1));
    assert(g.previewUpgrade(g.panelMove.offer,draft));
    assert(draft.headingDeg==20 && draft.city==1 && draft.mountTilt(Site::Garden)==25 && !draft.rearEnabled);
    anchors(orig,draft);
    const double projected=home.previewEnvironment(draft);
    saved.verify(owner);
    assert(g.commitInstalled(home) && !g.commitInstalled(home) && !g.panelMove.adjusted());
    assert(home.currentBuild(g.cfg) && g.cfg.spec()==draft.spec() && home.layoutDirty);
    near(home.pv,projected);
    saved.verify(owner);
    const double start=home.total.pv;
    energy::MinuteDay meters;
    energy::production(g.cfg.spec(),home.month-1,nullptr,energy::Irradiance::Typical,home.day,nullptr,&meters);
    const double current=meters[Life::minuteOfDay(home.hour)].pv;
    home.advance(g.cfg,g.settledPolicy,1./60.);
    near((home.total.pv-start)*60000.,current);
    std::printf("Settings: exposed bifacial garden %.3f kWh, rear disabled %.3f kWh; next minute %.2f W.\n",
                before,after,current);
}

void siteAndYaw()
{
    Owner owner(Site::Garden,0,0,1,true);
    auto& g=owner.g;
    const auto orig=g.cfg;
    const Snapshot saved(owner);
    assert(g.adjustInstalled(0,2,1) && g.movePreview().city==0);
    assert(g.movePreview().localWeather==weather::LocalClimate{});
    assert(g.adjustInstalled(0,2,-1) && !g.panelMove.adjusted());
    assert(g.movePreview().localWeather==orig.localWeather);
    assert(g.adjustInstalled(0,3,-1,true) && g.movePreview().angle(0)==359);
    assert(g.adjustInstalled(0,3,2,true) && g.movePreview().angle(0)==1);
    assert(g.adjustInstalled(0,1,2));
    const auto draft=g.movePreview();
    anchors(orig,draft);
    assert(draft.spec().azimuth[0]==11 && draft.localWeather==orig.localWeather);
    assert(g.commitInstalled(owner.home));
    saved.verify(owner);
    assert(g.adjustInstalled(0,2,-1) && g.commitInstalled(owner.home));
    assert(g.cfg.city==26 && !g.cfg.localWeather.active(26) && owner.home.currentBuild(g.cfg));
    saved.verify(owner);
}

void physicalMove()
{
    Owner owner(Site::Tile,0,1,4);
    auto& g=owner.g;
    auto& h=owner.home;
    const Snapshot saved(owner);
    const auto orig=g.cfg;
    assert(!orig.rearApplicable() && !g.adjustInstalled(0,4,1) && !g.adjustInstalled(0,3,1));
    assert(g.adjustInstalled(0,1,1));
    assert(!g.rotateInstalled(0) && !g.switchInstalled(0,Site::Balcony));
    g.panelMove={};
    const auto at=orig.panelAnchor(0);
    assert(!g.moveInstalled(0,std::numeric_limits<double>::quiet_NaN(),0.));
    assert(!g.moveInstalled(0,at.u,orig.center(1).y) && !g.moveInstalled(0,at.u,10000.));
    assert(g.moveInstalled(0,at.u,at.v-50.));
    assert(g.rotateInstalled(0) && !g.movePreview().portrait(0));
    const auto paid=g.panelMove.offer;
    assert(paid.valid() && paid.movesPanel() && paid.dueCents>0 && !g.panelMove.adjusted());
    for(int f=0;f<=4;++f) assert(!g.adjustInstalled(0,f,1));
    assert(g.panelMove.offer==paid && !g.adjustInstalled(1,2,1));
    saved.verify(owner);
    assert(g.commitInstalled(h) && !g.commitInstalled(h));
    saved.verify(owner,paid.dueCents);
    const auto moved=g.cfg;
    assert(g.adjustInstalled(0,1,1) && g.commitInstalled(h));
    anchors(moved,g.cfg);
    assert(g.cfg.headingDeg==5 && !g.cfg.portrait(0));
    saved.verify(owner,paid.dueCents);
}

void fineLocation()
{
    Owner owner(Site::Garden,0,0,2,true);
    auto& g=owner.g;
    const Snapshot saved(owner);
    const auto original=g.cfg;
    auto cell=original.localWeather;
    ++cell.cell;
    cell.longitude+=.01;
    for(double& monthly:cell.ghi) monthly+=30.;
    assert(!g.setInstalledLocation(0,original.city+1,cell));
    assert(!g.setInstalledLocation(0,weather::cityCount,{}));
    auto bad=cell;
    bad.ghi[8]=-1.;
    assert(!g.setInstalledLocation(0,original.city,bad));
    assert(!g.panelMove.adjusted());
    assert(g.setInstalledLocation(0,original.city,cell));
    assert(g.panelMove.adjusted() && g.movePreview().localWeather==cell);
    assert(g.adjustmentEnergy(owner.home,true)>g.adjustmentEnergy(owner.home,false));
    assert(g.setInstalledLocation(0,original.city,original.localWeather) && !g.panelMove.adjusted());
    assert(g.adjustInstalled(0,1,-1,true));
    assert(g.setInstalledLocation(0,original.city,cell));
    assert(g.adjustInstalled(0,1,3,true));
    Build preview;
    assert(g.previewUpgrade(g.panelMove.offer,preview));
    assert(preview.localWeather==cell && preview.headingDeg==2);
    near(g.adjustmentEnergy(owner.home,true),annualAC(preview));
    assert(g.cfg.localWeather==original.localWeather && owner.home.currentBuild(original));
    saved.verify(owner);
    g.panelMove={};
    assert(!g.commitInstalled(owner.home));
    assert(g.setInstalledLocation(0,original.city,cell));
    assert(g.commitInstalled(owner.home) && owner.home.currentBuild(g.cfg));
    assert(g.cfg.localWeather==cell && g.cfg.headingDeg==original.headingDeg);
    assert(g.setInstalledLocation(0,original.city,{}) && g.commitInstalled(owner.home));
    assert(g.cfg.localWeather==weather::LocalClimate{} && owner.home.currentBuild(g.cfg));
    saved.verify(owner);
    std::puts("PASS same station, new fine cell, preview + compass, cancel, commit and return to coarse data.");
}

void unavailable()
{
    Owner owner(Site::Garden,1,0,2);
    auto& g=owner.g;
    assert(!g.cfg.rearApplicable() && !g.adjustInstalled(0,4,1));
    assert(g.adjustInstalled(0,1,1));
    const Snapshot saved(owner);
    auto stale=owner.home;
    stale.isolated=true;
    assert(!g.commitInstalled(stale));
    stale=owner.home;
    stale.active=false;
    assert(!g.commitInstalled(stale));
    assert(g.panelMove.adjusted() && g.cfg.headingDeg==0);
    saved.verify(owner);
}
}

int main()
{
    adjustAndCancel();
    siteAndYaw();
    physicalMove();
    fineLocation();
    unavailable();
    std::puts("PASS installed adjustments, location, panel geometry, preview, AC meter and paid/free separation.");
}
