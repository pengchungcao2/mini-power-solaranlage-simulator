#include "SolarRoomUI.h"
#include "SolarLabControls.h"
#include "SolarOfferControls.inl"
#include "SolarUpgradeWays.inl"

namespace solarreturns { bool HouseholdForecastReady(const ASolarPawn& Pawn); }

// Use the actual hit boxes and the current frame's dock transform. A click
// on a highlighted control goes to its regular handler exactly once.
solarintro::Path ASolarPawn::GuideTargets(const solarfront::DockPlan& Dock) const
{
    namespace R=solarfront;
    namespace A=solaradvice;
    using Topic=solarintro::Page;
    solarintro::Path Route;
    const auto add=[&](auto Cell,int Text,bool Interactive=true)
    {
        solarintro::Area Box{Cell.x,Cell.y,Cell.w,Cell.h};
        if(const int D=Dock.find(Box.center(),Box.mid());D>=0)
        {
            Dock.place(D,Box.x,Box.y);
            Box.w*=Dock.scale; Box.h*=Dock.scale;
        }
        check(Route.count<int(UE_ARRAY_COUNT(Route.stops)));
        Route.stops[Route.count++]={Box,Text,Interactive};
    };
    const auto& B=Session.cfg;
    switch(FirstGuide.page)
    {
        case Topic::Location:
            add(R::city,101);
            if(!CareerMode)
            {
                add(R::heading,102); add(R::place,114);
                if(B.tiltAdjustable(B.site)) add(R::locationTilt(B.canTrimGarden()),115);
            }
            break;
        case Topic::Furniture:
        {
            const auto FirstRow=solarintro::Path::furnitureItem(solar::houseui::object(0,Session.houseEdit.tools.furniture));
            add(solar::houseui::catalogue,1); add(FirstRow.target,FirstRow.text,FirstRow.actionable);
            add(solar::houseui::electric,3); break;
        }
        case Topic::Search: add(A::guided,117); add(A::manual,118); break;
        case Topic::Usage:
            if(!A::ui.useCsv) { add(A::known,1); add(A::estimate,2); }
            add(A::file,3); break;
        case Topic::Filters:
            add(A::filterBox(2),1); add(A::filterBox(0),111); add(A::filterBox(1),112);
            if(A::ui.pending && A::ui.pending->result.pickCount) add(A::shortlistRow(0),3);
            break;
        case Topic::Live:
            add(R::upgradeLive,106); add(R::labLive,107); add(R::liveTab(0),103); add(R::liveTab(1),104);
            add(R::moduleLive,105); add(R::liveTab(3),116); add(R::investmentLive,108);
            add(solarphone::launch,109); add(R::pauseLive,1); add(R::reportLive(!LatestReport.IsEmpty()),110,false);
            break;
        case Topic::Upgrade:
            if(UpgradeGuide)
            {
                namespace W=solarupgrade::ways;
                if(W::state(Session,W::MovePanel).open) add(W::card(W::MovePanel),1);
                if(W::state(Session,W::Storage).open) add(W::card(W::Storage),4);
                add(W::summary,2,false);
            }
            else {add(solarupgrade::catalog::tab(0),1);add(solarupgrade::catalog::tab(1),4);}
            break;
        case Topic::Compare:
            if(!TestBench.upgradeView() && LabList.size>1) add(solartestui::control(1,+1,0),1);
            add(solartestui::period(3),5);
            if(solarintro::Guide::oneYear(TestBench.days,TestBench.intervals())) add(solartestui::finish,6);
            add(solartestui::stats,2);
            add(solartestui::traceOpen(TestBench.upgradeView(),TestBench.demo),121);
            add(solartestui::leave,4); break;
        case Topic::Shade:
            add(R::envAdd(0),1); add(R::envAdd(2),2);
            add(R::Rect{42,56,945,30},119,false); break;
        case Topic::Panel:
            add(R::tigoRow(0,B.count-(TigoPanel/20)*20<=10),1);
            add(R::Rect{985,204,396,158},2,false); break;
        case Topic::Appliances:
            if(AppView==1)
            {
                if(Life.items()<solar::roomObjects) add(solarhome::add,103);
                add(R::liveTab(1),104);
            }
            else if(Life.installed>0)
            {
                add(solarhome::entry(0),1); add(solarhome::step(0,0,1),2,false);
            }
            else add(R::liveTab(0),103);
            break;
        case Topic::Equipment:
            add(R::panel,1); add(R::device,2);
            if(B.rearApplicable()) add(R::equipmentRear,3);
            break;
        case Topic::Layout: add(R::tool(0),1); add(R::tool(1),2); add(R::tool(2),3); break;
        case Topic::Phone:
            add(solarphone::nav(0),1);
            if(B.totalStorage()>0.) { add(solarphone::nav(1),2); add(solarphone::nav(0),3); }
            break;
        case Topic::Savings:
            if(!solarreturns::HouseholdForecastReady(*this)) break;
            add(R::Rect{739,300,616,35},1,false);add(R::Rect{739,336,616,39},2,false);
            add(R::Rect{739,374,616,180},3,false); break;
        case Topic::Car:
            add(R::Rect{1038,514,356,55},1,false);
            add(R::Rect{1038,225,356,79},2,false); break;
        case Topic::Service:
            add(R::Rect{885,246,460,210},1,false);
            if(!Life.incident()) add(R::trialFault(4),2,false);
            break;
        case Topic::Tariff: add(solarcontractui::field(0),1); add(solarcontractui::field(1),2);
            add(solarcontractui::field(2),3); break;
        case Topic::StartLive: add(R::simulate,1); break;
        default: break;
    }
    return Route;
}

