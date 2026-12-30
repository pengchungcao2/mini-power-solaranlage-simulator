#include "SolarRuntime.h"
#include "SolarArchive.h"
#include "SolarAdvisor.h"
#include "SolarFront.h"
#include "Async/Async.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Misc/Paths.h"

FString ASolarPawn::ArchivePath(int I) const
{
    // Cold-load tours only consume fixtures and never share slots with a
    // normal replay (which writes slot 1) or the player's household.
    const FString Root=FPaths::ProjectSavedDir()/(!Tour.IsValid()?TEXT("SaveGames"):
        FParse::Param(FCommandLine::Get(),TEXT("SolarRestoreCheck"))?TEXT("Tours/RestoreQA"):TEXT("Tours/ArchiveQA"));
    return FPaths::ConvertRelativePathToFull(Root/FString::Printf(TEXT("Anlage-%d.swa"),I+1));
}

struct FSolarArchiveRecovery
{
    solar::Game Game;
    solar::Life Household;
    std::vector<solar::archive::MountChoice> Choices;
    solar::archive::Selection SourceSlot;
    int Award=0,Selected=0;
    bool Main=false,AdjustedAC=false;
};

// One worker at a time, using only immutable slot data. Prioritize a
// selected/edited slot, then warm numeric shortcuts while the menu is idle.
struct FSolarArchivePreview
{
    static constexpr int Count=solar::archive::slotCount;
    struct FRow
    {
        solar::archive::Selection File;
        solar::archive::Preview Ready;
        bool Tried=false;
        FDateTime When{};
        bool Occupied=false;

        void Inspect(const TCHAR* Path)
        {
            auto Next=solar::archive::inspectSlot(Path,File);
            if(Next!=File) { File=MoveTemp(Next); Ready.reset(); Tried=false; }
            auto& FS=IFileManager::Get();
            const auto Backup=FString(Path)+TEXT(".bak");
            When=File?FS.GetTimeStamp(File->backup?*Backup:Path):FDateTime{};
            Occupied=File || FS.FileExists(Path) || FS.FileExists(*Backup);
        }
    };
    FRow Rows[Count];
    TFuture<TArray<FRow>> Startup;
    solar::archive::Selection Confirmed,Working;
    TFuture<solar::archive::Preview> Pending;
    int Busy=-1,Priority=-1;

    void Collect()
    {
        if(Busy<0 || !Pending.IsReady()) return;
        if(Rows[Busy].File==Working) Rows[Busy].Ready=Pending.Get();
        Working.reset();
        Pending=TFuture<solar::archive::Preview>();
        Busy=-1;
    }
    void Queue(int Preferred=-1)
    {
        if(Preferred>=0) Priority=Preferred;
        Collect();
        if(Busy>=0) return;
        auto Needed=[this](int I){return I>=0 && I<Count && Rows[I].File && !Rows[I].Tried;};
        int Next=Priority;
        Priority=-1;
        if(!Needed(Next))
        {
            for(Next=0;Next<Count && !Needed(Next);++Next) {}
            if(Next==Count) return;
        }
        Busy=Next;
        Working=Rows[Next].File;
        Rows[Next].Tried=true;
        Pending=Async(EAsyncExecution::ThreadPool,[File=Working]()
        {
            return solar::archive::prepare(File->source);
        });
    }
};

