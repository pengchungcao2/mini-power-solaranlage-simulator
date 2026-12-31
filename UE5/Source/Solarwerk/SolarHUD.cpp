#include "SolarRuntime.h"
#include "SolarLocalPicker.h"
#include "SolarAdvisor.h"
#include "SolarOutletPin.h"
#include "SolarWidth.h"
#include "SolarLook.h"
#include "SolarEconomics.h"
#include "SolarReadings.h"
#include "SolarFront.h"
#include "SolarLibraryControls.h"
#include "SolarLibrarySpecs.h"
#include "SolarLibraryStudio.h"
#include "SolarShopStatus.h"
#include "SolarJourney.h"
#include "SolarPVStatus.h"
namespace solarreturns
{
const solar::economics::Report* PlanningYear(const ASolarPawn& Pawn);
const solar::economics::Report* PlanningYear(const ASolarPawn& Pawn,const solar::energy::InputYear*& Loss);
const solar::recommend::PanelYears* PanelComparison(const ASolarPawn& Pawn);
}
#include "SolarRoomUI.h"
#include "SolarExterior.h"
#include "SolarInteriorFinish.h"

#include "RadioMenu.h"
#include "SolarFreightView.h"
#include "SolarMeterIcons.h"
#include "SolarBalconyFlight.h"
#include "SolarBranchText.inl"
#include "SolarBranchReadout.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "GameFramework/PlayerController.h"

namespace solarui
{
const auto& Accent=Gold;
const auto Warn=rgb(0xc9501c);
const FLinearColor HoverWash(0.f,.13f,.26f,.08f);

const TCHAR* const Sites[]={TEXT("Gartenzaun"),TEXT("Balkon"),TEXT("Fassade"),TEXT("Garten"),
                             TEXT("Flachdach"),TEXT("Ziegeldach"),TEXT("Solarpark")};
const TCHAR* const Mounts[]={TEXT("Gartenzaun  /  Haltebänder"),TEXT("KSENG  /  Balkon 55103"),
                             TEXT("LEVER Solar  /  LV-B094"),TEXT("KSENG  /  55102"),
                             TEXT("KSENG  /  55102"),TEXT("KSENG  /  R059  55100"),TEXT("Solarfeld  /  Ausbau")};
const TCHAR* const Medals[]={TEXT("Erster Sonnenstrahl"),TEXT("Balkonprofi"),TEXT("Fassadenprofi"),
                              TEXT("Gartenkraft"),TEXT("Über den Dächern"),TEXT("Dachmeister"),TEXT("Parkleitung")};
const TCHAR* const Modules[]={TEXT("Jolywood JW-HD108N-R2   500 Wp"),TEXT("AIKO A480-MCE54Db   480 Wp"),
                              TEXT("Ulica UL-450M-108BDGN   450 Wp"),TEXT("RENEPV RFMM10NH6-250   250 Wp")};
const TCHAR* const Units[]={TEXT("Hoymiles HMS-800-2WB"),TEXT("HMS-1600-4WB   /   im Spiel 800 W"),
                             TEXT("Anker SOLIX Solarbank 3 E2700 Pro"),TEXT("Zendure SolarFlow 800 Pro 2"),
                             TEXT("Anker SOLIX Solarbank 4 E5000 Pro"),TEXT("Hoymiles HiBattery 4020 X"),
                             TEXT("Hoymiles HiBattery 4020 AC"),TEXT("EcoFlow STREAM Ultra"),
    TEXT("Hoymiles HIT-10L-G3"),TEXT("Hoymiles HIT-12L-G3"),TEXT("Hoymiles HIT-15L-G3"),TEXT("Hoymiles HIT-20L-G3"),
    TEXT("HIT-10L-G3  +  10 kWh"),TEXT("HIT-12L-G3  +  10 kWh"),TEXT("HIT-15L-G3  +  10 kWh"),TEXT("HIT-20L-G3  +  10 kWh"),TEXT("EcoFlow STREAM 5000"),
    TEXT("Hoymiles HMS-2000-4WB"),TEXT("2 × Hoymiles HMS-2000-4WB"),TEXT("HMS-800-2WB + HMS-2000-4WB"),
    TEXT("Huawei SUN2000-15K-MB0"),TEXT("Huawei SUN2000-15K-MB0 + LUNA2000-14-S1"),TEXT("SunEnergyXT 500"),
    TEXT("Zendure SolarFlow 2400 Pro"),TEXT("SunEnergyXT 500 PRO"),TEXT("NEP BDM-600X"),
    TEXT("Huawei MAP0"),TEXT("Huawei MAP0 + LUNA 7-S1"),TEXT("Huawei MAP0 + LUNA 14-S1"),TEXT("Huawei MAP0 + LUNA 21-S1"),
    TEXT("Anker SOLIX Solarbank MAX (AE111)"),TEXT("Hoymiles HMS-400-1T")};
const TCHAR* const Surfaces[]={TEXT("Boden"),TEXT("Balkonboden"),TEXT("Außenwand"),
                                TEXT("Dach"),TEXT("Rückseite des Dachs"),TEXT("Innen · Erdgeschoss"),TEXT("Innen · Obergeschoss"),TEXT("Montagefläche")};
const TCHAR* const Objects[]={TEXT("Laubbaum"),TEXT("Tanne"),TEXT("Nachbarhaus"),
                               TEXT("Schornstein"),TEXT("Dachfenster")};
const TCHAR* const Perks[]={TEXT("Kreuzlinienlaser"),TEXT("Impulsschrauber"),TEXT("Elektrozug"),
                            TEXT("Solarpark"),TEXT("Weitere Marken"),TEXT("Ruhmeshalle")};
const TCHAR* ParcelName(const solar::Build& B,int Index)
{
    const TCHAR* const Names[]={TEXT("Module"),TEXT("Montagesystem"),TEXT("Technik + Smart Meter"),TEXT("Leitungen")};
    return Index==2 && !B.needsMeter()?TEXT("Mikrowechselrichter"):Names[Index];
}
static_assert(UE_ARRAY_COUNT(Units)==solar::deviceCount && UE_ARRAY_COUNT(Modules)==solar::panelCount);
static_assert(UE_ARRAY_COUNT(Perks)==solar::Career::goods);
const TCHAR* const Months[]={TEXT("Jan"),TEXT("Feb"),TEXT("Mär"),TEXT("Apr"),TEXT("Mai"),TEXT("Jun"),
                              TEXT("Jul"),TEXT("Aug"),TEXT("Sep"),TEXT("Okt"),TEXT("Nov"),TEXT("Dez")};
const TCHAR* const Policies[]={TEXT("Eigenverbrauch"),TEXT("Reserve"),TEXT("Direktversorgung")};
const TCHAR* const Faults[]={TEXT("Schatten auf der Modulfläche"),TEXT("Gateway offline"),
                              TEXT("Temperaturwarnung"),TEXT("Schutzabschaltung")};

FString DeviceName(const solar::Build& B,bool WithPack)
{
    if(!B.map0()) return Units[B.unit];
    FString Name=FString::Printf(TEXT("Huawei SUN2000-%dK-MAP0"),B.map0KW());
    if(WithPack && B.map0Modules()) Name+=FString::Printf(TEXT(" + LUNA %d-S1"),B.map0Modules()*7);
    return Name;
}
FString Num(double Value,int Places=1)
{
    if(Places==0) return FString::Printf(TEXT("%.0f"),Value);
    if(Places==5) return FString::Printf(TEXT("%.5f"),Value).Replace(TEXT("."),TEXT(","));
    if(Places==2) return FString::Printf(TEXT("%.2f"),Value).Replace(TEXT("."),TEXT(","));
    return FString::Printf(TEXT("%.1f"),Value).Replace(TEXT("."),TEXT(","));
}
FString Euros(int Cents)
{
    const int A=FMath::Abs(Cents);
    const auto Amount=A>=100000?FString::Printf(TEXT("%d.%03d,%02d €"),A/100000,(A/100)%1000,A%100):
        FString::Printf(TEXT("%d,%02d €"),A/100,A%100);
    return Cents<0?FString(TEXT("−"))+Amount:Amount;
}

FString MeterName(const solar::Build& B)
{
    return UTF8_TO_TCHAR(B.meterName());
}
FString LineName(const solar::PurchaseLine& Part,const solar::Build& B)
{
    using solar::Supply;
    switch(Part.kind)
    {
        case Supply::Panel: return Modules[B.panel];
        case Supply::Mount:
        {
            const auto Name=B.wall()?TEXT("LV-B094 · im Spiel geschätzt"):B.tile()?TEXT("KSENG 55100 · Set"):
                B.balcony()?TEXT("KSENG 55103 · Set"):TEXT("KSENG 55102 · Set");
            return FString::Printf(TEXT("%s à %s"),Name,*Euros(Part.cents/Part.amount));
        }
        case Supply::Strap: return TEXT("Halteband · geschätzt");
        case Supply::Middle: return TEXT("Mittelklemme");
        case Supply::End: return TEXT("Endklemme");
        case Supply::FrameBolt: return TEXT("Rahmenschraube");
        case Supply::Anchor: return TEXT("Wandanker");
        case Supply::Brace: return TEXT("Teleskoparm");
        case Supply::RoofHook: return TEXT("Dachhaken");
        case Supply::Rail: return TEXT("Schienenprofil");
        case Supply::Join: return TEXT("Profilverbinder");
        case Supply::Fixing: return B.ballast()?TEXT("Fußbefestigung"):TEXT("Schienenbefestigung");
        case Supply::ClipSet: return TEXT("Leitungsclipsatz");
        case Supply::Carrier: return TEXT("Ballastträger");
        case Supply::BalconyHook: return TEXT("J-Haken");
        case Supply::ShortRail: return TEXT("Kurzschiene");
        case Supply::Stone: return TEXT("Ballastplatte · geschätzt");
        case Supply::Device: return B.dualHMS()?FString(Units[Part.number]):DeviceName(B);
        case Supply::Dock: return UTF8_TO_TCHAR(solar::interconnects[Part.number].name);
        case Supply::SmartMeter: return MeterName(B);
        case Supply::Inverter: return Units[1];
        case Supply::DC: return FString::Printf(TEXT("NEUT 6 mm² · Rot/Schwarz 2 × %d m"),Part.number);
        case Supply::Connector: return FString::Printf(TEXT("Stäubli MC4-EVO 2 · Paar à %s"),*Euros(Part.cents/Part.amount));
        case Supply::YBranch: return FString::Printf(TEXT("Y-Stecker %d auf 1   ·   Paar (+ und −)"),Part.number);
        case Supply::AC:
        case Supply::BatteryAC:
        {
            const auto Title=Part.kind==Supply::AC?TEXT("AC-Leitung zum Haus"):TEXT("AC-Leitung am Speicher");
            if(Part.byLength()) return FString(Title)+TEXT(" · 1 €/m");
            return FString(Title)+TEXT(" · ")+Num(solar::aclead::metres(Part.number),Part.number==150?1:0)+TEXT(" m");
        }
        default: return TEXT("");
    }
}

const TCHAR* JointName(solar::Hardware Item)
{
    using solar::Hardware;
    switch(Item)
    {
        case Hardware::EndClamp: return TEXT("Endklemme am Außenrahmen");
        case Hardware::MidClamp: return TEXT("Mittelklemme zwischen Modulen");
        case Hardware::TileAdapter: return TEXT("Schiene am Dachhaken");
        case Hardware::FootPlate: return TEXT("Fuß des Ballastträgers");
        case Hardware::Strap: return TEXT("Band an der Randöse");
        case Hardware::BalconyRail: return TEXT("Kurzschiene am Geländer");
        case Hardware::Hook: return TEXT("J-Haken am Handlauf sichern");
        case Hardware::Arm: return TEXT("Arm an Kurzschiene sichern");
        case Hardware::RearFrame: return TEXT("Rahmenflansch von hinten");
        case Hardware::WallFrame: return TEXT("M8 × 20 am Rückrahmen");
        case Hardware::Anchor: return TEXT("Wandanker setzen");
        case Hardware::Telescopic: return TEXT("Teleskoparm");
        default: return TEXT("");
    }
}
const TCHAR* PieceName(solar::Part Type)
{
    using solar::Part;
    switch(Type)
    {
        case Part::RoofHook: return TEXT("Dachhaken einsetzen");
        case Part::Rail: return TEXT("Schienenstück auflegen");
        case Part::Join: return TEXT("Schienenverbinder einsetzen");
        case Part::Carrier: return TEXT("Ballastträger aufstellen");
        case Part::HandrailHook: return TEXT("J-Haken am Rahmen befestigen");
        case Part::ShortRail: return TEXT("Kurzschiene anlegen");
        case Part::Arm: return TEXT("Teleskoparm am Rahmen");
        case Part::Bolt: return TEXT("Halterung sichern");
        case Part::Stone: return TEXT("Ballastblock auflegen");
        case Part::Cable: return TEXT("Kabelstrang anordnen");
        case Part::Clip: return TEXT("Kabelclip schließen");
        default: return TEXT("");
    }
}
FString Time(double Hour)
{
    const int Minutes=int(std::floor(60.*Hour+.001))%1440;
    return FString::Printf(TEXT("%02d:%02d"),Minutes/60,Minutes%60);
}
FString Period(const solar::Review& R)
{
    if(R.start==R.end) return TEXT("24 h");
    return Time(R.start*.25)+TEXT(" – ")+Time(R.end*.25);
}
FString Task(const solar::Game& G)
{
    using solar::Step;
    if(G.placingRoofHook())
    {
        int Hooks=0;
        for(const auto& P:G.rig.pieces)if(P.type==solar::Part::RoofHook)++Hooks;
        if(G.movingHooks>1)
            return FString::Printf(TEXT("%s   %d–%d / %d"),PieceName(solar::Part::RoofHook),
                G.rig.cursor-G.movingHooks+1,G.rig.cursor,Hooks);
        return FString::Printf(TEXT("%s   %d / %d"),PieceName(solar::Part::RoofHook),G.rig.cursor,Hooks);
    }
    if(G.rigging() && !G.detail && G.placement>.1 && G.rig.cursor>0) return PieceName(G.rig.pieces[G.rig.cursor-1].type);
    if(G.wallTravel>0.) return TEXT("Baugruppe zur Wand bewegen");
    if(G.cfg.balcony())
    {
        if(G.step==Step::Assembly)
        {
            const auto& Part=G.rig.active();
            if(Part.type==solar::Part::Cable) return PieceName(Part.type);
            return FString::Printf(TEXT("%s   %d / 2"),PieceName(Part.type),Part.slot+1);
        }
        if(G.step==Step::Receive) return TEXT("Modul zu zweit anheben");
        if(G.step==Step::Carry) return TEXT("Modul über den Handlauf heben");
        if(G.step==Step::Align) return TEXT("Beide J-Haken ausrichten");
        if(G.step==Step::Clamp)
            return FString::Printf(TEXT("%s   %d / 2"),JointName(G.currentJoint().type),G.fastener%2+1);
    }
    if(G.step==Step::Assembly)
        return FString::Printf(TEXT("%s   %d / %d"),G.fetchingStone()?TEXT("Ballastblock aufnehmen"):PieceName(G.rig.active().type),G.rig.progress(false)+1,G.rig.progress(true));
    if(G.fastening())
        return FString::Printf(TEXT("%s   %d / %d"),JointName(G.currentJoint().type),G.fastener+1,G.jointCount());
    switch(G.step)
    {
        case Step::Guard: return TEXT("Schutzpaket am Koffer aktivieren");
        case Step::Ladder: return G.ladderSet?TEXT("Leiter am Dachzugang"):
            G.holdingLadder?TEXT("Leiter zum Stellplatz tragen"):TEXT("Leiter neben dem Koffer nehmen");
        case Step::Climb: return FString::Printf(TEXT("Leiter  /  Sprosse %d von %d"),int(G.rung),G.cfg.rungs());
        case Step::Frame: return G.cfg.wall() ? TEXT("Konsolen am Montagetisch öffnen") : TEXT("Halterung platzieren");
        case Step::Call: return TEXT("Modul am Lastenlift anfordern");
        case Step::Rising: return TEXT("Lastenlift fährt hoch");
        case Step::Receive: return G.cfg.roof()?TEXT("Modul vom Lift übernehmen"):TEXT("Modul am Gestell aufnehmen");
        case Step::Carry: return TEXT("Modul zur Markierung bringen");
        case Step::Align: return TEXT("Modul ausrichten und ablegen");
        case Step::Battery: return TEXT("Speichersockel platzieren");
        case Step::Unit: return G.cfg.dualHMS()?TEXT("Beide Wechselrichter platzieren"):
            G.cfg.storage()>0. ? TEXT("Steuereinheit aufsetzen") : TEXT("Wechselrichter platzieren");
        case Step::Link:
            if(G.cfg.separateRacks() && G.socketLead()>=0)
            {
                const int Lead=G.socketLead();
                return FString::Printf(TEXT("Modul %d   /   Gerät %d   /   PV %d"),
                    Lead+1,G.cfg.stationFor(Lead)+1,G.cfg.inputFor(Lead)+1);
            }
            if(G.cfg.groupedPV() && G.socketLead()>=0)
            {
                const int Lead=G.socketLead();
                const int Port=G.leadPort(Lead);
                const int Ways=G.cfg.branchCount(Port);
                return Ways>1?FString::Printf(TEXT("PV %d   ·   %s (%d auf 1)"),Port+1,
                    G.links<G.cfg.count?TEXT("Y am Modul"):TEXT("Hauptleitung"),Ways):
                    FString::Printf(TEXT("PV %d   ·   Direktanschluss"),Port+1);
            }
            return G.links<G.cfg.count ? FString::Printf(TEXT("Modul %d   /   PV-Eingang %d"),G.lead+1,G.leadPort(G.lead)+1) : FString(TEXT("Am Gerät einstecken"));
        case Step::Check: return TEXT("AC-Anschluss");
        case Step::Monitor: return TEXT("Störung in der App prüfen");
        case Step::Manage: return TEXT("Solarpark verwalten");
        case Step::Finish: return TEXT("Auftrag abgeschlossen");
        default: return TEXT("");
    }
}
}

