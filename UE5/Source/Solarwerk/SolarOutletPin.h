#pragma once
#include "SolarOutletGuide.h"
#include "GameFramework/PlayerController.h"

namespace solarrun
{
// The exterior socket is inset from the cable datum on narrow houses.
// Point at the actual mesh while retaining the existing billing datum.
inline solar::houseui::OutletPin LocateSocket(APlayerController* PC,const solar::Build& B,solar::Face View)
{
    using Pin=solar::houseui::OutletPin;
    const auto Floor=B.outletAnchor().face;
    if(B.indoor(View) && View!=Floor) return {};
    int32 W=0,H=0;
    PC->GetViewportSize(W,H);
    if(W<=0 || H<=0) return {};
    const double Scale=FMath::Min(W/1440.,H/810.);
    auto Project=[&](solar::V Site,FVector2D& UV)
    {
        if(!PC->ProjectWorldLocationToScreen(FVector(Site.x,Site.y,Site.z),UV)) return false;
        UV=FVector2D((UV.X-W*.5)/Scale+720.,(UV.Y-H*.5)/Scale+405.);
        return true;
    };
    const auto Point=Floor==solar::Face::Auto?B.exteriorSocket():B.homeOutlet();
    FVector2D Target;
    if(!Project(Point,Target))
    {
        FVector Eye;
        FRotator Look;
        PC->GetPlayerViewPoint(Eye,Look);
        const auto Relative=Look.UnrotateVector(FVector(Point.x,Point.y,Point.z)-Eye);
        const double Span=FMath::Max(.01,std::hypot(Relative.Y,Relative.Z));
        Target=FVector2D(720.+2000.*Relative.Y/Span,405.-2000.*Relative.Z/Span);
    }
    auto Occupied=[&](solar::houseui::Button Area)
    {
        auto Covers=[&](solar::V Site)
        {
            FVector2D At;
            return Project(Site,At) && std::abs(At.X-Area.center())<56. && std::abs(At.Y-Area.mid())<38.;
        };
        if(Covers(B.unitAt(0.,0.,35.))) return true;
        if(!B.indoor(View)) for(int K=0;K<B.count;++K) if(Covers(B.center(K))) return true;
        return false;
    };
    return Pin::place(float(Target.X),float(Target.Y),Occupied);
}
}
