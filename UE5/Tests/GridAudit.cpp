// Diagnostic executable. Redirect stdout to a CSV and stderr to the reconciliation log.
// Same fixture as GridChargingTests.cpp. No personal saves or metering files involved.
#include "../Source/Solarwerk/SolarGridCharging.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>

namespace gc=solar::gridcharge;
namespace gd=solar::gridcharge::detail;

int main(int argc,char** argv)
{
    solar::Build b{solar::Site::Flat,1,2,4};
    b.city=0;
    if(argc>1)
    {
        if(std::string_view(argv[1])!="--two-packs") return 2;
        b.pack=1;
        b.packs=2;
        assert(solar::stackLimit(b.unit,b.pack)>=b.packs && b.storage()==8064.);
    }
    b.resetPose();
    assert(b.systemOK());
    std::fprintf(stderr,"Nominal capacity %.0f Wh\n",b.storage());
    auto house=std::make_unique<solar::Life>();
    house->begin(b,solar::Policy::Self,2025,1,1,0.);
    house->autoEvents=false;
    const auto expected=gc::annual(b,*house);
    assert(expected.valid && expected.count==3);
    const auto spec=b.spec();
    const gd::System sys(spec,gc::device(b));
    const gc::Window window{};
    gd::Store stores[3]{};
    gc::Result totals[3]{};
    assert(!house->ev.cfg.enabled);
    const char* names[]={"pv","timer","smart"};
    int idx=0,date=0;
    std::puts("utc_index,start_local,strategy,price_eur_per_mwh,load_wh,solar_ac_wh,dc_excess_available_wh,"
        "outdoor_c,cell_charge_budget_wh,grid_charge_wh,pv_charge_wh,bought_wh,export_wh,output_wh,"
        "cell_added_wh,cell_drawn_wh,usable_soc_wh,solar_soc_wh,grid_soc_wh,soc_percent,cost_eur,"
        "gain_vs_pv_eur,battery_loss_wh,pv_taken_wh,dc_recovered_wh,dc_spill_wh");
    for(int m=0;m<12;++m)
    {
        const solar::energy::MonthShape shape(spec,m,true);
        for(int d=1;d<=solar::Life::monthLength(2025,m+1);++d,++date)
        {
            const auto profile=solar::energy::production(spec,m,nullptr,solar::energy::Irradiance::Typical,d,&shape);
            gd::Slot day[25]{};
            const int n=gd::slots(date);
            for(int i=0;i<n;++i)
            {
                const int h=gd::localHour(date,i);
                const auto& row=profile.h[h];
                day[i]={h,gd::cents[idx+i]*.00001,gd::demand(*house,h),row.pv,
                    spec.dcChargeW>0.?row.captureW:0.,profile.celsius[h]};
            }
            const auto trace=gd::replay(sys,day,n,window,stores,true);
            assert(std::abs(trace.saving-expected.dailySavings[date])<1.e-8);
            for(int i=0;i<n;++i,++idx)
            {
                const auto& t=day[i];
                const int offset=(date>88 || (date==88 && i>=2)) && (date<298 || (date==298 && i<3))?2:1;
                double base=0.;
                for(int j=0;j<3;++j)
                {
                    const auto& store=trace.end[j][i];
                    const double prior=totals[j].netStoredKWh*1000.;
                    totals[j].netStoredKWh=store.level()*.001;
                    const auto& f=trace.flow[j][i];
                    gd::book(totals[j],sys,t,f,0.);
                    const double cost=f.bought*.001*t.price;
                    if(!j) base=cost;
                    const double recovered=f.solar-t.solar;
                    const double loss=f.gridCharge+f.pvCharge-f.added+f.taken-f.output;
                    const double pct=(1.-(sys.cap-store.level())/spec.storageWh)*100.;
                    assert(std::abs(prior+f.added-f.taken-store.level())<1.e-7);
                    assert(std::abs(f.bought+f.solar-t.load-f.sold-loss-store.level()+prior)<1.e-7);
                    assert(store.level()>=-1.e-7 && store.level()<=sys.cap+1.e-7);
                    std::printf("%d,2025-%02d-%02dT%02d:00:00+0%d:00,%s,%.2f,%.8f,%.8f,%.8f,%.8f,%.8f,"
                        "%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.12f,%.12f,%.8f,%.8f,%.8f,%.8f\n",
                        idx,m+1,d,t.hour,offset,names[j],gd::cents[idx]*.01,t.load,t.solar,t.extra,t.outdoor,trace.quota[j][i],
                        f.gridCharge,f.pvCharge,f.bought,f.sold,f.output,f.added,f.taken,store.level(),store.sun,
                        store.grid,pct,cost,base-cost,loss,f.solar,recovered,t.extra-recovered);
                }
            }
        }
    }
    assert(idx==8760);
    for(int j=0;j<3;++j)
    {
        const auto& a=totals[j];
        const auto& e=expected.rows[j];
        assert(std::abs(a.costEuro-e.costEuro)<1.e-8 && std::abs(a.importKWh-e.importKWh)<1.e-8);
        assert(std::abs(a.gridChargeKWh-e.gridChargeKWh)<1.e-8 && std::abs(a.cycles-e.cycles)<1.e-8);
        assert(std::abs(a.pvKWh-e.pvKWh)<1.e-8 && std::abs(a.outputKWh-e.outputKWh)<1.e-8);
        std::fprintf(stderr,"%s matched annual() cost %.8f EUR, bought %.8f kWh, grid charging %.8f kWh, savings %.8f EUR\n",
            names[j],a.costEuro,a.importKWh,a.gridChargeKWh,e.savedEuro);
    }
    return std::ferror(stdout)?1:0;
}
