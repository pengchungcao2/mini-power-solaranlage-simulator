#include "SolarTestBench.h"
#include "SolarReserveDisplay.h"
#include "SolarShopStatus.h"
#include "SolarTrialAC.h"
#include "Components/DirectionalLightComponent.h"
#include "SolarRuntime.h"
#include "SolarLook.h"
#include "SolarLabDaylight.inl"
#include "SolarLabControls.h"
#include "SolarRoomUI.h"
#include "SolarCalculation.h"
#include "SolarTariffPlan.h"
#include "Async/Async.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Misc/ConfigCacheIni.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include <cstddef>
#include <cstring>

class URectLightComponent;
extern URectLightComponent* SolarPreviewRig(ASolarSet&,const FRotator&,const FVector&,double,double);
extern void SolarPreviewMeter(FPostProcessSettings&);
extern void SolarArrayFrame(const solar::Build& B,FVector& Center,double& Distance);

namespace solartestui
{
// When expanded, keep the per-column reset immediately to the right of the limit.
constexpr Rect acLimit(int Col,bool Expanded)
{ return {left(Col)+(Expanded?177.f:303.f),213,142,34}; }
static_assert(before(acLimit(0,true),restore(0)) && above(acLimit(0,false),control(0,1,0)));
FVector Point(solar::V P){return FVector(P.x,P.y,P.z);}
void ReleaseView(TObjectPtr<USceneCaptureComponent2D>& Camera,TObjectPtr<ASolarSet>& Model,
                 TObjectPtr<UTextureRenderTarget2D>& Image)
{
    if(Camera) { Camera->TextureTarget=nullptr; Camera->DestroyComponent(); }
    if(Model) Model->Destroy();
    Camera=nullptr; Model=nullptr; Image=nullptr;
}
FString Stamp(int Y,int M,int D,double Hour)
{
    const int Minute=FMath::Clamp(int(Hour*60.+.00001),0,1439);
    return FString::Printf(TEXT("%02d.%02d.%04d   %02d:%02d"),D,M,Y,Minute/60,Minute%60);
}
FString CycleText(const solar::TestBench::StorageCycle& Rate)
{
    // A lab reference measured from the PV input to the AC side is the storage path.
    const bool AC=Rate.calibrated?Rate.reference[0]=='A':Rate.source!=solar::TestBench::StorageCycle::Standard &&
        !FCStringAnsi::Strstr(Rate.reference,"DC-AC");
    return FString(AC?TEXT("AC-Rundlauf   "):TEXT("Speicherpfad   "))+solarui::Num(Rate.roundTrip*100.,2)+TEXT(" %");
}

// What a column's equipment looks like to the tables. The lazy annual cache
// at the end of Build is left out, as in the forecast snapshot.
struct LayoutKey
{
    unsigned char Bytes[offsetof(solar::Build,cache)]{};
    explicit LayoutKey(const solar::Build& B) { std::memcpy(Bytes,&B,sizeof(Bytes)); }
    LayoutKey()=default;
    bool operator==(const LayoutKey& Other) const { return std::memcmp(Bytes,Other.Bytes,sizeof(Bytes))==0; }
};

// Data sheets of the three columns, rebuilt only when equipment changes.
const solar::labspecs::Sheet* LabSheets(const ASolarPawn& P)
{
    static solar::labspecs::Sheet Sheets[3];
    static LayoutKey Keys[3];
    static int Limits[3][5]{{-1,-1,-1,-9999,0},{-1,-1,-1,-9999,0},{-1,-1,-1,-9999,0}};
    const auto& Test=P.TestBench;
    for(int Col=0;Col<3;++Col)
    {
        const auto& B=Test.setup(Col);
        const LayoutKey Now(B);
        const auto& Result=Test.columns[Col];
        const int Watts=Result.ac,Top=Test.acMaximum(Col);
        // The storage cycle of the test and the outdoor temperature of the
        // running hour, in steps of a hundredth of a percent and half a degree.
        const double Trip=Result.wh?Result.cycle.roundTrip:-1.;
        const double Outdoor=FMath::RoundToDouble(Test.live(Col).batteryCelsius()*2.)*.5;
        const int TripKey=int32(FMath::RoundToInt(Trip*10000.)),HeatKey=int32(FMath::RoundToInt(Outdoor*2.));
        const int Requested=Result.policy==solar::Policy::Reserve?Test.live(Col).reservePercent:0;
        if(Now==Keys[Col] && Limits[Col][0]==Watts && Limits[Col][1]==Top && Limits[Col][2]==TripKey &&
           Limits[Col][3]==HeatKey && Limits[Col][4]==Requested) continue;
        Keys[Col]=Now;
        Limits[Col][0]=Watts; Limits[Col][1]=Top; Limits[Col][2]=TripKey; Limits[Col][3]=HeatKey;
        Sheets[Col]=solar::labspecs::sheet(B,Watts,Top,Trip,Outdoor);
        Limits[Col][4]=Requested;
        // The active range follows this column's policy. Line 14 remains
        // the equipment reference and need not equal the active reserve.
        if(Sheets[Col].cells[13].known && (Requested || B.hasAuxiliary()))
            Sheets[Col].cells[13].a=100.*solar::reserveui::limits(B.spec(),Requested).effective(Requested!=0);
    }
    return Sheets;
}
FString SheetText(const solar::labspecs::Line& Row,const solar::labspecs::Cell& Cell)
{
    using solar::labspecs::Form;
    using solarui::Num;
    if(!Cell.known) return TEXT("–");
    const auto Trim=[](double Value){ return Num(Value,FMath::IsNearlyEqual(Value,FMath::RoundToDouble(Value),1.e-6)?0:1); };
    switch(Row.form)
    {
        case Form::Count: return FString::FromInt(int32(FMath::RoundToInt(Cell.a)));
        case Form::Watts: return Num(Cell.a,0)+TEXT(" W");
        case Form::WattsFine: return Num(Cell.a,1)+TEXT(" W");
        case Form::Volts: return Trim(Cell.a)+TEXT(" V");
        case Form::VoltRange: return Trim(Cell.a)+TEXT("–")+Trim(Cell.b)+TEXT(" V");
        case Form::Amps: return Trim(Cell.a)+TEXT(" A");
        case Form::Percent: return Num(Cell.a,1)+TEXT(" %");
        case Form::PercentFine: return Num(Cell.a,2)+TEXT(" %");
        case Form::Celsius: return Num(Cell.a,1)+TEXT(" °C");
        case Form::PercentWhole: return Num(Cell.a,0)+TEXT(" %");
        case Form::PercentRange: return Trim(Cell.a)+TEXT("–")+Trim(Cell.b)+TEXT(" %");
        case Form::KWh: return Num(Cell.a,2)+TEXT(" kWh");
        case Form::MWh: return Num(Cell.a,1)+TEXT(" MWh");
        case Form::Years: return FString::Printf(TEXT("%d Jahre"),int32(FMath::RoundToInt(Cell.a)));
        case Form::Cycles: return FString::FromInt(int32(FMath::RoundToInt(Cell.a)));
        case Form::Size: return Trim(Cell.a)+TEXT(" × ")+Trim(Cell.b)+TEXT(" × ")+Trim(Cell.c)+TEXT(" cm");
    }
    return TEXT("–");
}

// The four tariffs for one column. Calculated on a pool thread from a copy
// of the column, so the HUD never waits. Nothing is shown from an older
// column: a result is used only while equipment, household, window and the
// temperature setting are the ones it was calculated for.
struct TariffSet
{
    solar::tariff::Year Plan[solar::tariff::planCount];
    // aWATTar once more under both kinds of weather year: 0 the five-year
    // mean of every date, 1 a single year with its bright and dull days.
    solar::tariff::Year Weather[2];
};
struct TariffKey
{
    LayoutKey Layout;
    std::vector<solar::TestBench::Load> Schedule;
    double Background=0.;
    bool Fine=solar::loadseconds::enabled();
    solar::loadseconds::Meter Meter=solar::loadseconds::meter();
    unsigned char Car[sizeof(solar::EVConfig)]{};
    int From=0,Until=0;
    double IdleGrid=0.,IdleBattery=0.;
    unsigned PowerVersion=solar::powercontrol::revision();
    bool Temperature=true,Active=false,SingleYear=false;
    bool operator==(const TariffKey& Other) const
    {
        return PowerVersion==Other.PowerVersion && Layout==Other.Layout && Background==Other.Background &&
               Fine==Other.Fine && Meter==Other.Meter && Schedule==Other.Schedule &&
               std::memcmp(Car,Other.Car,sizeof(Car))==0 && From==Other.From && Until==Other.Until &&
               IdleGrid==Other.IdleGrid && IdleBattery==Other.IdleBattery &&
               Temperature==Other.Temperature && Active==Other.Active && SingleYear==Other.SingleYear;
    }
};
const TariffSet* LabTariffs(const ASolarPawn& P,int Col)
{
    struct Slot
    {
        TariffKey Have,Asked;
        bool Ready=false;
        TFuture<TariffSet> Pending;
        TariffSet Value;
    };
    static Slot Slots[3];
    if(Col<0 || Col>=3) return nullptr;
    auto& S=Slots[Col];
    const auto& Test=P.TestBench;
    const auto& Home=Test.live(Col);
    TariffKey Now;
    Now.Layout=LayoutKey(Test.setup(Col));
    // Two appliance runs can have the same hourly Wh but overlap different
    // solar minutes. Include virtual loads and the charging window as well.
    Now.Background=Home.backgroundKWh();
    Now.Schedule.reserve(Test.loadCount());
    for(int I=0;I<Test.loadCount();++I) Now.Schedule.push_back(Test.loadAt(I));
    std::memcpy(Now.Car,&Home.ev.cfg,sizeof(Now.Car));
    Now.From=P.LabWindowFrom; Now.Until=P.LabWindowUntil;
    Now.Temperature=solar::storagecycle::temperatureEnabled();
    Now.Active=Home.active;
    Now.SingleYear=solar::weather::spread::enabled();
    // Standby of the unit from the device table, beside the bill.
    const auto Rest=solar::labspecs::standbyFor(Test.setup(Col));
    Now.IdleGrid=Rest.gridW; Now.IdleBattery=Rest.batteryW;
    if(S.Pending.IsValid())
    {
        if(!S.Pending.IsReady()) return nullptr;
        S.Value=S.Pending.Get();
        S.Pending.Reset();
        S.Have=S.Asked;
        S.Ready=true;
    }
    if(S.Ready && S.Have==Now) return &S.Value;
    S.Asked=Now;
    const solar::gridcharge::Window Window{P.LabWindowFrom,P.LabWindowUntil};
    S.Pending=Async(EAsyncExecution::ThreadPool,
        [Build=std::make_shared<const solar::Build>(Test.setup(Col)),House=std::make_shared<const solar::Life>(Home),Window,
         Idle=solar::tariff::Idle{Rest.gridW,Rest.batteryW},Single=Now.SingleYear]()
        {
            TariffSet Out;
            {
                // The table follows the year the game runs on.
                const solar::weather::spread::Own Kind(Single);
                for(int I=0;I<solar::tariff::planCount;++I)
                    Out.Plan[I]=solar::tariff::annual(*Build,*House,solar::tariff::Plan(I),Window,Idle);
            }
            Out.Weather[Single?1:0]=Out.Plan[0];
            {
                // The other kind of year on this thread alone.
                const solar::weather::spread::Own Kind(!Single);
                Out.Weather[Single?0:1]=solar::tariff::annual(*Build,*House,solar::tariff::Plan::Awattar,Window,Idle);
            }
            return Out;
        });
    return nullptr;
}

// 2025 tariff replay and the household's running bill have different
// baselines. Only the optional tariff line may use this result.
struct TariffPreview
{
    int Cents=0,Offer=-1;
};
TariffPreview PreviewTariff(const ASolarPawn& P,int Col)
{
    TariffPreview Result;
    const int Way=FMath::Clamp(P.LabStrategy[Col],0,solar::tariff::strategyCount-1);
    if(!solar::TestBench::smartTariffOn || !Way || !P.TestBench.columns[Col].wh) return Result;
    if(const auto* Sheet=LabTariffs(P,Col))
        for(int I=0;I<solar::tariff::planCount;++I)
        {
            const auto& Rate=Sheet->Plan[I];
            if(!Rate.valid || !Rate.supported) continue;
            const int Cents=FMath::RoundToInt(Rate.rows[Way].energy.savedEuro*100.);
            if(Result.Offer<0 || Cents>Result.Cents) Result={Cents,I};
        }
    return Result;
}
}

void ASolarPawn::LabView(bool Device,bool Plan,bool Blueprint)
{
    // The softboxes belong only to the isolated stage. Drop them with the
    // model, including on a direct switch to the blueprint or back to PV.
    if(LabDevice!=Device)
        for(int I=0;I<3;++I)
            solartestui::ReleaseView(LabCameras[I],LabModels[I],LabImages[I]);
    LabDevice=Device;
    LabPlan=Plan && !Device;
    LabBlueprint=LabPlan && Blueprint;
    if(!LabPlan) LabFloor=0;
    LabStats=false;
    LabDirty=7;
    LabDrag=-1;
    LabYaw=LabPitch=0.;
    LabZoom=1.;
    LabLight=-999;
}

// Both the comparison and archive fill the same opaque 1440 x 810 area.
// The comparison uses independent capture cameras. Omit only the covered
// player view and resume rendering on the very frame an overlay closes.
// Wider/narrower windows still show the world in their margins.
void ASolarPawn::LabBackdrop(APlayerController* PC)
{
    UGameViewportClient* Covered=nullptr;
    if(PC && (AppView==8 || AppView==9) && !SettingsOpen && !StartTime.open && CityChoice<0 && CaptureIndex<0 && !MaterialsOpen)
    {
        static const bool ShowWorld=FParse::Param(FCommandLine::Get(),TEXT("SolarLabShowWorld")) ||
            FParse::Param(FCommandLine::Get(),TEXT("SolarLabBaseline"));
        const auto* HUD=PC->GetHUD();
        int32 W=0,H=0;
        PC->GetViewportSize(W,H);
        if(!ShowWorld && W>0 && W*9==H*16 && HUD && HUD->bShowHUD && HUD->IsA<ASolarHUD>())
            Covered=GetWorld()->GetGameViewport();
    }
    if(Covered==LabCovered.Get()) return;
    if(auto* Previous=LabCovered.Get()) Previous->bDisableWorldRendering=false;
    LabCovered.Reset();
    if(Covered && !Covered->bDisableWorldRendering)
    {
        Covered->bDisableWorldRendering=true;
        LabCovered=Covered;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("SolarPerf")))
        UE_LOG(LogTemp,Display,TEXT("SolarPerf lab covered=%d"),int32(LabCovered.IsValid()));
}

