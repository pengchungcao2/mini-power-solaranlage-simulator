// Compare a single rooftop installation over one calendar year at two locations.
#include "../Source/Solarwerk/SolarLife.h"
#include <cassert>
#include <cstdio>
using namespace solar;
static void check(double a,double b){assert(std::abs(a-b)<1.e-7);}
struct CityReading { Life::Totals t; double endingWh, acKWh, availableDC, beforeLimit, maxError; };
CityReading runCity(int city){
    Build b{Site::Tile,0,4,4};
    b.city=city;b.roofAngle=30;b.headingDeg=0;b.resetPose();
    const auto spec=b.spec();
    assert(spec.count==4 && spec.watts==500 && spec.acLimitW==800. && spec.storageWh==5024.);
    assert(spec.dcInputW==5000. && spec.dcChargeW==2500. && !spec.shadows.active());
    for(int j=0;j<4;++j)assert(spec.inclination(j)==30 && spec.azimuth[j]==0);
    Life live;
    live.begin(b,Policy::Self,2027,1,1,0.);
    live.autoEvents=false;
    live.stored=0.;
    live.advance(b,Policy::Self,0.);
    assert(live.stored==0. && !live.ev.cfg.enabled);
    Life direct=live;
    direct.advance(b,Policy::Direct,365.*24.);
    for(int m=0;m<12;++m){
        const auto previous=live.total;
        live.advance(b,Policy::Self,weather::days[m]*24.);
        const auto& now=live.total;
        std::printf("month,%s,%d,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f\n",
            weather::ids[city],m+1,now.pv-previous.pv,now.used-previous.used,
            now.gridIn-previous.gridIn,now.gridOut-previous.gridOut,
            now.charge-previous.charge,now.discharge-previous.discharge,now.euro()-previous.euro());
    }
    assert(live.year==2028 && live.month==1 && live.day==1 && live.hour==0. && !live.incidents);
    const auto& t=live.total;
    // The meter includes the battery's own demand. Only the household's
    // avoided grid purchases count towards its annual saving.
    const double ownKWh=live.ownDrawWh*.001;
    check(t.load,3200.+ownKWh);check(t.used+t.gridIn,3200.+ownKWh);check(t.unmet,0.);
    check(t.pv+t.discharge,t.used+t.charge+t.gridOut);
    check((live.acceptedWh-live.withdrawnWh)*.001,live.stored*.001);
    assert(live.acceptedWh<=t.charge*1000. && live.withdrawnWh>=t.discharge*1000.);
    check(t.euro(),(t.used-ownKWh)*.3797);check(t.gridCost(),t.gridIn*.3797);
    check(t.euro()+t.gridCost(),3200.*.3797);
    double before=0.,after=0.,extra=0.,err=0.;
    for(int m=0;m<12;++m){
        energy::MonthShape shape(spec,m);
        for(int d=1;d<=weather::days[m];++d){
            energy::Raw raw;energy::Day uns;
            const auto official=energy::production(spec,m,&raw,energy::Irradiance::Typical,d,&shape);
            // The input is below 5 kW. An oversized inverter gives the
            // available power before the 800 W split, including yield loss.
            auto uncapped=spec;
            uncapped.acLimitW=spec.dcInputW;
            energy::meterDay(uns,uncapped,energy::Sky(city,m,d),raw.outputW[0]);
            for(int i=0;i<24;++i){
                const auto& actual=official.h[i];
                err=std::max(err,std::abs(uns.h[i].pv-actual.pv-actual.captureW));
                assert(actual.pv<=800.+1.e-7);
                before+=uns.h[i].pv;after+=actual.pv;extra+=actual.captureW;
            }
        }
    }
    check(energy::yieldFactor,.945);check(before,after+extra);check(err,0.);
    check(after*.001,direct.total.pv);assert(t.pv>=direct.total.pv && t.pv<=direct.total.pv+extra*.001+1.e-8);
    std::printf("%s city=%d lat=%.5f lon=%.5f AC=%.3f storage=%.3f DC=%.3f chargeLimit=%.3f initialWh=0 load=%.9f background=%.9f annualPV=%.9f householdUsed=%.9f gridImport=%.9f gridExport=%.9f charge=%.9f discharge=%.9f endingWh=%.9f savedEUR=%.9f billEUR=%.9f directAC=%.9f recoveredDC=%.9f potentialDC=%.9f beforeACLimit=%.9f ACRatio=%.10f maxHourlyACDCErrorWh=%.3g\n",weather::ids[city],city,weather::latitudes[city],weather::longitudes[city],spec.acLimitW,spec.storageWh,spec.dcInputW,spec.dcChargeW,t.load,live.backgroundKWh(),t.pv,t.used,t.gridIn,t.gridOut,t.charge,t.discharge,live.stored,t.euro(),t.gridCost(),direct.total.pv,t.pv-direct.total.pv,extra*.001,before*.001,after/before,err);
    return {t,live.stored,direct.total.pv,extra*.001,before*.001,err};
}
int main(){
    const auto berlin=runCity(1),munich=runCity(0);
    const auto &a=berlin.t,&b=munich.t;
    std::printf("Munich minus Berlin: annualPV=%.9f (%.5f%%) householdUsed=%.9f gridImport=%.9f gridExport=%.9f charge=%.9f discharge=%.9f savedEUR=%.9f billEUR=%.9f directAC=%.9f recoveredDC=%.9f\n",b.pv-a.pv,(b.pv/a.pv-1.)*100.,b.used-a.used,b.gridIn-a.gridIn,b.gridOut-a.gridOut,b.charge-a.charge,b.discharge-a.discharge,b.euro()-a.euro(),b.gridCost()-a.gridCost(),munich.acKWh-berlin.acKWh,(b.pv-munich.acKWh)-(a.pv-berlin.acKWh));
}
