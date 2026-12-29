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
    // Sine of the sun's height at noon on the simulated day. The set writes
    // it before any caller grades a frame. One means a high summer sun.
    static inline float Noon=1.f;
    // The simulated clock in hours. Households switch their lights by it.
    static inline float Hour=12.f;
    // The morning veil and the gold belong to the hours next to sunrise and
    // sunset. A fixed height held them all day from November to February,
    // when the sun never climbs past it.
    static float Season() { return FMath::Clamp(Noon/.79f,.34f,1.f); }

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
        const float Scale=Season();
        // Some veil and some gold remain for a few minutes below the horizon.
        const float Above=FMath::SmoothStep(-.075f,.11f,Up);
        const float Low=Above*(1.f-FMath::SmoothStep(.27f*Scale,.49f*Scale,Up));
        // Clear the morning veil at the meridian, also on short winter days.
        // Use the metering curve's night interval so the exposure never
        // rebounds on the way from blue hour to night.
        const float Twilight=FMath::SmoothStep(-.195f,-.058f,Up);
        // The blue hour waits for the afterglow. It began while the sun was
        // still up and turned a red evening blue.
        const float Set=FMath::SmoothStep(-.085f,.035f,Up);
        return {Low*FMath::SmoothStep(0.f,.4f,-West), Low*FMath::SmoothStep(0.f,.4f,West),
                Twilight*(1.f-Set), 1.f-Twilight};
    }
};
}
