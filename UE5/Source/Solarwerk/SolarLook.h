#pragma once
#include "Camera/CameraTypes.h"

// Display only. The physical inputs and the meter use unscaled daylight.
namespace solarlook
{
struct FProfile
{
#define TUNE(Key,Label,Unit,Min,Max,Step,Neutral,Default) float Key=float(Default);
#include "SolarLookFields.inl"
#undef TUNE

    float HudCut=0.f, HudFontScale=.636f, NoticeSeconds=2.25f, BannerSeconds=2.35f;
    // Scenery around the village: 0 as built, 1 Lindenallee, 2 Streuobstwiese.
    int32 Surroundings=0;
    // Anlagentest previews. [Solarwerk] Lab...= in Game.ini overrides each.
    // LabScale renders the three views larger than shown for clean edges.
    // Seen in the engine: stored as sRGB the views carry the grade of the
    // player camera; the linear target used before lifted every dark tone
    // to grey. With the right encoding they need 1.6 EV more, and no fog
    // on a subject this close.
    // LabAuto meters the outdoor views like the player camera instead of
    // a fixed exposure; the fill then only stands in for the sky bounce the
    // off-screen cameras lack. LabExposure is a trim in EV on either path.
    float LabFill=.40f, LabContrast=1.f, LabSaturation=.95f, LabExposure=0.f, LabSharpen=.5f, LabScale=1.5f;
    int32 LabGamma=1, LabFog=0, LabAuto=1;
    const TCHAR* HudFonts[3]={TEXT("Solarwerk/Fonts/Manrope-SemiBold.ttf"),
        TEXT("Solarwerk/Fonts/Manrope-ExtraBold.ttf"),TEXT("Solarwerk/Fonts/BarlowCondensed-BoldItalic.ttf")};
    int32 HudFaces[3]={0,1,2};

    static constexpr FProfile Reference()
    {
        return {
#define TUNE(Key,Label,Unit,Min,Max,Step,Neutral,Default) float(Neutral),
#include "SolarLookFields.inl"
#undef TUNE
        };
    }

    float Finish(float Raw) const
    {
        return FMath::Clamp(Raw*RoughnessGain,.02f,1.f);
    }

    // Called after the game's own auto exposure, cinematic focus and room
    // overrides. UE resets the player POV before each CalcCamera call.
    void Grade(FPostProcessSettings& Post,float& Fov,bool FixedCanvas) const
    {
        if(ExposureEV!=0.f)
        {
            Post.bOverride_AutoExposureBias=true;
            Post.AutoExposureBias=FMath::Clamp(Post.AutoExposureBias+ExposureEV,-15.f,15.f);
        }
        if(WhiteK!=6500.f) { Post.bOverride_WhiteTemp=true; Post.WhiteTemp=WhiteK; }
        if(SatGain!=1.f) { Post.bOverride_ColorSaturation=true; Post.ColorSaturation.W*=SatGain; }
        if(ContrastGain!=1.f) { Post.bOverride_ColorContrast=true; Post.ColorContrast.W*=ContrastGain; }
        // Open the shadows without fog: a gamma lift on the dark range and
        // less local shadow contrast, so dark facades and equipment stay readable.
        if(ShadowGamma!=1.f) { Post.bOverride_ColorGammaShadows=true; Post.ColorGammaShadows.W*=ShadowGamma; }
        if(ShadowLocal!=1.f)
        {
            Post.bOverride_LocalExposureShadowContrastScale=true;
            Post.LocalExposureShadowContrastScale*=ShadowLocal;
        }
        // Hold sunlit plaster below clipping without lowering the whole frame.
        if(HighlightLocal!=1.f)
        {
            Post.bOverride_LocalExposureHighlightContrastScale=true;
            Post.LocalExposureHighlightContrastScale*=HighlightLocal;
        }
        if(BloomGain!=1.f) { Post.bOverride_BloomIntensity=true; Post.BloomIntensity*=BloomGain; }
        if(VignetteGain!=1.f) { Post.bOverride_VignetteIntensity=true; Post.VignetteIntensity*=VignetteGain; }
        if(AoGain!=1.f)
        {
            Post.bOverride_AmbientOcclusionIntensity=true;
            Post.AmbientOcclusionIntensity=FMath::Min(1.f,Post.AmbientOcclusionIntensity*AoGain);
            Post.bOverride_LumenAmbientOcclusionIntensity=true;
            Post.LumenAmbientOcclusionIntensity=FMath::Min(1.f,Post.LumenAmbientOcclusionIntensity*AoGain);
        }
        if(GiGain!=1.f)
        {
            Post.bOverride_IndirectLightingIntensity=true;
            Post.IndirectLightingIntensity*=GiGain;
        }
        if(!FixedCanvas && FovOffset!=0.f) Fov=FMath::Clamp(Fov+FovOffset,20.f,115.f);
        if(FocusM>0.f || Aperture!=5.6f)
        {
            Post.bOverride_DepthOfFieldEnabled=true;
            Post.DepthOfFieldEnabled=true;
            Post.bOverride_DepthOfFieldFocalDistance=true;
            if(FocusM>0.f) Post.DepthOfFieldFocalDistance=FocusM*100.f;
            else if(Post.DepthOfFieldFocalDistance<=0.f) Post.DepthOfFieldFocalDistance=500.f;
            Post.bOverride_DepthOfFieldFstop=true;
            Post.DepthOfFieldFstop=Aperture;
            Post.bOverride_DepthOfFieldMinFstop=true;
            Post.DepthOfFieldMinFstop=1.2f;
        }
    }
};

// The local preview supplies the ungraded reference here, then applies the
// editable profile exactly once. Regular builds have no editor or IPC.
extern FProfile Scene;

// Picture style chosen by the player in the settings: 0 Wohnlicht, the
// default; 1 Miniatur, stronger colour, a firmer sun and a tilt-shift
// focus. HoldPicture() keeps the profile the game started with (default
// or -SolarStyle=); ChoosePicture() builds the chosen style from that
// copy, so switching back restores every value.
extern int32 Picture;
void HoldPicture();
void ChoosePicture(int32 Kind);

// Tilt-shift focus of the Miniatur style. The sensor width follows the
// focus distance, so the blur away from the focus plane is the same share
// of the frame from a close-up to the view of the whole house.
// The owner does not want the soft foreground: the share is zero and the
// whole picture stays sharp. A value above zero brings the focus back.
inline constexpr float MiniatureFocusShare=0.f;
inline void Miniature(FPostProcessSettings& Post,float FocusCm,float FovDeg,float Blur)
{
    Blur*=MiniatureFocusShare;
    if(Picture!=1 || FocusCm<=1.f || Blur<=0.f) return;
    const float HalfTan=FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(FovDeg,20.f,115.f))*.5f);
    const float Lens=.5f/HalfTan;
    Post.bOverride_DepthOfFieldEnabled=true;
    Post.DepthOfFieldEnabled=true;
    Post.bOverride_DepthOfFieldFocalDistance=true;
    Post.DepthOfFieldFocalDistance=FocusCm;
    Post.bOverride_DepthOfFieldFstop=true;
    Post.DepthOfFieldFstop=1.2f;
    Post.bOverride_DepthOfFieldMinFstop=true;
    Post.DepthOfFieldMinFstop=1.2f;
    Post.bOverride_DepthOfFieldSensorWidth=true;
    Post.DepthOfFieldSensorWidth=FMath::Clamp(Blur*1.2f*FocusCm*10.f/(Lens*Lens),4.f,1000.f);
}
}
