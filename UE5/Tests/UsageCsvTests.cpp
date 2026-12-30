#include "../Source/Solarwerk/SolarUsageCsv.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <numeric>

namespace
{
using solar::usagecsv::parse;
bool near(double a,double b) { return std::abs(a-b)<1.e-6; }
double sum(const std::vector<double>& values) { return std::accumulate(values.begin(),values.end(),0.); }

// Independently specified transition dates from the EU's 2021/C 149/01.
// March 30 and October 26 are days 89 and 299, counting January 1 as day 1.
std::string series(int step,bool fixed=false,bool leap=false,bool utc=false)
{
    using namespace std::chrono;
    const auto jan=year{leap?2024:2025}/January/1;
    std::string csv=fixed?"Zeit;Verbrauch_kWh\n":utc?"timestamp_utc,household_load_Wh\n":
        "\xEF\xBB\xBFNetzbezug_kWh;Zeit;Haushaltsverbrauch_kWh;Kommentar\r\n";
    for(int t=0;t<(leap?366:365)*1440;t+=step)
    {
        const bool summer=t>=88*1440+120 && t<298*1440+120;
        const auto local=sys_days(jan)+minutes(t+(utc?-60:!fixed && summer?60:0));
        const auto date=floor<days>(local);
        const auto ymd=year_month_day(date);
        const int time=int(duration_cast<minutes>(local-date).count());
        char stamp[48];
        std::snprintf(stamp,sizeof stamp,"%04d-%02u-%02u %02d:%02d",int(ymd.year()),
                      unsigned(ymd.month()),unsigned(ymd.day()),time/60,time%60);
        if(fixed) csv+=std::string(stamp)+";1\n";
        else if(utc) csv+=std::string(stamp)+",500\n";
        else
        {
            csv+="0;"+std::string(stamp)+(summer?":00+02:00;":":00+01:00;");
            csv+=step==5?"0,05":"0.25";
            csv+=";\"extra;data\"\r\n";
        }
    }
    return csv;
}

void reject(const std::string& csv,int badLine=0)
{
    const auto r=parse(csv);
    assert(!r.valid && *r.error && r.hourlyWh.empty() && r.quarterWh.empty() && r.chronologicalWh.empty() && r.intervals.empty());
    if(badLine) assert(r.errorLine==badLine);
}

void power()
{
    for(int step:{1,10,20,60})
    {
        std::string csv=series(step,false,false,true);
        csv.replace(0,csv.find('\n'),"timestamp_utc,household_load_mean_W");
        const auto readings=parse(csv);
        assert(readings.valid && readings.sampleCount==525600/step && readings.intervalMinutes==step);
        assert(near(readings.totalKWh,4380.) && near(solar::usage::demandKWh(readings.intervals),4380.));
        for(double q:readings.quarterWh) assert(near(q,125.));
        if(step==10)
        {
            csv.replace(csv.find(",500\n"),4,",600");
            csv.replace(csv.find(",500\n"),4,",1200");
            const auto peak=parse(csv);
            assert(peak.valid && peak.intervals[1].watts==1200. && peak.intervals[1].minutes==10);
            assert(near(peak.quarterWh[0],200.) && near(peak.quarterWh[1],100.+500./6.));
            assert(near(peak.totalKWh,4380.+.8/6.));
        }
    }
    auto kw=series(60,false,false,true);
    kw.replace(0,kw.find('\n'),"timestamp_utc,Haushaltslast_Mittelwert_kW");
    for(size_t i=kw.find(",500");i!=std::string::npos;i=kw.find(",500",i+4)) kw.replace(i,4,",0.5");
    const auto german=parse(kw);
    assert(german.valid && near(german.totalKWh,4380.) && german.intervals.front().watts==500.);
    reject("timestamp_utc,household_load_mean_W,household_load_Wh\n",1);
    reject("timestamp_utc,grid_import_mean_W\n",1);
    reject("timestamp_utc,household_load_peak_kW\n",1);
    reject("timestamp_utc,household_load_W\n",1);
    std::puts("PASS: explicit mean W/kW, 1/10/20/60 min, split quarters, household channel only.");
}
}

