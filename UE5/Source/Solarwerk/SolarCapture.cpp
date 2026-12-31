#include "SolarRuntime.h"
#include "SolarLocalPicker.h"
#include "SolarAdvisor.h"
#include "SolarSelection.h"
#include "SolarLibraryControls.h"
#include "SolarLibrarySpecs.h"
#include "SolarLibraryStudio.h"
#include "SolarUpgradePlug.h"
#include "SolarWidth.h"
#include "SolarEconomics.h"
#include "SolarPhoto.h"
#include "SolarDayGrade.h"
#include "SolarLabWeather.h"
#include "SolarLunar.h"
#include "SolarLook.h"
#if __has_include("ProductOverlapCases.h") && __has_include("SolarOverlaps.inl")
#include "ProductOverlapCases.h"
#endif
#include "SolarFreightView.h"

#include "ContentStreaming.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraTypes.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/EngineVersion.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
namespace solarreturns {const solar::gridcharge::Comparison* GridYear(const ASolarPawn& Pawn);}
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#include "ShaderCompiler.h"
#endif

namespace solarcapture
{
constexpr int32 MovieRate=24, MovieFrames=MovieRate*33;
constexpr int32 StudyRate=48, StudySpan=StudyRate*4;
int32 StudyAdvance()
{
    static const int32 Advance=FParse::Param(FCommandLine::Get(),TEXT("SolarStudyCheck"))?16:1;
    return Advance;
}
constexpr int32 StudyShots[]={25,24,1,1,1,1,15,17,25};
constexpr int32 StudyFrames=StudySpan*UE_ARRAY_COUNT(StudyShots);
constexpr const TCHAR* Views[]={
    TEXT("empty"),TEXT("house"),TEXT("roof"),TEXT("balcony"),TEXT("wire"),TEXT("plan"),TEXT("dusk"),
    TEXT("arrival"),TEXT("lift"),TEXT("yard"),TEXT("unpack"),
    TEXT("cart"),TEXT("unboxing"),TEXT("solar"),TEXT("success"),
    TEXT("menu"),TEXT("bungalow"),TEXT("duplex"),TEXT("townhouse"),TEXT("apartment"),TEXT("villa"),TEXT("career"),
    TEXT("ladder"),TEXT("hoist"),TEXT("clamp"),TEXT("phone"),TEXT("careerEnd"),TEXT("night"),
    TEXT("portrait"),TEXT("tiller"),TEXT("stride"),TEXT("canopy"),TEXT("valley"),
    TEXT("frontage"),TEXT("threshold"),TEXT("frontage-evening"),TEXT("threshold-evening"),TEXT("street"),TEXT("terrace"),
    TEXT("sunrise"),TEXT("noon"),TEXT("overcast"),TEXT("rain"),TEXT("late"),TEXT("blue"),TEXT("midnight"),
    TEXT("snow"),TEXT("street-late"),TEXT("street-rain"),TEXT("garden-light"),TEXT("street-blue"),TEXT("street-night"),TEXT("street-wet")
};
constexpr int32 Base=int32(solar::photo::View::Count), Count=Base+46;
static_assert(UE_ARRAY_COUNT(Views)==Count);

bool LocatePart(AActor* Owner,FName Mesh,FTransform& Transform)
{
    if(!Owner) return false;
    TInlineComponentArray<UInstancedStaticMeshComponent*> Instances(Owner);
    for(auto* Component:Instances)
    {
        if(Component->GetStaticMesh() && Component->GetStaticMesh()->GetFName()==Mesh &&
           Component->GetInstanceTransform(0,Transform,true)) return true;
    }
    return false;
}

// A screenshot request can be consumed before its file is ready. Require
// the PNG header, actual dimensions and full end chunk in the new run folder.
bool HasPng(const FString& Path,FIntPoint& Dimensions)
{
    if(IFileManager::Get().FileSize(*Path)<45) return false;
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*Path) || Bytes.Num()<45) return false;
    constexpr uint8 Signature[]={137,80,78,71,13,10,26,10};
    constexpr uint8 End[]={0,0,0,0,73,69,78,68,174,66,96,130};
    if(FMemory::Memcmp(Bytes.GetData(),Signature,sizeof(Signature)) ||
       FMemory::Memcmp(Bytes.GetData()+Bytes.Num()-sizeof(End),End,sizeof(End))) return false;
    auto Read=[&](int Offset)
    {
        return int32((uint32(Bytes[Offset])<<24)|(uint32(Bytes[Offset+1])<<16)|
                     (uint32(Bytes[Offset+2])<<8)|uint32(Bytes[Offset+3]));
    };
    Dimensions=FIntPoint(Read(16),Read(20));
    return Dimensions.X>0 && Dimensions.Y>0;
}
}

bool ASolarPawn::StartCapture()
{
    // SolarRun replays request viewport screenshots independently. Leave the
    // preset renderer disarmed unless -SolarCapture explicitly selects a run.
    CaptureIndex=-1;
    CaptureLimit=0;
    CaptureStart=0.;
    // Do not quit a regular editor process or a Play-In-Editor session.
    if(GetWorld()->WorldType!=EWorldType::Game) return false;
    FString Chosen;
    const TCHAR* Args=FCommandLine::Get();
    if(!FParse::Value(Args,TEXT("-SolarCapture="),Chosen)) return false;
    if(FParse::Param(Args,TEXT("SolarMiniatur"))) solarlook::ChoosePicture(1);
    FString Destination;
    if(FParse::Value(Args,TEXT("-SolarDelivery="),Destination))
        for(int i=0;i<solar::delivery::countryCount;++i)
            if(Destination==UTF8_TO_TCHAR(solar::delivery::countries[i].code))
                solar::delivery::selectRelative(i-solar::delivery::countryIndex());
    CanSave=CareerMode=false;
    CaptureIndex=0;
    CaptureLimit=solarcapture::Count;
    CaptureGroup=0;
    if(Chosen==TEXT("umwelt")) { CaptureGroup=1; CaptureLimit=6; }
    else if(Chosen==TEXT("himmeltest")) { CaptureGroup=17; CaptureLimit=4; }
    else if(Chosen==TEXT("sonnentest")) { CaptureGroup=16; CaptureIndex=8; CaptureLimit=12; }
    else if(Chosen==TEXT("mondtest")) { CaptureGroup=16; CaptureLimit=8; }
    else if(Chosen==TEXT("nebeltest")) { CaptureGroup=15; CaptureLimit=8; }
    else if(Chosen==TEXT("lichtvergleich")) { CaptureGroup=14; CaptureLimit=26; }
    else if(Chosen==TEXT("guide")) { CaptureGroup=13; CaptureLimit=10; }
    else if(Chosen==TEXT("firstroom")) { CaptureGroup=10; CaptureLimit=4; }
    else if(Chosen==TEXT("firstadvice")) { CaptureGroup=8; CaptureLimit=2; }
    else if(Chosen==TEXT("firsttariff")) { CaptureGroup=8; CaptureIndex=6; CaptureLimit=7; }
    else if(Chosen==TEXT("firstsite")) { CaptureGroup=13; CaptureIndex=17; CaptureLimit=18; }
    else if(Chosen==TEXT("firstplan")) { CaptureIndex=int32(solar::photo::View::Plan); CaptureLimit=CaptureIndex+1; }
    else if(Chosen==TEXT("firstmarket")) { CaptureGroup=8; CaptureIndex=20; CaptureLimit=21; }
    else if(Chosen==TEXT("moretips")) { CaptureGroup=13; CaptureIndex=10; CaptureLimit=17; }
    else if(Chosen==TEXT("shadecheck")) { CaptureGroup=13; CaptureIndex=7; CaptureLimit=10; }
    else if(Chosen==TEXT("courier")) { CaptureGroup=9; CaptureIndex=13; CaptureLimit=15; }
    else if(Chosen==TEXT("pruefung")) { CaptureGroup=2; CaptureLimit=7; }
    else if(Chosen==TEXT("produkte")) { CaptureGroup=3; CaptureLimit=1; }
    else if(Chosen==TEXT("ueberschneidung")) { CaptureGroup=4; CaptureLimit=10; }
    else if(Chosen==TEXT("innen")) { CaptureGroup=5; CaptureLimit=10; }
    else if(Chosen==TEXT("abnahme")) { CaptureGroup=6; CaptureLimit=11; }
    else if(Chosen==TEXT("optimieren")) { CaptureGroup=7; CaptureLimit=17; }
    else if(Chosen==TEXT("rack")) { CaptureGroup=7; CaptureIndex=5; CaptureLimit=7; }
    else if(Chosen==TEXT("beratung")) { CaptureGroup=8; CaptureLimit=15; }
    else if(Chosen==TEXT("dock")) { CaptureGroup=9; CaptureLimit=13; }
    else if(Chosen==TEXT("handover")) { CaptureGroup=9; CaptureIndex=13; CaptureLimit=22; }
    else if(Chosen==TEXT("wohnraum")) { CaptureGroup=10; CaptureLimit=8; }
    else if(Chosen==TEXT("masse")) { CaptureGroup=10; CaptureIndex=8; CaptureLimit=14; }
    else if(Chosen==TEXT("doorways")) { CaptureGroup=10; CaptureIndex=14; CaptureLimit=19; }
    else if(Chosen==TEXT("raumweit")) { CaptureGroup=10; CaptureIndex=19; CaptureLimit=22; }
    else if(Chosen==TEXT("liste")) { CaptureGroup=12; CaptureIndex=27; CaptureLimit=35; }
    else if(Chosen==TEXT("report")) { CaptureGroup=12; CaptureIndex=34; CaptureLimit=35; }
    else if(Chosen==TEXT("hub")) { CaptureGroup=9; CaptureIndex=22; CaptureLimit=28; }
    else if(Chosen==TEXT("wires")) { CaptureGroup=7; CaptureIndex=17; CaptureLimit=20; }
    else if(Chosen==TEXT("hb4020")) { CaptureGroup=12; CaptureIndex=24; CaptureLimit=27; }
    else if(Chosen==TEXT("ansichten")) { CaptureGroup=12; CaptureIndex=15; CaptureLimit=24; }
    else if(Chosen==TEXT("kern")) { CaptureGroup=7; CaptureLimit=5; }
    else if(Chosen==TEXT("auswahl")) { CaptureGroup=8; CaptureIndex=15; CaptureLimit=25; }
    else if(Chosen==TEXT("steckdose")) { CaptureGroup=11; CaptureLimit=3; }
    else if(Chosen==TEXT("zusatz")) { CaptureGroup=7; CaptureIndex=8; CaptureLimit=9; }
    else if(Chosen==TEXT("ausbau")) { CaptureGroup=7; CaptureIndex=6; CaptureLimit=7; }
    else if(Chosen==TEXT("rechnung")) { CaptureGroup=8; CaptureIndex=7; CaptureLimit=10; }
    else if(Chosen==TEXT("betrieb")) { CaptureGroup=12; CaptureLimit=10; }
    else if(Chosen==TEXT("garten")) { CaptureGroup=12; CaptureIndex=10; CaptureLimit=13; }
    else if(Chosen==TEXT("aufstieg")) { CaptureGroup=12; CaptureIndex=13; CaptureLimit=15; }

    else if(Chosen.Equals(TEXT("freightfilm"),ESearchCase::IgnoreCase)) CaptureLimit=solarcapture::MovieFrames;
    else if(Chosen.Equals(TEXT("werkfilm"),ESearchCase::IgnoreCase)) CaptureLimit=solarcapture::StudyFrames;
    else if(Chosen.Equals(TEXT("finale"),ESearchCase::IgnoreCase)) { CaptureIndex=solarcapture::Base+19; CaptureLimit=CaptureIndex+2; }
    else if(Chosen.Equals(TEXT("bench"),ESearchCase::IgnoreCase)) { CaptureIndex=solarcapture::Base+15; CaptureLimit=solarcapture::Base+26; }
    else if(Chosen.Equals(TEXT("craft"),ESearchCase::IgnoreCase)) { CaptureIndex=solarcapture::Base+21; CaptureLimit=solarcapture::Base+26; }
    else if(Chosen.Equals(TEXT("exteriors"),ESearchCase::IgnoreCase)) { CaptureIndex=solarcapture::Base+24; CaptureLimit=CaptureIndex+8; }
    else if(Chosen.Equals(TEXT("lightstudy"),ESearchCase::IgnoreCase)) CaptureIndex=solarcapture::Base+32;
    else if(Chosen.Equals(TEXT("truck"),ESearchCase::IgnoreCase)) { CaptureIndex=solarcapture::Base; CaptureLimit=CaptureIndex+4; }
    else if(!Chosen.Equals(TEXT("all"),ESearchCase::IgnoreCase))
    {
        while(CaptureIndex<CaptureLimit &&
              !Chosen.Equals(solarcapture::Views[CaptureIndex],ESearchCase::IgnoreCase)) ++CaptureIndex;
        if(CaptureIndex==CaptureLimit) { StopCapture(TEXT("Unknown -SolarCapture view.")); return true; }
        CaptureLimit=CaptureIndex+1;
    }
    MissingMaterials=ASolarSet::MissingSurfaces();
    if(!MissingMaterials.IsEmpty() && !FParse::Param(Args,TEXT("SolarAllowFallback")))
    {
        UE_LOG(LogTemp,Error,TEXT("SolarCapture missing materials: %s"),*MissingMaterials);
        StopCapture(TEXT("Prepare the surfaces with Play.cmd first."));
        return true;
    }
    const FString Run=FDateTime::UtcNow().ToString(TEXT("%Y%m%d-%H%M%S-"))+
        FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(12);
    CaptureFolder=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ScreenShotDir(),
        MissingMaterials.IsEmpty()?TEXT("Solarwerk"):TEXT("Solarwerk-Fallback"),Run));
    if(!IFileManager::Get().MakeDirectory(*CaptureFolder,true))
    {
        StopCapture(TEXT("Unable to create the screenshot directory."));
        return true;
    }
    UE_LOG(LogTemp,Display,TEXT("SolarCapture output: %s"),*CaptureFolder);
    CaptureReport=TEXT("view,engine,width,height,camera_x_cm,camera_y_cm,camera_z_cm,pitch,yaw,hfov,items,wire_m,warmup_frames,sun_elevation_deg,sun_yaw_deg,missing_materials\n");
    SetCaptureFrame();
    return true;
}

