#pragma once
#include "SolarSelection.h"
#include <array>

namespace solarlibrary
{
using Catalogue=solar::Selection;
constexpr int columns=4,perPage=columns*3,allGroup=0,retrofitGroup=4,selectedGroup=5;
constexpr int visualGroup(int id)
{
    if(id<0 || id>=Catalogue::count()) return -1;
    return id>=Catalogue::firstRetrofit?retrofitGroup:1+Catalogue::group(id);
}
// The cursor encodes a tab and its row offset. Tab ranges never move when
// products are checked or the selected list shrinks to zero.
constexpr int first(int group) { return group*Catalogue::count(); }

constexpr std::string_view brand(int id)
{
    const int unit=Catalogue::unit(id);
    if(unit>=0)
    {
        switch(unit)
        {
            case 2:case 4:case 30:return "Anker";
            case 3:case 23:return "Zendure";
            case 7:case 16:return "EcoFlow";
            case 20:case 21:return "Huawei";
            case 22:case 24:return "SunEnergyXT";
            case 25:return "NEP";
            default:return "Hoymiles";
        }
    }
    if(Catalogue::map(id)>=0) return "Huawei";
    std::string_view name;
    if(Catalogue::lab(id)>=0) name=solar::labModels[Catalogue::lab(id)].name;
    else if(Catalogue::pack(id)>=0) name=solar::storagePacks[Catalogue::pack(id)].name;
    else if(Catalogue::dock(id)>=0) name=solar::interconnects[Catalogue::dock(id)].name;
    else return {};
    if(name.starts_with("2 × ") || name.starts_with("3 × ")) return "EcoFlow";
    return name.substr(0,name.find(' '));
}
inline const auto& order()
{
    static const auto sorted=[]{
        std::array<int,Catalogue::count()> ids{};
        for(int i=0;i<Catalogue::count();++i) ids[i]=i;
        auto upper=[](char c){ return c>='a' && c<='z'?char(c-'a'+'A'):c; };
        std::stable_sort(ids.begin(),ids.end(),[&](int a,int b){
            const auto left=brand(a),right=brand(b);
            return std::lexicographical_compare(left.begin(),left.end(),right.begin(),right.end(),
                [&](char x,char y){ return upper(x)<upper(y); });
        });
        return ids;
    }();
    return sorted;
}

struct View
{
    std::array<int,Catalogue::count()> ids{};
    int cursor,group,begin,end,page,pages,offset;
    View(int position,const Catalogue& items)
    {
        group=std::clamp(position/Catalogue::count(),allGroup,selectedGroup);
        begin=first(group);
        end=begin;
        // The visual order never changes saved key order or the last
        // accessory picked for the upgrade screen.
        std::array<bool,Catalogue::count()> picked{};
        for(int id:order()) picked[id]=items.has(id);
        for(bool chosen:{true,false})
        {
            if(!chosen && group==selectedGroup) break;
            for(int id:order())
            {
                if(group!=allGroup && group!=selectedGroup && visualGroup(id)!=group) continue;
                if(picked[id]!=chosen) continue;
                ids[end-begin]=id;
                ++end;
            }
        }
        cursor=std::clamp(position,begin,std::max(begin,end-1));
        page=(cursor-begin)/perPage;
        pages=std::max(1,(end-begin+perPage-1)/perPage);
        offset=begin+page*perPage;
    }
    int id(int position) const
    {
        return position>=begin && position<end?ids[position-begin]:-1;
    }
    int turn(int direction) const
    {
        return begin+perPage*((page+pages+direction)%pages);
    }
    int move(int vertical,int horizontal) const
    {
        if(end<=begin) return begin;
        return std::clamp(cursor+(vertical?columns*vertical:horizontal),begin,end-1);
    }
};
}
