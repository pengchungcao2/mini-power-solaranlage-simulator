#include "SolarRuntime.h"
#include "SolarLocalPicker.h"
#include "SolarAdvisor.h"
#include "SolarWidth.h"
#include "SolarEconomics.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Misc/FileHelper.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "SolarFreightView.h"
#include "SolarBalconyFlight.h"
#include "SolarRatchet.h"
#include "SolarMotion.h"
#include "RadioMenu.h"
#include "EngineUtils.h"

#include "Camera/CameraTypes.h"
#include "SolarLook.h"
#include "SolarLabDaylight.inl"
#include "SolarRenderWork.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "GameFramework/PlayerStart.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Async/Async.h"
#include "HAL/IConsoleManager.h"
#include "RHICommandList.h"
#include "RenderingThread.h"
#include "Misc/ScopeExit.h"
#include "SolarFeedback.inl"
#include "SolarRadio.inl"
#include "SolarGraphics.inl"
#include "SolarLighting.inl"
#include "SolarSettings.inl"
#include "SolarACInput.inl"
#include "SolarOutletPin.h"
#include "SolarFront.h"
#include "SolarLibraryControls.h"
#include "SolarLibraryStudio.h"
#include "SolarJourney.h"
#include "SolarApproach.h"
#include "SolarPhoneInput.inl"

#include "Misc/ConfigCacheIni.h"
solarlook::FProfile solarlook::Scene{};
int32 solarlook::Picture=0;
static solarlook::FProfile SolarPictureBase{};
static bool SolarPictureHeld=false;
void solarlook::HoldPicture()
{
    SolarPictureBase=Scene;
    SolarPictureHeld=true;
}
void solarlook::ChoosePicture(int32 Kind)
{
    if(!SolarPictureHeld) HoldPicture();
    // The scenery is picked on its own and is not part of a picture style.
    const int32 Scenery=Scene.Surroundings;
    Scene=SolarPictureBase;
    Scene.Surroundings=Scenery;
    Picture=Kind==1?1:0;
    // Miniatur brings its own interface colours ("Baukasten" in the art
    // direction: solid white cards, warm red actions, slate text). The
    // colours of the started style are kept and come back with Wohnlicht.
    {
        static bool BaukastenOn=false;
        static FLinearColor BaukastenKept[11];
        static FLinearColor BaukastenFill;
        FLinearColor* const BaukastenLive[11]={&solarui::Ink,&solarui::Panel,&solarui::Sub,&solarui::Edge,&solarui::Teal,
            &solarui::Snow,&solarui::Soft,&solarui::CoinGold,&solarui::Gold,&solarui::Mint,&solarui::OnAccent};
        if(Picture==1 && !BaukastenOn)
        {
            const FLinearColor BaukastenTone[11]={solarui::rgb(0xffffff,.97f),solarui::rgb(0xeef1f7,.98f),solarui::rgb(0xe4e8f1,.98f),
                solarui::rgb(0x1e2846,.16f),solarui::rgb(0xffe3da,.985f),solarui::rgb(0x33384a),solarui::rgb(0x7b8194),
                solarui::CoinGold,solarui::rgb(0xff6b4a),solarui::rgb(0xc94a2e),solarui::OnAccent};
            for(int32 Slot=0;Slot<11;++Slot){ BaukastenKept[Slot]=*BaukastenLive[Slot]; *BaukastenLive[Slot]=BaukastenTone[Slot]; }
            // Seen in the engine: with a white OnAccent the delivery message on
            // the phone vanished, that ink is also used on white cards. Only
            // captions on the action fill turn white.
            BaukastenFill=solarui::OnFill;
            solarui::OnFill=solarui::rgb(0xffffff);
            BaukastenOn=true;
        }
        else if(Picture!=1 && BaukastenOn)
        {
            for(int32 Slot=0;Slot<11;++Slot) *BaukastenLive[Slot]=BaukastenKept[Slot];
            solarui::OnFill=BaukastenFill;
            BaukastenOn=false;
        }
    }
    if(Picture!=1) return;
    // Miniatur on top of the started profile, towards the target frames of
    // the art direction: saturated toy colour, a bright sky fill, no haze,
    // a quarter stop brighter.
    Scene.SatGain=FMath::Min(Scene.SatGain*1.38f,2.f);
    Scene.ContrastGain=FMath::Min(Scene.ContrastGain*1.10f,1.4f);
    Scene.SunGain=FMath::Min(Scene.SunGain*1.10f,2.5f);
    Scene.SkyGain*=1.25f;
    Scene.FogGain*=.08f;
    Scene.ShadowGamma=FMath::Max(Scene.ShadowGamma*.94f,.8f);
    // Seen in the engine: at a quarter stop the painted roof burnt out to
    // yellow under the high sun of the planning view.
    Scene.ExposureEV=FMath::Min(Scene.ExposureEV+.08f,3.f);
    Scene.BloomGain*=.9f;
    // The comparison views show the paint without the film curve of the main
    // view; the same saturation there turned the roof to signal red.
    Scene.LabSaturation*=.8f;
}
#include "SolarStyle.inl"

namespace solarrun
{
FVector WorldPoint(solar::V Value) { return FVector(Value.x,Value.y,Value.z); }
FString Slot() { return TEXT("SolarwerkCareer1"); }
int Cycle(int Value,int By,int Count) { return (Value+By+Count)%Count; }
void Recommend(solar::Build& B,bool Career)
{
    constexpr int Counts[]={1,2,2,2,3,4,4};
    B.count=Counts[int(B.site)];
    B.compactRows=!Career;
    B.panel=B.fence()?3:Career?2:0;
    B.unit=B.fence() && !Career?solar::hms400:B.count>2?1:0;
    if(B.wall() && B.wallAngle==90) B.wallAngle=70;
}
}

ASolarGameMode::ASolarGameMode()
{
    DefaultPawnClass=ASolarPawn::StaticClass();
    HUDClass=ASolarHUD::StaticClass();
}

AActor* ASolarGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
    if(AActor* Found=Super::ChoosePlayerStart_Implementation(Player)) return Found;
    return GetWorld()->SpawnActor<APlayerStart>();
}

ASolarPawn::ASolarPawn()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("ViewOrigin")));
    GetRootComponent()->SetMobility(EComponentMobility::Movable);
}

void ASolarPawn::ReadProgress()
{
    const FString ProgressSlot=solarrun::Slot();
    if(UGameplayStatics::DoesSaveGameExist(ProgressSlot,0))
    {
        // Deserialize precisely the bytes we will check before replacing a
        // career. A second game process may be using the same profile.
        TArray<uint8> Encoded;
        Save=UGameplayStatics::LoadDataFromSlot(Encoded,ProgressSlot,0) && !Encoded.IsEmpty()?
            Cast<USolarProgress>(UGameplayStatics::LoadGameFromMemory(Encoded)):nullptr;
        if(!Save || Save->ParkRevision<0 || Save->ParkRevision>1 ||
           Save->ParkMonth<-1 || Save->ParkMonth>=12 || Save->Records.Num()!=solar::levelCount ||
           (Save->CreditedEuros.Num()!=0 && Save->CreditedEuros.Num()!=solar::levelCount) ||
           (Save->StudioCreditedEuros.Num()!=0 && Save->StudioCreditedEuros.Num()!=solar::levelCount))
        {
            // Preserve incompatible save data. Playing in memory is still possible.
            CanSave=false;
            SaveOk=false;
            Save=nullptr;
            return;
        }
        CareerSnapshot.assign(Encoded.GetData(),Encoded.GetData()+Encoded.Num());
        for(int I=0;I<solar::levelCount;++I)
        {
            Profile.best[I]=FMath::Clamp(Save->Records[I],0,100);
            if(Save->StudioCreditedEuros.IsValidIndex(I))
                Profile.studio[I]=FMath::Clamp(Save->StudioCreditedEuros[I],0,solar::maxLevelCoins);
            if(Save->CreditedEuros.IsValidIndex(I))
                Profile.credited[I]=FMath::Clamp(Save->CreditedEuros[I],0,solar::maxLevelCoins);
            else
                // Legacy saves recorded only the score. Preserve amounts already paid
                // under their old conversion so a replay cannot claim those coins twice.
                Profile.credited[I]=Profile.best[I]*2;
        }
        Profile.restoreCredits(Save->Credits,Save->LabMilestones);
        Session.cfg.city=FMath::Clamp(Save->Region,0,solar::weather::cityCount-1);
        Profile.restoreEquipment(Save->Equipment,Save->ParkMonth);
    }
    else Save=Cast<USolarProgress>(UGameplayStatics::CreateSaveGameObject(USolarProgress::StaticClass()));
}

void ASolarPawn::StoreProgress()
{
    Profile.claimMilestones();
    if(!CanSave || !Save) return;
    Save->Records.SetNum(solar::levelCount);
    Save->CreditedEuros.SetNum(solar::levelCount);
    Save->StudioCreditedEuros.SetNum(solar::levelCount);
    for(int I=0;I<solar::levelCount;++I)
    {
        Save->Records[I]=Profile.best[I];
        Save->CreditedEuros[I]=Profile.credited[I];
        Save->StudioCreditedEuros[I]=Profile.studio[I];
    }
    Save->Credits=Profile.coins;
    Save->LabMilestones=Profile.milestones;
    if(CareerMode) Save->Region=Session.cfg.city;
    Save->Equipment=Profile.tools;
    if(CareerMode && Session.cfg.park() && (Session.step==solar::Step::Manage || Session.finished()))
    {
        Save->ParkMonth=Session.finished()?0:Session.farm.month;
        Save->ParkBlocks=Session.farm.groups;
        Save->ParkPanel=Session.cfg.panel;
        Save->ParkUnit=Session.cfg.unit;
        Save->ParkRegion=Session.cfg.city;
        Save->ParkPenalty=Session.deductions;
        Save->Funds=Session.farm.budget;
        Save->Condition=Session.farm.health;
        Save->OutputKWh=Session.farm.sold;
        Save->ParkRevision=1;
        Save->ParkCabinets=Session.farm.cabinets;
        Save->ParkContainers=Session.farm.containers;
        Save->ParkYears=Session.farm.years+(Session.finished() && Session.farm.years<1000000000 ? 1 : 0);
        Save->ParkGenerated=Session.farm.generated;
        Save->ParkStored=Session.farm.stored;
        Save->ParkRevenue=Session.farm.revenue;
        Save->ParkSpent=Session.farm.spent;
        Save->ParkLastSold=Session.farm.lastSold;
        Save->ParkLastPV=Session.farm.lastPV;
        Save->ParkLastRevenue=Session.farm.lastRevenue;
        Save->ParkLastDischarge=Session.farm.lastDischarge;
        Save->ParkLastLoss=Session.farm.lastLoss;
    }
    TArray<uint8> Data;
    SaveOk=UGameplayStatics::SaveGameToMemory(Save,Data) && !Data.IsEmpty();
    if(!SaveOk) return;
#if PLATFORM_WINDOWS
    // Same location and serialization as UE's FGenericSaveGameSystem.
    // Replace from a staged file under the same lock as the household slots.
    const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("SaveGames")/(solarrun::Slot()+TEXT(".sav")));
    solar::archive::Bytes Next(Data.GetData(),Data.GetData()+Data.Num());
    SaveOk=solar::archive::replaceProgress(*File,CareerSnapshot,Next);
    if(SaveOk) CareerSnapshot=MoveTemp(Next);
#else
    SaveOk=UGameplayStatics::SaveDataToSlot(Data,solarrun::Slot(),0);
#endif
}

// Device preferences belong to the local player, never to a particular
// house or to the career save. A header distinguishes an intentional
// empty selection from an absent or truncated file.
namespace
{
FString LibraryPath() { return FPaths::ProjectSavedDir()/TEXT("Config/DeviceSelection.txt"); }
}
void ASolarPawn::LoadLibrary()
{
    TArray<FString> Rows;
    if(!FFileHelper::LoadFileToStringArray(Rows,*LibraryPath()) || Rows.IsEmpty() ||
       Rows[0]!=FString::FromInt(Rows.Num()-1)) return;
    std::vector<std::string> Keys;
    for(int32 I=1;I<Rows.Num();++I) Keys.emplace_back(TCHAR_TO_UTF8(*Rows[I]));
    Library.restore(Keys,Profile);
}

bool ASolarPawn::SaveLibrary()
{
    solar::Selection Checked;
    Checked.restore(LibraryDraft.keys,Profile);
    if(Checked.keys!=LibraryDraft.keys) return false;
    if(Checked.keys!=Library.keys && CaptureIndex<0 && !Tour.IsValid())
    {
        const auto Target=LibraryPath(),Temporary=Target+TEXT(".tmp");
        auto& Files=IFileManager::Get();
        const auto Directory=FPaths::GetPath(Target);
        FString Contents=FString::FromInt(int32(Checked.keys.size()));
        for(const auto& Token:Checked.keys) { Contents+=TEXT("\n"); Contents+=UTF8_TO_TCHAR(Token.c_str()); }
        if((!Files.DirectoryExists(*Directory) && !Files.MakeDirectory(*Directory,true)) ||
           !FFileHelper::SaveStringToFile(Contents,*Temporary,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ||
           !Files.Move(*Target,*Temporary,true)) return false;
    }
    Library=MoveTemp(Checked);
    LibraryWriteFailed=false;
    return true;
}

void ASolarPawn::SetRearSetting(bool Enabled)
{
    if(ReportWrite || RearSetting()==Enabled) return;
    const bool ApplyNow=Life.currentBuild(Session.cfg);
    Session.cfg.rearEnabled=Session.original.rearEnabled=Session.undoPose.rearEnabled=Enabled;
    ++ForecastRevision;
    ++UpgradeRevision;
    UpgradeConfirm=false;
    if(ApplyNow) Life.applyEnvironment(Session.cfg);
    if(!Life.active && Session.finished() && !Session.cfg.park())
        Session.review.display(Session.cfg,Session.meter);
    if(AppView==8) TestBench.setRearSetting(Enabled);
}

void ASolarPawn::BeginPlay()
{
    Super::BeginPlay();
    solar::storagecycle::setTemperatureEnabled(!FParse::Param(FCommandLine::Get(),TEXT("SolarNoBatteryTemperature")));
    // Appliance power levels within each interval, see SolarLoadSeconds.h.
    solar::loadseconds::setEnabled(!FParse::Param(FCommandLine::Get(),TEXT("SolarPlainLoad")));
    // The game calculates on the five-year mean calendar. Clear and dull
    // days as in single years, see SolarDaySpread.h, only on request.
    solar::weather::spread::setEnabled(FParse::Param(FCommandLine::Get(),TEXT("SolarYearWeather")));
    solarlook::SelectStyle();
    solarlook::SelectSurroundings();
    solarlook::SelectLab();
    solarlook::HoldPicture();
    ConfigureSolarLighting();
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("SolarExposureCheck")))
        LightProbe=FSceneViewExtensions::NewExtension<FSolarLightProbe>();
#endif
    const bool LaunchEco=FParse::Param(FCommandLine::Get(),TEXT("SolarEco"));
    Yard=GetWorld()->SpawnActor<ASolarSet>();
    Surroundings=GetWorld()->SpawnActor<ASolarSet>();
    Installed=GetWorld()->SpawnActor<ASolarSet>();
    Moving=GetWorld()->SpawnActor<ASolarSet>();
    Lift=GetWorld()->SpawnActor<ASolarSet>();
    SnowSet=GetWorld()->SpawnActor<ASolarSet>();
    SnowSet->SetActorHiddenInGame(true);
    Showers=GetWorld()->SpawnActor<ASolarSet>();
    Showers->SetActorHiddenInGame(true);
    Inside=GetWorld()->SpawnActor<ASolarSet>();
    Parking=GetWorld()->SpawnActor<ASolarSet>();
    Inside->SetActorHiddenInGame(true);
    WorkerHands=GetWorld()->SpawnActor<ASolarSet>();
    Tool=GetWorld()->SpawnActor<ASolarSet>();
    DetailView=GetWorld()->SpawnActor<ASolarSet>();
    if(!Yard || !Surroundings || !Installed || !Moving || !Tool || !Lift || !DetailView) return;
    DetailView->SetActorLocation(FVector(0.,0.,5500.));
    Installed->EquipmentFinish=true;
    Moving->EquipmentFinish=true;
    DetailView->EquipmentFinish=true;
    Yard->Lighting();
    if(LaunchEco){Settings.quality=0; ApplyRendering(TEXT("start"));}
    if(StartCapture()) return;
    if(!StartTour()) { ReadProgress(); LoadLibrary(); }
    // Read the menu catalogue while the initial exterior is being constructed.
    PrefetchArchives();
    LoadPreferences();
    if(LaunchEco)
    {
        SettingsEcoOverride=true;
        Settings.quality=0; Settings.scale=0;
        ApplyRendering(TEXT("start"));
    }
    if(Tour.IsValid() && FParse::Param(FCommandLine::Get(),TEXT("SolarUltraTest")))
    {
        Settings.quality=4;
        Settings.scale=FParse::Param(FCommandLine::Get(),TEXT("SolarFixedUltraTest"))?5:0;
        ApplyRendering(TEXT("tour-ultra"));
    }
    Session.cfg.dwelling(0);
    solarrun::Recommend(Session.cfg,CareerMode);
    Rebuild();
    Animate();
}

void ASolarPawn::EndPlay(const EEndPlayReason::Type Reason)
{
    solarlibrary::studio::close(*this);
    LabBackdrop(nullptr);
    ReportWrite.Reset();
    if(SettingsOpen) SavePreferences();
    if(GraphicsProfile){GraphicsProfile->Restore();GraphicsProfile.Reset();}
    ClearFreight();
    CrewAssets.Reset();
    if(Reason==EEndPlayReason::Destroyed)
    {
        for(auto* Group:{Yard.Get(),Surroundings.Get(),Installed.Get(),Inside.Get(),Parking.Get(),SnowSet.Get(),Showers.Get(),WorkerHands.Get(),Moving.Get(),Tool.Get(),Lift.Get(),DetailView.Get()})
            if(IsValid(Group)) Group->Destroy();
    }
    ++RadioTicket;
    if(IsValid(RadioPlayer)) { RadioPlayer->Stop(); RadioPlayer->DestroyComponent(); }
    StopFeedback();
    RadioPCM.Empty();
    LightProbe.Reset();
    Super::EndPlay(Reason);
}

void ASolarPawn::ClearFreight()
{
    if(IsValid(FreightActor)) FreightActor->Destroy();
    FreightActor=nullptr;
    FreightSample=FVector2D(-1.,-1.);
    FreightBox=0; FreightRow=-1;
    FreightDistance=FreightYaw=FreightTilt=FreightPinch=0.; FreightZoom=1.;
    FreightDragging=FreightFinger=false;
    FreightReturn=0.;
}

void ASolarPawn::PrepareCrew()
{
    // The operator stays culled behind the closed truck. Avoid 30 synchronous
    // loads on the single frame when the tail lift first reveals the crew.
    // Keep a single handle across deliveries, released with this pawn.
    if(CrewAssets || IsRunningDedicatedServer()) return;
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("SolarColdDelivery"))) return;
#endif
    TArray<FSoftObjectPath> Paths;
    auto Include=[&Paths](int32 First,int32 Last)
    {
        for(int32 Id=First; Id<=Last; ++Id)
        {
            const FString Name=FString::Printf(TEXT("SM_Work_%03d"),Id);
            const FString Package=FString(TEXT("/Game/Solarwerk/Models/"))+Name;
            if(FPackageName::DoesPackageExist(Package))
                Paths.Emplace(Package+TEXT(".")+Name);
        }
    };
    Include(10,28);    // gloves, hardware, equipment and both ratchet meshes
    Include(42,45);    // helmet and glasses
    Include(70,89);    // operator, clothing and pallet truck
    Include(99,104);   // face, mouth and eyes
    if(!Paths.IsEmpty())
        CrewAssets=UAssetManager::GetStreamableManager().RequestAsyncLoad(MoveTemp(Paths));
}

void ASolarPawn::UpdateFreight()
{
    const auto& G=Session;
    // Swapping the draft layer must not leave the old direct descents
    // visible underneath it. Rebuild the static batch only on transition.
    const bool DraftWires=ShowingUpgrade() && (UpgradePlan==1 || UpgradePlan==2) &&
        G.upgrade.phase==solar::UpgradePhase::Idle && !G.cfg.directStations &&
        (G.cfg.unit==2 || G.cfg.unit==4 || G.cfg.unit==16 || G.cfg.sunEnergyXT()) && G.cfg.count+G.panelQuantity()>4;
    if(BranchDraft!=DraftWires){
        BranchDraft=DraftWires;
        Installed->Installation(G,false,BranchDraft);
    }
    if(ShowingUpgrade())
    {
        if(!IsValid(FreightActor))
        {
            FreightActor=GetWorld()->SpawnActor<ASolarSet>();
            FreightSample=FVector2D(-1.,-1.);
        }
        const FVector2D Current(64.+int(G.upgrade.phase)*64.+G.upgrade.links+UpgradeTask*1024.,
                                UpgradePlan?10.+UpgradeRevision:UpgradeT);
        if(FreightActor && FreightSample!=Current)
        {
            FreightActor->UpgradeScene(*this);
            FreightSample=Current;
        }
        return;
    }
    if(!G.delivering() || (Arrival && !ASolarSet::StreamFreight()))
    {
        if(FreightActor) ClearFreight();
        return;
    }
    if(!IsValid(FreightActor))
    {
        if(CrewAssets)
            UE_LOG(LogTemp,Display,TEXT("SolarCrew ready before delivery: %d"),int32(CrewAssets->HasLoadCompleted()));
        FreightActor=GetWorld()->SpawnActor<ASolarSet>();
        FreightSample=FVector2D(-1.,-1.);
    }
    if(Arrival)
    {
        // Build the exterior and the first visible crew pose under separate
        // arrival cards. Neither changes the order, camera or simulation clock.
        // Never block a card waiting on an outstanding streamable request.
        if(!FreightActor) return;
        if(!FreightActor->IsHidden()) FreightActor->SetActorHiddenInGame(true);
        const double Sample=Arrival==2 && CrewAssets && CrewAssets->HasLoadCompleted()?.222:0.;
        if(FreightSample.X!=Sample)
        {
            FreightActor->Freight(G.cfg,G.receipt,Sample,0.);
            FreightSample=FVector2D(Sample,0.);
        }
        return;
    }
    if(FreightActor && FreightActor->IsHidden()) FreightActor->SetActorHiddenInGame(false);
    // Sample the actor and tracking camera at exactly the same instant.
    // Quantising just the body to 24 Hz caused stutter and sliding hands on
    // faster displays. A paused or settled shot still reuses its pose.
    const FVector2D Current(G.freightT,G.opening);
    if(FreightActor && FreightSample!=Current)
    {
        FreightActor->Freight(G.cfg,G.receipt,G.freightT,G.opening);
        FreightSample=Current;
    }
    if(G.freightT<1.) solartruck::Frame(G.freightT,G.opening,Eye,Look);
    if(G.freightT<.95) return;
    auto* PC=Cast<APlayerController>(GetController());
    int32 W=0,H=0;
    if(PC) PC->GetViewportSize(W,H);
    FVector Aim;
    FRotator Angle;
    if(CaptureIndex>=0) FreightBox=G.boxes==4?0:G.boxes;
    const double Distance=solartruck::InspectionFrame(G.cfg,G.receipt,G.opening,FreightBox,FreightRow,
        W>0 && H>0?double(W)/H:16./9.,FreightYaw,FreightTilt,FreightZoom,Aim,Angle);
    if(G.freightT<1.)
    {
        const double Mix=solartruck::Blend(.95,1.,G.freightT);
        Eye=FMath::Lerp(Eye,Aim-Angle.Vector()*Distance,Mix);
        Look=FMath::Lerp(Look,Angle,Mix);
        return;
    }
    // Interpolate a pivot, radius and shortest turn. Interpolating camera
    // positions directly can take a shortcut through the centre of the box.
    const double Alpha=FreightDistance<=0. || CaptureIndex>=0?1.:1.-FMath::Exp(-9.*GetWorld()->GetDeltaSeconds());
    FreightAim=FMath::Lerp(FreightAim,Aim,Alpha);
    FreightDistance=FMath::Lerp(FreightDistance,Distance,Alpha);
    Look.Pitch=FMath::Lerp(Look.Pitch,Angle.Pitch,Alpha);
    Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+Alpha*FMath::FindDeltaAngleDegrees(Look.Yaw,Angle.Yaw));
    Look.Roll=0.;
    Eye=FreightAim-Look.Vector()*FreightDistance;
}

// The studio owns its preview load and camera. Previewing a layout must
// never advance energy, reset the real household or affect a receipt.
void ASolarPawn::RefreshHouseModel()
{
    StudioRoomDirty=StudioFacadeDirty=true;
}

