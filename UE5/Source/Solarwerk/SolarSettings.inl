#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "GameFramework/GameUserSettings.h"
#include "SolarSettingsScroll.inl"

// Window size chosen in the settings. Replays, captures and an explicit
// -SolarKeepWindow keep the size they were started with.
static void SolarApplyResolution(const solarsettings::Preferences& S,bool Automated)
{
    using namespace solarsettings;
    static const bool Fixed=FParse::Param(FCommandLine::Get(),TEXT("SolarKeepWindow")) ||
        FCString::Stristr(FCommandLine::Get(),TEXT("-SolarCapture")) || FCString::Stristr(FCommandLine::Get(),TEXT("-SolarTour"));
    if(Automated || Fixed || !GEngine || S.resolution<=0 || S.resolution>=int32(UE_ARRAY_COUNT(Resolutions)) || !windowFits(S.resolution)) return;
    if(auto* User=GEngine->GetGameUserSettings())
    {
        User->SetScreenResolution(FIntPoint(Resolutions[S.resolution].w,Resolutions[S.resolution].h));
        User->SetFullscreenMode(EWindowMode::Windowed);
        User->ApplyResolutionSettings(false);
        UE_LOG(LogTemp,Display,TEXT("SolarSettings window %d x %d"),Resolutions[S.resolution].w,Resolutions[S.resolution].h);
    }
}

// Scenery picked in the game, an optional key of the preferences file. A
// -SolarUmgebung= start parameter wins for its session and is not stored
// unless the player picks another scenery in that session.
static int32 SolarStoredSurroundings=-1;
static bool SolarSurroundingsPicked=false;
static bool SolarSurroundingsForced()
{
    FString Name;
    return FParse::Value(FCommandLine::Get(),TEXT("-SolarUmgebung="),Name);
}
int32 ASolarPawn::SurroundingsKind() const { return solarlook::Scene.Surroundings; }
void ASolarPawn::ChooseSurroundings(int32 Kind)
{
    Kind=FMath::Clamp(Kind,0,2);
    if(Kind==solarlook::Scene.Surroundings) return;
    solarlook::Scene.Surroundings=Kind;
    SolarSurroundingsPicked=true;
    SavePreferences();
    // The exterior stamp carries the scenery, so this rebuilds the village.
    // The snow layer is laid again on the next tick, as after an edit.
    if(Yard) Yard->Environment(Session.cfg);
    LastCover=-1;
}

// Automated runs never use the player's picture preference. Keep the same
// explicit Miniatur override for replay and preset screenshots.
static int32 SolarProbePicture()
{
    return FParse::Param(FCommandLine::Get(),TEXT("SolarMiniatur")) ? 1 : 0;
}

