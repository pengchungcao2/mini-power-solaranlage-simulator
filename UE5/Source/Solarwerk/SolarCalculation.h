#pragma once
#include "SolarEconomics.h"
#include "SolarTestBench.h"

// Read-only arithmetic for the displayed meters. Do not advance the clock,
// re-price an old order or fold tariff arbitrage into PV savings here.
namespace solar::calculation
{
struct Column
{
    Life::Reading energy{};
    economics::StorageTrace storage{};
    double bill=0.,price=-1.,extra=0.,gain=0.,years=-1.,extraYears=-1.;
    bool priced=false,extraKnown=false;
    double raw() const { return energy.used*Life::tariff; }
    double creditCorrection() const { return energy.savings-raw(); }
    double tariffCorrection() const { return bill-energy.gridIn*Life::tariff; }
    double storageLoss() const
    {
        return energy.charge-energy.discharge-(storage.endWh-storage.startWh)*.001;
    }
    double coverage() const { return energy.load>0.?energy.used*100./energy.load:0.; }
    double yield() const { return priced?100.*energy.savings/price:0.; }
};
struct Table
{
    Column col[3]{};
    bool year=false;
    int count=0;
};
inline Table trial(const TestBench& test,double outlay)
{
    Table t;
    t.count=test.upgradeView()?2:3;
    t.year=test.days==365 && test.intervals()==1 && test.finished();
    for(int i=0;i<t.count;++i)
    {
        const auto& home=test.live(i);
        const auto& v=test.columns[i];
        auto& c=t.col[i];
        c.energy=Life::Reading::from(home.total);
        c.storage={v.startWh,home.stored,home.ownDrawWh};
        c.bill=v.gridCost;
        c.price=test.upgradeView()?outlay+(i?test.upgradeCents()*.01:0.):
            economics::alternative(test.originalSetup(),test.setup(i),outlay);
        c.priced=outlay>0. && c.price>0.;
        c.extraKnown=i && (test.upgradeView() || (c.priced && t.col[0].priced));
        c.extra=i && test.upgradeView()?test.upgradeCents()*.01:c.price-t.col[0].price;
        // Match the visible per-column cents before comparing to A.
        c.gain=(std::llround(v.saved*100.)-std::llround(test.columns[0].saved*100.))*.01;
        if(t.year && c.priced) c.years=economics::payback(c.price,v.saved);
        if(t.year && c.extraKnown) c.extraYears=economics::payback(c.extra,c.gain);
    }
    return t;
}
inline Table upgrade(const economics::Delta& delta,double paid,bool missing)
{
    Table t;
    if(!delta.valid) return t;
    t.year=true;
    t.count=2;
    for(int i=0;i<2;++i)
    {
        auto& c=t.col[i];
        c.energy=i?delta.planned:delta.prior;
        c.storage=i?delta.plannedStorage:delta.priorStorage;
        c.bill=i?delta.billAfter:delta.billBefore;
        c.price=paid+(i?delta.cost:0.);
        c.priced=!missing && c.price>0. && (!i || !delta.missingCost);
        if(c.priced) c.years=economics::payback(c.price,c.energy.savings);
    }
    auto& after=t.col[1];
    after.extraKnown=!delta.missingCost;
    after.extra=delta.cost;
    after.gain=delta.annual;
    if(after.extraKnown) after.extraYears=delta.years;
    return t;
}
}
