#pragma once

#include <cassert>
#include <iterator>

// Headless HUD fixtures use the first three station IDs. Production
// resolves all stations through the Unreal UTF-8 conversion in SolarHUD.
namespace solarcity
{
inline FString name(int city)
{
    constexpr const TCHAR* names[]={L"München",L"Berlin",L"Hamburg"};
    assert(city>=0 && city<int(std::size(names)));
    return names[city];
}
template<class Climate>
inline FString place(int city,const Climate&)
{
    return name(city);
}
}
