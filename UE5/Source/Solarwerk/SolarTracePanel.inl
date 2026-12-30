// The same sheet is used by the three-column test, the retrofit quote,
// a relocation with no purchase, and the independent balcony/AC offer.
namespace solarreturns
{
const solar::economics::Delta* TraceUpgrade(const ASolarPawn&,solar::Build&);
}

bool ASolarPawn::TraceInput(APlayerController* PC)
{
    using namespace solartestui;
    if(!PC) return false;
    float X=0.f,Y=0.f;
    auto Press=[&](FKey Key){ return PC->WasInputKeyJustPressed(Key); };
    const bool Click=Press(EKeys::LeftMouseButton) && solarrun::Pointer(PC,X,Y);
    auto On=[&](solarfront::Rect R){return Click && R.hit(X,Y);};
    if(LabTrace<0)
    {
        const auto Entry=AppView==8?traceOpen(TestBench.upgradeView(),TestBench.demo):
            AuxiliaryOpen?traceAux:traceQuote;
        if(!On(Entry)) return false;
        if(AppView==6 && AuxiliaryOpen)
        {
            solar::Build Option;
            const auto* D=solarreturns::TraceUpgrade(*this,Option);
            if(!D || !D->valid) return true;
        }
        LabDrag=-1;
        LabTrace=AppView!=8 || TestBench.upgradeView()?3:0;
        return true;
    }
    if(On(traceBack) || Press(EKeys::Escape) || Press(EKeys::BackSpace)) LabTrace=-1;
    else if(Press(EKeys::Right) || Press(EKeys::Tab) || Press(EKeys::PageDown))
        LabTrace=(LabTrace+1)%tracePages;
    else if(Press(EKeys::Left) || Press(EKeys::PageUp)) LabTrace=(LabTrace+tracePages-1)%tracePages;
    else for(int I=0;I<tracePages;++I) if(On(traceTab(I))) LabTrace=I;
    return true;
}