namespace solarui
{
class TextRun final : public FCanvasTextItem
{
public:
    using FCanvasTextItem::FCanvasTextItem;
    using FCanvasTextItem::GetTextSize;
};
TSharedPtr<const FCompositeFont> TypefaceAt(int Index)
{
    auto Face=[](const TCHAR* File,EFontHinting Hint,bool VerticalArrows=false)
    {
        const FName Regular(TEXT("Regular"));
        auto Font=MakeShared<FCompositeFont>(Regular,FPaths::ProjectContentDir()/File,Hint,EFontLoadingPolicy::LazyLoad);
        // The bundled Manrope and Barlow subsets omit Cyrillic and several
        // Eastern European letters. This engine face includes Ї, Ґ, Ț and Ő.
        Font->FallbackTypeface.Typeface.AppendFont(Regular,FPaths::EngineContentDir()/TEXT("Slate/Fonts/Roboto-Medium.ttf"),
            EFontHinting::AutoLight,EFontLoadingPolicy::LazyLoad);
        auto& Arrows=Font->SubTypefaces.AddDefaulted_GetRef();
        // Manrope already has up/down. Sending those two key hints to
        // the large fallback font blocks the first upgrade screen.
        if(VerticalArrows)
        {
            Arrows.CharacterRanges.Emplace(0x2190);
            Arrows.CharacterRanges.Emplace(0x2192);
            Arrows.CharacterRanges.Emplace(0x2194,0x2200);
        }
        else Arrows.CharacterRanges.Emplace(0x2190,0x2200);
        Arrows.Typeface.AppendFont(Regular,FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansFallback.ttf"),
            EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
        return Font;
    };
    static const TSharedPtr<const FCompositeFont> Fonts[]={
        Face(solarlook::Scene.HudFonts[0],EFontHinting::AutoLight,true),
        Face(solarlook::Scene.HudFonts[1],EFontHinting::AutoLight,true),
        Face(solarlook::Scene.HudFonts[2],EFontHinting::Default),
        // Display face of the art-direction home screen.
        Face(TEXT("Solarwerk/Fonts/PlusJakartaSans-ExtraBold.ttf"),EFontHinting::AutoLight)};
    return Fonts[Index<3?solarlook::Scene.HudFaces[Index]:3];
}

void AddTriangle(TArray<FCanvasUVTri>& List,FVector2D A,FVector2D B,FVector2D C,FLinearColor CA,FLinearColor CB,FLinearColor CC)
{
    auto& T=List.AddDefaulted_GetRef();
    T.V0_Pos=A; T.V1_Pos=B; T.V2_Pos=C;
    T.V0_Color=CA; T.V1_Color=CB; T.V2_Color=CC;
}
void Translucent(UCanvas* Surface,TArray<FCanvasUVTri>&& List)
{
    FCanvasTriangleItem Layer(FCanvasUVTri(),GWhiteTexture);
    Layer.TriangleList=MoveTemp(List);
    Layer.BlendMode=SE_BLEND_Translucent;
    Surface->DrawItem(Layer);
}

// The two diagonal edges get a one-pixel feather. Axis-aligned edges
// stay on the pixel grid, so rows never blur into the adjoining row.
void CutPanel(UCanvas* Surface,FVector2D Origin,FVector2D Span,double Cut,FLinearColor Fill)
{
    const FVector2D A(FMath::RoundToDouble(Origin.X),FMath::RoundToDouble(Origin.Y));
    const FVector2D D(FMath::RoundToDouble(Origin.X+Span.X),FMath::RoundToDouble(Origin.Y+Span.Y));
    const FVector2D B(D.X-Cut,A.Y),C(D.X,A.Y+Cut),E(A.X+Cut,D.Y),F(A.X,D.Y-Cut);
    const double Feather=FMath::Min(1.35,Cut);
    const FVector2D DX(Feather,0.),DY(0.,Feather);
    FLinearColor Clear=Fill;
    Clear.A=0.f;
    TArray<FCanvasUVTri> List;
    List.Reserve(8);
    AddTriangle(List,A,B,D,Fill,Fill,Fill);
    AddTriangle(List,B,C,D,Fill,Fill,Fill);
    AddTriangle(List,A,D,F,Fill,Fill,Fill);
    AddTriangle(List,D,E,F,Fill,Fill,Fill);
    AddTriangle(List,B,B+DX,C,Fill,Clear,Fill);
    AddTriangle(List,B+DX,C-DY,C,Clear,Clear,Fill);
    AddTriangle(List,E,E-DX,F,Fill,Clear,Fill);
    AddTriangle(List,E-DX,F+DY,F,Clear,Clear,Fill);
    Translucent(Surface,MoveTemp(List));
}
}

#include "SolarArrayMap.inl"

void ASolarHUD::Shade(float X,float Y,float W,float H,const FLinearColor& From,const FLinearColor& To)
{
    // Dock plan (SolarFront.h). Full-frame fades stay where they are.
    if(!(W>700.f && H>500.f))
        if(const int Dock=solarfront::dockPlan.find(X+W*.5f,Y+H*.5f);Dock>=0)
        {
            solarfront::dockPlan.place(Dock,X,Y);
            W*=solarfront::dockPlan.scale; H*=solarfront::dockPlan.scale;
        }
    const FVector2D A(LeftMargin+Unit*X,TopMargin+Unit*Y), B(Unit*W,0), C(0,Unit*H);
    TArray<FCanvasUVTri> List;
    List.Reserve(2);
    solarui::AddTriangle(List,A,A+B,A+C,From,To,From);
    solarui::AddTriangle(List,A+C,A+B,A+B+C,From,To,To);
    solarui::Translucent(Canvas,MoveTemp(List));
}

void ASolarHUD::Round(float X,float Y,float W,float H,float Radius,const FLinearColor& Color)
{
    if(W<=0 || H<=0) return;
    // Dock plan (SolarFront.h). Full-frame fades stay where they are.
    if(!(W>700.f && H>500.f))
        if(const int Dock=solarfront::dockPlan.find(X+W*.5f,Y+H*.5f);Dock>=0)
        {
            solarfront::dockPlan.place(Dock,X,Y);
            W*=solarfront::dockPlan.scale; H*=solarfront::dockPlan.scale; Radius*=solarfront::dockPlan.scale;
        }
    if(Radius<=.1f)
    {
        DrawRect(Color,LeftMargin+Unit*X,TopMargin+Unit*Y,Unit*W,Unit*H);
        return;
    }
    // HudCut 0 draws real rounded corners. A style with HudCut above 0
    // brings back the notched 1.008 panels.
    if(solarlook::Scene.HudCut>0.f && W>=60 && H>=24 && Radius>=4 && Radius<=20 && Radius*2<H &&
        (Color==solarui::Ink || Color==solarui::Panel || Color==solarui::Sub ||
         Color==solarui::Teal || Color==solarui::Gold || Color==solarui::Mint ||
         Color==solarui::Edge || Color==solarui::HoverWash))
    {
        const float Cut=FMath::Min(Radius*solarlook::Scene.HudCut,H*.24f);
        solarui::CutPanel(Canvas,{LeftMargin+Unit*X,TopMargin+Unit*Y},{Unit*W,Unit*H},Unit*Cut,Color);
        return;
    }
    // "Baukasten" interface of the Miniatur style: rounder corners, and
    // action fills stand on a hard lower edge like a stacked block.
    const bool BlockStyle=solarlook::Picture==1 && !(W>700.f && H>500.f);
    if(BlockStyle) Radius*=1.45f;
    const bool BlockEdge=BlockStyle && W>=40.f && H>=26.f && H<=120.f && Color==solarui::Gold;
    const float R=FMath::Min(Radius,FMath::Min(W,H)*.5f);
    const int Steps=FMath::Clamp(int(R*.5f),4,22);
    const float Feather=.88f;
    for(int BlockPass=BlockEdge?0:1;BlockPass<2;++BlockPass)
    {
        const FLinearColor BlockTone=BlockPass?Color:solarui::Mint;
        const float BlockDrop=BlockPass?0.f:4.f;
        const FVector2D Middle(LeftMargin+Unit*(X+W*.5),TopMargin+Unit*(Y+BlockDrop+H*.5));
        FLinearColor Clear=BlockTone;
        Clear.A=0;
        TArray<FCanvasUVTri> List;
        List.Reserve(12*(Steps+1));
        FVector2D Prev=Middle,Outer=Middle;
        for(int I=0;I<=4*(Steps+1);++I)
        {
            const int J=(I/(Steps+1))%4;
            const double A=(J+double(I%(Steps+1))/Steps)*UE_DOUBLE_HALF_PI;
            const FVector2D T(FMath::Cos(A),FMath::Sin(A));
            const FVector2D D=Middle+FVector2D((J==0||J==3?1.:-1.)*(W*.5-R),(J<2?1.:-1.)*(H*.5-R))*Unit;
            const auto Point=D+T*(Unit*R-Feather*.5f),EdgePoint=Point+T*Feather;
            if(I)
            {
                solarui::AddTriangle(List,Middle,Prev,Point,BlockTone,BlockTone,BlockTone);
                solarui::AddTriangle(List,Prev,Outer,Point,BlockTone,Clear,BlockTone);
                solarui::AddTriangle(List,Point,Outer,EdgePoint,BlockTone,Clear,Clear);
            }
            Prev=Point; Outer=EdgePoint;
        }
        solarui::Translucent(Canvas,MoveTemp(List));
    }
}

void ASolarHUD::Box(float X,float Y,float W,float H,const FLinearColor& Color)
{
    if(W>=200 && H>=125 && Color==solarui::Ink)
    {
        if(solarlook::Scene.HudCut>0.f)
        {
            solarui::CutPanel(Canvas,{LeftMargin+Unit*X,TopMargin+Unit*(Y+4)},
                {Unit*W,Unit*H},17*solarlook::Scene.HudCut*Unit,solarui::rgb(0x020812,.22f));
            Round(X,Y,W,H,17,Color);
            Shade(X,Y,W-15,1.3f,solarui::rgb(0xbcd5e0,.38f),solarui::rgb(0xbcd5e0,.03f));
            return;
        }
        // Soft, slightly blue drop shadow under each large card.
        Round(X-2,Y+6,W+4,H+6,26,solarui::rgb(0x1e3c5a,.07f));
        Round(X,Y+3,W,H+2,24,solarui::rgb(0x1e3c5a,.10f));
        Round(X,Y,W,H,22,Color);
    }
    else Round(X,Y,W,H,H>=27 && W>=28?FMath::Min(10.f,.18f*H):0.f,Color);
}

void ASolarHUD::Line(float X1,float Y1,float X2,float Y2,float Weight,const FLinearColor& Color)
{
    if(const int Dock=solarfront::dockPlan.find((X1+X2)*.5f,(Y1+Y2)*.5f);Dock>=0)
    {
        solarfront::dockPlan.place(Dock,X1,Y1);
        solarfront::dockPlan.place(Dock,X2,Y2);
        Weight*=solarfront::dockPlan.scale;
    }
    DrawLine(LeftMargin+Unit*X1,TopMargin+Unit*Y1,LeftMargin+Unit*X2,TopMargin+Unit*Y2,Color,Unit*Weight);
}
void ASolarHUD::Arrow(float X,float Y,float R,const FLinearColor& Tint,bool Left)
{
    if(Left) R=-R;
    Line(X-R,Y,X+R,Y,2.4f,Tint);
    Line(X+R,Y,X+R*.24f,Y-R*.76f,2.4f,Tint);
    Line(X+R,Y,X+R*.24f,Y+R*.76f,2.4f,Tint);
}
void ASolarHUD::Coin(float X,float Y,float R,const FLinearColor& Tint)
{
    for(int I=0;I<28;++I)
    {
        const float A=I*(UE_TWO_PI/28.f),B=A+UE_TWO_PI/28.f;
        Line(X+R*FMath::Cos(A),Y+R*FMath::Sin(A),X+R*FMath::Cos(B),Y+R*FMath::Sin(B),1.9f,Tint);
    }
    for(int I=0;I<3;++I)
    {
        const float U=X+R*(I*.32f-.42f);
        Line(U,Y+R*.29f,U+R*(.17f+I*.04f),Y-R*(.03f+I*.18f),R*.18f,Tint);
    }
}
void ASolarHUD::Typeface(float X,float Y,const FString& Value,float Height,const FLinearColor& Tint,float Width,bool Center,int Weight)
{
    if(!DisplayLanguage || Value.IsEmpty())
    {
        DrawFace(X,Y,Value,Height,Tint,Width,Center,Weight);
        return;
    }
    if(const FString* Hit=DisplayLabels.Find(Value))
    {
        DrawFace(X,Y,*Hit,Height,Tint,Width,Center,Weight);
        return;
    }
    // Avoid retaining a history of per-frame clocks, gauges and energy totals.
    bool Words=false;
    for(TCHAR C:Value) if(FChar::IsAlpha(C) || C==TEXT(',') || C==TEXT('.') || C==TEXT('€')) { Words=true; break; }
    if(!Words)
    {
        DrawFace(X,Y,Value,Height,Tint,Width,Center,Weight);
        return;
    }
    const FTCHARToUTF8 Utf8(*Value);
    const std::string_view Source(Utf8.Get(),Utf8.Length());
    const auto Local=solartext::readings(solartext::translate(Source,DisplayLanguage),Source,DisplayLanguage);
    FString Copy(UTF8_TO_TCHAR(Local.c_str()));
    // Both character sets support NBSP, but not the narrow French variant.
    Copy.ReplaceInline(TEXT("\u202f"),TEXT("\u00a0"),ESearchCase::CaseSensitive);
    if(Value.Len()<=320 && Copy.Len()<=640)
    {
        if(DisplayLabels.Num()>=1536) DisplayLabels.Reset();
        DisplayLabels.Add(Value,Copy);
    }
    DrawFace(X,Y,Copy,Height,Tint,Width,Center,Weight);
}

void ASolarHUD::DrawFace(float X,float Y,const FString& Value,float Height,const FLinearColor& Tint,float Width,bool Center,int Weight)
{
    if(Value.IsEmpty()) return;
    if(const int Dock=solarfront::dockPlan.find(X,Y+Height*.5f);Dock>=0)
    {
        solarfront::dockPlan.place(Dock,X,Y);
        Height*=solarfront::dockPlan.scale; Width*=solarfront::dockPlan.scale;
    }
    const float Pixels=FMath::Max(8.f,Unit*Height);
    // FCanvasSimpleTextItem checks the UFont's cache policy before using
    // the composite face from SlateFontInfo, even for file-backed fonts.
    if(!RuntimeFace)
    {
        RuntimeFace=NewObject<UFont>(this);
        RuntimeFace->FontCacheType=EFontCacheType::Runtime;
    }
    FSlateFontInfo Info(solarui::TypefaceAt(Weight),Pixels*solarlook::Scene.HudFontScale);
    Info.LetterSpacing=FaceTracking;
    // Only the final external-link symbol on a single-line caption is
    // missing from the UI fonts. Keep the localized label and link intact.
    const int32 Count=Value.Len();
    const bool External=Count>2 && Value[Count-1]==TCHAR(0x2197) &&
        (Value[Count-2]==TEXT(' ') || Value[Count-2]==TCHAR(0x00a0)) &&
        !Value.Contains(TEXT("\n")) && !Value.Contains(TEXT("\r"));
    const FText Caption=External?FText::FromString(Value.LeftChop(2)):FText::FromString(Value);
    solarui::TextRun Run(FVector2D::ZeroVector,Caption,Info,Tint);
    Run.Font=RuntimeFace;
    const auto Size=Run.GetTextSize(1.f);
    if(Size.X<=0. || Size.Y<=0.) return;
    const float Limit=DisplayLanguage && Width<=0.f?FMath::Max(1.f,Center?2*FMath::Min(X,1440.f-X):1440.f-X):Width;
    // Reserve the original one-em arrow plus its 0.2-em word space
    // before fitting and centering. Slate sizes are in typographic points.
    const double Em=External?double(Info.Size)*FontConstants::RenderDPI/72.:0.;
    const double FullWidth=Size.X+1.2*Em;
    const double Factor=Limit<=0?1.:FMath::Min(1.,Unit*Limit/FullWidth);
    // For narrow buttons keep the letter height readable while fitting the
    // measured translated string to its own hit rectangle.
    const double Vertical=DisplayLanguage?FMath::Min(1.,Factor*1.14):Factor;
    Run.Scale=FVector2D(Factor,Vertical);
    Run.Position=FVector2D(FMath::RoundToDouble(LeftMargin+Unit*X-(Center?FullWidth*Factor*.5:0.)),
        FMath::RoundToDouble(TopMargin+Unit*Y+(Pixels-Size.Y*Vertical)*.5));
    Canvas->DrawItem(Run);
    if(External)
    {
        const float Side=float(.55*Em*Factor);
        const float Right=float(Run.Position.X+(Size.X+.975*Em)*Factor);
        const float Top=TopMargin+Unit*Y+(Pixels-Side)*.5f;
        const float Stroke=FMath::Min(.25f*Side,FMath::Max(1.f,.17f*Side));
        DrawLine(Right-Side,Top+Side,Right,Top,Tint,Stroke);
        DrawLine(Right-.72f*Side,Top,Right+.35f*Stroke,Top,Tint,Stroke);
        DrawLine(Right,Top-.35f*Stroke,Right,Top+.72f*Side,Tint,Stroke);
    }
}

void ASolarHUD::Label(float X,float Y,const FString& Value,float Height,const FLinearColor& Color,float Width,bool Center)
{
    Typeface(X,Y,Value,Height,Color,Width,Center,Height>=22?1:0);
}

// Width of an unfitted caption in frame units, measured like DrawFace.
float ASolarHUD::FaceWidth(const FString& Value,float Height,int Weight)
{
    if(Value.IsEmpty() || Unit<=0.f) return 0.f;
    if(!RuntimeFace)
    {
        RuntimeFace=NewObject<UFont>(this);
        RuntimeFace->FontCacheType=EFontCacheType::Runtime;
    }
    FSlateFontInfo Info(solarui::TypefaceAt(Weight),FMath::Max(8.f,Unit*Height)*solarlook::Scene.HudFontScale);
    Info.LetterSpacing=FaceTracking;
    solarui::TextRun Run(FVector2D::ZeroVector,FText::FromString(Value),Info,FLinearColor::White);
    Run.Font=RuntimeFace;
    return float(Run.GetTextSize(1.f).X)/Unit;
}

// Status icons of a handset, right-aligned at Right: mobile signal, WLAN and
// battery, drawn from shapes so they stay sharp at any window size.
void ASolarHUD::HandsetStatus(float Right,float Mid,float Size,const FLinearColor& Tint,const FLinearColor& Back,bool Wifi,float Charge)
{
    const float S=Size;
    const float BatteryW=S*1.75f,BatteryH=S*.82f,BatteryX=Right-BatteryW-S*.14f,BatteryY=Mid-BatteryH*.5f;
    Round(BatteryX,BatteryY,BatteryW,BatteryH,BatteryH*.28f,Tint);
    Round(BatteryX+S*.09f,BatteryY+S*.09f,BatteryW-S*.18f,BatteryH-S*.18f,BatteryH*.2f,Back);
    Round(BatteryX+S*.17f,BatteryY+S*.17f,(BatteryW-S*.34f)*FMath::Clamp(Charge,.08f,1.f),BatteryH-S*.34f,BatteryH*.12f,Tint);
    Round(Right-S*.11f,Mid-S*.16f,S*.11f,S*.32f,S*.05f,Tint);
    float X=BatteryX-S*.45f;
    if(Wifi)
    {
        const float CX=X-S*.62f,CY=Mid+S*.36f;
        Round(CX-S*.1f,CY-S*.1f,S*.2f,S*.2f,S*.1f,Tint);
        for(int Ring=1;Ring<=2;++Ring)
        {
            const float Radius=S*(.12f+.3f*Ring);
            for(int I=0;I<6;++I)
            {
                const float A=FMath::DegreesToRadians(-135.f+15.f*I),B=FMath::DegreesToRadians(-135.f+15.f*(I+1));
                Line(CX+Radius*FMath::Cos(A),CY+Radius*FMath::Sin(A),CX+Radius*FMath::Cos(B),CY+Radius*FMath::Sin(B),S*.15f,Tint);
            }
        }
        X=CX-S*.85f;
    }
    for(int I=0;I<4;++I)
    {
        const float BarH=S*(.3f+.22f*I),BarW=S*.17f;
        Round(X-(3-I)*S*.27f-BarW,Mid+S*.42f-BarH,BarW,BarH,BarW*.3f,Tint);
    }
}

// The caption in the display language, from the same cache as Typeface.
FString ASolarHUD::Local(const FString& Value)
{
    if(!DisplayLanguage || Value.IsEmpty()) return Value;
    if(const FString* Hit=DisplayLabels.Find(Value)) return *Hit;
    const FTCHARToUTF8 Utf8(*Value);
    const std::string_view Source(Utf8.Get(),Utf8.Length());
    const auto Text=solartext::readings(solartext::translate(Source,DisplayLanguage),Source,DisplayLanguage);
    FString Copy(UTF8_TO_TCHAR(Text.c_str()));
    Copy.ReplaceInline(TEXT("\u202f"),TEXT("\u00a0"),ESearchCase::CaseSensitive);
    if(Value.Len()<=320 && Copy.Len()<=640)
    {
        if(DisplayLabels.Num()>=1536) DisplayLabels.Reset();
        DisplayLabels.Add(Value,Copy);
    }
    return Copy;
}

// One text wordmark in both styles, measured at the current UI scale.
void ASolarHUD::BrandMark(float X,float Y,float Scale)
{
    using namespace solarui;
    const float Text=26.f*Scale;
    const float Mini=FaceWidth(TEXT("MINI"),Text,1),Power=FaceWidth(TEXT("POWER"),Text,1);
    const float Pad=13.f*Scale,Height=51.f*Scale;
    Round(X,Y,Pad*2+Mini+Power,Height,11.f*Scale,Ink);
    const float Top=Y+(Height-Text)*.5f;
    DrawFace(X+Pad,Top,TEXT("MINI"),Text,solarui::BrandInk,Mini+1,false,1);
    DrawFace(X+Pad+Mini,Top,TEXT("POWER"),Text,solarui::BrandPower,Power+1,false,1);
}

// Home screen after research/art/direction, measured in em (SolarFront.h).
// At 1920 x 1080 it matches the mock: mixed-case title, one white card with
// a blue first entry, a compact strip at the top right and pills at the foot.
void ASolarHUD::HomeSheet(const ASolarPawn& P)
{
    using namespace solarui;
    using namespace solarfront;
    const auto& L=homeLayout;
    const float E=L.em;
    // Slate sizes are points at 96 dpi, so a caption height of 1 gives a .848 em face.
    auto Size=[&](float Css){ return Css*E/.848f; };
    auto Sheet=[&](const solarfront::Rect& R,float Radius)
    {
        Round(R.x-.12f*E,R.y+.42f*E,R.w+.24f*E,R.h+.3f*E,Radius+.2f*E,rgb(0x1e3c5a,.07f));
        Round(R.x,R.y+.16f*E,R.w,R.h+.1f*E,Radius,rgb(0x1e3c5a,.09f));
        Round(R.x,R.y,R.w,R.h,Radius,Ink);
    };
    auto Key=[&](float Right,float Mid,const TCHAR* Cap,const FLinearColor& Tint)
    {
        const float W=FMath::Max(1.9f*E*.68f,FaceWidth(Cap,Size(.68f),0)+.9f*E*.68f),H=1.5f*E*.68f;
        Round(Right-W,Mid-H*.5f,W,H,.3f*E,rgb(0x16242e,.09f));
        DrawFace(Right-W*.5f,Mid-Size(.68f)*.5f,Cap,Size(.68f),Tint,W,true,0);
        return W;
    };
    const float Tall=L.bottom-L.top;
    // Only the left third is veiled. The roof and the horizon stay clear.
    Shade(L.left,L.top,44.f*E,Tall,rgb(0x10283a,.30f),rgb(0x10283a,0.f));

    BrandMark(L.left+3.f*E,L.top+1.9f*E,E/18.f);

    // Title in two lines with the year on an accent plate.
    const float Head=Size(5.4f),Line1=L.top+.13f*Tall+2.565f*E,Line2=Line1+5.13f*E;
    const float TitleX=L.left+3.f*E;
    // The two words are translated. Long ones are fitted to the left half.
    const FString Words[]={Local(TEXT("Solaranlage")),Local(TEXT("Simulator"))};
    const float Year=Size(3.348f),YearW=FaceWidth(TEXT("2027"),Year,3);
    const float PlateW=YearW+.94f*E,PlateH=3.18f*E;
    const float Room[]={FMath::Min(40.f*E,L.right-TitleX-3.f*E),FMath::Min(40.f*E,L.right-TitleX-3.f*E)-PlateW-1.15f*E};
    for(int I=0;I<2;++I)
    {
        const float Mid=I?Line2:Line1;
        DrawFace(TitleX+.04f*E,Mid-Head*.5f+.3f*E,Words[I],Head,rgb(0x14283c,.26f),Room[I],false,3);
        DrawFace(TitleX,Mid-Head*.5f,Words[I],Head,Chalk,Room[I],false,3);
    }
    const float PlateX=TitleX+FMath::Min(FaceWidth(Words[1],Head,3),Room[1])+1.15f*E;
    const float PlateY=Line2-1.2f*E;
    Round(PlateX,PlateY,PlateW,PlateH,.36f*E,Gold);
    DrawFace(PlateX+PlateW*.5f,PlateY+PlateH*.5f-Year*.5f,TEXT("2027"),Year,OnFill,0.f,true,3);

    // Menu card.
    Sheet(L.card,1.5f*E);
    const TCHAR* Names[]={TEXT("Freies Spiel"),TEXT("Herausforderung"),TEXT("Münzen einlösen"),TEXT("Freier Test"),TEXT("Geräteauswahl")};
    static_assert(UE_ARRAY_COUNT(Names)==menuCount);
    for(int I=0;I<menuCount;++I)
    {
        const auto R=L.entry[I];
        const bool On=P.Choice==I;
        Round(R.x,R.y,R.w,R.h,.9f*E,On?Gold:rgb(0x005a8c,.07f));
        if(!On) Hover(R.x,R.y,R.w,R.h,.9f*E);
        const float Text=Size(On?1.2f:1.12f),Mid=R.mid();
        Typeface(R.x+(On?1.3f:1.1f)*E,Mid-Text*.5f,Names[I],Text,On?OnFill:Snow,R.w-(I==menuLibrary?8.5f:7.f)*E,false,On?1:0);
        if(I==menuLibrary)
        {
            const float Cap=Key(R.x+R.w-2.85f*E,Mid,TEXT("K"),On?OnFill:Soft);
            DrawFace(R.x+R.w-4.45f*E-Cap,Mid-Size(1.12f)*.5f,
                FString::FromInt(int32(P.Library.keys.size())),Size(1.12f),On?OnFill:Mint,2.4f*E,true,1);
        }
        if(I==2)
            Typeface(R.x+R.w-3.1f*E,Mid-Size(1.12f)*.5f,FString::FromInt(P.Profile.coins),Size(1.12f),On?OnFill:Mint,4.4f*E,true,1);
        else if(On) Arrow(R.x+R.w-1.9f*E,Mid,.5f*E,OnFill);
        else
        {
            const float X=R.x+R.w-1.5f*E;
            Line(X-.26f*E,Mid-.3f*E,X,Mid,.11f*E,Soft);
            Line(X-.26f*E,Mid+.3f*E,X,Mid,.11f*E,Soft);
        }
    }

    // Latest save beside the card.
    if(P.ArchiveLatest>=0)
    {
        const auto R=L.quick;
        Sheet(R,1.2f*E);
        Hover(R.x,R.y,R.w,R.h,1.2f*E);
        Label(R.x+1.1f*E,R.y+.85f*E,P.SlotBackup[P.ArchiveLatest]?TEXT("Sicherung   ·   Umschalt + F9"):TEXT("Fortsetzen   ·   Umschalt + F9"),
            Size(.72f),Soft,R.w-2.2f*E);
        DrawFace(R.x+1.1f*E,R.y+2.f*E,P.SlotName[P.ArchiveLatest],Size(1.15f),Snow,R.w-2.2f*E,false,1);
    }

    // Foot: saves and the store link on the left, notices and exit on the right.
    auto Pill=[&](const solarfront::Rect& R){ Sheet(R,.9f*E); Hover(R.x,R.y,R.w,R.h,.9f*E); };
    const float Small=Size(.92f);
    {
        const auto R=L.load;
        Pill(R);
        const float Cap=Key(R.x+R.w-.8f*E,R.mid(),TEXT("F9"),Soft);
        Typeface(R.x+.95f*E,R.mid()-Small*.5f,P.StartupRequest?TEXT("Wird geladen …"):TEXT("Spielstände 1–10"),Small,Snow,R.w-2.4f*E-Cap,false,0);
    }
#if PLATFORM_WINDOWS && UE_BUILD_DEVELOPMENT && !UE_BUILD_SHIPPING
    if(P.VisibleSiteLinks()==&homeLinksLive)
    {
        const auto R=L.quote;
        Pill(R);
        Typeface(R.center(),R.mid()-Small*.5f,TEXT("Angebot anfragen ↗"),Small,Mint,R.w-1.6f*E,true,0);
    }
#endif
    {
        const auto R=L.info;
        Hover(R.x,R.y,R.w,R.h,.9f*E);
        // White on the scene: a soft plate keeps it readable on pale plaster.
        Round(R.x,R.y,R.w,R.h,.9f*E,rgb(0x10283a,.34f));
        Typeface(R.center(),R.mid()-Small*.5f,TEXT("Impressum & Datenschutz"),Small,Chalk,R.w-1.2f*E,true,0);
    }
    Pill(L.quit);
    Typeface(L.quit.center(),L.quit.mid()-Small*.5f,TEXT("Spiel beenden"),Small,Snow,L.quit.w-1.6f*E,true,0);

    // One strip: settings, radio and language.
    Sheet(L.bar,.9f*E);
    const float Strip=Size(.86f);
    for(const auto& R:{L.settings,solarfront::Rect{L.station.x,L.station.y,L.station.w+L.songs.w,L.station.h},L.language})
        Hover(R.x,R.y,R.w,R.h,.68f*E);
    {
        const auto R=L.settings;
        const float Cap=Key(R.x+R.w-.5f*E,R.mid(),TEXT("F10"),Soft);
        Typeface(R.x+.8f*E,R.mid()-Strip*.5f,TEXT("Einstellungen"),Strip,Snow,R.w-1.7f*E-Cap,false,0);
    }
    {
        const auto R=L.station;
        const auto Tone=P.RadioFailed?Warn:P.RadioPlaying?Mint:Soft;
        constexpr float Bars[]={.34f,.7f,1.f,.54f,.3f};
        for(int I=0;I<5;++I)
            Box(R.x+.62f*E+.21f*E*I,R.mid()-Bars[I]*.48f*E,.11f*E,Bars[I]*.96f*E,Tone);
    }
    {
        const auto R=L.songs;
        const float Cap=Key(R.x+R.w-.5f*E,R.mid(),TEXT("F6"),Soft);
        const auto Number=FString::Printf(TEXT("%02d"),P.RadioSong+1);
        const float Lead=FaceWidth(Number,Strip,0)+.4f*E;
        DrawFace(R.x+.2f*E,R.mid()-Strip*.5f,Number,Strip,Soft,0.f,false,0);
        Typeface(R.x+.2f*E+Lead,R.mid()-Strip*.5f,Tracks[P.RadioSong],Strip,P.RadioList?Mint:Snow,R.w-1.2f*E-Lead-Cap,false,0);
    }
    DrawFace(L.language.center(),L.language.mid()-Strip*.5f,UTF8_TO_TCHAR(solartext::names[P.Settings.language]),Strip,Snow,L.language.w-.8f*E,true,0);
}

void ASolarHUD::Home(const ASolarPawn& P)
{
    using namespace solarui;
    using namespace solarfront;
    if(P.LibraryOpen)
    {
#include "SolarLibraryPanel.inl"
        return;
    }
    if(homeLayout.modern) { HomeSheet(P); return; }
    const float Gutter=LeftMargin/Unit;
    const float Roof=TopMargin/Unit;
    // Fade only behind the menu. The roof and the horizon stay visible.
    Shade(-Gutter,-Roof,824+Gutter,810+2*Roof,rgb(0x10283a,.42f),rgb(0x10283a,0.f));
    BrandMark(76,28,.98f);
    const auto About=solarsettings::homeInfo;
    Chip(About.x,About.y,About.w,About.h,TEXT("Impressum & Datenschutz"),false,false);

    // Independent year mark, sized against the condensed display face.
    Typeface(73,119,TEXT("SOLARANLAGE"),150,rgb(0x03111f,.47f),626,false,2);
    Typeface(73,224,TEXT("SIMULATOR"),150,rgb(0x03111f,.47f),489,false,2);
    Typeface(72,115,TEXT("SOLARANLAGE"),150,Chalk,626,false,2);
    Typeface(72,220,TEXT("SIMULATOR"),150,Chalk,489,false,2);
    Round(574,260,134,79,17,Gold);
    Typeface(640,258,TEXT("2027"),80,OnFill,111,true,2);

    const TCHAR* Names[]={TEXT("Freies Spiel"),TEXT("Herausforderung"),TEXT("Münzen einlösen"),TEXT("Freier Test"),TEXT("Geräteauswahl")};
    static_assert(UE_ARRAY_COUNT(Names)==menuCount);
    const auto FirstEntry=classicEntry(0);
    const auto LastEntry=classicEntry(2);
    Round(FirstEntry.x-10,FirstEntry.y-10,FirstEntry.w+20,LastEntry.y+LastEntry.h-FirstEntry.y+20,24,Ink);
    for(int I=0;I<menuCount;++I)
    {
        const auto R=classicEntry(I);
        const bool On=P.Choice==I;
        const auto Text=On?OnFill:Snow;
        const auto Stroke=On?OnFill:Soft;
        if(menuOrder(I)>0) Box(R.x+15,R.y-7,R.w-30,1,Edge);
        if(On) Round(R.x,R.y,R.w,R.h,19,Gold);
        const float X=R.x+33,Y=R.mid();
        if(I==0)
        {
            // Open roof and doorway.
            Line(X-13,Y,X,Y-11,2.4f,Stroke);
            Line(X,Y-11,X+13,Y,2.4f,Stroke);
            Line(X-9,Y-2,X-9,Y+10,2.4f,Stroke);
            Line(X+9,Y-2,X+9,Y+10,2.4f,Stroke);
            Line(X-10,Y+10,X+10,Y+10,2.4f,Stroke);
            Box(X-2,Y+2,4,8,Stroke);
        }
        else if(I==1)
        {
            // A pennant marks the series of client jobs.
            Line(X-8,Y-12,X-8,Y+12,2.5f,Stroke);
            Line(X-8,Y-10,X+11,Y-4,2.4f,Stroke);
            Line(X+11,Y-4,X-8,Y+3,2.4f,Stroke);
            Line(X-13,Y+11,X-3,Y+11,2.4f,Stroke);
        }
        else if(I==3)
        {
            // A small live trace for the comparison bench.
            Line(X-12,Y+2,X-6,Y+2,2.4f,Stroke);
            Line(X-6,Y+2,X-2,Y-10,2.4f,Stroke);
            Line(X-2,Y-10,X+3,Y+10,2.4f,Stroke);
            Line(X+3,Y+10,X+7,Y-2,2.4f,Stroke);
            Line(X+7,Y-2,X+13,Y-2,2.4f,Stroke);
        }
        else if(I==menuLibrary)
        {
            for(int Cell=0;Cell<4;++Cell) Round(X-11+(Cell%2)*13,Y-11+(Cell/2)*13,9,9,2,Stroke);
            DrawFace(R.x+R.w-86,Y-11,FString::FromInt(int32(P.Library.keys.size())),22,On?OnFill:Mint,40,true,1);
            DrawFace(R.x+R.w-54,Y-9,TEXT("K"),17,Stroke,17,true,1);
        }
        else Coin(X,Y,11,Stroke);
        Typeface(R.x+64,Y-13,Names[I],26,Text,I==menuLibrary?201:222,false,1);
        if(I==2) Typeface(R.x+R.w-47,Y-14,FString::FromInt(P.Profile.coins),27,On?OnFill:CoinGold,70,true,1);
        else if(On) Arrow(R.x+R.w-33,Y,11,OnFill);
        else
        {
            Line(R.x+R.w-34,Y-6,R.x+R.w-28,Y,2.f,Soft);
            Line(R.x+R.w-34,Y+6,R.x+R.w-28,Y,2.f,Soft);
        }
    }
    if(P.ArchiveLatest>=0)
    {
        const auto R=archiveQuick;
        Round(R.x,R.y,R.w,R.h,9,Teal);
        Box(R.x,R.y+12,3,36,Mint);
        Hover(R.x,R.y,R.w,R.h);
        Label(R.x+16,R.y+6,P.SlotBackup[P.ArchiveLatest]?TEXT("Sicherung   ·   Umschalt + F9"):TEXT("Fortsetzen   ·   Umschalt + F9"),16,Mint,282);
        DrawFace(R.x+16,R.y+27,P.SlotName[P.ArchiveLatest],20,Snow,282,false,1);
    }
    auto ShortcutRow=[&](solarfront::Rect R,const FString& Title,const TCHAR* Key)
    {
        Round(R.x,R.y,R.w,R.h,9,Ink);
        Hover(R.x,R.y,R.w,R.h);
        Typeface(R.x+17,R.mid()-10,Title,20,Snow,R.w-78,false,1);
        Box(R.x+R.w-57,R.mid()-10,1,20,Edge);
        Typeface(R.x+R.w-29,R.mid()-10,Key,20,Soft,41,true,1);
    };
    ShortcutRow(loadFromHome,P.StartupRequest?TEXT("Wird geladen …"):TEXT("Spielstände 1–10"),TEXT("F9"));
    // Sponsor caption, visually separate from the interactive store links.
    const auto& Ad=parkLaunch;
    Round(Ad.x,Ad.y,Ad.w,Ad.h,9,Ink);
    Box(Ad.x+13,Ad.y+9,2,Ad.h-18,Mint);
    Typeface(Ad.x+25,Ad.y+4,TEXT("Mini Power"),16,Mint,Ad.w-35,false,1);
    Label(Ad.x+25,Ad.y+23,TEXT("Solarstrom für dein Zuhause"),16,Snow,Ad.w-35);
    LanguageChip(solarsettings::homeLanguage,P.Settings.language,false);
    Chip(quitHome.x,quitHome.y,quitHome.w,quitHome.h,TEXT("Spiel beenden"),false,false);
}
void ASolarHUD::Wallet(const ASolarPawn& P)
{
    using namespace solarui;
    using namespace solarfront;
    const auto& C=P.Profile;
    const int Id=solar::Career::catalogue[P.Item];
    const bool Owned=C.owns(Id),Park=Id==solar::Career::parkPass;
    const int Price=C.cost(Id);
    const bool CanBuy=Owned?Park:C.coins>=Price;
    Box(52,106,1055,562,Ink);
    Box(556,133,1,508,Edge);
    Typeface(589,132,TEXT("Anlagentest"),28,Snow,467,false,1);
    Label(589,181,TEXT("Dauerhaft für alle drei Vergleichsspalten freischalten"),18,Soft,494);
    Typeface(76,127,TEXT("Münzen einlösen"),35,Snow,300,false,1);
    Coin(424,146,12,CoinGold);
    Typeface(477,132,FString::FromInt(C.coins),25,CoinGold,70,true,1);
    Label(76,181,TEXT("Werkzeuge"),18,Soft);
    Label(76,396,TEXT("Großprojekt"),18,Soft);
    for(int I=0;I<solar::Career::goods;++I)
    {
        const auto R=product(I);
        const int Goods=solar::Career::catalogue[I];
        const bool On=I==P.Item;
        if(On) Round(R.x,R.y,R.w,R.h,9,Mint);
        Round(R.x+1,R.y+1,R.w-2,R.h-2,8,On?Teal:Sub);
        Hover(R.x,R.y,R.w,R.h);
        Label(R.x+14,R.mid()-11,Perks[I],21,On?Mint:Snow,328);
        if(C.owns(Goods)) Label(R.x+R.w-54,R.mid()-10,TEXT("Aktiv"),19,Mint,84,true);
        else
        {
            Label(R.x+R.w-67,R.mid()-11,C.cost(Goods)==10000?FString(TEXT("10.000")):FString::FromInt(C.cost(Goods)),20,CoinGold,65,true);
            Coin(R.x+R.w-23,R.mid(),8,CoinGold);
        }
    }
    const bool Hall=Id==solar::Career::hallPass;
    const int First=Hall?solar::hallFirst:0;
    const int Models=(Hall?solar::labShopFirst:solar::hallFirst)-First;
    Label(589,337,FString::Printf(TEXT("%s   ·   %d Modelle"),Hall?TEXT("Ruhmeshalle"):TEXT("Weitere Marken"),Models),20,Snow,494);
    const int Rows=(Models+1)/2;
    const float Step=FMath::Min(29.f,166.f/FMath::Max(1,Rows));
    for(int J=0;J<Models;++J)
    {
        const auto& Model=solar::labModels[First+J];
        Typeface(589.f+251.f*(J/Rows),371.f+Step*(J%Rows),UTF8_TO_TCHAR(Model.name),17,Soft,240,false,1);
    }
    Label(589,540,TEXT("Die Modulauswahl bestimmt, welche Geräte passen."),17,Soft,494);
    Box(589,571,494,1,Edge);
    Label(589,582,TEXT("Je Standort und Ziel einmalig 1.000 Münzen"),20,Mint,494);
    Label(589,606,TEXT("Karriere abschließen   ·   100 Punkte erreichen"),18,Soft,494);
    Label(589,630,TEXT("Im freien Spiel erstmals Stromkosten sparen"),18,Soft,494);
    Label(78,495,TEXT("Solarpark   ·   4 Mustermodule selbst montieren"),17,Snow,440);
    Label(78,518,TEXT("Danach Felder und Speicher mit Spielpunkten ausbauen."),17,Soft,440);
    const auto Info=Owned?FString(TEXT("Bereits freigeschaltet")):
        C.coins==0?FString(TEXT("Schließe eine Montage ab, um Münzen zu verdienen.")):
        !CanBuy?FString::Printf(TEXT("Dir fehlen noch %d Münzen."),Price-C.coins):
        FString::Printf(TEXT("Danach verbleiben %d Münzen."),C.coins-Price);
    Label(78,556,Info,18,Soft,440);
    Round(buy.x,buy.y,buy.w,buy.h,10,CanBuy?Gold:Sub);
    if(CanBuy) Hover(buy.x,buy.y,buy.w,buy.h,10);
    Typeface(buy.center(),buy.mid()-13,Owned?FString(Park?TEXT("Zum Solarpark"):TEXT("Freigeschaltet")):
          Price==10000?FString::Printf(TEXT("%s   ·   10.000 Münzen"),Perks[P.Item]):
          FString::Printf(TEXT("Für %d Münzen einlösen"),Price),23,CanBuy?OnAccent:Soft,418,true,1);
}

FString solarcity::name(int location)
{
    static_assert(UE_ARRAY_COUNT(solar::weather::names)==solar::weather::cityCount);
    const int Index=location>=0 && location<solar::weather::cityCount?location:0;
    return FString(UTF8_TO_TCHAR(solar::weather::names[Index]));
}

FString solarcity::place(int location,const solar::weather::LocalClimate& local)
{
    if(!local.active(location)) return name(location);
    return FString(TEXT("DWD · 1 km · "))+(local.year?FString::FromInt(local.year):FString(TEXT("2021–2025")));
}

void ASolarHUD::CityPanel(const ASolarPawn& P)
{
    using namespace solarui;
    const auto& MoveDraft=P.Session.panelMove;
    const bool DraftSite=P.AppView==6 && P.UpgradePlan==solar::movePanelScreen && MoveDraft.city>=0;
    const int Selected=P.AppView==8?P.TestBench.city():DraftSite?MoveDraft.city:P.Session.cfg.city;
    Box(0,0,1440,810,rgb(0xeef3f7));
    Box(0,0,1440,95,rgb(0xffffff));
    Box(0,94,1440,1,Edge);
    Typeface(52,26,TEXT("Standort wählen"),35,Snow,394,false,1);
    const auto Back=solarcity::cancel;
    Chip(Back.x,Back.y,Back.w,Back.h,TEXT("Abbrechen"));
    const auto& Coords=P.CityCoordinates;
    const auto Switch=solarcity::toggle;
    Chip(Switch.x,Switch.y,Switch.w,Switch.h,Coords.entering?TEXT("Städte"):TEXT("Koordinaten"));
    const auto MapChip=solarcity::mapSwitch;
    Chip(MapChip.x,MapChip.y,MapChip.w,MapChip.h,Coords.map?TEXT("Städte"):TEXT("Karte"),false,Coords.map);
    Box(52,756,1336,1,Edge);
    auto Position=[](int Index)
    {
        const double Lat=solar::weather::latitudes[Index],Lon=solar::weather::longitudes[Index];
        return FString::Printf(TEXT("%.4f° %s    %.4f° %s"),std::abs(Lat),Lat<0.?TEXT("S"):TEXT("N"),
            std::abs(Lon),Lon<0.?TEXT("W"):TEXT("E")).Replace(TEXT("."),TEXT(","));
    };
    const auto& Active=P.AppView==8?P.TestBench.location():DraftSite?MoveDraft.localWeather:P.Session.cfg.localWeather;
    const auto Point=Coords.map || Coords.entering?solarcity::localData(Coords):solar::weather::LocalClimate{};
    const bool Precise=Point.active(Coords.station);
    const bool Preview=(Coords.map || Coords.entering) && Coords.station>=0 && !Coords.pasteError;
    const auto& Shown=Preview?Point:Active;
    const int SiteId=Preview?(Precise?Coords.station:Coords.coarseStation()):Selected;
    Typeface(598,17,solarcity::place(SiteId,Shown),24,Mint,286,true,1);
    Label(598,51,Shown.active(SiteId)?Num(Shown.latitude,5)+TEXT("° N   ")+Num(Shown.longitude,5)+TEXT("° E"):
          Position(SiteId),18,Soft,286,true);
    if(Precise)
    {
        Label(52,769,Local(TEXT("DWD · 1 km · Monatswerte"))+TEXT("  2021–2025"),20,Soft,488);
        Label(559,770,TEXT("Das Raster zeigt die Strahlung im Gebiet. Schatten am Haus wird separat berechnet."),18,Soft,829);
    }
    else
    {
        Label(52,769,TEXT("Wetterdaten · NASA POWER 2021–2025"),20,Soft,488);
        Label(559,770,TEXT("Typische Tage für München, Berlin und Hamburg · DWD 2005–2024"),18,Soft,829);
    }
    auto YearPicker=[&]()
    {
        const auto A=solarcity::yearButton(Coords.map,false),B=solarcity::yearButton(Coords.map,true);
        Chip(A.x,A.y,A.w,A.h,TEXT("−"));
        Chip(B.x,B.y,B.w,B.h,TEXT("+"));
        const auto Year=Point.year?Local(TEXT("Wetterjahr"))+TEXT(" ")+FString::FromInt(Point.year):Local(TEXT("Mittel 2021–2025"));
        Label((A.x+B.x+B.w)*.5f,A.mid()-13,Year,23,Mint,B.x-A.x-A.w-20,true);
    };
    auto RadiationTotals=[&](float X,float Y,float Width)
    {
        double G=0.,D=0.;
        for(int I=0;I<12;++I) { G+=Point.ghi[I]; D+=Point.dhi[I]; }
        Label(X,Y,Local(TEXT("Globalstrahlung"))+TEXT("  ")+Num(G,1)+TEXT(" kWh/m²"),18,Snow,Width*.49f);
        Label(X+Width*.51f,Y,Local(TEXT("Diffusstrahlung"))+TEXT("  ")+Num(D,1)+TEXT(" kWh/m²"),18,Snow,Width*.49f);
    };
    if(Coords.map)
    {
        // Europe on the one-degree weather grid. A click on a land cell or
        // the arrow keys move the cursor; the two fields on the right take
        // typed coordinates and follow the cursor.
        using namespace solarcity;
        const auto Chart=mapArea;
        const auto Sea=rgb(0xcfe2f0),Shore=rgb(0xfbfaf5),Fine=rgb(0x16242e,.07f),Strong=rgb(0x16242e,.16f);
        Round(Chart.x-8,Chart.y-8,Chart.w+16,Chart.h+16,14,rgb(0xffffff));
        const bool Detailed=Coords.detail && regionalDetail(Coords.col,Coords.row);
        if(Detailed)
#include "SolarLocalMapPanel.inl"
        else
        {
            Round(Chart.x,Chart.y,Chart.w,Chart.h,0,Sea);
            for(int Row=0;Row<europe::rows;++Row)
                for(int Col=0;Col<europe::columns;)
                {
                    if(!europe::isLand(Col,Row)) { ++Col; continue; }
                    int End=Col;
                    while(End<europe::columns && europe::isLand(End,Row)) ++End;
                    const auto From=mapCell(Col,Row);
                    Round(From.x,From.y,(End-Col)*mapCellW,mapCellH,0,Shore);
                    Col=End;
                }
            for(int R=0;R<europe::rows;++R) for(int C=0;C<europe::columns;++C)
            {
                if(!regionalDetail(C,R)) continue;
                const auto Zoomable=mapCell(C,R);
                Box(Zoomable.x,Zoomable.y,Zoomable.w,Zoomable.h,Teal);
                Box(Zoomable.center()-1.5f,Zoomable.mid()-1.5f,3,3,Mint);
            }
            // Graticule: every degree faint, every tenth degree marked and named.
            for(int Col=1;Col<europe::columns;++Col)
            {
                const bool Tenth=(europe::west+Col)%10==0;
                Round(Chart.x+Col*mapCellW-(Tenth?.6f:.4f),Chart.y,Tenth?1.2f:.8f,Chart.h,0,Tenth?Strong:Fine);
            }
            for(int Row=1;Row<europe::rows;++Row)
            {
                const bool Tenth=(europe::north-Row)%10==0;
                Round(Chart.x,Chart.y+Row*mapCellH-(Tenth?.6f:.4f),Chart.w,Tenth?1.2f:.8f,0,Tenth?Strong:Fine);
            }
            for(int Lon=-10;Lon<=30;Lon+=10)
                DrawFace(Chart.x+(Lon-europe::west)*mapCellW+4,Chart.y+Chart.h-19,
                    FString::Printf(TEXT("%d° %s"),FMath::Abs(Lon),Lon<0?TEXT("W"):Lon>0?TEXT("E"):TEXT("")).TrimEnd(),13,Soft,60,false,0);
            for(int Lat=40;Lat<=70;Lat+=10)
                DrawFace(Chart.x+4,Chart.y+(europe::north-Lat)*mapCellH+3,FString::Printf(TEXT("%d° N"),Lat),13,Soft,60,false,0);
            // The location in use, when it is a grid cell.
            if(Selected>=presets && Selected<presets+europe::cells)
            {
                const auto Now=mapCell((Selected-presets)%europe::columns,(Selected-presets)/europe::columns);
                Round(Now.x-2,Now.y-2,Now.w+4,Now.h+4,3,Mint);
                Round(Now.x,Now.y,Now.w,Now.h,1,Shore);
            }
            int OverCol=-1,OverRow=-1;
            if(mapAt(HotX,HotY,OverCol,OverRow) && (europe::isLand(OverCol,OverRow) || regionalDetail(OverCol,OverRow)))
            {
                const auto Over=mapCell(OverCol,OverRow);
                Round(Over.x,Over.y,Over.w,Over.h,2,FLinearColor(Gold.R,Gold.G,Gold.B,.30f));
            }
            if(Coords.col>=0)
            {
                const auto Chosen=mapCell(Coords.col,Coords.row);
                Round(Chosen.x-3,Chosen.y-3,Chosen.w+6,Chosen.h+6,4,rgb(0xffffff));
                Round(Chosen.x-1,Chosen.y-1,Chosen.w+2,Chosen.h+2,3,Gold);
            }
            // Named cities of the catalogue that lie on the map.
            for(int I=0;I<presets;++I)
            {
                const double Lat=solar::weather::latitudes[I],Lon=solar::weather::longitudes[I];
                if(Lon<europe::west || Lon>europe::east || Lat<europe::south || Lat>europe::north) continue;
                const float X=Chart.x+float(Lon-europe::west)*mapCellW,Y=Chart.y+float(europe::north-Lat)*mapCellH;
                Round(X-4.5f,Y-4.5f,9,9,4.5f,rgb(0xffffff));
                Round(X-3,Y-3,6,6,3,I==Selected?Mint:Snow);
            }
        }
        const auto Side=mapCard;
        Round(Side.x,Side.y,Side.w,Side.h,18,rgb(0xffffff));
        Label(806,126,Detailed?TEXT("Ort im Raster anklicken oder Pfeiltasten verwenden."):TEXT("Markierte Felder lassen sich vergrößern."),18,Soft,558);
        for(int I=0;I<2;++I)
        {
            const auto R=mapInput(I);
            const bool Focused=Coords.field==I;
            Label(R.x,R.y-27,I?TEXT("Längengrad"):TEXT("Breitengrad"),18,Focused?Mint:Snow,R.w);
            Round(R.x,R.y,R.w,R.h,8,Focused?Mint:Edge);
            Round(R.x+2,R.y+2,R.w-4,R.h-4,6,Sub);
            Hover(R.x,R.y,R.w,R.h,8);
            FString Value(UTF8_TO_TCHAR(Coords.values[I].c_str()));
            Value.ReplaceInline(TEXT("."),TEXT(","));
            if(Focused && Value.IsEmpty()) Value=TEXT("|");
            Typeface(R.x+16,R.y+13,Value,28,Snow,R.w-56,false,1);
            Label(R.x+R.w-30,R.y+13,TEXT("°"),27,Soft,26);
        }
        Label(806,258,Detailed?TEXT("Ein Feld entspricht 1 km × 1 km."):TEXT("Westen und Süden mit Minuszeichen eingeben."),16,Soft,558);
        Box(806,294,558,1,Edge);
        const bool Valid=Coords.station>=0 && !Coords.pasteError;
        if(Precise)
        {
            Typeface(806,317,TEXT("DWD · 1 km · Monatswerte"),27,Mint,558,false,1);
            RadiationTotals(806,369,558);
            YearPicker();
            Label(806,477,TEXT("Tagesverlauf und Temperatur aus dem Regionsmodell."),17,Soft,558);
        }
        else if(Coords.pasteError) Label(806,330,TEXT("Breite und Länge als Zahlenpaar einfügen."),19,Warn,558);
        else if(Valid)
        {
            Label(806,312,TEXT("Europa · 1°"),18,Soft,558);
            Typeface(806,338,solarcity::name(Coords.coarseStation()),32,Mint,558,false,1);
            Label(806,382,Position(Coords.coarseStation()),18,Soft,558);
            // The nearest named city as a reference for an unnamed cell.
            double Lat=0.,Lon=0.,Km=0.;
            if(Coordinates::read(Coords.values[0],90.,Lat) && Coordinates::read(Coords.values[1],180.,Lon))
            {
                const int Near=europe::nearest(Lat,Lon,solar::weather::latitudes,solar::weather::longitudes,presets,Km);
                Label(806,430,TEXT("Nächste Stadt"),18,Soft,300);
                Typeface(806,456,solarcity::name(Near),27,Snow,340,false,1);
                Label(1264,459,Num(Km,1)+TEXT(" km"),24,Snow,196,true);
            }
        }
        else if(Coords.outside) Label(806,330,TEXT("Für diesen Ort fehlen Wetterdaten. Bitte wähle eine Stadt."),19,Warn,558);
        else Label(806,330,TEXT("Breite von −90 bis 90, Länge von −180 bis 180."),19,Soft,558);
        Box(806,520,558,1,Edge);
        if(Detailed)
        {
            Chip(returnMap.x,returnMap.y,returnMap.w,returnMap.h,TEXT("Zur Europakarte"));
            Chip(coarseMap.x,coarseMap.y,coarseMap.w,coarseMap.h,TEXT("Europa · 1°"));
            Label(806,600,TEXT("Mit der Maus wählen, mit den Pfeiltasten verfeinern."),17,Soft,558);
            Label(806,629,TEXT("Koordinaten der Adresse kopieren und hier mit Strg + V einfügen."),16,Soft,558);
        }
        else
        {
            Round(806,547,18,18,3,Teal);
            Round(812,553,6,6,3,Mint);
            Label(833,544,TEXT("Deutschland · 1 km"),18,Soft,238);
            if(regionalDetail(Coords.col,Coords.row))
                Chip(zoomMap.x,zoomMap.y,zoomMap.w,zoomMap.h,TEXT("Raster öffnen"),false,true);
            else Label(1082,544,TEXT("Europa · 1°"),18,Soft,279);
            Label(806,593,TEXT("Pfeiltasten   ·   Feld wählen"),16,Soft,275);
            Label(1089,593,TEXT("Tab   ·   Eingabefeld"),16,Soft,275);
            Label(806,625,Precise?TEXT("Koordinaten der Adresse kopieren und hier mit Strg + V einfügen."):
                  TEXT("Kein lokales Raster · regionale Wetterdaten"),16,Soft,558);
        }
        const auto Apply=mapApply;
        if(Valid) Chip(Apply.x,Apply.y,Apply.w,Apply.h,TEXT("Übernehmen"),true);
        else
        {
            Round(Apply.x,Apply.y,Apply.w,Apply.h,8,Sub);
            Label(Apply.center(),Apply.mid()-11,TEXT("Übernehmen"),22,Soft,Apply.w-20,true);
        }
        return;
    }
    if(Coords.entering)
    {
        Label(76,111,TEXT("Koordinaten der Adresse kopieren und hier mit Strg + V einfügen."),19,Soft,695);
        const auto Maps=solarcity::maps,Paste=solarcity::paste;
        Chip(Maps.x,Maps.y,Maps.w,Maps.h,TEXT("Kartendienst im Browser öffnen"));
        Chip(Paste.x,Paste.y,Paste.w,Paste.h,TEXT("Koordinaten einfügen"));
        for(int I=0;I<2;++I)
        {
            const auto R=solarcity::input(I);
            const bool Focused=Coords.field==I;
            Label(R.x,R.y-32,I?TEXT("Längengrad"):TEXT("Breitengrad"),21,Focused?Mint:Snow,R.w);
            Round(R.x,R.y,R.w,R.h,8,Focused?Mint:Edge);
            Round(R.x+2,R.y+2,R.w-4,R.h-4,6,Sub);
            Hover(R.x,R.y,R.w,R.h,8);
            FString Value(UTF8_TO_TCHAR(Coords.values[I].c_str()));
            Value.ReplaceInline(TEXT("."),TEXT(","));
            if(Focused && Value.IsEmpty()) Value=TEXT("|");
            Typeface(R.x+18,R.y+12,Value,31,Snow,R.w-62,false,1);
            Label(R.x+R.w-32,R.y+12,TEXT("°"),30,Soft,28);
        }
        const bool Valid=Coords.station>=0 && !Coords.pasteError;
        if(Precise)
        {
            Typeface(76,411,TEXT("DWD · 1 km · Monatswerte"),28,Mint,655,false,1);
            RadiationTotals(76,465,655);
            YearPicker();
        }
        else if(Coords.pasteError) Label(76,444,TEXT("Breite und Länge als Zahlenpaar einfügen."),21,Warn,650);
        else if(Valid)
        {
            Label(76,425,TEXT("Europa · 1°"),21,Soft,640);
            Typeface(76,455,solarcity::name(Coords.coarseStation()),35,Mint,650,false,1);
            Label(76,503,Position(Coords.coarseStation()),20,Soft,650);
            Label(76,549,TEXT("Entfernung"),21,Soft,302);
            Label(554,543,Num(Coords.coarseDistance(),1)+TEXT(" km"),27,Snow,342,true);
        }
        else if(Coords.outside) Label(76,444,TEXT("Für diesen Ort fehlen Wetterdaten. Bitte wähle eine Stadt."),21,Warn,650);
        else Label(76,444,TEXT("Breite von −90 bis 90, Länge von −180 bis 180."),21,Soft,650);
        if constexpr(solar::weather::cityCount>solarcity::presets)
            Label(76,591,Precise?TEXT("Tagesverlauf und Temperatur aus dem Regionsmodell."):
                  Valid?TEXT("Kein lokales Raster · regionale Wetterdaten"):TEXT("Westen und Süden mit Minuszeichen eingeben."),18,Soft,655);
        const auto Apply=solarcity::apply;
        if(Valid) Chip(Apply.x,Apply.y,Apply.w,Apply.h,TEXT("Übernehmen"),true);
        else
        {
            Round(Apply.x,Apply.y,Apply.w,Apply.h,8,Sub);
            Label(Apply.center(),Apply.mid()-11,TEXT("Übernehmen"),22,Soft,Apply.w-20,true);
        }
        for(int I=0;I<12;++I)
        {
            const auto R=solarcity::key(I);
            const auto Text=I==9?FString(TEXT("−")):I==11?FString(TEXT(",")):FString::FromInt(solarcity::keys[I]-'0');
            Round(R.x,R.y,R.w,R.h,9,Sub);
            Hover(R.x,R.y,R.w,R.h,9);
            Typeface(R.center(),R.mid()-15,Text,30,Snow,R.w-20,true,1);
        }
        const auto Erase=solarcity::erase,Clear=solarcity::clear;
        Chip(Erase.x,Erase.y,Erase.w,Erase.h,TEXT("<"));
        Chip(Clear.x,Clear.y,Clear.w,Clear.h,TEXT("Löschen"));
        return;
    }
    const auto Address=solarcity::address;
    Chip(Address.x,Address.y,Address.w,Address.h,TEXT("Adresse auf der Karte suchen"),false,true);
    Typeface(52,102,TEXT("Deutschland"),25,Snow,710,false,1);
    Typeface(52,328,TEXT("Europa · Top 20 nach Einwohnerzahl"),25,Snow,1300,false,1);
    for(int I=0;I<solarcity::total;++I)
    {
        const auto R=solarcity::tile(I);
        const int Location=solarcity::id(I);
        const bool Current=Location==Selected,Focused=P.CityChoice==I;
        const auto Fill=Current?Teal:Sub;
        Round(R.x,R.y,R.w,R.h,9,Focused?Mint:Fill);
        if(Focused) Round(R.x+2,R.y+2,R.w-4,R.h-4,7,Fill);
        Hover(R.x,R.y,R.w,R.h,9);
        const bool Ranked=I>=solarcity::german;
        if(Ranked) Label(R.x+23,R.y+13,FString::FromInt(I-solarcity::german+1),17,Soft,32,true);
        Typeface(R.x+(Ranked?45:16),R.y+10,solarcity::name(Location),23,Current?Mint:Snow,
            R.w-(Ranked?54:28),false,1);
        Label(R.x+16,R.y+46,Position(Location),18,Soft,R.w-30);
    }
}

#include "SolarFloorView.inl"

void ASolarHUD::Menu(const ASolarPawn& P)
{
    using namespace solarui;
    using namespace solarfront;
    using Page=ASolarPawn::Page;
    if(P.Front==Page::Home) {Home(P); return;}
    if(P.Front==Page::Equipment && solarwidth::active)
    {
#include "SolarWidthPanel.inl"
        return;
    }
    if(P.Front==Page::Equipment && solaradvice::ui.view!=solaradvice::Screen::Off)
    {
#include "SolarAdvisorPanel.inl"
        return;
    }
    const auto& InteriorPlan=P.Session.houseEdit;
    if(InteriorPlan.active && InteriorPlan.page>=2 && !InteriorPlan.tools.preview)
    {
        const auto& Lot=P.Session.cfg;
        const solar::FloorDrawing Map(Lot.design,InteriorPlan.tools.view);
        ArrayMap(Lot,InteriorPlan.tools.technical,-LeftMargin/Unit,-TopMargin/Unit,
                 1440+LeftMargin*2/Unit,810+TopMargin*2/Unit,1,0,0,float(Map.scale),Map.px(0.),
                 .5f*(Map.top+Map.py(solar::apartment::front)));
    }
    else Shade(-LeftMargin/Unit,-TopMargin/Unit,712+LeftMargin/Unit,810+TopMargin*2/Unit,rgb(0x10283a,.34f),rgb(0x10283a,0.f));
    const bool Shop=P.Front==Page::Wallet;
    const bool First=P.Front==Page::Location;
    const auto& B=P.Session.cfg;
    const auto& C=P.Profile;
    const int Level=int(B.site);
    const bool Locked=B.park()?!C.parkReady():P.CareerMode && Level>C.unlocked();
    const auto Mode=B.park()?TEXT("Solarpark"):P.CareerMode?TEXT("Herausforderung"):TEXT("Freies Spiel");
    // Back arrow and mode share one white pill, as on the mock. White text
    // straight on the sky was hard to read in bright weather.
    {
        const bool Picks=P.Front==Page::Equipment && !P.CareerMode && solaradvice::ui.canReturnToPicks(B);
        const FString ModeName=Local(Shop?TEXT("Zurück"):Picks?TEXT("Zur Auswahl"):Mode);
        const float ModeWide=Picks?solarjourney::toPicks.w-back.w-26:FMath::Min(First||Shop?300.f:190.f,FaceWidth(ModeName,21,1));
        Round(back.x,back.y+3,back.w+ModeWide+26,back.h+2,26,rgb(0x1e3c5a,.10f));
        Round(back.x,back.y,back.w+ModeWide+26,back.h,24,Ink);
        Hover(back.x,back.y,Picks?solarjourney::toPicks.w:back.w,back.h,24);
        Arrow(back.center()+2,back.mid(),9,Snow,true);
        DrawFace(back.x+back.w+6,back.mid()-10.5f,ModeName,21,Snow,ModeWide,false,1);
    }
    if(Shop) {Wallet(P);return;}
    Box(sheet.x,sheet.y,sheet.w,sheet.h,Ink);
    const bool HousePlan=P.Session.houseEdit.active;
    if(!HousePlan)
    {
        Box(76,134,25,3,Gold);
        Typeface(112,126,First?TEXT("STANDORT"):TEXT("AUSSTATTUNG"),17,Soft,251,false,1);
        Typeface(75,144,First?(P.CareerMode?TEXT("Dein Auftrag"):TEXT("Dein Zuhause")):
            B.park()?TEXT("Dein erstes Solarfeld"):TEXT("Deine Solaranlage"),39,Snow,390,false,1);
    }
    auto Pick=[&](solarfront::Rect R,const FString& Name,bool On,bool Faded)
    {
        Round(R.x,R.y,R.w,R.h,12,On?Teal:Faded?Panel:Sub);
        if(On) Box(R.x+12,R.y+R.h-3,R.w-24,3,Mint);
        if(!Faded) Hover(R.x,R.y,R.w,R.h,12);
        Typeface(R.center(),R.mid()-10.2f,Name,19,Faded?Soft:On?Mint:Snow,R.w-15,true,On?1:0);
    };
    auto Input=[&](solarfront::Rect R,int Index,const TCHAR* Caption,FString Value,bool Fixed=false)
    {
        const bool On=P.Row==Index && !Fixed;
        FaceTracking=95;
        DrawFace(R.x+1,R.y-21,SolarShout(Local(Caption)),13.5f,On?Mint:Soft,R.w-3,false,1);
        FaceTracking=0;
        Round(R.x,R.y,R.w,R.h,12,On?Teal:Fixed?Panel:Sub);
        if(On) Box(R.x+12,R.y+R.h-3,R.w-24,3,Mint);
        if(!Fixed) Hover(HotX<R.center()?R.x:R.center(),R.y,R.w*.5f,R.h,12);
        // Show the compass bearing even between two named directions.
        if(Index==4)
            DrawFace(R.center(),R.mid()-10,Local(Value)+FString::Printf(TEXT("  %03d°"),(B.headingDeg+180)%360),
                     19.5f,On?Mint:Snow,R.w-53,true,1);
        else Typeface(R.center(),R.mid()-10,Value,19.5f,On?Mint:Snow,R.w-(Fixed?14:53),true,1);
        if(!Fixed) for(int D:{-1,1})
        {
            const float X=R.center()+D*(R.w*.5f-14);
            Line(X,R.mid(),X-D*4,R.mid()-4,1.8f,On?Mint:Soft);
            Line(X,R.mid(),X-D*4,R.mid()+4,1.8f,On?Mint:Soft);
        }
    };
    if(HousePlan)
    {
#include "SolarHousePlanUI.inl"
        return;
    }
    const auto LocationBox=First?city:solarcity::equipment;
    if(First) Label(city.x+1,city.y-24,TEXT("Standort"),16.5f,P.Row==11?Mint:Soft,city.w-3);
    if(!First) Round(LocationBox.x,LocationBox.y+3,LocationBox.w,LocationBox.h+2,25,rgb(0x1e3c5a,.10f));
    Round(LocationBox.x,LocationBox.y,LocationBox.w,LocationBox.h,First?12.f:23.f,First?P.Row==11?Teal:Sub:Ink);
    Hover(LocationBox.x,LocationBox.y,LocationBox.w,LocationBox.h,First?12.f:23.f);
    Typeface(LocationBox.x+12,LocationBox.mid()-10,solarcity::place(B.city,B.localWeather),20,Snow,LocationBox.w-45,false,1);
    Arrow(LocationBox.x+LocationBox.w-18,LocationBox.mid(),7,Mint);
    if(First)
    {
        Compass(P);
        if(!P.CareerMode)
        {
            const auto H=B.house();
            const double W=H.halfWidth*.02,D=(H.back-H.front)*.01;
            const bool TiltControl=B.tiltAdjustable(B.site);
            Box(992,560,400,B.canTrimGarden() || TiltControl?234.f:165.f,Ink);
            Label(1013,582,TEXT("Grundfläche"),19,Soft,117);
            Typeface(1138,577,Num(W*D,1)+TEXT(" m²"),28,Mint,107,false,1);
            Pick(shellReset,TEXT("Standard"),false,!(B.widthStep||B.depthStep||B.gardenCut()));
            Input(shellWidth,12,TEXT("Hausbreite"),Num(W,2)+TEXT(" m"));
            Input(shellDepth,13,TEXT("Haustiefe"),Num(D,2)+TEXT(" m"));
            if(B.canTrimGarden())
                Input(gardenDepth,14,TEXT("Vorgartentiefe"),Num((H.front-B.gardenEdge())*.01,2)+TEXT(" m"));
            if(TiltControl)
                Input(locationTilt(B.canTrimGarden()),8,TEXT("Neigung"),FString::Printf(TEXT("%d°"),B.mountTilt(B.site)));
        }
        if(P.CareerMode)
        {
            for(int I=0;I<6;++I)
            {
                const bool Future=I>C.unlocked();
                const auto Name=FString::Printf(TEXT("%02d   %s"),I+1,Sites[I]);
                const auto R=job(I);
                Pick(R,Name,I==Level,Future);
                if(C.best[I]>0) Round(R.x+10,R.mid()-3,6,6,3,Mint);
                else if(Future)
                {
                    const float X=R.x+R.w-17,Y=R.mid()-5;
                    Round(X,Y+3,9,8,2,Soft);
                    Line(X+2,Y+3,X+2,Y-1,1.6f,Soft);
                    Line(X+2,Y-1,X+7,Y-1,1.6f,Soft);
                    Line(X+7,Y-1,X+7,Y+3,1.6f,Soft);
                }
            }
        }
        else
        {
            constexpr const TCHAR* Styles[]={TEXT("Einfamilienhaus"),TEXT("Etagenwohnung"),TEXT("Doppelhaus"),TEXT("Bungalow")};
            for(int I=0;I<4;++I) Pick(house(I),Styles[I],homes[I]==B.style(),false);
        }
        const TCHAR* Dir[]={TEXT("Süd"),TEXT("Südwest"),TEXT("West"),TEXT("Nordwest"),TEXT("Nord"),TEXT("Nordost"),TEXT("Ost"),TEXT("Südost")};
        Input(place,2,TEXT("Montageort"),Sites[Level],P.CareerMode || B.style()==1 || B.style()==4);
        Input(height,3,TEXT("Traufhöhe"),Num(B.house().edgeZ*.01,2)+TEXT(" m"));
        Input(heading,4,TEXT("Hausausrichtung"),Dir[((B.headingDeg+22)/45)%8]);
        Label(76,473,TEXT("Projektbudget"),18.5f,Snow,196);
        Typeface(402,465,Euros(P.Session.budgetCents).Replace(TEXT(",00"),TEXT("")),30,Mint,124,true,1);
        const float T=FMath::Clamp(float(P.Session.budgetCents-solar::minBudget)/(solar::baseBudget-solar::minBudget),0.f,1.f);
        const float Grip=funds.x+6.f+T*(funds.w-12.f);
        Round(funds.x,funds.mid()-3,388,6,3,Sub);
        Round(funds.x,funds.mid()-3,Grip-funds.x,6,3,Mint);
        if(P.Row==9 || funds.hit(HotX,HotY)) Round(Grip-13,funds.mid()-13,26,26,13,Teal);
        Round(Grip-8,funds.mid()-8,16,16,8,Mint);
        Box(76,538,388,1,Edge);
        if(P.Row==10) Round(block.x,block.y,block.w,block.h,7,Teal);
        Hover(block.x,block.y,block.w,block.h,7);
        Label(82,566,TEXT("Umgebung anzeigen"),20,Snow,270);
        Round(395,565,52,24,12,B.emptyLot?Soft:Mint);
        Round(B.emptyLot?398:426,568,18,18,9,Ink);
        // Two sceneries on top of the village. A second click on the lit
        // one returns to the village as built.
        if(!P.CareerMode)
        {
            const TCHAR* Sceneries[]={TEXT("Lindenallee"),TEXT("Streuobstwiese")};
            for(int I=0;I<2;++I) Pick(scenery(I),Sceneries[I],!B.emptyLot && P.SurroundingsKind()==I+1,B.emptyLot);
        }
        if(P.CareerMode) Label(77,610,C.best[Level]?Medals[Level]:Locked?TEXT("Noch gesperrt"):TEXT("Auftrag verfügbar"),16.5f,Locked?Warn:Mint,385);
    }
    else
    {
        Input(panel,5,solar::flexkit::spare(B)?TEXT("1 montiert · 1 Reserve"):TEXT("Solarmodul"),Modules[B.panel],B.fence());
        Input(count,7,B.park()?TEXT("Mustermodule"):TEXT("Anzahl"),FString::Printf(TEXT("%d   ·   %d Wp"),B.count,B.count*B.watts()),B.park());
        Input(angle,8,TEXT("Neigung"),FString::Printf(TEXT("%d°"),B.mountTilt(B.site)),!B.tiltAdjustable(B.site));
        if(!B.park())
        {
            const auto& R=equipmentRear;
            const bool Available=B.rearApplicable(),On=Available && B.rearEnabled;
            Round(R.x,R.y,R.w,R.h,12,Available && P.Row==15?Teal:Ink);
            if(Available) Hover(R.x,R.y,R.w,R.h,12);
            constexpr float statusWidth=158.f, inset=15.f, gap=16.f;
            const float statusLeft=R.w-inset-statusWidth;
            Typeface(R.x+inset,R.mid()-10,TEXT("Rückseitenertrag"),19,Available?Snow:Soft,Available?277.f:statusLeft-inset-gap,false,1);
            if(!Available) Label(R.x+statusLeft+statusWidth*.5f,R.mid()-9,solar::energy::bifaciality(B.panel,B.watts())>0.?TEXT("Rückseite verdeckt"):TEXT("Nur Vorderseite"),17,Soft,statusWidth,true);
            else
            {
                Round(R.x+R.w-68,R.mid()-12,52,24,12,On?Mint:Soft);
                Round(R.x+R.w-(On?41:65),R.mid()-9,18,18,9,Ink);
            }
        }
        const DeviceMenu Choices(B.count,B.hybrid(false),B.flexUnit());
        const auto DeviceLabel=B.unit==21?FString(TEXT("Huawei 15 kW + LUNA 13,8 kWh")):DeviceName(B);
        const auto Heading=FString::Printf(TEXT("Wechselrichter oder Speicher   ·   %d / %d"),
            Choices.slot(B.unit)+1,Choices.size);
        Input(device,6,*Heading,DeviceLabel);
        const FString Info=B.map0()?FString::Printf(TEXT("%d kW AC   ·   %s kWp PV max.   ·   %s %% EU"),
            B.map0KW(),*Num(B.pvLimitW()*.001),*Num(solar::mapSeries::model[B.map0Index()].efficiency)):
            B.solarbankMax()?TEXT("7 kWh   ·   3 MPPT   ·   8–20 Module   ·   10 kWp"):
            B.unit==solar::hms400?TEXT("1 × 250 Wp   ·   400 VA AC   ·   1 MPPT"):
            B.nep()?TEXT("2 × 250 Wp   ·   600 VA AC   ·   2 MPPT"):
            B.hiBatteryX()?TEXT("PV 4 × 1000 W · Netz 800 W · Insel 2500 W"):
            B.sunEnergyXT()?TEXT("4 × 625 W PV   ·   800 W AC   ·   5.024 Wh"):
            B.unit==23?TEXT("4 × 750 W PV   ·   800 W AC   ·   2.400 Wh"):
            B.unit==3?TEXT("4 × 660 W PV   ·   800 W AC   ·   1.920 Wh"):
            B.groupedPV()?(B.unit==2?TEXT("4 MPPT   ·   max. 3.600 W PV"):TEXT("4 MPPT   ·   max. 5.000 W PV")):
            B.huawei()?TEXT("15 kW AC   ·   max. 22,5 kWp PV"):
            !B.needsMeter()?TEXT("Spielmodell   ·   insgesamt 800 W AC"):TEXT("Montagesystem");
        Label(77,462,Info,17,B.hiBatteryX() || B.solarbankMax() || B.sunEnergyXT() || B.groupedPV() || B.huawei() || !B.needsMeter()?Mint:Soft,385);
        Label(77,492,B.park()?TEXT("Danach 600 Module je PV-Feld"):Mounts[Level],19,Snow,382);
        if(B.count>=1)
        {
            Box(1009,491,378,B.count>=4?160:87,Ink);
            if(Choices.shortcut[6]>=0) Label(1024,502,FString::Printf(TEXT("%d Module"),B.count),18,Snow,106);
            else Label(1024,502,B.count==1?FString(TEXT("Schnellwahl   ·   1 Modul")):
                FString::Printf(TEXT("Schnellwahl   ·   %d Module"),B.count),18,Snow,344);
            for(int K=0;K<DeviceMenu::shortcutCount;++K)
            {
                const int Id=Choices.shortcut[K];
                if(Id<0) continue;
                const TCHAR* Title=Id==26?TEXT("MAP0"):Id==27?TEXT("+ LUNA 6,9 kWh"):
                    Id==28?TEXT("+ LUNA 13,8 kWh"):Id==29?TEXT("+ LUNA 20,7 kWh"):
                    Id==solar::solarbankMaxUnit?TEXT("SOLIX MAX"):
                    Id==solar::hms400?TEXT("HMS-400-1T"):Id==solar::bdm600x?TEXT("BDM-600X"):
                    Id==24?TEXT("500 PRO"):Id==23?TEXT("2400 Pro"):Id==3?TEXT("800 Pro 2"):
                    Id==22?TEXT("SXT 500"):Id==4?TEXT("Pro 4"):Id==16?TEXT("STREAM 5000"):Id==2?TEXT("Solarbank 3"):
                    Id==18?TEXT("2 × HMS-2000"):Id==19?TEXT("800 + 2000"):Id==17?TEXT("HMS-2000"):
                    Id==20?TEXT("Huawei 15 kW"):Id==21?TEXT("Huawei + LUNA"):Id>=12?TEXT("HIT + 10 kWh"):TEXT("Hoymiles HIT");
                Pick(stationChoice(K,B.count),Title,B.unit==Id,false);
            }
            if(B.count>8 && B.count<12)
                Label(1024,580,TEXT("HIT über die Pfeile am Gerätefeld"),17,Soft,343);
            const bool SxtParallel=B.sunEnergyXT() && B.groupedPV();
            if(B.count>=4) Label(1024,622,B.solarbankMax()?TEXT("4,6 kW · Festanschluss durch Fachbetrieb"):
                SxtParallel?TEXT("Nur im Spiel · Stromgrenze am Y prüfen"):
                B.groupedPV()?solarbranch::notice(B.branchPairs(3)>0):
                B.dualHMS()?TEXT("Zwei Mikrowechselrichter · ohne Zähler"):
                B.map0()?TEXT("HIT und MB0 über die Pfeile am Gerätefeld"):
                B.unit==21?TEXT("LUNA2000-14-S1   ·   13,8 kWh"):TEXT("Alle Modelle über die Pfeile am Gerätefeld"),
                16,B.solarbankMax() || SxtParallel || B.branchPairs(3)?Warn:B.groupedPV()?Mint:Soft,345);
        }
        if(B.needsMeter())
        {
            const auto SensorPrice=solar::meterprice::initial(B);
            const FString SensorNote=SensorPrice.open?Local(TEXT("Zählerpreis offen · Kosten unvollständig")):
                SensorPrice.separate()?FString(TEXT("Smart Meter   + "))+Euros(SensorPrice.separate()):
                FString(TEXT("Smart Meter inklusive"));
            const bool OutOfStock=SensorPrice.separate() && !solar::meterprice::retail(B.meterId).available;
            Label(77,528,OutOfStock?SensorNote+TEXT("   ·   ")+Local(TEXT("Ausverkauft")):SensorNote,
                17,SensorPrice.open || OutOfStock?Warn:Mint,382);
            Label(77,553,MeterName(B),20,Snow,382);
        }
        const auto Coins=FString::Printf(TEXT("Münzen einlösen    ·    %d"),C.coins);
        Hover(unlock.x,unlock.y,unlock.w,unlock.h);
        Coin(87,603,8,CoinGold);
        Label(105,593,Coins,18,CoinGold,319);
        Arrow(448,603,7,CoinGold);
        if(B.solarbankMax())
        {
            Round(760,653,627,37,8,Ink);
            Label(1073,661,B.maxWallMount()?TEXT("Am Wandsockel sind bis zu 3 BP7000 möglich"):
                TEXT("Auf dem Boden oder auf einem geeigneten Sockel aufstellen"),17,Mint,597,true);
        }
        InvestmentPreview(P);
    }
    if(First && !P.CareerMode)
    {
        Pick(quickHouse,TEXT("Direkt starten"),false,false);
        Round(customHouse.x,customHouse.y,customHouse.w,customHouse.h,10,Gold);
        Hover(customHouse.x,customHouse.y,customHouse.w,customHouse.h,10);
        Typeface(customHouse.x+13,customHouse.mid()-11,TEXT("Haus gestalten"),20,OnFill,155,false,1);
        Arrow(customHouse.x+customHouse.w-23,customHouse.mid(),7,OnFill);
        if(!P.SaveOk) Label(69,733,TEXT("Spielstand nicht verfügbar"),18,Mint,395);
        return;
    }
    const bool Blocked=First && Locked;
    Round(go.x,go.y,go.w,go.h,11,Blocked?Sub:Gold);
    if(!Blocked) Hover(go.x,go.y,go.w,go.h,11);
    const auto Action=Blocked?TEXT("Auftrag gesperrt"):First?(P.CareerMode?TEXT("Module auswählen"):TEXT("Haus bearbeiten")):TEXT("Anlage planen");
    Typeface(go.x+17,go.mid()-12,Action,22,Blocked?Soft:Ink,313,false,1);
    if(!Blocked) Arrow(go.x+go.w-28,go.mid(),8,OnFill);
    if(!P.SaveOk) Label(69,733,TEXT("Spielstand nicht verfügbar"),18,Mint,395);
}

void ASolarHUD::Designer(const ASolarPawn& PlayerView)
{
    using namespace solarui;
    const auto& G=PlayerView.Session;
    const auto& B=G.cfg;
    if(G.houseEdit.tools.outlet.active)
    {
        const auto& ACPicker=G.houseEdit.tools.outlet;
        const bool ACPreview=false;
#include "SolarOutletPanel.inl"
    }
    const int I=G.selected;
    const bool Device=I==B.count && !G.landscaping;
    const auto Total=B.wireLength();
    const bool Ready=B.layoutOK();
    const auto PVInputs=B.park()?solar::pvplan::Plan{}:G.inputPlan();
    const bool InputBlocked=PVInputs.unsafe();
    const bool ACReachable=B.park() || (G.stage!=solar::Stage::BuildPlan && !G.editedAC()) || B.acLeadsFit(B.outletAnchor());
    const bool Valid=Ready && Total>=0. && ACReachable && !InputBlocked && !G.studyMode();
    auto* PC=GetOwningPlayerController();
    if(!PC) return;
    auto Screen=[&](solar::V V)
    {
        FVector2D P=FVector2D::ZeroVector;
        if(!PC->ProjectWorldLocationToScreen(FVector(V.x,V.y,V.z),P)) return FVector2D(-300,-300);
        return FVector2D((P.X-LeftMargin)/Unit,(P.Y-TopMargin)/Unit);
    };
    auto Tag=[&](solar::V Position,const FString& Name,bool Active,float W)
    {
        const auto Point=Screen(Position);
        const float X=float(Point.X),Y=float(Point.Y);
        if(X<-W || X>1440.f+W || Y<-36.f || Y>846.f) return;
        Box(X-W*.5f,Y-17,W,34,Active?(Valid?Gold:Warn):Ink);
        Label(X,Y-10,Name,19,Active?OnAccent:Snow,W-5,true);
    };
    auto Footprint=[&](const solar::Build& Preview,int Index,auto Tone)
    {
        const double H=Preview.panelHeight(Index)*.5, W=Preview.panelWidth(Index)*.5;
        const FVector2D Corners[]={Screen(Preview.local(Index,-H,-W,1.)),Screen(Preview.local(Index,-H,W,1.)),
            Screen(Preview.local(Index,H,W,1.)),Screen(Preview.local(Index,H,-W,1.))};
        for(int K=0;K<4;++K)
        {
            const auto P=Corners[K],Q=Corners[(K+1)%4];
            if(P.X==-300. || Q.X==-300.) continue;
            Line(float(P.X),float(P.Y),float(Q.X),float(Q.Y),4.f,OnAccent);
            Line(float(P.X),float(P.Y),float(Q.X),float(Q.Y),2.3f,Tone);
        }
    };
    // Show the rest of the full surface without adding unconnected
    // modules to the quote, the wiring, the save or the energy model.
    const auto& Filled=PlayerView.PlanCapacity;
    if(Filled.count>B.count && !Device && !G.landscaping && !G.wiring)
    {
        auto Preview=B;
        for(int K=B.count;K<Filled.count;++K)
        {
            const auto Place=Filled.slots[K];
            Preview.locatePanel(0,Place.u,Place.v,Place.turned);
            Footprint(Preview,0,Mint);
        }
    }
    // A blocked pointer can pass over occupied rails. Show the requested
    // footprint, but never move the actual module into an invalid position.
    if(const auto* Motion=PlayerView.PanelMovement(); G.freePlay && Motion && Motion->panel==I &&
       I>=0 && I<B.count && !G.landscaping && !G.wiring && !solar::Build::indoor(PlayerView.PlanningFace))
    {
        auto Preview=B;
        if(Motion->blocked) Preview.pose[I]=Motion->wanted;
        Footprint(Preview,I,Motion->blocked?Warn:Motion->snapped?Mint:Gold);
    }
    const auto WireOwner=G.wiring?solar::routing::downlead(B,I):I;
    if(G.wiring)
    {
        const auto Floor=PlayerView.PlanningFace;
        const bool Indoor=B.indoor(Floor);
        const int Input=G.leadPort(I);
        auto Trace=[&](const solar::Wire& Path,bool Selected,bool Main)
        {
            const auto Color=!Path.valid?Warn:Selected?(Main?Gold:Mint):Soft;
            for(int J=1;J<Path.size;++J)
            {
                if(Indoor?(Path.indoorFrom<0 || J<=Path.indoorFrom):(Path.indoorFrom>=0 && J>Path.indoorFrom)) continue;
                const auto A=Screen(Path.points[J-1]),Z=Screen(Path.points[J]);
                if(A.X==-300. || Z.X==-300.) continue;
                Line(float(A.X),float(A.Y),float(Z.X),float(Z.Y),Selected?(Main?4.f:3.f):1.f,Color);
            }
        };
        // Highlight the whole string on MAX and the shared trunk on Y inputs.
        for(int K=0;K<B.count;++K)
        {
            const int Port=G.leadPort(K);
            const bool Shared=B.branchCount(Port)>1;
            if(Indoor && !B.endsIndoors(K)) continue;
            if(!Indoor || !Shared) Trace(B.route(K),K==I || ((Shared || B.solarbankMax()) && Port==Input),false);
            if(Shared && B.branchLead(Port)==K) Trace(B.trunk(Port),Port==Input,true);
        }
        if(!Indoor && B.groupedPV()){
            solarbranch::WireTags RouteLabels;
            for(int K=0;K<B.count;++K){
                const auto Point=Screen(B.center(K));
                RouteLabels.add(float(Point.X),float(Point.Y));
            }
            if(!B.indoor(B.unitAnchor().face)){
                const auto Point=Screen(B.unitAt(0.,0.,35.));
                RouteLabels.add(float(Point.X),float(Point.Y));
            }
            // Give the selected Y first choice, keeping all labels clear
            // of module numbers even if the junction is under a panel.
            for(int K=0;K<4;++K){
                const int Port=(Input+K)%4;
                if(B.branchCount(Port)<2)continue;
                const auto At=Screen(B.branchPoint(Port));
                solarbranch::WireTags::Point Position{};
                if(!RouteLabels.place({float(At.X),float(At.Y)},Position))continue;
                const auto Tone=Port==Input?Gold:Mint;
                Line(float(At.X),float(At.Y),Position.x,Position.y,2.f,Tone);
                Box(Position.x-17,Position.y-17,34,34,Port==Input?Gold:Ink);
                Label(Position.x,Position.y-10,FString::Printf(TEXT("Y%d"),Port+1),19,Port==Input?OnAccent:Tone,30,true);
            }
        }
        for(int J=0;J<B.lines[I].bends;++J)
        {
            if(Indoor?B.lines[I].via[J].face!=Floor:B.indoor(B.lines[I].via[J].face)) continue;
            const auto P=Screen(B.bendPoint(I,J));
            Box(float(P.X)-10,float(P.Y)-10,20,20,Ink);
            Box(float(P.X)-6,float(P.Y)-6,12,12,G.handle==J?Mint:Gold);
        }
    }
    if(G.landscaping)
    {
        const bool RoofBrush=G.brush>=solar::Item::Chimney;
        for(int K=0;K<B.items;++K)
        {
            const auto& D=B.decor[K];
            if(RoofBrush==D.rooftop()) Tag(B.surface(D.at),FString::FromInt(K+1),G.prop==K,34.f);
        }
    }
    else
    {
        for(int K=0;K<B.count && !solar::Build::indoor(PlayerView.PlanningFace);++K)
        {
            // Only the selected cable needs the input number. Wider chips
            // would touch each other on a 10-module row.
            if(K!=I) Tag(B.center(K),FString::FromInt(K+1),false,B.large()?29.f:36.f);
        }
        if(!Device && I>=0 && I<B.count && !solar::Build::indoor(PlayerView.PlanningFace))
            Tag(B.center(I),FString::FromInt(I+1),true,36.f);
        if(!B.indoor(B.unitAnchor().face) || Device) Tag(B.unitAt(0.,0.,35.),TEXT("U"),Device,36.f);
    }
    using namespace solarfront;
    const bool Draft=!G.paid && G.stage==solar::Stage::BuildPlan;
    const int Mode=G.landscaping?3:G.wiring?2:Device?1:0;
    auto Button=[&](solarfront::Rect R,const FString& Name,bool On=false)
    {
        Round(R.x,R.y,R.w,R.h,6,On?Teal:Sub);
        if(On) Box(R.x+8,R.y+R.h-3,R.w-16,3,Mint);
        if(!PlayerView.PlanHelp) Hover(R.x,R.y,R.w,R.h,6);
        Typeface(R.center(),R.mid()-10.2f,Name,19,On?Mint:Snow,R.w-12,true,On?1:0);
    };
    Button(help,TEXT("Steuerung"),PlayerView.PlanHelp);
    Button(restore,TEXT("Rückgängig"));
    Button(toggleScene,B.emptyLot?TEXT("Umfeld anzeigen"):TEXT("Umfeld ausblenden"));
    const bool PanelPlan=Draft && !B.park() && Mode==0;
    Button(rotateView,PanelPlan?(PlayerView.Plan2D?TEXT("3D-Ansicht"):TEXT("2D-Belegung")):TEXT("Ansicht wechseln"));
    if(Draft && !B.park() && !G.landscaping)
    {
        const auto AC=solar::houseui::outletPlan;
        const auto Place=B.design.acFloor==solar::Face::Auto?TEXT("außen"):B.outletFloor()==solar::Face::EG?TEXT("EG"):TEXT("OG");
#include "SolarACLeadLabel.inl"
        const auto Socket=B.outletAnchor();
        const auto HomeLead=B.acLead(Socket);
        const auto StoreLead=B.acStoreLead(Socket);
        const bool ShowStore=B.hasACStore() && HomeLead.allowed() &&
            (!StoreLead.allowed() || StoreLead.cents>HomeLead.cents ||
             (!HomeLead.cents && StoreLead.state==solar::aclead::State::Unavailable));
        const auto& ActiveLead=ShowStore?StoreLead:HomeLead;
        const bool FixedAC=ActiveLead.state==solar::aclead::State::Fixed;
        const auto Name=Local(FixedAC?TEXT("AC-Anschluss"):TEXT("Steckdose"))+TEXT(" · ")+Local(Place);
        const auto Prefix=ShowStore?Local(TEXT("AC-Speicher"))+TEXT(" · "):FString();
        Round(AC.x,AC.y,AC.w,AC.h,9,Ink);
        if(!PlayerView.PlanHelp) Hover(AC.x,AC.y,AC.w,AC.h,9);
        DrawFace(AC.x+13,AC.y+7,Name,18,Mint,164,false,1);
        Typeface(AC.x+183,AC.y+8,TEXT("Standort ändern"),16,Mint,129,false,1);
        Arrow(AC.x+AC.w-17,AC.y+18,6,Mint);
        DrawFace(AC.x+13,AC.y+34,Prefix+Local(ACRoute(ActiveLead))+TEXT(" · ")+Local(ACSummary(ActiveLead)),
                 17,ACReachable?Snow:Warn,AC.w-26,false,1);
        const auto Pin=solarrun::LocateSocket(PC,B,PlayerView.PlanningFace);
        if(Pin.tag.w>0 && !PlayerView.PlanHelp)
        {
            const auto& R=Pin.tag;
            const auto Tone=ACReachable?Mint:Warn;
            const float X=R.center(),Y=R.mid();
            Line(X,Y,Pin.x,Pin.y,4.f,Ink);
            Line(X,Y,Pin.x,Pin.y,2.f,Tone);
            if(Pin.edge)
            {
                const float Length=std::hypot(Pin.x-X,Pin.y-Y);
                const float DX=(Pin.x-X)/Length,DY=(Pin.y-Y)/Length;
                for(float S:{-1.f,1.f})
                {
                    const float U=Pin.x-10*DX+S*7*DY,V=Pin.y-10*DY-S*7*DX;
                    Line(Pin.x,Pin.y,U,V,6.f,Ink);
                    Line(Pin.x,Pin.y,U,V,3.f,Tone);
                }
            }
            else
            {
                Round(Pin.x-7,Pin.y-7,14,14,7,Ink);
                Round(Pin.x-4,Pin.y-4,8,8,4,Tone);
            }
            Round(R.x,R.y,R.w,R.h,11,Ink);
            Hover(R.x,R.y,R.w,R.h,11);
            Round(X-26,Y-10,20,20,10,Tone);
            for(float S:{-1.f,1.f}) Round(X-18+S*3.5f,Y-2,4,5,2,Ink);
            Typeface(X+12,Y-10,TEXT("AC"),18,Tone,29,true,1);
        }
    }
    if(!G.landscaping && (!G.wiring || B.endsIndoors(WireOwner)) && (B.has(solar::Face::EG) || B.has(solar::Face::OG)))
    {
        Box(unitLocations.x,unitLocations.y,unitLocations.w,unitLocations.h,Ink);
        Label(227,93,G.wiring?(B.branchCount(G.leadPort(I))>1?
              FString::Printf(TEXT("Hauptleitung PV %d   ·   Modul %d"),G.leadPort(I)+1,WireOwner+1):FString(TEXT("Kabelweg   ·   Ansicht wechseln"))):Device?TEXT("Gerät ziehen oder mit Pfeiltasten bewegen"):
              B.storage()>0.?TEXT("Standort für Wechselrichter und Speicher"):TEXT("Standort für den Wechselrichter"),16,Snow,360,true);
        const auto Current=G.wiring?PlayerView.PlanningFace:B.unitAnchor().face;
        const TCHAR* Locations[]={TEXT("Außen"),TEXT("Erdgeschoss"),TEXT("Obergeschoss")};
        for(int K=0;K<3;++K)
        {
            const auto Place=K==1?solar::Face::EG:solar::Face::OG;
            const auto R=unitLocation(K);
            if(K==0 || (B.has(Place) && (!G.wiring || B.unitAnchor().face==Place)))
                Button(R,Locations[K],K==0?!B.indoor(Current):Current==Place);
            else Label(R.center(),R.mid()-8,Locations[K],16,Soft,R.w-12,true);
        }
    }
    Box(designBox.x,designBox.y,designBox.w,designBox.h,Ink);
    const TCHAR* Groups[]={TEXT("Module"),TEXT("Technik"),TEXT("Leitungen"),TEXT("Umgebung")};
    const TCHAR* Actions[]={TEXT("Module platzieren"),TEXT("Gerät platzieren"),TEXT("Kabel verlegen"),TEXT("Umgebung gestalten")};
    if(PanelPlan && I>=0 && I<B.count && B.tiltAdjustable(B.panelSite(I)))
    {
        Typeface(56,173,Actions[Mode],22,Snow,planRear.w,false,1);
        const bool Available=B.rearApplicable(),On=Available && B.rearEnabled;
        if(Available && !PlayerView.PlanHelp) Hover(planRear.x,planRear.y,planRear.w,planRear.h,7);
        Typeface(planRear.x,planRear.mid()-8,TEXT("Rückseitenertrag"),16,Available?Snow:Soft,planRear.w-43,false,1);
        Round(planRear.x+planRear.w-38,planRear.mid()-9,36,18,9,On?Mint:Available?Soft:Sub);
        Round(planRear.x+planRear.w-(On?18:36),planRear.mid()-7,14,14,7,Ink);
        const auto& R=planTilt;
        Round(R.x,R.y,R.w,R.h,9,Sub);
        if(!PlayerView.PlanHelp) Hover(HotX<R.center()?R.x:R.center(),R.y,R.w*.5f,R.h,9);
        Label(R.center(),R.y+4,TEXT("Neigung"),15,Soft,R.w-33,true);
        Typeface(R.center(),R.y+21,FString::Printf(TEXT("%d°"),B.mountTilt(B.panelSite(I))),21,Mint,R.w-43,true,1);
        Arrow(R.x+15,R.mid(),6,Mint,true);
        Arrow(R.x+R.w-15,R.mid(),6,Mint);
    }
    else Typeface(56,180,Actions[Mode],33,Snow,341,false,1);
    // One bank of tabs, with a persistent marker under the active tool.
    Box(tool(0).x,tool(0).y,341,85,Panel);
    Box(tool(0).x+170,tool(0).y+7,1,71,Edge);
    Box(tool(0).x+10,tool(0).y+42,321,1,Edge);
    for(int K=0;K<4;++K)
    {
        const auto R=tool(K);
        if(K==Mode) Button(R,Groups[K],true);
        else
        {
            if(!PlayerView.PlanHelp) Hover(R.x,R.y,R.w,R.h,6);
            Label(R.center(),R.mid()-10,Groups[K],19,Snow,R.w-12,true);
        }
    }
    FString Name,Hint,Left,Right;
    if(G.landscaping)
    {
        Name=Objects[int(G.brush)];
        Hint=G.prop<0?TEXT("Klick zum Setzen"):FString::Printf(TEXT("Objekt %d von %d"),G.prop+1,B.items);
        Left=TEXT("Weiter"); Right=TEXT("Entfernen");
    }
    else if(G.wiring)
    {
        const auto Path=B.route(I);
        Name=B.solarbankMax()?FString::Printf(TEXT("String %d · Modul %d"),G.leadPort(I)+1,I+1):
            B.separateRacks()?FString::Printf(TEXT("Modul %d · Gerät %d · PV %d"),I+1,B.stationFor(I)+1,B.inputFor(I)+1):
            B.groupedPV()?FString::Printf(TEXT("Modul %d · PV-Gruppe %d"),I+1,G.leadPort(I)+1):
            FString::Printf(TEXT("Modul %d   ·   Eingang %d"),I+1,B.lines[I].port+1);
        const int Ways=B.branchCount(G.leadPort(I));
        const auto Length=Path.valid?Num(Path.cm*.01,2)+TEXT(" m"):FString(TEXT("Weg blockiert"));
        if(Ways>1){
            const auto Main=B.trunk(G.leadPort(I));
            Hint=!Path.valid || !Main.valid?FString(TEXT("Leitungsweg blockiert")):
                FString::Printf(TEXT("Zum Y %s   ·   Hauptleitung %s m"),*Length,*Num(Main.cm*.01,2));
        }else Hint=FString::Printf(TEXT("%s   ·   %d / 3 Wegpunkte"),*Length,B.lines[I].bends);
        Left=TEXT("Optimieren"); Right=TEXT("Punkt löschen");
    }
    else if(Device)
    {
        Name=Surfaces[int(B.unitAnchor().face)];
        const auto Contact=B.surface(B.unitAnchor());
        Hint=B.indoor(B.unitAnchor().face)?
            FString::Printf(TEXT("Grundriss   %s × %s m   ·   %s / %s m"),
                *Num(B.design.roomWidth*.01,2),*Num(B.design.roomDepth*.01,2),
                *Num((Contact.x-B.house().front-solar::apartment::front)*.01,2),*Num(Contact.y*.01,2)):
            FString::Printf(TEXT("Position   %s / %s m    ·    Höhe %s m"),*Num(Contact.x*.01,2),*Num(Contact.y*.01,2),*Num(Contact.z*.01,2));
        Left=TEXT("Wege kürzen"); Right=TEXT("Kabel verlegen");
    }
    else
    {
        Name=FString::Printf(TEXT("Modul %d von %d"),I+1,B.count);
        const double Height=B.vertical()?B.center(I).z-B.deck(0.):B.center(I).x;
        Hint=FString::Printf(TEXT("Position   %.0f / %.0f cm    ·    %d°"),
            Height,B.across(I),B.panelBallast(I)?B.angle(I):int(B.panelTilt(I)));
        if(const auto* Motion=PlayerView.PanelMovement(); G.freePlay && Motion && Motion->panel==I)
        {
            if(Motion->blocked) Hint=B.large() && B.tile()?TEXT("Weiter zur freien Reihe ziehen"):TEXT("Kein Platz an dieser Stelle");
            else if(Motion->snapped) Hint=TEXT("Eingerastet   ·   Umschalt zum Lösen");
            else if(Motion->fine) Hint=FString::Printf(TEXT("Frei   ·   %s / %s cm"),*Num(Height,1),*Num(B.across(I),1));
        }
        if(PanelPlan && Filled.count>0)
        {
            // Surface count and power while the fill is shown. The reason
            // for a smaller layout stays next to it.
            const int Surface=FMath::Max(Filled.surface,Filled.count);
            if(B.count>=Surface) Hint=FString::Printf(TEXT("Fläche: %d Module · %s kWp"),Surface,*Num(Surface*B.watts()*.001,1));
            else if(B.count>=B.maxCount()) Hint=FString::Printf(TEXT("Fläche: %d Module · Höchstens %d je Anlage"),Surface,B.count);
            else Hint=FString::Printf(TEXT("Fläche: %d Module · Mit Gerät: %d"),Surface,B.count);
        }
        Left=PanelPlan?TEXT("90° drehen"):B.ballast()?TEXT("− 15° drehen"):TEXT("Links anlegen");
        Right=PanelPlan?TEXT("Fläche füllen"):B.ballast()?TEXT("+ 15° drehen"):TEXT("Rechts anlegen");
    }
    FString Part=Device?DeviceName(B):FString(G.landscaping?TEXT("Objekt wählen"):Modules[B.panel]);
    if(G.landscaping && G.prop>=0 && G.prop<B.items && B.decor[G.prop].tree())
    {
        Part=TEXT("L + links ziehen   ·   Baum skalieren");
        const auto& Tree=B.decor[G.prop];
        Hint=FString::Printf(TEXT("%s m    ·    %d %%"),*Num(Tree.height()*.01,1),Tree.scalePct);
    }
    if(!B.park() && !Device && !G.landscaping && I>=0 && I<B.count)
    {
        const int Group=solarpvtext::Focus(PVInputs,I);
        if(G.wiring || InputBlocked || PVInputs.limited() || PVInputs.unknown())
            Part=solarpvtext::Detail(PVInputs,Group);
    }
    if(G.wiring && B.branchCount(G.leadPort(I))>1)
        Part=FString::Printf(TEXT("%s %d/3 · "),WireOwner==I?TEXT("Hauptleitung"):TEXT("Zum Y"),B.lines[I].bends)+Part;
    if(G.canStudy() && I<2)
    {
        Name=G.studyMode()==1?TEXT("2S · In Reihe"):G.studyMode()==2?TEXT("2P · Parallel"):TEXT("1 × 1 · MPPT");
        Hint=TEXT("J · Vorschau 1 / 2S / 2P");
    }
    Label(57,330,Part,17,Soft,340);
    Button(minus,TEXT("")); Button(plus,TEXT(""));
    Arrow(minus.center(),minus.mid(),7.4f,Snow,true); Arrow(plus.center(),plus.mid(),7.4f,Snow);
    Typeface(226,360,Name,27,Snow,239,true,1);
    Label(226,399,Hint,17.5f,Soft,335,true);
    if(PanelPlan)
    {
        // Rotate and fill are the two things people look for here: real
        // buttons with their keys, the fill in the accent tint.
        const auto Turn=adjust(0),Fill=adjust(1);
        Chip(Turn.x,Turn.y,Turn.w,Turn.h,Local(Left)+TEXT("  ·  T"),false,false);
        Chip(Fill.x,Fill.y,Fill.w,Fill.h,Local(Right)+TEXT("  ·  M"),false,true);
    }
    else { Button(adjust(0),Left); Button(adjust(1),Right); }
    if(B.needsMeter())
    {
        Round(meter.x,meter.y,meter.w,meter.h,9,Draft?Teal:Sub);
        const bool Switchable=Draft && B.meterSwitchable();
        if(Switchable && !PlayerView.PlanHelp) Hover(meter.x,meter.y,meter.w,meter.h);
        Label(68,490,Switchable?TEXT("Z   ·   Passende Zähler wechseln"):TEXT("Dein Zähler"),16,Mint,295);
        Label(68,512,MeterName(B),18,Snow,288);
        if(Switchable) Arrow(376,511,7,Mint);
    }
    FString Status;
    if(!ACReachable)
    {
        const auto Point=B.outletAnchor();
        const int Shorten=FMath::Max(B.acLead(Point).shortenCm(),
            B.hasACStore()?B.acStoreLead(Point).shortenCm():0);
        Status=Shorten?FString::Printf(TEXT("%d cm zu lang"),Shorten):FString(TEXT("AC-Leitung prüfen"));
    }
    else if(!Ready) Status=TEXT("Abstand und Fläche prüfen");
    else if(Total<0.) Status=TEXT("Leitung blockiert");
    else if(InputBlocked)
    {
        const int Group=solarpvtext::Focus(PVInputs);
        Status=solarpvtext::Input(PVInputs,Group)+TEXT(" · ")+solarpvtext::Advice(PVInputs,Group);
    }
    else if(!Draft && G.editedAC())
    {
#include "SolarACLeadLabel.inl"
        const auto Point=B.outletAnchor();
        const auto Line=B.acLead(Point,solar::retrofit::owns15(G));
        const auto Rack=B.hasACStore()?B.acStoreLead(Point,solar::retrofit::owns15(G,true)):solar::aclead::Result{};
        const bool ShowRack=B.hasACStore() && (Rack.cents>Line.cents ||
            (!Line.cents && Rack.state==solar::aclead::State::Unavailable));
        const auto& Active=ShowRack?Rack:Line;
        Status=FString(ShowRack?TEXT("AC-Speicher "):TEXT("AC "))+ACRoute(Active)+TEXT(" · ")+ACSummary(Active);
    }
    else
    {
        Status=Num(Total*.01,2)+TEXT(" m Kabel");
        const solar::energy::InputYear* Loss=nullptr;
        const auto* Year=B.park()?nullptr:solarreturns::PlanningYear(PlayerView,Loss);
        if(Loss && Loss->discourage())
            Status=TEXT("Nicht empfohlen · ")+solarpvtext::Loss(*Loss);
        else if(Loss && G.wiring && (PVInputs.limited() || Loss->lost()>.001))
            Status+=TEXT(" · ")+solarpvtext::Loss(*Loss);
        else if(Year || B.park()) Status+=TEXT("   ·   ca. ")+Num(Year?Year->generated:G.year(),0)+TEXT(" kWh/Jahr");
    }
    Box(56,550,341,1,Edge);
    if(!Valid) Round(total.x,total.y,total.w,total.h,9,Panel);
    if(!ACReachable && Draft && !G.landscaping)
    {
        if(!PlayerView.PlanHelp) Hover(total.x,total.y,total.w,total.h,9);
        DrawFace(total.x+12,total.mid()-10,Local(TEXT("AC-Anschluss wählen"))+TEXT(" · ")+Local(Status),
                 18,Warn,total.w-48,false,1);
        Arrow(total.x+total.w-18,total.mid(),7,Warn);
    }
    else Typeface(total.center(),total.mid()-11,Status,22,Valid?Mint:Warn,329,true,1);
    Round(order.x,order.y,order.w,order.h,10,Valid?Gold:Sub);
    if(Valid && !PlayerView.PlanHelp) Hover(order.x,order.y,order.w,order.h,10);
    const auto Action=InputBlocked?FString(TEXT("Anschluss nicht zulässig")):
        G.studyMode()?FString(TEXT("J · Zurück zur Belegung")):
        FString(Draft?TEXT("Material prüfen"):TEXT("Änderungen übernehmen"));
    Typeface(order.x+15,order.mid()-12,Action,22,Valid?OnFill:Soft,268,false,1);
    Arrow(order.x+order.w-25,order.mid(),8,Valid?OnFill:Soft);
    if(!PlayerView.PlanHelp) Hover(revise.x,revise.y,revise.w,revise.h,6);
    Arrow(revise.x+24,revise.mid(),7,Soft,true);
    Label(revise.center(),revise.mid()-10,Draft?TEXT("Zurück zur Ausstattung"):TEXT("Verwerfen"),
        19,Snow,revise.w-78,true);
    if(PlayerView.PlanHelp)
    {
        const auto& R=shortcut;
        Box(R.x,R.y,R.w,R.h,Ink);
        Label(473,186,TEXT("Steuerung"),28,Snow,410);
        Label(473,232,G.freePlay && Mode==0?TEXT("Ziehen oder Pfeiltasten   ·   Kanten rasten ein"):
            TEXT("Ziehen oder Pfeiltasten zum Verschieben"),20,Mint,469);
        Label(473,269,PanelPlan?TEXT("T   90°     M   Fläche füllen     Y   2D / 3D"):
            TEXT("Mausrad zum Zoomen, mittlere Taste zum Drehen"),18,Snow,470);
        Label(473,306,G.freePlay && Mode==0?TEXT("Tab   Weiter     Umschalt   Frei     Pos1   Zurücksetzen"):
            TEXT("Tab   Weiter     Umschalt   Fein     Pos1   Zurücksetzen"),18,Snow,470);
        Label(473,343,TEXT("U   Gerät     C   Kabel     N   Umgebung     H   Umfeld"),18,Snow,470);
        const TCHAR* Tip[]={TEXT("Q / R   Drehen     F / G   Anlegen"),TEXT("Q / R   Fläche      Umschalt + O   Standort optimieren"),
            TEXT("Q / R   Eingang     E   Wegpunkt     O   Optimieren"),TEXT("Q / R   Objekt     E   Hinzufügen      X   Entfernen")};
        Label(473,380,Tip[Mode],18,Snow,470);
        Label(473,417,Draft && B.meterSwitchable()?TEXT("Z   Zähler      Strg + Z   Rückgängig      Enter   Weiter"):
              TEXT("Strg + Z   Rückgängig      Enter   Weiter"),18,Snow,470);
        Label(473,460,TEXT("F1 oder klicken zum Schließen"),17,Mint,470);
    }
    else if(B.needsMeter() && (meter.hit(HotX,HotY) ||
        (FParse::Param(FCommandLine::Get(),TEXT("SolarMeterPreview")) && FCString::Stristr(FCommandLine::Get(),TEXT("-SolarCapture=beratung")))))
    {
        const float MeterLeft=451.f;
        const int MeterUnit=B.unit,MeterAC=B.acStore,MeterDock=B.dock;
        const auto MeterId=B.meterId;
#include "SolarMeterInfo.inl"
    }
}

void ASolarHUD::OrderSheet(const ASolarPawn& P)
{
    using namespace solarui;
    using namespace solarfront;
    const auto& G=P.Session;
    const auto& B=G.cfg;
    const auto& Q=G.receipt;
    Box(50,49,475,714,Ink);
    Box(74,76,25,3,Gold);
    Typeface(110,69,P.CareerMode?TEXT("HERAUSFORDERUNG"):TEXT("FREIES SPIEL"),17,Soft,295,false,1);
    Typeface(73,91,TEXT("Material prüfen"),36,Snow,253,false,1);
    if(!B.park() && !B.labModel()) Chip(orderPDF.x,orderPDF.y,orderPDF.w,orderPDF.h,TEXT("Liste als PDF"),false,false);
    const int Y2=B.branchPairs(2),Y3=B.branchPairs(3);
    FString ACLine=TEXT("Stecker und AC");
    bool HomeLine=false,RackLine=false;
    int PaidLeads=0,LeadCents=0;
    for(int K=0;K<Q.size;++K)
    {
        const auto& Item=Q.rows[K];
        if(Item.kind!=solar::Supply::AC && Item.kind!=solar::Supply::BatteryAC) continue;
        if(Item.kind==solar::Supply::AC) HomeLine=true;
        else RackLine=true;
        if(!Item.byLength() && Item.cents) { PaidLeads+=Item.amount; LeadCents+=Item.cents; }
    }
    const bool CheckAC=!HomeLine || (B.hasACStore() && !RackLine);
    const auto Outlet=B.outletAnchor();
    const bool NoStock=B.acLead(Outlet).state==solar::aclead::State::Unavailable ||
        (B.hasACStore() && B.acStoreLead(Outlet).state==solar::aclead::State::Unavailable);
    if(NoStock) ACLine=TEXT("Kein fertiges AC-Kabel in dieser Länge");
    else if(CheckAC) ACLine=TEXT("AC-Länge zu prüfen");
    else if(PaidLeads) ACLine=FString(PaidLeads==1?TEXT("AC 15 m +"):TEXT("AC 2 × 15 m +"))+Euros(LeadCents);
    const FString Summary[]={
        FString::Printf(TEXT("%d × %s"),B.count,Modules[B.panel]),B.wall()?TEXT("LV-B094 · im Spiel geschätzt"):Mounts[int(B.site)],DeviceName(B),
        NoStock?ACLine:
        Y2+Y3?Num(Q.measured*.01,2)+TEXT(" m Zukauf   ·   Y   ")+solarbranch::pairs(Y2,Y3):
            Num(Q.measured*.01,2)+TEXT(" m DC-Weg   ·   ")+ACLine};
    const int Detail=P.OrderDetail;
    for(int K=0;K<4;++K)
    {
        const auto R=detail(K);
        const bool Expanded=K==Detail;
        if(Expanded)
        {
            Round(R.x,R.y,R.w,R.h,9,Teal);
            Box(R.x,R.y+10,3,R.h-20,Mint);
        }
        else if(K) Box(R.x+12,R.y-4,R.w-24,1,Edge);
        Hover(R.x,R.y,R.w,R.h);
        Typeface(R.x+12,R.y+6,ParcelName(B,K),20,Expanded?Mint:Snow,240,false,1);
        Typeface(R.x+R.w-92,R.y+5,Euros(Q.groups[K]),21,Snow,122,true,1);
        Label(R.x+12,R.y+34,Summary[K],18.5f,Soft,368);
        Label(R.x+R.w-16,R.mid()-14,Expanded?TEXT("−"):TEXT("+"),22,Expanded?Mint:Soft,21,true);
    }
    if(B.needsMeter())
    {
        const auto& M=meterOrder;
        Round(M.x,M.y,M.w,M.h,9,Teal);
        const bool Switchable=B.meterSwitchable();
        if(Switchable) Hover(M.x,M.y,M.w,M.h);
        const auto SensorPrice=solar::meterprice::initial(B);
        const bool OutOfStock=SensorPrice.separate() && !solar::meterprice::retail(B.meterId).available;
        const FString MeterAction=Local(Switchable?TEXT("Z   ·   Passende Zähler wechseln"):TEXT("Im Set enthalten   ·   Zähler festgelegt"));
        Label(87,M.y+5,OutOfStock?MeterAction+TEXT("   ·   ")+Local(TEXT("Ausverkauft")):MeterAction,
            17,OutOfStock?Warn:Mint,373);
        const FString Suffix=SensorPrice.open?FString(TEXT("   ·   "))+Local(TEXT("Preis offen")):
            SensorPrice.kit?FString(TEXT("   ·   "))+Local(TEXT("im Set")):
            SensorPrice.separate()?FString(TEXT("   + "))+Euros(SensorPrice.separate()):FString();
        Label(87,M.y+27,MeterName(B)+Suffix,19,SensorPrice.open?Warn:Snow,353);
        if(Switchable) Arrow(M.x+M.w-23,M.mid(),8,Mint);
    }
    Box(78,510,418,1,Edge);
    const auto Charges=Q.charges();
    const bool MissingMeter=solar::meterprice::missingCost(Q);
    const TCHAR* Captions[]={TEXT("Projektbudget"),TEXT("Versand"),TEXT("MwSt."),MissingMeter?TEXT("Zwischensumme"):TEXT("Gesamt"),TEXT("Danach verfügbar")};
    const int Sums[]={Q.start,Charges.shipping,Charges.vat,Q.total,Q.remaining()};
    for(int K=0;K<5;++K)
    {
        const float Y=514+21*K;
        FString Caption=Local(Captions[K]);
        if(K==1) Caption+=TEXT("   ·   ")+FString(UTF8_TO_TCHAR(solar::delivery::countryCode()));
        if(K==2) Caption+=TEXT("   ·   ")+Num(solar::delivery::rateBps()*.01,solar::delivery::rateBps()%100?1:0)+TEXT(" %");
        DrawFace(78,Y,Caption,17,Soft,252,false,1);
        Typeface(427,Y-(K==3?2:0),Euros(Sums[K]),K==3?21:18,K==4?(Q.affordable()?Mint:Warn):Snow,146,true,1);
    }
    for(const auto& R:{cheaper,extra})
    {
        Round(R.x,R.y,R.w,R.h,6,Sub);
        Hover(R.x,R.y,R.w,R.h,6);
        Label(R.center(),R.mid()-11,R.x==cheaper.x?TEXT("−"):TEXT("+"),20,Snow,26,true);
    }
    const auto& R=purchase;
    Round(R.x,R.y,R.w,R.h,10,Q.affordable()?Gold:Sub);
    if(Q.affordable()) Hover(R.x,R.y,R.w,R.h,10);
    const auto Buy=Q.affordable()?TEXT("Im Spiel kaufen   ·   ")+Euros(Q.total):TEXT("Es fehlen   ")+Euros(-Q.remaining());
    Label(R.center(),R.mid()-13,Buy,23,Q.affordable()?OnAccent:Warn,394,true);
    Hover(cancel.x,cancel.y,cancel.w,cancel.h);
    Arrow(226,cancel.mid(),6,Soft,true);
    Label(304,cancel.mid()-11,TEXT("Plan ändern"),19,Snow,141,true);
    Label(287,729,MissingMeter?Local(TEXT("Zählerpreis offen · Kosten unvollständig")):
        Y2+Y3?solarbranch::notice(Y3>0):TEXT("Nur im Spiel · Keine Bestellung oder Montageanleitung"),
        16,MissingMeter || Y3?Warn:Y2?Mint:Soft,407,true);
    if(B.solarbankMax() && Detail<0)
    {
        Round(760,653,627,37,8,Ink);
        Label(1073,661,B.maxWallMount()?TEXT("Am Wandsockel sind bis zu 3 BP7000 möglich"):
                TEXT("Auf dem Boden oder auf einem geeigneten Sockel aufstellen"),17,Mint,597,true);
    }
    if(B.needsMeter() && meterOrder.hit(HotX,HotY))
    {
        const float MeterLeft=544.f;
        const int MeterUnit=B.unit,MeterAC=B.acStore,MeterDock=B.dock;
        const auto MeterId=B.meterId;
#include "SolarMeterInfo.inl"
        return;
    }
    if(Detail<0) { InvestmentPreview(P); return; }
    auto Matches=[&](int I)
    {
        const auto& Row=Q.rows[I];
        const int Group=Row.kind==solar::Supply::Panel?0:Row.kind<solar::Supply::Device?1:Row.cable()?3:2;
        return Group==Detail;
    };
    int Rows=0;
    for(int I=0;I<Q.size;++I) if(Matches(I)) ++Rows;
    const float Step=FMath::Min(34.f,343.f/FMath::Max(1,Rows));
    const float Height=165+Rows*Step+(Detail>=2?37:0)+(Detail==3?24:0)+(Detail==3 && Y2+Y3?48:0);
    const float Top=FMath::Clamp(detail(Detail).y-6,124.f,753-Height);
    Box(544,Top,676,Height,Ink);
    Label(572,Top+22,ParcelName(B,Detail),27,Snow,482);
    Label(1180,Top+21,TEXT("×"),29,Soft,38,true);
    float Y=Top+82;
    for(int I=0;I<Q.size;++I)
    {
        const auto& Row=Q.rows[I];
        if(!Matches(I)) continue;
        const auto Quantity=Row.byLength()?Num(Row.amount*.5)+TEXT(" m"):FString::Printf(TEXT("%d ×"),Row.amount);
        Label(573,Y,Quantity,18,Mint,76);
        Label(655,Y,LineName(Row,B),19,Snow,390);
        if(Row.kind==solar::Supply::SmartMeter && solar::meterprice::initial(B).open)
            Label(1073,Y,TEXT("Preis offen"),18,Warn,117);
        else if(Row.cents==0) Label(1073,Y,Detail==1?TEXT("im Set"):TEXT("inklusive"),18,Mint,117);
        else Label(1073,Y,Euros(Row.cents),19,Soft,117);
        Y+=Step;
    }
    Box(573,Y+7,616,1,Edge);
    Label(573,Y+25,TEXT("Zwischensumme"),20,Snow,366);
    Label(1073,Y+25,Euros(Q.groups[Detail]),21,Mint,119);
    if(Detail==3) Label(573,Y+69,CheckAC?TEXT("AC-Leitung · Lieferumfang und Länge noch zu prüfen"):
                            Y2+Y3?TEXT("H1Z2Z2-K · 2 Steckerpaare je Hauptleitung und Verlängerung"):
                            B.hasACStore()?TEXT("H1Z2Z2-K · 2 Steckerpaare je DC-Weg · 2 AC-Leitungen"):
        TEXT("H1Z2Z2-K · 2 Steckerpaare je DC-Weg · 1 Hausleitung"),17,Soft,615);
    if(Detail==3) Label(573,Y+93,Y2+Y3?TEXT("Spielannahme · 1 m je Modul zum Y-Paar inklusive"):
        TEXT("Werkbank im Spiel · Schere, Abisolier- und Crimpzange, Prüfstift"),17,Mint,615);
    if(Detail==3 && Y2+Y3)
    {
        Label(573,Y+117,solarbranch::inputs(B),17,Snow,615);
        Label(573,Y+141,solarbranch::notice(Y3>0),17,Y3?Warn:Gold,615);
    }
    if(Detail==2 && B.solarbankMax())
        Label(573,Y+93,B.maxWallMount()?TEXT("Am Wandsockel sind bis zu 3 BP7000 möglich"):
                TEXT("Auf dem Boden oder auf einem geeigneten Sockel aufstellen"),17,Mint,615);
    if(Detail==2) Label(573,Y+69,B.solarbankMax()?
        FString::Printf(TEXT("%d Stränge · ohne Y-Stecker · 4,6 kW · Festanschluss durch Fachbetrieb"),B.strings()):
        B.groupedPV()?FString::Printf(TEXT("%d Wp   ·   1 Speicher   ·   4 simulierte PV-Gruppen"),B.watts()*B.count):
        B.dualHMS()?FString::Printf(TEXT("%d Wp   ·   2 Geräte   ·   800 W AC gesamt im Spiel"),B.watts()*B.count):
        B.stringInverter()?FString::Printf(TEXT("%d Wp    ·    %d simulierte Stränge"),B.watts()*B.count,B.strings()):
        FString::Printf(TEXT("%d Wp    ·    %d von %d Eingängen"),B.watts()*B.count,B.count,B.inputs()),17,Soft,615);
}

void ASolarHUD::Delivery(const ASolarPawn& PlayerView)
{
    using namespace solarui;
    const auto& G=PlayerView.Session;
    if(PlayerView.Arrival==1)
    {
        Box(386,634,668,130,Ink);
        Label(720,650,TEXT("BESTELLUNG BESTÄTIGT"),18,Mint,606,true);
        auto Choice=[&](solarfront::Rect R,const TCHAR* Caption,const TCHAR* Shortcut,bool Primary)
        {
            Round(R.x,R.y,R.w,R.h,13,Primary?Gold:Panel);
            Hover(R.x,R.y,R.w,R.h,13);
            Typeface(R.x+15,R.mid()-10,Caption,20,Primary?OnAccent:Snow,R.w-75,false,1);
            Round(R.x+R.w-48,R.mid()-16,33,32,8,Ink);
            Label(R.x+R.w-31.5f,R.mid()-10,Shortcut,19,Mint,27,true);
        };
        Choice(solarjourney::skip,TEXT("Montage überspringen"),TEXT("X"),false);
        Choice(solarjourney::install,TEXT("Selbst montieren"),TEXT("M"),true);
        return;
    }
    if(PlayerView.Arrival==2)
    {
        // Same light screen as the Solar-App: dark bezel, pale display.
        Round(62,191,360,509,40,rgb(0x020910,.16f));
        Round(58,180,360,509,40,rgb(0x6a808e));
        Round(60,182,356,505,38,rgb(0x07121b));
        Round(66,188,344,493,33,rgb(0xf0f6f7));
        Round(193,196,90,17,8.5f,rgb(0x020811));
        DrawFace(91,200,TEXT("08:45"),16,Snow,60,false,1);
        HandsetStatus(388,208.5f,13,Snow,rgb(0xf0f6f7),true,.82f);
        Label(89,263,TEXT("BESTELLUNG BESTÄTIGT"),15.5f,Mint);
        Label(89,287,TEXT("Neue Nachricht"),29,Snow,302);
        Round(86,343,304,151,15,rgb(0xffffff));
        Typeface(101,354,TEXT("Spedition"),19,OnAccent,206,false,1);
        Label(323,356,TEXT("Heute"),15,Mint,58);
        Label(101,389,TEXT("Wir liefern deine Solaranlage"),18.5f,OnAccent,273);
        Label(101,416,TEXT("heute per Lkw. Bitte halte die"),18.5f,OnAccent,273);
        Label(101,443,TEXT("Einfahrt frei."),18.5f,OnAccent,273);
        Label(91,521,FString::Printf(TEXT("%d %s   ·   4 Pakete"),G.cfg.count,G.cfg.count==1?TEXT("Modul"):TEXT("Module")),18,Soft,289);
        Round(87,583,302,52,10,Gold);
        Hover(87,583,302,52,10);
        Typeface(105,597,TEXT("Zur Lieferung"),21,OnFill,226,false,1);
        Arrow(358,609,8,OnFill);
        Round(182,666,112,4,2,Soft);
        return;
    }
    const bool Transit=G.stage==solar::Stage::Delivery;
    const double T=G.freightT;
    // Same card language as the install HUD: round card, tracked caps and
    // the amount in the display face with a quiet currency sign.
    Round(32,31,345,86,26,rgb(0x1e3c5a,.10f));
    Round(32,28,345,84,24,Ink);
    FaceTracking=95;
    DrawFace(54,43,SolarShout(Local(TEXT("RESTBUDGET     /     BEZAHLT"))),13.5f,Mint,301,false,1);
    FaceTracking=0;
    {
        const FString Amount=Local(Euros(G.balanceCents));
        FString Digits,Tail;
        if(solarui::splitReading(Amount,Digits,Tail))
        {
            const float Wide=FMath::Min(250.f,FaceWidth(Digits,30,3));
            DrawFace(53,65,Digits,30,Snow,Wide,false,3);
            DrawFace(53+Wide+7,76,Tail,18,Soft,40,false,1);
        }
        else DrawFace(53,65,Amount,30,Snow,301,false,3);
    }
    if(Transit)
    {
        const auto& Skip=solarfront::skipFreight;
        Chip(Skip.x,Skip.y,Skip.w,Skip.h,Local(TEXT("Lieferung überspringen"))+TEXT("   ·   ")+Local(TEXT("Leertaste")),true);
        Round(258,676,924,114,30,rgb(0x1e3c5a,.10f));
        Round(258,673,924,112,28,Ink);
        const TCHAR* StepName=T<.22?TEXT("Der Lkw trifft ein"):T<.32?TEXT("Die Ladeklappe öffnet sich"):
            T<.50?TEXT("Die Ladung rollt auf die Bühne"):T<.64?TEXT("Die Hebebühne senkt sich"):
            T<.82?TEXT("Der Hubwagen setzt zurück"):TEXT("Die Lieferung kommt in den Hof");
        Label(285,692,StepName,25,Snow,640);
        Label(957,694,FString::Printf(TEXT("%.0f %%     /     P   Pause"),T*100.),18,Mint,196);
        Round(285,743,867,6,3,Teal);
        {
            const float Done=867.f*float(FMath::Clamp(T,0.,1.));
            if(Done>0.f) Round(285,743,Done,6,FMath::Min(3.f,Done*.5f),Accent);
        }
        return;
    }
    using namespace solarfront;
    const int Active=PlayerView.FreightBox;
    const bool Busy=G.opening<G.boxes || PlayerView.ReviewingFreight();
    const auto& Bill=G.receipt;
    const solartruck::PanelStack Sheets(G.cfg);
    const auto ModuleCount=FString::Printf(TEXT("%d %s"),Sheets.Count,Sheets.Count==1?TEXT("Modul"):TEXT("Module"));
    int Entries=0;
    for(int I=0;I<Bill.size;++I) if(solartruck::Parcel(Bill.rows[I].kind)==Active) ++Entries;
    Round(28,136,389,(Active?118+41*Entries:246)+2,24,rgb(0x1e3c5a,.10f));
    Round(28,133,389,Active?118+41*Entries:246,22,Ink);
    if(Active==1)
    {
        const auto Dimensions=Num(Sheets.LongSide,1)+TEXT(" × ")+Num(Sheets.ShortSide,1)+TEXT(" cm");
        Label(49,146,ModuleCount,25,Mint,348);
        Label(49,178,(Sheets.Count>1?FString(TEXT("Gestapelt   ·   je ")):FString())+Dimensions,17,Soft,348);
    }
    else Label(49,151,Active?ParcelName(G.cfg,Active-1):TEXT("Lieferung   ·   4 Pakete"),23,Mint,348);
    if(!Active)
    {
        for(int K=0;K<4;++K)
        {
            const auto R=contents(K);
            Label(R.x,R.y+1,K?FString(ParcelName(G.cfg,K)):ModuleCount,18,Snow,211);
            Label(R.x+225,R.y+1,G.opening>=K+1?TEXT("offen"):G.boxes>K?TEXT("öffnet …"):TEXT("verpackt"),17,
                G.opening>=K+1?Mint:Soft,114);
        }
    }
    else
    {
        int Rank=0;
        const bool Ready=G.opening>=Active;
        for(int I=0;I<Bill.size;++I)
        {
            const auto& Stock=Bill.rows[I];
            if(solartruck::Parcel(Stock.kind)!=Active) continue;
            const auto R=contents(Rank++);
            const bool Selected=PlayerView.FreightRow==I;
            if(Ready)
            {
                Round(R.x,R.y,R.w,R.h,10,Selected?Teal:Sub);
                Hover(R.x,R.y,R.w,R.h,10);
            }
            const auto Quantity=Stock.byLength()?Num(Stock.amount*.5)+TEXT(" m"):FString::Printf(TEXT("%d ×"),Stock.amount);
            Label(R.x+7,R.y+8,Quantity,16,Mint,66);
            Label(R.x+78,R.y+8,LineName(Stock,G.cfg),17,Selected?Mint:Snow,264);
        }
        Label(49,213+41*Rank,Ready?TEXT("Eintrag für Nahansicht wählen"):TEXT("Noch verpackt"),16,Soft,347);
    }
    Round(26,685,1388,100,28,rgb(0x1e3c5a,.10f));
    Round(26,682,1388,98,26,Ink);
    for(int K=0;K<=4;++K)
    {
        const auto R=carton(K);
        Round(R.x,R.y,R.w,R.h,14,K==Active?Teal:Sub);
        Hover(R.x,R.y,R.w,R.h,14);
        const auto Title=FString::Printf(TEXT("%d   %s"),K,K==1?*ModuleCount:K?ParcelName(G.cfg,K-1):TEXT("Übersicht"));
        Label(R.center(),R.y+15,Title,18,K==Active?Mint:Snow,R.w-14,true);
        if(K && G.opening>K-1) Box(R.x+6,R.y+R.h-5,(R.w-12)*float(FMath::Clamp(G.opening-K+1.,0.,1.)),4,Mint);
    }
    const auto Action=PlayerView.ReviewingFreight()?FString(TEXT("Lieferung prüfen …")):
        Busy?FString(TEXT("Paket wird geöffnet …")):G.boxes==4?FString(TEXT("E   Montage starten")):
        FString::Printf(TEXT("E   Paket %d auspacken"),G.boxes+1);
    Chip(unpackNext.x,unpackNext.y,unpackNext.w,unpackNext.h,Action,!Busy,false);
    Chip(unpackReset.x,unpackReset.y,unpackReset.w,unpackReset.h,TEXT("F   Ansicht zurücksetzen"),false,false);
    Round(28,611,389,48,22,Ink);
    Label(222,624,TEXT("Ziehen   Drehen    ·    Mausrad   Zoomen"),17,Snow,366,true);
}

void ASolarHUD::Celebrate(const ASolarPawn& PlayerView)
{
    using namespace solarui;
    const double Seconds=3.6-PlayerView.Session.celebration;
    const FLinearColor Tints[]={Mint,Gold,rgb(0x50c5f7),Snow};
    for(int I=0;I<170;++I)
    {
        const double Age=Seconds-(I%19)*.039;
        if(Age<=0.) continue;
        const double Drift=I%2?1.:-1.;
        const float X=float(720.+Drift*(10.+(65+(I*163)%560)*Age*.68)+22.*std::sin(Age*6.+I));
        const float Y=float(324.+(285.-((I*197)%800))*Age+175.*Age*Age);
        Line(X,Y,X+6.f*FMath::Cos(6.f*float(Age)+I),Y+9.f*FMath::Sin(9.f*float(Age)+I),4.f,Tints[I%4]);
    }
    if(Seconds<solarlook::Scene.BannerSeconds)
    {
        const float Y=189.f+float(65.*std::exp(-Seconds*6.)*std::cos(Seconds*14.));
        const float CX=PlayerView.Session.phone?939.f:720.f;
        Round(CX-317,Y+4,634,134,32,rgb(0x1e3c5a,.12f));
        Round(CX-317,Y,634,132,30,Ink);
        const auto& Plant=PlayerView.Session.cfg;
        const bool Finale=PlayerView.CareerMode && PlayerView.Profile.unlocked()>=6 && int(Plant.site)==5;
        Typeface(CX,Y+12,FString::Printf(TEXT("%d Wp    ·    %d %s    ·    %d / 100 Punkte"),
            Plant.watts()*Plant.count,Plant.count,Plant.count==1?TEXT("Modul"):TEXT("Module"),PlayerView.Session.score()),20,Mint,594,true,1);
        Typeface(CX,Y+32,Finale?TEXT("ALLE 6 AUFTRÄGE GESCHAFFT!"):TEXT("DEINE ANLAGE LÄUFT!"),70,Snow,581,true,2);
    }
    const bool Instant=PlayerView.Session.skippedInstallation;
    for(int I=0;I<(Instant?1:5);++I)
    {
        const double Age=Seconds-I*.44;
        if(Age<0. || Age>1.7) continue;
        const double X=Instant?720.:I%2?614.:1410.,Y=154.+(I%3)*169.;
        for(int J=0;J<29;++J)
        {
            const double A=(J*360./29.+I*17.)*solar::rad;
            const double V=76.+(I*19+J*37)%86;
            const double VX=V*std::cos(A),VY=V*std::sin(A)-68.;
            const double Tail=FMath::Max(0.,Age-.085);
            auto Tint=Tints[(I+J)%4];
            Tint.A=float(FMath::Min(1.,(1.7-Age)*1.5));
            Line(float(X+Tail*VX),float(Y+Tail*(VY+93.*Tail)),
                float(X+Age*VX),float(Y+Age*(VY+93.*Age)),3.f,Tint);
        }
    }
}

#include "SolarAccessGuide.inl"
#include "SolarCableStation.inl"

void ASolarHUD::Guide(const ASolarPawn& PlayerView)
{
    using namespace solarui;
    using solar::Step;
    const auto& G=PlayerView.Session;
    const auto& B=G.cfg;
    const bool Ladder=G.step==Step::Climb;
    const bool Access=G.step==Step::Guard || G.step==Step::Ladder;
    if(Access) AccessGuide(PlayerView);
    const bool Aligning=G.step==Step::Align;
    const bool Rising=G.step==Step::Rising;
    // Install HUD after research/art/direction (screen s3): round white
    // cards, tracked caps for the labels, figures in the display face.
    const auto Caps=[&](float X,float Y,const FString& Text,float Height,const FLinearColor& Tint,float Width)
    {
        FaceTracking=95;
        DrawFace(X,Y,SolarShout(this->Local(Text)),Height,Tint,Width,false,1);
        FaceTracking=0;
    };
    const auto Figure=[&](float X,float Y,const FString& Reading,float Height,const FLinearColor& Tint,float Width)
    {
        const FString Text=this->Local(Reading);
        FString Digits,Tail;
        if(!solarui::splitReading(Text,Digits,Tail)) { DrawFace(X,Y,Text,Height,Tint,Width,false,3); return; }
        const float TailHeight=Height*.56f,Gap=Height*.18f;
        const float Need=FaceWidth(Digits,Height,3)+Gap+FaceWidth(Tail,TailHeight,1);
        const float Fit=Need>Width && Need>0.f?Width/Need:1.f;
        const float DigitsWidth=FaceWidth(Digits,Height,3)*Fit;
        DrawFace(X,Y,Digits,Height,Tint,DigitsWidth,false,3);
        DrawFace(X+DigitsWidth+Gap*Fit,Y+Height*.36f,Tail,TailHeight,Soft,FaceWidth(Tail,TailHeight,1)*Fit,false,1);
    };
    Round(32,31,443,113,26,rgb(0x1e3c5a,.10f));
    Round(32,28,443,111,24,Ink);
    const bool Inputs=G.linkView() && G.links>=B.count;
    Caps(56,44,Sites[int(B.site)],13.5f,Soft,173);
    {
        const FString Which=this->Local(Inputs?FString(TEXT("PV-Eingänge am Gerät")):
            FString::Printf(TEXT("Modul %d von %d"),solarbranch::routingModule(G),B.count));
        const float Wide=FMath::Min(217.f,FaceWidth(Which,17.5f,0));
        DrawFace(451-Wide,42,Which,17.5f,Mint,Wide,false,0);
    }
    Typeface(55,68,Task(G),29,Snow,396,false,1);
    const double ItemProgress=(G.index+(G.seated()?.78:G.carrying() && !G.holdingLadder?.57:G.framed()?.32:0.))/(B.count+1.);
    double Progress=G.live()?1.:G.rigging()?.36*G.rig.cursor/G.rig.size:
        G.rig.size?.36+.64*ItemProgress:ItemProgress;
    if(B.balcony() && (G.balconyPrep() || G.carrying() || G.step==Step::Clamp))
    {
        // On the balcony each module goes from bench to railing before the next one.
        const int PerModule=G.rig.size/B.count;
        const double Fraction=G.rigging()?.55*(G.rig.cursor-G.index*PerModule)/FMath::Max(1,PerModule):
            G.step==Step::Receive?.55:G.step==Step::Carry?.65:Aligning?.75:.80+.05*G.fastener;
        Progress=(G.index+Fraction)/(B.count+1.);
    }
    Round(55,118,396,4,2,Sub);
    {
        const float Done=396.f*FMath::Clamp(float(Progress),0.f,1.f);
        if(Done>0.f) Round(55,118,Done,4,FMath::Min(2.f,Done*.5f),Accent);
    }
    // Three quiet columns: system size, time on the job, budget left.
    Round(1122,31,286,80,26,rgb(0x1e3c5a,.10f));
    Round(1122,28,286,78,22,Ink);
    Caps(1141,42,TEXT("Anlage"),12.5f,Soft,74);
    Figure(1140,60,FString::Printf(TEXT("%d Wp"),B.watts()*B.count),23,Snow,76);
    Caps(1227,42,TEXT("Zeit"),12.5f,Soft,52);
    DrawFace(1226,60,FString::Printf(TEXT("%02d:%02d"),int(G.elapsed)/60,int(G.elapsed)%60),23,Snow,54,false,3);
    if(G.paid)
    {
        Caps(1291,42,TEXT("Restbudget"),12.5f,Soft,102);
        Figure(1290,60,Euros(G.balanceCents),23,Snow,106);
    }
    else Caps(1291,58,TEXT("SPIELSIMULATION"),12.5f,Soft,104);
    if(PlayerView.WorkView.orbiting())
    {
        Round(32,710,226,66,12,Ink);
        Label(48,720,TEXT("Rechts ziehen   ·   Drehen"),16,Snow,196);
        Label(48,747,TEXT("Rad   Zoom     F   Mitte"),16,Mint,196);
    }
    if(G.canFinishPanels())
    {
        // This action also works during a lift or a close-up. Keep it
        // visible above the alignment controls and before any early return.
        const float Left=Aligning?498.f:32.f,Top=Aligning?499.f:152.f;
        const int Remaining=B.count-G.index;
        Round(Left,Top,443,47,16,Teal);
        // Outlined key cap as on the chips.
        Round(Left+11,Top+9,32,29,8,FLinearColor(Mint.R,Mint.G,Mint.B,.62f));
        Round(Left+12.4f,Top+10.4f,29.2f,26.2f,6.6f,Teal);
        DrawFace(Left+27,Top+14,TEXT("X"),18,Mint,26,true,1);
        Label(Left+61,Top+12,Remaining==1?FString(TEXT("Letztes Modul montieren")):
            FString::Printf(TEXT("Restliche %d Module montieren"),Remaining),19,Snow,367);
    }
    if(G.detail)
    {
        const auto A=G.currentJoint();
        Box(351,649,738,121,Ink);
        FString Contact=JointName(A.type);
        if(A.type==solar::Hardware::Anchor)
            Contact=G.torque<.078?TEXT("Bohrer am Wandschlitz ausrichten"):
                G.torque<.32?TEXT("Bohrung in der Fassade"):
                G.torque<.48?TEXT("Bohrer zurückziehen"):
                G.torque<.64?TEXT("Spreizanker einsetzen"):TEXT("Wandschenkel festziehen");
        else if(A.type==solar::Hardware::Hook) Contact=TEXT("J-Haken am Handlauf verriegeln");
        else if(A.type==solar::Hardware::Arm) Contact=TEXT("Teleskoparm unten an der Kurzschiene sichern");
        else if(B.balcony() && A.type==solar::Hardware::EndClamp)
            Contact=TEXT("Unteren Modulrahmen an der Kurzschiene festklemmen");
        else if(A.type==solar::Hardware::MidClamp)
            Contact=FString::Printf(TEXT("Mittelklemme   /   Rahmen %d und %d auf der Schiene"),G.index+1,A.other+1);
        else if(A.type==solar::Hardware::EndClamp)
            Contact=TEXT("Endklemme   /   Lasche auf den äußeren Rahmen setzen");
        else if(A.rear()) Contact=TEXT("Rückseite   /   Vorhandenes Loch im Rahmen nutzen");
        else if(A.type==solar::Hardware::Strap) Contact=TEXT("Halteband durch die Randöse ziehen");
        Label(720,664,Contact,22,Mint,689,true);
        Box(390,703,659,7,Teal);
        Box(390,703,659.f*float(G.torque),7,Accent);
        if(A.type==solar::Hardware::Anchor) Box(705,700,3,13,Snow);
        const TCHAR* Action=B.fence()?TEXT("E halten   /   Band spannen"):
            !G.driver?TEXT("Q   Werkzeug nehmen     E halten"):
            A.type==solar::Hardware::Anchor?TEXT("E halten   /   Bohren und verankern"):
            G.fastTool?TEXT("E halten   /   Impulsschrauber"):G.poweredBit()?TEXT("E halten   /   Akkuschrauber"):TEXT("E halten   /   Ratsche");
        const TCHAR* Help=G.torque>0.?TEXT("      Leertaste   zurück"):
            TEXT("      Maus   drehen / zoomen      F   Mitte      Leertaste   zurück");
        Label(720,727,FString(Action)+Help,18,Snow,690,true);
        return;
    }
    if(G.linkView())
    {
        const int Lead=G.socketLead();
        if(Lead<0) return;
        // What matters when two couplers are joined, under the task card.
        // The close-up is 62 cm wide at the rail; the full card would lie
        // over its left third, where neighbouring inputs and the arriving
        // lead are. So it rests as one line that shows the five points in
        // turn, and unfolds only while the pointer is on it.
        {
            const TCHAR* Rules[]={TEXT("Plus an Plus, Minus an Minus"),TEXT("Einschieben, bis es hörbar klickt"),
                TEXT("Nie unter Last stecken oder trennen"),TEXT("Leitung ohne Zug und ohne Knick führen"),
                TEXT("Stecker nie auf den Boden oder ins Wasser legen")};
            static bool Unfolded=false;
            const solarfront::Rect HintLine{32,152,443,40},HintCard{32,152,443,168};
            Unfolded=HintLine.hit(HotX,HotY) || (Unfolded && HintCard.hit(HotX,HotY));
            if(Unfolded)
            {
                Round(32,155,443,170,26,rgb(0x1e3c5a,.10f));
                Round(32,152,443,168,24,Ink);
                Caps(56,166,TEXT("Beim Stecken beachten"),13.5f,Soft,396);
                for(int I=0;I<5;++I)
                {
                    const float RowY=191.f+I*24.f;
                    Round(57,RowY+6.5f,7,7,3.5f,Accent);
                    Typeface(76,RowY,Rules[I],16.5f,Snow,376,false,0);
                }
            }
            else
            {
                const double Clock=GetWorld()?GetWorld()->GetRealTimeSeconds():0.;
                const int Turn=int(Clock/4.5)%5;
                Round(32,155,443,40,22,rgb(0x1e3c5a,.10f));
                Round(32,152,443,40,20,Ink);
                Round(54,168.5f,7,7,3.5f,Accent);
                Typeface(72,163,Rules[Turn],16.5f,Snow,338,false,0);
                DrawFace(446,165,FString::Printf(TEXT("%d / 5"),Turn+1),13.5f,Soft,44,true,0);
            }
        }
        const int Port=B.separateRacks()?B.inputFor(Lead)+1:G.leadPort(Lead)+1;
        const bool Routing=G.links<B.count;
        const int Ways=B.branchCount(G.leadPort(Lead));
        const int NextModule=B.solarbankMax() && Routing?solar::routing::successor(B,B.lines[Lead].port):-1;
        if(B.solarbankMax())
        {
            Round(492,28,628,82,14,Ink);
            Label(806,42,FString::Printf(TEXT("%d Wp    ·    %d simulierte Stränge"),B.watts()*B.count,B.strings()),18,Snow,598,true);
            Label(806,74,TEXT("Nur in Reihe, keine Y-Adapter"),19,Mint,598,true);
        }
        else if(B.groupedPV())
        {
            const bool High=B.branchPairs(3)>0;
            Round(492,28,628,82,14,Ink);
            Label(806,42,solarbranch::inputs(B),18,Snow,598,true);
            Label(806,74,solarbranch::notice(High),19,High?Warn:Gold,598,true);
        }
        const auto R=solarfront::linkAction;
        Round(277,677,886,99,17,Ink);
        const FString Endpoint=NextModule>=0?
            FString::Printf(TEXT("String %d · Modul %d  ›  Modul %d"),Port,Lead+1,NextModule+1):
            B.solarbankMax() && Routing?FString::Printf(TEXT("String %d · Modul %d  ›  PV %d"),Port,Lead+1,Port):
            Ways>1?(Routing?
            FString::Printf(TEXT("Modul %d   ·   Y-Paar %d auf 1"),Lead+1,Ways):
            FString::Printf(TEXT("Hauptleitung vom Y-Paar an PV %d"),Port)):
            B.separateRacks()?FString::Printf(TEXT("Modul %d  an  Gerät %d   ·   PV %d"),Lead+1,B.stationFor(Lead)+1,Port):
            B.stringInverter()?FString::Printf(TEXT("String %d  an  PV %d"),Port,Port):
            FString::Printf(TEXT("Modul %d  an  PV %d"),Lead+1,Port);
        Label(303,694,Endpoint,23,Mint,447);
        Label(303,731,Ways>1 && Routing?
            FString::Printf(TEXT("PV %d   ·   + %s      − %s"),Port,G.branchPole>0?TEXT("eingerastet"):TEXT("offen"),
                G.branchPole<0?TEXT("eingerastet"):TEXT("offen")):
            Ways>1?FString::Printf(TEXT("PV %d   ·   1 Leitungspaar (+ und −)"),Port):
            B.separateRacks()?FString(Units[B.unitFor(Lead)]):DeviceName(B),17,Soft,447);
        if(G.plugging())
        {
            Label(R.center(),R.y+4,Ways>2?TEXT("Anschluss wird simuliert"):G.plugTravel()<1.?(Ways>1?TEXT("Hauptleitung einsetzen"):TEXT("Stecker einsetzen")):TEXT("Eingerastet"),20,Mint,R.w,true);
            Box(R.x,R.y+45,R.w,6,Teal);
            Box(R.x,R.y+45,R.w*float(G.plugTravel()),6,Mint);
        }
        else if(Ways>1 && Routing) Chip(R.x,R.y,R.w,R.h,
            FString::Printf(TEXT("E   %s %s"),G.branchPole>0?TEXT("Minus (−)"):TEXT("Plus (+)"),
                Ways>2?TEXT("simulieren"):TEXT("einrasten")),true);
        else if(Ways>2) Chip(R.x,R.y,R.w,R.h,TEXT("E   Anschluss simulieren"),true);
        else if(Ways>1) Chip(R.x,R.y,R.w,R.h,FString::Printf(TEXT("E   Hauptleitung an PV %d"),Port),true);
        else if(NextModule>=0) Chip(R.x,R.y,R.w,R.h,TEXT("E    Leitung verlegen"),true);
        else Chip(R.x,R.y,R.w,R.h,Routing?TEXT("E    Leitung zum Gerät führen"):
            FString::Printf(TEXT("E    In PV %d einstecken"),Port),true);
        if(Routing)
        {
            const FString Select=Ways>1?FString(G.branchPole?TEXT("Zweiten Pol wählen    /    "):TEXT("+ oder − wählen    /    ")):
                B.count>1?FString::Printf(TEXT("1–%d   Modul wählen    /    "),FMath::Min(4,B.count)):FString();
            const FString LeadInfo=FString::Printf(TEXT("%d / %d verlegt"),G.links,B.count);
            Round(417,617,606,46,16,Ink);
            Label(720,630,Select+LeadInfo+(G.batchable()?TEXT("    /    X   Rest verlegen"):TEXT("")),18,Snow,580,true);
        }
        return;
    }
    if(PlayerView.Inspect)
    {
        Round(320,704,800,62,28,rgb(0x1e3c5a,.10f));
        Round(320,701,800,60,26,Ink);
        Label(720,721,TEXT("Maus / A D   drehen     Mausrad   zoomen     F   zentrieren     V   zurück"),20,Mint,757,true);
        return;
    }
    if(G.rigging() && (G.placement>.10 || G.placingRoofHook()) && G.rig.cursor>0)
    {
        // Keep the last contact legible rather than pointing to the next part mid-air.
        const auto Kind=G.rig.pieces[G.rig.cursor-1].type;
        const TCHAR* Seat=Kind==solar::Part::RoofHook?(
            G.placement>.71?TEXT("Dachziegel anheben"):
            G.placement>.40?TEXT("Dachhaken einsetzen"):TEXT("Dachziegel zurücklegen")):
            Kind==solar::Part::Rail?TEXT("Profil auf die Dachhaken führen"):
            Kind==solar::Part::Join?TEXT("Schienenverbinder zwischen die Profile setzen"):
            Kind==solar::Part::Carrier?TEXT("Beide Füße auf die Auflagen setzen"):
            Kind==solar::Part::HandrailHook?TEXT("J-Haken hinten am oberen Modulrahmen befestigen"):
            Kind==solar::Part::Arm?TEXT("Teleskoparm hinten am unteren Modulrahmen befestigen"):
            Kind==solar::Part::ShortRail?TEXT("Profilschiene am Geländer ausrichten"):TEXT("Strebe ausrichten");
        Round(365,693,710,74,26,rgb(0x1e3c5a,.10f));
        Round(365,690,710,72,24,Ink);
        Label(720,704,Seat,21,Mint,675,true);
        Round(394,742,652,4,2,Teal);
        {
            const float Seated=652.f*float(FMath::Clamp((1.-G.placement)/(Kind==solar::Part::RoofHook?1.:.81),0.,1.));
            if(Seated>0.f) Round(394,742,Seated,4,FMath::Min(2.f,Seated*.5f),Mint);
        }
        return;
    }
    const bool TeamLift=B.balcony() && (G.step==Step::Receive || G.step==Step::Carry);
    if(!Ladder && !(Access && G.ladderSet) && !G.live() && !Aligning && !TeamLift && G.wallTravel<=0. && !G.mountView())
    {
        const auto Point=G.target();
        const FVector World(Point.x,Point.y,Point.z);
        FVector2D Screen=FVector2D::ZeroVector;
        auto* PC=GetOwningPlayerController();
        const bool Visible=PC && PC->ProjectWorldLocationToScreen(World,Screen);
        float X=Visible?float(Screen.X-LeftMargin)/Unit:720.f, Y=Visible?float(Screen.Y-TopMargin)/Unit:405.f;
        const bool Outside=!Visible || X<48.f || X>1392.f || Y<66.f || Y>707.f;
        if(Outside)
        {
            const FVector Local=PlayerView.Look.UnrotateVector(World-PlayerView.Eye);
            X=Local.Y>=0.?1375.f:65.f;
            Y=FMath::Clamp(405.f-float(Local.Z)*.47f,173.f,626.f);
            Box(X-25,Y-25,50,50,Ink);
            Arrow(X,Y,10,Mint,Local.Y<0.);
        }
        else
        {
            const FLinearColor Tone=PlayerView.InFocus?Mint:Gold;
            for(float S:{-1.f,1.f})
            {
                Line(X-15,Y,X,Y+15*S,5,OnAccent);
                Line(X+15,Y,X,Y+15*S,5,OnAccent);
                Line(X-15,Y,X,Y+15*S,2.7f,Tone);
                Line(X+15,Y,X,Y+15*S,2.7f,Tone);
            }
            if(!Rising)
            {
                Box(X-41,Y+22,82,28,Ink);
                Label(X,Y+27,Num(G.distance()*.01)+TEXT(" m"),17,Tone,77,true);
            }
        }
        Box(717,402,6,6,Ink);
        Box(718,403,4,4,Snow);
        if(G.torque>0.)
        {
            Box(636,469,168,10,Ink);
            Box(638,471,164.f*float(G.torque),6,Mint);
        }
    }
    if(B.balcony() && ((G.step==Step::Carry && PlayerView.CarryAge<BalconyCarrySeconds) ||
       (Aligning && PlayerView.DropAge<BalconyAlignSeconds)))
    {
        Box(365,690,710,72,Ink);
        Label(720,704,Aligning?TEXT("Beide J-Haken über dem Handlauf ausrichten"):
            TEXT("Zu zweit über den Handlauf heben"),21,Mint,675,true);
        Box(394,742,652,4,Teal);
        Box(394,742,652.f*float(Aligning?PlayerView.DropAge/BalconyAlignSeconds:PlayerView.CarryAge/BalconyCarrySeconds),4,Mint);
        return;
    }
    if(Aligning)
    {
        Box(346,558,748,G.aligned()?134.f:165.f,Ink);
        const auto Tone=G.aligned()?Mint:Gold;
        Label(720,574,FString::Printf(TEXT("Höhe  %s cm      Seite  %s cm      Drehung  %s°"),
              *Num(G.shiftU),*Num(G.shiftV),*Num(G.skew)),23,Tone,684,true);
        Label(720,612,TEXT("Pfeile   verschieben      Q / R   drehen      Umschalt   fein"),19,Snow,677,true);
        Label(720,648,G.aligned()?(B.balcony()?TEXT("E   Beide J-Haken auf den Handlauf absenken"):TEXT("E   Modul ablegen")):
            G.guide?TEXT("G   Ausrichthilfe    /    Ziel   ± 2 cm und ± 1°"):TEXT("Ziel   ± 2 cm und ± 1°"),19,Tone,675,true);
        if(!G.aligned()) Typeface(720,682,TEXT("E   Automatisch ausrichten und ablegen"),20,Mint,683,true,1);
    }
    FString Hint;
    if(G.live()) Hint=G.finished()?TEXT("M   Bilanz öffnen         Enter   Menü"):TEXT("M   Solar-App öffnen");
    else if(G.mountView()) Hint=TEXT("E   in der Geräteansicht bestätigen");
    else if(Ladder) Hint=TEXT("W   hinauf       S   zurück       Hände frei");
    else if(Access)
    {
        if(G.ladderSet) Hint=PlayerView.DropAge<1.26?TEXT("Das Team sichert den Dachzugang …"):
            TEXT("Leiter gesichert   /   E   an die Leiter treten");
        else if(G.holdingLadder && G.distance()>G.range()) Hint=TEXT("W   zur grünen Leiter gehen    /    F   Ziel ansehen");
        else if(G.distance()>G.range()) Hint=TEXT("F   Ziel ansehen    /    W   näher gehen");
        else if(!PlayerView.InFocus) Hint=TEXT("F   Blick auf die Markierung richten");
        else if(G.holdingLadder) Hint=TEXT("E   Leiter in die grüne Kontur stellen");
        else if(G.step==Step::Guard) Hint=TEXT("E   Schutzpaket am gelben Koffer aktivieren");
        else Hint=TEXT("E   Leiter vom Gestell nehmen");
    }
    else if(Rising) Hint=FString::Printf(TEXT("Lastenlift     %.0f %%"),G.lift*100.);
    else if(Aligning) return;
    else if(G.wallTravel>0.) Hint=TEXT("LV-B094   /   Konsolen am Rahmen befestigt");
    else if(TeamLift) Hint=G.step==Step::Receive?TEXT("E   Modul mit montierten J-Haken zu zweit anheben"):
        TEXT("E   J-Haken zum Handlauf führen");
    else if(G.step==Step::Assembly)
    {
        if(G.distance()>G.range()) Hint=TEXT("Näher gehen     /     F    Blick zur Markierung");
        else if(G.fetchingStone()) Hint=TEXT("E   Einen Block vom Wagen nehmen");
        else if(G.holdingStone) Hint=TEXT("E   Block setzen    /    Spielbeispiel ohne Gewichtsangabe");
        else if(G.rig.active().type==solar::Part::Carrier)
            Hint=TEXT("E   Träger mit beiden Füßen auf die Markierungen setzen");
        else if(G.rig.active().type==solar::Part::Rail)
            Hint=TEXT("E   Profil auf die Dachhaken absenken");
        else if(G.rig.active().type==solar::Part::HandrailHook)
            Hint=TEXT("E   J-Haken hinten am Rahmen befestigen");
        else if(G.rig.active().type==solar::Part::Arm)
            Hint=TEXT("E   Teleskoparm am Modulrücken befestigen");
        else if(G.rig.active().type==solar::Part::ShortRail)
            Hint=TEXT("E   Kurzschiene unten am Geländer anlegen");
        else if(G.rig.active().type==solar::Part::Cable || G.rig.active().type==solar::Part::Clip)
            Hint=TEXT("E   Kabelweg sichern    /    stromlose Darstellung");
        else if(G.rig.active().type==solar::Part::RoofHook) Hint=TEXT("E   Dachhaken unter der Ziegelkante einsetzen");
        else Hint=TEXT("E   Bauteil an der Markierung platzieren");
        if(G.distance()<=G.range() && G.rig.active().type<=solar::Part::Arm) Hint+=TEXT("     Leertaste   Nahansicht");
    }
    else if(G.fastening())
        Hint=B.fence()?TEXT("E halten   /   Band spannen      Leertaste   Nahansicht"):
            !G.driver?TEXT("Q   Werkzeug nehmen      Leertaste   Nahansicht"):
            G.step==Step::WallAnchor?TEXT("E halten   /   Wand bohren und Anker setzen"):
            G.step==Step::Bolts?TEXT("E halten   /   Verschrauben      Leertaste   Nahansicht"):
            TEXT("E halten   /   Festziehen      Leertaste   Nahansicht");
    else Hint=G.distance()>G.range()?TEXT("Zur Markierung gehen     /     F   Blick ausrichten"):TEXT("E   oder   linke Maustaste");
    if(G.batchable() && !G.canFinishPanels())
    {
        Box(481,649,478,46,Teal);
        Label(720,661,TEXT("X    Team übernimmt Wiederholungen"),19,Mint,443,true);
    }
    const bool Basics=!TeamLift && ((Access && !G.ladderSet) || (!Access && (G.elapsed<9. || G.mountView() || (G.freePlay && !G.paid))));
    const float Width=FMath::Clamp(Hint.Len()*12.f+78.f,Basics?544.f:399.f,836.f);
    const float PromptX=720-Width*.5f;
    const bool HasKey=Hint.Len()>2 && Hint[1]==TEXT(' ') &&
        (Hint[0]==TEXT('E') || Hint[0]==TEXT('Q') || Hint[0]==TEXT('W') ||
         Hint[0]==TEXT('F') || Hint[0]==TEXT('M'));
    Round(PromptX,710,Width,Basics?73:57,14,Ink);
    if(HasKey)
    {
        const float KeyY=Basics?716.f:721.f;
        Box(PromptX+14,KeyY,36,35,Gold);
        Typeface(PromptX+32,KeyY+5,Hint.Left(1),24,OnAccent,29,true,1);
        Typeface(PromptX+65,KeyY+5,Hint.Mid(1).TrimStart(),23,Snow,Width-85,false,1);
    }
    else Label(720,Basics?720:726,Hint,23,Snow,Width-42,true);
    if(Basics)
        Label(720,753,G.mountView()?FString::Printf(TEXT("%s   /   %s m Leitung gesamt"),
            Surfaces[int(B.unitAnchor().face)],*Num(B.wireLength()*.01,2)):G.freePlay && !G.paid?
            FString(TEXT("B   Planung     WASD   gehen     F   Ziel     P   Pause")):
            FString(TEXT("WASD   gehen     Maus   sehen     F   Ziel     P   Pause")),16,Soft,Width-41,true);
}

void ASolarHUD::Hover(float X,float Y,float W,float H,float Radius)
{
    // Round places the wash. Compare against the same docked rectangle.
    if(solarfront::Rect{X,Y,W,H}.hit(HotX,HotY))
        Round(X,Y,W,H,Radius,solarui::HoverWash);
}

void ASolarHUD::Chip(float X,float Y,float W,float H,const FString& Title,bool Primary,bool Selected)
{
    using namespace solarui;
    // Pill of the art-direction mock: soft round ends, semibold caption, and
    // a trailing shortcut (" · B", " · F9", " · Tab") in its own key cap.
    const float Corner=FMath::Min(H*.36f,16.f);
    Round(X,Y,W,H,Corner,Primary?Gold:Selected?Teal:Sub);
    Hover(X,Y,W,H,Corner);
    const float TextHeight=FMath::Min(H*.45f,Primary?25.f:22.f);
    const auto Tint=Primary?OnFill:Selected?Mint:Snow;
    const int Face=Primary?1:0;
    const FString Caption=Local(Title);
    int32 Cut=INDEX_NONE;
    FString Name,Hint;
    if(Caption.FindLastChar(TCHAR(0x00b7),Cut) && Cut>0 && Cut<Caption.Len()-1)
    {
        Name=Caption.Left(Cut).TrimEnd();
        Hint=Caption.Mid(Cut+1).TrimStartAndEnd();
    }
    const bool Shortcut=!Name.IsEmpty() && ((Hint.Len()==1 && (FChar::IsUpper(Hint[0]) || FChar::IsDigit(Hint[0]))) ||
        Hint==TEXT("Tab") || Hint==TEXT("Esc") ||
        (Hint.Len()>=2 && Hint.Len()<=3 && Hint[0]==TEXT('F') && FChar::IsDigit(Hint[1]) && FChar::IsDigit(Hint[Hint.Len()-1])));
    const float CapText=TextHeight*.72f;
    const float CapW=Shortcut?FMath::Max(H*.56f,FaceWidth(Hint,CapText,0)+H*.3f):0.f;
    if(!Shortcut || W<CapW*2.6f)
    {
        DrawFace(X+W*.5f,Y+(H-TextHeight)*.5f,Caption,TextHeight,Tint,W-22,true,Face);
        return;
    }
    const float CapH=H*.52f,CapX=X+W-CapW-H*.24f;
    // Outlined key cap, as on the mock: a thin dark frame around the letter.
    const float CapY=Y+(H-CapH)*.5f,Frame=FMath::Max(1.2f,H*.03f);
    Round(CapX,CapY,CapW,CapH,CapH*.26f,Primary?rgb(0x04121c,.62f):Selected?FLinearColor(Mint.R,Mint.G,Mint.B,.62f):rgb(0x16242e,.50f));
    Round(CapX+Frame,CapY+Frame,CapW-2*Frame,CapH-2*Frame,FMath::Max(0.f,CapH*.26f-Frame),
          Primary?Gold:Selected?Teal:rgb(0xeef3f7));
    DrawFace(CapX+CapW*.5f,Y+(H-CapText)*.5f,Hint,CapText,Primary?OnFill:Selected?Mint:Snow,CapW-4,true,1);
    const float Room=CapX-X-H*.12f;
    DrawFace(X+Room*.5f+H*.06f,Y+(H-TextHeight)*.5f,Name,TextHeight,Tint,Room-14,true,Face);
}

void ASolarHUD::ScoreCard(const ASolarPawn& PlayerView)
{
    using namespace solarui;
    using namespace solarfront;
    const auto& G=PlayerView.Session;
    const auto& B=G.cfg;
    const auto* Year=B.park()?nullptr:solarreturns::PlanningYear(PlayerView);
    const bool Available=Year || B.park();
    const double Used=Year?Year->annualUsed:B.park()?G.usedYear():0.;
    const double Generated=Year?Year->generated:B.park()?G.year():0.;
    const double Credit=Year?Year->annual:solar::wholeEuros(Used);
    auto Monthly=[&](int Index){ return Year?Year->monthlyPV[Index]:B.park()?G.kWhMonth(Index):0.; };
    auto Value=[&](double Amount,const TCHAR* Unit){return Available?Num(Amount,0)+Unit:FString(TEXT("…"));};
    const bool Next=PlayerView.NextJob()>=0;
    auto Button=[&](solarfront::Rect R,const FString& Title,bool Main=false,bool Green=false)
    { Chip(R.x,R.y,R.w,R.h,Title,Main,Green); };
    // Score card after research/art/direction (screen s4): tracked caps for
    // the labels, figures in the display face with a quiet unit.
    const auto Caps=[&](float X,float Y,const FString& Text,float Height,const FLinearColor& Tint,float Width)
    {
        FaceTracking=95;
        DrawFace(X,Y,SolarShout(Local(Text)),Height,Tint,Width,false,1);
        FaceTracking=0;
    };
    const auto Figure=[&](float X,float Y,const FString& Reading,float Height,const FLinearColor& Tint,float Width)
    {
        const FString Text=Local(Reading);
        FString Digits,Tail;
        if(!solarui::splitReading(Text,Digits,Tail)) { DrawFace(X,Y,Text,Height,Tint,Width,false,3); return; }
        const float TailHeight=Height*.58f,Gap=Height*.2f;
        const float Need=FaceWidth(Digits,Height,3)+Gap+FaceWidth(Tail,TailHeight,1);
        const float Fit=Need>Width && Need>0.f?Width/Need:1.f;
        const float DigitsWidth=FaceWidth(Digits,Height,3)*Fit;
        DrawFace(X,Y,Digits,Height,Tint,DigitsWidth,false,3);
        DrawFace(X+DigitsWidth+Gap*Fit,Y+Height*.34f,Tail,TailHeight,Soft,FaceWidth(Tail,TailHeight,1)*Fit,false,1);
    };
    if(PlayerView.ReviewPage==ASolarPawn::Report::Months)
    {
        Box(52,36,1336,725,Ink);
        Label(82,53,TEXT("Ertrag im Spieljahr"),34,Snow,598);
        Button(closeChart,TEXT("Zurück zur Bilanz"),false,true);
        Label(83,118,FString::Printf(TEXT("%s    /    %d Wp    /    Schätzung mit %s"),*solarcity::place(B.city,B.localWeather),B.watts()*B.count,
            Policies[B.storage()>0.?int(G.settledPolicy):2]),20,Soft,1214);
        if(!Available) { Label(83,280,TEXT("Jahreswerte werden berechnet …"),21,Soft,1000); return; }
        double Peak=1.;
        for(int I=0;I<12;++I) Peak=FMath::Max(Peak,Monthly(I));
        for(int I=0;I<=3;++I)
            Box(84,471-85*I,1268,1,I?rgb(0x9dbaca,.14f):Edge);
        for(int I=0;I<12;++I)
        {
            const float X=138.f+I*105.f;
            const float Height=257.f*float(Monthly(I)/Peak);
            const bool Current=I==G.review.month;
            const float CapHeight=FMath::Min(Height,4.f);
            Round(X-29,471-Height,58,Height,0,Current?Gold:Teal);
            if(!Current) Box(X-29,471-Height,58,CapHeight,Mint);
            Typeface(X,432-Height,Num(Monthly(I),0),24,Current?Mint:Snow,93,true,1);
            Label(X,486,Months[I],19,Current?Mint:Soft,89,true);
        }
        Box(84,536,1268,1,Edge);
        Caps(87,563,TEXT("Erzeugung"),15,Soft,253);
        Caps(402,563,TEXT("Eigenverbrauch"),15,Soft,278);
        Caps(716,563,TEXT("Ersparnis"),15,Soft,249);
        Caps(1033,563,TEXT("CO2 vermieden"),15,Soft,280);
        Figure(86,588,Num(Generated,0)+TEXT(" kWh"),42,Snow,282);
        Figure(401,588,Num(Used,0)+TEXT(" kWh"),42,Snow,278);
        Figure(715,588,Num(Credit,Year?2:0)+TEXT(" €"),42,Mint,279);
        Figure(1032,588,Num(Used*solar::kgPerKWh,0)+TEXT(" kg"),42,Snow,272);
        const auto LoadText=Num(Year?Year->annualLoad:solar::energy::annualDemandKWh,0);
        const auto SourceNote=B.localWeather.active(B.city)?
            FString::Printf(TEXT("Monatswerte in kWh    /    Modellbedarf %s kWh pro Jahr    /    DWD · 1 km    /    Keine Ertragsgarantie"),*LoadText):
            FString::Printf(TEXT("Monatswerte in kWh    /    Modellbedarf %s kWh pro Jahr    /    NASA POWER 2021–2025    /    Keine Ertragsgarantie"),*LoadText);
        Label(87,688,SourceNote,18,Soft,1255);
        return;
    }
    Box(52,38,450,735,Ink);
    const FString Location=B.park()?FString::Printf(TEXT("SOLARPARK   /   %d FELDER   ·   %d MODULE"),G.farm.groups,G.farm.groups*B.count):
        PlayerView.CareerMode?FString::Printf(TEXT("AUFTRAG %d   /   %s"),int(B.site)+1,Sites[int(B.site)]):
        FString::Printf(TEXT("FREIES SPIEL   /   %s"),Sites[int(B.site)]);
    Caps(78,63,Location,14.5f,Mint,291);
    DrawFace(76,86,Local(TEXT("Anlage in Betrieb")),40,Snow,290,false,3);
    Label(78,141,FString::Printf(TEXT("%d × %d Wp    /    %s"),B.count,B.watts(),*solarcity::place(B.city,B.localWeather)),18,Soft,285);
    // A single mesh for the score, with a gap under the denominator.
    const int Score=G.score();
    const auto ScoreTint=Score>=70?Mint:Gold;
    const FVector2D DialCenter(LeftMargin+Unit*427,TopMargin+Unit*114);
    TArray<FCanvasUVTri> Gauge;
    constexpr int Segments=64;
    Gauge.Reserve(2*(Segments+1));
    auto PaintScoreArc=[&](double Start,double End,const FLinearColor& Tint)
    {
        if(End<=Start) return;
        const int Steps=FMath::CeilToInt32((End-Start)*Segments);
        FVector2D Prior=FVector2D::ZeroVector;
        for(int K=0;K<=Steps;++K)
        {
            const double A=(126.+288.*(Start+(End-Start)*K/Steps))*solar::rad;
            const FVector2D Ray=FVector2D(FMath::Cos(A),FMath::Sin(A))*Unit;
            if(K)
            {
                AddTriangle(Gauge,DialCenter+Prior*42.,DialCenter+Prior*48.,DialCenter+Ray*48.,Tint,Tint,Tint);
                AddTriangle(Gauge,DialCenter+Prior*42.,DialCenter+Ray*48.,DialCenter+Ray*42.,Tint,Tint,Tint);
            }
            Prior=Ray;
        }
    };
    const double Fill=FMath::Clamp(Score/100.,0.,1.);
    PaintScoreArc(0.,Fill,ScoreTint);
    PaintScoreArc(Fill,1.,Sub);
    solarui::Translucent(Canvas,MoveTemp(Gauge));
    DrawFace(426,90,FString::FromInt(Score),41,Snow,72,true,3);
    Label(427,133,TEXT("von 100"),15,Soft,61,true);
    Box(78,186,398,1,Edge);
    auto Stat=[&](float X,float Y,const TCHAR* Caption,const FString& Reading,bool Highlight=false)
    {
        Caps(X,Y+2,Caption,13.5f,Soft,184);
        Figure(X-1,Y+21,Reading,32,Highlight?Mint:Snow,184);
    };
    Stat(78,213,B.park()?TEXT("Ertrag je Feld / Jahr"):TEXT("Erzeugung / Jahr"),Value(Generated,TEXT(" kWh")));
    Stat(287,213,TEXT("Selbst genutzt"),Value(Used,TEXT(" kWh")));
    if(B.park()){
        Stat(78,291,TEXT("Im Park verkauft"),Num(G.farm.sold,0)+TEXT(" kWh"));
        Stat(287,291,TEXT("Parkguthaben"),Num(G.farm.budget,0)+TEXT(" Punkte"));
    }else{
        Stat(78,291,TEXT("CO2 vermieden"),Value(Used*solar::kgPerKWh,TEXT(" kg")));
        Stat(287,291,TEXT("Ersparnis / Jahr"),Available?Num(Credit,2)+TEXT(" €"):FString(TEXT("…")),true);
    }
    Box(78,389,398,1,Edge);
    Coin(93,420,12,CoinGold);
    Typeface(119,408,PlayerView.CareerMode && Score>=70?Medals[int(B.site)]:TEXT("Münzen verdient"),21,Snow,250,false,1);
    DrawFace(432,401,FString::Printf(TEXT("+%d"),PlayerView.Award),32,CoinGold,86,true,3);
    const TCHAR* Tip=!PlayerView.SaveOk?TEXT("Spielstand konnte nicht gespeichert werden."):
        G.score()<70?TEXT("Ab 70 Punkten gibt es Münzen."):
        PlayerView.CareerMode && int(B.site)==5?TEXT("Alle sechs Aufträge geschafft."):
        TEXT("Nur der Zuwachs zählt als Belohnung.");
    Label(78,452,Tip,15,PlayerView.SaveOk?Soft:Warn,394);
    Round(simulate.x,simulate.y,simulate.w,simulate.h,16,Gold);
    Hover(simulate.x,simulate.y,simulate.w,simulate.h,16);
    const bool FreeScore=G.freePlay && !PlayerView.CareerMode && !B.park();
    Typeface(simulate.x+18,simulate.mid()-12,B.park()?TEXT("Musterfeld simulieren"):
        TEXT("Dauerbetrieb starten"),24,OnFill,FreeScore?256.f:310.f,false,1);
    if(FreeScore) Label(simulate.x+simulate.w-81,simulate.mid()-10,TEXT("Enter"),18,OnAccent,60,true);
    Arrow(simulate.x+simulate.w-29,simulate.mid(),9,OnFill);
    // Secondary actions as quiet pills, as on the mock.
    Button(day,TEXT("Sonnenlauf & Vergleich"));
    Button(phone,TEXT("Solar-App"));
    Button(annual,TEXT("12 Monate"));
    if(FreeScore)
    {
        Button(newPlan,Local(TEXT("Testen & vergleichen"))+TEXT("   ·   L"));
    }
    else
    {
        Button(newPlan,B.park()?FString(TEXT("Nächstes Betriebsjahr   ·   Enter")):
            Next?FString::Printf(TEXT("Weiter  ·  %s"),Sites[int(B.site)+1]):FString(TEXT("Zur Anlage")));
        Button(saveLab,TEXT("Testen   ·   L"));
    }
    Hover(homeMenu.x,homeMenu.y,homeMenu.w,homeMenu.h,6);
    Label(homeMenu.center(),722,TEXT("Hauptmenü"),18,Soft,156,true);
}

#include "SolarPhonePanel.inl"
#include "SolarParkPanel.inl"

void ASolarHUD::TimePanel(const ASolarPawn& PlayerView)
{
    using namespace solarui;
    using namespace solarfront;
    const auto& G=PlayerView.Session;
    const auto& B=G.cfg;
    const auto& R=G.review;
    const auto& Curve=R.curves[R.model];
    auto Button=[&](solarfront::Rect Rct,const FString& Title,bool Main=false,bool Green=false)
    { Chip(Rct.x,Rct.y,Rct.w,Rct.h,Title,Main,Green); };
    // Same card language as the score card: tracked caps, display figures.
    const auto Caps=[&](float X,float Y,const FString& Text,float Height,const FLinearColor& Tint,float Width)
    {
        FaceTracking=95;
        DrawFace(X,Y,SolarShout(Local(Text)),Height,Tint,Width,false,1);
        FaceTracking=0;
    };
    const auto Figure=[&](float X,float Y,const FString& Reading,float Height,const FLinearColor& Tint,float Width)
    {
        const FString Text=Local(Reading);
        FString Digits,Tail;
        if(!solarui::splitReading(Text,Digits,Tail)) { DrawFace(X,Y,Text,Height,Tint,Width,false,3); return; }
        const float TailHeight=Height*.62f,Gap=Height*.2f;
        const float Need=FaceWidth(Digits,Height,3)+Gap+FaceWidth(Tail,TailHeight,1);
        const float Fit=Need>Width && Need>0.f?Width/Need:1.f;
        const float DigitsWidth=FaceWidth(Digits,Height,3)*Fit;
        DrawFace(X,Y,Digits,Height,Tint,DigitsWidth,false,3);
        DrawFace(X+DigitsWidth+Gap*Fit,Y+Height*.30f,Tail,TailHeight,Soft,FaceWidth(Tail,TailHeight,1)*Fit,false,1);
    };
    Box(48,33,455,741,Ink);
    Round(done.x,done.y,done.w,done.h,23,Sub);
    Hover(done.x,done.y,done.w,done.h,23);
    Arrow(done.center(),done.mid(),8,Snow,true);
    DrawFace(134,63,Local(TEXT("Sonnenlauf")),27,Snow,166,false,3);
    Button(compare,TEXT("Vergleich"),false,true);
    Round(playClock.x,playClock.y,playClock.w,playClock.h,26,Gold);
    if(R.running)
        for(float X:{92.f,103.f}) Box(X,137,6,20,Ink);
    else
        for(int I=0;I<16;++I) Box(94+I,136+I*.67f,1.2f,22-I*1.34f,Ink);
    DrawFace(141,118,solarui::Time(R.hour),45,Snow,180,false,3);
        const TCHAR* Rates[]={TEXT("28 s/h"),TEXT("7 s/h"),TEXT("2 s/h"),TEXT("0,5 s/h"),TEXT("10.800×"),TEXT("36.000×"),TEXT("108.000×")};
    static_assert(UE_ARRAY_COUNT(Rates)==solar::Review::rateCount);
    Button(speed,Rates[R.rate]);
    Caps(75,197,TEXT("AC jetzt"),13.5f,Soft,105);
    Caps(202,197,TEXT("PV gesamt"),13.5f,Soft,122);
    Caps(354,197,TEXT("Ersparnis"),13.5f,Soft,122);
    Figure(74,217,FString::Printf(TEXT("%.0f W"),R.now[R.model]),26,Mint,118);
    Figure(201,217,Num(R.today().ac+R.today().captured,2)+TEXT(" kWh"),26,Snow,140);
    Figure(353,217,Num(R.today().used*solar::euroPerKWh,2)+TEXT(" €"),26,Mint,120);
    const auto SunHours=solarui::Time(Curve.dawn)+TEXT(" – ")+solarui::Time(Curve.dawn+Curve.steps*Curve.spacing);
    Label(75,269,TEXT("Tageslicht   ")+SunHours,16,Soft,220);
    Label(303,269,Num(R.today().used,2)+TEXT(" kWh genutzt"),16,Mint,174);
    // Scale from the active system, not an 800 W assumption.
    const double Top=FMath::Max(800.,B.acLimitW());
    const float Pitch=plot.w/96.f;
    for(int H=0;H<96;++H)
    {
        const double Hour=(H+.5)*.25;
        const double SinceStart=std::fmod(Hour+24.-R.start*.25,24.);
        const auto Tone=SinceStart<R.length()?Mint:Teal;
        const float Height=FMath::Clamp(float(Curve.at(Curve.ac,Hour)/Top)*72.f,1.7f,72.f);
        const float X=plot.x+Pitch*H;
        Box(X,388-Height,Pitch-.7f,Height,Tone);
        if(H%24==0) Label(X,394,FString::FromInt(H/4)+TEXT(" h"),14,Soft,48);
    }
    Label(446,394,TEXT("24 h"),14,Soft,42);
    Box(plot.x+float(R.hour)*Pitch*4,312,2,77,Gold);
    Label(75,293,TEXT("Abgeregelt ")+Num(R.limited,0)+TEXT(" W"),15,Soft,160);
    if(R.captured>.5) Label(241,293,TEXT("DC extra ")+Num(R.captured,0)+TEXT(" W"),15,Mint,146);
    Label(395,293,Num(Top,0)+TEXT(" W"),15,Soft,88);
    Button(month,Months[R.month]);
    Arrow(month.x+18,month.mid(),6,Snow,true);
    Arrow(month.x+month.w-18,month.mid(),6,Snow);
    Button(nextPage,B.count>4?FString::Printf(TEXT("Module  %d / %d"),PlayerView.MeterPage+1,(B.count+3)/4):TEXT("Modulleistung"),false,B.count>4);
    if(B.count>4) Arrow(nextPage.x+nextPage.w-17,nextPage.mid(),6,Mint);
    for(int I=0;I<4;++I)
    {
        const int M=PlayerView.MeterPage*4+I;
        if(M>=B.count) break;
        const float Y=490.f+I*33.f;
        Label(75,Y,FString::Printf(TEXT("Modul %d"),M+1),17,Soft,88);
        Round(165,Y+6,91,7,3.5f,Teal);
        {
            const float Part=91.f*float(FMath::Clamp(R.module[M]/B.watts(),0.,1.));
            if(Part>0.f) Round(165,Y+6,Part,7,FMath::Min(3.5f,Part*.5f),Mint);
        }
        Label(271,Y,Num(R.module[M],0)+TEXT(" W"),17,Snow,77);
        Label(356,Y,Num(R.moduleWh[M]*.001,2)+TEXT(" kWh"),17,Snow,121);
    }
    Label(75,633,Period(R),18,Soft,235);
    Label(331,633,TEXT("AC  ")+Num(R.windowWh[R.model]*.001,2)+TEXT(" kWh"),18,Mint,148);
    Button(period(0),TEXT("Von jetzt"));
    Button(period(1),TEXT("Bis jetzt"));
    Button(period(2),TEXT("24 Stunden"));
    Label(75,732,TEXT("Modelltag  ·  Zeit im Diagramm anklicken"),16,Soft,403);
    auto* PC=GetOwningPlayerController();
    TArray<FVector2D> Shown;
    if(PC) for(int I=PlayerView.MeterPage*4;I<FMath::Min(B.count,PlayerView.MeterPage*4+4);++I)
    {
        const auto C=B.local(I,0.,0.,4.);
        FVector2D Projected;
        if(!PC->ProjectWorldLocationToScreen(FVector(C.x,C.y,C.z),Projected)) continue;
        const float X=float((Projected.X-LeftMargin)/Unit),Y=float((Projected.Y-TopMargin)/Unit);
        if(X<541 || X>1399 || Y<31 || Y>780) continue;
        bool Overlap=false;
        for(const auto& P:Shown)
            if(std::abs(P.X-X)<39. && std::abs(P.Y-Y)<36.) Overlap=true;
        if(Overlap) continue;
        Shown.Emplace(X,Y);
        Round(X-16,Y-16,32,32,16,Ink);
        Label(X,Y-10,FString::FromInt(I+1),17,Mint,30,true);
    }
}

void ASolarHUD::Compare(const ASolarPawn& PlayerView)
{
    using namespace solarui;
    const auto& G=PlayerView.Session;
    const auto& B=G.cfg;
    const auto& R=G.review;
    const auto& Data=R.curves;
    const int Q=B.column(G.settledPolicy);
    const auto* Years=B.park()?nullptr:solarreturns::PanelComparison(PlayerView);
    const TCHAR* Names[]={TEXT("Jolywood JW-HD108N-R2"),TEXT("AIKO A480-MCE54Db"),TEXT("Ulica UL-450M-108BDGN"),TEXT("RENEPV RFMM10NH6-250")};
    const FLinearColor Tones[]={rgb(0x54b8ff),Mint,Gold,rgb(0xd0aafc)};
    Box(66,39,1308,727,Ink);
    DrawFace(99,62,Local(TEXT("Module im Vergleich")),37,Snow,570,false,3);
    Label(709,73,Period(R)+TEXT("     /     ")+Months[R.month]+TEXT("     /     ")+solarui::Time(R.hour),22,Mint,613);
    Label(100,119,FString::Printf(TEXT("%s   /   %d Module   /   %.0f°   /   gleiche Ausrichtung je Platz   /   Limit %.0f W   /   %s   /   %s"),
        *solarcity::place(B.city,B.localWeather),B.count,B.tilt(),B.acLimitW(),*DeviceName(B),Policies[B.storage()>0.?int(G.settledPolicy):2]),18,Soft,1231);
    const TCHAR* Heads[]={TEXT("Modell"),TEXT("Wp je Modul"),TEXT("AC jetzt · W"),TEXT("AC · kWh"),TEXT("PV/Jahr · kWh"),
                          TEXT("kWh / kWp"),TEXT("Eigen · kWh/a"),TEXT("Wert · €/a")};
    const float Cols[]={100,405,551,682,812,954,1090,1241,1355};
    // Units stay in their own case, so the heads are not set in capitals.
    for(int I=0;I<8;++I) DrawFace(Cols[I],167,Local(Heads[I]),15.5f,Soft,Cols[I+1]-Cols[I]-12,false,1);
    Box(96,187,1246,1,Edge);
    for(int I=0;I<4;++I)
    {
        const float Y=201.f+I*50.f;
        if(I==R.model) Round(88,Y-11,1262,43,12,Teal);
        const auto* Year=Years?&(*Years)[I]:nullptr;
        const bool Ready=B.park() || (Year && Year->valid);
        const double PV=Year?Year->generated:B.park()?R.estimate[I].generated(Q):0.;
        const double Used=Year?Year->annualUsed:B.park()?R.estimate[I].usedKWh[Q]:0.;
        const double Vals[]={double(R.nameplate[I]),R.now[I],R.windowWh[I]*.001,PV,
            PV*1000./(B.count*R.nameplate[I]),Used,Year?Year->annual:Used*solar::euroPerKWh};
        Round(96,Y,5,21,2.5f,Tones[I]);
        Label(111,Y,Names[I],19,Snow,282);
        for(int J=0;J<7;++J)
        {
            const FString Value=J<3 || Ready?Num(Vals[J],J==2 || J==6?2:0):FString(Year?TEXT("–"):TEXT("…"));
            Label(Cols[J+1],Y,Value,20,I==R.model?Mint:Snow,Cols[J+2]-Cols[J+1]-12);
        }
    }
    Label(101,408,B.park()?TEXT("AC-Tageskurve in Watt   ·   PV-Jahresertrag inkl. Speicherladung"):
        TEXT("AC am Mustertag in Watt · PV-Jahr wie in der Bilanz, inkl. Speicherladung"),19,Snow,745);
    Label(858,409,TEXT("Markierte Zeile = aktuelle Anlage"),17,Mint,433);
    const float X0=158.f,Width=1148.f;
    const double Top=FMath::Max(800.,B.acLimitW());
    for(int J=0;J<=2;++J)
    {
        const float Y=592.f-71.f*J;
        Label(100,Y-7,Num(Top*J*.5,0),15,Soft,51);
        Box(X0,Y,Width,1,Teal);
    }
    for(int H=0;H<=24;H+=4)
        Label(X0+Width*H/24.f,603,FString::FromInt(H)+TEXT(" h"),15,Soft,55,true);
    for(int I=3;I>=0;--I)
    {
        auto Y=[&](int H){return 592.f-float(FMath::Clamp(Data[I].at(Data[I].ac,H*.25)/Top,0.,1.))*142.f;};
        for(int H=1;H<=96;++H)
            Line(X0+Width*(H-1)/96.f,Y(H-1),X0+Width*H/96.f,Y(H),I==R.model?3.9f:1.9f,Tones[I]);
    }
    Box(X0+Width*float(R.hour)/24.f,445,2,150,Snow);
    Label(100,645,TEXT("Gleiches Siliziummodell und gleicher Verbrauch. Abmessungen, Preis und Eignung der Halterung sind nicht bewertet."),18,Soft,1234);
    using namespace solarfront;
    Chip(compareBack.x,compareBack.y,compareBack.w,compareBack.h,TEXT("Zurück zur Bilanz"),true);
    Chip(compareClock.x,compareClock.y,compareClock.w,compareClock.h,R.running?TEXT("Pause"):TEXT("Start"));
    Chip(compareMonth.x,compareMonth.y,compareMonth.w,compareMonth.h,Months[R.month]);
    Arrow(compareMonth.x+19,compareMonth.mid(),6,Snow,true);
    Arrow(compareMonth.x+compareMonth.w-19,compareMonth.mid(),6,Snow);
    Label(740,703,TEXT("J / L    ±15 Min.     I / O    Intervall     H    ganzer Tag"),18,Soft,585);
}

void ASolarHUD::MeterSetup(const ASolarPawn& PlayerView)
{
    using namespace solarui;
    const auto& G=PlayerView.Session;
    const auto& B=G.cfg;
    const int S=G.smartPage;
    const TCHAR* Steps[]={TEXT("Messort prüfen"),TEXT("Einbau"),TEXT("App verbinden"),TEXT("Wert prüfen")};
    const TCHAR* Heads[]={TEXT("Wo wird gemessen?"),TEXT("Einbau durch die Elektrofachkraft"),
        TEXT("Messgerät in der App hinzufügen"),TEXT("Was zeigt der Smart Meter an?")};
    const TCHAR* Actions[]={TEXT("E    Fachbetrieb beauftragen"),TEXT("E    Übergabe bestätigen"),TEXT("E    In der Spiel-App koppeln")};
    const auto Muted=FLinearColor(.117f,.228f,.247f);
    DrawRect(Dim,0,0,float(Canvas->SizeX),float(Canvas->SizeY));
    Box(128,70,1184,669,Ink);
    Label(178,106,TEXT("05   /   MONTAGE      ·      SMART METER"),18,Mint,454);
    Label(1262-514,106,MeterName(B),19,Snow,514);
    for(int K=0;K<4;++K)
    {
        const float X=178.f+K*274.f;
        Box(X,158,262,5,K==S?Accent:K<S?Mint:Muted);
        Label(X,176,FString::Printf(TEXT("0%d    %s"),K+1,Steps[K]),18,K==S?Accent:K<S?Snow:Soft,262);
    }
    Label(178,227,Heads[S],33,Snow,1080);
    Box(178,288,1084,278,Panel);
    // Closed housings only. These arrows describe data and energy, never wiring.
    auto Instrument=[&](float X,float Y,bool On)
    {
        if(B.solixMeter())
        {
            // AE1X0311. Draw the narrow face plus the stepped right side,
            // with a DIN recess at the back. Readings are in the app.
            const auto Case=FLinearColor(.039f,.046f,.054f);
            const auto CaseRim=FLinearColor(.15f,.17f,.19f);
            const auto Lens=FLinearColor(.013f,.41f,1.f);
            Box(X+36,Y,40,114,CaseRim);
            Box(X+57,Y+1,19,112,Case);
            Box(X+72,Y+38,5,38,Panel);
            Box(X+37,Y+1,19,112,Case);
            Box(X+39,Y+3,15,108,Muted);
            Box(X+35,Y+32,23,49,Ink);
            Box(X+31,Y+34,22,46,CaseRim);
            Box(X+32,Y+35,20,44,Case);
            Box(X+33,Y+40,18,38,Ink);
            Box(X+36,Y+44,12,2,Soft);
            for(int I=0;I<5;++I) Box(X+37+I*2,Y+48,1,1,Soft);
            for(int I=0;I<3;++I)
            {
                Box(X+38,Y+54+I*5,4,1,Soft);
                Box(X+44,Y+53+I*5,3,3,On?Lens:Muted);
            }
            Box(X+39,Y+69,6,6,CaseRim);
            Box(X+40,Y+70,4,4,Ink);
            Box(X+44,Y+88,5,5,Gold);
            Box(X+46,Y+90,1,1,Ink);
            return;
        }
        if(B.dtsuMeter())
        {
            // DTSU666-H. Closed terminal covers, an offset LCD and three keys.
            const auto Blue=FLinearColor(.011f,.34f,.65f);
            const auto Lcd=On?FLinearColor(.32f,.59f,.93f):FLinearColor(.06f,.081f,.038f);
            Box(X+14,Y,82,114,Soft);
            for(int J=0;J<2;++J)
            {
                Box(X+16,Y+1+84*J,78,28,Snow);
                for(int I=0;I<2;++I) Box(X+20+67*I,Y+3+105*J,3,3,Ink);
            }
            Box(X+14,Y+30,82,54,Soft);
            Box(X+15,Y+31,80,51,Snow);
            Box(X+17,Y+33,76,3,Blue);
            Box(X+17,Y+36,17,4,Blue);
            Box(X+21,Y+37,10,1,Snow);
            Box(X+55,Y+39,34,1,Muted);
            Box(X+32,Y+44,57,20,Muted);
            Box(X+34,Y+46,53,16,Lcd);
            if(On) Label(X+60,Y+45,TEXT("kWh"),13,OnAccent,48,true);
            Box(X+41,Y+72,3,3,Blue);
            for(int I=0;I<3;++I) Box(X+20,Y+48+I*6,9,1,Muted);
            for(int I=0;I<3;++I) Box(X+47+14*I,Y+68,10,7,Blue);
            return;
        }
        if(solar::meterchoice::handoverIcon(B.meterId,On,[&](int U,int V,int W,int H,int R,int Color){
            Round(X+float(U),Y+float(V),float(W),float(H),float(R),rgb(Color));
        }))return;
        Box(X,Y,110,114,On?Snow:Muted);
        Box(X+12,Y+15,86,42,Ink);
        Label(X+55,Y+25,On?TEXT("kWh"):TEXT("–"),19,On?Mint:Soft,72,true);
        Box(X+12,Y+76,11,11,On?Teal:Panel);
        for(int J=0;J<6;++J) Box(X+43+8*J,Y+77,4,19,Muted);
    };
    auto Roof=[&](float X,float Y)
    {
        Line(X-71,Y+7,X,Y-48,6,Mint); Line(X,Y-48,X+71,Y+7,6,Mint);
        Box(X-55,Y+6,110,68,Muted); Box(X-42,Y+20,26,23,Mint);
        Box(X+9,Y+20,28,54,Panel); Box(X+29,Y+46,3,3,Accent);
    };
    if(S<2)
    {
        // Bring the same device from the equipment carton to a closed cabinet.
        Box(224,319,222,193,Muted); Box(230,325,210,181,Ink);
        Box(244,341,182,147,Panel); Box(408,402,6,26,Soft);
        if(S==0)
        {
            for(int J=0;J<6;++J) Box(264+23*J,376,17,58,Muted);
            Instrument(494,358,false);
            Label(549,493,TEXT("Paket 03"),16,Mint,164,true);
            Label(335,522,TEXT("Zählerschrank"),16,Soft,210,true);
        }
        else
        {
            Instrument(273,358,true);
            Line(491,412,523,444,8,Accent); Line(523,444,585,378,8,Accent);
            Label(335,522,TEXT("Übergeben"),16,Accent,212,true);
        }
        Label(668,341,S==0?TEXT("Bezug und Einspeisung"):TEXT("Verteilung geschlossen lassen"),25,Accent,556);
        Label(668,396,S==0?TEXT("Der Fachbetrieb prüft Modell, Platz und Messort."):TEXT("Die Fachkraft montiert und prüft das Gerät."),20,Snow,559);
        Label(668,435,S==0?TEXT("Gemessen wird der Austausch mit dem Stromnetz."):TEXT("Nach der Freigabe übernimmst du die App."),20,Snow,559);
        Label(668,491,S==0?TEXT("Der Zähler des Messstellenbetreibers bleibt bestehen."):TEXT("Im Spiel ist der Einbau an dieser Stelle abgeschlossen."),17,Soft,559);
    }
    else if(S==2)
    {
        Instrument(247,365,true);
        for(int J=0;J<9;++J) Box(378+J*13,421,7,5,Mint);
        Box(508,322,112,208,Muted); Box(514,328,100,196,Ink);
        Box(547,338,34,4,Muted);
        Box(541,419,46,5,Accent); Box(562,399,5,45,Accent);
        Box(545,509,38,3,Soft);
        Label(685,341,MeterName(B),25,Accent,527);
        Label(685,396,UTF8_TO_TCHAR(solar::meterchoice::note(B.unit,B.dock,B.meterId)),19,Snow,530);
        Label(685,435,TEXT("Gerätenamen mit der Bestellung abgleichen."),20,Snow,530);
        Label(685,491,TEXT("Simulation der Kopplung, keine echte App-Verbindung."),17,Soft,530);
    }
    else
    {
        for(int J=0;J<3;++J)
        {
            const float X=295.f+J*60.f;
            Box(X,348,54,85,Muted);
            for(int I=1;I<4;++I) Box(X,348+21*I,54,2,Panel);
        }
        for(int J=0;J<2;++J)
        {
            const float X=520.f+J*300.f;
            Line(X,394,X+88,394,4,J==0?Mint:Gold);
            if(J==0)
            {
                Line(X+73,382,X+88,394,4,Mint);
                Line(X+73,406,X+88,394,4,Mint);
            }
        }
        Roof(712,376);
        Instrument(987,335,true);
        Label(381,466,TEXT("PV    300 W"),23,Mint,250,true);
        Label(712,466,TEXT("Haus    420 W"),23,Snow,250,true);
        Label(1042,466,TEXT("Netz    ?"),23,Mint,260,true);
        Label(720,518,G.wrongReading?TEXT("Das Haus benötigt 120 W mehr, als die Anlage liefert. Versuche es noch einmal."):
            TEXT("Beispielwerte zur Prüfung    ·    Batterie im Ruhezustand"),18,G.wrongReading?Mint:Soft,1014,true);
    }
    if(S>0)
    {
        Box(178,597,261,68,Teal); Label(308,619,TEXT("Rücktaste   Zurück"),19,Snow,232,true);
    }
    if(S==3)
    {
        Box(549,597,350,68,Teal); Box(915,597,347,68,Teal);
        Label(724,618,TEXT("1    120 W Netzbezug"),21,Snow,318,true);
        Label(1089,618,TEXT("2    120 W Einspeisung"),21,Snow,316,true);
    }
    else
    {
        Box(714,597,548,68,Accent); Label(988,618,Actions[S],22,OnAccent,507,true);
    }
    Label(178,692,TEXT("Schematische Darstellung im Spiel     /     Arbeiten im Zählerschrank nur durch eine Elektrofachkraft."),17,Soft,1081);
}

#include "SolarSettingsPanel.inl"
#include "Misc/ScopeExit.h"
#include "SolarFirstPanel.inl"

void ASolarHUD::DrawHUD()
{
    Super::DrawHUD();
    using namespace solarui;
    const ASolarPawn* PlayerView=Cast<ASolarPawn>(GetOwningPawn());
    if(!Canvas || !GEngine || !PlayerView || PlayerView->HideFrameHud() || Canvas->SizeX<=0 || Canvas->SizeY<=0) return;
    if(DisplayLanguage!=PlayerView->Settings.language)
    {
        DisplayLanguage=PlayerView->Settings.language;
        DisplayLabels.Reset();
    }
    Unit=FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/810.f);
    LeftMargin=(Canvas->SizeX-Unit*1440.f)*.5f;
    TopMargin=(Canvas->SizeY-Unit*810.f)*.5f;
    static const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("SolarClassicHome"));
    solarfront::homeLayout=solarfront::planHome(float(Canvas->SizeX),float(Canvas->SizeY),Classic);
    // Live overview: dashboard to the top left, actions to the top right,
    // view switch and the tab bar to the bottom centre. Other pages and all
    // dialogs keep the plain frame until each has been laid out.
    solarfront::DockPlan LiveDock;
    LiveDock.scale=Classic?1.f:solarfront::dockScale(float(Canvas->SizeX),float(Canvas->SizeY));
    LiveDock.left=-LeftMargin/Unit; LiveDock.right=1440.f+LeftMargin/Unit;
    LiveDock.top=-TopMargin/Unit; LiveDock.bottom=810.f+TopMargin/Unit;
    LiveDock.count=4;
    LiveDock.groups[0]={-4000.f,-4000.f,470.f,705.f,0.f,0.f};
    LiveDock.groups[1]={500.f,-4000.f,5000.f,230.f,1.f,0.f};
    LiveDock.groups[2]={470.f,590.f,5000.f,5000.f,.5f,1.f};
    LiveDock.groups[3]={-4000.f,705.f,5000.f,5000.f,.5f,1.f};
    const bool LiveSheet=PlayerView->Life.active && PlayerView->AppView==0 && !PlayerView->UpgradeComparing;
    solarfront::dockPlan=LiveSheet && !PlayerView->SettingsOpen && !PlayerView->MaterialsOpen &&
        PlayerView->CityChoice<0 && !PlayerView->StartTime.open?LiveDock:solarfront::DockPlan{};
    float MX=-1.f,MY=-1.f;
    auto* PC=GetOwningPlayerController();
    const bool Pointing=PC && PC->bShowMouseCursor && solarrun::Pointer(PC,MX,MY);
    HotX=Pointing && !PlayerView->Paused?MX:-1.f;
    HotY=Pointing && !PlayerView->Paused?MY:-1.f;
    if(PlayerView->MaterialsOpen) { MaterialsPanel(*PlayerView); return; }
    if(PlayerView->SettingsOpen)
    {
        HotX=Pointing?MX:-1.f;
        HotY=Pointing?MY:-1.f;
        SettingsPanel(*PlayerView);
        if(PlayerView->FirstGuide.page==solarintro::Page::Tariff && solar::contract::editor.visible)
            FirstPanel(*PlayerView);
        return;
    }
    const bool FirstSheet=PlayerView->FirstGuide.open();
    if(FirstSheet) HotX=HotY=-1.f;
    ON_SCOPE_EXIT
    {
        if(FirstSheet)
        {
            HotX=Pointing?MX:-1.f;
            HotY=Pointing?MY:-1.f;
            FirstPanel(*PlayerView);
        }
    };
    if(PlayerView->CityChoice>=0) { CityPanel(*PlayerView); return; }
    if(PlayerView->StartTime.open)
    {
        HotX=HotY=-1.f;
        if(PlayerView->AppView==8) TestBenchPanel(*PlayerView);
        else
        {
            // The dashboard behind the dialog keeps its docked size.
            if(LiveSheet) solarfront::dockPlan=LiveDock;
            LifeScreen(*PlayerView);
            solarfront::dockPlan=solarfront::DockPlan{};
        }
        HotX=Pointing?MX:-1.f;
        HotY=Pointing?MY:-1.f;
        StartTimePanel(*PlayerView);
        return;
    }
    if(PlayerView->AppView==8 || PlayerView->AppView==9)
    {
        if(PlayerView->AppView==8)
        {
            if(PlayerView->ACLane>=0)
            {
                HotX=HotY=-1.f;
                TestBenchPanel(*PlayerView);
                HotX=Pointing?MX:-1.f;
                HotY=Pointing?MY:-1.f;
                ACLimitPanel(*PlayerView);
            }
            else TestBenchPanel(*PlayerView);
        }
        else ArchivePanel(*PlayerView);
        return;
    }
    const auto& G=PlayerView->Session;
    if(PlayerView->NextJobPrompt && PlayerView->NextJob()>=0)
    {
        using namespace solarfront;
        dockPlan=DockPlan{};
        if(G.celebration>0.) Celebrate(*PlayerView);
        const auto& Card=jobPrompt;
        Round(Card.x,Card.y,Card.w,Card.h,24,Ink);
        const int Destination=PlayerView->NextJob();
        const FString Completed=Local(TEXT("Auftrag abgeschlossen"))+
            FString::Printf(TEXT("   ·   %d / 100 "),G.score())+Local(TEXT("Punkte"));
        DrawFace(Card.center(),Card.y+20,Completed,19,Mint,Card.w-52,true,1);
        Typeface(Card.center(),Card.y+51,TEXT("Zum nächsten Auftrag wechseln?"),30,Snow,Card.w-52,true,1);
        Chip(jobStay.x,jobStay.y,jobStay.w,jobStay.h,TEXT("Dauerbetrieb"),false,false);
        const FString ContinueText=Local(TEXT("Weiter"))+TEXT("   ·   ")+Local(Sites[Destination]);
        Chip(jobContinue.x,jobContinue.y,jobContinue.w,jobContinue.h,ContinueText,true,false);
        return;
    }
    if(G.crewLeft>0. && !PlayerView->Paused)
    {
        const TCHAR* TaskName=G.canFinishPanels()?TEXT("Module platzieren"):G.rigging()?PieceName(G.rig.active().type):
            G.linkView()?TEXT("Kabel verlegen"):TEXT("Montage");
        Round(430,707,580,59,12,Ink);
        Label(720,717,TaskName,20,Mint,545,true);
        Box(457,750,526,4,Teal);
        Box(457,750,526.f*float(1.-G.crewLeft),4,Mint);
        return;
    }
    if(PlayerView->ArrayReveal>0. && !PlayerView->Paused)
    {
        const auto& B=G.cfg;
        if(PlayerView->ShowingArray())
        {
            Round(508,719,424,54,12,Ink);
            Label(720,732,FString::Printf(TEXT("%d %s   ·   %d Wp"),B.count,
                B.count==1?TEXT("Modul"):TEXT("Module"),B.count*B.watts()),24,Mint,390,true);
        }
        // Cut under a brief dip so an indoor inverter never requires a
        // camera flight through a wall. Do not cover the pause menu.
        const float Shade=1.f-FMath::Min(1.f,float(std::abs(PlayerView->ArrayReveal-.28)/.145));
        if(Shade>0.f) DrawRect(FLinearColor(.004f,.012f,.02f,Shade),0,0,Canvas->SizeX,Canvas->SizeY);
        return;
    }
    if(G.acView())
    {
#include "SolarACPanel.inl"
    }
    else if(PlayerView->Session.step==solar::Step::Select) Menu(*PlayerView);
    else if(PlayerView->Session.meterPending()) MeterSetup(*PlayerView);
    else if(PlayerView->Session.cablePending()) CableStation(*PlayerView);
    else if(PlayerView->Life.active)
    {
        if(PlayerView->AppView==solarphone::liveView) Phone(*PlayerView);
        else LifeScreen(*PlayerView);
    }
    else if(PlayerView->Session.editing) Designer(*PlayerView);
    else if(PlayerView->Session.stage==solar::Stage::Order) OrderSheet(*PlayerView);
    else if(PlayerView->Session.delivering()) Delivery(*PlayerView);
    else if(PlayerView->ParkDashboard()) ParkPanel(*PlayerView);
    else if(PlayerView->Session.finished() && PlayerView->Session.phone && PlayerView->Session.review.compare)
        Compare(*PlayerView);
    else if(PlayerView->Session.phone && PlayerView->Session.finished() && PlayerView->ReviewPage!=ASolarPawn::Report::App)
        ScoreCard(*PlayerView);
    else if(PlayerView->Session.phone) Phone(*PlayerView);
    else if(PlayerView->Session.finished()) TimePanel(*PlayerView);
    else Guide(*PlayerView);
    const bool InstantShow=G.skippedInstallation &&
        ((PlayerView->Life.active && PlayerView->AppView==0) || G.step==solar::Step::Manage);
    if(G.celebration>0. && !G.editing && !G.review.compare && PlayerView->ReviewPage==ASolarPawn::Report::Score &&
       (InstantShow || (!PlayerView->ParkDashboard() && !PlayerView->Life.active)))
        Celebrate(*PlayerView);
    const bool WiringBanner=G.linkView() && (G.cfg.groupedPV() || G.cfg.solarbankMax());
    if(!G.acView() && !PlayerView->Session.meterPending() && !PlayerView->Session.cablePending() &&
       PlayerView->Session.step!=solar::Step::Select && !PlayerView->Session.live() && !WiringBanner)
        StageBar(*PlayerView);
