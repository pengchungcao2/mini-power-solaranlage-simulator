#include <cassert>
#include <iostream>
#include "../Source/Solarwerk/SolarModel.h"
#include "../Source/Solarwerk/SolarFreightRoute.h"

static void checkPalletJack()
{
    using solartruck::PalletJack;
    constexpr double eps=1.e-8;
    double tightest=100.;
    int skids=0;
    for(double length:{120.,147.,188.,210.}) for(bool upgrade:{false,true})
    {
        if(!upgrade && length==120.) continue;
        const bool panel=upgrade && length!=120.;
        const PalletJack jack(length,upgrade,panel,0.,.5);
        const double halfFork=jack.ForkWidth*.5;
        // The narrow skid has runners at -46, 0, 46. The full skid uses
        // -95, -3, 94. Check both sides, including the offset middle row.
        const bool narrow=length==120.;
        for(double runner:{narrow?-46.:-95.,narrow?0.:-3.,narrow?46.:94.})
            for(double sign:{-1.,1.})
                assert(std::abs(runner-sign*jack.Lane)>halfFork+(narrow?5.:jack.RunnerWidth*.5)+1.);
        assert(jack.FootWidth<jack.RunnerWidth && jack.RunnerTop<jack.Underside);
        assert(jack.Yoke-jack.BridgeFront>=length*.5+5.);
        assert(jack.Lane-halfFork>=jack.BridgeHalfGap);
        assert(jack.BridgeBottom>2.*jack.SteerRadius+2.);
        // Even at full lock the swept tyre clears the heels and the load.
        assert(std::hypot(8.+3.4,jack.SteerRadius)<std::min(jack.BridgeHalfGap,jack.Heel+2.)-1.);
        for(int i=9300;i<=10000;++i)
        {
            const double t=i/10000.,withdraw=std::max(0.,(t-.95)/.05);
            const PalletJack pose(length,upgrade,panel,withdraw,t);
            assert(pose.Lift>=-eps && pose.BladeTop<=pose.Underside+eps);
            if(pose.Lift>eps) assert(std::abs(pose.BladeTop-pose.Underside)<eps);
            if(withdraw>0.) assert(pose.Lift<eps && pose.Underside-pose.BladeTop>.85);
            assert(pose.BladeTop-pose.Cap>2.*pose.LoadRadius+.3);
            if(i==10000) assert(pose.Tail-10.4>length*.5+5.);
        }
        // Straight crossing at the bottom of the lift. The pitched runner
        // is lowest at the far edge of each tread, including the lip.
        auto grade=[](double d){return -PalletJack::RibFall(d,1.)-.4*std::clamp((d-112.)/6.,0.,1.);};
        for(double head=-30.;head<140.+length;head+=.1)
        {
            const double slope=(grade(head)-grade(head-length+6.))/(length-6.);
            const double centerZ=grade(head)-jack.Yoke*slope+jack.Lift;
            const double half=length*.5/std::sqrt(1.+slope*slope);
            for(int rib=9;rib<=17;++rib)
            {
                const double edge=rib==17?113.5:7.*rib;
                const double z=rib==17?-5.5:-jack.RibFall(edge-3.5,1.);
                const double d=std::min(half,edge-head+jack.Yoke);
                if(d>=-half) tightest=std::min(tightest,centerZ+d*slope-z);
            }
        }
        ++skids;
    }
    assert(tightest>2.);
    for(double radius:{PalletJack::LoadRadius,PalletJack::SteerRadius})
        for(double d=60.;d<125.;d+=.05)
        {
            const double axle=PalletJack::WheelBase(d,radius,1.)+radius;
            double nearest=axle+5.9;
            for(int rib=9;rib<=17;++rib)
            {
                const double edge=rib==17?113.5:7.*rib;
                const double z=rib==17?-5.5:-PalletJack::RibFall(edge-3.5,1.);
                nearest=std::min(nearest,std::hypot(std::max(d-edge,0.),axle-z));
            }
            assert(std::abs(nearest-radius)<eps);
        }
    std::cout<<"Skids: "<<skids<<", minimum runner / tail lift clearance: "<<tightest<<" cm\n";
}

int main()
{
    checkPalletJack();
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
