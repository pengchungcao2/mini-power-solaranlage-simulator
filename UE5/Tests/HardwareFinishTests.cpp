// Standalone C++20. Validate the existing M_Surface parameter ranges.
// This checks the linear pigment inputs, not the output of the renderer.
#include "../Source/Solarwerk/SolarHardwareFinish.h"
#include "../Source/Solarwerk/SolarInteriorFinish.h"
#include "../Source/Solarwerk/SolarExterior.h"
#include <cassert>
#include <cmath>
#include <initializer_list>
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
        assert(f.metallic()>=0.f && f.metallic()<=1.f);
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
    // Previously every silver SolarFlow face followed satinPaint (0, .49).
    // Highlight response must survive in the lower shell, brow, trim and ribs.
    for(int rgb:{0x9ea5ae,0x8e939d,0xabb1ba,0x9ca4ae,0x989da3,0x9fa1a8,0xa8aab0,
                 0xb7bdc5,0xb7b9be,0xb0b5be,0x95999f,0xc0c4ca,0xbcbec4,
                 0x8e949a,0x6a7281,0x65727c,0x81878d})
    {
        const auto silver=surface(rgb);
        assert(silver.metallic()>.5f && silver.metallic()<1.f);
        assert(silver.roughness<.46f && silver.roughness>window.roughness);
    }
    // SOLIX faces used to be matte paint or inherit the default roughness.
    // The light upper facet and dark lower facet must respond differently.
    for(int rgb:{0x8c8d91,0x797b80,0x777980,0x99989a,0xa9a8ac,0x494b50,
                 0x50535a,0x575659,0x6c7077,0x79787c,0x97969a,0x6b6d72,
                 0x606268,0x72757a,0x616064,0x62656a,0x71777d,0x5c5b5e,
                 0x51545b,0x75797f,0x9ea0a5})
    {
        const auto pressed=surface(rgb);
        assert(pressed.metallic()>=.42f && pressed.metallic()<.90f);
        assert(pressed.roughness>.24f && pressed.roughness<.46f);
    }
    // White lettering disappeared on the earlier shared light silver paint.
    for(int rgb:{0x8c8d91,0x777980,0x99989a,0xa9a8ac}){
        const auto brow=surface(rgb);
        const float pigment=brow.channel(linear(rgb & 255));
        assert(pigment>.08f && pigment<.20f && brow.metallic()>.6f);
    }
    assert(surface(0x8c8d91).roughness<surface(0x494b50).roughness);
    assert(surface(0x97969a).roughness<surface(0x575659).roughness);
    assert(surface(0x0b0c0f).roughness==window.roughness);
    // MC4 seat, collar, neighbouring enclosures and glass are separate.
    for(int rgb:{0x8c8d92,0x9ea0a6,0x67696e,0x55575c,0x0d1118,0x0b0c0f})
        assert(surface(rgb).metallic()==0.f);
    // Guard against the former soft, almost matte return on a curved case.
    for(int rgb:{0x9ea5ae,0x9fa1a8,0x8e939d,0xabb1ba,0xb7b9be,0xbcbec4})
    {
        const auto f=surface(rgb);
        assert(f.metallic()>=.84f && f.microRoughness(false)<.3f);
        assert(f.microRoughness(true)<f.microRoughness(false) && f.microRoughness(true)>.18f);
    }
    assert(panel.microRoughness(true)==panel.roughness && window.microRoughness(true)==window.roughness);
    assert(surface(0xbcbec4).roughness<surface(0xb7b9be).roughness);
    assert(surface(0xb7b9be).roughness<surface(0x9ea5ae).roughness);
    for(int rgb:{0x9ea0a6,0xabadb1,0x55575c,0x101217,0x209d91})
        assert(surface(rgb).metallic()==0.f);
    static_assert(surface(0x8e9697).metallic()==1.f);
    static_assert(surface(0x8e9697).conductor && !surface(0xc4c8ca).conductor);
    static_assert(surface(0xc4c8ca).roughness>0.f && surface(0x101217).roughness>0.f);
    for(int rgb:{0x95999f,0x9ea5ae,0xb7b9be})
        assert(!surface(rgb).conductor && surface(rgb).roughness>surface(0x101217).roughness);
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
    std::printf("PASS: %d active swatches (%d exposed metals, %d other finishes), all RGB channels in range, no interior/exterior clash\n",
        total,metal,total-metal);
}
