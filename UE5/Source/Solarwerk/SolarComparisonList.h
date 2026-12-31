#pragma once
#include "SolarTestBench.h"
#include <algorithm>
#include <string>
#include <vector>

namespace solar
{
// A shortlist points at eligible trial options, never at order or save IDs.
// Persist stable keys only. The installed reference is always restorable,
// even when the player selected only alternatives in the library.
struct ComparisonList
{
    std::vector<int> items;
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
        items.clear();
        size=0;
        if(test.upgradeView()) return;
        auto add=[&](int i)
        {
            if(i<0 || i>=test.choices() || index(i)>=0) return;
            items.push_back(i);
            ++size;
        };
        // An older shortlist orders the matching products first. Append all
        // newly eligible choices and never grant removed or locked products.
        const int first=test.firstChoice();
        for(const auto& token:saved)
        {
            for(int i=first;i<test.choices();++i)
                if(token==key(test,i)) { add(i); break; }
        }
        if(test.libraryOnly())
        {
            for(int i=first;i<test.choices();++i) add(i);
            return;
        }
        // Keep the installed configuration, then prefer individual devices
        // over duplicate multi-inverter combinations of the same family.
        if(test.choices()) add(0);
        // Keep a matching flexible kit near the top of the first page.
        for(int i=1;i<test.choices();++i)
            if(test.option(i)==hms400 || test.option(i)==bdm600x) add(i);
        for(int i=1;i<test.choices();++i)
        {
            const int id=test.option(i);
            if(id<deviceCount && id!=18 && id!=19 && id!=17) add(i);
        }
        for(int i=1;i<test.choices();++i) if(group(test,i)==0) add(i);
        for(int i=1;i<test.choices();++i) add(i);
    }
    bool replace(const TestBench& test,int slot,int i)
    {
        if(test.upgradeView() || slot<0 || slot>=size || i<test.firstChoice() || i>=test.choices()) return false;
        const int existing=index(i);
        if(existing<0 || existing==slot) return false;
        std::swap(items[slot],items[existing]);
        return true;
    }
    bool step(TestBench& test,int col,int dir) const
    {
        if(!size || !dir || !test.canChoose(col) || (size==1 && items[0]==test.choice(col))) return false;
        const int slot=index(test.choice(col));
        int next=slot<0?(dir>0?0:size-1):(slot+size+(dir>0?1:-1))%size;
        return test.choose(col,items[next]);
    }
};

struct ComparisonEditor
{
    // Independent page sizes for the ordered list and the model browser.
    static constexpr int rows=12,pageSize=8;
    ComparisonList list;
    int column=-1,slot=0,filter=0,page=0,leftPage=0;
    int leftPages() const { return std::max(1,(list.size+rows-1)/rows); }
    int firstRow() const { return leftPage*rows; }
    int endRow() const { return std::min(firstRow()+rows,list.size); }
    void selectSlot(int at)
    {
        if(at<0 || at>=list.size) return;
        slot=at;
        leftPage=at/rows;
        page=0;
    }
    void turnLeft(int dir)
    {
        if(!dir || leftPages()<2) return;
        const int to=(leftPage+leftPages()+(dir>0?1:-1))%leftPages();
        selectSlot(std::min(to*rows+slot%rows,list.size-1));
    }
    bool open() const { return column>=0; }
    void show(const TestBench& test,const ComparisonList& active,int col)
    {
        if(!test.canChoose(col) || active.size<=0) return;
        column=col; list=active; page=filter=0;
        selectSlot(std::max(0,list.index(test.choice(col))));
    }
    void close() { column=-1; }
    std::vector<int> available(const TestBench& test) const
    {
        std::vector<int> ids;
        for(int i=0;i<test.choices();++i)
        {
            if(ComparisonList::group(test,i)!=filter) continue;
            const int at=list.index(i);
            if(at>=0 && at!=slot) ids.push_back(i);
        }
        return ids;
    }
    static int pages(int n) { return std::max(1,(n+pageSize-1)/pageSize); }
    bool apply(TestBench& test,ComparisonList& active)
    {
        if(!open() || slot<0 || slot>=list.size || !test.canChoose(column)) return false;
        if(list.size!=int(list.items.size()) || list.size!=test.choices()-test.firstChoice()) return false;
        for(int i=0;i<list.size;++i)
            if(list.items[i]<test.firstChoice() || list.items[i]>=test.choices() || list.index(list.items[i])!=i) return false;
        const int next=list.items[slot];
        // Selecting another slot should not reset a customised battery or
        // restart the current trial when that lane's product did not change.
        if(next!=test.choice(column) && !test.choose(column,next)) return false;
        active=list; close();
        return true;
    }
};
}
