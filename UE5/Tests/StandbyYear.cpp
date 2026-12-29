// One household year per storage, with and without the storage's own draw.
// Prints the table used in research/spec/standby-filled.md.
//   clang++ -std=c++20 -O1 StandbyYear.cpp -o StandbyYear && ./StandbyYear
#include "../Source/Solarwerk/SolarLife.h"
#include <cstdio>
#include <memory>

namespace
{
using namespace solar;
struct Year { double importKWh,dischargeKWh,ownKWh,euro,awakeW,restW; bool ok; double leg[4]{}; };
Year run(int unit,int acStore,int pack,int packs,bool own)
{
    storagecycle::setOwnDrawEnabled(own);
    // Munich, default household of 3200 kWh, four panels on the flat roof.
    Build b{Site::Flat,1,acStore>=0?1:unit,4};
    b.city=0;
    if(acStore>=0) b.acStore=acStore;
    if(packs>0) { b.pack=pack; b.packs=packs; }
    b.resetPose();
    if(b.storage()<=0.) return {};
    auto sim=std::make_unique<Life>();
    sim->begin(b,Policy::Self,2027,1,1,0.);
    sim->autoEvents=false;
    sim->stored=.1*b.storage();
    sim->advance(b,Policy::Self,365.*24.);
    const auto& t=sim->total;
    const auto& p=b.spec().storage;
    Year y{t.gridIn,t.discharge,sim->ownDrawWh*.001,t.euro(),p.awakeW,p.restW,true};
    const double watts[]={50.,100.,200.,800.};
    for(int i=0;i<4;++i) y.leg[i]=100.*storagecycle::outputLeg(p,watts[i],b.spec().batteryLeg);
    return y;
}
void row(const char* id,const char* name,int unit,int acStore=-1,int pack=-1,int packs=0)
{
    const auto with=run(unit,acStore,pack,packs,true),without=run(unit,acStore,pack,packs,false);
    if(!with.ok || !without.ok) { std::printf("%s,%s,no storage in this build\n",id,name); return; }
    const double idle=with.ownKWh;
    std::printf("%s,%s,%.2f,%.2f,%.1f,%.1f,%.1f,%.1f,%.1f,%.2f,%.2f,%.1f,%.1f,%.1f,%.1f\n",id,name,with.awakeW,with.restW,
        with.dischargeKWh,idle,100.*idle/std::max(1.,with.dischargeKWh),
        without.importKWh,with.importKWh,with.importKWh-without.importKWh,without.euro-with.euro,
        with.leg[0],with.leg[1],with.leg[2],with.leg[3]);
}
}
int main()
{
    std::puts("id,name,awake_W,rest_W,discharge_kWh,idle_kWh,idle_share_of_discharge_pct,"
              "import_without_kWh,import_with_kWh,extra_import_kWh,cost_EUR,out_50W_pct,out_100W_pct,out_200W_pct,out_800W_pct");
    row("sb3pro","Anker SOLIX Solarbank 3 E2700 Pro",2);
    row("sb3pro+bp2700","Anker SOLIX Solarbank 3 E2700 Pro + BP2700",2,-1,1,1);
    row("sf800pro2","Zendure SolarFlow 800 Pro 2",3);
    row("sb4pro","Anker SOLIX Solarbank 4 E5000 Pro",4);
    row("hb4020x","Hoymiles HiBattery 4020 X",5);
    row("hb4020ac","Hoymiles HiBattery 4020 AC",6);
    row("streamultra","EcoFlow STREAM Ultra",7);
    row("stream5000","EcoFlow STREAM 5000",16);
    row("sxt500","SunEnergyXT 500",22);
    row("sf2400pro","Zendure SolarFlow 2400 Pro",23);
    row("sxt500pro","SunEnergyXT 500 PRO",24);
    row("sbmax","Anker SOLIX Solarbank MAX",30);
    row("streamac5000","EcoFlow STREAM AC 5000",1,0);
    row("sf2400ac","Zendure SolarFlow 2400 AC + AB3000X",1,1);
    row("sf2400acplus","Zendure SolarFlow 2400 AC+",1,2);
    row("sbmaxac","Anker SOLIX Solarbank Max AC",1,3);
    row("hit10+10kWh","Hoymiles HIT-10L-G3 + 10 kWh",12);
    row("mb0+luna14","Huawei SUN2000-15K-MB0 + LUNA2000-14-S1",21);
    row("map0+luna7","Huawei SUN2000-MAP0 + LUNA2000-7-S1",27);
    row("map0+luna14","Huawei SUN2000-MAP0 + LUNA2000-14-S1",28);
    row("map0+luna21","Huawei SUN2000-MAP0 + LUNA2000-21-S1",29);
    solar::storagecycle::setOwnDrawEnabled(true);
}
