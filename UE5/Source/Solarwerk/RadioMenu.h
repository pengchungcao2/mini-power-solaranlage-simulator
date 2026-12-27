#pragma once
#include "SolarFront.h"
namespace solarfront
{
inline constexpr const TCHAR* Tracks[]={TEXT("Morgenlicht"),TEXT("Uferweg"),TEXT("Wolkenzug"),TEXT("Feierabend"),TEXT("Tautropfen"),TEXT("Sonnenhang"),TEXT("Nordfenster"),TEXT("Regengarten"),TEXT("Abendrot"),TEXT("Sternwarte")};
constexpr int SongCount=UE_ARRAY_COUNT(Tracks);
constexpr Rect songs{845,33,238,43};
constexpr Rect song(int I) {return {988,141.f+I*46.f,396,42};}
}
