// Standalone C++20. No engine, save file or random weather needed.
#include "../Source/Solarwerk/SolarPark.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace solar;

static void nearValue(double got,double expected)
{
    assert(std::abs(got-expected)<=1.e-8+1.e-10*std::abs(expected));
}

static void settle(Farm& f,double kWh,int watts=500)
{
    const Farm was=f;
    assert(f.operate(1,kWh,watts));
    const double days=weather::days[was.month];
    assert(f.valid() && f.month==was.month+1);
    assert(f.lastPV<=days*16.*std::min(300.,.6*watts)*f.groups+1.e-6);
    assert(f.lastPV<=kWh*150.*was.health*f.groups+1.e-5);
    assert(f.lastSold<=days*24.*f.grid()+1.e-6);
    assert(f.lastDischarge<=days*4.*std::min(f.power(),f.grid())+1.e-6);
    const double charged=(f.stored-was.stored+f.lastDischarge/.95)/.95;
    assert(charged>=-1.e-8 && charged<=days*19.*f.power()+1.e-6);
    nearValue(f.lastPV+f.lastDischarge,f.lastSold+f.lastLoss+charged);
    nearValue(f.budget,was.budget+f.lastRevenue);
    nearValue(f.revenue,was.revenue+f.lastRevenue);
    nearValue(f.generated,was.generated+f.lastPV);
    nearValue(f.sold,was.sold+f.lastSold);
    const double tolerance=1.e-8+1.e-10*f.lastSold;
    assert(f.lastRevenue+tolerance>=.08*f.lastSold+.15*f.lastDischarge);
    assert(f.lastRevenue<=.23*f.lastSold+tolerance);
    nearValue(f.health,std::max(.55,was.health-.01));
}

static void parity()
{
    // Agreed fixture with the independent JavaScript implementation.
    Farm f;
    assert(f.groups==1 && f.capacity()==215. && f.power()==108. && f.grid()==150.);
    assert(f.rated(450)==270. && !f.can(3));
    settle(f,120.5);
    nearValue(f.lastPV,18075.);
    nearValue(f.sold,17390.96052631579);
    nearValue(f.revenue,2341.0393421052636);
    settle(f,221.25);
    nearValue(f.lastLoss,2251.690207766321);
    const Farm feb=f;
    assert(f.operate(2,0.) && f.operate(4,0.,500,10) && f.operate(5,0.));
    assert(f.cost(3)==1100. && f.operate(3,0.) && !f.operate(3,0.));
    assert(f.month==2 && f.health==1. && f.stored==feb.stored && f.sold==feb.sold);
    assert(f.groups==2 && f.cabinets==11 && f.containers==1 && f.spent==1001100.);
    settle(f,310.);
    nearValue(f.budget,816905.316494349);
    nearValue(f.generated,143930.625);
    nearValue(f.sold,132721.2999293637);
    nearValue(f.stored,3133.8421052631584);
    nearValue(f.revenue,18005.316494349114);
    nearValue(f.lastLoss,338.1355553906905);
    nearValue(f.lastDischarge,37200.);
    const double carry=f.stored;
    settle(f,0.);
    nearValue(f.lastSold,.95*carry);
    nearValue(f.lastRevenue,.23*f.lastSold);
    nearValue(f.stored,0.);
}

static void limits()
{
    Farm f;
    assert(!f.operate(0,0.) && !f.operate(6,0.) && !f.operate(2,0.,500,2));
    assert(!f.operate(1,-1.) && !f.operate(1,100.,0));
    assert(!f.operate(1,std::numeric_limits<double>::quiet_NaN()));
    assert(!f.operate(1,std::numeric_limits<double>::infinity()));
    assert(!f.operate(5,0.,500,10) && !f.operate(4,0.,500,1000));
    assert(f.month==0 && f.budget==1800000. && f.spent==0. && !f.containers && f.cabinets==1);
    Farm direct;
    direct.cabinets=0;
    settle(direct,1.e6,450);
    nearValue(direct.lastPV,31.*8.*270.);
    nearValue(direct.lastSold,31.*8.*150.);
    nearValue(direct.lastLoss,direct.lastPV-direct.lastSold);
    nearValue(direct.revenue,.08*direct.sold);
    settle(f,1.e6,450);
    assert(f.lastLoss<direct.lastLoss && f.revenue>direct.revenue);
    Farm large;
    large.budget=1.e12;
    large.groups=large.cabinets=large.containers=Farm::maxGroups-1000;
    for(int option:{2,4,5})
    {
        assert(large.operate(option,0.,500,1000));
        assert(!large.can(option));
    }
    assert(large.groups==Farm::maxGroups && large.capacity()==2247.e9);
    settle(large,1.e6,600);
    nearValue(large.lastPV,31.*8.*300.*Farm::maxGroups);
}

static void weatherAndYears()
{
    Build b{Site::Park};
    b.city=0; b.unit=1; b.panel=2; b.count=4; b.resetPose();
    assert(b.watts()==450 && !parkPotential(b,-1) && !parkPotential(b,12));
    auto panel=b.spec();
    panel.acLimitW=2000.;
    Farm f;
    assert(f.operate(2,0.,450,10) && f.operate(4,0.,450));
    assert(f.budget==250000.);
    double samples[12]{},year=0.,residential=0.;
    for(int m=0;m<12;++m)
    {
        samples[m]=parkPotential(b,m);
        double monthly=0.;
        for(int d=1;d<=weather::days[m];++d)
        {
            monthly+=energy::production(panel,m,nullptr,energy::Irradiance::Typical,d).kWh();
            residential+=energy::production(b.spec(),m,nullptr,energy::Irradiance::Typical,d).kWh();
        }
        nearValue(samples[m],monthly);
        year+=samples[m];
        settle(f,samples[m],450);
    }
    assert(year>residential && f.month==12 && !f.can(1) && !f.can(2));
    assert(f.budget>=500000.);
    for(int i=1;i<=20;++i)
    {
        f.month=0;
        ++f.years;
        if(i==1) assert(f.operate(5,0.));
        assert(f.operate(2,0.));
        for(double k:samples) settle(f,k,450);
    }
    assert(f.groups>12 && f.health==.55 && f.containers==1);
    nearValue(f.budget,1800000.+f.revenue-f.spent);
}

int main()
{
    parity();
    limits();
    weatherAndYears();
    std::puts("Park: AC balance, dispatch, JS parity, transactions and 21 seasons OK");
}
