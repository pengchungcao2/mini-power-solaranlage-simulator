#pragma once

// Included by SolarHousehold.cpp. All coordinates use the same 1440 × 810
// letterbox as the live view. A hidden tariff control must never take a click.
namespace solargarage
{
enum Field { Power, Goal, Days, Distance, Leave, Return, Capacity, Level, Consumption,
             Efficiency, CheapFrom, CheapTo, Price, Count };
constexpr int minusId(int I) { return 7+2*I; }
constexpr int count(solar::EVMode Mode) { return minusId(Mode==solar::EVMode::Cheap?Count:CheapFrom); }
constexpr solarfront::Rect control(int Id)
{
    if(Id==0) return {201,187,135,39};
    if(Id<=4) return {1038.f+184*((Id-1)%2),225.f+43*((Id-1)/2),172,36};
    if(Id<=6) return {1038.f+184*(Id-5),343,172,34};
    const int I=(Id-7)/2;
    const bool Car=I>=Capacity && I<=Efficiency;
    const int Row=I>=CheapFrom?I-4:I;
    const float X=Car?46.f+152*(I%2):1038.f+184*(I%2);
    const float Y=Car?582.f+66*((I-Capacity)/2):409.f+63*(Row/2);
    return {X+(Id%2?0.f:Car?106.f:138.f),Y,34,34};
}

// Offer useful steps down to the physical minimum, plus a deliberate pause.
inline int nextLimit(const solar::EVConfig& C,int Dir)
{
    constexpr int one[]={0,1380,1610,1840,2070,2300,2530,2760,2990,3220,3450,3680};
    constexpr int three[]={0,4140,5520,6900,8280,9660,11000,13800,16560,19320,22000};
    auto step=[&](const auto& Values)
    {
        int Value=0;
        for(int W:Values)
        {
            if(Dir>0 && W>C.limit) return W;
            if(Dir<0 && W>=C.limit) break;
            Value=W;
        }
        return Value;
    };
    return C.phases==1?step(one):step(three);
}
inline bool click(solar::Life& L,float X,float Y,int ClockStep)
{
    auto C=L.ev.cfg;
    int Id=0;
    while(Id<count(C.mode) && !control(Id).hit(X,Y)) ++Id;
    if(Id==count(C.mode)) return false;
    if(Id==0) C.enabled=!C.enabled;
    else if(Id<=4) C.mode=solar::EVMode(Id-1);
    else if(Id<=6)
    {
        const int Phases=Id==5?1:3;
        if(C.phases!=Phases) C.limit=Phases==1?3680:11000;
        C.phases=Phases;
    }
    else
    {
        const int Dir=Id%2?-1:1;
        const int Step=Dir*(ClockStep==1?1:ClockStep==60?10:5);
        auto shift=[&](int M){ return (1440+M+Dir*ClockStep)%1440; };
        switch((Id-7)/2)
        {
        case Power: C.limit=nextLimit(C,Dir); break;
        case Goal: C.target=std::clamp(C.target+Step,0.,100.); break;
        case Days: C.days=std::clamp(C.days+Dir,1,7); break;
        case Distance: C.km=std::clamp(C.km+Step,0.,1500.); break;
        case Leave: C.leave=shift(C.leave); break;
        case Return: C.back=shift(C.back); break;
        case Capacity: C.capacity=std::clamp(C.capacity+Step,1.,250.); break;
        case Level: C.initial=std::clamp(C.initial+Step,0.,100.); break;
        case Consumption: C.consumption=std::clamp(C.consumption+Dir*(ClockStep==1?.1:1.),1.,100.); break;
        case Efficiency: C.eff=std::clamp(C.eff+Dir,50.,100.); break;
        case CheapFrom: C.cheapFrom=shift(C.cheapFrom); break;
        case CheapTo: C.cheapTo=shift(C.cheapTo); break;
        case Price: C.cheapRate=std::clamp(C.cheapRate+Dir*(ClockStep==1?.001:.01),0.,3.); break;
        }
    }
    return L.setEV(C);
}
}