// Keep only equipment keys in a local preference; no customer load data
// and no changes to the archive, profile, coins or unlock bits.
static FString ComparisonPath(const solar::TestBench& Bench,const FString& Root)
{
    const auto& B=Bench.originalSetup();
    return Root/FString::Printf(TEXT("Config/Comparison/%d-%d-%d-%d.txt"),
        B.unit,B.count,B.watts(),int(B.tigoMask!=0));
}

void ASolarPawn::LoadLabList()
{
    LabPicker.close();
    TestBench.filterChoices(Library.keys);
    // A standalone fence inverter cannot be paired with the 500 Wp
    // garden example. Switch the demo to the matching flexible kit.
    if(TestBench.demo && TestBench.noMatch() && TestBench.panels()<=2 &&
       (Library.equipmentMask() & (std::uint64_t{1}<<(TestBench.panels()==1?solar::hms400:solar::bdm600x))))
    {
        auto Fence=Session.cfg;
        Fence.site=solar::Site::Fence;
        Fence.panel=3;
        TestBench.open(Fence,Session.settledPolicy,Life,true,TestBench.previousView,TestBench.panels(),
                       TestBench.city(),TestBench.days,TestBench.practice(),true);
        TestBench.filterChoices(Library.keys);
    }
    std::vector<std::string> Keys;
    const bool Replay=CaptureGroup==12 && CaptureIndex==31;
    if((CaptureIndex<0 && !Tour) || Replay)
    {
        const auto Path=ComparisonPath(TestBench,Replay?CaptureFolder:FPaths::ProjectSavedDir());
        TArray<FString> Rows;
        if(FFileHelper::LoadFileToStringArray(Rows,*Path))
            for(const auto& Entry:Rows) Keys.emplace_back(TCHAR_TO_UTF8(*Entry));
    }
    LabList.reset(TestBench,Keys);
}

bool ASolarPawn::SaveLabList()
{
    const bool Replay=CaptureGroup==12 && CaptureIndex==31;
    if((CaptureIndex>=0 || Tour) && !Replay) return true;
    const auto Target=ComparisonPath(TestBench,Replay?CaptureFolder:FPaths::ProjectSavedDir());
    FString Data;
    for(int I=0;I<LabList.size;++I)
    {
        const auto Token=solar::ComparisonList::key(TestBench,LabList.items[I]);
        Data+=UTF8_TO_TCHAR(Token.c_str());
        Data+=TEXT("\n");
    }
    auto& Files=IFileManager::Get();
    const auto Tmp=Target+TEXT(".tmp");
    const auto Dir=FPaths::GetPath(Target);
    return (Files.DirectoryExists(*Dir) || Files.MakeDirectory(*Dir,true)) &&
        FFileHelper::SaveStringToFile(Data,*Tmp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) &&
        Files.Move(*Target,*Tmp,true);
}

void ASolarPawn::OpenTestBench()
{
    if(AppView==8) return;
    PairLift=0.f;
    // The upgrade screen has already prepared the two quoted systems.
    if(!UpgradeComparing)
    {
        TestBench.setLabPasses(Profile);
        TestBench.openSession(Session,Life,AppView);
        LoadLabList();
    }
    // Daily credits increase the available balance, never reduce the
    // invoiced cost of the system, its deliveries or later upgrades.
    LabPrice=TestBench.demo?solar::economics::estimate(TestBench.originalSetup()):
        solar::meterprice::missingCost(Session)?-1.:
        (Session.receipt.total+Session.upgrade.spentCents)*.01;
    AppView=8;
    NoticeTime=0.f;
    LabSetup=true;
    LabAdvanced=false;
    LabTrace=-1;
    LabJumped=false;
    for(int& Station:LabStation) Station=0;
    LabView(UpgradeComparing && UpgradePlan!=solar::movePanelScreen && TestBench.setup(0).count==TestBench.setup(1).count &&
        TestBench.setup(0).tigoMask==TestBench.setup(1).tigoMask);
}

void ASolarPawn::CloseLab()
{
    LabTrace=-1;
    PairLift=0.f;
    LabLoads.close();
    LabPicker.close();
    LabMeter.Close();
    ACLane=-1;
    TestBench.cancelAC();
    for(int I=0;I<3;++I)
        solartestui::ReleaseView(LabCameras[I],LabModels[I],LabImages[I]);
    if(LabFill) { LabFill->DestroyComponent(); LabFill=nullptr; }
    if(LabBuilding) LabBuilding->Destroy();
    if(LabTrees) LabTrees->Destroy();
    LabBuilding=nullptr; LabTrees=nullptr;
    AppView=TestBench.previousView;
    // The main simulation's clock, camera and energy counters never leave the session.
    Yard->TimeOfDay(Session,&Life,Life.active && AppView==1,ShowingUpgrade(),RainLevel,FlakeLevel,CloudLevel,
        solar::render::morningMist(Life,solar::energy::Irradiance(ActiveWeather())));
    const auto SunVector=Life.active?Life.sun():Session.review.sun();
    const float Sunset=solarlook::FDayGrade::At(float(SunVector.up),float(SunVector.west)).Gold*
        (1.f-solar::render::Sky(RainLevel,FlakeLevel,CloudLevel).cloud);
    Yard->SurfaceWeather(RainLevel,DriftLevel,FlakeLevel,CloudLevel,Sunset);
}