void ASolarPawn::StudioInput(APlayerController* PC,float X,float Y,bool Cursor)
{
    auto& H=Session.houseEdit;
    H.tools.hit={};
    // Knobs of the outline on the 3D model of "Außen" (SolarHouseShape.h).
    // A held knob keeps the screen axis it had when it was taken.
    if(!H.shell.solid())
    {
        int32 ShellWide=0,ShellHigh=0;
        PC->GetViewportSize(ShellWide,ShellHigh);
        const double ShellScale=FMath::Min(ShellWide/1440.,ShellHigh/810.);
        for(int ShellIndex=0;ShellIndex<solar::ShellDrag::knobs;++ShellIndex)
        {
            auto& ShellSpot=H.shell.view[ShellIndex];
            ShellSpot.shown=false;
            if(H.page!=1 || ShellScale<=0.) continue;
            const auto ShellAxis=solar::ShellKnob::of(Session.cfg,ShellIndex);
            FVector2D ShellAt,ShellNext;
            if(!ShellAxis.offered ||
               !PC->ProjectWorldLocationToScreen(FVector(ShellAxis.x,ShellAxis.y,ShellAxis.z),ShellAt) ||
               !PC->ProjectWorldLocationToScreen(FVector(ShellAxis.x+100.*ShellAxis.ax,ShellAxis.y+100.*ShellAxis.ay,
                   ShellAxis.z+100.*ShellAxis.az),ShellNext)) continue;
            ShellSpot.x=float((ShellAt.X-ShellWide*.5)/ShellScale+720.);
            ShellSpot.y=float((ShellAt.Y-ShellHigh*.5)/ShellScale+405.);
            ShellSpot.dx=float((ShellNext.X-ShellAt.X)/ShellScale);
            ShellSpot.dy=float((ShellNext.Y-ShellAt.Y)/ShellScale);
            ShellSpot.shown=ShellSpot.x>=530.f && ShellSpot.x<1390.f && ShellSpot.y>=150.f && ShellSpot.y<655.f &&
                ShellSpot.dx*ShellSpot.dx+ShellSpot.dy*ShellSpot.dy>=4.f;
        }
    }
    const int Scroll=int(PC->WasInputKeyJustPressed(EKeys::MouseScrollUp))-int(PC->WasInputKeyJustPressed(EKeys::MouseScrollDown));
    if(H.page>=2 && !H.tools.preview)
    {
        auto& View=H.tools.view;
        const bool Available=Cursor && solar::FloorDrawing::inFrame(X,Y) &&
            H.tools.grip==solar::HouseTools::Grip::None && H.tools.number<0;
        const solar::FloorDrawing Map(Session.cfg.design,View);
        if(Available && PC->IsInputKeyDown(EKeys::RightMouseButton))
        {
            if(StudioPointer.X>=0.) Map.pan(View,X-StudioPointer.X,Y-StudioPointer.Y);
            StudioPointer=FVector2D(X,Y);
        }
        else
        {
            StudioPointer=FVector2D(-1.,-1.);
            if(Available && Scroll) Map.magnify(View,Scroll,X,Y);
            if(Available && PC->WasInputKeyJustPressed(EKeys::MiddleMouseButton)) View={};
        }
        return;
    }
    const bool InView=Cursor && X>=510 && X<1406 && Y>=106 && Y<668 &&
        (H.page==1 || (H.page>=2 && H.tools.preview));
    if(!InView || !PC->IsInputKeyDown(EKeys::RightMouseButton))
        StudioPointer=FVector2D(-1.,-1.);
    else
    {
        if(StudioPointer.X>=0.)
        {
            H.tools.yaw=FRotator::NormalizeAxis(double(H.tools.yaw)+(X-StudioPointer.X)*.34);
            StudioTilt=FMath::Clamp(StudioTilt+(Y-StudioPointer.Y)*.23,-15.,H.tools.preview?29.:63.);
        }
        StudioPointer=FVector2D(X,Y);
    }
    if(!InView) return;
    if(H.tools.preview && Y>=144 && Y<666 && PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
    {
        // Deproject through the current camera, including its off-centre
        // projection. Replays use the same letterboxed HUD transform.
        int32 Width=0,Height=0;
        PC->GetViewportSize(Width,Height);
        const double Scale=FMath::Min(Width/1440.,Height/810.);
        FVector Origin,Ray;
        if(Scale>0. && PC->DeprojectScreenPositionToWorld(float((X-720.)*Scale+Width*.5),
              float((Y-405.)*Scale+Height*.5),Origin,Ray))
            H.tools.hit=solar::FloorHit::pick(Session.cfg,H.floor?solar::Face::OG:solar::Face::EG,
                {Origin.X,Origin.Y,Origin.Z},{Ray.X,Ray.Y,Ray.Z},H.page==3 && H.tools.selected>=0);
    }
    if(Scroll) H.tools.zoom=FMath::Clamp(double(H.tools.zoom)*std::pow(1.09,Scroll),.75,1.4);
    if(PC->WasInputKeyJustPressed(EKeys::MiddleMouseButton))
    {
        H.tools.yaw=0.; H.tools.zoom=1.; StudioTilt=0.;
    }
}

void ASolarPawn::StudioCamera(bool Indoor,solar::Face Floor)
{
    const auto& B=Session.cfg;
    const auto& H=Session.houseEdit;
    const auto House=B.house();
    const auto Base=Indoor?solarrun::WorldPoint(B.surface({Floor,House.front,0.})):FVector::ZeroVector;
    const double Peak=House.roofZ(House.ridge());
    const auto Aim=Indoor?Base+FVector(B.design.centre(),0.,72.):
        FVector(House.ridge(),0.,Peak*.46);
    Look=FRotator(-(Indoor?58.:24.)-StudioTilt,(Indoor?0.:27.)+double(H.tools.yaw),0.);
    const auto Right=Look.RotateVector(FVector::RightVector);
    const auto Up=Look.RotateVector(FVector::UpVector);
    const double Tan=std::tan(32.*solar::rad);
    // Fit the tilted cutaway inside the 896 x 562 opening beside the tools.
    // Use the gable's true roofline instead of a box reaching up to the ridge.
    double D=600.;
    auto Fit=[&](FVector Point)
    {
        const auto Corner=Point-Aim;
        const double Span=FMath::Max(std::abs(Corner.Dot(Right))*720./(426.*Tan),std::abs(Corner.Dot(Up))*720./(260.*Tan));
        D=FMath::Max(D,Span-Corner.Dot(Look.Vector()));
    };
    if(Indoor)
    {
        for(double X:{30.,B.design.rear()+15.}) for(double Y:{-B.design.half()-15.,B.design.half()+15.}) for(double Z:{-25.,228.})
            Fit(Base+FVector(X,Y,Z));
    }
    else
    {
        for(double Y:{-House.halfWidth-36.,House.halfWidth+36.})
        {
            for(double X:{House.left,House.right})
            {
                Fit(FVector(X,Y,0.)); Fit(FVector(X,Y,House.edgeZ+15.));
            }
            Fit(FVector(House.ridge(),Y,Peak+20.));
        }
    }
    Eye=Aim-Look.Vector()*(D/((Indoor?1.14:1.10)*FMath::Clamp(double(H.tools.zoom),.75,1.4)));
}

void ASolarPawn::Rebuild()
{
    RefreshHouseModel();
    if(LastInterior>=0) {Yard->SeeThrough(false); LastInterior=-1; Inside->SetActorHiddenInGame(true); Surroundings->SetActorHiddenInGame(false);}
    Yard->Environment(Session.cfg);
    Surroundings->Additions(Session);
    Installed->Installation(Session,AtTitle() && Session.step==solar::Step::Select);
    // Restored plants are already commissioned. Both installation props
    // stay hidden until the next project, when StartLevel rebuilds them.
    if(!Session.finished() && Session.step!=solar::Step::Select)
    {
        Moving->MobilePanel(Session.cfg,Session.index);
        if(Session.cfg.roof()) Lift->Carriage(Session.cfg,Session.index);
    }
}

void ASolarPawn::Message(const TCHAR* What)
{
    Notice=What;
    NoticeTime=solarlook::Scene.NoticeSeconds;
}

void ASolarPawn::ResetMenu(int Job)
{
    NextJobPrompt=false;
    ShadeResult={};
    PlanLeadText.Reset();
    solar::powercontrol::set(0,0,false);
    solaradvice::ui={};
    solarwidth::active=false;
    StartupRequest=0;
    ArrayReveal=0.;
    ClearFreight();
    ParkView=0; ParkBatch=1; ParkTurn=ParkTilt=0.; ParkZoom=1.;
    ++ForecastRevision;
    UpgradePlan=UpgradePanelSlot=0; UpgradeDragging=false;
    UpgradeChoice=UpgradeTask=0; UpgradeT=0.; UpgradeWalking=UpgradeError=UpgradeConfirm=false;
    DirectHouse=false;
    Life={}; StartTime={}; ReportWrite.Reset(); LatestReport.Reset(); AppView=Arrival=MeterPage=0; FloorUp=ShowToday=false; ReviewPage=Report::Score;
    const int Budget=Session.budgetCents;
    Session.reset();
    Session.budgetCents=Session.balanceCents=Budget;
    Session.cfg.resetPose();
    Dragging=Nudging=false;
    if(CareerMode)
    {
        Session.cfg.assignJob(Job>=0 && Job<=Profile.unlocked()?Job:Profile.unlocked());
        solarrun::Recommend(Session.cfg,true);
    }
    Inspect=Paused=false;
    Front=Page::Location;
    Row=CareerMode?2:1;
    PlanHelp=false; OrderDetail=-1; PhoneUI.open();
    Orbit=InspectPitch=0.; InspectZoom=1.; ViewFade=1.f; RackLens=false; RackFov=87.f;
    WorkView={};
    JointAge=1.f; JointPan=JointTilt=0.; JointLens=JointLensGoal=1.;
    RoomYaw=RoomTilt=0.; RoomScale=1.; RoomDrag=false; RoomStorey=-1;
    NoticeTime=0.f;
    Rebuild();
}

void ASolarPawn::Focus()
{
    const FVector Offset=solarrun::WorldPoint(Session.target()-Session.eye());
    const FRotator Aim=Offset.Rotation();
    Heading=Aim.Yaw;
    Elevation=FMath::Clamp(Aim.Pitch,-86.,84.);
}

void ASolarPawn::StartLevel(const solar::Farm* Resume)
{
    using namespace solar;
    ClearFreight();
    const bool Park=Session.cfg.park();
    if(Park && !Profile.parkReady()) {Message(TEXT("Solarpark mit Münzen freischalten."));return;}
    if(!Park && !Build::supports(Session.cfg.style(),Session.cfg.site)) {Message(TEXT("Bitte eine passende Montagefläche wählen."));return;}
    if(!Park && CareerMode && static_cast<int>(Session.cfg.site)>Profile.unlocked())
    {
        Message(TEXT("Schließe zuerst den vorherigen Auftrag ab."));
        return;
    }
    const bool ContinuePark=Resume && CareerMode && Save && Save->ParkMonth>=0 &&
        Save->ParkMonth<12 && Session.cfg.park();
    if(ContinuePark) Session.start(false);
    else
    {
        // A restored plant can return directly to the site picker without
        // passing the Home shortcut that normally streams the delivery crew.
        PrepareCrew();
        Session.plan(!CareerMode);
    }
    Session.guide=Profile.owns(0);
    Session.fastTool=Profile.owns(3);
    Session.fastLift=Profile.owns(4);
    Award=0;
    if(ContinuePark)
    {
        Session.cfg.panel=FMath::Clamp(Save->ParkPanel,0,panelCount-1);
        Session.cfg.city=FMath::Clamp(Save->ParkRegion,0,solar::weather::cityCount-1);
        const solarfront::DeviceMenu Choices(4,Session.cfg.hybrid(false));
        if(Choices.slot(Save->ParkUnit)>=0) Session.cfg.unit=Save->ParkUnit;
        Session.cfg.configureStations();
        Session.index=Session.cfg.count;
        Session.links=Session.routeCount();
        Session.linkedMask=(1ULL<<Session.cfg.count)-1;
        Session.farm=*Resume;
        Session.deductions=FMath::Clamp(Save->ParkPenalty,0,99);
        Session.step=Step::Manage;
        Session.phone=true;
    }
    Heading=Elevation=Bob=WalkPhase=Orbit=0.;
    NoticeTime=0.f;
    Focus();
    Rebuild();
}

namespace solarrun
{
bool Pointer(APlayerController* PC,float& X,float& Y)
{
    int32 W=0,H=0;
    PC->GetViewportSize(W,H);
    if(W<1 || H<1) return false;
    const float Scale=FMath::Min(W/1440.f,H/810.f);
    {
        // Hit testing and the HUD read the same home layout for this window.
        static const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("SolarClassicHome"));
        solarfront::homeLayout=solarfront::planHome(float(W),float(H),Classic);
    }
    if(const auto* P=Cast<ASolarPawn>(PC->GetPawn());P && P->TourPointer)
    {
        X=FMath::RoundToFloat(float(P->TourPoint.X-720.)*Scale+W*.5f);
        Y=FMath::RoundToFloat(float(P->TourPoint.Y-405.)*Scale+H*.5f);
    }
    else if(!PC->GetMousePosition(X,Y)) return false;
    X=(X-W*.5f)/Scale+720.f;
    Y=(Y-H*.5f)/Scale+405.f;
    return true;
}
}
void ASolarPawn::InspectFreight(APlayerController* PC,double Dt)
{
    using namespace solarfront;
    auto& G=Session;
    auto Press=[&](FKey Key){ return PC->WasInputKeyJustPressed(Key); };
    auto Down=[&](FKey Key){ return PC->IsInputKeyDown(Key); };
    float X=0.f,Y=0.f,X2=0.f,Y2=0.f;
    bool Touch=false,Pinch=false;
    PC->GetInputTouchState(ETouchIndex::Touch1,X,Y,Touch);
    PC->GetInputTouchState(ETouchIndex::Touch2,X2,Y2,Pinch);
    const bool Fresh=Touch?!FreightFinger:!FreightFinger && Press(EKeys::LeftMouseButton);
    FreightFinger=Touch;
    if(Pinch || Press(EKeys::MouseScrollUp) || Press(EKeys::MouseScrollDown) ||
       Down(EKeys::Left) || Down(EKeys::Right) || Down(EKeys::Up) || Down(EKeys::Down))
        FreightReturn=0.;
    if(Touch && Pinch)
    {
        const double Span=FMath::Max(6.,FVector2D(X-X2,Y-Y2).Size());
        if(FreightPinch>0.) FreightZoom=FMath::Clamp(FreightZoom*FreightPinch/Span,.42,1.8);
        FreightPinch=Span;
        FreightDragging=false;
        return;
    }
    FreightPinch=0.;
    bool Pointer=Touch;
    if(Touch)
    {
        int32 W=0,H=0;
        PC->GetViewportSize(W,H);
        const float Scale=FMath::Max(.01f,FMath::Min(W/1440.f,H/810.f));
        X=(X-W*.5f)/Scale+720.f;
        Y=(Y-H*.5f)/Scale+405.f;
    }
    else Pointer=solarrun::Pointer(PC,X,Y);
    auto On=[&](solarfront::Rect R){ return Pointer && Fresh && R.hit(X,Y); };
    if(G.stage==solar::Stage::Delivery)
    {
        // Consume this press here, even on the last frame before unpacking.
        if(Press(EKeys::SpaceBar) || On(skipFreight)) G.skipDelivery();
        return;
    }
    auto Select=[&](int Box,int Index=-1)
    {
        FreightBox=Box; FreightRow=Index; FreightReturn=0.;
        FreightYaw=FreightTilt=0.; FreightZoom=1.;
        FreightDragging=false;
    };
    // Do not skip the full shipment if E is tapped as the last lid opens.
    if(ReviewingFreight())
    {
        FreightReturn=FMath::Max(0.,FreightReturn-Dt);
        if(FreightReturn<=.76 && FreightBox==4)
        {
            FreightBox=0; FreightRow=-1;
            FreightYaw=FreightTilt=0.; FreightZoom=1.;
        }
    }
    if(Press(EKeys::E) || Press(EKeys::Enter) || On(unpackNext))
    {
        if(G.openBox())
        {
            Select(G.boxes);
            // Show the last leads first, then return to the whole shipment.
            // Any manual inspection owns the view until the player changes it.
            if(G.boxes==4) FreightReturn=1.48;
        }
        else if(!ReviewingFreight() && G.beginInstallation()) Select(0);
        return;
    }
    if(Press(EKeys::F) || On(unpackReset)) { Select(FreightBox); return; }
    const FKey Numbers[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
    for(int K=0;K<5;++K)
        if(Press(Numbers[K]) || On(carton(K)) || (!K && Press(EKeys::V))) { Select(K); return; }
    if(FreightBox>0 && G.opening>=FreightBox)
    {
        int Rank=0;
        for(int I=0;I<G.receipt.size;++I)
            if(solartruck::Parcel(G.receipt.rows[I].kind)==FreightBox && On(contents(Rank++)))
            { Select(FreightBox,FreightRow==I?-1:I); return; }
    }
    if(!Pointer || !(Touch || Down(EKeys::LeftMouseButton))) FreightDragging=false;
    if(Fresh && Pointer) { FreightDragging=true; FreightTouch=FVector2D(X,Y); }
    const FVector2D Delta=FreightDragging?FVector2D(X,Y)-FreightTouch:FVector2D::ZeroVector;
    FreightTouch=FVector2D(X,Y);
    if(!Delta.IsNearlyZero()) FreightReturn=0.;
    FreightYaw=FRotator::NormalizeAxis(FreightYaw+Delta.X*.33+Dt*87.*(int(Down(EKeys::Right))-int(Down(EKeys::Left))));
    FreightTilt=FMath::Clamp(FreightTilt-Delta.Y*.23+Dt*48.*(int(Down(EKeys::Up))-int(Down(EKeys::Down))),-34.,25.);
    const int Steps=int(Press(EKeys::MouseScrollDown))-int(Press(EKeys::MouseScrollUp));
    FreightZoom=FMath::Clamp(FreightZoom*std::pow(1.15,Steps),.42,1.8);
}
void ASolarPawn::SetFunds(int Cents)
{
    if(Session.paid) return;
    Session.budgetCents=Session.balanceCents=FMath::Clamp(Cents,solar::minBudget,solar::baseBudget);
    if(Session.stage==solar::Stage::Order) Session.receipt.start=Session.budgetCents;
}
void ASolarPawn::OpenWallet()
{
    WalletOrigin=Front;
    Item=FMath::Clamp(Item,0,solar::Career::goods-1);
    Front=Page::Wallet;
    NoticeTime=0.f;
}

void ASolarPawn::ReturnToMenu()
{
    NoticeTime=0.f;
    DialDrag=BudgetDrag=false;
    if(Session.houseEdit.active)
    {
        if(Session.houseEdit.shell.active()) {Session.houseEdit.shell.cancel(); return;}
        if(Session.houseEdit.tools.cancel()) {RefreshHouseModel(); return;}
        if(Session.houseEdit.drawing || Session.houseEdit.dragging)
        { Session.houseEdit.tools.cancelRoof(Session.cfg); Session.houseEdit.drawing=Session.houseEdit.dragging=false; RefreshHouseModel(); return; }
        Session.cfg=Session.original;
        Session.houseEdit={};
        Row=1;
        Rebuild();
        return;
    }
    if(Front==Page::Wallet) Front=WalletOrigin;
    else if(Front==Page::Equipment && Session.cfg.park())
    {
        ResetMenu();
        ReturnToMenu();
    }
    else if(Front==Page::Equipment)
    {
        // Back from an applied proposal returns to its comparison. A new
        // location invalidates the simulated yields, so never reuse those.
        auto& Advice=solaradvice::ui;
        if(!CareerMode && Advice.view==solaradvice::Screen::Off && Advice.pending)
        {
            if(Advice.canReturnToPicks(Session.cfg))
            {
                Advice.showPicks();
                return;
            }
            Advice.pending.Reset();
        }
        Front=Page::Location;
        Row=CareerMode?2:1;
        if(!CareerMode && !DirectHouse)
        {
            Session.original=Session.cfg;
            Session.houseEdit.begin(Session.cfg);
            StudioTilt=0.; RefreshHouseModel();
        }
    }
    else if(Front==Page::Location)
    {
        Front=Page::Home;
        Choice=CareerMode?1:0;
        Installed->Installation(Session,true);
    }
}

void ASolarPawn::CityInput(APlayerController* PC)
{
    auto Press=[&](FKey Key){ return PC->WasInputKeyJustPressed(Key); };
    float X=0.f,Y=0.f;
    const bool Click=Press(EKeys::LeftMouseButton) && solarrun::Pointer(PC,X,Y);
    auto& Coords=CityCoordinates;
    auto On=[&](solarfront::Rect R){return Click && R.hit(X,Y);};
    if(Coords.map && Coords.detail && (Press(EKeys::Escape) || On(solarcity::returnMap)))
    { Coords.detail=false; return; }
    if(Press(EKeys::Escape) || (!Coords.entering && !Coords.map && Press(EKeys::BackSpace)) || On(solarcity::cancel))
    {
        Coords={};
        CityChoice=-1;
        if(AppView==8) LabJumped=true;
        return;
    }
    if(On(solarcity::toggle) || Press(EKeys::K) || (!Coords.entering && !Coords.map && On(solarcity::address)))
    {
        Coords.entering=!Coords.entering;
        Coords.map=false;
        Coords.detail=false;
        return;
    }
    // Map of Europe: the same weather cells as the coordinate fields.
    if(On(solarcity::mapSwitch) || Press(EKeys::M))
    {
        if(Coords.map) { Coords.map=false; Coords.detail=false; }
        else
        {
            const bool Typed=Coords.station>=0;
            const auto& MoveDraft=Session.panelMove;
            Coords.openMap(AppView==8?TestBench.city():
                AppView==6 && UpgradePlan==solar::movePanelScreen && MoveDraft.city>=0?MoveDraft.city:Session.cfg.city);
            Coords.detail=Typed && solarcity::regionalDetail(Coords.col,Coords.row) && solarcity::localData(Coords).cell>=0;
        }
        return;
    }
    if(Coords.entering || Coords.map)
    {
        if(Coords.entering && On(solarcity::maps))
        {
            // Never send the position, account or clipboard to a map service.
            FPlatformProcess::LaunchURL(TEXT("https://www.google.com/maps/"),nullptr,nullptr);
            return;
        }
        const bool Ctrl=PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::RightControl);
        if((Coords.entering && On(solarcity::paste)) || (Ctrl && Press(EKeys::V)))
        {
            FString Pair;
            FPlatformApplicationMisc::ClipboardPaste(Pair);
            if(Coords.pastePair(Pair.Len()<=96?TCHAR_TO_UTF8(*Pair):"") && Coords.map)
                Coords.detail=solarcity::regionalDetail(Coords.col,Coords.row) && solarcity::localData(Coords).cell>=0;
            return;
        }
        for(int I=0;I<2;++I)
            if(On(solarcity::yearButton(Coords.map,I!=0)) && solarcity::localData(Coords).active(Coords.station))
            { Coords.changeYear(I?1:-1); return; }
    }
    static const FKey Digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,
        EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::NumPadZero,EKeys::NumPadOne,
        EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,
        EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
    int Region=-1;
    if(Coords.map)
    {
        for(int I=0;I<2;++I) if(On(solarcity::mapInput(I))) { Coords.field=I; return; }
        if(Press(EKeys::Tab)) { Coords.field=1-Coords.field; return; }
        const int DX=int(Press(EKeys::Right))-int(Press(EKeys::Left));
        const int DY=int(Press(EKeys::Down))-int(Press(EKeys::Up));
        const bool HasTile=solarcity::regionalDetail(Coords.col,Coords.row);
        if(Coords.detail && !HasTile) Coords.detail=false;
        if(Coords.detail)
        {
            if(On(solarcity::coarseMap))
            {
                Coords.pick(Coords.col,Coords.row);
                Coords.regionalOnly=true;
                return;
            }
            const auto& Data=solarcity::detailFor(Coords.col,Coords.row);
            const solarcity::LocalFrame Frame(Data.grid);
            if(DX || DY)
            {
                Frame.selectCell(Coords,Frame.next(solarcity::localData(Coords).cell,DX,DY));
                return;
            }
            if(Click && solarcity::mapArea.hit(X,Y))
            {
                Frame.selectCell(Coords,Frame.hit(X,Y));
                return;
            }
        }
        else
        {
            if(HasTile && On(solarcity::zoomMap)) { solarcity::openDetail(Coords); return; }
            if(DX || DY) { Coords.step(DX,DY); return; }
            int MapCol=-1,MapRow=-1;
            if(Click && solarcity::mapAt(X,Y,MapCol,MapRow))
            {
                const bool German=solarcity::regionalDetail(MapCol,MapRow);
                if(German || solarcity::europe::isLand(MapCol,MapRow))
                {
                    Coords.pick(MapCol,MapRow);
                    if(German) solarcity::openDetail(Coords);
                }
                return;
            }
        }
        if(Press(EKeys::BackSpace)) { Coords.type('\b'); return; }
        if(Press(EKeys::Delete)) { Coords.type('x'); return; }
        if(Press(EKeys::Period) || Press(EKeys::Decimal) || Press(EKeys::Comma)) Coords.type('.');
        if(Press(EKeys::Hyphen) || Press(EKeys::Subtract)) Coords.type('-');
        for(int I=0;I<20;++I) if(Press(Digits[I])) Coords.type(char('0'+I%10));
        if(!On(solarcity::mapApply) && !Press(EKeys::Enter)) return;
        Region=Coords.station;
    }
    else if(Coords.entering)
    {
        for(int I=0;I<2;++I) if(On(solarcity::input(I))) { Coords.field=I; return; }
        if(Press(EKeys::Tab) || Press(EKeys::Up) || Press(EKeys::Down) || (Press(EKeys::Enter) && !Coords.field))
        { Coords.field=1-Coords.field; return; }
        if(On(solarcity::erase) || Press(EKeys::BackSpace)) { Coords.type('\b'); return; }
        if(On(solarcity::clear) || Press(EKeys::Delete)) { Coords.type('x'); return; }
        if(Press(EKeys::Period) || Press(EKeys::Decimal) || Press(EKeys::Comma)) Coords.type('.');
        if(Press(EKeys::Hyphen) || Press(EKeys::Subtract)) Coords.type('-');
        for(int I=0;I<20;++I) if(Press(Digits[I])) Coords.type(char('0'+I%10));
        for(int I=0;I<12;++I) if(On(solarcity::key(I))) Coords.type(solarcity::keys[I]);
        if(!On(solarcity::apply) && !Press(EKeys::Enter)) return;
        Region=Coords.station;
    }
    else
    {
        const int DX=int(Press(EKeys::Right)||Press(EKeys::D))-int(Press(EKeys::Left)||Press(EKeys::A));
        const int DY=int(Press(EKeys::Down)||Press(EKeys::S))-int(Press(EKeys::Up)||Press(EKeys::W));
        CityChoice=solarcity::move(CityChoice,DX,DY);
        if(Press(EKeys::Enter) || Press(EKeys::SpaceBar)) Region=solarcity::id(CityChoice);
        if(Click)
            for(int I=0;I<solarcity::total;++I)
                if(On(solarcity::tile(I))) { Region=solarcity::id(I); break; }
    }
    if(Region<0) return;
    const auto LocalClimate=Coords.entering || Coords.map?solarcity::localData(Coords):solar::weather::LocalClimate{};
    if(Coords.entering || Coords.map)
    {
        if(Coords.pasteError) return;
        if(!LocalClimate.active(Region)) Region=Coords.coarseStation();
        if(Region<0 || Region>=solar::weather::cityCount) return;
    }
    Coords={};
    CityChoice=-1;
    if(AppView==8)
    {
        LabJumped=true;
        if(TestBench.setCity(Region,LocalClimate)) { LabLight=-999; LabDirty=7; }
    }
    else if(AppView==6 && UpgradePlan==solar::movePanelScreen)
    {
        UpgradeError=!Session.setInstalledLocation(UpgradePanelSlot,Region,
            LocalClimate.active(Region)?LocalClimate:solar::weather::LocalClimate{});
        ++UpgradeRevision;
    }
    else { Session.cfg.city=Region; Session.cfg.localWeather=LocalClimate; }
}

int ASolarPawn::RepeatStep(APlayerController* PC,int Arrow,int MaxJump)
{
    const FKey Button=EKeys::LeftMouseButton;
    return ParameterHold.poll(Arrow,PC->WasInputKeyJustPressed(Button),
        PC->IsInputKeyDown(Button),PC->GetInputKeyTimeDown(Button),MaxJump);
}

