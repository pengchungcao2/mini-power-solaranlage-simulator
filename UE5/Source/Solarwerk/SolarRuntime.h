#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/SaveGame.h"
#include "SolarModel.h"
#include "SolarTreeScale.h"
#include "SolarStepHold.h"
#include "InputCoreTypes.h"
#include "SolarAuxiliary.h"
#include "SolarLife.h"
#include "SolarStartTime.h"
#include "SolarTestBench.h"
#include "SolarLabSchedule.h"
#include "SolarComparisonList.h"
#include "SolarSelection.h"
#include "SolarDTU.h"
#include "SolarArchive.h"
#include "SolarPhoneControls.h"
#include "SolarExposure.h"
#include "SolarSettings.h"
#include "SolarFirstGuide.h"
#include "SolarInstallView.h"
#include "SolarCityUI.h"
#include "SolarRuntime.generated.h"

namespace solarrun { bool Pointer(APlayerController* PC,float& X,float& Y); }
namespace solar::sounds { struct Frame; enum class Cue; }

class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UAudioComponent;
class USoundWaveProcedural;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class UPointLightComponent;
class USpotLightComponent;
class APlayerController;
struct FStreamableHandle;

UCLASS()
class SOLARWERK_API USolarProgress : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) TArray<int32> Records;
    UPROPERTY(SaveGame) TArray<int32> CreditedEuros;
    UPROPERTY(SaveGame) TArray<int32> StudioCreditedEuros;
    UPROPERTY(SaveGame) int32 Credits=0;
    UPROPERTY(SaveGame) int32 LabMilestones=0;
    UPROPERTY(SaveGame) int32 Region=0;
    UPROPERTY(SaveGame) int32 Equipment=0;
    UPROPERTY(SaveGame) int32 ParkMonth=-1;
    UPROPERTY(SaveGame) int32 ParkBlocks=1;
    UPROPERTY(SaveGame) int32 ParkPanel=0;
    UPROPERTY(SaveGame) int32 ParkUnit=1;
    UPROPERTY(SaveGame) int32 ParkRegion=0;
    UPROPERTY(SaveGame) int32 ParkPenalty=0;
    UPROPERTY(SaveGame) double Funds=0.;
    UPROPERTY(SaveGame) double Condition=1.;
    UPROPERTY(SaveGame) double OutputKWh=0.;
    UPROPERTY(SaveGame) int32 ParkRevision=0;
    UPROPERTY(SaveGame) int32 ParkCabinets=0;
    UPROPERTY(SaveGame) int32 ParkContainers=0;
    UPROPERTY(SaveGame) int32 ParkYears=0;
    UPROPERTY(SaveGame) double ParkGenerated=0.;
    UPROPERTY(SaveGame) double ParkStored=0.;
    UPROPERTY(SaveGame) double ParkRevenue=0.;
    UPROPERTY(SaveGame) double ParkSpent=0.;
    UPROPERTY(SaveGame) double ParkLastSold=0.;
    UPROPERTY(SaveGame) double ParkLastPV=0.;
    UPROPERTY(SaveGame) double ParkLastRevenue=0.;
    UPROPERTY(SaveGame) double ParkLastDischarge=0.;
    UPROPERTY(SaveGame) double ParkLastLoss=0.;
};

UCLASS()
class SOLARWERK_API ASolarGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ASolarGameMode();
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
};

class ASolarPawn;

// One roof pan is made from four instances. These are handles into the
// existing static batches, so no complete roof is copied or re-batched.
struct FSolarPan
{
    int32 Tint=0, Plate=0, Roll=0;
    FVector Hinge=FVector::ZeroVector, Up=FVector::ForwardVector, Normal=FVector::UpVector;
    FTransform Rest[4];
};

// Only inputs used by the static shell, including the country road and
// fixed vegetation. Editable scenery, panels and planters have other actors.
struct FSolarExteriorStamp
{
    solar::HouseDesign Design;
    solar::Site Site;
    int32 Style,Height,Width,Depth,Pitch,Heading,GardenCut;
    bool Large,Empty,Edited;
    // Scenery variant of the neighbourhood, set by ASolarSet::Environment.
    int32 Scenery=0;
    explicit FSolarExteriorStamp(const solar::Build& B)
      :Design(B.design),Site(B.site),Style(B.homeStyle),Height(B.heightStep),
       Width(B.widthStep),Depth(B.depthStep),Pitch(B.roofAngle),Heading(B.headingDeg),GardenCut(B.gardenCut()),
       Large(B.large()),Empty(B.emptyLot),Edited(B.customEnvironment){}
    bool operator==(const FSolarExteriorStamp&) const=default;
};