#if PLATFORM_WINDOWS && UE_BUILD_DEVELOPMENT && !UE_BUILD_SHIPPING
    if(const auto* Links=PlayerView->VisibleSiteLinks())
    {
        const auto& Site=Links->website;
        const auto& Quote=Links->quote;
        if(Site.w>0.f) Chip(Site.x,Site.y,Site.w,Site.h,TEXT("Mini Power ↗"),false,false);
        // The art-direction home screen draws its own pill for this link.
        if(Links!=&solarfront::homeLinksLive) Chip(Quote.x,Quote.y,Quote.w,Quote.h,TEXT("Angebot anfragen ↗"),false,true);
    }
#endif
    const bool NoticeInHeader=PlayerView->Life.active && PlayerView->AppView==10;
    if(PlayerView->NoticeTime>0.f && !NoticeInHeader && !G.acView() && !PlayerView->Session.meterPending() && !PlayerView->Session.cablePending())
    {
        const bool Team=PlayerView->Notice.StartsWith(TEXT("Team"));
        const bool PlanNotice=G.editing && !G.landscaping && G.stage==solar::Stage::BuildPlan && !G.cfg.park();
        const float W=FMath::Clamp(49.f+PlayerView->Notice.Len()*11.f,303.f,PlanNotice?600.f:805.f);
        // Keep feedback above the connector tips, including on the first frame after the bench.
        const bool BranchView=WiringBanner;
        const float X=PlayerView->ParkDashboard()?928.f-W*.5f:BranchView?806.f-W*.5f:PlanNotice?730.f-W*.5f:Team?1408.f-W:1001.f-W*.5f;
        const float Y=PlayerView->ParkDashboard()?486.f:BranchView?118.f:Team?111.f:PlayerView->Session.editing?99.f:210.f;
        Box(X,Y,W,51,Ink);
        Label(X+W*.5f,Y+13,PlayerView->Notice,20,Team?Mint:Gold,W-31,true);
    }
    if(PlayerView->Paused)
    {
        using namespace solarfront;
        HotX=Pointing?MX:-1.f;
        HotY=Pointing?MY:-1.f;
        DrawRect(Dim,0,0,float(Canvas->SizeX),float(Canvas->SizeY));
        Box(477,266,486,287,Ink);
        Typeface(720,287,TEXT("Pause"),38,Snow,410,true,1);
        Chip(resume.x,resume.y,resume.w,resume.h,TEXT("Weiterspielen"),true);
        Chip(leave.x,leave.y,leave.w,leave.h,PlayerView->ParkDashboard()?TEXT("Zurück zum Menü"):TEXT("Zurück zur Planung"));
        Label(720,499,PlayerView->ParkDashboard()?TEXT("Den Park kannst du im Menü fortsetzen."):
            TEXT("Beim Verlassen geht der laufende Aufbau verloren."),17,Soft,413,true);
    }
    if(PlayerView->Paused || (!PlayerView->LibraryOpen && PlayerView->Session.step==solar::Step::Select && PlayerView->Front==ASolarPawn::Page::Home))
    {
        using namespace solarfront;
        const auto& P=*PlayerView;
        // The entire sound and graphics strip sits on a single surface.
        // The art-direction home screen has already drawn its compact strip.
        if(P.Paused || !homeLayout.modern)
        {
        Round(graphics.x,graphics.y,louder.x+louder.w-graphics.x,graphics.h,10,Ink);
        for(const auto& R:{graphics,songs,station,quieter,louder})
        {
            Hover(R.x,R.y,R.w,R.h,6);
            if(R.x!=graphics.x) Box(R.x-5,R.y+11,1,R.h-22,Edge);
        }
        const float GX=graphics.x+23,GY=graphics.mid();
        for(int I=0;I<24;++I)
        {
            const float Start=I*UE_TWO_PI/24.f,End=(I+1)*UE_TWO_PI/24.f;
            Line(GX+8*FMath::Cos(Start),GY+8*FMath::Sin(Start),GX+8*FMath::Cos(End),GY+8*FMath::Sin(End),2.f,Snow);
            if(I%3==0) Line(GX+8*FMath::Cos(Start),GY+8*FMath::Sin(Start),GX+12*FMath::Cos(Start),GY+12*FMath::Sin(Start),3.7f,Snow);
        }
        Round(GX-2.7f,GY-2.7f,5.4f,5.4f,2.7f,Snow);
        Typeface(graphics.x+45,graphics.mid()-10,TEXT("Einstellungen  ·  F10"),20,Snow,graphics.w-57,false,1);
        const auto TrackTint=P.RadioList?Mint:Snow;
        Typeface(songs.x+12,songs.mid()-10,FString::Printf(TEXT("%02d"),P.RadioSong+1),20,Soft,31,false,1);
        Typeface(songs.x+49,songs.mid()-10,Tracks[P.RadioSong],20,TrackTint,songs.w-87,false,1);
        const float DropX=songs.x+songs.w-18,DropY=songs.mid(),DirY=P.RadioList?-1.f:1.f;
        for(float DX:{-5.f,5.f}) Line(DropX+DX,DropY-2*DirY,DropX,DropY+3*DirY,2.f,TrackTint);
        const auto RadioTint=P.RadioFailed?Warn:P.RadioPlaying?Mint:Snow;
        if(!P.RadioFailed) for(int I=0;I<5;++I)
        {
            constexpr float Bars[]={7,14,21,11,6};
            Box(station.x+11+4*I,station.mid()-Bars[I]*.5f,2.2f,Bars[I],P.RadioPlaying?Mint:Soft);
        }
        Typeface(station.x+40,station.mid()-10,P.RadioFailed?FString(TEXT("Kein Audio  ·  F6")):
            P.RadioPlaying?FString::Printf(TEXT("Pause   ·   %d %%   ·   F6"),P.Settings.radioVolume):
            FString(TEXT("Radio an  ·  F6")),20,RadioTint,station.w-49,false,1);
        for(const auto& R:{quieter,louder}) Box(R.center()-7,R.mid()-1,14,2,Snow);
        Box(louder.center()-1,louder.mid()-7,2,14,Snow);
        }
        if(P.RadioList)
        {
            Box(968,91,436,522,Ink);
            Typeface(994,106,TEXT("Mini Power Radio"),21,Snow,217,false,1);
            Label(1340,109,TEXT("F3 / F5"),16,Mint,145,true);
            for(int I=0;I<SongCount;++I)
            {
                const auto R=song(I);
                Chip(R.x,R.y,R.w,R.h,FString::Printf(TEXT("%02d    %s"),I+1,Tracks[I]),I==P.RadioSong,I==P.RadioSong);
            }
        }
    }
    // Off-screen UE screenshots do not include the native OS pointer.
    // Reveal the precise replay input position without painting a second
    // pointer in interactive play or changing the screenshot presets.
    if(PlayerView->TourPointer && Pointing && MX>=0.f && MY>=0.f)
    {
        if(PlayerView->TourPulse>0.f)
        {
            const float Radius=18.f-12.f*PlayerView->TourPulse;
            for(int K=0;K<24;++K)
            {
                const float A=K*UE_PI/12.f,Z=(K+1)*UE_PI/12.f;
                Line(MX+Radius*FMath::Cos(A),MY+Radius*FMath::Sin(A),
                     MX+Radius*FMath::Cos(Z),MY+Radius*FMath::Sin(Z),
                     2.f,rgb(0x00a9ed,.9f*PlayerView->TourPulse));
            }
        }
        // A hollow cursor leaves digits and chart values readable at rest.
        for(int Pass=0;Pass<2;++Pass)
        {
            const float Stroke=Pass?1.7f:4.f;
            const auto Shade=Pass?Snow:Ink;
            Line(MX+1,MY+1,MX+5,MY+13,Stroke,Shade);
            Line(MX+1,MY+1,MX+13,MY+5,Stroke,Shade);
            Line(MX+7,MY+7,MX+14,MY+14,Stroke,Shade);
        }
    }
}