namespace solararchiveui
{
constexpr int count=solar::archive::slotCount;
constexpr solarfront::Rect previous{215,512,135,49},next{1090,512,135,49};
constexpr solarfront::Rect accept{877,648,348,57},cancel{215,648,212,57};
const TCHAR* surface(solar::Face F)
{
    using Face=solar::Face;
    switch(F)
    {
        case Face::Ground:return TEXT("Boden");
        case Face::Terrace:return TEXT("Balkon");
        case Face::Facade:return TEXT("Fassade");
        case Face::Roof:return TEXT("Dach");
        case Face::Rear:return TEXT("Dachrückseite");
        case Face::EG:return TEXT("Erdgeschoss");
        case Face::OG:return TEXT("Obergeschoss");
        default:return TEXT("–");
    }
}
int digit(APlayerController* PC)
{
    const FKey Keys[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,
        EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::NumPadZero,EKeys::NumPadOne,
        EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,
        EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
    for(int I=0;I<20;++I) if(PC->WasInputKeyJustPressed(Keys[I])) return I%10;
    return -1;
}
}

void ASolarPawn::DescribeSlot(int I,bool Scanned)
{
    auto& Slot=ArchivePreview->Rows[I];
    if(!Scanned) Slot.Inspect(*ArchivePath(I));
    const auto& File=Slot.File;
    SlotExists[I]=bool(File);
    SlotBackup[I]=File && File->backup;
    SlotRevision[I]=File?File->info.revision:0;
    SlotStamp[I]=0;
    SlotName[I]=FString::Printf(TEXT("Anlage %02d"),I+1);
    SlotTime[I].Reset();
    if(File)
    {
        const auto& Info=File->info;
        const bool Main=!File->backup;
        const auto When=Slot.When;
        SlotStamp[I]=When.GetTicks();
        if(!Info.title.empty()) SlotName[I]=Info.title.c_str();
        SlotText[I]=FString::Printf(TEXT("%d Mod.   ·   %d Wp   ·   Tag %d"),Info.panels,Info.watts,Info.day);
        SlotTime[I]=FString::Printf(TEXT("%s%s UTC   ·   %.1f kWh erzeugt"),Main?TEXT(""):TEXT("Sicherung   ·   "),
            *When.ToString(TEXT("%d.%m.%Y   %H:%M")),Info.pv);
    }
    else
    {
        SlotName[I].Reset();
        SlotText[I]=Slot.Occupied?TEXT("Nicht lesbar"):TEXT("Leer");
    }
    ArchiveLatest=-1;
    for(int K=0;K<solararchiveui::count;++K)
        if(SlotExists[K] && (ArchiveLatest<0 || SlotStamp[K]>SlotStamp[ArchiveLatest])) ArchiveLatest=K;
}

void ASolarPawn::PrefetchArchives()
{
    if(ArchivePreview) return;
    ArchivePreview=MakeShared<FSolarArchivePreview>();
    TArray<FString> Paths;
    Paths.Reserve(solararchiveui::count);
    for(int I=0;I<solararchiveui::count;++I) Paths.Add(ArchivePath(I));
    // The menu receives an immutable snapshot. The selected slot's bytes
    // are always checked again before loading or writing, even for Shift+F9.
    const bool TestSlowIO=Tour.IsValid() && FParse::Param(FCommandLine::Get(),TEXT("SolarRestoreCheck")) &&
        FParse::Param(FCommandLine::Get(),TEXT("SolarSlowArchive"));
    ArchivePreview->Startup=Async(EAsyncExecution::ThreadPool,[Files=MoveTemp(Paths),TestSlowIO]()
    {
        if(TestSlowIO) FPlatformProcess::Sleep(2.f);
        TArray<FSolarArchivePreview::FRow> Inspected;
        Inspected.SetNum(Files.Num());
        int Newest=-1;
        for(int I=0;I<Files.Num();++I)
        {
            auto& RowData=Inspected[I];
            RowData.Inspect(*Files[I]);
            if(RowData.File && (Newest<0 || RowData.When>Inspected[Newest].When)) Newest=I;
        }
        if(Newest>=0)
        {
            auto& Quick=Inspected[Newest];
            Quick.Ready=solar::archive::prepare(Quick.File->source);
            Quick.Tried=true;
        }
        return Inspected;
    });
}

bool ASolarPawn::WaitingForSlots() const
{
    return ArchivePreview && ArchivePreview->Startup.IsValid() && !ArchivePreview->Startup.IsReady();
}

void ASolarPawn::WarmArchives()
{
    if(ArchivePreview) ArchivePreview->Queue();
}

void ASolarPawn::ScanArchives()
{
    static const bool Measure=FParse::Param(FCommandLine::Get(),TEXT("SolarPerf"));
    const double Start=Measure?FPlatformTime::Seconds():0.;
    if(!ArchivePreview) ArchivePreview=MakeShared<FSolarArchivePreview>();
    auto& Startup=ArchivePreview->Startup;
    const bool Prefetched=Startup.IsValid() && Startup.IsReady();
    if(Prefetched)
    {
        auto Files=Startup.Get();
        for(int I=0;I<Files.Num();++I) ArchivePreview->Rows[I]=MoveTemp(Files[I]);
    }
    Startup=decltype(ArchivePreview->Startup){};
    ArchivePreview->Confirmed.reset();
    for(int I=0;I<solararchiveui::count;++I) DescribeSlot(I,Prefetched);
    ArchivePreview->Queue(ArchiveLatest);
    if(Measure)
        UE_LOG(LogTemp,Display,TEXT("SolarPerf archive scanMs=%.3f prefetched=%d"),(FPlatformTime::Seconds()-Start)*1000.,int(Prefetched));
}

void ASolarPawn::OpenArchive(bool Fresh)
{
    ArchiveRecovery.Reset();
    RadioList=false;
    if(!Fresh) ScanArchives();
    ArchiveRow=ArchiveLatest>=0?ArchiveLatest:0;
    ArchiveAction=0;
    NoticeTime=0.f;
    StartTime={};
    RoomDrag=false;
    // Cancel returns to the same tab, including any uncommitted room
    // preview. Release pointer captures so a saved-game click cannot drag it.
    ArchiveReturn=Life.active?AppView:0;
    PhoneUI.select(PhoneUI.page);
    YardGrip=0;
    AppView=9;
}

void ASolarPawn::ArchiveChanged(int I)
{
    ArchiveRecovery.Reset();
    if(AppView!=9 || !ArchivePreview) OpenArchive();
    else DescribeSlot(I);
    ArchivePreview->Confirmed.reset();
    ArchivePreview->Queue(I);
    ArchiveRow=I;
    ArchiveAction=10;
}

void ASolarPawn::LoadArchive(int I)
{
    static const bool Measure=FParse::Param(FCommandLine::Get(),TEXT("SolarPerf"));
    const double Start=Measure?FPlatformTime::Seconds():0.;
    const auto Path=ArchivePath(I);
    if(!ArchivePreview) { ArchiveChanged(I); return; }
    ArchivePreview->Collect();
    const auto& RowData=ArchivePreview->Rows[I];
    const auto& Selected=RowData.File;
    // Pin the exact row shown on the first click. Never discard an active
    // household for a different file, even if its name or timestamp matches.
    if(!Selected || SlotRevision[I]!=Selected->info.revision || SlotBackup[I]!=Selected->backup ||
       (Life.active && (ArchiveAction!=2 || ArchiveRow!=I || ArchivePreview->Confirmed!=Selected)))
    {
        ArchiveChanged(I);
        return;
    }
    // Keep the live game intact until a player accepts a safe position.
    auto Pending=MakeShared<FSolarArchiveRecovery>();
    bool Reused=false;
    Pending->Main=!Selected->backup;
    Pending->SourceSlot=Selected;
    if(!solar::archive::load(*Path,Pending->Game,Pending->Household,Pending->Award,&Pending->AdjustedAC,
                             RowData.Ready,&Reused,Selected))
    {
        ArchiveChanged(I);
        return;
    }
    if(Pending->Game.cfg.legacyEquipment)
    {
        Pending->Choices=solar::archive::mountChoices(Pending->Game,Pending->Household);
        if(AppView!=9) OpenArchive();
        ArchiveRow=I;
        ArchiveAction=0;
        ArchiveRecovery=Pending;
        return;
    }
    ArchiveRecovery=Pending;
    const double ReadEnd=Measure?FPlatformTime::Seconds():0.;
    AcceptArchive();
    if(Measure)
        UE_LOG(LogTemp,Display,TEXT("SolarPerf archive readMs=%.3f sceneMs=%.3f prepared=%d"),(ReadEnd-Start)*1000.,(FPlatformTime::Seconds()-ReadEnd)*1000.,int32(Reused));
}

void ASolarPawn::AcceptArchive()
{
    if(!ArchiveRecovery) return;
    auto& Pending=*ArchiveRecovery;
    if(Pending.Game.cfg.legacyEquipment)
    {
        if(!solar::archive::currentSlot(*ArchivePath(ArchiveRow),Pending.SourceSlot))
        { ArchiveChanged(ArchiveRow); return; }
        if(Pending.Selected<0 || Pending.Selected>=int(Pending.Choices.size()) ||
           !solar::archive::confirmMount(Pending.Game,Pending.Household,Pending.Choices[Pending.Selected]))
        {
            ArchiveAction=7;
            return;
        }
    }
    const bool Main=Pending.Main,AdjustedAC=Pending.AdjustedAC;
    Session=MoveTemp(Pending.Game);
    solaradvice::ui={}; // A saved game never inherits a private meter trace.
    Life=MoveTemp(Pending.Household);
    Award=Pending.Award;
    ArchiveRecovery.Reset();
    // Reopening F9 checks file bytes again but need not decode unchanged
    // rows. Refresh the latest timestamp on the next visit to Home.
    ArchivePreview->Confirmed.reset();
    ArchiveLatest=-2;
    ClearFreight();
    ++ForecastRevision;
    ArchiveReturn=0;
    PhoneUI.open();
    CareerMode=!Session.freePlay;
    Front=Page::Location;
    ReviewPage=Report::Score;
    Session.beginUpgrade(Profile);
    Session.phone=Session.review.compare=false;
    AppView=Arrival=MeterPage=0;
    Paused=ShowToday=TigoConfirm=RoomDrag=Dragging=Nudging=false;
    ReportWrite.Reset();
    LatestReport.Reset();
    Inspect=true;
    FloorUp=Session.cfg.unitAnchor().face==solar::Face::OG || Session.cfg.style()==4;
    Orbit=InspectPitch=RoomYaw=RoomTilt=0.;
    InspectZoom=RoomScale=1.;
    SetYardView(0); LensMix=0.;
    UpgradePlan=UpgradeChoice=UpgradePanelSlot=0; UpgradeSpot=-1; UpgradeT=0.;
    UpgradeError=UpgradeConfirm=UpgradeDragging=false;
    // Weather previews belong to the previous household. The committed
    // weather trial, if any, is already part of the restored Life.
    WeatherFX=0;
    RainLevel=CloudLevel=FlakeLevel=DriftLevel=0.f;
    RoomStorey=CarStamp=LastCover=-1;
    Life.layoutDirty=true;
    Rebuild();
    bArchiveRebuilt=true;
    FString Status=Main?TEXT("Anlage geladen"):TEXT("Sicherungskopie geladen");
    if(Session.cfg.equipmentAdjusted) Status+=TEXT(" · Geräte auf derselben Fläche versetzt");
    else if(AdjustedAC) Status+=TEXT(" · AC-Speicher auf den nächsten freien Platz versetzt");
    Message(*Status);
}

void ASolarPawn::WriteArchive(int I,const FString& Title)
{
    if(!Life.active) return;
    if(!ArchivePreview) { ArchiveChanged(I); return; }
    const auto Path=ArchivePath(I);
    auto& Files=IFileManager::Get();
    const bool Occupied=Files.FileExists(*Path) || Files.FileExists(*(Path+TEXT(".bak")));
    const bool Confirm=ArchiveRow==I && ArchiveAction==1;
    ArchiveRow=I;
    solar::archive::Selection Target;
    if(Occupied || SlotExists[I])
    {
        const auto Previous=SlotRevision[I];
        const auto Stamp=SlotStamp[I];
        const auto Before=ArchivePreview->Rows[I].File;
        DescribeSlot(I);
        const auto& File=ArchivePreview->Rows[I].File;
        if(!File) { ArchiveAction=10; return; }
        if(!Confirm || Before!=File || Previous!=SlotRevision[I] || Stamp!=SlotStamp[I])
        {
            ArchivePreview->Confirmed=solar::archive::confirmOverwrite(*Path,File);
            ArchiveAction=1;
            return;
        }
        Target=ArchivePreview->Confirmed;
        if(!Target) { ArchiveAction=10; return; }
    }
    const FString Name=Title.IsEmpty()?FString::Printf(TEXT("Anlage %02d"),I+1):Title;
    const bool Saved=solar::archive::save(*Path,Session,Life,Award,*Name,Target);
    ArchivePreview->Confirmed.reset();
    DescribeSlot(I);
    ArchivePreview->Queue(I);
    ArchiveAction=Saved && SlotExists[I]?5:6;
}

void ASolarPawn::EditArchive(int I)
{
    if(SlotBackup[I] || (!SlotExists[I] && !Life.active)) return;
    ArchiveRow=I;
    ArchiveAction=3;
    SlotDraft=SlotName[I];
    SlotCaret=SlotDraft.Len();
    SlotSelected=SlotCaret>0;
    SlotInvalid=false;
}

void ASolarPawn::EditArchiveInput(APlayerController* PC,bool Commit,bool Cancel)
{
    auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    if(Cancel) { ArchiveAction=0; return; }
    if(Commit)
    {
        const int I=ArchiveRow;
        const FString Name=SlotDraft.TrimStartAndEnd();
        if(!solar::archive::validTitle(*Name)) { SlotInvalid=true; return; }
        if(!SlotExists[I]) { WriteArchive(I,Name); return; }
        const auto& File=ArchivePreview->Rows[I].File;
        const bool Renamed=File && solar::archive::renameSlot(*ArchivePath(I),SlotRevision[I],*Name,File);
        DescribeSlot(I);
        ArchivePreview->Queue(I);
        ArchiveAction=Renamed?8:9;
        return;
    }
    const bool Ctrl=PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::RightControl);
    const bool Shift=PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
    if(Ctrl && Press(EKeys::A)) { SlotSelected=true; return; }
    if(Press(EKeys::Home) || Press(EKeys::End) || Press(EKeys::Left) || Press(EKeys::Right))
    {
        if(Press(EKeys::Home) || (SlotSelected && Press(EKeys::Left))) SlotCaret=0;
        else if(Press(EKeys::End) || SlotSelected) SlotCaret=SlotDraft.Len();
        else SlotCaret=FMath::Clamp(SlotCaret+(Press(EKeys::Left)?-1:1),0,SlotDraft.Len());
        SlotSelected=false;
        return;
    }
    if(Press(EKeys::BackSpace) || Press(EKeys::Delete))
    {
        const bool Back=Press(EKeys::BackSpace);
        if(SlotSelected) { SlotDraft.Reset(); SlotCaret=0; }
        else if(Back?SlotCaret>0:SlotCaret<SlotDraft.Len())
        {
            if(Back) --SlotCaret;
            SlotDraft.RemoveAt(SlotCaret,1);
        }
        SlotInvalid=SlotSelected=false;
        return;
    }
    FString Insert;
    if(Ctrl)
    {
        if(!Press(EKeys::V)) return;
        FPlatformApplicationMisc::ClipboardPaste(Insert);
        Insert.TrimStartAndEndInline();
        if(!solar::archive::validTitle(*Insert)) { SlotInvalid=true; return; }
    }
    else
    {
        const FKey Letters[]={EKeys::A,EKeys::B,EKeys::C,EKeys::D,EKeys::E,EKeys::F,EKeys::G,EKeys::H,EKeys::I,
            EKeys::J,EKeys::K,EKeys::L,EKeys::M,EKeys::N,EKeys::O,EKeys::P,EKeys::Q,EKeys::R,EKeys::S,
            EKeys::T,EKeys::U,EKeys::V,EKeys::W,EKeys::X,EKeys::Y,EKeys::Z};
        for(int I=0;I<26;++I) if(Press(Letters[I])) Insert.AppendChar(TCHAR((Shift?'A':'a')+I));
        const int Number=solararchiveui::digit(PC);
        if(Number>=0) Insert.AppendChar(TCHAR('0'+Number));
        if(Press(EKeys::SpaceBar)) Insert+=TEXT(" ");
        if(Press(EKeys::Hyphen) || Press(EKeys::Subtract)) Insert+=Shift?TEXT("_"):TEXT("-");
        if(Press(EKeys::Period) || Press(EKeys::Decimal)) Insert+=TEXT(".");
        if(Press(EKeys::Comma)) Insert+=TEXT(",");
        if(Press(EKeys::Add)) Insert+=TEXT("+");
    }
    if(Insert.IsEmpty()) return;
    if((SlotSelected?0:SlotDraft.Len())+Insert.Len()>solar::archive::maxTitle) { SlotInvalid=true; return; }
    if(SlotSelected) { SlotDraft.Reset(); SlotCaret=0; }
    SlotDraft.InsertAt(SlotCaret,Insert);
    SlotCaret+=Insert.Len();
    SlotInvalid=SlotSelected=false;
}

