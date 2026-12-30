#include "../Source/Solarwerk/SolarLife.h"
#include "../Source/Solarwerk/SolarLocalRadiation.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

using namespace solar;
namespace
{
void check(double value,double target)
{
    if(std::abs(value-target)>1.e-7)
        std::fprintf(stderr,"observed %.12f expected %.12f\n",value,target);
    assert(std::abs(value-target)<1.e-7);
}

// The irradiation year and the year on the simulation clock are independent.
void budget(const energy::ArraySpec& spec,int days)
{
    const energy::MonthShape shape(spec,1,true,days);
    const energy::MonthShape standard(spec,1);
    double global=0.,sky=0.,trial=0.,trialSky=0.;
    for(int k=0;k<18;++k)
    {
        for(int d=1;d<=days;++d)
        {
            const auto value=shape.radiation(d,k);
            assert(value.ghi>=value.dhi && value.dhi>=0.);
            global+=value.ghi;
            sky+=value.dhi;
            if(days==28 || !shape.local)
            {
                const auto old=standard.radiation(d,k);
                check(value.ghi,old.ghi);
                check(value.dhi,old.dhi);
            }
        }
        for(int c=0;c<3;++c)
        {
            const auto sample=shape.typical(c,k);
            const double n=days*(c==1?1.-2.*shape.q:shape.q);
            trial+=n*sample.ghi;
            trialSky+=n*sample.dhi;
        }
    }
    if(!shape.local) return;
    check(global*.001,spec.localWeather.ghi[1]);
    check(sky*.001,spec.localWeather.dhi[1]);
    check(trial*.001,spec.localWeather.ghi[1]);
    check(trialSky*.001,spec.localWeather.dhi[1]);
}

// Independent day weights: feed the ordinary 28-day path the fraction of
// each DWD total belonging to those 28 days. February 29 then uses the
// last daily profile once more. This checks live dispatch on both circuits.
double reference(energy::ArraySpec spec,int days)
{
    if(days==29 && spec.localWeather.active(spec.city))
    {
        double beam=0.,sky=0.;
        for(int d=1;d<=28;++d)
        {
            const auto& r=energy::record(spec.city,1,d);
            beam+=std::max(0,r[0]-r[1]);
            sky+=r[1];
        }
        const auto& last=energy::record(spec.city,1,28);
        auto& weather=spec.localWeather;
        const double direct=(weather.ghi[1]-weather.dhi[1])*beam/(beam+std::max(0,last[0]-last[1]));
        weather.dhi[1]*=sky/(sky+last[1]);
        weather.ghi[1]=direct+weather.dhi[1];
    }
    const energy::MonthShape standard(spec,1);
    double total=0.;
    for(int d=1;d<=days;++d)
        total+=energy::production(spec,1,nullptr,energy::Irradiance::Typical,d,&standard).kWh();
    return total;
}

void replay(Build b,int clockYear,bool dual)
{
    if(dual) { b.balconyUnit=0; b.balconyPanels=2; }
    const auto spec=b.spec();
    assert(bool(spec.balcony)==dual);
    const int days=Life::monthLength(clockYear,2);
    budget(spec,days);
    const double target=reference(spec,days)+(dual?reference(*spec.balcony,days):0.);
    Life home;
    home.begin(b,Policy::Direct,clockYear,2,1,0.);
    home.autoEvents=false;
    home.advance(b,Policy::Direct,(days-1)*24.);
    const double before=home.total.pv;
    home.advance(b,Policy::Direct,24.);
    assert(home.total.pv>before && home.month==3 && home.day==1 && home.hour==0.);
    check(home.total.pv,target);
    check(home.total.pv+home.total.gridIn,home.total.load+home.total.gridOut);
    std::printf("clock %d weather %d dual %d PV %.6f kWh\n",clockYear,
                b.localWeather.active(b.city)?b.localWeather.year:-1,int(dual),target);
}
}

int main(int argc,char** argv)
{
    weather::local::Radiation grid;
    const auto file=argc>1?std::filesystem::path(argv[1]):
        std::filesystem::path(__FILE__).parent_path()/"../Content/Weather/Germany-2021-25.dwd";
    std::ifstream in(file,std::ios::binary);
    if(in)
    {
        const std::vector<unsigned char> data((std::istreambuf_iterator<char>(in)),{});
        assert(weather::local::lookup(data.data(),data.size(),49.9,8.5,grid));
        assert(grid.cell==375579);
        check(grid.ghi[3][1],41.67);
        std::puts("DWD Rhein-Main 375579");
    }
    else
    {
        assert(argc==1);
        std::puts("Source-only test, using synthetic DWD totals.");
        grid.cell=375579;
        for(int y=0;y<5;++y) for(int m=0;m<12;++m)
        {
            grid.ghi[y][m]=60.+m+y;
            grid.dhi[y][m]=31.+y;
        }
    }
    Build roof{Site::Tile,0,0,2};
    roof.city=1012;
    roof.resetPose();
    for(bool spread:{false,true})
    {
        const weather::spread::Own scope(spread);
        for(int weatherYear:{-1,0,2024,2025})
        {
            roof.localWeather=weatherYear<0?weather::LocalClimate{}:
                weather::LocalClimate::from(grid,roof.city,49.9,8.5,weatherYear);
            assert(roof.localWeather.valid()==(weatherYear>=0));
            for(int year:{2024,2025}) for(bool dual:{false,true}) replay(roof,year,dual);
        }
    }
    std::puts("PASS: February DWD GHI/DHI, trial weights, two PV circuits and legacy calendar.");
}