void ASolarPawn::Config(APlayerController* PC)
{
    using namespace solarrun;
    using namespace solarfront;
    auto& B=Session.cfg;
    auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    const int Vertical=int(Press(EKeys::Down)||Press(EKeys::S))-int(Press(EKeys::Up)||Press(EKeys::W));
    int By=int(Press(EKeys::Right)||Press(EKeys::D))-int(Press(EKeys::Left)||Press(EKeys::A));
    float X=0.f,Y=0.f;
    const bool Cursor=Pointer(PC,X,Y);
    const bool Click=Cursor && Press(EKeys::LeftMouseButton);
    const bool Moved=Cursor && (FMath::Abs(X-LastMenuX)+FMath::Abs(Y-LastMenuY)>1.f);
    // Only explicit clicks may steer an automated keyboard replay. A
    // desktop cursor crossing its window must not change the game mode.
    const bool HoverEntry=!Tour.IsValid() && Moved && LastMenuX>=0.f && !Vertical && !By && !Press(EKeys::Enter) && !Press(EKeys::SpaceBar);
    if(Moved) { LastMenuX=X; LastMenuY=Y; }
    const bool Accept=Press(EKeys::Enter) || Press(EKeys::SpaceBar);
    if(Front==Page::Home && LibraryOpen)
    {
#include "SolarLibraryInput.inl"
    }
    if(Front==Page::Equipment && solarwidth::active)
    {
#include "SolarWidthInput.inl"
        return;
    }
    if(Front==Page::Equipment && solaradvice::ui.view!=solaradvice::Screen::Off)
    {
#include "SolarAdvisorInput.inl"
        return;
    }
    if(!(Session.houseEdit.active && Session.houseEdit.tools.number>=0) &&
       (Press(EKeys::BackSpace)||Press(EKeys::Escape)||(Click && (back.hit(X,Y) ||
        (Front==Page::Equipment && !CareerMode && solaradvice::ui.canReturnToPicks(B) && solarjourney::toPicks.hit(X,Y))))))
    {
        StartupRequest=0;
        ReturnToMenu();
        return;
    }
    if(Session.houseEdit.active)
    {
        if(!Session.houseEdit.tools.outlet.active) StudioInput(PC,X,Y,Cursor);
        ON_SCOPE_EXIT
        {
            if(!Session.houseEdit.active && Front==Page::Equipment && !CareerMode && !Tour.IsValid())
                solaradvice::ui.open(Session.budgetCents);
        };
#include "SolarHousePlanInput.inl"
        return;
    }
    auto LaunchPark=[&](){
        // Validate the entire record before switching the menu, project or
        // live game. A damaged or newer park must leave the home screen intact.
        if(Profile.parkReady() && Save && (Save->ParkMonth<-1 || Save->ParkMonth>=12 ||
           Save->ParkRevision<0 || Save->ParkRevision>1))
        {
            Message(TEXT("Parkdaten nicht lesbar. Dein Spielstand bleibt erhalten."));
            return;
        }
        const bool Resume=Profile.parkReady() && Save && Save->ParkMonth>=0;
        solar::Farm Restored;
        if(Resume)
        {
            Restored.month=Save->ParkMonth;
            Restored.groups=FMath::Clamp(Save->ParkBlocks,1,solar::Farm::maxGroups);
            Restored.health=FMath::Clamp(Save->Condition,.55,1.);
            Restored.sold=FMath::Max(0.,Save->OutputKWh);
            if(Save->ParkRevision==1)
            {
                Restored.budget=Save->Funds;
                Restored.cabinets=Save->ParkCabinets;
                Restored.containers=Save->ParkContainers;
                Restored.years=Save->ParkYears;
                Restored.generated=Save->ParkGenerated;
                Restored.stored=Save->ParkStored;
                Restored.revenue=Save->ParkRevenue;
                Restored.spent=Save->ParkSpent;
                Restored.lastSold=Save->ParkLastSold;
                Restored.lastPV=Save->ParkLastPV;
                Restored.lastRevenue=Save->ParkLastRevenue;
                Restored.lastDischarge=Save->ParkLastDischarge;
                Restored.lastLoss=Save->ParkLastLoss;
            }
            else
            {
                // Previous parks sold the entire production. Grant their transition
                // allowance only once and do not repay previous sales.
                Restored.generated=Restored.sold;
                Restored.revenue=Restored.sold*.08;
                Restored.budget+=FMath::Max(0.,Save->Funds);
            }
            if(!Restored.valid())
            {
                Message(TEXT("Parkdaten nicht lesbar. Dein Spielstand bleibt erhalten."));
                return;
            }
        }
        if(!Profile.preparePark(B)){
            Item=solar::Career::parkIndex;
            OpenWallet();
            return;
        }
        LibraryOpen=false;
        CareerMode=true;
        Front=Page::Equipment;
        Row=5;
        NoticeTime=0.f;
        if(Resume) StartLevel(&Restored);
        else
        {
            Rebuild();
            PrepareCrew();
        }
    };
    if(Front==Page::Home)
    {
        if(Click && homeQuit().hit(X,Y)) { FPlatformMisc::RequestExit(false); return; }
        if(Press(EKeys::P)) { StartupRequest=0; LaunchPark(); return; }
        const bool Quick=Press(EKeys::F9) && (PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift));
        if(Press(EKeys::F9) || (Click && homeLoad().hit(X,Y))) StartupRequest=Quick?2:1;
        const bool Fresh=ArchiveLatest==-2 || !ArchivePreview;
        // A slow disk may still be reading on frame one. Remember the
        // shortcut, keep rendering and never run a second scan over it.
        if(Fresh && !WaitingForSlots()) ScanArchives();
        else if(!Fresh) WarmArchives();
        if(!Fresh || ArchiveLatest!=-2)
        {
            const int Request=StartupRequest;
            StartupRequest=0;
            if(ArchiveLatest>=0 && (Request==2 || (Click && homeQuick().hit(X,Y))))
            { LoadArchive(ArchiveLatest); return; }
            if(Request) { OpenArchive(Fresh); return; }
        }
        if(Vertical || By) Choice=menuActions[Cycle(menuOrder(Choice),Vertical?Vertical:By,menuCount)];
        bool Pick=Accept;
        if(Click || HoverEntry)
        {
            for(int I=0;I<menuCount;++I) if(entry(I).hit(X,Y)) {Choice=I; Pick|=Click;}
        }
        const bool LibraryKey=Press(EKeys::K);
        if(!Pick && !LibraryKey) return;
        StartupRequest=0;
        NoticeTime=0.f;
        if(LibraryKey || Choice==menuLibrary)
        {
            LibraryDraft=Library;
            LibraryCursor=0;
            LibraryWriteFailed=false;
            LibraryOpen=true;
            return;
        }
        if(Choice==3) { OpenTestBench(); return; }
        if(Choice==2) {OpenWallet();return;}
        const bool Switching=CareerMode!=(Choice==1);
        CareerMode=Choice==1;
        Front=Page::Location;
        if(Switching)
        {
            if(CareerMode) B.assignJob(Profile.unlocked()); else B.dwelling(0);
            Recommend(B,CareerMode);
            if(!CareerMode) solar::HouseEditor::selectHouse(B);
            B.resetPose();
            Rebuild();
        }
        else if(!CareerMode && !B.housePlanned)
        {
            solar::HouseEditor::selectHouse(B);
            B.resetPose();
            Rebuild();
        }
        else Installed->Installation(Session);
        PrepareCrew();
        Row=CareerMode?2:1;
        return;
    }
    if(Front==Page::Wallet)
    {
        if(Vertical || By) {Item=Cycle(Item,Vertical?Vertical:By,solar::Career::goods); NoticeTime=0.f;}
        if(Click)
            for(int I=0;I<solar::Career::goods;++I)
                if(product(I).hit(X,Y)) { Item=I; NoticeTime=0.f; return; }
        if(Accept || (Click && buy.hit(X,Y)))
        {
            const int Goods=solar::Career::catalogue[Item];
            if(Profile.owns(Goods)){
                if(Goods==solar::Career::parkPass) LaunchPark();
                return;
            }
            if(!Tour.IsValid() && (!CanSave || !Save))
            {
                Message(TEXT("Speichern nicht möglich. Keine Münzen abgezogen."));
                return;
            }
            const auto BeforeBuy=Profile;
            if(!Profile.purchase(Goods)) { Message(TEXT("Dafür reichen deine Münzen noch nicht.")); return; }
            StoreProgress();
            if(!SaveOk && !Tour.IsValid())
            {
                Profile=BeforeBuy;
                Save->Credits=Profile.coins;
                Save->Equipment=Profile.tools;
                Save->LabMilestones=Profile.milestones;
                Message(TEXT("Speichern fehlgeschlagen. Keine Münzen abgezogen."));
                return;
            }
            Message(SaveOk?TEXT("Freigeschaltet"):TEXT("Spielstand konnte nicht gespeichert werden."));
        }
        return;
    }
    const bool First=Front==Page::Location;
    if(Press(EKeys::B) || (Click && !First && unlock.hit(X,Y))) { OpenWallet(); return; }
    if(Press(EKeys::L) || (First && Row==11 && Accept) ||
       (Click && (First?city:solarcity::equipment).hit(X,Y)))
    {
        CityChoice=solarcity::first(B.city);
        CityCoordinates.reopen(B.localWeather);
        DialDrag=BudgetDrag=false;
        if(First) Row=11;
        return;
    }
    if(Vertical)
    {
        do
        {
            Row=!First?move(equipmentRows,Row,Vertical):CareerMode?move(challengeRows,Row,Vertical):
                B.canTrimGarden()?move(gardenRows,Row,Vertical):move(locationRows,Row,Vertical);
        }
        while((Row==8 && !B.tiltAdjustable(B.site)) || (Row==15 && (B.park() || !B.rearApplicable())));
    }
    const bool FreeLocation=First && !CareerMode;
    if(First)
    {
        int ArrowId=0;
        auto LocationArrow=[&](solarfront::Rect R,int Index)
        {
            if(Cursor && R.hit(X,Y)) ArrowId=X<R.center()?-Index:Index;
        };
        LocationArrow(height,3);
        LocationArrow(heading,4);
        if(FreeLocation)
        {
            LocationArrow(shellWidth,12);
            LocationArrow(shellDepth,13);
            if(B.canTrimGarden()) LocationArrow(gardenDepth,14);
            if(B.tiltAdjustable(B.site)) LocationArrow(locationTilt(B.canTrimGarden()),8);
        }
        const int Steps=ParameterHold.poll(ArrowId,Click,PC->IsInputKeyDown(EKeys::LeftMouseButton),
            PC->GetInputKeyTimeDown(EKeys::LeftMouseButton),FMath::Abs(ArrowId)==3 || FMath::Abs(ArrowId)==8?2:5);
        if(Steps && !Vertical)
        {
            Row=FMath::Abs(ArrowId);
            const bool Metre=Row>=12 && (PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift));
            By=(ArrowId<0?-1:1)*(Metre?5:Steps);
        }
    }
    const bool Direct=FreeLocation && ((Click && quickHouse.hit(X,Y)) || Press(EKeys::Q));
    const bool Begin=Direct || Accept || (Click && (FreeLocation?customHouse:go).hit(X,Y));
    const bool WasLarge=B.large();
    int ChosenStation=-1;
    if(!First && Cursor)
    {
        const auto HeldField=[&](solarfront::Rect R,int Index)
        {
            if(!R.hit(X,Y)) return;
            const int Sign=X<R.center()?-1:1;
            const int N=RepeatStep(PC,Sign*(1000+Index),Index==8?2:Index==7 && B.maxCount()>10?4:1);
            if(!Click && N)
            {
                Row=Index;
                By=Index==7?FMath::Clamp(B.count+Sign*N,1,B.maxCount())-B.count:Sign*N;
            }
        };
        HeldField(panel,5); HeldField(device,6);
        if(!B.park()) HeldField(count,7);
        if(B.tiltAdjustable(B.site)) HeldField(angle,8);
    }
    if(!PC->IsInputKeyDown(EKeys::LeftMouseButton) && !Click) DialDrag=BudgetDrag=false;
    if(Cursor)
    {
        if(Click)
        {
            auto Spin=[&](solarfront::Rect R,int Index)
            {
                if(R.hit(X,Y)) {Row=Index; By=X<R.center()?-1:1;}
            };
            if(First)
            {
                if(FMath::Square(X-northX)+FMath::Square(Y-northY)<compassR*compassR)
                    { DialDrag=true; Row=4; }
                if(CareerMode)
                {
                    for(int I=0;I<6;++I) if(job(I).hit(X,Y))
                    {
                        if(I>Profile.unlocked()) {Message(TEXT("Schließe zuerst den vorherigen Auftrag ab."));return;}
                        Row=2; By=I-int(B.site);
                    }
                }
                else for(int I=0;I<4;++I) if(house(I).hit(X,Y)) {Row=1; By=I-home(B.style());}
                if(!CareerMode) Spin(place,2);
                if(funds.hit(X,Y)) {BudgetDrag=true; Row=9;}
                if(block.hit(X,Y)) {Row=10; By=1;}
                // Scenery only: no build value changes, so no row is stepped.
                if(!CareerMode && !B.emptyLot)
                    for(int I=0;I<2;++I) if(scenery(I).hit(X,Y))
                    {
                        ChooseSurroundings(SurroundingsKind()==I+1?0:I+1);
                        return;
                    }
                if(!CareerMode)
                {
                    if(shellReset.hit(X,Y))
                    {
                        bool InteriorBlocked=false;
                        auto Standard=B;
                        if((!Standard.gardenCut() || Standard.resizeGarden(0)) && Standard.resizeHouse(0,0,&InteriorBlocked))
                        {
                            B=std::move(Standard);
                            Yard->Environment(B);
                            Installed->Installation(Session);
                            NoticeTime=0.f;
                        }
                        else if(InteriorBlocked) Message(TEXT("Innenraum passt nicht. Maße bleiben."));
                        else Message(TEXT("Die Anlage passt nicht auf das ursprüngliche Haus."));
                        return;
                    }
                }
            }
            else
            {
                Spin(panel,5); Spin(device,6); if(!B.park())Spin(count,7);
                if(B.tiltAdjustable(B.site)) Spin(angle,8);
                if(!B.park() && equipmentRear.hit(X,Y) && B.rearApplicable()) {Row=15; By=B.rearEnabled?-1:1;}
                const DeviceMenu Menu(B.count,B.hybrid(false),B.flexUnit());
                for(int I=0;I<DeviceMenu::shortcutCount;++I)
                    if(Menu.shortcut[I]>=0 && stationChoice(I,B.count).hit(X,Y))
                    {
                        Row=6; By=1; ChosenStation=Menu.shortcut[I];
                    }
            }
        }
        if(First && BudgetDrag)
        {
            const double T=FMath::Clamp((X-funds.x-6.)/(funds.w-12.),0.,1.);
            SetFunds(solar::minBudget+100*FMath::RoundToInt((solar::baseBudget-solar::minBudget)*T/100.));
        }
        if(First && DialDrag && (FMath::Abs(X-northX)+FMath::Abs(Y-northY)>12.f))
        {
            const double Compass=std::atan2(X-northX,northY-Y)/solar::rad;
            B.headingDeg=(FMath::RoundToInt(Compass)+540)%360;
        }
    }
    if(Row==7 && (Press(EKeys::End) || Press(EKeys::Home))) By=Press(EKeys::End)?B.maxCount()-B.count:1-B.count;
    if(Row==9 && (Press(EKeys::Home)||Press(EKeys::End))) SetFunds(Press(EKeys::Home)?solar::minBudget:solar::baseBudget);
    const bool Fine=PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
    if(Row==3 || Row==4 || Row==5 || Row==6 || Row==7 || Row==8 || Row==9 || (Row>=12 && Row<=14))
    {
        const bool Right=PC->IsInputKeyDown(EKeys::Right) || PC->IsInputKeyDown(EKeys::D);
        const bool Left=PC->IsInputKeyDown(EKeys::Left) || PC->IsInputKeyDown(EKeys::A);
        const FKey Key=Right?(PC->IsInputKeyDown(EKeys::Right)?EKeys::Right:EKeys::D):
            (PC->IsInputKeyDown(EKeys::Left)?EKeys::Left:EKeys::A);
        const int Dir=int(Right)-int(Left);
        const int Jump=Row>=12 || Row==9?10:Row==8?2:Row==4 || (Row==7 && B.maxCount()>10)?4:1;
        const int N=KeyHold.poll(Dir*Row,Press(Key),Dir!=0,PC->GetInputKeyTimeDown(Key),Jump);
        if(!By && N) By=Row==7?FMath::Clamp(B.count+Dir*N,1,B.maxCount())-B.count:Dir*N;
    }
    if(By!=0)
    {
        NoticeTime=0.f;
        const int PreviousPanels=B.count;
        switch(Row)
        {
            case 1:
            {
                if(CareerMode) {Message(TEXT("Im Auftrag ist der Haustyp vorgegeben."));break;}
                constexpr int Styles[]={0,4,2,1};
                const int Current=B.style()==4?1:B.style()==2?2:B.style()==1?3:0;
                B.dwelling(Styles[Cycle(Current,By,4)]);
                Recommend(B,false);
                break;
            }
            case 2:
                if(CareerMode) B.assignJob(Cycle(int(B.site),By,6));
                else if(B.style()==1 || B.style()==4)
                {
                    Message(B.style()==1?TEXT("Bungalow   /   nur Flachdach"):TEXT("Etagenwohnung   /   nur Balkon"));
                    break;
                }
                else { B.clearHousePlan(); B.site=static_cast<solar::Site>(Cycle(int(B.site),By,6)); B.resetDimensions(); }
                Recommend(B,CareerMode);
                break;
            case 3: if(!B.park()) B.heightStep=std::clamp(B.heightStep+By,-2,8); break;
            case 4: B.headingDeg=Cycle(B.headingDeg,By*(Fine?1:5),360); break;
            case 5:
                if(B.fence()) { B.panel=3; Message(TEXT("Für den Zaun sind Flexmodule mit Ösen vorgesehen.")); }
                else B.panel=Cycle(B.panel,By,solar::panelCount-1);
                break;
            case 6:
                B.unit=ChosenStation>=0?ChosenStation:DeviceMenu(B.count,B.hybrid(false),B.flexUnit()).next(B.unit,By);
                break;
            case 7: if(!B.park()) B.count=1+Cycle(B.count-1,By,B.maxCount()); break;
            case 8:
            {
                if(!B.tiltAdjustable(B.site)) return;
                auto Trial=B;
                if(!Trial.adjustTilt(B.site,By,Fine)) { Message(TEXT("Grenze für diesen Haustyp erreicht.")); return; }
                // Changing the stand does not resize the house or erase the
                // user's cabling. At setup only, repack if the rows no longer fit.
                if(!(Trial.housePlanned?Trial.placeHousePanels():Trial.layoutOK()) && B.layoutOK())
                {
                    Message(TEXT("Abstand, Fenster und Flächenrand prüfen."));
                    return;
                }
                B=std::move(Trial);
                Installed->Installation(Session);
                return;
            }
            case 15:
                if(!First && !B.park() && B.rearApplicable()) B.rearEnabled=By>0;
                return;
            case 9:
                SetFunds(Session.budgetCents+By*(Fine?100:5000));
                break;
            case 10: B.emptyLot=!B.emptyLot; break;
            case 11:
                B.localWeather={};
                B.city=B.city>=solarcity::presets?(By<0?solarcity::presets-1:0):Cycle(B.city,By,solarcity::presets);
                return;
            case 12:
            case 13:
            {
                if(CareerMode) return;
                const int W=std::clamp(B.widthStep+(Row==12?By:0),B.minWidthStep(),B.widthLimit());
                const int D=std::clamp(B.depthStep+(Row==13?By:0),B.minDepthStep(),B.depthLimit());
                bool InteriorBlocked=false;
                if(W==B.widthStep && D==B.depthStep)
                    Message(TEXT("Grenze für diesen Haustyp erreicht."));
                else if(!B.resizeHouse(W,D,&InteriorBlocked))
                    Message(InteriorBlocked?TEXT("Innenraum passt nicht. Maße bleiben."):
                        TEXT("Maße beibehalten. Bitte zuerst die Anordnung prüfen."));
                else { Yard->Environment(B); Installed->Installation(Session); }
                return;
            }
            case 14:
            {
                if(!FreeLocation || !B.canTrimGarden()) return;
                const int Cut=std::clamp(B.gardenCut()-By,0,B.gardenLimit());
                if(Cut==B.gardenCut()) Message(TEXT("Grenze für diesen Haustyp erreicht."));
                else if(!B.gardenCut() && B.zones>=solar::maxZones) Message(TEXT("Alle zwölf Sperrflächen sind vergeben."));
                else if(!B.resizeGarden(Cut)) Message(TEXT("Maße beibehalten. Bitte zuerst die Anordnung prüfen."));
                else { Yard->Environment(B); Installed->Installation(Session); }
                return;
            }
            default: break;
        }
        if(First && !CareerMode && (Row==1 || Row==2)) solar::HouseEditor::selectHouse(B);
        if(B.fence()) B.count=FMath::Min(2,B.count);
        if(B.wall() && B.wallAngle==90) B.wallAngle=70;
        const int Hit=B.hybrid(false);
        if(Row==7 && PreviousPanels<12 && B.count>=12 && !(B.solarbankMax() && B.solarbankMaxFits())) B.unit=solar::mapSeries::first;
        B.unit=DeviceMenu(B.count,Hit,B.flexUnit()).fit(B.unit,B.count,Hit,B.storage()>0.);
        B.configureStations();
        B.fitMeter();
        if(B.count>B.inputs()) B.count=B.inputs();
        if(Row<=8) B.resetPose();
        if(Row<=8 && B.housePlanned)
        {
            if(!B.placeHousePanels()) Message(TEXT("Zu wenig freie Fläche. Anzahl oder Hausplan ändern."));
        }
        else if(Row<=8 && (B.widthStep || B.depthStep) && !B.layoutOK())
        {
            B.resetDimensions(); B.resetPose();
            Message(TEXT("Standardmaße wiederhergestellt, damit die Anlage passt."));
            Yard->Environment(B);
        }
        if(WasLarge!=B.large() || Row<=3 || Row==10) Yard->Environment(B);
        if(Row<=8) Installed->Installation(Session);
    }
    if(!Begin) return;
    if(First)
    {
        if(CareerMode && int(B.site)>Profile.unlocked()) {Message(TEXT("Schließe zuerst den vorherigen Auftrag ab."));return;}
        if(!CareerMode)
        {
            Session.original=B;
            DirectHouse=Direct;
            StudioTilt=0.; StudioPointer=FVector2D(-1.,-1.);
            Session.houseEdit.begin(B);
            RefreshHouseModel();
            Row=0;
            // Keep the selected site and any design already accepted. A
            // quick start skips only editing, never the fit validation.
            if(Direct && Session.houseEdit.valid(B) && B.design.valid(B))
            {
                B.resetPose();
                if(B.placeHousePanels())
                {
                    Session.houseEdit={};
                    Front=Page::Equipment; Row=5;
                    if(!Tour.IsValid()) solaradvice::ui.open(Session.budgetCents);
                    Rebuild();
                }
            }
            if(Direct && Session.houseEdit.active)
            {
                DirectHouse=false;
                Message(TEXT("Bitte die markierte Fläche im Hausplan prüfen."));
                return;
            }
        }
        else { Front=Page::Equipment; Row=5; }
        NoticeTime=0.f;
        DialDrag=BudgetDrag=false;
        return;
    }
    if(B.housePlanned && !B.placeHousePanels())
    {
        Message(TEXT("Zu wenig freie Fläche. Anzahl oder Hausplan ändern."));
        return;
    }
    StartLevel();
}

void ASolarPawn::FramePlan(solar::Face Face)
{
    PlanningFace=Face;
    if(Face!=solar::Face::Auto) Plan2D=false;
    PlanZoom=1.;
    PlanAngle=PlanOrbit=0.;
    Dragging=Nudging=false;
    PanelMove={};
    DragOffset={};
}

void ASolarPawn::PlanningCamera()
{
    using namespace solar;
    const auto& G=Session;
    const auto& B=G.cfg;
    const bool Surround=G.landscaping && G.brush<solar::Item::Chimney;
    FVector Aim;
    if(Plan2D && G.editing && !G.wiring && !G.landscaping && G.selected<B.count)
    {
        // Perpendicular orthographic projection and the same deprojected
        // cursor rays as the perspective editor. No duplicate layout.
        const auto Area=B.panelBounds(B.site);
        const double Mid=.5*(Area.lo+Area.hi);
        const double Height=B.vertical()?Area.hi-Area.lo+B.length():
            (Area.hi-Area.lo)/std::cos(B.pitch()*rad);
        Aim=B.vertical()?FVector(B.balcony()?0.:335.,0.,Mid):FVector(Mid,0.,B.deck(Mid));
        Look=FRotator(B.vertical()?0.:B.pitch()-90.,0.,0.);
        PlanSpan=std::max(3.2*Area.side,2.4*Height)*PlanZoom;
        if(PlanZoom<1.) Aim=FMath::Lerp(Aim,ZoomCenter,FMath::Clamp((1.-PlanZoom)*1.8,0.,1.));
        Eye=Aim-Look.Vector()*2400.;
        return;
    }
    double Angle, Radius, Azimuth=PlanOrbit;
    if(Surround)
    {
        Aim=FVector(0.,0.,127.);
        Angle=72.;
        Radius=8490.;
        Azimuth-=90.;
    }
    else if(PlanningFace==Face::Auto)
    {
        Angle=B.vertical()?13.:B.tile()?90.-B.pitch():82.;
        Aim=B.vertical()?FVector(B.balcony()?86.:310.,0.,B.deck(0.)+134.):FVector(294.,0.,B.deck(294.)+20.);
        Radius=B.balcony()?610.:1150.;
        if(B.large()) {Aim.X=B.mapMid(); Aim.Z=B.deck(Aim.X)+20.; Radius=B.tile()?1710.:B.roof()?2140.:1410.;}
    }
    else
    {
        const auto Area=B.limits(PlanningFace);
        const auto Mid=B.surface({PlanningFace,(Area.lo+Area.hi)*.5,0.});
        Aim=solarrun::WorldPoint(Mid);
        const bool Wall=PlanningFace==Face::Facade;
        if(PlanningFace==Face::Rear) Azimuth+=180.;
        Angle=Wall?18.:PlanningFace==Face::Ground?65.:66.-std::abs(B.inclination(PlanningFace))*.61;
        Radius=PlanningFace==Face::Terrace?575.:std::max(1410.,(Area.hi-Area.lo)*(Wall?2.16:2.33));
    }
    if(solar::Build::indoor(PlanningFace)) Angle=82.;
    const double Alpha=FMath::Clamp(Angle+PlanAngle,4.,88.)*rad;
    const double Bearing=Azimuth*rad;
    if(solar::Build::indoor(PlanningFace))
    {
        // Fit the actual room, including rear wall and side passages. The
        // left control panel and header leave ~880 × 560 px at a 68° FOV.
        const auto Area=B.limits(PlanningFace);
        const auto FaceView=FRotator(-Alpha/rad,-Bearing/rad,0.);
        const auto Right=FaceView.RotateVector(FVector::RightVector);
        const auto Up=FaceView.RotateVector(FVector::UpVector);
        const auto Back=-FaceView.Vector();
        const double Depth=(Area.hi-Area.lo)*.5+16., Half=Area.side+16.;
        Aim=solarrun::WorldPoint(B.surface({PlanningFace,(Area.lo+Area.hi)*.5,0.}))+FVector(0.,0.,60.);
        Radius=0.;
        for(double X:{-Depth,Depth}) for(double Y:{-Half,Half}) for(double Z:{-80.,175.})
        {
            const FVector Offset(X,Y,Z);
            const double Span=std::max(std::abs(Offset.Dot(Right))/.412,std::abs(Offset.Dot(Up))/.262);
            Radius=std::max(Radius,Span+Offset.Dot(Back));
        }
    }
    if(PlanZoom<1.) Aim=FMath::Lerp(Aim,ZoomCenter,FMath::Clamp((1.-PlanZoom)*1.8,0.,1.));
    Eye=Aim+FVector(-std::cos(Bearing)*std::cos(Alpha),std::sin(Bearing)*std::cos(Alpha),std::sin(Alpha))*(Radius*PlanZoom);
    Look=(Aim-Eye).Rotation();
}

