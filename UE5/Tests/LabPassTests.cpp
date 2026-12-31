#include "../Source/Solarwerk/SolarTestBench.h"
#include "../Source/Solarwerk/SolarTrialAC.h"
#include "../Source/Solarwerk/SolarEconomics.h"
#include "../Source/Solarwerk/SolarGridCharging.h"
#include "../Source/Solarwerk/SolarShopStatus.h"
#include <cassert>
#include <cstdio>
#include <set>

using namespace solar;

static void wallet()
{
    static_assert(Career::catalogue[3]==Career::parkPass && Career::goods==6 &&
                  Career::catalogue[4]==Career::brandPass && Career::catalogue[5]==Career::hallPass);
    constexpr int brands=Career::brandPass,hall=Career::hallPass;
    Career old;
    old.restoreEquipment(511,-1);
    assert(old.owns(3) && !old.parkReady() && !old.owns(brands) && !old.owns(hall));
    assert(old.cost(brands)==10000 && old.cost(hall)==10000 && !old.cost(11));
    old.best[0]=70; old.best[1]=100; old.studio[2]=1;
    old.restoreCredits(5999,0);
    assert(old.milestones==4 && old.coins==9999 && !old.purchase(brands) && !old.purchase(hall));
    assert(!old.claimMilestones() && old.coins==9999);
    ++old.coins;
    assert(old.purchase(brands) && !old.coins && !old.purchase(brands) && !old.owns(hall));
    Career loaded=old;
    loaded.restoreCredits(old.coins,old.milestones);
    loaded.restoreEquipment(old.tools,-1);
    assert(loaded.owns(brands) && !loaded.owns(hall) && !loaded.coins && !loaded.claimMilestones());
    loaded.best[0]=100;
    assert(loaded.claimMilestones()==1000 && !loaded.claimMilestones());
    for(int i=0;i<levelCount;++i)
    {
        loaded.best[i]=100;
        if(i!=int(Site::Park)) loaded.studio[i]=1;
    }
    assert(loaded.claimMilestones()==15000);
    assert(loaded.purchase(hall) && !loaded.purchase(hall) && loaded.coins==6000);
    old.restoreEquipment(loaded.tools,-1);
    assert(old.owns(brands) && old.owns(hall) && old.owns(3));
    for(int i=0;i<deviceCount;++i) assert(old.deviceReady(i));
    for(int bits:{0,1<<10,1<<11,3<<10})
    {
        Career p;
        p.restoreEquipment(bits,-1);
        p.restoreCredits(20000,0);
        assert(p.owns(brands)==bool(bits) && !p.owns(hall) && !p.purchase(11) && p.coins==20000);
        assert(p.purchase(hall) && !p.purchase(hall) && p.coins==10000);
        Career reread;
        reread.restoreCredits(p.coins,p.milestones);
        reread.restoreEquipment(p.tools,-1);
        assert(reread.owns(hall) && reread.owns(brands)==bool(bits));
        assert(reread.purchase(brands)==!bits && reread.coins==(bits?10000:0));
    }
    std::puts("PASS 4/4 legacy wallet masks, independent redemptions, persistence and repeat guards");
}

static void menus()
{
    auto t=std::make_unique<TestBench>();
    auto home=std::make_unique<Life>();
    Build origin{Site::Garden};
    int total=0;
    for(int panels:{1,2,4,6,8,10,12,16,40})
    for(int bits=0;bits<8;++bits)
    {
        Career p;
        p.restoreEquipment(bits<<10,-1);
        t->setLabPasses(p);
        t->open(origin,Policy::Self,*home,true,0,panels,0,1);
        const auto& base=t->originalSetup();
        bool seen[labModelCount]{};
        for(int i=0;i<t->choices();++i)
        {
            if(const auto* model=t->setup(2).labModel())
            {
                const int id=int(model-labModels);
                assert(!seen[id]);
                seen[id]=true;
            }
            assert(t->cycle(2,1));
        }
        for(int i=0;i<labModelCount;++i)
        {
            const auto& m=labModels[i];
            const bool bought=i>=labShopFirst || (i<hallFirst?(bits&3)!=0:(bits&4)!=0);
            const bool fits=m.coupling==1?base.microPV():
                std::string_view(m.key)=="sf4000mixpro"?panels<=16:panels<=m.inputs && panels*base.watts()<=m.pv;
            assert(seen[i]==(bought && fits));
        }
        // The entire eligible catalogue must survive the selection boundary.
        // Include locked/unsupported keys too, to check that loading a larger
        // list grants no extra devices and preserves all valid late entries.
        std::set<std::pair<int,int>> expected,actual;
        for(int i=0;i<t->choices();++i) expected.emplace(t->option(i),t->mapOption(i));
        std::vector<std::string> all;
        for(int i=0;i<Selection::count();++i) all.push_back(Selection::key(i));
        t->filterChoices(all);
        for(int i=0;i<t->choices();++i) assert(actual.emplace(t->option(i),t->mapOption(i)).second);
        assert(expected==actual);
        if(panels<=2 && bits==7) assert(t->choices()>13 && t->choose(2,t->choices()-1));
        ++total;
    }
    std::printf("PASS %d/%d wallet-mask and panel-count combinations\n",total,total);
}