bool ASolarPawn::LoadPreferences()
{
    using solarsettings::Preferences;
    if(PreferencesFile.IsEmpty())
        PreferencesFile=FPaths::ProjectSavedDir()/(Tour.IsValid()?
            FString(TEXT("Tours/Settings-"))+FGuid::NewGuid().ToString()+TEXT(".ini"):
            FString(TEXT("Config/SolarwerkPreferences.ini")));
    FString Data;
    Preferences Read;
    int32 Version=0;
    const bool Found=FFileHelper::LoadFileToString(Data,*PreferencesFile) &&
        FParse::Value(*Data,TEXT("Version="),Version) && Version==1 &&
        FParse::Value(*Data,TEXT("MainVolume="),Read.mainVolume) &&
        FParse::Value(*Data,TEXT("EffectVolume="),Read.effectVolume) &&
        FParse::Value(*Data,TEXT("RadioVolume="),Read.radioVolume) &&
        FParse::Value(*Data,TEXT("Quality="),Read.quality) &&
        FParse::Value(*Data,TEXT("RenderScale="),Read.scale) &&
        Read.mainVolume>=0 && Read.mainVolume<=100 && Read.effectVolume>=0 && Read.effectVolume<=100 &&
        Read.radioVolume>=0 && Read.radioVolume<=100 && Read.quality>=0 && Read.quality<5 && Read.scale>=0 && Read.scale<6;
    FString Code;
    if(Found && FParse::Value(*Data,TEXT("Language="),Code))
        Read.language=solartext::index(TCHAR_TO_UTF8(*Code));
    // Older files stored the volume only. Missing switches retain the
    // default, including when a volume slider is set to zero.
    int32 RadioEnabled=1;
    if(Found && FParse::Value(*Data,TEXT("RadioEnabled="),RadioEnabled))
        Read.radioEnabled=RadioEnabled==1;
    // Optional since 1.009. Older files keep the start-up window.
    int32 Window=0;
    if(Found && FParse::Value(*Data,TEXT("Resolution="),Window) && Window>=0 && Window<int32(UE_ARRAY_COUNT(solarsettings::Resolutions)))
        Read.resolution=Window;
    // Optional. Without the key the picture style is Wohnlicht.
    int32 LookRead=0;
    if(Found && FParse::Value(*Data,TEXT("Look="),LookRead) && LookRead>=0 && LookRead<=1)
        Read.look=LookRead;
    // Optional since 1.009. Without the key the start-up scenery stays.
    int32 Scenery=-1;
    if(Found && FParse::Value(*Data,TEXT("Surroundings="),Scenery) && Scenery>=0 && Scenery<=2)
    {
        SolarStoredSurroundings=Scenery;
        if(!SolarSurroundingsForced() && !SolarSurroundingsPicked && solarlook::Scene.Surroundings!=Scenery)
        {
            solarlook::Scene.Surroundings=Scenery;
            if(Yard) Yard->Environment(Session.cfg);
        }
    }
    Settings=Found?Read:Preferences{};
    int32 GuideMode=0,SeenTips=0;
    if(Found && FParse::Value(*Data,TEXT("GuideMode="),GuideMode))
        FParse::Value(*Data,TEXT("GuideTips="),SeenTips);
    FirstGuide.saved=LastGuide=solarintro::Progress::restore(GuideMode,SeenTips);
    if(!Tour.IsValid() && CaptureIndex<0) FirstGuide.start();
    solarlook::ChoosePicture(Tour.IsValid() || CaptureIndex>=0 ? SolarProbePicture() : Settings.look);
    if(Tour.IsValid()) UE_LOG(LogTemp,Display,TEXT("SolarTour picture=%d"),int(solarlook::Picture));
    SolarApplyResolution(Settings,Tour.IsValid() || CaptureIndex>=0);
    SavedPreferences=Settings;
    RadioPlaying=Settings.startRadio(Tour.IsValid() || CaptureIndex>=0,FParse::Param(FCommandLine::Get(),TEXT("nosound")));
    ApplyAudioSettings();
    ApplyRendering(TEXT("preferences"));
    return Found;
}

