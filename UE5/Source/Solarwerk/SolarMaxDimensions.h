#pragma once
// Included inside namespace solar after V. Centimetres from the bottom
// centre, -X to viewer, +Y right. AE111 / A17E2 user guides, sections 3, 8.
// The terminal locations are visual estimates, not drilling templates.
namespace maxbank
{
    constexpr double width=67.,pitch=27.5,packDepth=28.5,base=3.;
    constexpr double depth(bool AC){return AC?32.5:35.;}
    constexpr double height(bool /*AC*/,int Packs=0){return 35.6+pitch*Packs;}
    constexpr double packOffset(bool AC){return (packDepth-depth(AC))*.5;}
    constexpr V ac(bool AC,int Packs=0){return {AC?9.6:10.85,35.6,29.8+pitch*Packs};}
    constexpr V pv(int I,int Packs=0){return {10.85,-34.7,29.8-3.9*I+pitch*Packs};}
    constexpr double pvSpread=1.4;

    // AE111 §§5.2–5.4 and A17E2 §5. The top BP7000, plus the third
    // counting from the floor on taller stacks. A lone head is optional.
    constexpr int supportRows(int packs){return packs>=4?2:1;}
    constexpr int supportLayer(int packs,int index){return index==0?packs:3;}
    constexpr double supportZ(int layer){return layer?layer*pitch:height(false);}
    constexpr double postY=26.5,postBack=21.;
    constexpr double postFront(bool AC,int packs){return AC?19.25:packs?19.5:20.5;}
    constexpr double postHeight(int packs){return supportZ(packs)+8.5;}

    // Game-only levelling frame: keep the deck horizontal on either pitch.
    // The highest edge is beyond the feet and the rear uprights.
    inline double clearance(double degrees,double x)
    {
        if(degrees==0.)return .45;
        const double slope=std::tan(degrees*.017453292519943295);
        return 1.55+23.*std::abs(slope)-x*slope;
    }
}