static void products(int panels)
{
    static_assert(labIndex("sb2pro")==hallFirst && labIndex("hb1920ac")==labShopFirst && labIndex("missing")==-1);
    static_assert(labModels[labIndex("sf1600acplus")].wh==1920+1920);
    static_assert(labModels[labIndex("venusd")].wh==2560 && labModels[labIndex("venusd")].pv==4000);
    static_assert(labModels[labIndex("sunm60g4")].ac==600 && labModels[labIndex("sunm100g4")].ac==1000);
    static_assert(labModels[labIndex("streammicro")].euroEfficiency==93.2 &&
                  labModels[labIndex("streammicro")].sunny==7.96 && labModels[labIndex("streammicro")].variable==6.05);
    static_assert(labModelCount>hallFirst && labModels[6].wh==2048 && labModels[6].pv==2600 &&
                  labModels[7].wh==2560 && labModels[7].pv==2400);
    static_assert(labModels[8].wh==2010 && labModels[8].pv==3000 &&
                  labModels[8].inputs==4 && labModels[8].ac==1000);
    static_assert(labModels[6].inputs==4 && labModels[7].inputs==4 &&
                  labModels[6].ac==800 && labModels[7].ac==800);
    auto t=std::make_unique<TestBench>();
    auto home=std::make_unique<Life>();
    Build origin{Site::Garden};
    Career profile;
    auto open=[&]()
    {
        t->setLabPasses(profile);
        t->open(origin,Policy::Self,*home,true,0,panels,0,1,true);
    };
    open();
    const int ordinary=t->choices();
    int shop=0;
    for(int n=0;n<ordinary;++n) {
        if(const auto* model=t->setup(1).labModel()) {
            assert(model>=labModels+labShopFirst);
            ++shop;
        }
        assert(t->cycle(1,1));
    }
    profile.coins=20000;
    assert(profile.purchase(Career::brandPass));
    open();
    assert(t->choices()>ordinary && !profile.owns(Career::hallPass));
    assert(profile.purchase(Career::hallPass));
    open();
    // Keep an explicit reference date for the one-panel charging case.
    assert(t->restart(2027,6,25,8.));
    t->finish();
    const double originalPV=t->columns[0].pv;
    assert(originalPV>0.);
    int checked=0;
    for(int i=labModelCount-1;i>=0;--i)
    {
        const auto& model=labModels[i];
        if(!TestBench::fitsLabModel(t->originalSetup(),model)) continue;
        assert(t->cycle(1,-1));
        const auto& b=t->setup(1);
        const auto& result=t->columns[1];
        assert(b.labModel()==&model && !t->setup(0).labModel() && t->renderSource(1)==1);
        const std::string_view key=model.key;
        const int maximum=key=="sbmaxac"?maxACDedicatedW:model.coupling==2?800:model.ac;
        const int initialAC=std::min(TestBench::acStandard,maximum);
        assert(b.acLimitW()==initialAC && b.storage()==model.wh && result.wh==model.wh);
        assert(labIndex(model.key)==i);
        const auto info=labspecs::sheet(b,initialAC,maximum);
        assert(info.cells[8].a==initialAC && info.cells[9].a==maximum);
        if(model.backupLimit)
            assert(info.cells[11].a==model.backupLimit && b.spec().backupLimitW==model.backupLimit);
        if(std::string_view(model.key)=="streammicro"){
            assert(info.cells[0].a==2 && info.cells[1].a==1200 && info.cells[10].a==93.2);
            assert(info.cells[2].known==(panels==1) && (panels!=1 || info.cells[2].a==430.));
        }
        if(std::string_view(model.key)=="venusd")
            assert(info.cells[4].a==16 && info.cells[4].b==55 && info.cells[5].a==22 &&
                   info.cells[6].a==32 && info.cells[7].a==40 && info.cells[18].a==2200);
        if(std::string_view(model.key)=="sf800pro")
            assert(info.cells[17].a==1440 && info.cells[18].a==1000 && !info.cells[4].known);
        if(std::string_view(model.key)=="sb2plus")
            assert(info.cells[0].a==2 && info.cells[16].a==1000 && !info.cells[18].known);
        if(std::string_view(model.key)=="sf1600acplus")
            assert(info.cells[12].a==3.84 && info.cells[16].a==1600 && info.cells[18].a==1600);
        if(std::string_view(model.key)=="hb1920ac")
            assert(info.cells[12].a==1.92 && info.cells[16].a==1000 && info.cells[18].a==1000);
        const bool stream=key=="streamac5000" || key=="streamac5000x2" || key=="streamac5000x3";
        const bool expandable=key=="msa2" || key=="venusd" || key=="sbmaxac" || stream || key=="sf2400acplus";
        assert(t->canBattery(1)==expandable && !t->setBattery(1,1,1));
        const auto calibration=b.spec().storage;
        const bool hasTest=model.roundTrip>0. && !calibration.count;
        assert(result.cycle.calibrated==bool(calibration.count));
        if(calibration.count)
        {
            assert(result.cycle.source==TestBench::StorageCycle::LabReference);
            assert(std::abs(result.cycle.roundTrip-storagecycle::nominalCycle(calibration))<1.e-10);
            assert(std::string_view(result.cycle.reference)==(model.coupling==1?"AC":"PV"));
        }
        const bool dcBuffer=model.coupling==2;
        if(dcBuffer)
        {
            assert(!info.cells[19].known && info.cells[21].known);
            assert(std::abs(result.cycle.oneWay()-b.spec().batteryLeg)<1.e-10);
            assert(std::abs(info.cells[21].a-result.cycle.roundTrip*efficiency::conversion(b).percent)<1.e-10);
        }
        assert((result.cycle.source==TestBench::StorageCycle::LabReference)==bool(hasTest || dcBuffer || calibration.count) && result.ac==initialAC);
        if(hasTest) assert(std::abs(result.cycle.roundTrip-model.roundTrip*.01)<1.e-10 &&
                            *result.cycle.reference && result.cycle.reference==model.reference);
        assert(result.pv>0. && std::isfinite(result.saved) && t->columns[0].pv==originalPV);
        assert(t->acMaximum(1)==maximum && !t->requestAC(1,maximum+100));
        assert(t->requestAC(1,300) && result.ac==300 && t->requestAC(1,initialAC));
        assert(result.ac==initialAC && !t->signedAC(1));
        if(maximum>TestBench::acStandard)
        {
            assert(t->requestAC(1,maximum) && t->pendingAC()==maximum && result.ac==800);
            assert(!t->signAC(0,maximum) && t->signAC(1,maximum) && t->signedAC(1) && result.ac==maximum);
            const auto upper=b.spec();
            if(b.acCoupledTrial())
            {
                const int converter=key=="hb1920ac"?1000:maximum;
                assert(upper.acLimitW==b.installedACW() && upper.batteryLimitW==converter);
                assert(upper.acChargeW==converter && upper.busLimitW()==maximum);
            }
            else assert(upper.acLimitW==maximum);
            assert(t->requestAC(1,800) && !t->signedAC(1) && result.ac==800);
        }
        if(model.cents)
        {
            const int meter=stream?0:(key=="msa2" || key=="venusd")?10290:key=="sbmaxac"?7390:6890;
            const int cost=model.cents+meter+(model.coupling==1?devicePrices[0]:0);
            assert(economics::equipmentCents(b)==cost && b.validMeter() && !meterprice::initial(b).open);
            const auto& original=t->originalSetup();
            const auto euros=economics::alternative(original,b,500.);
            assert(std::abs(euros-(500.+.01*(cost-devicePrices[0])))<1.e-6);
            const int extra=delivery::tax(model.cents,1)+delivery::tax(meter,1);
            const int grams=standby::trialBase(key)=="sf2400ac"?38000:model.grams;
            const int freight=delivery::Shipment{delivery::Contents::Equipment,1,grams,key=="msa2"}.calculate(0,1).total();
            // The separate Shelly parcel ships alongside the PV pallet on Venus D.
            const int addition=model.coupling==1?delivery::tax(devicePrices[0],1)+freight:
                key=="venusd"?delivery::Shipment{}.calculate(0,1).total():0;
            assert(economics::trialCharges(b,1)==extra+addition);
        }
        else assert(economics::equipmentCents(b)==-1);
        assert(t->elapsed==24.);
        if(model.wh)
        {
            const auto spec=b.spec();
            assert(result.charge>0. && spec.dcInputW==model.pv);
            if(model.coupling!=1 && model.chargeLimit) assert(spec.dcChargeW==model.chargeLimit);
            if(model.coupling!=1 && model.dischargeLimit) assert(spec.batteryLimitW==model.dischargeLimit);
            if(model.coupling==1)
            {
                assert(!spec.dcChargeW && b.unit==t->originalSetup().unit &&
                       spec.batteryLimitW==initialAC &&
                       std::abs(result.pv-originalPV)<1.e-8);
                const int charge=model.chargeLimit?model.chargeLimit:model.ac;
                assert(spec.acChargeW==((key=="sf3000mixacplus" || key=="sf4000mixacplus")?800:charge));
            }
            else assert(spec.dcChargeW>0. && (model.coupling!=2 || spec.batteryLimitW==model.ac));
            const auto& trial=t->live(1);
            assert(std::abs(trial.stored-result.startWh-trial.acceptedWh+trial.withdrawnWh)<1.e-5);
            if(!calibration.count && !calibration.thermal)
            {
                const double leg=result.cycle.oneWay();
                assert(std::abs(trial.stored-result.startWh-1000.*(result.charge*leg-result.discharge/leg))<1.e-5);
            }
            const auto used=result.used;
            t->togglePractice();
            assert(result.cycle.calibrated==bool(calibration.count));
            assert(result.cycle.source==(calibration.count?TestBench::StorageCycle::LabReference:
                TestBench::StorageCycle::Standard) && t->columns[0].pv==originalPV);
            t->togglePractice();
            assert(std::abs(result.used-used)<1.e-8);
        }
        else
        {
            const auto spec=b.spec();
            assert(std::abs(spec.conversion-.86*model.euroEfficiency/93.888)<1.e-12);
            // An individually measured inverter can be less efficient than
            // the installation. Compare identical input before AC clipping.
            assert((spec.conversion>origin.spec().conversion)==
                   (model.euroEfficiency>efficiency::conversion(origin).percent));
            auto uncut=spec;
            uncut.acLimitW=100000.;
            auto ideal=uncut; ideal.conversion=1.;
            const auto measured=energy::production(uncut,5);
            const auto reference=energy::production(ideal,5);
            const auto capped=energy::production(spec,5);
            for(int h=0;h<24;++h)
            {
                assert(std::abs(measured.h[h].pv-reference.h[h].pv*spec.conversion)<1.e-6);
                assert(capped.h[h].pv<=model.ac+1.e-6);
            }
        }
        std::printf("%s AC=%d Wh=%d PV=%.4f charged=%.4f saved=%.4f\n",
            model.key,result.ac,result.wh,result.pv,result.charge,result.saved);
        ++checked;
    }
    assert(t->choices()==ordinary-shop+checked);
    if(panels==1) assert(checked==labModelCount);
    std::printf("PASS %d/%d eligible comparisons for %d panels\n",checked,t->choices()-ordinary+shop,panels);
    assert(t->restore(1) && !t->setup(1).labModel() && t->renderSource(1)==0);
}

