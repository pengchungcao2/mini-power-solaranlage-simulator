#include "../Source/Solarwerk/SolarTariffPlan.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

// Checks the tariff table and the three charging strategies against the
// hourly sheet in research/spec/tariff (single Solarbank 3 Pro, no modules,
// 3200 kWh a year). Run from UE5/Tests.
namespace tf=solar::tariff;
namespace gd=solar::gridcharge::detail;
namespace
{
struct Sheet
{
    std::vector<double> load,price[4],charge[4],output[4],usable[4];
    std::vector<int> hour,day;
};
double number(const std::string& cell)
{
    std::string copy=cell;
    for(char& c:copy) if(c==',') c='.';
    return std::strtod(copy.c_str(),nullptr);
}
Sheet read()
{
    std::ifstream file("../../research/spec/tariff/Pro3-NoPV-2025-Hourly-8760.csv");
    assert(file.good());
    std::string line;
    std::getline(file,line);
    Sheet s;
    constexpr int first[4]={2,11,20,29};
    constexpr int monthDays[12]={31,28,31,30,31,30,31,31,30,31,30,31};
    while(std::getline(file,line))
    {
        std::vector<std::string> cells;
        std::stringstream row(line);
        for(std::string cell;std::getline(row,cell,';');) cells.push_back(cell);
        assert(cells.size()>=38);
        const int month=std::atoi(cells[0].substr(5,2).c_str()),date=std::atoi(cells[0].substr(8,2).c_str());
        int day=date-1;
        for(int m=1;m<month;++m) day+=monthDays[m-1];
        s.day.push_back(day);
        s.hour.push_back(std::atoi(cells[0].substr(11,2).c_str()));
        s.load.push_back(number(cells[1])*1000.);
        for(int p=0;p<4;++p)
        {
            s.price[p].push_back(number(cells[first[p]])*.01);
            s.charge[p].push_back(number(cells[first[p]+1]));
            s.output[p].push_back(number(cells[first[p]+2]));
            s.usable[p].push_back(number(cells[first[p]+4]));
        }
    }
    assert(s.load.size()==8760);
    return s;
}
// The unit of the sheet: 2688 Wh, 800 W to the house, 1200 W from the grid.
solar::energy::ArraySpec pro3()
{
    solar::energy::ArraySpec spec;
    spec.storage.device[0]=solar::storagecycle::find("sb3pro");
    spec.storage.share[0]=1.;
    spec.storage.count=1;
    spec.storage.column=1;
    // Historical simulation with no panels. The sheet uses the dedicated
    // AC-in/AC-out curve, not the current hybrid PV inverter discharge curve.
    spec.storage.path=solar::storagecycle::Path::AC;
    spec.storage.thermal=true;
    spec.storageWh=2688.;
    spec.acLimitW=800.;
    spec.batteryLimitW=800.;
    spec.batteryLeg=.91;
    return spec;
}
}