void ASolarPawn::Design(APlayerController* PC,double Dt)
{
    using solar::Anchor;
    using solar::Face;
    using solar::V;
    using Kind=solar::Item;
    using solarrun::WorldPoint;
    using namespace solarfront;
    auto& G=Session;
    auto& B=G.cfg;
    float MX=0.f,MY=0.f;
    auto& ACPicker=G.houseEdit.tools.outlet;
    const bool Primary=PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    constexpr int TiltArrow=1908;
    const bool HoldingTilt=FMath::Abs(ParameterHold.arrow)==TiltArrow && PC->IsInputKeyDown(EKeys::LeftMouseButton);
    const bool Cursor=(ACPicker.active || Primary || HoldingTilt || TreeSizing.active()) && solarrun::Pointer(PC,MX,MY);
    const bool Click=Primary && Cursor;
    // The outlet card and placement use the same live result as checkout.
    // Keep the existing notice channel, including when a draft is rejected.
    auto LeadNotice=[&](solar::Anchor Point,bool Refresh=false)
    {
        using Status=solar::aclead::State;
        const auto Line=B.acLead(Point,G.paid && solar::retrofit::owns15(G));
        const auto Battery=B.hasACStore()?B.acStoreLead(Point,G.paid && solar::retrofit::owns15(G,true)):solar::aclead::Result{};
        const bool Rack=B.hasACStore() && (!Battery.allowed() ||
            (Line.allowed() && (Battery.cents>Line.cents ||
             (!Line.cents && Battery.state==Status::Unavailable))));
        const auto& Lead=Rack?Battery:Line;
        if(Lead.state==Status::Fixed)
        {
            if(Refresh) NoticeTime=0.f;
            return;
        }
        const FString Name=Rack?TEXT("AC-Speicher"):TEXT("AC");
        const double Cm=Lead.shortenCm()?std::ceil(Lead.cm):Lead.cm;
        FString Text=Name+TEXT(" ")+solarui::Num(Cm*.01,2)+TEXT(" m");
        if(Lead.state==Status::TooLong)
            Text+=FString::Printf(TEXT(" · zu lang, mindestens %d cm kürzer verlegen"),Lead.shortenCm());
        else if(Lead.state==Status::Unavailable) Text+=TEXT(" · Für diese Länge haben wir kein fertiges Kabel.");
        else if(Lead.state==Status::Pending) Text+=TEXT(" · Kabellänge noch zu bestätigen");
        else if(Lead.state==Status::Invalid) Text=TEXT("AC-Anschluss prüfen.");
        else if(Lead.state==Status::Owned) Text+=TEXT(" · 15 m vorhanden");
        else if(Lead.cents) Text+=FString(TEXT(" · 15 m Schuko · +"))+solarui::Euros(Lead.cents);
        else Text+=FString(TEXT(" · "))+solarui::Num(Lead.metres,Lead.number()==150?1:0)+TEXT(" m inklusive");
        PlanLeadText=Text;
        if(Refresh) Notice=MoveTemp(Text);
        else Message(*Text);
    };
    // Re-evaluate only this temporary readout, including undo, floor changes
    // and early returns. Do not restart the timer or replace unrelated feedback.
    ON_SCOPE_EXIT
    {
        if(G.editing && NoticeTime>0.f && !PlanLeadText.IsEmpty() && Notice==PlanLeadText)
            LeadNotice(B.outletAnchor(),true);
    };
    if(!G.canStudy()) G.inputStudy=0;
    else if(!ACPicker.active && PC->WasInputKeyJustPressed(EKeys::J))
    {
        G.inputStudy=(G.inputStudy+1)%3;
        return;
    }
    if(ACPicker.active)
    {
        auto Key=[&](FKey K){ return PC->WasInputKeyJustPressed(K); };
        const auto OutletAction=ACPicker.input(B,MX,MY,Cursor,Click,PC->IsInputKeyDown(EKeys::LeftMouseButton),
            PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift),
            int(Key(EKeys::Down))-int(Key(EKeys::Up)),int(Key(EKeys::Right))-int(Key(EKeys::Left)),
            Key(EKeys::Tab) || Key(EKeys::F),Key(EKeys::Delete),Key(EKeys::Enter),
            Key(EKeys::Escape) || Key(EKeys::BackSpace));
        if(OutletAction==solar::OutletPicker::Result::Apply)
        {
            G.snapshot();
            if(B.setOutlet(ACPicker.draft))
            {
                Life.layoutDirty=true;
                Installed->Installation(G);
            }
        }
        return;
    }
    if(Click && !PlanHelp && !G.paid && G.stage==solar::Stage::BuildPlan && !B.park() && !G.landscaping &&
       (solar::houseui::outletPlan.hit(MX,MY) ||
        (total.hit(MX,MY) && !B.acLeadsFit(B.outletAnchor())) ||
        solarrun::LocateSocket(PC,B,PlanningFace).hit(MX,MY)))
    {
        Dragging=Nudging=false;
        PanelMove={};
        NoticeTime=0.f;
        ACPicker.begin(B);
        return;
    }
    auto On=[&](const solarfront::Rect& R) { return Click && R.hit(MX,MY); };
    if(On(help) || PC->WasInputKeyJustPressed(EKeys::F1)) {PlanHelp=!PlanHelp;return;}
    if(PlanHelp && (Click || PC->WasInputKeyJustPressed(EKeys::Escape))) {PlanHelp=false;return;}
    if(!G.landscaping && (!G.wiring || B.endsIndoors(solar::routing::downlead(B,G.selected))) &&
       On(unitLocations) && (B.has(Face::EG) || B.has(Face::OG)))
    {
        const int Location=On(unitLocation(0))?0:On(unitLocation(1))?1:On(unitLocation(2))?2:-1;
        if(Location<0) return;
        const Face Floor=Location==1?Face::EG:Face::OG;
        if(Location && !B.has(Floor)) return;
        const auto Current=B.unitAnchor().face;
        if(G.wiring)
        {
            if(!B.indoor(Current) || (Location && Current!=Floor)) return;
            if(Location){
                G.selected=solar::routing::downlead(B,G.selected);
                G.handle=0;
            }
            FramePlan(Location?Floor:B.workFace());
            return;
        }
        if(Location?Current!=Floor:B.indoor(Current))
        {
            auto Trial=B;
            if(!Location) Trial.mount={};
            const bool Placed=Location?Trial.placeUnit(Floor):
                Trial.placeUnit(Trial.unitAnchor().face) || Trial.placeUnit(Face::Ground) || Trial.placeUnit(Face::Facade);
            if(!Placed) {Message(TEXT("Kein freier Platz für das Gerät."));return;}
            G.snapshot();
            B.mount=Trial.mount;
        }
        G.selected=B.count;
        G.handle=0;
        Dragging=Nudging=false;
        PanelMove={};
        FramePlan(B.unitAnchor().face);
        Installed->Installation(G);
        Surroundings->Additions(G);
        return;
    }
    const bool InBar=On(designBox)||On(toggleScene)||On(rotateView)||On(restore);
    const bool ModeDevice=G.selected==B.count && !G.landscaping && !G.wiring;
    const bool PanelPlan=!G.paid && G.stage==solar::Stage::BuildPlan && !B.park() &&
        !G.landscaping && !G.wiring && G.selected>=0 && G.selected<B.count;
    if(PanelPlan && !PlanHelp && Cursor && B.tiltAdjustable(B.panelSite(G.selected)))
    {
        if(On(planRear))
        {
            if(!B.rearApplicable()) return;
            G.snapshot();
            B.rearEnabled=!B.rearEnabled;
            Life.layoutDirty=true;
            NoticeTime=0.f;
            return;
        }
        if((Click || HoldingTilt) && planTilt.hit(MX,MY))
        {
            const int Sign=MX<planTilt.center()?-1:1;
            const int N=RepeatStep(PC,Sign*TiltArrow,2);
            if(!N) return;
            const bool Fine=PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
            auto Trial=B;
            const TCHAR* Blocked=nullptr;
            if(!Trial.adjustTilt(B.panelSite(G.selected),Sign*N,Fine))
                Blocked=TEXT("Grenze für diesen Haustyp erreicht.");
            else if(!Trial.layoutOK() && B.layoutOK()) Blocked=TEXT("Abstand, Fenster und Flächenrand prüfen.");
            else if(Trial.wireLength()<0. && B.wireLength()>=0.) Blocked=TEXT("Leitung blockiert");
            if(Blocked)
            {
                ParameterHold.arrow=0;
                Message(Blocked);
                return;
            }
            // A held arrow is one operation for undo, including accelerated steps.
            if(Click) G.snapshot();
            B=std::move(Trial);
            Dragging=Nudging=false;
            PanelMove={};
            PlanCapacity.count=0;
            Life.layoutDirty=true;
            NoticeTime=0.f;
            Installed->Installation(G);
            return;
        }
    }
    FKey Action;
    int Direct=-1;
    if(InBar)
    {
        Dragging=false;
        if(On(toggleScene)) Action=EKeys::H;
        else if(On(rotateView)) Action=PanelPlan?EKeys::Y:EKeys::V;
        else if(On(order)) Action=EKeys::Enter;
        else if(On(revise)) Action=EKeys::BackSpace;
        else if(On(tool(0))) Direct=G.selected%B.count;
        else if(On(tool(1))) Action=EKeys::U;
        else if(On(tool(2)) && !G.wiring) Action=EKeys::C;
        else if(On(tool(3)) && !G.landscaping) Action=EKeys::N;
        else if(On(plus)||On(minus))
        {
            if(G.landscaping || ModeDevice) Action=On(minus)?EKeys::Q:EKeys::R;
            else Direct=solarrun::Cycle(G.selected,On(minus)?-1:1,B.count);
        }
        else if(On(adjust(0))||On(adjust(1)))
        {
            const bool Left=On(adjust(0));
            if(G.landscaping) Action=Left?EKeys::Tab:EKeys::X;
            else if(G.wiring) Action=Left?EKeys::O:EKeys::X;
            else if(ModeDevice) Action=Left?EKeys::O:EKeys::C;
            else if(PanelPlan) Action=Left?EKeys::T:EKeys::M;
            else if(B.ballast()) Action=Left?EKeys::Q:EKeys::R;
            else Action=Left?EKeys::F:EKeys::G;
        }
        else if(On(restore)) Action=EKeys::Z;
    }
    auto Press=[&](FKey K){return K==Action || ((K!=EKeys::LeftMouseButton || !InBar) && PC->WasInputKeyJustPressed(K));};
    auto Held=[&](FKey K){return PC->IsInputKeyDown(K);};
    auto Delta=[&](FKey Positive,FKey Negative){return int(Held(Positive))-int(Held(Negative));};
    const bool Shift=Held(EKeys::LeftShift) || Held(EKeys::RightShift);
    if(G.landscaping && !PlanHelp && ScaleTreeInput(PC,MX,MY,Cursor,!InBar && Cursor && !designBox.hit(MX,MY),false))
        return;
    const bool Remove=Press(EKeys::X) || Press(EKeys::RightMouseButton);
    if(Press(EKeys::Enter) || Press(EKeys::BackSpace))
    {
        const bool Planning=G.stage==solar::Stage::BuildPlan;
        PlanHelp=false;
        if(Planning && Press(EKeys::BackSpace))
        {
            // Revising the same project must keep the original demand curve and
            // the ranked list, including its selected row, filters and page.
            auto Advice=MoveTemp(solaradvice::ui);
            auto Equipment=G.original;
            ResetMenu();
            Front=Page::Equipment;
            Row=5;
            if(!CareerMode && !Equipment.park())
            {
                // resetPose discards the original fit around skylights and the AC route.
                G.cfg=MoveTemp(Equipment);
                solaradvice::ui=MoveTemp(Advice);
                Rebuild();
            }
            return;
        }
        if((Planning || (Press(EKeys::Enter) && G.editedAC())) && !B.acLeadsFit(B.outletAnchor()))
        {
            LeadNotice(B.outletAnchor());
            return;
        }
        if(!Planning && Press(EKeys::Enter) && G.paid && G.editedAC())
        {
            const auto Outlet=B.outletAnchor();
            const int Price=B.acLead(Outlet,solar::retrofit::owns15(G)).cents+
                (B.hasACStore()?B.acStoreLead(Outlet,solar::retrofit::owns15(G,true)).cents:0);
            if(Price>G.balanceCents) { Message(TEXT("Guthaben reicht nicht für die AC-Leitung.")); return; }
        }
        const int PriorBill=G.receipt.total;
        // Use the existing notice channel. Never block cancellation, a
        // known unsafe arrangement cannot advance to an order or be kept.
        const bool Validate=Planning || Press(EKeys::Enter);
        const auto Routes=Validate && !B.park()?G.inputPlan():solar::pvplan::Plan{};
        if(Routes.unsafe())
        {
            for(int I=0;I<Routes.groups;++I)
            {
                const auto Reason=Routes.reason(I);
                if(Reason=="voltage") { Message(TEXT("Nicht zulässig. Leerlaufspannung bei Kälte zu hoch. Kürzere Strings wählen.")); return; }
                if(Reason=="shortCircuit") { Message(TEXT("Nicht zulässig. Kurzschlussstrom zu hoch. Parallelzweige auf getrennte MPPT verteilen.")); return; }
                if(Reason=="unequalStrings" || Reason=="wiring") { Message(TEXT("Nicht zulässig. Belegung und Stringlängen am MPPT prüfen.")); return; }
            }
        }
        if(Planning && G.studyMode()) { Message(TEXT("J · Zurück zur Belegung")); return; }
        if(Planning?!G.reviewOrder():!G.commit(Press(EKeys::Enter)))
        {
            Message(!B.layoutOK()?TEXT("Abstand, Fenster und Flächenrand prüfen."):
                TEXT("Wegpunkt blockiert. Mit C korrigieren oder mit O neu planen."));
            return;
        }
        Dragging=Nudging=false;
        NoticeTime=0.f;
        if(Validate && !B.park())
        {
            if(Routes.unknown()) Message(TEXT("MPPT-Prüfung unvollständig. Fehlende Daten bestätigen lassen."));
            else if(Routes.limited()) Message(TEXT("MPPT-Eingang begrenzt. Strom, Spannung und Leistung prüfen."));
        }
        if(Planning) { OrderDetail=-1; return; }
        if(G.receipt.total!=PriorBill) Life.setInvestment(G.receipt.total,G.upgrade.spentCents);
        Inspect=G.finished() && !G.phone;
        Focus();
        Rebuild();
        return;
    }
    bool Dirty=false,ShowCapacity=false;
    if(Press(EKeys::H))
    {
        G.snapshot();
        B.emptyLot=!B.emptyLot;
        Yard->Environment(B);
        Dirty=true;
    }
    auto PropView=[&]()
    {
        const auto F=G.prop>=0?B.decor[G.prop].at.face:G.brush>=Kind::Chimney?Face::Roof:Face::Ground;
        FramePlan(F);
    };
    auto SelectItem=[&](int Id)
    {
        G.prop=Id;
        if(Id>=0) G.brush=B.decor[Id].item;
        PropView();
    };
    auto Reframe=[&]()
    {
        if(G.landscaping) PropView();
        else FramePlan(G.selected==B.count?B.unitAnchor().face:G.wiring?B.workFace():Face::Auto);
    };
    const int Digit=Press(EKeys::One)?0:Press(EKeys::Two)?1:Press(EKeys::Three)?2:
        Press(EKeys::Four)?3:Press(EKeys::Five)?4:-1;
    const int By=int(Press(EKeys::R))-int(Press(EKeys::Q));
    if(Direct>=0)
    {
        G.selected=Direct;
        if(On(tool(0))) G.landscaping=G.wiring=false;
        G.handle=0; Nudging=false;
        Reframe(); Dirty=true;
    }
    if(Press(EKeys::N))
    {
        G.landscaping=!G.landscaping;
        G.wiring=false;
        G.prop=-1;
        if(B.park() && G.brush>=Kind::Chimney) G.brush=Kind::Maple;
        Reframe();
        Dirty=true;
    }
    if(Press(EKeys::U))
    {
        G.selected=B.count;
        G.landscaping=G.wiring=false;
        Reframe();
        Dirty=true;
    }
    if(Press(EKeys::C))
    {
        G.wiring=!G.wiring;
        G.landscaping=false;
        G.selected=FMath::Min(G.selected,B.count-1);
        G.handle=0;
        Reframe();
        Dirty=true;
    }
    if(Digit>=0 && !G.landscaping && Digit<B.count)
    {
        G.selected=Digit;
        G.handle=0;
        if(!G.wiring) FramePlan(Face::Auto);
        else if(B.indoor(PlanningFace) && !B.endsIndoors(G.selected)) FramePlan(B.workFace());
        Dragging=Nudging=false;
        Dirty=true;
    }
    if(Press(EKeys::Tab))
    {
        if(G.landscaping)
        {
            if(B.items) SelectItem((G.prop+1)%B.items);
        }
        else if(G.wiring)
        {
            const auto& Wire=B.lines[G.selected];
            if(Wire.bends)
            {
                G.handle=(G.handle+1)%Wire.bends;
                FramePlan(Wire.via[G.handle].face);
            }
        }
        else
        {
            G.selected=(G.selected+1)%(B.count+1);
            Reframe();
        }
        Dirty=true;
    }
    if(On(restore) || (Held(EKeys::LeftControl) && Press(EKeys::Z)))
    {
        const bool Empty=B.emptyLot;
        G.undo();
        Life.layoutDirty=true;
        if(Empty!=B.emptyLot) Yard->Environment(B);
        Reframe();
        Dirty=true;
    }
    if(Press(EKeys::Home))
    {
        G.snapshot();
        B.resetPose();
        if(B.housePlanned) B.placeHousePanels();
        G.handle=0;
        G.prop=-1;
        Reframe();
        Dirty=true;
    }
    if(PanelPlan && Press(EKeys::Y))
    {
        Plan2D=!Plan2D;
        FramePlan(Face::Auto);
    }
    if(PanelPlan && G.selected>=0 && G.selected<B.count && (Press(EKeys::T) || Press(EKeys::M)))
    {
        auto Proposed=B;
        const bool Fill=Press(EKeys::M);
        int Capacity=0;
        if(Fill)
        {
            // The fill works on one surface. Say so instead of "no room".
            if(!B.park() && B.panelCountOn(B.site)!=B.count)
            {
                Message(TEXT("Erst alle Module auf dieselbe Fläche legen."));
                PlanCapacity.count=0;
                return;
            }
            const int Placed=Proposed.fillSurface(Capacity,&PlanCapacity);
            // What the surface takes, its power, and why fewer were laid:
            // forty modules per installation, or the chosen device.
            const int Surface=FMath::Max(PlanCapacity.surface,Capacity);
            const FString Power=FString::Printf(TEXT("%.1f"),Surface*Proposed.watts()*.001).Replace(TEXT("."),TEXT(","));
            if(!Capacity) Message(TEXT("Keine freie Fläche"));
            else if(Placed>=Surface) Message(*FString::Printf(TEXT("Fläche: %d Module · %s kWp"),Surface,*Power));
            else if(Placed>=Proposed.maxCount())
                Message(*FString::Printf(TEXT("Fläche: %d Module · %s kWp · Höchstens %d je Anlage"),Surface,*Power,Placed));
            else Message(*FString::Printf(TEXT("Fläche: %d Module · %s kWp · Mit Gerät: %d"),Surface,*Power,Placed));
            if(!Placed) { PlanCapacity.count=0; return; }
            ShowCapacity=true;
        }
        else if(!Proposed.rotatePanel(G.selected))
        {
            // A framed module is too long to hang upright from the railing.
            const bool TooTall=B.balcony() && B.panelSite(G.selected)==solar::Site::Balcony &&
                !B.transposed(G.selected) && !B.balconyFits(B.length());
            Message(TooTall?TEXT("Hochkant reicht das Modul unter den Balkonboden."):TEXT("Zum Drehen etwas Platz schaffen."));
            return;
        }
        G.snapshot();
        B=Proposed;
        G.selected=FMath::Min(G.selected,B.count-1);
        G.handle=0;
        Dragging=Nudging=false;
        PanelMove={};
        Life.layoutDirty=true;
        Dirty=true;
    }
    if(Press(EKeys::V))
    {
        Plan2D=false;
        if(G.landscaping && G.brush<Kind::Chimney) PlanOrbit=std::fmod(PlanOrbit+90.,360.);
        else
        {
            const int From=int(PlanningFace==Face::Auto?B.workFace():PlanningFace);
            for(int J=1;J<=int(Face::Auto);++J)
            {
                const auto F=static_cast<Face>((From+J)%int(Face::Auto));
                if(!B.has(F) || solar::Build::indoor(F) || (G.landscaping && F!=Face::Roof && F!=Face::Rear)) continue;
                FramePlan(F);
                break;
            }
        }
    }
    float DX=0.f,DY=0.f;
    if(!Plan2D && Held(EKeys::MiddleMouseButton))
    {
        PC->GetInputMouseDelta(DX,DY);
        PlanOrbit=std::fmod(PlanOrbit+DX*.41,360.);
        PlanAngle=FMath::Clamp(PlanAngle+DY*.31,-82.,82.);
    }
    // The outdoor route and the floor cutaway are two sides of one lead.
    // Never zoom to, nudge or delete a hidden waypoint on the other side.
    auto VisibleBend=[&]()
    {
        if(!G.wiring || G.selected<0 || G.selected>=B.count) return false;
        const auto& Lead=B.lines[G.selected];
        auto Visible=[&](int K)
        {
            if(K<0 || K>=Lead.bends) return false;
            const auto Place=Lead.via[K].face;
            return B.indoor(PlanningFace)?Place==PlanningFace:!B.indoor(Place);
        };
        if(Visible(G.handle)) return true;
        for(int K=0;K<Lead.bends;++K)
            if(Visible(K)) {G.handle=K;return true;}
        return false;
    };
    const bool HasVisibleBend=VisibleBend();
    const int Scroll=int(Press(EKeys::MouseScrollDown))-int(Press(EKeys::MouseScrollUp));
    if(Scroll)
    {
        if(PlanZoom>=1.)
        {
            if(G.landscaping && G.prop>=0) ZoomCenter=WorldPoint(B.surface(B.decor[G.prop].at));
            else if(HasVisibleBend) ZoomCenter=WorldPoint(B.bendPoint(G.selected,G.handle));
            else if(G.wiring && B.indoor(PlanningFace)) ZoomCenter=WorldPoint(B.unitAt(0.,0.,35.));
            else if(G.selected==B.count) ZoomCenter=WorldPoint(B.unitAt(0.,0.,35.));
            else ZoomCenter=WorldPoint(B.center(G.selected));
        }
        PlanZoom=FMath::Clamp(PlanZoom*std::pow(1.17,Scroll),.16,2.4);
    }

    const int I=G.selected;
    const bool Device=I==B.count && !G.landscaping;
    auto Create=[&]()
    {
        G.snapshot();
        const int K=B.addItem(G.brush);
        if(K<0) Message(TEXT("Kein freier Platz für dieses Objekt."));
        else { G.prop=K; Dirty=true; }
        return K;
    };
    if(G.landscaping)
    {
        const int Options=B.park()?3:5;
        if(By || (Digit>=0 && Digit<Options))
        {
            G.brush=static_cast<Kind>(Digit>=0 && Digit<Options?Digit:solarrun::Cycle(int(G.brush),By,Options));
            SelectItem(-1);
            Dirty=true;
        }
        if(Press(EKeys::E) && Create()>=0) PropView();
        if(Remove && G.prop>=0)
        {
            G.snapshot();
            B.removeItem(G.prop);
            SelectItem(-1);
            Dirty=true;
        }
    }
    else
    {
        if(By)
        {
            G.snapshot();
            if(G.wiring)
            {
                B.switchPort(I,By);
                if(B.indoor(PlanningFace) && !B.endsIndoors(I)) FramePlan(B.workFace());
            }
            else if(Device)
            {
                if(B.switchSurface(By)) Reframe();
                else Message(TEXT("Keine weitere Fläche verfügbar."));
            }
            else
            {
                PanelMove={};
                const auto Original=B.pose[I];
                B.turn(I,By);
                if(G.freePlay && B.ballast() && (Shift || !B.snap(I)) && !B.layoutOK())
                {
                    B.pose[I]=Original;
                    Message(TEXT("Zum Drehen etwas Platz schaffen."));
                }
            }
            Dirty=true;
        }
        if(!G.wiring && !Device && (Press(EKeys::F)||Press(EKeys::G)))
        {
            G.snapshot();
            PanelMove={};
            if(!B.snap(I,Press(EKeys::F)?-1:1)) Message(TEXT("Dort ist kein passender Anschluss frei."));
            Dirty=true;
        }
        if(G.wiring && Press(EKeys::E) && B.lines[I].bends<3)
        {
            G.snapshot();
            G.handle=B.addBend(I,PlanningFace);
            FramePlan(B.lines[I].via[G.handle].face);
            Dirty=true;
        }
        if(G.wiring && Remove && VisibleBend())
        {
            G.snapshot();
            B.eraseBend(I,G.handle);
            G.handle=FMath::Max(0,B.lines[I].bends-1);
            Dragging=false;
            Dirty=true;
        }
        if(Press(EKeys::O))
        {
            G.snapshot();
            const auto Previous=B.layoutOK()?B.wireLength():-1.;
            const auto Saved=B.optimize(Shift);
            const auto Total=B.wireLength();
            G.handle=0;
            if(Shift) FramePlan(B.unitAnchor().face);
            if(Total<0. || !B.layoutOK()) Message(TEXT("Zuerst die Positionen und Wegpunkte prüfen."));
            else if(Previous<0.) Message(TEXT("Leitungen neu verlegt."));
            else if(Saved<.5) Message(TEXT("Kein kürzerer Weg gefunden."));
            else Message(*FString::Printf(TEXT("%.2f m kürzer    /    Strg + Z zurück"),Saved*.01).Replace(TEXT("."),TEXT(",")));
            Dirty=true;
        }
    }

    // Never draw an otherwise valid stand inside furniture, the mounting
    // structure or a neighbouring cabinet while dragging or using the keys.
    // An older invalid draft can still move out of an occupied area.
    auto MoveStand=[&](auto Propose)
    {
        const auto Last=B.mount;
        auto Clear=[&](){return B.unitOK() && (!B.hasACStore() || B.acStorePositionOK());};
        const bool WasClear=Clear();
        Propose();
        if(WasClear && !Clear())
        {
            B.mount=Last;
            Message(TEXT("Platz belegt. Gerät bleibt an der letzten freien Stelle."));
            return false;
        }
        return Last.face!=B.mount.face || Last.u!=B.mount.u || Last.v!=B.mount.v;
    };
    const bool Wide=G.landscaping && G.brush<Kind::Chimney;
    const double Speed=(Shift?12.:119.)*(Wide?5.:1.);
    const double Du=(Delta(EKeys::Up,EKeys::Down)+Delta(EKeys::W,EKeys::S))*Speed*Dt;
    const double Dv=(Delta(EKeys::Right,EKeys::Left)+Delta(EKeys::D,EKeys::A))*Speed*Dt;
    if((Du!=0. || Dv!=0.) && (!G.landscaping || G.prop>=0))
    {
        if(!Nudging) G.snapshot();
        Nudging=true;
        if(G.freePlay && !G.landscaping && !G.wiring && !Device)
            Dirty|=PanelMove.advance(B,I,Du,Dv,Shift);
        else if(Device && !G.wiring)
            Dirty|=MoveStand([&](){ B.move(I,Du,Dv); });
        else
        {
            if(G.landscaping) B.moveItem(G.prop,Du,Dv);
            else if(!G.wiring) B.move(I,Du,Dv);
            else
            {
                if(!VisibleBend() && B.lines[I].bends<3) G.handle=B.addBend(I,PlanningFace);
                if(VisibleBend()) B.moveBend(I,G.handle,Du,Dv);
            }
            Dirty=true;
        }
    }
    else
    {
        if(Nudging && !Dragging && PanelMove.blocked) PanelMove={};
        Nudging=false;
    }

    FVector Origin,Ray;
    // Off-screen replay does not have an OS cursor. Convert its display
    // coordinates through the active camera just like interactive input.
    int32 PW=0,PH=0;
    if(TourPointer)PC->GetViewportSize(PW,PH);
    const double PointerScale=FMath::Min(PW/1440.,PH/810.);
    const float ProbeX=float((TourPoint.X-720.)*PointerScale+PW*.5);
    const float ProbeY=float((TourPoint.Y-405.)*PointerScale+PH*.5);
    const bool Mouse=TourPointer ? PC->DeprojectScreenPositionToWorld(ProbeX,ProbeY,Origin,Ray) :
        PC->DeprojectMousePositionToWorld(Origin,Ray);
    auto Hit=[&](FVector Point,FVector Axis,FVector& Result)
    {
        if(!Mouse) return false;
        const double Denom=FVector::DotProduct(Ray,Axis);
        if(std::abs(Denom)<.001) return false;
        const double D=FVector::DotProduct(Point-Origin,Axis)/Denom;
        if(D<0.) return false;
        Result=Origin+Ray*D;
        return true;
    };
    auto Near=[&](V Point,double Radius)
    {
        FVector2D XY;
        float X=0.f,Y=0.f;
        if(TourPointer) { X=ProbeX; Y=ProbeY; }
        else if(!PC->GetMousePosition(X,Y)) return false;
        if(!PC->ProjectWorldLocationToScreen(WorldPoint(Point),XY)) return false;
        return std::hypot(XY.X-X,XY.Y-Y)<Radius;
    };
    auto SurfaceAtMouse=[&](Anchor& At)
    {
        if(!Mouse) return false;
        if(Wide)
        {
            FVector P;
            if(!Hit(FVector::ZeroVector,FVector::UpVector,P) || std::abs(P.X)>3620. || std::abs(P.Y)>1950.) return false;
            At={Face::Ground,P.X,P.Y};
            return true;
        }
        if(!B.pickSurface({Origin.X,Origin.Y,Origin.Z},{Ray.X,Ray.Y,Ray.Z},At,solar::Build::indoor(PlanningFace)?PlanningFace:Face::Auto)) return false;
        return !G.landscaping || At.face==Face::Roof || At.face==Face::Rear;
    };
    if(Mouse && Press(EKeys::LeftMouseButton))
    {
        Dragging=false;
        PanelMove={};
        DragOffset={};
        Anchor At;
        const bool SurfaceHit=SurfaceAtMouse(At);
        auto Grab=[&](Anchor Existing)
        {
            G.snapshot();
            if(SurfaceHit && At.face==Existing.face)
                DragOffset={At.face,Existing.u-At.u,Existing.v-At.v};
            Dragging=true;
        };
        if(G.landscaping)
        {
            for(int K=B.items-1;K>=0;--K)
            {
                const auto& D=B.decor[K];
                if(D.rooftop()==Wide || !Near(B.surface(D.at),25.)) continue;
                G.prop=K;
                G.brush=D.item;
                Grab(D.at);
                break;
            }
            if(!Dragging && SurfaceHit && Create()>=0) Dragging=true;
        }
        else if(G.wiring)
        {
            auto& Lead=B.lines[I];
            for(int K=0;K<Lead.bends;++K)
            {
                if(B.indoor(PlanningFace)?Lead.via[K].face!=PlanningFace:B.indoor(Lead.via[K].face)) continue;
                if(!Near(B.bendPoint(I,K),18.)) continue;
                G.handle=K;
                Grab(Lead.via[K]);
                break;
            }
            if(!Dragging && SurfaceHit)
            {
                if(Lead.bends<3)
                {
                    G.snapshot();
                    G.handle=B.insertBend(I,At);
                    Dragging=true;
                }
                else Message(TEXT("Drei Wegpunkte belegt. Mit X einen entfernen."));
            }
        }
        else if(Near(B.unitAt(0.,0.,35.),solar::Build::indoor(PlanningFace)?19.:39.))
        {
            G.selected=B.count;
            Grab(B.unitAnchor());
        }
        else if(Device && SurfaceHit)
        {
            G.snapshot();
            Dragging=true;
        }
        else if(!solar::Build::indoor(PlanningFace))
        {
            for(int K=B.count-1;K>=0;--K)
            {
                const auto Center=WorldPoint(B.center(K));
                FVector Contact;
                if(!Hit(Center,WorldPoint(B.normal(K)),Contact)) continue;
                const auto Diff=Contact-Center;
                if(std::abs(FVector::DotProduct(Diff,WorldPoint(B.sideAxis(K))))>B.panelWidth(K)*.5+3. ||
                   std::abs(FVector::DotProduct(Diff,WorldPoint(B.upAxis(K))))>B.panelHeight(K)*.5+3.) continue;
                G.selected=K;
                G.snapshot();
                DragNormal=B.vertical()?FVector(-1.,0.,0.):WorldPoint(B.out(B.workFace()));
                DragPoint=Contact;
                Dragging=true;
                break;
            }
        }
        Dirty=true;
    }
    if(Dragging && !Held(EKeys::LeftMouseButton))
    {
        Dragging=false;
        PanelMove={};
    }
    if(Mouse && Dragging)
    {
        if(G.landscaping || G.wiring || G.selected==B.count)
        {
            Anchor At;
            if(SurfaceAtMouse(At))
            {
                if(DragOffset.face==At.face) { At.u+=DragOffset.u; At.v+=DragOffset.v; }
                else DragOffset={};
                if(G.landscaping && G.prop>=0) B.decor[G.prop].at=At;
                else if(G.wiring && G.handle<B.lines[G.selected].bends) B.lines[G.selected].via[G.handle]=At;
                else if(!G.landscaping && !G.wiring)
                    Dirty|=MoveStand([&](){ B.mount=B.unitInsideFloor(At); });
                if(G.landscaping || G.wiring) Dirty=true;
            }
        }
        else
        {
            FVector Contact;
            if(Hit(DragPoint,DragNormal,Contact))
            {
                const auto Movement=Contact-DragPoint;
                const double Up=B.vertical()?Movement.Z:Movement.X/std::cos(B.pitch()*solar::rad);
                if(G.freePlay) Dirty|=PanelMove.advance(B,G.selected,Up,Movement.Y,Shift);
                else { B.move(G.selected,Up,Movement.Y); Dirty=true; }
                DragPoint=Contact;
            }
        }
    }
    if(Dirty)
    {
        if(!ShowCapacity) PlanCapacity.count=0;
        if(!G.landscaping && G.selected>=B.count) LeadNotice(B.outletAnchor());
        Installed->Installation(G);
        if(Direct>=0 || G.landscaping || Press(EKeys::N) || Press(EKeys::U) || Press(EKeys::C) || Press(EKeys::Z) || Press(EKeys::Home) || Press(EKeys::H))
            Surroundings->Additions(G);
    }
}

