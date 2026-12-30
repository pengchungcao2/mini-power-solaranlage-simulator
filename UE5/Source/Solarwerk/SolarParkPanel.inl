#include "SolarParkControls.h"
#include "SolarParkGeometry.h"

namespace solarparkui
{
// Round only for display. Keep actual field counts legible beyond 32 bits.
static FString amount(double Value)
{
    auto Digits=FString::Printf(TEXT("%.0f"),Value);
    for(int I=Digits.Len()-3;I>0;I-=3) Digits.InsertAt(I,TEXT('.'));
    return Digits;
}
static FString energy(double KWh)
{
    if(KWh>=1.e9) return solarui::Num(KWh/1.e9,2)+TEXT(" TWh");
    if(KWh>=1.e6) return solarui::Num(KWh/1.e6,2)+TEXT(" GWh");
    if(KWh>=10000.) return solarui::Num(KWh/1000.,2)+TEXT(" MWh");
    return (KWh>=1000.?amount(KWh):solarui::Num(KWh,1))+TEXT(" kWh");
}
static FString power(double KW,bool Peak=false)
{
    if(KW>=1.e6) return solarui::Num(KW/1.e6,2)+(Peak?TEXT(" GWp"):TEXT(" GW"));
    if(KW>=1000.) return solarui::Num(KW/1000.,2)+(Peak?TEXT(" MWp"):TEXT(" MW"));
    return amount(KW)+(Peak?TEXT(" kWp"):TEXT(" kW"));
}
}

