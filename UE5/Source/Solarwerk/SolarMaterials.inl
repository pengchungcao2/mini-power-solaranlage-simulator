#pragma once

namespace solarmaterials
{
using solarfront::Rect;
constexpr Rect viewPDF{323,337,240,50},folder{577,337,246,50},back{901,337,218,50};
#if PLATFORM_WINDOWS && UE_BUILD_DEVELOPMENT && !UE_BUILD_SHIPPING
constexpr Rect website{323,510,200,50},quote{537,510,265,50},email{816,510,303,50};
// A miss returns nullptr. Both the HUD and the saved PDF panel use the
// same fixed destinations. No profile, equipment or file is passed along.
inline const TCHAR* visit(const solarfront::SiteLinks& Links,float X,float Y,bool WithEmail=false)
{
    const TCHAR* URL=Links.website.hit(X,Y)?TEXT("https://miniminipower.com/"):
        Links.quote.hit(X,Y)?TEXT("https://miniminipower.com/pages/angebotsanfrage#solarwerk"):
        WithEmail && email.hit(X,Y)?TEXT("mailto:info@miniminipower.com"):nullptr;
    if(!URL) return nullptr;
    FString Error;
    FPlatformProcess::LaunchURL(URL,nullptr,&Error);
    return Error.IsEmpty()?TEXT(""):TEXT("Öffnen fehlgeschlagen. Bitte die Standardprogramme prüfen.");
}
#endif
inline bool available(const ASolarPawn& P)
{
    const auto& G=P.Session;
    if(P.AppView!=6 || P.UpgradeComparing || P.UpgradeGuide || P.TigoConfirm || G.replacement.active ||
       G.upgrade.phase!=solar::UpgradePhase::Idle || P.UpgradePlan==solarupgrade::placement::screen) return false;
    if(P.UpgradePlan==solarupgrade::catalog::tigo)
    {
        const auto Q=G.tigoQuote(P.Life,P.TigoPanel);
        return Q.ready() || Q.status==solar::TigoStatus::Funds;
    }
    if(P.UpgradeChoice<0 || P.UpgradeChoice>=G.upgradeCount()) return false;
    const auto Offer=G.upgradeOffer(P.UpgradeChoice);
    return !Offer.locked && Offer.valid();
}
}

#if PLATFORM_WINDOWS && UE_BUILD_DEVELOPMENT && !UE_BUILD_SHIPPING
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
const solarfront::SiteLinks* ASolarPawn::VisibleSiteLinks() const
{
    using namespace solarfront;
    const auto& G=Session;
    // A replay can include the buttons for layout validation. External
    // applications are still inaccessible to all automated runs.
    static const bool PreviewSites=FParse::Param(FCommandLine::Get(),TEXT("SolarSitePreview"));
    if((!SiteEnabled() && !PreviewSites) || Paused || SettingsOpen || MaterialsOpen || StartTime.open || RadioList ||
       ArrayReveal>0. || G.houseEdit.active || G.houseEdit.tools.outlet.active || PlanHelp ||
       G.acView() || G.meterPending() || G.cablePending() || AppView==8 || AppView==9) return nullptr;
    if(G.step==solar::Step::Select)
    {
        if(Front!=Page::Home) return nullptr;
        if(!homeLayout.modern) return &homeLinks;
        homeLinksLive.quote=homeLayout.quote;
        return &homeLinksLive;
    }
    if(Life.active) return solarmaterials::available(*this)?&upgradeLinks:nullptr;
    if(!G.paid && G.editing && G.stage==solar::Stage::BuildPlan) return &planLinks;
    if(!G.paid && !G.editing && G.stage==solar::Stage::Order) return &orderLinks;
    if(G.finished() && G.phone && !G.editing && !G.review.compare && !ParkDashboard() &&
       ReviewPage==Report::Score) return &scoreLinks;
    return nullptr;
}

bool ASolarPawn::SiteInput(APlayerController* PC)
{
    if(!SiteEnabled() || !PC->bShowMouseCursor || !PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)) return false;
    const auto* Links=VisibleSiteLinks();
    float X=0.f,Y=0.f;
    if(!Links || !solarrun::Pointer(PC,X,Y)) return false;
    const TCHAR* Status=solarmaterials::visit(*Links,X,Y);
    if(!Status) return false;
    if(*Status) Message(Status);
    return true;
}

#endif
void ASolarPawn::ExportMaterials(int Offer,int Optimizer)
{
    MaterialsOpen=true;
    MaterialsFile.Reset();
    MaterialsStatus.Reset();
    const auto Data=solar::report::materials(Session,Life,Offer,Optimizer,Settings.language);
    if(Data.empty())
    {
        MaterialsStatus=TEXT("Bitte die Auswahl und den Montageplatz prüfen und dann erneut exportieren.");
        return;
    }
    const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Berichte"));
    const auto Path=Root/FDateTime::Now().ToString(TEXT("Materialliste-%Y%m%d-%H%M%S-%s.pdf"));
    auto& Files=IFileManager::Get();
    TArray64<uint8> Bytes;
    Bytes.Append(reinterpret_cast<const uint8*>(Data.data()),int64(Data.size()));
    if(!Files.MakeDirectory(*Root,true) || !FFileHelper::SaveArrayToFile(Bytes,*Path,&Files,FILEWRITE_NoReplaceExisting))
    {
        MaterialsStatus=TEXT("Speichern fehlgeschlagen. Bitte den Ordner Saved/Berichte prüfen.");
        return;
    }
    MaterialsFile=Path;
}
#if PLATFORM_WINDOWS && UE_BUILD_DEVELOPMENT && !UE_BUILD_SHIPPING
#include "SolarProductLinks.inl"
#endif