void ASolarHUD::StageBar(const ASolarPawn& Pawn)
{
    using namespace solarui;
    const auto Stage=Pawn.Session.stage;
    const int Current=int(Stage);
    const TCHAR* Stages[]={TEXT("Entwurf"),TEXT("Einkauf"),TEXT("Anlieferung"),TEXT("Auspacken"),TEXT("Montage")};
    // Stage pill of the mock: number on a blue tile, stage name beside it.
    Round(598,31,244,63,24,rgb(0x1e3c5a,.10f));
    Round(598,28,244,61,22,Ink);
    Round(611,37,46,30,10,Gold);
    DrawFace(634,41,FString::Printf(TEXT("%02d"),Current+1),22,OnFill,40,true,3);
    Typeface(748,40,Stages[Current],23,Snow,144,true,1);
    for(int I=0;I<5;++I) Round(617+I*42.f,75,38,4,2,I==Current?Gold:I<Current?Mint:Sub);
}

void ASolarHUD::Compass(const ASolarPawn& Pawn)
{
    using namespace solarui;
    constexpr float CX=solarfront::northX,CY=solarfront::northY;
    Round(CX-88,CY-88,176,176,88,Edge);
    Round(CX-86.5f,CY-86.5f,173,173,86.5f,Ink);
    const auto Bearing=(Pawn.Session.cfg.headingDeg+180)%360;
    const TCHAR* Ends[]={TEXT("N"),TEXT("O"),TEXT("S"),TEXT("W")};
    for(int J=0;J<72;++J)
    {
        const float A=J*5.f*float(solar::rad),DX=FMath::Sin(A),DY=-FMath::Cos(A);
        const float D=J%9?56:51;
        Line(CX+D*DX,CY+D*DY,CX+60*DX,CY+60*DY,J%9?1.f:2.4f,J%9?Soft:Gold);
        if(J%18==0) Label(CX+72*DX,CY+72*DY-10,Ends[J/18],18,J?Snow:Gold,27,true);
    }
    const float A=Bearing*float(solar::rad),X=FMath::Sin(A),Y=-FMath::Cos(A);
    const FVector2D Pos(LeftMargin+Unit*CX,TopMargin+Unit*CY);
    const FVector2D Needle(X*Unit*49,Y*Unit*49),Side(Y*Unit*10,-X*Unit*10);
    TArray<FCanvasUVTri> List;
    AddTriangle(List,Pos+Side,Pos-Side,Pos+Needle,Gold,Gold,Gold);
    AddTriangle(List,Pos-Side,Pos+Side,Pos-Needle,Snow,Snow,Snow);
    solarui::Translucent(Canvas,MoveTemp(List));
    Round(CX-4,CY-4,8,8,4,Ink);
    Round(CX-74,CY+96,148,34,11,Ink);
    Label(CX,CY+103,FString::Printf(TEXT("Hausfront   %03d°"),Bearing),18,Snow,133,true);
}
