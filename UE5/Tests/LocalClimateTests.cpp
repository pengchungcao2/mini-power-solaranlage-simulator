#include "../Source/Solarwerk/SolarTestBench.h"
#include "../Source/Solarwerk/SolarRecommendation.h"
#include "../Source/Solarwerk/SolarLocalRadiation.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <cstdio>

using namespace solar;
namespace
{
void nearValue(double a,double b,int line)
{
    if(std::abs(a-b)>1.e-7) std::fprintf(stderr,"line %d: %.12f expected %.12f\n",line,a,b);
    assert(std::abs(a-b)<1.e-7);
}
#define nearValue(a,b) nearValue(a,b,__LINE__)

void months(const Build& b)
{
    const auto spec=b.spec();
    assert(spec.localWeather.active(b.city));
    for(int m=0;m<12;++m)
    {
        const energy::MonthShape shape(spec,m);
        const energy::Sky sun(b.city,m,15,b.localWeather);
        nearValue(sun.lat,b.localWeather.latitude*energy::degree);
        double total=0.,sky=0.,trial=0.,trialSky=0.;
        for(int k=0;k<18;++k)
        {
            for(int d=1;d<=weather::days[m];++d)
            {
                const auto light=shape.radiation(d,k);
                assert(light.ghi>=light.dhi && light.dhi>=0.);
                total+=light.ghi;
                sky+=light.dhi;
            }
            for(int c=0;c<3;++c)
            {
                const auto light=shape.typical(c,k);
                const double weight=weather::days[m]*(c==1?1.-2.*shape.q:shape.q);
                trial+=weight*light.ghi;
                trialSky+=weight*light.dhi;
            }
        }
        nearValue(total*.001,b.localWeather.ghi[m]);
        nearValue(sky*.001,b.localWeather.dhi[m]);
        nearValue(trial*.001,b.localWeather.ghi[m]);
        nearValue(trialSky*.001,b.localWeather.dhi[m]);
    }
}
double estimate(const Build& b)
{
    usage::Timeline loads;
    for(int h=0;h<8760;++h) loads.push_back({h,60,energy::homeW(h%24)});
    recommend::Option option;
    option.build=b;
    recommend::detail::annual(option,loads,.3797);
    double sum=0.;
    for(const auto& m:option.monthly) sum+=m.generationKWh;
    nearValue(sum,option.pvKWh);
    assert(option.pvKWh>0.);
    return option.pvKWh;
}
}
int main(int argc,char** argv)
{
    weather::local::Radiation a,b;
    std::ifstream in(argc>1?argv[1]:"../Content/Weather/Germany-2021-25.dwd",std::ios::binary);
    if(in)
    {
        std::vector<unsigned char> data((std::istreambuf_iterator<char>(in)),{});
        assert(weather::local::lookup(data.data(),data.size(),52.52,13.405,a));
        assert(weather::local::lookup(data.data(),data.size(),52.535,13.397,b));
        assert(a.cell!=b.cell);
        std::printf("DWD Berlin cells %d and %d\n",a.cell,b.cell);
    }
    else
    {
        assert(argc==1);
        std::puts("Source-only test, using synthetic month totals.");
        a.cell=17; b.cell=18;
        for(int y=0;y<5;++y) for(int m=0;m<12;++m)
        {
            a.ghi[y][m]=60.+m+y; a.dhi[y][m]=33.+y;
            b.ghi[y][m]=80.+m+y; b.dhi[y][m]=40.+y;
        }
    }
    using Local=weather::LocalClimate;
    const auto mean=Local::from(a,1,52.52,13.405,0);
    const auto other=Local::from(b,1,52.535,13.397,0);
    assert(mean.valid() && other.valid() && !Local::from(a,1,52.52,13.405,2020).valid());
    Build house{Site::Tile,1,0,2};
    house.city=1;
    house.resetPose();
    const auto baseline=house.spec();
    const double city=estimate(house);
    const bool saved=weather::spread::enabled();
    for(bool spread:{false,true})
    {
        weather::spread::setEnabled(spread);
        double global[12]{},diffuse[12]{};
        for(int year=2021;year<=2025;++year)
        {
            house.localWeather=Local::from(a,1,52.52,13.405,year);
            months(house);
            for(int m=0;m<12;++m)
            {
                global[m]+=house.localWeather.ghi[m]/5.;
                diffuse[m]+=house.localWeather.dhi[m]/5.;
            }
        }
        for(int m=0;m<12;++m)
        {
            nearValue(global[m],mean.ghi[m]);
            nearValue(diffuse[m],mean.dhi[m]);
        }
        house.localWeather=mean;
        months(house);
    }
    weather::spread::setEnabled(saved);
    const double first=estimate(house);
    assert(!(baseline==house.spec()) && first!=city);
    auto home=std::make_unique<Life>();
    home->begin(house,Policy::Self,2027,1,1,0.);
    auto bench=std::make_unique<TestBench>();
    bench->open(house,Policy::Self,*home,false,0);
    bench->advance(72.);
    assert(bench->setCity(1,other) && !bench->setCity(1,other));
    for(int j=0;j<3;++j)
        assert(bench->setup(j).localWeather==other && bench->live(j).currentBuild(bench->setup(j)));
    assert(home->currentBuild(house));
    house.localWeather=other;
    assert(!home->currentBuild(house));
    const double second=estimate(house);
    assert(first!=second);
    const auto single=Local::from(b,1,52.535,13.397,2025);
    assert(bench->setCity(1,single) && bench->location()==single);
    assert(bench->setCity(1) && bench->location()==Local{});
    house.localWeather={};
    nearValue(estimate(house),city);
    std::printf("PV kWh city %.6f first %.6f second %.6f. Dated and typical monthly totals, same-city replay and isolation OK\n",city,first,second);
}
