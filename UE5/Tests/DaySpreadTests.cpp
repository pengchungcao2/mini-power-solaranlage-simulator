// Daily spread of single years on top of the five-year mean calendar.
//   clang++ -std=c++20 -O0 DaySpreadTests.cpp -o DaySpreadTests && ./DaySpreadTests
#include "../Source/Solarwerk/SolarEnergy.h"
#include <cassert>
#include <cstdio>
#include <memory>

using namespace solar;
namespace sp=solar::weather::spread;

namespace
{
double variation(const int (*day)[4],int from,int count)
{
    double mean=0.,square=0.;
    for(int i=0;i<count;++i) mean+=day[from+i][0];
    mean/=count;
    for(int i=0;i<count;++i) square+=(day[from+i][0]-mean)*(day[from+i][0]-mean);
    return mean>0.?std::sqrt(square/count)/mean:0.;
}
// One module facing south at 35 degrees, far below every limit.
double yieldKWh(int city,int month)
{
    energy::ArraySpec b;
    b.city=city; b.tilt=35; b.watts=450; b.count=1; b.acLimitW=5000.;
    const energy::MonthShape shape(b,month);
    double sum=0.;
    for(int d=1;d<=weather::days[month];++d)
        sum+=energy::production(b,month,nullptr,energy::Irradiance::Typical,d,&shape).kWh();
    return sum;
}
}

int main()
{
    // Off by default: the calendar itself is returned.
    assert(!sp::enabled());
    assert(&energy::record(0,5,10)==&weather::daily[0][energy::calendarIndex(5,10)]);

    const int cities[]={0,1,2,8,14,16,873,12,13};
    auto again=std::make_unique<sp::Year>();
    for(int city:cities)
    {
        const auto& year=sp::year(city);
        const auto& mean=weather::daily[city];
        sp::fill(*again,city);
        const double latitude=weather::sites[city].latitude;
        for(int m=0;m<12;++m)
        {
            const int from=sp::first[m],count=sp::first[m+1]-from;
            long global=0,diffuse=0,meanGlobal=0,meanDiffuse=0;
            double clear=0.;
            bool changed=false;
            for(int i=0;i<count;++i)
            {
                const auto& d=year.day[from+i];
                // Same year on every call, rain and temperature stay on their dates.
                for(int k=0;k<4;++k) assert(d[k]==again->day[from+i][k]);
                assert(d[2]==mean[from+i][2] && d[3]==mean[from+i][3]);
                assert(d[1]>=0 && d[1]<=d[0]);
                assert((d[0]>0)==(mean[from+i][0]>0));
                global+=d[0]; diffuse+=d[1]; meanGlobal+=mean[from+i][0]; meanDiffuse+=mean[from+i][1];
                clear+=sp::cloudless(latitude,from+i+1)/count;
                changed|=d[0]!=mean[from+i][0];
            }
            // Monthly irradiation is the calendar's, up to rounding to whole Wh/m² per day.
            assert(std::labs(global-meanGlobal)<=count && std::labs(diffuse-meanDiffuse)<=count);
            if(!changed) continue;
            for(int i=0;i<count;++i)
            {
                const auto sun=sp::outside(latitude,from+i+1);
                // No day is brighter than a cloudless one (the monthly fit moves it by a few percent).
                assert(year.day[from+i][0]<=1.06*clear*sun.wh+1.);
                // The order of the dates is kept.
                for(int j=0;j<count;++j)
                {
                    const auto other=sp::outside(latitude,from+j+1);
                    const double a=mean[from+i][0]/sun.wh,b=mean[from+j][0]/other.wh;
                    if(a>b+1e-9) assert(year.day[from+i][0]/sun.wh>=year.day[from+j][0]/other.wh-2e-3);
                }
            }
        }
    }
    // German sites: single years vary by 30-60 % within a month, the mean calendar by 11-32 %.
    for(int city:{0,1,2,873})
        for(int m=0;m<12;++m)
        {
            const int from=sp::first[m],count=sp::first[m+1]-from;
            const double before=variation(weather::daily[city],from,count),after=variation(sp::year(city).day,from,count);
            assert(after>before && after>.28 && after<.60);
        }
    // Madrid in July is cloudless nearly throughout: next to no spread to add.
    assert(variation(sp::year(14).day,sp::first[6],31)<.12);
    // Polar night keeps the calendar.
    for(int city=0;city<weather::cityCount;++city)
        if(weather::sites[city].latitude>69.)
        {
            const auto& year=sp::year(city);
            for(int d=335;d<365;++d) for(int k=0;k<4;++k) assert(year.day[d][k]==weather::daily[city][d][k]);
            break;
        }
    // The switch reaches the production path and restores itself.
    double mean[12],single[12],meanYear=0.,singleYear=0.;
    for(int m=0;m<12;++m) meanYear+=mean[m]=yieldKWh(873,m);
    {
        sp::Scope scope(true);
        assert(sp::enabled());
        assert(&energy::record(0,5,10)==&sp::year(0).day[energy::calendarIndex(5,10)]);
        for(int m=0;m<12;++m) singleYear+=single[m]=yieldKWh(873,m);
    }
    assert(!sp::enabled());
    // Without a limit in the way the energy of a month moves by a few percent only.
    for(int m=0;m<12;++m) assert(std::abs(single[m]/mean[m]-1.)<.05);
    assert(std::abs(singleYear/meanYear-1.)<.015);
    std::printf("PASS day spread. One 450 W module, 35 degrees south, cell of Rheine: %.1f kWh with the mean calendar, %.1f kWh with daily spread.\n",meanYear,singleYear);
    std::printf("month,mean_kWh,spread_kWh,mean_kWh_per_kWp\n");
    for(int m=0;m<12;++m) std::printf("%d,%.2f,%.2f,%.1f\n",m+1,mean[m],single[m],mean[m]/.45);
}
