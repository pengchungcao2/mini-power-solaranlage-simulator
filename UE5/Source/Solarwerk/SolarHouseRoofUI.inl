// Included in ASolarHUD::Menu. The plot is drawn to scale in surface
// coordinates. Solid details and reserved areas have different symbols.
const solar::HouseMap Drawing(B,Design.face);
const auto Shell=B.house();
const auto Bounds=Drawing.area;
const bool Selected=Design.selected>=0;
const bool RoofObject=Design.roofObject(B);
const bool RoofInput=RoofObject && Editor.number>=0;
const TCHAR* SurfaceName=Design.face==B.workFace()?Sites[int(B.site)]:Surfaces[int(Design.face)];
Input(homeWidth,12,TEXT("Hausbreite"),Num(Shell.halfWidth*.02,2)+TEXT(" m"));
Input(homeDepth,13,TEXT("Haustiefe"),Num((Shell.back-Shell.front)*.01,2)+TEXT(" m"));
Input(homeHeight,3,TEXT("Traufhöhe"),Num(Shell.edgeZ*.01,2)+TEXT(" m"));
Input(homeHeading,4,TEXT("Ausrichtung"),FString::Printf(TEXT("%d°"),B.headingDeg));
Input(homeFace,-1,TEXT("Fläche wechseln   ·   V"),SurfaceName);
Pick(homeChimney,TEXT("+ Schornstein"),false,!Design.roofFace());
Pick(homeWindow,TEXT("+ Dachfenster"),false,!Design.roofFace());
Pick(homeZone,Design.drawing?TEXT("Rechteck auf dem Plan ziehen"):TEXT("+ Sperrfläche zeichnen"),Design.drawing,false);
Pick(homePick,RoofInput?TEXT("Übernehmen"):TEXT("Nächstes   ·   Tab"),RoofInput,!B.items && !B.zones);
Pick(homeRemove,RoofInput?TEXT("Abbrechen"):TEXT("Entfernen   ·   Entf"),false,!Selected);
const auto Chosen=Design.dragging && Design.drawing?Design.preview():Design.rect(B,Design.selected);
if(RoofObject)
{
    const auto& Object=B.decor[Design.selected];
    const bool Stack=Object.item==solar::Item::Chimney;
    Label(76,553,TEXT("Breite"),16,Soft,190);
    Label(274,553,Stack?TEXT("Länge am Fuß"):TEXT("Länge am Dach"),16,Soft,190);
    for(int Axis=0;Axis<2;++Axis)
    {
        const auto Area=hp::roofSize(Axis);
        if(Editor.number==Axis)
        {
            TCHAR Text[12]{};
            for(int J=0;J<int(Editor.digits.size()) && J<9;++J) Text[J]=TCHAR(Editor.digits[J]);
            const auto Tint=Editor.numberError?Warn:Mint;
            Round(Area.x,Area.y,Area.w,Area.h,8,Tint);
            Round(Area.x+2,Area.y+2,Area.w-4,Area.h-4,6,Editor.replaceDigits?Teal:Panel);
            Typeface(Area.x+9,Area.mid()-11,FString(Text)+(Editor.replaceDigits?TEXT(" m"):TEXT("| m")),
                20,Tint,Area.w-18,false,1);
        }
        else
        {
            const int Cm=Axis?Object.roofLength():Object.roofWidth();
            Counter(Area,Num(Cm*.01,2)+TEXT(" m"),!RoofInput);
            if(!RoofInput && hp::roofEntry(Axis).hit(HotX,HotY))
                Line(Area.x+60,Area.y+Area.h-6,Area.x+Area.w-60,Area.y+Area.h-6,1.5f,Mint);
        }
    }
}
else if(Selected || (Design.dragging && Design.drawing))
{
    const TCHAR* Name=Design.drawing || Design.selected>=solar::capacity?
        TEXT("Sperrfläche"):Objects[int(B.decor[Design.selected].item)];
    Label(76,561,Name,19,Ready?Mint:Warn,185);
    Label(271,561,Num(Chosen.halfV*.02,2)+TEXT(" × ")+Num(Chosen.halfU*.02/Drawing.cosine,2)+TEXT(" m"),18,Snow,193);
    Label(76,592,TEXT("Ziehen oder mit Pfeiltasten verschieben"),17,Soft,388);
}
else
{
    Label(76,561,TEXT("Rote Flächen bleiben frei von Modulen."),17,Snow,388);
    Label(76,592,Design.roofFace()?TEXT("Dachfenster und Schornsteine werfen Schatten."):
        TEXT("Mit V wechselst du die bearbeitete Fläche."),16,Soft,388);
}
Box(510,106,896,614,Ink);
Typeface(538,129,SurfaceName,24,Snow,320,false,1);
Label(932,133,FString::Printf(TEXT("%s × %s m     ·     Raster 1 m"),
    *Num(Bounds.side*.02,2),*Num((Bounds.hi-Bounds.lo)*.01/Drawing.cosine,2)),18,Soft,333);
