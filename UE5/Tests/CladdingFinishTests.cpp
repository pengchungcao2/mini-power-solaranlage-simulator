// Standalone C++20. Validate every selectable wall and all roof batches,
// including the wall details represented by a texture shared with the roof.
#include "../Source/Solarwerk/SolarCladdingFinish.h"
#include "../Source/Solarwerk/SolarHardwareFinish.h"
#include "../Source/Solarwerk/SolarInteriorFinish.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using solar::cladding::surface;
using solar::exterior::tint;

static void check(int rgb,bool wall)
{
    const auto f=surface(rgb);
    assert(f.dry>0.f && f.dry<=1.f && f.wet>0.f && f.wet<f.dry);
    assert(f.wall==wall);
    assert(f.roughness(f.dry,0.f)==f.dry);
    assert(f.roughness(f.dry,.5f)<f.dry && f.roughness(f.dry,.5f)>f.wet);
    assert(f.rainLoss>0.f && f.rainLoss<.5f);
    assert(solar::hardware::surface(rgb).roughness==0.f);
    assert(!solar::interior::plaster(rgb));
    assert(solar::interior::floorIndex(rgb)<0);
}
int main()
{
    namespace e=solar::exterior;
    static_assert(surface(e::clinker[0]).dry!=surface(e::plaster[0]).dry);
    static_assert(surface(e::boards[3]).wet!=surface(e::cement[3]).wet);
    static_assert(surface(e::tiles[0]).dry>surface(0x454954).dry);
    // The equipment screen and PV glass used to share a key.
    static_assert(solar::hardware::surface(0x101217).roughness<.25f);
    static_assert(solar::hardware::surface(0x101a22).roughness==0.f);
    for(int i=0;i<6;++i)
    {
        for(int m=0;m<6;++m)check(e::wall(m,i),true);
        for(int k:{-7,4,10})check(tint(e::clinker[i],k),true);
        for(int k:{-6,5,-18})check(tint(e::boards[i],k),true);
        for(int k:{-4,4})check(tint(e::cement[i],k),true);
        if(i==0)continue;
        for(int k:{0,-8,6,-14,-5,4,-9}) check(tint(e::tiles[i],k),false);
        for(int k:{2,-3}) assert(!surface(tint(e::tiles[i],k)).wall);
    }
    for(int t:{0x9f4f34,0xb05d43,0x94452e,0x894834,0x454954})check(t,false);
    for(int t:{0x12171c,0x101a22,0x8e9697,0x111318,0x131f2b,0x101217})assert(surface(t).dry==0.f);
    for(int t:solar::interior::floorTones)assert(surface(t).dry==0.f);
    for(int t:solar::interior::wallTones)assert(surface(t).dry==0.f);
    std::puts("PASS 36 facade choices, wall trims, 40 pitched and 10 flat roof swatches, dry recovery and isolation");
}