void ASolarPawn::ArchiveInput(APlayerController* PC)
{
    using namespace solarfront;
    auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    float X=0.f,Y=0.f;
    const bool Click=Press(EKeys::LeftMouseButton) && solarrun::Pointer(PC,X,Y);
    auto On=[&](solarfront::Rect R){return Click && R.hit(X,Y);};
    const bool Back=Press(EKeys::Escape) || Press(EKeys::F9) || On(archiveBack);
    if(ArchiveRecovery)
    {
        if(Back || Press(EKeys::BackSpace) || On(solararchiveui::cancel))
        {
            ArchiveRecovery.Reset();
            ArchiveAction=0;
            return;
        }
        const int Count=int(ArchiveRecovery->Choices.size());
        if(!Count)return;
        const int By=int(On(solararchiveui::next) || Press(EKeys::Right))-int(On(solararchiveui::previous) || Press(EKeys::Left));
        if(By)
        {
            ArchiveRecovery->Selected=(ArchiveRecovery->Selected+Count+By)%Count;
            ArchiveAction=0;
        }
        else if(On(solararchiveui::accept) || Press(EKeys::Enter))AcceptArchive();
        return;
    }
    if(ArchiveAction==3)
    {
        EditArchiveInput(PC,Press(EKeys::Enter) || On(archiveAccept),Back || On(archiveCancel));
        WarmArchives();
        return;
    }
    if(Back || Press(EKeys::BackSpace)) { AppView=ArchiveReturn; return; }
    if(Life.active && On(archiveExit))
    {
        if(ArchiveAction!=4) { ArchiveAction=4; return; }
        ResetMenu(); ReturnToMenu(); return;
    }
    if(Press(EKeys::Up) || Press(EKeys::Down))
    {
        ArchiveRow=(ArchiveRow+solararchiveui::count+(Press(EKeys::Up)?-1:1))%solararchiveui::count;
        if(ArchivePreview) ArchivePreview->Queue(ArchiveRow);
        ArchiveAction=0;
        return;
    }
    if(Press(EKeys::F2) || On(archiveTitle)) { EditArchive(ArchiveRow); return; }
    const int Number=solararchiveui::digit(PC);
    if(Number>=0)
    {
        ArchiveRow=Number?Number-1:solararchiveui::count-1;
        ArchiveAction=0;
        if(!Life.active && SlotExists[ArchiveRow]) LoadArchive(ArchiveRow);
        else if(ArchivePreview) ArchivePreview->Queue(ArchiveRow);
        return;
    }
    for(int I=0;I<solararchiveui::count;++I)
    {
        const bool Chosen=ArchiveRow==I;
        const bool Enter=Chosen && Press(EKeys::Enter);
        if(Life.active && (On(archiveWrite(I)) || (Enter && ArchiveAction==1)))
        { WriteArchive(I,SlotName[I]); return; }
        if(On(archiveName(I)) || (Enter && !SlotExists[I] && Life.active))
        { EditArchive(I); return; }
        if(SlotExists[I] && (On(archiveRead(I)) || Enter))
        {
            if(Life.active && (!Chosen || ArchiveAction!=2))
            {
                if(!ArchivePreview) { ArchiveChanged(I); return; }
                ArchivePreview->Confirmed=ArchivePreview->Rows[I].File;
                ArchivePreview->Queue(I);
                ArchiveRow=I; ArchiveAction=2; return;
            }
            LoadArchive(I);
            return;
        }
        if(On(archiveRow(I)))
        {
            ArchiveAction=0;
            ArchiveRow=I;
            if(!Life.active && SlotExists[I]) LoadArchive(I);
            else
            {
                if(ArchivePreview) ArchivePreview->Queue(I);
                if(Life.active && X<540.f) EditArchive(I);
            }
            return;
        }
    }
    // Arrange speculative work only after handling immediate loads.
    WarmArchives();
}

