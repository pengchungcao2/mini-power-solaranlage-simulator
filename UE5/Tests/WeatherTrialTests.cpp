#include "../Source/Solarwerk/SolarTestBench.h"
#include <cassert>
#include <cstdio>
using namespace solar;
using SkyMode=energy::Irradiance;

static void partialTrial()
{
    const Build b{Site::Garden,0,2,4};
    constexpr Policy mode=Policy::Self;
    constexpr double used=3.+17./60.;
    double worst=0.;
    for(auto weather:{SkyMode::Sunny,SkyMode::Cloudy,SkyMode::Rain,SkyMode::Snow})
    {
        Life source;
        source.begin(b,mode,2028,2,29,4.25);
        source.autoEvents=false;
        assert(source.setWeatherTest(weather));
        source.advance(b,mode,used);
        assert(source.total.pv>0. && std::abs(source.weatherHours()-(24.-used))<1.e-8);
        TestBench lab;
        lab.open(b,mode,source,false,0,2,0,1);
        lab.advance(2.);
        // Change just this lane after some of the captured trial has elapsed.
        assert(lab.setBattery(1,1,1) && lab.cycle(2,1));
        for(int i=0;i<3;++i)
            assert(lab.live(i).weatherTest()==weather &&
                   std::abs(lab.live(i).weatherHours()-(22.-used))<1.e-8);
        lab.finish();
        for(int i=0;i<3;++i)
        {
            auto check=source;
            const auto& lane=lab.columns[i];
            // Independent, minute-wise integration across the month change.
            for(int minute=0;minute<1440;++minute) check.advance(lab.setup(i),lane.policy,1./60.);
            assert(lab.live(i).month==3 && lab.live(i).day==1 && lab.live(i).weatherHours()==0.);
            assert(lab.live(i).weatherTest()==SkyMode::Typical);
            worst=std::max({worst,std::abs(lane.pv-(check.total.pv-source.total.pv)),
                std::abs(lane.saved-(check.total.euro()-source.total.euro())),
                std::abs(lab.live(i).stored-check.stored)*.001});
        }
        assert(lab.restart(2028,3,7,10.));
        for(int i=0;i<3;++i)
            assert(lab.live(i).weatherTest()==SkyMode::Typical && lab.live(i).weatherHours()==0.);
        assert(lab.restart(source.year,source.month,source.day,source.hour));
        for(int i=0;i<3;++i)
            assert(lab.live(i).weatherTest()==weather && lab.live(i).weatherHours()==source.weatherHours());
        assert(source.weatherTest()==weather && std::abs(source.weatherHours()-(24.-used))<1.e-8);
    }
    assert(worst<1.e-7);
    std::printf("Four partial trials x three lanes, month change, alternate device and pack, restart. Max kWh/EUR error %.12g\n",worst);
}

int main()
{
    // These checks follow the installation's exact trace: no ageing of storage or modules.
    solar::TestBench::agingDefault=false;
    partialTrial();
    const Build b{Site::Garden,0,0,2};
    Life l;
    assert(!l.setWeatherTest(SkyMode::Sunny));
    l.begin(b,Policy::Direct,2027,6,14,9.5);
    l.autoEvents=false;
    l.advance(b,Policy::Direct,2.25);
    const auto t=l.total;
    const double now=l.hour, normal=l.pv;
    assert(!l.setWeatherTest(SkyMode(99)));
    assert(l.setWeatherTest(SkyMode::Sunny));
    const double clear=l.pv;
    assert(l.setWeatherTest(SkyMode::Cloudy));
    const double cloudy=l.pv;
    assert(clear>normal && normal>cloudy && cloudy>0.);
    assert(l.setWeatherTest(SkyMode::Rain) && l.pv==cloudy);
    assert(l.setWeatherTest(SkyMode::Snow) && std::abs(l.pv-.85*cloudy)<1.e-6);
    auto snowfall=l;
    snowfall.snow=true;
    snowfall.meltHours=4.;
    snowfall.advance(b,Policy::Direct,0.);
    assert(snowfall.pv==l.pv && !l.snow);
    assert(l.setWeatherTest(SkyMode::Typical));
    assert(l.pv==normal && l.weatherHours()==0. && l.hour==now &&
           l.total.pv==t.pv && l.total.euro()==t.euro() && l.total.used==t.used);

    double day[5]{};
    for(int i=0;i<5;++i)
    {
        auto run=l;
        assert(run.setWeatherTest(SkyMode(i)));
        run.advance(b,Policy::Direct,8.75);
        // Minute-by-minute subtraction can round a nonzero remaining duration.
        assert(i ? std::abs(run.weatherHours()-15.25)<1.e-10 : run.weatherHours()==0.);
        run.advance(b,Policy::Direct,15.25);
        assert(run.weatherTest()==SkyMode::Typical && run.weatherHours()==0.);
        auto nextDate=l;
        nextDate.advance(b,Policy::Direct,24.);
        assert(run.pv==nextDate.pv && run.hour==now);
        day[i]=run.total.pv-t.pv;
    }
    assert(day[1]>day[0] && day[0]>day[2] && day[2]==day[3] && std::abs(day[4]-.85*day[2])<1.e-7);
    Life automatic;
    automatic.begin(b,Policy::Direct,2027,6,14,0.);
    automatic.autoEvents=false;
    automatic.advance(b,Policy::Direct,24.);
    assert(std::abs(energy::production(b.spec(),5,nullptr,SkyMode::Typical,14).kWh()-automatic.total.pv)<1.e-7);
    assert(std::abs(energy::production(b.spec(),5,nullptr,SkyMode::Sunny).kWh()-day[1])<1.e-7);
    assert(std::abs(energy::production(b.spec(),5,nullptr,SkyMode::Cloudy).kWh()-day[2])<1.e-7);

    // At a leap-day month boundary the last 23 minutes still use the trial.
    l.begin(b,Policy::Direct,2028,2,29,11.+37./60.);
    l.autoEvents=false;
    assert(l.setWeatherTest(SkyMode::Rain));
    auto single=l,split=l;
    single.advance(b,Policy::Direct,48.);
    split.advance(b,Policy::Direct,24.-23./60.);
    assert(split.month==3 && split.day==1 && std::abs(split.weatherHours()-23./60.)<1.e-7);
    split.advance(b,Policy::Direct,23./60.);
    assert(split.weatherHours()==0.);
    split.advance(b,Policy::Direct,24.);
    assert(std::abs(single.total.pv-split.total.pv)<1.e-7);
    auto clone=l;
    TestBench bench;
    bench.open(b,Policy::Direct,l,false,0,2,0,1);
    bench.finish();
    clone.advance(b,Policy::Direct,24.);
    for(const auto& lane:bench.columns) assert(std::abs(lane.pv-clone.total.pv)<1.e-7);
    assert(l.weatherHours()==24. && l.total.pv==0.);
    assert(l.restart(b,Policy::Direct,2028,3,7,10.) && l.weatherHours()==0. && l.weatherTest()==SkyMode::Typical);
    std::printf("June 2 x 500 Wp 24h kWh: auto %.5f, sun %.5f, cloudy %.5f, rain %.5f, snow %.5f. "
                "Preview cancellation, overlap, expiry, leap month, restart and test bench passed.\n",
                day[0],day[1],day[2],day[3],day[4]);
}