bool ASolarPawn::SavePreferences()
{
    if(PreferencesFile.IsEmpty() || CaptureIndex>=0) return false;
    auto Written=Settings;
    // The Sparsam launcher is a one-session override until the player
    // explicitly chooses a new profile. Audio edits must not persist it.
    if(SettingsEcoOverride)
    {
        Written.quality=SavedPreferences.quality;
        Written.scale=SavedPreferences.scale;
    }
    const int32 Scenery=SolarSurroundingsForced() && !SolarSurroundingsPicked?SolarStoredSurroundings:solarlook::Scene.Surroundings;
    // A file without the key and the village as built are the same state.
    const bool SameScenery=Scenery==SolarStoredSurroundings || (Scenery<=0 && SolarStoredSurroundings<=0);
    if(Written==SavedPreferences && FirstGuide.saved==LastGuide && !SettingsWriteFailed && SameScenery) return true;
    const FString Data=FString::Printf(TEXT("[Solarwerk]\nVersion=1\nMainVolume=%d\nEffectVolume=%d\nRadioVolume=%d\nQuality=%d\nRenderScale=%d\nResolution=%d\nLook=%d\nLanguage=%s\nRadioEnabled=%d\n"),
        Written.mainVolume,Written.effectVolume,Written.radioVolume,Written.quality,Written.scale,Written.resolution,Written.look,
        UTF8_TO_TCHAR(solartext::codes[Written.language]),int32(Written.radioEnabled));
    auto& Files=IFileManager::Get();
    const FString Temporary=PreferencesFile+TEXT(".tmp");
    const FString Directory=FPaths::GetPath(PreferencesFile);
    SettingsWriteFailed=!((Files.DirectoryExists(*Directory) || Files.MakeDirectory(*Directory,true)) &&
        FFileHelper::SaveStringToFile(Data+FString::Printf(TEXT("GuideMode=%d\nGuideTips=%d\n"),int(FirstGuide.saved.mode),FirstGuide.saved.seen)+
            (Scenery>=0?FString::Printf(TEXT("Surroundings=%d\n"),Scenery):FString()),
            *Temporary,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) &&
        Files.Move(*PreferencesFile,*Temporary,true));
    if(SettingsWriteFailed)
    {
        UE_LOG(LogTemp,Warning,TEXT("SolarSettings write failed"));
        return false;
    }
    SavedPreferences=Written;
    LastGuide=FirstGuide.saved;
    if(Scenery>=0) SolarStoredSurroundings=Scenery;
    UE_LOG(LogTemp,Display,TEXT("SolarSettings saved qa=%d main=%d effects=%d radio=%d quality=%d scale=%d"),
        int32(Tour.IsValid()),Written.mainVolume,Written.effectVolume,Written.radioVolume,Written.quality,Written.scale);
    return true;
}

