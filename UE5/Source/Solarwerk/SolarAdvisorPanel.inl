// ASolarHUD::Menu. Letterbox coordinates and hit areas come from SolarAdvisor.h.
namespace adv=solaradvice;
using Flow=adv::Screen;
const auto& A=adv::ui;
auto ButtonA=[&](adv::Rect R,const FString& Title,bool Primary=false,bool Selected=false)
{
    Chip(R.x,R.y,R.w,R.h,Title,Primary,Selected);
};
auto Reading=[&](float X,float Y,float W,const TCHAR* Caption,const FString& Value,bool Strong=false)
{
    Label(X,Y+3,Caption,18,Soft,W*.54f);
    DrawFace(X+W*.55f,Y,Value,Strong?23:21,Strong?Mint:Snow,W*.45f,false,1);
};
auto At=[](int T){return T<0?FString(TEXT("—")):FString::Printf(TEXT("%02d:%02d"),T/60,T%60);};
auto QuantityKWh=[](double Q){return Num(Q,1)+TEXT(" kWh");};
auto Currency=[](double E){return Num(E,2)+TEXT(" €");};
auto Appliance=[&](int I){return Local(UTF8_TO_TCHAR(solar::usage::catalog[I].name));};
auto TitleA=[&](const FString& S){DrawFace(94,80,S,37,Snow,970,false,2);};
auto Pager=[&](int Index,int Count)
{
    if(Count<2) return;
    Label(883,611,FString::Printf(TEXT("%d / %d"),Index+1,Count),22,Soft,190,true);
    ButtonA(adv::up,TEXT("Zurück"));
    ButtonA(adv::down,TEXT("Weiter"));
};
if(A.view==Flow::Mode)
{
    Round(52,104,536,544,24,Ink);
    Box(94,150,39,4,Gold);
    Label(94,173,TEXT("Wie möchtest du planen?"),33,Snow,450);
    Label(94,243,TEXT("Empfehlung für dein Zuhause"),26,Mint,450);
    Label(94,282,TEXT("Wann brauchst du Strom? Wir vergleichen Module und Speicher für dich."),18,Soft,450);
    ButtonA(adv::guided,TEXT("Verbrauch eingeben"),true,!A.focus);
    Box(94,427,450,1,Edge);
    Label(94,468,TEXT("Module und Geräte direkt auswählen"),20,Soft,450);
    ButtonA(adv::manual,TEXT("Selbst planen"),A.focus==1);
    // The search includes different modules. Only eligible ones use this switch.
    if(adv::rearSite(P.Session.cfg))
    {
        const auto R=adv::rearOption;
        const bool On=P.Session.cfg.rearEnabled;
        Hover(R.x,R.y,R.w,R.h,10);
        DrawFace(R.x+4,R.mid()-10,Local(TEXT("Bifaziale Module · Rückseitenertrag")),18,Snow,342,false,1);
        Label(R.x+368,R.mid()-9,TEXT("R"),16,Soft,24,true);
        Round(R.x+R.w-56,R.mid()-12,52,24,12,On?Mint:Soft);
        Round(R.x+R.w-(On?29:53),R.mid()-9,18,18,9,Ink);
    }
    ButtonA(adv::previous,TEXT("Zurück"));
    return;
}
Round(54,44,1332,732,26,Ink);
Box(94,133,1252,1,Edge);
ButtonA(adv::previous,A.view==Flow::Results && !A.mathPage?(A.overview?TEXT("Verbrauch ändern"):TEXT("Zur Auswahl")):TEXT("Zurück"));
if(A.view==Flow::Usage || A.view==Flow::Edit)
{
    const bool Edit=A.view==Flow::Edit;
    if(Edit) TitleA(Appliance(A.draft.kind));
    else
    {
        DrawFace(94,80,Local(TEXT("Dein Stromverbrauch")),37,Snow,396,false,2);
        if(!A.useCsv)
        {
            ButtonA(adv::known,TEXT("Jahresverbrauch eingeben"),false,!A.byDevices);
            ButtonA(adv::estimate,TEXT("Aus Geräten berechnen"),false,A.byDevices);
        }
    }
    const TCHAR* Fields[]={TEXT("Jahresverbrauch"),TEXT("Nachts mindestens"),TEXT("Strombedarf"),
        TEXT("Leistung im Betrieb"),TEXT("Anzahl"),TEXT("Tage pro Woche"),TEXT("Beginn"),TEXT("Ende")};
    for(int I=0;I<(Edit?5:3);++I)
    {
        if(!Edit && A.useCsv) continue;
        const auto R=adv::field(I,Edit);
        if(!Edit && (I==2 || (A.byDevices && I==0)))
        {
            Round(R.x,R.y,R.w,R.h,16,Panel);
            Label(R.center(),R.y+10,I==0?TEXT("Geräte"):Fields[I],18,Soft,R.w-24,true);
            DrawFace(R.center(),R.y+36,I==0?QuantityKWh(A.profile.listedKWh):
                A.profile.valid?QuantityKWh(A.demand()):FString(TEXT("—")),28,Mint,R.w-24,true,1);
            continue;
        }
        Round(R.x,R.y,R.w,R.h,16,A.focus==I?Teal:Panel);
        Hover(R.x,R.y,R.w,R.h,16);
        Label(R.x+27,R.y+27,TEXT("−"),26,Mint,38,true);
        Label(R.x+R.w-27,R.y+27,TEXT("+"),26,Mint,38,true);
        Label(R.center(),R.y+10,Fields[Edit?3+I:I],18,Soft,R.w-100,true);
        const int V=A.amount(I);
        FString Value=Edit && I>=3?At(V):FString::FromInt(V);
        if(Edit && I>=3 && A.focus==I && !A.digits.IsEmpty() && (A.digits.Len()<4 || V<0)) Value=A.digits;
        if(!Edit) Value+=I==0?TEXT(" kWh"):TEXT(" W");
        else if(!I) Value+=TEXT(" W");
        DrawFace(R.center(),R.y+36,Value,28,!A.legal(I)?Warn:A.focus==I?Mint:Snow,R.w-100,true,1);
    }
    if(Edit)
    {
        Label(94,161,TEXT("Leistung und Zeiten sind Beispiele. Passe sie an deinen Haushalt an."),21,Soft,1200);
        Label(94,489,TEXT("Zeit als vier Ziffern eingeben, z. B. 1830. Über Mitternacht möglich."),20,Soft,1100);
        if(solar::usage::valid(A.draft))
        {
            Reading(94,560,550,TEXT("Pro Jahr"),QuantityKWh(solar::usage::annual(A.draft)),true);
            ButtonA(adv::more,TEXT("Speichern + weitere Zeit"));
            ButtonA(adv::next,TEXT("Übernehmen"),true);
        }
        if(A.editing>=0) ButtonA(adv::cancel,TEXT("Entfernen"));
        return;
    }
    ButtonA(adv::rate,TEXT("Stromtarif"));
    ButtonA(adv::file,TEXT("Verbrauch aus CSV"));
    ButtonA(adv::width,TEXT("Platz prüfen"));
    if(A.useCsv)
    {
        Label(94,167,TEXT("Messwerte"),30,Mint,292);
        Label(400,167,QuantityKWh(A.csv.totalKWh),30,Snow,490);
        Label(94,267,TEXT("Haushaltsverbrauch, kein Netzbezug. Die Datei bleibt auf deinem PC."),19,Soft,1000);
        ButtonA(adv::append,TEXT("Manuelle Eingabe"));
    }
    else
    {
        if(A.deviceTotal())
            Label(94,595,TEXT("Wähle Geräte und gib ihre Nutzungszeiten ein."),18,Soft,388);
        else ButtonA(adv::included,A.schedule.total?TEXT("Geräte im Jahresverbrauch enthalten"):TEXT("Geräte zusätzlich zum Jahresverbrauch"),false,true);
        ButtonA(adv::append,TEXT("Gerät hinzufügen"),A.deviceTotal());
        if(A.csv.valid) ButtonA(adv::undo,TEXT("Messwerte"));
        Label(105,244,TEXT("Geräte"),17,Soft,172);
        Label(342,244,TEXT("Leistung"),17,Soft,94,true);
        const TCHAR* Headings[]={TEXT("Anzahl"),TEXT("Beginn"),TEXT("Ende"),TEXT("Tage pro Woche")};
        for(int Column=0;Column<4;++Column)
        {
            const auto HeadingBox=adv::adjustBox(0,Column);
            Label(HeadingBox.center(),244,Headings[Column],17,Soft,HeadingBox.w,true);
        }
        Label(1061,244,TEXT("Zeitplan"),17,Soft,92,true);
        Label(1183,244,TEXT("Pro Jahr"),17,Soft,133,true);
        Label(1303,244,TEXT("%"),17,Soft,82,true);
        for(int I=0;I<adv::rows;++I)
        {
            const int J=A.page*adv::rows+I;
            if(J>=A.entries()) break;
            const auto& E=A.schedule.items[J];
            const auto R=adv::entry(I);
            const auto ToneA=E.enabled?Snow:Soft;
            Round(R.x,R.y,R.w,R.h,11,E.enabled?Teal:Panel);
            Hover(R.x,R.y,R.w,R.h,11);
            DrawFace(R.x+11,R.y+11,Appliance(E.kind),18,E.enabled?Mint:Snow,184,false,1);
            Label(342,R.y+12,FString::FromInt(E.watts)+TEXT(" W"),17,ToneA,90,true);
            const FString Values[]={FString::FromInt(E.quantity),At(E.begin),At(E.end),FString::Printf(TEXT("%d/7"),E.days)};
            for(int Column=0;Column<4;++Column)
            {
                const auto Cell=adv::adjustBox(I,Column);
                ButtonA(adv::adjustButton(I,Column,-1),TEXT("−"));
                ButtonA(adv::adjustButton(I,Column,1),TEXT("+"));
                DrawFace(Cell.center(),Cell.y+11,Values[Column],18,ToneA,Cell.w-76,true,1);
            }
            ButtonA(adv::toggle(I),E.enabled?TEXT("Ein"):TEXT("Aus"),E.enabled);
            const double Annual=solar::usage::annual(E);
            DrawFace(1183,R.y+11,QuantityKWh(Annual),18,E.enabled?Mint:Soft,133,true,1);
            if(A.profile.valid) Label(1303,R.y+12,Num(100.*Annual/A.demand(),1)+TEXT(" %"),17,Soft,82,true);
        }
        if(!A.entries())
            Label(94,354,TEXT("Leistung und Zeiten sind Beispiele. Passe sie an deinen Haushalt an."),19,Soft,1232);
        const int Pages=(A.entries()+adv::rows-1)/adv::rows;
        if(Pages>1)
        {
            for(const auto R:{adv::pageLeft,adv::pageRight})
            {
                Round(R.x,R.y,R.w,R.h,11,Sub);
                Hover(R.x,R.y,R.w,R.h,11);
                Arrow(R.center(),R.mid(),6,Mint,R.x==adv::pageLeft.x);
            }
            Label(1267,595,FString::Printf(TEXT("%d/%d"),A.page+1,Pages),17,Soft,65,true);
        }
    }
    if(A.useCsv) Reading(94,324,515,TEXT("Strombedarf"),QuantityKWh(A.demand()),true);
    else if(A.profile.exceeds)
        DrawFace(94,641,Local(TEXT("Mindestens erforderlich"))+TEXT("   ")+QuantityKWh(std::ceil(A.profile.requiredKWh)),21,Warn,850,false,1);
    else
    {
        Reading(94,641,344,TEXT("Geräte"),QuantityKWh(A.profile.listedKWh));
        Reading(460,641,430,TEXT("Nachtbedarf zusätzlich"),QuantityKWh(A.profile.nightKWh));
    }
    if(A.useCsv || A.profile.valid)
        Reading(906,641,440,TEXT("Jährliche Stromkosten"),Currency(A.annualCost()),true);
    if(A.useCsv)
        Label(288,703,TEXT("In der Planung gelten deine Messwerte. Im Betrieb zählen die Geräte im Haus."),18,Soft,732);
    else
    {
        if(A.deviceTotal() && !A.ready())
            Label(288,690,A.entries()?TEXT("Schalte unter „Zeitplan“ mindestens ein Gerät von „Aus“ auf „Ein“."):
                TEXT("Wähle Geräte und gib ihre Nutzungszeiten ein."),18,Warn,732);
        else
            Label(288,690,TEXT("Gerät für Watt anklicken. ± 15 Min., Strg ± 1 Min., Shift ± 1 Std."),18,Soft,732);
        Label(288,717,TEXT("Diese Angaben gelten für die Planung. Im Betrieb zählen die Geräte im Haus."),17,Soft,732);
    }
    if(A.ready()) ButtonA(adv::next,TEXT("Berechnen"),true);
    else
    {
        const auto R=adv::next;
        Round(R.x,R.y,R.w,R.h,14,Panel);
        Label(R.center(),R.mid()-11,TEXT("Berechnen"),21,Soft,R.w-24,true);
    }
    return;
}
if(A.view==Flow::List)
{
    TitleA(Local(TEXT("Gerät auswählen")));
    ButtonA(adv::custom,TEXT("Eigenes Gerät"),true);
    for(int I=0;I<adv::kinds;++I)
    {
        const int J=A.group*adv::kinds+I;
        if(J>=solar::usage::customKind) break;
        const auto R=adv::catalogCell(I);
        Round(R.x,R.y,R.w,R.h,13,Panel);
        Hover(R.x,R.y,R.w,R.h,13);
        DrawFace(R.x+17,R.y+21,Appliance(J),21,Snow,253,false,1);
        Label(R.x+282,R.y+23,FString::FromInt(solar::usage::catalog[J].watts)+TEXT(" W"),18,Mint,106);
    }
    Pager(A.group,(solar::usage::customKind+adv::kinds-1)/adv::kinds);
    return;
}
if(A.view==Flow::File)
{
    TitleA(Local(TEXT("Messwerte prüfen")));
    const auto& F=A.preview;
    Label(94,166,TEXT("Haushaltsverbrauch, kein Netzbezug. Die Datei bleibt auf deinem PC."),21,Soft,1236);
    Label(94,563,TEXT("Beispiel für die mittlere Leistung in Watt   ·   timestamp_utc,household_load_mean_W"),18,Soft,1236);
    if(!F.valid)
    {
        Label(94,259,UTF8_TO_TCHAR(F.error),24,Warn,1200);
        if(F.errorLine>0) Reading(94,322,488,TEXT("Zeile"),FString::FromInt(F.errorLine));
        return;
    }
    Reading(94,239,682,TEXT("Lastprofil"),FString::FromInt(F.year));
    Reading(94,301,682,TEXT("Messwerte"),FString::FromInt(F.sampleCount));
    Reading(94,363,682,TEXT("Minuten"),FString::FromInt(F.intervalMinutes));
    Reading(94,425,682,TEXT("Gesamt"),QuantityKWh(F.measuredKWh));
    Reading(94,487,682,TEXT("Ohne Schalttag"),QuantityKWh(F.totalKWh),true);
    ButtonA(adv::next,TEXT("Datei verwenden"),true);
    return;
}
if(A.view==Flow::Busy || !A.pending)
{
    TitleA(Local(TEXT("Auswahl wird berechnet")));
    Label(94,253,TEXT("Ohne Netzladung. Gleiche Nutzung und Preise für 10 Jahre."),22,Soft,1200);
    const int Done=A.pending?A.pending->progress.load(std::memory_order_relaxed):0;
    Round(94,326,1110,12,6,Sub);
    if(Done>0) Round(94,326,11.1f*Done,12,6,Gold);
    DrawFace(1270,318,FString::FromInt(Done)+TEXT(" %"),25,Mint,118,true,1);
    return;
}
const auto& Rpt=A.pending->result;
const int CountA=int(Rpt.ranked.size());
auto DecimalA=[&](const FString& S){return DisplayLanguage==solartext::index("en")?S.Replace(TEXT(","),TEXT(".")):S;};
auto CapacityA=[&](double Wh)
{
    return DecimalA(FString::Printf(TEXT("%.3f"),Wh*.001).Replace(TEXT("."),TEXT(",")))+TEXT(" kWh");
};
// Show the solver's actual operating-current limit. Its separate
// short-circuit and voltage checks already reject unsafe proposals.
auto CurrentLimitA=[&](const solar::Build& CandidateA)->FString
{
    const auto PlanA=solar::pvplan::plan(CandidateA);
    for(int GroupA=0;GroupA<PlanA.groups;++GroupA)
    {
        const auto FindingA=PlanA.finding(GroupA);
        if(FindingA.current!=solar::stringcheck::Level::Limited) continue;
        const auto& InputA=solar::pvdata::devices[PlanA.routes[GroupA].row];
        const double ModuleA=solar::pvdata::module(PlanA.moduleIndex).imp;
        const bool PortA=InputA.portAmps>0. && ModuleA>InputA.portAmps;
        const double LimitA=PortA?InputA.portAmps:InputA.limits.iMax;
        return DecimalA(Num(PortA?ModuleA:FindingA.iOperating,2))+TEXT(" A > ")+
            DecimalA(Num(LimitA,LimitA==std::floor(LimitA)?0:2))+TEXT(" A");
    }
    return {};
};
auto WarningA=[&](){return Local(TEXT("Eingangsstrom begrenzt"))+TEXT("  ·  ")+Local(TEXT("keine Anschlussfreigabe"));};
auto Savings=[&](double Amount)
{
    const FString EurosSaved=Currency(Amount);
    return Rpt.baselineBill>0.?EurosSaved+TEXT("  ·  ")+Num(100.*Amount/Rpt.baselineBill,1)+TEXT(" %"):EurosSaved;
};
auto YearsA=[&](double Years)
{
    return (Years<.1?FString(TEXT("< "))+Num(.1,1):Num(Years,1))+TEXT(" ")+Local(TEXT("Jahre"));
};
if(A.overview && A.view==Flow::Results)
{
    DrawFace(94,79,Local(TEXT("Empfehlung")),36,Snow,322,false,2);
    DrawFace(425,90,Local(TEXT("Schätzung"))+TEXT(" ")+UTF8_TO_TCHAR(solar::delivery::countryCode())+TEXT("   ·   ")+QuantityKWh(Rpt.loadKWh)+TEXT("   ·   ")+Local(TEXT("Ohne Anlage"))+TEXT("  ")+Currency(Rpt.baselineBill),21,Soft,628,false,1);
    if(Rpt.pages()>1)
    {
        const auto R=adv::resultPages;
        Round(R.x,R.y,R.w,R.h,14,Panel);
        Hover(R.x,R.y,R.w,R.h,14);
        DrawFace(R.center(),R.y+10,Local(TEXT("Seite"))+FString::Printf(TEXT("  %d / %d"),Rpt.page+1,Rpt.pages()),20,Snow,R.w-92,true,1);
        Arrow(R.x+25,R.mid(),6,Mint,true);
        Arrow(R.x+R.w-25,R.mid(),6,Mint);
    }
    const TCHAR* CaptionsA[]={TEXT("Speicherkapazität"),TEXT("Module"),TEXT("Max. Amortisationszeit")};
    const FString FiltersA[]={
        A.capacityFilter==-1?Local(TEXT("Alle")):A.capacityFilter==-2?Local(TEXT("Mit Speicher")):
            A.capacityFilter==0?Local(TEXT("Ohne Speicher")):CapacityA(A.capacityFilter),
        A.panelFilter?FString::FromInt(A.panelFilter):Local(TEXT("Alle")),
        !A.yearFilter?Local(TEXT("Alle")):A.yearFilter==1?Local(TEXT("1 Jahr")):
            FString::FromInt(A.yearFilter)+TEXT(" ")+Local(TEXT("Jahre"))};
    for(int I=0;I<3;++I)
    {
        const auto R=adv::filterBox(I);
        Round(R.x,R.y,R.w,R.h,14,A.focus==I+2?Teal:Panel);
        Hover(R.x,R.y,R.w,R.h,14);
        Label(R.center(),R.y+6,CaptionsA[I],16,Soft,R.w-100,true);
        DrawFace(R.center(),R.y+28,FiltersA[I],23,Snow,R.w-100,true,1);
        Arrow(R.x+25,R.mid(),6,Mint,true);
        Arrow(R.x+R.w-25,R.mid(),6,Mint);
    }
    if(!Rpt.pickCount)
    {
        Label(94,296,A.filtered()?TEXT("Keine Treffer für diese Filter."):TEXT("Keine sichere Empfehlung"),26,Snow,1200);
        Reading(94,368,612,TEXT("Jährliche Stromkosten"),Currency(Rpt.baselineBill),true);
        if(A.filtered()) ButtonA(adv::next,TEXT("Filter zurücksetzen"),true);
        else Label(94,453,TEXT("Prüfe im Hauptmenü unter Geräteauswahl (K), welche Wechselrichter und Speicher aktiviert sind."),21,Soft,1214);
        return;
    }
    Label(110,226,TEXT("Anlage"),17,Soft,391);
    Label(577,226,TEXT("Speicher"),17,Soft,125,true);
    Label(725,226,TEXT("Investition"),17,Soft,148,true);
    Label(886,226,TEXT("Jährliche Stromkosten"),17,Soft,163,true);
    Label(1067,226,TEXT("Ersparnis pro Jahr"),17,Soft,173,true);
    Label(1235,226,TEXT("Amortisation"),17,Soft,132,true);
    bool LimitedA=false,PartialA=false;
    for(int I=0;I<Rpt.pickCount;++I)
    {
        const auto& Offer=Rpt.options[Rpt.picks[I]];
        const auto& DeviceA=Offer.build;
        const auto R=adv::shortlistRow(I);
        const bool Fastest=Rpt.picks[I]==Rpt.best;
        const auto Tone=Fastest?Mint:Snow;
        Round(R.x,R.y,R.w,R.h,12,Fastest?Teal:Panel);
        Hover(R.x,R.y,R.w,R.h,12);
        if(I==A.cursorPick) Round(R.x,R.y+9,4,R.h-18,2,Mint);
        const bool ClippedA=!CurrentLimitA(DeviceA).IsEmpty();
        LimitedA|=ClippedA;
        PartialA|=Offer.partialInput;
        FString DeviceLine=Local(Units[DeviceA.unit]);
        if(solar::flexkit::spare(DeviceA)) DeviceLine+=FString(TEXT("   ·   "))+Local(TEXT("1 montiert · 1 Reserve"));
        if(solar::flexkit::nep(DeviceA)) DeviceLine+=FString(TEXT("   ·   "))+Local(TEXT("Bausatz · Isc-Grenze prüfen"));
        DrawFace(110,R.y+7,DeviceLine,20,Tone,396,false,1);
        DrawFace(110,R.y+36,FString::Printf(TEXT("%d × "),DeviceA.count)+Local(Modules[DeviceA.panel])+
            (ClippedA?TEXT(" *"):TEXT("")),17,ClippedA?Warn:Soft,396,false,0);
        DrawFace(577,R.y+22,DeviceA.storage()>0.?CapacityA(DeviceA.storage()):FString(TEXT("—")),19,Snow,125,true,1);
        DrawFace(725,R.y+7,Offer.missingCost?Local(TEXT("Kosten offen")):Euros(Offer.costCents),20,Snow,148,true,1);
        DrawFace(725,R.y+36,Local(TEXT("Versand"))+TEXT("  ")+Euros(Offer.freightCents),16,Soft,148,true,1);
        DrawFace(886,R.y+22,Currency(Offer.bill),20,Snow,160,true,1);
        DrawFace(1067,R.y+7,Currency(Offer.saved),21,Mint,173,true,1);
        if(Rpt.baselineBill>0.) DrawFace(1067,R.y+36,Num(100.*Offer.saved/Rpt.baselineBill,1)+TEXT(" %"),17,Soft,173,true,0);
        DrawFace(1235,R.y+22,Offer.missingCost?Local(TEXT("Kosten offen")):YearsA(Offer.years),20,Tone,132,true,1);
        Arrow(1321,R.mid(),6,Mint);
    }
    Label(94,646,TEXT("Zuerst die Anlage mit der kürzesten Amortisationszeit."),17,Soft,620);
    if(A.filtered()) ButtonA(adv::resetFilters,TEXT("Filter zurücksetzen"));
    DrawFace(1157,646,Local(TEXT("Shop"))+TEXT("   ·   29.12.2026"),17,Soft,296,true,0);
    if(LimitedA) DrawFace(288,PartialA?690:703,FString(TEXT("* "))+WarningA(),17,Warn,731,false,1);
    if(PartialA) Label(288,LimitedA?716:703,TEXT("Nur Simulation. Anschluss und Lieferumfang prüfen."),17,Soft,731);
    ButtonA(adv::next,TEXT("Details"),true);
    return;
}
if(A.selection<0) return;
const auto& PickA=Rpt.options[A.selection];
const auto& ModelA=PickA.build;
if(A.mathPage)
{
#include "SolarAdvisorMath.inl"
    return;
}
ButtonA(adv::mathOpen,TEXT("Rechenweg"),false,true);
if(A.view==Flow::Months)
{
    const bool ComparePacks=PickA.expanded.pack>=0 && PickA.plain.unit>=0;
    DrawFace(94,80,Local(TEXT("Monatswerte")),37,Snow,394,false,2);
    DrawFace(730,92,Local(Units[ModelA.unit]),22,Snow,616,false,1);
    const TCHAR* Headings[]={TEXT("Ladung"),TEXT("Entladen"),TEXT("Tage unter 99 %"),TEXT("Ruhetage"),TEXT("Abgeregelt bei vollem Speicher")};
    for(int I=0;I<5;++I) Label(315+224.f*I,158,Headings[I],18,Soft,215,true);
    for(int I=0;I<12;++I)
    {
        const auto& M=PickA.monthly[I];
        const float Top=196.f+I*(ComparePacks?27.f:33.f);
        if(!(I%2)) Round(94,Top-3,1252,ComparePacks?26.f:32.f,8,Panel);
        Label(111,Top,Months[I],18,Snow,90);
        const FString Data[]={QuantityKWh(M.chargeKWh),QuantityKWh(M.dischargeKWh),
            FString::Printf(TEXT("%d / %d"),M.days-M.fullDays,M.days),FString::FromInt(M.idleDays),QuantityKWh(M.clippedFullKWh)};
        for(int J=0;J<5;++J) Label(315+224.f*J,Top,Data[J],18,Snow,215,true);
    }
    const float StatsY=ComparePacks?526.f:618.f;
    Reading(94,StatsY,366,TEXT("Vollzyklen"),Num(PickA.cycles,1));
    Reading(490,StatsY,405,TEXT("Standby"),QuantityKWh(PickA.standbyKWh));
    Reading(940,StatsY,405,TEXT("Verluste"),QuantityKWh(PickA.lossKWh));
    if(ComparePacks)
    {
        Box(94,566,1252,1,Edge);
        Label(302,580,TEXT("Vergleich"),17,Soft,275);
        Label(650,580,TEXT("Speicher"),17,Soft,146,true);
        Label(806,580,TEXT("Investition"),17,Soft,153,true);
        DrawFace(948,580,Local(TEXT("davon"))+TEXT(" ")+Local(TEXT("Versand")),16,Soft,126,true,1);
        Label(1097,580,TEXT("Ersparnis pro Jahr"),17,Soft,157,true);
        Label(1260,580,TEXT("Amortisation"),17,Soft,168,true);
        const auto ComparisonLine=[&](float Y,const FString& Name,const solar::recommend::ComparisonRow& Data,bool Selected)
        {
            if(Selected) Round(294,Y-6,1052,37,8,Teal);
            DrawFace(302,Y,Name,18,Selected?Mint:Snow,271,false,1);
            DrawFace(650,Y,Data.wh>0.?CapacityA(Data.wh):Local(TEXT("Ohne Speicher")),18,Snow,148,true,1);
            DrawFace(806,Y,Euros(Data.costCents),18,Snow,151,true,1);
            DrawFace(948,Y,Euros(Data.freightCents),17,Soft,126,true,1);
            DrawFace(1097,Y,Currency(Data.saved),19,Mint,156,true,1);
            DrawFace(1260,Y,Data.years>0.?YearsA(Data.years):Local(TEXT("Kein Gewinn")),18,Snow,168,true,1);
        };
        ComparisonLine(616,Local(Units[PickA.plain.unit]),PickA.plain,false);
        ComparisonLine(658,Local(Units[ModelA.unit]),solar::recommend::detail::summary(PickA),true);
        const auto& Pack=solar::storagePacks[PickA.expanded.pack];
        ComparisonLine(700,Local(TEXT("Nachrüsten"))+TEXT("  +  ")+UTF8_TO_TCHAR(Pack.name),PickA.expanded,false);
    }
    return;
}
auto Pay=[&](int Amount,double Saving,double Years,bool Gap)->FString
{
    if(Gap) return Local(TEXT("Kosten offen"));
    if(Amount<=0) return Local(TEXT("Kein Aufpreis"));
    if(Saving<=0.) return Local(TEXT("Kein Gewinn"));
    if(Years<=0.) return Local(TEXT("Kein Gewinn"));
    return YearsA(Years);
};
const bool Best=A.selection==Rpt.best;
const auto& Q=PickA;
DrawFace(94,80,Local(Best?TEXT("Empfehlung"):Q.uncertain?TEXT("Nur prüfen"):TEXT("Weitere Anlagen")),37,Snow,394,false,2);
if(solar::meterprice::initial(ModelA).open)
    DrawFace(1090,94,Local(TEXT("Zählerpreis offen · Kosten unvollständig")),19,Warn,460,true,1);
