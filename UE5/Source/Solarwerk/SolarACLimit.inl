// Modal editor for a single comparison column. No career/installation state is written.
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

namespace solaracui
{
using solarfront::Rect;
constexpr Rect down{406,268,62,54},up{972,268,62,54};
constexpr Rect low{476,345,168,41},base{651,345,137,41},maximum{795,345,152,41};
constexpr Rect cancel{406,548,216,54},accept{638,548,396,54};
static FString ModelName(const solar::TestBench& Test,int Col)
{
    if(const auto* M=Test.setup(Col).labModel()) return UTF8_TO_TCHAR(M->name);
    if(Test.setup(Col).solarbankMaxACStore()) return solarui::DeviceName(Test.setup(Col))+TEXT(" + Solarbank Max AC");
    return solarui::DeviceName(Test.setup(Col));
}
static FString Watts(int Value) { return FString::FromInt(Value)+TEXT(" W"); }
}

void ASolarPawn::OpenACLimit(int Col)
{
    if(TestBench.upgradeView() || TestBench.acMaximum(Col)<solar::TestBench::acMinimum) return;
    TestBench.cancelAC();
    ACLane=Col;
    ACStage=0;
    ACDraft=int(TestBench.setup(Col).acLimitW());
    ACReceipt.Reset();
}

