#pragma once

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
    {"maxxicharge5v2","Maxxisun Maxxicharge 5.0 V2 + CCU V2",5222,2300,3,3000,36.2,49.3,40.4,0.,0.,0.,0,85.2,"EnergieMagazin DC-AC 800 W",0,2000},
    {"solmate3","EET SolMate 3",2560,800,0,0,45.,58.2,20.,0.,0.,0.,1,82.04,"AC-AC Klassenmittel"},
    // Ruhmeshalle. Independent test points and their measurement boundaries
    // are recorded in the accompanying reference table. Zero means unknown.
    // A17C1 / A17C2, dimensioned views on p. 6 of each installation guide.
    {"sb2pro","Anker SOLIX Solarbank 2 E1600 Pro",1600,800,4,2400,46.,24.9,25.4,0.,0.,0.},
    {"sb2ac","Anker SOLIX Solarbank 2 E1600 AC",1600,800,2,1200,46.,24.9,25.4,0.,0.,0.,0,78.39,"SMARTzone AC-AC"},
    {"sb1","Anker SOLIX Solarbank E1600",1600,800,2,800,42.,24.,23.2,0.,0.,0.,2},
    {"hallhyper2000","Zendure Hyper 2000 + AB2000",1920,1200,2,1800,35.,37.6,20.2,0.,0.,0.,0,79.23,"SMARTzone AC-AC 400 W"},
    {"pvhub1200","Zendure SolarFlow PVHub 1200 + AB1000",960,1200,2,800,36.3,48.25,20.,0.,0.,0.,2,0.,"",800},
    {"pvhub2000","Zendure SolarFlow Hub 2000 + AB2000",1920,1200,2,1800,36.3,59.4,20.,0.,0.,0.,2},
    {"msa2","Hoymiles MS-A2",2240,800,0,0,45.5,45.7,22.,0.,0.,0.,1,88.91,"SMARTzone AC-AC 250 W"}
};
inline constexpr int hallFirst=12;
inline constexpr int labModelCount=int(sizeof(labModels)/sizeof(labModels[0]));
}
