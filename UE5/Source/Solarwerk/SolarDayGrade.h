#pragma once
#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace solarlook
{
// The simulation supplies a unit sun vector. Up is sin(elevation) and West
// distinguishes dawn from a setting sun even in winter or at a different site.
struct FDayGrade
{
    float Dawn=0.f, Gold=0.f, Blue=0.f, Dark=0.f;

    static bool Active()
    {
        static const bool Enabled=[]()
        {
            FString Name;
            if(!FParse::Value(FCommandLine::Get(),TEXT("-SolarStyle="),Name)) return true;
            return !Name.Equals(TEXT("Klassik"),ESearchCase::IgnoreCase) &&
                   !Name.Equals(TEXT("Baseline"),ESearchCase::IgnoreCase) &&
                   !Name.Equals(TEXT("W1"),ESearchCase::IgnoreCase) &&
                   !Name.StartsWith(TEXT("W2"),ESearchCase::IgnoreCase);
        }();
        return Enabled;
    }

    static FDayGrade At(float Up,float West)
    {
        if(!Active() || Up>=.49f) return {};
        const float Above=FMath::SmoothStep(-.055f,.145f,Up);
        const float Low=Above*(1.f-FMath::SmoothStep(.27f,.49f,Up));
        // Clear the morning veil at the meridian, also on short winter days.
        // Use the metering curve's night interval so the exposure never
        // rebounds on the way from blue hour to night.
        const float Twilight=FMath::SmoothStep(-.195f,-.058f,Up);
        return {Low*FMath::SmoothStep(0.f,.4f,-West), Low*FMath::SmoothStep(0.f,.4f,West),
                Twilight*(1.f-Above), 1.f-Twilight};
    }
};
}