void ASolarPawn::ACLimitInput(APlayerController* PC)
{
    using namespace solaracui;
    const auto Press=[&](FKey Key){ return PC->WasInputKeyJustPressed(Key); };
    float X=0,Y=0;
    const bool PointerValid=solarrun::Pointer(PC,X,Y);
    const bool Click=Press(EKeys::LeftMouseButton) && PointerValid;
    const auto On=[&](solarfront::Rect R){ return Click && R.hit(X,Y); };
    const auto Dismiss=[&]() { TestBench.cancelAC(); ACLane=-1; ACStage=0; LabJumped=true; };
    if(Press(EKeys::Escape) || Press(EKeys::BackSpace) || On(cancel)) { Dismiss(); return; }
    const int MaxW=TestBench.acMaximum(ACLane);
    if(ACStage==0)
    {
        const int Dec=PointerValid && down.hit(X,Y)?RepeatStep(PC,-6300-ACLane,3):0;
        const int Inc=PointerValid && up.hit(X,Y)?RepeatStep(PC,6300+ACLane,3):0;
        if(Dec || Press(EKeys::Left)) ACDraft=FMath::Max(solar::TestBench::acMinimum,((ACDraft-1)/100-FMath::Max(0,Dec-1))*100);
        else if(Inc || Press(EKeys::Right)) ACDraft=FMath::Min(MaxW,(ACDraft/100+FMath::Max(1,Inc))*100);
        else if(On(low)) ACDraft=FMath::Min(400,MaxW);
        else if(On(base)) ACDraft=FMath::Min(800,MaxW);
        else if(On(maximum)) ACDraft=MaxW;
        else if(On(accept) || Press(EKeys::Enter))
        {
            if(ACDraft==TestBench.setup(ACLane).acLimitW()) { Dismiss(); return; }
            if(!TestBench.requestAC(ACLane,ACDraft)) return;
            if(TestBench.pendingAC()) ACStage=1;
            else { LabDirty=7; Dismiss(); }
        }
        return;
    }
    if(!On(accept) && !Press(EKeys::Enter)) return;
    if(ACStage==2) { Dismiss(); return; }
    if(TestBench.pendingColumn()!=ACLane || TestBench.pendingAC()!=ACDraft || ACDraft>MaxW ||
       TestBench.upgradeView()) { Dismiss(); return; }
    // A failed save must leave the simulation unchanged, with the option to retry.
    const FDateTime Now=FDateTime::Now();
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Berichte");
    const FString Leaf=FString::Printf(TEXT("AC-%c-%lld.txt"),'A'+ACLane,static_cast<long long>(Now.GetTicks()));
    const FString Note=FString::Printf(
        TEXT("MINI POWER   |   SPIELSIMULATION   |   KEIN ECHTER NACHWEIS\n")
        TEXT("Anlagentest %c   |   %s\n\nGerät: %s\nModule: %d (%d Wp)\nZusatzakkus: %d\n")
        TEXT("AC-Limit vorher: %d W\nFreigabe im Spiel: %d W (max. %d W)\n\n")
        TEXT("Unterzeichnet von: Elektrofachkraft (Spielfigur)\n")
        TEXT("Nur für diese Konfiguration im laufenden Vergleich.\n")
        TEXT("Keine reale Unterschrift. Ersetzt weder Fachinstallation noch Anmeldung.\n"),
        'A'+ACLane,*Now.ToString(),*ModelName(TestBench,ACLane),TestBench.panels(),TestBench.watts(),
        TestBench.columns[ACLane].extraPacks,int(TestBench.setup(ACLane).acLimitW()),ACDraft,MaxW);
    if(!IFileManager::Get().MakeDirectory(*Folder,true) ||
       !FFileHelper::SaveStringToFile(Note,*(Folder/Leaf),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
    { ACStage=3; return; }
    if(!TestBench.signAC(ACLane,ACDraft)) { Dismiss(); return; }
    ACReceipt=TEXT("Saved/Berichte/")+Leaf;
    ACStage=2;
    LabDirty=7;
}

void ASolarHUD::ACLimitPanel(const ASolarPawn& PlayerView)
{
    using namespace solarui;
    using namespace solaracui;
    const auto& Test=PlayerView.TestBench;
    const int Col=PlayerView.ACLane,Stage=PlayerView.ACStage,Value=PlayerView.ACDraft,MaxW=Test.acMaximum(Col);
    const bool Elevated=Value>solar::TestBench::acStandard,Done=Stage==2;
    const auto& TrialBuild=Test.setup(Col);
    const auto* TrialModel=TrialBuild.labModel();
    const bool HoymilesApproval=TrialBuild.hiBatteryX() || TrialBuild.hiBatteryAC() ||
        (TrialModel && (std::string_view(TrialModel->key)=="hb1920ac" || std::string_view(TrialModel->key)=="msa2"));
    const TCHAR* ApprovalNote=HoymilesApproval?TEXT("Über 800 W nur mit Festanschluss und Freigabe von Hoymiles."):
        TrialBuild.singleE2700()?TEXT("1200 W nur für die Reihe A17C53Z1-20 mit Freigabe."):nullptr;
    const auto Amber=rgb(0xffcb78);
    const auto Key=[&](solarfront::Rect R,const FString& Title,bool Active=false)
    {
        Round(R.x,R.y,R.w,R.h,10,Active?Gold:Sub);
        Hover(R.x,R.y,R.w,R.h);
        Typeface(R.center(),R.mid()-11,Title,20,Active?OnAccent:Snow,R.w-18,true,1);
    };
    Box(0,0,1440,810,rgb(0x020e19,.81f));
    Round(371,150,698,488,20,Panel);
    Label(406,175,FString::Printf(TEXT("ANLAGENTEST   /   %c     ·     %s"),'A'+Col,*ModelName(Test,Col)),18,Mint,624);
    Typeface(406,207,Stage?TEXT("Freigabe der Elektrofachkraft"):TEXT("AC-Leistung am Hausnetz"),30,Snow,620,false,1);
    if(Stage==0)
    {
        Key(down,TEXT("−")); Key(up,TEXT("+"));
        Typeface(720,267,Watts(Value),43,Snow,460,true,1);
        Label(720,315,FString(TEXT("100 W   –   "))+Watts(MaxW),18,Soft,396,true);
        Key(low,Watts(FMath::Min(400,MaxW)),Value==400);
        Key(base,Watts(FMath::Min(800,MaxW)),Value==FMath::Min(800,MaxW));
        Key(maximum,TEXT("Maximum"),Value==MaxW && MaxW>800);
        Label(406,408,Elevated?TEXT("Über 800 W   ·   Unterschrift erforderlich"):TEXT("Gilt nur für diese Variante im Vergleich."),22,Elevated?Amber:Mint,626);
        Label(406,441,Elevated?TEXT("Die Elektrofachkraft muss die Änderung im Spiel freigeben."):
            TEXT("Die ursprüngliche Anlage bleibt unverändert."),19,Snow,624);
        if(Test.setup(Col).solarbankMaxACStore())
            Label(406,478,TEXT("Max AC   ·   Über 800 W nur am separaten Stromkreis."),18,Soft,624);
        else if(ApprovalNote)
            Label(406,478,ApprovalNote,18,Soft,624);
        else if(Test.setup(Col).unit==16 && !Test.setup(Col).labModel())
            Label(406,478,TEXT("Spielregel   ·   3.000 W nur mit mindestens einem Zusatzakku."),18,Soft,624);
        else if(Test.signedAC(Col)) Label(406,478,TEXT("Für diese Variante liegt eine Spielfreigabe vor."),18,Soft,624);
    }
    else
    {
        Round(405,260,630,131,12,Ink);
        Label(426,277,FString::Printf(TEXT("%d Module   ·   %d Wp   ·   %d Zusatzakkus"),Test.panels(),Test.watts(),Test.columns[Col].extraPacks),19,Soft,580);
        Typeface(426,310,FString(TEXT("AC   "))+Watts(Value),29,Snow,208,false,1);
        Label(426,353,Done?TEXT("Unterzeichnet   ·   Elektrofachkraft (Spielfigur)"):TEXT("Unterschrift der Elektrofachkraft ausstehend"),19,Done?Mint:Amber,585);
        Label(406,405,Done?*PlayerView.ACReceipt:Stage==3?TEXT("Datei nicht gespeichert. Keine Freigabe."):
            TEXT("Bis zur Unterschrift bleibt das bisherige Limit aktiv."),19,Done?Mint:Amber,625);
        Label(406,446,TEXT("Nur Simulation. Kein Nachweis für eine echte Installation."),20,Snow,625);
        Label(406,478,ApprovalNote?ApprovalNote:
            TEXT("Fachinstallation und Anmeldung sind separat zu klären."),18,Soft,625);
    }
    Key(cancel,Done?TEXT("Zurück"):TEXT("Abbrechen    Esc"));
    Key(accept,Done?TEXT("Fertig"):Stage==3?TEXT("Erneut versuchen"):Stage==1?
        TEXT("Im Spiel unterzeichnen lassen"):Value==Test.setup(Col).acLimitW()?TEXT("Schließen"):
        Elevated?TEXT("Freigabe anfordern"):TEXT("Übernehmen"),true);
}
