#include "../Source/Solarwerk/SolarComparisonList.h"
#include "../Source/Solarwerk/SolarShopStatus.h"
#include <cassert>
#include <cstdio>
#include <set>
using namespace solar;

int main()
{
    auto t=std::make_unique<TestBench>();
    int runs=0, swaps=0;
    for(int bits:{0,1,2,3})
    {
        Career profile;
        profile.tools=(bits&1?1<<Career::brandPass:0)|(bits&2?1<<Career::hallPass:0);
        t->setLabPasses(profile);
        for(int n=1;n<=40;++n)
        {
            t->open(Build{},Policy::Self,Life{},true,0,n);
            ComparisonList list;
            list.reset(*t);
            assert(list.size==std::min(t->choices(),12));
            if(n<=4) assert(list.size==12);
            assert(list.items[0]==0);
            std::set<std::string> keys;
            for(int i=0;i<t->choices();++i)
            {
                assert(keys.insert(list.key(*t,i)).second);
                const int g=list.group(*t,i);
                assert(!g || (bits&g));
            }
            if(n<=4)
            {
                for(int i=0;i<list.size;++i)
                {
                    assert(t->choice(1)==list.items[i]);
                    assert(list.step(*t,1,1));
                }
                assert(t->choice(1)==0 && t->choice(0)==0 && t->choice(2)==0);
                assert(list.step(*t,1,-1) && t->choice(1)==list.items[list.size-1]);
                assert(t->restore(1));
            }
            for(int group=0;group<3;++group)
            {
                ComparisonEditor edit;
                edit.show(*t,list,2);
                edit.filter=group;
                auto ids=edit.available(*t);
                if(!t->unlocked(group)) assert(ids.empty());
                if(ids.empty()) continue;
                assert(edit.list.replace(*t,0,ids.back()));
                edit.close();
                assert(!edit.apply(*t,list) && list.items[0]==0);
                edit.show(*t,list,2);
                assert(!edit.list.replace(*t,1,-1));
                assert(!edit.list.replace(*t,1,0));
                assert(!edit.list.replace(*t,12,ids.back()));
                assert(edit.list.replace(*t,0,ids.back()));
                assert(edit.apply(*t,list));
                assert(t->choice(2)==ids.back() && t->choice(0)==0);
                if(t->option(ids.back())>=deviceCount)
                    assert(t->setup(2).labModel()==&labModels[t->option(ids.back())-deviceCount]);
                std::vector<std::string> saved;
                for(int i=0;i<list.size;++i) saved.push_back(list.key(*t,list.items[i]));
                ComparisonList copy;
                copy.reset(*t,saved);
                assert(copy.items==list.items && copy.size==list.size);
                assert(t->restore(2) && !t->setup(2).labModel());
                assert(list.step(*t,2,1) && t->choice(2)==ids.back());
                assert(t->restore(2));
                list.reset(*t);
                ++swaps;
            }
            ++runs;
        }
    }
    t->setLabPasses(Career{});
    t->open(Build{},Policy::Self,Life{},true,0,2);
    ComparisonList list;
    list.reset(*t,{"not-a-product","sb2plus","ez1m","home","home","unit-200"});
    assert(list.size==12 && list.items[0]==0);
    for(int i:list.items) assert(list.group(*t,i)==0);
    assert(shopstatus::trialPrice("sf1600acplus")==91900 && shopstatus::trialPrice("sb2plus")<0);
    std::printf("PASS comparison: %d layouts and pass combinations, %d swaps, persistence, no duplicates, restored all lanes\n",runs,swaps);
}