// Shared catalogue soft boxes. Only an offscreen capture can replace the sun.
// The key casts the grounding shadow. Soft boxes describe the enamel edges,
// grained plastic, glass and bare aluminium through the live material BRDF.
static void SolarStudio(ASolarSet* Sky,ASolarSet& Stage,const FRotator& Pose,
    const FVector& Center,double Span)
{
    TInlineComponentArray<UDirectionalLightComponent*> Suns;
    if(Sky) Sky->GetComponents(Suns);
    for(auto* Source:Suns) if(Source->Intensity>1.f)
    {
        Source->SetWorldRotation(Pose.RotateVector(FVector(1.,.52,-1.62)).Rotation());
        Source->SetLightSourceAngle(13.f);
        Source->SetIntensity(33500.f);
        Source->SetLightColor(FLinearColor(1.f,.985f,.968f));
    }
    TInlineComponentArray<URectLightComponent*> Boxes(&Stage);
    // Keep source solid angles and incident illuminance independent of scale.
    // The local axes follow the enclosure. Z is up and -X faces the viewer.
    const double Size=FMath::Max(36.,Span);
    auto Box=[&](int32 Index,FVector Offset,float W,float H,float Lux,FLinearColor Tone)
    {
        const FVector Delta=Pose.RotateVector(Offset*Size);
        URectLightComponent* Lamp=Boxes.IsValidIndex(Index)?Boxes[Index]:NewObject<URectLightComponent>(&Stage);
        if(!Lamp->IsRegistered())
        {
            Lamp->SetMobility(EComponentMobility::Movable);
            Lamp->SetIntensityUnits(ELightUnits::Candelas);
            Lamp->SetCastShadows(false);
            Lamp->SetVolumetricScatteringIntensity(0.f);
            Lamp->RegisterComponent();
        }
        Lamp->SetWorldLocationAndRotation(Center+Delta,(-Delta).Rotation());
        Lamp->SetLightColor(Tone);
        Lamp->SetSourceWidth(float(Size*W));
        Lamp->SetSourceHeight(float(Size*H));
        Lamp->SetAttenuationRadius(float(Size*7.));
        Lamp->SetIntensity(float(Delta.SizeSquared()*.0001)*Lux);
    };
    Box(0,{-2.15,-.48,.46},1.95f,1.58f,13600.f,FLinearColor(1.f,.99f,.98f));
    Box(1,{-.05,2.1,1.28},1.58f,2.2f,9100.f,FLinearColor(.89f,.96f,1.f));
    Box(2,{1.44,.36,1.58},2.1f,.84f,17800.f,FLinearColor(.96f,.975f,1.f));
}

// Same four emitters for interactive catalogue views and comparison.
URectLightComponent* SolarPreviewRig(ASolarSet& Stage,const FRotator& Pose,
    const FVector& Center,double Span,double AngleDeg)
{
    SolarStudio(nullptr,Stage,Pose,Center,Span);
    TInlineComponentArray<URectLightComponent*> Boxes(&Stage);
    auto* Strip=Boxes.IsValidIndex(3)?Boxes[3]:NewObject<URectLightComponent>(&Stage);
    const double Size=FMath::Max(36.,Span);
    Strip->SetMobility(EComponentMobility::Movable);
    Strip->SetIntensityUnits(ELightUnits::Candelas);
    Strip->SetVolumetricScatteringIntensity(0.f);
    Strip->SetCastShadows(false);
    Strip->SetSourceWidth(float(.34*Size));
    Strip->SetSourceHeight(float(1.84*Size));
    Strip->SetAttenuationRadius(float(6.*Size));
    Strip->SetIntensity(float(FMath::Square(1.76*Size*.01)*7300.));
    const double Radians=FMath::DegreesToRadians(AngleDeg);
    const FVector Delta=Pose.RotateVector(FVector(-FMath::Cos(Radians),FMath::Sin(Radians),.055)*(1.76*Size));
    Strip->SetWorldLocationAndRotation(Center+Delta,(-Delta).Rotation());
    if(!Strip->IsRegistered()) Strip->RegisterComponent();
    return Strip;
}

void SolarArrayFrame(const solar::Build& B,FVector& Center,double& Distance)
{
    auto Point=[](solar::V P){return FVector(P.x,P.y,P.z);};
    FBox Bounds(ForceInit);
    for(int N=0;N<B.count;++N)
        for(double U:{-.5,.5}) for(double V:{-.5,.5})
            Bounds+=Point(B.local(N,U*B.panelHeight(N),V*B.panelWidth(N),0.));
    Center=Bounds.GetCenter();
    const auto Size=Bounds.GetSize();
    Distance=FMath::Max(465.,FMath::Max(1.37*Size.Y,2.1*FMath::Sqrt(Size.X*Size.X+Size.Z*Size.Z))+.27*Size.X);
    if(!B.vertical()) { Distance*=1.43; Center.Z+=.064*Distance; }
}

void SolarPreviewMeter(FPostProcessSettings& Post)
{
    Post.bOverride_AutoExposureMinBrightness=Post.bOverride_AutoExposureMaxBrightness=true;
    Post.AutoExposureMinBrightness=Post.AutoExposureMaxBrightness=13.f;
    Post.bOverride_AutoExposureBias=true;
    Post.AutoExposureBias=0.f;
    Post.bOverride_VignetteIntensity=true;
    Post.VignetteIntensity=0.f;
    Post.bOverride_BloomIntensity=true;
    Post.BloomIntensity=.018f;
    Post.bOverride_DepthOfFieldFocalDistance=true;
    Post.DepthOfFieldFocalDistance=0.f;
}

#include "SolarLibraryStudio.inl"

