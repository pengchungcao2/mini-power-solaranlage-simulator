#pragma once
#include <algorithm>
#include <cmath>

namespace solar::daily
{
// This is passed to the live clock, never stored in a Life or any of its
// forecast copies. An empty account is the default for all other simulations.
constexpr int maxFunds=1000000000; // cents, with headroom for invoice arithmetic
struct Account
{
    int* funds=nullptr;
    int* available=nullptr;

    void close(double all,double day) const
    {
        if(!funds || !std::isfinite(all) || !std::isfinite(day)) return;
        // Round the accumulated meter at consecutive midnights. Sub-cent
        // savings then survive fast-forward, a month boundary and a reload.
        const auto cents=[](double euros)
        {
            return std::llround(std::clamp(euros*100.,-1.e15,1.e15));
        };
        const auto delta=cents(all)-cents(all-day);
        const int net=int(std::clamp<long long>(delta,-*available,maxFunds-*funds));
        *funds+=net;
        *available+=net;
    }
};

// The slider remains the initial grant. Once commissioned, receipt.start
// is the project's funded total. Its item prices, invoice total and actual
// upgrade expenditure never change when settling a day.
template<class Plant> Account project(Plant& g,bool playing)
{
    if(!playing || !g.finished() || !g.upgrade.ready || !g.receipt.valid() ||
       g.receipt.start>maxFunds || g.balanceCents<0 ||
       g.receipt.remaining()-g.upgrade.spentCents!=g.balanceCents) return {};
    return {&g.receipt.start,&g.balanceCents};
}
template<class Plant> void restart(Plant& g)
{
    // A replacement calendar discards the old meters. Keep purchases,
    // but do not pay out unspent savings a second time on the same dates.
    if(!g.upgrade.ready) return;
    const int invested=g.receipt.total+g.upgrade.spentCents;
    g.receipt.start=std::max(g.budgetCents,invested);
    g.balanceCents=g.receipt.start-invested;
}

// Legacy files have the original grant and no daily credits. A resumed
// project can have earned savings for only part of its metered history.
// Bound credits by self-consumption on CLOSED days, never exported or
// unserved power. The EV tariff may change during play (up to 3 EUR/kWh).
template<class Plant,class Meter> bool plausible(const Plant& g,const Meter& l)
{
    if(g.receipt.start==g.budgetCents || !g.receipt.size) return true;
    if(!g.upgrade.ready || g.receipt.start<0 || g.receipt.start>maxFunds) return false;
    const long long paid=static_cast<long long>(g.receipt.total)+g.upgrade.spentCents;
    const auto base=std::max<long long>(paid,g.budgetCents);
    if(l.days<=0) return g.receipt.start==base;
    const double solarKWh=std::max(0.,l.total.used-l.today.used);
    const double evKWh=std::max(0.,l.ev.total.solar-l.ev.today.solar);
    const double upper=solarKWh*Meter::tariff+evKWh*(3.-Meter::tariff);
    return std::isfinite(upper) && g.receipt.start-base<=std::ceil(upper*100.);
}
}
