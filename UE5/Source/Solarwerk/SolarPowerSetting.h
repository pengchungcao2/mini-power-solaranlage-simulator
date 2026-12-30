#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>

// Local simulator controls. Both sliders change together, never the archive,
// an order, device telemetry or a physical inverter. Zero follows the current
// device maximum, so a later swap cannot inherit an old nameplate rating.
namespace solar::powercontrol
{
inline constexpr int minimumW=200;
inline constexpr std::uint64_t mask=(1u<<17)-1u, trial=1ull<<34, increment=1ull<<35;
inline std::atomic<std::uint64_t> setting{0};
inline unsigned revision() {return unsigned(setting.load()>>35);}
inline bool tariffDock() {return (setting.load()&trial)!=0;}
inline int input() {return int(setting.load()&mask);}
inline int output() {return int((setting.load()>>17)&mask);}
inline double charge(double maximum)
{
    const int value=input();
    return value?std::min(double(value),maximum):maximum;
}
inline double discharge(double maximum)
{
    const int value=output();
    return value?std::min(double(value),maximum):maximum;
}
inline void set(int inputW,int outputW,bool tariff)
{
    const auto value=[](int v){return std::uint64_t(v<=0?0:std::clamp(v,minimumW,int(mask)));};
    const auto limits=value(inputW)|(value(outputW)<<17)|(tariff?trial:0ull);
    const auto old=setting.load();
    if((old&(increment-1))!=limits) setting.store(((old&~(increment-1))+increment)|limits);
}
}
