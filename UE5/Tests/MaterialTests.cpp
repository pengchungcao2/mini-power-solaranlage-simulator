#include "../Source/Solarwerk/SolarReport.h"
#include "../Source/Solarwerk/SolarModel.h"
#include "PVLegacyCases.h"
#include "../Source/Solarwerk/SolarTestBench.h"
#include "../Source/Solarwerk/SolarPdf.inl"
#include <cassert>
#include <cstdio>
#include <fstream>

namespace
{
using namespace solar;
using Text=std::string;
int documents=0;
Text readQuote(const Text& pdf)
{
    const auto start=pdf.find("%MPQUOTE1:")+10;
    const auto size=pdf.find('\n',start)-start;
    assert(start<32 && size<=16000 && size%4==0);
    constexpr std::string_view table="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    Text body;
    unsigned buffer=0,bits=0;
    for(auto at=start;at<start+size && pdf[at]!='=';++at)
    {
        const auto digit=table.find(pdf[at]);
        assert(digit<table.size());
        buffer=(buffer<<6)|unsigned(digit);
        bits+=6;
        if(bits>=8)
        {
            bits-=8;
            body+=char((buffer>>bits)&255);
        }
    }
    assert(body.size()<=12000 && pdf.find(report::paper::quoteComment(body))!=Text::npos);
    return body;
}
void blocked(const Text& body)
{
    assert(body.find("\nMPBLOCK1|")!=Text::npos && body.find("MPITEM1|")==Text::npos &&
           body.find("MPEND1|")==Text::npos);
}
void contains(const Text& pdf,const Text& label)
{
    double width=0.;
    if(pdf.find(report::paper::literal(label,false,width))==Text::npos)
    {
        std::fprintf(stderr,"Missing %s\n",label.c_str());
        assert(false);
    }
}
void checkLeads(const Text& pdf,const Game& g,const UpgradeOffer* pending=nullptr)
{
    // Historical stock and the proposed purchase share the PDF. Count real
    // material lines only, never a free-form route warning in the footer.
    int home=0,rack=0;
    for(int i=0;i<g.receipt.size;++i)
    {
        home+=int(g.receipt.rows[i].kind==Supply::AC);
        rack+=int(g.receipt.rows[i].kind==Supply::BatteryAC);
    }
    auto add=[&](const UpgradeOffer& q)
    {
        if(q.bought15()) ++(q.acStore>=0?rack:home);
    };
    for(const auto& item:g.upgrade.history) add(item);
    if(pending) add(*pending);
    auto rows=[&](const char* title)
    {
        int n=0;
        for(auto at=pdf.find(title);at!=Text::npos;at=pdf.find(title,at+1)) ++n;
        return n;
    };
    assert(rows("AC-Leitung zum Haus")==home && rows("AC-Leitung am Speicher")==rack);
}
void check(const Text& pdf,const char* path,int due,const Game& g,int prior=0,const UpgradeOffer* pending=nullptr)
{
    assert(pdf.starts_with("%PDF-1.4") && pdf.ends_with("%%EOF\n"));
    const auto tag=pdf.find("\n%MPQUOTE1:");
    assert(tag<32 && pdf.find("%MPQUOTE1:",tag+2)==Text::npos);
    const auto xref=std::stoull(pdf.substr(pdf.rfind("startxref\n")+10));
    assert(pdf.substr(xref,5)=="xref\n");
    for(auto marker:{"MINI POWER","miniminipower","mailto:","/URI","/JavaScript","https:","Restbudget"})
        assert(pdf.find(marker)==Text::npos);
    contains(pdf,"Alle Preise sind simuliert");
    contains(pdf,"Jolywood");
    checkLeads(pdf,g,pending);
    contains(pdf,prior?"Nur die geplante Erweiterung":"Summe der geplanten Anlage");
    contains(pdf,report::paper::num(due*.01)+" €");
    if(prior)
    {
        contains(pdf,"Geplante Erweiterung");
        contains(pdf,"Bestand im Spiel    "+report::paper::num(prior*.01)+" €");
        contains(pdf,"Mit Erweiterung    "+report::paper::num((prior+due)*.01)+" €");
    }
    std::ofstream out(path,std::ios::binary);
    out.write(pdf.data(),std::streamsize(pdf.size()));
    assert(out);
    ++documents;
}
struct Fixture
{
    Game g;
    Life h;
    Fixture(int unit,int count,Site site=Site::Garden)
    {
        g.cfg={site,0,unit,count};
        g.budgetCents=g.balanceCents=baseBudget;
        g.plan(true);
        assert(report::materials(g,h).empty());
        assert(g.cfg.count==count && g.reviewOrder());
        const auto before=g.balanceCents;
        const auto sheet=report::materials(g,h);
        check(sheet,unit?"materials-roof.pdf":"materials-plan.pdf",g.receipt.total,g);
        if(!unit) contains(sheet,"Hoymiles HMS-800-2WB");
        assert(report::materials(g,h,0).empty() && report::materials(g,h,-1,0).empty());
        assert(before==g.balanceCents && !g.paid && g.stage==Stage::Order && g.approveOrder());
        assert(report::materials(g,h).empty());
        g.stage=Stage::Work;
        g.step=Step::Finish;
        h.begin(g.cfg,g.settledPolicy,2027,3,1,7.25);
        h.running=false;
        h.setInvestment(g.receipt.total,0);
        assert(g.beginUpgrade());
        assert(report::materials(g,h).empty() && report::materials(g,h,g.upgradeCount()).empty());
        assert(report::materials(g,h,-1,g.cfg.count).empty() && report::materials(g,h,0,0).empty());
    }
    int find(int unit,int pack=-1,int dock=-1,int station=0) const
    {
        for(int i=0;i<g.upgradeCount();++i)
        {
            const auto o=g.upgradeOffer(i);
            if(o.unit==unit && o.pack==pack && o.dock==dock && o.station==station && !o.addPanel()) return i;
        }
        return -1;
    }
    void quote(int i,const char* path,const Text& label,bool buy=true)
    {
        assert(i>=0 && i<g.upgradeCount());
        const auto order=g.upgradeOffer(i);
        const auto funds=g.balanceCents;
        const auto history=g.upgrade.history.size();
        const auto energy=h.stored;
        const auto data=report::materials(g,h,i);
        check(data,path,order.dueCents,g,g.receipt.total+g.upgrade.spentCents,&order);
        contains(data,label);
        if(history) contains(data,"Nachrüstung 01");
        if(order.creditCents)
        {
            contains(data,"Gutschrift für");
            contains(data,report::paper::num(-order.creditCents*.01)+" €");
        }
        if(order.addAC()) contains(data,meterchoice::name(order.meterProfile(),order.proposedMeter()));
        if(order.addPanel())
        {
            contains(data,"Montagepaket");
            contains(data,std::to_string(g.cfg.count)+" + "+std::to_string(order.quantity)+" = "+
                std::to_string(g.cfg.count+order.quantity)+" Module");
            if(history>=5) contains(data,"/Count 2 ");
        }
        if(order.newPacks()) contains(data,order.packName());
        if(order.newDock()) contains(data,order.dockName());
        assert(g.balanceCents==funds && g.upgrade.history.size()==history && h.stored==energy);
        if(!buy) return;
        if(order.addPanel()) assert(g.confirmPanelPlan());
        assert(g.orderUpgrade(i) && report::materials(g,h,i).empty());
        for(int n=0;n<50 && g.upgrade.phase!=UpgradePhase::Done;++n) assert(g.nextUpgrade(h));
        assert(g.upgrade.phase==UpgradePhase::Done && g.nextUpgrade(h));
        assert(g.balanceCents==funds-order.dueCents && g.upgrade.history.size()==history+1);
    }
};
void mappedInitial()
{
    Game g;
    Life h;
    g.cfg={Site::Balcony,0,0,2};
    g.budgetCents=g.balanceCents=baseBudget;
    g.plan(true);
    assert(g.reviewOrder());
    const auto sheet=report::materials(g,h);
    check(sheet,"materials-mapped-initial.pdf",g.receipt.total,g);
    const auto body=readQuote(sheet);
    assert(body.starts_with("SOLARWERK / Erstinstallation\n"));
    assert(body.find("Stäubli")!=Text::npos && body.find("€")!=Text::npos);
    assert(body.ends_with("MPITEM1|51530527113563|2|27101\nMPITEM1|53638485508443|2|55103\n"
        "MPITEM1|51372966871387|1|11016\nMPITEM1|47116850954587|1|51202\n"
        "MPITEM1|47265970389339|4|31002\nMPEND1|5|10\n"));
    assert(body==readQuote(report::materials(g,h,-1,-1,1)));
    g.receipt.size--;
    blocked(readQuote(report::materials(g,h)));
    assert(!g.paid && g.balanceCents==baseBudget);
    // Even when only the trailer would cross the cap, no item or end
    // marker may survive. The UTF-8 amount and entire line stay intact.
    const Text prefix="SOLARWERK / Erstinstallation\nSumme der geplanten Anlage: 42,00 €\n";
    const Text tail="MPITEM1|51372966871387|1|11016\nMPEND1|1|1\n";
    const auto full=prefix+Text(12000-prefix.size()-tail.size()-1,'x')+'\n';
    assert(report::paper::quoteBody(full,tail)==full+tail);
    const auto cut=report::paper::quoteBody(full+"ä\n",tail);
    assert(cut==prefix+"Weitere Positionen siehe PDF.\nMPBLOCK1|TRUNCATED\n");
}
void mappedPanels()
{
    Game g;
    Life h;
    g.cfg={Site::Balcony,0,2,1};
    g.budgetCents=g.balanceCents=baseBudget;
    g.plan(true);
    assert(g.reviewOrder());
    // The recommended Gen 1 sensor isn't approved for automatic export.
    // Its separate price must survive in the PDF, without a partial cart.
    assert(g.selectMeter(meterchoice::Id::Solix) && g.receipt.groups[2]==83290);
    const auto solo=readQuote(report::materials(g,h));
    assert(solo.find("769,00 €")!=Text::npos && solo.find("63,90 €")!=Text::npos);
    blocked(solo);
    assert(g.approveOrder());
    g.stage=Stage::Work;
    g.step=Step::Finish;
    h.begin(g.cfg,g.settledPolicy,2027,3,1,7.25);
    h.running=false;
    h.setInvestment(g.receipt.total,0);
    assert(g.beginUpgrade() && g.setPanelSite(Site::Balcony) && g.setPanelQuantity(1));
    const auto index=g.upgradeCount()-1;
    const auto q=g.upgradeOffer(index);
    assert(q.addPanel() && q.cableCents==3490+2*mc4Pair);
    const auto pdf=report::materials(g,h,index);
    check(pdf,"materials-mapped-panels.pdf",q.dueCents,g,g.receipt.total,&q);
    const auto body=readQuote(pdf);
    assert(body.substr(body.find("MPITEM1|"))=="MPITEM1|51530527113563|1|27101\n"
        "MPITEM1|53638485508443|1|55103\nMPITEM1|47116850921819|1|51201\n"
        "MPITEM1|47265970389339|2|31002\nMPEND1|4|5\n");
    assert(g.upgradeOffer(index)==q && g.upgrade.history.empty());
}
void unavailableLead()
{
    Game g;
    Life h;
    auto& b=g.cfg;
    b={Site::Garden,0,3,2};
    g.budgetCents=g.balanceCents=baseBudget;
    g.plan(true);
    assert(b.acLead(b.outletAnchor()).state==aclead::State::Supplied && g.reviewOrder());
    const auto included=g.receipt;
    const auto original=report::materials(g,h);
    checkLeads(original,g);
    contains(original,"AC-Leitung zum Haus / 3 m");
    assert(g.reviseOrder());
    // Keep the entire PV layout unchanged. Only the outlet moves.
    Anchor outlet{Face::EG,300.,0.};
    const auto from=b.acOrigin(),to=b.homeOutlet(outlet);
    outlet.v=from.y+800.-std::abs(from.x-to.x)-std::abs(from.z-to.z);
    assert(b.setOutlet(outlet));
    const auto route=b.acLead(outlet);
    assert(std::abs(route.cm-800.)<1.e-7 && route.state==aclead::State::Unavailable);
    assert(route.allowed() && !route.number() && !route.cents && g.reviewOrder());
    assert(g.receipt.size+1==included.size && g.receipt.total==included.total);
    for(int k=0;k<4;++k) assert(g.receipt.groups[k]==included.groups[k]);
    for(int i=0;i<g.receipt.size;++i)
        assert(g.receipt.rows[i].kind!=Supply::AC && g.receipt.rows[i].kind!=Supply::BatteryAC);
    const auto pdf=report::materials(g,h);
    blocked(readQuote(pdf));
    assert(pdf.starts_with("%PDF-1.4") && pdf.ends_with("%%EOF\n"));
    checkLeads(pdf,g);
    contains(pdf,report::paper::num(included.total*.01)+" €");
    assert(g.approveOrder() && g.balanceCents==baseBudget-included.total);
    std::puts("PASS materials: Zendure at 8 m, no finished lead on the bill or PDF, unchanged total");
}
void hardware()
{
    Fixture f(0,2);
    auto& g=f.g;
    int ac=-1;
    for(int i=0;i<g.upgradeCount();++i) if(g.upgradeOffer(i).addAC() && g.acStoreFits(i,&f.h))
    {
        if(ac<0) ac=i;
        const auto q=g.upgradeOffer(i);
        if(q.streamACGateway())
        {
            const auto body=readQuote(report::materials(g,f.h,i));
            blocked(body);
            assert(body.find("EcoFlow STREAM Gateway")!=Text::npos);
            assert(body.find("MPBLOCK1|UNAVAILABLE")!=Text::npos);
        }
        if(q.acStore==1)
        {
            for(int extra=1;extra<=3;++extra)
            {
                assert(g.setUpgradePacks(i,9,extra));
                const auto offer=g.upgradeOffer(i);
                assert(offer.legacyACSet() && offer.afterWh==2880*(extra+1));
                const auto body=readQuote(report::materials(g,f.h,i));
                const auto& sku=retrofit::legacyACVariant(extra);
                assert(body.find(sku.name)!=Text::npos && body.find("12003")==Text::npos);
                assert(body.find(acStores[1].name)==Text::npos);
                blocked(body); // default meter not available as a cart line
            }
            assert(g.setUpgradePacks(i,9,0));
        }
        if(q.acStore==1 || q.acStore==2)
        {
            const auto body=readQuote(report::materials(g,f.h,i));
            assert(body.find(acStores[q.acStore].name)!=Text::npos);
            assert(body.find("12210")==Text::npos && body.find("12003")==Text::npos);
            blocked(body);
        }
    }
    f.quote(ac,"materials-ac.pdf","AC-Speicher",false);
    f.quote(f.find(2),"materials-swap.pdf","Gerätetausch");
    const auto pack=f.find(2,1);
    const auto body=readQuote(report::materials(g,f.h,pack));
    assert(body.starts_with("SOLARWERK / Erweiterung\n") && body.find("Bestand im Spiel")!=Text::npos);
    assert(body.substr(body.find("MPITEM1|"))=="MPITEM1|50392702779739|1|10012\nMPEND1|1|1\n");
    f.quote(pack,"materials-battery.pdf","Zusatzakku");
    f.quote(f.find(4,-1,0,1),"materials-pair.pdf","Weiteres Hauptgerät");
    f.quote(f.find(4,2,-1,1),"materials-peer.pdf","Zusatzakku");
    assert(g.panelLimit() && g.setPanelQuantity(1));
    f.quote(g.upgradeCount()-1,"materials-panels.pdf","Module");
    assert(g.cfg.count==3);
    assert(g.panelLimit() && g.setPanelQuantity(1));
    f.quote(g.upgradeCount()-1,"materials-multiple.pdf","Module",false);
    // Simulate an exceptionally long purchase ledger. The visible PDF must
    // retain every row even when the optional plain-text import is capped.
    const auto previous=g.upgrade.history.back();
    g.upgrade.history.resize(110,previous);
    const auto longList=report::materials(g,f.h,g.upgradeCount()-1);
    contains(longList,"Nachrüstung 110");
    const auto first=longList.find("%MPQUOTE1:")+10;
    const auto bytes=longList.find('\n',first)-first;
    assert(bytes>14000 && bytes<=16000 && bytes%4==0);
    const auto truncated=readQuote(longList);
    blocked(truncated);
    assert(truncated.ends_with("\nWeitere Positionen siehe PDF.\nMPBLOCK1|TRUNCATED\n"));
    assert(truncated.find("Nur die geplante Erweiterung")<truncated.find("Bestand im Spiel"));
    std::ofstream out("materials-truncated.pdf",std::ios::binary);
    out.write(longList.data(),std::streamsize(longList.size()));
    assert(out);
}
void branchPrices(int initial)
{
    Game g;
    Life h;
    g.cfg={Site::Tile,0,4,initial};
    g.budgetCents=g.balanceCents=baseBudget;
    g.plan(true);
    assert(g.reviewOrder() && g.approveOrder());
    g.stage=Stage::Work;
    g.step=Step::Finish;
    h.begin(g.cfg,g.settledPolicy,2027,3,1,7.25);
    h.running=false;
    h.setInvestment(g.receipt.total,0);
    assert(g.beginUpgrade());
    auto expand=[&](int panels,int two,int three,const Text& rates)
    {
        const auto before=g.balanceCents,spent=g.upgrade.spentCents;
        assert(g.setPanelQuantity(panels) && g.confirmPanelPlan());
        const int index=g.upgradeCount()-1;
        const auto q=g.upgradeOffer(index);
        assert(q.addPanel() && q.y2==two && q.y3==three && q.yCents==990*two+1490*three);
        Build next;
        assert(g.previewUpgrade(q,next));
        double length=0.;
        const auto wire=retrofit::panelWiring(g.cfg,next,length);
        const auto expected=q.panelCents+q.mountingCents+q.freightCents+wire+990*two+1490*three;
        assert(q.dueCents==expected && q.priceCents==expected && q.cableCents==wire+q.yCents);
        const auto list=report::materials(g,h,index);
        const auto planned=list.find("Geplante Erweiterung");
        assert(planned!=Text::npos);
        const auto detail=list.substr(planned);
        assert((detail.find("Y-Stecker 2 auf 1")!=Text::npos)==bool(two));
        assert((detail.find("Y-Stecker 3 auf 1")!=Text::npos)==bool(three));
        if(two){contains(detail,"9,90 €");contains(detail,report::paper::num(two*9.90)+" €");}
        if(three){contains(detail,"14,90 €");contains(detail,report::paper::num(three*14.90)+" €");}
        contains(detail,report::paper::num(expected*.01)+" €");
        const auto reportData=report::pdf(g,h);
        contains(reportData,"Y-Paare (+/-) "+rates+"   "+report::paper::num(q.yCents*.01)+" €");
        contains(reportData,report::paper::num(expected*.01)+" €");
        auto lab=std::make_unique<TestBench>();
        assert(lab->openUpgrade(g,h,6,index) && lab->upgradeCents()==expected);
        assert(g.balanceCents==before && g.upgrade.spentCents==spent);
        if(three) pvlegacy::mailOld(g,index);
        else assert(g.orderUpgrade(index));
        assert(!g.orderUpgrade(index));
        for(int n=0;n<70 && g.upgrade.phase!=UpgradePhase::Done;++n) assert(g.nextUpgrade(h));
        assert(g.upgrade.phase==UpgradePhase::Done && g.nextUpgrade(h));
        assert(g.balanceCents==before-expected && g.upgrade.spentCents==spent+expected);
        assert(g.upgrade.history.back()==q && g.cfg.count==q.panels+panels);
        std::printf("PASS Y %d -> %d: pairs %d/%d, Y %d cents, quote/PDF/comparison/payment %d cents.\n",
            q.panels,g.cfg.count,two,three,q.yCents,expected);
    };
    if(initial==4){expand(4,4,0,"4 × 2 auf 1");expand(4,0,4,"4 × 3 auf 1");}
    else expand(3,1,1,"1 × 2 auf 1 + 1 × 3 auf 1");
}
void optimizer()
{
    Fixture f(8,10,Site::Flat);
    auto& g=f.g;
    auto& h=f.h;
    for(int i=0;i<2;++i)
    {
        const auto q=g.tigoQuote(h,i);
        const auto data=report::materials(g,h,-1,i);
        check(data,i?"materials-second-tigo.pdf":"materials-tigo.pdf",q.priceCents,g,g.receipt.total+g.upgrade.spentCents);
        contains(data,"Tigo TS4-A-O");
        if(i) assert(data.find("(Optimierer) Tj")!=Text::npos);
        assert(g.installTigo(h,i) && report::materials(g,h,-1,i).empty());
    }
}
void huawei()
{
    int sets=0;
    for(int count:{12,16,20,28,36}) for(int packs=0;packs<=3;++packs)
    {
        Game g;
        Life home;
        auto& b=g.cfg;
        b.assignJob(int(Site::Tile));
        b.count=count;
        b.unit=mapSeries::first+packs;
        b.panel=0;
        b.widthStep=3;
        b.depthStep=2;
        g.budgetCents=g.balanceCents=baseBudget;
        g.plan(true);
        assert(b.count==count && b.unit==mapSeries::first+packs && g.reviewOrder());
        const auto pdf=report::materials(g,home);
        contains(pdf,"Huawei SUN2000-"+std::to_string(b.map0KW())+"K-MAP0");
        if(packs) contains(pdf,"LUNA2000-"+std::to_string(7*packs)+"-S1");
        else assert(pdf.find("LUNA2000")==Text::npos);
        contains(pdf,report::paper::num(b.map0Price()*.01)+" €");
        if(count==20 && packs==3) check(pdf,"materials-map.pdf",g.receipt.total,g);
        ++sets;
    }
    assert(sets==20);
    std::printf("MAP0 list variants verified %d/20.\n",sets);
}
}
static void meterKit()
{
    Game g;
    Life h;
    g.cfg={Site::Balcony,0,4,1};
    g.budgetCents=g.balanceCents=baseBudget;
    g.plan(true);
    assert(g.reviewOrder() && g.receipt.groups[2]==149890);
    const auto kit=readQuote(report::materials(g,h));
    assert(kit.find("1.498,90 €")!=Text::npos && kit.find("73,90 €")==Text::npos);
    blocked(kit);
    assert(g.selectMeter(meterchoice::Id::ShellyPro) && g.receipt.groups[2]==146900+10290);
    const auto separate=readQuote(report::materials(g,h));
    assert(separate.find("1.469,00 €")!=Text::npos && separate.find("102,90 €")!=Text::npos);
    assert(separate.find("1.498,90 €")==Text::npos);
}
int main()
{
    // These checks follow the installation's exact trace: no ageing of storage or modules.
    solar::TestBench::agingDefault=false;
    assert(report::paper::quoteComment("A")=="%MPQUOTE1:QQ==\n");
    assert(report::paper::quoteComment("AB")=="%MPQUOTE1:QUI=\n");
    assert(report::paper::quoteComment("€")=="%MPQUOTE1:4oKs\n");
    mappedInitial();
    mappedPanels();
    meterKit();
    unavailableLead();
    hardware();
    branchPrices(4);
    branchPrices(6);
    optimizer();
    huawei();
    assert(documents==14);
    std::printf("Material lists verified %d/14, plus truncated import. Pending upgrades exclude stock.\n",documents);
}
