// Standalone C++20. Validate the existing M_Surface parameter ranges.
// This checks the linear pigment inputs, not the output of the renderer.
#include "../Source/Solarwerk/SolarHardwareFinish.h"
#include "../Source/Solarwerk/SolarInteriorFinish.h"
#include "../Source/Solarwerk/SolarExterior.h"
#include <cassert>
#include <cmath>
#include <cstdio>

static float linear(int byte)
{
    const float s=float(byte)/255.f;
    return s<=.04045f?s/12.92f:std::pow((s+.055f)/1.055f,2.4f);
}

int main()
{
    using solar::hardware::surface;
    int total=0,metal=0;
    for(int rgb=0;rgb<0x1000000;++rgb)
    {
        const auto f=surface(rgb);
        if(!f.roughness) continue;
        ++total;
        metal+=int(f.conductor);
        assert(f.roughness>=.1f && f.roughness<=1.f && f.gain>0.f);
        for(int shift=0;shift<=16;shift+=8)
        {
            const float out=f.channel(linear((rgb>>shift)&255));
            assert(std::isfinite(out) && out>=0.f && out<=1.f);
        }
        assert(!solar::interior::plaster(rgb));
        assert(solar::interior::floorIndex(rgb)<0);
        assert(solar::exterior::finish(rgb)==solar::exterior::Finish::Existing);
    }
    const auto panel=surface(0xf2f2f2),window=surface(0x242529);
    const auto heatSink=surface(0xb6bcbf),cover=surface(0xd8dbdb);
    const auto housing=surface(0x1e2025),gland=surface(0x111318),lead=surface(0x22262b);
    assert(cover.conductor && heatSink.conductor && surface(0xc79946).conductor);
    assert(cover.roughness<heatSink.roughness && cover.channel(linear(216))>.8f);
    assert(!panel.conductor && !window.conductor && panel.channel(linear(242))<.81f);
    assert(!housing.conductor && !gland.conductor && !lead.conductor);
    assert(window.roughness<panel.roughness && panel.roughness<housing.roughness);
    assert(housing.roughness<lead.roughness && lead.roughness<gland.roughness);
    assert(!surface(0x797b80).conductor && !surface(0x494b50).conductor);
    // Powered LEDs, input polarity, windows, outlines and general-purpose
    // scene tints must continue through the existing renderer.
    constexpr int keep[]={0x59d5ff,0x426375,0x60dbb4,0x73ebc9,0x9b4436,0x2d4354,
        0x203446,0x44e7c4,0xffb025,0xff4c35,0x12171c,0x59666c,0x808689,0xe7e5df,0xafbdc4};
    for(int rgb:keep)assert(surface(rgb).roughness==0.f);
    std::printf("PASS: %d active swatches (%d exposed metals, %d dielectrics), all RGB channels in range, no interior/exterior clash\n",
        total,metal,total-metal);
}