void ASolarHUD::ParkPanel(const ASolarPawn& Pawn)
{
    using namespace solarui;
    namespace UI=solarparkui;
    const auto& G=Pawn.Session;
    const auto& F=G.farm;
    const auto& B=G.cfg;
    const auto Plan=solar::parkart::plan(G);
    const int Batch=Pawn.ParkBatch;
    const bool End=G.finished();
    const TCHAR* const MonthsFull[]={TEXT("Januar"),TEXT("Februar"),TEXT("März"),TEXT("April"),
        TEXT("Mai"),TEXT("Juni"),TEXT("Juli"),TEXT("August"),TEXT("September"),TEXT("Oktober"),
        TEXT("November"),TEXT("Dezember")};
    auto UnitsOf=[](double N,const TCHAR* One,const TCHAR* Many)
    { return UI::amount(N)+TEXT(" ")+(N==1.?One:Many); };
    auto Points=[](double N){ return UI::amount(N)+TEXT(" Pkt."); };
    auto Pressable=[&](UI::Area R,const FLinearColor& Color,bool Enabled=true)
    {
        Round(R.x,R.y,R.w,R.h,11,Color);
        if(!Enabled) return;
        Hover(R.x,R.y,R.w,R.h,11);
        if(R.hit(HotX,HotY))
        {
            Round(R.x,R.y,R.w,R.h,11,rgb(0xffffff,.09f));
            Line(R.x+12,R.y+R.h-3,R.x+R.w-12,R.y+R.h-3,2,Mint);
        }
    };
    auto Key=[&](UI::Area R,const FString& Name,bool Active=false)
    {
        Pressable(R,Active?Mint:Panel);
        Typeface(R.center(),R.mid()-10,Name,20,Active?OnAccent:Snow,R.w-14,true,1);
    };

    // The persistent header describes all assets, even if only a subset
    // fits in the scenery. The sample rig is not part of the production MW.
    Round(28,23,1384,94,17,Ink);
    Typeface(49,39,FString::Printf(TEXT("SOLARPARK    /    %s"),*solarcity::place(B.city,B.localWeather)),17,Mint,276,false,1);
    Typeface(48,64,FString::Printf(TEXT("%s   ·   Jahr %.0f"),
        End?TEXT("Bilanz"):MonthsFull[F.month],1.+F.years),30,Snow,288,false,1);
    for(int X:{349,646,943}) Line(float(X),42,float(X),97,1,Edge);
    const double ModulesNow=double(solar::Farm::panelsPerGroup)*F.groups;
    Label(370,39,UI::amount(ModulesNow)+TEXT(" Module"),17,Soft,256);
    Typeface(370,64,UI::power(F.rated(B.watts()),true),28,Snow,258,false,1);
    const double Soc=F.capacity()>0.?std::clamp(F.stored/F.capacity(),0.,1.):0.;
    Label(667,39,FString::Printf(TEXT("Speicher   ·   %.0f %%"),100.*Soc),17,Soft,254);
    Typeface(667,63,UI::energy(F.stored)+TEXT(" / ")+UI::energy(F.capacity()),23,Mint,257,false,1);
    Round(668,96,249,5,2.5f,Sub);
    if(Soc>0.) Round(668,96,249.f*float(Soc),5,2.5f,Mint);
    Label(964,39,TEXT("Guthaben in Spielpunkten"),17,Soft,255);
    Typeface(964,64,UI::amount(F.budget),28,Mint,265,false,1);
    Key(UI::leave,TEXT("Menü  ·  Esc"));

    Round(28,133,397,492,17,Ink);
    if(!End)
    {
        Typeface(47,150,TEXT("Ausbau"),27,Snow,145,false,1);
        Label(211,156,TEXT("Menge je Kauf   ·   B"),17,Mint,196);
        for(int I=0;I<4;++I) Key(UI::quantity(I),UI::amount(UI::sizes[I]),UI::sizes[I]==Batch);
        auto Purchase=[&](int Option,const TCHAR* Name,const FString& Added)
        {
            const auto R=UI::action(Option);
            const bool Available=F.can(Option,Batch);
            Pressable(R,Available?Sub:Panel,Available);
            const auto AccentColor=Available?Mint:Soft;
            Round(R.x+13,R.y+12,29,29,7,Available?Teal:Sub);
            Typeface(R.x+27.5f,R.y+16,FString::FromInt(Option),19,AccentColor,26,true,1);
            Typeface(R.x+53,R.y+15,Name,21,Available?Snow:Soft,154,false,1);
            Typeface(R.x+280,R.y+16,Points(F.cost(Option,Batch)),18,Available?Mint:Warn,134,true,1);
            Label(R.x+15,R.y+52,Added,17,Available?Snow:Soft,332);
        };
        Purchase(2,TEXT("PV-Feld"),TEXT("+ ")+UI::amount(double(Batch)*solar::Farm::panelsPerGroup)+
            TEXT(" Module   ·   ")+UI::power(.6*Batch*B.watts(),true));
        Purchase(4,TEXT("Speicherschrank"),TEXT("+ ")+UI::energy(215.*Batch)+TEXT("   ·   ")+UI::power(108.*Batch));
        Purchase(5,TEXT("Container"),TEXT("+ ")+UI::energy(2032.*Batch)+TEXT("   ·   ")+UI::power(1000.*Batch));
        Purchase(3,TEXT("Wartung"),F.health>=1.?FString(TEXT("Zustand 100 %   ·   kein Service nötig")):
            FString::Printf(TEXT("Zustand %.0f %%   →   100 %%   ·   ganzer Park"),F.health*100.));
    }
    else
    {
        Typeface(48,152,TEXT("Jahr abgeschlossen"),29,Mint,356,false,1);
        Label(49,195,FString::Printf(TEXT("%d / 100 Punkte   ·   +%d %s"),G.score(),Pawn.Award,
            Pawn.Award==1?TEXT("Münze"):TEXT("Münzen")),19,Mint,358);
        Line(49,238,402,238,1,Edge);
        Typeface(48,256,TEXT("Seit Betriebsbeginn"),20,Soft,352,false,1);
        auto Sum=[&](int I,const TCHAR* Title,const FString& Value)
        {
            const float Y=303.f+I*46;
            Label(49,Y,Title,18,Soft,142);
            Typeface(198,Y-2,Value,21,Snow,206,false,1);
        };
        Sum(0,TEXT("Erzeugung"),UI::energy(F.generated));
        Sum(1,TEXT("Verkauf"),UI::energy(F.sold));
        Sum(2,TEXT("Einnahmen"),Points(F.revenue));
        Sum(3,TEXT("Ausgaben"),Points(F.spent));
        Line(49,505,402,505,1,Edge);
        Label(49,528,TEXT("Guthaben, Anlagen und Speicherstand"),18,Snow,352);
        Label(49,557,TEXT("bleiben im nächsten Jahr erhalten."),18,Snow,352);
    }

    const TCHAR* Views[]={TEXT("Gesamt"),TEXT("Technik"),TEXT("PV-Feld")};
    for(int I=0;I<3;++I) Key(UI::view(I),Views[I],Pawn.ParkView==I);
    Round(924,134,339,45,11,Ink);
    Label(1093,147,TEXT("V  Ansicht    ·    Rechts ziehen    ·    Rad zoomt"),16,Snow,320,true);
    Key(UI::reset,TEXT("Reset  ·  Pos1"));
    Round(445,547,966,78,15,Ink);
    const float TitleWidth=Plan.cropped?772.f:923.f;
    FString Top,Subline;
    if(Pawn.ParkView==1)
    {
        Top=TEXT("Huawei   ·   ")+UI::amount(F.cabinets)+TEXT(" × LUNA2000-215-2S10    /    ")+
            UI::amount(F.containers)+TEXT(" × LUNA2000-2.0MWH-2H1");
        Subline=TEXT("Schrank   215 kWh / 108 kW     ·     Container   2.032 kWh / 1 MW mit externem PCS   (Spielmodell)");
    }
    else if(Pawn.ParkView==2)
    {
        Top=UI::amount(F.groups)+TEXT(" × Huawei SUN2000-330KTL-H1    ·    300 kW AC je Feld");
        Subline=FString::Printf(TEXT("Je Feld 600 Module à %d Wp    ·    4 Mustermodule als Ertragsreferenz    ·    Zustand %.0f %%"),
            B.watts(),F.health*100.);
    }
    else
    {
        Top=UnitsOf(F.groups,TEXT("PV-Feld"),TEXT("PV-Felder"))+TEXT("    ·    ")+
            UnitsOf(F.cabinets,TEXT("Speicherschrank"),TEXT("Speicherschränke"))+TEXT("    ·    ")+
            UI::amount(F.containers)+TEXT(" Container");
        Subline=TEXT("Netzanschluss   ")+UI::power(F.grid())+TEXT("      ·      Speicherleistung   ")+
            UI::power(F.power())+TEXT("      ·      Verkauf seit Start   ")+UI::energy(F.sold);
    }
    Typeface(464,557,Top,22,Snow,TitleWidth,false,1);
    Label(465,590,Subline,18,Soft,924);
    if(Plan.cropped)
    {
        Round(1245,555,149,28,8,Teal);
        Typeface(1319,561,TEXT("3D-Ausschnitt"),16,Mint,139,true,1);
    }

    Round(28,638,1384,147,17,Ink);
    if(F.month>0 || F.years>0)
    {
        Typeface(48,651,FString::Printf(TEXT("Bilanz   ·   %s"),MonthsFull[F.month?F.month-1:11]),22,Mint,300,false,1);
        auto Reading=[&](int I,const TCHAR* Name,const FString& Value)
        {
            const float X=49.f+I*183;
            Label(X,697,Name,17,Soft,174);
            Typeface(X,727,Value,22,I==4?Mint:Snow,174,false,1);
        };
        Reading(0,TEXT("Erzeugt"),UI::energy(F.lastPV));
        Reading(1,TEXT("Verkauft"),UI::energy(F.lastSold));
        Reading(2,TEXT("davon aus Akku"),UI::energy(F.lastDischarge));
        Reading(3,TEXT("Abgeregelt"),UI::energy(F.lastLoss));
        Reading(4,TEXT("Einnahmen"),Points(F.lastRevenue));
    }
    else
    {
        Typeface(48,651,TEXT("Der Park ist bereit"),23,Mint,320,false,1);
        Label(49,696,TEXT("Startpaket   ·   1 PV-Feld mit 600 Modulen und 1 Speicherschrank. Die 4 Mustermodule liefern das Ertragsprofil."),18,Snow,892);
        Label(49,732,TEXT("Käufe wirken sofort. Erst der Monatsabschluss verkauft Strom und lässt die Zeit weiterlaufen."),18,Soft,892);
    }
    Label(379,655,TEXT("Verkauf je kWh     ·     19–23 Uhr   0,23 Pkt.     ·     sonst   0,08 Pkt."),17,Soft,572);
    if(End)
    {
        Key(UI::nextYear,TEXT("Nächstes Jahr   ·   Enter"),true);
        Key(UI::sample,TEXT("Musterfeld testen   ·   S"));
    }
    else
    {
        Key(UI::action(1),TEXT("1    Monat abschließen"),true);
        Key(UI::action(6),TEXT("6    Bis Jahresende abrechnen"));
    }
}
