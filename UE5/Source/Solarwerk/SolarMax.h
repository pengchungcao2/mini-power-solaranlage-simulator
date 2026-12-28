#pragma once

namespace solar
{
// Append-only archive IDs. The AC-only A17E2 lives in the separate retrofit catalogue.
inline constexpr int solarbankMaxUnit=30, bp7000Pack=8;
namespace maxbank
{
    // AE111, German fixed installation. The grid connection is commissioned
    // by a professional in the game. Keep this distinct from the 800 W plug.
    // https://www.ankersolix.com/de/plug-in-solarspeicher/solarbank-max-ae111
    // https://support.ankersolix.com/s/articlemanual?pn=AE111  §§6.3, 8.1
    constexpr int minPanels=8,maxPanels=20,mppts=3,maxPV=10000,acW=4600;
    // AE111 user guide §5.4 limits the wall base only. The A17E2
    // floor stand remains independent of the PV controller's mounting.
    constexpr int floorPacks=5,wallPacks=3;
    // AE111 + A17E2, each datasheet p. 2 "AC-Backup-Ausgangsparameter".
    // Use the socket's active rating, not the 3.68 kVA or surge figures.
    constexpr int backupW=3500;
    constexpr bool accepts(int n) { return n>=minPanels && n<=maxPanels; }
    // Balanced series strings, with the third tracker unused on the 4+4 kit.
    // Each simulated string stays below 10 modules and 5 kWp. No Y adapters.
    constexpr int strings(int n) { return n==8?2:mppts; }
    constexpr int charge(int packs) { return packs>=2?maxPV:packs==1?7000:3500; }
    constexpr int discharge(int packs) { return packs>0?acW:3500; }
}
}
