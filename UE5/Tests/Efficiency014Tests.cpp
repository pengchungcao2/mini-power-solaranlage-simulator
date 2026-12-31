#include "../Source/Solarwerk/SolarTestBench.h"
#include "../Source/Solarwerk/SolarStorageCycle.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main()
{
    using namespace solar;
    namespace ef=solar::efficiency;
    namespace sc=solar::storagecycle;
    static_assert(ef::hoymiles.samples==6 && ef::ecoflow.samples==2);
    static_assert(ef::nep.samples==1 && ef::nep.percent==92.5);
    static_assert(ef::hoymiles.percent==(96.+93.+94.+95.+94.7+92.5)/6.);
    static_assert(ef::portable.samples==25);
    // Identical efficiency must give identical energy, regardless of provenance.
    // 0.86 at 93.888% is the frozen field baseline before this change.
    for(const double eta:{91.4,93.,93.888,94.2,98.1})
    {
        const double expected=.86*eta/93.888;
        for(int basis:{1,2,3})
        {
            const double actual=ef::systemFactor(ef::Weighted{eta,basis,1});
            if(std::abs(actual-expected)>1.e-12)
            {
                std::printf("PV loss mismatch eta=%.3f basis=%d actual=%.9f expected=%.9f\n",eta,basis,actual,expected);
                return 1;
            }
        }
    }
    Build b;
    for(int u=0;u<deviceCount;++u)
    {
        b.unit=u;
        const auto e=ef::conversion(b);
        assert(e.percent>90. && e.percent<100. && e.samples>0);
        const auto spec=b.spec();
        assert(spec.conversion==ef::systemFactor(b));
        const auto cells=labspecs::sheet(b,800,800);
        if(!b.hiBatteryAC()) assert(cells.cells[10].known && cells.cells[10].a==e.percent);
        else assert(!cells.cells[10].known);
        assert(spec.acLimitW==b.acLimitW() || b.unit==21);
    }
    b.unit=8;
    assert(ef::conversion(b).basis==1 && ef::conversion(b).percent==97.6);
    b.unit=0;
    const auto host=b.spec().conversion;
    assert(ef::conversion(b).basis==2 && ef::conversion(b).samples==6);
    b.unit=3;
    assert(ef::conversion(b).basis==3 && std::abs(b.spec().conversion-.86)<1.e-12);
    b.unit=0;
    auto t=std::make_unique<TestBench>();
    auto home=std::make_unique<Life>();
    Career profile;
    profile.coins=20000;
    profile.restoreEquipment(1<<Career::hallPass,-1);
    t->setLabPasses(profile);
    t->open(Build{Site::Garden},Policy::Self,*home,true,0,2,0,1,true);
    t->filterChoices({"msa2"});
    const auto& singleBuild=t->setup(1);
    assert(singleBuild.labModel()==&labModels[labIndex("msa2")]);
    assert(singleBuild.spec().conversion==host);
    const auto single=sc::forBuild(singleBuild);
    assert(std::abs(single.awakeGridW-3.5)<1.e-9);
    assert(std::abs(single.awakeW-3.695)<1.e-9);
    assert(single.device[0] && single.device[0]->low==.8891);
    assert(sc::nominalCycle(single)==.8891);
    assert(std::abs(labspecs::sheet(singleBuild,800,1000).cells[19].a-88.91)<1.e-6);
    assert(t->setBattery(1,msa2Peer,1));
    const auto& pairBuild=t->setup(1);
    assert(pairBuild.storage()==4480. && pairBuild.spec().conversion==host);
    const auto pair=sc::forBuild(pairBuild);
    assert(std::abs(pair.awakeGridW-6.5)<1.e-9);
    assert(std::abs(pair.awakeW-6.89)<1.e-9);
    assert(std::abs(sc::nominalCycle(pair)-3930./4590.)<1.e-9);
    assert(std::abs(labspecs::sheet(pairBuild,800,1000).cells[19].a-100.*3930./4590.)<1.e-6);
    const auto idle=labspecs::standbyFor(pairBuild);
    assert(idle.known && std::abs(idle.gridW-pair.awakeGridW)<1.e-9);
    assert(std::abs(standby::find("hb4020ac")->gridW()-5.)<1.e-9);
    std::printf("EU peers %d %.4f, Hoymiles %d %.4f, PV factor %.6f. MS-A2 single / dual passed.\n",
        ef::portable.samples,ef::portable.percent,ef::hoymiles.samples,ef::hoymiles.percent,host);
}
