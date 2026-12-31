#include "../Source/Solarwerk/SolarTestBench.h"
#include "../Source/Solarwerk/SolarEconomics.h"
#include "../Source/Solarwerk/SolarShopStatus.h"
#include "../Source/Solarwerk/SolarGridCharging.h"
#include "../Source/Solarwerk/SolarTariffPlan.h"
#include <cassert>
#include <cstdio>

using namespace solar;

int main()
{
    auto t=std::make_unique<TestBench>();
    auto home=std::make_unique<Life>();
    Build origin{Site::Garden};
    Career profile;
    const auto key="msa2";
    const auto& model=labModels[labIndex(key)];
    assert(Selection::index("pack-11")==-1);
    assert(!Selection::unlocked(Selection::index(key),profile));
    profile.coins=20000;
    profile.restoreEquipment(1<<Career::hallPass,-1);
    assert(Selection::unlocked(Selection::index(key),profile));
    t->setLabPasses(profile);
    t->open(origin,Policy::Self,*home,true,0,2,0,1,true);
    t->filterChoices({key,"pack-1","pack-10"});
    const auto& b=t->setup(1);
    assert(b.labModel()==&model && b.systemOK() && b.validMeter());
    assert(t->batteryFamilies(1)==1 && t->batteryPack(1)==msa2Peer && t->batteryLimit(1)==1);
    assert(model.wh==2240 && model.cents==64900 && shopstatus::trialPrice(key)==model.cents);
    assert(shopstatus::equipment(b)==shopstatus::Status::SoldOut);
    const int cost=economics::equipmentCents(b);
    const int shipping=economics::trialCharges(b,1);
    const auto spec=b.spec();
    assert(t->acMaximum(1)==1000 && !t->requestAC(1,1100));
    assert(std::abs(spec.storage.awakeGridW-3.5)<1.e-8 && std::abs(spec.storage.awakeW-3.695)<1.e-8);
    assert(gridcharge::device(b).supported && gridcharge::device(b).chargeW==1000.);
    assert(cost==devicePrices[0]+64900+10290 && b.storage()==2240);
    assert(spec.storage.awakeW>0. && spec.batteryLimitW==800. && spec.acChargeW==1000.);
    for(int id=0;id<storagePackCount;++id)
        if(id!=msa2Peer) assert(!t->setBattery(1,id,1));
    assert(!t->setBattery(1,msa2Peer,2) && !t->setBattery(1,msa2Peer,1,1));
    assert(t->setBattery(1,msa2Peer,1));
    assert(b.systemOK() && b.storage()==4480 && t->columns[1].wh==4480 && t->columns[1].extraPacks==1);
    assert(economics::equipmentCents(b)==cost+64900 && economics::trialCharges(b,1)==shipping+delivery::tax(64900,1));
    assert(gridcharge::device(b).chargeW==1000. && labspecs::sheet(b,800,2000).cells[18].a==1000.);
    assert(std::abs(b.spec().storage.awakeGridW-6.5)<1.e-8);
    assert(std::abs(b.spec().storage.awakeW-6.89)<1.e-8 && std::abs(b.spec().storage.restW-6.89)<1.e-8);
    assert(std::abs(storagecycle::nominalCycle(b.spec().storage)-3930./4590.)<1.e-8);
    assert(t->acMaximum(1)==2000 && b.spec().batteryLimitW==800. && !t->requestAC(1,2100));
    assert(t->requestAC(1,1000) && b.spec().batteryLimitW==800. && t->signAC(1,1000));
    assert(b.spec().batteryLimitW==1000. && b.spec().acLimitW==800. && b.spec().acChargeW==1000.);
    assert(t->requestAC(1,2000) && b.spec().batteryLimitW==1000. && !t->signAC(0,2000));
    assert(t->signAC(1,2000) && t->signedAC(1));
    const auto pair=b.spec();
    assert(pair.batteryLimitW==2000. && pair.acLimitW==800. && pair.acChargeW==2000.);
    assert(gridcharge::device(b).chargeW==2000. && labspecs::sheet(b,2000,2000).cells[18].a==2000.);
    const gridcharge::detail::System dynamic(pair,gridcharge::device(b));
    const auto tou=dynamic.timed();
    assert(dynamic.busW==2000. && dynamic.outW==2000. && tou.busW==800. && tou.outW==800.);
    assert(tou.gridW==2000. && dynamic.gridW==2000.);
    Build wrong=b;
    for(const auto id:{meterchoice::Id::Legacy,meterchoice::Id::Shelly,meterchoice::Id::ZenCT})
    {
        wrong.chooseMeter(id);
        assert(!wrong.dynamicMSA2Pair() && wrong.spec().batteryLimitW==800. && gridcharge::device(wrong).chargeW==1000.);
    }
    wrong.chooseMeter(meterchoice::Id::TrackerIR);
    assert(wrong.dynamicMSA2Pair() && wrong.spec().batteryLimitW==2000.);
    wrong=b;
    assert(t->policy(1) && t->acMaximum(1)==1000 && !t->requestAC(1,2000) && !t->signedAC(1));
    assert(t->policy(1,-1) && !t->signedAC(1) && t->acMaximum(1)==2000);
    wrong.pack=venusDPack;
    assert(!wrong.systemOK() && economics::equipmentCents(wrong)<0);
    wrong=b;
    wrong.packs=2;
    assert(!wrong.systemOK() && economics::equipmentCents(wrong)<0);
    assert(t->setBattery(1,msa2Peer,0));
    assert(b.pack==-1 && !b.packs && b.storage()==2240 && economics::equipmentCents(b)==cost);
    assert(b.spec().batteryLimitW==800. && t->setBattery(1,msa2Peer,1));
    t->filterChoices({"streamac5000"});
    assert(t->setup(1).labModel()!=&model && !t->setBattery(1,msa2Peer,1));
    std::puts("PASS: MS-A2 same unit only, 2240 -> 4480 Wh, metered 2000 W, TOU 800 W, EUR 649 extra, measured standby");
}
