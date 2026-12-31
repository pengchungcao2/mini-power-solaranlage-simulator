#include "SolarFlowReadout.h"
#include "SolarReserveDisplay.h"

namespace solarreturns
{
// SolarInvestment.inl owns the single asynchronous forecast worker.
FString PhoneSavings(const ASolarPawn& Pawn);
const solar::gridcharge::Comparison* GridYear(const ASolarPawn& Pawn);
}

namespace solarui
{
// The manual reserve target does not change the emergency cutoff.
static FString BackupDuration(double Minutes)
{
    if(!(Minutes>0.)) return TEXT("0 min");
    if(Minutes<1.) return TEXT("< 1 min");
    if(Minutes>=6000.) return FString::Printf(TEXT("ca. %.0f h"),Minutes/60.);
    const int Rounded=int(std::lround(Minutes));
    if(Rounded<60) return FString::Printf(TEXT("ca. %d min"),Rounded);
    if(!(Rounded%60)) return FString::Printf(TEXT("ca. %d h"),Rounded/60);
    return FString::Printf(TEXT("ca. %d h %02d min"),Rounded/60,Rounded%60);
}
static FString BackupLoad(const solar::Life& L)
{
    // Keep a fractional overload visible even if both watts would round
    // to the same whole number. Never round the demand up to a false watt.
    const double Demand=L.backupLoad();
    if(L.overloaded() && std::round(Demand)==std::round(L.backupW()))
        return FString::Printf(TEXT("> %.0f W"),L.backupW());
    if(Demand>0. && Demand<.5) return TEXT("< 1 W");
    return FString::Printf(TEXT("%.0f W"),Demand);
}
}

// The original Solarwerk illustrations contain no baked-in readings.
// The live household counts PV before storage. The tutorial/review meter
// books charging separately, so only that source needs it added back.
void ASolarHUD::FlowDiagram(const ASolarPawn& PlayerView,bool Offline)
{
    using namespace solarui;
    const auto& G=PlayerView.Session;
    const auto& M=PlayerView.ShadeResult.visible?PlayerView.ShadeResult.restored:G.meter;
    const auto& L=PlayerView.Life;
    const bool Live=L.active;
    const bool Battery=G.cfg.totalStorage()>0.;
    const bool Night=Live?L.sun().up<=0.:G.finished()?G.review.sun().up<=0.:M.hour<5. || M.hour>=21.;
    if(!FlowDay) FlowDay=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Solarwerk/Surfaces/T_FlowDay.T_FlowDay"));
    if(!FlowNight) FlowNight=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Solarwerk/Surfaces/T_FlowNight.T_FlowNight"));
    const float S=1.10f,Left=301.f-160*S,Top=150.f;
    Round(95,144,411,253,20,rgb(0xffffff));
    if(auto* Map=Night?FlowNight.Get():FlowDay.Get())
        DrawTexture(Map,LeftMargin+Unit*Left,TopMargin+Unit*Top,320*S*Unit,218*S*Unit,0,0,1,1);
    const auto Blue=rgb(0x17669b),Green=rgb(0x00795e),Amber=rgb(0xa85900),Grey=rgb(0x526777);
    const auto Home=rgb(0x5c4db0);
    const bool Moving=!PlayerView.Paused && (Live?L.running:!G.finished() || G.review.running);
    const float Cycle=Moving?std::fmod(float(GetWorld()->GetTimeSeconds())*.79f,1.f):.5f;
    // The permanent chevron remains readable with the clock stopped.
    auto Wire=[&](const FVector2D (&Path)[5],double Watts,const FLinearColor& Color)
    {
        if(Offline || std::abs(Watts)<.5) return;
        const float Along=4.f*(Watts>0.?Cycle:1.f-Cycle);
        for(int I=0;I<4;++I)
        {
            const auto A=Path[I],B=Path[I+1];
            Line(Left+float(A.X)*S,Top+float(A.Y)*S,Left+float(B.X)*S,Top+float(B.Y)*S,2.7f,Color);
        }
        const int J=std::clamp(int(Along),0,3);
        const auto Point=Path[J]+(Path[J+1]-Path[J])*(Along-J);
        const float X=Left+float(Point.X)*S,Y=Top+float(Point.Y)*S;
        Round(X-5,Y-5,10,10,5,Snow);
        Round(X-3.5f,Y-3.5f,7,7,3.5f,Color);
        const float AX=Left+float((Path[2].X+Path[3].X)*.5)*S, AY=Top+float(Path[2].Y)*S;
        const float D=(Path[3].X>Path[2].X)==(Watts>0.)?1.f:-1.f;
        for(int Side:{-1,1}) Line(AX-4*D,AY+Side*5,AX+3*D,AY,2.7f,Color);
    };
    const FVector2D Solar[]={{40,56},{40,72},{47,78},{77,78},{98,95}};
    const FVector2D Grid[]={{280,56},{280,72},{273,78},{238,78},{219,96}};
    const FVector2D HomeUse[]={{40,160},{40,151},{47,145},{81,145},{98,139}};
    const FVector2D Storage[]={{280,160},{280,151},{273,145},{248,145},{224,140}};
    const double Generation=Live?L.pv:M.pv+M.charge;
    const double Balance=Live?L.discharge-L.charge:M.discharge-M.charge;
    const double Net=Live?L.gridIn-L.gridOut:M.gridIn-M.gridOut;
    const double House=Live?L.load:M.load;
    const bool Outage=Live && L.outage();
    Wire(Solar,Generation,Amber);
    Wire(Grid,Net,Blue);
    Wire(HomeUse,-(Live?House-L.unmet:House),Home);
    if(Battery) Wire(Storage,Balance,Green);
    auto Reading=[&](float X,float Y,const TCHAR* Caption,double Watt,const FLinearColor& Color,bool Available=true)
    {
        const bool Show=!Offline && Available;
        Typeface(X,Y,Caption,17,Show?Color:Grey,128,true,1);
        const auto Value=std::abs(Watt)>=10000.?Num(std::abs(Watt)*.001,2)+TEXT(" kW"):
            FString::Printf(TEXT("%.0f W"),std::abs(Watt));
        Typeface(X,Y+21,Show?Value:FString(TEXT("–")),24,OnAccent,128,true,1);
    };
    Reading(163,152,TEXT("Solar"),Generation,Amber);
    Reading(439,152,Offline?TEXT("Netz"):Outage?TEXT("Netzausfall"):Net<-.5?TEXT("Einspeisung"):TEXT("Netzbezug"),Net,Blue,!Outage);
    Reading(163,342,Outage?TEXT("Hausbedarf"):TEXT("Haushalt"),House,Home);
    Reading(439,342,!Battery?TEXT("Kein Akku"):Offline?TEXT("Speicher"):Balance>=.5?TEXT("Entladen"):
            Balance<=-.5?(DisplayLanguage?TEXT("Batterieladung"):TEXT("Laden")):TEXT("Ruhezustand"),Balance,Green,Battery);
}

