#include "SolarRuntime.h"
#include "SolarFlowReadout.h"
#include "SolarRoomUI.h"
#include "SolarFreightView.h"
#include "SolarUpgradePlug.h"
#include "SolarFront.h"
#include "SolarOfferControls.inl"
#include "SolarInvestment.inl"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "SolarACInput.inl"
#include "SolarPhoneInput.inl"
#include "GaragePanel.inl"
#include "UpgradePanel.inl"
#include "EnvironmentEditor.inl"
#include "ModulePanel.inl"
#include "SolarStartTime.inl"
#include "SolarReport.h"
#include "SolarExportFiles.h"
#include "Async/Async.h"
#include "RHI.h"
#include "Misc/CommandLine.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "SolarMaterials.inl"

// Own the exact click-time household. A worker never touches a live pawn,
// simulation clock, actor or view. Keep the existing exclusive file write.
struct FSolarReportWrite
{
    const solar::Game Contract;
    const solar::Life Home;
    // Game language at the click, a column of solartext::codes.
    const int Language;
    const FString Root,Path;
    const solar::report::CardStyle Style;
    static solar::report::CardStyle CaptureStyle()
    {
        using namespace solarui;
        auto Opaque=[](FLinearColor Shade)
        {
            Shade.A=1.f;
            return Shade.ToFColorSRGB().ToPackedARGB();
        };
        const auto Logo=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Brand/MiniPower.png"));
        return {Opaque(Ink),Opaque(Panel),Opaque(Snow),Opaque(Soft),Opaque(Gold),Opaque(Mint),Opaque(Sub),
                Opaque(BrandInk),Opaque(BrandPower),*Logo};
    }
    FSolarReportWrite(const solar::Game& Game,const solar::Life& Life,int InLanguage)
        : Contract(Game),Home(Life),Language(InLanguage),Root(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Berichte"))),
          Path(Root/FDateTime::Now().ToString(TEXT("Anlagenbericht-%Y%m%d-%H%M%S-%s.pdf"))),Style(CaptureStyle()) {}
    using EResult=solar::report::output::Result;
    EResult Write(bool Trace=false) const
    {
        const double Begin=Trace?FPlatformTime::Seconds():0.;
        const auto Data=solar::report::exportFiles(Contract,Home,Style,Language);
        const double Produced=Trace?FPlatformTime::Seconds():0.;
        auto& Files=IFileManager::Get();
        using EPart=solar::report::output::Part;
        auto Target=[&](EPart Kind)
        {
            return Kind==EPart::Document?Path:FPaths::ChangeExtension(Path,Kind==EPart::Table?TEXT("csv"):TEXT("png"));
        };
        auto Save=[&](EPart Kind,const std::string& Contents)
        {
            if(Kind==EPart::Document && !Files.MakeDirectory(*Root,true)) return false;
            TArray64<uint8> Bytes;
            Bytes.Append(reinterpret_cast<const uint8*>(Contents.data()),int64(Contents.size()));
            return FFileHelper::SaveArrayToFile(Bytes,*Target(Kind),&Files,FILEWRITE_NoReplaceExisting);
        };
        TArray64<uint8> Check;
        auto Read=[&](EPart Kind)->std::string_view
        {
            Check.Reset();
            if(!FFileHelper::LoadFileToArray(Check,*Target(Kind)) || Check.IsEmpty()) return {};
            return {reinterpret_cast<const char*>(Check.GetData()),size_t(Check.Num())};
        };
        const auto Result=solar::report::output::publish(Data,Save,Read);
        if(Trace)
            UE_LOG(LogTemp,Display,TEXT("SolarPerf export pdfMs=%.3f saveMs=%.3f"),(Produced-Begin)*1000.,(FPlatformTime::Seconds()-Produced)*1000.);
        return Result;
    }
};

void ASolarPawn::ExportReport(bool FinalArtifact)
{
    if(ReportWrite) { Message(TEXT("PDF wird erstellt …")); return; }
    // Hide the previous snapshot immediately. A failure must never leave a
    // button pointing at a different configuration or simulation day.
    LatestReport.Reset();
    Message(TEXT("PDF wird erstellt …"));
    const double Started=FPlatformTime::Seconds();
    ReportWrite=MakeShared<FSolarReportWrite,ESPMode::ThreadSafe>(Session,Life,Settings.language);
    auto Complete=[OwnerRef=TWeakObjectPtr<ASolarPawn>(this),Job=ReportWrite,Started](FSolarReportWrite::EResult Result)
    {
        // A new game or accepted save detaches the old request. Never show
        // that other household's file in the current game's Open button.
        auto* Pawn=OwnerRef.Get();
        if(!Pawn || Pawn->ReportWrite!=Job) return;
        Pawn->ReportWrite.Reset();
        if(Result!=FSolarReportWrite::EResult::Saved)
            UE_LOG(LogTemp,Warning,TEXT("SolarReport export incomplete result=%d"),int32(Result));
        if(Result==FSolarReportWrite::EResult::Empty)
            Pawn->Message(TEXT("Für diese Anlage ist noch kein Bericht verfügbar."));
        else if(Result==FSolarReportWrite::EResult::Malformed)
            Pawn->Message(TEXT("PDF konnte nicht erstellt werden. Bitte prüfe den Spielstand."));
        else if(Result==FSolarReportWrite::EResult::Failed)
            Pawn->Message(TEXT("PDF konnte nicht gespeichert werden. Bitte Speicherort prüfen."));
        else
        {
            Pawn->LatestReport=Job->Path;
            UE_LOG(LogTemp,Display,TEXT("SolarReport saved %s"),*Job->Path);
            Pawn->Message(Result==FSolarReportWrite::EResult::Saved?
                TEXT("PDF, PNG und CSV gespeichert. Öffne „Ordner“ für alle drei Dateien."):
                TEXT("PDF gespeichert. PNG oder CSV fehlt. Bitte den Ordner prüfen."));
        }
        Pawn->NoticeTime=6.f;
        if(FParse::Param(FCommandLine::Get(),TEXT("SolarPerf")))
            UE_LOG(LogTemp,Display,TEXT("SolarPerf report readyMs=%.3f"),(FPlatformTime::Seconds()-Started)*1000.);
    };
    // A final unattended export exits immediately after checking its file.
    // Interactive runs and timed graphics tours always use the async path.
    if(FinalArtifact || GUsingNullRHI) { Complete(ReportWrite->Write()); return; }
    const bool Trace=FParse::Param(FCommandLine::Get(),TEXT("SolarPerf"));
    // A user-requested annual study can starve behind background work
    // while drawing a busy scene. Only one snapshot may run per player.
    // Keep the worker independent of the pawn and return via the game thread.
    AsyncThread([Job=ReportWrite,Complete,Started,Trace]()
    {
        const double Begin=FPlatformTime::Seconds();
        const auto Result=Job->Write(Trace);
        if(Trace)
            UE_LOG(LogTemp,Display,TEXT("SolarPerf report waitMs=%.3f workMs=%.3f"),
                (Begin-Started)*1000.,(FPlatformTime::Seconds()-Begin)*1000.);
        if(!IsEngineExitRequested())AsyncTask(ENamedThreads::GameThread,[Complete,Result](){ Complete(Result); });
    },8*1024*1024,TPri_Normal);
    if(FParse::Param(FCommandLine::Get(),TEXT("SolarPerf")))
        UE_LOG(LogTemp,Display,TEXT("SolarPerf report submitMs=%.3f"),(FPlatformTime::Seconds()-Started)*1000.);
}

void ASolarPawn::Household(APlayerController* PC,double Dt)
{
    using namespace solar;
    auto& G=Session;
    auto& L=Life;
    const auto& B=G.cfg;
    const auto PolicyNow=G.settledPolicy;
    const auto Funds=daily::project(G,!Tour.IsValid() && CaptureIndex<0 && !UpgradeComparing && AppView!=8);
    auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    float X=0.f,Y=0.f;
    auto& Room=L.room;
    const bool Cursor=solarrun::Pointer(PC,X,Y);
    RoomDt=Dt;
    const int ClockStep=(PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::RightControl))?1:
        (PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift))?60:15;
    const bool Click=Press(EKeys::LeftMouseButton) && Cursor;
    auto Hit=[&](float U,float V,float Width,float Height)
    {return Click && X>=U && X<=U+Width && Y>=V && Y<=V+Height;};
    using namespace solarfront;
    auto On=[&](solarfront::Rect R){return Click && R.hit(X,Y);};
    auto View=[&](int Page)
    {
        Room.close();
        RoomDrag=false; YardGrip=0;
        AppView=AppView==Page?0:Page;
        if(AppView==2) Room.page=Room.selected>=0 && Room.selected<L.installed?Room.selected/L.applianceCount:0;
    };
    if((AppView==0 && (Press(EKeys::Tab) || On(solarfront::Rect{solarphone::launch.x,solarphone::launch.y,solarphone::launch.w,solarphone::launch.h}))) ||
       (AppView==3 && (Press(EKeys::Tab) || On(servicePhone))))
    {
        PhoneUI.open();
        View(solarphone::liveView);
        // Opening a live dashboard is not a pause. At the fastest rate
        // even one omitted input frame would skip hours of playback.
        L.tick(B,PolicyNow,Dt,Funds);
        return;
    }
    if(AppView==solarphone::liveView)
    {
        if(Press(EKeys::F9)) { OpenArchive(); return; }
        const auto Before=solar::powercontrol::revision();
        const auto Next=solarphone::input(PhoneUI,G,&L,PC);
        if(Before!=solar::powercontrol::revision()) {++ForecastRevision; ++UpgradeRevision;}
        if(Next==solarphone::Destination::Close) View(0);
        else if(Next==solarphone::Destination::Service) View(3);
        L.tick(B,G.settledPolicy,Dt,Funds);
        return;
    }
    if(AppView==7) { EditEnvironment(PC); return; }
    if((UpgradeComparing || (AppView==6 && AuxiliaryOpen)) && TraceInput(PC)) return;
    if(!UpgradeComparing) UpgradePairFailed=false;
    if(UpgradeComparing)
    {
        // Straight to the two 3D views with the figures below them. The
        // page of figures alone remains for a quote the views cannot show.
        if(!UpgradePairFailed)
        {
            const bool Tigo=AppView==4 || UpgradePlan==solarupgrade::catalog::tigo;
            if(TestBench.openUpgrade(G,L,AppView,UpgradeChoice,Tigo?TigoPanel:-1)) { OpenTestBench(); return; }
            UpgradePairFailed=true;
        }
        if(On(solarupgrade::catalog::compareLive) || Press(EKeys::L))
        {
            const bool Optimizer=AppView==4 || UpgradePlan==solarupgrade::catalog::tigo;
            if(TestBench.openUpgrade(G,L,AppView,UpgradeChoice,Optimizer?TigoPanel:-1)) OpenTestBench();
            else Message(TEXT("Bitte die Auswahl und die Position prüfen."));
            return;
        }
        // Review leads to the existing payment dialog. A second, separate
        // confirmation is always required to debit the household.
        if(Press(EKeys::Escape) || Press(EKeys::BackSpace))
            UpgradeComparing=UpgradeConfirm=TigoConfirm=false;
        else if(On(solarupgrade::catalog::back) || Press(EKeys::V) || Press(EKeys::Enter))
            UpgradeComparing=false;
        return;
    }
    if(AppView==6 && AuxiliaryOpen)
    {
#include "SolarAuxiliaryInput.inl"
        return;
    }
    const bool InShopTigo=AppView==6 && UpgradePlan==solarupgrade::catalog::tigo;
    if(On(upgradePDF) && solarmaterials::available(*this))
    {
        ExportMaterials(InShopTigo?-1:UpgradeChoice,InShopTigo?TigoPanel:-1);
        return;
    }
    if((AppView==4 || InShopTigo) && TigoConfirm)
    {
        if(On(tigoBack) || Press(EKeys::Escape) || Press(EKeys::BackSpace)) TigoConfirm=false;
        else if(On(tigoPay) || Press(EKeys::Enter))
        {
            TigoConfirm=false;
            if(!G.installTigo(L,TigoPanel)) Message(TEXT("Angebot prüfen. Es wurde nichts abgebucht."));
            else
            {
                NoticeTime=0.f;
                Installed->Installation(G);
            }
        }
        return;
    }
    auto SelectTigo=[&]()
    {
        TigoPanel=0;
        TigoConfirm=false;
        const auto Sun=L.sun();
        double Most=-1.;
        for(int I=0;I<B.count;++I)
        {
            const double Shade=L.coveredBySun(I,Sun);
            if(!B.optimized(I) && Shade>Most) {Most=Shade;TigoPanel=I;}
        }
    };
    // Overview of the ways to change the system. The household clock stays
    // frozen as in the shop; leaving it never orders anything.
    if(AppView==6 && UpgradeGuide)
    {
        if(G.upgrade.phase!=solar::UpgradePhase::Idle || G.acView() || G.acUpgrade()) UpgradeGuide=false;
        else
        {
            const FKey Digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
            int Digit=0;
            for(int K=0;K<solarupgrade::ways::count;++K) if(Press(Digits[K])) Digit=K+1;
            const int Way=solarupgrade::ways::input(*this,Click,X,Y,Press(EKeys::Escape) || Press(EKeys::BackSpace),Digit);
            if(Way==solarupgrade::ways::Balcony)
            {
                AuxiliaryOpen=true;
                AuxiliaryChoice=solar::addon::initial(B,Library);
            }
            if(Way==solarupgrade::ways::Shade)
            {
                UpgradePlan=solarupgrade::catalog::tigo;
                SelectTigo();
            }
            if(Way>=0)
            {
                UpgradeSpot=-1;
                UpgradeDragging=false;
                ResetShopView();
                ++UpgradeRevision;
            }
            return;
        }
    }
    if(AppView==4 || InShopTigo)
    {
        if(InShopTigo && (On(moduleBack) || Press(EKeys::T) || Press(EKeys::Escape) || Press(EKeys::BackSpace)))
        {
            UpgradePlan=0;
            ResetShopView();
            return;
        }
        if(On(solarupgrade::catalog::optimizer) || Press(EKeys::V))
        {
            const auto Q=G.tigoQuote(L,TigoPanel);
            UpgradeComparing=Q.ready() || Q.status==TigoStatus::Funds;
            return;
        }
        const int Base=(TigoPanel/20)*20;
        for(int I=Base;I<B.count && I<Base+20;++I)
            if(On(tigoRow(I-Base,B.count-Base<=10))) { TigoPanel=I; return; }
        const int Turn=int(On(tigoPage(1)))-int(On(tigoPage(-1)));
        const int Next=int(Press(EKeys::Down) || Press(EKeys::Tab))-int(Press(EKeys::Up))+
            10*(int(Press(EKeys::Right))-int(Press(EKeys::Left)));
        if(Turn && B.count>20) TigoPanel=(Base+20*Turn+40)%40;
        else if(Next && B.count) TigoPanel=(TigoPanel+Next%B.count+B.count)%B.count;
        if(Press(EKeys::Enter) || On(tigoBuy))
        {
            TigoConfirm=G.tigoQuote(L,TigoPanel).ready();
            UpgradeComparing=TigoConfirm;
            return;
        }
        if(InShopTigo) return;
    }
    // Freeze the household clock during checkout and installation. Leave the
    // selected speed and the player's run/pause choice untouched.
    if(AppView==6)
    {
        if(G.acView())
        {
            ShopGrip=0;
            UpgradeDragging=UpgradeWalking=false;
            NoticeTime=0.f;
            if(G.operateAC(Dt,solarrun::ReadAC(PC,WorkView),&L))
            {
                UpgradeSpot=-1;
                UpgradeTask=0;
                UpgradeT=0.;
                UpgradeError=false;
                ResetShopView();
                Installed->Installation(G);
                CarStamp=-1; LastCover=-1;
                L.layoutDirty=true;
            }
            return;
        }
        const auto Before=G.upgrade.phase;
        const int PriorLink=G.upgrade.links;
        const int PriorTask=UpgradeTask;
        if(Before==UpgradePhase::Idle && UpgradePlan==solarupgrade::placement::screen)
        {
            const int Vertical=int(Press(EKeys::Down))-int(Press(EKeys::Up));
            const int Sideways=int(Press(EKeys::Right))-int(Press(EKeys::Left));
            solarupgrade::handle(*this,Dt,Click,X,Y,Press(EKeys::Enter),Press(EKeys::Escape)||Press(EKeys::BackSpace),
                Vertical,false,Sideways,Press(EKeys::Tab),Press(EKeys::R),false,false,
                Cursor && PC->IsInputKeyDown(EKeys::LeftMouseButton));
            if(!UpgradePlan) {++UpgradeRevision;ResetShopView();}
            return;
        }
        if(Before==UpgradePhase::Idle && !UpgradePlan && !UpgradeConfirm)
        {
            if((Press(EKeys::Z) || On(solarupgrade::meterPick)) &&
                G.switchUpgradeMeter(UpgradeChoice,
                    PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift)?-1:1))
            {
                const auto Quote=G.upgradeOffer(UpgradeChoice);
                Message(UTF8_TO_TCHAR(solar::meterchoice::note(Quote.meterProfile(),-1,Quote.meterId)));
                return;
            }
            for(int K=0;K<4;++K)
            {
                if(!On(solarupgrade::catalog::tab(K)) && !(K==3 && Press(EKeys::T))) continue;
                if(K==3)
                {
                    UpgradePlan=solarupgrade::catalog::tigo;
                    SelectTigo();
                }
                else
                {
                    const int Pick=solarupgrade::catalog::first(G,K);
                    if(Pick<0) return;
                    solarupgrade::catalog::openGroup(*this,Pick);
                }
                UpgradeSpot=-1;
                UpgradeDragging=false;
                ResetShopView();
                return;
            }
        }
        const bool Relocating=UpgradePlan==solar::movePanelScreen;
        if(Before==UpgradePhase::Idle && UpgradePlan!=1 && !Relocating &&
           (On(solarupgrade::catalog::compare) || Press(EKeys::V)))
        {
            const auto Q=G.upgradeOffer(UpgradeChoice);
            if(Q.valid() && (!Q.addPanel() || (UpgradePlan==2 && G.panelPlanConfirmed())) &&
               (UpgradeSpot<0 || (Q.expansion() && Q.station==UpgradeSpot)) &&
               (!Q.includesMeter() || G.replacementFits(UpgradeChoice,&L)))
            {
                UpgradeComparing=true;
                ShopGrip=0;
            }
            return;
        }
        // A live viewport between the two sidebars. Left drag remains a
        // panel-placement gesture in the planner, right drag always orbits.
        const bool OverPack=Click && Before==UpgradePhase::Idle && !UpgradeConfirm && !UpgradePlan &&
            Y>=176 && Y<293 && X>=369 && X<1007 && !G.upgradeOffer(UpgradeChoice).addPanel();
        const bool Viewport=Cursor && X>354 && X<1022 && Y>130 && Y<700 && !OverPack;
        if(On(shopReset) || Press(EKeys::Home)){ ResetShopView(); UpgradeAngle=0.; return; }
        if(On(shopLeft) || On(shopRight)){ ShopYaw+=On(shopRight)?20.:-20.; return; }
        if(Press(EKeys::RightMouseButton) || Press(EKeys::MiddleMouseButton) || Click)
        {
            ShopGrip=!Viewport?0:Press(EKeys::MiddleMouseButton)?2:
                Press(EKeys::RightMouseButton)?1:(UpgradePlan==1 || Relocating)?0:3;
            ShopPointer=FVector2D(X,Y);
        }
        if(ShopGrip && !PC->IsInputKeyDown(ShopGrip==2?EKeys::MiddleMouseButton:
            ShopGrip==1?EKeys::RightMouseButton:EKeys::LeftMouseButton)) ShopGrip=0;
        if(ShopGrip && Cursor)
        {
            const FVector2D Delta=FVector2D(X,Y)-ShopPointer;
            ShopPointer=FVector2D(X,Y);
            if(ShopGrip==2) ShopPan=(ShopPan+Delta).GetClampedToMaxSize(680.);
            else
            {
                ShopYaw=FMath::UnwindDegrees(ShopYaw-Delta.X*.28);
                ShopPitch=FMath::Clamp(ShopPitch+Delta.Y*.23,-82.,82.);
            }
        }
        if(Viewport)
        {
            const int Zoom=int(Press(EKeys::MouseScrollDown))-int(Press(EKeys::MouseScrollUp));
            if(Zoom) ShopZoom=FMath::Clamp(ShopZoom*std::pow(1.13,Zoom),.34,2.95);
        }
        if(InspectTowers())
        {
            const FKey Jump[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three};
            const int N=B.stationCount();
            for(int Slot=0;Slot<=N;++Slot)
                if(On(inspectTower(Slot,N)) || Press(Jump[Slot]))
                {
                    UpgradeSpot=Slot-1;
                    UpgradeAngle=Slot?-17.:0.;
                    if(Slot && Before==UpgradePhase::Idle)
                    {
                        // Preview a fitting pack for this tower, never a purchase for an adjacent one.
                        const int M=G.upgradeCount();
                        for(int D=0;D<M;++D)
                        {
                            const int J=(FMath::Max(0,UpgradeChoice)+D)%M;
                            const auto Offer=G.upgradeOffer(J);
                            if(Offer.expansion() && Offer.station==UpgradeSpot){ solarupgrade::catalog::select(*this,J); break; }
                        }
                        UpgradeError=false;
                    }
                    return;
                }
            if(UpgradeSpot>=0)
            {
                const int Dir=int(PC->IsInputKeyDown(EKeys::Right))-int(PC->IsInputKeyDown(EKeys::Left));
                UpgradeAngle=FMath::Clamp(UpgradeAngle+Dir*Dt*37.,-42.,42.);
            }
        }
        const int Move=int(Press(EKeys::Down))-int(Press(EKeys::Up));
        const int PriorSpot=UpgradeSpot;
        if(Before==UpgradePhase::Idle && PriorSpot>=0 && !UpgradeConfirm)
        {
            const int M=G.upgradeCount();
            const auto Offer=G.upgradeOffer(UpgradeChoice);
            if(M && (!Offer.expansion() || Offer.station!=PriorSpot) &&
               (Press(EKeys::Enter) || On(solarupgrade::action)))
            {
                UpgradeSpot=-1;
                return;
            }
        }
        const bool Draft=Before==UpgradePhase::Idle && (UpgradePlan==1 || Relocating) && !UpgradeConfirm;
        const int PrevPlan=UpgradePlan;
        const bool Enter=Press(EKeys::Enter), Back=Press(EKeys::Escape)||Press(EKeys::BackSpace);
        const bool Cycle=Press(EKeys::Tab), Rotate=Press(EKeys::R), Align=Press(EKeys::F);
        const int Horizontal=int(Press(EKeys::Right))-int(Press(EKeys::Left));
        const bool InView=Viewport && !ShopGrip;
        if(!Draft || !PC->IsInputKeyDown(EKeys::LeftMouseButton) || Click) UpgradeDragging=false;
        if(Draft && Relocating && !G.panelMove.offer.valid() && !UpgradeDragging && !Back && !Enter)
        {
            if(On(solarupgrade::installedLocation) || Press(EKeys::K))
            {
                const auto Proposed=G.movePreview();
                CityChoice=solarcity::first(Proposed.city);
                CityCoordinates.reopen(Proposed.localWeather);
                ShopGrip=0;
                UpgradeError=false;
                return;
            }
            const int HeadingStep=int(Press(EKeys::E))-int(Press(EKeys::Q));
            if(HeadingStep)
            {
                UpgradeError=!G.adjustInstalled(UpgradePanelSlot,1,HeadingStep,ClockStep==1);
                ++UpgradeRevision;
                return;
            }
            int Field=-1,Steps=0;
            if(On(solarupgrade::installedRear)) {Field=4;Steps=1;}
            else if(Cursor) for(int Param=0;Param<4;++Param)
                for(int Direction:{-1,1})
                    if(solarupgrade::installedStep(Param,Direction).hit(X,Y))
                    {
                        Field=Param;
                        Steps=Direction*RepeatStep(PC,Direction*(8200+Param),Param==2?3:4);
                    }
            if(Steps && Field>=0)
            {
                if(solarupgrade::installedField(G.movePreview(),UpgradePanelSlot,Field))
                {
                    UpgradeError=!G.adjustInstalled(UpgradePanelSlot,Field,Steps,ClockStep==1);
                    ++UpgradeRevision;
                }
                return;
            }
        }
        if(Draft && (!Relocating || !G.panelMove.adjusted()) && InView && (Click || UpgradeDragging))
        {
            solar::Anchor At{};
            const int Picked=Click?ASolarSet::UpgradePanelHit(*this,X,Y):-1;
            if(Picked>=0 && Picked<(Relocating?G.cfg.count:G.panelQuantity()))
            {
                if(Relocating && Picked!=UpgradePanelSlot) G.panelMove={};
                UpgradePanelSlot=Picked;
                UpgradeError=false;
                ++UpgradeRevision;
                auto Preview=Relocating?G.movePreview():G.cfg;
                if(ASolarSet::UpgradePanelPoint(*this,X,Y,At) &&
                    (Relocating || solar::retrofit::panelPreview(Preview,G.upgradeOffer(UpgradeChoice))))
                {
                    const auto Center=Preview.panelAnchor(Relocating?Picked:G.cfg.count+Picked);
                    UpgradeOffset=FVector2D(Center.u-At.u,Center.v-At.v);
                    UpgradePress=FVector2D(X,Y);
                    UpgradeDragging=true;
                }
            }
            else if(Click || (UpgradePress-FVector2D(X,Y)).SizeSquared()>16.)
            {
                const auto Offset=Click?FVector2D::ZeroVector:UpgradeOffset;
                UpgradeError=!ASolarSet::UpgradePanelPoint(*this,X,Y,At) ||
                    !(Relocating?G.moveInstalled(UpgradePanelSlot,At.u+Offset.X,At.v+Offset.Y):
                                 G.placePanel(UpgradePanelSlot,At.u+Offset.X,At.v+Offset.Y));
                if(Relocating || !UpgradeError) ++UpgradeRevision;
                UpgradePress=FVector2D(X,Y);
            }
            if(!Back) return;
        }
        const bool Changeover=G.upgrade.offer.includesMeter() && Before>=UpgradePhase::Unpack && Before<UpgradePhase::Done;
        const bool Travel=Changeover && Before==UpgradePhase::Isolate && !UpgradeTask;
        const bool Go=Travel && (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up));
        const bool Plug=Viewport && Click && solarupgrade::plugHit(*this,X,Y);
        if(Plug) ShopGrip=0;
        const bool Use=Enter || Plug || (Before>=UpgradePhase::Unpack && Before<UpgradePhase::Done && Press(EKeys::E));
        if(!Travel || Use || On(solarupgrade::action)) UpgradeWalking=false;
        else if(Go && !UpgradeT) UpgradeWalking=true;
        const bool Reviewing=UpgradeConfirm;
        solarupgrade::handle(*this,UpgradeWalking && !Go?0.:Dt,Click,X,Y,Use || Go,
            Back,Move,Press(EKeys::B),Horizontal,Cycle,Rotate,Align,Press(EKeys::P),false,
            Before==UpgradePhase::Delivery && Press(EKeys::SpaceBar));
        if(Relocating && !UpgradePlan && AppView==0)
        {
            Installed->Installation(G);
            ++ForecastRevision;
            L.layoutDirty=true;
            CarStamp=-1;
            LastCover=-1;
        }
        if(!Reviewing && UpgradeConfirm && !(Relocating && G.panelMove.adjusted()))
        {
            UpgradeComparing=true;
            ShopGrip=0;
        }
        if(PrevPlan!=UpgradePlan || (Draft && (Click || Move || Horizontal || Cycle || Rotate || Align || Enter || Back)))
            ++UpgradeRevision;
        if(Before==UpgradePhase::Idle && PriorSpot>=0 && !UpgradeConfirm && AppView==6)
        {
            const auto Offer=G.upgradeOffer(UpgradeChoice);
            if(Move || On(solarupgrade::product(UpgradeChoice)))
            {
                UpgradeSpot=Offer.expansion()?Offer.station:-1;
                if(PriorSpot!=UpgradeSpot) UpgradeAngle=UpgradeSpot>=0?-17.:0.;
            }
        }
        if(G.upgrade.phase!=Before) UpgradeSpot=-1;
        if(G.upgrade.phase!=Before || PriorTask!=UpgradeTask ||
           (PrevPlan==0)!=(UpgradePlan==0) || PriorSpot!=UpgradeSpot)
            ResetShopView();
        if((Changeover || G.upgrade.offer.extendAC() || G.upgrade.offer.replacesStorage()) &&
           Before==UpgradePhase::Unpack && G.upgrade.phase==UpgradePhase::Isolate)
            Installed->Installation(G);
        const bool SharedPV=G.upgrade.offer.y2 || G.upgrade.offer.y3;
        if((Before==UpgradePhase::Place && G.upgrade.phase==UpgradePhase::Reconnect &&
            (SharedPV || (G.upgrade.offer.addPanel() && solar::routing::solix(G.cfg)))) ||
           (Before==UpgradePhase::Reconnect && SharedPV &&
            (PriorLink!=G.upgrade.links || Before!=G.upgrade.phase))) Installed->Installation(G);
        if(Before==UpgradePhase::Test && G.upgrade.phase==UpgradePhase::Done)
        {
            Installed->Installation(G);
            CarStamp=-1; LastCover=-1;
            L.layoutDirty=true;
        }
        return;
    }
    if((AppView==0 && On(investmentLive)) || ((AppView==0 || AppView==10) && Press(EKeys::I)))
    {
        View(10);
        return;
    }
    if(AppView==0 && (On(reportLive(!LatestReport.IsEmpty())) || Press(EKeys::R))) { ExportReport(); return; }
    if(AppView==0 && !LatestReport.IsEmpty() && (On(reportFolder) || On(reportOpen)))
    {
        if(Tour.IsValid() || CaptureIndex>=0 || GUsingNullRHI) return;
        auto& Files=IFileManager::Get();
        const FString External=Files.ConvertToAbsolutePathForExternalAppForRead(*LatestReport);
        if(On(reportFolder) && Files.DirectoryExists(*FPaths::GetPath(LatestReport)))
        {
            Message(TEXT("Ordner mit dem Bericht wird geöffnet …"));
            FPlatformProcess::ExploreFolder(*FPaths::GetPath(External));
        }
        else if(Files.FileSize(*LatestReport)<=0)
        { LatestReport.Reset(); Message(TEXT("Datei nicht gefunden. Bitte erneut exportieren.")); }
        else if(!FPlatformProcess::LaunchFileInDefaultExternalApplication(*External))
            Message(TEXT("PDF lässt sich nicht öffnen. Wähle „Ordner“ und öffne die Datei dort."));
        return;
    }
    if(AppView==0 && (On(startLive) || Press(EKeys::D))) { OpenStartTime(); return; }
    if(AppView==0 && On(jobLive) && NextJob()>=0) { NextJobPrompt=true; return; }
    if((AppView==0 && On(eventsAuto)) || (AppView==3 && On(serviceAuto)))
    {
        L.toggleEvents();
        if(AppView==0) Message(L.autoEvents?TEXT("Störungen im Spiel alle 2 bis 4 Monate."):TEXT("Automatische Ereignisse sind aus."));
        return;
    }
    if(AppView==0 && (!L.faulted || L.communication()) && (On(upgradeLive)||Press(EKeys::B)))
    {
        UpgradePlan=UpgradePanelSlot=0; UpgradeDragging=false; ResetShopView();
        UpgradeChoice=0; UpgradeSpot=-1; UpgradeT=0.; UpgradeConfirm=UpgradeError=false;
        // Start on the overview. Replays and captures keep their recorded path into the tabs.
        G.upgrade.swapCatalog=false;
        UpgradeGuide=SiteEnabled();
        AuxiliaryOpen=false;
        View(6); return;
    }
    if(Press(EKeys::Enter) && AppView==1 && Room.placing()) {PlacementFeedback(L.placeDevice(B)); return;}
    if(Press(EKeys::F9)) { OpenArchive(); return; }
    if((Press(EKeys::Enter) && AppView!=4 && !Room.editWatts) || On(leaveLive))
    {
        if(AppView) { Room.close(); RoomDrag=false; AppView=0; }
        else OpenArchive();
        return;
    }
    if((Press(EKeys::BackSpace) && !Room.editWatts) || Press(EKeys::Escape))
    {
        if(AppView==1 && Room.editWatts) Room.editWatts=false;
        else if(AppView==1 && (Room.placing() || Room.browsing || Room.zoom)) Room.close();
        else AppView=0;
        return;
    }
    if(On(labLive)) { labVisited=true; if(Tour.IsValid()) ExportTourProject(); OpenTestBench(); return; }
    if(AppView==5 && Cursor)
    {
        const int Limit=solargarage::count(L.ev.cfg.mode);
        for(int Id=solargarage::minusId(0);Id<Limit;++Id)
            if(solargarage::control(Id).hit(X,Y))
            {
                const int N=RepeatStep(PC,7000+Id,4);
                for(int K=0;K<N;++K) if(!solargarage::click(L,X,Y,ClockStep)) break;
                if(N) return;
                break;
            }
        if(Click && solargarage::click(L,X,Y,ClockStep)) return;
    }
    if((AppView==0 || AppView==5) && (Press(EKeys::G) || On(AppView==5?garageBack:garageLive))) {View(5); return;}
    if((AppView==0 && Press(EKeys::U)) || On(liveTab(3)))
    {
        if(!G.beginEnvironment(L)) { Message(TEXT("Die Umgebung lässt sich gerade nicht bearbeiten.")); return; }
        // A legacy save can still contain the background village. Hide
        // its fixed copies as soon as the editable neighbours take over.
        if(!G.cfg.customEnvironment) Yard->Environment(G.environment.draft);
        View(7);
        EnvYaw=-90.; EnvPitch=64.; EnvZoom=.65; EnvGrip=0;
        TreeSizing={};
        EnvCenter=FVector2D::ZeroVector;
        EnvNote.Reset();
        NoticeTime=0.f;
        Surroundings->Additions(G);
        return;
    }
    if(Press(EKeys::H)||On(liveTab(0))) View(1);
    if(Press(EKeys::A)||On(liveTab(1))) View(2);
    if(Press(EKeys::M)||On(liveTab(2))) View(3);
    if(Press(EKeys::T) || On(moduleLive) || (AppView==4 && On(moduleBack)))
    {
        View(4);
        if(AppView==4) SelectTigo();
        return;
    }
    if(AppView==0 && (On(lensLive)||Press(EKeys::C)))
    {
        SetYardView(WholeHouse?0:1); return;
    }
    if(AppView==0)
    {
        const double Dir=int(PC->IsInputKeyDown(EKeys::Right))-int(PC->IsInputKeyDown(EKeys::Left));
        const double Rise=int(PC->IsInputKeyDown(EKeys::Up))-int(PC->IsInputKeyDown(EKeys::Down));
        if(Press(EKeys::V)) { SetYardView(YardInstall?2:YardBlueprint?0:YardTop?4:3); return; }
        for(int I=0;I<5;++I) if(On(yardView(I))) { SetYardView(I==2?3:I==3?2:I); return; }
        if(Press(EKeys::Home) || Press(EKeys::F) || On(yardReset))
        {
            if(YardTop) { YardPan=FVector2D::ZeroVector; YardZoom=1.; YardGrip=0; }
            else SetYardView(0);
            return;
        }
        const bool Field=Cursor && X>446 && Y>180 && Y<641;
        const auto ZoomKey=[&](int Way){return Cursor && yardZoom(Way).hit(X,Y) && RepeatStep(PC,Way*7100);};
        const int Zoom=int(ZoomKey(-1) || (Field && Press(EKeys::MouseScrollDown)))-
                       int(ZoomKey(1) || (Field && Press(EKeys::MouseScrollUp)));
        if(Zoom) { YardZoom=FMath::Clamp(YardZoom*std::pow(1.16,Zoom),.38,2.7); return; }
        if(Field && (Click || Press(EKeys::RightMouseButton) || Press(EKeys::MiddleMouseButton)))
        {
            YardLast=FVector2D(X,Y);
            YardGrip=Press(EKeys::MiddleMouseButton)?2:Click?3:1;
        }
        if(!Cursor || !PC->IsInputKeyDown(YardGrip==2?EKeys::MiddleMouseButton:
            YardGrip==3?EKeys::LeftMouseButton:EKeys::RightMouseButton)) YardGrip=0;
        if(YardTop) YardPan+=FVector2D(-Dir,Rise)*(Dt*380.);
        else { YardTurn+=Dt*64.*Dir; YardLift+=Dt*46.*Rise; }
        if(YardGrip)
        {
            const FVector2D At(X,Y), Shift=At-YardLast; YardLast=At;
            if(YardTop) YardPan+=Shift;
            else if(YardGrip==2)
            {
                YardPan.X=FMath::Clamp(YardPan.X-Shift.X*YardZoom,-1800.,1800.);
                YardPan.Y=FMath::Clamp(YardPan.Y+Shift.Y*YardZoom,-1800.,1800.);
            }
            else { YardTurn+=Shift.X*.29; YardLift+=Shift.Y*.22; }
        }
        if(YardTop)
        {
            YardPan.X=FMath::Clamp(YardPan.X,-1300./YardZoom,1300./YardZoom);
            YardPan.Y=FMath::Clamp(YardPan.Y,-680./YardZoom,680./YardZoom);
        }
        YardTurn=FRotator::NormalizeAxis(YardTurn);
        YardLift=FMath::Clamp(YardLift,YardTop?-83.:YardInstall?-36.:-157.,YardTop?1.:78.);
    }
    if(AppView==0 && (On(weatherLive) || Press(EKeys::W)))
    {
        // Cycling is always a preview. Applying a day requires a separate click.
        const int Next=(ActiveWeather()+1)%(int(energy::Irradiance::Snow)+1);
        if(L.running) L.tick(B,PolicyNow,Dt,Funds);
        if(L.weatherHours()==0. || L.setWeatherTest(energy::Irradiance::Typical)) WeatherFX=Next;
        return;
    }
    if(AppView==0 && ActiveWeather() && On(weatherTrial))
    {
        const auto Next=L.weatherHours()>0.?energy::Irradiance::Typical:energy::Irradiance(WeatherFX);
        if(L.running) L.tick(B,PolicyNow,Dt,Funds);
        if(L.setWeatherTest(Next)) WeatherFX=0;
        return;
    }
    if(AppView==0 && On(today)) ShowToday=!ShowToday;
    if(Press(EKeys::K)||On(pauseLive)) L.running=!L.running;
    if(On(slowerLive)) L.rate=(L.rate+solar::Life::speedCount-1)%solar::Life::speedCount;
    else if(Press(EKeys::N)||On(rateLive)) L.rate=(L.rate+1)%solar::Life::speedCount;
    if(Press(EKeys::J)) L.advance(B,PolicyNow,1.,Funds);
    if(Press(EKeys::O) && !Room.editWatts)
    {
        if(L.needsService()) { if(AppView!=3) View(3); }
        else L.skipMonth(B,PolicyNow,Funds);
        return;
    }
    if(Press(EKeys::PageDown)) L.skipPeriod(B,PolicyNow,1,Funds);
    if(Press(EKeys::PageUp)) L.skipPeriod(B,PolicyNow,90,Funds);
    if(AppView==1 || AppView==2)
    {
        auto Floor=[&](){return FloorUp?Face::OG:Face::EG;};
        auto Select=[&](int I)
        {
            if(I<0 || I>=L.items()) return;
            Room.selected=I;
            Room.page=I<L.installed?I/L.applianceCount:0;
            FloorUp=L.apps[I].floor==Face::OG;
        };
        auto MatchFloor=[&]()
        {
            if(Room.selected>=0 && Room.selected<L.items() && L.apps[Room.selected].floor==Floor()) return;
            Room.selected=-1;
            for(int I=0;I<L.items();++I)
                if(L.apps[I].floor==Floor()) {Select(I); break;}
        };
        auto Begin=[&](int Slot,int Kind)
        {
            if(!L.previewDevice(B,Slot,Kind,Floor())) return;
            Room.pointerX=X;
            Room.pointerY=Y;
        };
        auto Update=[&]()
        {
            if(Room.editWatts)
            {
                const int DeviceIndex=Room.selected;
                if(DeviceIndex<0 || DeviceIndex>=L.installed || On(solarhome::other) || Press(EKeys::RightMouseButton))
                { Room.editWatts=false; return; }
                if(Press(EKeys::Enter) || On(solarhome::moveDevice))
                {
                    if(L.setWatts(DeviceIndex,Room.draftWatts)) Room.editWatts=false;
                    return;
                }
                if(Press(EKeys::BackSpace) || On(solarhome::keypad(9)))
                {
                    Room.draftWatts/=10;
                    Room.replaceWatts=false;
                    return;
                }
                if(On(solarhome::keypad(11)))
                {
                    Room.draftWatts=L.apps[DeviceIndex].model().watts;
                    Room.replaceWatts=true;
                    return;
                }
                static const FKey Digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,
                    EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
                static const FKey Pad[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,
                    EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
                for(int Digit=0;Digit<10;++Digit)
                    if(Press(Digits[Digit]) || Press(Pad[Digit]) || On(solarhome::keypad(Digit?Digit-1:10)))
                    {
                        if(Room.replaceWatts) Room.draftWatts=0;
                        if(Room.draftWatts<10000) Room.draftWatts=Room.draftWatts*10+Digit;
                        Room.replaceWatts=false;
                        break;
                    }
                return;
            }
            if(!Room.placing() && !Room.browsing)
            {
                const FKey Numbers[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
                for(int I=0;I<L.applianceCount;++I)
                    if(Press(Numbers[I])) {Select(I); if(!L.ev.cfg.enabled || !L.wallbox(I)) L.cycle(I); return;}
            }
            if(AppView==2)
            {
                const int Pages=(L.installed+L.applianceCount-1)/L.applianceCount;
                if(Pages>1 && (On(solarhome::flip) || Press(EKeys::Tab))) Room.page=(Room.page+1)%Pages;
                for(int LineIndex=0;LineIndex<L.applianceCount;++LineIndex)
                {
                    const int I=LineIndex+Room.page*L.applianceCount;
                    if(I>=L.installed) break;
                    if(L.ev.cfg.enabled && L.wallbox(I) && (On(solarhome::cycle(LineIndex)) || On(solarhome::entry(LineIndex)))) {View(5); return;}
                    if(On(solarhome::entry(LineIndex))) {Select(I); AppView=1; return;}
                    if(On(solarhome::cycle(LineIndex))) {Select(I); if(!L.ev.cfg.enabled || !L.wallbox(I)) L.cycle(I); return;}
                    for(int Part=0;Part<2;++Part) for(int Side=0;Side<2;++Side)
                        if(Cursor && solarhome::step(LineIndex,Part,Side).hit(X,Y))
                        {
                            const int N=RepeatStep(PC,3000+4*I+2*Part+Side,ClockStep<60?4:1);
                            if(!N) return;
                            Select(I);
                            L.shiftMinutes(I,Part==0,N*(Side?ClockStep:-ClockStep));
                            L.setMode(I,0);
                            return;
                        }
                }
                return;
            }
            if(Press(EKeys::RightMouseButton) && (Room.placing() || Room.browsing))
            {
                RoomDrag=false;
                Room.close(); MatchFloor(); return;
            }
            for(int TabId=0;TabId<3;++TabId) if(On(roomView(TabId)))
            {
                RoomMap=TabId;
                RoomDrag=Room.zoom=false;
                return;
            }
            const solar::FloorViewport Drawing(B.design,roomDrawing.x,roomDrawing.y,roomDrawing.w,roomDrawing.h);
            if(!RoomMap && !Room.browsing && !Room.placing())
            {
                if(On(solarhome::orbitReset) || Press(EKeys::Home))
                {
                    RoomYaw=RoomTilt=0.; RoomScale=1.; Room.zoom=false; RoomDrag=false;
                    return;
                }
                if(Press(EKeys::RightMouseButton))
                {
                    RoomDrag=Cursor && solarhome::roomArea.hit(X,Y);
                    RoomStart=FVector2D(X,Y);
                }
                if(!PC->IsInputKeyDown(EKeys::RightMouseButton)) RoomDrag=false;
                const int Nudge=int(On(solarhome::orbitRight))-int(On(solarhome::orbitLeft));
                RoomYaw+=Nudge*20.+Dt*55.*(int(PC->IsInputKeyDown(EKeys::Right))-int(PC->IsInputKeyDown(EKeys::Left)));
                RoomTilt+=Dt*48.*(int(PC->IsInputKeyDown(EKeys::Up))-int(PC->IsInputKeyDown(EKeys::Down)));
                if(Cursor && RoomDrag)
                {
                    const FVector2D Motion=FVector2D(X,Y)-RoomStart;
                    RoomStart=FVector2D(X,Y);
                    RoomYaw-=Motion.X*.25; RoomTilt+=Motion.Y*.21;
                }
                RoomYaw=FMath::Clamp(RoomYaw,-58.,58.);
                RoomTilt=FMath::Clamp(RoomTilt,-18.,17.);
                if(Cursor && solarhome::roomArea.hit(X,Y))
                {
                    const int Wheel=int(Press(EKeys::MouseScrollDown))-int(Press(EKeys::MouseScrollUp));
                    RoomScale=FMath::Clamp(RoomScale*std::pow(1.11,Wheel),.68,1.23);
                }
                if(On(solarhome::orbitLeft) || On(solarhome::orbitRight)) return;
            }
            else RoomDrag=false;
            if((Press(EKeys::F) || On(solarhome::floorButton(Room.browsing))) && twoStoreys(B))
            {
                FloorUp=!FloorUp;
                Room.zoom=false;
                RoomScale=1.; RoomYaw=RoomTilt=0.; RoomDrag=false;
                if(Room.placing())
                {
                    Room.preview.floor=Floor();
                    if(!L.fits(B)) Begin(Room.slot,Room.preview.kind);
                }
                else MatchFloor();
                return;
            }
            if(Room.placing())
            {
                auto& D=Room.preview;
                if(On(solarhome::other)) {Room.close(); MatchFloor(); return;}
                if(Press(EKeys::R) || On(solarhome::rotate)) L.rotatePreview(B);
                const bool OnFloor=Cursor && (RoomMap?Drawing.inside(X,Y):solarhome::roomArea.hit(X,Y));
                if(OnFloor && (Click || X!=Room.pointerX || Y!=Room.pointerY))
                {
                    if(RoomMap) solarhome::pointAtFloor(B,Room,Drawing.x(Y),Drawing.y(X));
                    else if(!solarhome::pointAtFloor(PC,B,Room,X,Y)) return;
                }
                Room.pointerX=X;
                Room.pointerY=Y;
                D.x+=5.*(int(Press(EKeys::Up))-int(Press(EKeys::Down)));
                D.y+=5.*(int(Press(EKeys::Right))-int(Press(EKeys::Left)));
                if((Click && OnFloor) || On(solarhome::moveDevice) || Press(EKeys::E))
                    PlacementFeedback(L.placeDevice(B));
                return;
            }
            MatchFloor();
            if(Room.browsing)
            {
                if(Room.group<0 || Room.group>=roomPages) Room.group=0;
                if(Room.furniturePage<0 || Room.furniturePage>=furniturePages) Room.furniturePage=0;
                if(On(solarhome::other)) { Room.close(); return; }
                if(On(solarhome::appliances)) { Room.furnitureTab=false; return; }
                if(On(solarhome::furniture)) { Room.furnitureTab=true; return; }
                const int Pages=Room.furnitureTab?furniturePages:roomPages;
                auto& Current=Room.furnitureTab?Room.furniturePage:Room.group;
                const int Turn=int(Press(EKeys::Tab) || Press(EKeys::Right) || (Room.furnitureTab && On(solarhome::furnitureNext)))-
                    int(Press(EKeys::Left) || (Room.furnitureTab && On(solarhome::furniturePrev)));
                if(Turn) { Current=(Current+Pages+Turn)%Pages; return; }
                for(int Group=0;Group<Pages;++Group)
                    if(On(Room.furnitureTab?solarhome::furnitureSection(Group):solarhome::category(Group)))
                    { Current=Group; return; }
                const int Rows=Room.furnitureTab?furnitureRows:roomRows;
                if(L.canAdd(Room.furnitureTab)) for(int Row=0;Row<Rows;++Row)
                    if(On(solarhome::choose(Row))) {Begin(L.items(),roomKindAt(Current,Row,Room.furnitureTab)); break;}
                return;
            }
            if((On(solarhome::add) || Press(EKeys::G)) && L.items()<roomObjects)
            {
                Room.zoom=false;
                Room.browsing=true;
                Room.furnitureTab=!L.canAdd(false);
                return;
            }
            if(On(solarhome::previous) || On(solarhome::next) || Press(EKeys::Tab))
            {
                const int Delta=On(solarhome::previous)?-1:1;
                Select((Room.selected+Delta+L.items())%L.items());
                return;
            }
            if(!Room.zoom && Click && solarhome::roomArea.hit(X,Y))
            {
                if(RoomMap)
                {
                    if(!Drawing.inside(X,Y)) return;
                    const double U=Drawing.x(Y),V=Drawing.y(X);
                    for(int DeviceSlot=L.items()-1;DeviceSlot>=0;--DeviceSlot)
                    {
                        const auto& Item=L.apps[DeviceSlot];
                        if(Item.floor!=Floor()) continue;
                        const auto Normal=Item.front();
                        const double DX=U-Item.x,DY=V-Item.y;
                        if(std::abs(DX*Normal.x+DY*Normal.y)<=Item.model().depth*.5+3. &&
                           std::abs(DX*Normal.y-DY*Normal.x)<=Item.model().width*.5+3.)
                        {Select(DeviceSlot);break;}
                    }
                    return;
                }
                const int I=solarhome::pick(PC,B,L,Floor(),X,Y);
                if(I>=0) Select(I);
                return;
            }
            const int I=Room.selected;
            if(I<0) return;
            if(I<L.installed && On(solarhome::changeWatts))
            {
                Room.draftWatts=L.apps[I].watts;
                Room.editWatts=Room.replaceWatts=true;
                RoomDrag=false;
                return;
            }
            if(!RoomMap && (On(solarhome::inspect) || Press(EKeys::V))) Room.zoom=!Room.zoom;
            if(On(solarhome::moveDevice) || Press(EKeys::U)) {Begin(I,L.apps[I].kind); return;}
            if(On(solarhome::other))
            {
                if(I>=L.applianceCount) {L.removeDevice(I); MatchFloor();}
                else {Room.close(); AppView=2;}
                return;
            }
            for(int J=0;J<3;++J) if(On(solarhome::mode(J))) L.setMode(I,J-1);
            for(int Part=0;Part<2;++Part) for(int Side=0;Side<2;++Side)
                if(Cursor && solarhome::timeStep(Part,Side).hit(X,Y))
                {
                    const int N=RepeatStep(PC,4000+4*I+2*Part+Side,ClockStep<60?4:1);
                    if(!N) return;
                    L.shiftMinutes(I,Part==0,N*(Side?ClockStep:-ClockStep));
                    L.setMode(I,0);
                }
        };
        Update();
    }
    else if(AppView==3)
    {
        if(L.outage() && B.storage()>0. && (Press(EKeys::B) || Hit(885,519,460,55))) L.toggleBackup();
        if(L.communication() && (Press(EKeys::D) || On(signalCheck))) L.diagnosed=true;
        if(L.faulted && (Press(EKeys::E) || On(serviceAction))) L.repair(L.fault);
        else if(!L.incident())
        {
            for(int I=0;I<3;++I)
                if(On(trialFault(I))) L.trigger(Fault::Offline,solar::Life::Connection(I));
            if(On(trialFault(3))) L.trigger(Fault::Trip);
            if(On(trialFault(4))) L.trigger(Fault::Shade);
        }
    }
    L.tick(B,PolicyNow,Dt,Funds);
}
void ASolarHUD::LifeScreen(const ASolarPawn& Pawn)
{
    const auto& L=Pawn.Life;
    const auto& B=Pawn.Session.cfg;
    const auto& Tot=L.total;
    const int Page=Pawn.AppView;
    if(Pawn.LabTrace>=0 && (Pawn.UpgradeComparing || (Page==6 && Pawn.AuxiliaryOpen))) {TracePanel(Pawn);return;}
    if(Pawn.UpgradeComparing)
    {
        UpgradeComparison(Pawn);
        const auto R=solartestui::traceQuote;
        Chip(R.x,R.y,R.w,R.h,TEXT("Rechenweg"),true);
        return;
    }
    if(Page==7) { EnvironmentPanel(Pawn); return; }
    if(Page==6)
    {
        if(Pawn.AuxiliaryOpen)
        {
#include "SolarAuxiliaryPanel.inl"
            return;
        }
        if(Pawn.UpgradePlan==solarupgrade::catalog::tigo)
        {
            using namespace solarui;
            Box(30,30,1036,94,Ink);
            Label(49,44,TEXT("Tigo   ·   Modulnummer auswählen"),25,Snow,929);
            Label(49,83,TEXT("Klicke auf eine Zeile oder nutze die Pfeiltasten. Die Simulation pausiert."),17,Soft,929);
            ModulePanel(Pawn);
            if(solarmaterials::available(Pawn))
                Chip(solarfront::upgradePDF.x,solarfront::upgradePDF.y,solarfront::upgradePDF.w,solarfront::upgradePDF.h,
                     TEXT("Liste als PDF"),false,false);
            return;
        }
        UpgradePanel(Pawn);
        if(Pawn.UpgradeGuide && Pawn.Session.upgrade.phase==solar::UpgradePhase::Idle) return;
        if(Pawn.UpgradePlan==solarupgrade::placement::screen) return;
        if(Pawn.Session.upgrade.phase==solar::UpgradePhase::Idle && Pawn.UpgradePlan!=1 &&
           Pawn.UpgradePlan!=solar::movePanelScreen)
            UpgradeReturns(Pawn);
        {
            using namespace solarui;
            const auto Control=[&](solarfront::Rect R,const TCHAR* Caption)
            {Chip(R.x,R.y,R.w,R.h,Caption,false,false);};
            Control(solarfront::shopLeft,TEXT("‹"));
            Control(solarfront::shopReset,TEXT("Ansicht zentrieren"));
            Control(solarfront::shopRight,TEXT("›"));
            if(solarmaterials::available(Pawn))
            {
                Control(solarfront::upgradePDF,TEXT("Liste als PDF"));
                Box(227,712,181,49,Ink);
                Label(318,719,TEXT("Rechts ziehen · Drehen"),15,Snow,174,true);
                Label(318,740,TEXT("Rad · Zoom   Mitte · Pan"),14,Soft,174,true);
            }
            else
            {
                Box(46,712,362,49,Ink);
                Label(227,719,TEXT("Rechts ziehen · Drehen     Rad · Zoom"),16,Snow,349,true);
                Label(227,740,TEXT("Mittlere Maustaste · Verschieben"),15,Soft,349,true);
            }
        }
        if(Pawn.InspectTowers())
        {
            using namespace solarui;
            const int Count=B.stationCount(), S=Pawn.UpgradeSpot;
            for(int I=0;I<=Count;++I)
            {
                const auto R=solarfront::inspectTower(I,Count);
                Chip(R.x,R.y,R.w,R.h,I?FString::Printf(TEXT("Gerät %d"),I):FString(TEXT("Gesamt")),I==S+1,I==S+1);
            }
            if(S>=0 && S<Count)
            {
#if PLATFORM_WINDOWS && UE_BUILD_DEVELOPMENT && !UE_BUILD_SHIPPING
                if(Pawn.VisibleSiteLinks())
                {
                    Box(1081,79,329,45,Ink);
                    Label(1093,80,FString::Printf(TEXT("Gerät %d    ·    %d Wh"),S+1,B.stationWh(S)),18,Mint,305);
                    Label(1093,101,TEXT("Drehen mit Pfeiltasten"),16,Snow,305);
                    return;
                }
#endif
                Box(1081,30,329,94,Ink);
                Label(1101,45,FString::Printf(TEXT("Gerät %d    ·    %d Wh"),S+1,B.stationWh(S)),21,Mint,285);
                Label(1101,82,TEXT("Drehen mit Pfeiltasten"),17,Snow,285);
            }
        }
        return;
    }
    using namespace solarui;
    const auto Lime=Gold;
    const auto White=[](double A,const TCHAR* UnitName)
    {return FString::Printf(TEXT("%.1f %s"),A,UnitName).Replace(TEXT("."),TEXT(","));};
    auto Button=[&](float X,float Y,float W,float D,const FString& Title,bool Focused=false)
    {
        Box(X,Y,W,D,Focused?Lime:Sub);
        Label(X+W*.5f,Y+(D-19.f)*.5f,Title,19,Focused?OnAccent:Snow,W-12,true);
    };
    const bool Offline=L.communication();
    const bool Wifi=Offline && L.connection==solar::Life::Connection::Wifi;
    const bool Api=Offline && L.connection==solar::Life::Connection::Api;
    const TCHAR* LinkStatus=L.connection==solar::Life::Connection::Wifi?TEXT("WLAN getrennt"):
        L.connection==solar::Life::Connection::Api?TEXT("API-Limit erreicht"):TEXT("App getrennt");
    const TCHAR* AutoStatus=L.autoEvents?TEXT("Störungen · Ein"):TEXT("Störungen · Aus");
    const int Minute=solar::Life::minuteOfDay(L.hour);
    const auto Date=FString::Printf(TEXT("%02d.%02d.%04d"),L.day,L.month,L.year);
    const auto Clock=FString::Printf(TEXT("%02d:%02d"),Minute/60,Minute%60);
    const TCHAR* Types[]={TEXT("Erzeugung"),TEXT("Eigenverbrauch"),TEXT("Ersparnis"),TEXT("CO2 vermieden"),TEXT("Netzbezug")};
    const double Numbers[]={Tot.pv,Tot.used,Tot.euro(),Tot.co2(),Tot.gridIn};
    const FString Alert=L.outage()?L.called?TEXT("Service unterwegs"):TEXT("Stromausfall"):
        Offline?LinkStatus:L.faulted?L.fault==solar::Fault::Shade?TEXT("Verschattung"):TEXT("Temperaturwarnung"):
        L.snow?TEXT("Schneedecke"):L.hail?TEXT("Hagel"):TEXT("Anlage verbunden");
    auto Total=[&](int I)
    {
        return White(Numbers[I],I==2?TEXT("€"):I==3?TEXT("kg"):TEXT("kWh"));
    };
    using namespace solarfront;
    if((Page==0 && Pawn.YardTop) || (Page==1 && Pawn.RoomMap))
    {
        const float LX=-LeftMargin/Unit,TY=-TopMargin/Unit;
        if(Page==0) ArrayMap(B,Pawn.YardBlueprint,LX,TY,1440-2*LX,810-2*TY,float(1./Pawn.YardZoom),
                             float(Pawn.YardPan.X),float(Pawn.YardPan.Y));
        else
        {
            const solar::FloorViewport Map(B.design,roomDrawing.x,roomDrawing.y,roomDrawing.w,roomDrawing.h);
            ArrayMap(B,Pawn.RoomMap==2,LX,TY,1440-2*LX,810-2*TY,1,0,0,float(Map.scale),
                     (Map.L+Map.R)*.5f,(Map.T+Map.D)*.5f);
        }
    }
    if(Page==0)
    {
        Chip(investmentLive.x,investmentLive.y,investmentLive.w,investmentLive.h,TEXT("Wirtschaftlichkeit  ·  I"),false,true);
        const bool HasFile=!Pawn.LatestReport.IsEmpty();
        const auto ExportButton=reportLive(HasFile);
        Chip(ExportButton.x,ExportButton.y,ExportButton.w,ExportButton.h,Pawn.ReportWrite?TEXT("PDF wird erstellt …"):HasFile?TEXT("Neu"):TEXT("PDF + PNG + CSV  ·  R"),false,false);
        if(HasFile)
        {
            Chip(reportOpen.x,reportOpen.y,reportOpen.w,reportOpen.h,TEXT("PDF"),false,false);
            Chip(reportFolder.x,reportFolder.y,reportFolder.w,reportFolder.h,TEXT("Ordner"),false,true);
        }
        if(Pawn.NextJob()>=0) Chip(jobLive.x,jobLive.y,jobLive.w,jobLive.h,TEXT("Nächster Auftrag"),false,true);
        Chip(lensLive.x,lensLive.y,lensLive.w,lensLive.h,Pawn.WholeHouse?TEXT("Modulansicht  ·  C"):TEXT("Hausansicht  ·  C"),false,false);
        {
            // Two trays as in the mock: where to look, and how close.
            for(const auto& Tray:{solarfront::Rect{455,642,490,58},solarfront::Rect{946,642,257,58}})
            {
                Round(Tray.x,Tray.y+3,Tray.w,Tray.h+2,24,rgb(0x1e3c5a,.10f));
                Round(Tray.x,Tray.y,Tray.w,Tray.h,22,Ink);
            }
            const TCHAR* Lenses[]={TEXT("3D-Ansicht"),TEXT("Haus"),TEXT("Montage"),TEXT("2D-Ansicht"),TEXT("Bauplan")};
            const int Active=Pawn.YardBlueprint?4:Pawn.YardTop?3:Pawn.YardInstall?2:Pawn.WholeHouse?1:0;
            for(int I=0;I<5;++I)
            {
                const auto R=yardView(I);
                Chip(R.x,R.y,R.w,R.h,Lenses[I],false,I==Active);
            }
            for(int Dir:{-1,1})
            {
                const auto R=yardZoom(Dir);
                Chip(R.x,R.y,R.w,R.h,Dir<0?TEXT("−"):TEXT("+"),false,false);
            }
            Chip(yardReset.x,yardReset.y,yardReset.w,yardReset.h,TEXT("Zentrieren  ·  F"),false,false);
            if(Pawn.YardGrip && !Pawn.YardTop)
            {
                Round(662,600,406,35,10,Ink);
                Label(865,607,TEXT("Ziehen · Drehen     Mausrad · Zoom     Mitte · Pan"),15,Snow,393,true);
            }
        }
        const int WeatherIndex=Pawn.ActiveWeather();
        const bool TrialActive=L.weatherHours()>0.;
        const TCHAR* WeatherNames[]={TEXT("Automatisch"),TEXT("Sonnig"),TEXT("Bewölkt"),TEXT("Regen"),TEXT("Schnee")};
        const auto WeatherText=FString(TrialActive?TEXT("PV-Test  ·  "):WeatherIndex?TEXT("Vorschau  ·  "):TEXT("Wetter  ·  "))+WeatherNames[WeatherIndex];
        Chip(weatherLive.x,weatherLive.y,weatherLive.w,weatherLive.h,WeatherText,false,true);
        if(WeatherIndex)
        {
            const int Left=int(std::ceil(L.weatherHours()*60.-1.e-7));
            const TCHAR* Profiles[]={TEXT(""),TEXT("Sonne"),TEXT("Wolken"),TEXT("Wolken"),TEXT("Wolken −15 %")};
            const auto TrialText=TrialActive?FString::Printf(TEXT("Beenden  ·  noch %02d:%02d h"),Left/60,Left%60):
                FString(TEXT("PV-Test 24 h  ·  "))+Profiles[WeatherIndex];
            Chip(weatherTrial.x,weatherTrial.y,weatherTrial.w,weatherTrial.h,TrialText,TrialActive,false);
            Round(weatherLive.x,183,weatherLive.w,30,8,Ink);
            const auto Note=!TrialActive?FString(TEXT("Nur Ansicht  ·  Ertrag unverändert")):
                WeatherIndex==int(solar::energy::Irradiance::Snow)?FString(TEXT("Bewölkt  ·  15 % Schneeverlust")):
                FString(TEXT("Ertrag mit "))+Profiles[WeatherIndex];
            Label(weatherLive.center(),189,Note,15.5f,TrialActive?Mint:Soft,weatherLive.w-12,true);
        }
        // Dashboard after research/art/direction (screen s5): small tracked
        // upper-case labels, large figures with a quiet unit, and the
        // energy flow as a moving diagram instead of a table.
        Box(dashboard.x,dashboard.y,dashboard.w,dashboard.h,Ink);
        Hover(startLive.x,startLive.y,startLive.w,startLive.h,14);
        const float CardL=59.f,CardR=414.f;
        const auto Caps=[&](float X,float Y,const FString& Text,float Height,const FLinearColor& Tint,float Width)
        {
            FaceTracking=95;
            DrawFace(X,Y,SolarShout(Text),Height,Tint,Width,false,1);
            FaceTracking=0;
        };
        // Figure in the display face, unit after it in the secondary colour.
        const auto Figure=[&](float X,float Y,double Number,const TCHAR* UnitName,float Height,const FLinearColor& Tint,float Width)
        {
            const FString Digits=FString::Printf(TEXT("%.1f"),Number).Replace(TEXT("."),TEXT(","));
            const float UnitHeight=Height*.62f;
            const float Gap=Height*.2f;
            const float Need=FaceWidth(Digits,Height,3)+Gap+FaceWidth(UnitName,UnitHeight,1);
            const float Fit=Need>Width && Need>0.f?Width/Need:1.f;
            const float DigitsWidth=FaceWidth(Digits,Height,3)*Fit;
            DrawFace(X,Y,Digits,Height,Tint,DigitsWidth,false,3);
            DrawFace(X+DigitsWidth+Gap*Fit,Y+Height*.30f,UnitName,UnitHeight,Soft,0,false,1);
        };
        Caps(CardL,58,Local(TEXT("Dauerbetrieb"))+TEXT("  ·  ")+Local(FString::Printf(TEXT("Tag %d"),L.days+1)),14.5f,Mint,230);
        {
            const FString Change=Local(TEXT("Ändern"));
            const float KeyW=20.f,KeyH=19.f;
            Round(CardR-KeyW,57,KeyW,KeyH,5,rgb(0x16242e,.50f));
            Round(CardR-KeyW+1.2f,58.2f,KeyW-2.4f,KeyH-2.4f,3.8f,rgb(0xffffff));
            DrawFace(CardR-KeyW*.5f,60,TEXT("D"),13,Snow,KeyW-4,true,1);
            const float Wide=FMath::Min(96.f,FaceWidth(Change,15.5f,0));
            DrawFace(CardR-KeyW-8-Wide,58.5f,Change,15.5f,Soft,Wide,false,0);
        }
        DrawFace(CardL-1,83,Clock,50,Snow,190,false,3);
        {
            const float Wide=FaceWidth(Date,20,0);
            DrawFace(CardR-Wide,109,Date,20,Soft,Wide,false,0);
        }
        Box(CardL,153,CardR-CardL,1,Edge);
        Caps(CardL,170,Local(L.pendingConnection()?TEXT("Lokale Bilanz seit Simulationsbeginn"):TEXT("Seit Simulationsbeginn")),14.5f,Soft,177);
        Figure(CardL-1,191,Numbers[2],TEXT("€"),42,Gold,173);
        Caps(CardL+186,170,Local(TEXT("Guthaben")),14.5f,Soft,170);
        DrawFace(CardL+185,199,Euros(Pawn.Session.balanceCents),28,Snow,170,false,3);
        for(int I=0;I<4;++I)
        {
            const int K=I<2?I:I+1;
            const float X=CardL+(I%2)*186,Y=250+(I/2)*66;
            Caps(X,Y,Local(Types[K]),13.5f,Soft,172);
            Figure(X-1,Y+19,Numbers[K],K==3?TEXT("kg"):TEXT("kWh"),27,Snow,170);
        }
        Box(CardL,387,CardR-CardL,1,Edge);
        Hover(today.x-8,today.y,today.w+16,today.h,10);
        Caps(CardL,today.y+12.5f,Pawn.ShowToday?Local(TEXT("Heute")):
             Local(B.needsMeter()?TEXT("Smart Meter"):TEXT("Energiefluss"))+TEXT("  ·  ")+Local(TEXT("Jetzt")),14.5f,Soft,300);
        Arrow(CardR-9,today.mid(),7,Snow);
        if(Pawn.ShowToday)
        {
            const TCHAR* Labels[]={TEXT("Erzeugt"),TEXT("Selbst genutzt"),TEXT("Heute gespart")};
            const double Values[]={L.today.pv,L.today.used,L.today.euro()};
            for(int I=0;I<3;++I)
            {
                Label(CardL,462+40*I,Labels[I],18,Soft,175);
                const FString Text=White(Values[I],I==2?TEXT("€"):TEXT("kWh"));
                const float Wide=FaceWidth(Text,20,1);
                DrawFace(CardR-Wide,461+40*I,Text,20,I==2?Mint:Snow,Wide,false,1);
            }
        }
        else
        {
            // PV feeds the house; the branch below runs to the grid and,
            // with a battery, to the storage on the left.
            const bool Store=B.totalStorage()>0.;
            const float Top=484.f,Low=552.f,West=83.f,East=390.f,Node=22.f,Fork=Store?236.f:262.f;
            const float Time=GetWorld()?float(GetWorld()->GetTimeSeconds()):0.f;
            // Dashes drift in the direction of the flow and rest without power.
            const auto Dash=[&](float X1,float Y1,float X2,float Y2,int Way,bool Flowing)
            {
                const float Length=FMath::Abs(X2-X1)+FMath::Abs(Y2-Y1);
                if(Length<=0.f) return;
                const float Pitch=13.f,Mark=7.f;
                const float Shift=Way?FMath::Fmod(Time*16.f,Pitch):0.f;
                const auto Tint=Flowing?Gold:rgb(0x16242e,.20f);
                for(float At=-(Way>0?Pitch-Shift:Shift);At<Length;At+=Pitch)
                {
                    const float A=FMath::Max(0.f,At),E=FMath::Min(Length,At+Mark);
                    if(E<=A) continue;
                    const float U=A/Length,V=E/Length;
                    const float AX=FMath::Lerp(X1,X2,U),AY=FMath::Lerp(Y1,Y2,U),EX=FMath::Lerp(X1,X2,V),EY=FMath::Lerp(Y1,Y2,V);
                    Round(FMath::Min(AX,EX)-(Y1==Y2?0.f:1.5f),FMath::Min(AY,EY)-(Y1==Y2?1.5f:0.f),
                          FMath::Abs(EX-AX)+(Y1==Y2?0.f:3.f),FMath::Abs(EY-AY)+(Y1==Y2?3.f:0.f),1.5f,Tint);
                }
            };
            const auto Disc=[&](float X,float Y,const TCHAR* Name)
            {
                Round(X-Node,Y-Node,2*Node,2*Node,Node,Snow);
                Round(X-Node+2.4f,Y-Node+2.4f,2*Node-4.8f,2*Node-4.8f,Node-2.4f,rgb(0xffffff));
                DrawFace(X,Y-7.5f,Local(Name),14.5f,Snow,2*Node-8,true,1);
            };
            // The reading follows the appliances that run this moment, not the
            // mean of the step: half a second of the player's time per reading,
            // so the figures hold still at speed. Far faster, the step's means.
            const auto Now=L.moment(L.running?FMath::Max(1.,L.effectiveSpeed()*.5):1.);
            const auto Why=FlowReadout(L.explain(Now));
            if(!Why.IsEmpty()) Label(CardL,616,Why,15,Mint,CardR-CardL);
            const double Battery=Now.charge-Now.discharge;
            const bool Sun=Now.pv>.05,Out=Now.gridOut>.05,In=Now.gridIn>.05;
            const int GridWay=Out && Now.gridOut>=Now.gridIn?1:In?-1:0;
            Dash(West+Node,Top,Fork,Top,Sun?1:0,Sun);
            Dash(Fork,Top,East-Node,Top,Now.load>.05?1:0,Now.load>.05);
            Dash(Fork,Top+3,Fork,Low,GridWay,Out || In);
            Dash(Fork,Low,East-Node,Low,GridWay,Out || In);
            if(Store)
            {
                Dash(West+Node,Low,Fork,Low,Battery>.05?-1:Battery<-.05?1:0,FMath::Abs(Battery)>.05);
                Disc(West,Low,TEXT("Akku"));
            }
            Disc(West,Top,TEXT("PV"));
            Disc(East,Top,TEXT("Haus"));
            Disc(East,Low,TEXT("Netz"));
            const auto Watts=[&](float X,float Y,double Value,const FLinearColor& Tint,float Width,bool Centre=false)
            {DrawFace(X,Y,White(Value,TEXT("W")),15.5f,Tint,Width,Centre,1);};
            Watts(West+Node+10,Top-24,Now.pv,Sun?Mint:Snow,118);
            {
                const FString Text=White(Now.load,TEXT("W"));
                const float Wide=FMath::Min(118.f,FaceWidth(Text,15.5f,1));
                DrawFace(East-Node-10-Wide,Top-24,Text,15.5f,Snow,Wide,false,1);
            }
            const float Mid=(Fork+East-Node)*.5f;
            DrawFace(Mid,Low-23,Local(TEXT("Abgabe"))+TEXT(" ")+White(Now.gridOut,TEXT("W")),15,Out?Snow:Soft,East-Node-Fork-12,true,Out?1:0);
            DrawFace(Mid,Low+7,Local(TEXT("Bezug"))+TEXT(" ")+White(Now.gridIn,TEXT("W")),15,In?Snow:Soft,East-Node-Fork-12,true,In?1:0);
            if(Store)
            {
                const float Half=(West+Node+Fork)*.5f;
                DrawFace(Half,Low-23,White(FMath::Abs(Battery),TEXT("W")),15,FMath::Abs(Battery)>.05?Snow:Soft,Fork-West-Node-12,true,1);
                DrawFace(Half,Low+7,White(L.stored*.001,TEXT("kWh")),15,Soft,Fork-West-Node-12,true,0);
            }
        }
        if(!Pawn.ShowToday && B.totalStorage()>0.)
        {
            const double Fraction=FMath::Clamp(L.stored/B.totalStorage(),0.,1.);
            const int Percent=FMath::RoundToInt(100.*Fraction);
            const auto Shade=Fraction<.15?CoinGold:Mint;
            Label(CardL,591,TEXT("Ladestand"),16,Soft,97);
            Round(161,598,177,7,3,Edge);
            if(Fraction>0.)
            {
                const float Fill=177.f*float(Fraction);
                Round(161,598,Fill,7,FMath::Min(3.f,Fill*.5f),Shade);
            }
            Label(380,588,FString::Printf(TEXT("%d %%"),Percent),19,Shade,69,true);
        }
        else Box(CardL,617,CardR-CardL,1,Edge);
        if(B.balconyUnit>=0)
            Label(CardL,640,Local(TEXT("Hauptgerät"))+TEXT(" ")+White(FMath::Max(0.,L.pv-L.balconyW()),TEXT("W"))+
                TEXT("   ·   ")+Local(TEXT("Balkon"))+TEXT(" ")+White(L.balconyW(),TEXT("W")),15,Soft,352);
        else Label(CardL,640,B.totalStorage()>0.?TEXT("PV inkl. Ladung · AC-Limit am Hausnetz"):
            TEXT("Wetter und Strompreis sind Annahmen."),15,Soft,352);
        const auto PhoneEntry=solarphone::launch;
        const bool Pending=L.incident();
        Round(PhoneEntry.x,PhoneEntry.y,PhoneEntry.w,PhoneEntry.h,10,Pending?Ink:Teal);
        Hover(PhoneEntry.x,PhoneEntry.y,PhoneEntry.w,PhoneEntry.h,10);
        Round(PhoneEntry.x+13,PhoneEntry.mid()-6,12,12,6,Pending?Gold:Mint);
        Typeface(PhoneEntry.x+36,PhoneEntry.y+(Pending?3.f:13.f),TEXT("Solar-App  ·  Tab"),
                 Pending?19.f:21.f,Snow,PhoneEntry.w-65,false,1);
        if(Pending) Label(PhoneEntry.x+36,PhoneEntry.y+24,Alert,17,Mint,PhoneEntry.w-65);
        Arrow(PhoneEntry.x+PhoneEntry.w-18,PhoneEntry.mid(),6,Pending?Mint:Mint);
        Chip(eventsAuto.x,eventsAuto.y,eventsAuto.w,eventsAuto.h,AutoStatus,false,L.autoEvents);
    }
    else
    {
        Box(29,25,1382,128,Ink);
        Label(54,41,Date+TEXT("   ")+Clock,25,Snow,300);
        Label(54,80,FString::Printf(TEXT("Tag %d   ·   %s   ·   %.0f×"),L.days+1,L.running?TEXT("läuft"):TEXT("Pause"),L.speeds[L.rate]),18,Mint,295);
        for(int I=0;I<5;++I)
        {
            const float X=373+209*I;
            Box(X-16,42,1,58,Sub);
            Label(X,40,Types[I],17,Soft,182);
            Label(X,70,Total(I),23,I==2?Lime:Snow,177);
        }
        if(L.pendingConnection()) Label(54,115,TEXT("Lokale Simulation   ·   Fernabfrage unterbrochen"),17,Soft,845);
        Label(1176,115,Alert,18,L.incident()?Mint:Mint,425,true);
    }
    if(Page==1 || Page==3)
    {
        const bool Catalogue=Page==1 && L.room.browsing;
        Box(30,184,275,Catalogue?216.f:309.f,Ink);
        Label(50,202,L.pendingConnection()?TEXT("LOKALE SIMULATION"):B.needsMeter()?TEXT("SMART METER    /    JETZT"):TEXT("ENERGIEFLUSS    /    JETZT"),16,Mint,236);
        const TCHAR* Names[]={TEXT("PV"),TEXT("Haus"),TEXT("Netzbezug"),TEXT("Einspeisung"),TEXT("Batterie"),TEXT("Ladestand")};
        const double Data[]={L.pv,L.load,L.gridIn,L.gridOut,L.charge-L.discharge,L.stored*.001};
        if(!Catalogue)
        {
            const auto Why=FlowReadout(L.explain({L.pv,L.load,L.gridIn,L.gridOut,L.charge,L.discharge}));
            if(!Why.IsEmpty()) Label(50,464,Why,15,Mint,235);
        }
        for(int I=0;I<6;++I)
        {
            const float Y=Catalogue?232.f+26.f*I:242.f+38.f*I;
            Label(50,Y,Names[I],18,Soft,115);
            Label(171,Y-1,White(Data[I],I==5?TEXT("kWh"):TEXT("W")),19,I==0?Lime:Snow,119);
        }
        if(Page==3)
        {
            Box(30,507,275,168,Ink);
            Label(50,525,TEXT("HEUTE"),16,Mint,136);
            Label(50,560,White(L.today.pv,TEXT("kWh erzeugt")),21,Snow,232);
            Label(50,597,White(L.today.used,TEXT("kWh genutzt")),19,Snow,232);
            Label(50,633,White(L.today.euro(),TEXT("€ gespart")),20,Lime,230);
        }
    }
    if(Page==1)
    {
#include "SolarRoomPanel.inl"
        if(R.editWatts || R.placing()) ApplianceReturns(Pawn);
    }
    if(Page==2)
    {
        const auto& List=solarhome::list;
        Box(List.x,List.y,List.w,List.h,Ink);
        Label(121,195,TEXT("Gerät   ·   zum Anzeigen anklicken"),19,Mint,275);
        Label(412,195,TEXT("Mittelwert"),17,Soft,119);
        Label(652,195,TEXT("Von"),17,Soft,110,true);
        Label(839,195,TEXT("Bis"),17,Soft,110,true);
        Label(1062,195,TEXT("Betriebsart"),17,Soft,208,true);
        const int Pages=(L.installed+L.applianceCount-1)/L.applianceCount;
        const auto& Flip=solarhome::flip;
        if(Pages>1) Chip(Flip.x,Flip.y,Flip.w,Flip.h,FString::Printf(TEXT("Heute  %d/%d  >"),L.room.page+1,Pages),false,true);
        else Label(Flip.center(),195,TEXT("Heute"),17,Soft,139,true);
        for(int Row=0;Row<L.applianceCount;++Row)
        {
            const int I=Row+L.room.page*L.applianceCount;
            if(I>=L.installed) break;
            const auto Place=solarhome::entry(Row);
            const float Y=Place.y;
            const auto& A=L.apps[I];
            const bool NoPower=L.on(I) && !L.powered(I);
            Box(Place.x,Place.y,Place.w,Place.h,I==L.room.selected?Teal:Panel);
            Hover(Place.x,Place.y,Place.w,Place.h);
            Label(122,Y+12,FString::Printf(TEXT("%d   %s"),I+1,solarhome::names[A.kind]),19,L.powered(I)?Mint:Snow,220);
            Label(352,Y+13,A.floor==solar::Face::OG?TEXT("OG"):TEXT("EG"),16,Soft,39);
            Label(412,Y+12,FString::Printf(TEXT("%d W"),A.watts),18,Snow,110);
            for(int J=0;J<2;++J)
            {
                const auto Lo=solarhome::step(Row,J,0),Hi=solarhome::step(Row,J,1);
                Button(Lo.x,Y,Lo.w,Lo.h,TEXT("−"));
                Label(Lo.x+76,Y+12,solarhome::time(A,J),18,Snow,64,true);
                Button(Hi.x,Y,Hi.w,Hi.h,TEXT("+"));
            }
            const auto Switch=solarhome::cycle(Row);
            Button(Switch.x,Switch.y,Switch.w,Switch.h,L.ev.cfg.enabled && L.wallbox(I)?TEXT("E-Auto aktiv"):NoPower?TEXT("Kein Strom"):A.mode<0?TEXT("Aus"):
                A.mode>0?TEXT("Ein"):L.on(I)?TEXT("Zeitplan · ein"):TEXT("Zeitplan · aus"),L.powered(I));
            Label(Flip.center(),Y+12,solarhome::consumption(L.today.app[I]),18,Snow,138,true);
        }
        Label(121,628,TEXT("± 15 Min. startet den Plan. Strg für 1 Min., Shift für 1 Std. Gleiche Zeiten gelten ganztägig. Gerät anklicken, um Watt zu ändern."),17,Soft,1190);
        Label(121,661,FString::Printf(TEXT("Jetzt %.0f W Bedarf     ·     Haushalt seit Start %.2f kWh     ·     nicht versorgt %.2f kWh"),
            L.load,Tot.load,Tot.unmet).Replace(TEXT("."),TEXT(",")),19,Snow,1190);
    }
    if(Page==3)
    {
        Box(854,182,529,515,Ink);
        Chip(servicePhone.x,servicePhone.y,servicePhone.w,servicePhone.h,TEXT("‹   Solar-App   ·   Tab"),false,false);
        Chip(serviceAuto.x,serviceAuto.y,serviceAuto.w,serviceAuto.h,AutoStatus,false,L.autoEvents);
        const TCHAR* Headline=L.outage()?TEXT("Netz ausgefallen"):L.faulted?*Alert:
            L.snow?TEXT("Schnee auf Modulen"):L.hail?TEXT("Hagel vor Ort"):TEXT("Anlage verbunden");
        Label(886,246,Headline,30,Snow,461);
        if(L.outage())
        {
            Label(886,295,FString::Printf(TEXT("Last %.0f W     /     Reserve %.0f Wh"),L.load,L.stored),20,Soft,458);
            Label(886,331,B.storage()==0.?TEXT("Kein Speicher im Plan"):L.overloaded()?TEXT("Zu hohe Last – Geräte ausschalten"):White(L.minutesLeft(),TEXT("Min. bei aktueller Last")),23,Mint,462);
            Label(886,371,FString::Printf(TEXT("Nicht gedeckt   %.0f W     /     Limit %.0f W"),L.unmet,L.backupW()),19,Snow,461);
            Label(886,409,L.called?White(L.repairMinutes,TEXT("Min. bis zum Service")):L.repairMinutes>0.?
                White(L.repairMinutes,TEXT("Min. bis zur Netzrückkehr")):FString(TEXT("Manueller Test · Netzservice anfordern")),18,Mint,458);
            Label(886,452,!L.running?TEXT("Pause · Mit K den Countdown fortsetzen"):L.dedicatedBackup()?
                TEXT("Nur Geräte am Notstromanschluss · 3.500 W im Spiel"):TEXT("Spielmodell · separater Ersatzstromkreis"),16,L.running?Soft:Gold,461);
            Label(886,477,!L.called && L.repairMinutes>0.?TEXT("Simulation · Netz nach 6 h, Service in max. 90 min."):
                TEXT("Simulation · Service in max. 90 min."),16,Soft,461);
            if(B.storage()>0.) Button(885,519,460,55,!L.backup?TEXT("B    Notstrom simulieren"):L.dedicatedBackup()?
                TEXT("Notstrom ausschalten  ·  B"):TEXT("B    Notstrom aktiv"),L.backup);
        }
        else if(Offline)
        {
            Label(886,302,Api?TEXT("Zu viele Anfragen an die Schnittstelle."):Wifi?TEXT("Keine Funkverbindung zum Router."):TEXT("Die App zeigt keine neuen Daten."),20,Snow,456);
            Label(886,341,TEXT("Die lokale Simulation läuft unabhängig davon."),18,Mint,456);
            Label(886,369,TEXT("Strom und Ertrag bleiben links sichtbar."),18,Soft,456);
            Button(signalCheck.x,signalCheck.y,signalCheck.w,signalCheck.h,
                Api?TEXT("D    Abfragen prüfen"):Wifi?TEXT("D    WLAN prüfen"):TEXT("D    Verbindung prüfen"),!L.diagnosed);
            if(L.diagnosed)
            {
                Label(886,478,Api?TEXT("HTTP 429 · Abrufintervall zu kurz"):Wifi?TEXT("Schwaches Signal am Gerät"):TEXT("WLAN erreichbar · App-Sitzung getrennt"),19,Mint,456);
                Label(886,513,Api?TEXT("Seltener abrufen und Daten neu laden."):Wifi?TEXT("Empfang verbessern und neu verbinden."):TEXT("Sitzung erneuern und Ansicht aktualisieren."),18,Snow,456);
            }
            else Label(886,481,TEXT("Diagnose oder direkte Wiederherstellung."),18,Soft,456);
            Label(886,555,TEXT("Simulierter Fall · keine reale Geräteverbindung"),16,Soft,456);
        }
        else if(L.faulted)
        {
            const bool Shade=L.fault==solar::Fault::Shade;
            Label(886,314,Shade?FString::Printf(TEXT("Laub verschattet Modul %d."),L.affected+1):
                FString(TEXT("Die Anlage drosselt die Leistung.")),21,Snow,456);
            Label(886,358,Shade?TEXT("Mit T die Modulleistungen vergleichen."):TEXT("Der simulierte Service prüft die Kühlung."),18,Soft,456);
            if(Shade) Label(886,476,TEXT("Nicht aufs Dach steigen oder Stecker lösen."),18,Soft,456);
            if(!L.running) Label(886,416,TEXT("Pause · Mit K die Zeit fortsetzen"),18,Mint,456);
        }
        else
        {
            Label(886,311,FString::Printf(TEXT("%d %s      /      %d %s behoben"),
                L.incidents,L.incidents==1?TEXT("Ereignis"):TEXT("Ereignisse"),
                L.repaired,L.repaired==1?TEXT("Störung"):TEXT("Störungen")),20,Mint,456);
            if(L.snow)
            {
                Label(886,364,TEXT("Dünne Schneeschicht   ·   bis zu 15 % weniger"),19,Snow,456);
                Label(886,407,FString::Printf(TEXT("Derzeit %.1f %% weniger als ohne Schnee"),L.snowLoss()*100.).Replace(TEXT("."),TEXT(",")),20,Mint,456);
                Box(886,450,453,9,Sub);
                Box(886,450,float(453.*L.snowCover()),9,Snow);
                Label(886,487,White(L.meltHours,TEXT("h bis zur Schneeschmelze")),19,Soft,453);
            }
            else if(L.hail || L.lastHailDay>L.lastSnowDay)
            {
                Label(886,369,L.hail?TEXT("Kurzer Hagelschauer"):TEXT("Letzter Hagelschauer"),20,Snow,456);
                Label(886,410,TEXT("Bei diesem Schauer keine Schäden."),20,Mint,456);
                Label(886,455,TEXT("Keine Leistungseinbuße im Szenario."),18,Soft,456);
            }
            else if(L.lastSnowDay>=0)
            {
                Label(886,367,TEXT("Schnee geschmolzen"),22,Mint,456);
                Label(886,408,TEXT("Wieder normale Leistung für diese Tageszeit."),19,Snow,456);
            }
            else
            {
                Label(886,365,TEXT("Keine offene Meldung."),20,Snow,458);
                Label(886,409,L.autoEvents?TEXT("Störungen im Spiel alle 2 bis 4 Monate."):TEXT("Automatische Ereignisse sind aus."),18,Soft,458);
            }
            if(L.lastSnowDay>=0 && L.lastSnowDay>L.lastHailDay)
            {
                Label(886,532,TEXT("Minderertrag durch Schnee"),18,Soft,275);
                Label(1167,530,White(L.snowWh,TEXT("Wh")),20,Mint,175);
            }
            if(!L.incident())
            {
                Label(886,580,TEXT("Störung im Spiel auslösen"),17,Soft,456);
                const TCHAR* Trials[]={TEXT("WLAN"),TEXT("App"),TEXT("API"),TEXT("Stromnetz"),TEXT("Reinigung")};
                for(int I=0;I<5;++I)
                {
                    const auto R=trialFault(I);
                    Chip(R.x,R.y,R.w,R.h,Trials[I],false,false);
                }
            }
        }
        if(L.pendingConnection() && !Offline)
            Label(886,666,FString(TEXT("Weiterhin offen   ·   "))+LinkStatus,16,Mint,456);
        if(L.faulted) Button(serviceAction.x,serviceAction.y,serviceAction.w,serviceAction.h,
            L.called?TEXT("Auftrag bestätigt"):L.outage()?TEXT("E    Techniker anfordern"):Wifi?TEXT("E    WLAN neu verbinden"):
            Api?TEXT("E    Abrufe drosseln und neu laden"):Offline?TEXT("E    App neu verbinden"):
            L.fault==solar::Fault::Shade?TEXT("E    Reinigung beauftragen"):TEXT("E    Service prüfen lassen"),!L.called);
    }
    if(Page==10) InvestmentPanel(Pawn);
    if(Page==5) GaragePanel(L);
    if(Page==4) { ModulePanel(Pawn); if(Pawn.TigoConfirm) return; }
    auto Control=[&](solarfront::Rect R,const FString& Title,bool Selected=false,bool Main=false)
    { Chip(R.x,R.y,R.w,R.h,Title,Main,Selected); };
    const auto Tray=[&](float X,float Y,float W,float H)
    {
        Round(X,Y+3,W,H+2,26,rgb(0x1e3c5a,.10f));
        Round(X,Y,W,H,24,Ink);
    };
    Tray(29,717,694,69);
    const TCHAR* MenuText[]={TEXT("Haus"),TEXT("Geräte"),TEXT("Service  ·  M"),TEXT("Umgebung")};
    for(int I=0;I<4;++I) Control(liveTab(I),MenuText[I],I<3 && I+1==Page);
    if(L.incident() && Page!=3) Round(liveTab(2).x+liveTab(2).w-17,liveTab(2).y+3,12,12,6,Gold);
    Control(moduleLive,TEXT("Module  ·  T"),Page==4);
    Tray(729,717,258,69);
    Control(pauseLive,L.running?TEXT("Pause"):TEXT("Start"),false,true);
    Round(slowerLive.x,slowerLive.y,slowerLive.w,slowerLive.h,14,Sub);
    Hover(slowerLive.x,slowerLive.y,slowerLive.w,slowerLive.h,14);
    Arrow(slowerLive.center(),slowerLive.mid(),7,Snow,true);
    const double SelectedRate=L.speeds[L.rate];
    Round(rateLive.x,rateLive.y,rateLive.w,rateLive.h,16,Sub);
    Hover(rateLive.x,rateLive.y,rateLive.w,rateLive.h,16);
    const bool Measuring=L.running && SelectedRate>=360000.;
    Typeface(rateLive.center()-7,rateLive.y+(Measuring?4.f:14.f),FString::Printf(TEXT("%.0f×"),SelectedRate),
             Measuring?19.f:21.f,Snow,rateLive.w-28,true,1);
    Arrow(rateLive.x+rateLive.w-13,rateLive.mid(),6,Snow);
    if(Measuring) Label(rateLive.center()-7,rateLive.y+28,FString::Printf(TEXT("Aktuell %.0f×"),L.effectiveSpeed()),
                        15,Mint,rateLive.w-24,true);
    if(Page==0 && (!L.faulted || Offline)) Control(upgradeLive,TEXT("Optimieren  ·  B"),false,true);
    if(Page==0 || Page==5) Control(Page==5?garageBack:garageLive,Page==5?TEXT("Zurück  ·  G"):TEXT("E-Auto  ·  G"),Page==5);
    // The system test puts the variants side by side over a year. Its own
    // tile in the brand colour, two lines and a mark of three bars, so it
    // reads as the place to compare and not as one more grey pill.
    {
        const auto R=labLive;
        const float Corner=24.f;
        if(!labVisited)
        {
            const float Time=GetWorld()?float(GetWorld()->GetTimeSeconds()):0.f;
            const float Wave=.5f+.5f*FMath::Sin(Time*2.1f),Out=1.5f+3.5f*Wave;
            Round(R.x-Out,R.y-Out,R.w+2*Out,R.h+2*Out,Corner+Out,FLinearColor(Gold.R,Gold.G,Gold.B,.34f-.22f*Wave));
        }
        Round(R.x,R.y+3,R.w,R.h+2,Corner+2,rgb(0x1e3c5a,.14f));
        Round(R.x,R.y,R.w,R.h,Corner,Gold);
        Hover(R.x,R.y,R.w,R.h,Corner);
        const float Mark=40.f,MarkX=R.x+13.f,MarkY=R.y+(R.h-Mark)*.5f;
        Round(MarkX,MarkY,Mark,Mark,Mark*.5f,rgb(0xffffff));
        const float Bars[]={.50f,.86f,.66f};
        for(int I=0;I<3;++I)
        {
            const float Tall=21.f*Bars[I];
            Round(MarkX+9.5f+I*8.f,MarkY+30.5f-Tall,5.f,Tall,1.6f,I==1?Mint:rgb(0x16242e,.70f));
        }
        const float TextX=MarkX+Mark+10.f,Room=R.x+R.w-TextX-12.f;
        Typeface(TextX,R.y+10.f,TEXT("Testen & vergleichen"),19.5f,OnFill,Room,false,1);
        const float Cap=19.f,CapX=R.x+R.w-12.f-Cap,CapY=R.y+38.f;
        DrawFace(TextX,R.y+40.f,Local(TEXT("Varianten"))+TEXT("  A · B · C"),14.f,rgb(0x04121c,.82f),CapX-TextX-8.f,false,0);
        Round(CapX,CapY,Cap,Cap,5.f,rgb(0x04121c,.62f));
        Round(CapX+1.3f,CapY+1.3f,Cap-2.6f,Cap-2.6f,3.7f,Gold);
        DrawFace(CapX+Cap*.5f,CapY+3.f,TEXT("L"),12.5f,OnFill,Cap-4.f,true,1);
    }
    Control(leaveLive,Page?TEXT("Zur Anlage"):TEXT("Speichern / Laden"));
}
