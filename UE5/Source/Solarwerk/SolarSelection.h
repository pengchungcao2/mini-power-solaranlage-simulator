#pragma once
#include "SolarModel.h"
#include <algorithm>
#include <iterator>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace solar
{
// The catalogue is independent of panel count and installation site.
// Only the keys cross sessions. Catalogue positions are local to the UI.
struct Selection
{
    // The initial selection can grow to include every unlocked product.
    std::vector<std::string> keys{
        "unit-31","unit-25","unit-0","unit-1","unit-2","unit-3",
        "unit-4","unit-5","unit-6","unit-16","unit-23","unit-24"
    };

    // MAP0 units 26..29 describe the number of LUNA packs. The comparison
    // instead selects the inverter by power class and keeps the pack count.
    static constexpr int mapKits=int(std::size(mapSeries::storageCents));
    static constexpr int firstMap=deviceCount-mapKits;
    static constexpr int firstLab=firstMap+mapSeries::models;
    static constexpr int retrofitLab=labIndex("sf3000mixacplus");
    static constexpr int firstRetrofit=firstLab+retrofitLab;
    static constexpr int firstPack=firstLab+labModelCount;
    // A daisy-chained MS-A2 uses the same item and unlock as its first unit.
    static constexpr int visiblePacks=msa2Peer;
    static_assert(visiblePacks+1==storagePackCount);
    static constexpr int firstDock=firstPack+visiblePacks;
    static constexpr int count() { return firstDock+int(std::size(interconnects)); }
    static constexpr int pack(int i) { return i>=firstPack && i<firstDock?i-firstPack:-1; }
    static constexpr int dock(int i) { return i>=firstDock && i<count()?i-firstDock:-1; }
    static constexpr int unit(int i)
    {
        if(i<0 || i>=firstMap) return -1;
        return i<mapSeries::first?i:i+mapKits;
    }
    static constexpr int map(int i) { return i>=firstMap && i<firstLab?i-firstMap:-1; }
    static constexpr int lab(int i)
    {
        if(i<firstLab || i>=firstPack) return -1;
        if(i>=firstRetrofit) return i-firstLab;
        // Show the shop trials before the two unlockable catalogues.
        return (i-firstLab+labShopFirst)%retrofitLab;
    }
    static constexpr int group(int i)
    {
        if(i<0 || i>=count()) return -1;
        if(i>=firstPack) return 3;
        const int id=lab(i);
        return id<0 || id>=labShopFirst?0:id<hallFirst?1:2;
    }
    static bool unlocked(int i,const Career& profile)
    {
        switch(group(i))
        {
            case 0: case 3: return true;
            case 1: return profile.owns(Career::brandPass);
            case 2: return profile.owns(Career::hallPass);
            default: return false;
        }
    }
    static std::string key(int i)
    {
        if(unit(i)>=0) return "unit-"+std::to_string(unit(i));
        if(map(i)>=0) return "map-"+std::to_string(map(i));
        if(lab(i)>=0) return labModels[lab(i)].key;
        if(pack(i)>=0) return "pack-"+std::to_string(pack(i));
        if(dock(i)>=0) return "dock-"+std::to_string(dock(i));
        return {};
    }
    static int index(std::string_view token)
    {
        for(int i=0;i<count();++i) if(key(i)==token) return i;
        return -1;
    }
    bool has(int i) const
    {
        return i>=0 && i<count() && std::find(keys.begin(),keys.end(),key(i))!=keys.end();
    }
    std::uint64_t equipmentMask() const
    {
        static_assert(deviceCount<=64);
        std::uint64_t mask=0;
        for(int i=0;i<firstMap;++i)
            if(has(i)) mask|=std::uint64_t{1}<<unit(i);
        return mask;
    }
    bool toggle(int i,const Career& profile)
    {
        if(!unlocked(i,profile)) return false;
        const auto token=key(i);
        const auto it=std::find(keys.begin(),keys.end(),token);
        if(it!=keys.end()) keys.erase(it);
        else keys.push_back(token);
        return true;
    }
    void restore(const std::vector<std::string>& saved,const Career& profile)
    {
        // Build separately so restoring from this object's own keys is safe.
        std::vector<std::string> clean;
        for(const auto& token:saved)
        {
            if(!unlocked(index(token),profile) || std::find(clean.begin(),clean.end(),token)!=clean.end()) continue;
            clean.push_back(token);
        }
        keys.swap(clean);
    }
};
}