// The roof and neighbourhood are common to all variants. Each distinct
// installation owns one camera and texture, including during linked orbits.
// There is no second map, world tick or browser instance.
void ASolarPawn::UpdateLab(double Dt)
{
    using solartestui::Point;
    if(TestBench.noMatch() || LabTrace>=0 || LabLoads.open() || LabPicker.open() || LabMeter.Visible || CityChoice>=0) return;
    // Show the exact destination on the click frame, even at maximum speed.
    if(!StartTime.open && !LabJumped && ACLane<0) TestBench.tick(Dt);
    LabJumped=false;
    LabWait+=Dt;
    if(LabStats || LabPlan) return;
    // The unattended A/B run can request the previous full-size triple pass.
    static const bool Compare=FParse::Param(FCommandLine::Get(),TEXT("SolarLabBaseline"));
    const bool Baseline=Tour && Compare;
    int32 W=0,H=0;
    if(!Baseline)
        if(auto* PC=Cast<APlayerController>(GetController())) PC->GetViewportSize(W,H);
    // The three views are drawn smaller than they are rendered. Quarter
    // steps keep the shown size an exact divisor of the target.
    const int Sharp=FMath::Clamp(FMath::RoundToInt(solarlook::Scene.LabScale*4.f),4,12);
    // FinalColorLDR is a display image. An sRGB texture decodes it once
    // before HUD composition. A linear texture would brighten the shadows twice.
    // Leave explicit camera overrides available for the render diagnostics.
    static const bool CustomMeter=[]()
    {
        int32 Value=0;
        return GConfig->GetInt(TEXT("Solarwerk"),TEXT("LabAuto"),Value,GGameIni) && Value==1;
    }();
    const int32 Encoding=solarlook::Scene.LabGamma;
    const auto Format=Encoding==1?RTF_RGBA8_SRGB:RTF_RGBA8;
    const bool Reformat=LabImages[0] && LabImages[0]->RenderTargetFormat!=Format;
    const int Allocated=LabImages[0]?LabImages[0]->SizeY*4/Sharp:0;
    const auto Extent=solar::TestBench::previewSize(W,H,Allocated);
    const bool Resize=Allocated && Allocated!=Extent.height;
    const auto& Clock=TestBench.live();
    const int Light=LabDevice?0:solar::render::comparisonLight(Clock);
    // Orbit/zoom changes invalidate the camera immediately. Only clock-driven
    // updates are rate-limited, including when all three devices differ.
    if(!LabDirty && !Resize && !Reformat && LabLight!=-999 && (LabLight==Light || LabWait<.12)) return;
    const bool Measure=Tour && (LabDirty || Resize);
    const double Started=Measure?FPlatformTime::Seconds():0.;
    LabWait=0.;
    LabLight=Light;
    const auto& Base=TestBench.setup(0);
    auto Copy=MakeUnique<solar::Game>();
    Copy->cfg=Base;
    Copy->index=Base.count;
    Copy->step=solar::Step::Finish;
    Copy->links=Copy->routeCount();
    if(LabSetup && !LabDevice)
    {
        if(!LabBuilding) LabBuilding=GetWorld()->SpawnActor<ASolarSet>();
        if(!LabTrees) LabTrees=GetWorld()->SpawnActor<ASolarSet>();
        LabBuilding->Environment(Base);
        LabTrees->Additions(*Copy);
        LabSetup=false;
    }
    // Installed panels follow the test clock. Isolated hardware uses the
    // same static key, three boxes, strip and meter as the library viewer.
    const auto Conditions=solar::render::conditions(Clock,Base.city,Clock.weatherTest());
    const float MistInput=solar::render::morningMist(Clock,Clock.weatherTest());
    Yard->TimeOfDay(*Copy,&Clock,false,LabDevice,Conditions.rain,Conditions.flakes,Conditions.cloud,MistInput);
    const auto SunVector=Clock.sun();
    const auto LightPhase=solarlook::FDayGrade::At(float(SunVector.up),float(SunVector.west));
    const float Sunset=LightPhase.Gold*Conditions.dry();
    if(!LabDevice) Yard->SurfaceWeather(Conditions.rain,Conditions.cover,Conditions.flakes,Conditions.cloud,Sunset);
    if(!LabDevice)
        for(auto* Part:{LabBuilding.Get(),LabTrees.Get()})
            if(Part)
            {
                Part->SurfaceWeather(Conditions.rain,Conditions.cover,Conditions.flakes,Conditions.cloud,Sunset);
                Part->Interior(Yard->DuskLevel(),LightPhase.Blue);
            }
    // Honour the explicit lab setting. Otherwise allow the dawn veil
    // only while the shared sun model is actually rendering it.
    static const bool ExplicitFog=[]()
    {
        int32 Value=0;
        return GConfig->GetInt(TEXT("Solarwerk"),TEXT("LabFog"),Value,GGameIni) && Value>=0 && Value<=1;
    }();
    const float Moisture=ExplicitFog && !solarlook::Scene.LabFog?0.f:MistInput;
    const bool ShowFog=!LabDevice && (LightPhase.Dawn>0.f && Moisture>0.f) &&
        !(CaptureGroup==6 && (CaptureLabel==TEXT("06-no-fog") || CaptureLabel==TEXT("06-neither")));
    // Off-screen comparison cameras do not receive the main viewport's sky bounce.
    if(!LabFill)
    {
        LabFill=NewObject<UDirectionalLightComponent>(this);
        LabFill->SetMobility(EComponentMobility::Movable);
        LabFill->SetCastShadows(false);
        LabFill->SetAtmosphereSunLight(false);
        // Near neutral: the blue fill laid a cool veil over the whole view.
        LabFill->SetLightColor(FLinearColor(.95f,.97f,1.f));
        LabFill->RegisterComponent();
    }
    // Do not move an environmental light when the user orbits the roof.
    LabFill->SetWorldRotation(FRotator(-47.,24.,0.));
    // The three isolated views have no sky bounce to balance a strong fill;
    // above 1.10 the tiles and modules wash out.
    // Adapt to a dark sky without scaling the artificial roof fill with it.
    const float NightStops=3.5f*LightPhase.Dark;
    const float Fill=FMath::Lerp(7000.f,3400.f,Yard->DuskLevel())*std::exp2(-NightStops);
    LabFill->SetIntensity((LabDevice?0.f:Fill)*FMath::Min(solarlook::Scene.SkyGain,1.10f)*solarlook::Scene.LabFill);
    // Diagnostic ablation on offscreen QA captures only.
    if(CaptureGroup==6 && (CaptureLabel==TEXT("06-no-fill") || CaptureLabel==TEXT("06-neither")))
        LabFill->SetIntensity(0.f);
    int Captures=0;
    int Sources[3]{-1,-1,-1};
    for(int I=0;I<(TestBench.upgradeView()?2:3);++I)
    {
        const int Source=Baseline?I:TestBench.renderSource(I);
        Sources[I]=Source;
        if(Source>=0 && Source<I && LabImages[Source])
        {
            if(LabCameras[I]) solartestui::ReleaseView(LabCameras[I],LabModels[I],LabImages[I]);
            LabImages[I]=LabImages[Source];
            continue;
        }
        const auto& B=TestBench.setup(I);
        // A changed earlier column can split a previously shared view even
        // when there was no edit to this column. Rebuild before first capture.
        if(Reformat && LabCameras[I]) solartestui::ReleaseView(LabCameras[I],LabModels[I],LabImages[I]);
        const bool NewView=!LabCameras[I];
        if(NewView)
        {
            LabImages[I]=NewObject<UTextureRenderTarget2D>(this);
            auto* Texture=LabImages[I].Get();
            Texture->RenderTargetFormat=Format;
            Texture->TargetGamma=Encoding==0?2.2f:0.f;
            Texture->ClearColor=FLinearColor(.025f,.055f,.085f);
            Texture->InitAutoFormat(Extent.width*Sharp/4,Extent.height*Sharp/4);
            Texture->UpdateResourceImmediate(true);
            LabCameras[I]=NewObject<USceneCaptureComponent2D>(this);
            auto* Camera=LabCameras[I].Get();
            Camera->bCaptureEveryFrame=false;
            Camera->bCaptureOnMovement=false;
            Camera->bAlwaysPersistRenderingState=true;
            Camera->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
            Camera->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
            Camera->TextureTarget=Texture;
            Camera->FOVAngle=53.f;
            Camera->ShowFlags.SetMotionBlur(false);
            Camera->ShowFlags.SetTemporalAA(false);
            Camera->ShowFlags.SetDepthOfField(false);
            Camera->PostProcessBlendWeight=1.f;
            Camera->RegisterComponent();
            LabModels[I]=GetWorld()->SpawnActor<ASolarSet>();
            LabModels[I]->EquipmentFinish=true;
        }
        else if(Resize) LabImages[I]->ResizeTarget(Extent.width*Sharp/4,Extent.height*Sharp/4);
        auto* Camera=LabCameras[I].Get();
        Camera->ShowFlags.SetFog(ShowFog);
        Camera->ShowFlags.SetVolumetricFog(ShowFog);
        if(NewView || (LabDirty&(1<<I)))
        {
            Copy->cfg=B;
            Copy->index=B.count;
            Copy->links=Copy->routeCount();
            if(LabDevice) LabModels[I]->LabProduct(*Copy);
            else LabModels[I]->Installation(*Copy);
            Camera->ClearShowOnlyComponents();
            if(!LabDevice)
            {
                Camera->ShowOnlyActorComponents(LabBuilding);
                Camera->ShowOnlyActorComponents(LabTrees);
            }
            Camera->ShowOnlyActorComponents(LabModels[I]);
        }
        FVector Center;
        double Distance=0.;
        FQuat Frame=FQuat::Identity;
        if(LabDevice)
        {
            double Height=B.stringInverter()?117.:B.storage()>0.?78.:69.;
            for(int N=0;N<B.stationCount();++N)
            {
                const int Pack=B.stationPack(N);
                if(Pack>=0 && Pack<solar::storagePackCount)
                    Height=FMath::Max(Height,78.+solar::packPitch(Pack)*B.stationPacks(N));
            }
            if(B.solarbankMax())Height=B.equipmentHeight(0)+8.;
            if(B.luna())Height=FMath::Max(78.,B.lunaHeight()+8.);
            const double Bank=B.stationOffset(B.luna()?1:B.stationCount()-1);
            Center=Point(B.unitAt(0.,Bank*.5,Height*.49));
            Frame=FRotator(B.unitInclination(),0.,0.).Quaternion();
            Distance=FMath::Max(Height*2.35,(FMath::Abs(Bank)+112.)*1.25);
            if(B.hasACStore())
            {
                const int Heads=solar::streamACHeads(B.acStore);
                const double Spread=27.5*std::max(0,Heads-1);
                const double Left=std::min({0.,Bank,double(B.acStoreOffset)-Spread});
                const double Right=std::max({0.,Bank,double(B.acStoreOffset)+Spread});
                const int Stack=Heads?solar::streamPacksAt(B.acStore,B.packs,0):B.packs;
                double Span=70.+Stack*solar::packPitch(B.pack);
                if(B.solarbankMaxACStore())
                {
                    // The AC tower sits at grade even below a wall-mounted
                    // inverter. Fit both enclosures into the inspection view.
                    const double Plinth=B.acAt(0.,0.,0.).z,Micro=B.unitPos().z;
                    const double Low=std::min(Plinth,Micro);
                    Span=std::max(Plinth+B.equipmentHeight(solar::acrack::acTower),Micro+75.)-Low;
                    Center=Point(B.acAt(0.,(Left+Right)*.5-B.acStoreOffset,Low-Plinth+Span*.5));
                }
                else Center=Point(B.unitAt(0.,(Left+Right)*.5,Span*.5));
                Distance=FMath::Max(Span*2.65,(Right-Left+102.)*1.19);
            }
            if(const auto* Model=B.labModel())
            {
                const double Tray=Model->coupling==1?(B.unit==6?3.5:18.):8.;
                Center=Point(B.unitAt(Model->wh?0.:15.-Model->depth*.5,0.,Model->wh?Tray+Model->height*.5:44.));
                Distance=Model->wh?FMath::Max(104.,Model->height*2.85):73.;
                if(solar::trialac::connected(B))
                {
                    // Keep the PV host and its separate AC cabinet in frame.
                    const double Cabinet=solar::trialac::offset(B);
                    const std::string_view Key=Model->key;
                    const int Heads=Key=="streamac5000x2"?2:Key=="streamac5000x3"?3:1;
                    const double Spread=27.5*(Heads-1);
                    const int Stack=(B.packs+Heads-1)/Heads;
                    const double Span=FMath::Max(78.,Tray+Model->height+Stack*solar::packPitch(B.pack)+8.);
                    const double Left=std::min({0.,Bank,Cabinet-Spread}),Right=std::max({0.,Bank,Cabinet+Spread});
                    Center=Point(B.unitAt(0.,(Left+Right)*.5,Span*.49));
                    Distance=std::max({Distance,(Right-Left+102.)*1.19,Span*2.35});
                }
            }
        }
        else
        {
            SolarArrayFrame(B,Center,Distance);
        }
        if(LabDevice)
        {
            // The camera show-list filters meshes, not all local lights.
            // Physically separate the columns so changing B cannot re-light A.
            const FVector Pivot(0.,(I-1)*30000.,6000.);
            LabModels[I]->SetActorLocation(Pivot-Center);
            Center=Pivot;
            if(NewView || (LabDirty&(1<<I)))
                SolarPreviewRig(*LabModels[I],Frame.Rotator(),Center,Distance/2.5,-35.);
        }
        // A straight-on elevation keeps wall and balcony panels visible in the plan.
        Camera->ProjectionType=LabPlan?ECameraProjectionMode::Orthographic:ECameraProjectionMode::Perspective;
        if(LabPlan)
        {
            Camera->OrthoWidth=float(Distance*LabZoom);
            if(!B.vertical()) Center.Z-=.064*Distance;
        }
        const double Requested=(LabDevice?21.:B.vertical()?14.:30.)+LabPitch;
        const double Elev=LabPlan?(B.vertical()?0.:89.99):FMath::Clamp(Requested,4.,86.);
        const auto Angle=FRotator(Elev,180.+(LabPlan?0.:LabDevice?-22.:11.)+LabYaw,0.);
        const auto From=Center+Frame.RotateVector(Angle.Vector())*(Distance*LabZoom);
        auto Gaze=(Center-From).Rotation();
        if(!LabDevice && !LabPlan)
        {
            if(Requested<4.) Gaze.Pitch=FMath::Min(88.,Gaze.Pitch+4.-Requested);
            // The moon can rise after the installation has been cached.
            // Include the live sky without duplicating any of the yard geometry.
            for(const FName Tag:{FName(TEXT("SolarSkyDome")),FName(TEXT("SolarLunarDisc"))})
                if(auto* Part=Yard->FindComponentByTag<UStaticMeshComponent>(Tag))
                    Camera->ShowOnlyComponents.AddUnique(TWeakObjectPtr<UPrimitiveComponent>(Part));
        }
        Camera->SetWorldLocationAndRotation(From,Gaze);
        // Same grade as the player camera at this hour, rebuilt for every
        // capture because the look profile multiplies into it. No vignette
        // on a tile this small, a little more contrast for the flat
        // off-screen light, and a sharpened, larger target.
        Camera->PostProcessSettings=FPostProcessSettings();
        auto& Post=Camera->PostProcessSettings;
        if(LabDevice)
        {
            SolarPreviewMeter(Post);
            Camera->ShowFlags.SetDepthOfField(false);
            Camera->CaptureScene();
            ++Captures;
            continue;
        }
        // Identical day meter in A/B/C, independent of how much roof,
        // bright plaster or glass occupies each camera's histogram.
        // Miniatur paints the roof with a different albedo. Keep its original
        // adaptive meter, including when switching styles during a test.
        const bool Painted=solarlook::Picture==1;
        const bool Metered=(Painted || CustomMeter) && solarlook::Scene.LabAuto!=0;
        Post.bOverride_AutoExposureMinBrightness=!Metered;
        Post.bOverride_AutoExposureMaxBrightness=!Metered;
        Post.bOverride_AutoExposureBias=true;
        const float Shaded=Yard->DuskLevel();
        // SceneCapture uses a fixed meter. Account for the main camera's
        // adaptation to a low sun and to the cool, shadowed side at sunrise.
        const float Low=1.f-FMath::SmoothStep(.04f,.48f,float(SunVector.up));
        const float East=1.f-FMath::SmoothStep(-.2f,.2f,float(SunVector.west));
        const float SkyLight=Conditions.dry();
        const float Match=FMath::Lerp(-.30f,.52f+.53f*East,Low)*SkyLight+.10f*Conditions.cloud;
        Post.AutoExposureBias=Encoding==0?0.f:FMath::Lerp(.84f+Match,2.02f,Shaded);
        if(Metered)
        {
            Post.bOverride_AutoExposureSpeedUp=true;
            Post.bOverride_AutoExposureSpeedDown=true;
            Post.AutoExposureSpeedUp=100.f;
            Post.AutoExposureSpeedDown=70.f;
        }
        solarlook::daylight::World(Post,true,Settings.quality,Shaded,Conditions.rain,Conditions.flakes,Conditions.cloud);
        solarlook::daylight::Phase(Post,Metered,true,Shaded,Conditions.rain,Conditions.flakes,Conditions.cloud,
                                   float(SunVector.up),float(SunVector.west));
        Post.AutoExposureBias+=solarlook::Scene.LabExposure;
        if(Painted && Metered) Post.AutoExposureBias+=.28f*Shaded+.30f*(1.f-SkyLight);
        float LabFov=53.f;
        solarlook::Scene.Grade(Post,LabFov,false);
        // Miniatur: the same tilt-shift focus as the player camera, set on
        // the subject of the view.
        Camera->ShowFlags.SetDepthOfField(solarlook::Picture==1);
        solarlook::Miniature(Post,float((Center-From).Size()),LabFov,.0030f);
        Post.VignetteIntensity=0.f;
        Post.ColorContrast.W*=solarlook::Scene.LabContrast;
        const float Chroma=FMath::Lerp(.65f,FMath::Lerp(1.02f,.68f,Low),SkyLight);
        Post.ColorSaturation.W*=solarlook::Scene.LabSaturation*
            (Painted?FMath::Lerp(.89f,1.f,SkyLight):FMath::Lerp(Chroma,.31f,Shaded));
        Post.bOverride_Sharpen=true;
        Post.Sharpen=solarlook::Scene.LabSharpen;
        const float Exposure=12.45f-.8f*Shaded-NightStops;
        if(!Metered) Post.AutoExposureMinBrightness=Post.AutoExposureMaxBrightness=Exposure;
        Camera->CaptureScene();
        // A second pass lets the metering settle on the new picture.
        if(Metered) Camera->CaptureScene();
        ++Captures;
    }
    if(CaptureIndex>=0 && !TestBench.upgradeView())
    {
        for(int32 Col=0;Col<3;++Col)
        {
            const auto* Lens=LabCameras[Sources[Col]].Get();
            if(!Lens) continue;
            const auto Pos=Lens->GetComponentLocation();
            const auto Rot=Lens->GetComponentRotation();
            UE_LOG(LogTemp,Display,TEXT("SolarLabCamera %d,%.2f,%.2f,%.2f,%.3f,%.3f,%.2f"),
                Col,Pos.X,Pos.Y,Pos.Z,Rot.Pitch,Rot.Yaw,double(Lens->FOVAngle));
        }
    }
    if(Measure)
    {
        const double SubmitMs=(FPlatformTime::Seconds()-Started)*1000.;
        UE_LOG(LogTemp,Display,TEXT("SolarLabRender captures=%d sources=%d/%d/%d device=%d target=%dx%d pixels=%d submitMs=%.3f rssMiB=%.2f baseline=%d"),
            Captures,Sources[0],Sources[1],Sources[2],int(LabDevice),Extent.width,Extent.height,
            Captures*Extent.width*Extent.height,SubmitMs,double(FPlatformMemory::GetStats().UsedPhysical)/1048576.,int(Baseline));
    }
    LabDirty=0;
}