void ASolarPawn::SetCaptureFrame()
{
    CaptureFocus=0.f;
    const bool Study=CaptureLimit==solarcapture::StudyFrames;
    const bool Film=CaptureLimit==solarcapture::MovieFrames || Study;
    int32 ShotIndex=CaptureIndex;
    CaptureLabel.Reset();
    if(CaptureGroup)
    {
        if(AppView==8) CloseLab();
        SettingsOpen=false;
        AppView=0;
        NextJobPrompt=false;
        SetYardView(0);
        RoomMap=0;
        FloorUp=false;
        Inspect=false;
        Life=*MakeUnique<solar::Life>();
        Session.reset();
        struct FCaptureCase { int Index; const TCHAR* Label; };
        constexpr FCaptureCase Presets[]={
            {15,TEXT("01-menu")},{15,TEXT("02-equipment")},{33,TEXT("street")},{33,TEXT("village")},
            {14,TEXT("04-score")},{14,TEXT("05-morning")},
            {22,TEXT("03-ladder")},{25,TEXT("08-phone")},{25,TEXT("09-meter")},{15,TEXT("10-settings")},
            {14,TEXT("04-1930")},{14,TEXT("05-1930")},{14,TEXT("07-expansion")},{14,TEXT("06-comparison")},
            {14,TEXT("06-no-fill")},{14,TEXT("06-no-fog")},{14,TEXT("06-neither")}
        };
        if(CaptureGroup==1 || CaptureGroup==6)
        {
            const auto& Entry=Presets[(CaptureGroup==1?0:6)+CaptureIndex];
            ShotIndex=Entry.Index;
            CaptureLabel=Entry.Label;
        }
        else if(CaptureGroup==16)
        {
            ShotIndex=solarcapture::Base+38;
            CaptureLabel=CaptureIndex<8?FString::Printf(TEXT("lunar-%d"),CaptureIndex):FString::Printf(TEXT("sun-%d"),CaptureIndex);
        }
        else if(CaptureGroup==14 || CaptureGroup==15 || CaptureGroup==17)
        {
            ShotIndex=14;
            CaptureLabel=FString::Printf(TEXT("mode-%d-%d"),CaptureIndex/6,CaptureIndex%6);
        }
        else if(CaptureGroup==2)
        {
            constexpr const TCHAR* Cases[]={TEXT("Normal"),TEXT("Series"),TEXT("Parallel"),TEXT("Loss"),
                TEXT("Zendure8"),TEXT("Anker12"),TEXT("Anker16")};
            ShotIndex=5;
            CaptureLabel=Cases[CaptureIndex];
        }
        else if(CaptureGroup==7)
        {
            constexpr FCaptureCase Cases[]={
                {15,TEXT("menu")},{5,TEXT("plan")},{14,TEXT("05-morning")},{14,TEXT("06-comparison")},
                {14,TEXT("choices")},{14,TEXT("move")},{14,TEXT("delta")},{14,TEXT("swap")},
                {14,TEXT("combined")},{14,TEXT("terrace")},{14,TEXT("railing")},
                {14,TEXT("leads")},{33,TEXT("window")},{14,TEXT("socket")},{14,TEXT("plug")},
                {14,TEXT("mc4")},{14,TEXT("flex")},{14,TEXT("01-wall")},
                {14,TEXT("02-wall-stack")},{14,TEXT("03-eaves")}
            };
            const auto& Entry=Cases[CaptureIndex];
            CaptureLabel=Entry.Label;
            ShotIndex=Entry.Index;
            UpgradeGuide=AuxiliaryOpen=UpgradeComparing=UpgradeConfirm=false;
            UpgradePlan=UpgradeChoice=0;
            UpgradeSpot=-1;
            ++ForecastRevision;
            ++UpgradeRevision;
        }
        else if(CaptureGroup==8)
        {
            constexpr const TCHAR* Cases[]={TEXT("01-choice"),TEXT("02-use"),TEXT("03-list"),TEXT("04-detail"),
                TEXT("05-width"),TEXT("06-import"),TEXT("07-tariff"),TEXT("08-best"),TEXT("09-months"),
                TEXT("10-without-store"),TEXT("11-data"),TEXT("12-settings"),TEXT("13-info"),
                TEXT("14-meter"),TEXT("15-premium"),
                TEXT("01-bill"),TEXT("02-devices"),TEXT("03-list"),TEXT("04-custom"),
                TEXT("05-progress"),TEXT("06-picks"),TEXT("07-detail"),TEXT("08-filter"),
                TEXT("09-without-store"),TEXT("10-appliances")};
            ShotIndex=CaptureIndex==13?5:15;
            CaptureLabel=Cases[CaptureIndex];
            InfoOpen=false;
        }
        else if(CaptureGroup==9)
        {
            ShotIndex=14;
            const TCHAR* Steps[]={TEXT("01-offer"),TEXT("02-link"),TEXT("03-unpack"),
                TEXT("04-place"),TEXT("05-connect"),TEXT("06-paired"),
                TEXT("07-3pro"),TEXT("08-limits"),TEXT("09-limited-year"),
                TEXT("10-standard-year"),TEXT("11-dock-year"),TEXT("12-max"),TEXT("13-max-year"),
                TEXT("01-delivery"),TEXT("02-received"),TEXT("03-unpack"),TEXT("04-place"),
                TEXT("05-plug-one"),TEXT("06-plug-two"),TEXT("07-connect"),TEXT("08-test"),TEXT("09-done"),
                TEXT("01-dock45"),TEXT("02-dock80"),TEXT("03-dock95"),TEXT("04-stack45"),TEXT("05-stack80"),TEXT("06-stack95")};
            solar::powercontrol::set(0,0,false);
            CaptureLabel=Steps[CaptureIndex];
            UpgradeGuide=AuxiliaryOpen=UpgradeComparing=UpgradeConfirm=false;
            UpgradePlan=UpgradeChoice=0;
            UpgradeSpot=-1;
            ++ForecastRevision;
            ++UpgradeRevision;
        }
        else if(CaptureGroup==10)
        {
            const TCHAR* Rooms[]={TEXT("01-west"),TEXT("02-west-step"),TEXT("03-ground"),TEXT("04-above"),
                TEXT("05-rear"),TEXT("06-upper"),TEXT("07-stairwell"),TEXT("08-plan"),
                TEXT("01-default"),TEXT("02-small"),TEXT("03-large"),TEXT("04-editor-3d"),TEXT("05-editor-2d"),TEXT("06-editor-plan"),
                TEXT("01-narrow"),TEXT("02-ground"),TEXT("03-upstairs"),TEXT("04-reverse"),TEXT("05-narrow-floor"),
                TEXT("01-wide"),TEXT("02-upper"),TEXT("03-reverse")};
            ShotIndex=15;
            CaptureLabel=Rooms[CaptureIndex];
        }
        else if(CaptureGroup==11)
        {
            ShotIndex=5;
            CaptureLabel=CaptureIndex==0?TEXT("01-outlet"):CaptureIndex==1?TEXT("02-cable"):TEXT("03-picker");
        }
        else if(CaptureGroup==12)
        {
            const TCHAR* Scenes[]={TEXT("01-3d"),TEXT("02-montage"),TEXT("03-plan"),TEXT("06-system"),
                TEXT("06-montage"),TEXT("06-plan"),TEXT("07-wifi"),TEXT("08-power"),TEXT("09-clean"),
                TEXT("10-credit"),TEXT("11-beech-oak"),TEXT("12-noon"),TEXT("13-evening"),
                TEXT("14-challenge"),TEXT("15-next"),TEXT("01-rooms-3d"),TEXT("02-rooms-2d"),TEXT("03-rooms-plan"),
                TEXT("04-live-2d"),TEXT("05-live-plan"),TEXT("06-test-2d"),TEXT("06-test-plan"),
                TEXT("06-room-2d"),TEXT("06-room-plan"),TEXT("01-equipment"),TEXT("02-battery"),TEXT("06-limit"),
                TEXT("06-01-locked"),TEXT("06-02-shop"),TEXT("06-03-rivals"),TEXT("06-04-hall"),
                TEXT("06-05-applied"),TEXT("06-06-dtu"),TEXT("06-07-invalid"),TEXT("08-report")};
            ShotIndex=CaptureIndex>=10 && CaptureIndex<=12?solarcapture::Base+(CaptureIndex==12?36:33):14;
            if(CaptureIndex==24) ShotIndex=15;
            CaptureLabel=Scenes[CaptureIndex];
        }
        else if(CaptureGroup==13)
        {
            constexpr const TCHAR* Names[]={TEXT("01-welcome"),TEXT("02-goal"),TEXT("03-stages"),TEXT("04-choice"),
                TEXT("05-morning"),TEXT("06-comparison"),TEXT("07-expansion"),TEXT("08-tree"),TEXT("09-house"),TEXT("10-help"),
                TEXT("11-household"),TEXT("12-devices"),TEXT("13-service"),TEXT("14-panel"),TEXT("15-car"),
                TEXT("16-returns"),TEXT("17-phone"),TEXT("18-equipment")};
            ShotIndex=CaptureIndex<4 || CaptureIndex==9 || CaptureIndex==17?15:14;
            CaptureLabel=Names[CaptureIndex];
            FirstGuide={};
            InfoOpen=UpgradeGuide=UpgradeComparing=false;
            int32 Lang=0;
            if(FParse::Value(FCommandLine::Get(),TEXT("-SolarGuideLanguage="),Lang))
                Settings.language=FMath::Clamp(Lang,0,int(solartext::count)-1);
        }
        else ShotIndex=CaptureGroup==5?14:33;
    }
    else if(!Film) CaptureLabel=solarcapture::Views[CaptureIndex];

    const int32 Preset=CaptureGroup?ShotIndex-solarcapture::Base:Study?solarcapture::StudyShots[CaptureIndex/solarcapture::StudySpan]:Film?0:CaptureIndex-solarcapture::Base;
    const bool Operator=Preset>=21 && Preset<=23;
    const int32 Shot=Operator?1:Preset>=24?-1:Preset;
    const bool WireCheck=CaptureGroup==7 && CaptureIndex>=17;
    const bool MistProof=CaptureGroup==15;
    const bool SkyProof=CaptureGroup==17;
    const bool LightProof=CaptureGroup==14 || MistProof || SkyProof;
    const bool ArrayProof=CaptureGroup==14 && CaptureIndex>=19;
    const int LightMode=SkyProof?1:ArrayProof?(CaptureIndex==25?3:0):MistProof?CaptureIndex/4:CaptureIndex/6;
    const int LightTime=ArrayProof?(CaptureIndex-19)%6:MistProof?CaptureIndex%4:CaptureIndex%6;
    if(ArrayProof) CaptureLabel=FString::Printf(TEXT("roof-%d"),CaptureIndex-19);
    if(MistProof) CaptureLabel=FString::Printf(TEXT("dawn-%d-%d"),LightMode,LightTime);
    const bool CheckHouse=LightProof || WireCheck || (CaptureGroup==7 && CaptureIndex>=4 && CaptureIndex<=11) || CaptureGroup==9;
    Front=Page::Location;
    Profile={};
    Award=0;
    ReviewPage=Report::Score;
    const auto View=Preset==28 || Preset==29 || Preset>=32?solar::photo::View::Dusk:
        Preset==31?solar::photo::View::Balcony:Preset>=0?solar::photo::View::House:static_cast<solar::photo::View>(ShotIndex);
    CareerMode=false;
    if(!solar::photo::arrange(Session,View)) { StopCapture(TEXT("Preset failed layout validation.")); return; }
    // Keep the same tile roof, equipment and camera as the single-house
    // reference, changing only the dwelling for the paired-house test.
    const bool DuplexShot=CaptureGroup==1 && FParse::Param(FCommandLine::Get(),TEXT("SolarDuplex"));
    if(DuplexShot) Session.cfg.homeStyle=2;
    if(Preset>=24)
    {
        // Use the real neighbourhood here, including its whole street,
        // instead of the legacy hand-placed, empty-lot validation scene.
        Session.cfg.items=0;
        Session.cfg.emptyLot=false;
    }
    if(Preset>=32)
    {
        // The same calendar, sun, automatic exposure and weather preview a
        // player sees in continuous mode. Only the time and camera are fixed.
        static constexpr double Hours[]={6.4,13.,13.,13.,20.,21.55,0.,13.,19.8,14.,18.5,21.55,0.,21.55};
        static_assert(UE_ARRAY_COUNT(Hours)==solarcapture::Count-solarcapture::Base-32);
        using Irr=solar::energy::Irradiance;
        auto Sky=Preset==34?Irr::Cloudy:Preset==35 || Preset==41 || Preset==45?Irr::Rain:Preset==39?Irr::Snow:Irr::Sunny;
        if(CaptureGroup==16)
        {
            constexpr int Dates[]={25,25,25,25,18,11,5,25,25,25,25,25};
            constexpr double HoursOfDay[]={0.,0.,0.,0.,20.,0.,5.,12.,12.,12.,16.,0.};
            Sky=(CaptureIndex==1 || CaptureIndex==9)?Irr::Cloudy:CaptureIndex==2?Irr::Rain:CaptureIndex==3?Irr::Snow:Irr::Sunny;
            Life.begin(Session.cfg,Session.settledPolicy,2024,1,Dates[CaptureIndex],HoursOfDay[CaptureIndex]);
        }
        else Life.begin(Session.cfg,Session.settledPolicy,2027,Preset==39?1:6,15,Hours[Preset-32]);
        Life.running=false;
        WeatherFX=int(Sky);
        RainLevel=Sky==Irr::Rain?1.f:0.f;
        CloudLevel=Sky==Irr::Cloudy?1.f:0.f;
        FlakeLevel=Sky==Irr::Snow?1.f:0.f;
        DriftLevel=FlakeLevel*.94f;
        UE_LOG(LogTemp,Display,TEXT("SolarStudy preset=%d hour=%.3f up=%.4f weather=%d"),Preset,Life.hour,Life.sun().up,WeatherFX);
    }
    // Render through the same pawn, receipt, animated lift and camera as real play.
    if(Shot>=0 && Shot<=5)
    {
        // -SolarCapture=cart -SolarMeterOrder=3CT|D0|Pro uses the regular
        // checkout with an identical two-panel basket for all three variants.
        FString MeterCase;
        const bool MeterOrder=Shot==4 && FParse::Value(FCommandLine::Get(),TEXT("-SolarMeterOrder="),MeterCase);
        if(MeterOrder)
        {
            auto& SitePlan=Session.cfg;
            SitePlan=solar::Build{};
            SitePlan.site=solar::Site::Tile;
            SitePlan.city=1;
            SitePlan.homeStyle=0;
            solar::HouseEditor::selectHouse(SitePlan);
            SitePlan.resetPose();
            SitePlan.panel=0;
            SitePlan.count=2;
            SitePlan.unit=3;
            SitePlan.configureStations();
            Session.budgetCents=solar::baseBudget;
        }
        Session.cfg.emptyLot=false;
        Session.plan(true);
        if(!Session.reviewOrder() || (Shot!=4&&!Session.approveOrder()))
        { StopCapture(TEXT("Checkout rejected the preset.")); return; }
        if(MeterOrder)
        {
            using MeterId=solar::meterchoice::Id;
            const auto Requested=MeterCase==TEXT("3CT")?MeterId::ZenCT:MeterCase==TEXT("D0")?MeterId::ZenD0:
                MeterCase==TEXT("Pro")?MeterId::ShellyPro:MeterId::Legacy;
            if(Requested==MeterId::Legacy || (Session.cfg.meterId!=Requested && !Session.selectMeter(Requested)))
            { StopCapture(TEXT("Meter checkout selection failed.")); return; }
        }
        if(Shot!=4 && !Film)
        {
            constexpr double Times[]={.158,.587,.946,1.,0.,1.};
            const double FreightTime=Preset==21?.628:Preset==22?.756:Preset==23?.872:Times[Shot];
            Session.tick(FreightTime*solar::freightSeconds);
            const int Boxes=Shot==3?4:Shot==5?2:0;
            for(int I=0;I<Boxes;++I)
            {
                if(!Session.openBox()){ StopCapture(TEXT("Unpacking rejected the preset.")); return; }
                Session.tick(solar::boxSeconds);
            }
        }
    }
    if((Shot>=6&&Shot<=7)||Shot>=15)
    {
        // Exercise the real order and construction state machine. Only the
        // physical aim and the camera are scripted in this capture pass.
        using namespace solar;
        auto& G=Session;
        CareerMode=Shot==19 || (CaptureGroup==12 && CaptureIndex>=13 && CaptureIndex<=14);
        if(CareerMode)
        {
            G.cfg=Build{Site::Fence,3,0,1};
            G.cfg.city=0;
        }
        G.cfg.emptyLot=false;
        if(CaptureGroup==9) G.cfg.unit=((CaptureIndex>=6 && CaptureIndex<=10) || CaptureIndex>=25)?2:4;
        if(CaptureGroup==12 && (CaptureIndex==25 || CaptureIndex==26)) G.cfg.unit=5;
        if(LightProof) G.cfg.unit=2;
        if(MistProof) G.cfg.city=0;
        if(WireCheck && CaptureIndex==18) G.cfg.unit=6;
        G.plan(!CareerMode);
        if(CheckHouse)
        {
            // Choose the actual installation before checkout, including a
            // reachable socket and a free rack position for the AC store.
            G.cfg.homeStyle=0;
            G.cfg.mount=(WireCheck || (CaptureGroup==7 && CaptureIndex==11))?Anchor{Face::Facade,90.,-490.}:Anchor{Face::Ground,-96.,-400.};
            G.cfg.optimize(false);
            if(!G.cfg.layoutOK()) { StopCapture(TEXT("Invalid installation in upgrade capture.")); return; }
        }
        if(!G.reviewOrder()||!G.approveOrder()){StopCapture(TEXT("Checkout failed."));return;}
        G.tick(freightSeconds);
        for(int I=0;I<4;++I)
        {
            if(!G.openBox()){StopCapture(TEXT("Failed to open carton."));return;}
            G.tick(boxSeconds);
        }
        if(!G.beginInstallation()){StopCapture(TEXT("Failed to confirm the unpacked order."));return;}
        for(int I=0;I<256 && !G.live();++I)
        {
            if(G.meterPending())
            {
                if(!G.meterAction(1)){StopCapture(TEXT("Meter acceptance failed."));return;}
            }
            else if(G.step==Step::Climb)
            {
                if(Shot==15){G.climb(G.cfg.rungs()*.36); Heading=0.; Elevation=17.; break;}
                G.climb(G.cfg.rungs());
            }
            else if(G.step==Step::Rising)
            {
                if(Shot==16){G.tick(1.86);break;}
                G.tick(3.55);
            }
            else
            {
                if(G.step==Step::Align) G.adjust(-G.shiftU,-G.shiftV,-G.skew);
                if(G.fastening()&&!G.driver) G.tool();
                if(Shot==17 && G.step==Step::Clamp)
                {
                    G.use(true,.38,true);
                    DetailView->CloseUp(G);
                    break;
                }
                if(G.use(true,G.fastening()?G.fasteningSeconds():1.,true)!=Result::Ok){StopCapture(TEXT("Construction blocked."));return;}
            }
        }
        if(Shot==6 || Shot==7 || Shot==19 || Shot==20)
        {
            if(G.reply(G.requiredReply())!=Result::Ok || !G.finished() || G.celebration<=0.)
            {StopCapture(TEXT("Startup failed."));return;}
            G.phone=Shot==7 || Shot==19;
            if(G.phone)
            {
                Award=Profile.award(G.cfg.site,G.score(),solar::economics::awardUsage(G),G.freePlay);
                ReviewPage=FParse::Param(FCommandLine::Get(),TEXT("SolarMonths"))?Report::Months:
                    FParse::Param(FCommandLine::Get(),TEXT("SolarApp"))?Report::App:Report::Score;
                G.review.compare=FParse::Param(FCommandLine::Get(),TEXT("SolarCompare"));
                if(ReviewPage!=Report::Score || G.review.compare) G.celebration=0.;
            }
            G.tick(Shot==7?1.15:4.);
            G.review.hour=Shot==20?0.25:Shot==19?12.75:Shot==6?13.25:16.5;
            if(Shot==7 && ReviewPage==Report::App && FParse::Param(FCommandLine::Get(),TEXT("SolarNight")))
                G.review.hour=23.75;
            G.review.running=false;
            G.review.display(G.cfg,G.meter);
            if((Shot==19 && (G.freePlay || G.review.now[G.review.model]<=0.)) ||
               (Shot==20 && G.review.now[G.review.model]!=0.))
            {StopCapture(TEXT("Unexpected yield in playthrough."));return;}
        }
        if(Shot==18 && (!G.live()||!G.phone)) {StopCapture(TEXT("No monitor."));return;}
        UE_LOG(LogTemp,Display,TEXT("SolarCapture playthrough view=%d boxes=%d items=%d paid=%d links=%d complete=%d"), Shot,G.boxes,G.cfg.count,int(G.paid),G.links,int(G.finished()));
    }
    else if(Shot>=8 && Shot<=14)
    {
        Session.reset();
        auto& B=Session.cfg;
        B=solar::Build{};
        CareerMode=Shot==14;
        if(!CareerMode)
        {
            B.dwelling(DuplexShot?2:Shot==11?0:Shot==13?2:Shot-8);
            if(DuplexShot) B.site=solar::Site::Tile;
            if(Shot==11) B.site=solar::Site::Wall;
            if(Shot==13) B.site=solar::Site::Tile;
            B.count=B.roof()?4:2;
            B.unit=B.roof()?1:0;
        }
        else {B.panel=3; B.count=1;}
        if(Shot==8)
        {
            Front=Page::Home;
            if(FParse::Param(FCommandLine::Get(),TEXT("SolarWallet"))) OpenWallet();
            if(CaptureLabel==TEXT("02-equipment") || FParse::Param(FCommandLine::Get(),TEXT("SolarEquipment"))) Front=Page::Equipment;
        }
        Row=Front==Page::Equipment?5:CareerMode?2:1;
    }
    const bool Morning=CheckHouse || CaptureGroup==5 || CaptureGroup==12 || CaptureGroup==13 || CaptureLabel==TEXT("05-morning") || CaptureLabel==TEXT("05-1930") || FParse::Param(FCommandLine::Get(),TEXT("SolarMorning"));
    const bool Expand=CaptureLabel==TEXT("07-expansion") || FParse::Param(FCommandLine::Get(),TEXT("SolarExpand"));
    const bool CompareLab=(LightProof && (LightMode==1 || LightMode==2)) || (CaptureGroup!=9 && CaptureLabel.StartsWith(TEXT("06-"))) || FParse::Param(FCommandLine::Get(),TEXT("SolarThree"));
    if(Shot==7 && (Morning || Expand || CompareLab) && !(LightProof && LightMode==3))
    {
        Session.initializeEnvironment();
        const bool ShadowShot=CaptureGroup==13 && (CaptureIndex==7 || CaptureIndex==8);
        static constexpr double ProofHours[]={13.,20.,6.4,21.55,13.,13.};
        const double StartHour=SkyProof?(CaptureIndex<2?12.:0.):MistProof?8.5:LightProof?ProofHours[LightTime]:(CompareLab || CheckHouse || CaptureGroup==12 || ShadowShot?12.:6.4);
        if(SkyProof) Life.begin(Session.cfg,Session.settledPolicy,2024,1,25,StartHour);
        else Life.begin(Session.cfg,Session.settledPolicy,2027,MistProof?(LightTime==3?6:1):ShadowShot?3:6,MistProof?(LightTime==1?11:23):15,StartHour);
        Life.running=false;
        if(LightProof)
        {
            using Irr=solar::energy::Irradiance;
            const auto Trial=SkyProof?(CaptureIndex%2==0?Irr::Sunny:Irr::Cloudy):MistProof?(LightTime==2?Irr::Sunny:Irr::Typical):LightTime==4?Irr::Cloudy:LightTime==5?Irr::Rain:Irr::Sunny;
            if(!Life.setWeatherTest(Trial)) { StopCapture(TEXT("Weather trial failed")); return; }
            if(MistProof)
            {
                const float Mist=solar::render::morningMist(Life,Trial);
                UE_LOG(LogTemp,Display,TEXT("SolarFog hour=%.3f month=%d day=%d temp=%.2f moisture=%.2f"),Life.hour,Life.month,Life.day,Life.airTemperature(),Mist);
                if((Mist>0.f)!=(LightTime==0)) { StopCapture(TEXT("Unexpected mist conditions.")); return; }
            }
            WeatherFX=int(Trial);
            RainLevel=Trial==Irr::Rain?1.f:0.f;
            CloudLevel=Trial==Irr::Cloudy?1.f:0.f;
            FlakeLevel=DriftLevel=0.f;
            UE_LOG(LogTemp,Display,TEXT("SolarLight mode=%d hour=%.3f up=%.4f weather=%d"),LightMode,Life.hour,Life.sun().up,WeatherFX);
        }
        if(!Session.beginUpgrade(Profile)) { StopCapture(TEXT("Cannot initialize continuous mode")); return; }
        // The invoice is for the base unit. This camera fixture exercises
        // the conductor geometry of a later, taller stack.
        if(WireCheck && CaptureIndex==18)
        {
            Session.cfg.pack=4;
            Session.cfg.packs=2;
            if(!Session.cfg.layoutOK()) { StopCapture(TEXT("Invalid wall stack")); return; }
        }
        Life.setInvestment(Session.receipt.total,Session.upgrade.spentCents);
        Session.phone=false;
        Session.celebration=0.;
        Inspect=true;
        if(Expand) AppView=6;
        if(CompareLab)
        {
            // Reproducible test library, independent of the player's saved
            // selection. Exercise the full unlocked catalogue for the picker.
            Library.keys=solar::Selection{}.keys;
            if(CaptureGroup==12 && CaptureIndex>=28)
            {
                Profile.tools=(1<<solar::Career::brandPass)|(1<<solar::Career::hallPass);
                Library.keys.clear();
                for(int ModelId=0;ModelId<solar::Selection::count();++ModelId) Library.toggle(ModelId,Profile);
            }
            OpenTestBench();
            if(!TestBench.cycle(1,1) || !TestBench.cycle(2,-1))
            { StopCapture(TEXT("Three comparison setups unavailable")); return; }
            if(LightProof) { TestBench.paused=true; LabView(LightMode==2,false); }
            if(SkyProof)
            {
                const auto& Clock=TestBench.live();
                const auto Axis=Clock.sun();
                const auto Body=solar::lunar::position(Clock.year,Clock.month,Clock.day,Clock.hour,Session.cfg.city,Session.cfg.localWeather);
                const FVector Direction=CaptureIndex<2?FVector(-Axis.south,-Axis.west,Axis.up):FVector(-Body.south,-Body.west,Body.up);
                const auto Gaze=Direction.RotateAngleAxis(-Session.cfg.headingDeg,FVector::UpVector).Rotation();
                LabPitch=-30.-Gaze.Pitch;
                LabYaw=Gaze.Yaw-11.;
                Yard->SeeThrough(true); // Simulate arriving from the interior.
            }
        }
    }
#include "SolarAcceptance.inl"
    if(CaptureGroup==12)
    {
        if(CaptureIndex==1 || CaptureIndex==2) SetYardView(CaptureIndex==1?3:2);
        if(CompareLab) LabView(CaptureIndex==4,CaptureIndex==5);
        if(CaptureIndex>=6 && CaptureIndex<=8)
        {
            AppView=3;
            Life.toggleEvents();
            Life.trigger(CaptureIndex==6?solar::Fault::Offline:CaptureIndex==7?solar::Fault::Trip:solar::Fault::Shade);
            Life.diagnosed=true;
        }
        if(CaptureIndex==9)
        {
            const int OldBalance=Session.balanceCents;
            Life.advance(Session.cfg,Session.settledPolicy,7.*24.,solar::daily::project(Session,true));
            UE_LOG(LogTemp,Display,TEXT("Solar funds before %d after %d"),OldBalance,Session.balanceCents);
        }
        if(CaptureIndex==10)
        {
            auto& Plot=Session.cfg;
            Plot.items=2;
            for(int T=0;T<2;++T)
                Plot.decor[T]={solar::Item::Maple,{solar::Face::Ground,-850.,T?410.:-410.},
                    (T?solar::Decor::oakKind:solar::Decor::beechKind)*solar::Decor::kindStep,155,600.};
        }
        if(CaptureIndex==11 || CaptureIndex==12) Session.cfg.design.material=2;
        if(CaptureIndex>=13) NextJobPrompt=CaptureIndex==13;
        if(CaptureIndex>=15 && CaptureIndex<=17)
        {
            AppView=1;
            RoomMap=CaptureIndex-15;
            Life.layoutDirty=true;
        }
        if(CaptureIndex==18 || CaptureIndex==19) SetYardView(CaptureIndex==18?2:4);
        if(CaptureIndex>=27 && CaptureIndex<=31)
        {
            LabPicker.show(TestBench,LabList,2);
            if(!LabPicker.open()) {StopCapture(TEXT("Empty comparison list"));return;}
            LabPicker.filter=CaptureIndex==27?1:FMath::Min(CaptureIndex-28,2);
            if(CaptureIndex>=30)
            {
                if(LabPicker.leftPages()<2) {StopCapture(TEXT("Missing second model page"));return;}
                LabPicker.selectSlot(0);
                LabPicker.turnLeft(1);
            }
            if(CaptureIndex==31)
            {
                const auto Options=LabPicker.available(TestBench);
                if(Options.empty() || !LabPicker.list.replace(TestBench,LabPicker.slot,Options.front()) ||
                   !LabPicker.apply(TestBench,LabList)) {StopCapture(TEXT("Cannot replace model"));return;}
                const auto Expected=LabList;
                if(!SaveLabList()) { StopCapture(TEXT("Comparison save failed"));return; }
                LabList={};
                LoadLabList();
                if(LabList.size!=Expected.size || LabList.items!=Expected.items)
                { StopCapture(TEXT("Comparison reload differs"));return; }
                UE_LOG(LogTemp,Display,TEXT("SolarCapture shortlist reload OK count=%d"),LabList.size);
                LabDirty=7;
            }
        }
        if(CaptureIndex==32 || CaptureIndex==33)
        {
            for(int I=1;I<TestBench.choices();++I)
                if(TestBench.option(I)==1) { TestBench.choose(1,I); break; }
            LabMeter.Visible=true;
            if(!LabMeter.CheckExamples()) {StopCapture(TEXT("OpenDTU fixtures failed"));return;}
            if(CaptureIndex==33) LabMeter.Result->State=FSolarDTU::EState::Stale;
        }
        if(CaptureIndex==34)
        {
            Life.advance(Session.cfg,Session.settledPolicy,40.*24.,solar::daily::project(Session,true));
            ExportReport(true);
            const FString FirstReport=LatestReport;
            ExportReport(true);
            if(FirstReport.IsEmpty() || LatestReport==FirstReport)
            {StopCapture(TEXT("Repeated report export failed"));return;}
            for(const auto& ReportPath:{FirstReport,LatestReport})
                for(const TCHAR* Extension:{TEXT("pdf"),TEXT("csv"),TEXT("png")})
                    if(IFileManager::Get().FileSize(*FPaths::ChangeExtension(ReportPath,Extension))<=0)
                    {StopCapture(TEXT("Incomplete report export"));return;}
        }
        if(CaptureIndex==24) { Front=Page::Equipment; Row=6; Session.cfg.unit=5; }
        if(CaptureIndex==25)
        {
            AppView=solarphone::liveView;
            PhoneUI.open();
            PhoneUI.select(1);
            PhoneUI.power.open(Session.cfg);
        }
        if(CaptureIndex==26) { OpenACLimit(0); ACDraft=TestBench.acMaximum(0); }
        if(CaptureIndex>=20 && CaptureIndex<=23)
        {
            LabView(false,true,CaptureIndex%2==1);
            LabFloor=CaptureIndex>=22?1:0;
        }
    }
    if(CaptureGroup==11)
    {
        auto& Garden=Session.cfg;
        Garden=solar::Build{solar::Site::Garden,0,2,4};
        Session.plan(true);
        Session.selected=1;
        if(CaptureIndex>0)
        {
            bool FoundLocation=false;
            const auto Ground=Garden.limits(solar::Face::Ground);
            for(int X=int(Ground.lo)+25;X<=Ground.hi-20.;++X)
            {
                Garden.mount={solar::Face::Ground,double(X),0.};
                const auto From=Garden.acOrigin(),To=Garden.homeOutlet();
                Garden.mount.v=To.y+1542.999-std::abs(From.x-To.x)-std::abs(From.z-To.z)-From.y;
                const auto Lead=Garden.acLead(Garden.outletAnchor());
                if(Lead.shortenCm()!=43 || !Garden.layoutOK() || Garden.wireLength()<=0.) continue;
                UE_LOG(LogTemp,Display,TEXT("SolarCapture AC distance=%.3f short=%d"),double(Lead.cm),Lead.shortenCm());
                FoundLocation=true;
                break;
            }
            if(!FoundLocation) {StopCapture(TEXT("AC position unavailable"));return;}
            if(CaptureIndex==2) Session.houseEdit.tools.outlet.begin(Garden);
        }
    }
    if(CaptureGroup==10)
    {
        Front=Page::Location;
        auto& Dwelling=Session.cfg;
        Dwelling.dwelling(0);
        Dwelling.headingDeg=CaptureIndex==0?90:CaptureIndex==1?95:0;
        Dwelling.count=4;
        Dwelling.unit=1;
        Row=4;
        if(CaptureIndex>=19)
        {
            solar::HouseEditor::selectHouse(Dwelling);
            if(!Dwelling.resizeHouse(Dwelling.widthLimit(),Dwelling.depthLimit()))
            { StopCapture(TEXT("Large house rejected"));return; }
        }
        if(CaptureIndex==14 || CaptureIndex==18)
        {
            solar::HouseEditor::selectHouse(Dwelling);
            if(!Dwelling.resizeHouse(Dwelling.minWidthStep(),Dwelling.minDepthStep()))
            { StopCapture(TEXT("Narrow house rejected"));return; }
            Row=13;
        }
        if((CaptureIndex>=8 && CaptureIndex<=10) || CaptureIndex==14)
        {
            if(CaptureIndex!=14) solar::HouseEditor::selectHouse(Dwelling);
            Row=CaptureIndex==9?14:13;
            if((CaptureIndex==9 && (!Dwelling.resizeHouse(0,Dwelling.minDepthStep()) ||
               !Dwelling.resizeGarden(Dwelling.gardenLimit()))) ||
               (CaptureIndex==10 && !Dwelling.resizeHouse(Dwelling.widthLimit(),Dwelling.depthLimit())))
            { StopCapture(TEXT("House size rejected"));return; }
            UE_LOG(LogTemp,Display,TEXT("SolarCapture residence width=%d depth=%d garden=%d"),Dwelling.widthStep,Dwelling.depthStep,Dwelling.gardenCut());
        }
        else if(CaptureIndex>=2)
        {
            auto& Studio=Session.houseEdit;
            Studio.begin(Dwelling);
            if(!Dwelling.design.init(Dwelling) || !Dwelling.design.valid(Dwelling))
            { StopCapture(TEXT("Invalid interior preview"));return; }
            Studio.page=3;
            Studio.floor=CaptureIndex==5 || CaptureIndex==6;
            Studio.tools.preview=CaptureIndex!=7 && CaptureIndex<12;
            Studio.tools.technical=CaptureIndex==13;
            Studio.tools.furniture=CaptureIndex!=3;
            if(CaptureIndex==3)
            {
                Studio.tools.addApp(6,solar::Face::EG,0,0);
                if(!Studio.tools.drop(Dwelling)) { StopCapture(TEXT("Indoor device placement failed"));return; }
            }
            Studio.tools.yaw=CaptureIndex==4?180.:0.;
            StudioTilt=CaptureIndex==3 || CaptureIndex==6?29.:0.;
            if(CaptureIndex>=15)
            {
                Studio.page=2;
                Studio.tools.preview=true;
                Studio.tools.dimensions=true;
                Studio.floor=CaptureIndex==16;
                Studio.tools.yaw=CaptureIndex==17?202.:22.;
                StudioTilt=CaptureIndex==17?20.:0.;
                if(CaptureIndex>=19)
                {
                    Studio.page=3;
                    Studio.floor=CaptureIndex==20;
                    Studio.tools.zoom=.75;
                    Studio.tools.yaw=CaptureIndex==21?145.:-35.;
                    StudioTilt=-15.;
                }
            }
            StudioRoomDirty=true;
        }
    }
    if(CaptureGroup==8 && CaptureIndex!=13)
    {
        using Flow=solaradvice::Screen;
        auto& A=solaradvice::ui;
        // The monthly page and the alternative have exactly the same home,
        // schedule and tariff as frame 08. Navigate the real result, as in play.
        static TSharedPtr<solaradvice::Job,ESPMode::ThreadSafe> Example;
        if(CaptureIndex==0) Example.Reset();
        if(CaptureIndex==8) Example=A.pending;
        A={};
        solarwidth::active=false;
        solar::contract::editor.visible=false;
        Front=Page::Equipment; Row=5;
        auto& Cfg=Session.cfg;
        Cfg.dwelling(2); Cfg.site=solar::Site::Tile; Cfg.unit=1; Cfg.count=4; Cfg.panel=0;
        Session.houseEdit.begin(Cfg); Session.houseEdit={};
        Cfg.resetPose();
        if(!Cfg.placeHousePanels()) {StopCapture(TEXT("Advisor house unavailable"));return;}
        A.open(31400);
        A.schedule.annualKWh=4000.;
        for(int I:{0,3,5,7,25}) A.schedule.items.push_back(solar::usage::example(I));
        A.draft={45,3600,1,18*60,21*60,2};
        if(CaptureIndex!=3) A.schedule.items.push_back(A.draft);
        A.refresh();
        if(CaptureIndex) A.change(Flow::Usage);
        if(CaptureIndex==2) A.change(Flow::List);
        if(CaptureIndex==3) { A.change(Flow::Edit); A.focus=3; }
        if(CaptureIndex==4) solarwidth::open();
        if(CaptureIndex==5 || CaptureIndex==10)
        {
            FString Sample;
            if(FParse::Value(FCommandLine::Get(),TEXT("SolarSample="),Sample))
            {
                A.readFile(Sample);
                if(CaptureIndex==10 && A.preview.valid) { A.csv=MoveTemp(A.preview); A.useCsv=true; }
            }
        }
        if(CaptureIndex==6) { solar::contract::open(true); SettingsOpen=true; }
        if(CaptureIndex>=15)
        {
            static TSharedPtr<solaradvice::Job,ESPMode::ThreadSafe> Family;
            if(CaptureIndex==15) Family.Reset();
            if(CaptureIndex==16 || CaptureIndex==17 || CaptureIndex==18 || CaptureIndex==24)
            {
                A.schedule.items={{7,480,1,795,900,6},{8,500,1,840,870,1},
                                  {12,1200,1,1065,1090,4},{10,1450,1,1080,1140,7}};
                A.schedule.annualKWh=0.;
                A.source(true);
                if(!A.ready() || std::abs(A.demand()-1084.87)>.005)
                { StopCapture(TEXT("Household total differs"));return; }
                if(CaptureIndex==17) A.change(Flow::List);
                if(CaptureIndex==18)
                {
                    A.addDevice(solar::usage::customKind);
                    A.draft={solar::usage::customKind,1200,1,1350,90,5};
                    A.focus=3;
                }
            }
            if(CaptureIndex>=19 && CaptureIndex<=23)
            {
                A.schedule.annualKWh=2800.;
                A.schedule.items.clear();
                A.refresh();
                if(CaptureIndex==19 || CaptureLimit==21) { A.begin(Cfg,Library.equipmentMask()); Family=A.pending; }
                else { A.pending=Family; A.change(Flow::Busy); }
                if(CaptureIndex==23) Family.Reset();
            }
            if(CaptureIndex==24) A.begin(Cfg,Library.equipmentMask());
        }
        if((CaptureIndex>=7 && CaptureIndex<=10) || CaptureIndex==14)
        {
            if(!A.ready()) {StopCapture(TEXT("Advisor usage invalid"));return;}
            if((CaptureIndex==8 || CaptureIndex==14) && Example)
            {
                A.pending=Example;
                A.change(Flow::Busy);
                if(CaptureIndex==14) Example.Reset();
            }
            else A.begin(Cfg,Library.equipmentMask());
        }
        if(CaptureIndex==11 || CaptureIndex==12) {SettingsOpen=true; InfoOpen=CaptureIndex==12;}
    }
    if(CaptureGroup==9)
    {
        AppView=6;
        const int Offers=Session.upgradeCount();
        for(UpgradeChoice=0;UpgradeChoice<Offers;++UpgradeChoice)
        {
            const auto Trial=Session.upgradeOffer(UpgradeChoice);
            if(CaptureIndex>=25?Trial.expansion() && !Trial.extendAC():
                Trial.pair() && Trial.unit==(Session.cfg.unit==2?2:solar::solarbankMaxUnit) && Trial.dock==0) break;
        }
        if(UpgradeChoice==Offers) {StopCapture(TEXT("Power Dock offer not found"));return;}
        UpgradeConfirm=CaptureIndex==1;
        if(CaptureIndex>=2)
        {
            using Phase=solar::UpgradePhase;
            const Phase Targets[]={Phase::Unpack,Phase::Place,Phase::Reconnect,Phase::Done};
            const Phase Handover[]={Phase::Delivery,Phase::Unpack,Phase::Unpack,Phase::Place,
                Phase::Reconnect,Phase::Reconnect,Phase::Reconnect,Phase::Test,Phase::Done};
            const Phase Target=CaptureIndex>=22?Phase::Place:CaptureIndex>=13?Handover[CaptureIndex-13]:Targets[FMath::Min(CaptureIndex-2,3)];
            if(!Session.orderUpgrade(UpgradeChoice,&Life)) {StopCapture(TEXT("Dock checkout failed"));return;}
            for(int I=0;Session.upgrade.phase!=Target;++I)
                if(I>=16 || !Session.nextUpgrade(Life)) {StopCapture(TEXT("Dock installation failed"));return;}
            if((CaptureIndex==4 || CaptureIndex==18 || CaptureIndex==19) && !Session.nextUpgrade(Life))
            {StopCapture(TEXT("Dock link failed"));return;}
            UpgradeT=(CaptureIndex==14 || CaptureIndex==17 || CaptureIndex==18)?0.:CaptureIndex==13?.9:.82;
            if(CaptureIndex>=22)
            {
                constexpr double Stops[]={.45,.80,.95};
                UpgradeT=Stops[(CaptureIndex-22)%3];
            }
            if(CaptureIndex==17 || CaptureIndex==18)
            {
                double PlugX=0.,PlugY=0.;
                if(!solarupgrade::plugPoint(*this,PlugX,PlugY) || !solarupgrade::plugHit(*this,PlugX,PlugY) ||
                   solarupgrade::plugHit(*this,PlugX+50.,PlugY))
                {StopCapture(TEXT("Loose plug not reachable"));return;}
                UE_LOG(LogTemp,Display,TEXT("SolarCapture handover plug=%d x=%.2f y=%.2f"),Session.upgrade.links+1,PlugX,PlugY);
            }
            if(CaptureIndex==5 && !Session.cfg.maxDocked())
            {StopCapture(TEXT("Dock commissioning failed"));return;}
            if(CaptureIndex>=6 && CaptureIndex<=12)
            {
                if(!Session.nextUpgrade(Life)) {StopCapture(TEXT("Dock operation failed"));return;}
                AppView=solarphone::liveView;
                PhoneUI.open();
                PhoneUI.select(1);
                if(!PhoneUI.canCompare(Session,&Life)) {StopCapture(TEXT("Dock replay unavailable"));return;}
                auto& Draft=PhoneUI.power;
                Draft.open(Session.cfg);
                Draft.dock=CaptureIndex!=9;
                if(CaptureIndex==7 || CaptureIndex==8)
                {
                    Draft.held=0;
                    Draft.point(Session.cfg,solarphone::powerTrack(0).x);
                    Draft.held=1;
                    Draft.point(Session.cfg,solarphone::powerTrack(1).center());
                    Draft.held=-1;
                }
                if((CaptureIndex>=8 && CaptureIndex<=10) || CaptureIndex==12)
                {
                    Draft.apply(Session,&Life);
                    PhoneUI.compareGrid=true;
                    PhoneUI.gridRow=2;
                }
            }
        }
    }
    else if(CheckHouse && !LightProof)
    {
        if(CaptureIndex<=8) AppView=6;
        if(CaptureIndex==4) UpgradeGuide=true;
        if(CaptureIndex==5 || CaptureIndex==6)
        {
            UpgradeChoice=solar::moveOfferIndex;
            UpgradePlan=solar::movePanelScreen;
            UpgradePanelSlot=0;
            FString Scenario;
            if(FParse::Value(FCommandLine::Get(),TEXT("-SolarCapture="),Scenario) && Scenario==TEXT("rack"))
            {
                if(!Session.adjustInstalled(0,0,1) || !Session.adjustInstalled(0,1,3))
                { StopCapture(TEXT("Cannot adjust installed rack")); return; }
                if(CaptureIndex==6)
                {
                    solar::Build Check;
                    if(!Session.previewUpgrade(Session.panelMove.offer,Check))
                    { StopCapture(TEXT("Invalid rack proposal")); return; }
                    for(int I=0;I<2;++I) Session.panelMove.annualKWh[I]=Session.adjustmentEnergy(Life,I!=0);
                    UpgradeConfirm=true;
                }
            }
            else if(!Session.switchInstalled(0,solar::Site::Balcony))
            { StopCapture(TEXT("Cannot move panel to balcony")); return; }
            else if(CaptureIndex==6)
            {
                UpgradeConfirm=UpgradeComparing=true;
                if(TestBench.openUpgrade(Session,Life,AppView,UpgradeChoice,-1)) OpenTestBench();
            }
        }
        if(CaptureIndex==7) Session.upgrade.swapCatalog=true;
        if(CaptureIndex>=8 && CaptureIndex<=10)
        {
            AuxiliaryChoice={2,1,3,1};
            const auto Draft=solar::auxiliary::plan(Session,AuxiliaryChoice,&Life);
            if(!Draft.ready() || (CaptureIndex!=8 && !solar::auxiliary::install(Session,Life,Draft.order)))
            { StopCapture(TEXT("Cannot prepare second inverter")); return; }
            AuxiliaryOpen=CaptureIndex==8;
        }
    }
    // Exercise the same pair parser, local dataset and comparison replay
    // as the picker, using public city-centre points only.
    FString AddressCase;
    if(FParse::Value(FCommandLine::Get(),TEXT("-SolarLocation="),AddressCase))
    {
        solarcity::Coordinates Input;
        const bool Foreign=AddressCase==TEXT("regional");
        const bool Average=AddressCase==TEXT("mean");
        Input.entering=true;
        Input.year=Average?0:2025;
        if(!Input.pastePair(Foreign?"48.85661, 2.35222":"50.11092, 8.68213")) {StopCapture(TEXT("Location input"));return;}
        const auto Climate=solarcity::localData(Input);
        if(Climate.active(Input.station)==Foreign) {StopCapture(TEXT("Unexpected weather provider"));return;}
        UE_LOG(LogTemp,Display,TEXT("SolarCapture local weather grid=%d yyyy=%d source=%d Jan=%.3f Jun=%.3f"),
               Climate.cell,Climate.year,Input.station,Climate.ghi[0],Climate.ghi[5]);
        if(AppView==8)
        {
            if(!TestBench.setCity(Input.station,Climate)) {StopCapture(TEXT("Comparison location"));return;}
            LabDirty=7;
        }
        else
        {
            if(AddressCase==TEXT("map") || AddressCase==TEXT("zoom") || AddressCase==TEXT("edge") || AddressCase==TEXT("foreign"))
            {
                if(AddressCase==TEXT("edge")) Input.pastePair("50.77535, 6.08389");
                if(AddressCase==TEXT("foreign")) Input.pastePair("48.85661, 2.35222");
                Input.openMap(Input.station);
                if(AddressCase==TEXT("zoom") || AddressCase==TEXT("edge"))
                {
                    if(!solarcity::openDetail(Input)) {StopCapture(TEXT("Missing German detail"));return;}
                    const auto& Grid=solarcity::detailFor(Input.col,Input.row).grid;
                    const solarcity::LocalFrame Area(Grid);
                    const int OriginalCell=solarcity::localData(Input).cell;
                    const int RightCell=Area.next(OriginalCell,1,0);
                    if(RightCell<0 || !Area.selectCell(Input,Area.hit(Area.cx(RightCell),Area.cy(RightCell))) ||
                       solarcity::localData(Input).cell!=RightCell || !Area.selectCell(Input,Area.next(RightCell,-1,0)) ||
                       solarcity::localData(Input).cell!=OriginalCell)
                    {StopCapture(TEXT("Refinement hit test"));return;}
                    UE_LOG(LogTemp,Display,TEXT("SolarCapture detail cells=%d original=%d right=%d"),Grid.count,OriginalCell,RightCell);
                }
                if(AddressCase==TEXT("foreign") && (solarcity::openDetail(Input) || solarcity::localData(Input).cell>=0))
                {StopCapture(TEXT("Foreign location zoomed"));return;}
            }
            if(AddressCase==TEXT("cities")) Input={};
            CityCoordinates=Input;
            CityChoice=solarcity::first(Input.station);
        }
    }
    // -SolarTrace=1..5 exercises the actual ledger of a completed test
    // or the active retrofit proposal, without confirming a purchase.
    int32 TracePage=0;
    LabTrace=-1;
    if(FParse::Value(FCommandLine::Get(),TEXT("-SolarTrace="),TracePage) && CaptureGroup!=8)
    {
        if(AppView==8 && !TestBench.upgradeView())
        {
            TestBench.period(365);
            TestBench.finish();
        }
        if(AppView!=8 && !UpgradeComparing && !AuxiliaryOpen) {StopCapture(TEXT("No calculation to inspect"));return;}
        LabTrace=FMath::Clamp(TracePage-1,0,4);
    }
    CaptureWithHud=!Study && (Film || View==solar::photo::View::Plan || Shot>=4 ||
        FParse::Param(FCommandLine::Get(),TEXT("SolarDeliveryHud")));
    if(CaptureGroup==13)
    {
        if(CaptureIndex<4)
        {
            FirstGuide.start();
            for(int I=0;I<CaptureIndex;++I) FirstGuide.next();
        }
        else if(CaptureIndex==9)
        {
            FirstGuide.choose(false);
            SettingsOpen=InfoOpen=true;
        }
        else
        {
            FirstGuide.choose(false);
            if(CaptureIndex==6) UpgradeGuide=true;
            if(CaptureIndex==17)
            {
                Front=Page::Equipment;
                solaradvice::ui={};
            }
            else if(CaptureIndex>=10)
            {
                const int Views[]={1,2,3,4,5,10,solarphone::liveView};
                AppView=Views[CaptureIndex-10];
            }
            if(CaptureIndex==7 || CaptureIndex==8)
            {
                if(!Session.beginEnvironment(Life) ||
                   !Session.addEnvironment(CaptureIndex==7?solar::Item::Maple:solar::Item::House))
                { StopCapture(TEXT("Cannot add shadow object")); return; }
                Session.placeEnvironment(CaptureIndex==7?-700.:-1830.,0.);
                Session.resizeEnvironment(0,40);
                AppView=7; EnvYaw=-90.; EnvPitch=64.; EnvZoom=.48;
                const auto Sun=Life.sun();
                UE_LOG(LogTemp,Display,TEXT("SolarCapture direct %.3f to %.3f, PV %.2f W to %.2f W"),
                    solar::directShade(Session.cfg.spec(),Sun).fraction(),
                    solar::directShade(Session.environment.draft.spec(),Sun).fraction(),
                    Life.pv,Session.environmentPreview(Life));
                Surroundings->Additions(Session);
            }
            if(CaptureIndex!=8 && !FirstGuide.show(FirstTopic()))
            { StopCapture(TEXT("No guide for scene")); return; }
        }
    }
    if(CaptureGroup!=13) FirstGuide={};
    PlanningFace=CaptureWithHud?Session.cfg.workFace():solar::Face::Auto;
    Rebuild();
    Animate();
    const auto Lens=solar::photo::camera(View);
    Eye=FVector(Lens.eye.x,Lens.eye.y,Lens.eye.z);
    Look=(FVector(Lens.aim.x,Lens.aim.y,Lens.aim.z)-Eye).Rotation();
    CaptureFov=float(Lens.horizontalFov);
    if(Shot==19)
    {
        Eye=FVector(72.,-111.,161.);
        Look=(FVector(339.,0.,99.)-Eye).Rotation();
        CaptureFov=57.f;
    }
    else if(Shot==20) CaptureFov=56.f;
    else if(Shot==16)
    {
        Eye=FVector(-728.,-312.,379.);
        Look=(FVector(-32.,solar::liftY,248.)-Eye).Rotation();
        CaptureFov=62.f;
    }
    else if(Shot==7 && Life.active)
    {
        Animate();
        CaptureFov=72.f;
    }
    else if(Session.delivering() || Shot==4 || Shot>=8)
    {
        Animate();
        CaptureFov=Shot==4?68.f:Shot==17?56.f:Shot>=15?87.f:Shot==8 && AtTitle()?63.f:Shot>=8?72.f:64.f;
    }
    if(Operator && FreightActor)
    {
        TInlineComponentArray<UInstancedStaticMeshComponent*> Instances(FreightActor);
        bool Found=false;
        for(auto* Component:Instances)
        {
            FTransform Frame;
            if(!Component->GetStaticMesh()) continue;
            const FName MeshName=Component->GetStaticMesh()->GetFName();
            if((MeshName!=FName(TEXT("SM_Work_099")) && MeshName!=FName(TEXT("SM_Work_040"))) ||
               !Component->GetInstanceTransform(0,Frame,true)) continue;
            const FVector Head=Frame.GetLocation();
            const auto Axis=Frame.GetRotation();
            const FVector Offset=Preset==21?FVector(43.,89.,-6.):Preset==22?FVector(-115.,98.,-20.):FVector(281.,76.,-45.);
            Eye=Head+Axis.RotateVector(Offset);
            const FVector Target=Head+FVector(0,0,Preset==21?-7.:Preset==22?-36.:-69.);
            Look=(Target-Eye).Rotation();
            CaptureFov=Preset==21?50.f:Preset==22?64.f:78.f;
            if(Preset==21)
                CaptureFocus=float(FVector::DotProduct(Frame.TransformPosition(FVector(0,7.85,.60))-Eye,Look.Vector()));
            Found=true;
            break;
        }
        if(!Found) {StopCapture(TEXT("Operator head mesh unavailable."));return;}
    }
    else if(Preset==24 || Preset==25)
    {
        Eye=Preset==24?FVector(661.,-850.,182.):FVector(-30.,-185.,960.);
        Look=Preset==24?FRotator(16.,-27.,0.):FRotator(-5.,72.,0.);
        CaptureFov=Preset==24?70.f:49.f;
    }
    else if(Preset>=26)
    {
        // Repeatable, non-interactive inspection of the same façade in
        // daylight and at dusk. Use actual surfaces and camera projection.
        const bool Street=Preset==30 || Preset==40 || Preset==41 || Preset>=43, Terrace=Preset==31, Near=Preset==27 || Preset==29;
        Eye=Street?FVector(-695.,-819.,169.):Terrace?FVector(-691.,535.,421.):
            Near?FVector(-285.,640.,168.):FVector(-1120.,920.,325.);
        const auto Aim=Street?FVector(-1160.,644.,205.):Terrace?FVector(180.,43.,413.):
            Near?FVector(15.,352.,157.):FVector(15.,35.,305.);
        Look=(Aim-Eye).Rotation();
        CaptureFov=Street?68.f:Near?60.f:72.f;
        if(Preset>=32 && !Street)
        {
            Eye=Preset==42?FVector(-947.,-972.,166.):FVector(-1290.,760.,184.);
            Look=(FVector(15.,25.,319.)-Eye).Rotation();
            CaptureFov=71.f;
        }
        if(Preset>=32 && (RainLevel>0.f || FlakeLevel>0.f))
            Showers->FallingWater(Session.cfg,Phase,Eye,RainLevel,FlakeLevel,false);
    }
    if(CaptureGroup==1 && (CaptureIndex==2 || CaptureIndex==3))
    {
        const bool StreetView=CaptureIndex==2;
        Eye=StreetView?FVector(-1230.,-971.,167.):FVector(-5220.,-4800.,6550.);
        Look=((StreetView?FVector(30.,80.,275.):FVector(-220.,0.,60.))-Eye).Rotation();
        CaptureFov=StreetView?78.f:104.f;
        CaptureWithHud=false;
    }
    if(CaptureGroup==6 && (CaptureIndex==4 || CaptureIndex==5))
    {
        const auto Clock=MakeUnique<solar::Life>();
        Clock->begin(Session.cfg,Session.settledPolicy,2027,6,15,19.5);
        Clock->running=false;
        if(Life.active) Life.hour=19.5;
        else { Session.review.month=5; Session.review.hour=19.5; }
        Yard->TimeOfDay(Session,Clock.Get(),false,false,0.f,0.f,0.f);
        const auto EnvSun=Clock->sun();
        const auto Grade=solarlook::FDayGrade::At(float(EnvSun.up),float(EnvSun.west));
        Surroundings->Interior(Yard->DuskLevel(),Grade.Blue);
        // Use the ordinary clear-weather surface state of the review clock.
        Yard->SurfaceWeather(0.f,0.f,0.f,0.f,Grade.Gold);
        Surroundings->SurfaceWeather(0.f,0.f,0.f,0.f,Grade.Gold);
        CaptureWithHud=false;
    }
    if(CaptureGroup==1)
    {
        TInlineComponentArray<UInstancedStaticMeshComponent*> Instances(Yard.Get());
        int Total=0,Linden=0,Apples=0;
        for(auto* Component:Instances)
        {
            if(!Component->GetStaticMesh()) continue;
            const auto Name=Component->GetStaticMesh()->GetFName();
            const int N=Component->GetInstanceCount();
            Total+=N;
            if(Name==FName(TEXT("SM_Work_106"))) Linden+=N;
            if(Name==FName(TEXT("SM_Work_108"))) Apples+=N;
        }
        UE_LOG(LogTemp,Display,TEXT("QASet %s instances=%d linden=%d apples=%d custom=%d style=%d"),
            *CaptureLabel,Total,Linden,Apples,int(Session.cfg.customEnvironment),int(Session.cfg.homeStyle));
    }
    if(CaptureGroup==3)
    {
#if __has_include("SolarProducts.inl")
#include "SolarProducts.inl"
#else
        StopCapture(TEXT("Product rig missing.")); return;
#endif
    }
    if(CaptureGroup==4)
    {
#if __has_include("SolarOverlaps.inl") && __has_include("ProductOverlapCases.h")
#include "SolarOverlaps.inl"
#else
        StopCapture(TEXT("Overlap cases missing.")); return;
#endif
    }
    if(CaptureGroup==5)
    {
        FloorUp=CaptureIndex>=5;
        const int RoomIndex=CaptureIndex%5;
        AppView=1;
        Life.hour=13.;
        Life.layoutDirty=true;
        Animate();
        CaptureWithHud=false;
        const auto& B=Session.cfg;
        const auto Floor=FloorUp?solar::Face::OG:solar::Face::EG;
        const auto P=B.surface({Floor,B.house().front,0.});
        const FVector Origin(P.x,P.y,P.z);
        const bool MainFloor=Floor==solar::livingFloor(B);
        const TCHAR* RoomNames[]={TEXT("Hausansicht"),TEXT("Esszimmer"),TEXT("Wohnzimmer"),
            MainFloor?TEXT("Schlafzimmer"):TEXT("Arbeitszimmer"),MainFloor?TEXT("Arbeitszimmer"):TEXT("Schlafzimmer")};
        CaptureLabel=FString(FloorUp?TEXT("OG-"):TEXT("EG-"))+RoomNames[RoomIndex];
        const bool Back=RoomIndex>=3;
        const auto Aim=Origin+FVector(!RoomIndex?565.:Back?882.:354.,!RoomIndex?0.:RoomIndex%2?-282.:282.,55.);
        Eye=Aim+(RoomIndex?FVector(-76.,RoomIndex%2?358.:-358.,637.):FVector(-762.,56.,1104.));
        Look=(Aim-Eye).Rotation();
        CaptureFov=RoomIndex?78.f:77.f;
    }


    if(CaptureGroup==9 && (CaptureIndex<=5 || CaptureIndex>=13))
    {
        ASolarSet::UpgradeCamera(*this,Eye,Look);
        CaptureFov=CaptureIndex>=13?52.f:65.f;
        if(CaptureIndex==5 || CaptureIndex==21)
        {
            const auto& House=Session.cfg;
            const auto Site=House.unitAt(0.,House.stationOffset(1)*.5,35.);
            const FVector Aim(Site.x,Site.y,Site.z);
            Eye=Aim+FVector(-221.,-36.,75.);
            Look=(Aim-Eye).Rotation();
            CaptureWithHud=false;
        }
    }
    if(CaptureGroup==7 && CaptureIndex>=9)
    {
        CaptureWithHud=false;
        const auto& Building=Session.cfg;
        const double FrontX=Building.house().front;
        const auto PointAt=[&](FVector Camera,FVector Target,float Fov)
        {
            Eye=Camera;
            Look=(Target-Camera).Rotation();
            CaptureFov=Fov;
        };
        if(CaptureIndex==9) PointAt({FrontX-1450.,-650.,960.},{FrontX+150.,0.,425.},54.f);
        if(CaptureIndex==10) PointAt({FrontX-500.,-530.,520.},{FrontX-90.,0.,330.},51.f);
        if(CaptureIndex==11) PointAt({FrontX-990.,-524.,355.},{FrontX,-301.,302.},61.f);
        if(CaptureIndex==17) PointAt({FrontX-990.,-524.,355.},{FrontX,-301.,302.},61.f);
        if(CaptureIndex==18) PointAt({FrontX-510.,-644.,202.},{FrontX,-422.,166.},53.f);
        if(CaptureIndex==19) PointAt({FrontX-704.,-756.,933.},{FrontX+108.,-156.,640.},60.f);
        if(CaptureIndex==12) PointAt({-1750.,-160.,300.},{-2215.,-58.,295.},48.f);
        if(CaptureIndex==13 || CaptureIndex==14)
        {
            Session.ac.slide=CaptureIndex==13?0.:1.;
            WorkerHands->SetActorHiddenInGame(false);
            WorkerHands->ACConnection(Session);
            const solar::ACFrame LensAC(WorkView);
            Eye={LensAC.eye.x,LensAC.eye.y,LensAC.eye.z};
            Look=FVector(LensAC.forward.x,LensAC.forward.y,LensAC.forward.z).Rotation();
            CaptureFov=float(solar::acview::fov);
        }
        if(CaptureIndex==15 || CaptureIndex==16)
        {
            extern bool SolarPaintPortrait(ASolarSet&,int,int,int);
            const bool Thin=CaptureIndex==16;
            const FVector Pivot(-438.,62.,150.);
            Installed->SetActorLocationAndRotation(Pivot,FRotator::ZeroRotator);
            Installed->SetActorHiddenInGame(false);
            if(!SolarPaintPortrait(*Installed.Get(),3,Thin?3:1,0))
            { StopCapture(TEXT("Cannot inspect module plug")); return; }
            const FVector Target=Pivot+(Thin?FVector(-1.28,-41.,21.):FVector(.42,-36.,7.));
            PointAt(Target+FVector(Thin?-36.:36.,-11.,5.),Target,38.f);
        }
    }
    if(CaptureGroup==10 && ((CaptureIndex>=2 && CaptureIndex<8) || CaptureIndex==11 || CaptureIndex>=15)) CaptureFov=64.f;
    if(CaptureGroup==12 && CaptureIndex>=15 && CaptureIndex<=17) CaptureFov=65.f;
    if(CaptureGroup==12 && CaptureIndex>=10 && CaptureIndex<=12)
    {
        const bool GardenShot=CaptureIndex==10;
        const double WallX=Session.cfg.house().front;
        Eye=GardenShot?FVector(-2020.,0.,494.):FVector(WallX-670.,-55.,157.);
        Look=((GardenShot?FVector(-850.,0.,292.):FVector(WallX,0.,150.))-Eye).Rotation();
        CaptureFov=GardenShot?73.f:65.f;
        CaptureWithHud=false;
    }
    if(ArrayProof)
    {
        FVector Aim;
        double Distance=0.;
        SolarArrayFrame(Session.cfg,Aim,Distance);
        Eye=Aim+FRotator(Session.cfg.vertical()?14.:30.,191.,0.).Vector()*Distance;
        Look=(Aim-Eye).Rotation();
        CaptureFov=53.f;
        CaptureWithHud=false;
    }
    else if(MistProof && !CompareLab)
    {
        CaptureWithHud=false;
        Eye=FVector(-1660.,-1435.,235.);
        Look=(FVector(30.,80.,275.)-Eye).Rotation();
        CaptureFov=86.f;
    }
    else if(LightProof && !CompareLab)
    {
        const auto Point=Session.cfg.unitAt(0.,0.,28.);
        const FVector Aim(Point.x,Point.y,Point.z);
        Eye=Aim+FVector(-157.,-81.,56.);
        Look=(Aim-Eye).Rotation();
        CaptureFov=53.f;
        CaptureWithHud=false;
    }
    if(CaptureGroup==16)
    {
        const auto& Home=Session.cfg;
        const auto Trial=solar::lunar::position(Life.year,Life.month,Life.day,Life.hour,Home.city,Home.localWeather);
        const auto Ref=CaptureIndex==5 || CaptureIndex==7?
            solar::lunar::position(2024,1,25,0.,Home.city,Home.localWeather):Trial;
        Eye=FVector(-1300.,630.,250.);
        Look=FVector(-Ref.south,-Ref.west,Ref.up).RotateAngleAxis(-Home.headingDeg,FVector::UpVector).Rotation();
        CaptureFov=15.f;
        if(CaptureIndex>=8)
        {
            // Fixed framing for paired clear/cloudy shots and the night control.
            auto SunClock=MakeUnique<solar::Life>(Life);
            if(CaptureIndex==11) SunClock->hour=12.;
            const auto Axis=SunClock->sun();
            Look=FVector(-Axis.south,-Axis.west,Axis.up).RotateAngleAxis(-Home.headingDeg,FVector::UpVector).Rotation();
            CaptureFov=32.f;
        }
        CaptureWithHud=false;
        UE_LOG(LogTemp,Display,TEXT("SolarMoon phase=%.4f lit=%.4f up=%.4f weather=%d"),Trial.phase,Trial.lit,Trial.up,WeatherFX);
    }
    if(Study) StudyFrame();
    SetActorLocationAndRotation(Eye,Look);
    CaptureFile.Reset();
    CaptureStart=FPlatformTime::Seconds();
    ReadySince=0.;
    StableFrames=0;
    UE_LOG(LogTemp,Display,TEXT("SolarCapture waiting for %s"),Study?TEXT("werkfilm"):Film?TEXT("freightfilm"):*CaptureLabel);
}

