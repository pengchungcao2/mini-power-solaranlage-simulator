// Standalone model test, no UE process or URL launcher.
#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>
#define PLATFORM_WINDOWS 1
#define UE_BUILD_DEVELOPMENT 1
#define UE_BUILD_SHIPPING 0
#define TEXT(x) L##x
using TCHAR=wchar_t;
namespace solarfront { struct Rect {float x,y,w,h;}; }
namespace solarupgrade::catalog {constexpr int tigo=4;}
struct ASolarPawn {
    bool MaterialsOpen=true,enabled=true;
    bool SiteEnabled() const {return enabled;}
    struct { bool missing=false;bool IsEmpty() const{return missing;} } MaterialsFile;
    int AppView=0,UpgradePlan=0,UpgradeChoice=0;
    solar::Game Session;
};
#include "../Source/Solarwerk/SolarProductLinks.inl"

using namespace solarmaterials::products;
static ASolarPawn pawn;
int main()
{
    int checks=0,boxes=0;
    std::set<std::wstring_view> seen;
    auto check=[&](const Selection& s,std::initializer_list<const Product*> expected)
    {
        assert(s.count==int(expected.size()));
        for(int i=0;i<s.count;++i)
        {
            assert(s.items[i]==expected.begin()[i]);
            const auto& item=*s.items[i];
            assert(std::wstring_view(item.title).ends_with(L" ↗"));
            assert(std::wstring_view(item.url).starts_with(L"https://miniminipower.com/products/"));
            seen.insert(item.url);
            auto box=s.button(i);
            assert(box.x>=323 && box.x+box.w<=1119 && box.y>=650 && box.y+box.h<=760);
            for(int j=0;j<i;++j)
            {
                auto other=s.button(j);
                assert(box.x>=other.x+other.w || box.y>=other.y+other.h);
            }
            ++boxes;
        }
        ++checks;
    };
    auto& order=pawn.Session.receipt;
    auto start=[&](int unit,int number=0){
        order={};order.unit=unit;order.add(2,solar::Supply::Device,1,100,number);
    };
    auto more=[&](solar::Supply kind,int number=0){order.add(2,kind,1,0,number);};
    const Product* heads[]={&p_hms,&p_hms4,&p_solix,&p_zen,&p_solix4,&p_hiX,&p_hiAC,&p_eco};
    for(int u=0;u<8;++u){start(u);check(current(pawn),{heads[u]});}
    for(int u=8;u<16;++u){start(u);check(current(pawn),{});}
    start(16);check(current(pawn),{&p_eco5});
    start(17);check(current(pawn),{&p_hms2000});
    start(18,17);more(solar::Supply::Device,17);check(current(pawn),{&p_hms2000});
    start(19,17);more(solar::Supply::Device,0);check(current(pawn),{&p_hms2000,&p_hms});
    start(20);check(current(pawn),{&p_huawei15});
    start(21);check(current(pawn),{&p_huawei15,&p_luna14s1});
    start(22);check(current(pawn),{&p_sxt500});
    start(23);check(current(pawn),{&p_sf2400pro});
    start(24);check(current(pawn),{&p_sxt500pro});
    start(25);check(current(pawn),{&p_bdm600x});
    const Product* map[]={&p_huawei5map0,&p_huawei6map0,&p_huawei8map0,&p_huawei10map0,&p_huawei12map0};
    constexpr int kw[]={5,6,8,10,12};
    for(int k=0;k<5;++k){
        start(26,kw[k]);check(current(pawn),{map[k]});
        start(27,kw[k]);check(current(pawn),{map[k],&p_luna7s1});
        start(28,kw[k]);check(current(pawn),{map[k],&p_luna14s1});
        start(29,kw[k]);check(current(pawn),{map[k],&p_luna21s1});
    }
    start(29,15);check(current(pawn),{});
    start(solar::solarbankMaxUnit);more(solar::Supply::SmartMeter,2);check(current(pawn),{&p_sbmax,&p_gen2});
    start(6);more(solar::Supply::Inverter);more(solar::Supply::SmartMeter,8);check(current(pawn),{&p_hiAC,&p_hms4,&p_pro});
    start(2);more(solar::Supply::Dock);more(solar::Supply::SmartMeter,2);check(current(pawn),{&p_solix,&p_dock,&p_gen2});
    start(4);more(solar::Supply::SmartMeter,11);check(current(pawn),{&p_solix4,&p_anker});
    start(4);order.rows[0].cents=149890;more(solar::Supply::SmartMeter,2);check(current(pawn),{&p_solix4kit});
    assert(std::wstring_view(p_solix4kit.url).ends_with(L"?variant=53357464158555"));
    for(int id:{9,20,25,26}){start(3);more(solar::Supply::SmartMeter,id);check(current(pawn),{&p_zen});}
    const Product* packs[]={nullptr,&p_bp2700,&p_bp5000,&p_ab2000l,&p_hb4020s,&p_stream5000,&p_sxtb500,&p_ab3000l,&p_bp7000};
    for(int k=1;k<solar::storagePackCount;++k){
        solar::UpgradeOffer q;q.pack=k;Selection s;s.change(q);check(s,{packs[k]});
    }
    const Product* ac[]={&p_streamac5000,&p_sf2400ac,&p_sf2400acplus,&p_sbmaxac};
    for(int k=0;k<solar::acStoreCount;++k){
        solar::UpgradeOffer q;q.acStore=k;q.meterId=solar::meterchoice::Id::ShellyPro;
        Selection s;s.change(q);check(s,{ac[k],&p_pro});
    }
    solar::UpgradeOffer q;q.unit=2;q.extraPack=1;q.extraPacks=2;q.dock=0;q.dockCents=28390;
    Selection s;s.change(q);check(s,{&p_solix,&p_bp2700,&p_dock});
    pawn.MaterialsFile.missing=true;check(current(pawn),{});pawn.MaterialsFile.missing=false;
    pawn.MaterialsOpen=false;check(current(pawn),{});pawn.MaterialsOpen=true;
    pawn.enabled=false;check(current(pawn),{});pawn.enabled=true;
    pawn.Session.paid=true;pawn.AppView=6;pawn.UpgradePlan=4;check(current(pawn),{});
    assert(seen.size()==41);
    std::printf("PASS: %d selections, %zu distinct products, %d control bounds.\n",checks,seen.size(),boxes);
}
