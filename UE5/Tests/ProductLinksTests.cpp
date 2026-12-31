// Standalone model test, no UE process or URL launcher.
#include "../Source/Solarwerk/SolarModel.h"
#include "../Source/Solarwerk/SolarMaterialCart.inl"
#include "../Source/Solarwerk/SolarTestBench.h"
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
    start(solar::hms400);check(current(pawn),{&p_hms400});
    assert(std::wstring_view(p_hms400.url).ends_with(L"?variant=52670171480411"));
    assert(std::wstring_view(p_renepv.url).ends_with(L"?variant=53621135376731"));
    assert(std::wstring_view(p_nepFlex.url).ends_with(L"?variant=55609555419483"));
    for(int count:{1,2})
    {
        auto& b=pawn.Session.cfg;
        b={solar::Site::Fence,3,count==1?solar::hms400:solar::bdm600x,count};
        b.compactRows=true;
        b.resetPose();
        assert(b.seedACLead());
        const auto ac=b.acLead(b.outletAnchor());
        assert(ac.state==solar::aclead::State::Supplied && ac.cm<=(count==1?500.:300.));
        order=solar::quote(b,solar::baseBudget);
        assert(order.valid());
        if(count==1) check(current(pawn),{&p_renepv,&p_hms400});
        else check(current(pawn),{&p_nepFlex});
        solar::report::material::Cart cart;
        cart.initial(b,order);
        const auto kit=count==1?"MPITEM1|53621135376731|1|35100":"MPITEM1|55609555419483|1|82450";
        const auto pos=cart.rows.find(kit);
        assert(pos!=std::string::npos && cart.rows.find(kit,pos+1)==std::string::npos);
        assert(cart.rows.find("51372966871387")==std::string::npos);
        assert(cart.rows.find("55609555288411")==std::string::npos);
        if(count==1)
        {
            assert(cart.rows.find("MPITEM1|52670171480411|1|11011")!=std::string::npos);
            assert(cart.rows.find("MPITEM1|47498339778907|1|11101")!=std::string::npos);
        }
        // The extra fence straps have no confirmed retail SKU. Do not send
        // a partial cart even though each validated kit line is resolved.
        assert(cart.finish().starts_with("MPBLOCK1|"));

        // A comparison that starts on another inverter must offer the
        // matching fence head without exchanging it for the HMS-800.
        auto other=b;
        other.unit=0;
        auto bench=std::make_unique<solar::TestBench>();
        bench->open(other,solar::Policy::Self,solar::Life{},false,0);
        int choice=-1;
        for(int i=0;i<bench->choices();++i)
        {
            const int id=bench->option(i);
            assert(id!=(count==1?solar::bdm600x:solar::hms400));
            if(id==b.unit) choice=i;
        }
        assert(choice>0 && bench->choose(1,choice));
        const auto& choiceBuild=bench->setup(1);
        assert(choiceBuild.unit==b.unit && choiceBuild.count==count && choiceBuild.panel==3);
        assert(choiceBuild.inputs()==count && choiceBuild.systemOK());
    }
    pawn.Session.cfg={};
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
    const Product* packs[]={nullptr,&p_bp2700,&p_bp5000,&p_ab2000l,&p_hb4020s,&p_stream5000,&p_sxtb500,&p_ab3000l,&p_bp7000,&p_ab3000x,&p_venusdext,&p_msa2};
    static_assert(std::size(packs)==solar::storagePackCount);
    // Same product handle for the starter kit, bare head and standalone battery.
    assert(std::wstring_view(p_venusdext.url).ends_with(L"?variant=51685926273371"));
    assert(std::string_view(solar::report::material::pack(10).id)=="51685926273371");
    assert(std::string_view(solar::shopstatus::trial("venusd").id)=="51685926043995");
    assert(solar::shopstatus::trialPrice("venusd")==119800 && solar::storagePacks[10].cents==59900);
    for(int k=1;k<solar::storagePackCount;++k){
        solar::UpgradeOffer q;q.pack=k;Selection s;s.change(q);check(s,{packs[k]});
    }
    const Product* ac[]={&p_streamac5000,&p_sf2400ac,&p_sf2400acplus,&p_sbmaxac,&p_sf3000mixac,&p_sf4000mixac,
                         &p_streamac5000,&p_streamac5000};
    static_assert(std::size(ac)==solar::acStoreCount);
    for(int k=0;k<solar::acStoreCount;++k){
        solar::UpgradeOffer q;q.acStore=k;q.meterId=solar::meterchoice::Id::ShellyPro;
        q.quantity=std::max(1,solar::streamACHeads(k));
        Selection s;s.change(q);
        if(k>=6) check(s,{ac[k],&p_streamgateway,&p_pro});
        else check(s,{ac[k],&p_pro});
    }
    const Product* sets[]={&p_sf2400ac,&p_sf2400ac2,&p_sf2400ac3,&p_sf2400ac4};
    for(int k=1;k<=3;++k){
        solar::UpgradeOffer q;q.acStore=1;q.extraPacks=k;q.extraPack=9;
        Selection s;s.change(q);check(s,{sets[k]});
    }
    solar::UpgradeOffer q;q.unit=2;q.extraPack=1;q.extraPacks=2;q.dock=0;q.dockCents=28390;
    Selection s;s.change(q);check(s,{&p_solix,&p_bp2700,&p_dock});
    pawn.MaterialsFile.missing=true;check(current(pawn),{});pawn.MaterialsFile.missing=false;
    pawn.MaterialsOpen=false;check(current(pawn),{});pawn.MaterialsOpen=true;
    pawn.enabled=false;check(current(pawn),{});pawn.enabled=true;
    pawn.Session.paid=true;pawn.AppView=6;pawn.UpgradePlan=4;check(current(pawn),{});
    assert(seen.size()==53);
    std::printf("PASS: %d selections, %zu distinct products, %d control bounds.\n",checks,seen.size(),boxes);
}