// Dedicated close-up reel. Always render the current runtime's objects. No
// camera or state changes are made to the playable tours or normal sessions.
void ASolarPawn::StudyFrame()
{
    using namespace solarcapture;
    const int32 Cut=CaptureIndex/StudySpan;
    const int32 Local=CaptureIndex%StudySpan;
    const double U=double(Local)/(StudySpan-1);
    const double Ease=U*U*(3.-2.*U);
    const FVector Z=FVector::UpVector;
    const auto Aim=[&](FVector Camera,FVector Focus,double Fov)
    {
        Eye=Camera;
        Look=(Focus-Eye).Rotation();
        CaptureFov=float(Fov);
    };
    if(Cut==0)
    {
        Eye=FVector(-320.+311.*U,-140.+309.*U,913.+196.*U);
        Look=FRotator(-6.+3.*Ease,74.-8.*U,0.);
        CaptureFov=54.f;
    }
    else if(Cut==1)
    {
        Aim(FVector(580.+98.*U,-1015.+305.*U,146.+81.*U),
            FVector(1062.,-1126.+53.*U,332.+42.*U),70.);
    }
    else if(Cut>=2 && Cut<=5)
    {
        // Time remapping happens only on the freight clock, so the load,
        // hydraulics, trolley and operator stay on precisely the same beat.
        constexpr double Start[]={.402,.556,.678,.798}, End[]={.555,.665,.796,.949};
        const double T=FMath::Lerp(Start[Cut-2],End[Cut-2],U);
        Session.tick(FMath::Max(0.,T-Session.freightT)*solar::freightSeconds);
        Animate();
        const auto P=solartruck::Route(solartruck::Phase(Session.freightT),solartruck::TruckY(Session.freightT));
        const auto F=P.Forward(),L=FVector(-F.Y,F.X,0.);
        const auto Deck=Z*solartruck::DeckHeight(Session.freightT);
        if(Cut==2)
            Aim(P.Center+FVector(474.-40.*U,-329.-46.*U,270.-43.*U),
                P.Center+F*53.+Deck+Z*72.,60.);
        else if(Cut==3)
        {
            const auto Target=P.Center+F*170.+Z*151.+Deck;
            Aim(Target+FVector(113.-14.*U,-62.+50.*U,4.-15.*U),Target,48.);
            FTransform FaceFrame;
            if(LocatePart(FreightActor,TEXT("SM_Work_099"),FaceFrame))
                CaptureFocus=float(FVector::DotProduct(FaceFrame.TransformPosition(FVector(0,7.85,.60))-Eye,Look.Vector()));
        }
        else if(Cut==4)
        {
            FTransform HandleFrame;
            const auto Pivot=LocatePart(FreightActor,TEXT("SM_Work_088"),HandleFrame)?
                HandleFrame.GetLocation():P.Center+F*129.+Z*108.;
            const auto Target=Pivot-F*4.+Z*3.;
            Aim(Target-L*(77.+15.*U)-F*(38.+18.*U)+Z*(31.+8.*U),Target,48.);
            CaptureFocus=float(FVector::DotProduct(Pivot-Eye,Look.Vector()))-8.f;
        }
        else
            Aim(P.Center+F*238.-L*335.+Z*(98.+15.*U), P.Center+F*89.+Z*86.,69.);
    }
    else if(Cut==6)
    {
        if(Local) Session.climb(6.*StudyAdvance()/(StudySpan-1));
        Animate();
        CaptureFov=86.f;
    }
    else if(Cut==7)
    {
        // A single, slowed ratchet action, with the same glove/socket contact
        // function and full return stroke as the hold-to-tighten interaction.
        Session.torque=.022+.956*U;
        Animate();
        CaptureFov=53.f;
    }
    else
        Aim(FVector(-1540.+370.*U,-870.-490.*U,717.+122.*U),
            FVector(430.,35.,318.),54.);
    SetActorLocationAndRotation(Eye,Look);
}