// Only offer tips at stable decision points. Never interrupt a delivery,
// installation, fault, active drag, or a more specific modal.
solarintro::Page ASolarPawn::FirstTopic() const
{
    using Topic=solarintro::Page;
    using Advice=solaradvice::Screen;
    const auto& G=Session;
    if(SettingsOpen && solar::contract::editor.visible) return Topic::Tariff;
    if(Paused || MaterialsOpen || SettingsOpen || RadioList || CityChoice>=0 || StartTime.open ||
       NextJobPrompt || G.crewLeft>0. || ArrayReveal>0. || G.acView() ||
       G.meterPending() || G.cablePending() || G.delivering() || UpgradeComparing || ReportWrite)
        return Topic::None;
    if(AppView==8)
        return !TestBench.noMatch() && ACLane<0 && LabTrace<0 && !LabLoads.open() && !LabPicker.open() && !LabMeter.Visible?
            Topic::Compare:Topic::None;
    if(AppView==9) return Topic::None;
    if(G.editing) return !G.houseEdit.tools.outlet.active && !PlanHelp && !G.cfg.park()?Topic::Layout:Topic::None;
    if(G.step==solar::Step::Select)
    {
        if(G.houseEdit.active) return G.houseEdit.page==3?Topic::Furniture:Topic::None;
        if(Front==Page::Location) return Topic::Location;
        if(Front==Page::Equipment && !solarwidth::active)
        {
            const auto& A=solaradvice::ui;
            if(A.view==Advice::Mode) return Topic::Search;
            if(A.view==Advice::Usage) return Topic::Usage;
            if(A.view==Advice::Results && A.overview && A.pending && !A.mathPage) return Topic::Filters;
            if(A.view==Advice::Off && !G.cfg.park()) return Topic::Equipment;
        }
        return Topic::None;
    }
    if(!Life.active)
        return solarintro::Guide::scoreTopic(G.freePlay,CareerMode,G.cfg.park(),
            AppView==0 && G.finished() && G.phone && ReviewPage==Report::Score &&
            !G.review.compare && !ShadeResult.visible);
    if(Life.faulted || G.upgrade.phase!=solar::UpgradePhase::Idle ||
       AuxiliaryOpen || UpgradeConfirm || TigoConfirm || LabTrace>=0) return Topic::None;
    switch(AppView)
    {
        case 0: return Topic::Live;
        case 1: case 2: return Topic::Appliances;
        case 3: return Topic::Service;
        case 4: return Topic::Panel;
        case 5: return Topic::Car;
        case 10: return Topic::Savings;
        case solarphone::liveView: return Topic::Phone;
        case 6: if(!UpgradePlan) return Topic::Upgrade; break;
        case 7: return Topic::Shade;
    }
    return Topic::None;
}

