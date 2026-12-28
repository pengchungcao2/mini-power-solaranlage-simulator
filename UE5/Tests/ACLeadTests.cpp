#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
#include <memory>

namespace
{
using namespace solar;
using Status=aclead::State;
void unavailable(const aclead::Result& lead)
{
    assert(lead.state==Status::Unavailable && lead.allowed() && !lead.shortenCm());
    assert(lead.metres==0. && !lead.number() && !lead.cents);
}
void boundaries()
{
    using namespace aclead;
    struct Example { double cm; State state; int m,cents,shorter; };
    constexpr Example cases[]={
        {160.,State::Supplied,3,0,0},{300.,State::Supplied,3,0,0},
        {300.1,State::Purchase,15,3790,0},{301.,State::Purchase,15,3790,0},
        {1200.,State::Purchase,15,3790,0},{1500.,State::Purchase,15,3790,0},
        {1500.1,State::TooLong,15,0,1},{1501.,State::TooLong,15,0,1},
        {1600.,State::TooLong,15,0,100}
    };
    for(auto rule:{unitRule(2),unitRule(4),unitRule(30),labRule("sb2pro"),labRule("sb2ac"),storeRule(3)})
    for(const auto& item:cases)
    {
        const auto q=choose(rule,item.cm);
        assert(q.cm==item.cm && q.state==item.state && q.metres==item.m);
        assert(q.cents==item.cents && q.shortenCm()==item.shorter);
        assert(q.allowed()==(item.cm<=1500.));
        if(item.cents) assert(choose(rule,item.cm,true).state==State::Owned && !choose(rule,item.cm,true).cents);
    }
    for(int id:{0,1,5,6,17,18,19})
    {
        assert(choose(unitRule(id),500.).state==State::Supplied);
        unavailable(choose(unitRule(id),501.,true));
        unavailable(choose(unitRule(id),1500.));
        assert(!choose(unitRule(id),1501.).allowed() && choose(unitRule(id),1501.).shortenCm()==1);
    }
    for(auto z:{unitRule(3),unitRule(23),storeRule(1),storeRule(2)})
    {
        assert(choose(z,300.).state==State::Supplied && choose(z,300.).number()==3);
        for(double cm:{300.01,301.,800.,1500.}) for(bool owns:{false,true})
            unavailable(choose(z,cm,owns));
        const auto over=choose(z,1600.);
        assert(!over.allowed() && over.state==State::TooLong && over.shortenCm()==100 && !over.cents);
    }
    assert(choose(unitRule(7),150.).number()==150);
    unavailable(choose(unitRule(7),150.01));
    assert(!choose(unitRule(7),1500.01).allowed());
    assert(choose(unitRule(16),1.).state==State::Pending);
    assert(choose(labRule("sb1"),500.).state==State::Pending);
    assert(choose(unitRule(16),1500.).state==State::Pending && !choose(unitRule(16),1500.01).allowed());
    assert(choose(unitRule(21),3000.).state==State::Fixed);
    for(double invalid:{-1.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})
        assert(!choose(solix,invalid).allowed());
    assert(invoice(solix,0,24,1200) && !invoice(solix,0,24,1250));
    assert(invoice(solix,15,1,3790) && !invoice(solix,15,2,7580));
    assert(!invoice(hoymiles,15,1,3790) && !invoice(solix,3,1,3790));
}
void defaults()
{
    auto owner=std::make_unique<Game>();
    for(auto site:{Site::Fence,Site::Balcony,Site::Wall,Site::Garden,Site::Flat,Site::Tile})
    for(int id:{0,2,3,7})
    {
        auto& g=*owner;
        g=Game{};
        g.cfg={site,0,id,site==Site::Fence?1:2};
        g.plan(true);
        const auto lead=g.cfg.acLead(g.cfg.outletAnchor());
        assert(lead.allowed() && g.cfg.layoutOK() && g.reviewOrder());
        int rows=0;
        for(int i=0;i<g.receipt.size;++i)
        {
            const auto& line=g.receipt.rows[i];
            if(line.kind!=Supply::AC) continue;
            ++rows;
            assert(!line.byLength() && line.amount==1 && line.cents==lead.cents && line.number==lead.number());
        }
        if(lead.state==Status::Unavailable)
        {
            unavailable(lead);
            assert(rows==0 && lead.cm>g.cfg.acRule().suppliedCm && lead.cm<=1500.);
        }
        else assert(rows==1 && (lead.state==Status::Supplied || lead.state==Status::Purchase));
        const int before=g.balanceCents;
        assert(g.approveOrder() && g.balanceCents==before-g.receipt.total);
        assert(!g.approveOrder());
    }
}
void zendureRoute(int id)
{
    auto owner=std::make_unique<Game>();
    auto& g=*owner;
    g.cfg={Site::Garden,0,id,2};
    g.plan(true);
    auto& b=g.cfg;
    b.mount={Face::Ground,b.house().front-90.,-440.};
    const auto source=b.acOrigin();
    const auto shortLead=b.acLead(b.outletAnchor());
    assert(shortLead.state==Status::Supplied && shortLead.number()==3 && !shortLead.cents);
    const auto included=quote(b,g.budgetCents);
    assert(included.valid());
    // Choose a legal floor socket. Allow for the real terminal and the
    // vertical drop before positioning it on the 8 m route.
    Anchor socket{Face::EG,600.,source.y};
    const auto outlet=b.homeOutlet(socket);
    socket.u=source.x-b.house().front+800.-std::abs(source.z-outlet.z);
    assert(b.setOutlet(socket) && b.layoutOK() && b.acLeadsFit(socket));
    const auto lead=b.acLead(socket);
    assert(std::abs(lead.cm-800.)<1.e-7);
    unavailable(lead);
    const auto eight=quote(b,g.budgetCents);
    assert(eight.valid() && eight.total==included.total && eight.measured==included.measured);
    assert(eight.size+1==included.size && eight.groups[3]==included.groups[3]);
    const auto cash=g.balanceCents;
    assert(g.reviewOrder() && g.receipt.total==included.total && cash==g.balanceCents);
    for(int i=0;i<g.receipt.size;++i)
        assert(g.receipt.rows[i].kind!=Supply::AC && g.receipt.rows[i].kind!=Supply::BatteryAC);

    // Same physical socket and DC topology, now with the head 8 m across
    // the lawn. Check both a stale approval and a fresh review.
    auto moved=std::make_unique<Game>(g);
    auto& far=moved->cfg;
    far.mount.v+=800.;
    const auto over=far.acLead(socket);
    assert(far.layoutOK() && far.wireLength()>0. && std::abs(over.cm-1600.)<1.e-7);
    assert(over.state==Status::TooLong && !over.allowed() && !far.acLeadsFit(socket));
    assert(!far.setOutlet(socket) && !quote(far,moved->budgetCents).valid());
    assert(!moved->approveOrder() && moved->reviseOrder() && !moved->reviewOrder());
    assert(!moved->paid && moved->balanceCents==cash);
    assert(g.approveOrder() && g.balanceCents==cash-included.total && !g.approveOrder());
    std::printf("Zendure %d: 8 m warning, no accessory, %d cents paid. 16 m rejected before payment.\n",id,included.total);
}
void installedEdit()
{
    auto owner=std::make_unique<Game>();
    auto& g=*owner;
    g.cfg={Site::Garden,0,2,2};
    g.plan(true);
    auto& b=g.cfg;
    b.mount={Face::Ground,b.house().front-90.,-440.};
    const auto nearMount=b.mount;
    assert(b.acLead(b.outletAnchor()).state==Status::Supplied);
    assert(g.reviewOrder() && g.approveOrder());
    g.stage=Stage::Work; g.step=Step::Finish; g.phone=false;
    const int cash=g.balanceCents;
    g.beginLayout();
    assert(g.editing);
    b.mount.v+=1650.;
    assert(g.editedAC() && !g.commit(true) && g.balanceCents==cash);
    b.mount=nearMount;
    b.mount.v+=700.;
    assert(b.layoutOK() && b.acLead(b.outletAnchor()).state==Status::Purchase);
    assert(g.commit(false) && cash==g.balanceCents && !retrofit::owns15(g));
    for(double dv:{700.,0.,700.})
    {
        g.step=Step::Finish;
        g.beginLayout();
        b.mount=nearMount;
        b.mount.v+=dv;
        assert(g.commit(true) && g.balanceCents==cash-3790 && retrofit::owns15(g));
        assert(g.balanceCents==g.receipt.remaining());
    }
}
void changed()
{
    auto owner=std::make_unique<Game>();
    auto& g=*owner;
    g.cfg={Site::Fence,0,2,1};
    g.plan(true);
    assert(g.cfg.acLead({}).cents==3790 && g.reviewOrder());
    const int initial=g.balanceCents;
    const auto at=g.cfg.unitAnchor();
    g.cfg.mount={Face::Ground,-660.,-460.};
    const auto over=g.cfg.acLead({});
    assert(!over.allowed() && over.shortenCm()>0);
    assert(!g.approveOrder() && g.balanceCents==initial && g.reviseOrder() && !g.reviewOrder());
    assert(!g.cfg.seedACLead()); // An explicit choice must never move automatically.
    g.cfg.mount=at;
    assert(g.reviewOrder() && g.approveOrder());
    assert(retrofit::owns15(g) && !retrofit::owns15(g,true));
    const auto reused=g.cfg.acLead({},retrofit::owns15(g));
    assert(reused.state==Status::Owned && !reused.cents);
    // A separate AC battery has its own connector and its own inventory.
    auto other=g.cfg;
    other.unit=0;
    other.acStore=solarbankMaxAC;
    other.acStoreOffset=103;
    assert(other.acStoreLead({},retrofit::owns15(g,true)).state==Status::Purchase);
    unavailable(other.acLead({})); // No 15 m accessory for the primary HMS.
    assert(other.acLeadsFit({}));
    UpgradeOffer q{};
    q.from=0; q.unit=2; q.panels=1; q.priceCents=q.dueCents=40000;
    q.grams=32000; q.afterWh=2688;
    const auto longOne=aclead::choose(aclead::solix,1200.);
    retrofit::priceLead(q,longOne);
    assert(q.bought15() && q.valid() && q.dueCents==43790);
    retrofit::priceLead(q,longOne);
    assert(q.bought15() && q.dueCents==43790);
    retrofit::priceLead(q,aclead::choose(aclead::solix,150.));
    assert(!q.bought15() && q.dueCents==40000);
    q.relocated=true;
    q.acHalfMetres=24;
    q.cableCents=q.acCents=1200;
    assert(q.valid() && q.historicAC());
    ++q.acCents; ++q.cableCents;
    assert(!q.valid());
}
}
int main()
{
    boundaries();
    defaults();
    zendureRoute(3);
    zendureRoute(23);
    installedEdit();
    changed();
    std::puts("AC leads: all boundaries, default sites, review, payment, stock and historic pricing OK.");
}