if(Design.face==solar::Face::Roof || Design.face==solar::Face::Rear || (Design.face==solar::Face::Ground && !B.fence()))
{
    const double Heading=B.headingDeg*solar::rad;
    const float DX=-float(std::sin(Heading)),DY=-float(std::cos(Heading));
    Line(1333-15*DX,142-15*DY,1333+15*DX,142+15*DY,2.f,Mint);
    for(float S:{-1.f,1.f})
        Line(1333+15*DX,142+15*DY,1333+6*DX+S*5*DY,142+6*DY-S*5*DX,2.f,Mint);
    Label(1360,132,TEXT("N"),16,Mint,25);
}
const float L=Drawing.x(-Bounds.side),R=Drawing.x(Bounds.side),T=Drawing.y(Bounds.hi),Bottom=Drawing.y(Bounds.lo);
Box(L-2,T-2,R-L+4,Bottom-T+4,Edge);
Box(L,T,R-L,Bottom-T,Panel);
for(double U=Bounds.lo+100.*Drawing.cosine;U<Bounds.hi;U+=100.*Drawing.cosine)
    Line(L,Drawing.y(U),R,Drawing.y(U),1.f,Edge);
for(double V=-Bounds.side+100.;V<Bounds.side;V+=100.)
    Line(Drawing.x(V),T,Drawing.x(V),Bottom,1.f,Edge);
