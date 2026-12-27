#pragma once

inline constexpr double BalconyCarrySeconds=1.6,BalconyAlignSeconds=.78;

// The stand, the moving assembly and the alignment camera all refer to
// one panel centre. Lift the lower frame clear before crossing the rail.
inline FVector BalconyPass(const solar::Build& B,int I,double T)
{
    auto World=[](solar::V A){return FVector(A.x,A.y,A.z);};
    const auto Before=World(B.balconyStand(I));
    const auto Over=World(B.balconySeat(I))+FVector(-17.,0.,49.);
    const auto Top=B.platform()+203.;
    auto Center=FMath::Lerp(Before,Over,solartruck::Blend(.325,.78,T));
    Center.Z=FMath::Lerp(Before.Z,Top,solartruck::Blend(.02,.42,T));
    Center.Z=FMath::Lerp(Center.Z,Over.Z,solartruck::Blend(.77,1.,T));
    return Center;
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
