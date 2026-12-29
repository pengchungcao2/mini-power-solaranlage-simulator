#include "../Source/Solarwerk/SolarTestBench.h"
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
    // Anker states a warranty period, but no capacity floor: no projection.
    const auto* anker=ls::fact("sb3pro");
    assert(anker && anker->warrantyYears==10.f && !ls::warranted(anker) && anker->specCycles==6000.f && anker->specFloorPct==70.f);
    assert(!ls::health(anker,2688.,5.,1000.,2000.).known);
    // SunEnergyXT: 70 % after ten years or 40.192 MWh per 5024 Wh unit.
    const auto* sxt=ls::fact("sxt500");
    assert(ls::warranted(sxt));
    assert(near(ls::health(sxt,5024.,5.,0.,0.).share,.85));
    assert(near(ls::health(sxt,5024.,1.,0.,20096.).share,.85)); // half the throughput in one year
    assert(near(ls::health(sxt,10048.,1.,0.,20096.).share,.925)); // two units share it
    assert(near(ls::health(sxt,5024.,0.,0.,0.).share,1.));
    // MS-A2: ten years or 6000 cycles.
    const auto* ms=ls::fact("msa2");
    assert(ls::warranted(ms) && near(ls::health(ms,2240.,1.,3000.,0.).share,.85));
    assert(!ls::fact("no-such-unit") && !ls::health(nullptr,1.,1.,1.,1.).known);
    // Modules: one percent in the first year, then 0.40 or 0.35 a year.
    assert(near(ls::moduleShare(0,0.),1.) && near(ls::moduleShare(0,.5),.995) && near(ls::moduleShare(0,1.),.99));
    assert(near(ls::moduleShare(0,11.),.95) && near(ls::moduleShare(1,11.),.955) && near(ls::moduleShare(2,2.),.986));
    assert(ls::moduleShare(3,10.)==1. && !ls::panel(3).known() && ls::moduleShare(7,3.)==1.);
}
void sheets()
{
    solar::Build pro3{solar::Site::Flat,1,2,4};
    pro3.resetPose();
    const auto a=ls::sheet(pro3,800,1200);
    assert(a.cells[0].known && a.cells[0].a==4. && a.cells[2].a==900. && a.cells[3].a==60. && a.cells[6].a==32. && a.cells[7].a==40.);
    assert(!a.cells[4].known && !a.cells[5].known); // no MPPT window in the table for this unit
    assert(a.cells[8].a==800. && a.cells[9].a==1200. && near(a.cells[12].a,2.688));
    assert(a.cells[13].known && near(a.cells[13].a,10.) && a.cells[13].b==100.);
    assert(near(a.cells[14].a,100.*2303.5/2688.) && a.cells[15].a==800. && a.cells[17].a==1200.);
    assert(near(a.cells[18].a,81.3) && near(a.cells[19].a,64.3) && near(a.cells[20].a,83.5));
    assert(a.cells[21].known && a.cells[21].a<a.cells[16].a && a.cells[23].a>0.);
    assert(a.cells[24].a==10. && !a.cells[25].known && !a.cells[26].known && a.cells[27].a==6000. && a.cells[28].a==70.);
    assert(near(a.cells[29].a,9.5) && !a.cells[30].known && !a.cells[31].known);
    show("Solarbank 3 Pro",a);

    solar::Build bare{solar::Site::Flat,1,1,4};
    bare.resetPose();
    const auto b=ls::sheet(bare,800,1600);
    assert(b.cells[0].a==4. && b.cells[3].a==65. && b.cells[4].a==16. && b.cells[4].b==60. && b.cells[5].a==22.);
    for(int i=12;i<31;++i) if(i!=13) assert(!b.cells[i].known);
    show("HMS-1600-4T",b);

    solar::Build sxt{solar::Site::Flat,1,22,4};
    sxt.resetPose();
    const auto c=ls::sheet(sxt,800,2400);
    assert(c.cells[25].known && c.cells[25].a==70. && near(c.cells[26].a,40.192*sxt.storage()/5024.,1.e-4) && c.cells[24].a==10.);
    show("SunEnergyXT 500",c);

    // Best value marks: more inputs, lower start voltage, nothing when alone.
    const ls::Sheet all[3]={a,b,c};
    assert(ls::best(all,3,3)==(1<<2)); // 100 V
    assert(ls::best(all,3,8)==0);      // the test setting is not a quality
    assert(ls::best(all,3,5)==(1<<2) || ls::best(all,3,5)==(1<<1) || ls::best(all,3,5)==((1<<1)|(1<<2)));
    assert(ls::best(all,3,29)==0);     // one reading only
    assert(ls::best(all,2,0)==0);      // both have four inputs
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
    // Ten years or the throughput to 70 %: at least three tenths of the way by time.
    assert(aged.health>0. && aged.health<=1.-.3*years/10.+1.e-3 && aged.health>.80);
    assert(aged.cycles>100. && fresh.cycles>100.);
    // Switching it back on replays the column to the same result.
    assert(bench->toggleAging(1) && near(bench->columns[1].pv,aged.pv,1.e-6) && near(bench->columns[1].health,aged.health,1.e-9));
    // The flexible module and a unit without written terms have nothing to age.
    solar::Build flex{solar::Site::Balcony,3,2,2};
    flex.resetPose();
    auto bench2=std::make_unique<TestBench>();
    auto home2=std::make_unique<solar::Life>();
    home2->begin(flex,solar::Policy::Self,2027,1,1,0.);
    bench2->open(flex,solar::Policy::Self,*home2,false,4,2,0,365);
    assert(!bench2->agingKnown(0));
    bench2->finish();
    assert(bench2->columns[0].modules==1. && bench2->columns[0].health==-1.);
}
}
int main()
{
    tables();
    sheets();
    years();
    std::puts("PASS: data sheet lines, warranty ageing and module degradation");
}
