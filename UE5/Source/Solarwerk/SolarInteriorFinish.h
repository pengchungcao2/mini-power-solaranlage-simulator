#pragma once

// Referenced by the plan swatches and both cutaways. All colours are sRGB.
namespace solar::interior
{
inline constexpr int floorTones[]={0xc49566,0xd5c3a9,0x7d503a,0xd4cbb9,0x69787d,0xb3664b};
inline constexpr int floorVariation[]={0xb8875c,0xccb99d,0x704734,0xcac1b1,0x637176,0xa95d44};
inline constexpr int wallTones[]={0xe7dacc,0xf3efe7,0xd9bf97,0x9eafa2,0x8c9fb3,0xc8876d};
inline constexpr int index(int value) { return value>=0 && value<6?value:0; }
inline constexpr int floorIndex(int tint)
{
    for(int i=0;i<6;++i) if(tint==floorTones[i] || tint==floorVariation[i]) return i;
    return -1;
}
// Zero keeps unrelated tints on their existing finish. Bedding has its own
// ivory swatch so that it does not catch highlights from glazed ceramics.
inline constexpr float furnitureRoughness(int tint)
{
    switch(tint)
    {
        case 0xf9f6ec: return .31f; // porcelain and enamel
        case 0xf8f6ec: case 0xa9bbc0:
        case 0xe3dccf: case 0xc3b8a6: return .88f; // bedding and linen
        case 0x8d9a93: case 0x5b6a65: case 0x5d7e80:
        case 0x8c6a63: return .79f; // matte upholstery and painted cabinetry
        case 0xa98670: return .68f; // clay
        default: return 0.f;
    }
}
inline constexpr bool plaster(int tint)
{
    for(const int value:wallTones) if(value==tint) return true;
    return false;
}
}
