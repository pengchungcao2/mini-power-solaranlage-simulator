#include "../Source/Solarwerk/SolarTestBench.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>

// Data sheet lines of the comparison and the ageing of storage and modules.
namespace ls=solar::labspecs;
using solar::TestBench;
namespace
{
bool near(double a,double b,double tolerance=1.e-6) { return std::abs(a-b)<=tolerance; }
void show(const char* name,const ls::Sheet& s)
{
    std::printf("%s\n",name);
    for(int i=0;i<ls::lineCount;++i)
    {
        const auto& c=s.cells[i];
        if(!c.known) std::printf("  %-32s -\n",ls::lines[i].label);
        else if(ls::lines[i].form==ls::Form::VoltRange || ls::lines[i].form==ls::Form::PercentRange)
            std::printf("  %-32s %g - %g\n",ls::lines[i].label,c.a,c.b);
        else if(ls::lines[i].form==ls::Form::Size) std::printf("  %-32s %g x %g x %g\n",ls::lines[i].label,c.a,c.b,c.c);
        else std::printf("  %-32s %g\n",ls::lines[i].label,c.a);
    }
}
void tables()
{
    // Every row of the table fades, by the year and by its cycles.
    int rows=0;
    for(const auto& f:ls::facts)
    {
        ++rows;
        assert(f.fadeYearPct>0.f && f.fadeYearPct<6.f && f.fadeCyclesPct>0.f && f.fadeCyclesPct<1.5f);
        assert(f.floorPct<=40.f && f.acTripPct<=100.f && f.gridSharePct<=100.f);
    }
    assert(rows==120);
    // Anker states a warranty period, but no capacity floor: the fade is the
    // mean of the brands with written terms, the cycles are from its sheet.
    const auto* anker=ls::fact("sb3pro");
    assert(anker && anker->warrantyYears==10.f && !ls::warranted(anker) && anker->specCycles==6000.f && anker->specFloorPct==70.f);
    assert(near(ls::fade(anker).year,3.069,1.e-6) && near(ls::fade(anker).cycles,.5,1.e-6) && anker->floorPct==5.f);
    assert(near(ls::health(ls::fade(anker),5.,1000.).share,1.-.03069*5.,1.e-6)); // five years outweigh 1000 cycles
    assert(near(ls::health(ls::fade(anker),1.,3000.).share,.85,1.e-6));          // 3000 cycles outweigh one year
    for(const char* key:{"sb2pro","sb2plus"}){
        const auto* f=ls::fact(key);
        assert(f && !ls::warranted(f) && f->specCycles==6000 && f->specFloorPct==70);
        assert(near(ls::health(ls::fade(f),0.,6000.).share,.7));
    }
    // SunEnergyXT: 70 % after ten years in the written terms.
    const auto* sxt=ls::fact("sxt500");
    assert(ls::warranted(sxt) && near(ls::fade(sxt).year,3.,1.e-6));
    assert(near(ls::health(ls::fade(sxt),5.,0.).share,.85) && near(ls::health(ls::fade(sxt),0.,0.).share,1.));
    assert(near(ls::health(ls::fade(sxt),1.,4000.).share,.85)); // 0.375 % per 100 cycles
    // MS-A2: ten years or 6000 cycles to 70 %.
    const auto* ms=ls::fact("msa2");
    assert(ls::warranted(ms) && near(ls::health(ls::fade(ms),1.,3000.).share,.85));
    // Manufacturer cycle endpoints calibrate the model only. No warranty floor.
    for(const char* id:{"stream5000","streamac5000","streamultra","streamultrax","streamacpro","sf2400acplus"})
    {
        const auto* f=ls::fact(id);
        assert(f && !ls::warranted(f));
        const bool large=f->nominalWh==5024.f;
        assert(f->specCycles==(large?10000.f:6000.f) && f->specFloorPct==(large?60.f:70.f));
        assert(near(ls::health(ls::fade(f),0.,f->specCycles).share,large?.60:.70));
        assert(near(ls::fade(f).year,3.069));
    }
    // Outside the table: the mean of each available set of brands. Never below zero.
    assert(!ls::fact("no-such-unit") && near(ls::fade(nullptr).year,3.069) && near(ls::fade(nullptr).cycles,.574));
    assert(ls::health(ls::fade(nullptr),50.,0.).share==0. && ls::health(ls::fade(nullptr),-1.,-5.).share==1.);
    // Standby: the row of SolarStandby.h, the same figures the year charges.
    const auto idle=ls::standby(anker);
    assert(idle.known && near(idle.gridW,8.6,1.e-6) && near(idle.batteryW,0.,1.e-6));
    // Product details and dispatch must use the same physical pair, also
    // for plug-ins without a direct test and for extra modules.
    for(const auto& row:ls::facts)
    {
        const auto* draw=solar::standby::find(row.id);
        assert(draw && near(row.standbyGridW,draw->gridW(),1.e-5));
        assert(near(row.standbyBatteryW,draw->batteryW(),1.e-5));
        assert(row.idleBasis==float(draw->basis<2?1:draw->basis));
    }
    const auto first=ls::standby(ls::fact("sb1"));
    assert(first.known && near(first.gridW,0.,1.e-6) && near(first.batteryW,9.56,1.e-6) && !ls::standby(nullptr).known);
    // AC in to AC out for the Maxxicharge is the Techtest reading; 85.2 % is its PV path.
    assert(near(ls::fact("maxxicharge5v2")->acTripPct,78.1,1.e-5) && near(ls::fact("sbmax")->acTripPct,84.2,1.e-5));
    // Modules: one percent in the first year, then 0.40, 0.35 or 0.383 a year.
    assert(near(ls::moduleShare(0,0.),1.) && near(ls::moduleShare(0,.5),.995) && near(ls::moduleShare(0,1.),.99));
    assert(near(ls::moduleShare(0,11.),.95) && near(ls::moduleShare(1,11.),.955) && near(ls::moduleShare(2,2.),.986));
    assert(ls::panel(3).known() && near(ls::moduleShare(3,25.),.898,1.e-4) && ls::moduleShare(7,3.)==1.);
    assert(near(ls::moduleShare(0,25.),.894) && near(ls::moduleShare(1,25.),.906));
}
void sheets()
{
    solar::Build pro3{solar::Site::Flat,1,2,4};
    pro3.resetPose();
    const auto a=ls::sheet(pro3,800,1200,.835,-5.);
    assert(a.cells[0].known && a.cells[0].a==4. && a.cells[2].a==900. && a.cells[3].a==60. && a.cells[6].a==32. && a.cells[7].a==40.);
    assert(!a.cells[4].known && !a.cells[5].known); // no MPPT window in the table for this unit
    assert(a.cells[8].a==800. && a.cells[9].a==1200. && near(a.cells[12].a,2.688));
    const auto pro3Spec=pro3.spec();
    const auto technical=solar::storagecycle::dispatch(pro3Spec.storage,20.,pro3Spec.batteryLeg,0.,0.,0.,0.).floor;
    assert(a.cells[13].known && near(a.cells[13].a,100.*std::max(technical,pro3Spec.storage.reserveShare)));
    assert(a.cells[13].b==100. && a.cells[14].a==5.);
    assert(near(a.cells[15].a,100.*2303.5/2688.,1.e-3) && a.cells[16].a==800. && a.cells[18].a==1200.);
    assert(near(a.cells[19].a,81.3) && near(a.cells[20].a,64.3) && near(a.cells[21].a,83.5));
    assert(near(a.cells[22].a,83.5) && near(a.cells[23].a,.165));
    // Five below zero outdoors: less charging power, the heater runs, cells lose efficiency.
    assert(a.cells[24].a==-5. && a.cells[25].a<a.cells[17].a && a.cells[26].a<=a.cells[16].a && a.cells[27].a<100. && a.cells[28].a>0.);
    assert(near(a.cells[25].a,a.cells[30].a) && near(a.cells[28].a,a.cells[31].a) && a.cells[29].a>a.cells[30].a);
    assert(near(a.cells[32].a,3.069,1.e-5) && near(a.cells[33].a,.5,1.e-6) && near(a.cells[34].a,69.31,1.e-5));
    assert(a.cells[35].a==6000. && a.cells[36].a==70.);
    assert(a.cells[37].a==1. && near(a.cells[38].a,.35) && near(a.cells[39].a,90.6) && a.cells[43].a==30.); // AIKO
    assert(a.cells[40].a==10. && !a.cells[41].known && !a.cells[42].known);
    assert(near(a.cells[44].a,8.6,1.e-6) && near(a.cells[45].a,0.,1.e-6) && near(a.cells[46].a,0.,1.e-6));
    assert(!a.cells[47].known);
    // Without the running hour and the test cycle those lines stay empty.
    const auto plain=ls::sheet(pro3,800,1200);
    for(int i=22;i<29;++i) assert(!plain.cells[i].known);
    assert(plain.cells[29].known && plain.cells[32].known);
    show("Solarbank 3 Pro",a);

    solar::Build bare{solar::Site::Flat,1,1,4};
    bare.resetPose();
    const auto b=ls::sheet(bare,800,1600,-1.,12.);
    assert(b.cells[0].a==4. && b.cells[3].a==65. && b.cells[4].a==16. && b.cells[4].b==60. && b.cells[5].a==22.);
    for(int i=12;i<ls::lineCount;++i) assert(b.cells[i].known==(i==37 || i==38 || i==39 || i==43));
    show("HMS-1600-4T",b);

    solar::Build sxt{solar::Site::Flat,1,22,4};
    sxt.resetPose();
    const auto c=ls::sheet(sxt,800,2400,.82,20.);
    assert(c.cells[41].known && c.cells[41].a==70. && near(c.cells[42].a,40.192*sxt.storage()/5024.,1.e-4) && c.cells[40].a==10.);
    assert(near(c.cells[32].a,3.,1.e-6) && near(c.cells[34].a,70.,1.e-5) && c.cells[24].a==20. && c.cells[28].a==0.);
    show("SunEnergyXT 500",c);

    // Unverified device floors stay blank even when a simulation reserve is set.
    for (const char* key:{"sb1","streamac5000"})
        assert(ls::fact(key) && ls::fact(key)->floorPct==-1.f);
    assert(ls::fact("solmate3") && ls::fact("solmate3")->floorPct==12.f);
    for(int i=0;i<solar::labModelCount;++i)
    {
        const auto& m=solar::labModels[i];
        if(!m.wh) continue;
        const auto* f=ls::fact(m.key);
        assert(f && f->fadeYearPct>0.f);
        assert(f->floorPct==-1.f || f->floorPct>=0.f);
        assert((f->acTripPct>0.f)==(m.coupling!=2));
    }

    // Best value marks: more inputs, lower start voltage, nothing when alone.
    const ls::Sheet all[3]={a,b,c};
    assert(ls::best(all,3,3)==(1<<2)); // 100 V
    assert(ls::best(all,3,8)==0);      // the test setting is not a quality
    assert(ls::best(all,3,5)==(1<<2) || ls::best(all,3,5)==(1<<1) || ls::best(all,3,5)==((1<<1)|(1<<2)));
    assert(ls::best(all,3,42)==0);     // one reading only
    assert(ls::best(all,2,0)==0);      // both have four inputs
    assert(ls::best(all,3,32)==(1<<2)); // SunEnergyXT fades a little slower
}
void storagePresets()
{
    namespace sc=solar::storagecycle;
    namespace idle=solar::standby;
    const solar::Build base{solar::Site::Garden,0,0,2};
    auto bench=std::make_unique<TestBench>();
    auto home=std::make_unique<solar::Life>();
    bench->open(base,solar::Policy::Self,*home,false,0,2,0,1);
    for(std::string_view key:{"sf3000mixacplus","sf4000mixpro","sf4000mixacplus","sf2400ac",
        "sf2400ac2","sf2400ac3","sf2400ac4","sbmaxac","streamac5000","sf2400acplus",
        "streamac5000x2","streamac5000x3"})
    {
        const int id=solar::labIndex(key);
        assert(id>=solar::labShopFirst);
        int index=1;
        while(index<bench->choices() && bench->option(index)!=solar::deviceCount+id) ++index;
        assert(index<bench->choices() && bench->choose(1,index));
        const auto& b=bench->setup(1);
        const auto* f=ls::fact(key);
        const auto* draw=idle::find(key);
        const auto* cycle=sc::find(key);
        const auto p=sc::forBuild(b);
        assert(f && draw && cycle && ls::storageId(b)==key && f->id==key && draw->id==key);
        assert(near(b.storage(),f->nominalWh,.5) && p.count==1 && p.device[0]==cycle);
        assert(near(p.awakeW,draw->awakeW) && near(p.awakeGridW,draw->gridW()) && near(p.restW,draw->restW));
        assert(near(cycle->ac*100.,f->acTripPct,1.e-5));
        const auto test=TestBench::measuredCycle(b);
        assert(test.calibrated && near(test.roundTrip,p.path==sc::Path::DirectPV?cycle->pv:cycle->ac));
        const auto sheet=ls::sheet(b,800,bench->acMaximum(1),test.roundTrip,-5.);
        assert(near(sheet.cells[12].a,b.storage()*.001) && sheet.cells[14].known==(f->floorPct>=0.f));
        assert(near(sheet.cells[19].a,cycle->ac*100.) && near(sheet.cells[20].a,cycle->low*100.));
        assert(sheet.cells[28].known && sheet.cells[28].a>0. && near(sheet.cells[44].a,p.awakeGridW));
        assert(near(sheet.cells[45].a,p.awakeBatteryW()) && near(sheet.cells[46].a,p.awakeBatteryW()*2400./b.storage()));
        if(idle::trialBase(key)=="sf2400ac")
        {
            const int extra=idle::additionalAB3000X(key);
            assert(cycle==sc::find("sf2400ac") && p.path==sc::Path::AC);
            assert(b.storage()==2880.*(1+extra) && near(p.awakeW,3.6+.6*extra));
            assert(sheet.cells[18].known && sheet.cells[18].a==2400.);
            const auto hot=sc::singleClimate(key,p.path,52.,2400.,2400.);
            assert(hot.chargeW==0. && hot.dischargeW>0.);
        }
    }
    assert(!ls::fact("sf2400ac5") && !sc::find("sf2400ac5"));
    std::puts("PASS 12 storage presets: nominal capacity, standby, temperature and cycle data");
}
void hiBattery()
{
    using namespace solar;
    Build b{Site::Flat,1,5,4};
    b.resetPose();
    b.pack=4;
    auto bench=std::make_unique<TestBench>();
    auto home=std::make_unique<Life>();
    constexpr int charge[]={2000,4000,6000,6500};
    for(int n=0;n<=3;++n)
    {
        b.packs=n;
        const int output=n?2500:2000;
        assert(b.pvLimitW()==4000. && b.installedACW()==800. && b.acLimitW()==800.);
        assert(solarphone::Power::maximum(b,0)==charge[n] && solarphone::Power::maximum(b,1)==output);
        const auto spec=b.spec();
        assert(spec.batteryLimitW==output && spec.backupLimitW==output);
        assert(spec.dcInputW==4000. && spec.dcChargeW==std::min(charge[n],4000));
        assert(gridcharge::device(b).chargeW==output);
        home->begin(b,Policy::Self,2027,6,1,13.);
        assert(home->gridBatteryW()==800. && home->ratedBackupW()==output);
        bench->open(b,Policy::Self,*home,false,0,2,0,1);
        assert(bench->acMaximum(0)==2500 && !bench->requestAC(0,2600));
        const auto chart=ls::sheet(b,800,bench->acMaximum(0));
        assert(chart.cells[0].a==4 && chart.cells[1].a==4000. && chart.cells[2].a==1000.);
        assert(chart.cells[8].a==800 && chart.cells[9].a==2500 && chart.cells[11].a==2500);
        assert(chart.cells[16].a==output && chart.cells[17].a==spec.dcChargeW && chart.cells[18].a==output);
        assert(bench->requestAC(0,2500) && bench->setup(0).acLimitW()==800.);
        assert(bench->signAC(0,2500) && bench->setup(0).acLimitW()==2500.);
        assert(bench->live(0).gridBatteryW()==output && home->gridBatteryW()==800. && b.acLimitW()==800.);
        assert(bench->requestAC(0,800) && !bench->signedAC(0));
        std::printf("HB-4020-X + %d: stack %d/%d W, PV %.0f W, grid charge %d W, plug 800 W, signed trial 2500 W.\n",
            n,charge[n],output,spec.dcChargeW,output);
    }
    b.pack=3; // A mismatched pack does not raise either battery limit.
    assert(b.storageChargeW()==2000. && b.storageDischargeW()==2000.);
    b.unit=6; // HB-4020-AC is a different product with a paired microinverter.
    assert(!b.hiBatteryX() && b.hiBatteryAC() && b.acLimitW()==800.);
    b.count=2;
    b.resetPose();
    for(int n=0;n<=3;++n)
    {
        b.pack=n?4:-1;
        b.packs=n;
        const int converter=n?2500:2000;
        home->begin(b,Policy::Self,2027,6,1,13.);
        bench->open(b,Policy::Self,*home,false,0,2,0,1);
        assert(bench->acMaximum(0)==2500 && !bench->requestAC(0,2600));
        assert(bench->requestAC(0,2500) && bench->live(0).gridBatteryW()==800.);
        assert(bench->signAC(0,2500) && bench->live(0).gridBatteryW()==converter);
        const auto spec=bench->setup(0).spec();
        assert(spec.acLimitW==800. && spec.busLimitW()==2500. && spec.batteryLimitW==converter);
        assert(spec.acChargeW==converter && !spec.dcChargeW && spec.backupLimitW==converter);
        assert(b.acLimitW()==800. && home->gridBatteryW()==800.);
        assert(bench->requestAC(0,800) && bench->live(0).gridBatteryW()==800.);
    }
    b.unit=0;
    b.pack=-1;
    b.packs=0;
    home->begin(b,Policy::Self,2027,6,1,13.);
    bench->open(b,Policy::Self,*home,false,0,2,0,1);
    for(const std::string_view key:{"hb1920ac","sf1600acplus"})
    {
        const int port=key=="hb1920ac"?2000:1600;
        const int converter=key=="hb1920ac"?1000:1600;
        int index=1;
        while(index<bench->choices() && bench->option(index)!=deviceCount+labIndex(key)) ++index;
        assert(index<bench->choices() && bench->choose(1,index));
        assert(bench->acMaximum(1)==port && !bench->requestAC(1,port+100));
        assert(bench->requestAC(1,port) && bench->live(1).gridBatteryW()==800.);
        assert(bench->signAC(1,port) && bench->live(1).gridBatteryW()==converter);
        const auto spec=bench->setup(1).spec();
        assert(spec.acLimitW==800. && spec.busLimitW()==port && spec.batteryLimitW==converter);
        assert(spec.acChargeW==converter && !spec.dcChargeW);
        const auto chart=ls::sheet(bench->setup(1),port,port);
        assert(chart.cells[9].a==port && chart.cells[16].a==converter);
    }
    std::puts("PASS HB-4020-AC, HB-1920-AC-SV, SF1600 AC+ protection and signed port/converter limits");
}
void years()
{
    // Three columns: SunEnergyXT with ageing, the same without, a bare inverter.
    solar::Build b{solar::Site::Flat,0,22,4};
    b.city=0;
    b.resetPose();
    auto home=std::make_unique<solar::Life>();
    home->begin(b,solar::Policy::Self,2027,1,1,0.);
    home->autoEvents=false;
    auto bench=std::make_unique<TestBench>();
    assert(TestBench::agingDefault);
    bench->open(b,solar::Policy::Self,*home,false,4,2,0,365);
    assert(bench->aging(0) && bench->aging(1) && bench->agingKnown(0));
    assert(bench->toggleAging(1) && !bench->aging(1));
    bench->finish();
    for(int i=0;i<2;++i) assert(bench->jump(TestBench::Jump::Year));
    bench->finish();
    const auto& aged=bench->columns[0];
    const auto& fresh=bench->columns[1];
    const double years=bench->elapsed/8760.;
    std::printf("%.2f years: PV %.1f / %.1f kWh, cycles %.1f / %.1f, capacity %.1f %%, modules %.2f %%\n",
        years,aged.pv,fresh.pv,aged.cycles,fresh.cycles,aged.health*100.,aged.modules*100.);
    assert(years>1.9 && years<6.1);
    // Jolywood: one percent in the first year and 0.4 in each later one.
    assert(near(aged.modules,ls::moduleShare(0,years),1.e-12) && near(aged.modules,1.-.01-.004*(years-1.),1.e-9));
    assert(fresh.modules==1. && fresh.health==-1. && !fresh.aging && aged.aging);
    // Less module power over the whole run, but by less than the final loss.
    assert(aged.pv<fresh.pv*.9995 && aged.pv>fresh.pv*.98);
    // Three percent a year or 0.375 % per 100 cycles, whichever is worse.
    assert(near(aged.health,1.-std::max(.03*years,.0000375*aged.cycles),6.e-4) && aged.health>.80);
    assert(aged.cycles>100. && fresh.cycles>100.);
    // Switching it back on replays the column to the same result.
    assert(bench->toggleAging(1) && near(bench->columns[1].pv,aged.pv,1.e-6) && near(bench->columns[1].health,aged.health,1.e-9));
    // The flexible module and a Solarbank age as well: the class mean of the
    // modules and the mean of the storage brands with written terms.
    solar::Build flex{solar::Site::Balcony,3,2,2};
    flex.resetPose();
    auto bench2=std::make_unique<TestBench>();
    auto home2=std::make_unique<solar::Life>();
    home2->begin(flex,solar::Policy::Self,2027,1,1,0.);
    bench2->open(flex,solar::Policy::Self,*home2,false,4,2,0,365);
    assert(bench2->agingKnown(0));
    bench2->finish();
    const double span=bench2->elapsed/8760.;
    assert(near(bench2->columns[0].modules,ls::moduleShare(3,span),3.e-4) && bench2->columns[0].modules<1.);
    assert(bench2->columns[0].health>.9 && bench2->columns[0].health<1.);
}
}
int main()
{
    tables();
    sheets();
    storagePresets();
    hiBattery();
    years();
    std::puts("PASS: data sheet lines, storage fade, standby and module degradation");
}