void ASolarHUD::ArchivePanel(const ASolarPawn& P)
{
    using namespace solarfront;
    using namespace solarui;
    const bool Active=P.Life.active;
    const int Action=P.ArchiveAction,Selected=P.ArchiveRow;
    const bool Editing=Action==3;
    auto Btn=[&](solarfront::Rect R,const TCHAR* Caption,bool Main=false)
    { Chip(R.x,R.y,R.w,R.h,Caption,Main); };
    Box(0,0,1440,810,rgb(0xeef3f7));
    if(P.ArchiveRecovery)
    {
        const auto& Pending=*P.ArchiveRecovery;
        const auto& System=Pending.Game.cfg;
        const auto Old=System.unitAnchor();
        const auto& Saved=Pending.Household;
        const int Count=int(Pending.Choices.size());
        const auto Warm=rgb(0xffaf75);
        Typeface(215,92,TEXT("Geräte neu platzieren"),38,Snow,970,false,1);
        DrawFace(215,150,P.SlotName[Selected],20,Soft,304,false,0);
        Label(534,150,FString::Printf(TEXT("%s   ·   Tag %d   ·   %.1f kWh erzeugt"),
            Pending.Main?TEXT("Spielstand"):TEXT("Sicherungskopie"),Saved.days+1,Saved.total.pv),20,Soft,689);
        Box(215,204,1010,1,Edge);
        Label(215,233,System.maxSupportWarning()?TEXT("Am Wandsockel sind bis zu 3 BP7000 möglich. Anlage auf den Boden versetzen."):
            System.hasACStore()?TEXT("Für Gerät und AC-Speicher fehlt am alten Standort Platz."):
            TEXT("Am alten Standort fehlt Platz für die Geräte."),23,Warm,1008);
        auto Location=[&](solar::Face Face,double U,double V,int Offset)
        {
            const auto Axis=Face==solar::Face::Facade?TEXT("Höhe"):TEXT("Position");
            auto Value=FString::Printf(TEXT("%s   ·   %s %.0f cm   ·   Y %.0f cm"),solararchiveui::surface(Face),Axis,U,V);
            if(Offset) Value+=FString::Printf(TEXT("   ·   AC bei Y %.0f cm"),V+Offset);
            return Value;
        };
        Label(215,290,TEXT("Bisher"),18,Soft,200);
        Label(215,319,Location(Old.face,Old.u,Old.v,System.acStoreOffset),22,Snow,1010);
        Box(215,368,1010,101,Sub);
        if(Count)
        {
            const auto& Choice=Pending.Choices[Pending.Selected];
            Label(237,381,FString::Printf(TEXT("Geprüfter Vorschlag   %d / %d"),Pending.Selected+1,Count),18,Mint,940);
            Typeface(237,418,Location(Choice.face,Choice.u,Choice.v,Choice.acOffset),23,Snow,970,false,1);
            if(Count>1)
            {
                Btn(solararchiveui::previous,TEXT("Zurück"));
                Btn(solararchiveui::next,TEXT("Weiter"));
            }
            Label(720,521,Action==7?TEXT("Position nicht mehr verfügbar. Bitte erneut auswählen."):
                TEXT("Die Anlage läuft erst nach deiner Bestätigung weiter."),19,Action==7?Warm:Soft,714,true);
            Btn(solararchiveui::accept,TEXT("Position übernehmen"),true);
        }
        else
        {
            Label(237,402,TEXT("Kein freier Platz gefunden. Der Spielstand bleibt unverändert."),21,Warm,940);
        }
        Label(215,592,TEXT("Originaldatei, Guthaben und bisherige Erträge bleiben erhalten."),19,Soft,1008);
        Btn(solararchiveui::cancel,TEXT("Abbrechen"));
        return;
    }
    Typeface(200,24,Active?TEXT("Meine Anlagen"):TEXT("Anlage laden"),37,Snow,700,false,1);
    const auto& L=P.Life;
    Label(200,77,Active?FString::Printf(TEXT("In Betrieb   ·   %d Module   ·   %d Wp   ·   %02d.%02d.%04d   ·   Tag %d"),
        P.Session.cfg.count,P.Session.cfg.count*P.Session.cfg.watts(),L.day,L.month,L.year,L.days+1):
        FString(TEXT("Gespeicherte Anlagen auf diesem Computer")),19,Soft,1000);
    Label(200,121,FString::Printf(TEXT("Platz %02d"),Selected+1),18,Mint,128);
    Label(322,121,P.SlotTime[Selected],18,Soft,898);
    if(Editing)
    {
        const auto R=archiveTitle;
        Box(R.x,R.y,R.w,R.h,P.SlotSelected?Teal:Sub);
        Box(R.x,R.y+R.h-3,R.w,3,P.SlotInvalid?rgb(0xc9501c):Mint);
        const auto Value=P.SlotSelected?P.SlotDraft:
            P.SlotDraft.Left(P.SlotCaret)+TEXT("|")+P.SlotDraft.Mid(P.SlotCaret);
        DrawFace(R.x+14,R.y+12,Value,22,Snow,R.w-103,false,1);
        Label(R.x+R.w-42,R.y+15,FString::Printf(TEXT("%d / %d"),P.SlotDraft.Len(),solar::archive::maxTitle),16,Soft,72,true);
        Btn(archiveAccept,P.SlotExists[Selected]?TEXT("Name ändern"):TEXT("Speichern"),true);
        Btn(archiveCancel,TEXT("Abbrechen"));
    }
    else
    {
        const FString Title=P.SlotExists[Selected]?P.SlotName[Selected]:
            Active?FString(TEXT("Name vergeben und speichern")):FString(TEXT("Platz nicht belegt"));
        const bool CanName=!P.SlotBackup[Selected] && (P.SlotExists[Selected] || Active);
        Box(200,157,602,51,Sub);
        if(CanName) Hover(200,157,602,51);
        if(P.SlotExists[Selected]) DrawFace(214,168,Title,23,Snow,526,false,1);
        else Typeface(214,168,Title,23,Soft,526,false,1);
        if(CanName) Label(757,173,TEXT("F2"),16,Mint,35);
        Label(823,161,Active?TEXT("Nur abgeschlossene Anlagen"):TEXT("Schnell laden mit 1–9 oder 0"),18,Snow,410);
        Label(823,185,TEXT("Pfeile   Auswählen     ·     Enter   Laden"),16,Soft,410);
    }
    const TCHAR* Tip=Editing?(P.SlotInvalid?TEXT("Bitte 1–32 Zeichen ohne Zeilenumbruch oder Sonderzeichen verwenden."):
        TEXT("Name eingeben   ·   Strg + A   Alles markieren   ·   Strg + V   Einfügen   ·   Enter   Bestätigen   ·   Esc   Abbrechen")):
        Action==1?TEXT("Diesen Spielstand ersetzen? Der bisherige Stand bleibt als Sicherung erhalten."):
        Action==2 || Action==4?TEXT("Ungespeicherte Änderungen gehen verloren. Bitte erneut bestätigen."):
        Action==5?TEXT("Anlage gespeichert. Mit „Name“ kannst du sie umbenennen."):
        Action==6?TEXT("Speichern fehlgeschlagen. Anlage und Speicherplatz prüfen."):
        Action==7?TEXT("Spielstand konnte nicht geladen werden."):
        Action==8?TEXT("Name gespeichert. Der Anlagenstand ist unverändert."):
        Action==9?TEXT("Name nicht gespeichert. Bitte den Spielstand prüfen."):
        Action==10?TEXT("Spielstand geändert oder nicht lesbar. Bitte erneut auswählen."):
        P.SlotBackup[Selected]?TEXT("Der letzte Stand ist beschädigt. Die Sicherungskopie ist verfügbar."):
        Active?TEXT("Mit „Name“ einen leeren Platz benennen und speichern. Bestehende Namen lassen sich getrennt ändern."):
        TEXT("Eine Zeile anklicken, um die Anlage fortzusetzen. Mit „Name“ änderst du nur die Bezeichnung.");
    Label(200,232,Tip,18,Action==5 || Action==8?Mint:Action==0 || (Editing && !P.SlotInvalid)?Soft:Gold,1040);
    for(int I=0;I<solararchiveui::count;++I)
    {
        const auto Row=archiveRow(I);
        const bool Current=I==Selected;
        // Light rows on the light page; the 1.008 palette keeps its dark pair.
        const bool Night=Snow.R+Snow.G+Snow.B>1.5f;
        Box(Row.x,Row.y,Row.w,Row.h,Current?Teal:Night?rgb(I%2?0x102c40:0x0d2536):rgb(I%2?0xffffff:0xf4f8fb));
        Label(213,Row.y+10,FString::Printf(TEXT("%02d"),I+1),18,Current?Mint:Soft,40);
        DrawFace(260,Row.y+9,P.SlotExists[I]?P.SlotName[I]:FString(TEXT("–")),19,Snow,270,false,0);
        Label(540,Row.y+11,P.SlotText[I],16,P.SlotBackup[I]?Mint:P.SlotExists[I]?Mint:Soft,229);
        if(Editing) continue;
        if(Active) Btn(archiveWrite(I),Current && Action==1?TEXT("Ersetzen?"):TEXT("Speichern"),Current && Action==1);
        if(P.SlotExists[I])
        {
            const bool Confirm=Current && Action==2;
            Btn(archiveRead(I),Confirm?TEXT("Wirklich?"):P.SlotBackup[I]?TEXT("Sicherung"):TEXT("Laden"),Confirm || (!Active && Current));
        }
        if(!P.SlotBackup[I] && (Active || P.SlotExists[I])) Btn(archiveName(I),TEXT("Name"));
    }
    Btn(archiveBack,Editing?TEXT("Abbrechen  ·  Esc"):Active?TEXT("Zur Anlage  ·  Esc"):TEXT("Zurück  ·  Esc"));
    if(Active && !Editing) Btn(archiveExit,Action==4?TEXT("Menü bestätigen"):TEXT("Hauptmenü"),Action==4);
}
