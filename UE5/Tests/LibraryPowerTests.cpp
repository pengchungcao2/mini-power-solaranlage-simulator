#include "../Source/Solarwerk/SolarTestBench.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <memory>

using namespace solar;

// Walk the real filtered comparison picker. Change the array size so the
// fence-only options, full string families and all MAP0 classes are visited.
int main()
{
    auto home=std::make_unique<Life>();
    auto t=std::make_unique<TestBench>();
    Career c{};
    c.tools=(1<<Career::brandPass)|(1<<Career::hallPass);
    t->setLabPasses(c);
    std::map<std::string,int> visited;
    std::vector<std::string> keys;
    for(int k=0;k<Selection::count();++k) keys.push_back(Selection::key(k));
    int high=0,batteries=0,highBatteries=0;
    for(int n:{2,1,3,4,6,8,12,16,24,28,32,40,-1,-2})
    {
        const auto site=n>0?Build{}:Build{Site::Fence,3,n==-1?hms400:bdm600x,-n};
        t->open(site,Policy::Self,*home,true,0,std::abs(n),0,1);
        t->filterChoices(keys);
        for(int j=t->firstChoice();j<t->choices();++j)
        {
            const int id=t->option(j),m=t->mapOption(j);
            // The unnumbered MAP0 reference already has a matching kW card.
            if(m<0 && mapSeries::has(id)) continue;
            const std::string key=m>=0?"map-"+std::to_string(m):
                id>=deviceCount?std::string(labModels[id-deviceCount].key):"unit-"+std::to_string(id);
            if(visited.count(key)) continue;
            assert(Selection::index(key)>=0 && t->choose(1,j));
            const auto& b=t->setup(1);
            const int hi=t->acMaximum(1),def=int(b.acLimitW());
            assert(def>0 && def<=800 && def<=hi && t->choice(1)==j);
            assert(!t->requestAC(1,hi+100));
            if(hi>800)
            {
                assert(t->requestAC(1,hi) && t->pendingAC()==hi && b.acLimitW()==def);
                assert(!t->signAC(0,hi) && t->signAC(1,hi));
                assert(b.acLimitW()==hi && t->columns[1].ac==hi);
            }
            const auto spec=b.spec();
            assert(spec.busLimitW()==hi);
            std::printf("%s,%d,%d,%d,%.0f,%.0f,%.0f\n",key.c_str(),std::abs(n),
                def,hi,spec.busLimitW(),spec.batteryLimitW,spec.storageWh);
            visited.emplace(key,hi);
            batteries+=spec.storageWh>0.;
            if(hi>800)
            {
                ++high;
                highBatteries+=spec.storageWh>0.;
                assert(t->requestAC(1,def) && !t->signedAC(1) && b.acLimitW()==def);
            }
        }
    }
    for(int k=0;k<Selection::firstPack;++k) assert(visited.count(Selection::key(k)));
    assert(visited.at("unit-6")==2500 && visited.at("hb1920ac")==2000);
    assert(visited.at("msa2")==1000 && visited.at("venusd")==2200);
    assert(visited.at("pvhub1200")==800 && visited.at("sf800pro")==800);
    std::printf("PASS %d configurations, %d above 800 W, storage %d of %d above 800 W\n",
        int(visited.size()),high,highBatteries,batteries);
}