int main()
{
    const auto sheet=read();
    // 1. The generated table is the sheet, to a thousandth of a cent, and the
    //    calendar of the grid comparison walks the same hours.
    int index=0;
    for(int d=0;d<365;++d)
        for(int i=0;i<gd::slots(d);++i,++index)
        {
            assert(sheet.day[index]==d && sheet.hour[index]==gd::localHour(d,i));
            for(int p=0;p<4;++p)
                assert(std::abs(tf::price(tf::Plan(p),index)-sheet.price[p][index])<=5.1e-6);
        }
    assert(index==8760);
    assert(tf::modul3(tf::Plan::AwattarModul3) && !tf::modul3(tf::Plan::Rheine) &&
           tf::plain(tf::Plan::RheineModul3)==tf::Plan::Rheine);

    // 2. Reference household of the sheet under each tariff.
    constexpr double reference[4][2]={{867.374051,43.862316},{1022.450332,35.645447},
                                      {883.074096,68.140924},{1045.098968,64.509470}};
    constexpr double charged[4]={529.4210,470.7100,728.6109,677.7395};
    const auto spec=pro3();
    const gd::System sys(spec,{true,1200.});
    assert(std::abs(sys.cap-2419.2)<1.e-6 && sys.outW==800.);
    // Confirm the fixture from changes in usable kWh, not from its annual
    // savings. Use the best observed leg in each band to exclude cold derating.
    // The sheet rounds to 9 digits, so skip events smaller than 10 Wh.
    double inlet=0.,high=0.,low=0.;
    for(int p=0;p<4;++p)
        for(int i=1;i<8760;++i)
        {
            const double delta=sheet.usable[p][i]-sheet.usable[p][i-1];
            const double in=sheet.charge[p][i],out=sheet.output[p][i];
            if(in>.01 && !out && delta>0.) inlet=std::max(inlet,delta/in);
            if(out>.01 && !in && delta<0.)
            {
                if(sheet.load[i]>=500.) high=std::max(high,out/-delta);
                if(sheet.load[i]<=400.) low=std::max(low,out/-delta);
            }
        }
    assert(std::abs(inlet*high-spec.storage.device[0]->ac)<1.e-6);
    assert(std::abs(inlet*low-spec.storage.device[0]->low)<1.e-6);
    double worst=0.;
    // Outdoor temperature of the game's climate year for its first city,
    // which is what the sheet was calculated with.
    const int city=std::getenv("CITY")?std::atoi(std::getenv("CITY")):0;
    std::vector<double> outdoor,expected;
    {
        auto site=spec;
        site.city=city;
        for(int m=0,d=0;m<12;++m)
        {
            const solar::energy::MonthShape shape(site,m,true);
            const auto usual=solar::energy::production(site,m);
            for(int date=1;date<=solar::Life::monthLength(2025,m+1);++date,++d)
            {
                const auto profile=solar::energy::production(site,m,nullptr,solar::energy::Irradiance::Typical,date,&shape);
                for(int i=0;i<gd::slots(d);++i)
                {
                    outdoor.push_back(profile.celsius[gd::localHour(d,i)]);
                    expected.push_back(std::getenv("EXACT")?outdoor.back():usual.celsius[gd::localHour(d,i)]);
                }
            }
        }
        assert(outdoor.size()==8760);
    }
    for(int p=0;p<4;++p)
    {
        auto in=std::make_unique<tf::Input>();
        for(int i=0;i<8760;++i)
        {
            in->slots[i]={sheet.hour[i],tf::price(tf::Plan(p),i),sheet.load[i],0.,0.,outdoor[i]};
            in->dayIndex[i]=short(sheet.day[i]);
            in->expected[i]=expected[i];
        }
        tf::forecast(*in,tf::Plan(p));
        tf::Row rows[3];
        for(int s=0;s<3;++s) tf::run(sys,*in,tf::Strategy(s),{0,5},rows[s]);
        const auto& base=rows[0].energy;
        const auto& smart=rows[2].energy;
        // No modules: the unit stays empty without grid charging.
        assert(std::abs(base.loadKWh-3200.)<1.e-3 && base.gridChargeKWh==0. && base.outputKWh==0.);
        assert(std::abs(base.costEuro-reference[p][0])<.02);
        for(const auto& r:rows)
        {
            const auto& e=r.energy;
            assert(std::abs(e.importKWh-(e.loadKWh+e.lossKWh+e.netStoredKWh))<1.e-6);
            assert(std::abs(e.gridChargeKWh-(e.outputKWh+e.lossKWh+e.netStoredKWh))<1.e-6);
            assert(e.lossKWh>=0. && r.socMin>=-1.e-9 && r.socMax<=sys.cap/2688.+1.e-9);
        }
        const double saved=base.costEuro-smart.costEuro;
        const double fixed=base.costEuro-rows[1].energy.costEuro;
        const double off=saved/reference[p][1]-1.;
        worst=std::max(worst,std::abs(off));
        // Dynamic price alone: within one percent of the sheet. With the
        // time-variable grid fee the unit charges on cold nights, where the
        // sheet planned with temperature forecasts that are not in the
        // repository; the plan here expects the usual temperature of the month.
        if(!std::getenv("CITY")) assert(std::abs(off)<(tf::modul3(tf::Plan(p))?.05:.01));
        std::printf("%-18s without %.2f  window %+.2f  smart %+.2f (sheet %.2f, %+.2f %%)  charged %.1f kWh (sheet %.1f)  cycles %.1f  days %d  SOC %.0f-%.0f %%\n",
            tf::planNames[p],base.costEuro,fixed,saved,reference[p][1],off*100.,smart.gridChargeKWh,charged[p],
            smart.cycles,rows[2].chargeDays,rows[2].socMin*100.,rows[2].socMax*100.);
        // The plan must never cost more than leaving the unit idle.
        assert(saved>0.);
    }
    std::printf("largest difference to the sheet %.2f %%\n",worst*100.);

    // 3. A real system and household of the game, all four plans.
    solar::Build b{solar::Site::Flat,1,2,4};
    b.city=0;
    b.resetPose();
    auto home=std::make_unique<solar::Life>();
    home->begin(b,solar::Policy::Self,2025,1,1,0.);
    home->autoEvents=false;
    const double stored=home->stored;
    for(int p=0;p<4;++p)
    {
        const auto year=tf::annual(b,*home,tf::Plan(p));
        assert(year.valid && year.supported && year.floor>=.1-1.e-9 && year.floor<.2);
        const auto& rows=year.rows;
        assert(rows[0].energy.gridChargeKWh==0. && rows[0].energy.savedEuro==0.);
        for(const auto& r:rows)
        {
            const auto& e=r.energy;
            assert(std::abs(e.loadKWh-rows[0].energy.loadKWh)<1.e-6);
            assert(std::abs(e.importKWh+e.pvKWh-(e.loadKWh+e.exportKWh+e.lossKWh+e.netStoredKWh))<1.e-6);
            assert(std::abs(e.savedEuro-(rows[0].energy.costEuro-e.costEuro))<1.e-9);
            assert(r.socMin>=-1.e-9 && r.socMax<=1.-year.floor+1.e-9 && r.socMean>=r.socMin && r.socMean<=r.socMax);
        }
        assert(rows[2].energy.gridChargeKWh>0. && rows[2].energy.savedEuro>0.);
        std::printf("%-18s with modules: cost %.2f  window %+.2f  smart %+.2f  grid charge %.1f kWh  cycles %.1f (+%.1f)  SOC mean %.0f %%\n",
            tf::planNames[p],rows[0].energy.costEuro,rows[1].energy.savedEuro,rows[2].energy.savedEuro,
            rows[2].energy.gridChargeKWh,rows[2].energy.cycles,rows[2].energy.extraCycles,rows[2].socMean*100.);
    }
    // With modules the reference sheet found 2.04 (Rheine) and 11.54 euro
    // (Rheine + Modul 3) for grid charging on top of solar storage. Its solar
    // forecast is not in the repository; the plan here expects the usual
    // output of the month, so only the order of magnitude is compared.
    {
        const double rheine=tf::annual(b,*home,tf::Plan::Rheine).rows[2].energy.savedEuro;
        const double flexible=tf::annual(b,*home,tf::Plan::RheineModul3).rows[2].energy.savedEuro;
        assert(rheine>1. && rheine<4. && flexible>8. && flexible<20. && flexible>rheine);
    }
    // Standby beside the bill: 9.5 W at the grid and 3.31 W from the battery
    // in every hour without charging or discharging. The replay itself is untouched.
    {
        const auto plain=tf::annual(b,*home,tf::Plan::Awattar);
        const auto rest=tf::annual(b,*home,tf::Plan::Awattar,{},tf::Idle{9.5,3.31});
        for(int s=0;s<3;++s)
        {
            const auto& r=rest.rows[s];
            assert(plain.rows[s].idleHours==0. && plain.rows[s].idleEuro==0.);
            assert(r.energy.costEuro==plain.rows[s].energy.costEuro && r.energy.cycles==plain.rows[s].energy.cycles);
            assert(r.idleHours>1000. && r.idleHours<8760.);
            // Every idle hour draws 9.5 W at the grid; the battery's 3.31 W move there when it is empty.
            assert(std::abs(r.idleGridKWh+r.idleBatteryKWh-r.idleHours*.01281)<1.e-6);
            assert(r.idleGridKWh>=r.idleHours*.0095-1.e-9 && r.idleBatteryKWh<=r.idleHours*.00331+1.e-9);
            assert(r.idleEuro>.15*(r.idleGridKWh+r.idleBatteryKWh) && r.idleEuro<.45*(r.idleGridKWh+r.idleBatteryKWh));
            std::printf("standby, strategy %d: %.0f h, grid %.1f kWh, battery %.1f kWh, %.2f euro\n",
                s,r.idleHours,r.idleGridKWh,r.idleBatteryKWh,r.idleEuro);
        }
        // Planned charging keeps the unit busier than solar alone.
        assert(rest.rows[2].idleHours<=rest.rows[0].idleHours);
    }
    assert(home->day==1 && home->hour==0. && home->stored==stored);
    // A bare inverter has nothing to plan, and no standby either.
    assert(tf::annual(solar::Build{solar::Site::Flat,1,1,4},*home,tf::Plan::Awattar,{},tf::Idle{9.5,3.31}).rows[0].idleHours==0.);
    const solar::Build bare{solar::Site::Flat,1,1,4};
    const auto none=tf::annual(bare,*home,tf::Plan::Awattar);
    assert(none.valid && !none.supported && none.rows[2].energy.gridChargeKWh==0. &&
           none.rows[2].energy.costEuro==none.rows[0].energy.costEuro);
    assert(!tf::annual(b,*home,tf::Plan::Rheine,{12,12}).valid);

    // 4. Both kinds of weather year on one thread, as the comparison shows
    // them side by side. Without modules the household buys the same in
    // both. The single year keeps the monthly irradiation, so the yield
    // moves only where a limit cuts a clear day, and less of it stays in
    // the house: clear days overflow, dull days fall short.
    {
        namespace ws=solar::weather::spread;
        const bool program=ws::enabled();
        tf::Year kinds[2];
        for(int k=0;k<2;++k)
        {
            const ws::Own own(k==1);
            assert(ws::enabled()==(k==1));
            kinds[k]=tf::annual(b,*home,tf::Plan::Awattar);
        }
        assert(ws::enabled()==program && ws::ownChoice<0);
        for(const auto& y:kinds) assert(y.valid && y.gridOnlyEuro>y.rows[0].energy.costEuro);
        assert(std::abs(kinds[0].gridOnlyEuro-kinds[1].gridOnlyEuro)<1.e-9);
        const auto& mean=kinds[0].rows[0].energy;
        const auto& single=kinds[1].rows[0].energy;
        assert(std::abs(mean.loadKWh-single.loadKWh)<1.e-6 && mean.pvKWh>0.);
        assert(single.pvKWh!=mean.pvKWh && std::abs(single.pvKWh/mean.pvKWh-1.)<.08);
        assert(single.pvKWh-single.exportKWh<mean.pvKWh-mean.exportKWh && single.importKWh>mean.importKWh);
        std::printf("weather years, solar only: yield %.1f / %.1f kWh, own use %.1f / %.1f kWh, purchase %.1f / %.1f kWh, saving %.2f / %.2f euro\n",
            mean.pvKWh,single.pvKWh,mean.pvKWh-mean.exportKWh,single.pvKWh-single.exportKWh,mean.importKWh,single.importKWh,
            kinds[0].gridOnlyEuro-mean.costEuro,kinds[1].gridOnlyEuro-single.costEuro);
    }
    std::puts("PASS: tariff table and charging strategies");
}
