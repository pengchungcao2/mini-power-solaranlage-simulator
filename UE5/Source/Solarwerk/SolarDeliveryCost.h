#pragma once

#include "SolarUpgrade.h"

// Shipment estimates only. Never count goods already in the house or turn
// delivery into another product in the shop cart. See minute-validation-1012.md.
namespace solar::delivery
{
constexpr int modulesGrams(int panel,int count,Site site)
{
    // JW-HD108N-R2, A480-MCE54Db, UL-450M-108BDGN, RFMM10NH6-250.
    constexpr int modules[]={27300,24200,23700,4300};
    // Approximate fixings and small accessories for each module. DC reels
    // are counted separately from the purchased cuts, never by roof area.
    // Loose ballast is sourced on site.
    constexpr int accessories[]={300,6000,5500,5000,5000,5000,5000};
    if(panel<0 || panel>=4 || count<=0 || count>40 || site<Site::Fence || site>Site::Park) return 0;
    return count*(modules[panel]+accessories[int(site)]);
}
}
