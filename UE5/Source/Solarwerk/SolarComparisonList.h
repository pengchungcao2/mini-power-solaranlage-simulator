#pragma once
#include "SolarTestBench.h"
#include <algorithm>
#include <array>
#include <string>
#include <vector>

namespace solar
{
// A shortlist points at eligible trial options, never at order or save IDs.
// Persist stable keys only. Slot zero is editable too; Restore always returns
// to the actual installed system even if it is absent from the shortlist.
struct ComparisonList
{
    static constexpr int limit=12;
    std::array<int,limit> items{};
    int size=0;

    static int group(const TestBench& test,int i)
    {
        const int id=test.option(i)-deviceCount;
        return id<0 || id>=labShopFirst?0:id<hallFirst?1:2;
    }
    static std::string key(const TestBench& test,int i)
    {
        if(i==0) return "home";
        int id=test.option(i);
        if(id>=deviceCount) return labModels[id-deviceCount].key;
        if(test.mapOption(i)>=0) return "map-"+std::to_string(test.mapOption(i));
        return "unit-"+std::to_string(id);
    }
    int index(int i) const
    {
        for(int slot=0;slot<size;++slot) if(items[slot]==i) return slot;
        return -1;
    }
    void reset(const TestBench& test,const std::vector<std::string>& saved={})
    {
        size=0;
        if(test.upgradeView()) return;
        auto add=[&](int i)
        {
            if(i>=0 && i<test.choices() && size<limit && index(i)<0) items[size++]=i;
        };
        // A profile may no longer own a pass. Never revive that equipment.
        for(const auto& token:saved)
        {
            if(size==limit) break;
            for(int i=0;i<test.choices();++i)
                if(token==key(test,i)) { add(i); break; }
        }
        // Keep the installed configuration, then prefer individual devices
        // over duplicate multi-inverter combinations of the same family.
        if(test.choices()) add(0);
        for(int i=1;i<test.choices();++i)
        {
            const int id=test.option(i);
            if(id<deviceCount && id!=18 && id!=19 && id!=17 && id!=bdm600x) add(i);
        }
        for(int i=1;i<test.choices();++i) if(group(test,i)==0) add(i);
        for(int i=1;i<test.choices();++i) add(i);
    }
    bool replace(const TestBench& test,int slot,int i)
    {
        if(test.upgradeView() || slot<0 || slot>=size || i<0 || i>=test.choices() || index(i)>=0) return false;
        items[slot]=i;
        return true;
    }
    bool step(TestBench& test,int col,int dir) const
    {
        if(size<2 || !dir || test.choice(col)<0) return false;
        const int slot=index(test.choice(col));
        int next=slot<0?(dir>0?0:size-1):(slot+size+(dir>0?1:-1))%size;
        return test.choose(col,items[next]);
    }
};

struct ComparisonEditor
{
    static constexpr int pageSize=8;
    ComparisonList list;
    int column=-1,slot=0,filter=0,page=0;
    bool open() const { return column>=0; }
    void show(const TestBench& test,const ComparisonList& active,int col)
    {
        if(test.choice(col)<0 || active.size<=0) return;
        column=col; list=active; page=filter=0;
        slot=std::max(0,list.index(test.choice(col)));
    }
    void close() { column=-1; }
    std::vector<int> available(const TestBench& test) const
    {
        std::vector<int> ids;
        for(int i=0;i<test.choices();++i)
            if(ComparisonList::group(test,i)==filter && list.index(i)<0) ids.push_back(i);
        return ids;
    }
    static int pages(int n) { return std::max(1,(n+pageSize-1)/pageSize); }
    bool apply(TestBench& test,ComparisonList& active)
    {
        if(!open() || slot<0 || slot>=list.size || test.choice(column)<0) return false;
        const int next=list.items[slot];
        // Selecting another slot should not reset a customised battery or
        // restart the current trial when that lane's product did not change.
        if(next!=test.choice(column) && !test.choose(column,next)) return false;
        active=list; close();
        return true;
    }
};
}