auto DrawObject=[&](solar::NoPanelZone Area,int Id)
{
    if(Area.at.face!=Design.face) return;
    const float X=Drawing.x(Area.at.v-Area.halfV),Y=Drawing.y(Area.at.u+Area.halfU);
    const float W=Drawing.x(Area.at.v+Area.halfV)-X,H=Drawing.y(Area.at.u-Area.halfU)-Y;
    if(W<1.f || H<1.f) return;
    const bool Reserved=Id>=solar::capacity;
    const bool Window=!Reserved && B.decor[Id].item==solar::Item::Skylight;
    const bool Focus=Id==Design.selected || Id>=solar::capacity+solar::maxZones;
    const auto Tone=Reserved?rgb(0xff805f):Window?rgb(0x83cee8):Gold;
    const bool Invalid=!Reserved && !B.itemOK(Id,true);
    const auto Stroke=Invalid?Warn:Focus?Snow:Tone;
    const float Pen=Focus?3.f:1.6f;
    Box(X,Y,W,H,Reserved?rgb(0xc64739,.49f):Window?rgb(0x286783):rgb(0xa67234));
    if(Reserved)
    {
        for(float A=10.f;A<W+H;A+=14.f)
            Line(X+FMath::Max(0.f,A-H),Y+FMath::Min(A,H),X+FMath::Min(A,W),Y+FMath::Max(0.f,A-W),1.2f,Tone);
    }
    else if(Window)
    {
        Line(X+W*.5f,Y,X+W*.5f,Y+H,2.f,Tone);
        Line(X,Y+H*.5f,X+W,Y+H*.5f,2.f,Tone);
    }
    else Box(X+W*.23f,Y+H*.23f,W*.54f,H*.54f,Ink);
    if(Invalid)
    {
        Line(X,Y,X+W,Y+H,3.f,Warn);
        Line(X,Y+H,X+W,Y,3.f,Warn);
    }
    Line(X,Y,X+W,Y,Pen,Stroke); Line(X,Y+H,X+W,Y+H,Pen,Stroke);
    Line(X,Y,X,Y+H,Pen,Stroke); Line(X+W,Y,X+W,Y+H,Pen,Stroke);
};
for(int I=0;I<B.zones;++I) DrawObject(B.zone[I],solar::capacity+I);
for(int I=0;I<B.items;++I) DrawObject(Design.rect(B,I),I);
if(Design.drawing && Design.dragging) DrawObject(Design.preview(),solar::capacity+solar::maxZones);
// Eight handles on the selection: corners and edge centres. The one under
// the pointer, or the one being pulled, is filled.
if(Selected && !Design.drawing && Chosen.at.face==Design.face)
{
    const float Reach=solar::roofHandleReach(Chosen,Drawing);
    const int Hot=Design.handle>=0?Design.handle:Design.dragging?-1:solar::roofHandle(Design,B,Drawing,HotX,HotY);
    for(int K=0;K<8;++K)
    {
        const auto At=solar::HouseEditor::handleAt(Chosen,K);
        const float HX=Drawing.x(At.v),HY=Drawing.y(At.u);
        const float Half=K==Hot?Reach*.78f:Reach*.56f;
        Box(HX-Half-1.5f,HY-Half-1.5f,2*Half+3,2*Half+3,Snow);
        Box(HX-Half,HY-Half,2*Half,2*Half,K==Hot?Gold:rgb(0xffffff));
    }
}
const bool BadInput=RoofInput && Editor.numberError;
Label(538,659,BadInput?(!solar::Decor::validRoofSide(Editor.exactValue(true))?
        TEXT("0,30 bis 5,00 m eingeben. Bis zu zwei Nachkommastellen."):
        TEXT("Zu wenig Platz am Dachrand oder neben einem anderen Dachobjekt.")):
    RoofInput?TEXT("Maß in Metern   ·   Enter übernimmt   ·   Esc bricht ab"):
    !Ready?TEXT("Markierte Bauteile verschieben. Sie dürfen sich nicht überlappen."):
    Design.drawing?TEXT("Linke Maustaste gedrückt halten und ein Rechteck ziehen."):
    RoofObject?TEXT("Maß anklicken und eingeben   ·   Pfeile für 10 cm, mit Umschalt für 1 cm"):
    TEXT("Objekt anklicken und ziehen   ·   Umschalt + Pfeiltasten für 1 cm"),18,Ready && !BadInput?Mint:Warn,825);
if(Selected && !Design.drawing && Chosen.at.face==Design.face)
{
    // Where it sits, measured like the web planner: from the left and from
    // the upper edge of the surface to the object, along the slope.
    const double FromLeft=Chosen.at.v-Chosen.halfV+Bounds.side;
    const double FromTop=(Bounds.hi-Chosen.at.u-Chosen.halfU)/Drawing.cosine;
    const TCHAR* Sides[]={TEXT("Von links"),TEXT("Von oben")};
    for(int Axis=0;Axis<2;++Axis)
    {
        const auto Area=hp::roofPlace(Axis);
        Label(Area.x-90,Area.mid()-9,Sides[Axis],16,Soft,84);
        Counter(Area,Num((Axis?FromTop:FromLeft)*.01,2)+TEXT(" m"),!RoofInput);
    }
    Label(1054,hp::roofPlace(0).mid()-9,TEXT("Ecken und Kanten ziehen: Größe in 5-cm-Schritten"),16,Soft,336);
}
else Label(538,685,FString::Printf(TEXT("%d Dachobjekte   ·   %d von %d Sperrflächen"),B.items,B.zones,solar::maxZones),16,Soft,812);
