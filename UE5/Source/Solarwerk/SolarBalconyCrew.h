#pragma once
#include "SolarLayout.h"

// Two installers hang a balcony module from the deck. The travelling module,
// the height of the carry handles and where each installer stands are plain
// geometry here, so one test can hold them against the railing.
namespace solar::balconycrew
{
inline constexpr double carrySeconds=1.6, alignSeconds=.78;
// Handrail: 5 cm square, its centre 126.1 cm above the deck boards.
inline constexpr double railTop=128.6, railHalf=2.5;
// Hands stay a glove's height above the handrail. Lifted overhead they
// follow 91 cm below the hook; at the seat the handle stands on the hook.
inline constexpr double holdHeight=141., aboveHook=11., belowHook=91.;
// Nearest stance to the railing: back far enough with the hands low that
// the elbows stay inside the handrail, closer with the module held high.
// Then the room kept to the side railings and half the space between the two.
inline constexpr double nearRail=54., nearRaised=36., sideRoom=34., apart=33.;
// Hips above the soles, shoulders above and beside the hips, forward lean.
inline constexpr double hips=94., shoulderUp=45.46, shoulderOut=19.68, lean=.2;
inline constexpr double toe=18.4, stride=21., walk=.45;

inline double ease(double a,double b,double v)
{
    const double u=std::clamp((v-a)/(b-a),0.,1.);
    return u*u*(3.-2.*u);
}
// Centre of the module on its way from the stand over the rail.
inline V pass(const Build& b,int i,double t)
{
    const V before=b.balconyStand(i), over=b.balconySeat(i)+V{-17.,0.,49.};
    const double top=b.platform()+203.;
    V c=before+(over-before)*ease(.325,.78,t);
    c.z=before.z+(top-before.z)*ease(.02,.42,t);
    c.z=c.z+(over.z-c.z)*ease(.77,1.,t);
    return c;
}
// Height of the carry handle above the deck boards for a hook at this height.
inline double handle(double hook)
{
    return std::max(hook-belowHook,std::min(hook+aboveHook,holdHeight));
}
// Where the installer on this side stands for a grip at this point.
inline V feet(const Build& b,int i,int side,V grip)
{
    const double raised=std::clamp((grip.z-b.platform()-142.)/32.,0.,1.);
    const double x=std::clamp(grip.x+48.-raised*10.,nearRail+(nearRaised-nearRail)*raised,b.house().front-18.);
    const double reach=b.limits(Face::Terrace).side-sideRoom;
    const double mid=grip.y-side*b.hookV(i);
    const double y=std::clamp(mid+side*std::max(b.hookV(i),apart),-reach,reach);
    return {x,y,b.platform()};
}
}