bool ASolarPawn::FirstInput(APlayerController* PC)
{
    using Topic=solarintro::Page;
    auto& Intro=FirstGuide;
    const auto press=[&](FKey Key){ return PC->WasInputKeyJustPressed(Key); };
    static float PreviousX=0.f,PreviousY=0.f;
    if(!Intro.open())
    {
        if(Intro.saved.mode!=solarintro::Mode::Guided || SettingsGuard ||
           PC->IsInputKeyDown(EKeys::LeftMouseButton) || PC->IsInputKeyDown(EKeys::RightMouseButton)) return false;
        const auto TopicNow=FirstTopic();
        // Let the annual worker finish before pointing at the figures.
        // Leave the page and the normal loading message usable throughout.
        if(TopicNow==Topic::Savings && !(Intro.saved.seen & solarintro::Guide::bit(TopicNow)) &&
           !solarreturns::HouseholdForecastReady(*this)) return false;
        if(!Intro.show(TopicNow)) return false;
        solarrun::Pointer(PC,PreviousX,PreviousY);
        SettingsGuard=true;
    }
    if(!PC->bShowMouseCursor)
    {
        EditorCursor=PC->bShowMouseCursor=true;
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);
        PC->SetInputMode(Mode);
    }
    if(SettingsGuard)
    {
        SettingsGuard=PC->IsInputKeyDown(EKeys::LeftMouseButton) || PC->IsInputKeyDown(EKeys::Enter) ||
            PC->IsInputKeyDown(EKeys::SpaceBar) || PC->IsInputKeyDown(EKeys::Escape);
        return true;
    }
    float X=0.f,Y=0.f;
    const bool HasPointer=solarrun::Pointer(PC,X,Y);
    const bool Click=press(EKeys::LeftMouseButton) && HasPointer;
    const auto hit=[&](const solarfront::Rect& R){ return Click && R.hit(X,Y); };
    const bool Language=Intro.page==Topic::Welcome && hit(solarintro::languages);
    const bool Info=press(EKeys::F2);
    if(!SettingsOpen && (Info || Language || press(EKeys::F10) ||
       (Intro.page==Topic::Welcome && (hit(solarintro::prefs) ||
        (Session.step==solar::Step::Select && Front==Page::Home && hit(solarfront::homeGraphics()))))))
    {
        SettingsOpen=true;
        SettingsCursor=true;
        SettingsRow=0;
        SettingsDrag=-1;
        SettingsGuard=true;
        InfoOpen=InfoDirect=Info;
        LanguageOpen=LanguageDirect=Language;
        LanguageFocus=Settings.language;
        return true;
    }
    const bool Accept=press(EKeys::Enter) || press(EKeys::SpaceBar);
    const bool Escape=press(EKeys::Escape);
    const auto persist=[&]()
    {
        SettingsGuard=true;
        if(!SavePreferences())
        {
            Notice=TEXT("Einstellungen nur für diese Sitzung aktiv.");
            NoticeTime=3.5f;
        }
    };
    if(!Intro.tour())
    {
        using Path=solarintro::Path;
        const auto Route=GuideTargets(solarfront::dockPlan);
        if(!Route.count) { Intro.page=Topic::None; return false; }
        Intro.point=FMath::Clamp(Intro.point,0,Route.count-1);
        const auto Card=Route.sheet(Intro.point);
        const auto clicked=[&](solarintro::Area Area){ return Click && Area.hit(X,Y); };
        const bool Mute=clicked(Path::mute(Card));
        // Let the player try a comparison without losing the next tip.
        // The comparison keys only change a trial, never the running home.
        if(Intro.page==Topic::Compare)
        {
            const bool ChooseYear=(Click && !Card.hit(X,Y) && solartestui::period(3).hit(X,Y)) ||
                (press(EKeys::Four) && !PC->IsInputKeyDown(EKeys::LeftShift) && !PC->IsInputKeyDown(EKeys::RightShift));
            const bool FinishYear=press(EKeys::End) || (Click && !Card.hit(X,Y) && solartestui::finish.hit(X,Y));
            if(!TestBench.upgradeView() && (ChooseYear || FinishYear))
            {
                PreviousX=X; PreviousY=Y;
                return !Intro.yearStep(LabList.size>1,ChooseYear,
                    solarintro::Guide::oneYear(TestBench.days,TestBench.intervals()));
            }
            const bool Change=press(EKeys::Q) || press(EKeys::E) ||
                (Click && !Card.hit(X,Y) && (solartestui::control(1,-1,0).hit(X,Y) ||
                 solartestui::control(1,1,0).hit(X,Y) || solartestui::control(2,-1,0).hit(X,Y) ||
                 solartestui::control(2,1,0).hit(X,Y)));
            const bool Navigate=press(EKeys::J) || press(EKeys::B) || press(EKeys::L) || press(EKeys::M);
            if(Intro.trialInput(TestBench.upgradeView(),LabList.size>1,Change,Navigate))
            {
                PreviousX=X; PreviousY=Y;
                if(!Intro.open()) { persist(); SettingsGuard=false; }
                return false;
            }
        }
        // Preserve navigation and preview shortcuts, never purchase or export.
        if((Intro.page==Topic::StartLive && (press(EKeys::Enter) || press(EKeys::S))) ||
           (Intro.page==Topic::Upgrade && UpgradeGuide &&
           (press(EKeys::One) || press(EKeys::Two) || press(EKeys::Three) || press(EKeys::Four) ||
            press(EKeys::Five) || press(EKeys::Six) || press(EKeys::Seven) || press(EKeys::Eight))) ||
           (Intro.page==Topic::Live && (press(EKeys::B) || press(EKeys::T) || press(EKeys::H) ||
           press(EKeys::A) || press(EKeys::K) || press(EKeys::M) || press(EKeys::U) ||
           press(EKeys::L) || press(EKeys::G) || press(EKeys::I) || press(EKeys::Tab) || press(EKeys::C))))
        {
            Intro.dismiss();
            persist();
            SettingsGuard=false;
            return false;
        }
        if(Escape || clicked(Path::close(Card)) || Mute)
        {
            Intro.dismiss(Mute);
            persist();
        }
        else if(Accept || press(EKeys::Right) || press(EKeys::Tab) || clicked(Path::next(Card)))
        {
            if(++Intro.point>=Route.count) { Intro.dismiss(); persist(); }
        }
        else if(press(EKeys::Left) || press(EKeys::BackSpace) || clicked(Path::back(Card)))
            Intro.point=FMath::Max(0,Intro.point-1);
        else if(HasPointer && !Card.hit(X,Y))
        {
            const bool Moved=FMath::Abs(PreviousX-X)+FMath::Abs(PreviousY-Y)>2.f;
            PreviousX=X; PreviousY=Y;
            for(int I=0;I<Route.count;++I)
            {
                if(!Route.stops[I].target.hit(X,Y)) continue;
                if(Click && Route.stops[I].actionable)
                {
                    Intro.dismiss();
                    persist();
                    SettingsGuard=false;
                    return false;
                }
                if(Moved || Click) Intro.point=I;
                break;
            }
        }
        return true;
    }
    if(Intro.page==Topic::LibraryTip)
    {
        if(Accept || Escape || press(EKeys::Right) || press(EKeys::BackSpace) || hit(solarintro::forward))
        {
            Intro.next();
            SettingsGuard=true;
        }
        return true;
    }
    if((Intro.page!=Topic::Welcome && hit(solarintro::previous)) || press(EKeys::BackSpace) ||
       (Escape && Intro.replay && Intro.page==Topic::Welcome))
    {
        Intro.back();
        SettingsGuard=true;
    }
    else if(Escape) Intro.page=Topic::Choice;
    else if(Intro.page==Topic::Choice)
    {
        if(press(EKeys::Tab) || press(EKeys::Up) || press(EKeys::Down)) Intro.expertFocus=!Intro.expertFocus;
        if(Accept || hit(solarintro::guided) || hit(solarintro::expert))
        {
            Intro.choose(Click?hit(solarintro::expert):Intro.expertFocus);
            persist();
        }
    }
    else if(Accept || hit(solarintro::forward) || press(EKeys::Right)) Intro.next();
    else if(press(EKeys::Left)) Intro.back();
    return true;
}
