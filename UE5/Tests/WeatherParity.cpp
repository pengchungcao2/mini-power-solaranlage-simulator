#include "../Source/Solarwerk/SolarEnergy.h"
#include <cstdio>
int main() {
 using namespace solar;
 // Keep 20 locations / 60 profiles, including all grid corners, EU 0930
 // from the native city replay and four of the outer reference stations.
 constexpr int start=27,columns=46,outer=weather::cityCount-9;
 for(int i:{0,1,2,10,14,18,23,26,start,start+columns-1,start+columns,163,454,956,
            outer-columns,outer-1,outer,outer+3,outer+7,outer+8}){
  for(int n:{2,4,8}){
    energy::ArraySpec spec;
    spec.city=i;spec.count=n;spec.tilt=30;spec.watts=500;
    if(n==8) spec.inputLimitW=625;
    spec.dcInputW=2500;spec.dcChargeW=2500;spec.storageWh=5024;
    if(n==4)for(int j=0;j<n;++j)spec.azimuth[j]=(j%2)?35:-35;
    for(int m=0;m<12;++m){
     const energy::MonthShape shape(spec,m,true);
     for(int d=1;d<=weather::days[m];++d){
      auto day=energy::production(spec,m,nullptr,energy::Irradiance::Typical,d,&shape);
      double dc=0.;for(const auto& row:day.h)dc+=row.captureW*.001;
      std::printf("%d,%s,%d,%d,%d,%.12f,%.12f\n",i,weather::ids[i],n,m,d,day.kWh(),dc);
     }
    }
  }
 }
}