else if(Q.stock!=solar::shopstatus::Status::Listed)
{
    using Stock=solar::shopstatus::Status;
    const TCHAR* Availability=Q.stock==Stock::SoldOut?TEXT("Ausverkauft"):Q.stock==Stock::Archived?TEXT("Ausgelistet"):
        Q.stock==Stock::PriceOpen?TEXT("Preis offen"):TEXT("Zu prüfen");
    const int MeterCents=solar::meterprice::initial(ModelA).separate();
    const FString Amount=MeterCents?Local(UTF8_TO_TCHAR(ModelA.meterName()))+TEXT("  ")+Euros(MeterCents)+TEXT("   ·   "):FString();
    DrawFace(730,94,Amount+Local(Availability)+TEXT("   ·   30.12.2026"),19,Warn,616,false,1);
}
else if(solar::flexkit::spare(ModelA) || solar::flexkit::nep(ModelA))
{
    const bool Spare=solar::flexkit::spare(ModelA);
    const auto Caption=Local(Spare?TEXT("1 montiert · 1 Reserve"):TEXT("Bausatz · Isc-Grenze prüfen"));
    DrawFace(730,94,Caption+TEXT("   ·   ")+Euros(Spare?solar::flexkit::pairCents:solar::flexkit::nepCents),19,Spare?Mint:Warn,616,false,1);
}
else if(const auto SensorPrice=solar::meterprice::initial(ModelA);SensorPrice.extra)
{
    const FString MicroPrice=ModelA.unit==6?FString(TEXT("  +  HMS-1600 "))+Euros(solar::devicePrices[1]):FString();
    const FString DeviceAmounts=SensorPrice.kit?Euros(solar::meterprice::sb4.cents)+TEXT("   ·   ")+Local(TEXT("Smart Meter inklusive")):
        Euros(solar::devicePrices[ModelA.unit])+MicroPrice+TEXT("  +  ")+Local(UTF8_TO_TCHAR(ModelA.meterName()))+TEXT("  ")+Euros(SensorPrice.separate());
    DrawFace(730,94,DeviceAmounts,19,Mint,616,false,1);
}
DrawFace(94,155,Local(Units[ModelA.unit]),29,Snow,607,false,1);
DrawFace(730,155,FString::Printf(TEXT("%d × "),ModelA.count)+Local(Modules[ModelA.panel]),27,Snow,618,false,1);
Reading(94,200,580,TEXT("Speicher"),ModelA.storage()>0.?CapacityA(ModelA.storage()):Local(TEXT("Ohne Speicher")),true);
Reading(730,200,585,TEXT("Strombedarf"),QuantityKWh(Rpt.loadKWh));
Box(94,247,1252,1,Edge);
Reading(94,257,580,TEXT("Investition"),Q.missingCost?Local(TEXT("Kosten offen")):Euros(Q.costCents),true);
DrawFace(94,282,FString(UTF8_TO_TCHAR(solar::delivery::countryCode()))+TEXT("   ·   ")+
    Local(TEXT("Versand"))+TEXT("  ")+Euros(Q.freightCents)+TEXT("   ·   ")+
    Local(TEXT("MwSt."))+TEXT("  ")+Euros(Q.vatCents),16,Soft,570,false,1);
