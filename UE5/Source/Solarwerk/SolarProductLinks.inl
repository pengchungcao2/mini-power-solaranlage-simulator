#pragma once
#if PLATFORM_WINDOWS && UE_BUILD_DEVELOPMENT && !UE_BUILD_SHIPPING
namespace solarmaterials::products
{
// Keep handles identical to src/shop-handles.json, including the exact HMS
// variants. Never derive a destination from a player, PDF or saved string.
struct Product { const TCHAR* title; const TCHAR* url; };
constexpr Product p_bdm600x{TEXT("NEP BDM-600X ↗"),
    TEXT("https://miniminipower.com/products/nep-bdm-600x-mikrowechselrichter")};
constexpr Product p_nepFlex{TEXT("NEP BDM-600X + 2 × RENEPV 250 Wp ↗"),
    TEXT("https://miniminipower.com/products/nep-bdm-600x-flexibles-balkonkraftwerk?variant=55609555419483")};
constexpr Product p_renepv{TEXT("2 × RENEPV 250 Wp ↗"),
    TEXT("https://miniminipower.com/products/flexible-solarmodule-renepv-450w-2x225w-n-topcon-fuer-balkonkraftwerk?variant=53621135376731")};
constexpr Product p_hms400{TEXT("Hoymiles HMS-400-1T ↗"),
    TEXT("https://miniminipower.com/products/hoymiles-hms-400-1t-mikrowechselrichter-ohne-wifi?variant=52670171480411")};
constexpr Product p_hms{TEXT("Hoymiles HMS-800-2WB ↗"),
    TEXT("https://miniminipower.com/products/hoymiles-hms-800-2wb-hiflow-mikrowechselrichter")};
constexpr Product p_hms4{TEXT("Hoymiles HMS-1600-4WB ↗"),
    TEXT("https://miniminipower.com/products/hoymiles-hms-1600-4wb-hiflow-wechselrichter-drosseln-auf-600w-800w?variant=51384035180891")};
constexpr Product p_hms2000{TEXT("Hoymiles HMS-2000-4WB ↗"),
    TEXT("https://miniminipower.com/products/hoymiles-hms-2000-4wb-hiflow-wechselrichter-drosseln-auf-600w-800w?variant=51384061821275")};
constexpr Product p_solix{TEXT("Anker SOLIX Solarbank 3 E2700 Pro ↗"),
    TEXT("https://miniminipower.com/products/anker-solix-solarbank-3-e2700-pro")};
constexpr Product p_solix4{TEXT("Anker SOLIX Solarbank 4 E5000 Pro ↗"),
    TEXT("https://miniminipower.com/products/anker-solix-solarbank-4-e5000-pro-solo-ohne-smart-meter")};
constexpr Product p_solix4kit{TEXT("Solarbank 4 Pro + Smart Meter Gen 2 ↗"),
    TEXT("https://miniminipower.com/products/anker-solix-solarbank-4-e5000-pro-speicher-rabatt?variant=53357464158555")};
constexpr Product p_hiX{TEXT("Hoymiles HiBattery 4020 X ↗"),
    TEXT("https://miniminipower.com/products/hoymiles-hibattery-4020-x-mikro-speichersystem")};
constexpr Product p_hiAC{TEXT("Hoymiles HiBattery 4020 AC ↗"),
    TEXT("https://miniminipower.com/products/die-hoymiles-hibattery-4020-ac-ac-gekoppeltes-speichersystem")};
constexpr Product p_eco{TEXT("EcoFlow STREAM Ultra ↗"),
    TEXT("https://miniminipower.com/products/ecoflow-stream-ultra-stromspeicher")};
constexpr Product p_zen{TEXT("Zendure SolarFlow 800 Pro 2 ↗"),
    TEXT("https://miniminipower.com/products/zendure-solarflow-800-pro-2-1920wh-800w-speichersystem-fur-balkonkraftwerke")};
constexpr Product p_sf2400pro{TEXT("Zendure SolarFlow 2400 Pro ↗"),
    TEXT("https://miniminipower.com/products/zendure-solarflow-2400-pro-bidirektionaler-ac-speicher")};
constexpr Product p_eco5{TEXT("EcoFlow STREAM 5000 ↗"),
    TEXT("https://miniminipower.com/products/ecoflow-stream-serie-solarbatterie-stream-5000")};
constexpr Product p_bp2700{TEXT("Anker SOLIX BP2700 ↗"),
    TEXT("https://miniminipower.com/products/anker-solix-bp2700-erweiterungsakku-fur-solarbank-2-3")};
constexpr Product p_bp5000{TEXT("Anker SOLIX BP5000 ↗"),
    TEXT("https://miniminipower.com/products/anker-solix-bp5000-speicher-fur-solarbank-2-3-4")};
constexpr Product p_hb4020s{TEXT("Hoymiles HB-4020-S ↗"),
    TEXT("https://miniminipower.com/products/hoymiles-hibattery-4020-s-erweiterungsbatterie")};
constexpr Product p_sxtb500{TEXT("SunEnergyXT B500 ↗"),
    TEXT("https://miniminipower.com/products/sunenergyxt-b500-erweiterungsbatterie-5-kwh")};
constexpr Product p_ab2000l{TEXT("Zendure AB2000L ↗"),
    TEXT("https://miniminipower.com/products/zendure-solarflow-ab2000l-erweiterungsbatterie-1920wh-lifepo4-add-on")};
constexpr Product p_sbmax{TEXT("Anker SOLIX Solarbank MAX (AE111) ↗"),
    TEXT("https://miniminipower.com/products/anker-solix-solarbank-max-ae111-solo-ohne-smart-meter")};
constexpr Product p_bp7000{TEXT("Anker SOLIX BP7000 ↗"),
    TEXT("https://miniminipower.com/products/anker-solix-bp7000-erweiterungsakku-fur-max-ac")};
constexpr Product p_ab3000l{TEXT("Zendure AB3000L ↗"),
    TEXT("https://miniminipower.com/products/zendure-solarflow-ab3000l-erweiterungsbatterie-2880wh-lifepo4-add-on")};
constexpr Product p_stream5000{TEXT("EcoFlow STREAM Erweiterungsbatterie 5000 ↗"),
    TEXT("https://miniminipower.com/products/ecoflow-stream-erweiterungsbatterie-5-kwh")};
constexpr Product p_dock{TEXT("Anker SOLIX Power Dock ↗"),
    TEXT("https://miniminipower.com/products/anker-solix-power-dock")};
constexpr Product p_huawei15{TEXT("Huawei SUN2000-15K-MB0 ↗"),
    TEXT("https://miniminipower.com/products/huawei-sun2000-15k-mb0-hybrid-wechselrichter")};
constexpr Product p_huawei5map0{TEXT("Huawei SUN2000-5K-MAP0 ↗"),
    TEXT("https://miniminipower.com/products/huawei-sun2000-5k-map0-hybrid-wechselrichter")};
constexpr Product p_huawei6map0{TEXT("Huawei SUN2000-6K-MAP0 ↗"),
    TEXT("https://miniminipower.com/products/huawei-sun2000-6k-map0-hybrid-wechselrichter")};
constexpr Product p_huawei8map0{TEXT("Huawei SUN2000-8K-MAP0 ↗"),
    TEXT("https://miniminipower.com/products/huawei-sun2000-8k-map0-dreiphasig-hybrid-wechselrichter")};
constexpr Product p_huawei10map0{TEXT("Huawei SUN2000-10K-MAP0 ↗"),
    TEXT("https://miniminipower.com/products/huawei-sun2000-10k-map0-dreiphasig-hybrid-wechselrichter")};
constexpr Product p_huawei12map0{TEXT("Huawei SUN2000-12K-MAP0 ↗"),
    TEXT("https://miniminipower.com/products/huawei-sun2000-12k-map0-dreiphasig-hybrid-wechselrichter")};
constexpr Product p_luna7s1{TEXT("Huawei LUNA2000-7-S1 ↗"),
    TEXT("https://miniminipower.com/products/huawei-luna2000-7-s1-energiespeichersystem")};
constexpr Product p_luna14s1{TEXT("Huawei LUNA2000-14-S1 ↗"),
    TEXT("https://miniminipower.com/products/huawei-luna2000-14-s1-energiespeichersystem-13-8kwh")};
constexpr Product p_luna21s1{TEXT("Huawei LUNA2000-21-S1 ↗"),
    TEXT("https://miniminipower.com/products/huawei-luna2000-21-s1-energiespeichersystem")};
constexpr Product p_sxt500{TEXT("SunEnergyXT 500 ↗"),
    TEXT("https://miniminipower.com/products/sunenergyxt-500-5-kwh-balkonkraftwerk-speicher")};
constexpr Product p_sxt500pro{TEXT("SunEnergyXT 500 PRO ↗"),
    TEXT("https://miniminipower.com/products/sunenergyxt-500-pro-5-kwh-balkonkraftwerk-speicher")};
constexpr Product p_streamac5000{TEXT("EcoFlow STREAM AC 5000 ↗"),
    TEXT("https://miniminipower.com/products/ecoflow-stream-ac-5000")};
constexpr Product p_sf2400ac{TEXT("Zendure SolarFlow 2400 AC + 1 × AB3000X ↗"),
    TEXT("https://miniminipower.com/products/zendure-solarflow-2400-ac-batteriespeicher?variant=50472736555355")};
constexpr Product p_sf2400ac2{TEXT("Zendure SolarFlow 2400 AC + 2 × AB3000X ↗"),
    TEXT("https://miniminipower.com/products/zendure-solarflow-2400-ac-batteriespeicher?variant=50472736588123")};
constexpr Product p_sf2400ac3{TEXT("Zendure SolarFlow 2400 AC + 3 × AB3000X ↗"),
    TEXT("https://miniminipower.com/products/zendure-solarflow-2400-ac-batteriespeicher?variant=50472736620891")};
constexpr Product p_sf2400ac4{TEXT("Zendure SolarFlow 2400 AC + 4 × AB3000X ↗"),
    TEXT("https://miniminipower.com/products/zendure-solarflow-2400-ac-batteriespeicher?variant=50472736653659")};
constexpr Product p_ab3000x{TEXT("Zendure AB3000X ↗"),
    TEXT("https://miniminipower.com/products/zendure-solarflow-ab3000x-erweiterungsbatterie-2880wh-lifepo4-add-on?variant=50555106492763")};
constexpr Product p_msa2{TEXT("Hoymiles MS-A2 ↗"),
    TEXT("https://miniminipower.com/products/hoymiles-microstorage-ms-a2-2-24-kwh-mit-ac-bidirektionale-ladung-fur-balkonkraftwerke-mit-halterung?variant=50344971993435")};
constexpr Product p_venusdext{TEXT("MARSTEK MST-E2.5ST-D ↗"),
    TEXT("https://miniminipower.com/products/marstek-venus-d-all-in-one-balkonkraftwerk-speicher?variant=51685926273371")};
constexpr Product p_sf3000mixac{TEXT("Zendure SolarFlow 3000 Mix AC+ ↗"),
    TEXT("https://miniminipower.com/products/zendure-solarflow-3000-mix-ac-heimspeichersystem?variant=53143304733019")};
constexpr Product p_sf4000mixac{TEXT("Zendure SolarFlow 4000 Mix AC+ ↗"),
    TEXT("https://miniminipower.com/products/zendure-solarflow-4000-mix-ac-heimspeichersystem?variant=53143416865115")};
constexpr Product p_streamgateway{TEXT("EcoFlow STREAM Gateway ↗"),
    TEXT("https://miniminipower.com/products/ecoflow-stream-gateway?variant=54203626488155")};
constexpr Product p_sf2400acplus{TEXT("Zendure SolarFlow 2400 AC+ ↗"),
    TEXT("https://miniminipower.com/products/zendure-solarflow-2400-ac-bidirektionaler-ac-batterie")};
constexpr Product p_sbmaxac{TEXT("Anker SOLIX Solarbank Max AC ↗"),
    TEXT("https://miniminipower.com/products/anker-solix-solarbank-max-ac-solo-ohne-smart-meter")};
constexpr Product p_pro{TEXT("Shelly Pro 3EM ↗"),
    TEXT("https://miniminipower.com/products/shelly-pro-3em-120a-v2")};
constexpr Product p_gen2{TEXT("Anker SOLIX Smart Meter Gen 2 ↗"),
    TEXT("https://miniminipower.com/products/anker-solix-smarter-zahler-gen-2")};
constexpr Product p_anker{TEXT("Anker SOLIX Smart Meter ↗"),
    TEXT("https://miniminipower.com/products/anker-solix-smarter-zahler-3-phasig-120a-fur-e1600-pro-plus")};

struct Selection
{
    const Product* items[4]{};
    int count=0;
    void add(const Product* item)
    {
        if(!item || count>=4) return;
        for(int i=0;i<count;++i) if(items[i]==item) return;
        items[count++]=item;
    }
    void meter(solar::meterchoice::Id id)
    {
        using Id=solar::meterchoice::Id;
        if(id==Id::Solix2) add(&p_gen2);
        if(id==Id::Solix) add(&p_anker);
        if(id==Id::ShellyPro) add(&p_pro);
    }
    void device(int unit,int kw=0)
    {
        // IDs match the invoice rows in SolarReport.cpp. Unknown products
        // and HIT models have no verified direct link.
        constexpr const Product* models[]={
            &p_hms,&p_hms4,&p_solix,&p_zen,&p_solix4,&p_hiX,&p_hiAC,&p_eco,
            nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,
            &p_eco5,&p_hms2000,nullptr,nullptr,&p_huawei15,&p_huawei15,
            &p_sxt500,&p_sf2400pro,&p_sxt500pro,&p_bdm600x
        };
        if(unit>=0 && unit<26) add(models[unit]);
        if(unit>=26 && unit<=29)
        {
            switch(kw)
            {
                case 5: add(&p_huawei5map0); break;
                case 6: add(&p_huawei6map0); break;
                case 8: add(&p_huawei8map0); break;
                case 10: add(&p_huawei10map0); break;
                case 12: add(&p_huawei12map0); break;
                default: return;
            }
        }
        if(unit==27) add(&p_luna7s1);
        if(unit==21 || unit==28) add(&p_luna14s1);
        if(unit==29) add(&p_luna21s1);
        if(unit==solar::solarbankMaxUnit) add(&p_sbmax);
        if(unit==solar::hms400) add(&p_hms400);
    }
    void order(const solar::Order& invoice,const solar::Build& build)
    {
        using Kind=solar::Supply;
        const bool kit=invoice.hasMeter() && solar::meterprice::lookup(invoice.unit,invoice.meterModel()).kit;
        const bool same=invoice.unit==build.unit && invoice.panel==build.panel;
        const bool nepKit=same && solar::flexkit::nep(build);
        for(int i=0;i<invoice.size;++i)
        {
            const auto& row=invoice.rows[i];
            if(row.amount<=0) continue;
            if(row.kind==Kind::Panel && same && solar::flexkit::spare(build)) add(&p_renepv);
            else if(row.kind==Kind::Device && nepKit) add(&p_nepFlex);
            else if(row.kind==Kind::Device && kit && row.cents==solar::meterprice::sb4.cents)
                add(&p_solix4kit);
            else if(row.kind==Kind::Device)
                device(invoice.unit==18 || invoice.unit==19?row.number:invoice.unit,row.number);
            else if(row.kind==Kind::Inverter) add(&p_hms4);
            else if(row.kind==Kind::Dock && row.number==0) add(&p_dock);
            else if(row.kind==Kind::SmartMeter && !kit)
            {
                const auto id=invoice.meterModel();
                if(id==solar::meterchoice::Id::Legacy && !invoice.meterLan && (invoice.unit==2 || invoice.unit==4 || invoice.unit==solar::solarbankMaxUnit))
                    add(&p_gen2); // same legacy delivery note as meterchoice::name
                else meter(id);
            }
        }
    }
    void change(const solar::UpgradeOffer& offer)
    {
        // Only the pending purchase, never the old device credited in the PDF.
        if(offer.addPanel()) return;
        const bool kit=solar::meterprice::exchange(offer).kit;
        if(offer.addAC())
        {
            constexpr const Product* ac[]={&p_streamac5000,&p_sf2400ac,&p_sf2400acplus,&p_sbmaxac,
                &p_sf3000mixac,&p_sf4000mixac,&p_streamac5000,&p_streamac5000};
            static_assert(std::size(ac)==solar::acStoreCount);
            constexpr const Product* sets[]={&p_sf2400ac2,&p_sf2400ac3,&p_sf2400ac4};
            add(offer.legacyACSet()?sets[offer.extraPacks-1]:ac[offer.acStore]);
            if(offer.streamACGateway()) add(&p_streamgateway);
        }
        else
        {
            if(kit) add(&p_solix4kit);
            else if(!offer.expansion()) device(offer.unit);
        }
        constexpr const Product* packs[]={nullptr,&p_bp2700,&p_bp5000,&p_ab2000l,&p_hb4020s,
            &p_stream5000,&p_sxtb500,&p_ab3000l,&p_bp7000,&p_ab3000x,&p_venusdext,&p_msa2};
        static_assert(std::size(packs)==solar::storagePackCount);
        const int pack=offer.newPack();
        if(!offer.legacyACSet() && offer.newPacks()>0 && pack>=0 && pack<solar::storagePackCount) add(packs[pack]);
        if(offer.newDock() && offer.dock==0) add(&p_dock);
        if(offer.commissionsMeter() && !kit) meter(offer.proposedMeter());
    }
    solarfront::Rect button(int i) const
    {
        return {323.f+404.f*(i%2),650.f+51.f*(i/2),i==count-1 && count%2?796.f:392.f,43.f};
    }
};

// The successful export opens a modal. While it owns input the selection
// cannot change. Use the same initial invoice or pending offer as the PDF.
inline Selection current(const ASolarPawn& P)
{
    Selection result;
    if(!P.MaterialsOpen || P.MaterialsFile.IsEmpty() || !P.SiteEnabled()) return result;
    const auto& G=P.Session;
    if(!G.paid) result.order(G.receipt,G.cfg);
    else if(P.AppView==6 && P.UpgradePlan!=solarupgrade::catalog::tigo &&
            P.UpgradeChoice>=0 && P.UpgradeChoice<G.upgradeCount())
        result.change(G.upgradeOffer(P.UpgradeChoice));
    return result;
}
}
#endif
