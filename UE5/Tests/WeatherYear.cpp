// One household year with the five-year mean calendar and with the daily
// spread of single years. Prints the table of research/spec/weather-year.md.
//   clang++ -std=c++20 -O1 WeatherYear.cpp -o WeatherYear && ./WeatherYear
#include "../Source/Solarwerk/SolarLife.h"
#include <cstdio>
#include <memory>

namespace
{
using namespace solar;
struct Result { double pv,used,gridIn,gridOut,charge,discharge,euro; int full,empty,spill; double month[12]; };
Result run(int city,Site site,int unit,int count,bool spread,bool fine)
{
    weather::spread::Scope year(spread);
    loadseconds::setEnabled(fine);
    Build b{site,0,unit,count};
    b.city=city;
    b.resetPose();
    auto sim=std::make_unique<Life>();
    sim->begin(b,Policy::Self,2027,1,1,0.);
    sim->autoEvents=false;
    sim->stored=.1*b.storage();
    Result r{};
    const double capacity=b.storage();
    for(int d=0;d<365;++d)
    {
        const int m=sim->month-1;
        const double pvBefore=sim->total.pv,outBefore=sim->total.gridOut;
        double top=0.,low=1e18;
        for(int h=0;h<24;++h)
        {
            sim->advance(b,Policy::Self,1.);
            top=std::max(top,sim->stored);
            low=std::min(low,sim->stored);
        }
        r.month[m]+=sim->total.pv-pvBefore;
        if(capacity>0. && top>=.98*capacity) ++r.full;
        if(capacity>0. && top<.5*capacity) ++r.empty;
        if(sim->total.gridOut-outBefore>.2) ++r.spill;
    }
    const auto& t=sim->total;
    r.pv=t.pv; r.used=t.used; r.gridIn=t.gridIn; r.gridOut=t.gridOut; r.charge=t.charge; r.discharge=t.discharge; r.euro=t.euro();
    loadseconds::setEnabled(false);
    return r;
}
void pair(const char* name,int city,Site site,int unit,int count,bool fine)
{
    const auto a=run(city,site,unit,count,false,fine),b=run(city,site,unit,count,true,fine);
    std::printf("%s,%s,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.2f,%.2f,%d,%d,%d,%d,%d,%d\n",name,fine?"levels":"plain",
        a.pv,b.pv,a.used,b.used,a.gridOut,b.gridOut,a.euro,b.euro,a.full,b.full,a.empty,b.empty,a.spill,b.spill);
}
}
int main(int argc,char** argv)
{
    using namespace solar;
    const int city=argc>1?std::atoi(argv[1]):0;
    std::puts("system,load,pv_mean_kWh,pv_spread_kWh,used_mean_kWh,used_spread_kWh,feed_mean_kWh,feed_spread_kWh,"
              "eur_mean,eur_spread,full_days_mean,full_days_spread,under_half_days_mean,under_half_days_spread,feed_days_mean,feed_days_spread");
    for(const bool fine:{false,true})
    {
        pair("balcony 2 modules",city,Site::Balcony,1,2,fine);
        pair("balcony 2 modules + Solarbank 3 Pro",city,Site::Balcony,2,2,fine);
        pair("balcony 2 modules + SolarFlow 800 Pro 2",city,Site::Balcony,3,2,fine);
        pair("garden 4 modules + Solarbank 3 Pro",city,Site::Garden,2,4,fine);
        pair("flat roof 4 modules + Solarbank 4 Pro",city,Site::Flat,4,4,fine);
    }
    // Monthly generation in both kinds of year, balcony with two modules.
    const auto a=run(city,Site::Balcony,1,2,false,false),b=run(city,Site::Balcony,1,2,true,false);
    std::puts("month,pv_mean_kWh,pv_spread_kWh");
    for(int m=0;m<12;++m) std::printf("%d,%.2f,%.2f\n",m+1,a.month[m],b.month[m]);
}
