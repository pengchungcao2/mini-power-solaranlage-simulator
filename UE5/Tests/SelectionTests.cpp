#include "../Source/Solarwerk/SolarSelection.h"
#include <cassert>
#include <cstdio>
#include <set>

using namespace solar;

int main()
{
    using S=Selection;
    static_assert(hms400==31 && bdm600x==25 && Sun500::pro==24);
    S products;
    const std::vector<std::string> defaults={
        "unit-31","unit-25","unit-0","unit-1","unit-2","unit-3",
        "unit-4","unit-5","unit-6","unit-16","unit-23","unit-24"
    };
    assert(products.keys==defaults);
    assert(products.equipmentMask() & (std::uint64_t{1}<<hms400));
    assert(products.equipmentMask() & (std::uint64_t{1}<<bdm600x));
    assert(products.equipmentMask() & (std::uint64_t{1}<<Sun500::pro));
    assert(products.equipmentMask() & (std::uint64_t{1}<<6));
    assert(!(products.equipmentMask() & (std::uint64_t{1}<<7)));
    assert(!(products.equipmentMask() & (std::uint64_t{1}<<17)));
    auto cleared=products;
    cleared.keys.clear();
    assert(cleared.equipmentMask()==0);
    Career plain,brand,legacy,hall,all;
    brand.tools=1<<Career::brandPass;
    legacy.tools=1<<Career::storagePass;
    hall.tools=1<<Career::hallPass;
    all.tools=brand.tools|hall.tools;

    std::set<std::string> names;
    int groups[4]{};
    for(int i=0;i<S::count();++i)
    {
        const auto token=S::key(i);
        assert(!token.empty() && names.insert(token).second && S::index(token)==i);
        const int u=S::unit(i),m=S::map(i),l=S::lab(i),p=S::pack(i),d=S::dock(i);
        assert((u>=0)+(m>=0)+(l>=0)+(p>=0)+(d>=0)==1);
        if(u>=0) assert(u<deviceCount && !mapSeries::has(u) && token=="unit-"+std::to_string(u));
        if(m>=0) assert(m<mapSeries::models && token=="map-"+std::to_string(m));
        if(l>=0) assert(l<labModelCount && token==labModels[l].key);
        if(p>=0) assert(p<S::visiblePacks && token=="pack-"+std::to_string(p));
        if(d>=0) assert(d<int(std::size(interconnects)) && token=="dock-"+std::to_string(d));
        const int g=p>=0 || d>=0?3:l<0 || l>=labShopFirst?0:l<hallFirst?1:2;
        assert(S::group(i)==g);
        ++groups[g];
        assert(S::unlocked(i,plain)==(g==0 || g==3) && S::unlocked(i,all));
        assert(S::unlocked(i,brand)==(g!=2) && S::unlocked(i,legacy)==(g!=2));
        assert(S::unlocked(i,hall)==(g!=1));
    }
    assert(groups[0]==49 && groups[1]==14 && groups[2]==11 && groups[3]==14);
    for(int p=0;p<Selection::visiblePacks;++p) assert(names.contains("pack-"+std::to_string(p)));
    for(int d=0;d<int(std::size(interconnects));++d) assert(names.contains("dock-"+std::to_string(d)));
    for(int u=0;u<deviceCount;++u)
        assert(names.contains("unit-"+std::to_string(u))==!mapSeries::has(u));
    for(int m=0;m<mapSeries::models;++m) assert(names.contains("map-"+std::to_string(m)));
    for(const auto& model:labModels) assert(names.contains(model.key));
    for(int i:{-1,S::count()})
    {
        assert(S::unit(i)==-1 && S::map(i)==-1 && S::lab(i)==-1 && S::group(i)==-1);
        assert(S::pack(i)==-1 && S::dock(i)==-1);
        assert(S::key(i).empty() && !S::unlocked(i,all) && !products.has(i) && !products.toggle(i,all));
    }
    const int first=S::index("unit-31"),external=S::index("hp2000ultra"),fame=S::index("sb2pro");
    assert(!products.toggle(external,plain) && products.keys==defaults);
    assert(products.toggle(external,all) && products.keys.size()==13 && products.has(external));
    assert(products.toggle(external,all) && products.keys==defaults);
    assert(products.toggle(first,plain) && !products.has(first));
    assert(!products.toggle(external,hall) && !products.toggle(fame,brand));
    assert(products.toggle(external,legacy) && products.has(external));
    assert(products.toggle(external,brand) && products.toggle(fame,hall));

    const std::vector<std::string> saved={"home","unit-26","unit-18","sb2pro","unit-18","map-4",
        "map-5","hp2000ultra","hb1920ac","unit-19","unknown","","unit-01"};
    products.restore(saved,all);
    assert((products.keys==std::vector<std::string>{"unit-18","sb2pro","map-4","hp2000ultra","hb1920ac","unit-19"}));
    products.restore(products.keys,plain);
    assert((products.keys==std::vector<std::string>{"unit-18","map-4","hb1920ac","unit-19"}));
    std::vector<std::string> excess={"invalid","sb2pro","unit-31","unit-31"};
    excess.insert(excess.end(),defaults.begin(),defaults.end());
    excess.push_back("map-0");
    products.restore(excess,plain);
    assert(products.keys.size()==13 && products.keys.back()=="map-0");
    assert(products.toggle(S::index("map-0"),plain));
    assert(products.keys==defaults);
    for(const auto& key:defaults) assert(products.toggle(S::index(key),plain));
    assert(products.keys.empty());

    // The old preset contained the STREAM Ultra. Explicit choices survive the new default.
    const std::vector<std::string> previous={
        "unit-31","unit-25","unit-0","unit-1","unit-2","unit-3",
        "unit-4","unit-5","unit-6","unit-7","unit-16","unit-23"
    };
    products.restore(previous,plain);
    assert(products.keys==previous && !products.has(S::index("unit-24")));
    products.restore({},all);
    assert(products.keys.empty());
    std::vector<std::string> allKeys,shop;
    for(int i=0;i<S::count();++i)
    {
        allKeys.push_back(S::key(i));
        if(S::group(i)==0 || S::group(i)==3) shop.push_back(S::key(i));
        assert(products.toggle(i,all) && products.has(i));
    }
    assert(products.keys==allKeys && products.keys.size()==88);
    auto duplicates=allKeys;
    duplicates.insert(duplicates.end(),allKeys.begin(),allKeys.end());
    products.restore(duplicates,all);
    assert(products.keys==allKeys);
    products.restore(products.keys,plain);
    assert(products.keys==shop && shop.size()==63);
    products.restore({"pack-8","pack-8","dock-0","pack-9","pack-10","pack-11","dock-3","sf2400ac4","sb2pro"},plain);
    assert((products.keys==std::vector<std::string>{"pack-8","dock-0","pack-9","pack-10","sf2400ac4"}));
    assert(products.equipmentMask()==0);
    std::printf("PASS %d products, 12 defaults, 13th addition, full restore, old preset, locks and duplicates\n",S::count());
}
