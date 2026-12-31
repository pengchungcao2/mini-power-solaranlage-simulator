#include "SolarReport.h"
#include "SolarModel.h"
#include "SolarEconomics.h"
#include "SolarLabSpecs.h"
#include "SolarTariffPlan.h"
#include "SolarPdf.inl"
#include "SolarMaterialCart.inl"

namespace solar::report
{
namespace
{
using namespace paper;
using std::to_string;
static_assert(std::size(weather::names)==weather::cityCount);
constexpr const char* locations[]={"Gartenzaun","Balkon","Fassade","Garten","Flachdach","Ziegeldach","Solarpark"};
constexpr const char* surfaces[]={"Boden","Balkonboden","Außenwand","Dach","Dachrückseite","Innen, EG","Innen, OG","Montagefläche"};
constexpr const char* kits[]={"Haltebänder","KSENG 55103","LEVER Solar LV-B094","KSENG 55102","KSENG 55102","KSENG R059 55100","Solarfeld"};
constexpr const char* modules[]={"Jolywood JW-HD108N-R2 500 Wp","AIKO A480-MCE54Db 480 Wp",
    "Ulica UL-450M-108BDGN 450 Wp","RENEPV RFMM10NH6-250 250 Wp"};
constexpr const char* units[]={"Hoymiles HMS-800-2WB","Hoymiles HMS-1600-4WB","Anker SOLIX Solarbank 3 E2700 Pro",
    "Zendure SolarFlow 800 Pro 2","Anker SOLIX Solarbank 4 E5000 Pro","Hoymiles HiBattery 4020 X",
    "Hoymiles HiBattery 4020 AC","EcoFlow STREAM Ultra","Hoymiles HIT-10L-G3","Hoymiles HIT-12L-G3",
    "Hoymiles HIT-15L-G3","Hoymiles HIT-20L-G3","Hoymiles HIT-10L-G3 + 10 kWh","Hoymiles HIT-12L-G3 + 10 kWh",
    "Hoymiles HIT-15L-G3 + 10 kWh","Hoymiles HIT-20L-G3 + 10 kWh","EcoFlow STREAM 5000","Hoymiles HMS-2000-4WB",
    "2 × Hoymiles HMS-2000-4WB","Hoymiles HMS-800 + HMS-2000","Huawei SUN2000-15K-MB0",
    "Huawei SUN2000-15K-MB0 + LUNA2000-14-S1","SunEnergyXT 500","Zendure SolarFlow 2400 Pro","SunEnergyXT 500 PRO","NEP BDM-600X",
    "Huawei SUN2000-MAP0","Huawei SUN2000-MAP0 + LUNA2000-7-S1","Huawei SUN2000-MAP0 + LUNA2000-14-S1","Huawei SUN2000-MAP0 + LUNA2000-21-S1",
    "Anker SOLIX Solarbank MAX (AE111)","Hoymiles HMS-400-1T"};
constexpr const char* appliances[]={"Kühlschrank","Fernseher","Geschirrspüler","Waschmaschine","Stehlampe","Herd",
    "Computer","Ventilator","Trockner","Sofa","Bücherregal","Beistelltisch",
#define SOLAR_APPLIANCE(Key,Label,...) Label,
#include "SolarAppliances.inl"
#undef SOLAR_APPLIANCE
    "Doppelbett","Kleiderschrank","Essgruppe",
#define SOLAR_DECOR(Key,Label,...) Label,
#include "SolarDecorList.inl"
#undef SOLAR_DECOR
};
static_assert(std::size(appliances)==roomKinds && std::size(units)==deviceCount && std::size(modules)==panelCount);

Text euro(double euros) { return num(euros)+" €"; }
Text cash(int cents) { return euro(cents*.01); }
Text energyValue(double kwh) { return num(kwh)+" kWh"; }
Text reading(double kwh) { return kwh>0. && kwh<.0005?"< 0,001":num(kwh,3); }
Text date(int y,int m,int d) { return pad(d)+"."+pad(m)+"."+pad(y,4); }
Text timeOf(int minutes) { return pad(minutes/60)+":"+pad(minutes%60); }
Text recordedDate(const Life& l,int dayIndex,int minute,bool iso=false)
{
    // Both indices count midnight boundaries. Whole Gregorian cycles can
    // be skipped without approximating elapsed years as 365 days each.
    const int ago=std::max(0,l.days-dayIndex);
    int y=l.year-400*(ago/146097),m=l.month,d=l.day-ago%146097;
    while(d<=0 && y>0)
    {
        if(--m<1) { m=12; --y; }
        d+=Life::monthLength(y,m);
    }
    if(iso)
    {
        if(y<=0) return {};
        const auto day=pad(y,4)+"-"+pad(m)+"-"+pad(d);
        return minute<0?day:day+"T"+timeOf(minute);
    }
    const auto value=y>0?date(y,m,d):"Tag "+to_string(dayIndex+1);
    return minute>=0?value+", "+timeOf(minute)+" Uhr":value;
}
Text timestamp(const Life& clock)
{
    return recordedDate(clock,clock.days,Life::minuteOfDay(clock.hour),true);
}
Text point(V p) { return num(p.x*.01)+" / "+num(p.y*.01)+" / "+num(p.z*.01); }
Text unitName(int model,int kw)
{
    if(!mapSeries::has(model) || kw<=0) return units[model];
    const int modulesInTower=model-mapSeries::first;
    return "Huawei SUN2000-"+to_string(kw)+"K-MAP0"+
        (modulesInTower?" + LUNA2000-"+to_string(7*modulesInTower)+"-S1":Text());
}
Text initialPart(const PurchaseLine& line,const Order& o,Site site)
{
    constexpr const char* parts[]={"","","Halteband","Mittelklemme","Endklemme","Rahmenschraube",
        "Wandanker","Teleskoparm","Dachhaken","Schienenprofil","Profilverbinder","Schienenbefestigung",
        "Leitungsclipsatz","Ballastträger","J-Haken","Kurzschiene","Ballastplatte"};
    static_assert(std::size(parts)==int(Supply::Device));
    switch(line.kind)
    {
    case Supply::Panel:
        if(o.unit==hms400 && o.panel==3 && line.amount==1)
            return "2 × RENEPV 250 Wp   ·   1 montiert · 1 Reserve";
        return modules[o.panel];
    case Supply::Mount: return Text("Montageset  /  ")+kits[int(site)];
    case Supply::Device: return unitName(o.unit==18 || o.unit==19?line.number:o.unit,line.number);
    case Supply::Inverter: return units[1];
    case Supply::SmartMeter: return meterchoice::name(o.unit,o.meterModel(),o.meterLan);
    case Supply::Dock: return interconnects[line.number].name;
    case Supply::Connector: return "Stäubli MC4-Evo 2  /  Paar";
    case Supply::YBranch: return "Y-Stecker "+to_string(line.number)+" auf 1  /  Paar (+ und -)";
    case Supply::DC: return "NEUT 6 mm²  /  Rot und Schwarz je "+to_string(line.number)+" m";
    case Supply::AC:
    case Supply::BatteryAC:
    {
        const Text label=line.kind==Supply::AC?"AC-Leitung zum Haus":"AC-Leitung am Speicher";
        if(line.byLength()) return label;
        return label+" / "+num(aclead::metres(line.number),line.number==150?1:0)+" m";
    }
    case Supply::Fixing: if(site==Site::Garden || site==Site::Flat) return "Fußbefestigung"; break;
    default: break;
    }
    return line.kind<Supply::Device?parts[int(line.kind)]:"Zubehör";
}

// The scaled plans follow on separate pages. Include a compact overview
// below the yield ledger only when its module numbers remain readable.
constexpr const char* blue="0.147 0.28 0.464";
constexpr const char* amber="0.99 0.68 0.14";
int originalCount(const Order& receipt)
{
    int original=0;
    for(int k=0;k<receipt.size;++k)
        if(receipt.rows[k].kind==Supply::Panel) original+=receipt.rows[k].amount;
    return original;
}
struct PlanPoint
{
    double x,y;
    PlanPoint operator+(PlanPoint q) const { return {x+q.x,y+q.y}; }
    PlanPoint operator-(PlanPoint q) const { return {x-q.x,y-q.y}; }
    PlanPoint operator*(double k) const { return {x*k,y*k}; }
};
void shape(Page& p,const char* fill,std::initializer_list<PlanPoint> corners)
{
    p.code+=Text(fill)+" rg ";
    bool first=true;
    for(const auto pt:corners)
    {
        p.code+=decimal(pt.x)+" "+decimal(842.-pt.y)+(first?" m ":" l ");
        first=false;
    }
    p.code+="h f\n";
}
void plan(Page& output,const Build& b,const Order& receipt,int top)
{
    const int height=703-top-40;
    if(height<104) return;
    const auto original=originalCount(receipt);
    std::vector<Site> faces;
    bool horizontal=false;
    for(int i=0;i<b.count;++i)
    {
        const auto site=b.panelSite(i);
        if(std::find(faces.begin(),faces.end(),site)==faces.end()) faces.push_back(site);
        if(!b.panelVertical(i)) horizontal=true;
    }
    if(faces.empty() || faces.size()>3 || !original) return;
    Page p;
    p.text(38,top+27,"Modulplan",13,146,ink,true);
    int legendX=195;
    auto swatch=[&](const char* color,const Text& label)
    {
        p.box(legendX,top+19,9,9,color);
        p.text(legendX+14,top+27,label,9.5,90,slate);
        legendX+=108;
    };
    swatch(green,"Erstmontage");
    if(original<b.count) swatch(blue,"Nachrüstung");
    if(horizontal)
    {
        const PlanPoint a{legendX+5.,top+24.};
        shape(p,amber,{a+PlanPoint{-5.,-4.},a+PlanPoint{5.,-4.},a+PlanPoint{0.,4.}});
        p.text(legendX+14,top+27,"Ausrichtung",9.5,94,slate);
    }
    const auto width=527./double(faces.size())-8.;
    double left=38.;
    for(auto site:faces)
    {
        const bool front=site==Site::Balcony || site==Site::Wall || site==Site::Fence;
        auto project=[front](V v)->PlanPoint { return {v.y,front?-v.z:-v.x}; };
        double x0=1.e9,y0=1.e9,x1=-1.e9,y1=-1.e9;
        for(int i=0;i<b.count;++i) if(b.panelSite(i)==site)
        {
            for(double u:{-.5,.5}) for(double v:{-.5,.5})
            {
                const auto a=project(b.local(i,b.panelHeight(i)*u,b.panelWidth(i)*v,0.));
                x0=std::min(x0,a.x); x1=std::max(x1,a.x);
                y0=std::min(y0,a.y); y1=std::max(y1,a.y);
            }
        }
        if(x1<=x0 || y1<=y0) return;
        const double scale=std::min((width-36.)/(x1-x0),(height-49.)/(y1-y0));
        const double y=top+40.;
        const PlanPoint center{left+.5*width,y+.5*(height+19.)};
        const PlanPoint middle{.5*(x0+x1),.5*(y0+y1)};
        p.box(left,y,width,height,fog);
        const Text view=front?"Front":"Draufsicht";
        p.text(left+11,y+19,Text(locations[int(site)])+"   /   "+view,9.5,width-(front?65.:59.),ink,true);
        if(front)
        {
            constexpr const char* headings[]={"Süd","SW","West","NW","Nord","NO","Ost","SO"};
            p.amount(left+width-11,y+19,headings[((b.headingDeg%360+360+22)/45)%8],39,green,true,9.5);
        }
        else
        {
            const double angle=b.headingDeg*rad;
            const PlanPoint north{-std::sin(angle),-std::cos(angle)},side{-north.y,north.x};
            const PlanPoint hub{left+width-34.,y+15.};
            shape(p,ink,{hub+north*10.,hub-side*4.-north*4.,hub,hub+side*4.-north*4.});
            p.text(hub.x+12,y+19,"N",9,13,ink,true);
        }
        for(int i=0;i<b.count;++i) if(b.panelSite(i)==site)
        {
            const auto c=center+(project(b.center(i))-middle)*scale;
            const auto side=project(b.sideAxis(i));
            const auto projected=project(b.upAxis(i));
            const auto length=std::hypot(projected.x,projected.y);
            const auto halfWidth=.5*b.panelWidth(i)*scale-1.;
            const auto halfHeight=.5*b.panelHeight(i)*scale*length-1.;
            if(halfWidth<10. || halfHeight<(front?10.:14.)) return;
            const auto up=projected*(1./length);
            const auto u=up*halfHeight,v=side*halfWidth;
            const bool added=i>=original;
            shape(p,added?blue:green,{c-u-v,c+u-v,c+u+v,c-u+v});
            const double font=std::clamp(std::min(halfWidth,halfHeight)*.55,9.,15.);
            if(halfWidth>=20. && halfHeight>=19.)
            {
                const auto grid=added?"0.238 0.365 0.555":"0.112 0.505 0.414";
                for(double k:{-.62,.62})
                {
                    const auto h=c+u*k,w=c+v*k;
                    shape(p,grid,{h-v,h+v,h+v+up*.55,h-v+up*.55});
                    shape(p,grid,{w-u,w+u,w+u+side*.55,w-u+side*.55});
                }
            }
            p.text(c.x-.556*font,c.y+.35*font,pad(i+1),font,19,white,true);
            if(!front)
            {
                const double size=std::min(5.,halfHeight*.22);
                const auto tip=c-u+up*1.6;
                const auto tail=tip+up*(1.28*size);
                shape(p,amber,{tip,tail+side*size,tail-side*size});
            }
        }
        left+=width+8.;
    }
    output.code+=p.code;
}

// One time series for the PDF table, CSV and share card. A rolling
// anniversary year may have two different slices of the same month.
struct Forecast
{
    struct Period
    {
        Text title,from,until;
        double sun,bill;
        Life::Reading energy;
    };
    std::vector<Period> months;
    Period annual;
};

struct Book
{
    const Game& g;
    const Life& l;
    const Build& b;
    // Every comparison in this document starts at the same save instant.
    // Keep that one annual baseline local to this report worker.
    economics::Cache cache;
    economics::Report cost;
    Forecast forecast;
    std::vector<Page> pages;
    Text stamp,materialText;
    bool materialsOnly=false;
    Book(const Game& game,const Life& home,bool parts=false) : g(game),l(home),b(g.cfg),materialsOnly(parts)
    {
        if(materialsOnly)
        {
            stamp=Text(locations[int(b.site)])+"    /    "+to_string(b.count)+(b.count==1?" Modul":" Module");
            return;
        }
        cost=cache.live(g,g.settledPolicy,l);
        stamp=recordedDate(l,l.days,Life::minuteOfDay(l.hour));
    }
    Page& page(const Text& headline,const Text& subtitle)
    {
        pages.emplace_back();
        auto& p=pages.back();
        p.box(0,0,595,6,green);
        for(int i=0;i<4;++i) p.box(38+9*(i%2),29+9*(i/2),7.3,7.3,i==1?gold:green);
        p.text(63,41,materialsOnly?"SOLARWERK":"MINI POWER",11,95,ink,true);
        p.text(155,41,materialsOnly?"SPIELSIMULATION":"ANLAGENBERICHT",9,130,slate);
        p.amount(557,41,materialsOnly?stamp:Text(weather::names[b.city])+"    /    "+stamp,248,slate,false,9.5);
        p.text(38,85,headline,25,519,ink,true);
        p.text(38,109,subtitle,10.5,519,slate);
        return p;
    }
    void summary()
    {
        const auto& t=l.total;
        auto& p=page("Strombilanz und Kosten","Zeitraum vom "+recordedDate(l,0,l.startMinute)+" bis "+stamp+
            "    /    Simulationstag "+num(l.days+1,0));
        p.box(38,131,519,100,ink);
        const double supplied=std::max(0.,t.load-t.unmet);
        const auto saving=cost.valid?euro(cost.saved):euro(t.euro());
        auto key=[&](int x,const Text& title,const Text& value,const Text& detail,const char* tint)
        {
            p.text(x,155,title,10,148,mint,true);
            p.text(x,188,value,21,148,tint,true);
            p.text(x,212,detail,9,148,white);
        };
        key(54,"Solarertrag",energyValue(t.pv),num(b.householdWp()*.001,2)+" kWp installiert",white);
        key(225,"Eigenversorgung",energyValue(t.used),supplied>0.?num(t.used/supplied*100.,1)+" % des Verbrauchs":"Noch kein Verbrauch",white);
        key(398,"Stromkosten gespart",saving,"Seit Simulationsbeginn",gold);
        p.text(38,262,"Stromversorgung",14,300,ink,true);
        p.amount(557,262,energyValue(supplied)+" verbraucht",220,green,true,11);
        const double self=supplied>0.?std::clamp(t.used/supplied,0.,1.):0.;
        p.box(38,275,519,12,supplied>0.?edge:fog);
        p.box(38,275,519*self,12,green);
        p.box(38,301,7,7,green);
        p.text(52,308,"Eigener Strom    "+energyValue(t.used),10,239);
        p.box(309,301,7,7,edge);
        p.text(323,308,"Netzbezug    "+energyValue(t.gridIn),10,234);
        p.text(38,350,"Energiebilanz",14,200,ink,true);
        p.text(314,350,"Wirtschaftlichkeit",14,230,ink,true);
        p.line(363);
        const auto& d=l.today;
        auto row=[&](int n,const Text& title,double a,double value)
        {
            const int y=404+23*n;
            if(n%2==0) p.box(38,y-15,255,21,fog);
            p.text(44,y,title,9.5,104);
            p.amount(211,y,num(a),59,slate,false,9.5);
            p.amount(286,y,num(value),67,ink,true,9.5);
        };
        p.text(44,382,"kWh",9,80,slate,true);
        p.amount(211,382,"Heute",65,slate,true,9);
        p.amount(286,382,"Gesamt",65,slate,true,9);
        row(0,b.spec().dcChargeW>0.?"PV inkl. DC-Ladung":"Erzeugung",d.pv,t.pv);
        row(1,"Selbst genutzt",d.used,t.used);
        row(2,"Verbrauch",d.load-d.unmet,supplied);
        row(3,"Netzbezug",d.gridIn,t.gridIn);
        row(4,"Einspeisung",d.gridOut,t.gridOut);
        row(5,"Akku geladen",d.charge,t.charge);
        row(6,"Akku entladen",d.discharge,t.discharge);
        row(7,"Nicht gedeckt",d.unmet,t.unmet);
        auto money=[&](int n,const Text& title,const Text& value,bool accent=false)
        {
            const int y=382+23*n;
            if(accent) p.box(314,y-15,243,21,fog);
            p.text(320,y,title,9.5,139,accent?green:ink,accent);
            p.amount(551,y,value,91,accent?green:ink,true,9.5);
        };
        money(0,"Erstkauf",cash(g.receipt.total));
        money(1,"Nachrüstung nach Gutschrift",cash(g.upgrade.spentCents));
        money(2,cost.missingCost?"Zwischensumme":"Investition",cost.valid?euro(cost.invested):"k. A.",true);
        money(3,"Netzstromkosten",euro(t.gridCost()));
        money(4,"Ersparnis",saving);
        money(5,"Saldo nach Investition",cost.missingCost?"Kosten offen":cost.valid?euro(cost.net):"k. A.",true);
        money(6,"Prognose pro Jahr",cost.valid?euro(cost.annual):"k. A.");
        money(7,"Amortisationszeit",cost.missingCost?"Kosten offen":cost.valid && cost.years>=0.?num(cost.years,1)+" Jahre":"k. A.");
        money(8,"Restlaufzeit bis Amortisation",cost.missingCost?"Kosten offen":!cost.valid?"k. A.":cost.paidOff?"Erreicht":
            cost.left>=0.?num(cost.left,1)+" Jahre":"k. A.",true);
        const bool reached=!cost.missingCost && l.paybackDay>=0 && l.paybackMinute>=0 && l.paybackInvestmentCents>0;
        p.text(38,589,"Amortisation erstmals erfasst",9,124,slate);
        p.amount(288,589,cost.missingCost?"Kosten offen":reached?recordedDate(l,l.paybackDay,l.paybackMinute):
            l.historyComplete && !cost.paidOff?"Noch nicht erreicht":"Nicht erfasst",122,ink,true,9.5);
        if(reached) money(9,"Investition zu diesem Datum",cash(l.paybackInvestmentCents));
        else money(9,"Noch zu amortisieren",cost.missingCost?"Kosten offen":cost.valid?euro(cost.remaining):"k. A.");
        p.box(38,606,519,37,fog);
        p.text(50,629,"Speicherstand    "+energyValue(l.stored*.001)+" von "+energyValue(b.totalStorage()*.001),10,275,green,true);
        p.amount(546,629,"Vermiedene Emissionen    "+num(t.co2(),1)+" kg CO2",218,green,true,10);
        p.text(38,674,"Wie die Schätzung entsteht",13,470,ink,true);
        p.text(38,696,"Der Saldo ist die bisherige Stromkostenersparnis abzüglich der Investition. Netzstrom kostet "+
            num(Life::tariff*100.,2)+" ct/kWh.",9.5,519,slate);
        p.text(38,712,"Ein gesonderter Autotarif gilt, falls eingestellt. Die Einspeisung erzielt im Spiel keine Erlöse.",9.5,519,slate);
        p.text(38,728,"Die Prognose simuliert ein Jahr mit der aktuellen Anlage und den heutigen Nutzungsplänen ohne neue Störungen.",9.5,519,slate);
        p.text(38,744,cost.missingCost?"Zählerpreis offen · Kosten unvollständig":
            "Die einfache Amortisationszeit teilt die Investition durch die prognostizierte jährliche Ersparnis.",9.5,519,slate);
        p.text(38,760,"Zinsen, Alterung und Wartung sind nicht enthalten. Die Werte beruhen auf Spielpreisen und modelliertem Wetter.",9.5,519,slate);
        if(reached) p.text(38,776,"Die erste erfasste Amortisation bezieht sich auf den damaligen Kaufpreis. Weitere Käufe können den Saldo ändern.",9,519,slate);
        else if(l.startMinute<0) p.text(38,776,"Der ältere Spielstand enthält keine genaue Startuhrzeit.",9,519,slate);
    }
    void installation()
    {
        constexpr const char* modes[]={"Eigenverbrauch","Reserve","Direktversorgung"};
        auto& first=page("Installierte Anlage",Text(locations[int(b.site)])+"    /    "+to_string(b.count)+
            " × "+modules[b.panel]+"    /    "+num(b.watts()*b.count*.001,2)+" kWp");
        first.box(38,128,519,63,fog);
        first.text(50,150,Text("Technik    /    ")+surfaces[int(b.unitAnchor().face)],12,276,ink,true);
        const Text reserveLabel=g.settledPolicy==Policy::Reserve && b.totalStorage()>0
            ?" "+to_string(l.reservePercent)+" %":"";
        first.amount(545,150,Text("Betriebsart    /    ")+modes[int(g.settledPolicy)]+reserveLabel,206,green,true,10);
        first.text(50,174,"Max. AC-Ausgang    "+num(b.householdLimitW(),0)+" W",10,154);
        first.text(214,174,"Speicher    "+num(b.totalStorage()*.001,3)+" kWh",10,170);
        const auto cable=b.wireLength()+(b.balconyUnit>=0?b.balconySystem().wireLength():0.);
        first.amount(545,174,cable>=0.?"DC-Wege    "+num(cable*.01)+" m":"DC-Wege    k. A.",152,ink,false,10);
        if(b.design.changed() && !b.design.custom && b.design.valid(b))
            first.text(39,203,exteriorDetails(),9.,516,slate);
        int y=219;
        auto device=[&](const Text& name,const Text& value,bool primary=false)
        {
            first.text(39,y,name,10.5,338,primary?ink:slate,primary);
            first.amount(556,y,value,165,primary?green:slate,primary,10);
            y+=19;
        };
        for(int s=0;s<b.stationCount();++s)
        {
            device("G"+to_string(s+1)+"     "+unitName(b.stationUnit(s),b.map0KW()),num(b.stationWh(s)*.001,3)+" kWh",true);
            const int n=b.hasACStore()?0:b.stationPacks(s);
            const Text extra=n?to_string(n)+" × "+storagePacks[b.stationPack(s)].name:"";
            device("         Position    "+point(b.unitAt(0.,b.stationOffset(s),0.))+" m",extra);
        }
        if(b.unit==6) device(units[1],"Mikrowechselrichter");
        if(b.balconyUnit>=0)
        {
            const auto second=b.balconySystem();
            device(Text("Balkonkraftwerk    /    ")+units[second.unit],num(second.storage()*.001,3)+" kWh",true);
            device("         "+to_string(second.count)+" × "+modules[second.panel],
                   num(second.count*second.watts()*.001,2)+" kWp");
        }
        if(b.sharedStore>=0)
        {
            const auto& ac=acStores[b.sharedStore];
            device(Text("AC     ")+ac.name,num(ac.wh*.001,3)+" kWh",true);
            device("         Position    "+point(auxiliary::rack(b).acAt(0.,0.,0.))+" m","AC-Speicher am Hausnetz");
        }
        if(b.hasACStore())
        {
            const auto& ac=acStores[b.acStore];
            device(Text("AC     ")+ac.name,num(b.acStorageWh()*.001,3)+" kWh",true);
            device("         Position    "+point(b.acAt(0.,0.,0.))+" m",
                   b.packs?to_string(b.packs)+" × "+storagePacks[b.pack].name:"Separater AC-Speicher");
        }
        if(b.luna()) device("LUNA2000-"+to_string(b.unit==21?14:7*b.map0Modules())+"-S1    /    Position",
                            point(b.unitAt(0.,b.stationOffset(1),0.))+" m");
        if(b.paired()) device(interconnects[b.dock].name,"1 × Verbindung");
        if(b.hasACStore()) device(b.meterId==meterchoice::Id::Legacy?
            "Smart Meter für den AC-Speicher":b.meterName(),"1 × Zähler");
        else if(b.needsMeter()) device(b.meterName(),"1 × Zähler");
        const int optimized=std::popcount(b.tigoMask);
        if(optimized) device("Tigo TS4-A-O",to_string(optimized)+" × Optimierer");
        if(b.groupedPV())
        {
            device("Y-Paare (+ und -)    /    2 auf 1",to_string(b.branchPairs(2))+" Paare");
            if(b.branchPairs(3)) device("Y-Paare (+ und -)    /    3 auf 1",to_string(b.branchPairs(3))+" Paare");
        }
        first.line(y);
        y+=29;
        first.text(38,y,"Solarmodule",14,170,ink,true);
        first.amount(557,y,optimized?"* mit Tigo TS4-A-O":"Ertrag seit Simulationsbeginn",337,slate,false,9);
        y+=14;
        auto columns=[&]()
        {
            auto& p=pages.back();
            p.box(38,y,519,23,ink);
            p.text(45,y+15,"Nr.",9,23,white,true);
            p.text(77,y+15,"Montageort",9,81,white,true);
            p.text(166,y+15,"X / Y / Z in m",9,117,white,true);
            p.amount(340,y+15,"Neigung",52,white,true,9);
            p.amount(397,y+15,"Azimut",51,white,true,9);
            p.text(411,y+15,"Anschluss",9,68,white,true);
            p.amount(550,y+15,"Ertrag kWh",66,white,true,9);
            y+=23;
        };
        columns();
        auto legend=[&]()
        {
            auto& p=pages.back();
            p.line(716);
            p.text(38,735,"X, Y und Z bezeichnen die Position im Spiel. Die Modulkoordinaten beziehen sich auf die Mitte der Fläche.",9,519,slate);
            p.text(38,750,"Azimut relativ zu Süd (0°). G bezeichnet das Gerät, PV den Eingang. Die Erträge enthalten den gesamten Verlauf.",9,519,slate);
            p.text(38,768,b.branchPairs(3)?"Nur im Spiel. Bei 3 auf 1 besteht Überstromgefahr. So nicht anschließen.":
                "Die Darstellung dient der Simulation. Eine fachliche Auslegung und Montageprüfung bleibt erforderlich.",
                9,519,b.branchPairs(3)?ink:slate,b.branchPairs(3)>0);
        };
        for(int i=0;i<b.count;++i)
        {
            if(y+19>710)
            {
                legend();
                page("Solarmodule",Text("Fortsetzung    /    ")+modules[b.panel]+(optimized?"    /    * mit Tigo TS4-A-O":""));
                y=131;
                columns();
            }
            auto& p=pages.back();
            if(i%2==0) p.box(38,y,519,19,fog);
            const int yy=y+13;
            p.text(45,yy,pad(i+1)+(b.optimized(i)?"*":""),9,25,green,true);
            p.text(77,yy,locations[int(b.panelSite(i))],9,81);
            p.text(166,yy,point(b.center(i)),9,119,slate);
            p.amount(340,yy,num(b.panelTilt(i),1)+"°",51,ink,false,9);
            p.amount(397,yy,num((b.angle(i)+b.headingDeg+540)%360-180,0)+"°",48,ink,false,9);
            p.text(411,yy,b.stringInverter()?"String "+to_string(g.leadPort(i)+1):
                "G"+to_string(b.stationFor(i)+1)+" / PV "+to_string(b.inputFor(i)+1),9,68);
            p.amount(550,yy,num(l.total.module[i],2),67,ink,true,9);
            y+=19;
        }
        if(pages.size()==2) plan(pages.back(),b,g.receipt,y);
        legend();
    }

