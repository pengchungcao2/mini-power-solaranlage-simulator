#include "../Source/Solarwerk/SolarTestBench.h"
#include "../Source/Solarwerk/SolarEconomics.h"
#include "../Source/Solarwerk/SolarShopStatus.h"
#include "../Source/Solarwerk/SolarLabSpecs.h"
#include <cassert>
#include <cstdio>
#include <memory>

using namespace solar;
int main()
{
    constexpr auto model=labModels[labIndex("venusd")];
    static_assert(model.wh==2560 && model.cents==119800 && model.inputs==4);
    static_assert(venusDPack==10 && storagePacks[venusDPack].cents==59900);
    static_assert(standby::packId(venusDPack)=="venusdext" && packPitch(venusDPack)==20.2);
    static_assert(std::string_view(shopstatus::packs[venusDPack].sku)=="14006");
    static_assert(std::string_view(shopstatus::trial("venusd").sku)=="14205");
    for(int id=0;id<deviceCount;++id) assert(!stackLimit(id,venusDPack));
    for(int id=0;id<acStoreCount;++id) assert(!acStackLimit(id,venusDPack));
    auto bench=std::make_unique<TestBench>();
    auto home=std::make_unique<Life>();
    bench->open(Build{},Policy::Self,*home,true,0,2,0,1);
    bench->filterChoices({"venusd","pack-10"});
    const auto& b=bench->setup(1);
    assert(b.labModel()==&labModels[labIndex("venusd")] && b.systemOK());
    assert(bench->batteryPack(1)==venusDPack && bench->batteryLimit(1)==5);
    assert(!bench->setBattery(1,venusDPack,6) && !bench->setBattery(1,9,1));
    assert(!bench->setBattery(1,venusDPack,1,1));
    assert(b.meterId==meterchoice::Id::ShellyPro && meterprice::initial(b).extra==10290);
    const int base=economics::equipmentCents(b);
    assert(base==model.cents+10290);
    for(int n=0;n<=5;++n)
    {
        if(n) assert(bench->setBattery(1,venusDPack,n));
        const int wh=2560*(n+1);
        assert(b.systemOK() && b.storage()==wh && bench->columns[1].wh==wh && bench->columns[1].extraPacks==n);
        assert(bench->setup(0).storage()==2560 && bench->setup(2).storage()==2560);
        const auto spec=b.spec();
        const auto idle=labspecs::standbyFor(b);
        assert(std::abs(spec.storage.awakeW-7.-n*.6)<1.e-7);
        assert(idle.known && std::abs(spec.storage.awakeW-idle.gridW-idle.batteryW)<1.e-7);
        assert(spec.acLimitW==800 && bench->acMaximum(1)==2200 && spec.busLimitW()==800 && gridcharge::device(b).chargeW==2200);
        const auto detail=labspecs::sheet(b,800,2200);
        const auto technical=storagecycle::dispatch(spec.storage,20.,spec.batteryLeg,0.,0.,0.,0.).floor;
        assert(std::abs(detail.cells[12].a-wh*.001)<1.e-7 && detail.cells[14].a==10.);
        assert(std::abs(detail.cells[13].a-100.*std::max(technical,spec.storage.reserveShare))<1.e-6);
        assert(detail.cells[18].a==2200);
        assert(economics::equipmentCents(b)==base+n*59900);
        std::printf("VENUS D %d batteries: %d Wh, %.2f W, %.2f EUR incl. meter\n",
            n+1,wh,spec.storage.awakeW,economics::equipmentCents(b)*.01);
    }
    assert(bench->requestAC(1,2200) && bench->signAC(1,2200));
    assert(b.spec().acLimitW==2200 && !bench->requestAC(1,2300));
    assert(bench->setBattery(1,venusDPack,0) && b.pack==-1 && !b.packs && b.storage()==2560);
    assert(bench->setBattery(2,venusDPack,3) && bench->setup(2).storage()==10240);
    bench->filterChoices({"venusd","pack-1"});
    assert(!bench->canBattery(2) && bench->setup(2).storage()==2560);
    std::puts("PASS: VENUS D comparison, standby, limits, meter, price and pack filtering");
}
