#include "SolarRuntime.h"
#include "SolarEconomics.h"
#include "SolarPhoto.h"
#include "SolarDayGrade.h"
#if __has_include("ProductOverlapCases.h") && __has_include("SolarOverlaps.inl")
#include "ProductOverlapCases.h"
#endif
#include "SolarFreightView.h"

#include "ContentStreaming.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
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
    CanSave=CareerMode=false;
    CaptureIndex=0;
    CaptureLimit=solarcapture::Count;
    CaptureGroup=0;
    if(Chosen==TEXT("umwelt")) { CaptureGroup=1; CaptureLimit=6; }
    else if(Chosen==TEXT("pruefung")) { CaptureGroup=2; CaptureLimit=7; }
    else if(Chosen==TEXT("produkte")) { CaptureGroup=3; CaptureLimit=1; }
    else if(Chosen==TEXT("ueberschneidung")) { CaptureGroup=4; CaptureLimit=10; }
    else if(Chosen==TEXT("innen")) { CaptureGroup=5; CaptureLimit=10; }
    else if(Chosen==TEXT("abnahme")) { CaptureGroup=6; CaptureLimit=11; }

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
        else if(CaptureGroup==2)
        {
            constexpr const TCHAR* Cases[]={TEXT("Normal"),TEXT("Series"),TEXT("Parallel"),TEXT("Loss"),
                TEXT("Zendure8"),TEXT("Anker12"),TEXT("Anker16")};
            ShotIndex=5;
            CaptureLabel=Cases[CaptureIndex];
        }
        else ShotIndex=CaptureGroup==5?14:33;
    }
    else if(!Film) CaptureLabel=solarcapture::Views[CaptureIndex];

    const int32 Preset=CaptureGroup?ShotIndex-solarcapture::Base:Study?solarcapture::StudyShots[CaptureIndex/solarcapture::StudySpan]:Film?0:CaptureIndex-solarcapture::Base;
    const bool Operator=Preset>=21 && Preset<=23;
    const int32 Shot=Operator?1:Preset>=24?-1:Preset;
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
        const auto Sky=Preset==34?Irr::Cloudy:Preset==35 || Preset==41 || Preset==45?Irr::Rain:Preset==39?Irr::Snow:Irr::Sunny;
        Life.begin(Session.cfg,Session.settledPolicy,2027,Preset==39?1:6,15,Hours[Preset-32]);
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
        Session.cfg.emptyLot=false;
        Session.plan(true);
        if(!Session.reviewOrder() || (Shot!=4&&!Session.approveOrder()))
        { StopCapture(TEXT("Checkout rejected the preset.")); return; }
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
        CareerMode=Shot==19;
        if(CareerMode)
        {
            G.cfg=Build{Site::Fence,3,0,1};
            G.cfg.city=0;
        }
        G.cfg.emptyLot=false;
        G.plan(!CareerMode);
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
    const bool Morning=CaptureGroup==5 || CaptureLabel==TEXT("05-morning") || CaptureLabel==TEXT("05-1930") || FParse::Param(FCommandLine::Get(),TEXT("SolarMorning"));
    const bool Expand=CaptureLabel==TEXT("07-expansion") || FParse::Param(FCommandLine::Get(),TEXT("SolarExpand"));
    const bool CompareLab=CaptureLabel.StartsWith(TEXT("06-")) || FParse::Param(FCommandLine::Get(),TEXT("SolarThree"));
    if(Shot==7 && (Morning || Expand || CompareLab))
    {
        Session.initializeEnvironment();
        Life.begin(Session.cfg,Session.settledPolicy,2027,6,15,CompareLab?12.:6.4);
        Life.running=false;
        if(!Session.beginUpgrade(Profile)) { StopCapture(TEXT("Cannot initialize continuous mode")); return; }
        Life.setInvestment(Session.receipt.total,Session.upgrade.spentCents);
        Session.phone=false;
        Session.celebration=0.;
        Inspect=true;
        if(Expand) AppView=6;
        if(CompareLab)
        {
            OpenTestBench();
            if(!TestBench.cycle(1,1) || !TestBench.cycle(2,-1))
            { StopCapture(TEXT("Three comparison setups unavailable")); return; }
        }
    }
#include "SolarAcceptance.inl"
    CaptureWithHud=!Study && (Film || View==solar::photo::View::Plan || Shot>=4);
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
    if(++StableFrames<(Cut?16:3)) return;
    if(ReadySince==0.)
    {
        if(IStreamingManager::Get().BlockTillAllRequestsFinished(1.f,false)>0) return;
        ReadySince=Now;
        StableFrames=16;
    }
    const bool Catalogue=CaptureGroup==3 || CaptureGroup==4 || CaptureGroup==5;
    if(Cut && (Now-ReadySince<(Catalogue?1.:3.) || StableFrames<(Catalogue?32:80))) return;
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

