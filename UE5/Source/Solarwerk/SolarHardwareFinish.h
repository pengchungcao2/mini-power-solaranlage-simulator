#pragma once

// M_Surface has just Color (linear RGB), Roughness and Metallic. Scene
// primitives share a material instance by shape and sRGB swatch, even when
// the same item moves from its carton to a rack. Only list hardware swatches
// here. Broad scene colours such as Iron and White also occur in buildings.
namespace solar::hardware
{
struct Finish
{
    float roughness=0.f;
    bool conductor=false;
    float gain=1.f,offset=0.f;
    constexpr float channel(float linear) const { return linear*gain+offset; }
};

// The top layer determines whether Color encodes diffuse paint or the
// normal-incidence reflectance of exposed metal. The lightness transforms
// are bounded for all swatches in their groups. Preserve the small tint
// differences between faces, seams and ribs when working in linear light.
// https://dev.epicgames.com/documentation/en-us/unreal-engine/physically-based-materials-in-unreal-engine
// 2026-12-29: every coat is a step rougher, so direct sun gives a broad
// sheen instead of a hard glint. Anodised and cast metal .37 to .49, enamel
// and satin paint .47 to .49, powder coat .56, moulded plastic .60. White
// enamel is also slightly darker to keep detail in full sun.
inline constexpr Finish aluminum{.37f,true,.31f,.65f};
inline constexpr Finish castAlloy{.49f,true,.36f,.56f};
inline constexpr Finish galvanized{.46f,true,.28f,.47f};
inline constexpr Finish brass{.34f,true,1.42f};
inline constexpr Finish lightPaint{.47f,false,.86f};
inline constexpr Finish satinPaint{.49f,false,.98f};
inline constexpr Finish powderCoat{.56f,false,.98f,.005f};
inline constexpr Finish polymer{.60f,false,.97f,.008f};
inline constexpr Finish jacket{.675f,false,.97f,.011f};
inline constexpr Finish gasket{.75f,false,.98f,.007f};
inline constexpr Finish lens{.19f,false};
inline constexpr Finish display{.25f,false};

constexpr Finish surface(int tint)
{
    switch(tint)
    {
        // NEP machined cover and seam, Deye fin edges, rough castings.
        case 0xd8dbdb: case 0xc0c5c6: case 0xadb3b5: case 0xd3d5d6:
            return aluminum;
        case 0xb6bcbf: case 0x919599: case 0xbec4c7: case 0x93989b:
            return castAlloy;
        case 0x878d91: case 0x8e9697: case 0xb2b9ba:
            return galvanized;
        case 0xc79946: case 0xbfa977:
            return brass;

        // Light enamel on the SUN2000, LUNA, HIT, SunEnergyXT and
        // neighbouring detachable covers. Retain the highlight headroom.
        case 0xe9ebed: case 0xf2f2f2: case 0xe7e6e2: case 0xf2f1ee:
        case 0xf1f0eb: case 0xe9ebe9: case 0xdedfdc: case 0xd3d7d9:
        case 0xdde0e1: case 0xd3d7da: case 0xd9dcde: case 0xe1e4e6:
        case 0xeff1f2: case 0xd0d5da:
            return lightPaint;

        // Silver and coloured finishes on storage fronts, extensions and
        // the HMS rear plate. The underlying sheet is not bare metal.
        case 0x8c8d92: case 0x797b80: case 0x606268: case 0x72757a:
        case 0xafb4b8: case 0xc4c8ca: case 0xb4bdc6: case 0xabadb1:
        case 0x9ca4ae: case 0x71777d: case 0x626568: case 0x9ea0a6:
        case 0xb7b9be: case 0xadafb2: case 0xc0c6c7: case 0xacada8:
        case 0xa7adb4: case 0x8e939d: case 0xabb1ba: case 0xb0b5be:
        case 0xc0c4ca: case 0x9ea5ae: case 0xb7bdc5: case 0xb3bac0:
        case 0xc6c9cd: case 0x777980: case 0x99989a: case 0x989da3:
        case 0x95999f: case 0x8992aa: case 0x646e88: case 0x6a6d75:
            return satinPaint;
        case 0x494b50: case 0x2d3034: case 0x44484a: case 0x67696e:
        case 0x35383e: case 0x44484d: case 0x495963: case 0x52636c:
        case 0x51545b: case 0x50535a: case 0x70747b: case 0x43474d:
        case 0x1b1f26: case 0x292c33: case 0x555d66: case 0x55575c:
        case 0x32383d: case 0x454b50: case 0x292f33: case 0x23292e:
        case 0x23282d: case 0x30363c: case 0x535960: case 0x171b21:
        case 0x44484e: case 0x11151c: case 0x42495f: case 0x65727c:
            return powderCoat;

        // Meter mouldings, connector bodies, strain reliefs and cable.
        case 0x1e2025: case 0x32353a: case 0x323538: case 0x414448:
        case 0x202328: case 0x34373a: case 0x292c2e: case 0x292c30:
        case 0x343b40: case 0x24262b: case 0x3e4547: case 0x429074:
        case 0xedeeeb: case 0xd3d5d4: case 0xeeeeea: case 0xc8cdcd:
            return polymer;
        case 0x22262b: case 0x111419:
            return jacket;
        case 0x111318: case 0x06080c: case 0x080a0f: case 0x080a0b:
            return gasket;

        // Opaque smoked glass with a reflective face, never an emissive
        // shader. Leave the dedicated powered and unpowered LED tints alone.
        case 0x242529: case 0x0d1118: case 0x090b0f: case 0x050812:
        case 0x141b24: case 0x101217:
            return lens;
        case 0x65696e: case 0xb7c9b2: case 0x586354: case 0x93a993:
        case 0x48503b: case 0x143748: case 0x93a7a5:
            return display;
        default: return {};
    }
}
}
