#pragma once
#include "SolarFront.h"
#include "SolarLanguage.h"

// The same logical rectangles are used by the mouse, the HUD and replays.
namespace solarsettings
{
using solarfront::Rect;
struct Preferences
{
    int32 mainVolume=100, effectVolume=100, radioVolume=30;
    int32 quality=3, scale=0, language=0;
    bool operator==(const Preferences& Other) const
    {
        return mainVolume==Other.mainVolume && effectVolume==Other.effectVolume &&
               radioVolume==Other.radioVolume && quality==Other.quality && scale==Other.scale &&
               language==Other.language;
    }
};
inline constexpr int32 Percent[]={0,50,67,80,100,120};
inline constexpr int32 Preset[]={67,80,100,0,120};
inline constexpr int32 QualityOrder[]={3,0,1,2,4};
inline constexpr const TCHAR* Names[]={TEXT("Niedrig"),TEXT("Mittel"),TEXT("Hoch"),TEXT("Auto"),TEXT("Ultra")};
constexpr Rect slider(int I){ return {640,197.f+75.f*I,400,50}; }
constexpr Rect adjust(int I,int By){ return {By<0?575.f:1056.f,slider(I).y+3,44,44}; }
constexpr Rect quality(int I){ return {548.f+154.f*(I==3?-1:I==4?3:I),526,144,48}; }
constexpr Rect scale(int I){ return {397.f+126.f*I,589,118,42}; }
constexpr Rect homeInfo{319,33,241,43},info{664,96,268,50};
constexpr Rect homeLanguage{809,735,275,48},languageButton{544,652,361,50};
constexpr Rect languageTile(int I){ return {285.f+294*(I%3),199.f+106*(I/3),281,86}; }
constexpr Rect radioSwitch{894,426,260,48},reset{285,652,242,50},done{922,652,232,50},close{1095,96,50,50};
}