#include "SolarParkRuntime.inl"

void ASolarPawn::Play(APlayerController* PC,double Dt)
{
    using namespace solar;
    auto& G=Session;
    FKey Action;
    auto Press=[&](FKey K){return K==Action || PC->WasInputKeyJustPressed(K);};
    auto Held=[&](FKey K){return PC->IsInputKeyDown(K);};
    if(Life.active && (AppView==6 || AppView==7 || (AppView==4 && (TigoConfirm || UpgradeComparing)))) { Household(PC,Dt); return; }
    if(!NextJobPrompt && Press(EKeys::P)) { Paused=!Paused; G.torque=G.bench.pressure=0.; G.ac.release(); return; }
    if(Paused)
    {
        float X=0.f,Y=0.f;
        const bool Click=Press(EKeys::LeftMouseButton) && solarrun::Pointer(PC,X,Y);
        if(Press(EKeys::BackSpace) || (Click && solarfront::leave.hit(X,Y)))
        {
            if(ParkDashboard()) { StoreProgress(); ResetMenu(); ReturnToMenu(); }
            else ResetMenu();
        }
        else if(Press(EKeys::Enter) || Press(EKeys::Escape) || (Click && solarfront::resume.hit(X,Y))) Paused=false;
        return;
    }
    if(ArrayReveal>0.)
    {
        // A skip never also seats a plug or buys the next item.
        if(Press(EKeys::X) || Press(EKeys::E) || Press(EKeys::SpaceBar) || Press(EKeys::LeftMouseButton) ||
           Press(EKeys::Enter) || Press(EKeys::Escape)) { ArrayReveal=0.; return; }
        ArrayReveal=FMath::Max(0.,ArrayReveal-Dt);
        if(ArrayReveal>0.) return;
    }
    // Both the crew shortcut and the final manual answer settle the same
    // paid order. A park still earns its award only after the final month.
    auto SettleInstallation=[&]()
    {
        if(G.finished() && (CareerMode || G.paid))
            Award=Profile.award(G.cfg.site,G.score(),solar::economics::awardUsage(G),G.freePlay);
        NoticeTime=0.f;
        if(CareerMode || (G.finished() && Award>0)) StoreProgress();
        NextJobPrompt=NextJob()>=0;
    };
    auto StartInstalled=[&]()
    {
        if(G.initializeEnvironment())
        {
            Yard->Environment(G.cfg);
            Surroundings->Additions(G);
        }
        solarphone::startClock(G,Life);
        ++ForecastRevision;
        G.beginUpgrade(Profile);
        Life.setInvestment(G.receipt.total,G.upgrade.spentCents);
        Orbit=0.; G.phone=false; Inspect=true;
        G.review.compare=false; ReviewPage=Report::Score;
        FloorUp=G.cfg.unitAnchor().face==Face::OG || G.cfg.style()==4;
    };
    if(ShadeResult.visible)
    {
        // The answer has been accepted locally. Keep the clock and the
        // installation still until the player has read the comparison.
        float SX=0.f,SY=0.f;
        const bool Continue=Press(EKeys::LeftMouseButton) && solarrun::Pointer(PC,SX,SY) &&
            solarfront::dismiss.hit(SX,SY);
        if(Continue || Press(EKeys::Enter) || Press(EKeys::Escape) || Press(EKeys::Tab) || Press(EKeys::M))
        {
            ShadeResult={};
            if(G.reply(1)==Result::Ok) SettleInstallation();
        }
        return;
    }
    if(NextJobPrompt)
    {
        // Keep the accepted installation still while the player decides.
        // The award was already settled once, before opening this dialog.
        G.celebration=FMath::Max(0.,G.celebration-Dt);
        float U=0.f,VScreen=0.f;
        const bool Hit=Press(EKeys::LeftMouseButton) && solarrun::Pointer(PC,U,VScreen);
        const int Destination=NextJob();
        if(Destination<0 || Press(EKeys::Escape) || Press(EKeys::BackSpace)) NextJobPrompt=false;
        else if(Press(EKeys::Enter) || (Hit && solarfront::jobContinue.hit(U,VScreen)))
            ResetMenu(Destination);
        else if(Press(EKeys::S) || (Hit && solarfront::jobStay.hit(U,VScreen)))
        {
            NextJobPrompt=false;
            if(!Life.active) StartInstalled();
        }
        return;
    }
    if(G.skippedInstallation && G.celebration>0.)
        G.celebration=FMath::Max(0.,G.celebration-Dt);
    if(G.live() && !G.editing)
    {
        const bool InApp=G.finished() && G.phone && ReviewPage==Report::App && !G.review.compare && !Life.active;
        if(G.finished() && !InApp && Press(EKeys::L) && !Life.room.editWatts) { solarfront::labVisited=true; OpenTestBench(); return; }
        if(Life.active) { Household(PC,Dt); return; }
        using namespace solarfront;
        float CX=0.f,CY=0.f;
        const bool Click=Press(EKeys::LeftMouseButton) && solarrun::Pointer(PC,CX,CY);
        auto On=[&](solarfront::Rect R){return Click && R.hit(CX,CY);};
        const bool Return=Press(EKeys::Escape) || Press(EKeys::BackSpace);
        if(ParkDashboard())
        {
            // Only the explicit year-end sample action uses the domestic
            // preview. All other park input stays in the operating console.
            if(G.finished() && (Press(EKeys::S) || (Click && solarparkui::sample.hit(CX,CY))))
                Action=EKeys::S;
            else { ParkInput(PC,Dt); return; }
        }
        if(InApp)
        {
            const auto Before=solar::powercontrol::revision();
            const auto Next=solarphone::input(PhoneUI,G,nullptr,PC);
            if(Before!=solar::powercontrol::revision()) {++ForecastRevision; ++UpgradeRevision;}
            switch(Next)
            {
                case solarphone::Destination::Start: Action=EKeys::S; break;
                case solarphone::Destination::Sun:
                    G.phone=false; Inspect=true; Orbit=0.; ReviewPage=Report::Score; return;
                case solarphone::Destination::Close: ReviewPage=Report::Score; return;
                default: G.tick(Dt); return;
            }
        }
        if(G.finished())
        {
            if(G.review.compare)
            {
                if(Return || On(compareBack)) Action=EKeys::T;
                else if(On(compareClock)) Action=EKeys::K;
                else if(On(compareMonth)) Action=(CX<compareMonth.center()?EKeys::PageDown:EKeys::PageUp);
            }
            else if(!G.phone)
            {
                if(Return || On(done)) Action=EKeys::M;
                else if(On(compare)) Action=EKeys::T;
                else if(On(playClock)) Action=EKeys::K;
                else if(On(speed)) Action=EKeys::N;
                else if(On(nextPage)) Action=EKeys::RightBracket;
                else if(On(month)) Action=CX<month.center()?EKeys::PageDown:EKeys::PageUp;
                else if(On(period(0))) Action=EKeys::I;
                else if(On(period(1))) Action=EKeys::O;
                else if(On(period(2))) Action=EKeys::H;
                else if(On(plot))
                {
                    G.review.hour=FMath::Clamp(int((CX-plot.x)*96/plot.w),0,95)*.25;
                    G.review.running=false;
                }
            }
            else if(ReviewPage==Report::Score)
            {
                const bool FreeScore=G.freePlay && !CareerMode && !G.cfg.park();
                if((FreeScore && On(newPlan)) || (!FreeScore && On(saveLab))) { OpenTestBench(); return; }
                if(On(simulate) || (FreeScore && Press(EKeys::Enter))) Action=EKeys::S;
                else if(On(newPlan)) Action=NextJob()>=0?EKeys::Enter:EKeys::S;
                else if(On(day)) Action=EKeys::M;
                else if(On(annual) || Press(EKeys::Y)) { ReviewPage=Report::Months; return; }
                else if(On(phone) || Press(EKeys::A)) { PhoneUI.open(); ReviewPage=Report::App; return; }
                else if(On(homeMenu) || Return) { ResetMenu(); ReturnToMenu(); return; }
            }
            else if(Return || (ReviewPage==Report::Months && (On(closeChart)||Press(EKeys::Y))))
            { ReviewPage=Report::Score; return; }
            if(Press(EKeys::S))
            {
                StartInstalled();
                return;
            }
            if(Press(EKeys::RightBracket)) MeterPage=(MeterPage+1)%((G.cfg.count+3)/4);
        }
        else if(G.phone)
        {
            if(On(answer(0))) Action=EKeys::One;
            else if(On(answer(1))) Action=EKeys::Two;
            else if(On(answer(2))) Action=EKeys::Three;
            else if(On(dismiss) || Return) Action=EKeys::M;
        }
        if(G.phone && G.step==Step::Monitor && On(policy))
            Action=EKeys::C;
    }
    if(!G.paid && (G.stage==Stage::Order || G.stage==Stage::BuildPlan))
    {
        float MX=0.f,MY=0.f;
        const bool Cart=G.stage==Stage::Order;
        const bool PointerClick=Press(EKeys::LeftMouseButton) && solarrun::Pointer(PC,MX,MY);
        if(Cart && !G.cfg.park() && !G.cfg.labModel() && PointerClick && solarfront::orderPDF.hit(MX,MY)) { ExportMaterials(); return; }
        const bool Click=PointerClick && (Cart?solarfront::meterOrder:solarfront::meter).hit(MX,MY);
        if(G.cfg.needsMeter() &&
           ((!Held(EKeys::LeftControl) && !Held(EKeys::RightControl) && Press(EKeys::Z)) || Click))
        {
            G.switchMeter(Held(EKeys::LeftShift) || Held(EKeys::RightShift)?-1:1);
            Message(UTF8_TO_TCHAR(solar::meterchoice::note(G.cfg.unit,G.cfg.dock,G.cfg.meterId)));
            return;
        }
        if(Cart && PointerClick && solarfront::purchase.hit(MX,MY))
        {
            if(G.approveOrder()) { NoticeTime=0.f; Arrival=1; }
            else Message(TEXT("Bestellung prüfen. Rücktaste führt zum Plan."));
            return;
        }
        if(Cart)
        {
            if(PointerClick && solarfront::cancel.hit(MX,MY)) {G.reviseOrder(); NoticeTime=0.f; return;}
            if(PointerClick && (solarfront::cheaper.hit(MX,MY)||solarfront::extra.hit(MX,MY)))
                SetFunds(G.budgetCents+(solarfront::cheaper.hit(MX,MY)?-5000:5000));
            const FKey Parts[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
            for(int I=0;I<4;++I)
                if(Press(Parts[I]) || (PointerClick && solarfront::detail(I).hit(MX,MY)))
                { OrderDetail=OrderDetail==I?-1:I; return; }
            if(PointerClick || Press(EKeys::Escape)) OrderDetail=-1;
        }
    }
    if(G.meterPending())
    {
        float MX=0.f,MY=0.f;
        const bool Click=Press(EKeys::LeftMouseButton) && solarrun::Pointer(PC,MX,MY) && MY>=597 && MY<=665;
        const bool Quiz=G.smartPage==3;
        if(Press(EKeys::BackSpace) || (Click && MX>=178 && MX<=439)) G.meterAction(-1);
        else if(Quiz && (Press(EKeys::Two) || (Click && MX>=915 && MX<=1262))) G.meterAction(2);
        else if(Quiz?(Press(EKeys::One) || (Click && MX>=549 && MX<=899)):
            (Press(EKeys::E) || Press(EKeys::Enter) || (Click && MX>=714 && MX<=1262))) G.meterAction(1);
        NoticeTime=0.f;
        return;
    }
    if(G.acView())
    {
        Inspect=false;
        NoticeTime=0.f;
        G.tick(Dt);
        G.operateAC(Dt,solarrun::ReadAC(PC,WorkView));
        return;
    }
    if(G.editing) { Design(PC,Dt); return; }
    if(G.stage==Stage::Order)
    {
        if(Press(EKeys::Home)) SetFunds(minBudget);
        if(Press(EKeys::End)) SetFunds(baseBudget);
        if(Press(EKeys::Right) || Press(EKeys::Left)) SetFunds(G.budgetCents+(Press(EKeys::Right)?5000:-5000));
        if(Press(EKeys::BackSpace)) { G.reviseOrder(); NoticeTime=0.f; }
        else if(Press(EKeys::Enter))
        {
            if(!G.approveOrder()) Message(TEXT("Bestellung prüfen. Rücktaste führt zum Plan."));
            else {NoticeTime=0.f; Arrival=1;}
        }
        return;
    }
    if(Arrival)
    {
        float X=0.f,Y=0.f;
        const bool Hit=Press(EKeys::LeftMouseButton) && solarrun::Pointer(PC,X,Y);
        if(Arrival==1 && (Press(EKeys::X) || (Hit && solarjourney::skip.hit(X,Y))))
        {
            if(G.skipInstallation())
            {
                Arrival=0;
                ClearFreight();
                SettleInstallation();
                if(G.finished()) StartInstalled(); // Parks still settle one month at a time.
            }
            return;
        }
        const auto Proceed=Arrival==1?solarjourney::install:solarjourney::truck;
        if(Press(EKeys::M)||Press(EKeys::Enter)||(Hit && Proceed.hit(X,Y))) Arrival=Arrival==1?2:0;
        return;
    }
    if(G.delivering())
    {
        InspectFreight(PC,Dt);
        if(G.delivering()) G.tick(Dt);
        if(!G.delivering())
        {
            ClearFreight();
            Focus();
            Rebuild();
        }
        return;
    }
    if(G.cablePending())
    {
        G.tick(Dt);
        float MX=0.f,MY=0.f;
        const bool Click=Press(EKeys::LeftMouseButton) && solarrun::Pointer(PC,MX,MY);
        if(G.bench.phase==CableBench::Tools)
        {
            const FKey Dies[]={EKeys::One,EKeys::Two,EKeys::Three};
            constexpr int Sizes[]={4,6,10};
            for(int I=0;I<3;++I)
                if(Press(Dies[I]) || (Click && solarfront::cableDie(I).hit(MX,MY)))
                {
                    G.bench.choose(Sizes[I]);
                    return;
                }
        }
        const bool Confirm=Press(EKeys::E) || (Click && solarfront::cableAction.hit(MX,MY));
        if(!Confirm && !Held(EKeys::E) && !Held(EKeys::LeftMouseButton))
        {
            G.bench.pressure=0.;
            return;
        }
        G.use(true,Dt,Confirm);
        if(!G.cablePending())
        {
            Message(G.branchView()?TEXT("Kabel fertig   ·   Jetzt zum Y-Paar am Modul"):
                TEXT("Kabel fertig   ·   Jetzt zum Gerät führen"));
            Inspect=false;
            Focus();
        }
        return;
    }
    if(G.placingRoofHook())
    {
        const int Jobs=G.movingHooks;
        G.tick(Dt);
        if(Jobs>1 && !G.placingRoofHook())
            Message(*FString::Printf(TEXT("Team   ·   %d Arbeitsschritte erledigt"),Jobs));
        return;
    }
    const bool Finishing=G.crewLeft>0.;
    if(Finishing)
    {
        G.tick(Dt);
        if(!G.advanceCrewMotion(Dt)) return;
    }
    const bool FinishPanels=G.canFinishPanels();
    const bool CrewRequested=Finishing || (G.batchable() && Press(EKeys::X));
    // Let the hook reach the frame before switching to the other side of it.
    // The crew lifts the panel as one piece before the alignment controls open.
    if(!(FinishPanels && CrewRequested) && G.cfg.balcony() && ((G.rigging() && G.placement>.10) ||
       (G.step==Step::Carry && CarryAge<BalconyCarrySeconds) || (G.step==Step::Align && DropAge<BalconyAlignSeconds)))
    {
        G.tick(Dt);
        return;
    }
    if(CrewRequested)
    {
        const bool HookBatch=G.rigging() && !G.rig.finished() && G.rig.active().type==solar::Part::RoofHook;
        const bool ShowMotion=Finishing || G.firstCrewShot();
        if(!Finishing && ShowMotion && G.beginCrewMotion())
        {
            Inspect=false;
            NoticeTime=0.f;
            return;
        }
        const int Jobs=G.crew();
        if(Jobs && HookBatch && ShowMotion) { G.movingHooks=Jobs; G.placement=1.; }
        if(Jobs)
        {
            Inspect=false;
            Focus();
            if((FinishPanels || G.linkView()) && !G.arrayShown)
            {
                G.arrayShown=true;
                ArrayReveal=1.60;
                NoticeTime=0.f;
                if(Tour) UE_LOG(LogTemp,Display,TEXT("SolarReveal panels=%d after=%s"),G.cfg.count,
                    FinishPanels?TEXT("mount"):TEXT("wiring"));
            }
            else if(HookBatch) NoticeTime=0.f;
            else Message(*FString::Printf(TEXT("Team   ·   %d Arbeitsschritte erledigt"),Jobs));
        }
        return;
    }
    if(G.freePlay && Press(EKeys::B) && !G.phone)
    {
        Inspect=false;
        G.beginLayout();
        if(G.editing) return;
        Message(G.paid && !G.finished()?TEXT("Der bezahlte Plan gilt bis zum Abschluss."):
            TEXT("Planung nach dem Aufstieg oder Ablegen öffnen."));
    }
    if(G.finished() && Press(EKeys::Enter)) { ResetMenu(NextJob()); return; }
    if(G.live() && (Press(EKeys::Tab) || Press(EKeys::M)))
    {
        G.phone=!G.phone;
        ReviewPage=Report::Score;
        G.review.compare=false;
        Inspect=!G.phone && G.finished();
        Orbit=0.;
    }
    if(G.finished())
    {
        auto& Clock=G.review;
        if(Press(EKeys::T))
        {
            Clock.compare=!Clock.compare;
            ReviewPage=Report::Score;
            G.phone=true;
            Inspect=false;
        }
        const int Move=int(Press(EKeys::L))-int(Press(EKeys::J));
        if(Move) Clock.scrub(Move*(Held(EKeys::LeftShift)?4:1));
        if(Press(EKeys::K)) Clock.play();
        if(Press(EKeys::N)) Clock.rate=(Clock.rate+1)%solar::Review::rateCount;
        if(Press(EKeys::I)) Clock.mark(true);
        if(Press(EKeys::O)) Clock.mark(false);
        if(Press(EKeys::H)) Clock.start=Clock.end=0;
        if(Press(EKeys::PageUp)) Clock.month=(Clock.month+1)%12;
        if(Press(EKeys::PageDown)) Clock.month=(Clock.month+11)%12;
    }
    if(G.linkView())
    {
        Inspect=false;
        InFocus=true;
        const bool Inserting=G.plugging();
        G.tick(Dt);
        if(Inserting)
        {
            if(!G.plugging()) Message(G.linkView()?TEXT("Stecker eingerastet"):TEXT("Alle Stecker eingerastet"));
            return;
        }
        const int Pick=Press(EKeys::One)?0:Press(EKeys::Two)?1:Press(EKeys::Three)?2:Press(EKeys::Four)?3:-1;
        if(Pick>=0 && G.chooseLead(Pick)) Focus();
        float MX=0.f,MY=0.f;
        const bool Click=Press(EKeys::LeftMouseButton) && !Held(EKeys::RightMouseButton) && solarrun::Pointer(PC,MX,MY);
        const bool AtButton=Click && solarfront::linkAction.hit(MX,MY);
        bool AtSocket=false;
        int PickedPole=0;
        const int Lead=G.socketLead();
        if(Click && !AtButton && Lead>=0)
        {
            int32 W=0,H=0;
            PC->GetViewportSize(W,H);
            const double Scale=FMath::Min(W/1440.,H/810.);
            FVector2D Pixel;
            // Find the closest physical contact before testing availability.
            // A click on a seated plug must not jump to its open neighbour.
            if(G.branchView()){
                const int Port=G.leadPort(Lead);
                const auto Pair=solar::routing::branchPair(G.cfg,Port);
                double Best=19.*Scale;
                int Selected=-1;
                for(int I=0;I<G.cfg.count;++I){
                    if(G.leadPort(I)!=Port)continue;
                    for(int Pole:{-1,1})for(double Reach:{-2.,0.,1.4,2.7,Pair.travel,Pair.travel+2.7}){
                        const bool Seated=G.linked(I) || (I==Lead && G.branchPole==Pole);
                        if(Reach>(Seated?2.7:I==Lead?Pair.travel+2.7:0.))continue;
                        const auto Tip=Pair.inlet(G.cfg.lines[I].port,Pole,Reach);
                        if(!PC->ProjectWorldLocationToScreen(solarrun::WorldPoint(Tip),Pixel))continue;
                        const double Dist=std::hypot((MX-720.)*Scale+W*.5-Pixel.X,(MY-405.)*Scale+H*.5-Pixel.Y);
                        if(Dist<Best){ Best=Dist; Selected=I; PickedPole=Pole; }
                    }
                }
                AtSocket=G.canMateBranch(Selected,PickedPole) && G.chooseLead(Selected);
            }
            else if(solar::routing::solix(G.cfg)){
                const auto Pair=solar::routing::solixPort(G.cfg,Lead);
                for(int Pole:{-1,1})for(double Reach:{0.,2.8,5.6}){
                    const auto Tip=Pair.seat(G.cfg,Pole,Reach);
                    if(PC->ProjectWorldLocationToScreen(solarrun::WorldPoint(Tip),Pixel))
                        AtSocket|=std::hypot((MX-720.)*Scale+W*.5-Pixel.X,(MY-405.)*Scale+H*.5-Pixel.Y)<41.*Scale;
                }
            }else if(G.cfg.microPV()){
                const auto Jack=solar::routing::hmsTail(G.cfg,G.cfg.lines[Lead].port);
                for(int Pole:{-1,1})for(double Reach:{0.,3.4,6.6})
                    if(PC->ProjectWorldLocationToScreen(solarrun::WorldPoint(Jack.at(G.cfg,Pole,Reach)),Pixel))
                        AtSocket|=std::hypot((MX-720.)*Scale+W*.5-Pixel.X,(MY-405.)*Scale+H*.5-Pixel.Y)<41.*Scale;
            }else for(double Height:{0.,5.,10.,15.})
                if(PC->ProjectWorldLocationToScreen(solarrun::WorldPoint(G.socketAt(Lead,Height)),Pixel))
                    AtSocket|=std::hypot((MX-720.)*Scale+W*.5-Pixel.X,(MY-405.)*Scale+H*.5-Pixel.Y)<44.*Scale;
        }
        if((!Click && Press(EKeys::E)) || AtButton || AtSocket)
        {
            NoticeTime=0.f;
            const int Seated=G.links;
            G.use(true,Dt,true,PickedPole);
            // One Y pair by hand is enough. The crew has seated the others.
            if(G.links>Seated+1) Message(TEXT("Y-Paar sitzt   ·   Die übrigen Abzweige steckt das Team"));
        }
        else if(Click) Message(G.branchView() && G.branchPole?
            (G.branchPole>0?TEXT("Am selben Modul fehlt noch Minus (−)"):TEXT("Am selben Modul fehlt noch Plus (+)")):
            TEXT("Den markierten Eingang wählen"));
        return;
    }
    G.tick(Dt);
    if(G.phone)
    {
        if(G.step==Step::Monitor && G.fault!=Fault::Offline && Press(EKeys::C) && G.cfg.storage()>0.)
        {
            G.meter.policy=static_cast<Policy>((int(G.meter.policy)+1)%3);
        }
        const int Pick=Press(EKeys::One) ? 1 : Press(EKeys::Two) ? 2 : Press(EKeys::Three) ? 3 : 0;
        if(!Pick || G.finished()) return;
        if(G.step==Step::Monitor)
        {
            if(!G.cfg.park() && G.fault==Fault::Shade && Pick==G.requiredReply())
            {
                NoticeTime=0.f;
                ShadeResult.show(G.cfg,G.meter);
                return;
            }
            if(G.reply(Pick)==Result::Wrong)
            {
                Message(TEXT("Das passt nicht zur Meldung. Noch einmal versuchen.  -5"));
                return;
            }
        }
        SettleInstallation();
        return;
    }
    float DX=0.f,DY=0.f;
    PC->GetInputMouseDelta(DX,DY);
    if(Press(EKeys::SpaceBar) && G.step==Step::Assembly && !G.holdingStone && G.placement<=0.
       && !G.rig.finished() && G.rig.active().type<=Part::Arm && G.distance()<=G.range())
    {
        RackLens=!RackLens;
        Inspect=false;
        if(RackLens) Focus();
    }
    if(Press(EKeys::SpaceBar) && G.fastening() && G.distance()<=G.range() && G.wallTravel<=0.)
    {
        G.detail=!G.detail;
        Inspect=false;
        G.torque=0.;
        Focus();
    }
    if(G.detail)
    {
        // Orbit about the fastener and keep the eye on the working side.
        // No camera gesture can walk the player off the assembly or change torque.
        const int Turn=int(Held(EKeys::Right))-int(Held(EKeys::Left));
        JointPan=FMath::Clamp(JointPan+.16*DX+Dt*44.*Turn,-34.,34.);
        JointTilt=FMath::Clamp(JointTilt-.12*DY+Dt*34.*(int(Held(EKeys::Up))-int(Held(EKeys::Down))),-14.,14.);
        const int Scroll=int(Press(EKeys::MouseScrollDown))-int(Press(EKeys::MouseScrollUp));
        JointLensGoal=FMath::Clamp(JointLensGoal*std::pow(1.115,Scroll),.79,1.16);
        if(Press(EKeys::F)) { JointPan=JointTilt=0.; JointLensGoal=1.; }
        JointLens=FMath::Lerp(JointLens,JointLensGoal,1.-std::exp(-Dt*17.));
    }
    if(G.step==Step::Ladder && G.ladderSet)
    {
        // Show the entire extension and secured landing before handing
        // control back to the first-person climb. A held key cannot skip it.
        InFocus=true;
        if(DropAge>=1.26 && (Press(EKeys::E) || Press(EKeys::LeftMouseButton)))
        {
            G.use(true,Dt,true);
            Heading=0.; Elevation=15.; Bob=0.;
            ViewOrigin=Eye; ViewRotation=Look; ViewFade=0.f;
        }
        return;
    }
    if(Press(EKeys::V) && !G.carrying() && !G.detail && !G.mountView() && G.step!=Step::Climb)
    {
        ViewOrigin=Eye; ViewRotation=Look; ViewFade=0.f;
        Inspect=!Inspect;
        G.torque=0.;
        Orbit=InspectPitch=0.; InspectZoom=1.;
    }
    if(Inspect)
    {
        Orbit=FMath::Clamp(Orbit+DX*.25+Dt*59.*(int(Held(EKeys::D))-int(Held(EKeys::A))),-67.,67.);
        InspectPitch=FMath::Clamp(InspectPitch-DY*.2+Dt*42.*(int(Held(EKeys::Up))-int(Held(EKeys::Down))),-10.,48.);
        const int Steps=int(Press(EKeys::MouseScrollDown))-int(Press(EKeys::MouseScrollUp));
        InspectZoom=FMath::Clamp(InspectZoom*std::pow(1.13,Steps),.64,1.52);
        if(Press(EKeys::F))
        {
            ViewOrigin=Eye; ViewRotation=Look; ViewFade=0.f;
            Orbit=InspectPitch=0.; InspectZoom=1.;
        }
        return;
    }
    const bool Aligning=G.step==Step::Align;
    const bool TeamLift=G.cfg.balcony() && (G.step==Step::Receive || G.step==Step::Carry);
    if(!Aligning && !TeamLift && !G.detail && !G.mountView())
    {
        Heading=FRotator::NormalizeAxis(Heading+DX*.155+Dt*92.*(int(Held(EKeys::Right))-int(Held(EKeys::Left))));
        Elevation=FMath::Clamp(Elevation-DY*.155+Dt*67.*(int(Held(EKeys::Up))-int(Held(EKeys::Down))),-86.,84.);
    }
    if(G.step==Step::Climb)
    {
        const double Direction=double(Held(EKeys::W))-double(Held(EKeys::S));
        G.climb(Direction*Dt*3.1);
        if(G.step!=Step::Climb) Focus();
        return;
    }
    if(Aligning)
    {
        const double Rate=Held(EKeys::LeftShift) ? 4. : 17.;
        G.adjust((int(Held(EKeys::Up))-int(Held(EKeys::Down)))*Rate*Dt,
                 (int(Held(EKeys::Right))-int(Held(EKeys::Left)))*Rate*Dt*(G.cfg.balcony()?-1.:1.),
                 (int(Held(EKeys::R))-int(Held(EKeys::Q)))*Rate*.57*Dt);
        if(G.guide && Press(EKeys::G)) G.adjust(-G.shiftU,-G.shiftV,-G.skew);
    }
    else if(!TeamLift)
    {
        const double F=double(Held(EKeys::W))-double(Held(EKeys::S));
        const double R=double(Held(EKeys::D))-double(Held(EKeys::A));
        const double S=std::sin(Heading*rad), C=std::cos(Heading*rad);
        const double Speed=G.carrying() ? 128. : Held(EKeys::LeftShift) ? 311. : 214.;
        const double Length=Dt*Speed/std::max(1.,std::sqrt(F*F+R*R));
        const auto From=G.feet;
        const bool Approach=G.holdingLadder && F>0. && R==0. &&
            (G.target()-G.eye()).dot({C,S,0.})>0.;
        if(!Approach || G.distance()>148.)
            G.walk({(C*F-S*R)*Length,(S*F+C*R)*Length,0.});
        if(Approach && FMath::Abs(DX)<.01f && FMath::Abs(DY)<.01f)
        {
            // Walking straight after pickup keeps the landing spot in sight.
            const auto Angle=solarrun::WorldPoint(G.target()-G.eye()).Rotation();
            if(FMath::Abs(FMath::FindDeltaAngleDegrees(Heading,Angle.Yaw))<12.) Elevation=Angle.Pitch;
        }
        const double Walked=(G.feet-From).size();
        WalkPhase+=Walked*.048;
        const double EyeTarget=Walked>0.?solarmotion::eyeRise(WalkPhase,G.carrying()):0.;
        Bob=FMath::Lerp(Bob,EyeTarget,1.-std::exp(-Dt*27.));
        if(Press(EKeys::Q)) G.tool();
        if(Press(EKeys::F) && !G.detail)
        {
            ViewOrigin=Eye; ViewRotation=Look;
            Focus();
            if(!G.carrying() && !G.mountView() && !G.live() &&
               (std::abs(FMath::FindDeltaAngleDegrees(Look.Yaw,Heading))>7. || std::abs(Look.Pitch-Elevation)>7.))
                ViewFade=0.f;
        }
    }
    const FVector Forward=FRotator(Elevation,Heading,0.).Vector();
    InFocus=G.detail || G.mountView() || (TeamLift && G.distance()<=G.range()) || G.onTarget({Forward.X,Forward.Y,Forward.Z});
    const bool OrbitDrag=(Aligning || TeamLift || G.mountView()) && Held(EKeys::RightMouseButton);
    const bool Fresh=Press(EKeys::E) || (!OrbitDrag && Press(EKeys::LeftMouseButton));
    const bool Active=Held(EKeys::E) || (!OrbitDrag && Held(EKeys::LeftMouseButton));
    if(G.holdingLadder && PickupAge<.54) return;
    if(!Active && !Fresh) { G.torque=0.; return; }
    if(G.live()) return;
    auto Feedback=G.use(InFocus,Dt,Fresh);
    if(!Fresh) return;
    // One press is enough. E or the click walks to the mark by the normal
    // walking rules, turns the view onto it and then acts, so nobody has to
    // walk up and hunt for the frame.
    if(Feedback==Result::OutOfReach && !G.detail && !G.mountView() && !TeamLift)
    {
        for(int Pace=0;Pace<600 && G.distance()>G.range()*.92;++Pace)
        {
            const auto Gap=G.target()-G.eye();
            const double Flat=std::sqrt(Gap.x*Gap.x+Gap.y*Gap.y);
            if(Flat<1.) break;
            const auto Before=G.feet;
            G.walk({Gap.x/Flat*6.,Gap.y/Flat*6.,0.});
            if((G.feet-Before).size()<.01) break;
        }
        if(G.distance()>G.range()) solar::approachRoofClamp(G);
        if(G.distance()<=G.range())
        {
            ViewOrigin=Eye; ViewRotation=Look;
            Focus();
            const FVector Ahead=FRotator(Elevation,Heading,0.).Vector();
            InFocus=G.onTarget({Ahead.X,Ahead.Y,Ahead.Z});
            if(InFocus) Feedback=G.use(true,Dt,true);
        }
    }
    // The same press settles the module on its marks during alignment.
    if(Feedback==Result::Adjust && G.step==Step::Align)
    {
        G.adjust(-G.shiftU,-G.shiftV,-G.skew);
        Feedback=G.use(InFocus,Dt,true);
    }
    if(Feedback==Result::OutOfReach)
        Message(G.distance()>G.range() ? TEXT("Näher an die Markierung gehen.") : TEXT("Auf den Punkt zielen. F richtet den Blick aus."));
    else if(Feedback==Result::Adjust) Message(TEXT("Versatz und Winkel in den grünen Bereich bringen."));
    else if(Feedback==Result::NeedDriver) Message(G.step==Step::WallAnchor?
        TEXT("Q   Bohrer und Werkzeug für den Wandanker nehmen."):
        G.fastTool?TEXT("Q   Impulsschrauber nehmen."):G.poweredBit()?TEXT("Q   Akkuschrauber nehmen."):TEXT("Q   Ratsche nehmen."));
    else if(Feedback==Result::Ok)
    {
        NoticeTime=0.f;
        if(G.step==Step::Ladder)
        {
            ViewOrigin=Eye; ViewRotation=Look;
            if(!G.holdingLadder && !G.ladderSet) ViewFade=0.f;
            else ViewFade=1.f;
            Focus();
        }
        if(G.step==Step::Climb) { Heading=0.; Elevation=15.; Bob=0.; }
        if(G.step==Step::Align || G.step==Step::Carry || G.holdingStone) Focus();
    }
}

void ASolarPawn::UpdateInstallView(APlayerController* PC)
{
    // Sample after gameplay so a click uses exactly the shot the player saw.
    // Never carry a mouse delta across a cut, a pause or the AC grip drag.
    const auto Next=solar::InstallView::select(Session,Inspect || ArrayReveal>0.);
    if(Next!=WorkView.mode) { WorkView.enter(Next); return; }
    if(Paused || Next==solar::InstallView::Mode::Off || (Session.acView() && Session.ac.dragging))
    {
        WorkView.dragging=false;
        return;
    }
    auto Press=[&](FKey Key){ return PC->WasInputKeyJustPressed(Key); };
    float DX=0.f,DY=0.f;
    if(WorkView.orbiting() && PC->IsInputKeyDown(EKeys::RightMouseButton))
    {
        if(PC->bShowMouseCursor)
        {
            float X=0.f,Y=0.f;
            const bool Valid=solarrun::Pointer(PC,X,Y);
            if(Valid && WorkView.dragging && !Press(EKeys::RightMouseButton))
            {
                DX=float(X-WorkView.pointerX);
                DY=float(Y-WorkView.pointerY);
            }
            WorkView.pointerX=X;
            WorkView.pointerY=Y;
            WorkView.dragging=Valid;
        }
        else
        {
            PC->GetInputMouseDelta(DX,DY);
            DY=-DY;
        }
    }
    else WorkView.dragging=false;
    const int Steps=int(Press(EKeys::MouseScrollDown))-int(Press(EKeys::MouseScrollUp));
    WorkView.adjust(DX,DY,Steps,Press(EKeys::F));
}

#include "SolarFirstInput.inl"

void ASolarPawn::Tick(float DeltaSeconds)
{
    static const bool MeasureArchive=FParse::Param(FCommandLine::Get(),TEXT("SolarPerf"));
    const double TickBegan=MeasureArchive?FPlatformTime::Seconds():0.;
    if(MeasureArchive && bArchiveRebuilt)
        UE_LOG(LogTemp,Display,TEXT("SolarPerf archive frameMs=%.3f"),(TickBegan-ArchiveFrameStart)*1000.);
    bArchiveRebuilt=false;
    ON_SCOPE_EXIT
    {
        if(MeasureArchive && bArchiveRebuilt)
        {
            ArchiveFrameStart=TickBegan;
            UE_LOG(LogTemp,Display,TEXT("SolarPerf archive tickMs=%.3f"),(FPlatformTime::Seconds()-TickBegan)*1000.);
        }
    };
    Super::Tick(DeltaSeconds);
    ParameterHold.beginFrame();
    KeyHold.beginFrame();
    ON_SCOPE_EXIT { if(AppView==8 || AppView==9 || LabCovered.IsValid()) LabBackdrop(Cast<APlayerController>(GetController())); };
    if(CaptureIndex>=0) { TickCapture(); return; }
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC || !Yard || !Surroundings || !Installed || !Moving || !Tool || !Lift || !DetailView) return;
    // Sample completed actions once, including early exits via settings and radio.
    const auto BeforeAudio=SoundFrame();
    ON_SCOPE_EXIT { DispatchFeedback(BeforeAudio); };
    if(!Configured)
    {
        PC->bShowMouseCursor=false;
        PC->SetInputMode(FInputModeGameOnly());
#if !UE_BUILD_SHIPPING
        // UE's stock debug screenshot competes with F9 and Shift+F9 for
        // loading a save. Only disable that exact binding for this player.
        if(PC->PlayerInput)
        {
            for(auto& Bind:PC->PlayerInput->DebugExecBindings)
            {
                if(Bind.Key==EKeys::F9 && Bind.Command.Equals(TEXT("shot showui"),ESearchCase::CaseSensitive) &&
                   !Bind.Control && !Bind.Shift && !Bind.Alt && !Bind.Cmd &&
                   !Bind.bIgnoreCtrl && !Bind.bIgnoreShift && !Bind.bIgnoreAlt && !Bind.bIgnoreCmd)
                    Bind.bDisabled=true; // Transient, never written to the player's Input.ini.
            }
        }
#endif
        Configured=true;
    }
    if(solarlibrary::studio::active(*this))
    {
        float StudioX=0.f,StudioY=0.f;
        const bool HasPoint=solarrun::Pointer(PC,StudioX,StudioY);
        solarlibrary::studio::input(*this,*PC,HasPoint,StudioX,StudioY,DeltaSeconds);
        RadioQueue();
        return;
    }
    if(MaterialsOpen) { MaterialsInput(PC); return; }
    if((!SettingsOpen || (solar::contract::editor.visible && (!FirstGuide.open() ||
         FirstGuide.page==solarintro::Page::Tariff))) && !Tour.IsValid() && FirstInput(PC)) { RadioQueue(); return; }
    if(SettingsInput(PC))
    {
        StartupRequest=0;
        RadioQueue();
        if(Tour) TickTour(PC);
        return;
    }
    const double Dt=FMath::Clamp(double(DeltaSeconds),0.,.1);
    if(!Paused) ViewFade=FMath::Min(1.f,ViewFade+float(Dt*2.7));
    Phase+=Dt;
    NoticeTime=FMath::Max(0.f,NoticeTime-DeltaSeconds);
    if(!Paused) { PickupAge+=Dt; DropAge+=Dt; }
    const auto BeforeView=Look;
    const auto StepBefore=Session.step;
    const int PanelBefore=Session.index;
    const bool BenchBefore=Session.cablePending();
    const auto FastenerBefore=Session.fastener, LinksBefore=Session.links, LeadBefore=Session.lead;
    const int BranchPoleBefore=Session.branchPole;
    const auto GroupsBefore=Session.farm.groups, PieceBefore=Session.rig.cursor;
    const int CabinetsBefore=Session.farm.cabinets, ContainersBefore=Session.farm.containers;
    const bool DetailBefore=Session.detail, EditingBefore=Session.editing;
    const bool HoldingBefore=Session.holdingStone;
    const bool HadLadder=Session.holdingLadder,WasSet=Session.ladderSet;
    const double TravelBefore=Session.wallTravel;
    const bool LandingBefore=Session.placement>0.;
    const bool CrewBefore=Session.crewLeft>0.;
    const bool BalconyLanding=Session.cfg.balcony() && Session.rigging() && Session.placement>.10;
    if(CityChoice>=0) CityInput(PC);
    else if(StartTime.open) StartTimeInput(PC);
    else if(AppView==8) TestBenchInput(PC,Dt);
    else if(AppView==9) ArchiveInput(PC);
    else if(UpdateRadio(PC)) return;
#if PLATFORM_WINDOWS && UE_BUILD_DEVELOPMENT && !UE_BUILD_SHIPPING
    else if(!NextJobPrompt && SiteInput(PC)) return;
#endif
    else if(Session.step==solar::Step::Select) Config(PC);
    else Play(PC,Session.delivering()?FMath::Max(0.,double(DeltaSeconds)):Dt);
    UpdateInstallView(PC);
    if(Session.cfg.balcony() && Session.stage==solar::Stage::Work && !Session.editing && !Inspect &&
       !Session.detail && (Session.balconyPrep() || Session.step==solar::Step::Clamp))
    {
        if(Session.placement>.10)
        {
            if(!BalconyLanding) { ViewOrigin=Eye; ViewRotation=Look; ViewFade=1.f; }
        }
        else if(BalconyLanding || Session.rig.cursor!=PieceBefore || Session.step!=StepBefore ||
                Session.fastener!=FastenerBefore || EditingBefore)
        {
            // Pan to the second fixing. Cut when moving from the panel back
            // to the rail, since a straight camera path would cross the glass.
            const bool Pan=!DetailBefore && !EditingBefore && Session.rigging() &&
                FMath::Abs(Eye.X-Session.eye().x)<12. && FMath::Abs(Eye.Y-Session.eye().y)<12.;
            ViewOrigin=Eye; ViewRotation=Look; ViewFade=Pan?0.f:1.f;
            Focus();
            InFocus=Session.distance()<=Session.range();
        }
    }
    if((Session.step==solar::Step::Carry && StepBefore!=Session.step) || (Session.holdingStone && !HoldingBefore) ||
       (Session.holdingLadder && !HadLadder))
    {
        PickupLook=BeforeView;
        PickupAge=0.;
    }
    if((Session.step==solar::Step::Align && StepBefore==solar::Step::Carry) || (Session.ladderSet && !WasSet))
    {
        DropStart=Moving->GetActorTransform();
        DropAge=0.;
    }
    if(Session.step==solar::Step::Carry && StepBefore!=Session.step) CarryAge=0.;
    else if(!Paused || !Session.cfg.balcony()) CarryAge+=Dt;
    const bool ShowCursor=Paused || Session.editing || Session.meterPending() || Session.cablePending() || Session.linkView() ||
        Session.acView() || Session.stage==solar::Stage::Order || Session.delivering() ||
        Session.step==solar::Step::Select || Arrival || Session.finished() || Session.phone;
    if(Session.editing && !EditingBefore)
    {
        PlanCapacity.count=0;
        Plan2D=false;
        FramePlan(Session.selected==Session.cfg.count?Session.cfg.unitAnchor().face:solar::Face::Auto);
    }
    if(EditorCursor!=ShowCursor)
    {
        EditorCursor=ShowCursor;
        PC->bShowMouseCursor=EditorCursor;
        if(EditorCursor)
        {
            FInputModeGameAndUI Mode;
            Mode.SetHideCursorDuringCapture(false);
            PC->SetInputMode(Mode);
        }
        else PC->SetInputMode(FInputModeGameOnly());
    }
    if(Session.holdingStone!=HoldingBefore || (!Session.holdingStone && !Session.editing &&
       (PanelBefore!=Session.index || EditingBefore) && Session.index>=0 && Session.index<Session.cfg.count))
    {
        if(Session.cfg.roof() && (PanelBefore!=Session.index || EditingBefore)) Lift->Carriage(Session.cfg,Session.index);
        if(Session.holdingStone) Moving->LooseStone();
        else Moving->MobilePanel(Session.cfg,Session.index);
    }
    if(Session.detail!=DetailBefore)
    {
        JointAge=0.f; ViewFade=1.f;
        JointPan=JointTilt=0.; JointLens=JointLensGoal=1.;
        if(Session.detail) DetailView->CloseUp(Session);
    }
    else if(!Paused) JointAge=FMath::Min(1.f,JointAge+float(Dt));
    // Keep the eye on this side of the glass, rail or parapet. Tighten only the
    // field of view, and leave the walking rig in full control of the player.
    if(!Paused)
    {
        const auto& R=Session.rig;
        const bool Setting=Session.rigging() && Session.placement>0. && R.cursor>0;
        const bool Waiting=Session.step==solar::Step::Assembly && !R.finished() && R.active().type<=solar::Part::Arm;
        float Desired=87.f;
        if(Inspect || Session.detail || Session.editing || (!Setting && !Waiting)) RackLens=false;
        else
        {
            const auto& PartNow=Setting?R.pieces[R.cursor-1]:R.active();
            const auto Origin=Setting && Session.cfg.balcony()?Eye:solarrun::WorldPoint(Session.eye());
            const auto Offset=solarrun::WorldPoint(PartNow.point(Session.working(PartNow.panel)))-Origin;
            const double D=Offset.Size();
            const double Sight=FVector::DotProduct(FRotator(Elevation,Heading,0.).Vector(),Offset.GetSafeNormal());
            if(Sight<.92 || D>310.) RackLens=false;
            if((RackLens || Setting) && Sight>.92)
            {
                const bool Long=PartNow.type==solar::Part::Rail || PartNow.type==solar::Part::Carrier;
                const double Width=Long?(PartNow.partner>=0?267.:164.):PartNow.type==solar::Part::Arm?140.:90.;
                const double F=FMath::RadiansToDegrees(2.*std::atan2(Width*.5,std::max(30.,D)));
                const double Weight=solartruck::Blend(.92,.995,Sight)*(Setting?solartruck::Blend(.0,.21,Session.placement):1.);
                Desired=float(FMath::Lerp(87.,FMath::Clamp(F,RackLens?28.:39.,76.),Weight));
            }
        }
        if(Session.placingRoofHook()) Desired=45.f;
        if(Setting && Session.placement<.21) RackLens=false;
        RackFov=FMath::Lerp(RackFov,Desired,float(1.-std::exp(-Dt*11.)));
    }
    if((Session.linkView() && (Session.links!=LinksBefore || Session.lead!=LeadBefore)) ||
        Session.cablePending()!=BenchBefore) Life.layoutDirty=true;
    // AcceptArchive already built this installation. The values captured
    // before input belong to a different household, even for Finish -> Finish.
    if(!bArchiveRebuilt && Session.stage!=solar::Stage::Order && Session.step!=solar::Step::Select && StepBefore!=solar::Step::Select &&
       (Session.step!=StepBefore || Session.cablePending()!=BenchBefore || Session.fastener!=FastenerBefore || Session.links!=LinksBefore ||
        Session.lead!=LeadBefore || Session.branchPole!=BranchPoleBefore || Session.editing!=EditingBefore || Session.wallTravel!=TravelBefore ||
        CrewBefore!=(Session.crewLeft>0.) || (LandingBefore && Session.placement<=0.) || Session.holdingLadder!=HadLadder ||
        Session.farm.groups!=GroupsBefore || Session.farm.cabinets!=CabinetsBefore ||
        Session.farm.containers!=ContainersBefore || Session.rig.cursor!=PieceBefore || Session.holdingStone!=HoldingBefore))
        Installed->Installation(Session);
    if(AppView==8) UpdateLab(Dt);
    // F9 completely covers the viewport. Keep a room visible behind it
    // instead of swapping the shell twice and rebuilding precipitation.
    else if(AppView!=9) Animate();
    // Sample after both TimeOfDay and SurfaceWeather. A seek can change the
    // light by over ten stops within a single frame. A one-frame camera cut
    // tells UE to use this frame's metered target, keeping normal EV and bias.
    const bool OutdoorMeter=Session.finished() && !Session.editing && !ShowingUpgrade() &&
        AppView!=8 && AppView!=9 && !(Life.active && AppView==1);
    const bool FastClock=Life.active && Life.running && Life.speeds[Life.rate]>=10800.;
    if(YardMeter.update(Yard->LightLevel(),OutdoorMeter,FastClock) && PC->PlayerCameraManager)
        PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    if(Tour) TickTour(PC);
}

