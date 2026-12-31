#include "../Source/Solarwerk/SolarReport.h"
#include "../Source/Solarwerk/SolarModel.h"
#include "../Source/Solarwerk/SolarAuxiliary.h"
#include "../Source/Solarwerk/SolarEconomics.h"
#include "PVLegacyCases.h"
#include "../Source/Solarwerk/SolarPdf.inl"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <filesystem>

using namespace solar;
namespace
{
void start(Game& g,Life& l,int unit,int panels,int heading=0,Site site=Site::Tile,bool planned=false,Face rack=Face::Auto)
{
    g.cfg.assignJob(int(site));
    g.cfg.count=panels;
    g.cfg.headingDeg=heading;
    g.cfg.unit=unit;
    g.cfg.panel=0;
    g.cfg.widthStep=3;
    g.cfg.depthStep=2;
    if(planned)
    {
        HouseEditor edit;
        edit.begin(g.cfg);
        assert(edit.add(g.cfg,Item::Chimney) && edit.add(g.cfg,Item::Skylight));
        g.cfg.zone[g.cfg.zones++]={{Face::Roof,660.,0.},70.,80.};
        assert(edit.valid(g.cfg));
    }
    g.plan(true);
    if(rack!=Face::Auto)
    {
        // These coverage cases need the original long AC route. New
        // automatic plans deliberately try the nearest supplied cable.
        assert(rack==Face::Roof || rack==Face::Ground);
        g.cfg.mount=rack==Face::Roof?Anchor{Face::Roof,516.,-460.}:Anchor{Face::Ground,g.cfg.house().front-85.,0.};
        assert(g.cfg.layoutOK() && g.cfg.wireLength()>0.);
    }
    if(planned)
    {
        g.cfg.addBend(0);
        assert(g.cfg.lines[0].bends==1 && g.cfg.wireLength()>0.);
    }
    if(pvlegacy::overCurrent(g.cfg))
    {
        pvlegacy::reviewOld(g);
        pvlegacy::deliverOld(g);
    }
    else assert(g.reviewOrder() && g.approveOrder());
    g.tick(freightSeconds);
    for(int i=0;i<4;++i) { assert(g.openBox()); g.tick(boxSeconds); }
    assert(g.beginInstallation());
    for(int i=0;i<300 && !g.live();++i)
    {
        if(g.meterPending()) assert(g.meterAction(1));
        else if(g.step==Step::Climb) g.climb(g.cfg.rungs());
        else if(g.step==Step::Rising) g.tick(3.5);
        else if(g.batchable()) assert(g.crew()>0);
        else
        {
            if(g.wallTravel>0.) g.tick(1.);
            if(g.step==Step::Align) g.adjust(-g.shiftU,-g.shiftV,-g.skew);
            if(g.fastening() && !g.driver) g.tool();
            assert(g.use(true,1.,true)==Result::Ok);
        }
    }
    assert(g.reply(g.requiredReply())==Result::Ok && g.beginUpgrade());
    g.phone=false;
    l.begin(g.cfg,g.settledPolicy,2028,2,29,8.);
    l.setInvestment(g.receipt.total,g.upgrade.spentCents);
    l.autoEvents=false;
}
void save(const std::string& data,const char* path)
{
    assert(data.starts_with("%PDF-1.4") && data.ends_with("%%EOF\n"));
    std::ofstream out(path,std::ios::binary);
    out.write(data.data(),std::streamsize(data.size()));
    assert(out);
}
// An export must be safe to share with someone who never asked for a
// floor plan, city or appliance schedule. The PNG is drawn on Windows;
// its input ledger and the comma-delimited data are portable.
void exportCheck()
{
    const report::CardStyle colors{0xffffffffu,0xffeef3f7u,0xff16242eu,0xff5d6f7bu,0xff00a8eau,
                                  0xff0077b8u,0xffe6edf3u,0xff16242eu,0xff00a8eau,
        (std::filesystem::path(__FILE__).parent_path()/"../Content/Brand/MiniPower.png").wstring()};
    Game g;
    Life l;
    const auto empty=report::exportFiles(g,l,colors);
    assert(empty.pdf.empty() && empty.png.empty() && empty.csv.empty());
    start(g,l,2,4,0,Site::Tile,false,Face::Ground);
    const auto kit=auxiliary::plan(g,{2,1,0,0},&l);
    assert(kit.ready() && auxiliary::install(g,l,kit.order));
    l.advance(g.cfg,g.settledPolicy,3.25);
    const auto forecast=economics::Cache{}.live(g,g.settledPolicy,l);
    const auto files=report::exportFiles(g,l,colors);
    assert(files.pdf==report::pdf(g,l));
    assert(files.pdf.find(" von "+report::paper::num(g.cfg.totalStorage()*.001)+" kWh")!=std::string::npos);
    assert(files.csv.find(weather::names[g.cfg.city])==std::string::npos &&
           files.png.find(weather::names[g.cfg.city])==std::string::npos);
#ifdef _WIN32
    assert(files.png.starts_with("\x89PNG\r\n\x1a\n") && files.png.size()>10000);
    assert(files.png.substr(16,8)==std::string("\0\0\x04\x38\0\0\x05\x46",8)); // 1080 x 1350
    std::ofstream("Share.png",std::ios::binary)<<files.png;
#endif
    std::ofstream("Ledger.csv",std::ios::binary)<<files.csv;
    auto read=[](std::string_view csv)
    {
        std::vector<std::vector<std::string_view>> result;
        while(!csv.empty())
        {
            const auto nl=csv.find("\r\n");
            assert(nl!=std::string_view::npos);
            auto row=csv.substr(0,nl);
            csv.remove_prefix(nl+2);
            auto& cols=result.emplace_back();
            for(;;)
            {
                const auto comma=row.find(',');
                cols.push_back(row.substr(0,comma));
                if(comma==std::string_view::npos) break;
                row.remove_prefix(comma+1);
            }
            assert(cols.size()==17);
        }
        return result;
    };
    auto numeric=[](std::string_view value)
    {
        double n=0.;
        const char* end=value.data()+value.size();
        const auto parse=std::from_chars(value.data(),end,n);
        assert(parse.ec==std::errc{} && parse.ptr==end && std::isfinite(n));
        return n;
    };
    const auto rows=read(files.csv);
    assert(rows.size()==17 && rows[0][0]=="period" && rows[1][0]=="today" && rows[2][0]=="simulation_total");
    assert(rows[1][1]=="2028-02-29T08:00" && rows[1][2]=="2028-02-29T11:15");
    assert(std::abs(numeric(rows[2][11])-l.total.euro())<1.e-6);
    const auto& year=rows.back();
    assert(year[0]=="forecast_year" && year[1]==rows[1][2] && year[2]=="2029-02-28T11:15");
    assert(numeric(year[13])==g.cfg.householdWp() && numeric(year[14])==g.cfg.totalStorage());
    assert(forecast.valid && std::abs(numeric(year[15])-forecast.invested)<1.e-6 &&
           std::abs(numeric(year[11])-forecast.annual)<1.e-6 && std::abs(numeric(year[16])-forecast.years)<1.e-6);
    for(int col=3;col<=12;++col)
    {
        double sum=0.;
        for(int m=3;m<=15;++m)
        {
            assert(rows[m][0]=="forecast_month" && rows[m][1]==rows[m-1][2]);
            sum+=numeric(rows[m][col]);
        }
        assert(rows[15][2]==year[2] && std::abs(sum-numeric(year[col]))<.000008);
    }

    // Roll the recent-day ring over both a month and year boundary.
    l.begin(g.cfg,g.settledPolicy,2027,12,1,0.);
    l.autoEvents=false;
    l.advance(g.cfg,g.settledPolicy,31.*24.);
    const auto annual=report::exportFiles(g,l,colors,solartext::index("uk"));
    const auto archive=read(annual.csv);
    assert(archive.size()==47 && archive[1][1]=="2027-12-01T00:00" && archive[31][2]=="2028-01-01T00:00");
    assert(archive.back()[1]=="2028-01-01T00:00" && archive.back()[2]=="2029-01-01T00:00");
    for(int d=1;d<=31;++d)
    {
        assert(archive[d][0]=="closed_day" && archive[d][12].empty() && archive[d][2]==archive[d+1][1]);
        assert(std::abs(numeric(archive[d][3])-l.reading(32-d).pv)<1.e-6);
    }
    assert(std::abs(numeric(archive[33][11])-l.total.euro())<1.e-6 && l.days==31 && l.hour==0.);
    std::puts("Share: installation, PDF, CSV totals, monthly forecast, full history, leap day and partial months OK");
}
void mapReport()
{
    Game g;
    Life l;
    start(g,l,29,25);
    const auto data=report::pdf(g,l);
    const auto installed=data.find("INSTALLIERT    /    ");
    assert(installed!=std::string::npos);
    const auto title=data.find("Huawei SUN2000-10K-MAP0 + LUNA2000-21-S1",installed);
    // Same field reference as the microinverters, using MAP0 European efficiency.
    const double pct=100.*(1.-g.cfg.spec().conversion);
    assert(std::abs(pct-100.*(1.-.86*98.1/93.888))<1.e-9);
    assert(data.find("Systemverlust    "+report::paper::num(pct,2)+" %")!=std::string::npos);
    assert(data.find("Systemverlust    14 %")==std::string::npos);
    assert(title!=std::string::npos && title<data.find("endstream",installed));
    std::puts("MAP0: retrofit appendix identifies the installed 10K-MAP0 and LUNA2000-21-S1.");
}
void house()
{
    Game g;
    Life l;
    assert(report::pdf(g,l).empty());
    start(g,l,4,4);
    auto add=[&](bool panels)
    {
        int choice=-1;
        for(int i=0;i<g.upgradeCount();++i)
        {
            const auto o=g.upgradeOffer(i);
            if(panels?o.addPanel():o.pack==2) { choice=i; break; }
        }
        assert(choice>=0);
        if(panels) assert(g.setPanelQuantity(2) && g.confirmPanelPlan());
        assert(g.orderUpgrade(choice) && report::pdf(g,l).empty());
        for(int i=0;i<50 && g.upgrade.phase!=UpgradePhase::Done;++i) assert(g.nextUpgrade(l));
        assert(g.upgrade.phase==UpgradePhase::Done && g.nextUpgrade(l));
    };
    add(false); add(true);
    assert(l.previewDevice(g.cfg,l.items(),6,livingFloor(g.cfg)) && l.placeDevice(g.cfg));
    EVConfig ev;
    ev.enabled=true;
    ev.mode=EVMode::Cheap;
    assert(l.setEV(ev));
    l.advance(g.cfg,g.settledPolicy,121.*24.+5.75);
    const auto oldPV=l.total.pv,oldStorage=l.stored;
    const auto funds=g.balanceCents;
    const auto data=report::pdf(g,l);
    assert(g.balanceCents==funds && l.total.pv==oldPV && l.stored==oldStorage);
    assert(data.find("29.02.2028, 08:00 Uhr")!=std::string::npos && data.find("BP5000")!=std::string::npos);
    assert(data.find("Modulplan")!=std::string::npos && data.find("Draufsicht")!=std::string::npos);
    assert(data.find("Erstmontage")!=std::string::npos && data.find("Ausrichtung")!=std::string::npos);
    assert(data.find("Schornstein")!=std::string::npos && data.find("12,80")!=std::string::npos);
    assert(data.find("Stromkosten ohne PV")!=std::string::npos && data.find("06/2029")!=std::string::npos);
    assert(data.find("Y-Stecker 2 auf 1")!=std::string::npos && data.find("Computer")!=std::string::npos);
    assert(data.find("Gesamtrendite")!=std::string::npos && data.find("Prozentpunkten")!=std::string::npos);
    save(data,"Anlagenbericht.pdf");
    std::printf("House: %d panels, %d apps, %d upgrades, %.2f EUR invested, %.2f kWh PV, %.2f EUR saved\n",
        g.cfg.count,l.installed,g.upgrade.orders,(g.receipt.total+g.upgrade.spentCents)*.01,l.total.pv,l.total.euro());
    const auto consumed=l.total.app[6],today=l.today.app[6],demand=l.total.load;
    assert(l.removeDevice(6) && l.total.load==demand && l.removedCount[6]==1);
    assert(l.removedKWh[6]==consumed && l.removedTodayKWh[6]==today && today>0.);
    const auto record=report::pdf(g,l);
    assert(record.find("Entfernte Ger")!=std::string::npos && record.find("Computer")!=std::string::npos);
    save(record,"Historie.pdf");
    const int initial=g.receipt.total+g.upgrade.spentCents;
    l.advance(g.cfg,g.settledPolicy,365.*24.*6.);
    assert(l.paybackDay>0 && l.paybackMinute>=0 && l.paybackInvestmentCents==initial);
    const int first=l.paybackDay,minute=l.paybackMinute;
    add(false);
    assert(l.paybackDay==first && l.paybackMinute==minute && l.paybackInvestmentCents==initial);
    const auto amortized=report::pdf(g,l);
    assert(amortized.find("Investition zu diesem Datum")!=std::string::npos);
    save(amortized,"Amortisation.pdf");
    std::printf("History: %.3f kWh total, %.3f kWh today, first payback on day index %d minute %d for %d cents\n",
        consumed,today,first,minute,initial);
    l.historyComplete=false; l.startMinute=l.paybackDay=l.paybackMinute=-1; l.paybackInvestmentCents=0;
    const auto legacy=report::pdf(g,l);
    assert(legacy.find("Nicht erfasst")!=std::string::npos && legacy.find("keine genaue Startuhrzeit")!=std::string::npos);
}
void maximum()
{
    Game g;
    Life l;
    start(g,l,21,40);
    for(int i=0;l.installed<roomCapacity;++i)
    {
        assert(l.previewDevice(g.cfg,l.items(),12+i,livingFloor(g.cfg)));
        assert(l.placeDevice(g.cfg));
    }
    l.advance(g.cfg,g.settledPolicy,16.);
    const auto data=report::pdf(g,l);
    assert(data.find("Huawei SUN2000")!=std::string::npos && data.find("LUNA2000")!=std::string::npos);
    assert(data.find("Modulplan / Ziegeldach")!=std::string::npos);
    assert(data.find("String 4")!=std::string::npos && data.find("Leitungswege und Belegung")!=std::string::npos);
    assert(data.find("Ertragsprognose")!=std::string::npos && data.find("H1Z2Z2-K")!=std::string::npos);
    save(data,"Anlage40.pdf");
    std::printf("Maximum: %d panels, %d apps\n",g.cfg.count,l.installed);
    for(int i=0;i<35;++i)
    {
        const auto slot=l.installed-1;
        l.setMode(slot,1);
        l.advance(g.cfg,g.settledPolicy,.1);
        assert(l.removeDevice(slot));
        assert(l.previewDevice(g.cfg,l.items(),12+i,livingFloor(g.cfg)) && l.placeDevice(g.cfg));
    }
    const auto many=report::pdf(g,l);
    const auto history=many.find("Verbrauch bis zur Entfernung");
    assert(history!=std::string::npos && many.find("Verbrauch bis zur Entfernung",history+1)!=std::string::npos);
    save(many,"Historie40.pdf");
}
int paidDeliveries(const std::string& data)
{
    int rows=0;
    for(size_t i=0;(i=data.find("(Spedition)",i))!=std::string::npos;++i) ++rows;
    return rows;
}
void deliveryBreakdown()
{
    assert(delivery::countryIndex()==0);
    Game g;
    Life l;
    start(g,l,1,2,0,Site::Tile,false,Face::Ground);
    int kit=0;
    while(kit<g.upgradeCount() && g.upgradeOffer(kit).unit!=23) ++kit;
    assert(kit<g.upgradeCount() && g.setUpgradePacks(kit,7,3));
    const auto draft=report::materials(g,l,kit);
    assert(draft.find("SolarFlow 2400 Pro + 3")!=std::string::npos && draft.find("AB3000L")!=std::string::npos);
    assert(draft.find("2.039,00")!=std::string::npos && draft.find("469,00")==std::string::npos);
    assert(paidDeliveries(draft)==1 && draft.find("(MwSt.)")==std::string::npos);

    // Both Austrian purchases keep their VAT and shipping split even
    // after the player changes the destination for their next order.
    delivery::selectRelative(1);
    assert(std::string(delivery::countryCode())=="AT");
    g=Game{}; l=Life{};
    start(g,l,1,2,0,Site::Tile,false,Face::Ground);
    int tax=1980; // 20 percent of 99 EUR for the initial two panels.
    for(int i=0;i<g.receipt.size;++i) tax+=(g.receipt.rows[i].cents+2)/5;
    assert(g.receipt.freightCents()==9900 && g.receipt.charges().vat==tax);
    const int index=g.upgradeCount()-acStoreCount;
    const auto ac=g.upgradeOffer(index);
    const int net=129900+ac.cableCents;
    const int acTax=(net+4900+2)/5;
    assert(ac.addAC() && ac.acStore==0 && ac.pallet() && ac.charges().shipping==4900);
    assert(ac.charges().vat==acTax && ac.dueCents==net+4900+acTax && g.orderUpgrade(index,&l));
    for(int i=0;i<20 && g.upgrade.phase!=UpgradePhase::Done;++i) assert(g.nextUpgrade(l));
    assert(g.upgrade.phase==UpgradePhase::Done);
    delivery::selectRelative(-1);
    const auto data=report::pdf(g,l);
    const auto first=data.find("(MwSt.)"),second=data.find("(MwSt.)",first+1);
    assert(first<second && second!=std::string::npos && data.find("(MwSt.)",second+1)==std::string::npos);
    assert(paidDeliveries(data)==2 && data.find("99,00")!=std::string::npos && data.find("49,00")!=std::string::npos);
    assert(data.find(report::paper::num(tax*.01),first)<second);
    assert(data.find(report::paper::num(acTax*.01),second)!=std::string::npos);
    save(data,"Delivery-AT.pdf");
    std::puts("DE kit price and AT shipping, VAT and retained charges OK");
}
void credits()
{
    Game g;
    Life l;
    start(g,l,1,4,0,Site::Tile,false,Face::Roof);
    int swap=-1;
    for(int i=0;i<g.upgradeCount();++i)
    {
        const auto choice=g.upgradeOffer(i);
        if(choice.unit==4) swap=i;
        if(choice.includesMeter() && choice.unit==3)
        {
            assert(report::materials(g,l,i).find("Zendure Smart Meter 3CT")!=std::string::npos);
            assert(g.switchUpgradeMeter(i));
            assert(report::materials(g,l,i).find("Shelly Pro 3EM")!=std::string::npos);
        }
    }
    assert(swap>=0 && g.setUpgradePacks(swap,2,2));
    const auto combined=g.upgradeOffer(swap);
    assert(combined.extraCents==195800 && combined.bought15() && combined.cableCents==3790);
    assert(!combined.freightCents && combined.dueCents==149890+195800+3790-10950);
    assert(g.orderUpgrade(swap));
    for(int i=0;i<50 && g.upgrade.phase!=UpgradePhase::Done;++i) assert(g.nextUpgrade(l));
    const auto value=report::pdf(g,l);
    assert(value.find("AC-Leitung zum Haus / 15 m")!=std::string::npos && value.find("37,90")!=std::string::npos);
    assert(value.find("Gutschrift f")!=std::string::npos && value.find("-109,50")!=std::string::npos);
    assert(value.find("1.498,90")!=std::string::npos);
    // The heavy equipment upgrade is delivered free of charge.
    assert(paidDeliveries(value)==1 && value.find("99,00")!=std::string::npos);
    assert(value.find("Hoymiles HMS-1600")!=std::string::npos && value.find("Anker SOLIX Smart Meter")!=std::string::npos);
    assert(value.find("G1 / Anker SOLIX BP5000")!=std::string::npos &&
           value.find("979,00")!=std::string::npos && value.find("1.958,00")!=std::string::npos);
    assert(g.cfg.packs==2 && g.upgrade.spentCents==combined.dueCents);
    save(value,"Akkupaket.pdf");
    Game roof;
    Life home;
    start(roof,home,12,10);
    assert(roof.installTigo(home,5));
    const auto tigo=report::pdf(roof,home);
    assert(!paidDeliveries(tigo)); // Ten standard modules ship free.
    assert(tigo.find("Tigo TS4-A-O")!=std::string::npos && tigo.find("06*")!=std::string::npos);
    std::puts("Trade-in and Tigo OK");
}
void mixedSites()
{
    Game g;
    Life l;
    start(g,l,1,2,45);
    assert(g.setPanelSite(Site::Garden) && g.turnPanel(0,1) && g.confirmPanelPlan());
    int expansion=0;
    while(expansion<g.upgradeCount() && !g.upgradeOffer(expansion).addPanel()) ++expansion;
    assert(expansion<g.upgradeCount() && g.orderUpgrade(expansion));
    for(int i=0;i<50 && g.upgrade.phase!=UpgradePhase::Done;++i) assert(g.nextUpgrade(l));
    assert(g.upgrade.phase==UpgradePhase::Done && g.nextUpgrade(l));
    assert(g.cfg.panelSite(0)==Site::Tile && g.cfg.panelSite(2)==Site::Garden && g.cfg.angle(2)!=0);
    const auto data=report::pdf(g,l);
    assert(data.find("Garten   /   Draufsicht")!=std::string::npos && data.find("Ziegeldach   /   Draufsicht")!=std::string::npos);
    assert(data.find("14,92 A am MPP")!=std::string::npos && data.find("HMS-1600-4WB: 14 A")!=std::string::npos);
    assert(paidDeliveries(data)==2 && g.receipt.freightCents()==9900 && g.upgrade.history.back().freightCents==9900);
    save(data,"Standorte.pdf");
    std::puts("Roof and rotated garden array OK");
}
void independentCircuits()
{
    Game g;
    Life l;
    start(g,l,2,4,0,Site::Tile,false,Face::Ground);
    auto add=[&](int unit,int ac)
    {
        const auto plan=auxiliary::plan(g,{2,1,unit,ac},&l);
        assert(plan.ready() && auxiliary::install(g,l,plan.order));
        return plan.order.dueCents;
    };
    const int first=add(0,0);
    const int second=add(3,0);
    const int third=add(3,1);
    assert(g.upgrade.spentCents==first+second+third);
    const auto data=report::pdf(g,l);
    const auto both=data.find("Balkonkraftwerk und AC-Speicher");
    const auto head=data.find("Balkonkraftwerk",both+1);
    const auto ac=data.find("AC-Speicher am Hausnetz",head+1);
    const auto total=data.find("Investition nach Gutschriften",ac);
    assert(both<head && head<ac && ac<total && total!=std::string::npos && data.find("G0 / ")==std::string::npos);
    assert(data.find("AIKO A480",both)<head && data.find("Hoymiles HMS-800",both)<head);
    assert(data.find("EcoFlow STREAM AC 5000",both)<head && data.find("EcoFlow STREAM AC 5000",head)>total);
    assert(data.find("Zendure SolarFlow 800",head)<ac && data.find("AB3000X",ac)<total);
    assert(data.find("AIKO A480",head)>total && data.find("Zendure SolarFlow 800",ac)>total);
    assert(data.find(report::paper::num(g.cfg.householdWp()*.001)+" kWp installiert")!=std::string::npos);
    assert(data.find("1.600 W")!=std::string::npos && data.find(report::paper::num(g.cfg.totalStorage()*.001,3)+" kWh")!=std::string::npos);
    assert(data.find(report::paper::num(.01*(g.receipt.total+first+second+third)),total)!=std::string::npos);
    assert(paidDeliveries(data)==2); // Roof and balcony. Neither controller replacement adds a fee.
    save(data,"Balkonkraftwerk.pdf");
    std::puts("Independent PV and shared AC: joint bill, two swaps, original prices and total capacity OK");
}
void acRetrofit()
{
    const char* names[]={"EcoFlow STREAM AC 5000","AB3000X","SolarFlow 2400 AC+","Solarbank Max AC",
        "3000 Mix AC+","4000 Mix AC+","EcoFlow STREAM Gateway","EcoFlow STREAM Gateway"};
    const char* costs[]={"1.299,00","547,90","535,00","1.489,00","1.399,00","1.609,00","2.598,00","3.897,00"};
    static_assert(std::size(names)==acStoreCount && std::size(costs)==acStoreCount);
    for(int id=0;id<acStoreCount;++id)
    {
        Game g;
        Life l;
        start(g,l,1,2,0,Site::Tile,false,id>=4?Face::Ground:Face::Roof);
        const int index=g.upgradeCount()-acStoreCount+id;
        if(id) assert(g.switchUpgradeMeter(index));
        if(id==solarbankMaxAC)
        {
            assert(g.setUpgradePacks(index,bp7000Pack,2));
            // The original roof position with two BP7000 packs has a
            // 15.165 m AC route. A rejected offer must not produce a PDF.
            auto blocked=g.cfg;
            blocked.acStore=id;
            blocked.acStoreOffset=g.upgradeOffer(index).acStoreOffset;
            blocked.pack=bp7000Pack;
            blocked.packs=2;
            assert(blocked.acStoreLead(blocked.outletAnchor()).shortenCm()==17);
            assert(!g.acStoreFits(index,&l) && report::materials(g,l,index).empty());
            const int balance=g.balanceCents;
            assert(!g.orderUpgrade(index,&l) && g.balanceCents==balance);
            g=Game{}; l=Life{};
            start(g,l,1,2,0,Site::Tile,false,Face::Ground);
            assert(g.switchUpgradeMeter(index) && g.setUpgradePacks(index,bp7000Pack,2));
            const auto draft=report::materials(g,l,index);
            assert(g.upgradeOffer(index).bought15() && g.upgradeOffer(index).dueCents==405958+10290);
            for(const auto* line:{"Solarbank Max AC","AC / Anker SOLIX BP7000","1.489,00","1.266,34","2.532,68","AC-Leitung am Speicher / 15 m","37,90","102,90","4.162,48"})
                assert(draft.find(line)!=std::string::npos);
            assert(g.setUpgradePacks(index,bp7000Pack,0));
        }
        assert(g.upgradeOffer(index).acStore==id && g.orderUpgrade(index,&l));
        for(int i=0;i<20 && g.upgrade.phase!=UpgradePhase::Done;++i) assert(g.nextUpgrade(l));
        const auto data=report::pdf(g,l);
        assert(data.find("Hoymiles HMS-1600")!=std::string::npos && data.find(names[id])!=std::string::npos);
        assert(data.find("AC-Speicher")!=std::string::npos && data.find(costs[id])!=std::string::npos);
        assert(data.find("Gutschrift f")==std::string::npos);
        if(id)
        {
            const auto* meter=id>=solarbankMaxAC?g.cfg.meterName():"Shelly Pro 3EM";
            const auto first=data.find(meter);
            assert(first!=std::string::npos && data.find(meter,first+1)!=std::string::npos);
        }
        if(id==1) save(data,"AC-Speicher.pdf");
        if(id==solarbankMaxAC)
        {
            assert(g.nextUpgrade(l) && g.upgradeOffer(0).extendAC());
            const auto extra=report::materials(g,l,0);
            assert(extra.find("AC / Anker SOLIX BP7000")!=std::string::npos && extra.find("1.266,34")!=std::string::npos);
            assert(g.orderUpgrade(0,&l));
            for(int i=0;i<20 && g.upgrade.phase!=UpgradePhase::Done;++i) assert(g.nextUpgrade(l));
            const auto expanded=report::pdf(g,l);
            assert(expanded.find("14,000 kWh")!=std::string::npos && expanded.find("BP7000")!=std::string::npos);
            assert(expanded.find("1.489,00")!=std::string::npos && expanded.find("1.266,34")!=std::string::npos);
            const auto accessory=expanded.find("AC-Leitung am Speicher / 15 m");
            assert(accessory!=std::string::npos && expanded.find("37,90")!=std::string::npos);
            assert(expanded.find("Gutschrift f")==std::string::npos && g.upgrade.spentCents==275534+3790+10290);
            assert(paidDeliveries(expanded)==1); // Modules only, even after Max AC and BP7000 arrive.
            save(expanded,"MaxAC-BP7000.pdf");
        }
    }
    std::puts("AC retrofit reports: original inverter, 8 AC configurations and prices OK");
}
// The DWD input already contains the complete monthly sum. Even a
// 366-day outlook must report exactly that sum in its February column.
void localLeapOutlook()
{
    Game g;
    Life l;
    start(g,l,0,2);
    auto& local=g.cfg.localWeather;
    local.cell=17;
    local.source=g.cfg.city;
    local.latitude=52.52;
    local.longitude=13.405;
    local.year=2024;
    for(int m=0;m<12;++m)
    {
        local.ghi[m]=m==1?47.83:75.;
        local.dhi[m]=.5*local.ghi[m];
    }
    assert(local.valid());
    l.begin(g.cfg,g.settledPolicy,2028,1,1,0.);
    l.autoEvents=false;
    const auto pdf=report::pdf(g,l);
    // Unit 0 uses the Hoymiles cohort (6 units) relative to all 25 microinverters.
    const double pct=100.*(1.-.86*94.2/93.888);
    assert(std::abs(100.*(1.-g.cfg.spec().conversion)-pct)<1.e-9);
    assert(pdf.find("Systemverlust    "+report::paper::num(pct,2)+" %")!=std::string::npos);
    assert(pdf.find("Systemverlust    14 %")==std::string::npos);
    const auto feb=pdf.find("(02/2028) Tj");
    assert(feb!=std::string::npos);
    const auto march=pdf.find("(03/2028) Tj",feb);
    assert(march!=std::string::npos);
    const auto sun=pdf.find("("+report::paper::num(local.ghi[1])+") Tj",feb);
    assert(sun<march);
    assert(pdf.find("("+report::paper::num(11.*75.+local.ghi[1])+") Tj",march)!=std::string::npos);
    std::puts("DWD outlook: February and annual horizontal radiation conserved across leap day.");
}
void trialWeather()
{
    using Sky=energy::Irradiance;
    for(int unit:{0,1,2,6})
    {
        Game g;
        Life l;
        const int count=unit?4:1;
        start(g,l,unit,count);
        const auto spec=g.cfg.spec();
        const bool dc=unit==2;
        assert((spec.dcChargeW>0.)==dc && g.settledPolicy==Policy::Self);
        auto unlimited=spec;
        unlimited.acLimitW=1.e6;
        // Independent pre-limit reference. This year includes 29 Feb 2028.
        double typical=0.;
        for(int m=0;m<12;++m)
            for(int d=1;d<=Life::monthLength(2028,m+1);++d)
                typical+=energy::production(unlimited,m,nullptr,Sky::Typical,d).kWh();
        for(auto mode:{Sky::Typical,Sky::Sunny,Sky::Cloudy,Sky::Rain,Sky::Snow})
        {
            l.begin(g.cfg,g.settledPolicy,2027,6,30,11.25);
            l.autoEvents=false;
            l.setInvestment(g.receipt.total,g.upgrade.spentCents);
            assert(l.setWeatherTest(mode));
            l.advance(g.cfg,g.settledPolicy,3.25);
            const double remaining=l.weatherHours(),history=l.total.pv;
            auto next=l;
            next.advance(g.cfg,g.settledPolicy,366.*24.);
            assert(next.year==2028 && next.month==6 && next.day==30 && next.hour==14.5);
            double potential=typical;
            // Replace the remaining 20 h 45 min of the trial, starting
            // midway through a civil hour and expiring in the next month.
            if(mode!=Sky::Typical) for(int m:{5,6})
            {
                energy::MinuteDay baseline,trial;
                const int day=m==5?30:1;
                energy::production(unlimited,m,nullptr,Sky::Typical,day,nullptr,&baseline);
                energy::production(unlimited,m,nullptr,mode,day,nullptr,&trial);
                // Only [14:30, 24:00) on June 30 and [00:00, 11:15)
                // on July 1 are replaced. Each reading already integrates
                // the illuminated fraction of its own civil minute.
                for(int minute=m==5?14*60+30:0;minute<(m==5?1440:11*60+15);++minute)
                    potential+=(trial[minute].pv*(mode==Sky::Snow?.85:1.)-baseline[minute].pv)/60000.;
            }
            auto direct=l;
            direct.advance(g.cfg,Policy::Direct,366.*24.);
            const double capture=next.total.pv-direct.total.pv;
            if(dc) assert(capture>1. && capture<next.total.charge-l.total.charge);
            else assert(std::abs(capture)<1.e-7);
            const double loss=potential-(next.total.pv-history);
            if(count==1) assert(std::abs(loss)<1.e-8);
            else assert(loss>1.);
            const auto data=report::pdf(g,l);
            const auto label="Basis "+report::paper::num(efficiency::otherFactor,4)+" \xD7 EU  /  Vor AC-Limit "+report::paper::num(potential)+
                 " kWh  /  Abgeregelt "+report::paper::num(std::max(0.,loss))+" kWh";
            assert(data.find(label)!=std::string::npos);
            assert(data.find("Max. AC-Ausgang    800 W")!=std::string::npos);
            assert((data.find("PV inkl. DC-Ladung")!=std::string::npos)==dc);
            assert((data.find("Das AC-Limit gilt nur f")!=std::string::npos)==dc);
            if(dc && mode==Sky::Snow) save(data,"Direktladung.pdf");
            assert(l.weatherHours()==remaining && l.total.pv==history);
        }
    }
    std::puts("PV outlook: DC capture, AC storage, clipping, 5 weather modes, fractional month boundary and leap year OK");
}
}
int main()
{
    exportCheck();
    localLeapOutlook();
    deliveryBreakdown();
    independentCircuits(); mapReport(); house(); maximum(); credits(); mixedSites(); acRetrofit(); trialWeather();
    {
        Game studio;
        Life home;
        start(studio,home,4,10,30,Site::Tile,true);
        auto& d=studio.cfg.design;
        d.material=2; d.facade=4; d.roof=3; d.frame=2;
        home.begin(studio.cfg,studio.settledPolicy,2028,2,29,8.);
        const auto skin=report::pdf(studio,home);
        assert(skin.find("Klinker / Salbei")!=std::string::npos && skin.find("Grundriss im")==std::string::npos);
        save(skin,"Fassade.pdf");
        assert(d.restore(studio.cfg));
        d.floorStyle[0]=2; d.wallStyle[1]=4;
        home.begin(studio.cfg,studio.settledPolicy,2028,2,29,8.);
        assert(home.items()==int(d.apps.size()));
        const auto rooms=report::pdf(studio,home);
        assert(rooms.find("Klinker / Salbei")!=std::string::npos && rooms.find("Grundriss im Erdgeschoss")!=std::string::npos);
        assert(rooms.find("Nussbaum")!=std::string::npos && rooms.find("Essgruppe")!=std::string::npos);
        if(twoStoreys(studio.cfg)) assert(rooms.find("Grundriss im Obergeschoss")!=std::string::npos);
        save(rooms,"Hausatelier.pdf");
        assert(d.resize(studio.cfg,1160,1245));
        home.begin(studio.cfg,studio.settledPolicy,2028,2,29,8.);
        const auto resized=report::pdf(studio,home);
        assert(resized.find("11,60")!=std::string::npos && resized.find("12,45 m")!=std::string::npos);
        assert(resized.find("Sp")!=std::string::npos && resized.find("Schubladenschrank")!=std::string::npos);
        assert(resized.find("Treppe")!=std::string::npos);
        assert(std::abs(home.scheduledKWh()-home.backgroundKWh()-home.scheduledKWh(Face::OG)-
                        home.scheduledKWh(Face::EG))<1.e-6);
        save(resized,"Hausmasse.pdf");
        assert(d.resize(studio.cfg,1800,2400));
        home.begin(studio.cfg,studio.settledPolicy,2028,2,29,8.);
        for(int i=home.installed;i<roomCapacity;++i)
            assert(home.previewDevice(studio.cfg,home.items(),4,Face::EG) && home.placeDevice(studio.cfg));
        while(home.furnishings<furnitureCapacity)
            assert(home.previewDevice(studio.cfg,home.items(),nightstandKind,Face::EG) && home.placeDevice(studio.cfg));
        assert(home.items()==roomObjects);
        const auto packed=report::pdf(studio,home);
        assert(packed.find("Nachttisch")!=std::string::npos && packed.find("24,00 m")!=std::string::npos);
        save(packed,"Haus72.pdf");
    }
    for(auto id:{meterchoice::Id::TrackerIR,meterchoice::Id::ShellyPro})
    {
        Game selected;
        Life logged;
        selected.cfg.chooseMeter(id);
        start(selected,logged,4,4);
        const auto data=report::pdf(selected,logged);
        const auto first=data.find(selected.cfg.meterName());
        assert(selected.cfg.meterId==id && first!=std::string::npos &&
               data.find(selected.cfg.meterName(),first+1)!=std::string::npos);
    }
    Game g;
    Life l;
    start(g,l,4,10,30,Site::Tile,true);
    const auto plan=report::pdf(g,l);
    assert(plan.find("Dachfenster")!=std::string::npos && plan.find("Schornstein")!=std::string::npos);
    assert(plan.find("Sperrfl")!=std::string::npos && plan.find("Y-Paar 3 auf 1")!=std::string::npos);
    assert(plan.find("So nicht anschlie")!=std::string::npos && plan.find("28.02.2029, 08:00 Uhr")!=std::string::npos);
    save(plan,"Hindernisse.pdf");
    assert(l.dispatchMode(Policy::Reserve,40));
    g.settledPolicy=g.meter.policy=Policy::Reserve;
    assert(report::pdf(g,l).find("Reserve 40 %")!=std::string::npos);
    assert(l.dispatchMode(Policy::Self,80));
    g.settledPolicy=g.meter.policy=Policy::Self;
    // A user may mark the same region twice and leave the rear plane
    // clear of panels. Every rectangle must survive pagination.
    for(int i=1;i<maxZones;++i)
        g.cfg.zone[g.cfg.zones++]={{i==maxZones-1?Face::Rear:Face::Roof,i==maxZones-1?1540.:660.,
            i<3?0.:(i-7)*80.},68.,68.};
    assert(g.cfg.zonesOK() && g.cfg.layoutOK());
    const auto crowded=report::pdf(g,l);
    assert(crowded.find("Weitere Objekte")!=std::string::npos && crowded.find("H13")!=std::string::npos);
    save(crowded,"Sperren.pdf");
    Game flat;
    Life terrace;
    start(flat,terrace,1,3,15,Site::Flat);
    const auto roof=report::pdf(flat,terrace);
    assert(roof.find("Dachfenster")!=std::string::npos && roof.find("Ballastplatten")!=std::string::npos);
    save(roof,"Flachdach.pdf");
    Game apt;
    Life home;
    start(apt,home,0,2,0,Site::Balcony);
    const auto balcony=report::pdf(apt,home);
    assert(balcony.find("Balkontiefe")!=std::string::npos && balcony.find("Hauswand")!=std::string::npos);
    save(balcony,"Balkon.pdf");
    std::puts("Chimney, skylight, reserved area, warning, leap date, flat roof and balcony OK");
}