void ASolarHUD::GaragePanel(const solar::Life& L)
{
    using namespace solarui;
    using namespace solargarage;
    using solar::EVMode;
    const auto& E=L.ev;
    const auto& C=E.cfg;
    const auto Blue=rgb(0x87c9ff);
    const bool Offline=L.faulted && L.fault==solar::Fault::Offline;
    const bool Ready=C.enabled && E.home && !L.outage();
    const bool Full=E.targetKWh()-E.stored<=1.e-10;
    bool PausedBox=false;
    for(int I=0;C.enabled && I<L.installed;++I) if(L.wallbox(I)) {PausedBox=true; break;}
    auto number=[](double V,int Digits=0)
    {
        return (Digits==2?FString::Printf(TEXT("%.2f"),V):
                Digits==1?FString::Printf(TEXT("%.1f"),V):
                          FString::Printf(TEXT("%.0f"),V)).Replace(TEXT("."),TEXT(","));
    };
    auto power=[&](double W){return number(W*.001,2)+TEXT(" kW");};
    auto clockText=[](int M){return FString::Printf(TEXT("%02d:%02d"),M/60,M%60);};
    auto key=[&](int Id,const TCHAR* Title,bool Selected,bool Main=false)
    {
        const auto R=control(Id);
        Chip(R.x,R.y,R.w,R.h,Title,Main,Selected);
    };

    Box(30,173,324,527,Ink);
    Label(47,192,TEXT("E-Auto"),28,Snow,142);
    key(0,C.enabled?TEXT("Deaktivieren"):TEXT("Aktivieren"),false,!C.enabled);
    const TCHAR* State=!C.enabled?TEXT("Fahrzeug deaktiviert"):
        !E.home?TEXT("Unterwegs"):L.outage()?TEXT("Stromausfall"):
        Full?TEXT("Ladeziel erreicht"):C.limit==0?TEXT("Laden pausiert"):
        C.limit<C.minW()?TEXT("Limit unter Mindestleistung"):
        E.watts>0.?TEXT("Lädt zu Hause"):C.mode==EVMode::Cheap?TEXT("Wartet auf Niedrigtarif"):
        C.mode==EVMode::Solar?TEXT("Zu wenig PV-Überschuss"):TEXT("Wartet auf PV oder Netzstart");
    Label(48,231,State,18,Ready && (Full || E.watts>0.)?Mint:C.enabled?Gold:Soft,288);
    Label(47,257,C.enabled?number(E.soc(),1)+TEXT(" %"):FString(TEXT("–")),33,Snow,133);
    Label(260,267,C.enabled?number(E.stored,1)+TEXT(" / ")+number(C.capacity)+TEXT(" kWh"):
          number(C.capacity)+TEXT(" kWh"),18,Soft,151,true);
    Box(48,302,288,13,Sub);
    const float Fill=C.enabled?std::clamp(float(E.soc()*.01),0.f,1.f):0.f;
    if(Fill>0.f) Box(48,302,288*Fill,13,Mint);
    Box(46.f+float(C.target*2.88),299,4,19,Gold);
    Label(48,330,TEXT("Ladeleistung"),18,Soft,146);
    Label(268,325,power(E.watts),24,Snow,136,true);
    Box(48,357,288,8,Sub);
    if(E.watts>0. && !Offline)
    {
        const float PV=288.f*std::clamp(float(E.solarW/E.watts),0.f,1.f);
        if(PV>0.f) Box(48,357,PV,8,Mint);
        if(PV<288.f) Box(48+PV,357,288-PV,8,Blue);
    }
    Label(48,373,FString(TEXT("PV   "))+(Offline?FString(TEXT("–")):power(E.solarW)),17,Mint,137);
    Label(194,373,FString(TEXT("Netz   "))+(Offline?FString(TEXT("–")):power(E.gridW)),17,Blue,142);
    Box(48,402,288,1,Edge);
    Label(48,411,DisplayLanguage?TEXT("Batterieladung"):TEXT("Laden"),16,Soft,86);
    Label(180,411,TEXT("Heute"),16,Soft,91,true);
    Label(288,411,TEXT("Gesamt"),16,Soft,96,true);
    auto entry=[&](int Row,const TCHAR* Title,double Today,double Total,const FLinearColor& Tint)
    {
        const float Y=434.f+23*Row;
        const TCHAR* Suffix=Row==4?TEXT(" €"):TEXT(" kWh");
        auto value=[&](double K){return Offline && (Row<2 || Row==4)?FString(TEXT("–")):number(K,2)+Suffix;};
        Label(48,Y,Title,16,Tint,86);
        Label(180,Y,value(Today),16,Snow,91,true);
        Label(288,Y,value(Total),16,Snow,96,true);
    };
    entry(0,TEXT("PV"),E.today.solar,E.total.solar,Mint);
    entry(1,TEXT("Netz"),E.today.grid,E.total.grid,Blue);
    entry(2,TEXT("In den Akku"),E.today.charged,E.total.charged,Soft);
    entry(3,TEXT("Verlust"),E.today.loss,E.total.loss,Soft);
    entry(4,TEXT("Netzkosten"),E.today.cost,E.total.cost,Gold);
    Box(48,551,288,1,Edge);

    Box(1022,173,388,527,Ink);
    Label(1038,188,TEXT("Wallbox"),26,Snow,155);
    Label(1299,193,FString(TEXT("Ab "))+power(C.minW()),17,Soft,186,true);
    key(1,TEXT("Sofort"),C.mode==EVMode::Immediate);
    key(2,TEXT("Nur PV"),C.mode==EVMode::Solar);
    key(3,TEXT("Bis zur Abfahrt"),C.mode==EVMode::Reserve);
    key(4,TEXT("Niedrigtarif"),C.mode==EVMode::Cheap);
    const TCHAR* Hint=C.mode==EVMode::Immediate?TEXT("PV und Netz bis zum Ladeziel"):
        C.mode==EVMode::Solar?TEXT("Nur Überschuss nach Haus und Speicher"):
        C.mode==EVMode::Reserve?TEXT("PV zuerst, vor Abfahrt bei Bedarf Netz"):
        C.cheapFrom==C.cheapTo?TEXT("Niedrigtarif gilt den ganzen Tag"):TEXT("Nur im Zeitfenster des Niedrigtarifs");
    Label(1038,314,Hint,16,Soft,356);
    key(5,TEXT("1 Phase"),C.phases==1);
    key(6,TEXT("3 Phasen"),C.phases==3);
    auto field=[&](int I,const TCHAR* Title,const FString& Value)
    {
        const auto Minus=control(minusId(I)),Plus=control(minusId(I)+1);
        const float W=Plus.x-Minus.x+Plus.w;
        Label(Minus.x,Minus.y-21,Title,16,Soft,W);
        for(const auto& R:{Minus,Plus})
        {
            Box(R.x,R.y,R.w,R.h,Sub);
            Hover(R.x,R.y,R.w,R.h);
            Label(R.center(),R.mid()-11,R.x==Minus.x?TEXT("–"):TEXT("+"),22,Snow,26,true);
        }
        Label(Minus.x+W*.5f,Minus.y+7,Value,19,I==Goal?Gold:Snow,W-74,true);
    };
    field(Power,TEXT("Limit · kW"),number(C.limit*.001,2));
    field(Goal,TEXT("Ladeziel · %"),number(C.target));
    const TCHAR* Week[]={TEXT("Mo"),TEXT("Mo–Di"),TEXT("Mo–Mi"),TEXT("Mo–Do"),TEXT("Mo–Fr"),TEXT("Mo–Sa"),TEXT("Mo–So")};
    field(Days,TEXT("Fahrtage"),Week[C.days-1]);
    field(Distance,TEXT("km je Fahrtag"),number(C.km));
    field(Leave,TEXT("Abfahrt"),clockText(C.leave));
    field(Return,TEXT("Rückkehr"),clockText(C.back));
    field(Capacity,TEXT("Akku · kWh"),number(C.capacity));
    field(Level,C.enabled?TEXT("Akku setzen · %"):TEXT("Startwert · %"),number(C.initial));
    field(Consumption,TEXT("kWh / 100 km"),number(C.consumption,1));
    field(Efficiency,TEXT("Wirkungsgrad · %"),number(C.eff));
    if(C.mode==EVMode::Cheap)
    {
        field(CheapFrom,TEXT("Tarif ab"),clockText(C.cheapFrom));
        field(CheapTo,TEXT("Tarif bis"),clockText(C.cheapTo));
        field(Price,TEXT("Preis · ct / kWh"),number(C.cheapRate*100.,1));
        Label(1308,648,PausedBox?TEXT("Separate Wallbox"):TEXT("Strg   ± 1 Min."),15,Soft,166,true);
        Label(1308,667,PausedBox?TEXT("pausiert"):TEXT("Umschalt   ± 1 Std."),15,Soft,166,true);
    }
    else
    {
        Box(1038,584,356,1,Edge);
        Label(1038,599,TEXT("PV-Überschuss vor Laden"),17,Soft,232);
        Label(1333,599,Offline?FString(TEXT("–")):power(L.gridOut+E.solarW),17,Mint,122,true);
        Label(1038,626,TEXT("Bedarf je Fahrtag"),17,Soft,232);
        Label(1333,626,number(E.tripKWh(),1)+TEXT(" kWh"),17,E.tripKWh()>E.targetKWh()?Gold:Snow,122,true);
        if(C.leave==C.back) Label(1038,661,TEXT("24 Stunden unterwegs je Fahrtag"),16,Gold,356);
        else if(E.total.missed>0.) Label(1038,661,FString(TEXT("Fehlende Fahrenergie   "))+number(E.total.missed,1)+TEXT(" kWh"),16,Gold,356);
        else if(E.tripKWh()>E.targetKWh()) Label(1038,661,TEXT("Ladeziel reicht für die Strecke nicht aus"),16,Gold,356);
        else if(PausedBox) Label(1038,661,TEXT("Separate Wallbox in Geräteliste pausiert"),16,Soft,356);
        else Label(1038,661,TEXT("Strg   ± 1 Min.      ·      Umschalt   ± 1 Std."),16,Soft,356);
    }
}