void ASolarHUD::FlowPlot(const ASolarPawn& PlayerView)
{
    using namespace solarui;
    const auto& G=PlayerView.Session;
    const auto& R=G.review;
    const auto& Curve=R.curves[R.model];
    const auto Blue=rgb(0x5c4db0),Green=rgb(0x007759),Grey=rgb(0x466575);
    Label(96,469,FString::Printf(TEXT("Mustertag  ·  %s"),Months[R.month]),17,OnAccent,175);
    Label(306,469,TEXT("Solar"),16,Green,58);
    Label(400,469,TEXT("Haus"),16,Blue,76);
    Round(290,474,9,9,4.5f,Green);
    Round(384,474,9,9,4.5f,Blue);
    const auto Area=solarfront::appClock;
    const float Left=Area.x,Pitch=Area.w/96.f;
    const double Ceiling=G.cfg.acLimitW();
    auto Solar=[&](double Hour){return std::min(Ceiling,Curve.at(Curve.ac,Hour));};
    auto House=[](double Hour){return solar::energy::homeW(std::clamp(int(Hour),0,23));};
    double Peak=1.;
    for(int I=0;I<96;++I) Peak=std::max(Peak,std::max(Solar(I*.25),House(I*.25)));
    auto Y=[&](double Power){return 565.f-float(60.*Power/Peak);};
    Round(Area.x,Area.y,Area.w,Area.h,11,rgb(0xffffff));
    for(int I=0;I<=4;++I)
    {
        const float X=Left+I*24*Pitch;
        Line(X,505,X,565,1.f,rgb(0xdce9ee));
        Label(std::clamp(X,110.f,490.f),568,FString::Printf(TEXT("%02d"),I*6),15,Grey,31,true);
    }
    for(int I=0;I<96;++I)
    {
        const float X=Left+I*Pitch,Power=Y(Solar(I*.25)),Load=Y(House(I*.25));
        if(Power<565) Round(X,Power,Pitch+.25f,565-Power,0,rgb(0xd4f2e7));
        Line(X,Power,X+Pitch,Y(Solar((I+1)*.25)),2.3f,Green);
        Line(X,Load,X+Pitch,Load,1.9f,Blue);
        if(I%4==3 && I<95) Line(X+Pitch,Load,X+Pitch,Y(House((I+1)*.25)),1.9f,Blue);
    }
    const float X=Left+float(R.hour*4.)*Pitch;
    Line(X,500,X,567,1.8f,OnAccent);
    for(const bool PV:{true,false})
    {
        const float V=Y(PV?R.now[R.model]:G.meter.load);
        Round(X-5,V-5,10,10,5,Snow);
        Round(X-3.5f,V-3.5f,7,7,3.5f,PV?Green:Blue);
    }
    Hover(Area.x,Area.y,Area.w,Area.h,11);
    if(!R.ledger.empty())
        Typeface(96,598,TEXT("Tagesertrag   ")+Num(R.ledger.back().ac,2)+TEXT(" kWh"),18,Green,226,false,1);
    Label(330,598,TEXT("Ziehen für Uhrzeit"),16,Grey,176);
}