// Each moving assembly has its own local transform. Hundreds of cells and tiles
// share a small number of components, batched by shape and material.
UCLASS()
class SOLARWERK_API ASolarSet : public AActor
{
    GENERATED_BODY()
public:
    ASolarSet();
    bool EquipmentFinish=false;
    void Lighting();
    FRotator SolarDirection() const;
    void LabProduct(const solar::Game& G);
    static FString MissingSurfaces();
    void TimeOfDay(const solar::Game& G,const solar::Life* Life=nullptr,bool InteriorShot=false,bool ServiceScene=false,
                   float Rain=0.f,float Flakes=0.f,float Overcast=0.f,float MorningMoisture=0.f);
    void SeeThrough(bool Open);
    // Miniatur shows a painted model: swaps the photographed finishes of this
    // set for flat paint, and back for Wohnlicht.
    void ApplyPicture();
    void SnowLayer(const solar::Build& B,double Cover);
    void FallingWater(const solar::Build& B,double Time,FVector Camera,float Rain,float Snow,bool Ice);
    void SurfaceWeather(float Rain,float Snow,float Flakes,float Overcast,float Sunset=0.f);
    void Apartment(const solar::Game& G,const solar::Life& Life,solar::Face Floor,bool Service=false);
    void Interior(float Twilight,float Blue=0.f);
    void Driveway(const solar::Build& B,bool Home,bool Charging);
    void UpgradeScene(const ASolarPawn& Pawn);
    static void UpgradeCamera(const ASolarPawn& Pawn,FVector& Eye,FRotator& Look);
    static int UpgradePanelHit(const ASolarPawn& Pawn,double X,double Y);
    static bool UpgradePanelPoint(const ASolarPawn& Pawn,double X,double Y,solar::Anchor& At);
    static void ParkingCamera(const solar::Build& B,FVector& Eye,FRotator& Look);
    float DuskLevel() const { return Dusk; }
    solar::YardLight LightLevel() const;
    void Environment(const solar::Build& B);
    TMap<int32,FSolarPan> PanCells;
    TArray<int32> OpenPans;
    void AnimateRoof(const solar::Game& G,double Progress);
    void Additions(const solar::Game& G);
    void Installation(const solar::Game& G,bool Cover=false,bool HidePVLeads=false);
    static bool StreamFreight();
    void Freight(const solar::Build& B,const solar::Order& Bill,double Progress,double Opening);
    void MobilePanel(const solar::Build& B,int PanelIndex);
    void ACConnection(const solar::Game& G);
    void Hands(const solar::Game& G,FVector Eye,FRotator Look,double Phase,FTransform PanelPose,FTransform ToolPose);
    void LooseStone();
    void Carriage(const solar::Build& B,int PanelIndex);
    void Driver();
    void CloseUp(const solar::Game& G);
private:
    TOptional<FSolarExteriorStamp> LastExterior;
    UPROPERTY() TMap<int32,TObjectPtr<UStaticMesh>> WorkModels;
    UPROPERTY(Transient) TMap<FName,TObjectPtr<UMaterialInterface>> MaterialParents;
    TMap<int32,TArray<FTransform>> PreviousPoses;
    TMap<int32,TArray<FTransform>> SparePoses;
    // Immutable prefix of each shape/material batch while the truck is parked.
    TMap<int32,int32> ParkedPrefix;
    double ParkedFloor=-1.;
    double FreightMs=0., FreightMaxMs=0., FreightPeakAt=0.;
    int32 FreightFrames=0, FreightReused=0, FreightResizes=0;
    TSet<int32> MovingBatches;
    uint64 PreviousPoseFrame=0;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMesh> Ball;
    UPROPERTY() TObjectPtr<UStaticMesh> Tube;
    UPROPERTY() TObjectPtr<UStaticMesh> Plane;
    UPROPERTY() TObjectPtr<UMaterialInterface> Surface;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Moon;
    UPROPERTY() TObjectPtr<USkyLightComponent> Ambient;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Dome;
    UPROPERTY() TObjectPtr<UPointLightComponent> Porch;
    UPROPERTY() TArray<TObjectPtr<USpotLightComponent>> LaneLights;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> LitWindows;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> LampDiffuser;
    float WindowLevel=-1.f;
    float Dusk=0.f;
    bool CanUseLeaves=false;
    bool WasReview=false;
    // Store dry coefficients once. Never grade an already tinted surface.
    TMap<int32,FLinearColor> DrySurface;
    int32 SurfaceKey=0,CloudKey=0;
    UPROPERTY() TMap<int32,TObjectPtr<UInstancedStaticMeshComponent>> Batches;
    // The finish each batch was built with, kept while Miniatur paints over it.
    UPROPERTY() TMap<int32,TObjectPtr<UMaterialInterface>> PhotoFinish;
    TMap<int32,FLinearColor> PhotoDry;
    int32 PictureBuilt=0;
    friend class FSolarPainter;
};
UCLASS()
class SOLARWERK_API ASolarPawn : public APawn
{
    GENERATED_BODY()
public:
    ASolarPawn();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
    void WorldGrade(struct FPostProcessSettings& Grade,bool Exterior) const;
    // Reflected offsets are 16-bit. Keep object references before large simulation buffers.
    UPROPERTY() TObjectPtr<USolarProgress> Save;
private:
    UPROPERTY() TObjectPtr<ASolarSet> Yard;
    UPROPERTY() TObjectPtr<ASolarSet> Surroundings;
    UPROPERTY() TObjectPtr<ASolarSet> Installed;
    UPROPERTY() TObjectPtr<ASolarSet> Moving;
    UPROPERTY() TObjectPtr<ASolarSet> Lift;
    UPROPERTY() TObjectPtr<ASolarSet> WorkerHands;
    UPROPERTY() TObjectPtr<ASolarSet> Tool;
    UPROPERTY() TObjectPtr<ASolarSet> DetailView;
    UPROPERTY() TObjectPtr<ASolarSet> FreightActor;
    UPROPERTY() TObjectPtr<ASolarSet> SnowSet;
    UPROPERTY() TObjectPtr<ASolarSet> Showers;
    UPROPERTY() TObjectPtr<ASolarSet> Inside;
    UPROPERTY() TObjectPtr<ASolarSet> Parking;
    UPROPERTY() TObjectPtr<UAudioComponent> RadioPlayer;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> RadioWave;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> EffectPlayer;
    UPROPERTY(Transient) TObjectPtr<USoundWaveProcedural> EffectWave;
public:
    UPROPERTY(Transient) TObjectPtr<ASolarSet> LabModels[3];
    UPROPERTY(Transient) TObjectPtr<USceneCaptureComponent2D> LabCameras[3];
    UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> LabImages[3];
    UPROPERTY(Transient) TObjectPtr<ASolarSet> LabBuilding;
    UPROPERTY(Transient) TObjectPtr<ASolarSet> LabTrees;
    UPROPERTY(Transient) TObjectPtr<UDirectionalLightComponent> LabFill;
    solar::Game Session;
    solar::Career Profile;
    solar::InstallView WorkView;
    FVector Eye = FVector::ZeroVector;
    FRotator Look = FRotator::ZeroRotator;
    enum class Page : uint8 { Home, Location, Equipment, Wallet };
    Page Front=Page::Home;
    int CityChoice=-1;
    solarcity::Coordinates CityCoordinates;
    void CityInput(APlayerController* PC);
    // Scenery of the neighbourhood: 0 village as built, 1 Lindenallee,
    // 2 Streuobstwiese. Stored in the preferences file, never in a save.
    int32 SurroundingsKind() const;
    void ChooseSurroundings(int32 Kind);
    int32 Row=1, Choice=0;
    int32 Item=0, Award=0;
    int32 OrderDetail=-1;
    bool PlanHelp=false;
    const solar::PanelMotion* PanelMovement() const { return Dragging || Nudging?&PanelMove:nullptr; }
    bool CareerMode=false, SaveOk=true;
    bool NextJobPrompt=false;
    solar::ShadeReadout ShadeResult;
    int NextJob() const { return CareerMode?Session.nextJob(Profile):-1; }
    bool AtTitle() const { return Front==Page::Home || (Front==Page::Wallet && WalletOrigin==Page::Home); }
    solar::Face PlanningFace=solar::Face::Auto;
    bool Plan2D=false;
    solar::packing::Result PlanCapacity{};
    int Arrival=0;
    int FreightBox=0, FreightRow=-1;
    bool ReviewingFreight() const { return FreightReturn>0. && Session.opening>=4.; }
    solar::Life Life;
    solar::Life DesignLife;
    int MeterPage=0, AppView=0;
    solarphone::State PhoneUI{};
    solar::StartTimeDraft StartTime;
    void OpenStartTime();
    FString LatestReport;
    TSharedPtr<struct FSolarReportWrite,ESPMode::ThreadSafe> ReportWrite;
    void ExportReport(bool FinalArtifact=false);
    bool MaterialsOpen=false;
    FString MaterialsFile,MaterialsStatus;
    void ExportMaterials(int Offer=-1,int Optimizer=-1);
    void MaterialsInput(APlayerController* PC);
#if PLATFORM_WINDOWS && UE_BUILD_DEVELOPMENT && !UE_BUILD_SHIPPING
    bool SiteEnabled() const { return !LibraryOpen && !Tour.IsValid() && CaptureIndex<0; }
    const solarfront::SiteLinks* VisibleSiteLinks() const;
    bool SiteInput(APlayerController* PC);
#endif
    void StartTimeInput(APlayerController* PC);
    int ArchiveAction=0, ArchiveReturn=0;
    uint64 ForecastRevision=0;
    int ArchiveRow=0, ArchiveLatest=-2, StartupRequest=0;
    bool bArchiveRebuilt=false;
    double ArchiveFrameStart=0.;
    TSharedPtr<struct FSolarArchiveRecovery> ArchiveRecovery;
    TSharedPtr<struct FSolarArchivePreview> ArchivePreview;
    FString SlotName[solar::archive::slotCount],SlotText[solar::archive::slotCount],SlotTime[solar::archive::slotCount];
    bool SlotExists[solar::archive::slotCount]{},SlotBackup[solar::archive::slotCount]{};
    uint32 SlotRevision[solar::archive::slotCount]{};
    int64 SlotStamp[solar::archive::slotCount]{};
    FString SlotDraft;
    bool SlotSelected=false,SlotInvalid=false;
    int SlotCaret=0;
    void PrefetchArchives();
    bool WaitingForSlots() const;
    void ScanArchives();
    void WarmArchives();
    void ArchiveChanged(int I);
    void LoadArchive(int I);
    void AcceptArchive();
    void WriteArchive(int I,const FString& Title);
    void EditArchive(int I);
    void EditArchiveInput(APlayerController* PC,bool Commit,bool Cancel);
    void OpenArchive(bool Fresh=false);
    void ArchiveInput(APlayerController* PC);
    void DescribeSlot(int I,bool Scanned=false);
    FString ArchivePath(int I) const;
    solar::TestBench TestBench;
    solartestui::Schedule LabLoads;
    solar::Selection Library,LibraryDraft;
    bool LibraryOpen=false, LibraryWriteFailed=false;
    int32 LibraryCursor=0;
    bool SaveLibrary();
    void LoadLibrary();
    bool RearSetting() const { return Session.cfg.rearEnabled; }
    void SetRearSetting(bool Enabled);
    solar::ComparisonList LabList;
    solar::ComparisonEditor LabPicker;
    FSolarDTU LabMeter;
    void LoadLabList();
    bool SaveLabList();
    int ACLane=-1, ACDraft=800, ACStage=0;
    FString ACReceipt;
    void OpenACLimit(int Col);
    void ACLimitInput(APlayerController* PC);
    TWeakObjectPtr<class UGameViewportClient> LabCovered;
    void LabBackdrop(APlayerController* PC);
    void OpenTestBench();
    void TestBenchInput(APlayerController* PC,double Dt);
    void UpdateLab(double Dt);
    void CloseLab();
    int LabStation[3]{},LabDirty=7,LabDrag=-1,LabLight=-999;
    bool LabDevice=false,LabStats=false,LabAdvanced=false,LabSetup=false,LabJumped=false;
    // Comparison only, never saved: data sheet page, charging strategy of
    // each column (0 solar, 1 daily window, 2 planned by price) and the window.
    int LabSheetPage=0,LabStrategy[3]{2,2,2};
    int LabWindowFrom=12,LabWindowUntil=15;
    // Bilanz, never saved: 0 the tariff table, 1 the two weather years.
    int LabBalancePage=0;
    double LabPrice=-1.;
    int32 LabTrace=-1; // calculation sheet, never persisted
    bool TraceInput(APlayerController* PC);
    double LabYaw=0.,LabPitch=0.,LabZoom=1.,LabWait=0.;
    // Scroll offset of the quoted comparison. Never saved; zero on entry and exit.
    float PairLift=0.f;
    FVector2D LabPointer{0.,0.};
    bool LabPlan=false,LabBlueprint=false;
    int32 LabFloor=0;
    void LabView(bool Device,bool Plan=false,bool Blueprint=false);
    double EnvYaw=-90., EnvPitch=64., EnvZoom=1., EnvGrabZ=0.;
    FVector2D EnvCenter{}, EnvPointer{}, EnvOffset{};
    int EnvGrip=0;
    solar::TreeScale TreeSizing;
    solar::StepHold ParameterHold,KeyHold;
    FKey TreeSizeKey;
    FString EnvNote;
    int TigoPanel=0;
    bool TigoConfirm=false, UpgradeComparing=false;
    // The comparison opens on the two 3D views. Set when they could not be
    // prepared, so the figures alone are shown instead of asking each frame.
    bool UpgradePairFailed=false;
    // First page of Optimieren: the ways to change the system (SolarUpgradeWays.inl).
    bool UpgradeGuide=false;
    solar::auxiliary::Choice AuxiliaryChoice{};
    bool AuxiliaryOpen=false;
    int UpgradeChoice=0, UpgradeSpot=-1;
    int UpgradePlan=0, UpgradePanelSlot=0;
    bool BranchDraft=false;
    uint32 UpgradeRevision=0;
    bool UpgradeDragging=false;
    FVector2D UpgradePress{}, UpgradeOffset{};
    double UpgradeAngle=0., ShopYaw=0., ShopPitch=0., ShopZoom=1.;
    int ShopGrip=0;
    FVector2D ShopPointer{}, ShopPan{};
    void ResetShopView()
    {
        ShopGrip=0;
        ShopYaw=ShopPitch=0.;
        ShopZoom=1.;
        ShopPan=FVector2D::ZeroVector;
    }
    bool InspectTowers() const
    {
        const auto Stage=Session.upgrade.phase;
        return AppView==6 && !UpgradePlan && !UpgradeConfirm && !Session.cfg.hasACStore() && Session.cfg.storage()>0. &&
            (Stage==solar::UpgradePhase::Idle || Stage==solar::UpgradePhase::Done);
    }
    bool UpgradeConfirm=false, UpgradeError=false;
    int UpgradeTask=0;
    bool UpgradeWalking=false;
    double UpgradeT=0.;
    bool ReplacementSite() const
    {
        using JobPhase=solar::UpgradePhase;
        const auto& U=Session.upgrade;
        return AppView==6 && U.offer.includesMeter() &&
            (U.phase==JobPhase::Mail || U.phase>JobPhase::Isolate ||
             (U.phase==JobPhase::Isolate && (UpgradeTask>0 || UpgradeT>=.63)));
    }
    bool ShowingUpgrade() const
    {
        return Life.active && AppView==6;
    }
    int32 WeatherFX=0;
    int32 ActiveWeather() const { return Life.weatherHours()>0.?int32(Life.weatherTest()):WeatherFX; }
    bool WholeHouse=false;
    bool YardTop=false,YardInstall=false,YardBlueprint=false;
    int32 RoomMap=0;
    float YardPlanWidth=1000.f;
    int32 YardGrip=0;
    FVector2D YardLast=FVector2D::ZeroVector, YardPan=FVector2D::ZeroVector;
    double LensMix=0., YardTurn=0.,YardLift=0., YardZoom=1.;
    void SetYardView(int32 Mode)
    {
        const bool AlreadyFlat=YardTop;
        WholeHouse=Mode==1; YardTop=Mode==2 || Mode==4; YardInstall=Mode==3; YardBlueprint=Mode==4;
        if(AlreadyFlat && YardTop) { YardGrip=0; return; }
        YardTurn=YardLift=0.; YardZoom=1.; YardGrip=0;
        YardPan=FVector2D::ZeroVector;
    }
    float RainLevel=0.f,FlakeLevel=0.f,DriftLevel=0.f,CloudLevel=0.f;
    solar::YardExposure YardMeter{};
    enum class Report : uint8 { Score, App, Months };
    Report ReviewPage=Report::Score;
    int32 ParkView=0, ParkBatch=1;
    double ParkTurn=0., ParkTilt=0., ParkZoom=1.;
    bool ParkDashboard() const
    {
        return !Life.active && !Session.editing && Session.cfg.park() &&
            (Session.step==solar::Step::Manage || (Session.finished() && Session.phone &&
             ReviewPage==Report::Score && !Session.review.compare));
    }
    bool FloorUp=false, ShowToday=false;
    // Off-screen replay pointers exist only in a save-free QA session.
    bool TourPointer=false;
    FVector2D TourPoint=FVector2D::ZeroVector;
    float TourPulse=0.f;
    void Household(APlayerController* PC,double Dt);
    double CarryAge=0.,PickupAge=1.,DropAge=1.;
    FRotator PickupLook=FRotator::ZeroRotator;
    FTransform DropStart=FTransform::Identity;
    bool InFocus = false, Inspect = false, Paused = false;
    bool RadioPlaying=false,RadioFailed=false;
    int32 RadioLevel=3, RadioSong=0;
    bool RadioList=false,RadioLoading=false;
    void ApplyAudioSettings();
    void ToggleSettingsRadio();
    solarsettings::Preferences Settings;
    solarintro::Guide FirstGuide;
    solarintro::Progress LastGuide;
    solarintro::Page FirstTopic() const;
    solarintro::Path GuideTargets(const solarfront::DockPlan& Dock) const;
    bool FirstInput(APlayerController* PC);
    bool SettingsOpen=false, SettingsWriteFailed=false, InfoOpen=false, InfoDirect=false;
    bool LanguageOpen=false, LanguageDirect=false;
    int32 LanguageFocus=0;
    int32 SettingsRow=0;
    bool EcoGraphics() const { return GraphicsProfile.IsValid() && Settings.quality==0; }
    bool SavePreferences();
    bool LoadPreferences();
    FString Notice;
    FString PlanLeadText;
    float NoticeTime = 0.f;
    // A short overview only on the two explicit crew shortcuts.
    double ArrayReveal=0.;
    bool ShowingArray() const { return ArrayReveal>.28; }
    bool HideFrameHud() const { return CaptureIndex>=0 && !CaptureWithHud; }
private:
    TSharedPtr<FStreamableHandle> CrewAssets;
    int32 LastCover=0;
    int CarStamp=-1;
    TArray<uint8> RadioPCM;
    int32 RadioHead=0,RadioTicket=0,RadioLoaded=-1;
    void TuneRadio();
    void SetRadioPlaying(bool Enabled,int32 Song=-1);
    solar::sounds::Frame SoundFrame() const;
    void DispatchFeedback(const solar::sounds::Frame& Before);
    void StopFeedback();
    void PlacementFeedback(bool Success);
    solar::sounds::Cue LastEffect{},PlacementEffect{};
    double LastFeedback=-1.;
    TSharedPtr<struct FSolarGraphics> GraphicsProfile;
    TSharedPtr<struct FSolarLightProbe, ESPMode::ThreadSafe> LightProbe;
    solarsettings::Preferences SavedPreferences;
    FString PreferencesFile;
    int32 SettingsDrag=-1;
    bool SettingsCursor=false,SettingsGuard=false,SettingsEcoOverride=false;
    void ApplyRendering(const TCHAR* Trigger);
    bool SettingsInput(APlayerController* PC);
    void RadioQueue();
    bool UpdateRadio(APlayerController* PC);
    int64 LastInterior=-1;
    solar::V IndoorMachine;
    FVector2D FreightSample=FVector2D(-1.,-1.);
    FVector FreightAim=FVector::ZeroVector;
    FVector2D FreightTouch=FVector2D::ZeroVector;
    double FreightDistance=0., FreightYaw=0., FreightTilt=0., FreightZoom=1., FreightPinch=0.;
    bool FreightDragging=false, FreightFinger=false;
    double FreightReturn=0.;
    double InspectZoom=1., InspectPitch=0.;
    // Independent indoor orbit. Never reuse the roof or walk camera input.
    double RoomYaw=0., RoomTilt=0., RoomScale=1., RoomDt=0.;
    bool RoomDrag=false;
    FVector2D RoomStart=FVector2D::ZeroVector;
    int32 RoomStorey=-1;
    FVector RoomAim=FVector::ZeroVector;
    double RoomDistance=0., RoomBearing=0., RoomElevation=0.;
    void RoomCamera();
    void UpdateInstallView(APlayerController* PC);
    float ViewFade=1.f;
    float RackFov=87.f;
    float JointAge=1.f;
    double JointPan=0., JointTilt=0., JointLens=1., JointLensGoal=1.;
    bool RackLens=false;
    FVector ViewOrigin=FVector::ZeroVector;
    FRotator ViewRotation=FRotator::ZeroRotator;
    bool Dragging=false, Nudging=false, EditorCursor=false;
    solar::PanelMotion PanelMove{};
    FVector DragPoint=FVector::ZeroVector, DragNormal=FVector::UpVector;
    solar::Anchor DragOffset{};
    double PlanZoom=1., PlanOrbit=0., PlanAngle=0., PlanSpan=0.;
    FVector ZoomCenter=FVector::ZeroVector;
    double Heading=0., Elevation=0., Phase=0., Orbit=0.;
    double WalkPhase=0., Bob=0.;
    bool Configured=false;
    Page WalletOrigin=Page::Home;
    float LastMenuX=-1.f, LastMenuY=-1.f;
    void OpenWallet();
    void ReturnToMenu();
    bool CanSave=true;
    solar::archive::Bytes CareerSnapshot;
    bool DialDrag=false, BudgetDrag=false;
    TSharedPtr<struct FSolarTour> Tour;
    bool StartTour();
    void TickTour(APlayerController* PC);
    void SetFunds(int Cents);
    FString CaptureLabel; int32 CaptureGroup=0, CaptureIndex=-1, CaptureLimit=0, StableFrames=0;
    float CaptureFov=0.f;
    float CaptureFocus=0.f, ArrayFocus=0.f;
    double CaptureStart=0., ReadySince=0.;
    bool CaptureWithHud=false, CaptureEnded=false;
    FString CaptureFolder, CaptureFile, CaptureReport, MissingMaterials;
    bool StartCapture();
    void SetCaptureFrame();
    void StudyFrame();
    void TickCapture();
    void StopCapture(const TCHAR* Error=nullptr);
    void ReadProgress();
    void StoreProgress();
    void ExportTourProject();
    void ResetMenu(int Job=-1);
    void StartLevel(const solar::Farm* Resume=nullptr);
    void Focus();
    bool DirectHouse=false, StudioRoomDirty=true, StudioFacadeDirty=true, StudioReverse=false;
    double StudioTilt=0.;
    FVector2D StudioPointer=FVector2D(-1.,-1.);
    void RefreshHouseModel();
    void StudioInput(APlayerController* PC,float X,float Y,bool Cursor);
    void StudioCamera(bool Indoor,solar::Face Floor);
    void Rebuild();
    void UpdateFreight();
    void InspectFreight(APlayerController* PC,double Dt);
    void PrepareCrew();
    void ClearFreight();
    void EditEnvironment(APlayerController* PC);
    bool ScaleTreeInput(APlayerController* PC,float X,float Y,bool Cursor,bool View,bool DraftMode);
    void Animate();
    void Message(const TCHAR* What);
    void Config(APlayerController* PC);
    int RepeatStep(APlayerController* PC,int Arrow,int MaxJump=1);
    void Design(APlayerController* PC,double Dt);
    void FramePlan(solar::Face Face);
    void PlanningCamera();
    void ParkCamera();
    void ParkInput(APlayerController* PC,double Dt);
    void Play(APlayerController* PC, double Dt);
};

