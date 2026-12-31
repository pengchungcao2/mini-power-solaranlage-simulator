#pragma once
#include "SolarDayGrade.h"
#include "SolarLabWeather.h"

// Both cameras apply this base grade once, before the selected look.
// Comparison has its own clock and weather. It must not read the paused
// household's rain blend or write back into the player's camera.
namespace solarlook::daylight
{
inline void World(FPostProcessSettings& Grade,bool Exterior,int Quality,float Shade,
                  float RainLevel,float FlakeLevel,float CloudLevel)
{
    Grade.bOverride_ColorSaturation=true;
    Grade.ColorSaturation=FVector4(1.,1.,1.,.96);
    Grade.bOverride_ColorContrast=true;
    Grade.ColorContrast=FVector4(1.,1.,1.,1.025);
    Grade.bOverride_FilmShoulder=true;
    Grade.FilmShoulder=.30f;
    if(Exterior)
    {
        // Keep sky, plaster and the dark side of the installation within
        // the same frame. Grade the world before the UI and user's F12
        // trim, leaving isolated product lighting and the cutaway alone.
        const float Wet=FMath::Max(CloudLevel,FMath::Max(RainLevel,FlakeLevel));
        const float Warm=(1.f-Wet)*(1.f-Shade);
        Grade.bOverride_ColorGammaShadows=true;
        const double Twilight=Shade;
        // Only a trace of extra blue in the dusk shadows: the light is blue already.
        Grade.ColorGammaShadows=FVector4(1.015+.009*Twilight,1.034+.016*Twilight,1.058+.020*Twilight,1.);
        Grade.bOverride_ColorGainHighlights=true;
        Grade.ColorGainHighlights=FVector4(1.+.037*Warm,1.+.009*Warm,1.-.032*Warm,1.);
        Grade.bOverride_LocalExposureHighlightContrastScale=true;
        Grade.LocalExposureHighlightContrastScale=.86f;
        Grade.bOverride_LocalExposureShadowContrastScale=true;
        Grade.LocalExposureShadowContrastScale=.84f;
        Grade.bOverride_LocalExposureDetailStrength=true;
        Grade.LocalExposureDetailStrength=1.06f;
        Grade.ColorContrast.W=1.018-Wet*.018;
        Grade.ColorSaturation.W=.976-Wet*.094;
        Grade.FilmShoulder=.276f;
    }
    Grade.bOverride_VignetteIntensity=true;
    Grade.VignetteIntensity=.16f;
    Grade.bOverride_BloomIntensity=true;
    Grade.BloomIntensity=.24f;
    Grade.bOverride_AmbientOcclusionRadiusInWS=true;
    Grade.AmbientOcclusionRadiusInWS=true;
    Grade.bOverride_AmbientOcclusionRadius=true;
    Grade.AmbientOcclusionRadius=38.f;
    Grade.bOverride_AmbientOcclusionIntensity=true;
    Grade.AmbientOcclusionIntensity=.63f;
    if(Quality==4)
    {
        Grade.bOverride_LumenSceneLightingQuality=true;
        Grade.LumenSceneLightingQuality=1.15f;
    }
}

// A fixed EV camera already accounts for twilight in its target. Apply
// the adaptive bias only to cameras with automatic metering.
inline void Phase(FPostProcessSettings& Post,bool Adaptive,bool Outdoor,float Shade,
                  float RainLevel,float FlakeLevel,float CloudLevel,float SunHeight,float West)
{
    // Keep night distinct from a blue-tinted noon without losing the lit windows.
    Post.bOverride_AutoExposureBias=true;
    // The dark overcast horizon otherwise pushes the bright plaster and wet glass into clipping.
    const float DiffuseBias=FMath::Max(.35f*CloudLevel,FMath::Max(.87f*RainLevel,.32f*FlakeLevel));
    const float Night=Shade*(1.f-FMath::SmoothStep(-.195f,-.058f,SunHeight));
    if(Adaptive) Post.AutoExposureBias=.44f-2.35f*Shade*Shade-1.05f*Night-DiffuseBias*(1.f-Shade);
    if(Outdoor)
    {
        const auto LightMix=solarlook::FDayGrade::At(SunHeight,West);
        const float Dry=1.f-solar::render::Sky(RainLevel,FlakeLevel,CloudLevel).cloud;
        const float Dawn=LightMix.Dawn*Dry, Gold=LightMix.Gold*Dry, Blue=LightMix.Blue, Dark=LightMix.Dark;
        if(Dawn+Gold+Blue+Dark>0.f)
        {
            // Keep the material colours. Lift the shaded side of the roof
            // locally and let direct light and atmospheric scattering tint it.
            // The blue hour stays half a stop above its earlier level, so
            // roofs, walls and the garden keep their outlines.
            Post.AutoExposureBias+=.23f*Dawn+.24f*Gold-.40f*Blue-.40f*Dark;
            Post.ColorSaturation.W*=1.f-.12f*Dawn-.04f*Gold-.06f*Blue-.10f*Dark;
            Post.bOverride_ColorGammaShadows=true;
            Post.ColorGammaShadows.W*=1.f+.32f*Dawn+.46f*Gold;
            Post.bOverride_ColorGainShadows=true;
            Post.ColorGainShadows=FVector4(1.,1.+.035*Gold,1.-.055*Gold,1.);
            if(Gold>0.f)
            {
                // Neutralize the indirect cast without filtering the warm key or sky.
                Post.bOverride_ColorSaturationShadows=true;
                Post.ColorSaturationShadows.W*=1.f-.54f*Gold;
            }
            Post.bOverride_LocalExposureHighlightContrastScale=true;
            Post.LocalExposureHighlightContrastScale*=1.f-.15f*Dawn-.25f*Gold;
        }
    }
}
}