void ASolarHUD::Phone(const ASolarPawn& PlayerView)
{
    // Keep the light UI roles for the power sheet on the handset. The rest
    // of the legacy phone temporarily switches the palette below.
    const auto PowerCard=solarui::Ink,PowerText=solarui::Snow,PowerMuted=solarui::Soft,
        PowerBack=solarui::Panel,PowerAccent=solarui::Mint,PowerSelected=solarui::Teal,
        PowerFill=solarui::Gold,PowerOnFill=solarui::OnFill,PowerEdge=solarui::Edge;
    // The phone has its own light screen colours, written against the 1.008 palette.
    const solarui::FDarkSurface DarkSurface;
    using namespace solarui;
    const auto& G=PlayerView.Session;
    const auto& L=PlayerView.Life;
    const auto& UI=PlayerView.PhoneUI;
    const auto& Recovered=PlayerView.ShadeResult;
    const auto& M=Recovered.visible?Recovered.restored:G.meter;
    const auto& B=G.cfg;
    const bool Live=L.active;
    const bool Monitor=!Live && !G.finished();
    const bool Full=Live || G.finished();
    const bool Alert=Live?L.incident():Monitor && !Recovered.visible;
    const bool Offline=Live?L.pendingConnection():Monitor && G.fault==solar::Fault::Offline;
    const bool Outage=Live && L.outage();
    const bool Battery=B.totalStorage()>0.;
    const bool Control=Battery && !Offline && !Outage && !(Live && L.isolated);
    const int Page=Full?UI.page:0;
    const bool CanPower=Page==1 && Control;
    const bool PowerOpen=CanPower && UI.power.visible;
    const int Mode=int(Live?G.settledPolicy:M.policy);
    const int Reserve=Live?L.reservePercent:80;
    const auto Cutoffs=Battery && Page==1?solar::reserveui::limits(B.spec(),Reserve):solar::reserveui::Limits{};
    auto CutoffText=[](double Fraction)
    {
        const double Value=Fraction*100.;
        return solarui::Num(Value,std::abs(Value-std::round(Value))<1.e-6?0:1);
    };
    const auto SelfFloor=CutoffText(Cutoffs.automatic),ReserveFloor=CutoffText(Cutoffs.custom);
    const auto BackupFloor=CutoffText(Cutoffs.backup);
    const double Wh=Live?L.stored:M.stored;
    const double SoC=Battery?std::clamp(Wh/B.totalStorage(),0.,1.):0.;
    const auto White=rgb(0xffffff),Muted=rgb(0x485f71),Green=rgb(0x006a55),Wash=rgb(0xe4edf2);
    const auto Deep=rgb(0x0c3044),Leaf=rgb(0xd0f4e7),Coral=rgb(0xa73519),Blush=rgb(0xffe6dc);
    // Selected and primary states use the brand blue of the game interface.
    const auto Pick=Mint,PickSoft=Teal;
    const auto Percent=Offline?FString(TEXT("–")):FString::Printf(TEXT("%.0f %%"),100.*SoC);
    auto Surface=[&](const auto& R,const FLinearColor& Color,bool Enabled=true,float Radius=13.f)
    {
        Round(R.x,R.y,R.w,R.h,Radius,Color);
        if(!Enabled) return;
        Hover(R.x,R.y,R.w,R.h,Radius);
        if(R.hit(HotX,HotY))
        {
            Round(R.x,R.y,R.w,R.h,Radius,rgb(0x15947b,.13f));
            Line(R.x+13,R.y+R.h-3,R.x+R.w-13,R.y+R.h-3,2,Green);
        }
    };
    auto Action=[&](const FString& Title,bool Warning=false)
    {
        const auto R=solarphone::action;
        Surface(R,Warning?Coral:Pick);
        Typeface(R.x+19,R.mid()-10,Title,20,White,R.w-62,false,1);
        Arrow(R.x+R.w-24,R.mid(),8,White);
    };
    auto LevelBar=[&](float X,float Y,float Width,float Height,bool Mark)
    {
        Round(X,Y,Width,Height,Height*.5f,rgb(0xc8d7e0));
        if(Offline) return;
        if(SoC>0.) Round(X,Y,Width*float(SoC),Height,Height*.5f,SoC<.15?rgb(0xc5770e):Green);
        if(Mark && (Mode!=2 || Outage))
        {
            const float Pos=X+Width*float(Outage?Cutoffs.backup:Cutoffs.effective(Mode==1));
            Round(Pos-2,Y-3,4,Height+6,2,Deep);
        }
    };
    // Handset frame. The clock follows the simulation, not local system time.
    Round(62,28,479,756,43,rgb(0x020d17,.36f));
    Round(64,23,475,752,42,rgb(0x061924));
    Round(72,31,459,736,35,rgb(0xf0f6f7));
    if(Live)
    {
        // The frame budget can slow the fastest settings. Show the speed
        // actually achieved, or the selected speed for resuming after pause.
        const bool Playing=L.running && !PlayerView.Paused;
        const double Rate=Playing?L.effectiveSpeed():L.speeds[L.rate];
        Round(216,41,170,28,14,Ink);
        Typeface(301,47,FString::Printf(TEXT("%s   %.0f×"),Playing?TEXT("Aktuell"):TEXT("Pause"),Rate),
                 16,Playing?Mint:Gold,156,true,1);
    }
    else Round(262,48,79,12,6,Ink);
    const int Minute=solar::Life::minuteOfDay(Live?L.hour:M.hour);
    Typeface(104,46,FString::Printf(TEXT("%02d:%02d"),Minute/60,Minute%60),18,Deep,82,false,1);
    const auto Stamp=Live?FString::Printf(TEXT("%02d.%02d.%04d"),L.day,L.month,L.year):
        FString(G.finished()?TEXT("VORSCHAU"):TEXT("PRÜFUNG"));
    // Date beside the status icons, as on a real handset's top row.
    Typeface(420,49,Stamp,13.5f,Muted,64,true,1);
    HandsetStatus(516,56,13,Deep,rgb(0xf0f6f7),!Offline,.78f);
    if(Full)
    {
        Surface(solarfront::appBack,Wash,true,21);
        Arrow(solarfront::appBack.center(),solarfront::appBack.mid(),8,Deep,true);
    }
    const TCHAR* Head=Page==2?TEXT("Geräte"):PowerOpen?TEXT("Leistung"):Page==1?TEXT("Speicher"):TEXT("Solar-App");
    Typeface(Full?150.f:97.f,96,Head,27,OnAccent,195,false,1);
    const auto Top=solarphone::status;
    const auto Badge=Outage?TEXT("Ausfall"):Offline?TEXT("Offline"):Alert?TEXT("Meldung"):
        Live?TEXT("Online"):G.finished()?TEXT("Vorschau"):TEXT("Spiel");
    Surface(Top,Alert?Blush:Leaf,Full && Page!=2,22);
    Round(Top.x+14,Top.mid()-5,10,10,5,Alert?Coral:Green);
    Typeface(Top.x+31,Top.mid()-9,Badge,18,Alert?Coral:Green,94,false,1);
    if(Full && Page!=2) Arrow(Top.x+Top.w-17,Top.mid(),5,Alert?Coral:Green);
    auto Choice=[&](int I,const TCHAR* Value)
    {
        const auto R=solarfront::answer(I);
        Surface(R,PowerSelected);
        Round(R.x+11,R.y+8,31,31,15.5f,PowerFill);
        Typeface(R.x+26,R.mid()-9,FString::FromInt(I+1),17,PowerOnFill,25,true,1);
        Label(R.x+56,R.mid()-10,Value,19,PowerText,R.w-66);
    };
    if(PowerOpen)
    {
#include "SolarPhonePower.inl"
    }
    else if(Page==0)
    {
        FlowDiagram(PlayerView,Offline);
        const auto R=solarfront::policy;
        Surface(R,Battery?White:Wash,Battery && !Recovered.visible && (Full || !Offline));
        if(Battery)
        {
            // Keep the fill, current level and mode together at every size.
            Round(109,421,44,19,4,Wash);
            Round(154,427,3,7,1,Muted);
            if(!Offline && SoC>0.) Round(112,424,38.f*float(SoC),13,2,Green);
            Typeface(166,418,Percent,22,Offline?Muted:Green,79,false,1);
            const auto FlowMode=Offline?TEXT("Daten fehlen"):!Outage?Policies[Mode]:
                !L.backup?TEXT("Notstrom aus"):L.overloaded()?TEXT("Notstrom · Überlast"):
                L.unmet>.5?TEXT("Notstrom reicht nicht"):TEXT("Notstrom aktiv");
            const auto Notice=Live && !Offline && !Outage?
                L.explain({L.pv,L.load,L.gridIn,L.gridOut,L.charge,L.discharge}):solar::Life::FlowNotice{};
            const bool Explain=Notice.why!=solar::Life::FlowReason::Normal;
            Label(253,Explain?409.f:420.f,FlowMode,18,Outage && L.unmet>.5?Coral:Ink,210);
            if(Explain) Label(253,431,FlowReadout(Notice),15,PowerMuted,210);
            if(Full || !Offline) Arrow(483,430,7,OnAccent);
        }
        else Label(301,420,Outage?TEXT("Kein Notstrom ohne Speicher"):TEXT("Direktversorgung ohne Speicher"),
            19,Outage?Coral:Muted,389,true);
        if(Recovered.visible)
        {
            Label(99,468,TEXT("Schatten gewichen"),23,PowerAccent,399);
            Round(95,506,411,172,15,PowerSelected);
            Typeface(302,519,TEXT("Vorher"),16,PowerText,112,true,1);
            Typeface(433,519,TEXT("Nachher"),16,PowerText,119,true,1);
            auto CompareRow=[&](float Y,const FString& Title,double From,double To,int Precision,const TCHAR* UnitText)
            {
                const int Scale=Precision?100:1;
                const double Delta=(std::round(To*Scale)-std::round(From*Scale))/Scale;
                Typeface(107,Y,Title,16,PowerText,126,false,1);
                Typeface(302,Y,Num(From,Precision)+UnitText,18,PowerText,112,true,1);
                Typeface(433,Y,Num(To,Precision)+UnitText,18,PowerText,119,true,1);
                Typeface(433,Y+24,FString(Delta>0.?TEXT("+"):TEXT(""))+Num(Delta,Precision)+UnitText,
                         17,PowerAccent,119,true,1);
            };
            CompareRow(548,TEXT("Leistung"),Recovered.beforeW,Recovered.afterW(),0,TEXT(" W"));
            CompareRow(610,TEXT("Tagesertrag"),Recovered.beforeKWh,Recovered.afterKWh,2,TEXT(" kWh"));
            Label(107,634,TEXT("Vorschau"),14,PowerMuted,74);
            Label(186,634,TEXT("Juni"),14,PowerMuted,47);
        }
        else if(Monitor)
        {
            Label(99,475,Faults[int(G.fault)],24,Coral,399);
            Choice(0,TEXT("Schatten im Modell verschieben"));
            Choice(1,TEXT("Datenverbindung neu starten"));
            Choice(2,TEXT("Betrieb stoppen und Service rufen"));
        }
        else if(Live)
        {
            const TCHAR* RangeNames[]={TEXT("Heute"),TEXT("7 T."),TEXT("30 T."),TEXT("Gesamt")};
            for(int I=0;I<4;++I)
            {
                const auto Period=solarphone::period(I);
                const bool Chosen=UI.period==I;
                Surface(Period,Chosen?Pick:Wash);
                Typeface(Period.center(),Period.mid()-9,RangeNames[I],17,Chosen?White:Muted,Period.w-8,true,1);
            }
            const auto Toggle=solarphone::pause;
            Surface(Toggle,L.running?Wash:Leaf);
            Typeface(Toggle.center(),Toggle.mid()-9,L.running?TEXT("Pause"):TEXT("Weiter"),17,L.running?Muted:Green,Toggle.w-8,true,1);
            Round(95,520,411,104,15,White);
            if(Offline)
            {
                Typeface(111,535,TEXT("Keine aktuellen Daten"),21,Coral,381,false,1);
                Label(111,572,TEXT("Verbindung unter „Geräte“ prüfen."),18,Muted,381);
            }
            else if(const int Days=solarphone::windowDays(UI.period))
            {
                const auto& Chart=UI.trend;
                const bool Held=Chart.active() && Chart.span==Days;
                const int Selection=Held?Chart.index:-1;
                const int Offset=UI.historyOffset(L);
                const int Have=Held?Chart.count:std::min(Days,L.recent.size()+1-Offset);
                const bool CanGoBack=Offset+Days<=L.recent.size();
                const bool Empty=Selection>=Have;
                const auto Violet=rgb(0x5c4db0);
                auto ReadingFor=[&](int I){return Held?Chart.days[I]:solarphone::Trend::sample(L,Offset+I);};
                double Generation=0.,Use=0.,Peak=.001;
                for(int I=0;I<Have;++I)
                {
                    const auto Day=ReadingFor(I);
                    Peak=std::max({Peak,Day.pv,Day.used});
                    if(!Held || I==Selection)
                    {
                        Generation+=Day.pv;
                        Use+=Day.used;
                    }
                }
                if(Empty)
                    Typeface(110,529,TEXT("Für diesen Tag fehlen Aufzeichnungen."),17,Muted,380,false,1);
                else
                {
                    for(int Dir:{-1,1})
                    {
                        if(Dir<0?!CanGoBack:!Offset) continue;
                        const auto PageButton=solarphone::historyPage(Dir);
                        Surface(PageButton,Wash,true,9);
                        Arrow(PageButton.center(),PageButton.mid(),6,Mint,Dir<0);
                    }
                    const float Inset=CanGoBack?30.f:0.f;
                    Round(109+Inset,533,9,9,4.5f,Green);
                    Round(282,533,9,9,4.5f,Violet);
                    Typeface(124+Inset,529,TEXT("Ertrag  ")+Num(Generation,2)+TEXT(" kWh"),17,Green,152-Inset,false,1);
                    Typeface(297,529,TEXT("Eigennutzung  ")+Num(Use,2)+TEXT(" kWh"),17,Violet,Offset?164.f:197.f,false,1);
                }
                const auto Area=solarphone::history;
                const float Step=Area.w/Days,Width=std::min(17.f,Step*.36f);
                Hover(Area.x,Area.y,Area.w,Area.h,6);
                Line(110,597,491,597,1,Wash);
                if(Held)
                {
                    const float X=solarphone::dayCenter(Selection,Days);
                    Round(X-Step*.5f,549,Step,51,4,rgb(0xffedbb));
                    Round(X-Step*.45f,548,Step*.9f,3,1.5f,rgb(0x995600));
                }
                // Generation and use have separate bars. Stored energy may be
                // consumed on a later day, so the two must never be stacked.
                auto Pair=[&](int I,float X,float W,bool Faint)
                {
                    auto Bar=[&](float Start,double KWh,const FLinearColor& Color)
                    {
                        const float H=KWh>0.?std::max(2.f,float(44.*KWh/Peak)):1.f;
                        Round(Start,597-H,W,H,std::min(H*.5f,2.f),Color);
                    };
                    const auto Day=ReadingFor(I);
                    Bar(X-W-1,Day.pv,Faint?rgb(0x9ec8ba):Green);
                    Bar(X+1,Day.used,Faint?rgb(0xbeb8d9):Violet);
                };
                for(int I=0;I<Have;++I)
                    Pair(I,solarphone::dayCenter(I,Days),Width,Held && I!=Selection);
                if(Held && Days==30 && !Empty)
                {
                    // A pointer can cover both narrow bars. Magnify the pair
                    // beside it, keeping the baseline, scale and hit grid fixed.
                    const float X=solarphone::dayCenter(Selection,Days);
                    if(std::abs(HotX-X)<15 && HotY>=542 && HotY<605)
                    {
                        const float Lens=X+(X<Area.center()?49.f:-49.f);
                        const auto LensOutline=rgb(0x995600);
                        Line(X,549,Lens,549,2,LensOutline);
                        Round(Lens-22,548,44,53,6,LensOutline);
                        Round(Lens-20,550,40,49,4,White);
                        Pair(Selection,Lens,16,false);
                    }
                }
                if(Held)
                {
                    const auto& Day=Chart.days[Selection];
                    const auto StampDay=Day.year>0?FString::Printf(TEXT("%02d.%02d.%04d"),Day.day,Day.month,Day.year):
                        FString(TEXT("Außerhalb des Zeitraums"));
                    Typeface(110,603,StampDay,16,Deep,182,false,1);
                    if(!Empty) Typeface(300,603,TEXT("Gespart  ")+Num(Day.savings,2)+TEXT(" €"),16,Green,192,false,1);
                }
                else
                {
                    if(Offset)
                    {
                        const auto First=solarphone::Trend::date(L,Offset+Have-1);
                        const auto Last=solarphone::Trend::date(L,Offset);
                        Label(110,603,FString::Printf(TEXT("%02d.%02d.%04d"),First.day,First.month,First.year),15,Muted,105);
                        Typeface(300,603,TEXT("Halten & ziehen"),15,Green,136,true,1);
                        Label(390,603,FString::Printf(TEXT("%02d.%02d.%04d"),Last.day,Last.month,Last.year),15,Muted,105);
                    }
                    else
                    {
                        Label(110,603,FString::Printf(TEXT("%d von %d Tagen erfasst"),Have,Days),15,Muted,171);
                        Typeface(359,603,TEXT("Halten & ziehen"),15,Green,136,true,1);
                        Label(442,603,TEXT("Heute"),15,Muted,54);
                    }
                }
            }
            else
            {
                const auto& T=UI.period==3?L.total:L.today;
                Label(111,529,TEXT("Solarertrag"),16,Muted,182);
                Label(313,529,TEXT("Selbst genutzt"),16,Muted,178);
                Typeface(110,549,Num(T.pv,2)+TEXT(" kWh"),24,Green,187,false,1);
                Typeface(312,549,Num(T.used,2)+TEXT(" kWh"),24,Deep,181,false,1);
                Line(110,582,490,582,1,Wash);
                Label(111,591,TEXT("Bezug  ")+Num(T.gridIn,2)+TEXT(" kWh"),16,Muted,185);
                Label(313,591,TEXT("Gespart  ")+Num(T.euro(),2)+TEXT(" €"),16,Green,181);
            }
        }
        else FlowPlot(PlayerView);
    }
    else if(Page==1 && UI.compareGrid && UI.canCompare(G,&L))
    {
        const auto* Year=solarreturns::GridYear(PlayerView);
        const bool Ready=Year && Year->valid && Year->count==3;
        const auto& Window=UI.interval;
        Round(95,145,411,94,16,White);
        Typeface(110,153,B.powerDock()?TEXT("Netzladen · aWATTar 2025"):TEXT("Netzladen · Spotmarkt 2025"),20,Deep,CanPower?243.f:380.f,false,1);
        if(Ready)
        {
            const auto& Row=Year->rows[UI.gridRow];
            Label(110,185,TEXT("Bezug ")+Num(Row.importKWh,1)+TEXT(" kWh   ·   Kosten ")+
                Num(Row.costEuro,2)+TEXT(" €"),16,Muted,380);
            Label(110,206,TEXT("Netz → Akku ")+Num(Row.gridChargeKWh,1)+TEXT(" kWh   ·   ")+
                Num(Row.cycles,1)+TEXT(" Zyklen"),16,Muted,380);
        }
        else Label(110,184,Year?TEXT("Nicht verfügbar"):TEXT("Berechnung …"),18,Muted,380);
        for(int I=0;I<3;++I)
        {
            const auto R=solarphone::mode(I);
            const bool Chosen=I==UI.gridRow;
            Surface(R,Chosen?Pick:White);
            const auto Title=I==0?TEXT("Nur Solarstrom"):I==1?TEXT("Zeitfenster"):B.powerDock()?TEXT("Intelligent"):TEXT("Intelligent · abends");
            Typeface(110,R.y+7,Title,18,Chosen?White:Deep,185,false,1);
            if(!Ready) continue;
            const auto& Row=Year->rows[I];
            const auto Difference=!I?FString(TEXT("Basis")):Row.savedEuro<0.?Num(-Row.savedEuro,2)+TEXT(" € mehr"):
                Num(Row.savedEuro,2)+TEXT(" € gespart");
            Typeface(301,R.y+7,Difference,18,Chosen?White:Row.savedEuro<0.?Coral:Green,190,false,1);
            const auto Change=I?TEXT("Δ Bezug ")+Num(Row.extraKWh,1)+TEXT(" kWh   ·   Δ Zyklen ")+
                Num(Row.extraCycles,1):FString(TEXT("Kein Laden aus dem Netz"));
            Label(110,R.y+33,Change,16,Chosen?PickSoft:Muted,380);
        }
        for(int Dir:{-1,1})
        {
            const auto Key=solarphone::adjust(Dir);
            Surface(Key,White);
            Typeface(Key.center(),Key.mid()-13,Dir<0?TEXT("−"):TEXT("+"),26,Green,40,true,1);
        }
        const auto Track=solarphone::slider;
        Surface(Track,White);
        const auto Schedule=FString::Printf(TEXT("%s   %02d:00 – %02d:00"),UI.editEnd?TEXT("Ende"):TEXT("Start"),
            Window.from,Window.until);
        Typeface(Track.center(),Track.mid()-10,Schedule,19,Deep,265,true,1);
        Label(110,524,TEXT("Modellrechnung · keine Ertragsgarantie"),16,Muted,380);
        Action(TEXT("Zurück zum Speicher"));
        Label(110,614,B.powerDock()?TEXT("aWATTar HOURLY 2025 · Bruttopreise"):TEXT("Bundesnetzagentur | SMARD.de · CC BY 4.0"),14,Muted,380);
    }
    else if(Page==1)
    {
        if(!Battery)
        {
            Round(95,150,411,118,16,White);
            Label(113,169,TEXT("Kein Speicher installiert"),23,Deep,375);
            Label(113,209,Units[B.unit],18,Muted,375);
            Label(111,294,Outage?TEXT("Kein Notstrom verfügbar."):TEXT("Solarstrom versorgt direkt das Haus."),
               19,Outage?Coral:Green,383);
            Label(111,326,Outage?TEXT("Netzausfall unter „Geräte“ aufrufen."):
                Live?TEXT("Ohne Akku ist kein Notstrom verfügbar."):TEXT("Überschüsse gehen ins Netz."),18,Muted,383);
        }
        else
        {
            Round(95,145,411,94,16,White);
            Typeface(110,153,Percent,29,Offline?Muted:Green,CanPower?91.f:114.f,false,1);
            const auto Stored=Offline?FString(TEXT("Keine Live-Daten")):
                Num(Wh*.001,2)+TEXT(" / ")+Num(B.totalStorage()*.001,2)+TEXT(" kWh");
            Typeface(CanPower?205.f:236.f,161,Stored,18,Deep,CanPower?151.f:253.f,false,1);
            LevelBar(111,190,378,9,true);
            const auto& Floor=Outage?BackupFloor:Mode==1?ReserveFloor:SelfFloor;
            const auto* BackupHint=TEXT("Nur Geräte am Notstromanschluss · 3.500 W im Spiel");
            const auto Limit=Live && L.isolated?FString(TEXT("Anlage getrennt")):
                Offline?FString(TEXT("Steuerung offline")):Outage && L.dedicatedBackup()?FString(BackupHint):Mode==2 && !Outage?
                FString(TEXT("Direktversorgung   ·   Akku pausiert")):
                FString::Printf(TEXT("%s   ·   Zielbereich %s bis 100 %%"),Outage?TEXT("Notstrom"):Policies[Mode],*Floor);
            Typeface(111,207,Limit,17,Muted,379,false,1);
            for(int I=0;I<3;++I)
            {
                const auto R=solarphone::mode(I);
                const bool Chosen=I==Mode;
                Surface(R,!Control?Wash:Chosen?Pick:White,Control);
                const auto Title=!Control?Muted:Chosen?White:Ink;
                const auto Color=!Control?Muted:Chosen?White:Green;
                Round(R.x+15,R.mid()-10,20,20,10,Color);
                Round(R.x+18,R.mid()-7,14,14,7,!Control?Wash:Chosen?Pick:White);
                if(Chosen) Round(R.x+21,R.mid()-4,8,8,4,Color);
                Typeface(145,R.y+7,Policies[I],19,Title,348,false,1);
                const auto Hint=I==0?TEXT("Entladegrenze ")+SelfFloor+TEXT(" %"):
                    I==1?Local(TEXT("Entladegrenze ")+ReserveFloor+TEXT(" %"))+TEXT(" · ")+
                        Local(TEXT("Bei Netzausfall"))+TEXT(" ")+BackupFloor+TEXT(" %"):
                    FString(TEXT("Direkt ins Haus, ohne Laden und Entladen"));
                Label(145,R.y+33,Hint,16,Chosen && Control?PickSoft:Muted,348);
            }
            if(Live && !Outage)
            {
                const auto Track=solarphone::slider;
                for(int Dir:{-1,1})
                {
                    const auto Key=solarphone::adjust(Dir);
                    const bool Enabled=Control && (Mode!=1 || (Dir<0?Reserve>10:Reserve<90));
                    Surface(Key,Enabled?White:Wash,Enabled);
                    Typeface(Key.center(),Key.mid()-13,Dir<0?TEXT("−"):TEXT("+"),26,Enabled?Green:Muted,40,true,1);
                }
                Surface(Track,White,Control);
                // In the other modes the slider holds a preset, not the
                // active discharge threshold shown above the mode buttons.
                const bool InUse=Mode==1 && Control;
                const auto TrackTint=InUse?Green:Muted;
                const float Pixel=Track.x+Track.w*float(Reserve-10)/80.f;
                const float YY=Track.y+17;
                Round(Track.x,YY,Track.w,6,3,Wash);
                if(Pixel>Track.x) Round(Track.x,YY,Pixel-Track.x,6,3,TrackTint);
                Round(Pixel-10,YY-7,20,20,10,TrackTint);
                Round(Pixel-5,YY-2,10,10,5,White);
                Label(Track.x+6,Track.y+30,TEXT("10 %"),14,Muted,54);
                Label(Track.x+242,Track.y+30,TEXT("90 %"),14,Muted,47);
                Typeface(Track.center(),Track.y+29,FString::Printf(TEXT("%s  %d %%"),
                    InUse?TEXT("Reserve"):TEXT("Vorgabe"),Reserve),16,TrackTint,152,true,1);
                if(!Control)
                {
                    Label(110,550,L.isolated?TEXT("Speicher getrennt"):TEXT("Notstromdauer offline nicht verfügbar"),20,Coral,383);
                    Label(110,580,L.isolated?TEXT("Notstrom während des Umbaus gesperrt."):
                        TEXT("Verbindung unter „Geräte“ prüfen."),18,Muted,383);
                }
                else
                {
                    Label(110,525,L.dedicatedBackup()?BackupHint:TEXT("Ziehen für Reserve    ·    Klick ±5    ·    Pfeiltasten ±1"),16,Muted,385);
                    const bool Idle=L.backupLoad()<=0.;
                    const bool TooHigh=L.overloaded();
                    const double Minutes=L.minutesLeft();
                    const auto Heading=Idle?FString(TEXT("Notstrom")):TEXT("Notstrom bei ")+BackupLoad(L);
                    const auto Duration=Idle?FString(TEXT("Keine Last")):TooHigh?FString(TEXT("Überlast")):BackupDuration(Minutes);
                    const auto Detail=Idle?FString(TEXT("Keine Zeitangabe")):TooHigh?
                        FString::Printf(TEXT("Grenze %.0f W"),L.backupW()):Minutes<=0.?
                        Local(TEXT("Schutzgrenze"))+TEXT(" ")+BackupFloor+TEXT(" %"):
                        Local(TEXT("Ohne PV"))+TEXT("  ·  → ")+BackupFloor+TEXT(" %");
                    Round(95,545,201,79,14,TooHigh?Blush:White);
                    Typeface(195,551,Heading,17,Deep,184,true,1);
                    Typeface(195,573,Duration,22,TooHigh?Coral:Deep,184,true,1);
                    Label(195,601,Detail,16,Muted,184,true);
                    const bool Compare=UI.canCompare(G,&L);
                    Surface(solarphone::savings,Leaf,Compare,14);
                    Typeface(405,551,TEXT("Ersparnis pro Jahr"),17,Deep,184,true,1);
                    Typeface(405,573,solarreturns::PhoneSavings(PlayerView),22,Green,184,true,1);
                    Label(405,601,Compare?TEXT("Netzladen vergleichen"):TEXT("Schätzung der Simulation"),16,Muted,184,true);
                }
            }
            else if(Live)
            {
                const auto State=L.isolated?TEXT("Speicher getrennt"):!L.backup?TEXT("Notstrom ist ausgeschaltet."):
                    Offline?TEXT("Notstrom lokal eingeschaltet."):L.load<=0.?TEXT("Notstrom an · Keine Last"):
                    L.overloaded()?(L.dedicatedBackup()?TEXT("Überlast · Geräte ausschalten"):TEXT("Überlast · Hausverbrauch senken")):
                    L.discharge<=0.?TEXT("Kein Strom aus der Batterie"):
                    L.dedicatedBackup()?TEXT("Notstromanschluss aktiv."):TEXT("Notstrom versorgt das Haus.");
                Typeface(111,469,State,18,!Offline && L.backup && L.unmet>.5?Coral:Deep,380,false,1);
                Label(111,495,L.isolated?FString(TEXT("Notstrom während des Umbaus gesperrt.")):
                    Offline?FString(TEXT("Notstromdauer offline nicht verfügbar")):
                    TEXT("Bedarf ")+BackupLoad(L)+FString::Printf(TEXT("   ·   Grenze %.0f W"),L.backupW()),17,Muted,378);
                if(!Offline && !L.isolated && L.backup && L.load>0. && !L.overloaded())
                    Typeface(111,519,Local(TEXT("Ohne PV"))+TEXT(" → ")+BackupFloor+TEXT(" %   ·   ")+BackupDuration(L.minutesLeft()),18,Deep,380,false,1);
                if(solarphone::canBackup(G,L))
                    Action(L.backup?TEXT("Notstrom ausschalten  ·  B"):TEXT("Notstrom einschalten  ·  B"));
            }
            else
            {
                Label(112,475,TEXT("Die Vorschau ändert die Wertung nicht."),17,Muted,383);
                Label(112,505,TEXT("Der gewählte Modus gilt beim Start."),17,Muted,383);
            }
        }
        if(!Live) Action(Battery?TEXT("Mit diesem Modus weiterspielen"):TEXT("Dauerbetrieb starten"));
    }
    else
    {
        Round(95,146,411,161,16,White);
        Label(111,158,TEXT("ANLAGE"),15,Green,125);
        Label(258,158,solarcity::place(B.city,B.localWeather),16,Muted,230);
        Typeface(111,185,Units[B.unit],20,Deep,380,false,1);
        Label(111,220,FString::Printf(TEXT("%d %s   ·   %d Wp"),B.count+B.balconyPanels,
            B.count+B.balconyPanels==1?TEXT("Modul"):TEXT("Module"),B.householdWp()),18,Muted,374);
        Label(111,248,Battery?Num(B.totalStorage()*.001,2)+TEXT(" kWh Speicher"):FString(TEXT("Ohne Speicher")),18,Muted,376);
        Label(111,276,FString::Printf(TEXT("%.0f W   ·   AC-Grenze im Spiel"),B.householdLimitW()),17,Muted,376);
        FString Event=Live?TEXT("Keine Störung"):TEXT("Mustertag");
        FString Detail=Live?TEXT("Die Anlage arbeitet normal."):TEXT("Die Vorschau zeigt einen typischen Tag.");
        FString Extra=Live?FString::Printf(TEXT("Bisher %d %s"),L.incidents,
            L.incidents==1?TEXT("Ereignis"):TEXT("Ereignisse")):
            FString(TEXT("Sonnenlauf für einzelne Module öffnen."));
        if(Outage)
        {
            Event=TEXT("Stromausfall");
            Detail=L.called?TEXT("Service unterwegs."):TEXT("Service für die Anlage anfordern.");
            Extra=!Battery?TEXT("Kein Akku für Notstrom verfügbar."):!L.backup?TEXT("Notstrom unter „Speicher“ aktivieren."):
                L.overloaded()?(L.dedicatedBackup()?TEXT("Überlast · Geräte ausschalten"):TEXT("Überlast · Hausverbrauch senken.")):
                L.unmet>.5?TEXT("Notstrom reicht nicht aus."):L.dedicatedBackup()?TEXT("Notstromanschluss aktiv."):TEXT("Notstrom aktiv.");
        }
        else if(Live && L.communication())
        {
            const bool Wifi=L.connection==solar::Life::Connection::Wifi;
            const bool Api=L.connection==solar::Life::Connection::Api;
            Event=Wifi?TEXT("WLAN getrennt"):Api?TEXT("API-Limit erreicht"):TEXT("App getrennt");
            Detail=TEXT("Live-Daten sind nicht erreichbar.");
            Extra=L.diagnosed?TEXT("Im Service die Verbindung erneuern."):TEXT("Im Service die Verbindung prüfen.");
        }
        else if(Live && L.faulted)
        {
            const bool ShadeFault=L.fault==solar::Fault::Shade;
            Event=ShadeFault?TEXT("Verschattung"):TEXT("Temperaturwarnung");
            Detail=ShadeFault?FString::Printf(TEXT("Modul %d liefert weniger Strom."),L.affected+1):
                FString(TEXT("PV-Leistung ist reduziert."));
            Extra=ShadeFault?TEXT("Im Service die Reinigung beauftragen."):TEXT("Die Störung im Service prüfen.");
        }
        else if(Live && (L.snow || L.hail))
        {
            Event=L.snow?TEXT("Schneedecke"):TEXT("Hagel");
            Detail=L.snow?FString::Printf(TEXT("Bedeckung   %.0f %%"),100.*L.snowCover()):
                FString(TEXT("Hagel über der Anlage."));
            Extra=TEXT("Wetterereignis läuft.");
        }
        Round(95,320,411,208,16,Alert?Blush:White);
        const auto Tone=Alert?Coral:Green;
        Round(112,340,9,9,4.5f,Tone);
        Typeface(132,336,TEXT("MELDUNGEN"),16,Tone,335,false,1);
        Typeface(111,369,Event,24,Deep,376,false,1);
        Label(111,407,Detail,18,Muted,379);
        Label(111,436,Extra,18,Muted,379);
        Line(111,473,489,473,1,rgb(0xcfdad9));
        const auto Tail=Offline && !L.communication()?TEXT("Verbindung weiterhin gestört"):
            Live?(L.autoEvents?TEXT("Störungen · Ein"):TEXT("Störungen · Aus")):TEXT("Simulation");
        Label(111,488,Tail,16,Tone,379);
        Action(Live?TEXT("Service öffnen   ·   M"):TEXT("Sonnenlauf öffnen"),Alert);
    }
    if(Full)
    {
        const TCHAR* Tabs[]={TEXT("Übersicht"),TEXT("Speicher"),TEXT("Geräte")};
        for(int I=0;I<3;++I)
        {
            const auto R=solarphone::nav(I);
            const bool Chosen=I==Page;
            Surface(R,Chosen?Pick:Wash);
            const auto Tint=Chosen?White:Muted;
            const float X=R.x+14,Y=R.mid();
            if(I==0)
            {
                for(int K=0;K<3;++K) Round(X+6*K,Y-1-4*K,4,9.f+4*K,2,Tint);
            }
            else if(I==1)
            {
                Round(X,Y-7,18,14,3,Tint);
                Round(X+18,Y-3,2,6,1,Tint);
                Round(X+3,Y-4,9,8,1,Chosen?Pick:Wash);
            }
            else
            {
                for(int K=-1;K<=1;++K) Round(X,Y+K*6-1.5f,17,3,1,Tint);
                if(Alert) Round(X+13,Y-12,9,9,4.5f,Chosen?Gold:Coral);
            }
            Typeface(R.x+42,Y-9,Tabs[I],17,Chosen?White:Deep,83,false,1);
        }
    }
    if(CanPower && !PowerOpen)
    {
        const auto Key=solarphone::powerButton;
        Round(Key.x,Key.y,Key.w,Key.h,12,PowerSelected);
        Hover(Key.x,Key.y,Key.w,Key.h,12);
        Typeface(Key.center(),Key.mid()-9,TEXT("Leistung · 4"),17,PowerAccent,Key.w-12,true,1);
    }
    const auto Bottom=solarfront::dismiss;
    if(Recovered.visible)
    {
        Surface(Bottom,PowerFill);
        Typeface(Bottom.center(),Bottom.mid()-10,TEXT("Zur Bilanz"),20,PowerOnFill,385,true,1);
        return;
    }
    Surface(Bottom,White);
    Typeface(Bottom.center(),Bottom.mid()-9,Live?TEXT("Schließen   ·   Tab"):Full?TEXT("Zurück zur Bilanz"):
        TEXT("Minimieren   ·   M"),18,Muted,385,true,1);
    Round(235,751,136,5,2.5f,Deep);
}
