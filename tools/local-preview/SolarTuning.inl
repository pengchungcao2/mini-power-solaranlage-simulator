// Included by SolarDirector.inl in the private preview only. All references
// are weak: rebuilding an installation or leaving the lab can retire its MIDs.
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkyLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Live
{
namespace Render
{
    struct FEquipment
    {
        TWeakObjectPtr<ASolarSet> Actor;
        int32 Parts=-1;
    };

    struct FBinding
    {
        TWeakObjectPtr<ASolarSet> Yard;
        TWeakObjectPtr<UDirectionalLightComponent> Sun, Fill;
        TWeakObjectPtr<USkyLightComponent> Sky;
        TWeakObjectPtr<UExponentialHeightFogComponent> Fog;
        float SunBase=0, SkyBase=0, FillBase=0;
        float Width=0, Contact=0, Scattering=0;
        float SkyBounce=1.f;
        TMap<TWeakObjectPtr<ULightComponent>,float> Bounce;
        float Density=0, Start=0, LastDensity=0, LastStart=0, Falloff=0;
        bool Adjusted=false;
        float Rough=1;
        FEquipment Equipment[6];
        TMap<TWeakObjectPtr<UMaterialInstanceDynamic>,float> Originals;

        void ClearGain()
        {
            if(!Adjusted) return;
            if(auto* Light=Sun.Get()) Light->SetIntensity(SunBase);
            if(auto* Light=Sky.Get()) Light->SetIntensity(SkyBase);
            if(auto* Light=Fill.Get()) Light->SetIntensity(FillBase);
            Adjusted=false;
        }

        void UpdateGain(UDirectionalLightComponent* Lab)
        {
            Fill=Lab;
            if(auto* Light=Sun.Get())
            {
                SunBase=Light->Intensity;
                if(SunGain!=1.f) Light->SetIntensity(SunBase*SunGain);
            }
            if(auto* Light=Sky.Get())
            {
                SkyBase=Light->Intensity;
                if(SkyGain!=1.f) Light->SetIntensity(SkyBase*SkyGain);
            }
            if(Lab)
            {
                FillBase=Lab->Intensity;
                if(SkyGain!=1.f) Lab->SetIntensity(FillBase*SkyGain);
            }
            Adjusted=SunGain!=1.f || SkyGain!=1.f;
        }

        void Attach(ASolarSet* Actor)
        {
            Yard=Actor;
            TInlineComponentArray<UDirectionalLightComponent*> Lights(Actor);
            for(auto* Light:Lights)
            {
                if(!Light || Light->GetAtmosphereSunLightIndex()!=0) continue;
                Sun=Light;
                Width=Light->LightSourceAngle;
                Contact=Light->ContactShadowLength;
                Scattering=Light->VolumetricScatteringIntensity;
                break;
            }
            Sky=Actor->FindComponentByClass<USkyLightComponent>();
            // Lumen's surface cache scales each light by its own indirect
            // intensity. The camera's baked GI multiplier alone cannot do it.
            if(auto* Ambient=Sky.Get()) SkyBounce=Ambient->IndirectLightingIntensity;
            TInlineComponentArray<ULightComponent*> Sources(Actor);
            for(auto* Source:Sources)
                if(Source) Bounce.Add(TWeakObjectPtr<ULightComponent>(Source),Source->IndirectLightingIntensity);
            Fog=Actor->FindComponentByClass<UExponentialHeightFogComponent>();
            if(auto* Mist=Fog.Get()) SaveWeather(*Mist);
        }

        void SaveWeather(const UExponentialHeightFogComponent& Mist)
        {
            LastDensity=Density=Mist.FogDensity;
            LastStart=Start=Mist.StartDistance;
            Falloff=Mist.FogHeightFalloff;
        }

        void Atmosphere(bool Reset)
        {
            const float Indirect=Reset?1.f:GiGain;
            if(auto* Ambient=Sky.Get())
                if(Ambient->IndirectLightingIntensity!=SkyBounce*Indirect)
                    Ambient->SetIndirectLightingIntensity(SkyBounce*Indirect);
            if(auto* Lab=Fill.Get())
            {
                const TWeakObjectPtr<ULightComponent> Key(Lab);
                if(!Bounce.Contains(Key)) Bounce.Add(Key,Lab->IndirectLightingIntensity);
            }
            for(auto It=Bounce.CreateIterator();It;++It)
            {
                auto* Source=It.Key().Get();
                if(!Source) { It.RemoveCurrent(); continue; }
                const float Value=It.Value()*Indirect;
                if(Source->IndirectLightingIntensity!=Value) Source->SetIndirectLightingIntensity(Value);
            }
            if(auto* Light=Sun.Get())
            {
                const float Angle=(Reset || SunWidth==.535f)?Width:SunWidth;
                const float Length=(Reset || ContactCm==5.5f)?Contact:ContactCm;
                const float Scatter=Reset?Scattering:Scattering*VolumeGain;
                if(Angle!=Light->LightSourceAngle) Light->SetLightSourceAngle(Angle);
                if(Scatter!=Light->VolumetricScatteringIntensity) Light->SetVolumetricScatteringIntensity(Scatter);
                if(Length!=Light->ContactShadowLength)
                {
                    Light->ContactShadowLength=Length;
                    Light->MarkRenderStateDirty();
                }
            }
            if(auto* Mist=Fog.Get())
            {
                // SurfaceWeather writes the complete triple only on a weather
                // transition. The untouched falloff disambiguates a new base.
                if(Mist->FogHeightFalloff!=Falloff || Mist->FogDensity!=LastDensity || Mist->StartDistance!=LastStart)
                    SaveWeather(*Mist);
                const float NewDensity=Reset?Density:Density*FogGain;
                const float NewStart=Reset?Start:Start*FogReach;
                if(NewDensity!=Mist->FogDensity) Mist->SetFogDensity(NewDensity);
                if(NewStart!=Mist->StartDistance) Mist->SetStartDistance(NewStart);
                LastDensity=Mist->FogDensity;
                LastStart=Mist->StartDistance;
            }
        }

        void Materials(ASolarSet* const* Actors,float Gain)
        {
            static const FName Parameter(TEXT("Roughness"));
            if(Gain==1.f)
            {
                if(Rough==1.f) return;
                for(auto& Pair:Originals)
                    if(auto* Mat=Pair.Key.Get()) Mat->SetScalarParameterValue(Parameter,Pair.Value);
                Originals.Empty();
                Rough=1.f;
                return;
            }
            for(int32 I=0;I<6;++I)
            {
                auto* Actor=Actors[I];
                auto& Entry=Equipment[I];
                const int32 Count=Actor?Actor->GetComponents().Num():0;
                if(Gain==Rough && Entry.Actor.Get()==Actor && Entry.Parts==Count) continue;
                Entry.Actor=Actor;
                Entry.Parts=Count;
                if(!Actor) continue;
                TInlineComponentArray<UInstancedStaticMeshComponent*> Slots(Actor);
                for(auto* Slot:Slots)
                {
                    auto* Mat=Slot?Cast<UMaterialInstanceDynamic>(Slot->GetMaterial(0)):nullptr;
                    if(!Mat) continue;
                    const TWeakObjectPtr<UMaterialInstanceDynamic> Key(Mat);
                    auto* Base=Originals.Find(Key);
                    if(!Base)
                    {
                        const float Original=Mat->K2_GetScalarParameterValue(Parameter);
                        if(Original<=0.f) continue;
                        Base=&Originals.Add(Key,Original);
                    }
                    Mat->SetScalarParameterValue(Parameter,FMath::Clamp(*Base*Gain,.02f,1.f));
                }
            }
            Rough=Gain;
        }

        void Release()
        {
            ClearGain();
            Atmosphere(true);
            Materials(nullptr,1.f);
            *this=FBinding{};
        }
    };
    static FBinding Binding;
    static bool Active=false,Changed=false;

    // Called after the game's own auto exposure, cinematic focus and room
    // overrides. UE resets the player POV before each CalcCamera call.
    static void Grade(FPostProcessSettings& Post,float& Fov,bool FixedCanvas)
    {
        if(ExposureEV!=0.f)
        {
            Post.bOverride_AutoExposureBias=true;
            Post.AutoExposureBias=FMath::Clamp(Post.AutoExposureBias+ExposureEV,-15.f,15.f);
        }
        if(WhiteK!=6500.f) { Post.bOverride_WhiteTemp=true; Post.WhiteTemp=WhiteK; }
        if(SatGain!=1.f) { Post.bOverride_ColorSaturation=true; Post.ColorSaturation.W*=SatGain; }
        if(ContrastGain!=1.f) { Post.bOverride_ColorContrast=true; Post.ColorContrast.W*=ContrastGain; }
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

    static void RefreshLab(ASolarPawn& Pawn)
    {
        // The lab uses on-demand render targets. Never let a slider change
        // advance the test clock or feed modified settings into its next pass.
        for(auto& Ref:Pawn.LabCameras)
        {
            auto* Camera=Ref.Get();
            if(!Camera || !Camera->TextureTarget || !Camera->IsRegistered()) continue;
            const auto Post=Camera->PostProcessSettings;
            const float Angle=Camera->FOVAngle;
            const auto Flags=Camera->ShowFlags;
            Grade(Camera->PostProcessSettings,Camera->FOVAngle,false);
            if(FocusM>0.f || Aperture!=5.6f) Camera->ShowFlags.SetDepthOfField(true);
            Camera->CaptureScene();
            Camera->ShowFlags=Flags;
            Camera->PostProcessSettings=Post;
            Camera->FOVAngle=Angle;
        }
    }
}

static void BeforeFrame(ASolarPawn&)
{
    Render::Active=false;
    Render::Changed=false;
#define TUNE(Key,Label,Unit,Min,Max,Step,Default) \
    { static float Prior=float(Default); \
      Key=FMath::IsFinite(Key)?FMath::Clamp(Key,float(Min),float(Max)):float(Default); \
      Render::Active|=(Key!=float(Default)); Render::Changed|=(Prior!=Key); Prior=Key; }
#include "SolarTuningFields.inl"
#undef TUNE
    // TimeOfDay and the camera meter must see the real, untuned daylight.
    if(!Frozen || Render::Changed) Render::Binding.ClearGain();
}

static void Scene(ASolarPawn& Pawn,ASolarSet* Yard,ASolarSet* Installed,ASolarSet* Moving,ASolarSet* DetailView)
{
    if(!Render::Changed && (Frozen || !Render::Active)) return;
    auto& State=Render::Binding;
    if(!Render::Active || !Yard || State.Yard.Get()!=Yard) State.Release();
    if(Render::Active && Yard)
    {
        if(!State.Yard.IsValid()) State.Attach(Yard);
        State.UpdateGain(Pawn.LabFill.Get());
        State.Atmosphere(false);
        ASolarSet* Equipment[]={Installed,Moving,DetailView,Pawn.LabModels[0].Get(),
                               Pawn.LabModels[1].Get(),Pawn.LabModels[2].Get()};
        State.Materials(Equipment,RoughnessGain);
    }
    if(Pawn.AppView==8 && (Render::Changed || (!Frozen && Pawn.LabWait==0.)))
        Render::RefreshLab(Pawn);
}

static void Lens(ASolarPawn& Pawn,FMinimalViewInfo& OutResult)
{
    if(Render::Active) Render::Grade(OutResult.PostProcessSettings,OutResult.FOV,Pawn.Session.acView());
}

static void Restore()
{
    Render::Binding.Release();
}
}