void ASolarPawn::TestBenchInput(APlayerController* PC,double Dt)
{
    using namespace solartestui;
    if(!PC || AppView!=8) return;
    if(ACLane>=0) { ACLimitInput(PC); return; }
    auto Press=[&](FKey K){ return PC->WasInputKeyJustPressed(K); };
    float X=0.f,Y=0.f;
    const bool Pointed=solarrun::Pointer(PC,X,Y);
    const bool Click=Pointed && Press(EKeys::LeftMouseButton);
    auto On=[&](solarfront::Rect R){return Click && R.hit(X,Y);};
    if(LabMeter.Visible)
    {
        if(Press(EKeys::Escape) || On(dtuBack)) { LabMeter.Close(); return; }
        if(LabMeter.Result && LabMeter.Result->State==FSolarDTU::EState::Waiting) return;
        if(On(dtuFile)) { LabMeter.Browse(); return; }
        if(On(dtuGet) || Press(EKeys::Enter)) { LabMeter.Read(); return; }
        const FKey Numbers[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,
            EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::NumPadZero,EKeys::NumPadOne,
            EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,
            EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
        auto& IP=LabMeter.Host;
        const int Old=IP.Len();
        if(Press(EKeys::BackSpace) && Old) IP.LeftChopInline(1);
        else if(Press(EKeys::Delete)) IP.Reset();
        else if(Old<15)
        {
            if(Press(EKeys::Period) || Press(EKeys::Decimal) || Press(EKeys::Comma)) IP.AppendChar('.');
            else for(int I=0;I<20;++I) if(Press(Numbers[I])) {IP.AppendChar(TCHAR('0'+I%10));break;}
        }
        if(Old!=IP.Len()) LabMeter.Clear();
        return;
    }
    if(LabPicker.open())
    {
        auto& Edit=LabPicker;
        if(On(swapCancel) || Press(EKeys::Escape) || Press(EKeys::BackSpace))
        { Edit.close(); LabJumped=true; return; }
        if(On(swapApply) || Press(EKeys::Enter))
        {
            const int Col=Edit.column;
            const int Before=TestBench.choice(Col);
            if(Edit.apply(TestBench,LabList))
            {
                if(Before!=TestBench.choice(Col))
                {
                    LabStation[Col]=0;
                    if(!LabDevice && !LabStats && !LabPlan) LabView(true);
                    LabDirty|=1<<Col; LabLight=-999;
                }
                if(!SaveLabList()) Message(TEXT("Einstellungen nur für diese Sitzung aktiv."));
                LabJumped=true;
            }
            return;
        }
        if(On(swapReset))
        {
            Edit.list.reset(TestBench); Edit.selectSlot(0); Edit.filter=0;
            return;
        }
        const bool Prior=Press(EKeys::MouseScrollUp) || Press(EKeys::PageUp);
        const bool Following=Press(EKeys::MouseScrollDown) || Press(EKeys::PageDown);
        const bool OverList=Edit.leftPages()>1 && Pointed && X<697.f;
        if(Edit.leftPages()>1)
        {
            if(On(chosenBack) || Press(EKeys::Left) || (OverList && Prior)) { Edit.turnLeft(-1); return; }
            if(On(chosenNext) || Press(EKeys::Right) || (OverList && Following)) { Edit.turnLeft(1); return; }
        }
        for(int I=Edit.firstRow();I<Edit.endRow();++I)
            if(On(chosenModel(I-Edit.firstRow()))) { Edit.selectSlot(I); return; }
        for(int I=0;I<3;++I) if(On(swapGroup(I))) {Edit.filter=I;Edit.page=0;return;}
        const auto Other=Edit.available(TestBench);
        const int Pages=solar::ComparisonEditor::pages(int(Other.size()));
        if(On(swapBack) || Prior) Edit.page=(Edit.page+Pages-1)%Pages;
        if(On(swapNext) || Following) Edit.page=(Edit.page+1)%Pages;
        for(int I=0;I<solar::ComparisonEditor::pageSize;++I)
        {
            const int At=I+Edit.page*solar::ComparisonEditor::pageSize;
            if(At<int(Other.size()) && On(swapModel(I)))
            {
                Edit.list.replace(TestBench,Edit.slot,Other[At]);
                Edit.page=FMath::Min(Edit.page,solar::ComparisonEditor::pages(int(Edit.available(TestBench).size()))-1);
                return;
            }
        }
        return;
    }
    if(LabLoads.open())
    {
        if(Press(EKeys::Escape) || Press(EKeys::BackSpace) || On(loadCancel))
        { LabLoads.close(); LabJumped=true; return; }
        if(Press(EKeys::Enter) || On(loadApply))
        {
            if(TestBench.setLoads(LabLoads.rows)) LabLight=-999;
            LabLoads.close();
            LabJumped=true;
            return;
        }
        if(On(loadReset)) { LabLoads.show(TestBench,true); return; }
        if(On(loadPrev) || Press(EKeys::PageUp) || Press(EKeys::MouseScrollUp)) LabLoads.turn(-1);
        if(On(loadNext) || Press(EKeys::PageDown) || Press(EKeys::MouseScrollDown)) LabLoads.turn(1);
        if(!Pointed || (!Click && !PC->IsInputKeyDown(EKeys::LeftMouseButton))) return;
        for(int I=0;I<LabLoads.pages();++I)
            if(On(loadPage(I))) { LabLoads.page=I; return; }
        const bool Precise=PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::RightControl);
        const bool Hour=PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
        for(int LoadRow=0;LoadRow<=Schedule::pageSize;++LoadRow)
        {
            for(int M=-1;M<=1;++M) if(On(loadMode(LoadRow,M))) { LabLoads.mode(LoadRow,M); return; }
            for(int Field=0;Field<3;++Field)
                for(int Dir:{-1,1})
                    if(loadStep(LoadRow,Field,Dir).hit(X,Y))
                    {
                        const int N=RepeatStep(PC,Dir*(5000+LabLoads.page*40+LoadRow*3+Field),Hour?1:4);
                        if(N) LabLoads.adjust(LoadRow,Field,Dir*N*(Precise?1:Hour?60:15));
                        return;
                    }
        }
        return;
    }
    if(!TestBench.noMatch() && TraceInput(PC)) return;
    // The quoted comparison has no page behind it any more: Esc drops the
    // quote, every way back leads to the offer as the figures page did.
    if(TestBench.upgradeView() && UpgradeComparing)
    {
        if(Press(EKeys::Escape) || Press(EKeys::BackSpace))
        { CloseLab(); UpgradeComparing=UpgradeConfirm=TigoConfirm=false; return; }
        if(On(leave) || On(origin) || Press(EKeys::L) || Press(EKeys::V) || Press(EKeys::Enter))
        { CloseLab(); UpgradeComparing=false; return; }
    }
    if(Press(EKeys::Escape) || Press(EKeys::BackSpace) || Press(EKeys::L) || On(leave))
    { CloseLab(); return; }
    if(TestBench.demo)
    {
        const int Delta=(Pointed && more.hit(X,Y)?RepeatStep(PC,6500,4):int(Press(EKeys::Up)))-
                        (Pointed && less.hit(X,Y)?RepeatStep(PC,-6500,4):int(Press(EKeys::Down)));
        if(Delta)
        {
            const int Count=FMath::Clamp(TestBench.panels()+Delta,1,40);
            const int Region=TestBench.city();
            if(Count!=TestBench.panels())
            {
                const int Y0=TestBench.year(),M0=TestBench.month(),D0=TestBench.day();
                const double H0=TestBench.hour();
                TestBench.open(Session.cfg,Session.settledPolicy,Life,true,TestBench.previousView,Count,Region,
                               TestBench.days,TestBench.practice(),true);
                LoadLabList();
                TestBench.restart(Y0,M0,D0,H0);
                LabPrice=solar::economics::estimate(TestBench.originalSetup());
                LabSetup=true;
                for(int& Station:LabStation) Station=0;
                LabView(LabDevice,LabPlan,LabBlueprint);
            }
            return;
        }
    }
    if(TestBench.noMatch()) return;
    if(On(start) || Press(EKeys::D)) { OpenStartTime(); return; }
    const bool Pair=TestBench.upgradeView();
    if(!Pair)
    {
        if(!LabAdvanced && On(origin))
        { LabDrag=-1; LabMeter.Visible=true; return; }
        const int First=TestBench.demo?0:1;
        for(int I=First;I<3;++I)
            if(On(chooseModel(I)) || (I==First && ((!LabAdvanced && On(models)) || Press(EKeys::M))))
            {
                LabDrag=-1;
                LabPicker.show(TestBench,LabList,I);
                return;
            }
    }
    if(!Pair && On(city))
    {
        LabDrag=-1;
        CityChoice=solarcity::first(TestBench.city());
        CityCoordinates.reopen(TestBench.location());
        return;
    }
    if(!Pair && On(household))
    {
        LabDrag=-1;
        LabLoads.show(TestBench);
        return;
    }
    if(!Pair && On(advanced)) { LabDrag=-1; LabAdvanced=!LabAdvanced; return; }
    if(Pair && On(origin))
    {
        CloseLab();
        UpgradeComparing=false;
        return;
    }
    if(!Pair && ((LabAdvanced && On(storageCase)) || Press(EKeys::P))) { LabDrag=-1; TestBench.togglePractice(); return; }
    if(On(play) || Press(EKeys::SpaceBar)) {TestBench.toggle();return;}
    if(On(speed) || Press(EKeys::Tab))
    {
        TestBench.faster(PC->IsInputKeyDown(EKeys::LeftShift)?-1:1);
        return;
    }
    if(On(reset) || Press(EKeys::R)) {TestBench.reset();return;}
    if(On(finish) || Press(EKeys::End)) {TestBench.finish();return;}
    if(!Pair && LabAdvanced && On(origin))
    {
        TestBench.restoreAll();
        for(int& Station:LabStation) Station=0;
        LabDirty=7;
        return;
    }
    if(Press(EKeys::V))
    {
        LabView(!LabDevice && !LabPlan,LabDevice || (LabPlan && !LabBlueprint),LabPlan && !LabBlueprint);
        return;
    }
    if(On(solartestui::system) || On(device) || On(topPlan) || On(blueprint))
    { LabView(On(device),On(topPlan) || On(blueprint),On(blueprint));return; }
    if(On(stats) || Press(EKeys::B)){ LabStats=!LabStats; LabDrag=-1; LabLight=-999; return; }
    if((On(home) && LabStats) || Press(EKeys::J))
    {
        TestBench.period(365);
        TestBench.finish();
        LabStats=true;
        return;
    }
    if(On(home) && LabPlan && !TestBench.setup(0).park())
    {
        LabFloor=(LabFloor+1)%(solar::twoStoreys(TestBench.setup(0))?3:2);
        LabZoom=1.;
        return;
    }
    if(On(home) || Press(EKeys::F)){LabView(LabDevice,LabPlan,LabBlueprint);return;}
    const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
    const bool Shift=PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
    for(int I=0;I<6;++I)
        if(On(jumpButton(I)) || (Shift && Press(Keys[I])))
        {
            LabDrag=-1;
            LabJumped=TestBench.jump(solar::TestBench::Jump(I));
            LabWait=.12;
            return;
        }
    for(int I=0;I<4;++I)
        if(Press(Keys[I]) || On(period(I)))
        {
            TestBench.period(durations[I]);
            return;
        }
    if(!Pair && LabDevice && !LabStats && !LabAdvanced)
    {
        // One data sheet page for all three columns, so the lines stay level.
        int Turn=int(Press(EKeys::PageDown))-int(Press(EKeys::PageUp));
        for(int Col=0;Col<3;++Col)
            for(int Dir:{-1,1}) if(On(sheetStep(Col,Dir))) Turn=Dir;
        if(Turn)
        {
            LabDrag=-1;
            LabSheetPage=(LabSheetPage+Turn+solar::labspecs::pageCount)%solar::labspecs::pageCount;
            return;
        }
    }
    if(!Pair && LabStats && Pointed && (Click || PC->IsInputKeyDown(EKeys::LeftMouseButton)))
    {
        for(int Col=0;Col<3;++Col)
        {
            if(On(agingKey(Col)) && TestBench.agingKnown(Col)) { TestBench.toggleAging(Col); return; }
            if(LabAdvanced) continue;
            // The head line turns the page: tariffs, then the two weather years.
            if(On(balanceTurn(Col))) { LabBalancePage=(LabBalancePage+1)%2; return; }
            if(LabBalancePage) continue;
            for(int Dir:{-1,1})
            {
                if(!windowStep(Col,Dir).hit(X,Y) || !RepeatStep(PC,Dir*(6000+Col))) continue;
                // Shift changes the length of the daily window, one to twelve hours.
                if(PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift))
                {
                    const int Hours=FMath::Clamp((LabWindowUntil-LabWindowFrom+24)%24+Dir,1,12);
                    LabWindowUntil=(LabWindowFrom+Hours)%24;
                }
                else
                {
                    LabWindowFrom=(LabWindowFrom+Dir+24)%24;
                    LabWindowUntil=(LabWindowUntil+Dir+24)%24;
                }
                LabStrategy[Col]=1;
                return;
            }
            for(int Way=0;Way<solar::tariff::strategyCount;++Way)
                if(On(tariffRow(Col,Way))) { LabStrategy[Col]=Way; return; }
        }
    }
    const int Wheel=int(Press(EKeys::MouseScrollUp))-int(Press(EKeys::MouseScrollDown));
    if(!Pair || !UpgradeComparing) PairLift=0.f;
    else
    {
        // Over a 3D view the wheel zooms that view; anywhere else it scrolls
        // the sheet, like the page and arrow keys.
        const bool OnView=!LabStats && Pointed && (pairView(0,PairLift).hit(X,Y) || pairView(1,PairLift).hit(X,Y));
        const int Paging=int(Press(EKeys::PageDown))+int(Press(EKeys::Down))-int(Press(EKeys::PageUp))-int(Press(EKeys::Up));
        const float Travel=(OnView?0.f:-21.f*Wheel)+(Press(EKeys::PageDown) || Press(EKeys::PageUp)?pairTravel:21.f)*Paging;
        PairLift=FMath::Clamp(PairLift+Travel,0.f,pairTravel);
    }
    for(int Col=0;Col<(Pair?2:3);++Col)
    {
        if(!Pair && On(acLimit(Col,LabAdvanced)))
        { LabDrag=-1; OpenACLimit(Col); return; }
        if(!Pair && LabAdvanced && On(restore(Col)))
        { LabDrag=-1; TestBench.restore(Col); LabStation[Col]=0; LabDirty|=1<<Col; return; }
        if(!LabStats && Pointed && (Pair?pairView(Col,PairLift):view(Col)).hit(X,Y))
        {
            if(!LabPlan && (Click || Press(EKeys::RightMouseButton)))
            { LabDrag=Col; LabPointer=FVector2D(X,Y); }
            if(Wheel)
            { LabZoom=FMath::Clamp(LabZoom*std::pow(.85,Wheel),.36,3.8); LabLight=-999; }
        }
        if(Pair) continue; // read-only quote: never edit the order or the reference
        if(LabAdvanced && On(mode(Col)) && TestBench.columns[Col].wh){TestBench.policy(Col);return;}
        const auto& System=TestBench.setup(Col);
        const int Stations=System.stationCount(),Tower=LabStation[Col];
        const bool Towers=Stations>1 && !System.dualHMS();
        if(On(station(Col)) && Towers)
        {LabStation[Col]=(LabStation[Col]+1)%Stations;return;}
        if(TestBench.canBattery(Col,Tower) && Pointed && (Click || PC->IsInputKeyDown(EKeys::LeftMouseButton)))
        {
            const int Limit=TestBench.batteryLimit(Col,Tower);
            int Pack=TestBench.batteryPack(Col,Tower),Count=TestBench.batteryPacks(Col,Tower);
            if(LabAdvanced && TestBench.batteryFamilies(Col,Tower)>1)
                for(int Id:{1,2}) if(On(packType(Col,Id))) Pack=Id;
            if(LabAdvanced) for(int N=0;N<=Limit;++N) if(On(packCount(Col,N,Limit))) Count=N;
            if(control(Col,-1,1).hit(X,Y) && RepeatStep(PC,-6100-Col)) Count=FMath::Max(0,Count-1);
            if(control(Col,1,1).hit(X,Y) && RepeatStep(PC,6100+Col)) Count=FMath::Min(Limit,Count+1);
            if(Pack!=TestBench.batteryPack(Col,Tower) || Count!=TestBench.batteryPacks(Col,Tower))
            {
                if(TestBench.setBattery(Col,Pack,Count,Tower))
                {
                    if(!LabDevice && !LabStats && !LabPlan) LabView(true);
                    LabDirty|=1<<Col;
                }
                return;
            }
        }
        for(int Dir:{-1,1})
        {
            const auto Key=Col==0?(Dir<0?EKeys::A:EKeys::S):
                Col==1?(Dir<0?EKeys::Q:EKeys::E):(Dir<0?EKeys::Left:EKeys::Right);
            if(!Press(Key) && !(Pointed && control(Col,Dir,0).hit(X,Y) && RepeatStep(PC,Dir*(6200+Col)))) continue;
            if(LabList.step(TestBench,Col,Dir))
            {
                LabStation[Col]=0;
                if(!LabDevice && !LabStats && !LabPlan) LabView(true);
                LabDirty|=1<<Col;
            }
            return;
        }
    }
    if(!Pointed || (!PC->IsInputKeyDown(EKeys::LeftMouseButton) && !PC->IsInputKeyDown(EKeys::RightMouseButton))) LabDrag=-1;
    if(LabDrag>=0 && Dt>0.)
    {
        const auto Delta=FVector2D(X,Y)-LabPointer;
        LabPointer=FVector2D(X,Y);
        if(!Delta.IsNearlyZero())
        {
            LabYaw=FMath::Fmod(LabYaw-Delta.X*.45,360.);
            LabPitch=FMath::Clamp(LabPitch+Delta.Y*.32,LabDevice?-36.:-118.,72.);
            LabLight=-999;
        }
    }
}

