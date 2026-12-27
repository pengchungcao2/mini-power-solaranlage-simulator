Box(1114,117,1,584,Edge);
const int Id=Editor.selected;
const bool HasItem=Id>=0 || Moving;
const int Total=Rooms?int(Plan.walls.size()):int(Plan.apps.size());
int OnFloor=0,Position=0;
for(int I=0;I<Total;++I)
    if((Rooms?Plan.walls[I].floor:Plan.apps[I].floor)==FloorId)
    {
        ++OnFloor;
        if(I==Id) Position=OnFloor;
    }
Label(1134,128,Rooms?TEXT("Trennwände"):TEXT("Einrichtung"),21,Snow,235);
const auto Caption=Id<0?Rooms?TEXT("Wand wählen"):TEXT("Objekt wählen"):
    Rooms?TEXT("Wand"):solarhome::names[Plan.apps[Id].kind];
Counter(hp::pick,Id<0?FString(Caption):FString::Printf(TEXT("%s   %d/%d"),Caption,Position,OnFloor),OnFloor>0);
auto Readout=[&](int I,const TCHAR* Title,const FString& Value,bool Enabled=true)
{
    const auto Area=hp::prop(I);
    Label(Area.x,Area.y-22,Title,16,Soft,Area.w);
    if(Editor.number==I)
    {
        TCHAR Text[12]{};
        for(int J=0;J<int(Editor.digits.size()) && J<9;++J) Text[J]=TCHAR(Editor.digits[J]);
        const auto Tint=Editor.numberError?Warn:Mint;
        Round(Area.x,Area.y,Area.w,Area.h,8,Tint);
        Round(Area.x+2,Area.y+2,Area.w-4,Area.h-4,6,Editor.replaceDigits?Teal:Panel);
        const auto Suffix=Editor.wattsField(Rooms)?TEXT(" W"):TEXT(" m");
        const auto ValueText=FString(Text)+(Editor.replaceDigits?TEXT(""):TEXT("|"))+Suffix;
        // Keep the text clear of the pointer that opened the field.
        Typeface(Area.x+15,Area.mid()-11,ValueText,21,Tint,Area.w*.5f-25,false,1);
    }
    else
    {
        Counter(Area,Value,Enabled && Editor.number<0);
        const auto Centre=hp::input(I);
        if(Enabled && Editor.number<0 && (I!=3 || Rooms) && Centre.hit(HotX,HotY))
            Line(Centre.x+16,Area.y+Area.h-6,Centre.x+Centre.w-16,Area.y+Area.h-6,1.5f,Mint);
    }
};
if(Rooms && !HasItem)
{
    Readout(0,TEXT("Innenbreite   ·   6,00 – 18,00 m"),Num(Plan.roomWidth*.01,2)+TEXT(" m"));
    Readout(1,TEXT("Innentiefe   ·   5,50 – 24,00 m"),Num(Plan.roomDepth*.01,2)+TEXT(" m"));
    const bool LinkedRooms=B.roomsFollowHouse();
    Label(1134,361,LinkedRooms?TEXT("Maße folgen dem Haus"):
        solar::twoStoreys(B)?TEXT("Eigene Maße für beide Etagen"):TEXT("Eigene Innenmaße"),16,Mint,252);
    if(Editor.number>=0)
    {
        const int Measure=Editor.exactValue(true);
        const bool Fits=Plan.allowed(Editor.number==0?Measure:Plan.roomWidth,Editor.number==1?Measure:Plan.roomDepth);
        const auto Help=!Editor.numberError?TEXT("Meter, bis zu zwei Nachkommastellen"):
            Measure<0?TEXT("Ungültige Eingabe"):!Fits?TEXT("Maß außerhalb des Bereichs"):TEXT("Zu eng für Durchgänge und Möbel");
        Label(1134,414,Help,16,Editor.numberError?Warn:Soft,252);
        if(Editor.numberError) Label(1134,439,TEXT("Der Grundriss bleibt unverändert."),16,Soft,252);
        Button(hp::turn,TEXT("Übernehmen"),true);
        Button(hp::remove,TEXT("Abbrechen"));
        Label(1134,588,TEXT("Eingabe übernehmen mit Enter"),16,Soft,252);
        Label(1134,612,TEXT("Mit Esc verwerfen"),16,Soft,252);
    }
    else
    {
        const int ShellWidth=Plan.shellWidth(B),ShellDepth=Plan.shellDepth(B);
        Button(hp::matchShell,TEXT("Hausmaße übernehmen"),LinkedRooms,LinkedRooms);
        Button(hp::standardSize,TEXT("Standardmaß"),false,
               Plan.roomWidth==Plan.standardWidth && Plan.roomDepth==Plan.standardDepth);
        Label(1134,524,FString(TEXT("Vom Haus   "))+Num(ShellWidth*.01,2)+TEXT(" × ")+Num(ShellDepth*.01,2)+
            TEXT(" m"),16,Plan.allowed(ShellWidth,ShellDepth)?Soft:Warn,252);
        Label(1134,547,TEXT("Außenwand je 30 cm"),16,Soft,252);
        Button(hp::outletHouse,Plan.acFloor==solar::Face::Auto?TEXT("AC-Anschluss setzen"):
            Plan.acFloor==solar::Face::EG?TEXT("AC-Anschluss   ·   EG"):TEXT("AC-Anschluss   ·   OG"),
            Plan.acFloor!=solar::Face::Auto,Editor.drawing);
        Label(1134,639,TEXT("Möbel passen sich den Maßen an."),16,Soft,252);
        Label(1134,678,TEXT("Zahl anklicken und direkt eingeben"),16,Soft,252);
    }
}
else if(HasItem)
{
    const auto& W=Rooms && !Moving?Plan.walls[Id]:Editor.wall;
    const auto& A=!Rooms && !Moving?Plan.apps[Id]:Editor.app;
    if(Rooms) Readout(0,TEXT("Länge"),Num(W.length*.01,2)+TEXT(" m"));
    else if(A.furniture())
        Readout(0,TEXT("Breite × Tiefe"),FString::Printf(TEXT("%.0f × %.0f cm"),2.*A.dy(),2.*A.dx()),false);
    else Readout(0,TEXT("Leistung"),FString::Printf(TEXT("%d W"),A.watts));
    Readout(1,TEXT("Mitte ab Vorderwand"),Num(((Rooms?W.x:A.x)-solar::apartment::front)*.01,2)+TEXT(" m"));
    Readout(2,TEXT("Mitte ab linker Wand"),Num(((Rooms?W.y:A.y)+Plan.half())*.01,2)+TEXT(" m"));
    if(Rooms)
        Readout(3,W.alongX?TEXT("Türmitte von unten"):TEXT("Türmitte von links"),
            W.door>0.?Num(W.door*.01,2)+TEXT(" m"):FString(TEXT("Keine Tür")),W.door>0.);
    else if(A.furniture())
        Readout(3,TEXT("Drehung"),FString::Printf(TEXT("%d°"),A.turn*90),!Moving);
    else
    {
        const auto Schedule=FString::Printf(TEXT("%02d:%02d – %02d:%02d"),A.start,A.startMinute,A.end,A.endMinute);
        Readout(3,TEXT("Betrieb"),A.mode<0?FString(TEXT("Aus")):A.mode>0?FString(TEXT("Ein")):
            A.from()==A.until()?FString(TEXT("Ganztägig")):Schedule);
    }
    if(Editor.number>=0)
    {
        const auto Help=Editor.wattsField(Rooms)?TEXT("Ganze Watt von 1 bis 22.000"):
            Editor.number==3?TEXT("Abstand zum Ende mind. 0,60 m"):TEXT("Meter, bis zu zwei Nachkommastellen");
        const auto Error=Editor.exactValue(Rooms)<0?TEXT("Ungültige Eingabe"):TEXT("Maß oder Position nicht möglich");
        Label(1134,493,Editor.numberError?Error:Help,16,Editor.numberError?Warn:Mint,252);
        Button(hp::turn,TEXT("Übernehmen"),true);
        Button(hp::remove,TEXT("Abbrechen"));
        Label(1134,588,TEXT("Eingabe übernehmen mit Enter"),16,Soft,252);
        Label(1134,612,TEXT("Mit Esc verwerfen"),16,Soft,252);
    }
    else
    {
        const bool Fixed=!Rooms && Id>=0 && Id<solar::roomDefaults;
        const auto Info=Rooms?W.length<120.?TEXT("Für Tür mindestens 1,20 m"):TEXT("Wandstärke 14 cm"):
            Fixed?TEXT("Grundgerät bleibt im Haus"):A.furniture()?TEXT("Ohne Strombedarf"):TEXT("Verbrauch zählt ab dem Start");
        Label(1134,493,Info,16,Invalid?Warn:Soft,252);
        Button(hp::turn,TEXT("Drehen"),false,Moving);
        Button(hp::remove,TEXT("Entfernen"),false,Moving || Fixed);
        if(Rooms) Button(hp::transfer,W.door>0.?TEXT("Tür entfernen"):TEXT("Tür einsetzen"),W.door>0.,Moving || W.length<120.);
        else Button(hp::transfer,Storey?TEXT("Ins Erdgeschoss"):TEXT("Ins Obergeschoss"),false,Moving || !solar::twoStoreys(B));
        if(!Moving) Label(1134,678,TEXT("Zahl anklicken und direkt eingeben"),16,Soft,252);
    }
}
else
{
    Label(1134,239,TEXT("Objekt bearbeiten"),20,Snow,250);
    Label(1134,274,TEXT("Möbel oder Gerät anklicken."),16.7f,Soft,250);
    Label(1134,299,TEXT("Ziehen zum Verschieben."),16.7f,Soft,250);
    Label(1134,360,TEXT("Neu einrichten"),19,Snow,250);
    Label(1134,393,TEXT("Links aus dem Katalog"),16.7f,Soft,250);
    Label(1134,417,TEXT("auf eine freie Fläche ziehen."),16.7f,Soft,250);
    Label(1134,460,TEXT("Ein Klick platziert das Objekt"),16.7f,Soft,250);
    Label(1134,484,TEXT("automatisch."),16.7f,Soft,250);
}
if(!Rooms && Editor.number<0) Button(hp::snapApps,Editor.snap?TEXT("Einrasten   10 cm"):TEXT("Einrasten   aus"),Editor.snap);