void ASolarPawn::RoomCamera()
{
    using namespace solar;
    using namespace solarrun;
    const auto& B=Session.cfg;
    const auto& Room=Life.room;
    const auto Floor=FloorUp?Face::OG:Face::EG;
    const auto Base=WorldPoint(B.surface({Floor,B.house().front,0.}));
    const bool Zoom=Room.zoom && Room.selected>=0 && Room.selected<Life.items();
    const bool Full=Room.placing() || Room.browsing;
    const double Az=Full?0.:RoomYaw;
    int32 ScreenWidth=0,ScreenHeight=0;
    if(auto* ControllerForRoom=Cast<APlayerController>(GetController()))
        ControllerForRoom->GetViewportSize(ScreenWidth,ScreenHeight);
    const double Aspect=ScreenWidth>0 && ScreenHeight>0?double(ScreenWidth)/ScreenHeight:16./9.;
    double Bearing=180.-Az,Elev=Full?65.:57.+RoomTilt;
    auto Aim=Base+FVector(B.design.centre(),0.,72.);
    double D=B.design.custom?870.:1390.;
    if(Zoom)
    {
        const auto& Device=Life.apps[Room.selected];
        const FVector Axis=WorldPoint(Device.front());
        const auto& Model=Device.model();
        Aim=WorldPoint(Device.base(B))+FVector(0.,0.,Model.height*.5);
        // Inspect from the front and a little to the side. On wall-facing
        // placements prefer a high oblique view from within the apartment.
        Bearing=Axis.Rotation().Yaw+14.-Az;
        Elev=FMath::Clamp(36.+RoomTilt,23.,61.);
        D=FMath::Max(304.,2.05*Model.height+82.)*RoomScale;
        const auto Facing=FRotator(Elev,Bearing,0.).Vector();
        const auto A=Aim-Base;
        auto PassesWall=[&](double Start,double Delta,double Wall,double Top)
        {
            if(std::abs(Delta)<.001) return false;
            const double To=(Wall-Start)/Delta;
            return To>0. && To<D && A.Z+To*Facing.Z<Top+10.;
        };
        if(PassesWall(A.X,Facing.X,B.design.rear(),226.) ||
            PassesWall(A.X,Facing.X,apartment::front,14.) ||
            PassesWall(A.Y,Facing.Y,B.design.half(),44.) ||
            PassesWall(A.Y,Facing.Y,-B.design.half(),44.) ||
            (!B.design.custom && (PassesWall(A.X,Facing.X,apartment::spine,212.) || PassesWall(A.Y,Facing.Y,0.,76.))) ||
            (B.design.custom && std::any_of(B.design.walls.begin(),B.design.walls.end(),[&](const auto& W)
            {
                if(W.floor!=Floor) return false;
                const double Delta=W.alongX?Facing.Y:Facing.X;
                if(std::abs(Delta)<.001) return false;
                const double To=(W.alongX?W.y-A.Y:W.x-A.X)/Delta;
                if(To<=0. || To>=D || A.Z+To*Facing.Z>=92.) return false;
                const double Along=W.alongX?A.X+To*Facing.X:A.Y+To*Facing.Y;
                return Along>=W.start() && Along<=W.end() &&
                    (!W.door || std::abs(Along-W.start()-W.door)>=solar::Partition::opening*.5);
            })))
        {
            const double CentreX=B.design.custom?B.design.centre():A.X>apartment::spine?883.:355.;
            const double CentreY=B.design.custom?0.:A.Y>0.?285.:-285.;
            Bearing=FVector(CentreX-A.X,CentreY-A.Y,0.).Rotation().Yaw-Az*.38;
            Elev=FMath::Max(61.,Elev);
        }
    }
    else
    {
        // Fit the projected floor and rear wall inside the space above the
        // controls. Keep the entire footprint visible while placing a device.
        const auto Facing=FRotator(-Elev,Bearing+180.,0.);
        const auto Back=-Facing.Vector();
        const auto Right=Facing.RotateVector(FVector::RightVector);
        const auto Up=Facing.RotateVector(FVector::UpVector);
        // 65° horizontal FOV at the 1440 × 810 HUD reference. The side
        // panels and bottom orbit bar leave about 720 × 470 usable pixels.
        for(double X:{apartment::front-15.,B.design.rear()+15.})
        for(double Y:{-B.design.half()-15.,B.design.half()+15.})
        for(double Z:{-24.,X>B.design.centre()?228.:45.})
        {
            const auto Corner=Base+FVector(X,Y,Z)-Aim;
            const double Span=FMath::Max(std::abs(Corner.Dot(Right))/.318,std::abs(Corner.Dot(Up))/.207);
            D=FMath::Max(D,Span+Corner.Dot(Back));
        }
        D*=Full?1.:.87*RoomScale;
    }
    // Interpolate around the target, not through the walls. Reset only on
    // floor changes: the two cutaways never exist in the world simultaneously.
    const double Alpha=RoomStorey==int(Floor)?1.-std::exp(-RoomDt*10.8):1.;
    RoomStorey=int(Floor);
    RoomAim=FMath::Lerp(RoomAim,Aim,Alpha);
    RoomBearing=FRotator::NormalizeAxis(RoomBearing+FRotator::NormalizeAxis(Bearing-RoomBearing)*Alpha);
    RoomElevation=FMath::Lerp(RoomElevation,Elev,Alpha);
    RoomDistance=FMath::Lerp(RoomDistance,D,Alpha);
    // Use the current arm and target even during a resize or zoom transition.
    const double MinElevation=apartment::roomMinElevation(Aspect,RoomDistance,RoomAim.Z-Base.Z+24.6,
        B.design.roomDepth,B.design.roomWidth);
    Eye=RoomAim+FRotator(FMath::Max(MinElevation,RoomElevation),RoomBearing,0.).Vector()*RoomDistance;
    Look=(RoomAim-Eye).Rotation();
}