UCLASS()
class SOLARWERK_API ASolarHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    float Unit=1.f, LeftMargin=0.f, TopMargin=0.f;
    float HotX=-1.f, HotY=-1.f;
    void Hover(float X,float Y,float W,float H,float Radius=9.f);
    UPROPERTY(Transient) TObjectPtr<class UFont> RuntimeFace;
    int32 DisplayLanguage=0;
    TMap<FString,FString> DisplayLabels;
    void LanguageChip(const solarfront::Rect& Bounds,int Language,bool Focused);
    void DrawFace(float X,float Y,const FString& Value,float Height,const FLinearColor& Tint,
                  float Width,bool Center,int Weight);
    float FaceWidth(const FString& Value,float Height,int Weight);
    // Extra letter spacing of the next captions, in 1/1000 em. Small upper-case labels.
    int32 FaceTracking=0;
    void HandsetStatus(float Right,float Mid,float Size,const FLinearColor& Tint,const FLinearColor& Back,bool Wifi,float Charge);
    FString Local(const FString& Value);
    void HomeSheet(const ASolarPawn& Pawn);
    void ArrayMap(const solar::Build& B,bool Technical,float X,float Y,float W,float H,float Zoom=1.f,
                  float PanX=0.f,float PanY=0.f,float Interior=0.f,float FocusX=0.f,float FocusY=0.f);
    void FloorView(const solar::Build& B,const solar::Life* L,solar::Face Floor,bool Technical,float X,float Y,float W,float H);
    UPROPERTY(Transient) TArray<TObjectPtr<class UTexture2D>> GuidePhotos;
    UPROPERTY(Transient) TArray<TObjectPtr<class UTexture2D>> LibraryPhotos;
    void FirstPanel(const ASolarPawn& Pawn);
    void BrandMark(float X,float Y,float Scale);
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> FlowDay;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> FlowNight;
    void Box(float X, float Y, float W, float H, const FLinearColor& Color);
    void Round(float X,float Y,float W,float H,float Radius,const FLinearColor& Color);
    void Shade(float X,float Y,float W,float H,const FLinearColor& From,const FLinearColor& To);
    void Arrow(float X,float Y,float R,const FLinearColor& Tint,bool Left=false);
    void Coin(float X,float Y,float R,const FLinearColor& Tint);
    void Typeface(float X,float Y,const FString& Value,float Height,const FLinearColor& Tint,
                  float Width,bool Center,int Weight);
    void Line(float X1, float Y1, float X2, float Y2, float Weight, const FLinearColor& Color);
    void Label(float X, float Y, const FString& Value, float Height, const FLinearColor& Color,
               float Width=0.f, bool Center=false);
    void Compass(const ASolarPawn& Pawn);
    void StageBar(const ASolarPawn& Pawn);
    void ParkPanel(const ASolarPawn& Pawn);
    void LifeScreen(const ASolarPawn& Pawn);
    void InvestmentPreview(const ASolarPawn& Pawn);
    void InvestmentPanel(const ASolarPawn& Pawn);
    void UpgradeReturns(const ASolarPawn& Pawn);
    void UpgradeComparison(const ASolarPawn& Pawn);
    void UpgradeFigures(const ASolarPawn& Pawn,double GainBefore,double GainAfter,int OfferBefore,int OfferAfter);
    void OptimizerReturns(const ASolarPawn& Pawn,const solar::TigoOffer& Offer);
    void ApplianceReturns(const ASolarPawn& Pawn);
    void StartTimePanel(const ASolarPawn& Pawn);
    void CityPanel(const ASolarPawn& Pawn);
    void TestBenchPanel(const ASolarPawn& Pawn);
    void TracePanel(const ASolarPawn& Pawn);
    void ACLimitPanel(const ASolarPawn& Pawn);
    void ArchivePanel(const ASolarPawn& Pawn);
    void MaterialsPanel(const ASolarPawn& Pawn);
    void GaragePanel(const solar::Life& L);
    void UpgradePanel(const ASolarPawn& Pawn);
    void EnvironmentPanel(const ASolarPawn& Pawn);
    void ModulePanel(const ASolarPawn& Pawn);
    void Menu(const ASolarPawn& Pawn);
    void Home(const ASolarPawn& Pawn);
    void SettingsPanel(const ASolarPawn& Pawn);
    void Wallet(const ASolarPawn& Pawn);
    void Designer(const ASolarPawn& Pawn);
    void MeterSetup(const ASolarPawn& PlayerView);
    void CableStation(const ASolarPawn& PlayerView);
    void AccessGuide(const ASolarPawn& PlayerView);
    void OrderSheet(const ASolarPawn& Pawn);
    void Delivery(const ASolarPawn& Pawn);
    void Celebrate(const ASolarPawn& Pawn);
    void Phone(const ASolarPawn& Pawn);
    void FlowDiagram(const ASolarPawn& PlayerView,bool Offline);
    void FlowPlot(const ASolarPawn& PlayerView);
    void TimePanel(const ASolarPawn& Pawn);
    void ScoreCard(const ASolarPawn& Pawn);
    void Chip(float X,float Y,float W,float H,const FString& Title,bool Primary=false,bool Selected=false);
    void Compare(const ASolarPawn& Pawn);
    void Guide(const ASolarPawn& Pawn);
};