    void planning();
    Text exteriorDetails() const;
    void interiors();
    void cabling();
    void outlook();
    void basis();
    void alternatives();
    struct CostRow { Text description,quantity,unit,total; bool group=false; };
    void purchases(const UpgradeOffer* pending=nullptr,const TigoOffer* optimizer=nullptr,const Build* target=nullptr)
    {
        int y=0;
        Text stock,selected;
        bool plannedRows=false;
        const int pitch=g.upgrade.history.size()>2?17:g.upgrade.history.size()>1 || g.receipt.size>23?18:21;
        auto newPage=[&](bool initial)
        {
            auto& p=page(materialsOnly?(g.paid?"Materialliste zur Erweiterung":"Materialliste zur Planung"):
                initial?"Anschaffung und Nachrüstung":"Nachrüstung",
                materialsOnly?"Alle Preise sind simuliert. Diese Liste ist weder ein Angebot noch eine Bestellung oder Montageanleitung.":
                    "Preisstand der Spielbestellung    /    Beträge in Euro    /    Enthaltene Teile werden nicht erneut berechnet.");
            p.box(38,129,519,25,ink);
            p.text(45,146,"Position",9,277,white,true);
            p.amount(393,146,"Menge",62,white,true,9);
            p.amount(468,146,"Einzelpreis",70,white,true,9);
            p.amount(550,146,"Betrag",76,white,true,9);
            y=154;
        };
        auto row=[&](const CostRow& line)
        {
            if(materialsOnly)
            {
                auto& text=plannedRows?selected:stock;
                if(line.group) text+="\n["+line.description+"]    "+line.total+"\n";
                else text+=line.description+" | "+line.quantity+" | "+line.unit+" | "+line.total+"\n";
            }
            auto& p=pages.back();
            const auto color=line.group?green:ink;
            if(line.group) p.box(38,y,519,pitch,fog);
            else p.box(38,y+pitch-1,519,.4,edge);
            const auto baseline=y+pitch/2+3.5;
            p.text(45,baseline,line.description,9.5,line.group?400:277,color,line.group);
            p.amount(393,baseline,line.quantity,63,slate,false,9.5);
            p.amount(468,baseline,line.unit,69,slate,false,9.5);
            p.amount(550,baseline,line.total,76,color,true,9.5);
            y+=pitch;
        };
        const auto& original=g.receipt;
        const bool openInitial=meterprice::missingCost(original);
        const bool openPlanned=pending?meterprice::exchange(*pending).open:!g.paid && openInitial;
        const bool openCost=openPlanned || meterprice::missingCost(g);
        if(materialsOnly && pending && pending->addPanel() && target)
            stamp=Text(locations[int(b.site)])+"    /    "+to_string(b.count)+" + "+to_string(pending->quantity)+
                " = "+to_string(target->count)+" Module";
        newPage(true);
        row({materialsOnly?(g.paid?"Bestand im Spiel    /    Erstkauf":"Geplante Anlage"):"Erstbestellung","","",openInitial?"Kosten offen":cash(original.total),true});
        // A stored standalone NEP receipt must keep its old line items. Only
        // combine the panel and head split for the actual two-panel kit.
        const bool nepSet=original.unit==bdm600x && original.panel==3 && originalCount(original)==2 &&
            original.groups[0]+original.groups[2]==flexkit::nepCents;
        for(int i=0;i<original.size;++i)
        {
            const auto& part=original.rows[i];
            if(nepSet && part.kind==Supply::Device) continue;
            if(nepSet && part.kind==Supply::Panel)
            {
                row({"NEP BDM-600X + 2 × RENEPV 250 Wp + AC 3 m","1",cash(flexkit::nepCents),cash(flexkit::nepCents)});
                continue;
            }
            const double quantity=part.amount*(part.byLength()?.5:1.);
            const bool separate=part.kind==Supply::SmartMeter && (original.unit==solarbankMaxUnit || part.cents>0);
            const bool open=part.kind==Supply::SmartMeter && openInitial;
            row({initialPart(part,original,b.site)+(separate?" (separat)":""),part.byLength()?num(quantity,1)+" m":to_string(part.amount),
                part.cents?euro(.01*part.cents/quantity):"",part.cents?cash(part.cents):open?"Preis offen":separate?"0 € im Spiel":"inkl."});
        }
        const auto initialCharges=original.charges();
        if(const int fee=initialCharges.shipping;fee>0)
            row({"Spedition","1",cash(fee),cash(fee)});
        if(const int tax=initialCharges.vat;tax>0)
            row({"MwSt.","1",cash(tax),cash(tax)});
        int index=0,balconyUnit=-1,sharedStore=-1;
        auto upgradeRows=[&](const UpgradeOffer& order,bool planned)
        {
            std::vector<CostRow> lines;
            Text circuit;
            auto add=[&](const Text& title,int amount,int cents,bool separate=false)
            {
                if(amount>0) lines.push_back({title+(separate?" (separat)":""),to_string(amount),cents?euro(.01*cents/amount):"",
                    cents?cash(cents):separate?"0 € im Spiel":"inkl."});
            };
            if(order.auxiliary())
            {
                // The invoice snapshots both independent branches. Only a
                // changed controller or AC battery is billed on a later swap.
                const bool head=order.quantity && order.unit!=balconyUnit;
                const bool ac=order.acStore>=0 && order.acStore!=sharedStore;
                circuit=head?(ac?"Balkonkraftwerk und AC-Speicher":"Balkonkraftwerk"):"AC-Speicher am Hausnetz";
                if(order.panelCents) add(modules[order.panel],order.quantity,order.panelCents);
                if(order.mountingCents) add(Text("Montagepaket ")+kits[int(Site::Balcony)]+" / "+locations[int(Site::Balcony)],
                                             order.quantity,order.mountingCents);
                const int devices=order.priceCents-order.freightCents-order.panelCents-order.mountingCents-order.cableCents;
                const int oldHeads=streamACHeads(sharedStore),heads=streamACHeads(order.acStore);
                const int added=heads-(oldHeads<heads?oldHeads:0);
                const int hub=heads>1 && oldHeads<2?interconnects[1].cents:0;
                if(ac && heads>1 && devices==(head?devicePrices[order.unit]:0)+added*acStores[0].cents+hub)
                {
                    if(head) add(units[order.unit],1,devicePrices[order.unit]);
                    add(acStores[0].name,added,added*acStores[0].cents);
                    if(hub) add(interconnects[1].name,1,hub);
                }
                else if(head && ac && devices!=devicePrices[order.unit]+acStores[order.acStore].cents)
                {
                    // A historical package price cannot be split accurately
                    // using a later price list. Keep the paid bundle together.
                    add(Text(units[order.unit])+" + "+acStores[order.acStore].name,1,devices);
                }
                else
                {
                    if(head) add(units[order.unit],1,ac?devicePrices[order.unit]:devices);
                    if(ac) add(acStores[order.acStore].name,1,head?acStores[order.acStore].cents:devices);
                }
                if(order.cableCents) add("Kabel und Stecker",1,order.cableCents);
                if(head) balconyUnit=order.unit;
                if(ac) sharedStore=order.acStore;
            }
            else if(order.addPanel())
            {
                add(modules[order.panel],order.quantity,order.panelCents);
                add(Text("Montagepaket ")+kits[int(order.site)]+" / "+locations[int(order.site)],
                    order.kits,order.mountingCents-order.straps*strapCents-order.stones*stoneCents);
                add("Halteband",order.straps,order.straps*strapCents);
                add("Ballastplatte",order.stones,order.stones*stoneCents);
                add("Schienenprofil",order.rails,0);
                add("Dachhaken",order.roofHooks,0);
                add("Mittelklemme",order.midClamps,0);
                add("Endklemme",order.endClamps,0);
                add("Schienenverbinder",order.railJoins,0);
                add("Leitungen und Stecker / je Pol "+num(order.cableCm*.01)+" m",1,order.cableCents-order.yCents);
                add("Y-Stecker 2 auf 1 / Paar (+ und -)",order.y2,order.y2*yPairCents(2));
                add("Y-Stecker 3 auf 1 / Paar (+ und -)",order.y3,order.y3*yPairCents(3));
            }
            else if(order.addAC())
            {
                const auto sensor=meterprice::exchange(order);
                const int hardware=order.priceCents-order.freightCents-order.extraCents-order.cableCents;
                const int heads=streamACHeads(order.acStore);
                const int hub=order.streamACGateway()?interconnects[1].cents:0;
                const int goods=heads>1?order.quantity*acStores[0].cents+hub:acStores[order.acStore].cents;
                const bool current=hardware==goods+(order.commissionsMeter()?sensor.extra:0);
                const int separate=current && order.commissionsMeter()?sensor.separate():0;
                const bool kit=order.legacyACSet();
                if(heads>1)
                {
                    add(acStores[0].name,order.quantity,hardware-separate-hub);
                    if(hub) add(interconnects[1].name,1,hub);
                }
                else if(kit)
                    add(retrofit::legacyACVariant(order.extraPacks).name,1,hardware+order.extraCents-separate);
                else add(acStores[order.acStore].name,1,hardware-separate);
                if(!kit && order.newPacks()) add(Text("AC / ")+order.packName(),order.newPacks(),order.packCents());
                if(order.commissionsMeter())
                {
                    const auto* name=meterchoice::name(order.meterProfile(),order.proposedMeter());
                    if(sensor.open) lines.push_back({name,"1","","Preis offen"});
                    else add(name,1,separate,separate>0);
                }
            }
            else
            {
                const Text tower=order.extendAC()?"AC / ":"G"+to_string(order.station+1)+" / ";
                const int hardware=order.priceCents-order.freightCents-order.dockCents-order.extraCents-order.cableCents;
                const auto sensor=meterprice::exchange(order);
                // Older receipts kept only the combined price. Never deduct
                // today's meter price from a historical package.
                const int base=order.zendureKit()?delivery::zendureSet(order.extraPacks)-order.extraCents:
                    order.includesMeter()?devicePrices[order.unit]:0;
                const bool current=order.includesMeter() && hardware==base+sensor.extra;
                const int separate=current?sensor.separate():0;
                if(order.zendureKit())
                    add(tower+units[order.unit]+" + "+to_string(order.extraPacks)+" × AB3000L",1,hardware+order.extraCents-separate);
                else
                {
                    if(!order.expansion()) add(tower+units[order.unit],1,hardware-separate);
                    if(order.newPacks()) add(tower+order.packName(),order.newPacks(),order.packCents());
                }
                if(order.newDock()) add(order.dockName(),1,order.dockCents);
                if(order.includesMeter())
                {
                    const auto* name=meterchoice::name(order.meterProfile(),planned || current?order.proposedMeter():order.meterId);
                    if(sensor.open) lines.push_back({name,"1","","Preis offen"});
                    else add(name,1,separate,separate>0);
                }
                if(order.newRuns) add("DC-Leitungen und Stecker / "+to_string(order.newRuns)+" Wege",1,
                    order.cableCents-order.acCents);
                if(order.historicAC() && order.acCents) add("AC-Leitung / "+num(.5*order.acHalfMetres)+" m",1,order.acCents);
                if(order.creditCents) add(Text("Gutschrift für ")+units[order.from],1,-order.creditCents);
            }
            const auto charges=order.charges();
            if(charges.shipping>0) add(order.pallet()?"Spedition":"Versand",1,charges.shipping);
            if(charges.vat) add("MwSt.",1,charges.vat);
            if(order.bought15())
                add(order.acStore>=0?"AC-Leitung am Speicher / 15 m":"AC-Leitung zum Haus / 15 m",1,aclead::item10108);
            if(y+11+pitch*(1+int(lines.size()))>689) newPage(false);
            y+=11;
            row({(planned?Text("Geplante Erweiterung"):"Nachrüstung "+pad(++index))+"    /    "+(order.auxiliary()?circuit:order.addPanel()?Text("Module"):order.expansion()?
                Text("Zusatzakku"):order.pair()?Text("Weiteres Hauptgerät"):order.addAC()?
                Text("AC-Speicher"):Text("Gerätetausch")),"","",meterprice::exchange(order).open?"Kosten offen":cash(order.dueCents),true});
            for(const auto& line:lines) row(line);
        };
        for(const auto& order:g.upgrade.history) upgradeRows(order,false);
        if(g.upgrade.tigoCents)
        {
            if(y+11+pitch*2>689) newPage(false);
            y+=11;
            row({"Optimierer","","",cash(g.upgrade.tigoCents),true});
            const int count=std::popcount(b.tigoMask);
            row({"Tigo TS4-A-O",to_string(count),count?euro(.01*g.upgrade.tigoCents/count):"",cash(g.upgrade.tigoCents)});
        }
        plannedRows=true;
        if(pending) upgradeRows(*pending,true);
        if(optimizer)
        {
            if(y+11+pitch*2>689) newPage(false);
            y+=11;
            row({"Geplante Erweiterung    /    Optimierer","","",cash(optimizer->priceCents),true});
            row({"Tigo TS4-A-O",to_string(optimizer->quantity),cash(tigoUnitCents),cash(optimizer->priceCents)});
        }
        auto& p=pages.back();
        y+=16;
        p.box(38,y,519,35,ink);
        if(materialsOnly)
        {
            const int due=pending?pending->dueCents:optimizer?optimizer->priceCents:original.total;
            materialText=g.paid?"SOLARWERK / Erweiterung\n":"SOLARWERK / Erstinstallation\n";
            materialText+=stamp+"\nAlle Preise sind simuliert. Keine Bestellung.\n";
            if(openCost) materialText+="Zählerpreis offen · Kosten unvollständig\n";
            materialText+=(openPlanned?Text("Zwischensumme "):g.paid?Text("Nur die geplante Erweiterung: "):Text("Summe der geplanten Anlage: "))+cash(due)+"\n";
            if(g.paid)
            {
                const int before=original.total+g.upgrade.spentCents;
                materialText+="Bestand im Spiel: "+cash(before)+" / Mit Erweiterung: "+cash(before+due)+"\n";
            }
            // Put requested items before the existing system. In long saves
            // only historical rows may be omitted from the import, never from the PDF.
            const auto& planned=target?*target:b;
            const auto socket=planned.outletAnchor();
            if(planned.acLead(socket).state==aclead::State::Unavailable ||
               (planned.hasACStore() && planned.acStoreLead(socket).state==aclead::State::Unavailable))
                materialText+="AC: Für diese Länge haben wir kein fertiges Kabel. Kein Aufpreis.\n";
            materialText+="Position | Menge | Einzelpreis | Betrag\n"+selected+stock;
            materialText=quoteBody(std::move(materialText),material::items(g,pending,target));
            p.text(48,y+22,openPlanned?"Zwischensumme":g.paid?"Nur die geplante Erweiterung":"Summe der geplanten Anlage",11,308,white,true);
            p.amount(547,y+22,cash(due),190,gold,true,13);
            if(g.paid)
                p.text(38,y+54,"Bestand im Spiel    "+cash(original.total+g.upgrade.spentCents)+
                    "    /    Mit Erweiterung    "+cash(original.total+g.upgrade.spentCents+due),10,519,ink,true);
            p.text(38,y+(g.paid?72:54),openCost?"Zählerpreis offen · Kosten unvollständig":
                "Mengen und Kosten aus der Simulation. Kompatibilität, Montage und Preise bitte separat prüfen.",9,519,slate);
            return;
        }
        p.text(48,y+22,openCost?"Zwischensumme":"Investition nach Gutschriften",11,263,white,true);
        p.amount(547,y+22,cash(original.total+g.upgrade.spentCents),210,gold,true,13);
        p.text(38,y+54,"Davon Nachrüstung    "+cash(g.upgrade.spentCents)+"     /     Restbudget    "+cash(g.balanceCents),10,519,ink,true);
        p.text(38,y+72,openCost?"Zählerpreis offen · Kosten unvollständig":
            "Die Abschnittssummen enthalten die Einzelpositionen. Arbeitszeit wird im Spiel nicht separat berechnet.",9,519,slate);
    }
    void pastDevices(const std::vector<int>& kinds,int y)
    {
        int next=0;
        const int n=int(kinds.size());
        while(next<n)
        {
            if(y+54+20*(n-next)>779)
            {
                page(next?"Entfernte Geräte / Fortsetzung":"Entfernte Geräte",
                    "Verbrauch bis zur Entfernung, nach Gerätetyp zusammengefasst. Die Werte sind in der Gesamtbilanz enthalten.");
                y=129;
            }
            else
            {
                pages.back().text(38,y+12,"Entfernte Geräte",13,213,ink,true);
                pages.back().amount(557,y+12,"Verbrauch bis zur Entfernung, nach Gerätetyp",302,slate,false,9.5);
                y+=26;
            }
            auto& p=pages.back();
            p.box(38,y,519,22,ink);
            p.text(45,y+15,"Gerätetyp",9,215,white,true);
            p.amount(325,y+15,"Anzahl",62,white,true,9);
            p.amount(438,y+15,"Heute in kWh",99,white,true,9);
            p.amount(550,y+15,"Gesamt in kWh",99,white,true,9);
            y+=22;
            // Balance the remaining rows so a final page is not left with
            // a single appliance while the previous page is packed tight.
            const int capacityHere=(779-y)/20;
            const int sheets=(n-next+capacityHere-1)/capacityHere;
            const int stop=next+(n-next+sheets-1)/sheets;
            while(next<stop)
            {
                const int k=kinds[next++];
                if(next%2==1) p.box(38,y,519,20,fog);
                p.text(45,y+14,appliances[k],9.5,215);
                p.amount(325,y+14,to_string(l.removedCount[k]),62,ink,false,9.5);
                p.amount(438,y+14,reading(l.removedTodayKWh[k]),99,slate,false,9.5);
                p.amount(550,y+14,reading(l.removedKWh[k]),99,ink,true,9.5);
                y+=20;
            }
        }
    }
    void household()
    {
        auto& p=page("Stromverbrauch im Haushalt",to_string(l.installed)+" elektrische Geräte    /    Betriebszustand am "+
            stamp+"    /    Verbrauch in kWh");
        p.box(38,128,519,24,ink);
        p.text(45,144,"Gerät",9,140,white,true);
        p.text(193,144,"Etage",9,37,white,true);
        p.amount(272,144,"Watt",40,white,true,9);
        p.text(286,144,"Zeitplan",9,74,white,true);
        p.text(367,144,"Aktuell",9,62,white,true);
        p.amount(487,144,"Heute",54,white,true,9);
        p.amount(550,144,"Gesamt",59,white,true,9);
        double total=0.,today=0.;
        std::vector<int> removed;
        double past=0.,pastToday=0.;
        for(int k=0;k<roomKinds;++k) if(l.removedCount[k]>0)
        {
            removed.push_back(k);
            past+=l.removedKWh[k];
            pastToday+=l.removedTodayKWh[k];
        }
        const int pitch=std::min(28,(removed.empty()?469:442)/l.installed);
        int y=152;
        for(int i=0;i<l.installed;++i)
        {
            const auto& app=l.apps[i];
            const bool wallbox=l.ev.cfg.enabled && l.wallbox(i);
            const Text schedule=wallbox?"E-Auto":app.mode==1?"Dauerbetrieb":app.mode==-1?"Manuell aus":
                app.from()==app.until()?"Ganztägig":timeOf(app.start*60+app.startMinute)+" - "+timeOf(app.end*60+app.endMinute);
            const Text status=wallbox?"Separat":!l.on(i)?"Aus":l.powered(i)?"Ein":"Ohne Strom";
            const int yy=y+pitch/2+4;
            if(i%2==0) p.box(38,y,519,pitch,fog);
            p.text(45,yy,pad(i+1)+"   "+appliances[app.kind],9.5,141,ink,true);
            p.text(193,yy,app.floor==Face::OG?"OG":"EG",9.5,37,slate);
            p.amount(272,yy,num(app.watts,0),40,ink,false,9.5);
            p.text(286,yy,schedule,9.5,75,slate);
            p.text(367,yy,status,9.5,62,l.powered(i)?green:slate,l.powered(i));
            p.amount(487,yy,reading(l.today.app[i]),54,ink,false,9.5);
            p.amount(550,yy,reading(l.total.app[i]),58,ink,true,9.5);
            today+=l.today.app[i]; total+=l.total.app[i];
            y+=pitch;
        }
        p.line(y);
        auto subtotal=[&](const Text& title,double a,double value,bool main=false)
        {
            if(main) p.box(38,y,519,23,ink);
            p.text(45,y+16,title,10,376,main?white:ink,true);
            p.amount(487,y+16,reading(a),54,main?white:ink,false,9.5);
            p.amount(550,y+16,reading(value),58,main?gold:ink,true,9.5);
            y+=23;
        };
        subtotal("Aufgeführte Geräte",today,total);
        if(!removed.empty()) subtotal("Entfernte Geräte",pastToday,past);
        subtotal("E-Auto einschließlich Ladeverlusten",l.ev.today.input,l.ev.total.input);
        auto used=[](const Life::Totals& t){ return std::max(0.,t.load-t.unmet); };
        subtotal(l.historyComplete?"Grundlast":"Grundlast und nicht einzeln erfasste frühere Geräte",
            std::max(0.,used(l.today)-today-pastToday-l.ev.today.input),
            std::max(0.,used(l.total)-total-past-l.ev.total.input));
        subtotal("Tatsächlicher Verbrauch im Spiel",used(l.today),used(l.total),true);
        y+=28;
        if(l.ev.cfg.enabled || l.ev.total.input>0.)
        {
            p.text(38,y,"E-Auto    /    "+energyValue(l.ev.total.solar)+" Solarstrom    /    "+energyValue(l.ev.total.grid)+
                " Netzstrom    /    "+num(l.ev.total.km,1)+" km",10,519,green,true);
            y+=18;
        }
        p.text(38,y,"Der Zeitplan gilt täglich. Ein Zeitfenster mit späterem Beginn als Ende reicht über Mitternacht.",9.5,519,slate);
        p.text(38,y+16,l.historyComplete?"Bei Stromausfall zählt nur die gelieferte Energie. Entfernte Geräte erscheinen nur bei erfasstem Verbrauch.":
            "Der ältere Spielstand enthält keine vollständige Einzelhistorie der entfernten Geräte.",9.5,519,slate);
        p.text(38,y+32,"Die Spalte Gesamt beginnt am ersten Simulationstag. Rundungen können zu kleinen Abweichungen führen.",9.5,519,slate);
        const double demand=used(l.total);
        int historyTop=y+57;
        if(y+171<780 && demand>.001 && (removed.empty() || y+233+20*int(removed.size())<=779))
        {
            y+=78;
            p.text(38,y,"Anteile am Gesamtverbrauch",13,400,ink,true);
            const double shares[]={(total+past)/demand,l.ev.total.input/demand,
                std::max(0.,1.-(total+past+l.ev.total.input)/demand)};
            const char* labels[]={"Geräte","E-Auto",l.historyComplete?"Grundlast":"Grundlast und übrige Geräte"};
            const char* colors[]={green,gold,slate};
            double x=38.;
            for(int i=0;i<3;++i)
            {
                const double width=519.*shares[i];
                p.box(x,y+15,width,15,colors[i]);
                x+=width;
                p.box(38+174*i,y+49,8,8,colors[i]);
                p.text(52+174*i,y+57,labels[i],9.5,154,slate);
                p.text(52+174*i,y+80,num(shares[i]*100.,1)+" %",15,154,ink,true);
            }
            historyTop=y+101;
        }
        if(!removed.empty()) pastDevices(removed,historyTop);
    }
};

#include "SolarReportPlans.inl"
#include "SolarReportOptions.inl"
#include "SolarReportBasis.inl"
#include "SolarReportHouse.inl"

Text shareCard(const Book& book,const CardStyle& style,int locale);

// Keep field names and decimal points stable for importers. Each data cell
// is a fixed ID, an ISO simulation timestamp or a number. No user-supplied
// string or spreadsheet formula can enter the file. Unrecorded values stay
// blank, in particular the EV tariff correction for individual closed days.
Text ledger(const Book& book)
{
    const auto& home=book.l;
    Text csv="period,from_local,to_local,pv_kwh,demand_kwh,self_supply_kwh,grid_import_kwh,grid_export_kwh,"
             "charge_kwh,discharge_kwh,unserved_kwh,savings_eur,grid_cost_eur,pv_wp,capacity_wh,investment_eur,payback_years\r\n";
    auto add=[&](const char* kind,const Text& from,const Text& until,const Life::Reading& e,
                 const Text& bill={},bool installation=false)
    {
        csv+=Text(kind)+","+from+","+until;
        for(double n:{e.pv,e.load,e.used,e.gridIn,e.gridOut,e.charge,e.discharge,e.unmet,e.savings})
            csv+=","+(std::isfinite(n)?decimal(n,6):Text{});
        csv+=","+bill;
        if(installation)
        {
            csv+=","+decimal(book.b.householdWp(),0)+","+decimal(book.b.totalStorage(),0)+",";
            if(book.cost.valid && !book.cost.missingCost) csv+=decimal(book.cost.invested);
            csv+=",";
            if(book.cost.valid && book.cost.years>=0.) csv+=decimal(book.cost.years,6);
        }
        else csv+=",,,,";
        csv+="\r\n";
    };
    auto start=[&](int ago)
    {
        const int index=home.days-ago;
        return recordedDate(home,index,index==0?home.startMinute:0,true);
    };
    for(int ago=std::min(home.days,home.recent.size());ago>0;--ago)
        add("closed_day",start(ago),start(ago-1),home.reading(ago));
    add("today",start(0),timestamp(home),home.reading(0),decimal(home.today.gridCost(),6));
    add("simulation_total",start(home.days),timestamp(home),Life::Reading::from(home.total),decimal(home.total.gridCost(),6));
    for(const auto& part:book.forecast.months)
        add("forecast_month",part.from,part.until,part.energy,decimal(part.bill,6));
    const auto& year=book.forecast.annual;
    add("forecast_year",year.from,year.until,year.energy,decimal(year.bill,6),true);
    return csv;
}

Files compose(const Game& game,const Life& home,int locale,const CardStyle* style)
{
    const paper::Tongue voice(locale);
    if(game.cfg.city<0 || game.cfg.city>=weather::cityCount ||
       !game.finished() || !game.paid || !game.receipt.valid() || !home.active || home.isolated ||
       !home.currentBuild(game.cfg) || home.installed<1 || home.installed>roomCapacity ||
       game.environment.active || (game.upgrade.phase!=UpgradePhase::Idle && game.upgrade.phase!=UpgradePhase::Done)) return {};
    Book book(game,home);
    book.summary();
    book.installation();
    book.planning();
    book.interiors();
    book.cabling();
    book.purchases();
    book.household();
    book.outlook();
    book.basis();
    book.alternatives();
    Files files;
    files.pdf=paper::assemble(book.pages);
    if(style)
    {
        files.csv=ledger(book);
        files.png=shareCard(book,*style,solartext::valid(locale)?locale:0);
    }
    return files;
}
}

std::string pdf(const Game& game,const Life& home,int locale)
{
    return compose(game,home,locale,nullptr).pdf;
}

Files exportFiles(const Game& game,const Life& home,const CardStyle& style,int locale)
{
    return compose(game,home,locale,&style);
}

std::string materials(const Game& game,const Life& home,int offer,int optimizerPanel,int locale)
{
    const paper::Tongue voice(locale);
    const auto& b=game.cfg;
    if(b.city<0 || b.city>=weather::cityCount || !game.receipt.valid() || b.labModel() || b.park() || game.editing || game.environment.active ||
       game.replacement.active || offer< -1 || optimizerPanel< -1) return {};
    Book book(game,home,true);
    if(!game.paid)
    {
        if(game.stage!=Stage::Order || offer>=0 || optimizerPanel>=0) return {};
        book.purchases();
    }
    else
    {
        if(!game.finished() || !home.active || home.isolated || !home.currentBuild(b) ||
           game.upgrade.phase!=UpgradePhase::Idle || (offer>=0)==(optimizerPanel>=0)) return {};
        Build target;
        if(optimizerPanel>=0)
        {
            if(optimizerPanel>=b.count) return {};
            const auto q=game.tigoQuote(home,optimizerPanel);
            if(!game.previewTigo(q,target)) return {};
            book.purchases(nullptr,&q);
        }
        else
        {
            if(offer>=game.upgradeCount()) return {};
            const auto q=game.upgradeOffer(offer);
            if(q.locked || !game.previewUpgrade(q,target) ||
               ((q.addAC() || q.extendAC()) && !game.acStoreFits(offer,&home)) ||
               (q.includesMeter() && !game.replacementFits(offer,&home))) return {};
            book.purchases(&q,nullptr,&target);
        }
    }
    return paper::assemble(book.pages,book.materialText);
}
}

#include "SolarReportCard.inl"
