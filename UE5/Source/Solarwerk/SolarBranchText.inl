#pragma once

// A purchase quantity counts pairs, even when both leads share one action.
namespace solarbranch
{
inline FString pairs(int Two,int Three)
{
    if(Two && Three) return FString::Printf(TEXT("%d × 2 auf 1   ·   %d × 3 auf 1"),Two,Three);
    return FString::Printf(TEXT("%d × %d auf 1"),Two+Three,Three?3:2);
}
inline const TCHAR* notice(bool Three)
{
    return Three?TEXT("Eingangsstrom zu hoch! So nicht anschließen."):
                 TEXT("Nur im Spiel · keine Freigabe zur Verschaltung");
}
inline FString inputs(const solar::Build& B)
{
    auto Type=[&](int I)
    {
        const int Ways=B.branchCount(I);
        return Ways==3?TEXT("3 auf 1"):Ways==2?TEXT("2 auf 1"):TEXT("direkt");
    };
    return FString(TEXT("PV 1   "))+Type(0)+TEXT("      PV 2   ")+Type(1)+
        TEXT("      PV 3   ")+Type(2)+TEXT("      PV 4   ")+Type(3);
}
}