void ASolarPawn::Animate()
{
    using namespace solar;
    using namespace solarrun;
    const auto& G=Session;
    const auto& B=G.cfg;
    const bool AtDevice=G.linkView() || G.cablePending() || G.mountView();
    const auto& Studio=G.houseEdit;
    const bool Reverse=Studio.active && Studio.page>=2 && std::abs(Studio.tools.yaw)>90.;
    if(Reverse!=StudioReverse) { StudioReverse=Reverse; StudioRoomDirty=true; }
    const bool RefreshDesign=Studio.active && Studio.page>=2 && StudioRoomDirty;
    if(RefreshDesign)
    {
        DesignLife.previewHouse(B);
        StudioRoomDirty=false;
    }
    const bool ShowShell=Studio.active && Studio.page==1;
    const bool ShowDesign=Studio.active && Studio.page>=2 && Studio.tools.preview;
    const bool Service=ReplacementSite();
    const auto& Trade=G.upgrade;
    const bool Relocating=Service && Trade.offer.relocated &&
        Trade.phase>=UpgradePhase::Place && Trade.phase<UpgradePhase::Done;
    const auto Floor=ShowDesign?(Studio.floor?Face::OG:Face::EG):
        Life.active && AppView==1?(FloorUp?Face::OG:Face::EG):
        G.editing && !G.landscaping && (G.wiring || G.selected==B.count)?PlanningFace:
        Relocating?Trade.offer.targetFace:ShowingArray() || G.branchView()?Face::Auto:AtDevice || Service?B.unitAnchor().face:Face::Auto;
    const bool SeeRooms=Build::indoor(Floor);
    if(!Life.active || AppView!=1) { RoomStorey=-1; RoomDrag=false; }
    if(!Life.active) {WeatherFX=0; SetYardView(0); LensMix=0.;}
    const bool Outside=Life.active && !SeeRooms && !ShowingUpgrade();
    const bool CarVisible=Outside && AppView!=6 && Life.ev.cfg.enabled;
    Parking->SetActorHiddenInGame(!CarVisible);
    if(!CarVisible) CarStamp=-1;
    else
    {
        const int Display=int(Life.ev.home)+2*int(Life.ev.watts>.01);
        if(CarStamp!=Display)
        {
            Parking->Driveway(B,Life.ev.home,Life.ev.watts>.01);
            CarStamp=Display;
        }
    }
    const auto SkyMode=solar::energy::Irradiance(ActiveWeather());
    const bool Auto=SkyMode==solar::energy::Irradiance::Typical;
    const auto Conditions=solar::render::conditions(Life,B.city,SkyMode);
    const bool Ice=Conditions.hail;
    const float Delta=FMath::Min(.1f,GetWorld()->GetDeltaSeconds());
    LensMix=FMath::FInterpConstantTo(LensMix,WholeHouse?1.:0.,double(Delta),1.22);
    const bool Rapid=Life.running && Life.speeds[Life.rate]>=10800.;
    auto Blend=[&](float Past,float Next,float Speed)
    {
        if(!Outside) return 0.f;
        if(Auto && Rapid) return Next;
        return FMath::FInterpConstantTo(Past,Next,Delta,Speed);
    };
    RainLevel=Blend(RainLevel,Conditions.rain,1.35f);
    CloudLevel=Blend(CloudLevel,Conditions.cloud,1.7f);
    FlakeLevel=Blend(FlakeLevel,Conditions.flakes,1.45f);
    DriftLevel=Blend(DriftLevel,Conditions.cover,.67f);
    const int32 Cover=FMath::RoundToInt(20.f*DriftLevel);
    if(Cover!=LastCover)
    {
        if(Cover) SnowSet->SnowLayer(B,Cover*.05);
        SnowSet->SetActorHiddenInGame(Cover==0);
        LastCover=Cover;
    }
    Yard->TimeOfDay(G,&Life,SeeRooms,ShowingUpgrade(),RainLevel,FlakeLevel,CloudLevel,
        solar::render::morningMist(Life,SkyMode));
    const auto LightSun=Life.active?Life.sun():G.review.sun();
    const auto LightPhase=solarlook::FDayGrade::At(float(LightSun.up),float(LightSun.west));
    const float Sunset=LightPhase.Gold*(1.f-solar::render::Sky(RainLevel,FlakeLevel,CloudLevel).cloud);
    Yard->SurfaceWeather(RainLevel,DriftLevel,FlakeLevel,CloudLevel,Sunset);
    const bool Falling=RainLevel>.01f || FlakeLevel>.01f;
    // Emit only after the active camera has been positioned. A switch of
    // homes, floors or camera presets can move it many metres in one tick.
    ON_SCOPE_EXIT
    {
        if(Falling) Showers->FallingWater(B,Phase,Eye,RainLevel,FlakeLevel,Ice);
        if(Showers->IsHidden()==Falling) Showers->SetActorHiddenInGame(!Falling);
    };
    if(ShowShell && StudioFacadeDirty)
    {
        Yard->Environment(B);
        Surroundings->Additions(G);
        StudioFacadeDirty=false;
    }
    Yard->AnimateRoof(G,UpgradeT);
    if(!SeeRooms) Surroundings->SurfaceWeather(RainLevel,DriftLevel,FlakeLevel,CloudLevel,Sunset);
    if(SeeRooms!=(LastInterior>=0))
    {
        Yard->SeeThrough(SeeRooms);
        Surroundings->SetActorHiddenInGame(SeeRooms);
        Inside->SetActorHiddenInGame(!SeeRooms);
    }
    if(SeeRooms)
    {
        // Preview motion is drawn on the HUD. Only committed changes and
        // actual state transitions invalidate the batched room meshes.
        // One independent bit per electrical slot, followed by the room state.
        static_assert(solar::roomCapacity<=48);
        int64 Stamp=((int64(Floor)<<10)|(int64(G.step)<<4)|(int64(Life.active)<<3)|
            (int64(Life.faulted)<<2)|(int64(Life.outage())<<1)|int64(Life.unmet>1.e-7))<<solar::roomCapacity;
        for(int I=0;I<Life.installed;++I) if(Life.on(I)) Stamp|=int64(1)<<I;
        const auto UnitPosition=Relocating?B.surface({Floor,Trade.offer.targetU,Trade.offer.targetV}):B.unitPos();
        if(LastInterior!=Stamp || (ShowDesign?RefreshDesign:Life.layoutDirty) || (IndoorMachine-UnitPosition).size()>.001)
        {
            if(!ShowDesign) Life.layoutDirty=false;
            if(Relocating)
            {
                // Clear the service space at the quoted destination. The
                // installed system is committed only after commissioning.
                auto Preview=G;
                retrofit::swapPreview(Preview.cfg,Trade.offer);
                Inside->Apartment(Preview,Life,Floor,true);
            }
            else Inside->Apartment(G,ShowDesign?DesignLife:Life,Floor,!ShowDesign && Service);
            LastInterior=Stamp;
            IndoorMachine=UnitPosition;
        }
    }
    else LastInterior=-1;
    Surroundings->Interior(Yard->DuskLevel(),LightPhase.Blue);
    if(G.acView() && CaptureIndex<0)
    {
        if(FreightActor) ClearFreight();
        for(auto* Group:{Moving.Get(),Lift.Get(),Tool.Get(),DetailView.Get(),Installed.Get()})
            Group->SetActorHiddenInGame(true);
        WorkerHands->SetActorHiddenInGame(false);
        const solar::ACFrame Shot(WorkView);
        Eye=WorldPoint(Shot.eye);
        Look=WorldPoint(Shot.forward).Rotation();
        WorkerHands->ACConnection(G);
        SetActorLocationAndRotation(Eye,Look);
        return;
    }
    UpdateFreight();
    Installed->SetActorHiddenInGame(ShowShell || SeeRooms || G.delivering() ||
        (ShowingUpgrade() && UpgradePlan==solar::movePanelScreen));
    if(G.delivering())
    {
        WorkerHands->SetActorHiddenInGame(true);
        if(Arrival) { Eye=FVector(-1680.,-876.,786.); Look=(FVector(400.,0.,230.)-Eye).Rotation(); }
        for(auto* Group:{Moving.Get(),Lift.Get(),Tool.Get(),DetailView.Get()})
            Group->SetActorHiddenInGame(true);
        SetActorLocationAndRotation(Eye,Look);
        return;
    }
    const bool CrewView=G.crewLeft>0. && (G.canFinishPanels() || (G.rigging() && !B.balcony()));
    if(ShowingArray() || CrewView)
    {
        // Project the four true corners of every installed slot. A long row,
        // two roofs and a vertical balcony each get their own framing.
        FBox Bounds(ForceInit);
        for(int I=0;I<B.count;++I)
            for(double U:{-.5,.5}) for(double V:{-.5,.5})
                Bounds+=WorldPoint(B.local(I,U*B.panelHeight(I),V*B.panelWidth(I),0.));
        const FVector Aim=Bounds.GetCenter();
        const double Ease=CrewView?solartruck::Blend(0.,1.,1.-G.crewLeft):solartruck::Blend(.45,1.60,ArrayReveal);
        const double Pitch=B.vertical()?14.:B.tile()?38.:55.;
        Look=FRotator(-Pitch-4.*Ease,-4.+9.*Ease,0.);
        int32 W=0,H=0;
        if(auto* ControllerPC=Cast<APlayerController>(GetController())) ControllerPC->GetViewportSize(W,H);
        const double Aspect=W>0 && H>0?double(W)/H:16./9.;
        const double Tan=std::tan(26.*rad);
        double Distance=165.;
        for(int I=0;I<B.count;++I)
            for(double U:{-.5,.5}) for(double V:{-.5,.5})
            {
                const auto D=Look.UnrotateVector(WorldPoint(B.local(I,U*B.panelHeight(I),V*B.panelWidth(I),0.))-Aim);
                Distance=FMath::Max(Distance,FMath::Max(std::abs(D.Y)/.86,std::abs(D.Z)*Aspect/.72)/Tan-D.X);
            }
        Eye=Aim-Look.Vector()*(Distance*(1.-.10*Ease));
        ArrayFocus=float((Aim-Eye).Size());
        for(auto* Group:{Moving.Get(),Lift.Get(),Tool.Get(),DetailView.Get()})
            Group->SetActorHiddenInGame(true);
        WorkerHands->SetActorHiddenInGame(!CrewView);
        if(CrewView) WorkerHands->Hands(G,Eye,Look,Phase,FTransform::Identity,FTransform::Identity);
        SetActorLocationAndRotation(Eye,Look);
        return;
    }
    const bool Planning=G.editing || G.stage==Stage::Order;
    const bool Select=G.step==Step::Select;
    const bool Panorama=Select || Inspect || G.live();
    // Keep the pivot with the current workpiece, even while the balcony
    // crew is lifting or the player switches PV inputs on another rack.
    FVector WorkAim=FVector::ZeroVector;
    Face WorkFace=Face::Auto;
    solar::V WorkNormal{};
    DetailView->SetActorHiddenInGame(!G.detail);
    if(G.detail)
    {
        const auto Joint=G.currentJoint();
        const FVector Center=DetailView->GetActorLocation()+WorldPoint(Joint.pos);
        const FVector Axis=WorldPoint(Joint.axis);
        const FVector Right=std::abs(Axis.Y)<.92?FVector::RightVector:FVector::UpVector;
        const bool Anchor=G.step==Step::WallAnchor;
        // A powered driver is 21 cm long. Frame the whole wrist rather than
        // just the bit, with the working end a little below the image centre.
        const bool Driver=G.poweredBit() && !Anchor && !B.fence();
        Eye=Center+Axis*(Anchor?44.:Driver?38.:30.)-Right*(Anchor?21.:Driver?47.:26.)
            +FVector::CrossProduct(Axis,Right)*(Driver?13.:9.);
        if(JointPan!=0.) Eye=Center+(Eye-Center).RotateAngleAxis(JointPan,Axis.GetSafeNormal());
        if(JointTilt!=0.) Eye=Center+(Eye-Center).RotateAngleAxis(JointTilt,
            FVector::CrossProduct(Axis,Eye-Center).GetSafeNormal());
        Look=(Center+Axis*(Driver?6.:Anchor?4.:0.)-Eye).Rotation();
    }
    else if(ShowShell || ShowDesign) StudioCamera(ShowDesign,Floor);
    else if(Planning) PlanningCamera();
    else if(ShowingUpgrade()) ASolarSet::UpgradeCamera(*this,Eye,Look);
    else if(Life.active && AppView==7)
    {
        Look=FRotator(-EnvPitch,EnvYaw,0.);
        Eye=FVector(EnvCenter.X,EnvCenter.Y,240.)-Look.Vector()*(11700.*EnvZoom);
    }
    else if(Life.active && AppView==5) ASolarSet::ParkingCamera(B,Eye,Look);
    else if(Life.active && AppView==1)
    {
        RoomCamera();
    }
    else if(G.linkView() || G.cablePending())
    {
        // Frame the terminal rail in the unit's own coordinates, also on
        // reverse roof slopes. Neither the player nor the array is moved.
        const bool Close=G.linkView();
        const int SocketLead=Close?G.socketLead():-1;
        const double RailY=B.separateRacks() && SocketLead>=0?B.stationOffset(B.stationFor(SocketLead)):0.;
        auto Aim=WorldPoint(B.unitAt(-3.,RailY,Close?72.:52.));
        Eye=WorldPoint(B.unitAt(Close?-60.:-117.,RailY+(Close?-12.:-41.),Close?106.:95.));
        if(G.branchView()){
            const auto Pair=solar::routing::branchPair(B,G.leadPort(SocketLead));
            const auto Shot=Pair.view();
            Aim=WorldPoint(WorkView.branchAim(Pair));
            Eye=WorldPoint(Shot.eye);
            WorkNormal=Pair.normal;
            WorkFace=B.panelFace(SocketLead);
        }else if(solar::routing::solix(B) && SocketLead>=0){
            const auto Shot=solar::routing::solixView(B,SocketLead,false,false);
            Aim=WorldPoint(Shot.aim);
            Eye=WorldPoint(Shot.eye);
        }else if(B.microPV() && SocketLead>=0){
            const auto Jack=solar::routing::hmsTail(B,B.lines[SocketLead].port);
            Aim=WorldPoint(Jack.at(B,0,.4));
            Eye=Aim+WorldPoint(B.unitAt(-43.,Jack.sign()*7.,13.))-WorldPoint(B.unitAt(0.,0.,0.));
        }
        if(Close && SocketLead>=0 && !G.branchView())
        {
            WorkFace=B.unitAnchor().face;
            WorkNormal=solar::routing::solix(B)?solar::V{0.,1.,0.}:B.unitAt(-1.,0.,0.)-B.unitPos();
            // Zoom towards the selected port, not the midpoint of the rail.
            const double Mix=FMath::Clamp((1.-WorkView.lens)/.28,0.,1.);
            Aim=FMath::Lerp(Aim,WorldPoint(G.socketAt(SocketLead,3.)),Mix);
        }
        WorkAim=Aim;
        Look=(Aim-Eye).Rotation();
    }
    else if(G.mountView())
    {
        const double Second=(B.paired() || B.dualHMS() || B.luna())?B.stationOffset(1):0.;
        const double Third=B.stationCount()==3?B.stationOffset(2):0.;
        const double Left=std::min({0.,Second,Third}),Right=std::max({0.,Second,Third});
        const double Mid=(Left+Right)*.5,Span=Right-Left;
        const double Extra=FMath::Max(0.,B.lunaHeight()-87.);
        auto Aim=WorldPoint(B.unitAt(0.,Mid,40.+Extra*.5));
        Eye=WorldPoint(B.unitAt(-111.-Span*1.35-Extra,Mid-55.,80.+Span*.44+Extra*.5));
        if(solar::routing::solix(B) && !B.paired() && (G.step==Step::Battery || G.step==Step::Unit)){
            // Frame the bare tray first, then include the cabinet and both
            // skids above the action strip. Keep the eye inside the guard.
            const auto Place=B.unitAnchor();
            const bool Bare=G.step==Step::Battery && Place.face!=Face::Facade;
            const bool Pitched=B.inclination(Place.face)!=0.;
            Aim=WorldPoint(B.unitAt(0.,0.,Bare?10.5:24.));
            if(Place.face==Face::Terrace){
                const double Reach=std::min(104.,Place.u-18.);
                const double Side=std::min(42.,Place.v+B.limits(Place.face).side-15.);
                Eye=WorldPoint(B.unitAt(-Reach,-Side,(Bare?154.:196.)+.69*(104.-Reach)));
            }else if(Bare)Eye=WorldPoint(B.unitAt(-124.,-55.,89.));
            else Eye=WorldPoint(B.unitAt(Pitched?-174.:-161.,-65.,Pitched?74.:68.));
        }
        WorkAim=Aim;
        WorkNormal=B.unitAt(-1.,0.,0.)-B.unitPos();
        WorkFace=B.unitAnchor().face;
        Look=(Aim-Eye).Rotation();
    }
    else if(ParkDashboard()) ParkCamera();
    else if(Panorama)
    {
        const double A=(Select ? -24.+6.*std::sin(Phase*.15) : Orbit)*rad;
        double SkyTilt=0.;
        const double Radius=B.large()?1740.:B.park()?1150.:B.count==4?943.:733.;
        const double Height=B.park()?725.:B.balcony()||B.wall()||B.fence()?193.:476.;
        FVector Aim=WorldPoint(B.center(0));
        Aim.Y=0.;
        if(B.large()) { Aim.X=B.mapMid(); Aim.Z=B.deck(Aim.X)+40.; }
        Eye=Aim+FVector(-Radius*std::cos(A),Radius*std::sin(A),Height);
        if(Life.active && !B.park())
        {
            const auto Facade=B.house();
            const auto D=FMath::SmoothStep(0.,1.,LensMix);
            const double Size=FMath::Max(Facade.halfWidth*2.9,Facade.roofZ(Facade.ridge())*1.93);
            const double Peak=Facade.roofZ(Facade.ridge());
            const FVector HouseAim(Facade.ridge(),0.,Peak*.51);
            // Fit the installed array, including subsequent extensions away from the original row.
            FVector Lo=WorldPoint(B.center(0)), Hi=Lo;
            for(int I=1;I<B.count;++I)
            {
                const auto P=WorldPoint(B.center(I));
                Lo=Lo.ComponentMin(P); Hi=Hi.ComponentMax(P);
            }
            const double Span=(Hi-Lo).Size()+220.;
            const double Angle=(YardTop?0.:FMath::Lerp(A,-23.*rad,D))+YardTurn*rad;
            // Once the orbit reaches its clearance limit, tilt the lens up
            // in place. Never move the observer through the roof to see the sky.
            const double Requested=(YardTop?88.:FMath::Lerp(std::atan2(Height,Radius)/rad,22.,D))+YardLift;
            const double Elev=FMath::Clamp(Requested,5.,89.)*rad;
            if(!YardInstall && !YardTop) SkyTilt=FMath::Max(0.,5.-Requested);
            const double ArrayRange=FMath::Max(Span*1.03,FMath::Min(934.,std::hypot(Height,Radius)));
            const double FullRange=FMath::Max(Size,1.58*std::hypot(Facade.halfWidth,Facade.back-Facade.front));
            const double Range=(YardTop?FMath::Max(Span*1.24,1000.):FMath::Lerp(ArrayRange,FullRange,D))*YardZoom;
            const FVector Mid=(Hi+Lo)*.5;
            Aim=YardTop?Mid:FMath::Lerp(Mid,HouseAim,D);
            Aim+=FVector(std::sin(Angle)*YardPan.X+std::cos(Angle)*YardPan.Y,
                         std::cos(Angle)*YardPan.X-std::sin(Angle)*YardPan.Y,0.);
            Eye=Aim+FVector(-std::cos(Angle)*std::cos(Elev),std::sin(Angle)*std::cos(Elev),std::sin(Elev))*Range;
            if(Eye.X>Facade.left-25. && Eye.X<Facade.right+25. && std::abs(Eye.Y)<Facade.halfWidth+35.)
                Eye.Z=FMath::Max(Eye.Z,Facade.roofZ(Eye.X)+55.);
            if((B.wall() || B.balcony()) && !WholeHouse && Eye.Z<Peak+55. && std::abs(Eye.Y)<Facade.halfWidth+35.)
                Eye.X=FMath::Min(Eye.X,Facade.front-85.);
            if(YardTop)
            {
                // A vertical array needs a front elevation, not a row of thin edges.
                YardPlanWidth=float(FMath::Max(Span*1.85,770.)*YardZoom);
                const double Up=B.vertical()?0.:89.99*rad;
                Eye=Aim+FVector(-std::cos(Angle)*std::cos(Up),std::sin(Angle)*std::cos(Up),std::sin(Up))*1850.;
            }
            if(YardInstall)
            {
                const double Mate=(B.paired() || B.dualHMS() || B.luna())?B.stationOffset(1):0.;
                const double LastUnit=B.stationCount()==3?B.stationOffset(2):0.;
                const double BeginY=std::min({0.,Mate,LastUnit}),EndY=std::max({0.,Mate,LastUnit});
                const double CenterY=.5*(BeginY+EndY);
                const double Stack=FMath::Max(65.,B.equipmentHeight(0));
                const double Arm=(FMath::Max(145.,Stack*1.65)+(EndY-BeginY)*.98)*YardZoom;
                const double Spin=(YardTurn-23.)*rad,Incline=FMath::Clamp(22.+YardLift,4.,86.)*rad;
                const double PivotY=CenterY+YardPan.X*.18,PivotZ=.48*Stack+YardPan.Y*.18;
                Aim=WorldPoint(B.unitAt(0.,PivotY,PivotZ));
                Eye=WorldPoint(B.unitAt(-Arm*std::cos(Spin)*std::cos(Incline),
                                        PivotY+Arm*std::sin(Spin)*std::cos(Incline),PivotZ+Arm*std::sin(Incline)));
            }
        }
        if(Inspect && !Select && !G.live())
        {
            const double Elev=FMath::Clamp(std::atan2(Height,Radius)+InspectPitch*rad,.14,1.27);
            const double D=std::hypot(Height,Radius)*InspectZoom;
            Eye=Aim+FVector(-std::cos(A)*std::cos(Elev),std::sin(A)*std::cos(Elev),std::sin(Elev))*D;
            // Stay in front of the eaves when circling a wall or balcony.
            if(B.wall() || B.balcony() || B.fence()) Eye.X=FMath::Min(Eye.X,Aim.X-145.);
        }
        Look=(Aim-Eye).Rotation();
        if(SkyTilt>0.) Look.Pitch=FMath::Min(88.,Look.Pitch+SkyTilt);
        if(Select && !B.park())
        {
            const auto Facade=B.house();
            const bool CloseRoof=AtTitle() && B.tile();
            const auto Center=FVector(Facade.front+210.,0.,Facade.edgeZ*(CloseRoof?1.07:.52));
            const double Drift=FMath::Sin(Phase*.103);
            Eye=Center+(CloseRoof?FVector(-1090.,401.+75.*Drift,420.+12.*Drift):
                                 FVector(-1560.,-920.+86.*Drift,560.+.2*Facade.edgeZ));
            if(Front==Page::Location && !CareerMode && B.housePlanned && B.widthStep>12)
                Eye=Center+(Eye-Center)*(1.+.014*(B.widthStep-12));
            Look=(Center-Eye).Rotation();
            Look.Yaw-=CloseRoof?16.:13.;
        }
        else if(Select) Look.Yaw-=13.;
    }
    else if(G.placingRoofHook())
    {
        const auto& Hook=G.rig.pieces[G.rig.cursor-1];
        const auto Hit=WorldPoint(Hook.point(B));
        const auto Normal=WorldPoint(B.normal(Hook.panel));
        const auto Up=WorldPoint(B.upAxis(Hook.panel));
        WorkAim=Hit+Up*10.+Normal*6.;
        WorkFace=B.panelFace(Hook.panel);
        WorkNormal=B.normal(Hook.panel);
        Eye=WorldPoint(solar::roofhook::camera(B,Hook.panel,{WorkAim.X,WorkAim.Y,WorkAim.Z}));
        Look=(WorkAim-Eye).Rotation();
    }
    else if(B.balcony() && G.rigging() && G.placement>.10)
    {
        Eye=ViewOrigin;
        Look=ViewRotation;
    }
    else if(B.balcony() && (G.step==Step::Receive || G.step==Step::Carry || G.step==Step::Align))
    {
        const double Y=B.across(G.index);
        Eye=FVector(156.,Y+(Y>0.?-166.:166.),B.platform()+184.);
        const auto Center=BalconyLoadCenter(G,CarryAge,DropAge);
        // Keep both hooks in frame at the top of the lift and clear of the HUD.
        WorkAim=Center+FVector(0.,0.,35.);
        WorkFace=Face::Terrace;
        WorkNormal=B.normal(G.index);
        Look=(WorkAim-Eye).Rotation();
    }
    else
    {
        Eye=WorldPoint(G.eye());
        Eye.Z+=Bob;
        if(G.step==Step::Climb)
        {
            const auto Shift=solarmotion::climb(G.rung);
            const double Active=FMath::Clamp(B.rungs()-G.rung,0.,1.);
            // Standoff follows the actual incline at eye level. A constant
            // world-X offset would stretch the upper arm on taller ladders.
            const double RailX=FMath::Min(4.,-104.+108.*(Eye.Z-4.)/(B.platform()+56.));
            const double Landing=FMath::Clamp((G.rung-B.rungs()+6.)*.5,0.,1.);
            const double Limit=RailX-46.5+2.5*Landing*Landing*(3.-2.*Landing)-Eye.X;
            Eye.X+=.5*(Limit+FMath::Sqrt(Limit*Limit+4.))+Shift.Forward*Active;
            Eye.Y+=Shift.Side*Active;
            Eye.Z+=Shift.Up*Active;
        }
        Look=FRotator(Elevation,Heading,0.);
        // Turn about the vertical axis first. Keep the horizon level even on a half turn.
        if((G.step==Step::Carry || G.holdingStone || G.holdingLadder) && PickupAge<.72)
        {
            const double U=PickupAge/.72;
            const double Ease=U*U*(3.-2.*U);
            Look.Yaw=PickupLook.Yaw+FMath::FindDeltaAngleDegrees(PickupLook.Yaw,Heading)*Ease;
            Look.Pitch=FMath::Lerp(PickupLook.Pitch,Elevation,Ease);
        }
        if(G.step==Step::Ladder && G.ladderSet)
        {
            const double Mix=solartruck::Blend(.0,.79,DropAge);
            const FVector Aim(-52.,B.ladderSide(),B.platform()*.49+28.);
            const FVector Wide(-255.-B.platform()*1.14,B.ladderSide()+246.,B.platform()*.57+70.);
            const FRotator Finished=(Aim-Wide).Rotation();
            Eye=FMath::Lerp(ViewOrigin,Wide,Mix);
            Look.Yaw=ViewRotation.Yaw+FMath::FindDeltaAngleDegrees(ViewRotation.Yaw,Finished.Yaw)*Mix;
            Look.Pitch=FMath::Lerp(ViewRotation.Pitch,Finished.Pitch,Mix);
        }
    }
    if(ViewFade<1.f && !G.detail && !Planning && !AtDevice && !G.live() && !Select)
    {
        const double Mix=solartruck::Blend(0.,1.,ViewFade);
        Eye=FMath::Lerp(ViewOrigin,Eye,Mix);
        Eye.Z+=FMath::Min(100.,(Eye-ViewOrigin).Size()*.21)*std::sin(UE_PI*Mix);
        // Keep the horizon level, including across the -180/180 seam.
        Look.Yaw=ViewRotation.Yaw+FMath::FindDeltaAngleDegrees(ViewRotation.Yaw,Look.Yaw)*Mix;
        Look.Pitch=FMath::Lerp(ViewRotation.Pitch,Look.Pitch,Mix);
    }
    const FVector HandEye=Eye;
    const FRotator HandLook=Look;
    if(WorkView.orbiting() && WorkView.moved() && CaptureIndex<0)
    {
        if(WorkView.mode==solar::InstallView::Mode::Align)
        {
            WorkAim=WorldPoint(G.target());
            WorkFace=B.panelFace(G.index);
            WorkNormal=B.normal(G.index);
        }
        if(WorkFace!=Face::Auto)
        {
            Eye=WorldPoint(WorkView.orbit(B,{Eye.X,Eye.Y,Eye.Z},{WorkAim.X,WorkAim.Y,WorkAim.Z},WorkFace,WorkNormal));
            Look=(WorkAim-Eye).Rotation();
        }
    }
    SetActorLocationAndRotation(Eye,Look);
    const bool Travel=G.step==Step::Rising || G.step==Step::Call || G.step==Step::Receive;
    const double LiftT=G.lift*G.lift*(3.-2.*G.lift);
    Lift->SetActorHiddenInGame(!B.roof() || Select || G.live() || Planning);
    if(B.roof()) Lift->SetActorLocation(WorldPoint(B.liftPos(LiftT)));
    Moving->SetActorHiddenInGame(Planning || G.holdingLadder || !(Travel || G.carrying()));
    if(B.balcony() && (G.step==Step::Receive || G.step==Step::Carry || G.step==Step::Align))
    {
        const double Turn=G.step==Step::Align?G.skew*solartruck::Blend(.16,BalconyAlignSeconds,DropAge):0.;
        const auto Rotation=FRotator(B.panelTilt(G.index),0.,0.).Quaternion()*FRotator(0.,Turn,0.).Quaternion();
        Moving->SetActorLocationAndRotation(BalconyLoadCenter(G,CarryAge,DropAge),Rotation);
    }
    else if(Travel)
    {
        Moving->SetActorLocationAndRotation(WorldPoint(B.liftPos(LiftT)),FRotator(84.,B.roof()?0.:-90.,0.));
    }
    else if(G.holdingLadder)
    {
        // Use the same rigid pose for the telescopic ladder and both gloves.
        const auto Load=solarmotion::carried(WalkPhase);
        const double Mix=solartruck::Blend(.0,.54,PickupAge);
        const auto HeldAt=Eye+Look.RotateVector(FVector(70.+Load.Forward,Load.Side,-16.+Load.Up));
        const auto Pose=Look.Quaternion()*FRotator(0.,-90.,Load.Roll).Quaternion();
        Moving->SetActorLocationAndRotation(FMath::Lerp(WorldPoint(Game::ladderStore()),HeldAt,Mix),
            FQuat::Slerp(FQuat::Identity,Pose,Mix));
    }
    else if(G.step==Step::Ladder && G.ladderSet)
    {
        const FVector Base(-104.,B.ladderSide(),4.),End(4.,B.ladderSide(),B.platform()+60.);
        const auto Aim=FRotationMatrix::MakeFromXY(End-Base,FVector::RightVector).ToQuat();
        const double Turn=solartruck::Blend(.0,.52,DropAge);
        const double Open=solartruck::Blend(.52,1.26,DropAge);
        const auto Center=Base+(End-Base).GetSafeNormal()*(.5*FMath::Lerp(148.,(End-Base).Size(),Open));
        Moving->SetActorLocationAndRotation(FMath::Lerp(DropStart.GetLocation(),Center,Turn),
            FQuat::Slerp(DropStart.GetRotation(),Aim,Turn));
    }
    else if(G.holdingStone)
    {
        // Lift with two hands, elbows low. Most of the contact should remain
        // visible without covering the ballast tray or navigation reticle.
        const auto Load=solarmotion::carried(WalkPhase);
        const double Low=1.-solarmotion::lift((PickupAge-.10)/.39);
        Moving->SetActorLocationAndRotation(Eye+Look.RotateVector(FVector(
            52.6+3.1*Low+Load.Forward,2.25+1.3*Low+Load.Side,-14.5-9.2*Low+Load.Up)),
            Look.Quaternion()*FRotator(6.-3.2*Low,-7.2,Load.Roll).Quaternion());
    }
    else if(G.step==Step::Carry)
    {
        // Close both hands before loading the arms. The captured wrist
        // midpoint drives one rigid panel transform shared by the gloves.
        const auto Load=solarmotion::carried(WalkPhase);
        const double Low=1.-solarmotion::lift((CarryAge-.34)/.38);
        Moving->SetActorLocationAndRotation(Eye+Look.RotateVector(FVector(
            57.-.128*B.panelHeight(G.index)+Load.Forward,9.+Load.Side,-.483*B.panelHeight(G.index)-19.-10.7*Low+Load.Up)),
            Look.Quaternion()*FRotator(75.-1.4*Low,-9.,Load.Roll).Quaternion());
    }
    else if(G.step==Step::Align)
    {
        const FVector Center=WorldPoint(G.working(G.index).local(G.index,G.shiftU,G.shiftV,5.));
        const FQuat FinalPose=FRotator(B.panelTilt(G.index),B.angle(G.index),0.).Quaternion()*FRotator(0.,G.skew,0.).Quaternion();
        const double U=solarmotion::releasePanel(DropAge).travel;
        const double Ease=U*U*(3.-2.*U);
        Moving->SetActorLocationAndRotation(FMath::Lerp(DropStart.GetLocation(),Center,Ease)+FVector(0,0,20.*U*(1.-U)),
            FQuat::Slerp(DropStart.GetRotation(),FinalPose,Ease));
    }
    bool ShowRatchet=false;
    if(G.detail)
    {
        const auto Joint=G.currentJoint();
        const FVector Target=DetailView->GetActorLocation()+WorldPoint(Joint.pos);
        const FVector Axis=WorldPoint(Joint.axis);
        const auto Stroke=solarwork::Ratchet(G.torque,G.poweredBit(),G.step==Step::WallAnchor,Joint.edge());
        ShowRatchet=G.driver && !Stroke.Drilling && !G.poweredBit() && !B.fence();
        FRotator Grip=FRotationMatrix::MakeFromXY(-Axis,Look.RotateVector(FVector::RightVector)).Rotator();
        // Keep the battery outboard of the bit, especially on a vertical
        // foot screw, without changing either the bit axis or grip contact.
        if(G.poweredBit() && G.step==Step::Bolts) Grip.Roll-=48.;
        Grip.Roll+=G.driver?Stroke.Roll:7.+21.*std::sin(G.torque*6.*UE_PI);
        Tool->SetActorLocationAndRotation(B.fence()?Target:Target+Axis*Stroke.Tip,Grip);
    }
    // A resumed installation may need the tool without a delivery. Construct
    // it on first use, reusing the crew preload whenever it has completed.
    if(ShowRatchet) Tool->Driver();
    Tool->SetActorHiddenInGame(!ShowRatchet);
    // Hide/show invalidates every glove component's render state. Keep the
    // same proxies and their previous transforms through a continuous action.
    const bool ShowHands=G.crewLeft>0. || G.linkView() || (!Planning && !Panorama && !G.phone &&
        (G.detail || G.step==Step::Climb || G.carrying() || (G.step==Step::Ladder && G.ladderSet) || G.step==Step::Receive ||
         G.step==Step::Assembly || G.placement>0.));
    WorkerHands->SetActorHiddenInGame(!ShowHands);
    if(ShowHands)
    {
        const double Elapsed=G.step==Step::Carry?CarryAge:G.holdingStone || G.holdingLadder?PickupAge:
            G.step==Step::Ladder && G.ladderSet?DropAge:Phase;
        // Grip the same rim as in Carry. The target pose can be several metres away.
        const bool Release=G.step==Step::Align && !B.balcony();
        WorkerHands->Hands(G,HandEye,HandLook,Release?DropAge:Elapsed,
            Release?DropStart:Moving->GetActorTransform(),Tool->GetActorTransform());
    }
}