#include "SolarTracePanel.inl"
void ASolarHUD::TestBenchPanel(const ASolarPawn& PlayerView)
{
    if(PlayerView.LabTrace>=0) { TracePanel(PlayerView); return; }
    using namespace solarui;
    using namespace solartestui;
    const auto& Test=PlayerView.TestBench;
    const bool Pair=Test.upgradeView();
    const auto& Clock=Test.live();
    constexpr const TCHAR* Ranges[]={TEXT("1 Tag"),TEXT("7 Tage"),TEXT("30 Tage"),TEXT("1 Jahr")};
    // Light test bench, 2026-12-28: page in the card grey, white cards, brand blue.
    // A style with light text (Klassik) keeps the 1.008 dark surfaces.
    const bool Night=Snow.R+Snow.G+Snow.B>1.5f;
    const auto Background=Night?rgb(0x091d2c):rgb(0xeef3f7),Surface=Night?rgb(0x102a3e):rgb(0xffffff);
    const auto Grid=Night?rgb(0x85b9eb):rgb(0x5f86a8),Border=Night?rgb(0x365568):rgb(0xc3d1dc);
    const auto KeyColor=Night?rgb(0x153347):rgb(0xffffff),Selected=Night?rgb(0x23506b):Teal;
    const auto LocalBar=Night?rgb(0x69edc6):rgb(0x007257);
    const auto TopBar=Night?rgb(0x0e283a):rgb(0xffffff),Well=Night?rgb(0x061826):rgb(0xe6edf3);
    const auto Caution=Night?rgb(0xffc15e):rgb(0x8f5d00);
    const FLinearColor ActionBlue(Gold.R,Gold.G,Gold.B,.999f);
    const bool Expanded=!Pair && PlayerView.LabAdvanced;
    auto Frame=[&](solarfront::Rect R,const FLinearColor& Fill,float Radius=7.f)
    {
        Round(R.x,R.y,R.w,R.h,Radius,Border);
        Round(R.x+1,R.y+1,R.w-2,R.h-2,Radius-1,Fill);
    };
    auto Button=[&](solarfront::Rect R,const FString& Title,bool Active=false,bool Primary=false)
    {
        const float Height=R.w<=48?23.f:19.f;
        if(Primary) Round(R.x,R.y,R.w,R.h,7,ActionBlue);
        else Frame(R,Active?Selected:KeyColor);
        Hover(R.x,R.y,R.w,R.h,7);
        Typeface(R.center(),R.mid()-Height*.5f,Title,Height,Primary?OnAccent:Snow,R.w-12,true,1);
    };
    auto Tab=[&](solarfront::Rect R,const FString& Title,bool Active)
    {
        if(Active) Frame(R,Selected);
        Hover(R.x,R.y,R.w,R.h,7);
        Typeface(R.center(),R.mid()-10,Title,19,Active?Snow:Soft,R.w-10,true,1);
    };
    if(PlayerView.LabPlan)
    {
        auto BaseTone=Background; BaseTone.A=1.f;
        Round(-LeftMargin/Unit,-TopMargin/Unit,1440+2*LeftMargin/Unit,810+2*TopMargin/Unit,0,BaseTone);
    }
    else Round(0,0,1440,810,0,Background);
    if(PlayerView.LabMeter.Visible)
    {
#include "SolarMeterPanel.inl"
        return;
    }
    if(PlayerView.LabPicker.open())
    {
#include "SolarComparisonPanel.inl"
        return;
    }
    if(PlayerView.LabLoads.open())
    {
#include "SolarLabSchedulePanel.inl"
        return;
    }
    Round(0,0,1440,52,0,TopBar);
    Box(0,51,1440,1,Border);
    Frame(leave,KeyColor,20);
    Hover(leave.x,leave.y,leave.w,leave.h,20);
    Line(47,20,41,26,2,Snow); Line(41,26,47,32,2,Snow);
    Typeface(78,10,Test.demo?TEXT("Freier Test"):Pair?TEXT("Optimierung vergleichen"):TEXT("Anlagentest"),30,Snow,Pair?310:173,false,1);
    if(Test.noMatch())
    {
        if(Test.demo)
        {
            Button(less,TEXT("−"));
            Label(803,15,FString::Printf(TEXT("%d %s"),Test.panels(),Test.panels()==1?TEXT("Modul"):TEXT("Module")),20,Snow,107,true);
            Button(more,TEXT("+"));
        }
        Round(118,289,1204,191,21,Ink);
        Label(150,332,TEXT("Keine Treffer für diese Filter."),26,Snow,1140);
        Label(150,393,TEXT("Prüfe im Hauptmenü unter Geräteauswahl (K), welche Wechselrichter und Speicher aktiviert sind."),21,Soft,1140);
        return;
    }
    Button(traceOpen(Pair,Test.demo),Local(TEXT("Rechenweg")));
    if(Pair)
    {
        Label(395,16,FString::Printf(TEXT("%s   ·   %s   ·   Gleicher Haushalt   ·   Vorschau ohne Kauf"),
            *solarcity::place(Test.city(),Test.location()),Sites[int(Test.site())]),19,Soft,804);
        Button(origin,TEXT("Zum Angebot"));
    }
    else
    {
        if(Test.demo)
        {
            Label(258,16,FString::Printf(TEXT("%s   ·   %s kWp"),Sites[int(Test.site())],*Num(Test.watts()*.001,2)),19,Soft,242);
            Button(less,TEXT("−"));
            Label(803,15,FString::Printf(TEXT("%d %s"),Test.panels(),Test.panels()==1?TEXT("Modul"):TEXT("Module")),20,Snow,107,true);
            Button(more,TEXT("+"));
        }
        else Label(258,16,FString::Printf(TEXT("%s   ·   %d %s   ·   %s kWp   ·   %s"),
            *DeviceName(Test.originalSetup()),Test.panels(),Test.panels()==1?TEXT("Modul"):TEXT("Module"),
            *Num(Test.watts()*.001,2),Sites[int(Test.site())]),19,Soft,435);
        Frame(city,KeyColor);
        Hover(city.x,city.y,city.w,city.h,7);
        Typeface(city.x+9,city.mid()-10,solarcity::place(Test.city(),Test.location()),19,Snow,city.w-31,false,1);
        Arrow(city.x+city.w-12,city.mid(),6,Mint);
        if(Expanded)
        {
            Button(storageCase,Test.practice()?TEXT("Speicher: Praxis"):TEXT("Speicher: Standard"),Test.practice());
            Button(origin,TEXT("Alle wie Original"));
        }
        else
        {
            Button(models,Local(TEXT("Meine Auswahl"))+FString::Printf(TEXT("  ·  %d"),PlayerView.LabList.size),true);
            Button(origin,TEXT("OpenDTU"));
        }
        Frame(advanced,Expanded?Selected:KeyColor);
        Hover(advanced.x,advanced.y,advanced.w,advanced.h);
        for(int I=0;I<2;++I)
        {
            const float At=advanced.y+16+I*8.f;
            Line(advanced.x+14,At,advanced.x+32,At,2,Snow);
            Round(advanced.x+17+I*7,At-3,5,6,1,Snow);
        }
        Typeface(advanced.center()+13,16,Expanded?TEXT("Weniger"):TEXT("Erweitert"),19,Snow,116,true,1);
    }
    // One shared timeline, in the same order as the web Anlagentest.
    const bool Extended=Test.intervals()>1;
    const int Period=Test.days==1?0:Test.days==7?1:Test.days==30?2:3;
    const FString Duration=Extended?FString::Printf(TEXT("%d × %s"),Test.intervals(),Ranges[Period]):FString(Ranges[Period]);
    Frame({24,62,348,47},Well,10);
    for(int I=0;I<4;++I) Tab(period(I),Ranges[I],I==Period);
    Round(play.x,play.y,play.w,play.h,8,ActionBlue);
    Hover(play.x,play.y,play.w,play.h);
    const bool Running=!Test.paused && !Test.finished();
    if(Running)
    {
        Box(play.x+17,78,2,15,OnAccent); Box(play.x+24,78,2,15,OnAccent);
    }
    else
    {
        Line(play.x+15,78,play.x+15,93,2,OnAccent);
        Line(play.x+15,78,play.x+26,85.5f,2,OnAccent);
        Line(play.x+15,93,play.x+26,85.5f,2,OnAccent);
    }
    Typeface(play.center()+11,75,Test.finished()?TEXT("Neustart"):Running?TEXT("Pause"):
        Test.progress()>0.?TEXT("Weiter"):TEXT("Start"),20,OnAccent,play.w-39,true,1);
    auto Factor=[](int Rate)
    {
        FString Digits=FString::FromInt(Rate);
        for(int I=Digits.Len()-3;I>0;I-=3) Digits.InsertAt(I,TEXT('.'));
        return Digits+TEXT(" ×");
    };
    Frame(speed,Background);
    Hover(speed.x,speed.y,speed.w,speed.h);
    const bool Measured=Running && Test.speed>=360000;
    Typeface(speed.center()-8,Measured?65:76,Factor(Test.speed),19,Snow,127,true,1);
    if(Measured) Label(speed.center()-8,85,TEXT("Jetzt ")+Factor(FMath::RoundToInt32(Test.effectiveSpeed())),17,Soft,127,true);
    Line(speed.x+135,83,speed.x+140,88,2,Snow); Line(speed.x+140,88,speed.x+145,83,2,Snow);
    Button(finish,TEXT("Zum Ende"));
    Button(reset,TEXT("Zurücksetzen"));
    const FString Now=Stamp(Clock.year,Clock.month,Clock.day,Clock.hour);
    Typeface(1188,60,Now.Right(5),47,Snow,109,true,2);
    Typeface(1332,75,Now.Left(10),22,Soft,160,true,1);
    Button(start,TEXT("Startzeit ändern"));
    const int TotalDays=FMath::Max(1,FMath::RoundToInt(Test.horizon()/24.));
    const FString Status=Test.finished()?FString(TEXT("Test beendet")):
        FString::Printf(TEXT("Tag %d von %d"),FMath::Min(TotalDays,1+int(Test.elapsed/24.)),TotalDays);
    Round(195,132,1036,5,2.5f,Selected);
    if(Test.progress()>0.) Round(195,132,float(1036.*Test.progress()),5,2.5f,Gold);
    Label(1325,125,Status,18,Soft,178,true);
    constexpr const TCHAR* Jumps[]={TEXT("+1 Tag"),TEXT("+3 Tage"),TEXT("+5 Tage"),TEXT("+7 Tage"),TEXT("+1 Monat"),TEXT("+1 Jahr")};
    auto TabRow=[&]()
    {
        for(int I=0;I<6;++I) Tab(jumpButton(I),Jumps[I],false);
        Tab(solartestui::system,TEXT("3D-Ansicht"),!PlayerView.LabPlan && !PlayerView.LabDevice && !PlayerView.LabStats);
        Tab(device,TEXT("Montage"),PlayerView.LabDevice && !PlayerView.LabStats);
        Tab(topPlan,TEXT("2D-Ansicht"),PlayerView.LabPlan && !PlayerView.LabBlueprint && !PlayerView.LabStats);
        Tab(blueprint,TEXT("Bauplan"),PlayerView.LabBlueprint && !PlayerView.LabStats);
        Tab(stats,TEXT("Bilanz"),PlayerView.LabStats);
        const TCHAR* Subject=PlayerView.LabFloor==1?TEXT("Erdgeschoss"):PlayerView.LabFloor==2?TEXT("Obergeschoss"):TEXT("PV-Module");
        Tab(home,PlayerView.LabStats?TEXT("Jahresvergleich"):
            PlayerView.LabPlan && !Test.setup(0).park()?Subject:TEXT("Zentrieren"),false);
        if(Pair) Label(household.x,166,TEXT("Ab ")+Stamp(Test.year(),Test.month(),Test.day(),Test.hour()),18,Soft,household.w);
    };
    TabRow();
    if(!Pair)
    {
        Button(household,TEXT("Geräte und E-Auto"),Test.loadsChanged());
        DrawFace(720,112,Local(TEXT("Shop"))+TEXT("   ·   30.12.2026"),15,Soft,310,true,0);
        if(Expanded) Label(201,112,TEXT("Ab ")+Stamp(Test.year(),Test.month(),Test.day(),Test.hour()),17,Soft,310);
    }
    const double Top=Test.peak();
    const bool Year=Test.days==365 && Test.intervals()==1 && Test.finished();
    const auto& Original=Test.originalSetup();
    const double Outlay=PlayerView.LabPrice;
    const double Reference=solar::economics::alternative(Original,Test.setup(0),Outlay);
    auto Kwh=[](double Value){return Num(Value,2)+TEXT(" kWh");};
    auto ThreePlaces=[](double Value){return FString::Printf(TEXT("%.3f"),Value).Replace(TEXT("."),TEXT(","));};
    // Label the plotted interval, even if the run is paused before its end.
    FString AxisStart,AxisEnd;
    if(PlayerView.LabStats && Extended && FDateTime::Validate(Test.year(),Test.month(),Test.day(),0,0,0,0))
    {
        const FDateTime First(Test.year(),Test.month(),Test.day());
        if(Test.horizon()<=(FDateTime::MaxValue()-First).GetTotalHours())
        {
            AxisStart=First.ToString(TEXT("%d.%m.%Y"));
            AxisEnd=(First+FTimespan::FromHours(Test.horizon())).ToString(TEXT("Ziel  %d.%m.%Y"));
        }
    }
    bool Warning=false,SxtParallel=false,Storage=false;
    // Quoted comparison: best result of price-led charging per side, euros.
    double PairGain[2]{};
    int PairOffer[2]{-1,-1};
    for(int Col=0;Col<(Pair?2:3);++Col)
    {
        const auto& C=Test.columns[Col];
        const auto& B=Test.setup(Col);
        const auto& Live=Test.live(Col);
        const auto X=left(Col),Mid=X+228.f;
        const auto R=view(Col);
        const auto DrawPlan=[&](solarfront::Rect Area)
        {
            // The AC selector and the live reading have a separate strip.
            // They must not cover an upper corner of a wide floor plan.
            const float Toolbar=Pair?55.f:48.f;
            Area.y+=Toolbar;
            Area.h-=Toolbar;
            if(PlayerView.LabFloor)
            {
                const solar::FloorViewport Map(B.design,Area.x,Area.y,Area.w,Area.h);
                ArrayMap(B,PlayerView.LabBlueprint,Area.x,Area.y,Area.w,Area.h,1,0,0,float(Map.scale),
                         (Map.L+Map.R)*.5f,(Map.T+Map.D)*.5f);
                FloorView(B,&Test.live(Col),PlayerView.LabFloor==2?solar::Face::OG:solar::Face::EG,
                    PlayerView.LabBlueprint,Area.x,Area.y,Area.w,Area.h);
            }
            else ArrayMap(B,PlayerView.LabBlueprint,Area.x,Area.y,Area.w,Area.h,float(1./PlayerView.LabZoom));
        };
        const auto Accent=Night?(Col==0?rgb(0x70d7ff):Col==1?rgb(0xffbf43):rgb(0x6ce7b9)):(Col==0?rgb(0x006aa6):Col==1?rgb(0x8f5d00):rgb(0x007257));
        Warning|=(C.unit==4 || C.unit==16) && C.stations==1 && B.count>8;
        SxtParallel|=B.sunEnergyXT();
        Storage|=C.wh>0;
        const int Saved=FMath::RoundToInt(C.saved*100.);
        const int Delta=Saved-FMath::RoundToInt(Test.columns[0].saved*100.);
        if(Pair)
        {
            const auto Place=pairView(Col,PlayerView.PairLift);
            const float Top0=Place.y-243.f; // lines below are laid out for the unscrolled sheet
            const float StartX=Place.x, Middle=Place.center();
            const auto Tint=Col?LocalBar:Night?rgb(0x9ecfff):rgb(0x3a8fc4);
            // The two views share the screen with the figures below them.
            Round(StartX-15,Top0+196,684,416,16,Surface);
            Typeface(StartX+3,Top0+207,Col?TEXT("Nach Ausbau"):TEXT("Vorher"),25,Tint,190,false,1);
            Label(StartX+419,Top0+209,B.hasACStore()?FString(UTF8_TO_TCHAR(solar::acStores[B.acStore].name)):DeviceName(B),22,Snow,454,true);
            if(!PlayerView.LabStats)
            {
                if(PlayerView.LabPlan) DrawPlan(Place);
                else if(auto* Target=PlayerView.LabImages[Col].Get())
                {
                    // The view is rendered 654 : 360. The frame is a little
                    // lower and trims a thin strip at top and bottom, so
                    // nothing is squeezed.
                    const float Band=FMath::Min(1.f,Place.h*654.f/(Place.w*360.f));
                    DrawTexture(Target,LeftMargin+Unit*Place.x,TopMargin+Unit*Place.y,
                                Place.w*Unit,Place.h*Unit,0,(1.f-Band)*.5f,1,Band,FLinearColor::White,BLEND_Opaque);
                }
                Round(StartX+14,Top0+256,131,38,10,Background);
                Label(StartX+79,Top0+262,Num(Live.pv,0)+TEXT(" W"),24,Tint,119,true);
            }
            else
            {
                Round(Place.x,Place.y,Place.w,Place.h,8,Background);
                Label(StartX+20,Top0+262,TEXT("Eigenverbrauch"),22,LocalBar,175);
                Label(StartX+205,Top0+262,TEXT("Netzbezug"),22,Grid,146);
                const int N=Test.slices();
                const float StepW=614.f/FMath::Max(1,N);
                const bool ShowMonths=Test.days==365 && Test.sliceWidth()==1;
                const auto Div=FMath::Max(.0001,Top);
                for(int J=0;J<N;++J)
                {
                    const float At=StartX+20+J*StepW;
                    const float Self=float(C.local[J]*153./Div),Net=float(C.grid[J]*153./Div);
                    Box(At,Top0+302,StepW-4,153,Sub);
                    if(Self>.01f) Box(At,Top0+455-Self,StepW-4,Self,LocalBar);
                    if(Net>.01f) Box(At,Top0+455-Self-Net,StepW-4,Net,Grid);
                    if(ShowMonths) Label(At+(StepW-4)*.5f,Top0+458,FString::FromInt(Test.sliceMonth(J)),18,Soft,StepW-4,true);
                }
                const int Span=Test.sliceWidth();
                const TCHAR* Scale=Test.days==365?(Span==1?TEXT("Monat"):TEXT("Monate")):
                    Test.hourly()?TEXT("Stunde"):(Span==1?TEXT("Tag"):TEXT("Tage"));
                if(ShowMonths) Label(Middle,Top0+480,TEXT("Startmonat je Balken"),18,Soft,458,true);
                else
                {
                    Label(Middle,Top0+464,FString::Printf(TEXT("Ein Balken   ·   %d %s"),Span,Scale),19,Soft,342,true);
                    if(!AxisStart.IsEmpty())
                    {
                        Label(StartX+20,Top0+465,AxisStart,17,Soft,120);
                        Label(StartX+571,Top0+465,AxisEnd,17,Soft,125,true);
                    }
                }
                auto Metric=[&](int Id,const TCHAR* Caption,const FString& Value)
                {
                    const float At=StartX+20+Id*209;
                    Label(At,Top0+508,Caption,21,Soft,198);
                    Typeface(At,Top0+540,Value,26,Snow,198,false,1);
                };
                Metric(0,TEXT("Selbst verbraucht"),Kwh(C.used));
                Metric(1,TEXT("Netzbezug"),Kwh(C.imported));
                Metric(2,TEXT("Einspeisung"),Kwh(C.exported));
            }
            int Optimizers=0;
            for(int N=0;N<B.count;++N) if(B.optimized(N)) ++Optimizers;
            FString Details=FString::Printf(TEXT("%d %s   ·   %d Wp   ·   %d W AC"),B.count,
                B.count==1?TEXT("Modul"):TEXT("Module"),B.count*B.watts(),C.ac);
            if(Optimizers) Details+=FString::Printf(TEXT("   ·   %d × Tigo"),Optimizers);
            if(C.extraPacks) Details+=FString::Printf(TEXT("   ·   +%d %s"),C.extraPacks,
                C.extraPacks==1?TEXT("Zusatzakku"):TEXT("Zusatzakkus"));
            if(B.hasACStore()) Details+=TEXT("   ·   AC-Rundlauf ")+Num(C.cycle.roundTrip*100.,1)+TEXT(" %");
            if(!PlayerView.LabStats) Label(Middle,Top0+588,Details,18,Tint,647,true);
            if(Year)
            {
                const auto Trial=PreviewTariff(PlayerView,Col);
                PairGain[Col]=Trial.Cents*.01;
                PairOffer[Col]=Trial.Offer;
            }
            if(Col)
            {
                if(PlayerView.UpgradeComparing)
                    UpgradeFigures(PlayerView,PairGain[0],PairGain[1],PairOffer[0],PairOffer[1]);
                // The sheet scrolls under the tab row and the bottom line.
                Round(pairFoot.x,pairFoot.y,pairFoot.w,pairFoot.h,0,Background);
                if(PlayerView.PairLift>0.f)
                {
                    Round(pairHead.x,pairHead.y,pairHead.w,pairHead.h,0,Background);
                    TabRow();
                    Button(origin,TEXT("Zum Angebot"));
                }
            }
            continue;
        }
        Frame({X,204,456,575},Surface,14);
        if(!PlayerView.LabStats)
        {
            if(PlayerView.LabPlan) DrawPlan(R);
            else if(auto* Target=PlayerView.LabImages[Col].Get())
                DrawTexture(Target,LeftMargin+Unit*R.x,TopMargin+Unit*R.y,R.w*Unit,R.h*Unit,0,0,1,1,FLinearColor::White,BLEND_Opaque);
            Round(X+10,213,36,36,9,Accent);
            Round(X+11,214,34,34,8,Background);
            Typeface(X+28,219,FString::Printf(TEXT("%c"),int('A')+Col),23,Accent,27,true,1);
            const float WattsX=X+(PlayerView.LabPlan?54.f:12.f);
            const float WattsY=PlayerView.LabPlan?216.f:414.f;
            Round(WattsX,WattsY,98,29,6,Background);
            Typeface(WattsX+49,WattsY+5,Num(Live.pv,0)+TEXT(" W"),18,Accent,88,true,1);
        }
        else
        {
            Round(R.x+1,R.y+1,R.w-2,R.h-1,8,Background);
            const int N=Test.slices();
            const int Span=Test.sliceWidth();
            const FString Scale=Span>1?FString::Printf(TEXT("%d %s"),Span,Test.days==365?TEXT("Monate"):TEXT("Tage")):
                FString(Test.days==365?TEXT("Monat"):Test.hourly()?TEXT("Stunde"):TEXT("Tag"));
            Label(X+16,219,FString::Printf(TEXT("%c   %s"),int('A')+Col,Expanded?TEXT("je "):TEXT("Eigenverbrauch / Netz je "))+Scale,18,Accent,Expanded?150:277);
            const float Bar=408.f/N;
            for(int J=0;J<N;++J)
            {
                const float At=X+24+J*Bar;
                const float Self=float(C.local[J]*59./Top),Net=float(C.grid[J]*59./Top);
                Box(At,251,Bar-3,59,Sub);
                if(Self>.01f) Box(At,310-Self,Bar-3,Self,LocalBar);
                if(Net>.01f) Box(At,310-Self-Net,Bar-3,Net,Grid);
                if(Test.days==365 && Span==1) Label(At+(Bar-3)*.5f,312,FString::FromInt(Test.sliceMonth(J)),17,Soft,Bar-4,true);
            }
            if(!AxisStart.IsEmpty() && !(Test.days==365 && Span==1))
            {
                Label(X+25,312,AxisStart,16,Soft,138);
                Label(X+374,312,AxisEnd,16,Soft,118,true);
            }
            auto Metric=[&](int Row,const TCHAR* CaptionText,const FString& Value)
            {
                const float Y=333.f+Row*20.5f;
                Label(X+25,Y+1,CaptionText,18,Soft,200);
                Typeface(X+328,Y,Value,19.5f,Snow,196,true,1);
            };
            {
                // Fifth line: full cycles of the test and what ageing has left
                // of storage and modules. A click switches ageing for the column.
                const auto Wear=agingKey(Col);
                const bool Terms=Test.agingKnown(Col);
                if(Terms) Hover(Wear.x,Wear.y,Wear.w,Wear.h,6);
                FString Caption=Local(TEXT("Alterung"));
                if(C.wh) Caption+=TEXT("   ·   ")+Num(C.cycles,0)+TEXT(" ")+Local(TEXT("Zyklen"));
                FString Left=TEXT("–");
                if(Terms && !C.aging) Left=Local(TEXT("Aus"));
                else if(Terms)
                {
                    Left=Local(TEXT("Module"))+TEXT(" ")+Num(C.modules*100.,1)+TEXT(" %");
                    if(C.health>=0.) Left=Local(TEXT("Akku"))+TEXT(" ")+Num(C.health*100.,1)+TEXT(" %  ·  ")+Left;
                }
                DrawFace(X+25,Wear.y+2,Caption,17,Terms?Accent:Soft,200,false,0);
                DrawFace(X+328,Wear.y+1,Left,17.5f,Terms && C.aging?Snow:Soft,196,true,1);
            }
            const double Price=solar::economics::alternative(Original,B,Outlay);
            if(Year && Price>0. && Reference>0.)
            {
                auto Money=[](double Amount){return Euros(FMath::RoundToInt(100.*Amount));};
                auto Signed=[&](double Amount){return (Amount>.0049?FString(TEXT("+")):FString())+Money(Amount);};
                const double Extra=Price-Reference,Annual=Delta*.01;
                const double Years=solar::economics::payback(Col?Extra:Price,Col?Annual:C.saved);
                Metric(0,TEXT("Anlagenpreis"),Money(Price));
                Metric(1,Col?TEXT("Preisdifferenz zu A"):TEXT("Netzbezug"),Col?Signed(Extra):Kwh(C.imported));
                Metric(2,Col?TEXT("Mehrersparnis zu A"):TEXT("Ersparnis im Jahr"),Col?Signed(Annual):Money(C.saved));
                Metric(3,Col?TEXT("Mehrpreis zurück"):TEXT("Amortisation"),Years>0.?Num(Years,1)+TEXT(" Jahre"):
                    Col && Extra<=0.?FString(TEXT("Kein Mehrpreis")):FString(TEXT("Nicht erreicht")));
            }
            else if(Year && (solar::meterprice::initial(B).open || solar::meterprice::initial(Original).open ||
                    solar::meterprice::initial(Test.setup(0)).open || (!Test.demo && solar::meterprice::missingCost(PlayerView.Session))))
            {
                Metric(0,TEXT("Smart Meter"),Local(TEXT("Preis offen")));
                Metric(1,TEXT("Anlagenpreis"),Local(TEXT("Kosten offen")));
                Metric(2,TEXT("Ersparnis im Jahr"),Euros(FMath::RoundToInt(100.*C.saved)));
                Metric(3,TEXT("Amortisation"),Local(TEXT("Kosten offen")));
            }
            else
            {
                Metric(0,TEXT("Selbst verbraucht"),Kwh(C.used));Metric(1,TEXT("Netzbezug"),Kwh(C.imported));
                Metric(2,TEXT("Einspeisung"),Kwh(C.exported));Metric(3,TEXT("Autarkie"),Num(C.coverage(),1)+TEXT(" %"));
            }
        }
        const auto LimitKey=acLimit(Col,Expanded);
        Round(LimitKey.x,LimitKey.y,LimitKey.w,LimitKey.h,7,Accent);
        Round(LimitKey.x+1,LimitKey.y+1,LimitKey.w-2,LimitKey.h-2,6,Background);
        Hover(LimitKey.x,LimitKey.y,LimitKey.w,LimitKey.h,7);
        Typeface(LimitKey.center()-9,LimitKey.y+7,FString::Printf(TEXT("%d W AC"),C.ac),19,Snow,107,true,1);
        Line(LimitKey.x+118,227,LimitKey.x+123,232,1.8f,Accent);
        Line(LimitKey.x+123,232,LimitKey.x+128,227,1.8f,Accent);
        if(Expanded) Button(restore(Col),TEXT("Original"));
        // Keep both pickers and every reading on the same baseline in A/B/C.
        const int Station=PlayerView.LabStation[Col];
        const auto* Model=B.labModel();
        const bool External=Model && Model->coupling!=0;
        const bool SelectPack=Test.canBattery(Col,Station);
        const bool Towers=C.stations>1 && !B.dualHMS();
        for(int Row=0;Row<2;++Row)
        {
            const auto Hit=control(Col,-1,Row);
            Frame({Hit.x,Hit.y,314,Hit.h},Background);
            if(Row && Towers) Button(station(Col),FString::Printf(TEXT("Turm %d/%d >"),Station+1,C.stations),true);
            else if(Row) Label(X+13,Hit.y+9,SelectPack?TEXT("Zusatzakku"):TEXT("Batterie"),17,Soft,111);
            else
            {
                using Stock=solar::shopstatus::Status;
                const Stock OfferState=solar::shopstatus::equipment(B);
                const TCHAR* StockText=OfferState==Stock::Listed?TEXT("Auf Lager"):
                    OfferState==Stock::SoldOut?TEXT("Ausverkauft"):
                    OfferState==Stock::Archived?TEXT("Ausgelistet"):
                    OfferState==Stock::PriceOpen?TEXT("Preis offen"):TEXT("Zu prüfen");
                Label(X+13,Hit.y+1,External?TEXT("System"):TEXT("Wechselrichter"),15,Soft,111);
                Typeface(X+13,Hit.y+18,StockText,15,OfferState==Stock::Listed?Mint:Snow,111,false,1);
            }
        }
        for(int Dir:{-1,1})
        {
            const auto Hit=control(Col,Dir,0);
            if(!Test.canChoose(Col)) continue;
            if(PlayerView.LabList.size>1) Hover(Hit.x,Hit.y,Hit.w,Hit.h);
            const auto Tint=PlayerView.LabList.size>1?Snow:Grid;
            Line(Hit.center()-Dir*3,Hit.mid()-5,Hit.center()+Dir*2,Hit.mid(),1.7f,Tint);
            Line(Hit.center()-Dir*3,Hit.mid()+5,Hit.center()+Dir*2,Hit.mid(),1.7f,Tint);
        }
        const float PickerMid=X+286.f;
        const FString ModelName=Model?FString(UTF8_TO_TCHAR(Model->name)):
            B.solarbankMaxACStore()?FString(Units[C.unit])+TEXT(" + Max AC"):
            B.map0()?FString::Printf(TEXT("MAP0 %dK  ·  %s %%  ·  %s"),B.map0KW(),
                *Num(solar::mapSeries::model[B.map0Index()].efficiency,1),*Euros(B.map0Price())):
            FString(Units[C.unit==21 && SelectPack?20:C.unit]);
        const auto Selector=chooseModel(Col);
        if(Test.canChoose(Col)) Hover(Selector.x,Selector.y,Selector.w,Selector.h,7);
        Typeface(PickerMid,474,ModelName,19,Mint,231,true,1);
        if(SelectPack)
        {
            const int Pack=Test.batteryPack(Col,Station),Count=Test.batteryPacks(Col,Station);
            const int Limit=Test.batteryLimit(Col,Station);
            if(Expanded && Test.batteryFamilies(Col,Station)>1)
                for(int Id:{1,2}) Tab(packType(Col,Id),Id==1?TEXT("BP2700"):TEXT("BP5000"),Pack==Id);
            else
            {
                const TCHAR* Name=Pack==solar::bp7000Pack?TEXT("BP7000"):B.map0()?TEXT("LUNA2000-7-E1"):
                    B.stringInverter()?(B.huawei()?TEXT("LUNA2000-14-S1"):TEXT("HIT 10 kWh")):
                    Pack==solar::msa2Peer?TEXT("MS-A2"):Pack==solar::venusDPack?TEXT("MST-E2.5ST-D"):
                    Pack==9?TEXT("AB3000X"):Pack==7?TEXT("AB3000L"):Pack==6?TEXT("B500"):Pack==5?TEXT("STREAM 5000"):Pack==4?TEXT("HB-4020-S"):Pack==3?TEXT("AB2000L"):
                    Pack==2?TEXT("BP5000"):TEXT("BP2700");
                Typeface(PickerMid,518,(Pack==solar::venusDPack || Pack==solar::msa2Peer)?
                    FString::Printf(TEXT("+%d × %s"),Count,Name):FString::Printf(TEXT("%d × %s"),Count,Name),19,Snow,242,true,1);
            }
            for(int Dir:{-1,1})
            {
                const auto Hit=control(Col,Dir,1);
                const bool Enabled=Dir<0?Count>0:Count<Limit;
                if(Enabled) Hover(Hit.x,Hit.y,Hit.w,Hit.h);
                Label(Hit.center(),Hit.y+5,Dir<0?TEXT("−"):TEXT("+"),24,Enabled?Snow:Border,34,true);
            }
            if(Expanded)
            {
                Label(X+15,563,FString::Printf(TEXT("Zusatzakkus  %d/%d"),Count,Limit),18,Snow,151);
                for(int N=0;N<=Limit;++N) Button(packCount(Col,N,Limit),FString::FromInt(N),Count==N,Count==N);
            }
        }
        else if(B.hasACStore())
            Typeface(X+142,518,UTF8_TO_TCHAR(solar::acStores[B.acStore].name),19,Snow,289,false,1);
        else if(Model && Model->wh)
        {
            const auto Kind=Model->coupling==1?TEXT("AC mit Mikro-WR"):Model->coupling==2?TEXT("DC mit Mikro-WR"):TEXT("Integriert");
            Typeface(X+142,518,FString(Kind)+TEXT("   ·   ")+ThreePlaces(Model->wh*.001)+TEXT(" kWh"),19,Snow,289,false,1);
        }
        else Typeface(X+142,518,C.wh?TEXT("Integriert"):TEXT("Ohne Speicher"),19,Snow,289,false,1);

        const double Soc=C.wh?FMath::Clamp(Live.stored/C.wh,0.,1.):0.;
        const FString Charge=Towers?FString::Printf(TEXT("Gesamt  +%d"),C.extraPacks):FString(TEXT("Ladestand"));
        const FString LevelText=C.wh?Num(Soc*100.,1)+TEXT(" %"):FString(TEXT("–"));
        const FString CapacityText=C.wh?Num(Live.stored*.001,2)+TEXT(" / ")+Kwh(C.wh*.001):FString(TEXT("Ohne Speicher"));
        const FString Power=Num(Live.pv,0)+TEXT(" W");
        const auto SavingLabel=Year?TEXT("Ersparnis/Jahr"):TEXT("Ersparnis");
        const FString Compared=Col?(Delta>0?FString(TEXT("+")):FString())+Euros(Delta):Duration;
        if(Expanded)
        {
            if(Model && Model->coupling==1)
                Label(Mid,561,FString::Printf(TEXT("Mikro-WR %d W   ·   Speicher max. %d W AC"),C.ac,Model->ac),18,Accent,424,true);
            else if(Model && Model->coupling==2)
                Label(Mid,561,FString::Printf(TEXT("%d PV-Eingänge   ·   %d Wp   ·   zum WR max. %d W DC"),Model->inputs,Model->pv,Model->ac),18,Accent,424,true);
            else if(Model)
                Label(Mid,561,FString::Printf(TEXT("%d MPPT   ·   %d Wp   ·   max. %d W AC"),Model->inputs,Model->pv,Model->ac),18,Accent,424,true);
            if(C.wh)
            {
                const auto BatteryLimits=solar::reserveui::limits(B.spec(),Live.reservePercent);
                const bool Manual=C.policy==solar::Policy::Reserve;
                const FString ModeText=Manual?FString():Local(TEXT("Eigenverbrauch"))+TEXT("   ·   ");
                Button(mode(Col),C.policy==solar::Policy::Direct?FString(TEXT("Direktbetrieb    >")):
                    ModeText+Local(TEXT("Reserve"))+TEXT(" ")+Num(100.*BatteryLimits.effective(Manual),1)+TEXT(" %    >"),true);
                Label(Mid,638,CycleText(C.cycle),18,C.cycle.source==solar::TestBench::StorageCycle::Standard?Soft:Accent,422,true);
            }
            else if(Model)
            {
                Label(Mid,588,(Model->sunny>0.?FString(TEXT("Computer Bild")):FString(TEXT("Hersteller")))+
                    TEXT("   ·   EU-Wirkungsgrad ")+Num(Model->euroEfficiency,1)+TEXT(" %"),18,Soft,423,true);
                if(Model->sunny>0.)
                {
                    Label(Mid,613,TEXT("Testtage   ·   Spitze ")+Num(Model->sunny,2)+TEXT(" / wechselhaft ")+Kwh(Model->variable),18,Snow,422,true);
                    // Published AC test-day readings above are already net measurements.
                    Label(Mid,636,Local(TEXT("Umwandlungsfaktor"))+TEXT("   ")+
                        ThreePlaces(solar::efficiency::otherFactor)+TEXT(" × ")+
                        ThreePlaces(Model->euroEfficiency*.01)+TEXT(" = ")+
                        ThreePlaces(solar::efficiency::systemFactor(B)),17,Mint,422,true);
                }
            }
            else Label(Mid,605,TEXT("Direktverbrauch und Einspeisung"),19,Soft,409,true);
            Label(X+15,664,TEXT("Leistung   ")+Power,19,Soft,206);
            Typeface(X+331,662,Kwh(C.pv),22,Snow,213,true,1);
            Label(X+15,688,Charge+TEXT("   ")+LevelText,18,Mint,194);
            Label(X+331,688,CapacityText,18,Snow,212,true);
        }
        else if(PlayerView.LabDevice && !PlayerView.LabStats)
        {
            // Technik: the data sheet, eight lines a page, level across A, B, C.
            Box(X+1,552,454,1,Border);
            const auto* Sheets=LabSheets(PlayerView);
            const int Leaf=FMath::Clamp(PlayerView.LabSheetPage,0,solar::labspecs::pageCount-1);
            FaceTracking=95;
            DrawFace(X+15,562,SolarShout(Local(FString(UTF8_TO_TCHAR(solar::labspecs::pageNames[Leaf])))),14.5f,Accent,320,false,1);
            FaceTracking=0;
            for(int Dir:{-1,1})
            {
                const auto Turn=sheetStep(Col,Dir);
                Hover(Turn.x,Turn.y,Turn.w,Turn.h,7);
                Line(Turn.center()-Dir*3,Turn.mid()-5,Turn.center()+Dir*2,Turn.mid(),1.7f,Snow);
                Line(Turn.center()-Dir*3,Turn.mid()+5,Turn.center()+Dir*2,Turn.mid(),1.7f,Snow);
            }
            DrawFace(X+400,561,FString::Printf(TEXT("%d/%d"),Leaf+1,solar::labspecs::pageCount),16,Soft,36,true,0);
            for(int I=0;I<solar::labspecs::perPage;++I)
            {
                const int Entry=Leaf*solar::labspecs::perPage+I;
                const auto& Spec=solar::labspecs::lines[Entry];
                const auto& Cell=Sheets[Col].cells[Entry];
                const float At=sheetLine(I);
                if(I) Box(X+15,At-3,426,1,Well);
                Label(X+15,At,FString(UTF8_TO_TCHAR(Spec.label)),17,Soft,236);
                const bool Lead=((solar::labspecs::best(Sheets,3,Entry)>>Col)&1)!=0;
                FString SpecReading=SheetText(Spec,Cell);
                if(Entry==10 && Cell.known)
                {
                    const auto SpecOrigin=solar::efficiency::conversion(B);
                    if(SpecOrigin.basis>1)
                    {
                        const FString SpecKind=SpecOrigin.basis==2?Local(TEXT("Mittel der Marke")):Local(TEXT("Klassenmittel"));
                        SpecReading+=TEXT(" · ")+SpecKind;
                    }
                }
                Typeface(X+346,At-1,SpecReading,18,!Cell.known?Border:Lead?Accent:Snow,188,true,Cell.known?1:0);
            }
            continue;
        }
        else if(PlayerView.LabStats)
        {
            // Bilanz: the year 2025 under four household tariffs and three
            // charging strategies. Both Modul 3 results stand beside the
            // plain ones, with the conditions for that grid fee below.
            Box(X+1,552,454,1,Border);
            const auto* Rates=LabTariffs(PlayerView,Col);
            const int Chosen=FMath::Clamp(PlayerView.LabStrategy[Col],0,solar::tariff::strategyCount-1);
            // The head line turns the page: the tariff table, then the same
            // year under both kinds of weather.
            const bool WeatherPage=PlayerView.LabBalancePage==1;
            const auto Leaf=balanceTurn(Col);
            Hover(Leaf.x,Leaf.y,Leaf.w,Leaf.h,6);
            FaceTracking=95;
            DrawFace(X+15,563,SolarShout(Local(WeatherPage?TEXT("Wetterjahr"):TEXT("Tarif 2025"))),13.5f,Soft,98,false,1);
            FaceTracking=0;
            Line(Leaf.x+Leaf.w-11,Leaf.mid()-4,Leaf.x+Leaf.w-7,Leaf.mid(),1.5f,Soft);
            Line(Leaf.x+Leaf.w-11,Leaf.mid()+4,Leaf.x+Leaf.w-7,Leaf.mid(),1.5f,Soft);
            if(WeatherPage)
            {
                // aWATTar with the chosen strategy. The five-year mean of
                // every date is the result and stands first; a single year
                // with its bright and dull days stands beside it for
                // reference only. Monthly irradiation is the same.
                constexpr const TCHAR* Heads[]={TEXT("Fünfjahresmittel"),TEXT("Einzeljahr"),TEXT("Differenz")};
                constexpr const TCHAR* Names[]={TEXT("Ertrag"),TEXT("Eigenverbrauch"),TEXT("Netzbezug"),TEXT("Ersparnis")};
                for(int Kind=0;Kind<3;++Kind) DrawFace(yearColumn(Col,Kind),562,Local(Heads[Kind]),13.5f,Kind?Soft:Snow,100,true,Kind?0:1);
                const bool Both=Rates && Rates->Weather[0].valid && Rates->Weather[1].valid;
                const int Picked=Both && Rates->Weather[0].supported?Chosen:0;
                double Figures[2][4]{};
                if(Both)
                    for(int Kind=0;Kind<2;++Kind)
                    {
                        const auto& Annual=Rates->Weather[Kind].rows[Picked].energy;
                        Figures[Kind][0]=Annual.pvKWh;
                        Figures[Kind][1]=Annual.pvKWh-Annual.exportKWh;
                        Figures[Kind][2]=Annual.importKWh;
                        Figures[Kind][3]=Rates->Weather[Kind].gridOnlyEuro-Annual.costEuro;
                    }
                for(int Item=0;Item<4;++Item)
                {
                    const float At=yearLine(Item)+2;
                    if(Item) Box(X+15,yearLine(Item)-1,426,1,Well);
                    DrawFace(X+15,At,Local(Names[Item]),16,Snow,118,false,0);
                    const FString Suffix=Item==3?TEXT(" €"):TEXT(" kWh");
                    for(int Kind=0;Kind<2;++Kind)
                        DrawFace(yearColumn(Col,Kind),At,Both?Num(Figures[Kind][Item],0)+Suffix:FString(Rates?TEXT("–"):TEXT("…")),
                            16.5f,Both && !Kind?Snow:Soft,100,true,Both && !Kind?1:0);
                    if(!Both) continue;
                    // More purchase is the worse direction, more of the rest the better.
                    const double Gap=Figures[1][Item]-Figures[0][Item];
                    const bool Level=FMath::Abs(Gap)<.5,Gain=Item==2?Gap<0.:Gap>0.;
                    DrawFace(yearColumn(Col,2),At,Level?FString(TEXT("0"))+Suffix:(Gap>0.?FString(TEXT("+")):FString())+Num(Gap,0)+Suffix,
                        16.5f,Level?Soft:Gain?LocalBar:Caution,100,true,0);
                }
                FString Basis;
                if(!Rates) Basis=Local(TEXT("Berechnung …"));
                else if(!Both) Basis=Local(TEXT("Nicht verfügbar"));
                else
                {
                    Basis=FString(TEXT("aWATTar 2025   ·   "))+(Picked==1?FString::Printf(TEXT("%d–%d h"),PlayerView.LabWindowFrom,
                        PlayerView.LabWindowUntil?PlayerView.LabWindowUntil:24):Local(Picked?TEXT("Intelligent"):TEXT("Nur Solarstrom")));
                }
                DrawFace(X+15,659,Basis,13.5f,Soft,426,false,0);
                Label(X+15,672,TEXT("Einzeljahr: helle und trübe Tage nach der Verteilung des Klarheitsindex,"),12,Soft,426);
                Label(X+15,684,TEXT("Monatssummen der Einstrahlung wie im Mittel der Jahre 2021 bis 2025."),12,Soft,426);
            }
            else
            {
                constexpr const TCHAR* Short[]={TEXT("aWATTar"),TEXT("Rheine"),TEXT("aWATTar *"),TEXT("Rheine *")};
                for(int I=0;I<solar::tariff::planCount;++I) DrawFace(tariffColumn(Col,I),561,Short[I],16,I<2?Snow:Soft,76,true,1);
                for(int Way=0;Way<solar::tariff::strategyCount;++Way)
                {
                    const auto Band=tariffRow(Col,Way);
                    if(Way==Chosen) Round(Band.x,Band.y,Band.w,Band.h,6,Selected);
                    Hover(Band.x,Band.y,Band.w,Band.h,6);
                    const float At=Band.y+2;
                    if(Way==1)
                    {
                        for(int Dir:{-1,1})
                        {
                            const auto Step=windowStep(Col,Dir);
                            Line(Step.center()-Dir*3,Step.mid()-5,Step.center()+Dir*2,Step.mid(),1.7f,Snow);
                            Line(Step.center()-Dir*3,Step.mid()+5,Step.center()+Dir*2,Step.mid(),1.7f,Snow);
                        }
                        DrawFace(X+67,At,FString::Printf(TEXT("%d–%d h"),PlayerView.LabWindowFrom,
                            PlayerView.LabWindowUntil?PlayerView.LabWindowUntil:24),16,Snow,70,true,Way==Chosen?1:0);
                    }
                    else DrawFace(X+15,At,Local(Way?TEXT("Intelligent"):TEXT("Nur Solarstrom")),16,Snow,116,false,Way==Chosen?1:0);
                    for(int I=0;I<solar::tariff::planCount;++I)
                    {
                        FString Figure=Rates?TEXT("–"):TEXT("…");
                        FLinearColor Paint=Soft;
                        if(Rates && Rates->Plan[I].valid)
                        {
                            const auto& Annual=Rates->Plan[I].rows[Way].energy;
                            if(!Way)
                            {
                                Figure=Num(Annual.costEuro,0)+TEXT(" €");
                                Paint=Snow;
                            }
                            else if(Rates->Plan[I].supported)
                            {
                                Figure=(Annual.savedEuro>.005?FString(TEXT("+")):FString())+Num(Annual.savedEuro,1)+TEXT(" €");
                                Paint=Annual.savedEuro<-.005?Caution:Annual.savedEuro>.005?LocalBar:Soft;
                            }
                        }
                        DrawFace(tariffColumn(Col,I),At,Figure,16.5f,Paint,76,true,Way==Chosen?1:0);
                    }
                }
                FString Detail,Rest;
                if(!Rates) Detail=Local(TEXT("Berechnung …"));
                else if(!Rates->Plan[0].valid) Detail=Local(TEXT("Nicht verfügbar"));
                else if(!Rates->Plan[0].supported) Detail=Local(TEXT("Kein Laden aus dem Netz"));
                else
                {
                    const auto& Pick=Rates->Plan[0].rows[Chosen];
                    Detail=FString(TEXT("aWATTar   ·   "))+Local(TEXT("Netz → Akku"))+TEXT(" ")+Num(Pick.energy.gridChargeKWh,0)+
                        TEXT(" kWh   ·   ")+Num(Pick.energy.cycles,0)+TEXT(" ")+Local(TEXT("Zyklen"))+
                        TEXT("   ·   SOC ")+Num(Pick.socMin*100.,0)+TEXT("–")+Num(Pick.socMax*100.,0)+TEXT(" %");
                }
                if(Rates && Rates->Plan[0].valid && C.wh)
                {
                    // Standby of the unit over the year, beside the bill above:
                    // hours without charging or discharging, energy at the grid
                    // and from the battery, and what both cost under aWATTar.
                    const auto& Pick=Rates->Plan[0].rows[Rates->Plan[0].supported?Chosen:0];
                    Rest=Local(TEXT("Standby im Jahr"))+TEXT("   ·   ");
                    if(Pick.idleHours>0.)
                    {
                        Rest+=Num(Pick.idleHours,0)+TEXT(" h   ·   ")+Local(TEXT("Netz"))+TEXT(" ")+Num(Pick.idleGridKWh,1)+TEXT(" kWh   ·   ")+
                            Local(TEXT("Akku"))+TEXT(" ")+Num(Pick.idleBatteryKWh,1)+TEXT(" kWh   ·   ")+Num(Pick.idleEuro,2)+TEXT(" €");
                    }
                    else Rest+=TEXT("–");
                }
                DrawFace(X+15,643,Detail,13.5f,Soft,426,false,0);
                if(!Rest.IsEmpty()) DrawFace(X+15,657,Rest,13.5f,Soft,426,false,0);
                Label(X+15,672,TEXT("* Zeitvariables Netzentgelt nach § 14a EnWG (Modul 3): nur mit steuerbarer"),12,Soft,426);
                Label(X+15,684,TEXT("Verbrauchseinrichtung über 4,2 kW, intelligentem Messsystem (iMSys) und Modul 1."),12,Soft,426);
            }
        }
        else
        {
            Box(X+1,558,454,1,Border);
            Label(X+15,569,TEXT("Leistung"),18,Soft,183);
            Label(X+220,569,TEXT("Erzeugt"),18,Soft,217);
            Typeface(X+15,590,Power,29,Snow,191,false,1);
            Typeface(X+220,590,Kwh(C.pv),29,Snow,220,false,1);
            Label(X+15,630,Charge,18,Soft,169);
            Label(X+390,629,LevelText,20,Snow,101,true);
            if(C.wh)
            {
                Round(X+15,655,425,5,2.5f,Selected);
                if(Soc>.001) Round(X+15,655,float(425.*Soc),5,2.5f,Accent);
            }
            Label(X+15,666,CapacityText,18,Soft,425);
        }
        const float Divider=Expanded?710.f:698.f;
        Box(X+1,Divider,454,1,Border);
        const auto Trial=Year?PreviewTariff(PlayerView,Col):TariffPreview{};
        Label(X+15,Divider+(Expanded?4:10),SavingLabel,19,Soft,208);
        Typeface(X+337,Divider+5,Euros(Saved),Expanded?32:37,Accent,207,true,1);
        if(Trial.Offer>=0)
        {
            constexpr const TCHAR* OfferNames[]={TEXT("aWATTar"),TEXT("Rheine"),TEXT("aWATTar *"),TEXT("Rheine *")};
            DrawFace(X+15,Divider+(Expanded?25:32),Local(TEXT("Tarif separat"))+TEXT(" · ")+OfferNames[Trial.Offer]+
                (Trial.Cents>0?TEXT(" +"):TEXT(" "))+Euros(Trial.Cents),14.f,Trial.Cents<0?Caution:Soft,215,false,1);
        }
        Label(X+15,751,Col?TEXT("Gegenüber A"):TEXT("Referenz A"),18,Soft,170);
        Typeface(X+360,750,Compared,19,Snow,164,true,1);
    }
    if(SxtParallel)
    {
        const auto Spec=solar::pvdata::input("sxt500",0);
        Label(720,785,FString::Printf(TEXT("SunEnergyXT 500 / Pro · Je MPPT %.0f W, %.0f A, maximal %.0f A Kurzschlussstrom. Parallelbelegung prüfen."),
            Spec.pMax,Spec.iMax,Spec.iscMax),19,Caution,1390,true);
    }
    else if(Warning)
        Label(720,785,TEXT("Nur Simulation   ·   3 Module je Eingang können die Stromgrenze überschreiten. Nicht nachbauen!"),20,Caution,1390,true);
    else if(Pair)
    {
        const bool More=PlayerView.UpgradeComparing && PlayerView.PairLift<pairTravel-.5f;
        Label(More?600:720,785,TEXT("Beide Anlagen im selben Zeitraum   ·   Ziehen zum Drehen   ·   Mausrad zum Zoomen"),18,Soft,More?1130:1390,true);
        if(More)
        {
            // More figures wait below the bottom line.
            Round(pairMore.x,pairMore.y,pairMore.w,pairMore.h,12,ActionBlue);
            Typeface(pairMore.center()-10,pairMore.y+3,TEXT("Weitere Zahlen unten"),17,OnAccent,pairMore.w-46,true,1);
            const float TipX=pairMore.x+pairMore.w-20,TipY=pairMore.mid()+6;
            Line(TipX,TipY-12,TipX,TipY,2.2f,OnAccent);
            Line(TipX-5,TipY-5,TipX,TipY,2.2f,OnAccent);
            Line(TipX+5,TipY-5,TipX,TipY,2.2f,OnAccent);
        }
    }
    else if(PlayerView.LabStats && Year)
        Label(720,785,TEXT("Vergleich mit A   ·   Gleiche Montagekosten und konstanter Strompreis"),18,Soft,1390,true);
    else if(PlayerView.LabStats)
        Label(720,785,TEXT("Grün   Eigenverbrauch   ·   Blau   Netzbezug   ·   Nur Simulation"),18,LocalBar,1390,true);
    else if(Expanded)
        Label(720,785,Test.practice()?TEXT("Praxiswerte   ·   Nur der Speicherwirkungsgrad wird angepasst   ·   Direkte PV-Erzeugung unverändert"):
            TEXT("AC-Limit am Hausnetz   ·   1–4   Zeitraum   ·   Tab   Tempo   ·   Umschalt + 1–6   Sprung"),18,Soft,1390,true);
    else Label(720,785,Storage?
        TEXT("Simulation   ·   Leistung und Erzeugung enthalten auch Solarstrom zum Laden der Batterie. Ersparnis ohne Anschaffungskosten."):
        TEXT("Simulation   ·   Ersparnis ohne Anschaffungskosten   ·   Ziehen zum Drehen   ·   Mausrad zum Zoomen"),17,Soft,1390,true);
}

#include "SolarACLimit.inl"
