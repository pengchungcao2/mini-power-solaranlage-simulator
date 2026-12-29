#pragma once

#include "SolarStandby.h"
#include <string_view>

// Whether the tracker of a device sweeps the whole power curve from time to
// time. Behind a partial shadow a module or a string has more than one peak.
// A tracker that only climbs stays on the peak next to the open-circuit
// voltage, and a bypassed cell group then costs far more than its own share.
// Where the sweep is a setting, the game takes it as switched on: whoever
// installs under a shadow turns it on. Sources and the basis of every row:
// research/spec/mppt-scan.md.
namespace solar::peakscan
{
enum class Sweep : unsigned char { None, Optional, Always };
enum class Basis : unsigned char { Manual, Test, UserReport, BrandMean, GroupMean };
struct Row
{
    std::string_view id;
    unsigned char sweep,basis;
};
inline constexpr Row rows[]={
#include "SolarPeakScanData.inl"
};
constexpr const Row* find(std::string_view id)
{
    for(const auto& r:rows) if(id==r.id) return &r;
    return nullptr;
}
// Installed device number, as in standby::unitId. A device without a row
// keeps the sweep, as every device did before the table.
constexpr bool sweeps(int unit)
{
    const auto* r=find(standby::unitId(unit));
    return !r || Sweep(r->sweep)!=Sweep::None;
}
// A comparison storage with module inputs of its own. None of them has a
// statement of its own, so the class of the plug-in storage units applies.
constexpr bool sweeps(std::string_view key)
{
    const auto* r=find(key);
    return r && Sweep(r->sweep)!=Sweep::None;
}
}
