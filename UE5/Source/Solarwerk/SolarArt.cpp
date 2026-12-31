#include "SolarRuntime.h"
#include "SolarLook.h"
#include "SolarDayGrade.h"
#include "SolarLunar.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "SolarFreightView.h"
#include "SolarBalconyFlight.h"
#include "SolarRatchet.h"
#include "SolarMotion.h"
#include "SolarInteriorFinish.h"
#include "SolarAC.h"
#include "SolarConnector.h"
#include "SolarJackets.h"
#include "SolarExterior.h"
#include "SolarCladdingFinish.h"
#include "SolarParkGeometry.h"
#include "SolarRenderWork.h"
#include "SolarHardwareFinish.h"
#include "SolarTrialAC.h"
#include "SolarDrapery.h"
#include "SolarUpgradePlug.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Misc/PackageName.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "Math/RotationMatrix.h"
#include "UObject/Class.h"
#include "UObject/ConstructorHelpers.h"

namespace solarpaint
{
constexpr double LaneLightY[]={-3640.,-1575.,820.,3100.};
constexpr double LaneLightX=-1496., LaneLightZ=517.;
constexpr int OutlineObject=0x44e7c4, OutlineSelected=0xffb025, OutlineError=0xff4c35;
// Anodised: matt black of fitted module clamps, not treated as bare metal.
constexpr int Anodised=0x1d262b;
constexpr int Alloy=0xafbdc4, Dark=0x29343a, Iron=0x59666c, Rubber=0x18272a,
              Glass=0x1a324b, White=0xe7e5df, Gold=0xffac20, Mint=0x38ecbd,
              Blue=0x12607a, Brick=0x9f4f34, Timber=0x825c43, Shadow=0x0d1523,
              Klinker=0x955747, Bark=0x635042, Slate=0x454954, Zinc=0x808689,
              LeafA=0x608044, LeafB=0x496b36, FirA=0x485f39, FirB=0x536d46,
              WindowLit=0x2d4354, WindowCool=0x203446, WindowLate=0x263b4c, Opal=0xf1eddc, Shutter=0x354f48,
              Wheat=0xa1894e, Lea=0x677a49, Foothill=0x536e62, Upland=0x4b6269,
              Graphite=0x12171c, Rim=0x171d22, Encapsulant=0x0c1218,
              Cell=0x131f2b, CellDeep=0x111b26, CellSoft=0x15212d, FineGrid=0x243241, PanelLip=0x354352;
FVector P(solar::V A) { return FVector(A.x,A.y,A.z); }
UMaterialInterface* Material(const TCHAR* Name)
{
    const FString Package=FString(TEXT("/Game/Solarwerk/Surfaces/"))+Name;
    if(!FPackageName::DoesPackageExist(Package)) return nullptr;
    return LoadObject<UMaterialInterface>(nullptr,*(Package+TEXT(".")+Name));
}

const TCHAR* Finish(int Rgb)
{
    const int FloorStyle=solar::interior::floorIndex(Rgb);
    if(FloorStyle>=0) return FloorStyle<3?TEXT("M_Timber"):TEXT("M_Mineral");
    if(solar::interior::plaster(Rgb)) return TEXT("M_Stucco");
    using Cladding=solar::exterior::Finish;
    switch(solar::exterior::finish(Rgb))
    {
        case Cladding::Plaster: return TEXT("M_Stucco");
        case Cladding::Brick: return TEXT("M_Brick");
        case Cladding::Timber: return TEXT("M_Timber");
        case Cladding::Mineral: return TEXT("M_Mineral");
        case Cladding::Clay: return TEXT("M_Clay");
        default: break;
    }
    switch(Rgb)
    {
        case 0x6a854e: case 0x8b925a: case 0x727d47: case 0x788851: return TEXT("M_Meadow");
        case Wheat: case Lea: case Foothill: case Upland: return TEXT("M_Meadow");
        case WindowLit: case WindowCool: case WindowLate: case Opal: case Cell: case CellDeep: case CellSoft:
        case PanelLip: case 0x121c25: case 0x101a22: return TEXT("M_Pane");
        case Klinker: return TEXT("M_Brick");
        case Bark: return TEXT("M_Bark");
        case Brick: case Slate: case 0x94452e: case 0xb05d43: case 0x894834: return TEXT("M_Clay");
        case LeafA: case LeafB: case FirA: case FirB: return TEXT("M_Foliage");
        case 0xb9b4a9: case 0xaba9a4: case 0x92979a: case 0xb8b8b2:
        case 0xafaead: case 0xa2a4a4: case 0x8c9493:
        case 0xbab9b1: case 0x6a6b69: case 0xa59f93: return TEXT("M_Mineral");
        case 0xe9ded2: case 0xd8c6b0: case 0xe6dfd0: case 0xf2e5c4:
        case 0xe7e1d6: case 0xecd9cd: case 0xefe6d4: return TEXT("M_Stucco");
        case Timber: case 0xb58a60: case 0xa5734c: return TEXT("M_Timber");
        case 0x60432d: return TEXT("M_Gravel");
        default: return TEXT("M_Surface");
    }
}
FQuat Tilt(double Pitch) { return FRotator(Pitch,0.,0.).Quaternion(); }
// Paint of the Miniatur model, art/style-presets.json: the palette for clay
// roofs, slate and cells; every other colour brighter and fuller. Dark trim
// stays dark, so frames and cables keep their line.
FLinearColor ToyTone(int Rgb)
{
    auto Swatch=[](int Hex){ return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex),255)); };
    switch(Rgb)
    {
        // Seen in the engine with the palette values as written: the grade
        // of the style adds its own saturation, the roof came out yellow and
        // the four batches read as a chequerboard. These are the tones that
        // land on the palette after the grade, a fiftieth apart.
        case Brick: return Swatch(0xd65c2e);
        case 0xb05d43: return Swatch(0xda6233);
        case 0x94452e: return Swatch(0xd2592c);
        case 0x894834: return Swatch(0xcf572b);
        case Slate: return Swatch(0x62738f);
        // Yellow stock brick of the palette in place of the red clinker,
        // so walls and roofs do not share one colour.
        case Klinker: return Swatch(0xd8a85c);
        // A touch towards cyan: in shade the first blue turned violet.
        case Cell: case CellDeep: case CellSoft: return Swatch(0x1e56b4);
        default: break;
    }
    FLinearColor Paint=Swatch(Rgb).LinearRGBToHSV();
    const float Lift=FMath::SmoothStep(.035f,.16f,Paint.B);
    Paint.G=FMath::Min(Paint.G*(1.f+.12f*Lift),1.f);
    Paint.B=1.f-(1.f-Paint.B)*(1.f-.10f*Lift);
    Paint=Paint.HSVToLinearRGB();
    Paint.A=1.f;
    return Paint;
}
}

void ASolarSet::ApplyPicture()
{
    const bool Painted=solarlook::Picture==1;
    for(const auto& Kept:PhotoFinish)
    {
        const auto* Found=Batches.Find(Kept.Key);
        if(!Found || !Found->Get() || !Kept.Value) continue;
        if(Painted && Surface)
        {
            auto* Paint=UMaterialInstanceDynamic::Create(Surface.Get(),Found->Get());
            FLinearColor Tone=solarpaint::ToyTone(Kept.Key&0xffffff);
            Paint->SetVectorParameterValue(TEXT("Color"),Tone);
            Paint->SetScalarParameterValue(TEXT("Roughness"),.8f);
            (*Found)->SetMaterial(0,Paint);
            if(PhotoDry.Contains(Kept.Key)) { Tone.A=.73f; DrySurface.Add(Kept.Key,Tone); }
        }
        else
        {
            (*Found)->SetMaterial(0,Kept.Value.Get());
            if(const auto* Dry=PhotoDry.Find(Kept.Key)) DrySurface.Add(Kept.Key,*Dry);
        }
    }
    SurfaceKey=-1;
    PictureBuilt=solarlook::Picture;
}

FString ASolarSet::MissingSurfaces()
{
    FString Missing;
    for(const TCHAR* Name:{TEXT("M_Surface"),TEXT("M_Meadow"),TEXT("M_Stucco"),TEXT("M_Mineral"),
        TEXT("M_Clay"),TEXT("M_Brick"),TEXT("M_Timber"),TEXT("M_Pane"),TEXT("M_Horizon"),
        TEXT("M_Foliage"),TEXT("M_Bark"),TEXT("M_Work_plain"),TEXT("M_Work_cloth"),
        TEXT("M_Work_rubber"),TEXT("M_Work_skin"),TEXT("M_Work_metal"),TEXT("M_Work_glass"),
        TEXT("M_Work_lens"),TEXT("M_Work_bark"),TEXT("M_Work_foliage"),TEXT("M_Work_field"),TEXT("M_Work_sprig")})
        if(!solarpaint::Material(Name)) { Missing+=Name; Missing+=TEXT(" "); }
    return Missing;
}

