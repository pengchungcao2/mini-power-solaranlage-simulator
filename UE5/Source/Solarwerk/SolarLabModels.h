#pragma once
#include <string_view>

// These are trial options, not purchase-line IDs. An installed or archived
// Build never carries one of them. Keep the two catalogues independent.
namespace solar
{
struct LabModel
{
    const char* key;
    const char* name;
    int wh, ac, inputs, pv;
    double width, height, depth; // centimetres, enclosure only
    // Weighted conversion efficiency and separate reference test days.
    double euroEfficiency, sunny, variable;
    // 0 = integrated, 1 = AC-coupled, 2 = DC buffer before a microinverter.
    unsigned char coupling=0;
    double roundTrip=0.;
    const char* reference="";
    int chargeLimit=0,dischargeLimit=0; // W, zero keeps the generic model
    int backupLimit=0; // continuous EPS rating only; never raises the mains limit
    int cents=0,grams=0; // zero means no retail quote here
};

// Dimensions from the manufacturers' German/EMEA data sheets. Jackery's
// separate 800 W AC input is not a second PV array in this simulation.
// Computer Bild's test-day results are shown only in the extended view.
// https://www.computerbild.de/bestenlisten/Wechselrichter-Test-36047095.html
inline constexpr LabModel labModels[]={
    // Round trip without a test of the model itself: the brand or class mean
    // of research/spec/storage-roundtrip-filled.csv, AC in to AC out.
    {"hp2000ultra","Jackery HomePower 2000 Ultra",2048,800,2,2000,44.5,27.,27.,0.,0.,0.,0,80.1,"AC-AC Markenmittel"},
    {"avocadoorbitm","priwatt Avocado Orbit M",2110,800,4,2600,42.,25.5,28.5,0.,0.,0.,0,82.04,"AC-AC Klassenmittel"},
    {"ez1m","APsystems EZ1-M",0,799,2,1460,26.3,21.8,3.65,92.3,8.14,7.58},
    {"sunm80g4","Deye SUN-M80G4-EU-Q0",0,800,2,1120,28.05,19.,4.,96.,0.,0.},
    {"neo800mx","Growatt NEO 800M-X",0,800,2,1080,27.,25.2,4.15,92.4,8.20,6.04},
    {"evt800b","Envertech EVT800-B",0,800,2,1100,26.4,19.4,3.55,91.4,7.64,5.74},
    // https://www.conow.com/products/cbe-2000-pro-solar-storage
    // https://www.conow.com/de/pages/balcony-solar-plants
    {"conowcbe2000pro","CONOW CBE2000 Pro",2048,800,4,2600,58.,35.,27.5,0.,0.,0.,0,82.04,"AC-AC Klassenmittel"},
    {"conowlyra2500pro","CONOW Lyra 2500 Pro",2560,800,4,2400,26.,44.5,25.,0.,0.,0.,0,82.04,"AC-AC Klassenmittel"},
    // https://www.indevolt.com/products/indevolt-solidflex-3000-hybrid-pro-solar-power-system-with-semi-solid-lifepo-batteries
    // The single main unit supports 1000 W grid output. The backup rating is separate.
    {"indevolt3000pro","Indevolt SolidFlex 3000 Hybrid Pro",2010,1000,4,3000,42.5,26.,19.5,0.,0.,0.,0,82.04,"AC-AC Klassenmittel"},
    // R36. Power is the grid or DC interface limit, never the EPS rating.
    {"solakonone","Solakon ONE",2110,800,4,2600,42.,25.5,28.5,0.,0.,0.,0,81.,"Techtest"},
    // 85.2 % is the path the comparison uses for this unit: PV input to AC.
    // AC in to AC out is 78.1 % (Techtest, M-5.0 V2+) and stands in the data sheet.
    {"maxxicharge5v2","Maxxisun Maxxicharge 5.0 V2 + CCU V2",5222,2300,3,3000,36.2,49.3,40.4,0.,0.,0.,0,85.2,"EnergieMagazin DC-AC 800 W",3000,2000},
    {"solmate3","EET SolMate 3",2560,800,0,0,45.,58.2,20.,0.,0.,0.,1,82.04,"AC-AC Klassenmittel",2500,800},
    // See research/spec/lab-comparison-1011.md for variant, test method and sources.
    {"sunm60g4","Deye SUN-M60G4-EU-Q0",0,600,2,840,28.05,19.,4.,96.,0.,0.},
    {"sunm100g4","Deye SUN-M100G4-EU-Q0",0,1000,2,1400,28.05,19.,4.,96.,0.,0.},
    // Ruhmeshalle. Independent test points and their measurement boundaries
    // are recorded in the accompanying reference table. Zero means unknown.
    // A17C1 / A17C2, dimensioned views on p. 6 of each installation guide.
    {"sb2pro","Anker SOLIX Solarbank 2 E1600 Pro",1600,800,4,2400,46.,24.9,25.4,0.,0.,0.,0,0.,"",0,1000,1000},
    {"sb2ac","Anker SOLIX Solarbank 2 E1600 AC",1600,800,2,1200,46.,24.9,25.4,0.,0.,0.,0,78.39,"SMARTzone AC-AC",1000,0,1200},
    {"sb1","Anker SOLIX Solarbank E1600",1600,800,2,800,42.,24.,23.2,0.,0.,0.,2,0.,"",800,800},
    {"hallhyper2000","Zendure Hyper 2000 + AB2000",1920,1200,2,1800,35.,37.6,20.2,0.,0.,0.,0,79.23,"SMARTzone AC-AC 400 W",1200,1200},
    {"pvhub1200","Zendure SolarFlow PVHub 1200 + AB1000",960,1200,2,800,36.3,48.25,20.,0.,0.,0.,2,0.,"",800},
    {"pvhub2000","Zendure SolarFlow Hub 2000 + AB2000",1920,1200,2,1800,36.3,59.4,20.,0.,0.,0.,2,0.,"",1200,1200},
    // Hoymiles MS-A2 EU V1.3, p.2 note 1. S-Miles Balcony permits 1000 VA
    // on the grid side. The standard connection remains limited to 800 W.
    {"msa2","Hoymiles MS-A2",2240,1000,0,0,45.5,45.7,22.,0.,0.,0.,1,88.91,"SMARTzone AC-AC 250 W",1000,1000,800,64900,33600},
    // For these batteries the existing keyed storage profiles carry conversion,
    // standby and ageing data. Don't replace a DC path with an AC test result.
    {"sb2plus","Anker SOLIX Solarbank 2 E1600 Plus",1600,800,2,1200,46.,24.9,25.4,0.,0.,0.,0,0.,"",0,1000,1000},
    {"sf800pro","Zendure SolarFlow 800 Pro",1920,800,4,2640,33.86,35.8,22.6,0.,0.,0.,0,0.,"",1440,1440,1000},
    {"venusa","MARSTEK VENUS A",2120,1200,4,2400,40.,16.8,28.5,0.,0.,0.,0,0.,"",1800,1200,1200},
    {"venuse3","MARSTEK VENUS E 3.0",5120,2500,0,0,48.,62.4,15.3,0.,0.,0.,1,0.,"",0,0,2500},
    // Shop comparison presets. Capacity and enclosure include the named pack.
    // HB-1920-AC-SV, German data sheet p.2 [1]. The adjustable
    // 2 kVA grid port includes microinverter output, not 2 kW of battery.
    {"hb1920ac","Hoymiles HiBattery 1920 AC",1920,2000,0,0,46.,20.3,24.,0.,0.,0.,1,0.,"",1000,1000,800},
    {"venusd","MARSTEK VENUS D + MST-E2.5ST-D",2560,2200,4,4000,48.,33.7,38.5,0.,0.,0.,0,0.,"",2500,2200,2200,119800,34700},
    {"sf1600acplus","Zendure SolarFlow 1600 AC+ + AB2000X",3840,1600,0,0,39.25,56.1,23.63,0.,0.,0.,1,0.,"",0,0,1600},
    {"streammicro","EcoFlow STREAM 800",0,800,2,1200,25.2,18.,3.5,93.2,7.96,6.05},
    // Mix: inverter ceiling. Standard operation is limited separately.
    {"sf3000mixacplus","Zendure SolarFlow 3000 Mix AC+",8038,3000,0,0,46.2,82.,23.4,0.,0.,0.,1,0.,"",3000,3000,0,139900,81000},
    {"sf4000mixpro","Zendure SolarFlow 4000 Mix Pro",8038,4000,2,8000,46.2,82.,23.4,0.,0.,0.,0,0.,"",4000,4000,0,173900,82000},
    {"sf4000mixacplus","Zendure SolarFlow 4000 Mix AC+",8038,4000,0,0,46.2,82.,23.4,0.,0.,0.,1,0.,"",4000,4000,0,160900,82000},
    {"sf2400ac","Zendure SolarFlow 2400 AC + 1 × AB3000X",2880,2400,0,0,41.,28.2,32.,0.,0.,0.,1,0.,"",2400,2400,0,54790,38000},
    {"sf2400ac2","Zendure SolarFlow 2400 AC + 2 × AB3000X",5760,2400,0,0,41.,47.6,32.,0.,0.,0.,1,0.,"",2400,2400,0,94900,64300},
    {"sf2400ac3","Zendure SolarFlow 2400 AC + 3 × AB3000X",8640,2400,0,0,41.,67.0,32.,0.,0.,0.,1,0.,"",2400,2400,0,131780,90600},
    {"sf2400ac4","Zendure SolarFlow 2400 AC + 4 × AB3000X",11520,2400,0,0,41.,86.4,32.,0.,0.,0.,1,0.,"",2400,2400,0,174900,116900},
    {"sbmaxac","Anker SOLIX Solarbank MAX AC (A17E2)",7000,800,0,0,67.,35.6,32.5,0.,0.,0.,1,0.,"",3000,800,0,148900,77000},
    {"streamac5000","EcoFlow STREAM AC 5000",5024,2500,0,0,29.5,48.9,28.7,0.,0.,0.,1,0.,"",2500,2500,0,129900,50000},
    {"sf2400acplus","Zendure SolarFlow 2400 AC+",2400,2400,0,0,32.6,29.4,25.1,0.,0.,0.,1,0.,"",2400,2400,0,53500,29000},
    {"streamac5000x2","2 × EcoFlow STREAM AC 5000 + Gateway",10048,5000,0,0,84.5,48.9,28.7,0.,0.,0.,1,0.,"",5000,5000,0,299700,109000},
    {"streamac5000x3","3 × EcoFlow STREAM AC 5000 + Gateway",15072,7400,0,0,139.5,48.9,28.7,0.,0.,0.,1,0.,"",7400,7400,0,429600,159000}
};
inline constexpr int labModelCount=int(sizeof(labModels)/sizeof(labModels[0]));
constexpr int labIndex(std::string_view key)
{
    for(int i=0;i<labModelCount;++i)
        if(key==labModels[i].key) return i;
    return -1;
}
inline constexpr int hallFirst=labIndex("sb2pro");
inline constexpr int labShopFirst=labIndex("hb1920ac");
static_assert(0<hallFirst && hallFirst<labShopFirst && labShopFirst<labModelCount);

// Connector centre relative to the stand. Shared by the enclosure and
// the plug lead so that a change of stack height keeps both seated.
struct LabGridPort { double x, side, height; };
constexpr LabGridPort labGridPort(const LabModel& m)
{
    const std::string_view key=m.key;
    if(key=="hb1920ac") return {7.4,1.,m.height-5.7};
    if(key=="venuse3") return {-2.6,1.,m.height-7.9};
    if(key=="sf1600acplus") return {4.7,-1.,m.height-5.};
    if(key=="msa2") return {2.1,-1.,m.height-10.};
    if(key=="sf3000mixacplus") return {.4,1.,m.height*.792};
    if(key=="sf4000mixacplus" || key=="sf4000mixpro") return {-4.6,1.,m.height*.702};
    if(key=="sf2400ac" || key=="sf2400ac2" || key=="sf2400ac3" || key=="sf2400ac4") return {-4.9,-1.,m.height-4.58};
    if(key=="sf2400acplus") return {7.18,-1.,19.17};
    if(key=="sbmaxac") return {9.6,1.,29.8};
    if(key=="streamac5000") return {10.85,0.,45.1};
    // The Gateway supplies the external GRID connector on the front at
    // Y=16.4 cm. The two or three individual rear outlets stay internal.
    if(key=="streamac5000x2" || key=="streamac5000x3") return {4.3,0.,68.};
    return {m.depth*.5,0.,11.1};
}
}
