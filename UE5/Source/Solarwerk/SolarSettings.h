#pragma once
#include "SolarFront.h"
#include "SolarContract.h"
#include "SolarLanguage.h"
#include "SolarPreferences.h"
#include "GenericPlatform/GenericApplication.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/PlatformTime.h"

// The same logical rectangles are used by the mouse, the HUD and replays.
namespace solarsettings
{
using solarfront::Rect;
inline constexpr int32 Percent[]={0,50,67,80,100,120};
inline constexpr int32 Preset[]={67,80,100,0,120};
inline constexpr int32 QualityOrder[]={3,0,1,2,4};
inline constexpr const TCHAR* Names[]={TEXT("Niedrig"),TEXT("Mittel"),TEXT("Hoch"),TEXT("Auto"),TEXT("Ultra")};
struct WindowSize { int32 w,h; };
inline constexpr WindowSize Resolutions[]={{0,0},{1920,1080},{1600,900},{1366,768},{1280,720},{1024,768}};
// A window size is offered only when it fits on the work area of the main
// display at its scaling. The answer is refreshed every two seconds.
inline bool windowFits(int I)
{
    if(I<=0 || I>=int(UE_ARRAY_COUNT(Resolutions))) return I==0;
    static double Checked=-10.;
    static int32 Wide=0,High=0;
    static float Scaling=1.f;
    if(const double Now=FPlatformTime::Seconds();Now-Checked>2.)
    {
        Checked=Now;
        FDisplayMetrics Metrics;
        FDisplayMetrics::RebuildDisplayMetrics(Metrics);
        Wide=Metrics.PrimaryDisplayWorkAreaRect.Right-Metrics.PrimaryDisplayWorkAreaRect.Left;
        High=Metrics.PrimaryDisplayWorkAreaRect.Bottom-Metrics.PrimaryDisplayWorkAreaRect.Top;
        Scaling=FMath::Max(1.f,FPlatformApplicationMisc::GetDPIScaleFactorAtPoint(float(Metrics.PrimaryDisplayWorkAreaRect.Left)+8.f,
            float(Metrics.PrimaryDisplayWorkAreaRect.Top)+8.f));
    }
    return Wide<=0 || High<=0 || (Resolutions[I].w*Scaling<=Wide+2 && Resolutions[I].h*Scaling<=High+2);
}
// Destination is a session setting. Keep the existing keyboard indices
// for audio, graphics, language and tariff controls.
inline constexpr int destinationRow=11;
inline constexpr Rect destination{575,172,579,40};
constexpr Rect slider(int I){ return {640,218.f+52.f*I,400,52}; }
constexpr Rect adjust(int I,int By){ return {By<0?575.f:1056.f,slider(I).y+4,44,44}; }
constexpr Rect quality(int I){ return {548.f+154.f*(I==3?-1:I==4?3:I),466,144,44}; }
constexpr Rect scale(int I){ return {397.f+126.f*I,520,118,42}; }
constexpr Rect resolution(int I){ return {397.f+126.f*I,574,118,42}; }
// Picture style, one row below the window sizes.
constexpr Rect picture(int I){ return {397.f+190.f*I,622,180,38}; }
// Four switches of the calculation, in one row under the buttons.
constexpr Rect model(int I){ return {397.f+190.f*I,724,180,34}; }
constexpr Rect footer{307,766,826,17};
constexpr Rect homeInfo{319,33,241,43},info{664,96,268,50};
constexpr Rect homeLanguage{809,735,275,48},languageButton{544,668,361,50};
constexpr Rect replayFirst{285,619,413,42},guideSwitch{713,619,441,42};
constexpr Rect languageTile(int I){ return {285.f+294*(I%3),199.f+106*(I/3),281,86}; }
constexpr Rect radioSwitch{894,392,260,48},reset{285,668,242,50},done{922,668,232,50},close{1095,96,50,50};
inline Rect homeInfoRect() { return solarfront::homeLayout.modern?solarfront::homeLayout.info:homeInfo; }
inline Rect homeLanguageRect() { return solarfront::homeLayout.modern?solarfront::homeLayout.language:homeLanguage; }
}

namespace solarintro
{
using solarfront::Rect;
constexpr Rect prefs{248,592,340,58},languages{603,592,227,58};
constexpr Rect previous{248,592,244,58},forward{875,592,317,58};
constexpr Rect guided{248,324,944,106},expert{248,449,944,106};
}

namespace solarcontractui
{
using solarfront::Rect;
// Keep the centre of the old language control clickable for existing tours.
inline constexpr auto slot=solarsettings::languageButton;
inline constexpr Rect language{slot.x,slot.y,198,slot.h},button{slot.x+212,slot.y,slot.w-212,slot.h};
inline constexpr Rect context{285,185,869,28},hint{285,602,869,30},cancel{544,668,361,50};
constexpr Rect caption(int i){ return {285,246.f+118*i,458,26}; }
constexpr Rect field(int i){ return {285,280.f+118*i,458,62}; }
constexpr Rect keypad(int i){ return {786.f+126*(i%3),246.f+86*(i/3),116,74}; }
}
