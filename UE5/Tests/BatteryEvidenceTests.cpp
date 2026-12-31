// Compare at room temperature. The public energy readings include mixed
// loads, not raw minute traces. Never tune the firmware reserve to hit Wh.
#include "../Source/Solarwerk/SolarStorageCycle.h"
#include <cassert>
#include <cstdio>
#include <iterator>

using namespace solar::storagecycle;
static_assert(std::size(batteryDefaults)==120);
static_assert(find("jupiterc")->delivered==.883);
static_assert(find("jupitercplus")->delivered==.85313);
static_assert(defaultsFor("sbmaxac").reservePct==5);
static_assert(defaultsFor("sxt500pro").reservePct==10); // 5% was the UPS preset
static_assert(defaultsFor("solmate3").reservePct==12);
static_assert(defaultsFor("luna5s0").reservePct==15);
static_assert(defaultsFor("luna7s1").reservePct!=15);
static_assert(defaultsFor("sf2400acplus").dcIn==2400); // 3200 W socket
static_assert(defaultsFor("sf2400ac4").dcIn==2400);
static_assert(defaultsFor("streamac5000x2").reservePct==defaultsFor("streamac5000").reservePct);
static_assert(defaultsFor("streamultrax").dcIn==1600);

int main()
{
    for(const auto& item:batteryDefaults)
    {
        assert(item.reservePct==-1 || (item.reservePct>=0 && item.reservePct<100));
        assert(item.dcIn>=0 && item.dcOut>=0);
        for(const auto& other:batteryDefaults)
            if(&other!=&item) assert(item.key!=other.key);
    }
    struct Sample { const char* key; double wh,watts,reported; Path path; };
    const Sample tests[]={
        {"sb3pro",2688,800,2217,Path::DirectPV},
        {"hb4020x",4020,800,3550,Path::DirectPV},
        {"hb1920ac",1920,800,1582,Path::AC},
        {"msa2",2240,250,2044,Path::AC},
        {"venusa",2120,800,1750,Path::DirectPV},
        {"venusd",2560,800,2280,Path::DirectPV},
        {"venuse3",5120,800,4483,Path::AC}
    };
    std::puts("id,output_W,reserve_pct,reference_Wh,simulated_Wh,difference_pct");
    for(const auto& test:tests)
    {
        Profile p;
        p.count=1;
        p.device[0]=find(test.key);
        assert(p.device[0]);
        p.path=test.path;
        p.share[0]=1.;
        p.reserveShare=.01*defaultsFor(test.key).reservePct;
        double stock=test.wh, delivered=0.;
        for(int minute=0;minute<2880;++minute)
        {
            auto step=dispatch(p,20.,.95,0.,test.watts,0.,test.watts);
            const double spare=stock-test.wh*std::max(step.floor,p.reserveShare);
            if(spare<=1.e-6) break;
            const double used=std::min(spare,step.dischargeW/(60.*step.outLeg));
            stock-=used;
            delivered+=used*step.outLeg;
        }
        assert(stock>=test.wh*p.reserveShare-1.e-6 && delivered<=test.wh-stock+1.e-6);
        std::printf("%s,%.0f,%.2f,%.0f,%.2f,%+.2f\n",test.key,test.watts,100.*stock/test.wh,
            test.reported,delivered,100.*(delivered/test.reported-1.));
        assert(delivered>0. && delivered<=test.wh);
        // Calibration regression only. Do not treat this as field validation.
        assert(std::abs(delivered/test.reported-1.)<.015);
    }
}
