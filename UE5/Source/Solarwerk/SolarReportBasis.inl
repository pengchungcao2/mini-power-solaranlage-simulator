// How the figures of this report come about: every value the simulation uses
// for the installed storage and modules, the rule it is applied with and
// where it comes from. One replay of the year 2025 under four household
// tariffs. Nothing here changes the household or its ledger.
void Book::basis()
{
    namespace ls=labspecs;
    const auto spec=b.spec();
    const double wh=spec.storageWh;
    const auto* fact=ls::fact(ls::storageId(b));
    const auto profile=spec.storage;
    const double trip=wh<=0.?-1.:profile.count?storagecycle::roundTrip(profile,500.):spec.batteryLeg*spec.batteryLeg;
    const int limit=int(std::lround(b.installedACW()));
    const auto sheet=ls::sheet(b,limit,limit,trip,l.batteryCelsius());
    const auto rest=ls::standby(fact);
    const tariff::Idle idle{rest.gridW,rest.batteryW};
    tariff::Year year[tariff::planCount];
    for(int i=0;i<tariff::planCount;++i) year[i]=tariff::annual(b,l,tariff::Plan(i),{},idle);
    const bool replayed=year[0].valid;

    auto& p=page("Berechnungsgrundlagen","Welche Werte die Simulation für diese Anlage verwendet, wie sie gerechnet werden und woher sie stammen");
    int y=119,band=0;
    auto head=[&](const Text& title)
    {
        y+=19;
        p.text(38,y,title,13,519,ink,true);
        y+=6;
        p.line(y);
        y+=3;
        band=0;
    };
    auto row=[&](const Text& title,const Text& value,const Text& note)
    {
        if(band++%2==0) p.box(38,y,519,15,fog);
        p.text(44,y+11,title,9,168);
        p.amount(336,y+11,value,118,ink,true,9);
        p.text(346,y+11,note,8.5,207,slate);
        y+=15;
    };
    auto cell=[&](int line,int places,const char* unit) -> Text
    {
        const auto& c=sheet.cells[line];
        return c.known?num(c.a,places)+unit:Text("-");
    };
    auto origin=[](float code) -> Text
    {
        return code==1.f?"Test des Modells":code==2.f?"Mittel der getesteten Geräte der Marke":
            code==3.f?"Mittel der getesteten Geräte dieser Klasse":"Modellwert der Geräteklasse";
    };
    if(wh>0.)
    {
        head("Speicher");
        const auto rate=ls::fade(fact);
        const double cycles=replayed?year[0].rows[0].energy.cycles:0.;
        row("Nennkapazität",num(wh*.001,2)+" kWh","Datenblatt, einschließlich Zusatzakkus");
        row("Ladestandsfenster",num(sheet.cells[13].a,0)+" - 100 %","Reserve und technische Untergrenze bleiben im Akku");
        if(sheet.cells[14].known) row("Entladegrenze des Geräts",cell(14,0," %"),"Angabe von Hersteller oder Test");
        row("Wirkungsgrad des Speicherpfads",num(trip*100.,1)+" %","Laden und Entladen zusammen; je Richtung die Wurzel daraus");
        if(sheet.cells[19].known) row("Rundlauf AC zu AC",cell(19,1," %"),profile.count?Text("Test des Modells"):origin(fact?fact->tripBasis:-1.f));
        if(sheet.cells[20].known) row("Rundlauf bei kleiner Last",cell(20,1," %"),"Test des Modells, 200 bis 400 W");
        if(sheet.cells[21].known) row("Rundlauf über den PV-Eingang",cell(21,1," %"),"Test des Modells");
        row("Temperatur am Speicher",cell(24,1," °C"),profile.indoor?"Aufstellung im Haus":"Außentemperatur der laufenden Stunde");
        row("Ladeleistung jetzt",cell(25,0," W"),sheet.cells[29].known?"Bei 5 °C "+cell(29,0," W")+", bei -5 °C "+cell(30,0," W"):
            Text("Für dieses Gerät ohne Temperaturkennlinie"));
        row("Entladeleistung jetzt",cell(26,0," W"),"Begrenzt durch Gerät, Netzanschluss und Zelltemperatur");
        row("Zellwirkungsgrad jetzt",cell(27,1," %"),"Unter 25 °C sinkend, 97 % bei 10 °C und darunter");
        row("Heizbedarf jetzt",cell(28,0," W"),sheet.cells[31].known?"Bei -5 °C "+cell(31,0," W")+"; wird vom Ladestrom gedeckt":
            Text("Keine Heizung im Modell"));
        if(rest.known)
        {
            row("Standby am Netz",num(rest.gridW,1)+" W",origin(fact->idleBasis));
            row("Standby aus dem Akku",num(rest.batteryW,1)+" W",origin(fact->idleBasis));
            row("Ladestand-Verlust je Standby-Tag",cell(46,2," %"),"Standby aus dem Akku × 24 h / Nennkapazität");
            if(replayed)
            {
                const auto& r=year[0].rows[0];
                row("Standby im Jahr",num(r.idleHours,0)+" h  /  "+num(r.idleGridKWh+r.idleBatteryKWh,1)+" kWh",
                    "Stunden ohne Laden und Entladen; "+euro(r.idleEuro)+" bei aWATTar");
            }
        }
        else row("Standby","k. A.","Für diese Geräteklasse liegt kein übertragbarer Messwert vor");
        row("Alterung je Jahr",num(rate.year,2)+" %",fact && fact->fadeBasis==1.f?"Garantiebedingungen des Modells":
            fact && fact->fadeBasis==2.f?"Mittel der Marke":"Mittel der Marken mit schriftlicher Kapazitätszusage");
        row("Alterung je 100 Vollzyklen",num(rate.cycles,2)+" %","Zyklen und Restkapazität aus Garantie oder Datenblatt");
        if(replayed) row("Vollzyklen im Jahr",num(cycles,0),"Aus der Jahresrechnung unten, nur Solarstrom");
        Text later;
        for(int years:{1,5,10,15,20})
            later+=(later.empty()?"":" / ")+num(ls::health(rate,years,cycles*years).share*100.,0);
        row("Kapazität nach 1 / 5 / 10 / 15 / 20 Jahren",later+" %","100 % - größerer Wert aus Jahren × a und Zyklen × b / 100");
    }
    if(b.count>0 && ls::panel(b.panel).known())
    {
        const auto terms=ls::panel(b.panel);
        head("Module");
        row("Verlust im ersten Jahr",num(terms.firstYear,2)+" %",b.panel==3?"Mittel der drei anderen Module; Datenblatt ohne Rate":
            "Lineare Leistungsgarantie laut Datenblatt");
        row("Verlust je Folgejahr",num(terms.laterYears,2)+" %","Linear über "+num(terms.years,0)+" Jahre");
        row("Leistung nach 10 / 20 / 25 Jahren",num(ls::moduleShare(b.panel,10.)*100.,1)+" / "+num(ls::moduleShare(b.panel,20.)*100.,1)+
            " / "+num(ls::moduleShare(b.panel,25.)*100.,1)+" %","100 % - erstes Jahr - Folgejahre × Rate");
    }
    if(replayed)
    {
        head("Stromtarife 2025 und Ladestrategien");
        const int right[]={318,398,478,551};
        const char* names[]={"aWATTar","Rheine","aWATTar *","Rheine *"};
        p.box(38,y,519,16,ink);
        p.text(44,y+11.5,"Euro im Jahr",9,190,white,true);
        for(int i=0;i<4;++i) p.amount(right[i],y+11.5,names[i],74,white,true,9);
        y+=16;
        band=0;
        auto line=[&](const Text& title,auto&& value)
        {
            if(band++%2==0) p.box(38,y,519,15,fog);
            p.text(44,y+11,title,9,196);
            for(int i=0;i<4;++i) p.amount(right[i],y+11,value(year[i]),74,ink,i<2,9);
            y+=15;
        };
        auto gain=[](const tariff::Year& t,int way) -> Text
        {
            if(!t.supported) return "-";
            const double saved=t.rows[way].energy.savedEuro;
            return (saved>.005?"+":"")+num(saved,2);
        };
        line("Stromkosten, Speicher nur mit Solarstrom",[](const tariff::Year& t){ return num(t.rows[0].energy.costEuro,2); });
        if(wh>0.)
        {
            line("Laden im Zeitfenster 12 bis 15 Uhr",[&](const tariff::Year& t){ return gain(t,1); });
            line("Laden und Entladen nach Preis geplant",[&](const tariff::Year& t){ return gain(t,2); });
            line("Dabei aus dem Netz geladen, kWh",[](const tariff::Year& t){ return t.supported?num(t.rows[2].energy.gridChargeKWh,0):Text("-"); });
            line("Vollzyklen mit Planung",[](const tariff::Year& t){ return num(t.rows[t.supported?2:0].energy.cycles,0); });
            if(rest.known) line("Standby im Jahr",[](const tariff::Year& t){ return num(t.rows[0].idleEuro,2); });
        }
        y+=4;
        auto note=[&](const Text& words){ p.text(38,y+=12,words,8.5,519,slate); };
        if(wh>0. && !year[0].supported) note("Dieses Gerät lädt nicht aus dem Netz. Die beiden Ladestrategien entfallen.");
        note("Plus bedeutet weniger Stromkosten als mit Solarstrom allein. Standby ist getrennt ausgewiesen und nicht in den Zeilen darüber enthalten.");
        note("Stündliche Bruttopreise des Jahres 2025 für aWATTar HOURLY und Stadtwerke Rheine. Verbrauch, Module und Speicher wie in diesem Bericht.");
        note("Geplant wird mit den am Vortag um 14 Uhr veröffentlichten Preisen, für spätere Stunden mit dem Mittel der gleichen Stunde im Vormonat.");
        note("* Mit zeitvariablem Netzentgelt nach § 14a EnWG (Modul 3): nur mit steuerbarer Verbrauchseinrichtung über 4,2 kW,");
        note("intelligentem Messsystem (iMSys) und Modul 1. Die Werte stehen zum Vergleich daneben und gelten nicht automatisch.");
    }
    y+=5;
    p.text(38,y+=12,"Simulation. Messwerte stammen aus unabhängigen Tests und Datenblättern. Wo für ein Modell keiner vorliegt, gilt das Mittel",8.5,519,slate);
    p.text(38,y+=12,"der Marke oder der Geräteklasse. Die Alterung folgt den Garantiebedingungen und ist damit eher vorsichtig angesetzt.",8.5,519,slate);
}