bool ASolarPawn::SettingsInput(APlayerController* PC)
{
    using namespace solarsettings;
    if(GraphicsProfile)
    {
        const bool MovingTruck=Session.stage==solar::Stage::Delivery && Session.freightT<.33;
        // A covered player camera says nothing about the cost on return.
        GraphicsProfile->Sample(!SettingsOpen && !Paused && !LabCovered.IsValid() && (GraphicsProfile->SharedMemory || Session.step!=solar::Step::Select || AppView==8),
                                Session.stage==solar::Stage::Order || MovingTruck);
    }
    if(GraphicsProfile && GraphicsProfile->CheckFrames>0 && --GraphicsProfile->CheckFrames==0)
        FSolarGraphics::Report(EcoGraphics()?TEXT("Sparsam"):Names[Settings.quality],TEXT("settled"));
    auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    const bool Key=Press(EKeys::F10) && !PC->IsInputKeyDown(EKeys::LeftAlt) && !PC->IsInputKeyDown(EKeys::RightAlt);
    const bool Shift=PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
    // While the window takes its new size the same press can be reported
    // again under a different mapping. Ignore the pointer for a moment.
    static double PointerQuiet=0.;
    const bool Mouse=Press(EKeys::LeftMouseButton) && FPlatformTime::Seconds()>=PointerQuiet;
    const bool Held=PC->IsInputKeyDown(EKeys::LeftMouseButton);
    if(SettingsGuard)
    {
        SettingsGuard=Held || PC->IsInputKeyDown(EKeys::Enter) || PC->IsInputKeyDown(EKeys::SpaceBar);
        if(SettingsGuard && !Key) return true;
    }
    float X=0.f,Y=0.f;
    const bool Cursor=(Mouse || SettingsDrag>=0 || (SettingsOpen && Held)) && solarrun::Pointer(PC,X,Y);
    auto Hit=[&](const solarfront::Rect& R){ return Mouse && Cursor && R.hit(X,Y); };
#if UE_BUILD_DEVELOPMENT
    if(Mouse && SettingsOpen) UE_LOG(LogTemp,Display,TEXT("SolarSettings click %.1f %.1f cursor=%d dock=%d"),X,Y,int32(Cursor),solarfront::dockPlan.count);
#endif
    #include "SolarContractInput.inl"
    if(!SettingsOpen)
    {
        const auto& G=Session;
        const bool Top=!StartTime.open && AppView!=8 && AppView!=9;
        const bool Home=Top && !LibraryOpen && G.step==solar::Step::Select && Front==Page::Home && !G.houseEdit.active;
        // Location and equipment menus also carry Stage::Work. Their own
        // back action (including the city picker) must receive Escape.
        const bool Bare=Top && G.step!=solar::Step::Select && !Paused && !RadioList && !G.editing && !G.phone && !G.houseEdit.active &&
            !G.acView() && !G.cablePending() && !G.meterPending() && !G.linkView() && !G.detail &&
            !G.delivering() && !PlanHelp && ArrayReveal<=0. && !ParkDashboard() && AppView==0 &&
            (Life.active || (G.stage==solar::Stage::Work && !G.finished()));
        const bool ShowInfo=!RadioList && ((Home && Hit(homeInfoRect())) || ((Home || Life.active || FirstGuide.open()) && Press(EKeys::F2)));
        const bool ShowLanguages=Home && !RadioList && Hit(homeLanguageRect());
        if(!Key && !ShowInfo && !ShowLanguages && !((Home || (Top && Paused)) && Hit(Home && !Paused?solarfront::homeGraphics():solarfront::graphics)) &&
           !(Press(EKeys::Escape) && (Bare || (Home && !RadioList)))) return false;
        if(Key && Shift)
        {
            Settings.quality=EcoGraphics()?3:0;
            Settings.scale=0; SettingsEcoOverride=false;
            ApplyRendering(TEXT("Shift+F10"));
            SavePreferences();
            return true;
        }
        InfoOpen=InfoDirect=ShowInfo;
        LanguageOpen=LanguageDirect=ShowLanguages;
        LanguageFocus=Settings.language;
        SettingsOpen=true; SettingsRow=0; SettingsDrag=-1; RadioList=false;
        SettingsCursor=PC->bShowMouseCursor;
        if(!SettingsCursor)
        {
            PC->bShowMouseCursor=true;
            FInputModeGameAndUI Mode;
            Mode.SetHideCursorDuringCapture(false);
            PC->SetInputMode(Mode);
        }
        return true;
    }
    const bool Accept=Press(EKeys::Enter) || Press(EKeys::SpaceBar);
    const bool Calculation=calculationPage(SettingsRow);
    const int Vertical=int(Press(EKeys::Down))-int(Press(EKeys::Up))+(Press(EKeys::Tab)?(Shift?-1:1):0);
    if(!LanguageOpen && !InfoOpen && !Key && !Press(EKeys::Escape) && SettingsDrag<0)
    {
        // The entire modal owns the wheel, including the margins. Never
        // change a volume or the country while navigating between pages.
        const bool Turn=Hit(scrollButton);
        const bool Earlier=Press(EKeys::MouseScrollUp) || Press(EKeys::PageUp);
        const bool Later=Press(EKeys::MouseScrollDown) || Press(EKeys::PageDown);
        if(Calculation && (Turn || Earlier || Hit(reset) || Press(EKeys::BackSpace) ||
                           (Vertical<0 && SettingsRow==firstCalculationRow)))
        {
            SettingsRow=destinationRow;
            return true;
        }
        if(!Calculation && (Turn || Later || Hit(calculationCaption) ||
                            (Vertical>0 && SettingsRow==destinationRow)))
        {
            SettingsRow=firstCalculationRow;
            return true;
        }
        if(Earlier || Later) return true;
        if(Calculation && Vertical)
        {
            SettingsRow=FMath::Clamp(int(SettingsRow)+Vertical,firstCalculationRow,firstCalculationRow+calculationCount-1);
            return true;
        }
    }
    if(LanguageOpen)
    {
        const int Move=int(Press(EKeys::Right))-int(Press(EKeys::Left))+
            3*(int(Press(EKeys::Down))-int(Press(EKeys::Up)))+(Press(EKeys::Tab)?(Shift?-1:1):0);
        LanguageFocus=(LanguageFocus+Move+solartext::count)%solartext::count;
        int Pick=Accept?LanguageFocus:-1;
        for(int I=0;I<solartext::count;++I) if(Hit(languageTile(I))) Pick=I;
        if(Pick>=0)
        {
            Settings.language=Pick;
            SavePreferences();
        }
        else if(!Key && !Press(EKeys::Escape) && !Hit(solarsettings::close) && !Hit(done)) return true;
        LanguageOpen=false;
        if(!LanguageDirect && !Key) return true;
    }
    else if(!InfoOpen && !Calculation && (Hit(solarcontractui::button) || (Accept && SettingsRow==9)))
    {
        solar::contract::open();
        SettingsRow=9; SettingsDrag=-1;
        return true;
    }
    else if(!InfoOpen && !Calculation && (Hit(solarcontractui::language) || (Accept && SettingsRow==8)))
    {
        LanguageOpen=true;
        LanguageFocus=Settings.language;
        SettingsRow=8; SettingsDrag=-1;
        return true;
    }
    const bool ExitInfo=Key || Press(EKeys::Escape) || Hit(solarsettings::close) || Hit(done) || Press(EKeys::F2) || Accept;
    if(InfoOpen)
    {
        if(Hit(replayFirst) || Press(EKeys::F1))
        {
            FirstGuide.start(true);
            SettingsOpen=InfoOpen=InfoDirect=false;
            SettingsGuard=true;
            SavePreferences();
            return true;
        }
        if((Hit(guideSwitch) || Press(EKeys::G)) && FirstGuide.saved.mode!=solarintro::Mode::New && !FirstGuide.open())
        {
            FirstGuide.saved.mode=FirstGuide.saved.mode==solarintro::Mode::Guided?solarintro::Mode::Expert:solarintro::Mode::Guided;
            SavePreferences();
            return true;
        }
        if(!ExitInfo) return true;
        InfoOpen=false;
        if(!InfoDirect) return true;
    }
    else if(Hit(info) || Press(EKeys::F2))
    {
        InfoOpen=true; InfoDirect=false; SettingsDrag=-1;
        return true;
    }
    const bool Reset=!Calculation && (Hit(reset) || (Accept && SettingsRow==7));
    if(LanguageDirect || InfoDirect || Key || Press(EKeys::Escape) || Hit(solarsettings::close) || Hit(done) || (Accept && SettingsRow==10))
    {
        const bool Stored=SavePreferences();
        if(!Stored){ Notice=TEXT("Einstellungen nur für diese Sitzung aktiv."); NoticeTime=3.5f; }
        LanguageDirect=InfoDirect=false; SettingsOpen=false; SettingsDrag=-1; SettingsGuard=Mouse || Accept || Held;
        if(!SettingsCursor)
        {
            PC->bShowMouseCursor=false;
            PC->SetInputMode(FInputModeGameOnly());
        }
        return true;
    }
    // Both pages operate the same session switches, including the same
    // report lock and the same forecast invalidation on a change.
    auto SelectModel=[&](int Slot)
    {
        if(!Calculation) return Hit(calculationQuick(Slot));
        const int Focus=firstCalculationRow+Slot;
        if(Hit(calculationSwitch(Slot))) { SettingsRow=Focus; return true; }
        return Accept && SettingsRow==Focus;
    };
    if(SettingsDrag<0 && !ReportWrite)
    {
        if(Press(EKeys::R) || SelectModel(4))
        {
            if(Calculation) SettingsRow=firstCalculationRow+4;
            SetRearSetting(!RearSetting());
            return true;
        }
        bool* const ModelSwitch[3]={&solar::TestBench::smartTariffOn,&solar::TestBench::storageAgingOn,&solar::TestBench::moduleAgingOn};
        for(int ModelSlot=0;ModelSlot<3;++ModelSlot)
            if(SelectModel(ModelSlot))
            {
                *ModelSwitch[ModelSlot]=!*ModelSwitch[ModelSlot];
                // Results in hand were computed with the other setting.
                ++ForecastRevision;
                if(AppView==8) TestBench.refreshStorageTemperature();
                return true;
            }
    }
    const bool ToggleBattery=SettingsDrag<0 && (Press(EKeys::T) ||
        SelectModel(3));
    if((ToggleBattery || Reset) && !ReportWrite)
    {
        const bool ThermalOn=solar::storagecycle::temperatureEnabled();
        const bool NextThermal=Reset || !ThermalOn;
        if(NextThermal!=ThermalOn)
        {
            // Do not install an uncommitted layout while an editor is open.
            const bool RefreshHome=Life.currentBuild(Session.cfg);
            solar::storagecycle::setTemperatureEnabled(NextThermal);
            // Invalidates pending investment/phone results even for an
            // unchanged Build. ArraySpec already keys its own thermal state.
            ++ForecastRevision;
            if(RefreshHome) Life.applyEnvironment(Session.cfg);
            if(!Life.active && Session.finished() && !Session.cfg.park())
                Session.review.display(Session.cfg,Session.meter);
            if(AppView==8) TestBench.refreshStorageTemperature();
        }
    }
    if(Calculation || (ToggleBattery && !Reset)) return true;
    const auto Before=Settings;
    constexpr int RowCount=destinationRow+1;
    if(Vertical) SettingsRow=(SettingsRow+Vertical+RowCount)%RowCount;
    const int Side=int(Press(EKeys::Right))-int(Press(EKeys::Left));
    if(!ReportWrite && SettingsDrag<0 && !Reset)
    {
        int CountryStep=SettingsRow==destinationRow?(Side?Side:int(Accept)):0;
        if(Cursor && destination.hit(X,Y) && (Mouse || Held))
        {
            const int Dir=X<destination.center()?-1:1;
            if(RepeatStep(PC,Dir*2871)) CountryStep=Dir;
        }
        if(CountryStep)
        {
            SettingsRow=destinationRow;
            solar::delivery::selectRelative(CountryStep);
            // Even A -> B -> A while settings are open invalidates an in-flight comparison.
            solaradvice::ui.market=-1;
            ++ForecastRevision;
            ++UpgradeRevision;
            // Only draft quotes change. Retain the selected positions,
            // quantities and offers, and never touch a paid receipt.
            if(Session.stage==solar::Stage::Order && !Session.paid)
                Session.receipt=solar::quote(Session.cfg,Session.budgetCents);
            auto& Additions=Session.upgrade;
            if(Additions.ready && (Additions.phase==solar::UpgradePhase::Idle || Additions.phase==solar::UpgradePhase::Done))
            {
                for(auto& Quote:Additions.panelOptions) Quote.priceDelivery();
                if(Additions.confirmedPanel.priceCents>0) Additions.confirmedPanel.priceDelivery();
                if(Session.panelMove.offer.priceCents>0) Session.panelMove.offer.priceDelivery();
                if(Session.replacement.quote.priceCents>0) Session.replacement.quote.priceDelivery();
            }
            if(AppView==8 && TestBench.upgradeView())
            {
                // Pending upgrades have a frozen comparison quote. Return
                // to the repriced proposal for another explicit confirmation.
                CloseLab();
                UpgradeComparing=false;
            }
            else if(AppView==8 && TestBench.demo)
                LabPrice=solar::economics::estimate(TestBench.originalSetup());
            UpgradeConfirm=TigoConfirm=false;
            return true;
        }
    }
    if(Reset)
    {
        Settings=Preferences{};
        Settings.language=Before.language;
        Settings.radioEnabled=Before.radioEnabled;
        SettingsEcoOverride=false;
        SettingsDrag=-1;
    }
    else
    {
        int32* Volumes[]={&Settings.mainVolume,&Settings.effectVolume,&Settings.radioVolume};
        for(int I=0;I<3;++I)
        {
            if(Hit(slider(I))) SettingsDrag=SettingsRow=I;
            const int Step=int(Hit(adjust(I,1)))-int(Hit(adjust(I,-1)));
            if(Step) SettingsRow=I;
            if(SettingsRow!=I) continue;
            auto& V=*Volumes[I];
            if(SettingsDrag==I && Cursor && (Held || Mouse))
                V=FMath::Clamp(FMath::RoundToInt((X-slider(I).x)*100.f/slider(I).w),0,100);
            else if(Press(EKeys::Home)) V=0;
            else if(Press(EKeys::End)) V=100;
            else V=FMath::Clamp(V+5*Step+Side*(Shift?1:5),0,100);
        }
        if(!Held) SettingsDrag=-1;
        if(Hit(radioSwitch) || Press(EKeys::F6) || (SettingsRow==3 && (Accept || Side)))
        {
            SettingsRow=3;
            ToggleSettingsRadio();
        }
        for(int I=0;I<5;++I)
        {
            if(Hit(quality(I))){SettingsRow=4; Settings.quality=I; SettingsEcoOverride=false;}
            if(SettingsRow==4 && Side && QualityOrder[I]==Settings.quality)
            {
                Settings.quality=QualityOrder[(I+Side+5)%5];
                SettingsEcoOverride=false;
                break;
            }
        }
        for(int I=0;I<6;++I)
            if(Hit(scale(I))){SettingsRow=5; Settings.scale=I; SettingsEcoOverride=false;}
        if(SettingsRow==5 && Side){Settings.scale=(Settings.scale+Side+6)%6; SettingsEcoOverride=false;}
        for(int I=0;I<6;++I)
            if(Hit(resolution(I)) && windowFits(I)){SettingsRow=6; Settings.resolution=I;}
        if(SettingsRow==6 && Side)
            for(int Step=0;Step<6;++Step)
            {
                Settings.resolution=(Settings.resolution+Side+6)%6;
                if(windowFits(Settings.resolution)) break;
            }
        if(SettingsRow>=7 && SettingsRow<destinationRow && Side) SettingsRow=7+(SettingsRow-7+Side+4)%4;
        for(int I=0;I<2;++I)
            if(Hit(picture(I))) Settings.look=I;
    }
    if(Settings.mainVolume!=Before.mainVolume || Settings.effectVolume!=Before.effectVolume || Settings.radioVolume!=Before.radioVolume)
        ApplyAudioSettings();
    if(Settings.quality!=Before.quality || Settings.scale!=Before.scale)
        ApplyRendering(TEXT("settings"));
    if(Settings.look!=Before.look)
    {
        solarlook::ChoosePicture(Tour.IsValid() || CaptureIndex>=0 ? SolarProbePicture() : Settings.look);
        // Every set repaints its batches: flat paint for Miniatur, the
        // photographed finishes for Wohnlicht.
        for(TActorIterator<ASolarSet> EachSet(GetWorld());EachSet;++EachSet) EachSet->ApplyPicture();
        // The comparison views are captured again with the new picture.
        LabLight=-999;
        LabDirty=7;
    }
    if(Settings.resolution!=Before.resolution)
    {
        PointerQuiet=FPlatformTime::Seconds()+.45;
        SettingsDrag=-1;
        SolarApplyResolution(Settings,Tour.IsValid() || CaptureIndex>=0);
    }
    // Drag continuously without a disk write per pixel.
    if(SettingsDrag<0 && (!(Before==Settings) || PC->WasInputKeyJustReleased(EKeys::LeftMouseButton))) SavePreferences();
    return true;
}