void ASolarPawn::MaterialsInput(APlayerController* PC)
{
    float X=0.f,Y=0.f;
    const bool Click=PC->WasInputKeyJustPressed(EKeys::LeftMouseButton) && solarrun::Pointer(PC,X,Y);
    if(PC->WasInputKeyJustPressed(EKeys::Escape) || PC->WasInputKeyJustPressed(EKeys::BackSpace) ||
       (Click && solarmaterials::back.hit(X,Y)))
    {
        MaterialsOpen=false;
        return;
    }
    // Replays must never open applications or navigate to external sites.
    if(!Click || Tour || MaterialsFile.IsEmpty()) return;
    if(!IFileManager::Get().FileExists(*MaterialsFile))
    {
        MaterialsFile.Reset();
        MaterialsStatus=TEXT("Die Datei fehlt. Bitte die Liste erneut exportieren.");
        return;
    }
    if(solarmaterials::viewPDF.hit(X,Y))
    {
        MaterialsStatus=FPlatformProcess::LaunchFileInDefaultExternalApplication(*MaterialsFile)?
            TEXT(""):TEXT("Öffnen fehlgeschlagen. Bitte ein PDF-Programm auswählen.");
    }
    else if(solarmaterials::folder.hit(X,Y))
        FPlatformProcess::ExploreFolder(*FPaths::GetPath(MaterialsFile));
#if PLATFORM_WINDOWS && UE_BUILD_DEVELOPMENT && !UE_BUILD_SHIPPING
    else if(SiteEnabled())
    {
        const solarfront::SiteLinks Links{solarmaterials::website,solarmaterials::quote};
        if(const TCHAR* Status=solarmaterials::visit(Links,X,Y,true)) { MaterialsStatus=Status; return; }
        const auto Products=solarmaterials::products::current(*this);
        for(int I=0;I<Products.count;++I)
        {
            if(!Products.button(I).hit(X,Y)) continue;
            FString Error;
            FPlatformProcess::LaunchURL(Products.items[I]->url,nullptr,&Error);
            MaterialsStatus=Error.IsEmpty()?TEXT(""):TEXT("Öffnen fehlgeschlagen. Bitte die Standardprogramme prüfen.");
            return;
        }
    }
#endif
}

void ASolarHUD::MaterialsPanel(const ASolarPawn& P)
{
    using namespace solarui;
    const bool Saved=!P.MaterialsFile.IsEmpty();
    bool Links=false;
#if PLATFORM_WINDOWS && UE_BUILD_DEVELOPMENT && !UE_BUILD_SHIPPING
    Links=Saved && P.SiteEnabled();
#endif
    auto Button=[&](solarfront::Rect R,const TCHAR* Caption,bool Main=false)
    { Chip(R.x,R.y,R.w,R.h,Caption,Main,false); };
    Box(0,0,1440,810,Dim);
    // Dialog in the card language of the art direction.
    Round(285,169,870,Links?485.f:293.f,30,rgb(0x1e3c5a,.14f));
    Round(285,161,870,Links?485.f:293.f,28,rgb(0xffffff));
    DrawFace(323,191,Local(Saved?TEXT("Materialliste gespeichert"):TEXT("Keine Materialliste verfügbar")),36,Snow,796,false,3);
    if(Saved)
    {
        Typeface(323,251,FString(TEXT("Saved/Berichte/"))+FPaths::GetCleanFilename(P.MaterialsFile),20,Mint,796,false,1);
        Label(323,289,TEXT("Alle Preise sind simuliert. Es wurde nichts bestellt oder verschickt."),19,Soft,796);
        Button(solarmaterials::viewPDF,TEXT("PDF öffnen"),true);
        Button(solarmaterials::folder,TEXT("Ordner öffnen"));
    }
    Button(solarmaterials::back,TEXT("Zurück   ·   Esc"));
#if PLATFORM_WINDOWS && UE_BUILD_DEVELOPMENT && !UE_BUILD_SHIPPING
    if(Links)
    {
        Box(323,416,796,1,Edge);
        Label(323,438,TEXT("Mini Power"),21,Snow,796);
        Label(323,472,TEXT("Externe Links öffnen deinen Browser oder dein E-Mail-Programm."),18,Soft,796);
        Button(solarmaterials::website,TEXT("Mini Power ↗"));
        Button(solarmaterials::quote,TEXT("Angebot anfragen ↗"));
        Button(solarmaterials::email,TEXT("E-Mail-Entwurf öffnen"));
        Label(323,578,TEXT("PDF bei Bedarf selbst anhängen. An info@miniminipower.com wird nichts automatisch gesendet."),17,Soft,796);
        const auto Products=solarmaterials::products::current(P);
        if(Products.count)
        {
            Round(285,634,870,Products.count>2?126.f:75.f,26,rgb(0xffffff));
            for(int I=0;I<Products.count;++I)
            {
                const auto R=Products.button(I);
                Round(R.x,R.y,R.w,R.h,FMath::Min(R.h*.36f,16.f),Teal);
                Hover(R.x,R.y,R.w,R.h,FMath::Min(R.h*.36f,16.f));
                DrawFace(R.center(),R.mid()-9.5f,Products.items[I]->title,19,Mint,R.w-18,true,1);
            }
        }
    }
#endif
    if(!P.MaterialsStatus.IsEmpty())
        Label(323,Links?609.f:Saved?409.f:268.f,P.MaterialsStatus,18,Mint,796);
}
