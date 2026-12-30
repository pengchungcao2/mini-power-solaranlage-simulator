#pragma once
class ASolarPawn;
namespace solarupgrade
{
// HUD coordinates of the active loose plug at rest. The click target
// follows the same orbit and zoom as the working view.
bool plugPoint(const ASolarPawn& Pawn,double& X,double& Y);
inline bool plugHit(const ASolarPawn& Pawn,double X,double Y)
{
    double U=0.,V=0.;
    return plugPoint(Pawn,U,V) && (X-U)*(X-U)+(Y-V)*(Y-V)<=26.*26.;
}
}
