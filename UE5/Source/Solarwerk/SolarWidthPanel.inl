using WidthLayout=solarwidth::Layout<solarfront::Rect>;
const auto& WidthForm=solarwidth::form;
const auto WidthRow=WidthForm.row();
auto Metres=[](int Mm){ return FString::Printf(TEXT("%d,%03d m"),Mm/1000,Mm%1000); };
auto WidthButton=[&](solarfront::Rect Area,const FString& Title,bool Selected=false)
{
    Chip(Area.x,Area.y,Area.w,Area.h,Title,false,Selected);
};
Box(0,0,1440,810,Panel);
WidthButton(WidthLayout::back,TEXT("Zurück"));
DrawFace(278,37,Local(TEXT("Platz prüfen")),32,Snow,1080,false,3);
Round(44,118,588,628,22,Ink);
Round(650,118,746,628,22,Ink);
Label(70,143,TEXT("Beispiel"),18,Soft,520);
for(int I=0;I<2;++I)
{
    const auto& Sample=solarwidth::examples[I];
    WidthButton(WidthLayout::sample(I),FString::FromInt(Sample.panels)+TEXT(" × ")+Metres(Sample.span)+
        TEXT("  ·  ")+Metres(Sample.available),Sample==WidthRow);
}
const TCHAR* WidthCaptions[]={TEXT("Lichte Breite"),TEXT("Anzahl Module"),TEXT("Modulbreite"),TEXT("Abstand")};
for(int I=0;I<4;++I)
{
    const auto Area=WidthLayout::input(I);
    const bool Chosen=WidthForm.focus==I;
    Label(70,Area.y-31,WidthCaptions[I],19,Chosen?Mint:Soft,434);
    if(I!=1) Label(564,Area.y-29,TEXT("± 1 mm"),16,Soft,82,true);
    WidthButton(WidthLayout::step(I,-1),TEXT("−"));
    WidthButton(WidthLayout::step(I,1),TEXT("+"));
    Round(Area.x,Area.y,Area.w,Area.h,12,Chosen?Teal:Sub);
    Hover(Area.x,Area.y,Area.w,Area.h,12);
    if(Chosen) Box(Area.x+12,Area.y+Area.h-3,Area.w-24,3,Mint);
    FString Value=UTF8_TO_TCHAR(WidthForm.field[I].c_str());
    if(Chosen && !WidthForm.replace) Value+=TEXT("|");
    if(I!=1) Value+=TEXT(" m");
    Typeface(Area.center(),Area.mid()-12,Value,24,Chosen?Mint:Snow,Area.w-18,true,1);
}
Label(682,151,TEXT("Eine Reihe im Querformat ohne Randabstand."),22,Snow,680);
Box(682,204,682,1,Edge);
if(!WidthRow.valid())
{
    Label(682,245,TEXT("Eingabe prüfen"),23,Snow,676);
    Label(682,293,TEXT("Längen in Metern mit höchstens drei Nachkommastellen eingeben."),18,Soft,676);
}
else
{
    const int Required=WidthRow.minimum(),Available=WidthRow.available,Delta=WidthRow.spare();
    Label(682,235,TEXT("Geometrische Mindestbreite"),19,Soft,680);
    DrawFace(682,269,Metres(Required),38,Snow,680,false,3);
    const FString Formula=FString::FromInt(WidthRow.panels)+TEXT(" × ")+Metres(WidthRow.span)+
        TEXT("  +  ")+FString::FromInt(WidthRow.panels-1)+TEXT(" × ")+Metres(WidthRow.gap);
    Label(682,326,Formula,20,Soft,678);
    // Both lengths share one scale. Draw every gap at its real width.
    const float Scale=680.f/float(std::max(Required,Available));
    const float End=682.f+Scale*Available;
    for(int I=0;I<WidthRow.panels;++I)
        Box(682.f+Scale*(I*(WidthRow.span+WidthRow.gap)),390,Scale*WidthRow.span,68,Mint);
    Box(682,488,Scale*Available,3,Snow);
    Box(682,478,2,22,Snow);
    Box(End-1,478,2,22,Snow);
    if(Delta!=0) Box(End-1,371,2,105,Snow);
    Label(682,520,TEXT("Lichte Breite"),19,Soft,395);
    Label(1225,517,Metres(Available),23,Snow,274,true);
    Box(682,582,682,1,Edge);
    Label(682,615,Delta<0?TEXT("Fehlend"):TEXT("Verbleibend"),20,Soft,660);
    DrawFace(682,652,Metres(std::abs(Delta)),38,Delta<0?Snow:Mint,350,false,3);
    Label(1195,662,FString::FromInt(std::abs(Delta))+TEXT(" mm"),22,Soft,320,true);
}
Label(46,769,TEXT("Für die Montage im Spiel gelten eigene Flächengrenzen."),18,Soft,1348);
