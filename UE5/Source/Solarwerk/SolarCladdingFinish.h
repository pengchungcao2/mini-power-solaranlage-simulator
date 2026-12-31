#pragma once
#include "SolarExterior.h"

// Visual estimates for the existing M_Stucco, M_Brick, M_Timber,
// M_Mineral and M_Clay scans. Only these building swatches are classified.
// A tile and a cut brick can use the same parent but collect different snow.
namespace solar::cladding
{
struct Response
{
    float dry=0.f;
    float wet=0.f;
    float rainLoss=0.f;
    bool wall=false;
    constexpr float roughness(float base,float rain) const
    {
        return base+(wet-base)*rain;
    }
};
constexpr Response plaster{.91f,.74f,.12f,true};
constexpr Response brick{.82f,.55f,.21f,true};
constexpr Response boards{.71f,.49f,.16f,true};
constexpr Response cement{.86f,.63f,.19f,true};
constexpr Response slate{.67f,.33f,.39f,false};

constexpr Response surface(int rgb)
{
    using exterior::tint;
    // Existing wall palette, shared with the neighbour elevations.
    switch(rgb)
    {
        case 0xe9ded2: case 0xd8c6b0: case 0xe6dfd0: case 0xf2e5c4:
        case 0xe7e1d6: case 0xecd9cd: case 0xefe6d4: return plaster;
        case 0x955747: return brick;
        case 0x454954: return slate;
        case 0x9f4f34: return {.81f,.37f,.43f,false};
        case 0xb05d43: return {.78f,.36f,.42f,false};
        case 0x94452e: return {.83f,.38f,.44f,false};
        case 0x894834: return {.85f,.40f,.45f,false};
    }
    switch(exterior::finish(rgb))
    {
        case exterior::Finish::Plaster: return plaster;
        case exterior::Finish::Brick: return brick;
        case exterior::Finish::Timber: return boards;
        case exterior::Finish::Mineral:
            // The flat roof also uses M_Mineral. Never treat it as a wall.
            for(const int c:exterior::cement)
                if(rgb==c || rgb==tint(c,-4) || rgb==tint(c,4)) return cement;
            return {};
        case exterior::Finish::Clay:
            for(const int c:exterior::clinker)
                if(rgb==tint(c,-7) || rgb==tint(c,4) || rgb==tint(c,10)) return brick;
            return {.80f,.37f,.43f,false};
        default: return {};
    }
}
}
