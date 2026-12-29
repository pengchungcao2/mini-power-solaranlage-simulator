#pragma once

// Synthetic, test-only states for exercising *existing* orders. These cases
// used to be legal in the game. A new review and payment must both fail.
// Never save or load a real household here.
#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>

namespace pvlegacy
{
using namespace solar;

// Independent oracle for the 500 W Jolywood fixtures, one head only.
// 2 x 15.78 A > 25 A on a 500/PRO, 3 x 15.78 A > 45 A on a
// Solarbank 4 and > 40 A on STREAM 5000. No thermal rise is needed.
inline bool overCurrent(const Build& b)
{
    if(b.panel!=0 || b.directStations || b.stationCount()!=1) return false;
    return ((b.unit==22 || b.unit==24) && b.count>=5 && b.count<=8) ||
           ((b.unit==4 || b.unit==16) && b.count>=9 && b.count<=12);
}
inline void checkShort(const Build& b)
{
    assert(overCurrent(b));
    const auto p=pvplan::plan(b);
    assert(p.unsafe() && p.groups==4);
    int faulted=0;
    for(int g=0;g<p.groups;++g)
    {
        const int ways=b.branchCount(p.tracker(g));
        const double maxA=b.unit==4?45.:b.unit==16?40.:25.;
        const bool unsafe=ways*15.78>maxA;
        assert(p.wiring(g).parallel==ways);
        assert(p.finding(g).shortCircuit==(unsafe?stringcheck::Level::Unsafe:stringcheck::Level::Ok));
        faulted+=int(unsafe);
    }
    assert(faulted==b.count-((b.unit==4 || b.unit==16)?8:4));
}
inline void reviewOld(Game& g)
{
    checkShort(g.cfg);
    const int funds=g.balanceCents;
    assert(g.inputConflict() && !g.reviewOrder());
    assert(g.stage==Stage::BuildPlan && g.editing && !g.paid && g.balanceCents==funds);
    // Construct the pre-check order screen from the unchanged item quotation.
    g.receipt=quote(g.cfg,g.budgetCents);
    assert(g.receipt.affordable());
    g.original=g.cfg;
    g.stage=Stage::Order;
    g.editing=g.wiring=g.landscaping=g.undoReady=false;
}
inline void deliverOld(Game& g)
{
    checkShort(g.cfg);
    const int funds=g.balanceCents;
    assert(!g.approveOrder() && !g.paid && g.balanceCents==funds && g.stage==Stage::Order);
    // The following tests need a previously paid order with real cable cuts.
    g.balanceCents=g.receipt.remaining();
    g.paid=true;
    g.stage=Stage::Delivery;
}
inline void mailOld(Game& g,int index)
{
    auto& u=g.upgrade;
    const auto q=g.upgradeOffer(index);
    const int funds=g.balanceCents,spent=u.spentCents,orders=u.orders;
    assert(q.addPanel() && q.valid() && !q.locked && q.dueCents<=funds && g.panelPlanConfirmed());
    auto next=g.cfg;
    assert(retrofit::verifyPanel(g.cfg,q) && retrofit::prepare(next,q));
    checkShort(next);
    assert(!g.orderUpgrade(index) && g.balanceCents==funds);
    assert(u.phase==UpgradePhase::Idle && u.orders==orders && u.spentCents==spent);
    assert(int(u.history.size())==orders && g.upgradeOffer(index)==q);
    // Reconstruct a historical paid extension so the teardown, reconnection,
    // old receipt, audit log and archive round trip are still checked.
    g.balanceCents-=q.dueCents;
    u.spentCents+=q.dueCents;
    ++u.orders;
    u.offer=q;
    u.links=0;
    u.phase=UpgradePhase::Mail;
}
}
