#include "../Source/Solarwerk/SolarTestBench.h"
#include "../Source/Solarwerk/SolarGridCharging.h"
#include <cmath>
#include <cstdio>
#include <memory>

namespace
{
using namespace solar;
int failures=0;
void check(const char* item,double measured,double expected)
{
    const bool pass=std::abs(measured-expected)<1.e-6;
    std::printf("%s %s %.8g (expected %.8g)\n",pass?"OK":"FAIL",item,measured,expected);
    if(!pass) ++failures;
}

void minute(int limit)
{
    powercontrol::set(0,limit,false);
    Build b;
    b.unit=7;
    auto life=std::make_unique<Life>();
    life->begin(b,Policy::Self,2027,7,10,0.);
    // A cycling refrigerator and steady load. Even the lowest power level
    // exceeds 200 W, so testing only the average cannot hide a bypass.
    life->installed=2;
    life->apps[0].kind=0;
    life->apps[0].watts=100;
    life->apps[1].kind=1;
    life->apps[1].watts=1000;
    life->apps[0].mode=life->apps[1].mode=1;
    life->stored=1200.;
    life->advance(b,Policy::Self,1./60.);
    check("non-steady demand",life->spread().steady(),false);
    check("night PV W",life->pv,0.);
    if(limit)
    {
        check("power slider W",life->discharge,limit);
        check("minute ledger Wh",life->total.discharge*1000.,limit/60.);
    }
    else check("unrestricted control >200 W",life->discharge>200.,true);
}

void charge(const Build& b,const char* key,double dcW)
{
    const auto spec=b.spec();
    check(key,spec.dcChargeW,dcW);
    // Room temperature, no pack extensions and enough DC surplus. Run
    // dispatch itself as well as checking the catalogue-derived ceiling.
    const auto point=storagecycle::dispatch(spec.storage,25.,spec.batteryLeg,
        spec.dcChargeW,spec.busLimitW(),3500.,0.);
    check("DC accepted W",point.chargeW,dcW);
}

void backup(const Build& b,const char* key,double watts)
{
    auto life=std::make_unique<Life>();
    life->begin(b,Policy::Self,2027,7,10,0.);
    check(key,life->ratedBackupW(),watts);
    check("grid feed remains 800 W",life->gridBatteryW(),800.);
}
}

int main()
{
    loadseconds::setEnabled(true);
    minute(200);
    minute(0);
    loadseconds::setEnabled(false);
    Build ultra;
    ultra.unit=7;
    backup(ultra,"STREAM Ultra backup W",1200.);
    auto bench=std::make_unique<TestBench>();
    auto home=std::make_unique<Life>();
    Career profile;
    profile.restoreEquipment((1<<Career::brandPass)|(1<<Career::hallPass),-1);
    bench->setLabPasses(profile);
    bench->open(Build{},Policy::Self,*home,true,0,2,0,1);
    for(const char* key:{"sb2ac","sb2pro","venusa","venusd"})
    {
        bench->filterChoices({key});
        const auto& b=bench->setup(1);
        check(key,b.labModel()==&labModels[labIndex(key)],true);
        const std::string_view id=key;
        if(id=="sb2pro") backup(b,"SB2 Pro backup W",1000.);
        else charge(b,key,id=="sb2ac"?1000.:id=="venusa"?1800.:2500.);
    }
    return failures?1:0;
}
