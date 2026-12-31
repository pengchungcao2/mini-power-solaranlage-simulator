// Inside ASolarHUD::TestBench display. Both the arrows and this grid use the
// same eligible trial IDs; marking a slot does not change A/B/C until Apply.
const auto& Picker=PlayerView.LabPicker;
const auto& List=Picker.list;
auto NameOf=[&](int Id)->FString
{
    if(!Id) return DeviceName(Test.originalSetup());
    const int UnitId=Test.option(Id);
    if(UnitId>=solar::deviceCount) return UTF8_TO_TCHAR(solar::labModels[UnitId-solar::deviceCount].name);
    if(Test.mapOption(Id)>=0)
        return FString::Printf(TEXT("Huawei SUN2000-%dK-MAP0"),solar::mapSeries::model[Test.mapOption(Id)].kw);
    return Units[UnitId];
};
auto Family=[](int Group)
{
    return Group==1?TEXT("Weitere Marken"):Group==2?TEXT("Ruhmeshalle"):TEXT("Shop");
};
auto Capacity=[&](int Id)
{
    const int Code=Test.option(Id);
    const double Wh=Id==0?Test.originalSetup().storage():
        Code<solar::deviceCount?solar::batteryWh[Code]:solar::labModels[Code-solar::deviceCount].wh;
    return Wh>0.?Num(.001*Wh,2)+TEXT(" kWh"):Local(TEXT("Ohne Speicher"));
};
Round(24,22,663,699,16,Ink);
Round(697,22,719,699,16,Ink);
Typeface(49,39,Local(TEXT("Meine Auswahl"))+FString::Printf(TEXT("  ·  %d"),List.size),30,Snow,372,false,1);
if(Picker.leftPages()>1)
{
    Button(chosenBack,TEXT("‹")); Button(chosenNext,TEXT("›"));
    Label(547,45,FString::Printf(TEXT("%d / %d"),Picker.leftPage+1,Picker.leftPages()),19,Soft,114,true);
}
Label(49,88,TEXT("Platz wählen und rechts ein Modell einsetzen."),19,Soft,602);
for(int I=Picker.firstRow();I<Picker.endRow();++I)
{
    const auto R=chosenModel(I-Picker.firstRow());
    const int Id=List.items[I];
    const bool Active=Picker.slot==I;
    Round(R.x,R.y,R.w,R.h,8,Active?Teal:Sub);
    Hover(R.x,R.y,R.w,R.h,8);
    if(Active) Round(R.x,R.y,5,R.h,2,Mint);
    Typeface(R.x+27,R.mid()-10,FString::FromInt(I+1),19,Active?Mint:Soft,32,true,1);
    Typeface(R.x+54,R.mid()-10,NameOf(Id),19,Active?Mint:Snow,405,false,Active?1:0);
    Typeface(R.x+534,R.mid()-9,Id==0?Local(TEXT("Original")):Capacity(Id),17,Soft,143,true,0);
}
Typeface(719,39,TEXT("Modell tauschen"),30,Snow,468,false,1);
for(int G=0;G<3;++G)
{
    const auto R=swapGroup(G);
    Round(R.x,R.y,R.w,R.h,8,Picker.filter==G?Teal:Sub);
    Hover(R.x,R.y,R.w,R.h,8);
    Typeface(R.center(),R.mid()-10,Family(G),19,Picker.filter==G?Mint:Snow,R.w-14,true,1);
}
const auto Available=Picker.available(Test);
const int Count=int(Available.size());
const int Pages=solar::ComparisonEditor::pages(Count);
if(!Test.unlocked(Picker.filter))
{
    Typeface(1049,296,TEXT("Noch gesperrt"),24,Snow,599,true,1);
    Label(1049,350,TEXT("Im Shop mit Münzen freischalten."),20,Soft,635,true);
}
else if(!Count)
{
    Typeface(1049,302,TEXT("Keine weiteren passenden Modelle"),22,Soft,646,true,1);
    Label(1049,350,TEXT("Die Modulauswahl bestimmt, welche Geräte passen."),18,Soft,646,true);
}
for(int J=0;J<solar::ComparisonEditor::pageSize;++J)
{
    const int Index=Picker.page*solar::ComparisonEditor::pageSize+J;
    if(Index>=Count) break;
    const int Id=Available[Index];
    const auto R=swapModel(J);
    Round(R.x,R.y,R.w,R.h,8,Sub);
    Hover(R.x,R.y,R.w,R.h,8);
    Typeface(R.x+17,R.y+6,NameOf(Id),20,Snow,570,false,1);
    FString Detail=Capacity(Id);
    if(Id==0) Detail=Local(TEXT("Original"))+TEXT("   ·   ")+Detail;
    const int Code=Test.option(Id);
    if(Code>=solar::deviceCount)
    {
        const auto& M=solar::labModels[Code-solar::deviceCount];
        Detail+=FString::Printf(TEXT("   ·   %d W"),M.ac);
        const int Offer=solar::shopstatus::trialPrice(M.key);
        if(Offer>0) Detail+=TEXT("   ·   ")+Euros(Offer);
        if(solar::shopstatus::trial(M.key).status==solar::shopstatus::Status::SoldOut)
            Detail+=TEXT("   ·   ")+Local(TEXT("Ausverkauft"));
    }
    Typeface(R.x+17,R.y+31,Detail,17,Soft,568,false,0);
    Typeface(R.x+R.w-32,R.mid()-13,TEXT("+"),25,Mint,35,true,1);
}
if(Pages>1)
{
    Button(swapBack,TEXT("‹")); Button(swapNext,TEXT("›"));
    Label(1049,678,FString::Printf(TEXT("%d / %d"),Picker.page+1,Pages),19,Soft,173,true);
}
Button(swapReset,TEXT("Standard"));
Typeface(578,752,NameOf(List.items[Picker.slot]),19,Mint,510,true,1);
Button(swapCancel,TEXT("Abbrechen"));
Button(swapApply,Local(TEXT("Übernehmen"))+FString::Printf(TEXT("   ·   %c"),'A'+Picker.column),false,true);