Reading(94,304,580,TEXT("Ohne Anlage"),Currency(Rpt.baselineBill));
Reading(94,342,580,TEXT("Mit Anlage"),Currency(Q.bill));
Reading(94,380,580,TEXT("Ersparnis pro Jahr"),Savings(Q.saved),true);
Reading(94,418,580,TEXT("Rückzahlung"),Pay(Q.costCents,Q.saved,Q.years,Q.missingCost));
Reading(94,456,580,TEXT("Vorteil in 10 Jahren"),Q.missingCost?Local(TEXT("Kosten offen")):Currency(Q.net),true);
Reading(94,494,580,TEXT("Erzeugung"),QuantityKWh(Q.pvKWh));
Reading(94,532,580,TEXT("Strom vom Netz"),QuantityKWh(Q.gridKWh));
Reading(94,570,580,TEXT("Einspeisung"),QuantityKWh(Q.exportKWh));
if(Q.compared)
{
    Label(730,266,TEXT("Gegenüber gleicher Anlage ohne Speicher"),23,Mint,613);
    Reading(730,304,585,TEXT("Mehrpreis"),Q.missingPremium?Local(TEXT("Kosten offen")):Euros(Q.extraCents));
    Reading(730,342,585,TEXT("Mehr gespart pro Jahr"),Currency(Q.incremental),true);
    Reading(730,380,585,TEXT("Max. Mehrpreis für 10 Jahre"),Currency(Q.maxPremium));
    Reading(730,418,585,TEXT("Rückzahlung"),Pay(Q.extraCents,Q.incremental,Q.incrementalYears,Q.missingPremium));
    if(Q.priorCents>=0)
    {
        const int Other=A.alternative();
        const bool Gap=Other<0 || Rpt.options[Other].missingCost || Q.missingCost;
        Label(730,455,TEXT("Solarbank 3   →   Solarbank 4"),22,Mint,595);
        Reading(730,490,585,TEXT("Mehrpreis"),Gap?Local(TEXT("Kosten offen")):Euros(Q.costCents-Q.priorCents));
        Reading(730,525,585,TEXT("Mehr gespart pro Jahr"),Currency(Q.upgrade));
        Reading(730,560,585,TEXT("Max. Mehrpreis für 10 Jahre"),Currency(Q.maxUpgrade));
    }
    else
    {
        Reading(730,465,585,TEXT("Vom Netz gespart"),QuantityKWh(Q.lessBoughtKWh));
        Reading(730,506,585,TEXT("Weniger eingespeist"),QuantityKWh(Q.lessSoldKWh));
    }
}
else Label(730,270,ModelA.storage()>0.?TEXT("Nur prüfen"):TEXT("Ohne Speicher"),24,Soft,603);
const auto CurrentA=CurrentLimitA(ModelA);
Label(94,CurrentA.IsEmpty()?614:605,TEXT("Ohne Netzladung. Gleiche Nutzung und Preise für 10 Jahre."),17,Soft,665);
if(Q.partialInput || Q.uncertain) Label(94,CurrentA.IsEmpty()?642:631,TEXT("Nur Simulation. Anschluss und Lieferumfang prüfen."),17,Soft,665);
if(!CurrentA.IsEmpty()) DrawFace(94,657,CurrentA+TEXT("  ·  ")+WarningA(),17,Warn,692,false,1);
Pager(A.rankOf(A.selection),CountA);
if(A.rankOf(A.alternative())>=0) ButtonA(adv::alternate,ModelA.unit==2?TEXT("Solarbank 4"):TEXT("Solarbank 3"));
if(!Best) ButtonA(adv::start,TEXT("Zur Empfehlung"));
if(ModelA.storage()>0.) ButtonA(adv::more,TEXT("Monatswerte"));
if(A.rankOf(A.selection)>=0) ButtonA(adv::next,TEXT("Vorschlag übernehmen"),true);
