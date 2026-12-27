// The sky capture and Lumen cache are FP16. UE 5.9 reserves 2 EV below
// and 8 above the working range. Offset 8 covers -4..16 EV, including
// the assembly camera (13 EV) without darkening its final image.
static void ConfigureSolarLighting()
{
    IConsoleVariable* Offset=IConsoleManager::Get().FindConsoleVariable(TEXT("r.EyeAdaptation.CachedLightingPreExposure"));
    if(!Offset) return;
    // Existing installations can have a cooked Base/DefaultEngine with
    // only the engine default (4). Respect explicit ini and user overrides.
    if((Offset->GetFlags()&ECVF_SetByMask)==ECVF_SetByConstructor)
        Offset->Set(8.f, ECVF_SetByProjectSetting);
    UE_LOG(LogTemp, Display, TEXT("SolarLighting cacheEV=%.2f range=[%.2f,%.2f]"),
           Offset->GetFloat(),Offset->GetFloat()-12.f,Offset->GetFloat()+8.f);
}

#if !UE_BUILD_SHIPPING
#include "SceneViewExtension.h"
#include "SceneManagement.h"

// Optional replay probe. Sample the primary view on the render thread,
// where auto exposure has settled for this frame, including transitions.
struct FSolarLightProbe final : FSceneViewExtensionBase
{
    explicit FSolarLightProbe(const FAutoRegister& Register) : FSceneViewExtensionBase(Register) {}
    uint32 Samples=0, Clipped=0;
    float Lowest=100.f, Highest=-100.f;
    void PostRenderView_RenderThread(FRDGBuilder&, FSceneView& View) override
    {
        if(!View.State || View.bIsSceneCapture || View.bIsPlanarReflection) return;
        static const auto* Offset=IConsoleManager::Get().FindTConsoleVariableDataFloat(TEXT("r.EyeAdaptation.CachedLightingPreExposure"));
        if(!Offset) return;
        const float CacheEV=Offset->GetValueOnRenderThread();
        const float EV=-FMath::Log2(View.State->GetPreExposure());
        const bool Bad=!FMath::IsFinite(EV) || EV<CacheEV-12.f || EV>CacheEV+8.f;
        ++Samples;
        if(Bad) ++Clipped;
        const bool Extreme=EV<Lowest || EV>Highest;
        Lowest=FMath::Min(Lowest,EV);
        Highest=FMath::Max(Highest,EV);
        if(Extreme || Samples%60==0 || (Bad && Clipped==1))
            UE_LOG(LogTemp,Display,TEXT("SolarExposure samples=%u min=%.3f max=%.3f current=%.3f clipped=%u"),
                   Samples,Lowest,Highest,EV,Clipped);
    }
};
#endif
