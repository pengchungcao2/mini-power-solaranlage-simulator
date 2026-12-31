#include "../Source/Solarwerk/SolarLunar.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main()
{
    using solar::lunar::position;
    constexpr int berlin=1,london=12;
    // UTC phase instants, converted to the simulation's local civil time.
    // 8 April 2024 solar eclipse, 25 March 2024 penumbral lunar eclipse.
    const auto eclipse=position(2024,4,8,20.+21./60.,berlin);
    const auto full=position(2024,3,25,8.,berlin);
    const auto first=position(2024,4,15,21.+13./60.,berlin);
    const auto last=position(2024,4,2,5.25,berlin);
    assert(eclipse.lit<.001 && (eclipse.phase<.002 || eclipse.phase>.998));
    assert(full.lit>.999 && std::abs(full.phase-.5)<.002);
    assert(std::abs(first.phase-.25)<.002 && std::abs(first.lit-.5)<.01);
    assert(std::abs(last.phase-.75)<.002 && std::abs(last.lit-.5)<.01);
    assert(std::sin(first.brightAngle)>0. && std::sin(last.brightAngle)<0.);
    assert(std::abs(position(2024,2,29,24.,berlin).up-position(2024,3,1,0.,berlin).up)<1.e-10);
    for(const auto& v:{eclipse,full,first,last})
    {
        assert(v.phase>=0. && v.phase<1. && v.lit>=0. && v.lit<=1.);
        assert(std::abs(v.south*v.south+v.west*v.west+v.up*v.up-1.)<1.e-12);
        assert(std::isfinite(v.brightAngle));
    }

    // Berlin near the March equinox: a full moon rises in the east,
    // transits south and sets in the west. Parallax is included.
    const auto rising=position(2024,3,24,16.,berlin);
    const auto evening=position(2024,3,24,21.,berlin);
    const auto midnight=position(2024,3,25,0.,berlin);
    const auto morning=position(2024,3,25,4.,berlin);
    const auto setting=position(2024,3,25,9.,berlin);
    assert(rising.up<0. && evening.up>0. && evening.west<0.);
    assert(midnight.up>evening.up && midnight.up>morning.up && midnight.south>0.);
    assert(morning.up>0. && setting.up<0. && morning.west>0.);
    assert(std::abs(midnight.up-position(2024,3,24,24.,berlin).up)<1.e-10);

    const auto uk=position(2024,4,8,19.+21./60.,london);
    assert(std::abs(uk.phase-eclipse.phase)<1.e-10 && uk.up>eclipse.up+.05);
    solar::weather::LocalClimate cell;
    cell.source=berlin;
    cell.cell=42;
    cell.latitude=52.52;
    cell.longitude=6.;
    const auto west=position(2024,4,8,20.+21./60.,berlin,cell);
    assert(west.up>eclipse.up && west.phase==eclipse.phase);
    assert(position(2024,4,8,20.+21./60.,london,cell).up==position(2024,4,8,20.+21./60.,london).up);
    assert(std::abs(position(2025,4,8,20.+21./60.,berlin).phase-eclipse.phase)>.1);
    std::printf("Lunar phase (new/first/full/last) %.6f %.6f %.6f %.6f; Berlin evening, transit, morning up %.4f %.4f %.4f\n",
                eclipse.phase,first.phase,full.phase,last.phase,evening.up,midnight.up,morning.up);
}
