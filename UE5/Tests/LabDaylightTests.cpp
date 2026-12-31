#include "../Source/Solarwerk/SolarTestBench.h"
#include "../Source/Solarwerk/SolarLabWeather.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace solar;
    using SkyMode=energy::Irradiance;
    const Build b{Site::Garden,0,2,4};
    Life clock;
    clock.begin(b,Policy::Self,2028,6,15,6.+23./60.);
    clock.autoEvents=false;
    const int dawn=render::comparisonLight(clock);
    clock.hour+=1./60.;
    assert(render::comparisonLight(clock)==dawn);
    clock.hour=6.+25./60.;
    assert(render::comparisonLight(clock)!=dawn);
    clock.hour=12.;
    const int noon=render::comparisonLight(clock);
    clock.hour=19.5;
    const int evening=render::comparisonLight(clock);
    clock.hour=21.75;
    const int blue=render::comparisonLight(clock);
    assert(dawn<noon && noon<evening && evening<blue);
    ++clock.month;
    assert(render::comparisonLight(clock)!=blue);
    --clock.month;

    const auto normal=render::conditions(clock,b.city,SkyMode::Typical);
    const auto actual=energy::visualWeather(b.city,clock.month-1,clock.day);
    assert((normal.rain>0.f)==(actual==SkyMode::Rain));
    assert((normal.cloud>0.f)==(actual==SkyMode::Cloudy));
    assert((normal.flakes>0.f)==(actual==SkyMode::Snow));
    clock.hail=true;
    const auto hail=render::conditions(clock,b.city,SkyMode::Typical);
    assert(hail.hail && hail.rain==1.f && hail.dry()==0.f);
    clock.hail=false;
    clock.snow=true;
    clock.meltHours=15.;
    const auto snow=render::conditions(clock,b.city,SkyMode::Typical);
    assert(snow.flakes==1.f && snow.cover==float(clock.snowCover()));
    clock.meltHours=6.;
    assert(render::conditions(clock,b.city,SkyMode::Typical).flakes==0.f);
    const auto clear=render::conditions(clock,b.city,SkyMode::Sunny);
    assert(clear.dry()==1.f && clear.cover==0.f);
    clock.snow=false;
    assert(clock.setWeatherTest(SkyMode::Rain));
    assert(render::comparisonLight(clock)!=blue);
    const auto before=clock.total.pv;
    const auto rain=render::conditions(clock,b.city,clock.weatherTest());
    assert(!rain.hail && rain.rain==1.f && rain.dry()==0.f);
    assert(clock.hour==21.75 && clock.total.pv==before && clock.weatherHours()==24.);
    // A cold sunrise alone is insufficient. Vary month, temperature,
    // moisture, hour and the user's override independently.
    assert(render::mistPotential(11,8.,1.,35)==1.f);
    assert(render::mistPotential(3,8.,1.,35)==1.f);
    assert(render::mistPotential(4,8.,1.,35)==0.f);
    assert(render::mistPotential(10,8.,1.,35)==0.f);
    assert(render::mistPotential(1,8.,5.,35)==0.f);
    assert(render::mistPotential(1,8.,-3.,8)==0.f);
    assert(render::mistPotential(1,12.,1.,35)==0.f);
    assert(render::mistPotential(1,2.,1.,35)==0.f);
    int wet=0,clearDays=0;
    for(int m=1;m<=12;++m)
    for(int d=1;d<=weather::days[m-1];++d)
    {
        clock.begin(b,Policy::Self,2027,m,d,8.5);
        const auto mist=render::morningMist(clock,SkyMode::Typical);
        assert(mist>=0.f && mist<=1.f && mist==render::morningMist(clock,SkyMode::Typical));
        if(m>=4 && m<=10) assert(mist==0.f);
        if(mist>0.f)
        {
            assert(clock.airTemperature()<5.);
            if(wet<5 && mist>.6f) std::printf("city=%d fog %d/%d air=%.1f strength=%.2f up=%.2f\n",b.city,m,d,clock.airTemperature(),mist,clock.sun().up);
            ++wet;
            for(auto fixed:{SkyMode::Cloudy,SkyMode::Sunny,SkyMode::Snow,SkyMode::Rain})
                assert(!render::morningMist(clock,fixed));
            clock.setWeatherTest(SkyMode::Sunny);
            assert(!render::morningMist(clock,SkyMode::Typical));
        }
        else if(m==1 && clock.airTemperature()<5.) ++clearDays;
    }
    std::printf("annual morning candidates=%d, cold January days without fog=%d\n",wet,clearDays);
    assert(wet>0 && wet<100 && clearDays>0);
    std::puts("Lab daylight: time, date, overrides, precipitation and clock isolation OK");
}