void ASolarPawn::TickCapture()
{
    if(CaptureEnded) return;
    static double PreviousTick=0.;
    const double TickNow=FPlatformTime::Seconds();
    if(CaptureGroup && PreviousTick>0. && CaptureFile.IsEmpty() && StableFrames>=16)
        UE_LOG(LogTemp,Display,TEXT("QAFrame %s wall_ms=%.4f"),*CaptureLabel,(TickNow-PreviousTick)*1000.);
    PreviousTick=TickNow;
    if(AppView==8)
    {
        // The lab normally updates only when its clock advances. With a
        // frozen clock, refresh after streaming and exposure have settled.
        if(StableFrames==24 || StableFrames==48 || StableFrames==72) LabLight=-999;
        UpdateLab(0.);
    }
    // An index alone isn't a running preset. In particular a replay never
    // calls SetCaptureFrame. Subtracting zero from the platform clock would
    // count the machine's uptime and could close the entire game on frame 1.
    if(CaptureStart<=0. || CaptureLimit<=0 || CaptureFolder.IsEmpty())
    {
        UE_LOG(LogTemp,Warning,TEXT("SolarCapture inactive, ignoring frame index=%d limit=%d start=%.3f tour=%d"),
            CaptureIndex,CaptureLimit,CaptureStart,int(Tour.IsValid()));
        CaptureIndex=-1;
        return;
    }
    const bool Study=CaptureLimit==solarcapture::StudyFrames;
    const bool Film=CaptureLimit==solarcapture::MovieFrames || Study;
    const double Now=FPlatformTime::Seconds();
    if(!CaptureFile.IsEmpty())
    {
        if(Now-CaptureStart>60.) { StopCapture(TEXT("Viewport PNG not written.")); return; }
        FIntPoint Size;
        if(FScreenshotRequest::IsScreenshotRequested() || !solarcapture::HasPng(CaptureFile,Size)) return;
        if(Study)
        {
            if(CaptureIndex%solarcapture::StudyRate==0)
            {
                UE_LOG(LogTemp,Display,TEXT("SolarCapture werkfilm: %d / %d"),CaptureIndex,CaptureLimit);
            }
            CaptureIndex+=solarcapture::StudyAdvance();
            if(CaptureIndex>=CaptureLimit) { StopCapture(); return; }
            if(CaptureIndex%solarcapture::StudySpan==0) { SetCaptureFrame(); return; }
            StudyFrame();
            CaptureFile.Reset();
            CaptureStart=Now;
            StableFrames=0;
            return;
        }
        if(Film)
        {
            if(CaptureIndex%solarcapture::MovieRate==0)
            {
                UE_LOG(LogTemp,Display,TEXT("SolarCapture freightfilm: %d / %d"),CaptureIndex,CaptureLimit);
            }
            if(++CaptureIndex>=CaptureLimit)
            {
                if(Session.stage!=solar::Stage::Unpack || Session.opening!=4.)
                    StopCapture(TEXT("Freight sequence did not finish."));
                else StopCapture();
                return;
            }
            // Deterministic timeline, independent of readback and GPU speed.
            const double Seconds=double(CaptureIndex)/solarcapture::MovieRate;
            if(Seconds<=26.) Session.tick(1./solarcapture::MovieRate);
            else
            {
                const double Delta=Seconds-26.;
                const int N=FMath::Clamp(int((Delta-.5)/1.53)+1,0,4);
                if(Delta>=.5 && Session.boxes<N) Session.openBox();
                if(Session.opening<Session.boxes) Session.tick(1./solarcapture::MovieRate);
            }
            Animate();
            CaptureFile.Reset();
            CaptureStart=Now;
            StableFrames=0;
            return;
        }
        const auto Direction=Yard->SolarDirection();
        FMinimalViewInfo CameraInfo;
        CalcCamera(0.f,CameraInfo);
        CaptureReport+=FString::Printf(TEXT("%s,%s,%d,%d,%.2f,%.2f,%.2f,%.3f,%.3f,%.2f,%d,%.3f,%d,%.3f,%.3f,%s\n"),
            *CaptureLabel,*FEngineVersion::Current().ToString(),Size.X,Size.Y,
            CameraInfo.Location.X,CameraInfo.Location.Y,CameraInfo.Location.Z,CameraInfo.Rotation.Pitch,CameraInfo.Rotation.Yaw,double(CameraInfo.FOV),Session.cfg.items,
            Session.cfg.wireLength()*.01,StableFrames,Direction.Pitch,Direction.Yaw,*MissingMaterials);
        UE_LOG(LogTemp,Display,TEXT("SolarCapture saved %dx%d: %s"),Size.X,Size.Y,*CaptureFile);
        if(++CaptureIndex==CaptureLimit)
        {
            if(!FFileHelper::SaveStringToFile(CaptureReport,*FPaths::Combine(CaptureFolder,TEXT("frames.csv")),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
                StopCapture(TEXT("Could not save frames.csv."));
            else StopCapture();
        }
        else SetCaptureFrame();
        return;
    }
    if(Now-CaptureStart>1800.)
    {
        UE_LOG(LogTemp,Error,TEXT("SolarCapture view=%d elapsed=%.3f s warmup=%d"),CaptureIndex,Now-CaptureStart,StableFrames);
        StopCapture(TEXT("Timed out waiting for rendering."));
        return;
    }
    if(CaptureGroup==8 && CaptureIndex!=19 && solaradvice::ui.view==solaradvice::Screen::Busy)
    {
        auto& A=solaradvice::ui;
        if(!A.poll()) return;
        UE_LOG(LogTemp,Display,TEXT("SolarCapture offers=%d best=%d load=%.3f"),int(A.pending->result.options.size()),A.selection,A.pending->result.loadKWh);
        if(CaptureIndex==8)
        {
            const auto& Options=A.pending->result.options;
            for(int I=0;I<int(Options.size());++I)
                if(Options[I].build.unit==2 && Options[I].build.panel==0 && Options[I].build.count==2 &&
                    Options[I].expanded.pack==1 && Options[I].plain.unit>=0 && !Options[I].uncertain)
                { A.selection=I; A.overview=false; A.change(solaradvice::Screen::Months); break; }
        }
        if(CaptureIndex==21 && A.pending->result.pickCount) A.choosePick(0);
        if(CaptureIndex==22 && A.pending->result.pickCount)
        {
            const auto& Options=A.pending->result.options;
            const auto& Last=Options[A.pending->result.picks[A.pending->result.pickCount-1]];
            A.panelFilter=Last.build.count;
            A.capacityFilter=int(std::lround(Last.build.storage()));
            A.yearFilter=FMath::CeilToInt(Last.years);
            A.filter();
            if(!A.pending->result.pickCount) {StopCapture(TEXT("Missing filtered offer"));return;}
        }
        if(CaptureIndex==23 || CaptureIndex==9)
        {
            A.capacityFilter=0;
            A.filter();
            if(!A.pending->result.pickCount) {StopCapture(TEXT("Missing PV-only offer"));return;}
        }
        if(CaptureIndex==14)
        {
            A.overview=false;
            const auto& Options=A.pending->result.options;
            for(int I=0;I<int(Options.size());++I)
                if(Options[I].priorCents>=0 && Options[I].build.count==4 && Options[I].build.panel==0)
                { A.selection=I; break; }
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("SolarAdvisorMath")) && CaptureIndex>=7 && CaptureIndex<=9)
        {
            if(CaptureIndex!=8 && A.pending->result.pickCount) A.choosePick(0);
            A.mathPage=CaptureIndex==8?2:1;
        }
        StableFrames=0;
    }
    if(FCString::Stristr(FCommandLine::Get(),TEXT("-SolarCapture=firstplan")) ||
       (CaptureGroup==10 && CaptureLimit==4) || (CaptureGroup==8 && (CaptureLimit==2 || CaptureLimit==7 || CaptureLimit==21)))
    {
        if(!FirstGuide.open())
        {
            FirstGuide.choose(false);
            if(!FirstGuide.show(FirstTopic())) { StopCapture(TEXT("Missing first use guide")); return; }
            if(CaptureGroup==10) FirstGuide.point=CaptureIndex%2;
        }
    }
    if(CaptureGroup==7 && CaptureIndex>=6 && CaptureIndex<=8 && Now-CaptureStart<16.) return;
    if(CaptureGroup==9 && CaptureIndex<=1 && Now-CaptureStart<12.) return;
    if(CaptureGroup==9 && CaptureIndex>=6 && CaptureIndex<=12 && PhoneUI.compareGrid)
    {
        const auto* Year=solarreturns::GridYear(*this);
        if(!Year) return;
        if(!Year->valid || Year->count!=3) {StopCapture(TEXT("Dock year failed"));return;}
        if(Year->rows[2].gridChargeKWh<=0.) {StopCapture(TEXT("No smart charging in Dock reference year"));return;}
        if(StableFrames==0) UE_LOG(LogTemp,Display,TEXT("SolarCapture tariff %d charge=%.2f cost=%.2f saving=%.2f"),
            CaptureIndex,Year->rows[2].gridChargeKWh,Year->rows[2].costEuro,Year->rows[2].savedEuro);
    }
    const auto* Client=GetWorld()->GetGameViewport();
    if(!Client || !Client->Viewport || !GetController() || Client->Viewport->GetSizeXY().X<=0 ||
       Client->Viewport->GetSizeXY().Y<=0 || FScreenshotRequest::IsScreenshotRequested()) return;
#if WITH_EDITOR
    if((GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) ||
        FAssetCompilingManager::Get().GetNumRemainingAssets()>0)
    {
        ReadySince=0.;
        StableFrames=0;
        return;
    }
#endif
    // Wait again after a camera cut. Give streaming, automatic exposure,
    // Lumen history and temporal anti-aliasing time to settle on this view.
    const bool Cut=!Film || !CaptureIndex || (Study && CaptureIndex%solarcapture::StudySpan==0);
    const bool LibraryShots=CaptureGroup==3 && FParse::Param(FCommandLine::Get(),TEXT("SolarLibraryPortraits"));
    if(++StableFrames<(LibraryShots?8:Cut?16:3)) return;
    if(ReadySince==0.)
    {
        if(IStreamingManager::Get().BlockTillAllRequestsFinished(1.f,false)>0) return;
        ReadySince=Now;
        StableFrames=LibraryShots?8:16;
    }
    const bool Catalogue=CaptureGroup==3 || CaptureGroup==4 || CaptureGroup==5 ||
        (CaptureGroup>=10 && !(CaptureGroup==10 && CaptureIndex==8)) || (CaptureGroup==8 && CaptureIndex>=15);
    if(Cut && (Now-ReadySince<(LibraryShots?.08:Catalogue?1.:3.) || StableFrames<(LibraryShots?8:Catalogue?32:80))) return;
    const FString Name=Study?FString::Printf(TEXT("werk-%04d.png"),CaptureIndex):Film?FString::Printf(TEXT("truck-%04d.png"),CaptureIndex):CaptureLabel+TEXT(".png");
    CaptureFile=FPaths::Combine(CaptureFolder,Name);
    CaptureStart=Now;
    FScreenshotRequest::RequestScreenshot(CaptureFile,false,false,false);
}

void ASolarPawn::StopCapture(const TCHAR* Error)
{
    CaptureEnded=true;
    if(Error) { UE_LOG(LogTemp,Error,TEXT("SolarCapture aborted: %s"),Error); }
    else { UE_LOG(LogTemp,Display,TEXT("SolarCapture complete: %s"),*CaptureFolder); }
    FPlatformMisc::RequestExit(false);
}