int main(int argc,char** argv)
{
    power();
    const auto large=series(5);
    const auto a=parse(large);
    assert(large.size()>3000000 && a.valid && a.year==2025 && a.intervalMinutes==5 && a.sampleCount==105120);
    assert(a.quarterWh.size()==35040 && a.hourlyWh.size()==8760 && a.chronologicalWh.size()==8760);
    assert(near(a.totalKWh,5256.) && near(a.measuredKWh,5256.) && near(sum(a.quarterWh),5256000.));
    for(double wh:a.quarterWh) assert(near(wh,150.));
    for(double wh:a.chronologicalWh) assert(near(wh,600.));
    auto csv=series(15);
    const auto b=parse(csv);
    assert(b.valid && !b.fixedClock && b.intervalMinutes==15 && near(b.totalKWh,8760.));
    const auto dayWh=[&](int dayIndex)
    {
        const auto begin=b.hourlyWh.begin()+dayIndex*24;
        return std::accumulate(begin,begin+24,0.);
    };
    assert(near(dayWh(88),23000.) && near(dayWh(298),25000.));
    assert(b.hourlyWh[88*24+2]==0. && b.hourlyWh[298*24+2]==2000.);
    assert(near(solar::usage::demandKWh(b.intervals),b.totalKWh));
    int repeated=0;
    for(const auto& s:b.intervals)
    {
        assert(s.hour!=88*24+2 && s.watts==1000. && s.minutes==15);
        if(s.hour==298*24+2) ++repeated;
    }
    assert(repeated==8);
    const auto c=parse(series(30,false,false,true));
    assert(c.valid && c.intervalMinutes==30 && c.hourlyWh==b.hourlyWh && c.chronologicalWh==b.chronologicalWh);
    for(int step:{15,60})
    {
        const auto templateData=parse(series(step,true));
        assert(templateData.valid && templateData.fixedClock && near(templateData.totalKWh,8760*60/step));
    }
    const auto leap=parse(series(60,true,true));
    assert(leap.valid && leap.year==2024 && leap.quarterWh.size()==35136 && near(leap.measuredKWh,8784.));
    assert(near(leap.leapDayKWh,24.) && near(leap.totalKWh,8760.) && near(sum(leap.chronologicalWh),8760000.));
    assert(near(solar::usage::demandKWh(leap.intervals),leap.totalKWh));
    const auto leapUtc=parse(series(15,false,true,true));
    assert(leapUtc.valid && leapUtc.measuredKWh==17568. && leapUtc.leapDayKWh==48.);
    assert(leapUtc.intervals.size()==35040 && near(solar::usage::demandKWh(leapUtc.intervals),17520.));
    assert(leapUtc.hourlyWh[89*24+2]==0. && leapUtc.hourlyWh[299*24+2]==4000.);
    const auto first=csv.find("2025-01-01 00:15");
    const auto second=csv.find("2025-01-01 00:30");
    reject(std::string(csv).erase(first,second-first),4);
    reject(std::string(csv).replace(first,16,"2025-01-01 00:00"),3);
    reject(std::string(csv).replace(csv.find("2025-03-30 03:00"),16,"2025-03-30 02:00"));
    reject(std::string(csv).erase(csv.find("2025-10-26 02:00:00+02:00")+19,6));
    reject(std::string(csv).replace(csv.find("2025-10-26 02:00:00+01:00")+19,6,"+02:00"));
    reject(csv.substr(0,first+100));
    reject("");
    for(auto header:{"Netzbezug_kWh","Zählerstand_kWh","Hausverbrauch_W","Hausverbrauch_kWh_Gesamt","grid_import_Wh"})
        reject(std::string("Zeit;")+header+"\n2025-01-01T00:00Z;1\n",1);
    reject("Zeit;Hausverbrauch_kWh;Hausverbrauch_Wh\n",1);
    for(auto value:{"","-0,1","NaN","inf","0.1.1","1e-2","=1+2","3 kWh","0,1,"})
        reject(std::string("Zeit;Verbrauch_kWh\n2025-01-01 00:00;")+value+"\n",2);
    std::printf("PASS: %zu bytes, %d intervals, %zu quarters, %.3f kWh; Berlin %.0f/%.0f kWh, leap %.0f/%.0f kWh\n",
                large.size(),a.sampleCount,a.quarterWh.size(),a.totalKWh,dayWh(88)/1000.,dayWh(298)/1000.,
                leap.measuredKWh,leap.totalKWh);
    for(int i=1;i<argc;++i)
    {
        std::ifstream file(argv[i],std::ios::binary);
        assert(file);
        const std::string bytes{std::istreambuf_iterator<char>(file),{}};
        const auto test=parse(bytes);
        if(!test.valid) std::fprintf(stderr,"%s line %d\n",test.error,test.errorLine);
        assert(test.valid && near(sum(test.quarterWh),test.measuredKWh*1000.));
        assert(near(solar::usage::demandKWh(test.intervals),test.totalKWh));
        std::printf("PASS: %s (%d points, %d min, %.6f kWh)\n",argv[i],test.sampleCount,test.intervalMinutes,test.totalKWh);
    }
}
