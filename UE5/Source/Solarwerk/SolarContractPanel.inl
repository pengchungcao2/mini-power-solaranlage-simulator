// The same sheet is opened from Settings or directly from a recommendation.
if(ContractOpen)
{
    namespace Layout=solarcontractui;
    const auto& Tariff=solar::contract::editor;
    const auto Context=Layout::context;
    Label(Context.x,Context.y,TEXT("Nur für den Vergleich der Empfehlungen in dieser Sitzung."),23,Soft,Context.w);
    const TCHAR* Fields[]={TEXT("Arbeitspreis"),TEXT("Grundpreis"),TEXT("Einspeisevergütung")};
    bool Invalid=false;
    for(int I=0;I<3;++I)
    {
        const auto Caption=Layout::caption(I),Cell=Layout::field(I);
        const bool Active=I==Tariff.focus;
        const auto& Digits=Tariff.fields[I];
        const bool Bad=solar::contract::parse(I,Digits)<0;
        Invalid|=Bad;
        Label(Caption.x,Caption.y,Fields[I],22,Active?Mint:Snow,Caption.w);
        Round(Cell.x-2,Cell.y-2,Cell.w+4,Cell.h+4,18,Bad?Warn:Active?Gold:Edge);
        Round(Cell.x,Cell.y,Cell.w,Cell.h,16,Active && Tariff.replace?Teal:Panel);
        Hover(Cell.x,Cell.y,Cell.w,Cell.h,16);
        FString Amount(UTF8_TO_TCHAR(Digits.c_str()));
        if(DisplayLanguage==solartext::index("en")) Amount.ReplaceInline(TEXT(","),TEXT("."));
        DrawFace(Cell.x+20,Cell.mid()-15,Amount,30,Bad?Warn:Snow,Cell.w-175,false,1);
        Label(Cell.x+Cell.w-78,Cell.mid()-11,I==1?TEXT("€/Jahr"):TEXT("ct/kWh"),22,Soft,132,true);
    }
    for(int I=0;I<12;++I)
    {
        const FString KeyText=I==9?FString(DisplayLanguage==solartext::index("en")?TEXT("."):TEXT(",")):
            I==11?FString(TEXT("Löschen")):FString::FromInt(I==10?0:I+1);
        Option(Layout::keypad(I),KeyText,false);
    }
    const auto Hint=Layout::hint;
    Label(Hint.x,Hint.y,Invalid?TEXT("Bitte Betrag und Nachkommastellen prüfen."):
        TEXT("Feld wählen und Betrag eingeben. Mit Tab zum nächsten Feld."),20,Invalid?Warn:Soft,Hint.w);
    Option(reset,TEXT("Standardwerte"),false);
    Option(Layout::cancel,TEXT("Abbrechen"),false);
    Chip(done.x,done.y,done.w,done.h,TEXT("Übernehmen"),true,false);
    return;
}
