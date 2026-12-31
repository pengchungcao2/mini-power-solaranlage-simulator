#pragma once
#include "SolarFront.h"
#include "SolarLibraryGrid.h"

namespace solarlibrary
{
using solarfront::Rect;
constexpr Rect tab(int i) { return {32.f+i*190.f,92,181,46}; }
constexpr Rect previous{1180,92,54,46},next{1352,92,54,46};
constexpr Rect card(int i) { return {32.f+(i%columns)*347.f,153.f+(i/columns)*187.f,335,176}; }
constexpr Rect inspect(int i) { return {card(i).x+10,card(i).y+10,42,42}; }
constexpr Rect studioBack{32,24,202,52},studioTitle{252,24,936,52};
constexpr Rect specToggle{1200,24,208,52},specCard{968,94,440,584};
constexpr Rect specPrevious{992,610,58,46},specNext{1328,610,58,46};
constexpr int rowsPerPage=8;
constexpr float specHeading=60.f,specLine=55.f;
constexpr int specPages(int count) { return count>0?(count+rowsPerPage-1)/rowsPerPage:1; }
constexpr float specHeight(int count)
{
    return specPages(count)>1?specCard.h:specHeading+(count>0?count:1)*specLine+12.f;
}
constexpr Rect turnLeft{280,704,56,52},turnRight{492,704,56,52};
constexpr Rect lightLeft{588,704,56,52},lightRight{832,704,56,52};
constexpr Rect studioReset{928,704,232,52},studioBar{264,690,912,108};
static_assert(studioTitle.x+studioTitle.w<specToggle.x && specToggle.y+specToggle.h<specCard.y &&
              specCard.y+specHeading+rowsPerPage*specLine<specPrevious.y &&
              specCard.x<specPrevious.x && specPrevious.x+specPrevious.w<specNext.x &&
              specNext.x+specNext.w<specCard.x+specCard.w && specNext.y+specNext.h<specCard.y+specCard.h &&
              specCard.y+specCard.h<studioBar.y && specToggle.x+specToggle.w<=1440);
// Leave the 210 x 105 portrait and the selection toggle free of the lens.
static_assert(inspect(0).x+inspect(0).w<card(0).x+(card(0).w-210.f)*.5f &&
              turnRight.x+turnRight.w<lightLeft.x && lightRight.x+lightRight.w<studioReset.x &&
              studioReset.x+studioReset.w<studioBar.x+studioBar.w && studioBar.y+studioBar.h<810);
constexpr Rect cancel{32,731,208,55},save{1127,731,281,55},defaults{1178,21,230,51};
static_assert(card(perPage-1).y+card(perPage-1).h<save.y &&
              card(perPage-1).x+card(perPage-1).w<=1440 && tab(selectedGroup).x+tab(selectedGroup).w<previous.x);
}
