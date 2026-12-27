// Standalone test: compile this file alone, with or without the generated
// lexicon. The fixture is private to this translation unit.
#include "../Source/Solarwerk/SolarLanguage.cpp"
#include "../Source/Solarwerk/SolarReadings.h"
#include <cassert>
#include <chrono>
#include <cstdio>

int main()
{
    using namespace solartext;
    assert(readings("Buy · 1.974,86 €","Kauf · 1.974,86 €",index("en"))=="Buy · €1,974.86");
    assert(readings("1,2 / 3,45 kWh","1,2 / 3,45 kWh",index("en"))=="1.2 / 3.45 kWh");
    assert(readings("01.03.2027","01.03.2027",index("hu"))=="2027. 03. 01.");
    assert(readings("01.03.2027","01.03.2027",index("fr"))=="01/03/2027");
    assert(readings("Maxxicharge 5.0 V2","Maxxicharge 5.0 V2",index("en"))=="Maxxicharge 5.0 V2");
    assert(readings("Huawei SUN2000-8K-MAP0","Huawei SUN2000-8K-MAP0",index("nl"))=="Huawei SUN2000-8K-MAP0");
    // German compounds may lose their hyphens, but IDs and values must survive.
    assert(intact("3D-Ansicht · P1-Anschluss · RS485-Zähler","3D view · P1 port · RS485 meter",index("en")));
    assert(intact("5-Minuten-Werte · 800-W-Limit","5-minute readings · 800 W limit",index("en")));
    assert(intact("HIT-Stränge","HIT strings",index("en")));
    assert(!intact("HIT-Stränge","strings",index("en")));
    assert(intact("Pos1 zurücksetzen","Home reset",index("en")));
    assert(intact("Pos1","Début",index("fr")));
    assert(intact("1. OG","First floor",index("en")));
    assert(intact("1. OG","2-й поверх",index("uk")));
    assert(intact("EG","1-й поверх",index("uk")));
    assert(!intact("1. OG","2nd floor",index("en")));
    assert(intact("1.052 kWh · 51,2-V-Speicher","1,052 kWh · 51.2 V battery",index("en")));
    assert(intact("1.000 Münzen","1 000 pièces",index("fr")));
    assert(intact("2.500 W","2 500 W",index("pt-PT")));
    assert(intact("2.500 W","2 500 W",index("pl")));
    assert(intact("22.09.2026","22/09/2026",index("en")));
    for(int i=1;i<solartext::count;++i)
    {
        assert(!intact("Eingang 1","Input 10",i));
        assert(!intact("F1 Hilfe","F10 Help",i));
        assert(!intact("51,2 V","512 V",i));
        assert(!intact("51,2 V","51.3 V",i));
        assert(!intact("HMS-800-2WB","HMS-800-2T",i));
        assert(!intact("BOS-G25-Pro","BOS-G25",i));
        assert(!intact("Smart Meter Gen 2","Meter Gen 2",i));
        for(Text model:{"HMS-800-2WB","Huawei SUN2000-8K-MAP0","Smart Meter Gen 2","LUNA2000-7-E1","HiBattery 4020 AC"})
            assert(translate(model,i)==model);
    }
    constexpr Row fixture[]={
        {"Modul","Panel","Modul","Módulo","Module","Modul","Modulo","Paneel","Moduł","Módulo","Modul","Модуль"},
        {"Preis","Price"},
        {"Wert {0} · {1}","{1} at {0}"},
        {"{0} kostet {1}","{0} costs {1}"},
        {"Tag {0}","Day {0}"},
        {"Tag {0} von {1}","Day {0} of {1}"},
        {"Ertrag {0}","Yield"},
        {"Kabel {0}","Cable {9}"},
        {"Gerät {0} / {0}","Unit {0}"},
        {"Pro","Per"},
        {"NEP BDM-600X","Replacement"},
        {"Leistung {10}","Power {10}"},
        {"Kauf {0}","Buy {0}"},
        {"Übersicht","Overview"},
        {"Impressum & Datenschutz","Legal notice & privacy"},
        {"Gerät auswählen","Choose device"},
        {"Installation","Setup"},
        {"Eingang 1","Input 2"},
        {"2400 Pro","2400 Per"},
        {"Wand bohren und Anker setzen","Drill into the wall and fit the anchor"},
        {"Anker SOLIX","Anchor SOLIX"}
    };
    const Dictionary test(fixture,std::size(fixture));
    for(int i=0;i<solartext::count;++i)
    {
        assert(solartext::index(codes[i])==i);
        assert(test.render("Modul",i)==fixture[0][i]);
        assert(test.render("€ 429,80   ·   2.350,9 kWh   ·   31.12.2027",i)=="€ 429,80   ·   2.350,9 kWh   ·   31.12.2027");
        assert(test.render("NEP BDM-600X",i)=="NEP BDM-600X");
    }
    assert(!solartext::index("bogus") && !solartext::index("pt") && solartext::index("pt-PT")==9);
    assert(!valid(-1) && !valid(solartext::count));
    assert(test.render("Wert 12,7 kWh · Modul",1)=="Panel at 12,7 kWh");
    assert(test.render("Wert {1} · Modul",1)=="Panel at {1}");
    assert(test.render("Anker SOLIX Solarbank 3 E2700 Pro kostet 1.234,56 €",1)=="Anker SOLIX Solarbank 3 E2700 Pro costs 1.234,56 €");
    assert(test.render("Kauf Anker SOLIX Solarbank 3 E2700 Pro",1)=="Buy Anker SOLIX Solarbank 3 E2700 Pro");
    assert(test.render("Tag 1 von 365",1)=="Day 1 of 365");
    assert(test.render("Modul 2   ·   Preis: 49,00 €",1)=="Panel 2   ·   Price: 49,00 €");
    assert(test.render("Leistung −9,5 W",1)=="Power −9,5 W");
    assert(test.render("Übersicht",1)=="Overview");
    assert(test.render("Impressum   &   Datenschutz",1)=="Legal notice & privacy");
    assert(test.render("Wert   −4,5 kWh  ·   Modul",1)=="Panel at −4,5 kWh");
    assert(test.render("Installation",1)=="Setup");
    assert(test.render("Eingang 1",1)=="Eingang 1");
    assert(test.render("2400 Pro",1)=="2400 Pro");
    assert(test.render("Wand bohren und Anker setzen",1)=="Drill into the wall and fit the anchor");
    assert(test.render("Anker SOLIX",1)=="Anker SOLIX");
    assert(test.render("Anker SOLIX Solarbank 3 E2700 Pro Gerät auswählen",1)=="Anker SOLIX Solarbank 3 E2700 Pro Choose device");
    assert(test.render("Gerät auswählen Huawei SUN2000-15K-MB0",1)=="Choose device Huawei SUN2000-15K-MB0");
    assert(test.render("Gerät PV1 / PV1",1)=="Unit PV1");
    assert(test.render("Gerät PV1 / PV2",1)=="Gerät PV1 / PV2");
    assert(test.render("Ertrag 1.245,4 kWh",1)=="Ertrag 1.245,4 kWh");
    assert(test.render("Kabel 2 m",1)=="Kabel 2 m");
    assert(test.render("Modul",55)=="Modul");
    const auto start=std::chrono::steady_clock::now();
    size_t translated=0,checked=0,bytes=0;
    for(int i=0;i<solartext::count;++i)
    {
        for(const auto& row:rows)
        {
            if(!row[0]) continue;
            const auto german=cell(row,0);
            if(german.find('{')!=Text::npos) continue;
            const auto local=translate(german,i);
            assert(!local.empty() && local==cell(row,i));
            ++checked;
            if(local!=german) ++translated;
        }
    }
    const auto end=std::chrono::steady_clock::now();
    for(int i=0;i<20000;++i)
    {
        bytes+=translate("Modul "+std::to_string(i)+"   /   PV-Eingang 1",1+i%11).size();
    }
    const auto elapsed=std::chrono::steady_clock::now()-end;
    std::printf("PASS 12 locales, brand protection, reordered and repeated fields, numbers and malformed keys. "
        "Production rows %zu, checked static cells %zu, changed %zu in %.0f ms. 20k dynamic labels %zu bytes in %.1f ms.\n",
        std::size(rows)-1,checked,translated,std::chrono::duration<double,std::milli>(end-start).count(),
        bytes,std::chrono::duration<double,std::milli>(elapsed).count());
}
