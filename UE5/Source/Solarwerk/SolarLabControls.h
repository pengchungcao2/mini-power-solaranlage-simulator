#pragma once
#include "SolarFront.h"

// One set of 1440 × 810 hit areas for the native comparison screen and replay.
namespace solartestui
{
using solarfront::Rect;
constexpr Rect leave{24,6,40,40},advanced{1253,6,162,40};
constexpr Rect traceOpen(bool pair,bool demo) { return {pair?1215.f:demo?509.f:704.f,6,188,40}; }
constexpr Rect traceBack{30,23,172,46};
constexpr Rect traceTab(int I) { return {31.f+277.f*I,94,269,45}; }
constexpr int tracePages=5;
constexpr Rect traceAux{1159,126,185,40},traceQuote{716,30,172,40};
constexpr Rect less{705,6,40,40},more{862,6,40,40},city{912,6,130,40};
constexpr Rect storageCase{1053,6,190,40};
constexpr int durations[]={1,7,30,365};
constexpr Rect period(int I) { return {28.f+86.f*I,66,82,39}; }
constexpr Rect play{416,63,121,45},speed{546,63,157,45},finish{712,63,135,45},reset{856,63,168,45};
constexpr Rect start{25,118,157,33};
constexpr Rect jumpButton(int I) { return {25.f+80.f*I,158,76,34}; }
constexpr Rect system{508,158,85,34},device{598,158,79,34},topPlan{682,158,85,34},
               blueprint{772,158,78,34},stats{855,158,67,34},home{927,158,126,34};
constexpr Rect origin{1225,158,190,34};
constexpr Rect dtuGet{750,212,210,56},dtuFile{980,212,284,56},dtuBack{1064,666,200,53};
constexpr Rect household{1059,158,161,34};
constexpr Rect loadPrev{1170,14,54,46},loadNext{1361,14,54,46};
constexpr Rect loadReset{732,739,253,48},loadCancel{1003,739,183,48},loadApply{1200,739,215,48};
constexpr Rect loadPage(int I){ return {25.f+56.f*I,739,49,48}; }
constexpr float loadY(int Line){ return 110.f+54.f*Line; }
constexpr Rect loadMode(int Line,int Mode)
{
    return {Mode<0?366.f:Mode==0?457.f:599.f,loadY(Line),Mode==0?136.f:85.f,44};
}
constexpr Rect loadStep(int Line,int Field,int Dir)
{
    return {717.f+238.f*Field+(Dir<0?0.f:176.f),loadY(Line),46,44};
}
constexpr float left(int Col) { return 24.f+468.f*Col; }
constexpr Rect view(int Col){return {left(Col),204,456,251};}
// Quoted comparison: the two views and the figures below them scroll as one
// sheet between the tab row and the bottom line. Lift is the scroll offset
// in logical pixels; drawing and input pass the same value.
constexpr float pairTravel=42.f;
constexpr Rect pairView(int Col,float Lift=0.f){return {39.f+708.f*Col,243.f-Lift,654,340};}
constexpr Rect pairFigures(float Lift=0.f){return {24,620.f-Lift,1392,198};}
constexpr Rect pairHead{0,154,1440,42},pairFoot{0,780,1440,30},pairMore{1190,783,226,24};
// Unscrolled, the head of the figures and their first lines show above the
// bottom line; fully scrolled, the views stay clear of the tab row.
static_assert(pairView(0,pairTravel).y>=pairHead.y+pairHead.h && pairFigures().y+80<=pairFoot.y &&
              pairFigures(pairTravel).y+pairFigures().h<=pairFoot.y);
constexpr Rect restore(int Col){return {left(Col)+329,213,117,34};}
constexpr Rect control(int Col,int Dir,int Row)
{
    return {left(Col)+(Dir<0?129.f:405.f),465.f+44*Row,38,37};
}
constexpr Rect models{1053,6,190,40};
constexpr Rect chooseModel(int Col){return {left(Col)+168,465,236,37};}
constexpr Rect chosenBack{432,36,51,39},chosenNext{612,36,51,39};
constexpr Rect chosenModel(int I){return {49,135.f+47*I,614,41};}
constexpr Rect swapGroup(int I){return {707.f+230*I,91,222,42};}
constexpr Rect swapModel(int I){return {707,151.f+64*I,682,57};}
constexpr Rect swapBack{707,669,51,39},swapNext{1338,669,51,39};
constexpr Rect swapReset{49,738,260,48},swapCancel{864,738,220,48},swapApply{1105,738,284,48};
constexpr Rect station(int Col){return {left(Col)+12,509,110,37};}
constexpr Rect packType(int Col,int Pack)
{ return {left(Col)+172.f+(Pack-1)*116.f,509,111,37}; }
constexpr Rect packCount(int Col,int Number,int Limit)
{
    if(Limit==6) return {left(Col)+409.f-39.f*(Limit-Number),554,35,37};
    return {left(Col)+402.f-46.f*(Limit-Number),554,42,37};
}
constexpr Rect mode(int Col){return {left(Col)+12,598,432,35};}
// Technik: data sheet pager in the head line of each column's table.
constexpr Rect sheetStep(int Col,int Dir){return {left(Col)+(Dir<0?352.f:420.f),556,28,26};}
constexpr float sheetLine(int Line){return 589.f+23.5f*Line;}
// Bilanz: tariff table of a column. One line per charging strategy, the
// middle one with steppers for its daily window; below the chart the
// ageing line of the column.
constexpr float tariffLine(int Strategy){return 578.f+21.f*Strategy;}
constexpr Rect tariffRow(int Col,int Strategy){return {left(Col)+8,tariffLine(Strategy),440,20};}
constexpr Rect windowStep(int Col,int Dir){return {left(Col)+(Dir<0?10.f:104.f),tariffLine(1),20,20};}
constexpr float tariffColumn(int Col,int Plan){return left(Col)+172.f+80.f*Plan;}
// Bilanz: the head line turns between the tariff table and the two weather
// years. There the lines are yield, own use, purchase and saving, and the
// columns the five-year mean, the single year and their difference.
constexpr Rect balanceTurn(int Col){return {left(Col)+8,555,124,21};}
constexpr float yearLine(int Line){return 578.f+20.f*Line;}
constexpr float yearColumn(int Col,int Kind){return left(Col)+188.f+104.f*Kind;}
constexpr Rect agingKey(int Col){return {left(Col)+17,417,422,22};}

// Leave at least four logical pixels around neighbouring inputs. The per-lane
// reset is an overlay on the preview and takes precedence over its orbit drag.
constexpr bool before(Rect A,Rect B) { return A.x+A.w+4<=B.x; }
constexpr bool above(Rect A,Rect B) { return A.y+A.h+4<=B.y; }
static_assert(before(more,city) && before(city,storageCase) && before(storageCase,advanced) &&
              before(system,device) && before(device,stats) && before(stats,home) && before(home,household) && before(household,origin));
static_assert(before(loadMode(0,-1),loadMode(0,0)) && before(loadMode(0,0),loadMode(0,1)) &&
              before(loadMode(0,1),loadStep(0,0,-1)) && before(loadStep(0,0,1),loadStep(0,1,-1)) &&
              above(loadMode(0,0),loadMode(1,0)) && above(loadPrev,loadStep(0,2,-1)) &&
              loadStep(0,2,1).x+loadStep(0,2,1).w<=1415 && above(loadStep(9,2,1),loadApply) &&
              before(loadPage(11),loadReset) && before(loadReset,loadCancel) && before(loadCancel,loadApply));
static_assert(above(leave,period(0)) && before(period(3),play) && before(play,speed) && before(speed,finish) &&
              before(finish,reset) && above(reset,start) && above(start,jumpButton(0)) &&
              before(jumpButton(5),system) && above(origin,view(0)) && above(origin,pairView(1)));
static_assert(above(view(0),control(0,-1,0)) && above(control(0,1,0),station(0)) &&
              before(station(0),control(0,-1,1)) && before(control(0,-1,1),packType(0,1)) &&
              before(packType(0,1),packType(0,2)) && before(packType(0,2),control(0,1,1)) &&
              above(control(0,1,1),packCount(0,5,5)) && packCount(0,0,5).x-left(0)>=170.f &&
              packCount(0,0,6).x-left(0)>=170.f && before(packCount(0,0,6),packCount(0,1,6)) &&
              above(packCount(0,0,5),mode(0)) && before(view(0),view(1)) && before(pairView(0),pairView(1)));
static_assert(above(control(0,1,1),sheetStep(0,1)) && before(sheetStep(0,-1),sheetStep(0,1)) &&
              sheetStep(0,1).x+sheetStep(0,1).w<=left(0)+452.f && sheetLine(7)+20.f<=779.f &&
              sheetStep(0,1).y+sheetStep(0,1).h<=sheetLine(0) &&
              above(control(0,1,1),tariffRow(0,0)) && tariffRow(0,2).y+tariffRow(0,2).h<=642.f &&
              tariffRow(0,0).y+tariffRow(0,0).h<=tariffRow(0,1).y && before(windowStep(0,-1),windowStep(0,1)) &&
              tariffColumn(0,3)+40.f<=left(0)+456.f && agingKey(0).y+agingKey(0).h<=455.f &&
              above(control(0,1,1),balanceTurn(0)) && balanceTurn(0).y+balanceTurn(0).h<=tariffRow(0,0).y &&
              balanceTurn(0).x+balanceTurn(0).w<=tariffColumn(0,0)-38.f &&
              balanceTurn(0).x+balanceTurn(0).w<=yearColumn(0,0)-50.f &&
              yearLine(3)+19.f<=662.f && yearColumn(0,2)+50.f<=left(0)+456.f &&
              above(agingKey(0),control(0,-1,0)));
}
