#include "../Source/Solarwerk/SolarTestBench.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>

namespace
{
using namespace solar;
namespace sc=solar::storagecycle;
bool closeW(double a,double b) { return std::abs(a-b)<1.e-5; }

void checkStream(const Build& b,int n,int k,int rated,bool signedLimit)
{
    assert(b.storage()==5024.*(n+k));
    assert(b.streamACPowerW()==rated && b.storageChargeW()==rated && b.storageDischargeW()==rated);
    const auto spec=b.spec();
    assert(spec.acLimitW==800. && spec.batteryLimitW==(signedLimit?rated:800));
    assert(spec.acChargeW==rated && gridcharge::ratedDevice(b).chargeW==rated);
    const auto& p=spec.storage;
    assert(p.count==1 && p.parallelAC==n && p.path==sc::Path::AC);
    assert(p.device[0]==sc::find("streamac5000"));
    assert(closeW(p.awakeW,n*5.75+k*.6) && closeW(p.awakeGridW,n*5.75) && closeW(p.restW,p.awakeW));
    const auto sheet=labspecs::sheet(b,int(b.acLimitW()),rated,.781,-5.);
    assert(closeW(sheet.cells[12].a,b.storage()/1000.) && closeW(sheet.cells[16].a,rated));
    assert(closeW(sheet.cells[17].a,rated) && closeW(sheet.cells[18].a,rated));
    const auto idle=labspecs::standbyFor(b);
    assert(closeW(idle.gridW,p.awakeGridW) && closeW(idle.batteryW,p.awakeBatteryW()));
    assert(closeW(sheet.cells[44].a,n*5.75) && closeW(sheet.cells[45].a,k*.6));
    const auto single=sc::singleClimate("streamac5000",sc::Path::AC,-5.,double(rated)/n,800./n);
    const auto cold=sc::limits(p,-5.,rated,800.);
    assert(closeW(cold.heatW,n*single.heatW) && closeW(cold.chargeW,n*single.chargeW));
    const auto ac=sc::acMeasure("streamac5000");
    assert(closeW(sc::roundTrip(p,300.*n),ac.dischargeCycle(300.,p.device[0]->ac)));
}

void stream()
{
    const Build base{Site::Garden,0,0,2};
    auto bench=std::make_unique<TestBench>();
    auto home=std::make_unique<Life>();
    bench->open(base,Policy::Self,*home,false,0,2,0,1);
    for(int id:{0,6,7})
    {
        const int n=id==0?1:id==6?2:3;
        const int model=labIndex(standby::acKey(id));
        int index=1;
        while(index<bench->choices() && bench->option(index)!=deviceCount+model) ++index;
        assert(model>=0 && index<bench->choices() && bench->choose(1,index));
        assert(!bench->setBattery(1,5,2*n+1) && !bench->setBattery(1,9,1));
        Build b=base;
        b.acStore=id;
        for(int k=0;k<=2*n;++k)
        {
            b.pack=k?5:-1;
            b.packs=k;
            if(k) assert(bench->setBattery(1,5,k));
            // A second pack on the same controller adds no further output.
            const int rated=std::min(7400,n*2500+500*std::min(k,n));
            assert(bench->acMaximum(1)==rated);
            checkStream(b,n,k,rated,false);
            checkStream(bench->setup(1),n,k,rated,false);
            assert(!bench->requestAC(1,rated+100) && bench->requestAC(1,rated) && bench->signAC(1,rated));
            checkStream(bench->setup(1),n,k,rated,true);
        }
        b.packs=2*n+1;
        checkStream(b,n,0,std::min(7400,n*2500),false);
    }
}

void independent()
{
    for(int id:{0,1,2,3,4,5,6,7})
    {
        Build shared{Site::Tile,1,1,4};
        shared.balconyUnit=0;
        shared.balconyPanels=2;
        shared.sharedStore=id;
        const auto spec=shared.spec();
        assert(spec.acLimitW==800. && spec.balcony && spec.balcony->acLimitW==800.);
        assert(spec.acBranch.outW==800. && spec.acBranch.inW==(id==4 || id==5?800:acStores[id].acIn));
        assert(spec.acBranch.profile.parallelAC==(id==6?2:id==7?3:1));
    }
    for(int id:{1,2,4,5})
    {
        Build b{Site::Garden,0,0,2};
        b.acStore=id;
        const double input=id<4?2400.:800.;
        assert(b.spec().acChargeW==input && gridcharge::ratedDevice(b).chargeW==input);
        assert(b.spec().acLimitW==800. && b.spec().batteryLimitW==800.);
        if(id==1)
        {
            b.pack=9;
            b.packs=3;
            assert(b.storage()==11520 && closeW(b.spec().storage.awakeW,3.6+3*.6));
        }
    }
}
}

int main()
{
    stream();
    independent();
    std::puts("PASS: STREAM AC 5000 1-3 controllers, 0-6 packs, rated and signed limits, standby, temperature and Mix AC+.");
}
