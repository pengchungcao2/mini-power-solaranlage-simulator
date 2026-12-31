#include "../Source/Solarwerk/SolarComparisonList.h"
#include "../Source/Solarwerk/SolarShopStatus.h"
#include <cassert>
#include <cstdio>
#include <set>
using namespace solar;

static void libraryTrials(TestBench& t)
{
    ComparisonList list;
    ComparisonEditor edit;
    Build home{Site::Garden,0,0,2};
    home.resetPose();
    home.rearEnabled=false;
    t.setLabPasses(Career{});
    t.open(home,Policy::Self,Life{},true,0,2);
    assert(!t.originalSetup().rearEnabled);
    t.filterChoices({"sb2pro","unit-2","unit-2","missing","unit-4","unit-25","ez1m"});
    assert(t.choices()==3 && t.option(1)==2 && t.option(2)==4);
    list.reset(t,{"unit-6","ez1m","home","unit-2","sb2plus"});
    assert(list.size==2 && list.items[0]==1 && list.items[1]==2);
    assert(!t.choose(0,0) && !t.choose(1,3) && t.setup(0).unit==2 && t.setup(1).unit==4);
    assert(t.cycle(0,-1) && t.setup(0).unit==4 && t.cycle(0,1) && t.setup(0).unit==2);
    edit.show(t,list,0);
    assert(edit.open() && !list.replace(t,1,3) && !list.replace(t,0,0));
    edit.close();
    assert(list.step(t,1,1) && t.setup(1).unit==2 && t.choose(2,2));
    t.advance(4.);
    const double original=t.columns[0].pv;
    t.setRearSetting(true);
    assert(t.elapsed==4. && t.columns[0].pv>original && t.originalSetup().rearEnabled);
    for(int col=0;col<3;++col) assert(t.setup(col).rearEnabled && t.live(col).currentBuild(t.setup(col)));
    t.setRearSetting(false);
    assert(t.elapsed==4. && std::abs(t.columns[0].pv-original)<1.e-9);
    t.filterChoices({"unit-4"});
    assert(t.choices()==2 && t.choice(1)==1 && t.setup(1).unit==4);
    assert(t.choice(2)==1 && t.setup(2).unit==4 && t.elapsed==4.);
    assert(t.restoreAll() && !t.choose(2,0));
    for(int col=0;col<3;++col) assert(t.setup(col).unit==4 && !t.cycle(col,1));
    t.filterChoices({});
    list.reset(t,{"unit-4","unit-3","unit-0"});
    assert(list.size==1 && t.choices()==1 && !t.choose(1,1) && !t.cycle(2,-1));
    for(int i=0;i<3;++i) assert(!t.choice(i) && t.setup(i).unit==home.unit);
    edit.show(t,list,1);
    assert(t.noMatch() && !edit.open() && !t.canChoose(0) && !t.canChoose(1));
    assert(edit.available(t).empty() && !edit.list.replace(t,0,1));
    for(int count:{1,2})
    {
        Build fence{Site::Fence,3,count==1?hms400:bdm600x,count};
        t.open(fence,Policy::Self,Life{},true,0,count);
        t.filterChoices({count==1?"unit-31":"unit-25"});
        assert(!t.noMatch() && t.choices()==1);
        for(int col=0;col<3;++col)
            assert(t.setup(col).unit==fence.unit && t.setup(col).fence() && t.setup(col).flex());
    }

    Career profile;
    profile.tools=(1<<Career::brandPass)|(1<<Career::hallPass);
    t.setLabPasses(profile);
    t.open(home,Policy::Self,Life{},false,0);
    t.filterChoices({"unit-2"});
    list.reset(t,{"home","unit-3"});
    assert(t.setup(0).unit==0 && !t.choose(0,1) && !t.cycle(0,1));
    assert(list.size==1 && t.setup(1).unit==2 && t.setup(2).unit==2);
    assert(t.restore(1) && t.setup(1).unit==2 && !t.choose(1,0));
    assert(t.choose(1,list.items[0]) && !t.setBattery(0,-1,1));
    edit.close();
    edit.show(t,list,0);
    assert(!edit.open());
    t.filterChoices({"unit-1","unit-2","unit-3","unit-4","unit-5","unit-6",
                     "unit-7","unit-16","unit-23","avocadoorbitm","sb2pro","sf800pro","ez1m"});
    // An old 12-row order remains a prefix. A new thirteenth product must
    // be reachable from the picker and both arrows, never hidden by "home".
    const std::vector<std::string> legacy={"unit-2","unit-1","unit-3","unit-4","unit-5","unit-6",
        "unit-7","unit-16","unit-23","avocadoorbitm","sb2pro","sf800pro"};
    list.reset(t,legacy);
    assert(t.choices()==14 && list.size==13 && list.index(0)<0);
    for(int i=1;i<=13;++i) assert(list.index(i)>=0);
    for(int i=0;i<12;++i) assert(list.key(t,list.items[i])==legacy[i]);
    assert(list.key(t,list.items[12])=="ez1m");
    assert(t.choose(2,list.items[12]) && t.setup(2).labModel()==&labModels[labIndex("ez1m")]);
    edit.show(t,list,2);
    assert(edit.leftPages()==2 && edit.firstRow()==12 && edit.endRow()==13 && edit.slot==12);
    edit.turnLeft(1);
    assert(!edit.leftPage && !edit.slot && edit.endRow()==12);
    edit.selectSlot(10);
    edit.turnLeft(1);
    assert(edit.slot==12 && edit.apply(t,list));
    assert(list.step(t,2,1) && t.choice(2)==list.items[0]);
    assert(list.step(t,2,-1) && t.choice(2)==list.items[12]);
    assert(t.choose(2,12));
    edit.show(t,list,2);
    edit.filter=2;
    const auto hall=edit.available(t);
    assert(hall.size()==1 && edit.list.replace(t,edit.slot,hall[0]) && edit.apply(t,list));
    assert(t.setup(2).labModel()==&labModels[labIndex("sb2pro")]);
    std::vector<std::string> saved;
    for(int i=0;i<list.size;++i) saved.push_back(list.key(t,list.items[i]));
    ComparisonList copy;
    copy.reset(t,saved);
    assert(copy.size==list.size && copy.items==list.items);
    t.setLabPasses(Career{});
    t.filterChoices(saved);
    list.reset(t,saved);
    assert(t.choice(2)>0 && !t.setup(2).labModel());
    for(int i=0;i<t.choices();++i) assert(!list.group(t,i));

    // A HIT/Huawei battery selector can change the product ID. It must
    // not revive a kit omitted from the library, even via direct calls.
    t.open(home,Policy::Self,Life{},true,0,12);
    t.filterChoices({"unit-8","unit-20"});
    assert(t.choose(1,1) && !t.setBattery(1,-1,1) && t.setup(1).unit==8);
    assert(t.choose(2,2) && !t.battery(2,1) && t.setup(2).unit==20);
    t.filterChoices({"unit-8","unit-12","unit-20","unit-21"});
    assert(t.setBattery(1,-1,1) && t.setup(1).unit==12 && t.choice(1)==2);
    assert(t.battery(2,1) && t.setup(2).unit==21 && t.choice(2)==4);
    t.filterChoices({"map-1","map-2"});
    assert(t.choices()>=2 && t.choose(1,1) && t.setup(1).map0());
    assert(t.setup(1).map0Index()==t.mapOption(1));
    assert(t.setBattery(1,-1,1) && t.setup(1).map0Index()==t.mapOption(1));
    std::puts("PASS library: permissions, stale keys, reference, 13 alternatives, kit switches, MAP0, rear replay");
}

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
            assert(list.size==t->choices());
            if(n<=4) assert(list.size>12);
            ComparisonEditor pages;
            pages.show(*t,list,2);
            int walked=0;
            for(int p=0;p<pages.leftPages();++p)
            {
                assert(pages.leftPage==p && pages.firstRow()==walked);
                assert(pages.endRow()-walked<=ComparisonEditor::rows);
                for(int s=pages.firstRow();s<pages.endRow();++s) {pages.selectSlot(s);++walked;}
                pages.turnLeft(1);
            }
            assert(walked==list.size && !pages.leftPage);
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
                assert(!edit.list.replace(*t,0,0));
                assert(!edit.list.replace(*t,list.size,ids.back()));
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
                const int next=(list.index(0)+1)%list.size;
                assert(list.step(*t,2,1) && t->choice(2)==list.items[next]);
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
    assert(list.size==t->choices() && list.size>12 && list.items[0]==0);
    for(int i:list.items) assert(list.group(*t,i)==0);
    assert(shopstatus::trialPrice("sf1600acplus")==91900 && shopstatus::trialPrice("sb2plus")<0);
    libraryTrials(*t);
    std::printf("PASS comparison: %d layouts and pass combinations, %d swaps, persistence, no duplicates, restored all lanes\n",runs,swaps);
}