// The grade of the player camera. The Anlagentest previews use the same
// values so that the three small views match the main picture at any hour.
void ASolarPawn::WorldGrade(FPostProcessSettings& Grade,bool Exterior) const
{
    solarlook::daylight::World(Grade,Exterior,Settings.quality,Yard?Yard->DuskLevel():0.f,RainLevel,FlakeLevel,CloudLevel);
}

void ASolarPawn::CalcCamera(float,FMinimalViewInfo& OutResult)
{
    if(solarlibrary::studio::camera(*this,OutResult)) return;
    ON_SCOPE_EXIT
    {
        solarlook::Scene.Grade(OutResult.PostProcessSettings,OutResult.FOV,Session.acView());
        if(solarlook::Picture==1 && CaptureIndex<0)
        {
            // Miniatur: focus where the view meets the scene. Looking down
            // from above that is roof height, at eye level a table height.
            // Controls, wiring, gauges and the house editor keep the full
            // depth range; rooms and the work on site get a lighter blur.
            const bool TiltOff=Session.detail || Session.acView() || Session.cablePending() || Session.meterPending() ||
                Session.mountView() || Session.linkView() || Session.houseEdit.active || Session.editing;
            const bool TiltRoom=Life.active && AppView==1;
            const FVector TiltAxis=OutResult.Rotation.Vector();
            const double TiltPlane=FMath::Clamp(OutResult.Location.Z*.45,0.,650.);
            double TiltReach=1200.;
            if(TiltAxis.Z<-.04) TiltReach=FMath::Clamp((OutResult.Location.Z-TiltPlane)/-TiltAxis.Z,120.,20000.);
            solarlook::Miniature(OutResult.PostProcessSettings,float(TiltReach),OutResult.FOV,
                // Seen in the engine at .0075: eaves and ridge were soft and the
                // whole house read as out of focus. The house stays sharp now,
                // only the far garden and the near edge of the frame soften.
                // The cutaway of the rooms is the model on the table: the full blur there too.
                TiltOff?0.f:TiltRoom?.0034f:Life.active || Session.finished()?.0030f:.0022f);
        }
    };
    OutResult.Location=Eye;
    OutResult.Rotation=Look;
    const auto& Studio=Session.houseEdit;
    const bool StudioRoom=Studio.active && Studio.page>=2 && Studio.tools.preview;
    // Restrained full-frame grade. The HUD is composited afterwards.
    OutResult.PostProcessBlendWeight=1.f;
    {
        const bool Exterior=!StudioRoom && !(Life.active && AppView==1) && !Session.detail &&
            !Session.acView() && !Session.cablePending() && !Session.mountView() && !Session.linkView();
        WorldGrade(OutResult.PostProcessSettings,Exterior);
    }
    if(Session.acView() && CaptureIndex<0)
    {
        // The socket, grab region and grip share the same fitted 16:9 canvas.
        OutResult.FOV=float(WorkView.fov(solar::acview::fov));
        OutResult.AspectRatio=1440.f/810.f;
        OutResult.bConstrainAspectRatio=true;
        OutResult.OffCenterProjectionOffset=FVector2D::ZeroVector;
        return;
    }
    OutResult.FOV=(ShowingUpgrade() || (Life.active && AppView==5))?52.f:Life.active && AppView==1?65.f:Life.active?float(83.-7.*LensMix):Session.delivering()?64.f:Session.detail?56.f:
        Session.editing || Session.stage==solar::Stage::Order?68.f:Session.linkView()?49.f:Session.mountView() || Session.cablePending()?52.f:
        Session.step==solar::Step::Select && AtTitle() && Session.cfg.tile()?63.f:
        Session.step==solar::Step::Select || Inspect?72.f:87.f;
    if(Session.rigging() && !Session.editing && !Session.detail && !Inspect) OutResult.FOV=RackFov;
    const bool StudioOpen=StudioRoom || (Studio.active && Studio.page==1);
    if((Life.active && AppView==7) || StudioOpen) OutResult.FOV=64.f;
    // The macro assembly is isolated from the building. Ease its lens rather
    // than flying the camera through the roof to its staging location.
    if(Session.detail)
        OutResult.FOV=float(JointLens*FMath::Lerp(66.,56.,solartruck::Blend(0.,.174,JointAge)));
    else if(JointAge<.214f && Session.stage==solar::Stage::Work && !Session.editing && !Session.mountView()
            && !Session.live() && Session.step!=solar::Step::Select)
        OutResult.FOV=float(FMath::Lerp(67.,double(OutResult.FOV),solartruck::Blend(0.,.214,JointAge)));
    if(WorkView.mode!=solar::InstallView::Mode::Off)
        OutResult.FOV=float(WorkView.fov(OutResult.FOV));
    // Match-cut instead of interpolating through roof tiles and walls.
    if(ShowingArray() || (Session.crewLeft>0. && (Session.canFinishPanels() || (Session.rigging() && !Session.cfg.balcony())))) OutResult.FOV=52.f;
    else if(ArrayReveal>0.) OutResult.FOV+=float(8.*solartruck::Blend(0.,.28,ArrayReveal));
    if(CaptureIndex>=0) OutResult.FOV=CaptureFov;
    if(Session.delivering() && !Arrival && !HideFrameHud())
        OutResult.OffCenterProjectionOffset.X=-.28f*float(solartruck::Blend(.95,1.,Session.freightT));
    else if(ParkDashboard())
    {
        // Centre the operating view in the gap between the build palette,
        // camera buttons, and production ledger on the 1440 × 810 canvas.
        OutResult.FOV=74.f;
        OutResult.OffCenterProjectionOffset=FVector2D(-.29,-.10);
    }
    else if(Session.editing || Session.stage==solar::Stage::Order)
    {
        OutResult.OffCenterProjectionOffset.X=Session.editing?-.265f:-.338f;
        if(Plan2D && Session.editing && !Session.wiring && !Session.landscaping && Session.selected<Session.cfg.count)
        {
            OutResult.ProjectionMode=ECameraProjectionMode::Orthographic;
            OutResult.OrthoWidth=float(PlanSpan);
            OutResult.bAutoCalculateOrthoPlanes=false;
            OutResult.OrthoNearClipPlane=1.f;
            OutResult.OrthoFarClipPlane=6000.f;
        }
        if(Session.editing && solar::Build::indoor(PlanningFace))
            OutResult.OffCenterProjectionOffset.Y=.06f;
    }
    else if((Session.live() && !Life.active && !Session.review.compare) ||
            (Life.active && AppView==solarphone::liveView))
        OutResult.OffCenterProjectionOffset.X=-.315f;
    else if(Life.active && AppView==0)
    {
        OutResult.OffCenterProjectionOffset.X=-.245f;
        if(YardTop && !Session.cfg.park())
        {
            OutResult.ProjectionMode=ECameraProjectionMode::Orthographic;
            OutResult.OrthoWidth=YardPlanWidth;
            OutResult.bAutoCalculateOrthoPlanes=false;
            OutResult.OrthoNearClipPlane=1.f;
            OutResult.OrthoFarClipPlane=6000.f;
        }
    }
    else if(Life.active && AppView==7)
        OutResult.OffCenterProjectionOffset.X=.285f;
    if(StudioOpen) OutResult.OffCenterProjectionOffset=FVector2D(-.33056,-.04444);
    OutResult.bConstrainAspectRatio=false;
    // Focus only on the staged reveal and editorial captures. Controls,
    // free placement, wiring and gauges always retain the full depth range.
    const bool RevealFocus=ShowingArray() && ArrayFocus>0.f && Settings.quality>=2 && CaptureIndex<0;
    if((CaptureIndex>=0 && CaptureFocus>0.f) || RevealFocus)
    {
        OutResult.PostProcessBlendWeight=1.f;
        auto& Post=OutResult.PostProcessSettings;
        Post.bOverride_DepthOfFieldFocalDistance=true;
        Post.DepthOfFieldFocalDistance=RevealFocus?ArrayFocus:CaptureFocus;
        Post.bOverride_DepthOfFieldFstop=true;
        Post.DepthOfFieldFstop=RevealFocus?5.6f:3.4f;
        Post.bOverride_DepthOfFieldSensorWidth=true;
        Post.DepthOfFieldSensorWidth=36.f;
    }
    // The isolated inspection rig is directly in the sun, with a mostly
    // black PV surface filling the frame. Meter off the tool, not the glass.
    if(Session.detail && !Session.editing)
    {
        OutResult.PostProcessBlendWeight=1.f;
        auto& Post=OutResult.PostProcessSettings;
        Post.bOverride_AutoExposureBias=true;
        Post.AutoExposureBias=-.54f;
        Post.bOverride_AutoExposureSpeedDown=true;
        Post.bOverride_AutoExposureSpeedUp=true;
        Post.AutoExposureSpeedDown=16.f;
        Post.AutoExposureSpeedUp=22.f;
    }
    // Continuous clock changes keep the normal adaptation curve. Large light
    // jumps are re-metered once in Tick. Leave build mode at UE defaults.
    if(StudioRoom || (Session.finished() && !Session.editing && !ShowingUpgrade()))
    {
        OutResult.PostProcessBlendWeight=1.f;
        auto& Post=OutResult.PostProcessSettings;
        Post.bOverride_AutoExposureSpeedDown=true;
        Post.bOverride_AutoExposureSpeedUp=true;
        const bool Rapid=Life.active && Life.running && Life.speeds[Life.rate]>=10800.;
        Post.AutoExposureSpeedDown=Rapid?70.f:18.f;
        Post.AutoExposureSpeedUp=Rapid?100.f:22.f;
        const auto SunVector=Life.active?Life.sun():Session.review.sun();
        const bool Room=StudioRoom || (Life.active && AppView==1);
        const bool Outdoor=!Room && !Session.detail && !Session.acView() && !Session.cablePending() &&
            !Session.mountView() && !Session.linkView();
        solarlook::daylight::Phase(Post,true,Outdoor,Yard?Yard->DuskLevel():0.f,RainLevel,FlakeLevel,CloudLevel,
                                   float(SunVector.up),float(SunVector.west));
        if(Room)
        {
            // Fixed EV100 in the room. A black backdrop or a dark television
            // filling the frame must not change the brightness of the walls.
            Post.bOverride_AutoExposureMinBrightness=true;
            Post.bOverride_AutoExposureMaxBrightness=true;
            Post.AutoExposureMinBrightness=13.0f;
            Post.AutoExposureMaxBrightness=13.0f;
            Post.AutoExposureBias=0.f;
            Post.bOverride_BloomIntensity=true;
            Post.BloomIntensity=.025f;
        }
    }
    // Only the catalogue bake uses the studio rig. Hold the same exposure
    // across dark and light products and keep lettering in focus.
    if(CaptureIndex>=0 && CaptureGroup==3 && FParse::Param(FCommandLine::Get(),TEXT("SolarLibraryPortraits")))
    {
        float Ev=13.f;
        FParse::Value(FCommandLine::Get(),TEXT("SolarStudioEV="),Ev);
        OutResult.PostProcessBlendWeight=1.f;
        auto& Post=OutResult.PostProcessSettings;
        Post.bOverride_AutoExposureMinBrightness=true;
        Post.bOverride_AutoExposureMaxBrightness=true;
        Post.AutoExposureMinBrightness=Post.AutoExposureMaxBrightness=FMath::Clamp(Ev,9.f,17.f);
        Post.bOverride_AutoExposureBias=true;
        Post.AutoExposureBias=0.f;
        Post.bOverride_BloomIntensity=true;
        Post.BloomIntensity=.018f;
        Post.bOverride_VignetteIntensity=true;
        Post.VignetteIntensity=0.f;
        Post.bOverride_DepthOfFieldFocalDistance=true;
        Post.DepthOfFieldFocalDistance=0.f;
    }
}
