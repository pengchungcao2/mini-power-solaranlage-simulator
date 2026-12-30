#pragma once
#include "SolarBalconyCrew.h"

inline constexpr double BalconyCarrySeconds=solar::balconycrew::carrySeconds,BalconyAlignSeconds=solar::balconycrew::alignSeconds;

// The stand, the moving assembly and the alignment camera all refer to
// one panel centre. Lift the lower frame clear before crossing the rail.
inline FVector BalconyPass(const solar::Build& B,int I,double T)
{
    const auto Center=solar::balconycrew::pass(B,I,T);
    return FVector(Center.x,Center.y,Center.z);
}

inline FVector BalconyLoadCenter(const solar::Game& G,double CarryAge,double DropAge)
{
    const auto& B=G.cfg;
    const int I=G.index;
    if(G.step==solar::Step::Receive)return BalconyPass(B,I,0.);
    if(G.step==solar::Step::Carry)return BalconyPass(B,I,CarryAge/BalconyCarrySeconds);
    const auto Target=B.local(I,G.shiftU,G.shiftV,0.);
    const double Clearance=std::min(11.,std::abs(G.shiftU)+std::abs(G.shiftV)+std::abs(G.skew));
    return FMath::Lerp(BalconyPass(B,I,1.),FVector(Target.x,Target.y,Target.z+Clearance),
                       solartruck::Blend(0.,BalconyAlignSeconds,DropAge));
}
