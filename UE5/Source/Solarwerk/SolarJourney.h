#pragma once
#include "SolarFront.h"

namespace solarjourney
{
constexpr solarfront::Rect skip{404,692,298,54},install{716,692,320,54};
constexpr solarfront::Rect truck{87,583,302,52};
constexpr solarfront::Rect toPicks{53,37,240,48};
static_assert(skip.x+skip.w<install.x && skip.y>681 && install.y>681);
}
