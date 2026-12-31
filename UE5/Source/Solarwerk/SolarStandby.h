#pragma once

#include <algorithm>
#include <string_view>

// What a storage, a hybrid inverter or a microinverter takes for itself.
// The cycle records in SolarStorageData.inl come from charge and discharge
// tests at 200 W and more. They already hold the electronics' share while
// power flows. What they cannot hold is the time in between and the range
// below the lowest test point. Both are kept here.
//   awake  switched on, neither charging nor discharging
//   rest   empty at the floor, asleep where the unit can sleep
// Sources and the basis of every row: research/spec/standby-filled.md.
namespace solar::standby
{
enum class Basis : unsigned char { Reading, DataSheet, BrandMean, GroupMean };
struct Draw
{
    std::string_view id;
    double awakeW, gridShare, restW;
    unsigned char basis;
    double gridW() const { return awakeW*gridShare; }
    double batteryW() const { return awakeW-gridW(); }
    Basis source() const { return Basis(basis); }
};
inline constexpr double msa2GridW=3.5, msa2PairGridW=6.5;
inline constexpr double hoymilesBatteryW=(0.+.39)/2.;
inline constexpr double hoymilesGridW=(7.5+4.+msa2GridW)/3.;
inline constexpr Draw msa2Pair={"msa2",msa2PairGridW+2.*hoymilesBatteryW,
    msa2PairGridW/(msa2PairGridW+2.*hoymilesBatteryW),msa2PairGridW+2.*hoymilesBatteryW,2};
inline constexpr Draw draws[]={
#include "SolarStandbyData.inl"
};
// The measured SF2400 AC already includes its first AB3000X. The other
// presets add identical expansion modules to that single controller.
constexpr int additionalAB3000X(std::string_view key)
{
    return key=="sf2400ac2"?1:key=="sf2400ac3"?2:key=="sf2400ac4"?3:0;
}
constexpr std::string_view acKey(int id)
{
    constexpr std::string_view ids[]={"streamac5000","sf2400ac","sf2400acplus","sbmaxac","sf3000mixacplus","sf4000mixacplus","streamac5000x2","streamac5000x3"};
    return id>=0 && id<int(sizeof(ids)/sizeof(ids[0]))?ids[id]:std::string_view{};
}
constexpr int streamStore(std::string_view key)
{
    return key==acKey(0)?0:key==acKey(6)?6:key==acKey(7)?7:-1;
}
constexpr int streamHeads(std::string_view key)
{
    return key==acKey(6)?2:key==acKey(7)?3:1;
}
constexpr std::string_view trialBase(std::string_view key)
{
    if(streamHeads(key)>1) return acKey(0);
    return additionalAB3000X(key)?"sf2400ac":key;
}
constexpr const Draw* recorded(std::string_view id)
{
    for(const auto& d:draws) if(id==d.id) return &d;
    return nullptr;
}
constexpr Draw extendedAC(std::string_view key)
{
    const auto& base=*recorded(trialBase(key));
    const int heads=streamHeads(key);
    if(heads>1) return {key,heads*base.awakeW,base.gridShare,heads*base.restW,base.basis};
    const auto& pack=*recorded("ab3000x");
    const int n=additionalAB3000X(key);
    const double awake=base.awakeW+n*pack.awakeW;
    const double grid=base.awakeW*base.gridShare+n*pack.awakeW*pack.gridShare;
    return {key,awake,grid/awake,base.restW+n*pack.restW,pack.basis};
}
inline constexpr Draw extendedDraws[]={
    extendedAC("sf2400ac2"),extendedAC("sf2400ac3"),extendedAC("sf2400ac4"),
    extendedAC("streamac5000x2"),extendedAC("streamac5000x3")
};
constexpr const Draw* find(std::string_view id)
{
    for(const auto& row:extendedDraws) if(row.id==id) return &row;
    return recorded(id);
}
// Installed device number to the row of the table. Hybrid systems use the
// row of their battery tower, which already holds the inverter's night draw.
constexpr std::string_view unitId(int unit)
{
    switch(unit)
    {
        case 0: return "hms800";
        case 1: return "hms1600";
        case 2: return "sb3pro";
        case 3: return "sf800pro2";
        case 4: return "sb4pro";
        case 5: return "hb4020x";
        case 6: return "hb4020ac";
        case 7: return "streamultra";
        case 8: return "hit10lg3";
        case 9: return "hit12lg3";
        case 10: return "hit15lg3";
        case 11: return "hit20lg3";
        case 12: case 13: case 14: case 15: return "hit-unassigned";
        case 16: return "stream5000";
        case 17: case 18: return "hms2000";
        case 19: return "hms2000";
        case 20: return "sun2000mb0";
        case 21: return "luna14s1";
        case 22: return "sxt500";
        case 23: return "sf2400pro";
        case 24: return "sxt500pro";
        case 25: return "bdm600x";
        case 26: return "sun2000map0";
        case 27: return "luna7s1";
        case 28: return "luna14s1";
        case 29: return "luna21s1";
        case 30: return "sbmax";
        case 31: return "hms4001t";
        default: return {};
    }
}
// Order of storagePacks in SolarUpgrade.h.
constexpr std::string_view packId(int pack)
{
    constexpr std::string_view ids[]={"bp1600","bp2700","bp5000","ab2000l","hb4020s","stream5000ext","sxtb500","ab3000l","bp7000","ab3000x","venusdext","msa2"};
    return pack>=0 && pack<int(sizeof(ids)/sizeof(ids[0]))?ids[pack]:std::string_view{};
}
constexpr const Draw* forUnit(int unit) { return find(unitId(unit)); }
constexpr const Draw* forPack(int pack) { return find(packId(pack)); }
// SMARTzone's dedicated dual test is a system reading, not 2 x single.
// Standby on the battery side is still estimated for each unit separately.
template<class B> inline bool pairedMSA2(const B& b)
{
    return b.packs==1 && packId(b.pack)=="msa2" && b.labModel() &&
           std::string_view(b.labModel()->key)=="msa2";
}
// The AC+ laboratory preset is the bundle with one external battery.
// The bare controller's measured standby excludes the extra BMS.
constexpr const Draw* trialExpansion(std::string_view key)
{
    return key=="sf1600acplus"?find("ab2000x"):nullptr;
}

// The lowest output of the cycle tests. Below it the fixed share grows.
inline constexpr double testFloorW=200.;
// Output leg at a small load. The leg measured at the test floor is split
// into a part that scales with the power and the fixed draw of the awake
// unit. Returns the measured leg unchanged at and above the test floor.
inline double smallLoadLeg(double measuredLeg,double awakeW,double outputW,double floorW=testFloorW)
{
    if(awakeW<=0. || measuredLeg<=0. || outputW<=0. || floorW<=0. || outputW>=floorW) return measuredLeg;
    const double scaled=floorW/measuredLeg-awakeW;
    // The fixed draw cannot exceed everything the test lost at its floor.
    if(scaled<=floorW) return measuredLeg;
    return outputW/(outputW*scaled/floorW+awakeW);
}
// A rack or high-voltage system has no cycle test of its own. Its generic
// leg stands at a quarter of the discharge limit, as the 200 W floor does
// for an 800 W unit.
inline constexpr double rackFloorShare=.25;
// A module optimizer feeds its electronics from its module while that
// delivers. Row "ts4ao" of the table.
constexpr double optimizerW()
{
    const auto* d=find("ts4ao");
    return d?d->awakeW:0.;
}
}
