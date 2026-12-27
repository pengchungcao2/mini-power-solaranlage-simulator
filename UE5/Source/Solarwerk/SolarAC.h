#pragma once

#include <algorithm>
#include <cmath>

// Coordinates in the 1440 x 810 reference view. Both the free grip and
// the interlocked service slider share this camera and travel axis.
namespace solar::acview
{
inline constexpr double socketX=935.,socketY=405.;
inline constexpr double fov=37.,distance=71.;
inline constexpr double forwardX=.6,forwardY=-.8;
inline constexpr double x(double slide) { return 485.+305.*std::clamp(slide,0.,1.); }
inline constexpr double y(double) { return socketY; }
inline double focal() { return 720./std::tan(fov*3.14159265358979323846/360.); }
inline double offset() { return distance*(socketX-720.)/focal(); }
// Invert perspective so the grip follows the mouse without accelerating.
inline double gripDistance(double slide)
{
    const double position=x(slide);
    return (socketX-position)*distance/(-forwardY*focal()-(position-720.)*forwardX);
}
inline double gap(double slide) { return gripDistance(slide)-gripDistance(1.); }
}
