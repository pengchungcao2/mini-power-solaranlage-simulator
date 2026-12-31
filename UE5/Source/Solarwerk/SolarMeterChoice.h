#pragma once
#include "SolarMax.h"

// Archive IDs 0 and 1 belong to the old radio/LAN game meters. A product
// keeps its ID even if the selection order or the supported list changes.
namespace solar::meterchoice
{
enum class Id
{
    Legacy=0, LegacyLan=1, Solix2=2, ZenCT=3, HoyCT=4, Eco=5, HitKit=6,
    Dtsu=7, ShellyPro=8, Shelly=9, TrackerIR=10, Solix=11, ZenD0=12, ZenP1=13,
    Tracker=14, EcoP1=15, EcoDual=16, EcoShelly=17, Wizard=18, Tibber=19,
    Shelly50=20, TrackerP1=21, Yds=22, Dtsu71=23, Dhsu=24, Shelly400=25, Shelly63=26
};
enum class Match { Compatible, Conditional, Incompatible, Unverified };
// A comparison-only sensor profile, never an equipment or archive ID.
inline constexpr int venusD=-14005;
inline constexpr int microStorage=-11041;
struct Entry { Id id; const char* name; unsigned systems; };
// German models only. A shared manufacturer or connector does not imply
// support. The LUNA kit has a fixed item on its delivery note.
constexpr unsigned a3=1,a4=2,z8=4,z24=8,hi=16,ultra=32,stream=64,hit=128,mb0=256,luna=512,sxt=1024,map0=2048,sbMax=4096;
// The simulation keeps the same choices for AE111 and A17E2. A shared
// profile does not establish support for both physical devices.
constexpr unsigned anker=a3|a4|sbMax,zendure=z8|z24,ecoflow=ultra|stream;
inline constexpr Entry choices[]={
    {Id::Solix2,"Anker SOLIX Smart Meter Gen 2",anker},
    {Id::ZenCT,"Zendure Smart Meter 3CT",zendure},
    {Id::HoyCT,"Hoymiles HMeter-CT-T120-RW",hi},
    {Id::Eco,"EcoFlow Smart Meter",ecoflow},
    {Id::HitKit,"Hoymiles HIT · Set-Zähler + CT",hit},
    {Id::Dtsu,"Huawei DTSU666-H",mb0|luna|map0},
    {Id::ShellyPro,"Shelly Pro 3EM",anker|zendure|hi|ecoflow|sxt},
    {Id::Shelly,"Shelly 3EM",anker|zendure|stream|sxt},
    {Id::TrackerIR,"everHome EcoTracker IR",a3|a4|zendure|hi|stream|sxt},
    {Id::Solix,"Anker SOLIX Smart Meter",anker},
    {Id::ZenD0,"Zendure Smart Meter D0",zendure},
    {Id::ZenP1,"Zendure Smart Meter P1",zendure},
    {Id::Tracker,"everHome EcoTracker",z8},
    {Id::EcoP1,"EcoFlow P1 Meter",stream},
    {Id::EcoDual,"EcoFlow Dual Channel Smart Meter",stream},
    {Id::EcoShelly,"EcoFlow × Shelly Smart Meter",ecoflow},
    {Id::Wizard,"HomeWizard P1",stream},
    {Id::Tibber,"Tibber Pulse IR",stream},
    {Id::Shelly50,"Shelly Pro EM-50",sxt},
    {Id::TrackerP1,"everHome EcoTracker P1",sxt|z24},
    {Id::Shelly400,"Shelly Pro 3EM-400",z24},
    {Id::Shelly63,"Shelly Pro 3EM-3CT63",z24},
    {Id::Yds,"Huawei YDS60-C24",mb0|map0},
    // EDOC1100388503, section 5. On MB0, EDOC1100335368 also requires
    // SUN2000MB V200R023C10SPC200 or newer, which the game cannot verify.
    {Id::Dtsu71,"Huawei DTSU71",map0},
    {Id::Dhsu,"Huawei DHSU1079-CT",map0}
};
constexpr int count=int(sizeof(choices)/sizeof(choices[0]));
// Only the in-game choice lists coincide. The AC appliance keeps its own
// identity, rating and price, separate from the installed microinverter.
constexpr int profile(int unit,int acStore)
{
    switch(acStore)
    {
        case 0:case 6:case 7:return 16; // STREAM AC 5000, standalone or via STREAM Gateway
        case 1:return 3;  // SolarFlow 2400 AC with AB3000X
        case 2:case 4:case 5:return 23; // SolarFlow 2400 AC+ / Mix AC+
        case 3:return solarbankMaxUnit; // Solarbank Max AC
        default:return unit;
    }
}
constexpr unsigned family(int unit)
{
    if(unit>=8 && unit<=15) return hit;
    if(unit>=26 && unit<=29) return map0;
    switch(unit)
    {
        case solarbankMaxUnit:return sbMax;
        case 2:return a3;
        case 3:return z8;
        case 4:return a4;
        case 5:case 6:return hi;
        case 7:return ultra;
        case 16:return stream;
        case 20:return mb0;
        case 21:return luna;
        case 22:case 24:return sxt;
        case 23:return z24;
        default:return 0;
    }
}
constexpr bool standardShelly(Id id) { return id==Id::Shelly || id==Id::ShellyPro; }
// Model suffixes have separate IDs, never a prefix match. The Anker app
// requires a standard meter, a suitable firmware release and Shelly Cloud.
// https://www.ankersolix.com/de/blogs/balkonkraftwerk/verbinde-deinen-shelly-zahler-mit-der-anker-app
// EcoFlow lists the two SPEM variants separately from its co-branded LAN meter.
// https://de.ecoflow.com/pages/ecoflow-installation-terms-conditions (B, 2)
// https://uk.ecoflow.com/products/stream-series-solar-battery-storage?view=bkw-stream-5000
constexpr Match compatibility(int unit,int dock,Id id)
{
    // Mini Power lists Shelly integration for VENUS D. Meter and firmware
    // must be checked separately. Do not treat it as a bundled sensor.
    if(unit==venusD) return id==Id::ShellyPro?Match::Conditional:Match::Unverified;
    if(unit==microStorage) return id==Id::ShellyPro || id==Id::TrackerIR?Match::Conditional:Match::Unverified;
    const unsigned system=family(unit);
    if((system&anker) && (id==Id::Shelly400 || id==Id::Shelly63)) return Match::Incompatible;
    if((system&anker) && dock==0 && id==Id::TrackerIR)
        return unit==2?Match::Incompatible:Match::Unverified;
    for(auto& row:choices) if(row.id==id && (row.systems&system))
    {
        if(((system&anker) && standardShelly(id)) ||
           (system==a3 && id==Id::TrackerIR) ||
           (system==stream && (standardShelly(id) || id==Id::Tibber)))
            return Match::Conditional;
        return Match::Compatible;
    }
    return Match::Unverified;
}
constexpr bool allowed(int unit,int dock,Id id)
{
    const auto status=compatibility(unit,dock,id);
    return status==Match::Compatible || status==Match::Conditional;
}
constexpr Id next(int unit,int dock,Id current=Id::Legacy,int direction=1)
{
    int start=-1;
    for(int i=0;i<count;++i) if(choices[i].id==current) start=i;
    for(int n=1;n<=count;++n)
    {
        const auto id=choices[(start+(direction<0?-n:n)+2*count)%count].id;
        if(allowed(unit,dock,id)) return id;
    }
    return Id::Legacy;
}
constexpr const char* name(int unit,Id id,bool lan=false)
{
    for(auto& row:choices) if(row.id==id) return row.name;
    if(unit==21) return "Huawei DTSU666-H";
    if((unit==2 || unit==4 || unit==solarbankMaxUnit) && !lan) return "Anker SOLIX Smart Meter Gen 2";
    return lan?"Smart Meter · LAN · Spielmodell":"Smart Meter · Funk · Spielmodell";
}
constexpr bool reader(Id id)
{
    return id==Id::TrackerIR || id==Id::Tracker || id==Id::TrackerP1 || id==Id::ZenD0 ||
        id==Id::ZenP1 || id==Id::EcoP1 || id==Id::Wizard || id==Id::Tibber;
}
constexpr const char* note(int unit,int dock,Id id)
{
    if((family(unit)&anker) && standardShelly(id)) return "Nur Standardmodelle. Shelly Cloud und Kontoverknüpfung nötig.";
    if(unit==2 && dock==0 && id==Id::TrackerIR) return "EcoTracker IR: kein Power Dock";
    if(unit==4 && dock==0 && id==Id::TrackerIR) return "EcoTracker IR am Dock ungeprüft";
    if(compatibility(unit,dock,id)==Match::Incompatible) return "Nicht kompatibel";
    if(compatibility(unit,dock,id)==Match::Unverified) return "Zu prüfen";
    if(unit==2 && id==Id::TrackerIR) return "Nur mit App-Modus Eigenverbrauch. Kein Power Dock.";
    if(unit==4 && id==Id::TrackerIR) return "EcoTracker IR am Dock ungeprüft";
    if(unit==16 && compatibility(unit,dock,id)==Match::Conditional) return "Fernzugriff erforderlich. Keine lokale Steuerung.";
    if(unit==21) return "Der Huawei-Speicher wird mit DTSU666-H geliefert.";
    if(unit==20) return "DTSU71 und DHSU1079-CT: Firmware prüfen.";
    if(family(unit)==hit) return "Hoymiles Meter-1T-G3 · RS485";
    if((unit==5 || unit==6) && id!=Id::HoyCT) return "Ein Zähler pro System. Gemeinsames WLAN nötig.";
    if(id==Id::ZenD0 || id==Id::ZenP1 || id==Id::TrackerP1)
        return "D0 und P1 sind nicht austauschbar. Anschluss prüfen.";
    if(reader(id)) return "Passende Schnittstelle am Hauszähler erforderlich.";
    return "Nur passende Zähler. Weitere Modelle nicht bestätigt.";
}

// These are display hints, not new order records. Pairing is limited to
// reading the household meter. It grants no write access to another device.
constexpr const char* status(Match match)
{
    switch(match)
    {
        case Match::Compatible:return "Kompatibel";
        case Match::Conditional:return "Bedingt kompatibel";
        case Match::Incompatible:return "Nicht kompatibel";
        default:return "Zu prüfen";
    }
}
// A legacy game option may still be selected for simulation. Manufacturer
// evidence belongs to the exact model. A17E2's FAQ confirms the standard
// Shelly meters, but does not confirm the same pair on the AE111.
// https://www.ankersolix.com/de/balkonkraftwerk-mit-speicher/solarbank-max-a17e2
constexpr Match evidence(int unit,int acStore,int dock,Id id)
{
    const int model=profile(unit,acStore);
    if(model==solarbankMaxUnit && acStore<0 && standardShelly(id)) return Match::Unverified;
    return compatibility(model,dock,id);
}
// https://www.zendure.de/products/zendure-solarflow-2400-ac-plus
// https://www.zendure.de/products/zendure-solarflow-800-pro-2
constexpr const char* source(int unit,int acStore,int dock,Id id)
{
    const int model=profile(unit,acStore);
    if(evidence(unit,acStore,dock,id)!=Match::Unverified)
    {
        if((family(model)&anker) && standardShelly(id)) return "Anker SOLIX DE · Shelly und Anker-App";
        if(model==16) return "EcoFlow · STREAM 5000 / STREAM AC 5000 · FAQ";
        if(acStore==2) return "Zendure DE · SolarFlow 2400 AC+";
        if(model==3 && acStore<0) return "Zendure DE · SolarFlow 800 Pro 2";
    }
    return "Simulation der Kopplung, keine echte App-Verbindung.";
}
constexpr const char* path(int unit,int dock,Id id)
{
    if(!allowed(unit,dock,id)) return "Zu prüfen";
    if((family(unit)&anker) && standardShelly(id)) return "Aktuelle Anker-App und Firmware für Drittanbieter-Zähler nötig.";
    if(unit==16 && id==Id::ShellyPro) return "Nur SPEM-003CEBEU120 oder SPEM-003CEBEU.";
    if(unit==16 && (id==Id::Shelly || id==Id::Tibber)) return "Messwerte nur online.";
    if(unit==16) return "Messwerte über das Heimnetz.";
    return "Cloud und Firmware prüfen.";
}
// Show the near names side by side even when switching skips a forbidden
// or unverified item. Huawei and HIT use their own meter families.
constexpr Id related(int unit,int index)
{
    constexpr Id shelly[]={Id::ShellyPro,Id::Shelly400,Id::Shelly63,Id::TrackerIR};
    constexpr Id serial[]={Id::Dtsu,Id::Yds,Id::Dtsu71,Id::Dhsu};
    if(index<0 || index>=4) return Id::Legacy;
    if(family(unit)==hit && index==0) return Id::HitKit;
    return family(unit)&(hit|mb0|luna|map0)?serial[index]:shelly[index];
}
}
