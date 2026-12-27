#include <cassert>
#include <iostream>
#include "../Source/Solarwerk/SolarModel.h"
#include "../Source/Solarwerk/SolarFreightRoute.h"

int main()
{
    using namespace solar;
    using solartruck::UpgradeLanding;
    int cases=0;
    for(Site site:{Site::Garden,Site::Wall,Site::Balcony,Site::Fence,Site::Tile,Site::Flat})
    {
        Build b;
        b.site=site;
        b.count=2;
        b.resetPose();
        assert(b.seedEnvironment());
        for(bool panels:{false,true})
        {
            const auto gate=UpgradeLanding(b,panels);
            assert(!gate.pickup && gate.Y==-172. && gate.TruckX==-1230.);
            ++cases;
        }
    }
    Build base;
    base.site=Site::Flat;
    base.count=2;
    base.resetPose();
    base.customEnvironment=true;
    auto facade=base;
    facade.mount={Face::Facade,128.,-132.};
    assert(facade.unitOK());
    const auto wallRoute=UpgradeLanding(facade,true);
    assert(!wallRoute.pickup && std::abs(wallRoute.Y-facade.mount.v)>91.);
    ++cases;
    auto obstruct=[](Build& b,double x,double y,int scale=100)
    {
        b.decor[b.items++]={Item::House,{Face::Ground,x,y},1,scale};
        assert(b.itemOK(b.items-1));
    };
    for(bool panels:{false,true})
    {
        auto plot=base;
        plot.mount={Face::Ground,-621.,-172.};
        assert(plot.unitOK());
        const auto moved=UpgradeLanding(plot,panels);
        assert(!moved.pickup && moved.Y>5.);
        plot=base;
        obstruct(plot,-1605.,-1080.,50);
        auto alt=UpgradeLanding(plot,panels);
        assert(!alt.pickup && alt.TruckX==-1146.);
        plot=base;
        obstruct(plot,-1230.,0.);
        auto curb=UpgradeLanding(plot,panels);
        assert(curb.pickup && !curb.offsite && std::abs(curb.Y)>900.);
        for(double y:{-2720.,-1050.,1050.,2720.}) obstruct(plot,-1230.,y,250);
        auto fallback=UpgradeLanding(plot,panels);
        assert(fallback.pickup && fallback.offsite && std::abs(fallback.Y)>neighbourRange*2.);
        assert(plot.items==5 && plot.decor[0].at.u==-1230. && plot.decor[0].at.v==0.);
        cases+=4;
    }
    {
        UpgradeOffer van;
        van.unit=2;
        van.grams=32000;
        auto pallet=van;
        pallet.grams=55000;
        assert(!van.pallet() && pallet.pallet());
        // A 292 cm gap between overhangs fits the courier's mirrors only.
        auto plot=base;
        obstruct(plot,-1577.5,-1080.,50);
        obstruct(plot,-836.5,-1080.,50);
        const auto narrow=UpgradeLanding(plot,van);
        assert(!narrow.pickup && narrow.TruckX==-1230.);
        assert(UpgradeLanding(plot,pallet).pickup);
        // Widen the gap off centre. No standard truck line fits here.
        plot=base;
        obstruct(plot,-1577.5,-1080.,50);
        obstruct(plot,-794.5,-1080.,50);
        const auto aisle=UpgradeLanding(plot,pallet);
        assert(!aisle.pickup && aisle.TruckX>=-1200. && aisle.TruckX<=-1172.);
        // The box clears this tree. The returning driver's sleeve would not.
        plot=base;
        plot.decor[plot.items++]={Item::Maple,{Face::Ground,-718.,-8.},0,50};
        assert(plot.itemOK(0));
        const auto shifted=UpgradeLanding(plot,van);
        assert(!shifted.pickup && shifted.Y!=-172.);
        // Allow enough room to step back even at a shortened garden gate.
        plot=base;
        plot.site=Site::Garden;
        plot.resetPose();
        plot.customEnvironment=true;
        obstruct(plot,-1570.5,-1080.,50);
        const auto garden=UpgradeLanding(plot,van);
        assert(!garden.pickup && garden.X-garden.TruckX>=483.);
        cases+=5;
    }
    // A blocked delivery must charge once and still require unpacking,
    // isolation, fitting, reconnection and the final handover.
    for(bool blocked:{false,true})
    {
        Game g;
        g.cfg={Site::Garden,0,4,2};
        g.budgetCents=g.balanceCents=baseBudget;
        g.plan(true);
        assert(g.reviewOrder() && g.approveOrder());
        g.stage=Stage::Work;
        g.step=Step::Finish;
        g.cfg.customEnvironment=true;
        if(blocked) obstruct(g.cfg,-1230.,0.);
        Life household;
        household.begin(g.cfg,Policy::Self,2027,6,5,11.);
        assert(g.beginUpgrade());
        int index=0;
        while(index<g.upgradeCount() && !g.upgradeOffer(index).expansion()) ++index;
        const auto q=g.upgradeOffer(index);
        const int before=g.balanceCents;
        assert(q.valid() && q.expansion() && g.orderUpgrade(index));
        using Phase=UpgradePhase;
        assert(g.upgrade.phase==Phase::Mail);
        for(auto next:{Phase::Delivery,Phase::Unpack,Phase::Isolate,Phase::Place,
                       Phase::Reconnect,Phase::Test,Phase::Done})
        {
            assert(g.nextUpgrade(household) && g.upgrade.phase==next);
            for(int frame=0;frame<24;++frame)
                assert(UpgradeLanding(g.cfg,q).pickup==blocked);
            assert(!g.orderUpgrade(index) && g.upgrade.orders==1);
            assert(g.balanceCents==before-q.dueCents && g.upgrade.spentCents==q.dueCents);
        }
        assert(!household.isolated && g.cfg.storage()==q.afterWh);
        ++cases;
    }
    std::cout<<"Freight routes checked: "<<cases<<std::endl;
}