static void acTrialHosts()
{
    auto bench=std::make_unique<TestBench>();
    auto home=std::make_unique<Life>();
    Career profile;
    profile.restoreEquipment((1<<Career::brandPass)|(1<<Career::hallPass),-1);
    bench->setLabPasses(profile);
    int total=0;
    for(int id=0;id<deviceCount;++id)
    {
        Build original{Site::Garden};
        original.unit=id;
        if(!original.microPV())
        {
            for(const auto& model:labModels)if(model.coupling==1)
                assert(!TestBench::fitsLabModel(original,model));
            continue;
        }
        if(id==hms400) original.site=Site::Fence;
        original.panel=original.nep() || id==hms400?3:0;
        original.count=original.inputs();
        original.resetPose();
        assert(!trialac::connected(original) && !trialac::offset(original));
        bench->open(original,Policy::Self,*home,false,0,original.count,0,1);
        int seen=0;
        for(int i=1;i<bench->choices();++i)
        {
            assert(bench->cycle(0,1));
            const auto& b=bench->setup(0);
            const auto* trial=b.labModel();
            if(trial && trial->coupling==2)
            {
                assert(b.unit==id && b.installedACW()==original.installedACW());
                const int port=int(original.installedACW());
                assert(bench->acMaximum(0)==port && !bench->requestAC(0,port+100));
                assert(b.spec().acLimitW==port);
            }
            if(!trial || trial->coupling!=1){assert(!trialac::connected(b));continue;}
            assert(!trial->inputs && b.unit==id && trialac::connected(b));
            const int side=trialac::offset(b);
            assert(std::abs(side)>=acrack::pitch && trialac::clear(b,side));
            if(b.dualHMS())assert(std::abs(side-b.stationOffset(1))>=98.);
            for(int j=0;j<b.count;++j)
            {
                const int port=b.lines[j].port;
                assert(port==original.lines[j].port);
                const auto jack=routing::hmsTail(b,port);
                const auto source=routing::hmsTail(original,port);
                for(int pole:{-1,1})
                    assert((jack.at(b,pole)-source.at(original,pole)).size()<1.e-6);
            }
            auto portrait=b;
            portrait.count=0;
            assert(!trialac::connected(portrait) && trialac::offset(portrait)==0);
            ++seen;
        }
        assert(seen==std::count_if(std::begin(labModels),std::end(labModels),
            [](const LabModel& m){return m.coupling==1;}));
        total+=seen;
    }
    assert(total>=14);
    std::printf("PASS %d AC trial cabinets retain original microinverters and PV terminals\n",total);
}

