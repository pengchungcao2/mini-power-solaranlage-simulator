#include "../Source/Solarwerk/SolarLife.h"
#include <cassert>
#include <chrono>
#include <cstdio>

namespace
{
using namespace solar;
using Sky=energy::Irradiance;

void near(double actual,double expected,double tolerance=1.e-7)
{
    if(std::abs(actual-expected)>tolerance)
        std::fprintf(stderr,"expected %.13g, got %.13g\n",expected,actual);
    assert(std::abs(actual-expected)<=tolerance);
}

void sunlight()
{
    Build roof{Site::Tile,0,0,2};
    roof.resetPose();
    const auto spec=roof.spec();
    int observed=0;
    for(int m:{1,4,6,9,12})
    for(auto sky:{Sky::Typical,Sky::Sunny,Sky::Rain,Sky::Snow})
    {
        Life house;
        house.begin(roof,Policy::Direct,2027,m,15,0.);
        assert(house.setWeatherTest(sky));
        const double cover=1.-house.snowLoss();
        energy::MinuteDay solar;
        const auto day=energy::production(spec,m-1,nullptr,sky,15,nullptr,&solar);
        for(int i=0;i<1440;++i)
        {
            const double before=house.total.pv;
            house.advance(roof,Policy::Direct,1./60.);
            const double watts=(house.total.pv-before)*60000.;
            near(watts,solar[i].pv*cover,1.e-6);
            assert(watts>=0. && watts<=spec.acLimitW+1.e-7);
            if(i%60 && std::abs(solar[i].pv-solar[i-1].pv)>.01) ++observed;
        }
        near(house.total.pv,day.kWh()*cover);
        assert(house.day==16 && house.hour==0.);
    }
    assert(observed>1000);
    std::printf("PASS 28,800 minute readings including sunrise, sunset and manual weather; %d changing intervals.\n",observed);
}

void schedules()
{
    Build b{Site::Tile,0,0,2};
    b.resetPose();
    Life h;
    h.begin(b,Policy::Direct,2027,6,15,0.);
    for(int i=0;i<h.installed;++i) h.setMode(i,-1);
    h.apps[0].start=h.apps[0].end=11;
    h.apps[0].startMinute=17;
    h.apps[0].endMinute=18;
    assert(h.setWatts(0,2000));
    auto idle=h;
    h.setMode(0,0);
    h.advance(b,Policy::Direct,11.+17./60.);
    idle.advance(b,Policy::Direct,11.+17./60.);
    near(h.total.load,idle.total.load);
    near(h.load-idle.load,2000.);
    const double extra=std::max(0.,h.pv-idle.load);
    assert(extra>0. && extra<2000.);
    auto later=h;
    later.advance(b,Policy::Direct,24.);
    h.advance(b,Policy::Direct,1./60.);
    idle.advance(b,Policy::Direct,1./60.);
    near(h.total.load-idle.total.load,2000./60000.);
    near(h.total.used-idle.total.used,extra/60000.);
    near(h.total.gridIn-idle.total.gridIn,(2000.-extra)/60000.);
    near(h.pv,idle.pv);
    near(h.load,idle.load);
    std::puts("PASS one-minute appliance and copy isolation.");
}

void continuity(bool balcony,bool fine)
{
    loadseconds::setEnabled(fine);
    Build b{Site::Tile,1,2,4};
    b.resetPose();
    if(balcony) { b.balconyUnit=3; b.balconyPanels=2; b.sharedStore=1; }
    Life a;
    a.begin(b,Policy::Self,2028,2,28,2.25);
    auto c=a;
    a.advance(b,Policy::Self,72.);
    for(int i=0;i<72*60;++i) c.advance(b,Policy::Self,1./60.);
    assert(a.month==3 && a.day==2 && a.hour==2.25 && c.hour==a.hour);
    assert(a.total.charge>0. && a.total.discharge>0.);
    near(a.total.pv,c.total.pv);
    near(a.total.load,c.total.load);
    near(a.total.used,c.total.used);
    near(a.total.gridIn,c.total.gridIn);
    near(a.total.gridOut,c.total.gridOut);
    near(a.total.charge,c.total.charge);
    near(a.total.discharge,c.total.discharge);
    near(a.stored,c.stored);
    near(a.total.pv+a.total.discharge+a.total.gridIn,a.total.load+a.total.gridOut+a.total.charge);
    std::printf("PASS 3-day jump vs 4,320 minutes, leap day. Balcony %d, power levels %d.\n",int(balcony),int(fine));
}

void speed(bool fine)
{
    loadseconds::setEnabled(fine);
    Build b{Site::Tile,1,2,4};
    b.resetPose();
    Life home;
    home.begin(b,Policy::Self,2027,1,1,0.);
    const auto start=std::chrono::steady_clock::now();
    home.advance(b,Policy::Self,365.*24.);
    const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    assert(home.year==2028 && home.month==1 && home.day==1 && home.hour==0.);
    near(home.total.pv+home.total.discharge+home.total.gridIn,home.total.load+home.total.gridOut+home.total.charge);
    std::printf("PASS full year %.1f ms, PV %.4f kWh, used %.4f kWh, power levels %d.\n",ms,home.total.pv,home.total.used,int(fine));
}
}

int main()
{
    sunlight();
    schedules();
    for(bool fine:{false,true})
    {
        continuity(false,fine);
        continuity(true,fine);
        speed(fine);
    }
}