ASolarSet::ASolarSet()
{
    PrimaryActorTick.bCanEverTick=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
    GetRootComponent()->SetMobility(EComponentMobility::Movable);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> BoxAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> TubeAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneAsset(TEXT("/Engine/BasicShapes/Plane.Plane"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialAsset(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    Cube=BoxAsset.Object;
    Ball=SphereAsset.Object;
    Tube=TubeAsset.Object;
    Plane=PlaneAsset.Object;
    Surface=MaterialAsset.Object;
#if !WITH_EDITOR
    // Cooked actors share the three meshes resolved by the class defaults.
    // Skip repeated package probes and synchronous LoadObject calls for each
    // assembly. Leave the normal fallback path intact for partial installs.
    if(!HasAnyFlags(RF_ClassDefaultObject))
    {
        const auto* Assets=GetDefault<ASolarSet>();
        if(Assets->CanUseLeaves && Assets->Cube && Assets->Tube && Assets->Ball &&
           Assets->Cube!=Cube && Assets->Tube!=Tube && Assets->Ball!=Ball)
        {
            Cube=Assets->Cube;
            Tube=Assets->Tube;
            Ball=Assets->Ball;
            CanUseLeaves=true;
            return;
        }
    }
#endif
    // The tiny source meshes are repeated many thousands of times. Sending
    // the opaque instances down the clustered path avoids overflowing the
    // per-thread-group marking queue at grazing solar angles. Keep a plain
    // sphere for the unlit panoramic dome, and the original meshes for the
    // project bootstrap and diagnostic A/B runs.
    if(!FParse::Param(FCommandLine::Get(),TEXT("SolarClassicShapes")))
    {
        auto UseSceneMesh=[this](const TCHAR* Name,TObjectPtr<UStaticMesh>& Dest)
        {
            const FString Path=FString(TEXT("/Game/Solarwerk/Models/SM_Scene_"))+Name;
            if(!FPackageName::DoesPackageExist(Path)) return;
            if(auto* Mesh=LoadObject<UStaticMesh>(nullptr,*(Path+TEXT(".SM_Scene_")+Name)))
            {
                Dest=Mesh;
                if(HasAnyFlags(RF_ClassDefaultObject))
                    UE_LOG(LogTemp,Display,TEXT("SolarScene loaded %s, Nanite data=%d"),Name,int(Mesh->HasValidNaniteData()));
            }
        };
        UseSceneMesh(TEXT("Cube"),Cube);
        UseSceneMesh(TEXT("Cylinder"),Tube);
        UseSceneMesh(TEXT("Sphere"),Ball);
    }
    CanUseLeaves=Plane && FPackageName::DoesPackageExist(TEXT("/Game/Solarwerk/Surfaces/M_Foliage"));
}

namespace solarpaint
{
// The site camera looks along +X, +Y. Cross-light the eaves and leave the
// visible gable in open shade. Restore the same rig when leaving the clock.
static void SiteLighting(UDirectionalLightComponent& Key,USkyLightComponent& Fill)
{
    // A raking key and a cooler sky separate the roof, cornice and
    // plaster while keeping the north face and black connectors readable.
    Key.SetRelativeRotation(FRotator(-33.,-49.,0.));
    Key.SetIntensity(43200.f*solarlook::Scene.SunGain);
    Key.SetLightColor(FLinearColor(1.f,.918f,.799f));
    Fill.SetLightColor(FLinearColor(.86f,.93f,1.f));
    Fill.SetIntensity(.855f*solarlook::Scene.SkyGain);
}
}

void ASolarSet::Lighting()
{
    auto* Sky=NewObject<USkyAtmosphereComponent>(this);
    Sky->SetupAttachment(GetRootComponent());
    Sky->SetMobility(EComponentMobility::Movable);
    Sky->SetGroundAlbedo(FColor(125,132,120));
    Sky->SetMieScatteringScale(.0039f);
    Sky->SetMieAnisotropy(.79f);
    Sky->SetAerialPespectiveViewDistanceScale(1.65f);
    Sky->RegisterComponent();

    Sun=NewObject<UDirectionalLightComponent>(this);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetupAttachment(GetRootComponent());
    Sun->SetAtmosphereSunLight(true);
    // Sun and moon are both directional. Name the one that feeds forward
    // shading, translucency and the fog volume, or the engine warns on screen.
    Sun->SetForwardShadingPriority(1);
    Sun->SetLightSourceAngle(solarlook::Scene.SunWidth);
    Sun->SetVolumetricScatteringIntensity(Sun->VolumetricScatteringIntensity*solarlook::Scene.VolumeGain);
    // Keep fine contact shadows local to the junction, even in a wide view.
    Sun->ContactShadowLengthInWS=true;
    Sun->ContactShadowLength=solarlook::Scene.ContactCm;
    // Keep the existing cascade budget. Concentrate texels on the house,
    // mounting hardware and adjacent trees instead of the distant hills.
    Sun->SetDynamicShadowDistanceMovableLight(16000.f);
    Sun->SetShadowDistanceFadeoutFraction(.18f);
    Sun->DistanceFieldShadowDistance=24000.f;

    if(auto* Horizon=solarpaint::Material(TEXT("M_Horizon")))
    {
        Dome=NewObject<UStaticMeshComponent>(this);
        Dome->SetMobility(EComponentMobility::Movable);
        Dome->SetupAttachment(GetRootComponent());
        Dome->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")));
        Dome->SetMaterial(0,Horizon);
        // Keep the older static HDR out of accelerated time when a local
        // developer build is using an earlier cooked surface package.
        float Cover=0.f;
        if(Horizon->GetScalarParameterValue(FMaterialParameterInfo(TEXT("WeatherCover")),Cover))
            Dome->CreateDynamicMaterialInstance(0);
        Dome->ComponentTags.Add(TEXT("SolarSkyDome"));
        Dome->SetRelativeScale3D(FVector(4400.));
        Dome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Dome->SetCastShadow(false);
        Dome->RegisterComponent();
    }
    Ambient=NewObject<USkyLightComponent>(this);
    Ambient->SetMobility(EComponentMobility::Movable);
    Ambient->SetupAttachment(GetRootComponent());
    Ambient->SetRelativeLocation(FVector(0,0,1200));
    // The daylight HDR dome contributes about 10.8 klx to a horizontal
    // surface. A dim neutral lower hemisphere lifts the soffits in shade.
    if(Dome) Ambient->SetLowerHemisphereColor(FLinearColor(100.f,96.f,86.f));
    solarpaint::SiteLighting(*Sun,*Ambient);
    Sun->RegisterComponent();
    Ambient->RegisterComponent();

    Moon=NewObject<UDirectionalLightComponent>(this);
    Moon->SetupAttachment(GetRootComponent());
    Moon->SetMobility(EComponentMobility::Movable);
    Moon->SetRelativeRotation(FRotator(-46.,-103.,0.));
    Moon->SetAtmosphereSunLightIndex(1);
    Moon->SetAtmosphereSunLight(false);
    Moon->SetDynamicShadowDistanceMovableLight(9500.f);
    Moon->SetUseRayTracedDistanceFieldShadows(false);
    Moon->SetLightColor(FLinearColor(.51f,.69f,1.f));
    Moon->SetIntensity(0.f);
    Moon->RegisterComponent();
    Porch=NewObject<UPointLightComponent>(this);
    Porch->SetupAttachment(GetRootComponent());
    Porch->SetMobility(EComponentMobility::Movable);
    Porch->SetIntensityUnits(ELightUnits::Lumens);
    Porch->SetLightColor(FLinearColor(1.f,.62f,.34f));
    // Keep the warm pool local to the threshold. A broad unshadowed
    // source was lighting the whole driveway, including the opposite wall.
    Porch->SetAttenuationRadius(344.f);
    Porch->SetSourceRadius(5.4f);
    Porch->SetSoftSourceRadius(11.f);
    Porch->SetCastShadows(false);
    Porch->SetIntensity(0.f);
    Porch->RegisterComponent();

    // Downward pools cover the carriageway only. The emitters follow
    // the same survey points as the housings, with no extra shadow maps.
    for(const double Y:solarpaint::LaneLightY)
    {
        auto* Lamp=NewObject<USpotLightComponent>(this);
        Lamp->SetupAttachment(GetRootComponent());
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetRelativeLocation(FVector(solarpaint::LaneLightX,Y,solarpaint::LaneLightZ-9.));
        Lamp->SetRelativeRotation(FRotator(-67.,0.,0.));
        // Explicit photometric units: dynamically allocated spots default
        // to legacy unitless brightness, even in a physical sky scene.
        Lamp->SetIntensityUnits(ELightUnits::Lumens);
        Lamp->SetInnerConeAngle(23.f);
        Lamp->SetOuterConeAngle(53.f);
        Lamp->SetLightColor(FLinearColor(1.f,.827f,.696f));
        Lamp->SetAttenuationRadius(1240.f);
        Lamp->SetSourceRadius(9.f);
        Lamp->SetCastShadows(false);
        Lamp->SetIntensity(0.f);
        Lamp->RegisterComponent();
        LaneLights.Add(Lamp);
    }

    auto* Mist=NewObject<UExponentialHeightFogComponent>(this);
    Mist->SetMobility(EComponentMobility::Movable);
    Mist->SetupAttachment(GetRootComponent());
    Mist->SetFogDensity(.019f*solarlook::Scene.FogGain);
    Mist->SetStartDistance(2050.f*solarlook::Scene.FogReach);
    Mist->SetFogHeightFalloff(.28f);
    Mist->SetFogMaxOpacity(.63f);
    // Atmospheric perspective behind the work zone. The low presets skip
    // the volumetric pass via r.VolumetricFog, keeping the height fog.
    Mist->SetVolumetricFog(true);
    Mist->SetVolumetricFogDistance(8200.f);
    Mist->SetVolumetricFogStartDistance(380.f);
    Mist->SetVolumetricFogNearFadeInDistance(950.f);
    Mist->SetVolumetricFogScatteringDistribution(.39f);
    Mist->SetVolumetricFogExtinctionScale(.31f);
    Mist->SetVolumetricFogAlbedo(FColor(238,242,249));
    Mist->RegisterComponent();
}

void ASolarSet::Interior(float Twilight,float Blue)
{
    const bool Graded=solarlook::FDayGrade::Active();
    if(FMath::Abs(WindowLevel-Twilight)<.001f && (!Graded || Twilight==0.f)) return;
    WindowLevel=Twilight;
    // Only the player's recessed window bays sit behind both glass and
    // drapery. Leave the street lights and neighbours on their own curves.
    const float RoomLight=Twilight*(Dome?1.55f:1.f);
    if(LitWindows) LitWindows->SetScalarParameterValue(TEXT("Night"),RoomLight*(Graded?72.f+103.f*Blue:22.f));
    if(LampDiffuser) LampDiffuser->SetScalarParameterValue(TEXT("Night"),Twilight*(235.f+380.f*Blue));
    // Three groups of rooms have separate glazing batches, also in the
    // neighbouring houses. Half of them go dark between half past seven and
    // nine in the evening, a third between half past nine and eleven, and one
    // in six stays on overnight. In the morning the first two groups come
    // back from a quarter to six, while it is still dark.
    if(Graded)
    {
        const float Hour=solarlook::FDayGrade::Hour;
        auto Awake=[Hour](float Down,float Up)
        {
            return Hour<12.f?FMath::SmoothStep(Up,Up+1.f,Hour):1.f-FMath::SmoothStep(Down,Down+1.5f,Hour);
        };
        const float Early=108.f*RoomLight*Awake(19.5f,6.25f),Late=108.f*RoomLight*Awake(21.5f,5.75f);
        for(const auto& Pair:Batches)
        {
            const int32 Tint=Pair.Key&0xffffff;
            if((Tint==solarpaint::WindowCool || Tint==solarpaint::WindowLate) && Pair.Value)
                if(auto* Glass=Cast<UMaterialInstanceDynamic>(Pair.Value->GetMaterial(0)))
                    Glass->SetScalarParameterValue(TEXT("Night"),Tint==solarpaint::WindowCool?Early:Late);
        }
    }
}

void ASolarSet::SeeThrough(bool Open)
{
    if(Dome) Dome->SetVisibility(!Open && (!WasReview || Cast<UMaterialInstanceDynamic>(Dome->GetMaterial(0))));
    for(auto& Pair:Batches) if(Pair.Value) Pair.Value->SetVisibility(!Open);
}
FRotator ASolarSet::SolarDirection() const
{
    return Sun?(-Sun->GetForwardVector()).Rotation():FRotator::ZeroRotator;
}
solar::YardLight ASolarSet::LightLevel() const
{
    if(!Sun || !Moon || !Ambient) return {};
    // Do not let the exposure meter cancel the selected artistic light gains.
    return {(solarlook::Scene.SunGain>0.f?Sun->Intensity/solarlook::Scene.SunGain:0.f)+Moon->Intensity,(solarlook::Scene.SkyGain>0.f?Ambient->Intensity/solarlook::Scene.SkyGain:0.f)};
}
#include "SolarMoon.inl"

void ASolarSet::TimeOfDay(const solar::Game& G,const solar::Life* Life,bool InteriorShot,bool ServiceScene,
                          float Rain,float Flakes,float Overcast,float MorningMoisture)
{
    const bool Reviewing=G.finished() && !G.editing && !ServiceScene;
    if(!Sun || (!WasReview && !Reviewing)) return;
    // Entering comparison directly from the cutaway keeps Reviewing true.
    // Restore the sky for exterior captures even on this transition.
    if(Dome)
    {
        const bool Show=!InteriorShot && (!Reviewing || Cast<UMaterialInstanceDynamic>(Dome->GetMaterial(0)));
        if(Dome->IsVisible()!=Show) Dome->SetVisibility(Show);
    }
    // No long moving shadows from kilometer-scale scenic batches in time lapse.
    // The village and the distant woods keep theirs while the clock is paused
    // or runs at 1x and 60x, so the valley looks as it does in the build view.
    // Local trees, buildings, people and module shading stay fully independent.
    const bool Lapse=Reviewing && Life && Life->active && Life->running && Life->speeds[Life->rate]>=600.;
    for(auto& Pair:Batches)
    {
        const int32 Shape=Pair.Key>>24;
        if(Shape>=92 && Shape<=95 && Pair.Value && bool(Pair.Value->CastShadow)==Lapse)
            Pair.Value->SetCastShadow(!Lapse);
    }
    WasReview=Reviewing;
    auto StreetLevel=[&](float Level)
    {
        for(auto& Light:LaneLights)
            if(Light && Light->Intensity!=Level) Light->SetIntensity(Level);
    };
    // The engine can drop a zero-intensity sun below the horizon. Keep
    // the sky pointed at the simulated sun even when the moon is brighter.
    // The automatic day class also governs the following night. A forced
    // weather preset is the user's replacement for this day's sky.
    const auto* Controller=GetWorld()->GetFirstPlayerController();
    const auto* Observer=Controller?Cast<ASolarPawn>(Controller->GetPawn()):nullptr;
    using Irr=solar::energy::Irradiance;
    const bool Live=Life && Life->active;
    const int Month=Live?Life->month:G.review.month+1;
    const int DayOfMonth=Live?Life->day:15;
    auto SkyMode=Live?Life->weatherTest():Irr::Typical;
    if(Observer && Life==&Observer->Life) SkyMode=Irr(Observer->ActiveWeather());
    if(SkyMode==Irr::Typical) SkyMode=solar::energy::visualWeather(G.cfg.city,Month-1,DayOfMonth);
    const bool ClearNight=Reviewing && !InteriorShot && SkyMode==Irr::Sunny &&
        FMath::Max(Overcast,FMath::Max(Rain,Flakes))<.01f && MorningMoisture<.05f;
    if(!ClearNight) solarmoon::Place(*this,FVector::ZeroVector,FVector::UpVector,{},0.f);
    auto SkyDirection=[&](const FVector& Ray,float West,float Season)
    {
        if(Dome)
            if(auto* Sky=Cast<UMaterialInstanceDynamic>(Dome->GetMaterial(0)))
            {
                Sky->SetVectorParameterValue(TEXT("ToSun"),FLinearColor(Ray.X,Ray.Y,Ray.Z));
                // WeatherSky.ush multiplies both the optional blue tint and
                // stars by LowSunStyle. Scale the stars only after its dusk
                // blend has reached zero. Leave solar altitude and PV intact.
                const float Height=float(Ray.Z);
                const float Deep=1.f-FMath::SmoothStep(-.245f,-.175f,Height);
                const float HorizonStyle=.18f+.82f*FMath::SmoothStep(-.06f,.025f,Height);
                Sky->SetScalarParameterValue(TEXT("LowSunStyle"),solarlook::FDayGrade::Active()?
                    FMath::Lerp(HorizonStyle,6.f,Deep)*(ClearNight?1.f:FMath::SmoothStep(-.095f,-.044f,Height)):0.f);
                Sky->SetScalarParameterValue(TEXT("SolarWest"),West);
                // Roll off the bright horizon before the camera meters the shaded street.
                // A winter noon is not a low sun. Without the season the sky stayed at half its level all day.
                const float LowSun=FMath::SmoothStep(-.047f,.066f,float(Ray.Z))*(1.f-FMath::SmoothStep(.18f*Season,.48f*Season,float(Ray.Z)));
                Sky->SetScalarParameterValue(TEXT("SkyGain"),4250.f*(1.f-.81f*LowSun));
            }
    };
    // Begin both the height and volumetric layers behind the nearest facade.
    const solar::render::Sky Weather(Rain,Flakes,Overcast);
    auto MorningMist=[&](float Weight)
    {
        if(auto* Mist=FindComponentByClass<UExponentialHeightFogComponent>())
        {
            const float Cloud=Weather.cloud;
            // Thin enough for the low sun to reach the facades through it.
            Mist->SetFogDensity((.019f+.062f*Cloud+.024f*Weight)*solarlook::Scene.FogGain);
            Mist->SetFogHeightFalloff(.28f-.17f*Cloud+.27f*Weight);
            Mist->SetStartDistance(FMath::Lerp((2050.f-1600.f*Cloud)*solarlook::Scene.FogReach,1930.f,Weight));
            Mist->SetFogMaxOpacity(.63f+.14f*Cloud+.12f*Weight);
            Mist->SetVolumetricFogStartDistance(380.f+1550.f*Weight);
            Mist->SetVolumetricFogNearFadeInDistance(950.f+850.f*Weight);
            Mist->SetVolumetricFogExtinctionScale(.31f+.75f*Weight);
        }
    };
    if(!Reviewing)
    {
        MorningMist(0.f);
        solarlook::FDayGrade::Noon=1.f;
        solarpaint::SiteLighting(*Sun,*Ambient);
        SkyDirection(-Sun->GetForwardVector(),0.f,1.f);
        Moon->SetIntensity(0.f);
        Porch->SetIntensity(0.f);
        StreetLevel(0.f);
        Dusk=0.f;
        Interior(Dusk);
        return;
    }
    // The energy model uses south = zero. South faces -X here, west -Y.
    // The sky dome and the shadows share this directional light.
    const auto Solar=Life && Life->active?Life->sun():G.review.sun();
    const float Up=float(Solar.up);
    // The noon height of this day follows from the sun's place and the latitude.
    const double Lat=FMath::DegreesToRadians(solar::weather::latitudes[FMath::Clamp(G.cfg.city,0,solar::weather::cityCount-1)]);
    const double Tilt=FMath::Asin(FMath::Clamp(FMath::Sin(Lat)*Solar.up-FMath::Cos(Lat)*Solar.south,-1.,1.));
    solarlook::FDayGrade::Noon=float(FMath::Cos(Lat-Tilt));
    solarlook::FDayGrade::Hour=float(Life && Life->active?Life->hour:G.review.hour);
    const float Season=solarlook::FDayGrade::Season();
    const float Day=FMath::SmoothStep(-.085f,.285f,Up);
    const float Twilight=1.f-FMath::SmoothStep(-.072f,.165f,Up);
    // Apply the weather before queuing render-thread updates. Keep the exact
    // sRGB round trip previously made by SetLightColor and GetLightColor.
    auto Daylight=[&](FLinearColor Color,float Key,float FillLevel)
    {
        if(Weather.cloud>0.f)
            Color=FMath::Lerp(FLinearColor(Color.ToFColor(true)),FLinearColor(.82f,.91f,1.f),Weather.cloud);
        Sun->SetLightColor(Color);
        Sun->SetIntensity(Weather.sunlight(Key)*solarlook::Scene.SunGain);
        Ambient->SetIntensity(Weather.fill(FillLevel)*solarlook::Scene.SkyGain);
    };
    // A cutaway has no ceiling or surroundings to meter against. Use the
    // window / room fill while editing instead of the exposed sky. Only
    // illumination changes here, never the solar or household calculation.
    if(InteriorShot)
    {
        MorningMist(0.f);
        const bool Lamp=Life && Life->active && Life->powered(4);
        // Fixed EV100 in the room. Keep a little diffuse window light on
        // furniture even when the switched lamp loses power.
        Sun->SetRelativeRotation(FRotator(-46.,34.,0.));
        Daylight(FMath::Lerp(Lamp?FLinearColor(1.f,.68f,.40f):FLinearColor(.67f,.78f,1.f),FLinearColor(1.f,.94f,.84f),Day),
                 FMath::Lerp(Lamp?11600.f:8650.f,20600.f,Day),FMath::Lerp(.88f,1.22f,Day));
        Ambient->SetLightColor(FMath::Lerp(Lamp?FLinearColor(1.f,.84f,.72f):FLinearColor(.72f,.82f,1.f),FLinearColor(.94f,.97f,1.f),Day));
        Moon->SetIntensity(0.f);
        Porch->SetIntensity(0.f);
        StreetLevel(0.f);
        Dusk=Twilight;
        Interior(Dusk);
        return;
    }
    const FVector Rays=FVector(Solar.south,Solar.west,-Solar.up).RotateAngleAxis(-G.cfg.headingDeg,FVector::UpVector);
    // The light itself stays ten degrees above the horizon. Lower than that the
    // engine's atmosphere takes nearly all of the beam, so no evening glow
    // reached the walls, and a set sun lit the eaves from below.
    FVector Aim=Rays;
    constexpr double Floor=.17;
    if(-Aim.Z<Floor)
    {
        const double Reach=FMath::Sqrt((1.-Floor*Floor)/FMath::Max(1.e-6,Aim.X*Aim.X+Aim.Y*Aim.Y));
        Aim=FVector(Aim.X*Reach,Aim.Y*Reach,-Floor);
    }
    // Hold the light until the sun has moved three tenths of a degree. At a
    // fortieth the 60x clock of the long-term run moved it ten times a
    // second: the shadow maps never settled, and curtains, leads and module
    // joints shimmered there but not during the installation.
    if((Sun->GetRelativeRotation().Vector()-Aim).SizeSquared()>FMath::Square(5.2e-3))
        Sun->SetRelativeRotation(Aim.Rotation());
    // The amber band on the horizon belongs to the same low sun as the gold.
    const float Amber=Season<1.f?1.f-FMath::SmoothStep(.27f*Season,.49f*Season,Up):1.f;
    SkyDirection(-Rays,float(Solar.west)*Amber,Season);
    // Ease the steep square-root ramp at the horizon, where accelerated
    // playback can traverse several degrees in a single frame.
    const float Beam=FMath::Sqrt(FMath::Max(0.f,Up))*FMath::SmoothStep(0.f,.13f,Up);
    // Let sky fill overtake the direct beam as cloud optical depth rises.
    // The soft blue hour belongs to the sky even after the sun has set.
    const float Warmth=FMath::Lerp(1.f,Season,.6f);
    const float Golden=(1.f-FMath::SmoothStep(.08f*Warmth,.50f*Warmth,Up))*(1.f-Weather.cloud);
    // A few lux of afterglow from where the sun went down, until it is about
    // five degrees below the horizon. The floor above keeps them off the soffits.
    const float Ember=1.f-FMath::SmoothStep(0.f,.05f,Up);
    const float Glow=36.f*FMath::SmoothStep(-.085f,0.f,Up)*Ember*(1.f-Weather.cloud);
    const float BlueHour=FMath::SmoothStep(-.185f,-.054f,Up)*(1.f-FMath::SmoothStep(-.016f,.105f,Up));
    const float Fill=.00061f+.0035f*BlueHour+Day*Day*(1.04f+.21f*Weather.cloud+.15f*Golden);
    const float Direct=(46700.f*Beam+720.f*Day*FMath::SmoothStep(0.f,.06f,Up))*(1.f-.68f*Weather.cloud);
    const auto Phase=solarlook::FDayGrade::At(Up,float(Solar.west));
    const float DawnLight=Phase.Dawn*(1.f-Weather.cloud);
    const float MistWeight=DawnLight*MorningMoisture;
    const float Sunset=Phase.Gold*(1.f-Weather.cloud);
    MorningMist(MistWeight);
    const FLinearColor Key(1.f,.93f-.31f*Golden,.85f-.52f*Golden);
    auto DayColor=FMath::Lerp(Key,FLinearColor(1.f,.78f,.60f),DawnLight);
    DayColor=FMath::Lerp(DayColor,FLinearColor(1.f,.48f,.145f),Sunset);
    DayColor=FMath::Lerp(DayColor,FLinearColor(1.f,.68f,.52f),Ember);
    const float FillLight=Fill*(1.f+.58f*DawnLight+1.78f*Sunset);
    Daylight(DayColor,Direct*(1.f-.34f*DawnLight-.12f*Sunset)+Glow,
             G.environment.active?FMath::Max(.64f,FillLight):FillLight);
    // The captured sky is already blue. A strong blue tint on top turned
    // every shaded wall, pavement and product saturated blue under trees
    // and at low sun, so the fill stays close to neutral in daylight and
    // slightly warm at sunset.
    const auto Diffuse=FMath::Lerp(FLinearColor(.84f,.92f,1.f),FLinearColor(.95f,.975f,1.f),Weather.cloud);
    // The same holds after sunset. The dusk sky and the dark end of the tone
    // curve both add blue. With a saturated tint on top, red tiles, white
    // plaster and the lawn all came out as one blue, so roofs and walls ran
    // together. A pale blue keeps their own colours apart.
    auto SkyTint=FMath::Lerp(Diffuse,FLinearColor(.60f,.72f,1.f),Twilight);
    SkyTint=FMath::Lerp(SkyTint,FLinearColor(.86f,.91f,1.f),DawnLight);
    SkyTint=FMath::Lerp(SkyTint,FLinearColor(1.f,.94f,.80f),Sunset);
    SkyTint=FMath::Lerp(SkyTint,FLinearColor(.79f,.84f,1.f),Phase.Blue);
    Ambient->SetLightColor(SkyTint);
    Moon->SetLightColor(FMath::Lerp(FLinearColor(.64f,.76f,1.f),FLinearColor(.56f,.70f,1.f),Phase.Blue));
    const auto Body=solar::lunar::position(Live?Life->year:2027,Month,DayOfMonth,
        Live?Life->hour:G.review.hour,G.cfg.city,G.cfg.localWeather);
    const auto LunarRay=FVector(-Body.south,-Body.west,Body.up).RotateAngleAxis(-G.cfg.headingDeg,FVector::UpVector);
    const float Visibility=ClearNight?(1.f-FMath::SmoothStep(-.16f,-.045f,Up))*
        FMath::SmoothStep(0.f,.04f,float(Body.up)):0.f;
    if(ClearNight)
    {
        const FVector Origin=Controller && Controller->PlayerCameraManager?
            Controller->PlayerCameraManager->GetCameraLocation():FVector::ZeroVector;
        solarmoon::Place(*this,Origin,LunarRay,Body,Visibility);
    }
    // Preserve diffuse visibility in unlit streets without projecting a
    // second sun or a fictitious moon disk through clouds.
    const float BeamWeight=Visibility*float(Body.lit);
    Moon->SetRelativeRotation(BeamWeight>.001f?(-LunarRay).Rotation():FRotator(-65.,0.,0.));
    Moon->SetIntensity((3.45f+1.55f*BlueHour+4.2f*Phase.Dark)*Twilight*
        (.39f+.61f*BeamWeight)*(1.f-.6f*Weather.cloud));
    Dusk=Twilight;
    Interior(Dusk,Phase.Blue);
    const auto& B=G.cfg;
    // Centre on the actual sconce to the right of the door. The fence
    // variant moves the entire building, not just its walkway.
    const double LampY=B.roof()?B.house().doorY()+145.*.5+12.5:solar::Home::baySpacing+121.*.5+12.5;
    const FVector LightAt=B.balcony()?FVector(463.,-460.,518.):
        B.wall()?FVector(302.,-531.,231.):B.park()?FVector(193.,-454.,169.):FVector(B.house().front-24.,LampY,181.);
    Porch->SetRelativeLocation(LightAt);
    // Keep the warm pools by the door and limit spill across the street.
    Porch->SetIntensity((260.f+350.f*Phase.Blue+35.f*Phase.Dark)*Twilight);
    // The street lamps stay on through the night at a fifth of their dusk level.
    // They were dark from the end of the blue hour until morning.
    const float Street=5980.f*(1.f-.80f*(Phase.Blue+Phase.Dark));
    StreetLevel(B.emptyLot || B.park()?0.f:Street*Twilight*Twilight);
}

// Submit an entire batch in one call. Components remain alive between steps,
// while the held panel and ratchet can change transforms on each frame.
class FSolarPainter
{
    ASolarSet& Set;
    TMap<int32,TArray<FTransform>> Queue;
    FLinearColor OperatorPose0=FLinearColor(0.f,0.f,0.f,0.f);
    FLinearColor OperatorPose1=FLinearColor(0.f,0.f,0.f,0.f);
    FLinearColor OperatorNeck=FLinearColor(0.f,0.f,0.f,1.f);
    bool HasLeafCards=false;
    const bool ReceivesWeather;
    solar::routing::HookBatches HookBatches;
    UMaterialInterface* MaterialParent(const TCHAR* Name)
    {
        // Many different tints use the same parent. Resolve it once per set,
        // including missing packages, while keeping per-slot dynamic colours.
        const FName Key(Name);
        if(const auto* Cached=Set.MaterialParents.Find(Key)) return Cached->Get();
        auto* Parent=solarpaint::Material(Name);
        Set.MaterialParents.Add(Key,Parent);
        return Parent;
    }
public:
    bool ReusedTruck=false;
    int32 ResizedGroups=0;
    explicit FSolarPainter(ASolarSet& In,bool Outdoor=false)
        : Set(In),Queue(MoveTemp(In.SparePoses)),ReceivesWeather(Outdoor || In.Sun!=nullptr)
    {
        // Animated sets alternate two buffers. Reset preserves each array's
        // capacity for the next frame, including the large rain and snow sets.
        for(auto& Pair:Queue) Pair.Value.Reset();
        HasLeafCards=Set.CanUseLeaves;
    }
    FSolarPainter(ASolarSet& In,const solar::Game& G) : FSolarPainter(In)
    {
        // Snapshot the installed array before a draft or reconnection adds
        // its new neighbours. Hardware and the visible loom use the same seats.
        for(int I=0;I<G.cfg.count && I<solar::energy::maxPanels;++I)
            if(G.cfg.panelSite(I)==solar::Site::Tile)
                HookBatches.installed[I]=solar::retrofit::hookBatch(G.upgrade,I,G.cfg.count);
    }
    // Authored meshes use centimetres. Scales are relative to the authored size,
    // unlike the 1-metre engine primitives. Cache per assembly including misses.
    bool HasModel(int32 Id)
    {
        if(Id<10 || Id>126) return false;
        if(const auto* Entry=Set.WorkModels.Find(Id)) return Entry->Get()!=nullptr;
        const FString Name=FString::Printf(TEXT("SM_Work_%03d"),Id);
        const FString Package=FString(TEXT("/Game/Solarwerk/Models/"))+Name;
        UStaticMesh* Mesh=nullptr;
        if(FPackageName::DoesPackageExist(Package))
            Mesh=LoadObject<UStaticMesh>(nullptr,*(Package+TEXT(".")+Name));
        Set.WorkModels.Add(Id,Mesh);
        if(!Mesh) { UE_LOG(LogTemp,Warning,TEXT("SolarModel fallback %s"),*Name); }
        else
        {
            // Game-thread only. One line per mesh per run, including packaged builds.
            static TSet<int32> Reported;
            if(!Reported.Contains(Id)) {
                Reported.Add(Id);
                UE_LOG(LogTemp,Display,TEXT("SolarModel in use %s"),*Name);
            }
        }
        return Mesh!=nullptr;
    }

    bool Model(int32 Id,FVector Center,FQuat Rot,FVector Scale=FVector(1.),int32 Tint=0xffffff)
    {
        if(!HasModel(Id)) return false;
        Queue.FindOrAdd((Tint&0xffffff)|(Id<<24)).Emplace(Rot,Center,Scale);
        return true;
    }

    void Flush(bool Animate=false,bool CastShadows=true)
    {
        using namespace solarpaint;
        // A rigid item in a moving assembly keeps its instance ID. This is
        // especially important at visor edges and between glove fingers, where
        // temporal AA needs last frame's pose as well as the current camera.
        const bool Follow=Animate && Set.PreviousPoseFrame+1==GFrameCounter;
        for(auto& Pair:Set.Batches)
        {
            if(!Pair.Value || !Pair.Value->GetInstanceCount()) continue;
            const auto* Next=Queue.Find(Pair.Key);
            if(Next && !Next->IsEmpty()) continue;
            if(Animate)
            {
                Pair.Value->SetHasPerInstancePrevTransforms(false);
                Set.MovingBatches.Remove(Pair.Key);
            }
            Pair.Value->ClearInstances();
        }
        for(auto& Pair:Queue)
        {
            if(Pair.Value.IsEmpty()) continue;
            const int32 Tint=Pair.Key&0xffffff;
            const int32 Shape=Pair.Key>>24;
            auto& Slot=Set.Batches.FindOrAdd(Pair.Key);
            const bool NewBatch=!Slot;
            if(NewBatch)
            {
                Slot=NewObject<UInstancedStaticMeshComponent>(&Set);
                Slot->SetMobility(EComponentMobility::Movable);
                Slot->SetupAttachment(Set.GetRootComponent());
                Slot->SetCanEverAffectNavigation(false);
                Slot->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Slot->SetGenerateOverlapEvents(false);
                auto* Custom=Shape>=10?Set.WorkModels.FindChecked(Shape).Get():nullptr;
                Slot->SetStaticMesh(Custom ? Custom : Shape==0 ? Set.Cube.Get() : Shape==1 ? Set.Tube.Get() :
                    Shape==2 ? Set.Ball.Get() : Set.Plane.Get());
                if(Custom)
                {
                    // Crowns of the garden trees, the street lime and apple
                    // (107, 109), their finer and far meshes (111 to 121),
                    // birch (123, 125), Norway maple, pine and cherry (31 to
                    // 39 and 59).
                    const bool Canopy=(Shape>=61 && Shape<=69 && Shape%2==1) || Shape==94 || Shape==95 ||
                        Shape==107 || Shape==109 || (Shape>=111 && Shape<=125 && Shape%2==1) ||
                        (Shape>=31 && Shape<=39 && Shape%2==1) || Shape==59;
                    const bool Needles=Shape==67 || Shape==69 || Shape==95 || Shape==117 || Shape==119 ||
                        Shape==35 || Shape==37;
                    const bool Seasonal=ReceivesWeather && (Canopy || Shape==90);
                    if(Seasonal || Tint!=0xffffff || Shape==43 || Needles || (Shape>=99 && Shape<=104))
                    {
                        const FLinearColor Ink=FLinearColor::FromSRGBColor(FColor(uint8(Tint>>16),uint8(Tint>>8),uint8(Tint),255));
                        auto* Mat=UMaterialInstanceDynamic::Create(Custom->GetMaterial(0),Slot.Get());
                        Mat->SetVectorParameterValue(TEXT("Color"),Ink);
                        if(Seasonal){ Set.DrySurface.Add(Pair.Key,Ink); Set.SurfaceKey=-1; }
                        if(Needles) Mat->SetScalarParameterValue(TEXT("Density"),3.7f);
                        if(Shape==43) Mat->SetScalarParameterValue(TEXT("Opacity"),.18f);
                        Slot->SetMaterial(0,Mat);
                    }
                    if(Shape==43 || Shape==90 || Shape==91) Slot->SetCastShadow(false);
                }
                else if(Set.Surface)
                {
                    const TCHAR* ParentName=Finish(Tint);
                    auto* Parent=MaterialParent(ParentName);
                    const bool Stucco=FCString::Strcmp(ParentName,TEXT("M_Stucco"))==0;
                    if(!Parent && Stucco) Parent=MaterialParent(TEXT("M_Plaster"));
                    if(!Parent && Tint==0x6a854e) Parent=MaterialParent(TEXT("M_Grass"));
                    const bool Textured=Parent && FCString::Strcmp(ParentName,TEXT("M_Surface"))!=0;
                    const auto Coating=Parent && !Textured && Shape<3 ?
                        solar::hardware::surface(Tint) : solar::hardware::Finish{};
                    if(!Parent) Parent=Set.Surface.Get();
                    auto* Mat=UMaterialInstanceDynamic::Create(Parent,Slot.Get());
                    const FColor Srgb{uint8(Tint>>16),uint8(Tint>>8),uint8(Tint),255};
                    const FLinearColor Ink=FLinearColor::FromSRGBColor(Srgb);
                    const bool Metal=Tint==Alloy || Tint==Iron || Tint==Dark || Tint==Graphite || Tint==Rim || Tint==PanelLip || Tint==Zinc;
                    const bool Pane=Tint==WindowLit || Tint==WindowCool || Tint==WindowLate;
                    const bool Polished=Pane || Tint==Glass || Tint==0x101a22 || Tint==0x121c25 || Tint==Encapsulant || Tint==FineGrid || Tint==Cell || Tint==CellDeep || Tint==CellSoft || Tint==0x405766;
                    FLinearColor SurfaceColor=Textured ? FLinearColor(.72f,.72f,.72f)+Ink*.44f : Ink;
                    // The source photographs have different average reflectance.
                    // Correct their warm colour casts before applying the palette.
                    if(Textured && Stucco)
                    {
                        SurfaceColor=Ink*FLinearColor(3.43f,4.92f,8.48f);
                        // The exterior scan already contains uneven plaster. Keep the
                        // W4 weathering strength outside, independently of interior walls.
                        if(!solar::interior::plaster(Tint))
                            Mat->SetScalarParameterValue(TEXT("Patina"),.55f);
                    }
                    if(Textured && FCString::Strcmp(ParentName,TEXT("M_Mineral"))==0)
                        SurfaceColor=Ink;
                    if(Textured && FCString::Strcmp(ParentName,TEXT("M_Timber"))==0)
                    {
                        // Balance the photographed oak grain for the three indoor stains.
                        SurfaceColor=solar::interior::floorIndex(Tint)>=0?Ink*FLinearColor(14.7f,65.f,178.f):
                            FLinearColor(3.65f,9.85f,18.1f)*(Tint==Timber?.82f:1.55f);
                    }
                    if(Textured && Tint==0x6a854e) SurfaceColor=FLinearColor(.24f,.52f,.47f);
                    if(Textured && Tint==0x8b925a) SurfaceColor=FLinearColor(.51f,.63f,.44f);
                    if(Textured && Tint==0x727d47) SurfaceColor=FLinearColor(.26f,.49f,.41f);
                    if(Textured && Tint==0x788851) SurfaceColor=FLinearColor(.39f,.59f,.45f);
                    if(Textured && Tint==Wheat) SurfaceColor=FLinearColor(.75f,.63f,.38f);
                    if(Textured && Tint==Lea) SurfaceColor=FLinearColor(.22f,.41f,.44f);
                    if(Textured && Tint==Foothill) SurfaceColor=FLinearColor(.145f,.31f,.52f);
                    if(Textured && Tint==Upland) SurfaceColor=FLinearColor(.12f,.235f,.58f);
                    if(Pane) SurfaceColor=Ink;
                    if(Textured && (Tint==Cell || Tint==CellDeep || Tint==CellSoft || Tint==PanelLip ||
                                    Tint==0x121c25 || Tint==0x101a22))
                    {
                        // Keep the laminate reflection on the cell faces only.
                        SurfaceColor=Ink;
                        // The laminate reflects daylight through its blue coating.
                        // No emission on the vertical cell edges or on the trim.
                        if(Tint==Cell || Tint==CellDeep || Tint==CellSoft)
                            SurfaceColor=Ink*FLinearColor(.18f,.90f,1.49f);
                        Mat->SetScalarParameterValue(TEXT("SkyReturn"),0.f);
                    }
                    if(Pane && Textured)
                    {
                        Mat->SetScalarParameterValue(TEXT("RoomFalloff"),1.f);
                        if(Tint==WindowLit) Set.LitWindows=Mat;
                        Set.WindowLevel=-1.f;
                    }
                    if(Tint==Opal && Textured)
                    {
                        SurfaceColor=Ink;
                        Set.LampDiffuser=Mat;
                        Set.WindowLevel=-1.f;
                    }
                    if(Textured && FCString::Strcmp(ParentName,TEXT("M_Clay"))==0)
                    {
                        // Fired batches differ in hue as well as value: a bleached
                        // orange, the common red, a browner red and a sooty old pan.
                        // All three stay within about a seventh of the common red.
                        // At a third the roof read as a chequerboard from above.
                        SurfaceColor=Tint==Brick?FLinearColor(.68f,.44f,.38f):
                            Tint==0xb05d43?FLinearColor(.734f,.472f,.389f):
                            Tint==0x94452e?FLinearColor(.64f,.408f,.36f):FLinearColor(.58f,.395f,.353f);
                        if(Tint==Slate) SurfaceColor=FLinearColor(.115f,.32f,.74f);
                        else if(Tint==Brick || Tint==0xb05d43 || Tint==0x94452e || Tint==0x894834)
                            SurfaceColor*=FLinearColor(.998f,1.045f,1.022f);
                        Mat->SetScalarParameterValue(TEXT("Patina"),.42f);
                    }
                    // The source scans are coloured, especially the dark
                    // vertical oak. Balance their linear-light averages for
                    // the new swatches, leaving existing buildings unchanged.
                    if(Textured)
                    {
                        using Cladding=solar::exterior::Finish;
                        switch(solar::exterior::finish(Tint))
                        {
                            case Cladding::Timber: SurfaceColor=Ink*FLinearColor(14.7f,65.f,178.f); break;
                            case Cladding::Brick: SurfaceColor=Ink*FLinearColor(5.4f,8.35f,10.05f); break;
                            case Cladding::Clay: SurfaceColor=Ink*FLinearColor(2.85f,6.17f,9.85f); break;
                            default: break;
                        }
                    }
                    if(Shape==3)
                    {
                        Mat->SetScalarParameterValue(TEXT("TileU"),Tint==LeafB || Tint==FirB?.5025f:.0025f);
                        Mat->SetScalarParameterValue(TEXT("TileV"),Tint==FirA || Tint==FirB?.5025f:.0025f);
                        Mat->SetScalarParameterValue(TEXT("Density"),Tint==FirA || Tint==FirB?3.7f:Tint==LeafA?.89f:.83f);
                        SurfaceColor=Tint==LeafB || Tint==FirB?FLinearColor(.82f,.91f,.78f):FLinearColor(1.02f,1.04f,.93f);
                    }
                    const auto CladdingFinish=Textured?solar::cladding::surface(Tint):solar::cladding::Response{};
                    const float Furnishing=solar::interior::furnitureRoughness(Tint);
                    if(ReceivesWeather && (CladdingFinish.wall || Shape==3 || FCString::Strcmp(ParentName,TEXT("M_Clay"))==0 ||
                       FCString::Strcmp(ParentName,TEXT("M_Meadow"))==0 ||
                       FCString::Strcmp(ParentName,TEXT("M_Mineral"))==0 ||
                       FCString::Strcmp(ParentName,TEXT("M_Timber"))==0))
                    {
                        FLinearColor Dry=SurfaceColor;
                        // Restore the exact dry lobe after rain or a style change.
                        Dry.A=CladdingFinish.dry>0.f?CladdingFinish.dry:(Textured?.88f:.73f);
                        Set.DrySurface.Add(Pair.Key,Dry);
                        Set.SurfaceKey=-1;
                    }
                    // Resolve once when the batch is created. Keep the existing
                    // material, Nanite permutation and instance keys in the PAK.
                    // Module glass has an anti-reflective, lightly textured face and
                    // the frame is anodised, not polished: both scatter the sun more
                    // than window glass or bare zinc. Retain the directional
                    // reflection of the sky on the blue solar cells only.
                    const bool ModuleFace=Tint==0x101a22 || Tint==0x121c25 || Tint==Encapsulant || Tint==FineGrid ||
                        Tint==Cell || Tint==CellDeep || Tint==CellSoft;
                    const bool ModuleFrame=Tint==PanelLip || Tint==Rim;
                    const float RawRoughness=Coating.roughness>0.f?Coating.microRoughness(Shape==1 || Shape==2):
                        Furnishing>0.f?Furnishing:CladdingFinish.dry>0.f?CladdingFinish.dry:
                        Pane?.105f:(Tint==Cell || Tint==CellDeep || Tint==CellSoft)?.36f:
                        ModuleFace?.62f:Polished?.175f:ModuleFrame?.52f:Metal?.32f:Textured?.88f:.73f;
                    Mat->SetScalarParameterValue(TEXT("Roughness"),
                        Set.EquipmentFinish?solarlook::Scene.Finish(RawRoughness):RawRoughness);
                    if(Coating.roughness>0.f)
                    {
                        SurfaceColor.R=Coating.channel(Ink.R);
                        SurfaceColor.G=Coating.channel(Ink.G);
                        SurfaceColor.B=Coating.channel(Ink.B);
                        Mat->SetScalarParameterValue(TEXT("Metallic"),Coating.metallic());
                    }
                    else
                    {
                        if(Metal) Mat->SetScalarParameterValue(TEXT("Metallic"),.68f);
                        if(Pane) Mat->SetScalarParameterValue(TEXT("Metallic"),.41f);
                    }
                    Mat->SetVectorParameterValue(TEXT("Color"),SurfaceColor);
                    Slot->SetMaterial(0,Mat);
                    // Finishes Miniatur paints over: masonry, plaster, timber
                    // and clay, the cells, and plain painted parts. Lawn and
                    // fields stay with the terrain they lie on; glass, metal
                    // and guide outlines keep their own material.
                    const bool PaintPhoto=Textured && FCString::Strcmp(ParentName,TEXT("M_Meadow"))!=0 &&
                        FCString::Strcmp(ParentName,TEXT("M_Gravel"))!=0 && FCString::Strcmp(ParentName,TEXT("M_Pane"))!=0 &&
                        FCString::Strcmp(ParentName,TEXT("M_Bark"))!=0 && FCString::Strcmp(ParentName,TEXT("M_Foliage"))!=0;
                    const bool PaintPlain=!Textured && !Metal && !Polished && !Pane && Coating.roughness<=0.f && Tint!=Glass &&
                        Tint!=OutlineObject && Tint!=OutlineSelected && Tint!=OutlineError;
                    if(PaintPhoto || PaintPlain || Tint==Cell || Tint==CellDeep || Tint==CellSoft)
                    {
                        Set.PhotoFinish.Add(Pair.Key,Mat);
                        if(const auto* DryTone=Set.DrySurface.Find(Pair.Key)) Set.PhotoDry.Add(Pair.Key,*DryTone);
                        if(solarlook::Picture==1) Set.PictureBuilt=-1;
                    }
                }
                const bool Guide=Tint==OutlineObject || Tint==OutlineSelected || Tint==OutlineError;
                if(!CastShadows || Guide || (Shape==0 && Tint==0x6a854e) || (Shape>=92 && Shape<=95 && Set.WasReview)) Slot->SetCastShadow(false);
                // Clay tiles shade by their slope only. Seen in the engine:
                // under a low sun every course threw a dark line on the next
                // one, and the whole roof read as scan lines. The deck below
                // the tiles still casts the shadow of the roof.
                if(Tint==Brick || Tint==0x894834 || Tint==0x94452e || Tint==0xb05d43)
                {
                    Slot->SetCastShadow(false);
                    Slot->bCastContactShadow=false;
                }
            }
            if(Shape>=99 && Shape<=102) ApplyOperatorPose(Slot.Get());
            const int32 Count=Pair.Value.Num();
            const int32 Existing=Slot->GetInstanceCount();
            if(!Animate && solar::render::incremental(Existing,Count))
            {
                // Only change the span between the first and last difference.
                // Keep untouched instance IDs, including on park expansion.
                const auto Span=solar::render::changes(Existing,Count,[&](int32 I)
                {
                    return Slot->PerInstanceSMData[I].Transform==Pair.Value[I].ToMatrixWithScale();
                });
                if(!Span.size() && Count==Existing) continue;
                if(Span.size())
                {
                    const TArrayView<const FTransform> Changed(Pair.Value.GetData()+Span.first,Span.size());
                    Slot->BatchUpdateInstancesTransforms(Span.first,Changed,false,false,false);
                }
                if(Count>Existing)
                {
                    // This queue is temporary for static sets. Reuse its
                    // storage for the added tail without a second allocation.
                    Pair.Value.RemoveAt(0,Existing,EAllowShrinking::No);
                    Slot->AddInstances(Pair.Value,false,false,false);
                }
                for(int32 I=Existing-1;I>=Count;--I) Slot->RemoveInstance(I);
                Slot->MarkRenderInstancesDirty();
            }
            else if(Count!=Existing)
            {
                ++ResizedGroups;
                if(Slot->GetInstanceCount())
                {
                    if(Animate) Slot->SetHasPerInstancePrevTransforms(false);
                    Slot->ClearInstances();
                }
                // AddInstances initializes previous = current when enabled.
                // Register the populated component so its first proxy has the
                // real bounds and instance count, even when starting hidden.
                if(Animate)
                {
                    Set.MovingBatches.Remove(Pair.Key);
                    Slot->SetHasPerInstancePrevTransforms(true);
                }
                Slot->AddInstances(Pair.Value,false,false,false);
                if(NewBatch) Slot->RegisterComponent();
            }
            else
            {
                auto* Prior=Set.PreviousPoses.Find(Pair.Key);
                const bool Matched=Follow && Prior && Prior->Num()==Count;
                bool Changed=false;
                if(Matched)
                {
                    // This prefix was copied verbatim from the previous pose.
                    // Only the moving payload sharing its material needs a check.
                    const int32 First=ReusedTruck?Set.ParkedPrefix.FindRef(Pair.Key):0;
                    for(int32 I=First;I<Count;++I)
                    {
                        if(!Changed) Changed=!(*Prior)[I].Equals(Pair.Value[I],0.);
                        if(FVector::DistSquared((*Prior)[I].GetLocation(),Pair.Value[I].GetLocation())>180.*180.)
                            (*Prior)[I]=Pair.Value[I];
                    }
                    // Send one final zero-velocity update after motion stops.
                    // A fixed truck or pallet then needs no further uploads.
                    if(!Changed && !Set.MovingBatches.Remove(Pair.Key)) continue;
                    if(Changed) Set.MovingBatches.Add(Pair.Key);
                }
                else Set.MovingBatches.Remove(Pair.Key);
                Slot->BatchUpdateInstancesTransforms(0,Pair.Value,Matched?*Prior:Pair.Value,false,false,false);
                Slot->MarkRenderInstancesDirty();
            }
        }
        // Batches made in this pass take the paint of the picture style.
        if(Set.PictureBuilt!=solarlook::Picture) Set.ApplyPicture();
        if(Animate)
        {
            Set.SparePoses=MoveTemp(Set.PreviousPoses);
            Set.PreviousPoses=MoveTemp(Queue);
            Set.PreviousPoseFrame=GFrameCounter;
        }
    }

    void Part(FVector Position,FVector Size,int32 Rgb,FQuat Rot=FQuat::Identity,int Shape=0)
    {
        Queue.FindOrAdd(Rgb|(Shape<<24)).Emplace(Rot,Position,Size*.01);
    }
    void Box(double X,double Y,double Z,double A,double B,double C,int32 Rgb)
    {
        Part(FVector(X,Y,Z),FVector(A,B,C),Rgb);
    }
    void Beam(FVector A,FVector B,double D,int32 Rgb,bool Round=false)
    {
        const auto Delta=B-A;
        const double Len=Delta.Size();
        if(Len<.01) return;
        const auto Rot=FQuat::FindBetweenNormals(FVector::UpVector,Delta/Len);
        Part((A+B)*.5,FVector(D,D,Len),Rgb,Rot,Round ? 1 : 0);
    }
    void Ellipsoid(FVector Center,FVector Diam,int32 Rgb)
    {
        Part(Center,Diam,Rgb,FQuat::Identity,2);
    }
    void Rail(FVector A,FVector B,double H,int32 Rgb,int Divisions=9,bool SharedStart=false)
    {
        using namespace solarpaint;
        const FVector Up(0,0,H);
        for(int i=SharedStart?1:0;i<=Divisions;++i)
        {
            const FVector Base=FMath::Lerp(A,B,double(i)/Divisions);
            Beam(Base,Base+Up,4.4,Iron);
        }
        Beam(A+Up,B+Up,5,Rgb,true);
        Beam(A+Up*.52,B+Up*.52,3.8,Iron,true);
        Beam(A+Up*.06,B+Up*.06,7,Iron);
    }

    #include "SolarExterior.inl"

    #include "SolarWindows.inl"
    #include "SolarJoinery.inl"

    void Door(double X,double Y,double W,double H,bool Back=false,int FinishTone=solarpaint::Timber,int Number=14,
              bool Close=true,FExterior* Exterior=nullptr)
    {
        using namespace solarpaint;
        const double S=Back?1.:-1.;
        if(Exterior) Exterior->Aperture(Back,false,Y,H*.5,W,H,true);
        const int Jamb=Exterior?Exterior->Trim(Dark):Dark;
        const bool Entry=Exterior && Joinery && Joinery->Cut(Y,H*.5,W,H,int(Back),0,true);
        const double WallPlane=X;
        if(Entry) X-=S*WindowSetback;
        Box(X+S*1.6,Y,H*.5,4.,W+8.,H+8.,0xaba9a4);
        Box(X+S*2.,Y,H*.5,5.,W,H,Jamb);
        if(Entry)
        {
            // The door leaf and its narrow fixed light are separate frames.
            // Deep rebates between boards expose the darker stop beneath.
            const double Nett=W*.681-5.7,Mid=Y+Nett*.5-W*.5+5.7;
            Box(X+S*4.74,Mid,H*.5,1.3,Nett,H-10.9,Rubber);
            for(int I=0;I<6;++I)
            {
                const double Z=(H-17.)*(I+.5)/6.+11.5;
                Box(X+S*5.77,Mid,Z,.91,Nett-.4,(H-17.)/6.-.81,FinishTone);
                Part(FVector(X+S*6.11,Mid,Z-(H-17.)/12.+.46),FVector(.52,Nett-.48,.47),FinishTone,Tilt(-S*37.));
            }
            Box(X+S*5.82,Y+W*.328,H*.5,3.54,.244*W,H-14.,Rubber);
            Box(X+S*7.63,Y+W*.328,H*.5,.92,.217*W,H-17.,0x405766);
            for(double Side:{-1.,1.})
                Box(X+S*8.15,Y+W*(.328+Side*.118),H*.5,1.7,.018*W,H-16.,Jamb);
            Box(X+S*7.18,Y+W*.192,H*.5,3.11,.055*W,H-9.,Jamb);
            Box(WallPlane-S*5.71,Y,6.1,14.4,W-8.8,5.86,Zinc);
            Box(WallPlane-S*3.1,Y,8.7,7.36,W-8.6,1.14,Alloy);
        }
        else Box(X+S*5.,Y,H*.5,2.,W-11.,H-11.,FinishTone);
        for(int I=1;!Entry && I<7;++I)
        {
            const double Height=I*H/7.;
            Box(X+S*6.12,Y-W*.123,Height,.48,W*.754-12.,.96,FinishTone==Timber?0x684330:Rubber);
            if(Close)
                Part(FVector(X+S*6.14,Y-W*.123,Height-.47),FVector(.62,W*.754-12.,.47),
                     FinishTone,Tilt(-S*34.));
        }
        if(Close)
        {
            // Jamb rebate, gasket and a folded threshold, all within the
            // existing step footprint. Keep the door opening exactly W by H.
            for(double Side:{-1.,1.})
            {
                Box(X+S*4.65,Y+Side*(W*.5-2.25),H*.5,5.4,4.52,H,Jamb);
                Box(X+S*6.28,Y+Side*(W*.5-5.),H*.5,1.9,.94,H-9.,Rubber);
                Box(X+S*4.,Y+Side*(W*.5+1.92),H*.5,7.88,3.8,H+3.,0xbab9b1);
            }
            Box(X+S*4.65,Y,H-2.35,5.4,W-9.16,4.7,Jamb);
            Box(X+S*6.14,Y,H-5.06,1.1,W-11.,.69,Rubber);
            Box(X+S*6.23,Y,11.44,.68,W-12.,4.,Iron);
            Box(X+S*9.39,Y,9.52,5.9,W-9.4,.42,Alloy);
        }
        Box(X+S*8.,Y,8.,9.,W-9.,3.,Zinc);
        if(!Entry)
        {
            Box(X+S*6.8,Y+W*.196,H*.5,2.9,4.2,H-9.,Jamb);
            Box(X+S*6.5,Y+W*.32,H*.52,1.4,W*.22,H*.78,Iron);
            Box(X+S*7.3,Y+W*.32,H*.52,.5,W*.19,H*.75,Close?WindowCool:0x405766);
            for(double K:{.32,.52,.72}) Box(X+S*7.9,Y+W*.32,H*K,1.1,W*.19-.4,2.6,Dark);
        }
        Beam(FVector(X+S*6.,Y-41.,101.),FVector(X+S*7.6,Y-41.,101.),5.6,Zinc,true);
        Box(X+S*7.7,Y-41.,101.,.5,.7,2.6,Rubber);
        for(double Z:{78.,145.}) Beam(FVector(X+S*6.,Y-29.,Z),FVector(X+S*12.,Y-29.,Z),2.1,Alloy,true);
        Beam(FVector(X+S*12.,Y-29.,74.),FVector(X+S*12.,Y-29.,149.),2.9,Zinc,true);
        if(Close)
            for(double Z:{78.,145.})
                Beam(FVector(X+S*5.96,Y-29.,Z),FVector(X+S*7.24,Y-29.,Z),4.8,Iron,true);
        X=WallPlane;
        Box(X+S*27.,Y,3.,53.,W+23.,7.,0xaba9a4);
        Box(X+S*31.,Y,6.83,33.,74.,.72,Iron);
        for(int I=-8;I<=8;++I) Box(X+S*31.,Y+I*4.,7.31,31.,2.6,.38,Dark);
        // Keep the entire backplate on masonry, clear of the door reveal.
        const double SignY=Y-W*.5-(Entry?12.5:7.5);
        const double BellY=SignY+(Entry?0.:.5);
        Box(X+S*5.,BellY,121.,10.,9.,17.,Dark);
        Box(X+S*10.4,BellY,123.,1.,6.5,3.8,White);
        Box(X+S*10.5,BellY,117.,1.,2.,2.,Alloy);
        Box(X+S*3.,SignY,165.,6.,15.,17.,Dark);
        Box(X+S*6.,SignY,165.,.5,13.4,15.4,White);
        constexpr int Digits[]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
        for(int I=0;I<2;++I)
        {
            const int Mask=Digits[I?Number%10:Number/10];
            const double V=SignY-S*(I?2.95:-2.95);
            for(int K=0;K<7;++K)
            {
                if(!(Mask&(1<<K))) continue;
                const bool Cross=K==0 || K==3 || K==6;
                const double U=Cross?0.:K==1 || K==2?1.98:-1.98;
                const double Z=Cross?(K==0?4.7:K==3?-4.7:0.):K==1 || K==5?2.35:-2.35;
                Box(X+S*6.5,V-S*U,165.+Z,.5,Cross?4.8:1.04,Cross?1.04:4.7,Dark);
            }
        }
        const double Lamp=Y+W*.5+(Entry?12.5:8.);
        Box(X+S*3.,Lamp,181.,6.,12.,28.,Dark);
        Box(X+S*8.,Lamp,181.,8.,3.,5.,Iron);
        Beam(FVector(X+S*12.,Lamp,170.),FVector(X+S*12.,Lamp,192.),10.7,Opal,true);
        for(double K:{169.,193.}) Beam(FVector(X+S*12.,Lamp,K-3.),FVector(X+S*12.,Lamp,K+3.),13.,Dark,true);
        if(Entry)
        {
            // Flashing tucked under the back upstand; both visible faces of
            // the laminated canopy drain towards the outer metal drip.
            const auto Angle=Tilt(-S*2.35);
            const auto Centre=FVector(X+S*31.,Y,H+14.);
            const FVector Offset=Angle.RotateVector(FVector(0.,0.,.61));
            if(!FitWindowGlass(Centre+Offset,FVector(65.4,W+24.,1.),Angle))
                Part(Centre,FVector(65.4,W+24.,1.3),0x405766,Angle);
            else FitWindowGlass(Centre-Offset,FVector(65.4,W+24.,1.),Angle*Tilt(180.));
            Part(FVector(X+S*2.48,Y,H+21.),FVector(6.6,W+28.,1.12),Zinc,Tilt(-S*16.));
        }
        else Part(FVector(X+S*31.,Y,H+14.),FVector(65.9,W+27.,2.55),Iron,Tilt(-S*2.35));
        Box(X+S*62.,Y,H+12.47,4.,W+28.,4.7,Zinc);
        Box(X+S*2.,Y,H+16.,5.,W+26.6,9.,Dark);
        for(double V:{-1.,1.})
        {
            const double At=Y+V*W*.44;
            Box(X+S*2.,At,H+37.,5.,6.,8.,Iron);
            Box(X+S*32.,At,H+12.,61.,4.,4.,Dark);
            Beam(FVector(X+S*2.,At,H+39.),FVector(X+S*52.,At,H+14.),1.8,Zinc,true);
            if(Close)
            {
                Part(FVector(X+S*31.,Y+V*(W*.5+12.),H+14.),FVector(65.5,2.4,4.4),Zinc,Tilt(-S*2.35));
                Box(X+S*51.,At,H+15.2,6.,6.,1.82,Dark);
                Beam(FVector(X+S*4.,At,H+38.),FVector(X+S*13.,At,H+33.5),3.7,Alloy,true);
            }
        }
    }

    void SideRooms(const solar::Home& H,double Y,int Floors,bool Pale,int SharedEnd=0,bool Close=true,
                   FExterior* Exterior=nullptr)
    {
        for(double Side:{-1.,1.})
        {
            if(Side==SharedEnd) continue;
            const double Edge=Y+Side*H.halfWidth;
            for(int Level=0;Level<Floors;++Level)
                for(int Bay:{-1,1})
                {
                    if(Side<0. && Bay>0 && Level==0) continue;
                    const double X=H.ridge()+Bay*(H.back-H.front)*.231;
                    const double Z=155.+Level*284.;
                    const double W=Bay<0?121.:96.;
                    Window(X,Edge,Z,W,141.,Side>0.,Pale,true,Bay<0 && Pale,Close,Exterior);
                }
        }
    }

    // A close-up and the outdoor scene use the same tool clearance, toe,
    // crown and course. Keyed pans have a rest pose for each of the four
    // instances. The one-off cutaway has no animation or saved state.
    void ClayPan(FVector Origin,FQuat Pitch,double Depth,double Spacing,double Lift,int32 Tone,int32 Key=-1)
    {
        using namespace solarpaint;
        const double Half=Depth*.5-solar::roofhook::tileGap;
        const FQuat Pan=Pitch*Tilt(-std::atan(1.48/Depth)/solar::rad);
        const FQuat Nose=Pitch*Tilt(24.);
        const auto RollRot=Pan*FQuat(FVector::RightVector,.5*UE_PI);
        const auto At=[&](double A,double V,double N){return Origin+Pitch.RotateVector(FVector(A,V,N));};
        Part(At(0.,0.,-1.27+Lift),FVector(Half*2.,Spacing-.32,1.08),Tone,Pan);
        Part(At(-Half+.58,0.,-.19+Lift),FVector(.98,Spacing-.38,.63),Tone,Nose);
        for(double Delta:{-.39,.0})
            Part(At(0.,Spacing*Delta,-.44+Lift),FVector(1.86,5.08,Half*2.-.1),Tone,RollRot,1);
        if(Key<0)return;
        auto& ClayTile=Set.PanCells.Add(Key);
        const auto& Plates=Queue.FindChecked(Tone);
        const auto& Rolls=Queue.FindChecked(Tone|(1<<24));
        ClayTile.Tint=Tone;
        ClayTile.Plate=Plates.Num()-2;
        ClayTile.Roll=Rolls.Num()-2;
        ClayTile.Up=Pitch.RotateVector(FVector::ForwardVector);
        ClayTile.Normal=Pitch.RotateVector(FVector::UpVector);
        ClayTile.Hinge=At(Half,0.,-1.);
        for(int K=0;K<2;++K)
        {
            ClayTile.Rest[K]=Plates[ClayTile.Plate+K];
            ClayTile.Rest[K+2]=Rolls[ClayTile.Roll+K];
        }
    }
    // Clear distance between the two shells of a pair. Set by Setting().
    double PartyGap=4.;
    void Gable(const solar::Home& H,double Y,int Wall,int Roof,bool Close,int SharedEnd=0,FExterior* Exterior=nullptr)
    {
        using namespace solarpaint;
        const bool CustomRoof=Exterior && Exterior->Scheme.roof;
        if(CustomRoof) Roof=solar::exterior::roof(Exterior->Scheme.roof,Roof);
        const double Angle=H.slope*solar::rad;
        const double Span=(H.right-H.left)*.5/std::cos(Angle);
        const double Width=H.halfWidth*2.+40.;
        // Each half of a pair used to run 20 cm past its own wall and so
        // into the other roof: fascias of two colours in one plane, a stop
        // end inside the other gutter, both verges through the tiles. The
        // first half keeps its full roof. The second starts where it ends.
        const double Trim=SharedEnd<0?FMath::Max(0.,40.-PartyGap):0.;
        const double Run=Width-Trim,Off=Trim*.5,Start=-Width*.5+Trim;
        const double Peak=H.roofZ(H.ridge());
        const bool Boarding=!Close && Wall!=Klinker && (Roof==Brick || Roof==0x94452e);
        const int Fascia=Exterior && Exterior->Scheme.material==5?solar::exterior::oak:
            Wall==Klinker?Dark:Boarding?Timber:White;
        const solar::roofhook::Grid Grid(H);
        const int Rows=Grid.rows,Cols=Grid.cols;
        const double Depth=Grid.depth,Spacing=Grid.spacing;
        // A 30 cm double-wave cover with a small headlap. The toe of each
        // course sits above the next head, within the original crest height.
        const double Lap=std::atan(1.48/Depth)/solar::rad;
        FRandomStream Rng(2791+int(Y*17.+H.left));
        for(double Side:{-1.,1.})
        {
            const FQuat Pitch=Tilt(-H.slope*Side);
            const FQuat Pan=Tilt(-(H.slope-Lap)*Side);
            const FQuat Nose=Tilt(-(H.slope+24.)*Side);
            const FVector Edge(Side<0.?H.left:H.right,Y,H.edgeZ);
            auto At=[&](double U,double V,double N)
            { return Edge+Pitch.RotateVector(FVector(-Side*U,V,N)); };
            // The top of the backing board and the membrane used to be
            // coplanar. Keep both behind the exposed timber in the reveal.
            Part(At(Span*.5,Off,-14.6),FVector(Span+2.,Run-2.,22.),0x574438,Pitch);
            // The deck under clay tiles has the tone of the tiles. The dark
            // one showed in every joint, and from above the joints read as a
            // net of scan lines that crawled when the camera moved.
            Part(At(Span*.5,Off,-4.15),FVector(Span+.5,Run,1.8),Roof==Brick?0x94452e:Dark,Pitch);
            if(Close)
            {
                for(int I=0;I<Rows;++I)
                    for(int J=0;J<Cols;++J)
                    {
                        const double V=(J+.5)*Spacing-Width*.5;
                        const double U=(I+.5)*Depth;
                        const double Lift=Rng.FRandRange(-.13f,.12f);
                        const int Batch=(Roof==Brick || CustomRoof)?Rng.RandRange(0,39):0;
                        // No roof ages evenly, but the drift is slight and turns
                        // within a few tiles. A slow one over the whole slope
                        // gathered the darker and the bleached batches into
                        // square patches. Two thirds of the tiles are the common red.
                        const double Drift=std::sin(I*1.93+J*.81+Y*.011)+std::sin(J*1.37-I*1.09+1.7);
                        const int Aged=Batch+int(Drift*1.6);
                        const int Tone=CustomRoof?solar::exterior::tint(Roof,Aged<1?-9:Aged<9?-5:Aged>=35?4:0):Roof!=Brick?Roof:
                            Aged<(I==0?4:1)?0x894834:Aged<9?0x94452e:Aged>=35?0xb05d43:Brick;
                        if(Exterior && Side<0. && Y==0.)
                        {
                            ClayPan(At(U,V,0.),Pitch,Depth,Spacing,Lift,Tone,(I<<16)|J);
                            continue;
                        }
                        // The column on the party line is cut to the part
                        // on this half. A sliver narrower than a roll is left out.
                        const double Low=FMath::Max(V-Spacing*.5,Start);
                        const double Wide=V+Spacing*.5-Low;
                        if(Wide<6.5) continue;
                        const double Mid=Low+Wide*.5;
                        Part(At(U,Mid,-1.98+Lift),FVector(Depth+.46,Wide-.24,2.7),Tone,Pan);
                        // The lower edge and both rolls belong to the same
                        // casting. A bevel replaces the former bright stripe.
                        for(double Offset:{-.425,.075})
                        {
                            const double Ridge=V+Spacing*Offset;
                            if(Ridge-3.2<Low) continue;
                            Beam(At(U-.508*Depth,Ridge,-1.84+Lift),At(U+.5*Depth,Ridge,-3.22+Lift),6.02,Tone,true);
                        }
                        Part(At(U-.493*Depth,Mid,-.43+Lift),FVector(1.35,Wide-.36,.83),Tone,Nose);
                    }
            }
            else
            {
                for(int I=0;I<Rows;++I)
                    Part(At((I+.5)*Depth,Off,-1.6),FVector(Depth-.52,Run,3.),Roof,Pitch);
                for(int J=0;J<Cols*2;++J)
                {
                    const double V=(J+.5)*Spacing*.5-Width*.5;
                    if(V-2.8<Start) continue;
                    Beam(At(0.,V,-1.7),At(Span,V,-1.7),5.1,Roof,true);
                }
            }
            for(double End:{-1.,1.})
            {
                // The first half's verge already closes the party line.
                if(Trim>0. && End<0.) continue;
                // Under the one-piece verge the bargeboard stops below the cap.
                // On a resized neighbour both tops could meet in one plane.
                Part(At(Span*.5,End*Width*.5,Close?-12.:-15.),FVector(Span+4.,3.,Close?24.:18.),Fascia,Pitch);
                Part(At(Span*.5,End*(Width*.5+1.6),-5.),FVector(Span+3.2,1.,3.4),Dark,Pitch);
                if(Close && End!=SharedEnd)
                {
                    // Individual verge pieces wrap over the exposed bargeboard.
                    Part(At(Span*.5,End*(Width*.5+.5),-2.8),FVector(Span+3.,5.6,2.8),Dark,Pitch);
                    for(int I=0;I<Rows;++I)
                    {
                        const int Tone=I%5!=1?Roof:CustomRoof?solar::exterior::tint(Roof,-8):Roof==Brick?0x94452e:Roof;
                        // Alternate courses differ slightly in width. Equal ones
                        // overlapped with their outer faces in one plane.
                        Part(At((I+.5)*Depth,End*(Width*.5+.5),-1.6),FVector(Depth+.9,6.+.4*(I%2),6.1),Tone,Pan);
                    }
                }
                else Part(At(Span*.5,End*(Width*.5+.5),-.7),FVector(Span+2.6,6.,6.),Roof,Pitch);
            }
            // The triangular wall infill terminates inside the roof build-up.
            // From outside the edge profile is continuous at any roof pitch.
            const double BaseZ=H.edgeZ-12.,TopZ=Peak-10.;
            const int Courses=int(std::ceil((TopZ-BaseZ)/9.));
            const double Height=(TopZ-BaseZ)/Courses;
            for(int I=0;I<Courses;++I)
            {
                const double Z=BaseZ+(I+.5)*Height;
                const double Wide=std::min(H.back-H.front,2.*(Peak-Z-Height*.5-7.5)/std::tan(Angle));
                Box(H.ridge(),Y+Side*(H.halfWidth-5.),Z,Wide,10.,Height,Wall);
            }
            if(Boarding)
            {
                // Vertical timber cladding follows the rake beneath the bargeboard.
                // The gable window stands on the eaves line. Boards behind it
                // start above its head, and the base band stops at its frame
                // instead of running through the sill and both jambs.
                const bool Glazed=Peak-H.edgeZ>=150. && Side!=SharedEnd;
                for(int I=-24;I<=24;++I)
                {
                    const double U=I*15.;
                    const double Foot=Glazed && std::abs(U)<46.?116.:0.;
                    const double Tall=Peak-H.edgeZ-21.-(std::abs(U)+7.5)*std::tan(Angle)-Foot;
                    // The back is seated deeper than the window frame's.
                    if(Tall>1.) Box(H.ridge()+U,Y+Side*(H.halfWidth-.06),H.edgeZ+Foot+Tall*.5,
                                   14.5,2.48,Tall,Timber);
                }
                const double Band=H.back-H.front-.8;
                if(Glazed) for(double End:{-1.,1.})
                    Box(H.ridge()+End*(Band*.25+28.25),Y+Side*H.halfWidth,H.edgeZ-2.,Band*.5-56.5,4.,5.,Dark);
                else Box(H.ridge(),Y+Side*H.halfWidth,H.edgeZ-2.,Band,4.,5.,Dark);
            }
            // Eave parts of the second half of a pair start on the party line.
            const double EaveY=Y+Off;
            Box(Edge.X-Side*5.,EaveY,H.edgeZ-17.,12.,Run-3.,18.,Fascia);
            // Shorter than the fascia, whose end faces it shared at all four corners.
            Box(Edge.X-Side*1.5,EaveY,H.edgeZ-24.,5.8,Run-3.8,2.8,Iron);
            const FVector Trough(Edge.X+Side*6.,EaveY,H.edgeZ-13.);
            if(Close)
            {
                // Open half-round gutter, visible from the ladder and roof.
                // Six folded strips share the same zinc batch over the run.
                for(int I=0;I<6;++I)
                {
                    const double Bend=30.*I-75.,A=Bend*solar::rad;
                    const FVector Seat=Trough+FVector(Side*5.94*std::sin(A),0.,-5.94*std::cos(A));
                    Part(Seat,FVector(3.32,Run,.49),Zinc,Tilt(Side*Bend));
                }
                Box(Trough.X+Side*6.02,EaveY,Trough.Z+2.42,.51,Run,5.18,Zinc);
                Box(Trough.X-Side*6.02,EaveY,Trough.Z+2.68,.54,Run-.6,5.72,Iron);
                const FVector Lip=Trough+FVector(Side*6.1,0.,5.14);
                Beam(Lip-FVector(0.,Run*.5,0.),Lip+FVector(0.,Run*.5,0.),1.74,Zinc,true);
                for(double End:{-1.,1.})
                {
                    // One gutter runs over both halves. No stop end on the party line.
                    if(Trim>0. && End<0.) continue;
                    Box(Trough.X,EaveY+End*(Run*.5-.26),Trough.Z+1.24,12.41,.57,8.05,Zinc);
                    Box(Trough.X,EaveY+End*(Run*.5-.26),Trough.Z-3.98,7.67,.57,3.51,Zinc);
                }
                // Return the underside of the overhang to the actual wall.
                const double Reach=Side<0.?H.front-H.left:H.right-H.back;
                if(Reach>11.)
                {
                    Box(Edge.X-Side*(Reach+10.)*.5,EaveY,H.edgeZ-24.65,Reach-10.,Run-5.,2.1,Fascia);
                    Box(Edge.X-Side*(Reach-2.),EaveY,H.edgeZ-25.91,3.25,Run-5.4,.96,Iron);
                }
            }
            else
            {
                Beam(Trough-FVector(0,Run*.5,0),Trough+FVector(0,Run*.5,0),12.8,Zinc,true);
                const FVector Lip=Trough+FVector(Side*5.1,0.,4.7);
                Beam(Lip-FVector(0,Run*.5,0),Lip+FVector(0,Run*.5,0),2.3,Iron,true);
            }
            for(double V=-Width*.5+17.;V<Width*.5;V+=78.)
            {
                // Brackets keep their spacing. Those over the other half's gutter go.
                if(V-3.<Start) continue;
                const FVector Hang(Trough.X,Y+V,Trough.Z);
                if(Close)
                {
                    Box(Edge.X+Side*2.7,Y+V,H.edgeZ-19.72,13.2,2.95,1.05,Iron);
                    Part(Hang+FVector(Side*4.74,0.,-4.76),FVector(6.23,2.95,1.02),Iron,Tilt(Side*45.));
                    Box(Trough.X+Side*6.44,Y+V,Trough.Z+.99,.9,2.95,7.62,Iron);
                }
                else Beam(Hang+FVector(0,-1.6,0),Hang+FVector(0,1.6,0),14.,Iron,true);
            }
            const double DownX=(Side<0.?H.front:H.back)+Side*7.;
            const double DownY=Y+Side*(H.halfWidth-12.);
            const double Z=H.edgeZ-48.;
            if(Close && Exterior)
            {
                // Rolled outlet and swept offset between the overhang and
                // the pipe shoe. Keep both anchors at their original points.
                const FVector Outlet(Trough.X,DownY,Trough.Z-5.5);
                const FVector Below(DownX,DownY,Z);
                const FVector Up=FVector::UpVector;
                Beam(Outlet+Up*.63,Outlet-Up*2.35,12.85,Zinc,true);
                Beam(Outlet-Up*2.,Outlet-Up*5.78,10.66,Zinc,true);
                auto Sweep=[&](double T)
                {
                    return Outlet+Up*(-5.-(Outlet.Z-Below.Z-5.)*T)+
                        FVector((DownX-Outlet.X)*T*T*(3.-2.*T),0.,0.);
                };
                for(int I=0;I<5;++I)
                {
                    const auto A=Sweep(I*.2),C=Sweep((I+1)*.2);
                    const auto Blend=(C-A).GetSafeNormal()*.99;
                    Beam(A-Blend,C+Blend,9.2,Zinc,true);
                }
                Beam(Below-Up*3.23,Below+Up*1.35,10.22,Zinc,true);
                Beam(Below-Up*3.68,Below-Up*2.8,10.38,Iron,true);
            }
            else if(Close)
            {
                // The offset used to start at the outlet and cut through the
                // fascia, its drip and the soffit. It now drops clear of them first.
                const FVector Outlet(Trough.X,DownY,Trough.Z-5.5);
                const FVector Knee(Trough.X,DownY,H.edgeZ-33.);
                Beam(Outlet,Outlet-FVector(0.,0.,5.),11.5,Zinc,true);
                Beam(Outlet-FVector(0.,0.,4.),Knee-FVector(0.,0.,1.5),9.2,Zinc,true);
                Beam(Knee,FVector(DownX,DownY,Z),9.2,Zinc,true);
                Beam(FVector(DownX,DownY,Z-4.1),FVector(DownX,DownY,Z+1.7),10.18,Zinc,true);
            }
            else
            {
                const FVector Knee(Trough.X,DownY,H.edgeZ-33.);
                Beam(FVector(Trough.X,DownY,Trough.Z-3.),Knee-FVector(0.,0.,1.5),9.2,Zinc,true);
                Beam(Knee,FVector(DownX,DownY,Z),9.2,Zinc,true);
            }
            Beam(FVector(DownX,DownY,11.),FVector(DownX,DownY,Z+1.),9.2,Zinc,true);
            for(double K=44.;K<Z;K+=155.)
            {
                Beam(FVector(DownX,DownY,K),FVector(DownX,DownY,K+3.4),10.8,Iron,true);
                if(Close)
                {
                    Box(DownX-Side*5.86,DownY,K+1.7,3.34,2.32,2.06,Iron);
                    Box(DownX,DownY+5.73,K+1.7,2.32,1.62,2.68,Zinc);
                }
            }
            if(Close && Exterior)
            {
                // Rolled rim and shaded bore at the foot of the downpipe.
                const FVector PipeTop(DownX,DownY,12.);
                const FVector Heel(DownX+Side*4.4,DownY,6.45);
                const FVector Mouth(DownX+Side*17.,DownY,4.71);
                const auto Direction=(Mouth-Heel).GetSafeNormal();
                Beam(PipeTop+FVector(0.,0.,1.7),Heel,9.62,Zinc,true);
                Beam(Heel-Direction*1.8,Mouth,9.8,Zinc,true);
                Beam(Mouth-Direction*1.43,Mouth+Direction*.24,10.32,Zinc,true);
                Beam(Mouth+Direction*.18,Mouth+Direction*.46,9.11,Shadow,true);
            }
            else Beam(FVector(DownX,DownY,12.),FVector(DownX+Side*17.,DownY,1.),9.8,Zinc,true);
        }
        for(double V=Start;V<Width*.5;V+=40.)
        {
            Beam(FVector(H.ridge(),Y+V,Peak-3.),FVector(H.ridge(),Y+std::min(V+39.6,Width*.5),Peak-3.),
                 19.,CustomRoof?solar::exterior::tint(Roof,-14):Roof==Brick?0x894834:Roof,true);
            if(Close) Beam(FVector(H.ridge(),Y+V,Peak-3.7),FVector(H.ridge(),Y+V+3.,Peak-3.7),
                           20.4,CustomRoof?solar::exterior::tint(Roof,-8):Roof==Brick?0x94452e:Roof,true);
        }
        for(double Side:{-1.,1.})
        {
            // Fixed gable windows use the same reveal proportions as the ground floor.
            if(Peak-H.edgeZ<150. || Side==SharedEnd) continue;
            Window(H.ridge(),Y+Side*H.halfWidth,H.edgeZ+55.,103.,112.,
                   Side>0.,Boarding || Wall==Klinker,true,Wall==Klinker,Close,Exterior);
        }
    }

    void House(double X,double Y,int Floors,int32 Wall,int32 Roof,bool Main=false,double Extra=0.,int SharedEnd=0,
               const solar::Home* Actual=nullptr,FExterior* Exterior=nullptr)
    {
        using namespace solarpaint;
        const double Slope=Main?35.:Wall==Klinker?38.:Floors==1?41.:29.;
        const solar::Home Frame=Actual?*Actual:solar::Home{X-375.,X+375.,485.,X-411.,X+411.,284.*Floors+Extra,Slope};
        const double H=Frame.edgeZ,Depth=Frame.back-Frame.front,Width=Frame.halfWidth*2.;
        const double Mid=(Frame.front+Frame.back)*.5;
        const bool Reverse=!Actual && X<-1720.;
        if(!Exterior || !Joinery) Box(Mid,Y,(H-12.)*.5,Depth,Width,H-12.,Wall);
        if(Main && (!Exterior || !Joinery))
        {
            Box(Mid,Y,16.,Depth+4.,Width+4.,32.,0x8c9493);
            Box(Mid,Y,32.9,Depth+2.7,Width+2.7,1.85,0x6a6b69);
            Box(Mid,Y,34.9,Depth+3.85,Width+3.85,2.2,0x92979a);
        }
        else if(!Main)
        {
            Box(Mid,Y,18.,Depth+4.,Width+4.,36.,0x8c9493);
            Box(Mid,Y,-.94,Depth+92.,Width+66.,1.44,0xa59f93);
        }
        const bool Traditional=!Main && Wall!=Klinker && Roof==Brick;
        const bool Pale=Wall==Klinker || Traditional;
        SideRooms(Frame,Y,Floors,Pale,SharedEnd,Main,Exterior);
        const double Front=Reverse?Frame.back:Frame.front;
        const double Rear=Reverse?Frame.front:Frame.back;
        // The working façade must share its opening centres with Build::openings.
        // The shell grows at the sides and rear, never at the cable anchors.
        constexpr double Bay=solar::Home::baySpacing;
        const double S=Reverse?1.:-1.;
        const int DoorTone=Wall==Klinker?Dark:Traditional?Shutter:Floors==1?0xa5734c:Timber;
        const int Address=(Main?14:24)+int(std::round(Y/890.))*2+(Reverse?1:0);
        // A soldier course over each opening, with pale vertical mortar joints.
        // Underside of the boarded eaves on the close houses, less a joint.
        // The other half of a pair keeps its window heads and lintels below it
        // when the house is built lower. The player's own openings stay put.
        const double Soffit=Main?H-27.5:1e9;
        const double Head=Exterior?1e9:Soffit-82.;
        auto Lintel=[&](double V,double Z,double Wide)
        {
            const double Top=std::min(Z+8.,Soffit),Tall=Top-(Z-8.);
            if(Tall<5.) return;
            const double Mid=Top-Tall*.5;
            Box(Front+S*1.1,V,Mid,3.,Wide,Tall,Klinker);
            const int Count=int(Wide/8.);
            for(int I=1;I<Count;++I)
                Box(Front+S*2.8,V+Wide*(double(I)/Count-.5),Mid,.5,.91,Tall-.5,0xa59f93);
        };
        for(int Floor=0;Floor<Floors;++Floor)
            for(int J=-1;J<=1;++J)
            {
                if(!Floor && J==1)
                {
                    Door(Front,Y+Bay,121.,226.,Reverse,DoorTone,std::clamp(Address,10,99),Main,Exterior);
                    if(Wall==Klinker) Lintel(Y+Bay,254.,132.);
                }
                else
                {
                    const double V=Y+J*Bay,Z=std::min(164.+284.*Floor,Head);
                    Window(Front,V,Z,131.,152.,Reverse,Pale,false,Pale || (Main && !Floor),Main,Exterior);
                    if(Wall==Klinker) Lintel(V,Z+90.,151.);
                    else if(Traditional)
                    {
                        for(double Side:{-1.,1.})
                        {
                            const double Leaf=V+Side*104.;
                            Box(Front+S*4.,Leaf,Z,6.,61.,152.,Shutter);
                            Box(Front+S*7.5,Leaf,Z-23.,1.6,50.,91.,0x446255);
                            for(int K=0;K<6;++K)
                                Box(Front+S*7.7,Leaf,Z+31.+K*7.3,1.8,51.,6.1,0x446255);
                            for(double D:{-60.3,60.3}) Box(Front+S*9.,Leaf-Side*12.,Z+D,2.,35.,4.,Dark);
                        }
                    }
                }
                Window(Rear,Y+J*Bay,std::min(164.+284.*Floor,Head),143.,152.,!Reverse,Pale,false,Pale,Main,Exterior);
            }
        Gable(Frame,Y,Wall,Roof,Main,SharedEnd,Exterior);
    }

    #include "SolarNature.inl"
    #include "SolarParkArt.inl"

    void RoofDetail(const solar::Build& B,const solar::Decor& D)
    {
        using namespace solarpaint;
        const auto Base=P(B.surface(D.at));
        const auto Slope=B.inclination(D.at.face);
        const auto Frame=Tilt(Slope);
        const double DepthCm=D.roofLength(),WidthCm=D.roofWidth();
        auto Plate=[&](double X,double Y,double Z,double A,double L,double H,int Color)
        { Part(Base+Frame.RotateVector(FVector(X,Y,Z)),FVector(A,L,H),Color,Frame); };
        if(D.item==solar::Item::Chimney)
        {
            // Only the flashing follows the pitch. The shaft stays vertical
            // and reaches through the roof even at the downhill corner.
            const double Pitch=Slope*solar::rad;
            const double Flash=(DepthCm-2.*FMath::Max(3.,7.*std::abs(std::sin(Pitch))))/std::cos(Pitch);
            const double Dx=DepthCm/102.,Dy=WidthCm/104.;
            Plate(0.,0.,3.,Flash,WidthCm-4.,4.6,Zinc);
            Plate(0.,0.,5.2,Flash-9.*FMath::Min(1.,Dx),WidthCm-4.-9.*FMath::Min(1.,Dy),3.4,Iron);
            const double Top=145.5+D.stackRise(Slope),Bottom=-FMath::Max(47.5,32.*Dx*std::abs(std::tan(Pitch))+5.);
            Part(Base+FVector(0.,0.,(Top+Bottom)*.5),FVector(64.*Dx,73.*Dy,Top-Bottom),Klinker);
            Part(Base+FVector(0.,0.,Top-2.5),FVector(76.*Dx,87.*Dy,8.),0x6a6b69);
            Part(Base+FVector(0.,0.,Top+2.5),FVector(78.*Dx,89.*Dy,3.1),Zinc);
            const double Pipe=25.*FMath::Min(1.,FMath::Min(Dx,Dy));
            for(double Side:{-1.,1.})
            {
                const auto At=Base+FVector(0.,Side*18.*Dy,Top+3.5);
                Beam(At,At+FVector(0,0,18.),Pipe,Dark,true);
                Beam(At+FVector(0,0,18.),At+FVector(0,0,18.3),Pipe*.8,Shadow,true);
            }
            return;
        }
        const double Rise=Slope==0.?22.:7.;
        // Keep the frame slim on larger windows and leave glass at 30 cm.
        const double XInset=FMath::Min(1.,DepthCm/70.),YInset=FMath::Min(1.,WidthCm/68.);
        Plate(0.,0.,3.,DepthCm-3.*XInset,WidthCm-YInset,4.4,Zinc);
        Plate(0.,0.,(Rise+6.)*.5,DepthCm-17.*XInset,WidthCm-16.*YInset,Rise+3.,Iron);
        Plate(0.,0.,Rise+5.,DepthCm-23.*XInset,WidthCm-22.*YInset,5.,Dark);
        Plate(0.,0.,Rise+7.61,DepthCm-35.*XInset,WidthCm-34.*YInset,.26,0x405766);
        for(double Side:{-1.,1.})
        {
            Plate(0.,Side*(WidthCm*.5-11.*YInset),Rise+4.,DepthCm-22.*XInset,3.*YInset,7.,Slate);
            Plate(Side*(DepthCm*.5-14.*XInset),0.,Rise+7.4,3.*XInset,WidthCm-25.*YInset,2.,Slate);
        }
        const double FlashX=(Slope<0.?-1.:1.)*(DepthCm*.5-9.*XInset);
        Plate(FlashX,0.,Rise+4.,6.*XInset,WidthCm-11.*YInset,8.,Zinc);
        Plate(-FlashX,0.,Rise+2.,4.*XInset,WidthCm-12.*YInset,5.,Iron);
    }

    #include "SolarEnvironmentArt.inl"
    // One apartment's projecting terrace. The pickable area, rail hooks,
    // outdoor socket positions and cutaway all use this same front edge.
    void ApartmentBalcony(const solar::Build& B,bool Interior)
    {
        using namespace solarpaint;
        const double Front=B.balconyFront(),Wall=B.house().front,Depth=Wall-Front;
        const double Side=B.limits(solar::Face::Terrace).side,Deck=B.balconyDeck();
        Box(Front+Depth*.5,0.,Deck-16.,Depth,2.*Side,28.,0xbab9b1);
        Box(Front+.5,0.,Deck-15.,3.,2.*Side+2.,21.,Zinc);
        const int Slats=FMath::Max(1,FMath::RoundToInt(Depth/15.));
        const double Step=Depth/Slats;
        for(int I=0;I<Slats;++I)
            Box(Front+Step*(I+.5),0.,Deck-1.,Step-.64,2.*Side-2.,2.,I%4?0xb58a60:0xa5734c);
        Rail(FVector(Front,-Side,Deck),FVector(Front,Side,Deck),126.1,Iron,25);
        for(double S:{-1.,1.}){
            const FVector Outer(Front,S*Side,Deck);
            if(B.retroBalcony())
            {
                // Return around the existing window box. Each corner shares
                // one post so its faces are not painted twice.
                const double Turn=Wall-B.railReturnDepth,Inner=S*(Side-B.railInset);
                const FVector Bend(Turn,S*Side,Deck),Back(Turn,Inner,Deck);
                Rail(Outer,Bend,115.,Iron,8,true);
                Rail(Bend,Back,115.,Iron,2,true);
                // Allow for the deepest storey band (8 cm of oak) and
                // the 2.2 cm half-width of the final upright.
                Rail(Back,FVector(Wall-11.,Inner,Deck),115.,Iron,3,true);
            }
            else Rail(Outer,FVector(Wall-2.2,S*Side,Deck),115.,Iron,11,true);
            Box(Front+Depth*.5,S*Side,Deck-16.,Depth,2.1,22.,Zinc);
            const double Y=S*(Side-B.braceInset);
            Box(Front+Depth*.5,Y,Deck-34.,Depth,11.,8.,Iron);
            Beam({Wall-4.,Y,Deck-106.},{Front+Depth*.37,Y,Deck-37.},8.,Iron);
            Box(Wall-2.,Y,Deck-69.,4.,14.,85.,Iron);
        }
        if(Interior){
            // A shallow cutaway threshold joins the actual interior floor.
            const auto Door=P(B.surface({solar::Face::OG,Wall+45.,0.}));
            Box(Wall+22.5,0.,Door.Z-4.,45.,192.,8.,Timber);
            Box(Wall,0.,Deck+.3,4.,191.,1.4,Zinc);
        }
    }

    void Setting(const solar::Build& B)
    {
        using namespace solarpaint;
        if(B.park()) { ParkGround(); return; }
        Landscape(B);
        const auto Home=B.house();
        FExterior Exterior(B.design);
        const int Facade=Exterior.Paint(B.balcony()?0xe9ded2:B.roof() || B.wall()?0xe6dfd0:0xefe6d4);
        const double ShellWidth=2.*Home.halfWidth,ShellDepth=Home.back-Home.front,ShellX=(Home.front+Home.back)*.5,Twin=B.twinY();
        FWallJoinery Openings;
        Openings.Height=Home.edgeZ-(B.roof() && !B.tile()?20.:12.);
        Joinery=&Openings;
        PartyGap=Twin-ShellWidth;
        if(B.roof())
        {
            const double Height=Openings.Height;
            const double Delta=Home.edgeZ-330.;
            SideRooms(Home,0.,B.upperFloor()?2:1,false,B.homeStyle==2?1:0,true,&Exterior);
            if(B.homeStyle==2)
            {
                const double Mid=(Home.front+Home.back)*.5;
                Box(Mid,Twin,Height*.5,ShellDepth,ShellWidth,Height,0xd8c6b0);
                Box(Mid,Twin,17.,ShellDepth+2.,ShellWidth+3.,34.,0x92979a);
                SideRooms(Home,Twin,2,true,-1);
                if(B.tile()) Gable(Home,Twin,0xd8c6b0,Brick,true,-1);
                // The second flat roof starts at the first one's upstand instead of running through it.
                else Box(Mid,Twin+13.,Height+10.,Home.right,ShellWidth-6.,25.,0x969493);
                for(int I=0;I<Home.frontWindows();++I) for(double Z:{154.,438.})
                    Window(Home.front,Twin+Home.frontBay(I),Z,147.,164.,false,true,false,true);
                Door(Home.front,Twin+Home.doorY(),145.,240.,false,Shutter,16);
            }
            RoofWindows(B,Home,ShellWidth,Exterior);
            for(double Y:{Home.rearBay(),-77.,246.}) Window(Home.back,Y,162.,Y>0.?188.:147.,163.,true,false,false,false,true,&Exterior);
            Door(Home.front,Home.doorY(),145.,240.,false,Timber,14,true,&Exterior);
            Box(7.,0.,-.9,16.,1314.,2.,0x92979a);
            // Pull the private apron back with the fence. Two courses of
            // stone still join the front door to the public crossing.
            const double Apron=B.gardenCut()?B.gardenEdge():-733.5;
            Box((Apron+1.5)*.5,0.,-.64,1.5-Apron,1315.,.97,0x6a6b69);
            const int DoorColumn=int((Home.doorY()+620.5)/73.);
            FRandomStream Slabs(8014);
            for(int I=0;I<12;++I)
                for(int J=0;J<18;++J)
                {
                    const int Tone=Slabs.RandRange(0,8);
                    const double End=-.85-61.*I;
                    const double Run=J==DoorColumn || J==DoorColumn+1?60.3:FMath::Min(60.3,End-Apron);
                    if(Run<1.) continue;
                    Box(End-Run*.5,-620.5+73.*J,-.9,Run,72.3,2.,
                        J==0 || J==17 || I==11?0x8c9493:Tone<2?0xa2a4a4:Tone<6?0xaba9a4:0xb9b4a9);
                }
            if(B.tile())
            {
                Gable(Home,0.,Facade,Brick,true,B.homeStyle==2?1:0,&Exterior);
                if(!B.large() && !B.emptyLot) RoofDetail(B,{solar::Item::Chimney,{solar::Face::Roof,494.,524.}});
            }
            else
            {
                const double Ridge=B.roofRun();
                Box((Ridge-5.)*.5,0.,317.+Delta,Ridge+5.,ShellWidth+40.,24.,0x92979a);
                const int Strips=FMath::Max(1,FMath::RoundToInt((Ridge+5.)/82.));
                const double StripWidth=(Ridge+5.)/Strips;
                for(int I=0;I<Strips;++I)
                {
                    const int Tone=B.design.roof?solar::exterior::tint(solar::exterior::roof(B.design.roof),I%3?2:-3):
                        I%3?0xafaead:0xa2a4a4;
                    Box(-5.+StripWidth*(I+.5),0.,329.+Delta,StripWidth-1.,ShellWidth+36.,2.,Tone);
                }
                for(double Y:{-Home.halfWidth-12.,Home.halfWidth+12.})
                {
                    Box((Ridge-5.)*.5,Y,338.+Delta,Ridge+5.,16.,27.,0x92979a);
                    Box((Ridge-5.)*.5,Y,352.+Delta,Ridge+10.,20.,2.8,Zinc);
                    Beam(FVector(7.,Y,8.),FVector(7.,Y,318.+Delta),10.,Zinc,true);
                }
                Beam(FVector(1.,-Home.halfWidth-24.,317.+Delta),FVector(1.,Home.halfWidth+24.,317.+Delta),13.,Iron,true);
                if(!B.large() && !B.emptyLot)
                {
                    Box(926,237,387.+Delta,75,83,114,Alloy);
                    Box(926,237,452.+Delta,94,105,19,Dark);
                    Box(860,-284,348.+Delta,216,157,36,Dark);
                    Box(860,-284,368.+Delta,201,140,6,0x405766);
                }
            }
        }
        else if(B.balcony())
        {
            const double Delta=B.extra();
            SideRooms(Home,0.,3,false,0,true,&Exterior);
            for(double Y:{-305.,0.,305.})
            {
                Window(Home.front,Y,456.+Delta,190.,249.,false,false,false,false,true,&Exterior);
                Window(Home.front,Y,163.,163.,190.,false,false,false,false,true,&Exterior);
                Window(Home.front,Y,741.+Delta,152.,160.,false,false,false,false,true,&Exterior);
                for(int L=0;L<3;++L) Window(Home.back,Y,162.+L*284.,153.,158.,true,false,false,false,true,&Exterior);
            }
            Gable(Home,0.,Facade,Slate,true,0,&Exterior);
            ApartmentBalcony(B,false);
            // Narrow window guards for the neighbours' full-height windows.
            for(double Y:{-305.,305.}){
                const double X=Home.front-14.,Z=B.platform();
                Rail({X,Y-96.,Z},{X,Y+96.,Z},106.,Iron,13);
                for(double S:{-1.,1.})for(double H:{10.,106.})
                    Beam({X,Y+S*96.,Z+H},{Home.front,Y+S*96.,Z+H},4.,Iron);
            }
        }
        else
        {
            if(B.wall())
            {
                SideRooms(Home,0.,2,false,0,true,&Exterior);
                for(double Y:{-366.,-99.,224.})
                    for(int L=0;L<2;++L) Window(Home.back,Y,160.+L*284.,149.,157.,true,false,false,false,true,&Exterior);
                for(double Y:{-420.,-143.,132.,404.}) Window(Home.front,Y,460.,141.,165.,false,false,false,false,true,&Exterior);
                Gable(Home,0.,Facade,Brick,true,0,&Exterior);
            }
            else
            {
                if(B.fence())
                {
                    Rail(FVector(345.,-668.,0.),FVector(345.,668.,0.),171.,Iron,47);
                    for(int J=1;J<10;++J) Box(342.,0.,J*17.,2.,1337.,2.3,Iron);
                }
                House(ShellX,0.,2,Facade,Slate,true,B.extra(),B.homeStyle==2?1:0,&Home,&Exterior);
                if(B.homeStyle==2)
                {
                    House(ShellX,Twin,2,Klinker,Slate,true,B.extra(),-1,&Home);
                    // The pier between the two doors stops under the eaves. Its face is in the fascia's plane.
                    Box(Home.front-16.,Twin*.5,(541.4+B.extra())*.5,42.,22.,541.4+B.extra(),0xaaa79c);
                }
            }
            for(int X=0;X<11;++X) Box(661.-92.*X,-542.,-.9,82.,84.,2.,0xb8b8b2);
        }
        WallReturns(Home,Facade);
        FinishJoinery(B,Home);
        Joinery=nullptr;
        ExteriorDetails(B,Exterior);
    }

    // Installation redraws when a stand or manual cable pin moves. The
    // static yard does not, so draw only the available beds on this layer.
    void GardenBeds(const solar::Build& B)
    {
        using namespace solarpaint;
        using namespace solar::planter;
        if(!B.hasPlanters()) return;
        for(double Y:rows) if(B.showPlanter(Y))
        {
            Box(x,Y,24.,2.*halfX,2.*halfY,48.,Timber);
            Box(x,Y,49.,147.,209.,5.,0x60432d);
            for(int J=0;J<18;++J)
            {
                const FVector Stem(x-43.+42.*(J%3),Y-79.+28.*(J/3),52.);
                Branch(Stem,Stem+FVector((J%2?7.:-9.),5.,32.),FVector::RightVector,29.,J%2?LeafA:LeafB);
            }
        }
    }

    #include "SolarInside.inl"
    // Apply after the dynamic material has been assigned, including on the
    // first frame of an isolated capture or on resuming a saved delivery.
    void ApplyOperatorPose(UInstancedStaticMeshComponent* Component) const
    {
        if(auto* Material=Cast<UMaterialInstanceDynamic>(Component->GetMaterial(0)))
        {
            Material->SetVectorParameterValue(TEXT("OperatorPose0"),OperatorPose0);
            Material->SetVectorParameterValue(TEXT("OperatorPose1"),OperatorPose1);
            Material->SetVectorParameterValue(TEXT("OperatorNeck"),OperatorNeck);
        }
    }

    // In the same order as MakePortrait.py's baked MetaHuman joint poses.
    // All times are on the freight clock. Repeated renders of a single
    // simulation tick therefore hold the expression, eyes and jaw still.
    void OperatorExpression(const FVector& Head,const FQuat& Face,double T,double Ahead,double Check,
                            double SettleYaw=0.,double Dip=0.)
    {
        const double Seconds=T*solar::freightSeconds;
        auto Pulse=[T](double A,double B,double C,double D){
            return solartruck::Blend(A,B,T)*(1.-solartruck::Blend(C,D,T));
        };
        double Blink=0.;
        for(double Start:{6.83,10.48,12.88,15.46,18.79,22.69,24.88})
        {
            const double D=Seconds-Start;
            if(D>=0. && D<.253)
                Blink=solartruck::Blend(.0,.087,D)*(1.-solartruck::Blend(.12,.253,D));
        }
        const double Closed=FMath::Max(0.,2.*Blink-1.);
        const double Half=2.*(Blink-Closed);
        const double Load=Pulse(.291,.314,.332,.367)+Pulse(.624,.646,.664,.697)+
            Pulse(.908,.937,.957,.978);
        const double Acknowledge=.57*Pulse(.403,.431,.445,.476)+.89*Pulse(.592,.621,.633,.662);
        const double Effort=FMath::Clamp(.14+.72*Load+.14*Check-.21*Acknowledge,0.,1.);
        const double Exhale=.22*Pulse(.351,.382,.398,.42)+.63*Pulse(.473,.5,.525,.551)+
            .38*Pulse(.575,.603,.613,.637)+.54*Pulse(.674,.704,.73,.752)+
            .44*Pulse(.821,.849,.881,.913)+.73*Pulse(.956,.982,.993,1.);
        const double Breath=(.08+.063*FMath::Sin(Seconds*1.79+.44)+Exhale)*(1.-.86*Load);
        const double Attention=(.55*Pulse(.369,.399,.417,.444)+.82*Pulse(.567,.599,.617,.646)+
            .41*Pulse(.76,.797,.835,.865))*(1.-Blink);
        const double Down=.43*Pulse(.28,.306,.344,.371)+.71*Pulse(.48,.507,.549,.585)+
            .35*Pulse(.705,.722,.731,.756)+.83*Pulse(.897,.922,.968,.988);
        // The eyes lead the turn and settle back into fixation before the
        // shoulders finish following. Local +Y is the neutral gaze axis.
        const double Lead=.84*Pulse(.348,.357,.372,.407)+.83*Pulse(.549,.561,.573,.604)-
            .8*Pulse(.732,.744,.769,.803);
        const double Shift=Lead+.52*Pulse(.606,.61,.628,.647)-.41*Pulse(.838,.844,.857,.878)+
            .14*(Ahead-Check)-.16*Pulse(.418,.424,.435,.451)+.083*Pulse(.451,.456,.471,.479);
        // Counter the short head overshoot on a fixation. The lids follow
        // the eye direction. A nod should not drag both pupils to the floor.
        const double Side=FMath::Clamp(Shift+.67*SettleYaw/.313,-1.,1.);
        const double LowerLids=FMath::Clamp(Down+.66*Dip/.255,0.,1.);
        const double Open=1.-Blink;
        OperatorPose0=FLinearColor(float(Half),float(Closed),float(Effort*(.31+.69*Open)),float(Breath));
        OperatorPose1=FLinearColor(float(Acknowledge),float(Attention),float(LowerLids*Open),float(-Side*Open));

        const double Yaw=-.313*Side;
        const double Tilt=-.096-.255*Down+.047*Attention+.035*Blink-.66*Dip;
        // Independent, converging eyes rotate around the actual fitted joint
        // centres, including the small left/right asymmetry of the face.
        const FVector Pivots[]={{-3.209770,7.841051,.599427},{3.229744,7.814041,.595274}};
        for(int I=0;I<2;++I)
        {
            const double Converge=(I==0?-1.:1.)*(.012+.019*Down);
            const FQuat Eye=FQuat(FVector::UpVector,Yaw+Converge)*FQuat(FVector::ForwardVector,Tilt);
            Model(103+I,Head+Face.RotateVector(Pivots[I]),Face*Eye);
        }
    }

    // A blink closes faster than it opens. The gaze moves ahead of a
    // shoulder check, and drops to the brake when lowering the platform.
    void Gaze(const FVector& Head,const FQuat& Face,double T,double Ahead,double Check)
    {
        const double Seconds=T*solar::freightSeconds;
        auto BeamEase=[](double A,double B,double V){
            const double U=FMath::Clamp((V-A)/(B-A),0.,1.);return U*U*(3.-2.*U);
        };
        double Blink=0.;
        for(double Start:{6.83,10.48,14.61,18.79,22.69,24.88})
        {
            const double D=Seconds-Start;
            if(D>=0. && D<.281)
                Blink=BeamEase(.0,.093,D)*(1.-BeamEase(.128,.281,D));
        }
        const double Scan=Ahead-Check+.91*(BeamEase(.394,.413,T)-BeamEase(.420,.461,T))
                                       -.93*(BeamEase(.823,.843,T)-BeamEase(.856,.88,T));
        const int Look=Scan>.66?55:Scan>.25?54:Scan<-.66?52:Scan<-.25?53:
            ((T>.321 && T<.377)||(T>.505 && T<.602)||T>.941)?56:46;
        if(!Model(Look,Head,Face)) Model(46,Head,Face);
        const int Cover=FMath::RoundToInt(5.*Blink);
        if(Cover>0) Model(46+Cover,Head,Face);
    }

    #include "SolarFreight.inl"
    #include "SolarAccess.inl"
    #include "SolarHandwork.inl"
    void Worksite(const solar::Build& B)
    {
        using namespace solarpaint;
        if(B.roof())
        {
            // Twin-mast lift and the adjacent operator marker.
            for(double Y:{B.liftSide()-36.,B.liftSide()+36.})
            {
                Box(-60,Y,(B.platform()+204.)*.5,7,8,B.platform()+204.,Gold);
                Box(-60,Y,8,91,16,14,Dark);
            }
            for(int I=0;I<15+(B.platform()-330.)/35.;++I) Box(-62.,B.liftSide(),25.+35.*I,6,80,5,Iron);
            Box(38.,B.liftSide()-36.,B.platform()+53.,6.,6.,106.,Iron);
            Box(38.,B.liftSide()-36.,B.platform()+103.,19.,14.,21.,Gold);
            Box(48.,B.liftSide()-36.,B.platform()+103.,3.,7.,9.,Dark);
            Box(-323,-436,28,66,73,55,Dark);
            Box(-323,-436,56,70,78,10,Gold);
            Box(-323,-436,64,14,44,7,Iron);
            Box(-323,-403,24,6,12,15,Alloy);
        }
        else
        {
            const auto Pallet=P(B.liftPos(1.));
            Part(Pallet-FVector(0,0,84.),FVector(209.,95.,15.),Timber);
            for(double X:{-69.,69.}) Part(Pallet+FVector(X,17.,-23.),FVector(7,8,133),Iron);
        }
    }

    static FQuat PoseOf(const solar::Build& B,int I)
    {
        return FRotator(B.panelTilt(I),B.angle(I),0.).Quaternion();
    }
    void Strip(FVector A,FVector B,FVector Across,double W,double T,int Rgb)
    {
        if((B-A).Size()<.001) return;
        Part((A+B)*.5,FVector((B-A).Size(),W,T),Rgb,FRotationMatrix::MakeFromXY(B-A,Across).ToQuat());
    }
    void Hex(FVector Top,FVector Axis,int Rgb,double Scale=1.,double Turn=0.)
    {
        using namespace solarpaint;
        const FQuat R=FQuat(Axis,Turn*solar::rad)*FQuat::FindBetweenNormals(FVector::UpVector,Axis.GetSafeNormal());
        Part(Top-Axis*(.65*Scale),FVector(1.81,1.81,.15)*Scale,Iron,R,1);
        for(int I=0;I<3;++I)
            Part(Top-Axis*(.295*Scale),FVector(1.28,.74,.59)*Scale,Rgb,
                 R*FRotator(0.,60.*I,0.).Quaternion());
        for(int I=0;I<3;++I)
            Part(Top+Axis*.012,FVector(.71,.41,.027)*Scale,Shadow,R*FRotator(0.,60.*I,0.).Quaternion());
    }
    void Module(const solar::Build& B,int I)
    {
        Panel(B,solarpaint::P(B.center(I)),PoseOf(B,I),I,true);
    }
    static int PVJacket(int Pole) { return Pole>0?0xa03223:solarpaint::Rubber; }
    static FVector PVSpread(const solar::Build& B,int I)
    {
        const int Channel=solar::routing::channel(B,B.lines[I].port);
        return solar::routing::solix(B) || B.branchCount(Channel)>1?YOffset(1):HMSPair(1);
    }

    void Panel(const solar::Build& B,FVector Center,FQuat Rot,int I=0,bool Routed=false)
    {
        using namespace solarpaint;
        const bool Flexible=B.flex();
        const double H=B.panelHeight(I), W=B.panelWidth(I), Depth=Flexible?.25:3.;
        auto At=[&](double X,double Y,double Z){return Center+Rot.RotateVector(FVector(X,Y,Z));};
        auto Plate=[&](double X,double Y,double Z,double A,double L,double D,int32 R)
        {
            Part(At(X,Y,Z),FVector(A,L,D),R,Rot);
        };
        // Full laminate below its lip. No hole, fastener or texture decal on the active area.
        // Every pixel of the front shows exactly one surface. The backing lies
        // a few millimetres below the cell tops instead of 0.6 mm, and nothing
        // is laid on top of the cells: layers that close fought for the depth
        // buffer from a few metres away and flickered in the long shots.
        const double Face=Flexible?.065:1.28;
        const double Front=Face+.0575,Deep=Flexible?.13:.33,Sheet=Flexible?.11:.14;
        Plate(0,0,Front-Deep-Sheet*.5,H-.35,W-.35,Sheet,Encapsulant);
        // The flexible panel uses six cells along the long axis and ten along the short one.
        const bool Portrait=B.portrait(I);
        const int LongCells=Flexible?6:18, ShortCells=Flexible?10:6;
        const int Rows=Portrait?LongCells:ShortCells, Cols=Portrait?ShortCells:LongCells;
        const double Border=Flexible?2.45:1.45;
        const double DH=(H-2.*Border)/Rows,DW=(W-2.*Border)/Cols;
        {
            // Jolywood shows its 108 half cells; AIKO and Ulica are all-black
            // laminates without a visible cell joint and get one sheet. Seen
            // in the engine: pale dots scattered over the glass in the live
            // view. They sat on the side walls of the wafers, which carried
            // the emitted sky return at a grazing angle; that return is now
            // off for every cell tone.
            const int Tone=Flexible?0x101a22:B.panel==1?CellDeep:Cell;
            if(!Flexible && B.panel!=0) Plate(0.,0.,Front-Deep*.5,Rows*DH,Cols*DW,Deep,Tone);
            else
                for(int R=0;R<Rows;++R)
                    for(int C=0;C<Cols;++C)
                    {
                        const double U=(R+.5-Rows*.5)*DH,V=(C+.5-Cols*.5)*DW;
                        const double Gap=Flexible?.16:.069;
                        Plate(U,V,Front-Deep*.5,DH-Gap,DW-Gap,Deep,Tone);
                    }
        }
        // Dark encapsulant between cells. No bright centre ribbon or silver
        // overlay on the front of any module. The 0.14 mm print lines that
        // used to lie 0.03 mm above the cells are gone: they were far below
        // a pixel and only produced sparkle.
        for(double S:{-1.,1.})
        {
            if(Flexible)
            {
                Plate(S*(H*.5-1.09),0.,0.,2.18,W,.25,Rubber);
                Plate(0.,S*(W*.5-1.09),0.,H-4.36,2.18,.25,Rubber);
                continue;
            }
            // Anodized extrusion with a narrow upper lip, a gasket and a wider return flange.
            Plate(S*(H*.5-.19),0.,0.,.38,W,Depth,PanelLip);
            Plate(0.,S*(W*.5-.19),0.,H-.76,.38,Depth,PanelLip);
            Plate(S*(H*.5-.56),0.,1.43,1.12,W,.14,PanelLip);
            Plate(0.,S*(W*.5-.56),1.43,H-2.24,1.12,.14,PanelLip);
            Plate(S*(H*.5-1.17),0.,Face+.046,.11,W-2.38,.13,Rubber);
            Plate(0.,S*(W*.5-1.17),Face+.046,H-2.38,.11,.13,Rubber);
            const double Lip=B.flange();
            Plate(S*(H*.5-.5*Lip),0.,-1.39,Lip,W,.22,Graphite);
            Plate(0.,S*(W*.5-.5*Lip),-1.39,H-2.*Lip,Lip,.22,Graphite);
        }
        if(!Flexible)
        {
            // Backsheet in the cell tone range: the gaps between cells are
            // far below a pixel from most cameras, and a lighter sheet
            // behind them shimmered as dots at the cell corners.
            Plate(0,0,Face-.43,H-1.2,W-1.2,.27,CellDeep);
            // The split boxes on a 6 x 18 half-cell laminate are on the
            // central seam, two cell columns apart across the short side.
            // Express the harness in laminate space, not in roof axes.
            auto Local=[&](double X,double Y,double Z){
                return Portrait?At(Y,-X,Z):At(X,Y,Z);
            };
            const double Pitch=(Portrait?W:H)/3.;
            const bool Optimizer=Routed && B.optimized(I);
            FVector Factory[2];
            for(double S:{-1.,0.,1.})
            {
                const double T=S*Pitch;
                auto Lid=[&](double U,double V,double Z,double A,double L,double D,int32 Tone)
                {
                    if(Portrait) Plate(V,-T-U,Z,L,A,D,Tone);
                    else Plate(T+U,V,Z,A,L,D,Tone);
                };
                Lid(0,0,-.015,7.6,3.,1.47,Dark);
                Lid(0,0,-.85,7.1,2.7,.21,Rubber);
                Lid(-1.6,0,-.996,2.65,1.66,.08,White);
                for(int N=0;N<3;++N) Lid(1.9,(N-1)*.65,-1.,1.24,.24,.09,Iron);
                if(S==0.)continue;
                auto Tail=[&](double X,double Y,double Z){return Local(S*X,S*Y,Z);};
                auto Last=Tail(Pitch+3.6,0.,-.16);
                auto Feed=[&](double X,double Y,double Z,double D,int32 Tone)
                {
                    const auto End=Tail(X,Y,Z);
                    Beam(Last,End,D,D<1.?PVJacket(S>0.?1:-1):Tone,true);
                    Last=End;
                };
                Feed(Pitch+5.4,0.,-.16,1.26,Rubber);
                Feed(46.8,0.,-.16,.64,Rubber);
                Feed(49.1,1.2,-.25,.64,Rubber);
                Feed(50.1,3.5,-.35,.64,Rubber);
                Feed(49.1,5.9,-.4,.64,Rubber);
                Feed(46.8,7.,-.4,.64,Rubber);
                if(Optimizer){
                    Factory[S>0.?1:0]=Last;
                    continue;
                }
                // Folded factory tails stay within the 30 mm transport
                // frame. Only fitted modules feed the paid cable route.
                const double Z=Routed?-1.35:solar::connector::rearAxis;
                Feed(solar::connector::rigidStart,7.,Z,.64,Rubber);
                Last=PanelMC4(Last,Tail(0.,0.,0.)-Tail(1.,0.,0.),Tail(0.,1.,0.)-Tail(0.,0.,0.),S>0.,Routed);
                if(Routed)
                {
                    Feed(18.,5.,-1.85,.64,Rubber);
                    Feed(9.,2.,-2.1,.64,Rubber);
                    Feed(4.,1.,-3.1,.64,Rubber);
                    Beam(Last,P(B.wireStart(I))+PVSpread(B,I)*S,.64,PVJacket(S>0.?1:-1),true);
                }
            }
            if(Optimizer)
            {
                #include "SolarTigo.inl"
            }
        }
        else
        {
            // RFMM10NH6 top strip rotates with the laminate.
            const double Band=(Portrait?W:H)*.5-3.7;
            for(double S:{-1.,0.,1.})
            {
                if(Portrait) Plate(S*36.3,-Band,1.08,6.,1.9,1.8,Dark);
                else Plate(Band,S*36.3,1.08,1.9,6.,1.8,Dark);
            }
            for(double S:{-1.,1.})
            {
                auto Point=[&](double X,double D){
                    return Portrait?At(S*X,D-Band,solar::connector::flexAxis):At(Band-D,S*X,solar::connector::flexAxis);
                };
                FVector Prev=Point(39.3,0.);
                for(FVector2D P:{FVector2D(48.6,0.),FVector2D(51.8,1.1),FVector2D(52.3,3.6),
                                  FVector2D(51.2,5.3),FVector2D(47.,5.7),FVector2D(solar::connector::flexStart,5.7)})
                {
                    const FVector Next=Point(P.X,P.Y);
                    Beam(Prev,Next,.6,PVJacket(S>0.?1:-1),true);
                    Prev=Next;
                }
                Prev=PanelMC4(Prev,Point(0.,0.)-Point(1.,0.),Point(0.,1.)-Point(0.,0.),S>0.,Routed);
                if(Routed)
                {
                    // The factory plugs face the street. Route each mating
                    // lead over the rim between straps, never through the foil.
                    auto Guide=[&](double X,double D,double N)
                    {
                        const auto Next=Portrait?At(S*X,D-Band,N):At(Band-D,S*X,N);
                        Beam(Prev,Next,.64,PVJacket(S>0.?1:-1),true);
                        Prev=Next;
                    };
                    Guide(12.8,5.7,solar::connector::flexAxis); Guide(10.9,4.1,1.08);
                    Guide(10.5,.5,1.7); Guide(10.5,-3.7,2.1);
                    Guide(10.5,-5.8,1.5); Guide(10.5,-6.4,.4);
                    Guide(10.5,-5.8,-.6); Guide(10.5,-3.7,-.9);
                    Guide(10.5,2.3,-.9); Guide(9.,Band-24.,-.9);
                    Guide(1.7,Band-4.,-.9);
                    Beam(Prev,P(B.wireStart(I))+PVSpread(B,I)*S,.64,PVJacket(S>0.?1:-1),true);
                }
            }
            const int32 Ties=B.panelSite(I)==solar::Site::Fence ? 12 : 0;
            for(int J=0;J<Ties;++J)
            {
                const auto A=B.fixed(I,J,solar::Step::Clamp);
                const auto Shift=A.pos-B.center(I);
                const double U=Shift.dot(B.upAxis(I))-A.row*2.;
                const double V=Shift.dot(B.sideAxis(I))-A.side*2.;
                Plate(U,V,.14,A.row?.93:3.24,A.row?3.24:.93,.04,Iron);
                Plate(U,V,.17,A.row?.61:2.86,A.row?2.86:.61,.037,Shadow);
            }
        }
    }

    void Stone(FVector Center,FQuat Facing=FQuat::Identity)
    {
        Part(Center,FVector(27.5,23.,7.4),0x6a6b69,Facing);
        Part(Center+FVector(0,0,3.85),FVector(26.65,22.15,.42),0x6a6b69,Facing);
    }

    // The J hooks, upright channels and telescopic stays form a single
    // assembly on the rear of the panel. Only the short rails and their
    // counterplates stay at the handrail while the panel is being lifted.
    void BalconyBack(const solar::Build& B,int I,FVector Center,FQuat Rot,int Side,bool Hook,bool Arm)
    {
        using namespace solarpaint;
        if(!Hook && !Arm)return;
        const auto Delta=Rot*PoseOf(B,I).Inverse();
        auto Map=[&](solar::V A){return Center+Delta.RotateVector(P(A)-P(B.center(I)));};
        const auto Along=Rot.RotateVector(FVector::ForwardVector);
        const auto Across=Rot.RotateVector(FVector::RightVector);
        const auto Rear=Rot.RotateVector(-FVector::UpVector);
        const auto X=Delta.RotateVector(FVector::ForwardVector);
        const auto Z=Delta.RotateVector(FVector::UpVector);
        const double V=Side*B.hookV(I);
        auto Seat=[&](double U,double D){return Center+Along*U+Across*V+Rear*D;};
        const auto Crown=Map(B.handrailHook(I,Side));
        const double Offset=B.flex()?.46:1.75;
        const auto Heel=Map(B.armEnd(I,Side))-X*3.4;
        if(Hook)
        {
            // Folded aluminium channel, two frame fasteners and dark pad.
            const double Reach=B.holeU();
            Part(Seat(0.,Offset),{2.*Reach+3.,4.7,.48},Iron,Rot);
            for(double K:{-1.,1.}){
                Part(Seat(0.,Offset+.86)+Across*(K*2.15),{2.*Reach+3.,.4,1.66},Alloy,Rot);
                const auto Bolt=Seat(K*Reach,Offset+1.79);
                Beam(Bolt-Rear*1.67,Bolt,1.23,Iron,true);
                Hex(Bolt+Rear*.49,Rear,Alloy,.86);
            }
            const auto Outside=Crown-X*3.51,Inside=Crown+X*3.51;
            Strip(Outside,Inside,Across,4.7,.75,Alloy);
            Strip(Outside-Z*.38,Inside-Z*.38,Across,4.25,.25,Rubber);
            Strip(Inside,Inside-Z*9.5,Across,4.72,.54,Iron);
            Strip(Inside-X*.34,Inside-X*.34-Z*7.9,Across,4.2,.26,Rubber);
            Part(Inside-Z*4.9+X*.31,{.14,1.22,5.63},Graphite,Delta);
            const auto Hinge=Seat(Reach,Offset+1.2);
            Strip(Outside,Hinge,Across,4.85,.57,Alloy);
            for(double K:{-1.,1.}){
                Hex(Crown+X*(K*2.)+Z*.83,Z,Iron,.77);
                Hex(Hinge+Across*(K*2.98),Across*K,Alloy,.91);
            }
            if(B.wallAngle!=90){
                Strip(Hinge,Heel,Across,4.64,.62,Iron);
                for(double K:{-1.,1.})
                    Strip(Hinge+Across*(K*2.1)-X*.87,Heel+Across*(K*2.1)-X*.87,Across,.42,2.,Alloy);
            }
        }
        if(!Arm || B.wallAngle==90)return;
        const auto End=Seat(-B.holeU(),Offset+2.56);
        Beam(Heel,FMath::Lerp(Heel,End,.56),3.29,Alloy);
        Beam(FMath::Lerp(Heel,End,.54),End,2.61,Iron);
        Beam(FMath::Lerp(Heel,End,.545),FMath::Lerp(Heel,End,.605),3.48,Dark);
        for(double K:{.18,.36}){
            const auto Bore=FMath::Lerp(Heel,End,K);
            Beam(Bore-Across*1.7,Bore+Across*1.7,.72,Dark,true);
        }
        Part(End-Rear*.77,{4.9,5.3,1.2},Alloy,Rot);
        Hex(End+Across*(Side*3.),Across*Side,Iron);
        Beam(Heel,Heel+X*3.4,2.94,Iron);
    }

    // The base and stem are one rigid part. A separate sliding saddle is
    // seated only after the clay pan has returned to the roof.
    void RoofHook(const solar::Build& B,int I,double U,double V,FVector Shift,double T=1.)
    {
        using namespace solarpaint;
        using namespace solar::roofhook;
        const auto Seat=locate(B,I,U,V);
        const auto MotionNow=motion(T);
        const auto Basis=B.tileOffset?FRotator(B.tilePitch(),0.,0.).Quaternion():PoseOf(B,I);
        const double X=Seat.seam,Y=Seat.trough;
        auto At=[&](double A,double L,double N){return P(solar::roofhook::frame(B,I,X+A,Y+L,N-railPlane))+Shift;};
        auto Steel=[&](double A,double L,double N,double Length,double Width,double Gauge,int32 Tint){
            Part(At(A,L,N),{Length,Width,Gauge},Tint,Basis);
        };
        // The base plate is lowered onto a rafter. The folded shank
        // clears the toe before the pan returns. Only the sliding rail
        // shoe goes on after the roof is closed.
        if(T>.06 && T<.81)
        {
            const Grid GridAtSeat(B.house());
            const double Width=GridAtSeat.spacing;
            const double Center=(Seat.col+.5-.5*GridAtSeat.cols)*Width;
            const double RafterOffset=Center-B.local(I,X,Y,-railPlane).y;
            const double Board=(Width-.6)/3.;
            for(double D:{-1.,0.,1.})
                Steel(15.6,RafterOffset+D*Board,-3.115,30.7,Board-.16,.27,Timber);
        }
        if(T<insertion)return;
        const double Rise=MotionNow.drop*approachHeight;
        if(T<.34)Shift-=Basis.RotateVector(FVector::ForwardVector)*approach(T);
        Steel(5.3,0.,-2.7+Rise,9.9,13.4,.56,Iron);
        Steel(.33,0.,-2.7+Rise,1.3,3.4,.56,Alloy);
        Steel(0.,0.,1.04+Rise,2.*stemHalf,3.4,6.92,Zinc);
        constexpr double Reach=-6.5;
        // On the short module, seat the overhanging elbow together
        // with the saddle so the lower pan can return unobstructed.
        if(!B.flex() || T>=.82)
        {
            const double Shoulder=B.flex()?6.5*(1.-MotionNow.cap):Rise;
            Steel(Reach*.5,0.,4.81+Shoulder,.64-Reach,3.4,.62,Zinc);
            Steel(Reach,0.,6.67+Shoulder,.64,3.4,3.10,Zinc);
        }
        const auto Normal=Basis.RotateVector(FVector::UpVector);
        // Two punched rows on the base plate. They disappear under the
        // pan after seating, so the finished roof needs no extra instances.
        if(T<.81)for(double D:{2.2,8.4})for(double Side:{-4.3,0.,4.3})
        {
            const auto Hole=At(D,Side,-2.42+Rise);
            Beam(Hole,Hole+Normal*.047,1.08,Zinc,true);
            Beam(Hole+Normal*.047,Hole+Normal*.083,.79,Shadow,true);
        }
        for(double S:{-1.,1.})
        {
            const double Head=-2.00+Rise+2.7*(1.-MotionNow.fix);
            Beam(At(5.4,S*4.3,-2.42+Rise),At(5.4,S*4.3,Head-.36),.59,Iron,true);
            if(T<1.) Hex(At(5.4,S*4.3,Head),Normal,Alloy,.58,MotionNow.fix*510.);
            else Beam(At(5.4,S*4.3,Head-.36),At(5.4,S*4.3,Head),.91,Alloy,true);
        }
        if(T<.82)return;
        const double Lift=6.5*(1.-MotionNow.cap);
        const double Along=U+4.1-X,Cross=V-Y;
        // The leg stays below the 9.165 cm rail bed, even at a row edge.
        Steel(.5*(Along+Reach),0.,8.51+Lift,std::abs(Along-Reach)+1.4,3.4,.58,Zinc);
        Steel(Along,.5*Cross,8.52+Lift,3.2,std::abs(Cross)+3.4,.58,Zinc);
        Steel(Along-1.75,Cross,8.98+Lift,7.7,4.7,.35,Iron);
        Steel(Along,Cross,9.34+Lift,2.77,4.7,.38,Zinc);
        if(B.tileOffset)
        {
            // The bottom shoe remains on its original pan. Connect it to
            // the actual rail, whose two heights now differ across a module.
            const auto Upper=PoseOf(B,I);
            const auto Axis=P(B.normal(I));
            const auto Move=Shift+Normal*Lift;
            const auto Base=At(Along,Cross,9.34+Lift);
            const auto Shoe=P(B.local(I,U+4.1,V,-5.46))+Move;
            const auto Lateral=P(B.sideAxis(I));
            Strip(Base,Shoe,Lateral,4.4,1.58,Zinc);
            Part(Shoe,{2.77,4.7,.38},Zinc,Upper);
            Part(P(B.local(I,U+2.42,V,-5.07))+Move,{.61,4.7,1.15},Alloy,Upper);
            const auto Washer=Shoe+Axis*.19;
            Beam(Washer,Washer+Axis*.16,2.14,Iron,true);
            return;
        }
        // Keep the clamp jaw on the uphill side of the rail (nearest edge
        // at Along - 2.05 cm). The fastener stays under the panel frame.
        Steel(Along-1.68,Cross,9.73+Lift,.61,4.7,1.15,Alloy);
        // The socket tool drives the sole fastener head. This part is
        // just its washer on top of the sliding adapter.
        const auto Nut=At(Along,Cross,9.53+Lift);
        Beam(Nut,Nut+Normal*.16,2.14,Iron,true);
    }
    void Mount(const solar::Build& B,int I,bool ShowArms=true,const solar::Rig* Progress=nullptr,
               const solar::Piece* Loose=nullptr,bool OnlyLoose=false,FVector Shift=FVector::ZeroVector,bool RailOnly=false,double HookTime=1.,int MovingFrom=-1,int BatchEnd=solar::energy::maxPanels)
    {
        using namespace solarpaint;
        if((B.panelSite(I)==solar::Site::Fence)) return;
        const FQuat R=PoseOf(B,I);
        auto At=[&](double U,double V,double N){return P(B.local(I,U,V,N))+Shift;};
        auto Block=[&](double U,double V,double N,double X,double Y,double Z,int Color)
        { Part(At(U,V,N),FVector(X,Y,Z),Color,R); };
        const FVector Lateral=P(B.sideAxis(I));
        const double Edge=.5*B.panelWidth(I);
        using PieceType=solar::Part;
        auto Has=[&](PieceType Type,int Slot=0)
        {
            const bool Moving=Loose && Loose->covers(I) && Loose->type==Type && Loose->slot==Slot;
            if(Type==PieceType::RoofHook && MovingFrom>=0 && Progress)
                for(int K=MovingFrom;K<Progress->cursor;++K)
                    if(Progress->pieces[K].panel==I && Progress->pieces[K].slot==Slot)return false;
            return OnlyLoose?Moving:!Moving && (!Progress || Progress->done(Type,I,Slot));
        };
        const bool ShowCable=Has(PieceType::Cable);
        if(B.panelSite(I)!=solar::Site::Wall && (ShowCable || (OnlyLoose && Loose && Loose->type==PieceType::Clip)))
        {
            const auto A=P(B.cableSeat(I,-1))+Shift,Z=P(B.cableSeat(I,1))+Shift;
            const auto Normal=(B.panelSite(I)==solar::Site::Tile)?P(B.normal(I)):FVector::UpVector;
            const bool Twin=B.microPV() || solar::routing::solix(B) ||
                B.branchCount(solar::routing::channel(B,B.lines[I].port))>1;
            if(ShowCable)
            {
                if(Twin){
                    const auto Spread=PVSpread(B,I);
                    for(int Pole:{-1,1})
                        Beam(A+Spread*Pole,Z+Spread*Pole,.64,PVJacket(Pole),true);
                }else Beam(A-Lateral*2.,Z+Lateral*2.,1.02,Rubber,true);
            }
            for(int Slot=0;Slot<2;++Slot)
            {
                const auto Seat=Slot==0?A:Z;
                if(ShowCable && !Twin)Beam(Seat-Lateral*1.76,Seat+Lateral*1.76,1.12,Shadow,true);
                if(!Has(PieceType::Clip,Slot)) continue;
                Beam(Seat-Lateral*.65,Seat+Lateral*.65,1.65,Iron,true);
                Beam(Seat-Normal*.54,Seat-Normal*1.36,1.16,Iron);
                Beam(Seat+Normal*.76-Lateral*.37,Seat+Normal*.76+Lateral*.37,.45,Dark);
            }
        }
        if((B.panelSite(I)==solar::Site::Tile))
        {
            const double L=B.neighbor(I,-1)<0 ? 4. : 1.1;
            const double H=B.neighbor(I, 1)<0 ? 4. : 1.1;
            for(double Row:{-1.,1.})
            {
                const double U=Row*.25*B.panelHeight(I);
                const double Width=B.panelWidth(I)+L+H;
                const int Rail=Row<0.?0:1;
                const bool Placed=Has(PieceType::Rail,Rail);
                if(Placed)
                {
                    Block(U,(H-L)*.5,-3.65,4.1,Width,3.97,Alloy);
                    Block(U,(H-L)*.5,-1.61,1.34,Width,.18,Rubber);
                }
                if(B.sleeve(I) && Has(PieceType::Join,Rail))
                {
                    // This sleeve spans two rail lengths, below the frame and opposite the glass.
                    Block(U-2.27,Edge+H,-3.62,.42,15.3,3.3,Iron);
                    for(double D:{-5.9,-2.6,2.6,5.9})
                        Hex(At(U-3.02,Edge+H+D,-3.62),-P(B.upAxis(I)),Alloy,.72);
                }
                for(double S:{-1.,1.})
                {
                    if(Placed)
                    {
                        Block(U+S*1.52,(H-L)*.5,-1.59,1.1,Width,.18,Iron);
                        Block(U+S*2.08,(H-L)*.5,-3.45,.12,Width,1.31,Iron);
                        if(B.neighbor(I,int(S))<0)
                            Block(U,S*(Edge+4.02),-3.54,4.32,.52,4.12,Rubber);
                    }
                    const bool Shared=B.sharedHooks(I,BatchEnd);
                    if(S>0. && Shared) continue;
                    if(!Has(PieceType::RoofHook,Shared?Rail:2*Rail+(S>0.?1:0))) continue;
                    const double V=B.hookPosition(I,int(S),BatchEnd);
                    RoofHook(B,I,U,V,FVector::ZeroVector,HookTime);
                }
            }
            return;
        }
        for(int Side:{-1,1})
        {
            const double V=Side*B.rackV(I);
            const int Slot=Side<0?0:1;
            if((B.panelSite(I)==solar::Site::Wall))
            {
                const auto Top=P(B.wallTop(I,Side))+Shift;
                const auto Bottom=FMath::Lerp(P(B.wallBottom(I,Side))+Shift,At(-33.1,V,-6.72),B.standOffset/124.);
                Block(0.,V,-1.72,115.,3.2,.42,Shadow);
                for(double D:{-1.,1.})
                {
                    Block(0.,V+D*1.45,-3.43,115.,.3,3.2,Dark);
                    Strip(Bottom+FVector(0.,D*1.9,0.),Top+FVector(0.,D*1.9,0.),FVector::ForwardVector,4.1,.32,Shadow);
                }
                Strip(Bottom+FVector(2.42,0,-1.7),Top+FVector(2.42,0.,0.),Lateral,4.2,.4,Dark);
                Hex(Top+Lateral*(2.55*Side),Lateral*Side,Iron);
                const auto Pivot=At(-35.3,V,-3.3);
                const auto Base=ShowArms?Bottom+FVector(0.,0.,1.8):At(-6.,V,-6.8);
                const auto Dir=(Pivot-Base).GetSafeNormal();
                const double Span=(Pivot-Base).Size();
                Beam(Base,Base+Dir*(Span*.72),2.95,Shadow);
                Beam(Base+Dir*(Span*.70),Pivot,2.27,Dark);
                for(double F:{.16,.33,.50})
                {
                    const auto Hole=FMath::Lerp(Base,Pivot,F);
                    Beam(Hole-Lateral*1.51,Hole+Lateral*1.51,.57,Iron,true);
                }
                continue;
            }
            if(B.panelSite(I)==solar::Site::Balcony)
            {
                if(!RailOnly)BalconyBack(B,I,P(B.center(I))+Shift,R,Side,Has(PieceType::HandrailHook,Slot),Has(PieceType::Arm,Slot));
                const auto Short=P(B.balconyRail(I,Side))+Shift;
                if(Has(PieceType::ShortRail,Slot))
                {
                    Part(Short,FVector(4.,30.,4.),Alloy);
                    Part(Short-FVector(2.1,0.,0.),FVector(.18,30.,1.1),Rubber);
                    for(double D:{-1.,1.})
                    {
                        Part(Short+FVector(5.,6.3*D,0.),FVector(.58,8.,3.),Iron);
                        Part(Short+FVector(3.1,6.3*D,0.),FVector(4.1,.55,.55),Alloy);
                    }
                }
                continue;
            }
            // KSENG 55102. Two folded steel feet; all panel joints are on the return flanges.
            if(!Has(PieceType::Carrier,Slot)) continue;
            const auto Toe=P(B.foot(I,-1,Side))+Shift,Heel=P(B.foot(I,1,Side))+Shift;
            Strip(Toe,Heel,Lateral,8.1,.6,Alloy);
            for(int End:{-1,1})
            {
                const auto Base=End<0?Toe:Heel;
                const auto Contact=At(End*B.holeU(),V,-1.89);
                Strip(Base,Contact,Lateral,7.9,.61,Alloy);
                Block(End*B.holeU(),V,-1.89,5.1,7.9,.62,Iron);
                const FVector Along=P(B.run(I))*End;
                Part(Base-Along*10.-FVector(0,0,.79),FVector(20.2,9.,.8),Rubber,
                     FRotator(0.,B.angle(I),0.).Quaternion());
                const int StoneSlot=Slot+(End>0?2:0);
                if(Has(PieceType::Stone,StoneSlot))
                    Stone(P(B.ballastBlock(I,StoneSlot))+Shift,FRotator(0.,B.angle(I),0.).Quaternion());
                if(End>0)
                {
                    Strip(Base+Along*.47,Base+Along*.47+FVector(0,0,9.3),Lateral,7.9,.58,Iron);
                    for(double D:{-2.,2.})
                        for(double Z:{2.2,6.5}) Hex(Base+Lateral*D+FVector(0.,0.,Z)+Along*1.43,Along,Alloy,.82);
                }
            }
        }
    }

    void Fastener(const solar::Build& B,int I,int J,solar::Step Phase,bool Done,
                  FVector Shift=FVector::ZeroVector,solarwork::FStroke Stroke={},int BatchEnd=solar::energy::maxPanels)
    {
        using namespace solarpaint;
        using solar::Hardware;
        const auto Joint=B.fixed(I,J,Phase,BatchEnd);
        const FVector A=P(Joint.pos)+Shift,Axis=P(Joint.axis);
        const FVector Head=A+Axis*Stroke.Head;
        const auto R=PoseOf(B,I);
        const int Color=Done?Alloy:Gold;
        if(Joint.type==Hardware::Hook || Joint.type==Hardware::Arm){
            // These joints lock the assembly to the railing. The pair of
            // frame bolts is already present on each travelling channel.
            const double Reach=Joint.type==Hardware::Hook?8.2:5.7;
            Beam(Head-Axis*.35,Head-Axis*Reach,.91,Iron,true);
            Beam(Head-Axis*.34,Head-Axis*.92,2.4,Dark,true);
            Hex(Head,Axis,Color,1.14,Stroke.Spin);
            if(Done)Hex(Head-Axis*(Reach-.42),-Axis,Alloy,.88);
            return;
        }
        if(Joint.type==Hardware::Strap)
        {
            const FVector Out=P(B.sideAxis(I))*Joint.side+P(B.upAxis(I))*Joint.row;
            const FVector Wide=P(B.sideAxis(I))*Joint.row-P(B.upAxis(I))*Joint.side;
            const FVector Band[]={A-Out*2.-Axis*.43,A+Out*.83-Axis*.43,A+Out*1.26-Axis*1.4,
                A+Out*1.26-Axis*5.7,A+Out*.3-Axis*6.4,A-Out*1.75-Axis*6.4,
                A-Out*2.-Axis*5.7,A-Out*2.-Axis*.43};
            for(int K=0;K<7;++K) Strip(Band[K],Band[K+1],Wide,.9,.16,Done?Rubber:Gold);
            Part(A,FVector(1.35,1.35,.86),Done?Dark:Gold,R);
            Part(A+Axis*.45,FVector(.68,.72,.07),Iron,R);
            return;
        }
        if(Joint.edge())
        {
            const FVector Side=P(B.sideAxis(I))*Joint.side;
            const auto Base=A+Axis*(Stroke.Bridge-1.03);
            // Fitted clamps are black anodised like the module frame. Bright
            // metal this small reads as glinting dots on the dark glass from
            // the operation camera. The part in hand keeps its metal colour.
            const int Plate=Done?Anodised:Iron,Wing=Done?Anodised:Alloy;
            if(Joint.type==Hardware::MidClamp)
            {
                // Both wings rest 9 mm on aluminium. The socket axis is at mid-gap.
                Part(Base,FVector(3.8,4.0,.62),Plate,R);
                for(double S:{-1.,1.}) Part(Base+Side*(S*1.55)-Axis*.345,FVector(3.8,.89,.11),Rubber,R);
                for(double S:{-1.,1.})
                    Part(Base+Side*(S*.84)-Axis*1.91,FVector(3.5,.30,3.22),Wing,R);
            }
            else
            {
                Part(Base-Side*.65,FVector(3.8,3.5,.62),Plate,R);
                Part(Base-Side*1.98-Axis*.35,FVector(3.8,.82,.11),Rubber,R);
                Part(Base+Side*.75-Axis*1.9,FVector(3.8,.61,3.3),Plate,R);
                Part(Base-Axis*3.23,FVector(3.8,2.11,.48),Plate,R);
            }
            // The thread runs down the open rail channel, clear of the laminate.
            Beam(Head-Axis*.63,Head-Axis*5.36,.74,Iron,true);
            Hex(Head,Axis,Done?Anodised:Color,1.,Stroke.Spin);
            return;
        }
        if(Joint.rear())
        {
            Part(A-Axis*1.16,FVector(2.7,4.2,.82),(B.panelSite(I)==solar::Site::Wall)?Shadow:Iron,R);
            Beam(Head-Axis*.61,Head-Axis*1.65,.73,Alloy,true);
            Hex(Head,Axis,Done&&(B.panelSite(I)==solar::Site::Wall)?Iron:Color,.94,Stroke.Spin);
        }
        else
        {
            const bool Anchor=Joint.type==Hardware::Anchor;
            Beam(Head-Axis*.63,Head-Axis*(Anchor?4.56:2.1),.74,Iron,true);
            if(Anchor) Beam(Head-Axis*1.31,Head-Axis*4.29,.94,Alloy,true);
            Hex(Head,Axis,Color,1.,Stroke.Spin);
        }
    }

    void JacketBeam(const solar::routing::JacketClearance& Clearance,solar::V Start,solar::V End,double Diameter,int Ink)
    {
        Clearance.span(Start,End,[&](solar::V A,solar::V Z){
            if((Z-A).dot(Z-A)>1.e-6)Beam(solarpaint::P(A),solarpaint::P(Z),Diameter,Ink,true);
        });
    }

    // Where the leads of two modules cross on the same surface, the lead of
    // the later module passes over the earlier one instead of through it.
    // CrossLeads() fills the tables once per pass. Without it they are empty
    // and Harness draws every lead on its paid route as before.
    struct LeadHopTable { int Count=0; solar::V At[10]; solar::V Up[10]; };
    LeadHopTable LeadHops[solar::energy::maxPanels];
    // Several modules share the last metres down the wall to the unit. Two
    // jackets in one place fought over every pixel, and that stretch of the
    // run flickered in pieces. Of a finished run only the part that no
    // earlier run of this pass covers is drawn. Display only.
    TArray<TPair<FVector,FVector>> LeadRunsDrawn;
    template<class LeadPaint> void FreshLeadRun(FVector LeadFrom,FVector LeadTo,LeadPaint&& PaintLead)
    {
        TArray<TPair<FVector,FVector>,TInlineAllocator<8>> LeadOpen;
        LeadOpen.Emplace(LeadFrom,LeadTo);
        for(const auto& LeadDone:LeadRunsDrawn)
        {
            const FVector LeadAxis=LeadDone.Value-LeadDone.Key;
            const double LeadSpan=LeadAxis.Size();
            if(LeadSpan<.5)continue;
            const FVector LeadDir=LeadAxis/LeadSpan;
            for(int32 LeadK=LeadOpen.Num()-1;LeadK>=0;--LeadK)
            {
                const FVector PieceFrom=LeadOpen[LeadK].Key,PieceTo=LeadOpen[LeadK].Value;
                const FVector RelFrom=PieceFrom-LeadDone.Key,RelTo=PieceTo-LeadDone.Key;
                const double AlongFrom=FVector::DotProduct(RelFrom,LeadDir),AlongTo=FVector::DotProduct(RelTo,LeadDir);
                // Within 6 mm of the earlier run over its whole length.
                if((RelFrom-LeadDir*AlongFrom).SizeSquared()>.36 || (RelTo-LeadDir*AlongTo).SizeSquared()>.36)continue;
                const double AlongLow=FMath::Min(AlongFrom,AlongTo),AlongHigh=FMath::Max(AlongFrom,AlongTo);
                const double CutLow=FMath::Max(AlongLow,0.),CutHigh=FMath::Min(AlongHigh,LeadSpan);
                if(CutHigh-CutLow<.2)continue;
                auto PieceAt=[&](double Along){ return PieceFrom+(PieceTo-PieceFrom)*((Along-AlongFrom)/(AlongTo-AlongFrom)); };
                const FVector HeadEnd=PieceAt(CutLow),TailStart=PieceAt(CutHigh),HeadStart=PieceAt(AlongLow),TailEnd=PieceAt(AlongHigh);
                LeadOpen.RemoveAtSwap(LeadK);
                if(CutLow-AlongLow>.2)LeadOpen.Emplace(HeadStart,HeadEnd);
                if(AlongHigh-CutHigh>.2)LeadOpen.Emplace(TailStart,TailEnd);
            }
        }
        for(const auto& LeadPiece:LeadOpen)PaintLead(LeadPiece.Key,LeadPiece.Value);
        LeadRunsDrawn.Emplace(LeadFrom,LeadTo);
    }
    void CrossLeads(const solar::Build& B)
    {
        for(auto& Table:LeadHops)Table.Count=0;
        // One route search per module, as Harness does itself. Larger
        // arrays keep their plain crossings.
        constexpr int Most=24;
        const int Count=B.count;
        if(Count<2 || Count>Most)return;
        static thread_local solar::Wire Routes[Most];
        for(int I=0;I<Count;++I)Routes[I]=B.route(I);
        for(int I=1;I<Count;++I){
            const auto& Mine=Routes[I];
            if(!Mine.valid)continue;
            auto& Table=LeadHops[I];
            for(int K=0;K<I;++K){
                const auto& Other=Routes[K];
                if(!Other.valid)continue;
                for(int J=1;J<Mine.size;++J){
                    if(J==Mine.rail)continue;
                    const solar::V A=Mine.points[J-1],AB=Mine.points[J]-A;
                    const double LA=AB.size();
                    if(LA<12.)continue;
                    const solar::V U=AB*(1./LA);
                    for(int L=1;L<Other.size;++L){
                        if(L==Other.rail)continue;
                        const solar::V C=Other.points[L-1],CD=Other.points[L]-C;
                        const double LC=CD.size();
                        if(LC<4.)continue;
                        const solar::V W=CD*(1./LC);
                        const double Cos=U.dot(W);
                        // Under 20 degrees the two run as a bundle.
                        if(std::abs(Cos)>.94)continue;
                        // Closest points of the two lines.
                        const solar::V R=A-C;
                        const double D=U.dot(R),E=W.dot(R);
                        const double S=(Cos*E-D)/(1.-Cos*Cos),T=E+Cos*S;
                        if(S<6. || S>LA-6. || T<.5 || T>LC-.5)continue;
                        const solar::V Here=A+U*S,There=C+W*T;
                        // Only leads on the same surface meet.
                        if((Here-There).size()>1.1)continue;
                        solar::V N{U.y*W.z-U.z*W.y,U.z*W.x-U.x*W.z,U.x*W.y-U.y*W.x};
                        const double Size=N.size();
                        if(Size<1.e-6)continue;
                        N=N*(1./Size);
                        // Away from the roof or the lawn, and off the wall.
                        if(std::abs(N.z)>.2?N.z<0.:N.x>0.)N=N*(-1.);
                        bool Known=Table.Count>=10;
                        for(int H=0;H<Table.Count && !Known;++H)
                            Known=(Table.At[H]-Here).size()<9.5;
                        if(Known)continue;
                        Table.At[Table.Count]=Here;
                        Table.Up[Table.Count]=N;
                        ++Table.Count;
                    }
                }
            }
        }
    }

    void Harness(const solar::Build& B,int I,bool Active,bool Plan,double Unplug=0.,bool OpenString=false,
                 bool Draft=false,bool LooseTail=false,bool TrunkOnly=false,int SeatedPole=0)
    {
        using namespace solarpaint;
        const int Slot=B.lines[I].port,PortIndex=solar::routing::channel(B,Slot);
        const bool Split=B.branchCount(PortIndex)>1;
        const solar::routing::JacketClearance Clearance(B,HookBatches);
        solar::V SharedStart{};
        if(Split){
            const auto Pair=solar::routing::branchPair(B,PortIndex,Clearance);
            if(!TrunkOnly)YLeg(B,Clearance,I,Pair,Unplug,Active,Plan,Draft,SeatedPole);
            // The editable master lead owns the only descent for this input.
            if(I!=B.branchLead(PortIndex))return;
            YAssembly(Pair);
            SharedStart=Pair.center-Pair.axis*YJacketJoin;
            Unplug=0.;
        }
        auto Line=Split?B.trunk(PortIndex):B.route(I);
        if(Split && Line.size>0)Line.points[0]=SharedStart;
        // The planner retains the paid route. In the commissioned view
        // raise the last elbow and plug with the rack, keeping the visible
        // jacket out of the expansion batteries at the old terminal height.
        const bool Solix=solar::routing::solix(B) && solar::routing::tail(B,Slot) && Line.valid && !OpenString && Line.size>=4;
        const double Lift=Solix?0.:UpgradeStack(B,B.multiPV()?B.stationFor(I):0);
        if(Lift>0. && Line.valid && Line.size>=3 && (B.groupedPV() || solar::routing::tail(B,B.lines[I].port))){
            const auto Rise=B.unitAt(0.,0.,Lift)-B.unitAt(0.,0.,0.);
            // Stacked HMS storage lifts the tie and connectors only.
            // The low bend must remain beside the tray at floor height.
            const int Count=B.microPV() || B.unitAnchor().face==solar::Face::Facade?2:3;
            for(int K=Line.size-Count;K<Line.size;++K)Line.points[K]=Line.points[K]+Rise;
        }
        const bool Micro=B.microPV() && Line.valid && Line.size>=2;
        if(Solix){
            // Replace only the drawing of the legacy riser. Keep all paid
            // length, hand-placed bends and floor/wall entry coordinates.
            const auto Port=solar::routing::solixPort(B,I);
            const bool Wall=B.unitAnchor().face==solar::Face::Facade;
            if(Port.routedToClip() || (Wall && !solar::routing::pairedPV(B))) Line.size-=3; // Already routed to the physical side clip.
            else {
                Line.size-=Wall?2:3;
                if(Wall)Line.add(B.unitAt(21.3,Port.offset-20.4-Port.pin*1.53,4.35));
                else if(solar::routing::pairedPV(B))Line.add(B.unitAt(18.25,Port.offset-17.,4.35));
                Line.add(Port.foot(B));
            }
        }else if(Micro){
            // End the fixed pair at the cable tie. Its last bend and two
            // connector shells move together while the player plugs it in.
            --Line.size;
        }else if(Split && Line.valid && Line.size>=2){
            // A common pair has two short flexible tails at the cabinet.
            const auto Axis=B.unitAt(0.,0.,1.)-B.unitAt(0.,0.,0.);
            Line.points[Line.size-2]=Line.points[Line.size-1]+Axis*16.69;
            --Line.size;
        }else if(OpenString && Line.valid && Line.size>=2){
            // While mating a string lead, the last run is a temporary bend
            // around the receiving frame, drawn by the installation scene.
            --Line.size;
        }else if(Unplug>0. && Line.valid && Line.size>=2){
            const auto Gap=B.unitAt(0.,0.,Unplug)-B.unitAt(0.,0.,0.);
            for(int K=Line.size-2;K<Line.size;++K)Line.points[K]=Line.points[K]+Gap;
        }
        if(B.unit==3 || B.unit==5 || B.sunEnergyXT() || B.unit==solar::Flow2400::id)
            solar::routing::clearSidePosts(B,Line,I,UpgradeStack(B,0));
        if(Line.valid){
            ClearStorageWall(B,I,Line);
            ClearRackFeet(B,Line);
        }
        // HIT on the ground floor: the lead climbs the front of the cover and
        // crosses the lid to the inlet on top. The paid route hugs both faces,
        // so the 12.6 mm jacket cut 6 mm into the edge of the cover. Draw the
        // riser 4.5 mm further out and the crossing 5 mm higher. Display only.
        if(Line.valid && !Split && !Micro && !Solix && B.unit>=8 && B.unit<16 &&
           B.unitAnchor().face==solar::Face::EG && Line.size>=4){
            auto& LidFoot=Line.points[Line.size-4];
            auto& LidEdge=Line.points[Line.size-3];
            auto& LidOver=Line.points[Line.size-2];
            const solar::V LidTip=Line.points[Line.size-1];
            const solar::V LidSpan{LidOver.x-LidEdge.x,LidOver.y-LidEdge.y,0.};
            const double LidRun=LidSpan.size();
            if(LidRun>8. && LidOver.z>LidEdge.z-.01 && LidEdge.z-LidFoot.z>20. &&
               std::abs(LidEdge.x-LidFoot.x)+std::abs(LidEdge.y-LidFoot.y)<.01 &&
               LidOver.z>LidTip.z && std::abs(LidOver.x-LidTip.x)+std::abs(LidOver.y-LidTip.y)<.01){
                const solar::V LidOut=LidSpan*(-.45/LidRun);
                LidFoot=LidFoot+LidOut;
                LidEdge=LidEdge+LidOut+solar::V{0.,0.,.5};
                LidOver=LidOver+solar::V{0.,0.,.5};
            }
        }
        // The last few centimetres move with the plug and glove. Keep the
        // long paid run in the static batch, up to the raised elbow.
        if(!Micro && !Solix && !Split && LooseTail && Line.valid && Line.size>=2) --Line.size;
        // Display only: the drawn jacket stands a little further off the
        // tiles and off the wall than the paid route, see routing::stand.
        // The planning view keeps the surveyed line under its handles.
        const auto Lot=B.house();
        const bool Raised=!Plan && !B.park();
        auto Stand=[&](solar::V Q){ return Raised?solar::routing::stand(Lot,Q):Q; };
        const double RoofLift=Raised?solar::routing::leadRoofLift:0.,WallOut=Raised?solar::routing::leadWallOut:0.;
        if(Line.valid) for(int K=0;K<Line.size;++K) Line.points[K]=Stand(Line.points[K]);
        const int Color=!Line.valid?0xb9553c:Active?(Draft?Gold:0x438472):Rubber;
        const double Diameter=Plan && Active?(Draft?3.7:1.72):1.26;
        auto CableSegment=[&](FVector Start,FVector End){
            const solar::V A{Start.X,Start.Y,Start.Z},Z{End.X,End.Y,End.Z};
            if(!Split && !Micro && !Solix){
                if(Active){JacketBeam(Clearance,A,Z,Diameter,Color);return;}
                FreshLeadRun(Start,End,[&](FVector PieceA,FVector PieceZ){
                    // Give a finished single run the same continuous
                    // wall jacket as the twin and shared downleads.
                    const auto OnFacade=[&](FVector Point){
                        const double Out=Lot.front-Point.X;
                        return !B.park() && Out>=2.9 && Out<=11.1 && Point.Z<=Lot.edgeZ-28.9;
                    };
                    const double Width=OnFacade(PieceA) && OnFacade(PieceZ)?2.:Diameter;
                    JacketBeam(Clearance,solar::V{PieceA.X,PieceA.Y,PieceA.Z},solar::V{PieceZ.X,PieceZ.Y,PieceZ.Z},Width,Color);
                });
                return;
            }
            // Deduplicate only coincident route centrelines. The two
            // physical conductors stay separate, including after seating.
            const auto Offset=PVSpread(B,I);
            const double Width=Plan && Active?.78:.64;
            auto DrawPair=[&](FVector From,FVector To){
                for(int Pole:{-1,1})
                    Clearance.pair({From.X,From.Y,From.Z},{To.X,To.Y,To.Z},
                                   {Offset.X,Offset.Y,Offset.Z},Pole,[&](solar::V First,solar::V Last){
                        Beam(P(First),P(Last),Width,PVJacket(Pole),true);
                    });
            };
            if(Active)DrawPair(Start,End);
            else FreshLeadRun(Start,End,DrawPair);
        };
        // Rise over a crossed lead in a short arch. The planning view keeps
        // the plain route under its handles.
        static const LeadHopTable NoHops;
        const LeadHopTable& Hops=Plan || I<0 || I>=solar::energy::maxPanels?NoHops:LeadHops[I];
        const double HopRise=Micro || Split?2.:1.45;
        constexpr double HopHalf=4.6,HopTop=1.2;
        auto HopSegment=[&](FVector Start,FVector End){
            const FVector Whole=End-Start;
            const double Length=Whole.Size();
            if(!Hops.Count || Length<2.*HopHalf+1.){CableSegment(Start,End);return;}
            const FVector Dir=Whole/Length;
            double Stations[10];
            FVector Rises[10];
            int Used=0;
            for(int K=0;K<Hops.Count;++K){
                const FVector Offset=P(Stand(Hops.At[K]))-Start;
                const double T=FVector::DotProduct(Offset,Dir);
                if(T<HopHalf+.4 || T>Length-HopHalf-.4)continue;
                // Further than 6 mm from this run: the crossing lies on another one.
                if((Offset-Dir*T).SizeSquared()>.36)continue;
                int At=Used++;
                for(;At>0 && Stations[At-1]>T;--At){Stations[At]=Stations[At-1];Rises[At]=Rises[At-1];}
                Stations[At]=T;
                Rises[At]=P(Hops.Up[K])*HopRise;
            }
            FVector From=Start;
            double Reached=0.;
            for(int K=0;K<Used;++K){
                const double Lo=Stations[K]-HopHalf,Hi=Stations[K]+HopHalf;
                if(Lo<Reached)continue;
                const FVector Foot=Start+Dir*Lo,Down=Start+Dir*Hi;
                if(Lo>Reached+.01)CableSegment(From,Foot);
                const FVector Crest=Start+Dir*Stations[K]+Rises[K];
                CableSegment(Foot,Crest-Dir*HopTop);
                CableSegment(Crest-Dir*HopTop,Crest+Dir*HopTop);
                CableSegment(Crest+Dir*HopTop,Down);
                From=Down;
                Reached=Hi;
            }
            if(Length>Reached+.01)CableSegment(From,End);
        };
        auto OnHop=[&](FVector Point){
            for(int K=0;K<Hops.Count;++K)
                if((P(Stand(Hops.At[K]))-Point).SizeSquared()<(HopHalf+1.5)*(HopHalf+1.5))return true;
            return false;
        };
        const auto Home=B.house();
        // Keep all user handles and metered lengths on the original route.
        // Ease only the visible jacket at a fold, never across a rail end.
        auto Radius=[&](int K)
        {
            if(K<=0 || K+1>=Line.size || K==Line.rail || K+1==Line.rail) return 0.;
            const auto A=P(Line.points[K])-P(Line.points[K-1]);
            const auto Z=P(Line.points[K+1])-P(Line.points[K]);
            if(FVector::DotProduct(A.GetSafeNormal(),Z.GetSafeNormal())>.999) return 0.;
            return std::min(3.1,.32*std::min(A.Size(),Z.Size()));
        };
        for(int J=1;J<Line.size;++J)
        {
            if(J==Line.rail) continue;
            const auto Start=P(Line.points[J-1]),End=P(Line.points[J]);
            const auto Delta=End-Start;
            const auto Tangent=Delta.GetSafeNormal();
            const double R=Radius(J);
            const auto A=Start+Tangent*Radius(J-1);
            // The 800 Pro rail has a 2.9 cm plug body. Stop the visible
            // jacket at its strain relief instead of drawing it to the pin.
            const bool RailPlug=B.unit==3 && J+1==Line.size && !LooseTail && !OpenString;
            const auto Z=End-Tangent*(RailPlug?std::min(2.42,.8*Delta.Size()):R);
            HopSegment(A,Z);
            if(B.paired() && !Plan && std::abs(Start.Z-3.)<.08 && std::abs(End.Z-3.)<.08 && Delta.Size()>5. &&
               Clearance.clear({A.X,A.Y,A.Z},{Z.X,Z.Y,Z.Z},9.)){
                // Low rubber floor channel with a slightly raised cover.
                // Its centreline follows the visible wire, including corners.
                const auto Foot=FVector::UpVector*1.17;
                Beam(A-Foot,Z-Foot,3.66,Dark);
                Beam(A+FVector::UpVector*.34,Z+FVector::UpVector*.34,1.32,Iron);
            }
            if(R>0.)
            {
                const auto Outlet=End+(P(Line.points[J+1])-End).GetSafeNormal()*R;
                auto Last=Z;
                for(int N=1;N<=4;++N)
                {
                    const double T=N*.25;
                    const auto Next=Z*((1.-T)*(1.-T))+End*(2.*T*(1.-T))+Outlet*(T*T);
                    const auto Overlap=(Next-Last).GetSafeNormal()*.22;
                    CableSegment(Last-Overlap,Next+Overlap);
                    Last=Next;
                }
            }
            const int Clips=int(Delta.Size()/81.);
            for(int K=1;K<=Clips;++K)
            {
                const auto Seat=FMath::Lerp(Start,End,K/(Clips+1.));
                // A fixed clip cannot be installed on a detour over the ballast
                // or on the arch over another lead.
                const solar::V Clip{Seat.X,Seat.Y,Seat.Z};
                if(!Clearance.clear(Clip,Clip,10.) || OnHop(Seat))continue;
                const auto Half=Tangent*.97;
                Beam(Seat-Half,Seat+Half,2.14,Iron,true);
                if(!B.park() && std::abs(Seat.X-Home.front+3.+WallOut)<.08 && Seat.Z<Home.edgeZ)
                    Box(Seat.X+1.93+WallOut*.5,Seat.Y,Seat.Z,2.42+WallOut,3.8,2.31,Iron);
                else if(std::abs(Seat.Z-3.)<.08)
                    Box(Seat.X,Seat.Y,1.21,2.5,2.5,2.72,Iron);
                else if((B.roof() || B.panelRoof(I)) && std::abs(Seat.Z-Home.roofZ(Seat.X)-(3.+RoofLift)/std::cos(Home.slope*solar::rad))<.08)
                    Beam(Seat,Seat-P(B.out(Seat.X<Home.ridge()?solar::Face::Roof:solar::Face::Rear))*(3.22+RoofLift),1.57,Iron);
            }
        }
        if(Solix){
            SolixTail(B,solar::routing::solixPort(B,I),LooseTail?0.:Unplug,
                Unplug>0. || Active?Gold:0,LooseTail);
            return;
        }
        if(Micro){
            if(!LooseTail)HMSLink(B,Slot,Unplug,Unplug>0. || Active?Gold:0);
            return;
        }
        if(Split){
            if(Line.valid && !LooseTail){
                const auto Axis=P(B.unitAt(0.,0.,1.)-B.unitAt(0.,0.,0.));
                YOutlet(P(solar::routing::terminal(B,Slot,Lift)),Axis,FVector::RightVector,1.,Mint);
            }
            return;
        }
        if(!Line.valid || OpenString || LooseTail) return;
        if(B.groupedPV() && !solar::routing::tail(B,B.lines[I].port) && Unplug<=0.) return;
        const auto End=P((Unplug>0. || Lift>0.) && Line.size>0?Line.points[Line.size-1]:B.wireFinish(I));
        const auto Axis=B.unitAnchor().face==solar::Face::Facade || B.solarbankMax()?FVector::UpVector:P(B.out(B.unitAnchor().face));
        Beam(End,End+Axis*2.9,2.68,Rubber,true);
        Beam(End+Axis*.55,End+Axis*1.41,2.92,Iron,true);
    }

    #include "SolarDevices.inl"
    #include "SolarACScene.inl"
    #include "SolarUpgradeScene.inl"
    #include "SolarReplacement.inl"
    #include "SolarACStorage.inl"
    #include "SolarPanelUpgrade.inl"
    #include "SolarPanelPlanning.inl"

    void StationSelection(const solar::Build& B)
    {
        using namespace solarpaint;
        const int Color=B.layoutOK()?Mint:0xd7543c;
        const bool Indoor=solar::Build::indoor(B.unitAnchor().face);
        const int Racks=B.luna()?2:B.stationCount();
        for(int I=0;I<Racks;++I){
            const bool MaxPeer=B.maxDocked() && I==1;
            const double W=MaxPeer?41.:Racks>1?34.:51.;
            const double H=MaxPeer?B.equipmentHeight(I)+4.:B.luna() && I?B.lunaHeight()+8.:78.+UpgradeStack(B,I);
            const double Y=B.stationOffset(I);
            auto Point=[&](double X,double Across,double Z){
                return P(MaxPeer?B.maxDockAt(X,Across,Z):B.unitAt(X,Y+Across,Z));
            };
            for(double S:{-1.,1.})for(double T:{-1.,1.}){
                const auto Corner=Point(S*28.,T*W,H);
                Beam(Corner,Point(S*12.,T*W,H),Indoor?3.7:2.,Color);
                Beam(Corner,Point(S*28.,T*(W-16.),H),Indoor?3.7:2.,Color);
                if(Indoor){
                    const auto Foot=Point(S*28.,T*W,1.);
                    Beam(Foot,Point(-S*28.,T*W,1.),2.45,Color);
                    Beam(Foot,Point(S*28.,-T*W,1.),2.45,Color);
                }
            }
        }
    }

    void Build(const solar::Game& G,bool Cover,int ExistingPanels=-1,bool HidePVLeads=false,
               const solar::Build* CoupledRails=nullptr)
    {
        using namespace solarpaint;
        using solar::Step;
        const auto& B=G.cfg;
        GardenBeds(B);
        // The extra deck belongs to this installation, not the house
        // shared by both comparison columns.
        if(B.retroBalcony()) ApartmentBalcony(B,false);
        const bool Preview=G.step==Step::Select || G.stage==solar::Stage::Order;
        const bool Working=!Preview && !G.editing && !G.live();
        if(G.editing) ReservedAreas(B);
        if(Working) Worksite(B);
        if(Working && B.roof()) AccessSite(G);
        if(Working && B.roof() && G.step>Step::Guard)
        {
            Rail(FVector(7,B.ladderSide()+53.,B.deck(7)),FVector(7,B.liftSide()-90.,B.deck(7)),109,Gold);
            const double Edge=B.guardX(),SideGuard=B.house().halfWidth+4.;
            Rail(FVector(Edge,-SideGuard,B.deck(Edge)),FVector(Edge,SideGuard,B.deck(Edge)),109,Gold);
            for(double Y:{-SideGuard,SideGuard}) Rail(FVector(Edge,Y,B.deck(Edge)),FVector(7,Y,B.deck(7)),109,Gold,9,true);
            for(double Y:{B.ladderSide()-58.,B.ladderSide()+59.}) Beam(FVector(4,Y,B.platform()),FVector(4,Y,B.platform()+122.),6,Gold);
        }
        const bool All=Preview || G.editing;
        const bool Replacing=G.upgrade.offer.includesMeter() && G.upgrade.phase>=solar::UpgradePhase::Isolate &&
                             G.upgrade.phase<solar::UpgradePhase::Done;
        const int DetailPanel=G.branchView()?G.lead:
            ExistingPanels>=0 && G.upgrade.phase==solar::UpgradePhase::Reconnect?ExistingPanels+G.upgrade.links:-1;
        solar::routing::BranchPair Cutaway{};
        if(DetailPanel>=0 && DetailPanel<B.count)Cutaway=solar::routing::branchPair(B,G.leadPort(DetailPanel));
        if(!Cover && !Replacing && (All || G.step>=Step::Battery)) Equipment(G,All);
        if(!Cover && G.live() && B.hasAuxiliary())
        {
            if(B.sharedStore>=0) ACStoreInstalled(solar::auxiliary::rack(B),true);
            if(B.balconyUnit>=0)
            {
                const auto Second=B.balconySystem();
                DeviceBody(Second,nullptr,true,nullptr);
                ACEquipmentLead(Second);
                CrossLeads(Second);
                for(int N=0;N<Second.count;++N)
                {
                    Mount(Second,N,true,nullptr,nullptr,false,FVector::ZeroVector,false,1.,-1,Second.count);
                    Module(Second,N);
                    for(auto Phase:{Step::Bolts,Step::Clamp})
                        for(int J=0;J<Second.joints(N,Phase);++J) Fastener(Second,N,J,Phase,true);
                    Harness(Second,N,false,false);
                }
            }
        }
        if(!Cover && !Replacing && !G.editing && G.live())
        {
            if(B.design.acFloor==solar::Face::Auto)
            {
                const auto Socket=P(B.exteriorSocket());
                if(!G.acProfessional())ACAssembly(Socket,1.,1.,false,false);
                if(!B.park() && HasServiceMeter(B))
                    ServiceMeterPanel(Socket+FVector(7.28,0.,11.3),FQuat::Identity,ServiceMeterId(B),true);
            }
            if(!G.acProfessional())ACEquipmentLead(B);
        }
        // Installed leads pass over each other where they cross.
        if(!G.editing)CrossLeads(B);
        for(int I=0;I<(ExistingPanels<0?B.count:ExistingPanels);++I)
        {
            const auto Work=CoupledRails?*CoupledRails:All?B:G.working(I);
            const int BatchEnd=HookBatches.end(I,B.count);
            const bool Rigging=G.rigging() && !All;
            const bool Terrace=B.panelSite(I)==solar::Site::Balcony;
            const bool Fixed=All || ((!Rigging || Terrace) && I<G.index);
            const bool Prepared=B.panelSite(I)!=solar::Site::Wall && B.panelSite(I)!=solar::Site::Fence &&
                (!Terrace || I==G.index) && (Rigging || G.step>=Step::Call);
            if(G.crewLeft>0. && G.canFinishPanels() && I>=G.index && (B.balcony() || B.wall()))continue;
            const bool OnFrame=Fixed || Prepared || (I==G.index && G.framed());
            const bool Positioned=Fixed || (I==G.index && G.seated());
            if(OnFrame)
            {
                if(Work.staged && Terrace){
                    const auto Base=P(Work.local(I,-Work.panelHeight(I)*.5,0.,0.));
                    const double H=Base.Z-B.platform()-3.;
                    Part(Base-FVector::UpVector*2.15,{22.,Work.panelWidth(I),3.7},Timber);
                    for(double D:{-1.,1.}){
                        const auto Foot=Base+FVector(0.,D*Work.hookV(I),-H-3.);
                        Part(Foot+FVector::UpVector*(H*.5),{25.,8.,H},Iron);
                        Part(Foot+FVector::UpVector*.93,{38.,10.,1.86},Rubber);
                        Part(Foot+FVector::UpVector*(H+2.42),{19.,7.,1.1},Rubber);
                    }
                    if(Rigging)Module(Work,I);
                }
                else if(Work.staged)
                {
                    const auto Base=P(Work.local(I,-Work.panelHeight(I)*.5,0.,-1.5));
                    const double H=Base.Z-2.5;
                    Part(FVector(Base.X+12.,Base.Y,H),FVector(61.,Work.panelWidth(I),5.),Timber);
                    for(double D:{-1.,1.})
                        Part(FVector(Base.X+12.,Base.Y+65.*D,H*.5),FVector(41.,6.,H),Iron);
                }
                const auto* Landing=Rigging && G.placement>0. && G.rig.cursor>0?&G.rig.pieces[G.rig.cursor-1]:nullptr;
                const bool Moving=Terrace && I==G.index && !All &&
                    (G.step==Step::Receive || G.step==Step::Carry || G.step==Step::Align);
                Mount(Work,I,Fixed || G.step>=Step::Brace,Rigging?&G.rig:nullptr,Landing,false,FVector::ZeroVector,Moving,1.,
                      Landing && G.placingRoofHook()?std::max(0,G.rig.cursor-G.movingHooks):-1,BatchEnd);
                for(int J=0;J<Work.joints(I,Step::Bolts,BatchEnd);++J)
                {
                    const bool Done=!Rigging || G.rig.done(solar::Part::Bolt,I,J);
                    if(Done || (G.crewLeft<=0. && G.step==Step::Bolts && I==G.index && J==G.fastener))
                        Fastener(Work,I,J,Step::Bolts,Done,FVector::ZeroVector,{},BatchEnd);
                }
            }
            if(Positioned && !Cutaway.cuts(B,I))
            {
                Module(Work,I);
                for(int J=0;J<Work.joints(I,Step::Clamp);++J)
                    if(G.crewLeft<=0. || Fixed || G.step>Step::Clamp || J<G.fastener)
                        Fastener(Work,I,J,Step::Clamp,Fixed || G.step>Step::Clamp || J<G.fastener);
                if(Work.panelSite(I)==solar::Site::Wall)
                {
                    if(Fixed || (G.step>=Step::WallAnchor && G.wallTravel<=0.))
                        for(int J=0;J<4;++J)
                            if(G.crewLeft<=0. || Fixed || G.step>Step::WallAnchor || J<G.fastener)
                                Fastener(Work,I,J,Step::WallAnchor,Fixed || G.step>Step::WallAnchor || J<G.fastener);
                    if(Fixed || G.step>=Step::Brace)
                        for(int J=0;J<2;++J)
                            if(G.crewLeft<=0. || Fixed || J<G.fastener)
                                Fastener(Work,I,J,Step::Brace,Fixed || J<G.fastener);
                }
            }
            const bool Outline=G.editing?!G.landscaping && I==G.selected:I==G.index &&
                (G.step==Step::Frame || G.step==Step::Carry || G.step==Step::Align);
            if(Outline && G.crewLeft<=0.)
            {
                const int Color=G.editing && !B.layoutOK()?0xff543e:Mint;
                for(double S:{-1.,1.})
                    for(double T:{-1.,1.})
                    {
                        const double U=S*(Work.panelHeight(I)*.5+3.), V=T*(Work.panelWidth(I)*.5+3.);
                        const auto Corner=P(Work.local(I,U,V,4.));
                        Beam(Corner,P(Work.local(I,U-15.*S,V,4.)),1.9,Color);
                        Beam(Corner,P(Work.local(I,U,V-15.*T,4.)),1.9,Color);
                    }
            }
            if(Replacing || HidePVLeads) continue; // the upgrade layer owns these leads
            if(G.crewLeft>0. && G.linkView() && !G.linked(I))continue;
            if(G.linkView() && B.branchCount(G.leadPort(I))>1){
                const bool Selected=!G.linked(I) && G.lead==I;
                const bool ShowLeg=G.linked(I) || Selected;
                if(ShowLeg || B.branchLead(G.leadPort(I))==I)
                    Harness(B,I,Selected,false,Selected?solar::routing::BranchPair::travel:0.,
                            false,false,!G.branchView(),!ShowLeg,Selected?G.branchPole:0);
            }
            else if(G.socketVisible(I))
                Harness(B,I,!G.linked(I),false,18.,false,false,true);
            else if((G.editing && !G.landscaping) || G.linked(I) || (G.step==Step::Link && I==G.lead))
                Harness(B,I,(G.editing && G.wiring && I==G.selected) ||
                    (!G.editing && !G.linked(I) && G.step==Step::Link && I==G.lead),G.editing);
        }
        if(G.step==Step::Assembly && !All && G.crewLeft<=0.)
        {
            // Four small corner markers describe the current loose part only.
            // They never imply a point to be pierced in the laminate.
            const auto& Item=G.rig.active();
            const auto At=P(G.target());
            const auto Up=B.tile()?P(B.upAxis(Item.panel)):P(B.run(Item.panel));
            const auto Side=P(B.sideAxis(Item.panel));
            const auto N=B.tile()?P(B.normal(Item.panel)):FVector::UpVector;
            const auto Type=Item.type;
            using PieceType=solar::Part;
            if(Type==PieceType::Stone)
            {
                const auto Cart=P(B.stoneDepot(Item.panel,3))-FVector(0.,0.,14.4);
                Part(Cart+FVector(0.,0.,9.),FVector(37.,36.,3.4),Iron);
                for(double D:{-1.,1.})
                {
                    for(double X:{-13.,13.})
                    {
                        const auto Hub=Cart+FVector(X,D*14.,4.1);
                        Beam(Hub-FVector(0.,1.65,0.),Hub+FVector(0.,1.65,0.),8.2,Rubber,true);
                    }
                    Beam(Cart+FVector(16.,D*15.,9.),Cart+FVector(16.,D*15.,65.),2.1,Alloy,true);
                }
                Beam(Cart+FVector(16.,-15.,65.),Cart+FVector(16.,15.,65.),3.1,Dark,true);
                for(int J=Item.slot+(G.holdingStone?1:0);J<4;++J) Stone(P(B.stoneDepot(Item.panel,J)));
            }
            const double Width=Type==PieceType::Rail?(Item.partner<0?.5*B.panelWidth(Item.panel):B.panelWidth(Item.panel)+1.1):
                Type==PieceType::Stone?11.5:Type==PieceType::ShortRail?15.:
                Type==PieceType::Cable?.5*(B.cableSeat(Item.panel,1)-B.cableSeat(Item.panel,-1)).size():7.;
            const double Length=Type==PieceType::Carrier?.5*(B.foot(Item.panel,1,1)-B.foot(Item.panel,-1,1)).size():Type==PieceType::Stone?13.75:
                Type==PieceType::Rail||Type==PieceType::Cable?3.5:8.;
            for(double S:{-1.,1.}) for(double T:{-1.,1.})
            {
                const auto Corner=At+Up*(S*Length)+Side*(T*Width)+N*1.25;
                Beam(Corner,Corner-Up*(S*std::min(5.,Length*.66)),.87,Mint);
                Beam(Corner,Corner-Side*(T*std::min(8.,Width*.66)),.87,Mint);
            }
        }
        if(G.editing && !G.landscaping && G.selected==B.count)StationSelection(B);
        if(B.park() && G.step>=Step::Manage) ParkArrays(G);
    }

    // Isolate only the hardware being inspected. Occluding walls, the roof skin
    // and later construction stages do not obstruct this cross-section view.
    void Inspection(const solar::Game& G)
    {
        using namespace solarpaint;
        using solar::Step;
        const int I=G.index;
        const auto B=G.working(I);
        const auto Active=G.currentJoint();
        if(G.step==Step::Clamp)
        {
            Module(B,I);
            if(B.tile() || B.balcony()) Mount(B,I);
            if(Active.other>=0)
            {
                Mount(B,Active.other);
                Module(B,Active.other);
            }
            if(B.balcony()){
                const auto Center=FVector(0.,B.center(I).y,B.platform()+126.1);
                Beam(Center-FVector::RightVector*(B.panelWidth(I)*.5),Center+FVector::RightVector*(B.panelWidth(I)*.5),5.,Iron,true);
            }
            if(Active.rear() && !B.balcony())
            {
                const auto At=P(Active.pos);
                const auto R=PoseOf(B,I);
                const double Reach=B.wall()?115.:B.balcony()?10.:5.;
                const auto Center=B.wall()?P(B.local(I,0.,Active.side*B.rackV(I),-1.82)):At-P(Active.axis)*1.38;
                Part(Center,FVector(Reach,B.wall()?3.3:6.5,.51),B.wall()?Shadow:Iron,R);
                if(B.wall()) for(double D:{-1.,1.}) Part(Center+FVector(0,D*1.50,0)+P(Active.axis)*.9,FVector(115.,.28,1.9),Dark,R);
            }
            if(B.fence())
            {
                const auto Top=P(Active.pos);
                const auto Direction=Active.row?P(B.sideAxis(I)):P(B.upAxis(I));
                Beam(Top-P(Active.axis)*4.7-Direction*46.,Top-P(Active.axis)*4.7+Direction*46.,2.3,Iron,true);
            }
        }
        else if(G.step==Step::WallAnchor)
        {
            const auto Bottom=P(B.wallBottom(I,Active.side));
            const auto Top=P(B.wallTop(I,Active.side));
            Part((Top+Bottom)*.5+FVector(4.,0.,0.),FVector(2.8,96.,125.),0xd8c6b0);
            // Cut the active factory slot out of the upright. The bit enters
            // the exposed façade behind it, without touching module or channel.
            const FVector Seat=P(Active.pos)+FVector(1.02,0.,0.);
            const double Upper=Top.Z-Seat.Z-1.,Lower=Seat.Z-Bottom.Z+.7;
            Part(Seat+FVector(0.,0.,1.+Upper*.5),FVector(.4,4.2,Upper),Dark);
            Part(Seat-FVector(0.,0.,1.+Lower*.5),FVector(.4,4.2,Lower),Dark);
            for(double S:{-1.,1.}) Part(Seat+FVector(0.,S*1.4,0.),FVector(.4,1.4,2.),Dark);
            for(double S:{-1.,1.})
                Part((Top+Bottom)*.5+FVector(0.,S*1.9,0.),FVector(4.5,.32,88.8),Shadow);
        }
        else Mount(B,I,G.step==Step::Brace,G.rigging()?&G.rig:nullptr);
        // The buckle is stationary. Rigid fasteners are part of WorkHands so
        // their seat, axial travel and rotation are updated on the same frame.
        if(B.fence()) Fastener(B,I,G.fastener,G.step,true);
        const auto N=P(Active.axis);
        if(B.tile())
        {
            // Project the ratchet view onto the real course grid. A second,
            // flat patch of decorative clay here used to cut through the foot.
            const auto H=B.house();
            const solar::roofhook::Grid Grid(H);
            const auto Pitch=FRotator(H.slope,0.,0.).Quaternion();
            const auto Edge=FVector(H.left,0.,H.edgeZ);
            const auto Anchor=Pitch.UnrotateVector(P(Active.pos)-Edge);
            auto Surface=[&](double X,double Y,double Z){return Edge+Pitch.RotateVector(FVector(X,Y,Z));};
            Part(Surface(Anchor.X,Anchor.Y,-3.9),FVector(383.,383.,1.8),0x6d3b2b,Pitch);
            const int Row0=int(std::floor(Anchor.X/Grid.depth));
            const int Col0=int(std::floor(Anchor.Y/Grid.spacing+.5*Grid.cols));
            static constexpr int Clay[]={0xb65c3b,0xb05a3b,0xab5537,0xb15938,0xb65a39};
            for(int Row=Row0-5;Row<=Row0+5;++Row)
                for(int Col=Col0-6;Col<=Col0+6;++Col)
                {
                    if(Row<0 || Row>=Grid.rows || Col<0 || Col>=Grid.cols)continue;
                    const double U=(Row+.5)*Grid.depth,V=(Col+.5-.5*Grid.cols)*Grid.spacing;
                    ClayPan(Surface(U,V,0.),Pitch,Grid.depth,Grid.spacing,0.,Clay[(Row*3+13*Col)%5]);
                }
        }
        else if(Active.type==solar::Hardware::FootPlate)
        {
            // Deck and rubber pad stay in contact under the support.
            const auto A=P(Active.pos);
            Part(A-N*5.73,FVector(360.,360.,3.),B.roof()?0x787979:0xb1a692);
            for(int K=-3;K<=3;++K)
            {
                Part(A+FVector(K*45.+16.,0.,-4.19),FVector(.54,360.,.08),0x5d5c59);
                Part(A+FVector(0.,K*45.+12.,-4.19),FVector(360.,.49,.08),0x5d5c59);
            }
        }
        else Part(P(Active.pos)-N*48.,FVector(360.,360.,3.),0x3c474e,FQuat::FindBetweenNormals(FVector::UpVector,N));
    }
#include "SolarGarage.inl"
};

void ASolarSet::Driveway(const solar::Build& B,bool Home,bool Charging)
{
    FSolarPainter Painter(*this);
    Painter.Garage(B,Home,Home,Charging);
    Painter.Flush();
}
void ASolarSet::ParkingCamera(const solar::Build& B,FVector& Eye,FRotator& Look)
{
    Eye=FSolarPainter::GarageEye(B);
    Look=(FSolarPainter::GarageFocus(B)-Eye).Rotation();
}

void ASolarSet::Environment(const solar::Build& B)
{
    // Do not generate and diff thousands of identical transforms on every
    // click in the planner, on commissioning or on a same-house reload.
    FSolarExteriorStamp Next(B);
    Next.Scenery=solarlook::Scene.Surroundings;
    if(OpenPans.IsEmpty() && LastExterior.IsSet() && LastExterior.GetValue()==Next) return;
    LastExterior=Next;
    FSolarPainter Painter(*this,true);
    PanCells.Reset();
    OpenPans.Reset();
    Painter.Setting(B);
    Painter.Flush();
}
void ASolarSet::AnimateRoof(const solar::Game& G,double Progress)
{
    if(PanCells.IsEmpty())return;
    using namespace solar::roofhook;
    const auto& O=G.upgrade.offer;
    const bool Work=G.placingRoofHook() && G.stage==solar::Stage::Work && !G.editing;
    const bool Adding=G.upgrade.phase==solar::UpgradePhase::Place && O.addPanel() && O.site==solar::Site::Tile;
    if(!Work && !Adding && OpenPans.IsEmpty())return;
    const double T=Work?1.-G.placement:sequence(Progress,O.quantity,Adding).hook;
    const auto Pose=motion(T);
    TArray<int32,TInlineAllocator<24>> Active;
    auto Open=[&](const solar::Build& B,int I,int Slot)
    {
        const auto Socket=B.fixed(I,Slot,solar::Step::Bolts);
        const auto Seat=locate(B,I,Socket.row*.25*B.panelHeight(I),B.hookPosition(I,Slot%2?1:-1));
        Active.AddUnique(Seat.key());
    };
    if(Pose.lift>0.)
    {
        if(Work)
            for(int K=std::max(0,G.rig.cursor-G.movingHooks);K<G.rig.cursor;++K)
            {
                const auto& Piece=G.rig.pieces[K];
                Open(G.cfg,Piece.panel,Piece.slot);
            }
        else if(Adding)
        {
            auto Next=G.cfg;
            if(solar::retrofit::panelPreview(Next,O))
                for(int I=O.panels;I<Next.count;++I)
                    for(int J=0;J<Next.joints(I,solar::Step::Bolts);++J)Open(Next,I,J);
        }
    }
    const FQuat Swing(FVector::RightVector,Pose.angle);
    auto Apply=[&](int32 Key,bool Moving)
    {
        const auto* ClayTile=PanCells.Find(Key);
        if(!ClayTile)return;
        for(int Group=0;Group<2;++Group)
        {
            auto* Batch=Batches.Find(ClayTile->Tint|(Group<<24));
            if(!Batch || !*Batch)continue;
            for(int K=0;K<2;++K)
            {
                FTransform At=ClayTile->Rest[Group*2+K];
                if(Moving)
                {
                    At.SetRotation(Swing*At.GetRotation());
                    At.SetLocation(ClayTile->Hinge+Swing.RotateVector(At.GetLocation()-ClayTile->Hinge)+
                                   ClayTile->Up*Pose.slide+ClayTile->Normal*Pose.lift);
                }
                (*Batch)->UpdateInstanceTransform((Group?ClayTile->Roll:ClayTile->Plate)+K,At,false,false,true);
            }
            (*Batch)->MarkRenderInstancesDirty();
        }
    };
    for(int32 Key:OpenPans)if(!Active.Contains(Key))Apply(Key,false);
    OpenPans.Reset();
    for(int32 Key:Active){ Apply(Key,true); OpenPans.Add(Key); }
}
void ASolarSet::Additions(const solar::Game& G)
{
    // Editable scenery shares the yard's precipitation, but owns no light.
    FSolarPainter Painter(*this,true);
    Painter.Scenery(G);
    Painter.Flush();
}
// Keep the installed electronics in their actual mounting frame. Use a
// separate stage so an indoor wall or the back of a module never hides a swap.
void ASolarSet::LabProduct(const solar::Game& G)
{
    FSolarPainter Painter(*this);
    const auto& B=G.cfg;
    Painter.Equipment(G,true);
    const auto Basis=solarpaint::Tilt(B.inclination(B.unitAnchor().face));
    // The test bench shows the actual support plane, including the drop
    // under MAX's level tray. Otherwise the slope would cut through it.
    const auto Ground=B.solarbankMax() && !B.maxWallMount()?
        solarpaint::P(B.surface(B.unitAnchor()))-Basis.GetAxisZ()*4.:solarpaint::P(B.unitAt(0.,0.,-4.));
    Painter.Part(Ground,FVector(10000.,10000.,8.),0xf2f7fc,Basis);
    if(B.maxWallMount())
        Painter.Part(solarpaint::P(B.unitAt(26.5,0.,74.)),FVector(4.,134.,148.),0x9ca6af,Basis);
    Painter.Flush();
}
void ASolarSet::Installation(const solar::Game& G,bool Cover,bool HidePVLeads)
{
    FSolarPainter Painter(*this,G);
    const auto& O=G.upgrade.offer;
    if(O.addPanel() && (G.upgrade.phase==solar::UpgradePhase::Reconnect || G.upgrade.phase==solar::UpgradePhase::Test)
       && (O.y2 || O.y3 || solar::routing::solix(G.cfg))){
        // Expose the new socket pairs and move existing leads onto any new
        // adapter in the preview. Commit only after the final test.
        auto View=G;
        if(solar::retrofit::panelPreview(View.cfg,O)) Painter.Build(View,Cover,G.cfg.count);
        else Painter.Build(G,Cover);
    }else if(O.addPanel() && O.site==solar::Site::Tile && G.upgrade.phase>=solar::UpgradePhase::Place &&
             G.upgrade.phase<=solar::UpgradePhase::Test){
        // Use the joined row for the old end caps during mounting too.
        // Leave the actual string routing untouched until reconnection.
        auto Next=G.cfg;
        const bool Joined=solar::retrofit::panelPreview(Next,O);
        Painter.Build(G,Cover,-1,HidePVLeads,Joined?&Next:nullptr);
    }else Painter.Build(G,Cover,-1,HidePVLeads);
    Painter.Flush();
}
// The HUD scales to the shorter viewport dimension. Reproduce the same
// transform here for picking on 16:9, narrower and ultrawide viewports.
static double PanelPlanFocal(const ASolarPawn& Pawn)
{
    int32 W=0,H=0;
    if(auto* PC=Cast<APlayerController>(Pawn.GetController()))PC->GetViewportSize(W,H);
    const double HalfWidth=W>0 && H>0?.5*W/std::min(W/1440.,H/810.):720.;
    return HalfWidth/std::tan(26.*solar::rad);
}
void ASolarSet::UpgradeScene(const ASolarPawn& Pawn)
{
    const auto& G=Pawn.Session;
    FSolarPainter Painter(*this,G);
    const bool Relocating=Pawn.UpgradePlan==solar::movePanelScreen;
    if(Pawn.UpgradePlan==1 || Pawn.UpgradePlan==2 || Relocating){
        auto View=G.cfg;
        solar::UpgradeOffer O;
        if(FSolarPainter::DraftLayout(Pawn,View,O)){
            if(Relocating)
            {
                auto Trial=MakeUnique<solar::Game>(G);
                Trial->cfg=View;
                Painter.Build(*Trial,false);
            }
            Painter.PanelPlan(View,O,Pawn.UpgradePanelSlot,Pawn.UpgradePlan==2,Pawn.UpgradeError,Relocating);
            Painter.Flush(true);
            return;
        }
    }
    if(!Painter.ACStoreUpgrade(Pawn) && !Painter.Replacement(Pawn) && !Painter.PanelUpgrade(G,Pawn.UpgradeT))
        Painter.UpgradeScene(G,Pawn.UpgradeT);
    Painter.Flush(true);
}
// Use the very same orbit for the image and the mouse ray. Never rotate
// the mounting surface or the cable coordinates when moving the camera.
static void OrbitShop(const ASolarPawn& Pawn,FVector Pivot,FVector& Eye,FRotator& Look)
{
    if(Pawn.ShopYaw==0. && Pawn.ShopPitch==0. && Pawn.ShopZoom==1. && Pawn.ShopPan.IsZero()) return;
    const double Range=(Eye-Pivot).Size()*Pawn.ShopZoom;
    Look.Yaw+=Pawn.ShopYaw;
    Look.Pitch=FMath::Clamp(Look.Pitch-Pawn.ShopPitch,-88.5,Pawn.UpgradePlan?-4.:18.);
    Pivot+=Look.RotateVector(FVector(0.,-Pawn.ShopPan.X,Pawn.ShopPan.Y))*Range/PanelPlanFocal(Pawn);
    Eye=Pivot-Look.Vector()*Range;
}
static void OrbitPlan(const ASolarPawn& Pawn,FSolarPainter::FPanelPlanFrame& Frame)
{
    auto Look=(Frame.Aim-Frame.Eye).Rotation();
    OrbitShop(Pawn,Frame.Aim,Frame.Eye,Look);
    Frame.Back=-Look.Vector();
    Frame.Across=Look.RotateVector(FVector::RightVector);
    Frame.Top=Look.RotateVector(FVector::UpVector);
}
void ASolarSet::UpgradeCamera(const ASolarPawn& Pawn,FVector& Eye,FRotator& Look)
{
    const auto& G=Pawn.Session;
    if(Pawn.UpgradePlan==1 || Pawn.UpgradePlan==2 || Pawn.UpgradePlan==solar::movePanelScreen){
        auto View=G.cfg;
        solar::UpgradeOffer O;
        if(FSolarPainter::DraftLayout(Pawn,View,O)){
            const FSolarPainter::FPanelPlanFrame Frame(View,O,Pawn.UpgradePlan==2,PanelPlanFocal(Pawn));
            Eye=Frame.Eye;
            Look=(Frame.Aim-Eye).Rotation();
            OrbitShop(Pawn,Frame.Aim,Eye,Look);
            return;
        }
    }
    FVector Pivot;
    if(!FSolarPainter::ACStoreCamera(Pawn,Eye,Look,Pivot) &&
       !FSolarPainter::ReplacementCamera(Pawn,Eye,Look,Pivot) &&
       !FSolarPainter::PanelUpgradeCamera(G,Pawn.UpgradeT,Eye,Look,Pivot,Pawn.UpgradeSpot))
        FSolarPainter::UpgradeCamera(G,Pawn.UpgradeT,Eye,Look,Pivot,Pawn.UpgradeSpot,Pawn.UpgradeAngle);
    OrbitShop(Pawn,Pivot,Eye,Look);
}
bool solarupgrade::plugPoint(const ASolarPawn& Pawn,double& X,double& Y)
{
    const auto& U=Pawn.Session.upgrade;
    if(U.phase!=solar::UpgradePhase::Reconnect || !U.offer.pair() ||
       U.links>=U.offer.connections() || Pawn.UpgradeT>0. || Pawn.UpgradeError) return false;
    FVector Eye;
    FRotator Look;
    ASolarSet::UpgradeCamera(Pawn,Eye,Look);
    const auto At=FSolarPainter::ServicePort(Pawn.Session)+FSolarPainter::LoosePlug()-FVector(2.,0.,0.);
    const auto LocalPoint=Look.UnrotateVector(At-Eye);
    if(LocalPoint.X<=1.) return false;
    const double Focal=PanelPlanFocal(Pawn);
    X=720.+LocalPoint.Y*Focal/LocalPoint.X;
    Y=405.-LocalPoint.Z*Focal/LocalPoint.X;
    return X>354. && X<1022. && Y>130. && Y<700.;
}
int ASolarSet::UpgradePanelHit(const ASolarPawn& Pawn,double X,double Y)
{
    if(Pawn.UpgradePlan!=1 && Pawn.UpgradePlan!=solar::movePanelScreen)return -1;
    auto View=Pawn.Session.cfg;
    solar::UpgradeOffer O;
    if(!FSolarPainter::DraftLayout(Pawn,View,O))return -1;
    FSolarPainter::FPanelPlanFrame Frame(View,O,false,PanelPlanFocal(Pawn));
    OrbitPlan(Pawn,Frame);
    return Frame.Hit(View,O,X,Y,Pawn.UpgradePlan==solar::movePanelScreen);
}
bool ASolarSet::UpgradePanelPoint(const ASolarPawn& Pawn,double X,double Y,solar::Anchor& At)
{
    if(Pawn.UpgradePlan!=1 && Pawn.UpgradePlan!=solar::movePanelScreen)return false;
    auto View=Pawn.Session.cfg;
    solar::UpgradeOffer O;
    if(!FSolarPainter::DraftLayout(Pawn,View,O))return false;
    FSolarPainter::FPanelPlanFrame Frame(View,O,false,PanelPlanFocal(Pawn));
    OrbitPlan(Pawn,Frame);
    return Frame.Point(View,O.panels+std::clamp(Pawn.UpgradePanelSlot,0,O.quantity-1),X,Y,At);
}
bool ASolarSet::StreamFreight()
{
#if !UE_BUILD_SHIPPING
    static const bool Enabled=!FParse::Param(FCommandLine::Get(),TEXT("SolarLegacyFreight"));
    return Enabled;
#else
    return true;
#endif
}
void ASolarSet::Freight(const solar::Build& B,const solar::Order& Bill,double Progress,double Opening)
{
    static const bool Measure=FParse::Param(FCommandLine::Get(),TEXT("SolarPerf"));
    const double Begin=Measure?FPlatformTime::Seconds():0.;
    FSolarPainter Painter(*this);
    Painter.Freight(B,Bill,Progress,Opening);
    Painter.Flush(true);
    // Hidden pre-roll may be followed immediately by the first moving shot.
    // Do not feed a fictitious backwards jump to temporal anti-aliasing.
    if(IsHidden()) PreviousPoseFrame=0;
    if(!Measure || Opening>0.) return;
    const double Elapsed=(FPlatformTime::Seconds()-Begin)*1000.;
    if(IsHidden())
    {
        UE_LOG(LogTemp,Display,TEXT("SolarPerf preload t=%.4f ms=%.3f batches=%d"),Progress,Elapsed,Painter.ResizedGroups);
        return;
    }
    ++FreightFrames;
    FreightReused+=int32(Painter.ReusedTruck);
    FreightResizes+=Painter.ResizedGroups;
    FreightMs+=Elapsed;
    if(Elapsed>FreightMaxMs){ FreightMaxMs=Elapsed; FreightPeakAt=Progress; }
    if(Progress>=1.)
        UE_LOG(LogTemp,Display,TEXT("SolarPerf delivery optimized=%d frames=%d reused=%d resized=%d meanMs=%.4f peakMs=%.4f peakT=%.4f totalMs=%.3f"),
            int32(StreamFreight()),FreightFrames,FreightReused,FreightResizes,FreightMs/FreightFrames,FreightMaxMs,FreightPeakAt,FreightMs);
}
void ASolarSet::Hands(const solar::Game& G,FVector Eye,FRotator Look,double Phase,FTransform PanelPose,FTransform ToolPose)
{
    FSolarPainter Painter(*this,G);
    Painter.WorkHands(G,Eye,Look,Phase,PanelPose,ToolPose);
    Painter.Flush(true);
}
void ASolarSet::ACConnection(const solar::Game& G)
{
    const FVector Origin(0.,0.,6000.);
    FSolarPainter Painter(*this);
    Painter.ACAssembly(Origin,G.ac.slide,G.ac.test,G.acProfessional(),true,G.ac.failed);
    Painter.Flush(true);
}
// Thin snow collecting on the downslope lip. Keep the same patches as
// they shrink, without rebuilding the household or the array every frame.
#include "SolarWeather.inl"

void ASolarSet::SnowLayer(const solar::Build& B,double Cover)
{
    FSolarPainter Painter(*this);
    for(int I=0;I<B.count;++I)
    {
        const FQuat Tilt=FSolarPainter::PoseOf(B,I);
        const FVector C=solarpaint::P(B.center(I));
        const double H=B.panelHeight(I), W=B.panelWidth(I);
        FRandomStream R(257+I*99);
        for(int J=0;J<29;++J)
        {
            const double T=(J+.5)/29.;
            const double Patch=.75+.21*std::sin(T*17.+I)+R.FRandRange(-.16f,.16f);
            const double Depth=H*(.006+.129*Cover)*Patch, Width=.083*W;
            const double X=-.49*H+.485*Depth;
            const double Y=(T-.5)*(W-Width);
            const double Z=(B.flex()?.16:1.41)+.12*Cover;
            const auto Place=[&](double A,double V,double D,double L,double K,int Color)
            {
                Painter.Part(C+Tilt.RotateVector(FVector(A,V,Z)),FVector(D,L,K),Color,Tilt,2);
            };
            Place(X,Y,Depth,Width,Cover*.64+.09,0xd3e0ee);
            if(J%2==0) Place(X-.08*Depth,Y,.86*Depth,.88*Width,Cover*.87+.12,0xedf5ff);
            if(Cover>.28 && R.FRand()>.58f)
                Place(X+.64*Depth,Y,.15*Depth,.3*Width,Cover*.97+.08,0xe2edff);
        }
    }
    Painter.Flush();
}
void ASolarSet::Apartment(const solar::Game& G,const solar::Life& Life,solar::Face Floor,bool Service)
{
    FSolarPainter Painter(*this,G);
    Painter.Rooms(G,Life,Floor);
    // The house is planned before a PV unit is chosen.
    if(G.houseEdit.active){Painter.Flush();return;}
    const auto& B=G.cfg;
    if(Service || (solar::routing::solix(B) && (G.linkView() || G.mountView()))) Painter.ClearServiceView(B);
    const bool Selecting=G.editing && !G.landscaping && G.selected==B.count;
    if(B.balcony() && Floor==solar::Face::OG && Selecting){
        Painter.ApartmentBalcony(B,true);
        for(int I=0;I<B.count;++I)if(B.panelSite(I)==solar::Site::Balcony){
            Painter.Mount(B,I);
            Painter.Module(B,I);
            if(B.unitAnchor().face==Floor)Painter.Harness(B,I,true,true);
        }
    }
    if(B.unitAnchor().face==Floor && !(G.upgrade.offer.includesMeter() &&
        G.upgrade.phase>=solar::UpgradePhase::Isolate && G.upgrade.phase<solar::UpgradePhase::Done)){
        Painter.Equipment(G,G.editing || G.finished());
        if(G.live() && !G.editing && !G.acProfessional()) Painter.ACEquipmentLead(B);
        if(G.linkView()) for(int I=0;I<B.count;++I){
            if(!G.socketVisible(I)) continue;
            const bool Shared=B.branchCount(G.leadPort(I))>1;
            Painter.Harness(B,I,!G.linked(I),false,Shared?0.:18.,false,false,true,Shared);
        }
        else if(solar::routing::solix(B) && !Selecting && !G.editing)
            for(int I=0;I<B.count;++I)
                if(G.live() || G.linked(I)) Painter.Harness(B,I,false,false);
        if(Selecting)Painter.StationSelection(B);
    }
    Painter.Flush();
}
void ASolarSet::MobilePanel(const solar::Build& B,int PanelIndex)
{
    const int I=std::clamp(PanelIndex,0,std::max(0,B.count-1));
    FSolarPainter Painter(*this);
    Painter.Panel(B,FVector::ZeroVector,FQuat::Identity,I);
    if(B.balcony())for(int Side:{-1,1})
        Painter.BalconyBack(B,I,FVector::ZeroVector,FQuat::Identity,Side,true,true);
    Painter.Flush();
}
void ASolarSet::LooseStone()
{
    FSolarPainter Painter(*this);
    Painter.Stone(FVector::ZeroVector);
    Painter.Flush();
}
void ASolarSet::Carriage(const solar::Build& B,int PanelIndex)
{
    const int I=std::clamp(PanelIndex,0,std::max(0,B.count-1));
    using namespace solarpaint;
    FSolarPainter Painter(*this);
    const double Bottom=-B.panelHeight(I)*.5-2.;
    Painter.Box(-16.,0.,Bottom,42.,B.panelWidth(I)+7.,4.7,Iron);
    Painter.Box(3.,0.,Bottom+4.,3.,B.panelWidth(I)+7.,7.,Gold);
    for(double Y:{-36.,36.})
    {
        Painter.Box(-32.,Y,Bottom+55.,12.,16.,117.,Dark);
        Painter.Box(-23.,Y,Bottom+45.,5.,8.,87.,Gold);
        for(double Z:{Bottom+8.,Bottom+88.})
            Painter.Beam(FVector(-34.,Y-10.,Z),FVector(-34.,Y+10.,Z),12.,Alloy,true);
    }
    Painter.Flush();
}
void ASolarSet::CloseUp(const solar::Game& G)
{
    FSolarPainter Painter(*this);
    Painter.Inspection(G);
    Painter.Flush();
}
void ASolarSet::Driver()
{
    if(!Batches.IsEmpty()) return;
    using namespace solarpaint;
    FSolarPainter Painter(*this);
    if(Painter.HasModel(27) && Painter.HasModel(28))
    {
        Painter.Model(27,FVector::ZeroVector,FQuat::Identity);
        Painter.Model(28,FVector::ZeroVector,FQuat::Identity);
        Painter.Flush();
        return;
    }
    // A handheld hex ratchet. The tool origin is the centre of its socket.
    Painter.Beam(FVector(-2.6,0,0),FVector(.16,0,0),1.86,Alloy,true);
    Painter.Beam(FVector(-1.7,0,0),FVector(-1.28,0,0),1.94,Iron,true);
    Painter.Beam(FVector(-3.78,0,0),FVector(-2.37,0,0),3.49,Iron,true);
    Painter.Beam(FVector(-3.91,0,0),FVector(-3.79,0,0),2.51,Rubber,true);
    Painter.Box(-3.2,0.,1.04,1.05,1.06,1.22,Alloy);
    Painter.Beam(FVector(-3.11,.83,0),FVector(-3.11,9.,0),1.69,Alloy);
    Painter.Beam(FVector(-3.11,8.,0),FVector(-3.11,18.,0),2.69,Blue,true);
    Painter.Beam(FVector(-3.11,8.2,0),FVector(-3.11,8.66,0),2.81,Gold,true);
    for(int I=0;I<8;++I) Painter.Beam(FVector(-3.11,10.+I*.88,0),FVector(-3.11,10.17+I*.88,0),2.78,Rubber,true);
    Painter.Flush();
}

#if __has_include("SolarProductPainter.inl")
#include "SolarProductPainter.inl"
#endif
#if __has_include("SolarOverlapPainter.inl")
#include "SolarOverlapPainter.inl"
#endif