static void mixStrings()
{
    const auto& pro=labModels[labIndex("sf4000mixpro")];
    auto bench=std::make_unique<TestBench>();
    auto home=std::make_unique<Life>();
    for(int count:{4,6,8,16})
    {
        bench->open(Build{},Policy::Self,*home,true,0,count,0,1);
        bench->filterChoices({"sf4000mixpro"});
        const auto& b=bench->setup(1);
        const auto spec=b.spec();
        assert(b.labModel()==&pro && spec.inputs.groups==2 && spec.strings==2 && !spec.inputs.unsafe());
        for(int i=0;i<2;++i)
            assert(spec.inputs.wiring(i).series==count/2 && spec.inputs.wiring(i).parallel==1);
        assert(spec.dcInputW==8000. && spec.dcChargeW==4000. && spec.acLimitW==800.);
        const auto grid=gridcharge::device(b);
        assert(grid.supported && grid.chargeW==800.);
        const gridcharge::detail::System sys(spec,grid);
        for(double solar:{1200.,3800.})
        {
            gridcharge::detail::Store soc;
            gridcharge::detail::Slot minute;
            minute.hours=1./60.;
            minute.outdoor=22.;
            minute.extra=solar;
            const auto flow=gridcharge::detail::step(sys,soc,minute,10000.,false);
            assert(flow.pvCharge>0. && flow.gridCharge>0. && flow.gridCharge<=800./60.+1.e-6);
            assert(flow.pvCharge+flow.gridCharge<=4000./60.+1.e-6);
        }
    }
    Build split{Site::Garden,0,18,8};
    split.pose[2].yaw=split.pose[4].yaw=90;
    auto p=pvplan::mixSeries(split);
    assert(p.groups==2 && p.wiring(0).series==6 && p.wiring(1).series==2 && p.channel[2]==p.channel[4]);
    split.pose[1].yaw=-90;
    assert(!TestBench::fitsLabModel(split,pro));
    split.pose[1].yaw=0;
    split.pose[1].site=Site::Tile;
    assert(!TestBench::fitsLabModel(split,pro));
    Build over{Site::Garden,0,18,17};
    assert(!TestBench::fitsLabModel(over,pro)); // ninth 500 W module on a tracker
    over.panel=3;
    assert(!TestBench::fitsLabModel(over,pro)); // 9 x 43.35 V passes at STC but fails in the cold
    std::puts("PASS two MPPTs, orientation groups, cold Voc, combined PV + AC charging");
}

