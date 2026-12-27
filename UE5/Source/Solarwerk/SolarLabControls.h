#pragma once
#include "SolarFront.h"

// One set of 1440 × 810 hit areas for the native comparison screen and replay.
namespace solartestui
{
using solarfront::Rect;
constexpr Rect leave{24,6,40,40},advanced{1253,6,162,40};
constexpr Rect less{705,6,40,40},more{862,6,40,40},city{912,6,130,40};
constexpr Rect storageCase{1053,6,190,40};
constexpr int durations[]={1,7,30,365};
constexpr Rect period(int I) { return {28.f+86.f*I,66,82,39}; }
constexpr Rect play{416,63,121,45},speed{546,63,157,45},finish{712,63,135,45},reset{856,63,168,45};
constexpr Rect start{25,118,157,33};
constexpr Rect jumpButton(int I) { return {25.f+80.f*I,158,76,34}; }
constexpr Rect system{523,158,89,34},device{617,158,91,34},stats{713,158,88,34},home{806,158,150,34};
constexpr Rect origin{1225,158,190,34};
constexpr float left(int Col) { return 24.f+468.f*Col; }
constexpr Rect view(int Col){return {left(Col),204,456,251};}
constexpr Rect pairView(int Col){return {39.f+708.f*Col,243,654,360};}
constexpr Rect restore(int Col){return {left(Col)+329,213,117,34};}
constexpr Rect control(int Col,int Dir,int Row)
{
    return {left(Col)+(Dir<0?129.f:405.f),465.f+44*Row,38,37};
}
constexpr Rect station(int Col){return {left(Col)+12,509,110,37};}
constexpr Rect packType(int Col,int Pack)
{ return {left(Col)+172.f+(Pack-1)*116.f,509,111,37}; }
constexpr Rect packCount(int Col,int Number,int Limit)
{ return {left(Col)+402.f-46.f*(Limit-Number),554,42,37}; }
constexpr Rect mode(int Col){return {left(Col)+12,598,432,35};}

// Leave at least four logical pixels around neighbouring inputs. The per-lane
// reset is an overlay on the preview and takes precedence over its orbit drag.
constexpr bool before(Rect A,Rect B) { return A.x+A.w+4<=B.x; }
constexpr bool above(Rect A,Rect B) { return A.y+A.h+4<=B.y; }
static_assert(before(more,city) && before(city,storageCase) && before(storageCase,advanced) &&
              before(system,device) && before(device,stats) && before(stats,home) && before(home,origin));
static_assert(above(leave,period(0)) && before(period(3),play) && before(play,speed) && before(speed,finish) &&
              before(finish,reset) && above(reset,start) && above(start,jumpButton(0)) &&
              before(jumpButton(5),system) && above(origin,view(0)) && above(origin,pairView(1)));
static_assert(above(view(0),control(0,-1,0)) && above(control(0,1,0),station(0)) &&
              before(station(0),control(0,-1,1)) && before(control(0,-1,1),packType(0,1)) &&
              before(packType(0,1),packType(0,2)) && before(packType(0,2),control(0,1,1)) &&
              above(control(0,1,1),packCount(0,5,5)) && packCount(0,0,5).x-left(0)>=170.f &&
              above(packCount(0,0,5),mode(0)) && before(view(0),view(1)) && before(pairView(0),pairView(1)));
}