void ASolarHUD::TracePanel(const ASolarPawn& Pawn)
{
    using namespace solartestui;
    using namespace solarui;
    const auto& Test=Pawn.TestBench;
    const auto& Game=Pawn.Session;
    const bool Quote=Pawn.AppView!=8 || (Test.upgradeView() && Pawn.UpgradeComparing);
    const int Page=Pawn.LabTrace;
    Box(0,0,1440,810,Panel);
    Chip(traceBack.x,traceBack.y,traceBack.w,traceBack.h,TEXT("Zurück"),false,true);
    Typeface(227,26,TEXT("Rechenweg"),34,Snow,423,false,1);
    const auto& Source=Quote?Game.cfg:Test.originalSetup();
    const auto When=Quote?Stamp(Pawn.Life.year,Pawn.Life.month,Pawn.Life.day,Pawn.Life.hour):
        Stamp(Test.year(),Test.month(),Test.day(),Test.hour());
    const auto Span=Quote?Local(TEXT("1 Jahr")):Num(Test.elapsed,2)+TEXT(" h");
    Label(1027,33,solarcity::place(Source.city,Source.localWeather)+TEXT("   ·   ")+When+TEXT("   ·   ")+Span,20,Soft,741,true);
    constexpr const TCHAR* Pages[]={TEXT("Energie"),TEXT("Speicher"),TEXT("Stromkosten"),
        TEXT("Amortisation"),TEXT("Messwerte und Annahmen")};
    static_assert(UE_ARRAY_COUNT(Pages)==tracePages);
    for(int I=0;I<tracePages;++I)
    {
        const auto R=traceTab(I);
        Chip(R.x,R.y,R.w,R.h,Pages[I],Page==I,true);
    }
    solar::Build Next;
    solar::calculation::Table Figures;
    if(Quote)
    {
        const auto* D=solarreturns::TraceUpgrade(Pawn,Next);
        if(!D || !D->valid)
        {
            Label(720,394,D?TEXT("Diese Variante ist derzeit nicht berechenbar."):
                TEXT("Beide Anlagen werden für dasselbe Jahr simuliert …"),24,Soft,1290,true);
            return;
        }
        Figures=solar::calculation::upgrade(*D,(Game.receipt.total+Game.upgrade.spentCents)*.01,
            solar::meterprice::missingCost(Game));
    }
    else Figures=solar::calculation::trial(Test,Pawn.LabPrice);
    const int Count=Figures.count;
    const float Width=820.f/Count;
    const auto Setup=[&](int I)->const solar::Build& {return Quote?(I?Next:Game.cfg):Test.setup(I);};
    const FString Dash=TEXT("–"),Open=Local(TEXT("Kosten offen"));
    const auto Cash=[](double N){return Euros(FMath::RoundToInt(100.*N));};
    const auto Energy=[](double N){return Num(std::abs(N)<.005?0.:N,2)+TEXT(" kWh");};
    const auto Percent=[](double N){return Num(N,2)+TEXT(" %");};
    const auto Years=[&](double N){return N>=0.?Num(N,2)+TEXT(" ")+Local(TEXT("Jahre")):Local(TEXT("Nicht erreicht"));};
    Round(30,156,1380,557,20,Ink);
    const auto Center=[&](int I){return 566.f+Width*(I+.5f);};
    Typeface(55,181,Quote?TEXT("Jahresvergleich"):TEXT("Werte aus dem laufenden Test"),23,Snow,488,false,1);
    for(int I=0;I<Count;++I)
    {
        const auto& B=Setup(I);
        const FString Head=Count==2?Local(I?TEXT("Nachher"):TEXT("Vorher")):FString::Printf(TEXT("%c"),int('A')+I);
        Typeface(Center(I),169,Head,20,Mint,Width-18,true,1);
        Label(Center(I),195,DeviceName(B),17,Snow,Width-17,true);
        Box(566+I*Width,174,1,519,Edge);
    }
    Box(53,224,1333,1,Edge);
    int LineNo=0;
    auto Row=[&](const TCHAR* Caption,const FString& Formula,auto Value,bool Emphasize=false)
    {
        const float Top=229.f+58.5f*LineNo++;
        if(Emphasize) Round(44,Top,1351,55,9,Teal);
        else if(LineNo>1) Box(55,Top-2,1331,1,Edge);
        Label(56,Top+5,Caption,19,Snow,492);
        Label(56,Top+29,Formula,16.5f,Soft,493);
        for(int I=0;I<Count;++I)
            Typeface(Center(I),Top+15,Value(Figures.col[I],I),Emphasize?24:21,Emphasize?Mint:Snow,Width-16,true,1);
    };
    using Col=solar::calculation::Column;
    const auto Tariff=Num(100.*solar::Life::tariff,2)+TEXT(" ct/kWh");
    FString Note=Local(Quote?TEXT("Jahr ab dem Umbau ohne Alterung und Störungen"):
        TEXT("Wettermodell und Verbrauchsplan, keine Live-Messung"));
    if(Page==0)
    {
        Row(TEXT("PV-Erzeugung"),Local(TEXT("Leistung × Minuten ÷ 60.000")),[&](const Col& C,int){return Energy(C.energy.pv);});
        Row(TEXT("Strombedarf"),Local(TEXT("Haushalt, Auto und Eigenbedarf der Geräte")),[&](const Col& C,int){return Energy(C.energy.load);});
        Row(TEXT("Netzbezug"),Local(TEXT("Leistung × Minuten ÷ 60.000")),[&](const Col& C,int){return Energy(C.energy.gridIn);});
        Row(TEXT("Nicht gedeckter Bedarf"),Local(TEXT("Leistung × Minuten ÷ 60.000")),[&](const Col& C,int){return Energy(C.energy.unmet);});
        Row(TEXT("Eigenverbrauch"),Local(TEXT("Bedarf − Netzbezug − ungedeckter Bedarf")),[&](const Col& C,int){return Energy(C.energy.used);},true);
        Row(TEXT("Einspeisung"),Local(TEXT("Erzeugung − Ladung + Entladung − Eigenverbrauch")),[&](const Col& C,int){return Energy(C.energy.gridOut);});
        Row(TEXT("Autarkie"),Local(TEXT("Eigenverbrauch ÷ Bedarf × 100")),[&](const Col& C,int){return C.energy.load>0.?Percent(C.coverage()):Dash;});
        const auto Carbon=Num(solar::kgPerKWh*1000.,0)+TEXT(" g/kWh");
        Row(TEXT("CO2 vermieden"),Local(TEXT("Eigenverbrauch"))+TEXT(" × ")+Carbon,
            [&](const Col& C,int){return Num(C.energy.used*solar::kgPerKWh,2)+TEXT(" kg");});
    }
    else if(Page==1)
    {
        Row(TEXT("Speicherkapazität"),Local(TEXT("Nennkapazität vor Alterung")),[&](const Col&,int I){return Energy(Setup(I).totalStorage()*.001);});
        Row(TEXT("Ladung"),Local(TEXT("Energie vor den Ladeverlusten")),[&](const Col& C,int){return Energy(C.energy.charge);});
        Row(TEXT("Entladung"),Local(TEXT("Strom aus dem Akku nach Verlusten")),[&](const Col& C,int){return Energy(C.energy.discharge);});
        Row(TEXT("Ladestand"),Local(TEXT("Gespeicherte Energie am Anfang und Ende")),[&](const Col& C,int I){
            return Setup(I).totalStorage()?Num(.001*C.storage.startWh,2)+TEXT(" → ")+Energy(.001*C.storage.endWh):Dash;});
        Row(TEXT("Verlust im Speicher"),Local(TEXT("Ladung − Entladung − Änderung im Akku")),[&](const Col& C,int I){
            return Setup(I).totalStorage()?Energy(C.storageLoss()):Dash;},true);
        Row(TEXT("Eigenbedarf von Speicher und Wechselrichter"),Local(TEXT("Leistung × Minuten ÷ 60.000")),
            [&](const Col& C,int){return Energy(C.storage.ownWh*.001);});
        Row(TEXT("Wirkungsgrad bei Nennlast"),Local(TEXT("Referenzwert, abhängig von Leistung und Temperatur")),
            [&](const Col&,int I){
                const auto& B=Setup(I);
                const auto Cycle=Quote?solar::TestBench::measuredCycle(B):Test.columns[I].cycle;
                return B.storage()>0.?(Cycle.calibrated?FString(UTF8_TO_TCHAR(Cycle.reference))+TEXT("  "):FString())+Percent(100.*Cycle.roundTrip):Dash;});
        Row(TEXT("Wirkungsgrad bei kleiner Last"),Local(TEXT("Messwerte und Annahmen")),
            [&](const Col&,int I){
                const auto P=solar::storagecycle::forBuild(Setup(I));
                if(P.count!=1 || !P.device[0] || P.path!=solar::storagecycle::Path::DirectPV || !P.device[0]->pvLowW) return Dash;
                const auto& R=*P.device[0];
                return Num(R.pvLowW,0)+TEXT(" W   ·   ")+Percent(R.pvLow*100.);});
    }
    else if(Page==2)
    {
        Row(TEXT("Strompreis im Anlagentest"),Local(TEXT("Vergleich der Anlagen ohne Tarifwechsel")),[&](const Col&,int){return Tariff;});
        Row(TEXT("Eigenverbrauch"),Local(TEXT("Eigenverbrauch × Strompreis")),[&](const Col& C,int){
            return Num(C.energy.used,2)+TEXT(" × ")+Num(100.*solar::Life::tariff,2)+TEXT(" ct");});
        Row(TEXT("Stromwert"),Local(TEXT("Eigenverbrauch × Strompreis")),[&](const Col& C,int){return Cash(C.raw());});
        Row(TEXT("Korrektur für E-Auto und Geräteverbrauch"),Local(TEXT("Abweichender Autotarif und Eigenbedarf des Speichers")),
            [&](const Col& C,int){return Cash(C.creditCorrection());});
        Row(TEXT("Gesparte Stromkosten"),Local(TEXT("Stromwert + Korrektur")),[&](const Col& C,int){return Cash(C.energy.savings);},true);
        Row(TEXT("Netzbezug"),Local(TEXT("Netzbezug × Strompreis + Tarifkorrektur")),[&](const Col& C,int){
            return Cash(C.energy.gridIn*solar::Life::tariff)+TEXT(" + (")+Cash(C.tariffCorrection())+TEXT(")");});
        Row(TEXT("Stromrechnung"),Local(TEXT("Keine Vergütung für eingespeisten Strom")),[&](const Col& C,int){return Cash(C.bill);});
        Row(TEXT("Ersparnis aus dem Preisvergleich 2025"),Local(TEXT("Netzladen separat, ohne Einfluss auf die Amortisation")),
            [&](const Col&,int I){
                if(Pawn.AppView!=8 || Test.days!=365 || Test.intervals()!=1 || !Test.finished()) return Dash;
                const auto Best=PreviewTariff(Pawn,I);
                if(Best.Offer<0) return Dash;
                const auto* Rates=LabTariffs(Pawn,I);
                if(!Rates) return Dash;
                const auto& Plan=Rates->Plan[Best.Offer];
                const int Way=FMath::Clamp(Pawn.LabStrategy[I],0,solar::tariff::strategyCount-1);
                return Cash(Plan.rows[0].energy.costEuro)+TEXT(" − ")+Cash(Plan.rows[Way].energy.costEuro)+TEXT(" = ")+Euros(Best.Cents);});
        Note=Local(TEXT("Netzladen separat, ohne Einfluss auf die Amortisation"));
    }
    else if(Page==3)
    {
        Row(TEXT("Investition"),Local(Quote?TEXT("Bereits bezahlt + Kosten der Änderung"):TEXT("Kaufpreis einschließlich Lieferung und Steuer")),
            [&](const Col& C,int){return C.priced?Cash(C.price):Open;});
        Row(TEXT("Ersparnis pro Jahr"),Local(TEXT("Stromwert + Korrektur")),[&](const Col& C,int){return Figures.year?Cash(C.energy.savings):Dash;});
        Row(TEXT("Amortisation gesamt"),Local(TEXT("Preis ÷ jährliche Ersparnis")),[&](const Col& C,int){
            return !C.priced?Open:Figures.year?Years(C.years):Dash;},true);
        Row(TEXT("Jahresrendite gesamt"),Local(TEXT("Jahresersparnis ÷ Preis × 100")),[&](const Col& C,int){
            return !C.priced?Open:Figures.year?Percent(C.yield()):Dash;});
        Row(TEXT("Mehrpreis"),Local(Quote?TEXT("Mehrkosten nach Abzug der Gutschrift"):TEXT("Preisunterschied zu A")),
            [&](const Col& C,int I){return !I?Dash:C.extraKnown?Cash(C.extra):Open;});
        Row(TEXT("Mehrersparnis pro Jahr"),Local(Quote?TEXT("Nachher"):TEXT("Ersparnis gegenüber A"))+
            (Quote?TEXT(" − ")+Local(TEXT("Vorher")):FString()),[&](const Col& C,int I){return I && Figures.year?Cash(C.gain):Dash;});
        Row(TEXT("Mehrpreis zurück"),Local(TEXT("Mehrpreis ÷ zusätzliche Jahresersparnis")),
            [&](const Col& C,int I){return !I?Dash:!C.extraKnown?Open:!Figures.year?Dash:C.extra<=0.?Local(TEXT("Kein Mehrpreis")):Years(C.extraYears);},true);
        Row(TEXT("Ersparnis im ersten Jahr nach Kosten"),Local(TEXT("Zusatzersparnis − Mehrpreis")),
            [&](const Col& C,int I){return !I || !Figures.year?Dash:C.extraKnown?Cash(C.gain-C.extra):Open;});
        Note=Local(Figures.year?TEXT("Nur bei positivem Mehrpreis und positiver Ersparnis"):TEXT("Erst nach einem vollständigen Modelljahr"));
    }
    else
    {
        Row(TEXT("Standort"),Local(TEXT("Gleicher Standort und gleicher Verbrauchsplan")),[&](const Col&,int I){return solarcity::place(Setup(I).city,Setup(I).localWeather);});
        Row(TEXT("Module"),Local(TEXT("Modulleistung vor Alterung")),[&](const Col&,int I){
            const auto& B=Setup(I);
            return FString::Printf(TEXT("%d × %d Wp"),B.count,B.watts());});
        Row(TEXT("Neigung"),Local(TEXT("Sonne, Neigung, Schatten und AC-Limit")),[&](const Col&,int I){return Num(Setup(I).tilt(),1)+TEXT("°");});
        Row(TEXT("AC-Limit"),Local(TEXT("AC-Leistung am Hausnetz")),[&](const Col&,int I){return Num(Setup(I).householdLimitW(),0)+TEXT(" W");});
        Row(TEXT("Temperatur"),Local(TEXT("Referenzwert, abhängig von Leistung und Temperatur")),
            [&](const Col&,int I){return Setup(I).storage()>0.?Local(solar::storagecycle::temperatureEnabled()?TEXT("Ein"):TEXT("Aus")):Dash;});
        Row(TEXT("Alterung"),Local(TEXT("Module"))+TEXT("   ·   ")+Local(TEXT("Akku")),
            [&](const Col&,int I){
                if(Quote || !Test.columns[I].aging) return Local(TEXT("Aus"));
                const auto& C=Test.columns[I];
                return Percent(C.modules*100.)+TEXT("   ·   ")+(C.health>=0.?Percent(C.health*100.):Dash);});
        Row(TEXT("Zyklen"),Local(TEXT("Alterung")),[&](const Col&,int I){return !Quote && Test.columns[I].wh?Num(Test.columns[I].cycles,2):Dash;});
        Row(TEXT("Berechneter Zeitraum"),Local(TEXT("Gleicher Zeitraum für alle Varianten")),[&](const Col&,int){return Span;});
        Note=Local(Source.localWeather.active(Source.city)?TEXT("Monatssummen am Standort, Tagesverlauf modelliert."):TEXT("Wettermodell und Verbrauchsplan, keine Live-Messung"));
    }
    if(Page==4 && Source.localWeather.active(Source.city))
    {
        double Global=0.,Diffuse=0.;
        for(int I=0;I<12;++I) {Global+=Source.localWeather.ghi[I]; Diffuse+=Source.localWeather.dhi[I];}
        Note+=TEXT("   ·   ")+Local(TEXT("Globalstrahlung"))+TEXT(" ")+Num(Global,1)+TEXT(" kWh/m²   ·   ")+
              Local(TEXT("Diffusstrahlung"))+TEXT(" ")+Num(Diffuse,1)+TEXT(" kWh/m²");
    }
    DrawFace(42,731,Note,19,Mint,1344,false,1);
    Label(42,767,Local(TEXT("Rechnung ohne Finanzierung und Wartung"))+TEXT("   ·   ")+Local(TEXT("Rundung nur für die Anzeige")),17,Soft,1344);
}