static void trialPacks()
{
    auto bench=std::make_unique<TestBench>();
    auto home=std::make_unique<Life>();
    struct Choice { const char* key;int id,pack; };
    for(const auto& item:{Choice{"streamac5000",0,5},Choice{"streamac5000x2",6,5},
        Choice{"streamac5000x3",7,5},Choice{"sbmaxac",3,8},Choice{"sf2400acplus",2,7}})
    {
        const auto& bare=acStores[item.id];
        const int limit=acStackLimit(item.id,item.pack);
        const auto& pack=storagePacks[item.pack];
        bench->open(Build{},Policy::Self,*home,true,0,2,0,1);
        bench->filterChoices({item.key});
        const auto& b=bench->setup(1);
        assert(limit>0 && bench->batteryLimit(1)==limit && bench->batteryPack(1)==item.pack);
        assert(!bench->setBattery(1,item.pack,limit+1));
        assert(shopstatus::trialPrice(item.key)==bare.cents && b.storage()==bare.wh);
        const int paid=economics::equipmentCents(b);
        assert(paid>0);
        const auto idle=b.spec().storage.awakeW;
        for(int n=1;n<=limit;++n)
        {
            assert(bench->setBattery(1,item.pack,n) && b.storage()==bare.wh+n*pack.wh);
            assert(bench->columns[1].wh==int(b.storage()) && bench->columns[1].extraPacks==n);
            assert(economics::equipmentCents(b)==paid+n*pack.cents && b.spec().storage.awakeW>=idle);
            if(item.pack==5)
            {
                const int rated=item.id==0?3000:item.id==6?(n==1?5500:6000):7400;
                assert(bench->acMaximum(1)==rated && b.spec().acChargeW==rated && b.spec().batteryLimitW==800.);
                assert(bench->requestAC(1,rated) && bench->signAC(1,rated));
                assert(b.spec().batteryLimitW==rated && b.spec().acLimitW==800.);
            }
        }
        // Reloading a restricted library removes hypothetical extras only.
        bench->filterChoices({item.key,"pack-1"});
        assert(!bench->canBattery(1) && !b.packs && b.storage()==bare.wh);
        bench->filterChoices({item.key,"pack-"+std::to_string(item.pack)});
        assert(bench->setBattery(1,item.pack,1) && !bench->setBattery(1,1,1));
    }
    for(int balcony:{-1,0})
    {
        Build shared{Site::Garden,0,0,2};
        shared.sharedStore=0;
        shared.sharedOffset=145;
        shared.balconyUnit=balcony;
        shared.balconyPanels=balcony<0?0:2;
        home->begin(shared,Policy::Self,2027,6,25,8.);
        home->advance(shared,Policy::Self,7.);
        const auto initial=home->stored;
        assert(initial>0.);
        bench->open(shared,Policy::Self,*home,false,0,2,0,1);
        bench->filterChoices({"streamac5000","streamac5000x2"});
        const auto& ref=bench->setup(0);
        const auto& same=bench->setup(1);
        const auto& pair=bench->setup(2);
        assert(ref.sharedStore==0 && ref.sharedOffset==145 && shared.sharedStore==0 && shared.sharedOffset==145);
        assert(home->stored==initial && bench->live(0).stored==initial && bench->live(1).stored==initial);
        assert(same.sharedStore==-1 && !same.sharedOffset && same.balconyUnit==balcony);
        assert(same.totalStorage()==5024 && same.spec().totalWh()==5024 && same.spec().acBranch.existing==(balcony>=0));
        assert(pair.spec().totalWh()==10048 && pair.balconyUnit==balcony);
        assert(economics::equipmentCents(same)==economics::equipmentCents(ref));
        assert(economics::trialCharges(same,1)==economics::trialCharges(ref,1));
        assert(economics::alternative(ref,same,3000.)==3000.);
        assert(economics::alternative(ref,pair,3000.)==4698.);
    }
    Build installed{Site::Garden,0,2,2};
    installed.pack=1; installed.packs=2;
    bench->open(installed,Policy::Self,*home,false,0,2,0,1);
    bench->filterChoices({"unit-2","pack-2"});
    assert(bench->setup(0).packs==2 && bench->setup(0).pack==1 && !bench->canBattery(0));
    assert(!bench->setBattery(1,1,1) && bench->setBattery(1,2,1));
    assert(bench->setup(0).packs==2 && bench->setup(0).pack==1);
    std::puts("PASS trial stacks, installed reference, selected accessories and Gateway power");
}

int main()
{
    // These checks follow the installation's exact trace: no ageing of storage or modules.
    solar::TestBench::agingDefault=false;
    wallet(); menus(); products(1); products(2); acTrialHosts(); mixStrings(); trialPacks();
    std::puts("Lab passes, legacy credits and private equipment trials passed.");
}
