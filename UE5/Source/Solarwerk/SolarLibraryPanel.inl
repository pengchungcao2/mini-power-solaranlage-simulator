// Included in ASolarHUD::Home. Work on the draft only until Save succeeds.
namespace LibUI=solarlibrary;
using LibraryModels=solar::Selection;
const auto& LibDraft=P.LibraryDraft;
const LibUI::View LibPage(P.LibraryCursor,LibDraft);
const int LibCount=int(LibDraft.keys.size());
const bool LibLocked=LibPage.group!=LibUI::selectedGroup && !LibraryModels::unlocked(LibPage.id(LibPage.cursor),P.Profile);
const auto LibName=[&](int Id)->FString
{
    const int TrialId=LibraryModels::lab(Id);
    if(TrialId>=0) return UTF8_TO_TCHAR(solar::labModels[TrialId].name);
    if(LibraryModels::pack(Id)>=0) return UTF8_TO_TCHAR(solar::storagePacks[LibraryModels::pack(Id)].name);
    if(LibraryModels::dock(Id)>=0) return UTF8_TO_TCHAR(solar::interconnects[LibraryModels::dock(Id)].name);
    const int SeriesId=LibraryModels::map(Id);
    if(SeriesId>=0) return FString::Printf(TEXT("Huawei SUN2000-%dK-MAP0"),solar::mapSeries::model[SeriesId].kw);
    const int DeviceId=LibraryModels::unit(Id);
    return DeviceId>=0?Local(solarui::Units[DeviceId]):FString();
};
if(solarlibrary::studio::active(P))
{
    const auto& BackButton=LibUI::studioBack;
    const auto& ModelTitle=LibUI::studioTitle;
    const auto& Toolbar=LibUI::studioBar;
    const auto& ResetButton=LibUI::studioReset;
    Chip(BackButton.x,BackButton.y,BackButton.w,BackButton.h,Local(TEXT("Zurück"))+TEXT("  ·  Esc"));
    Round(ModelTitle.x,ModelTitle.y,ModelTitle.w,ModelTitle.h,16,Ink);
    DrawFace(ModelTitle.center(),ModelTitle.mid()-15,LibName(solarlibrary::studio::id(P)),26,Snow,ModelTitle.w-44,true,1);
    const auto& SpecButton=LibUI::specToggle;
    const bool ShowSpecs=LibUI::studio::info(P);
    Chip(SpecButton.x,SpecButton.y,SpecButton.w,SpecButton.h,Local(TEXT("Details"))+TEXT("  ·  I"),false,ShowSpecs);
    if(ShowSpecs)
    {
        const auto& SpecPanel=LibUI::specCard;
        const auto& SpecRows=solar::libraryspecs::rows(LibUI::studio::id(P));
        const int SpecCount=int(SpecRows.size());
        const int SpecPages=LibUI::specPages(SpecCount);
        const int SpecPage=FMath::Clamp(LibUI::studio::page(P),0,SpecPages-1);
        const int SpecFirst=SpecPage*LibUI::rowsPerPage;
        const int SpecLast=FMath::Min(SpecFirst+LibUI::rowsPerPage,SpecCount);
        const float SpecHeight=LibUI::specHeight(SpecCount);
        const float SpecX=SpecPanel.x+24.f,SpecWidth=SpecPanel.w-48.f;
        Round(SpecPanel.x,SpecPanel.y+3,SpecPanel.w,SpecHeight,20,Edge);
        Round(SpecPanel.x,SpecPanel.y,SpecPanel.w,SpecHeight,20,Ink);
        Label(SpecX,SpecPanel.y+17,TEXT("Technische Daten"),25,Snow,SpecWidth);
        if(!SpecCount) Label(SpecX,SpecPanel.y+74,TEXT("Daten fehlen"),19,Soft,SpecWidth);
        for(int SpecIndex=SpecFirst;SpecIndex<SpecLast;++SpecIndex)
        {
            const auto& SpecRow=SpecRows[SpecIndex];
            const FString SpecLabel=Local(UTF8_TO_TCHAR(SpecRow.label));
            const FString RawReading=UTF8_TO_TCHAR(SpecRow.value.c_str());
            const FString Reading=SpecRow.localize?Local(RawReading):RawReading;
            const float SpecY=SpecPanel.y+LibUI::specHeading+(SpecIndex-SpecFirst)*LibUI::specLine;
            Box(SpecX,SpecY,SpecWidth,1,Edge);
            // A long product name gets a full line. Keep the estimate label
            // next to the reading, even in languages with wider captions.
            const FString Mark=SpecRow.meanBasis==2?Local(TEXT("Mittel der Marke")):
                SpecRow.meanBasis==3?Local(TEXT("Klassenmittel")):SpecRow.estimated?Local(TEXT("geschätzt")):FString();
            const float MarkW=SpecRow.estimated?FMath::Min(124.f,FaceWidth(Mark,15,0)+16.f):0.f;
            const float MarkGap=SpecRow.estimated?MarkW+10.f:0.f;
            const float ReadingW=FMath::Min(SpecWidth-MarkGap,FaceWidth(Reading,20,1)+2.f);
            const float NameRoom=SpecWidth-ReadingW-MarkGap-16.f;
            const bool Wrap=FaceWidth(SpecLabel,18,0)>NameRoom;
            const float ReadingY=SpecY+(Wrap?26.f:17.f);
            const float ReadingX=SpecX+SpecWidth-ReadingW;
            DrawFace(SpecX,SpecY+(Wrap?5.f:18.f),SpecLabel,Wrap?16.f:18.f,Soft,Wrap?SpecWidth:NameRoom,false,0);
            if(SpecRow.estimated)
            {
                Round(ReadingX-MarkGap,ReadingY-1,MarkW,23,8,Teal);
                DrawFace(ReadingX-MarkGap+MarkW*.5f,ReadingY+3,Mark,15,Mint,MarkW-10,true,0);
            }
            DrawFace(ReadingX,ReadingY,Reading,20,RawReading==TEXT("Daten fehlen")?Soft:Snow,ReadingW,false,1);
        }
        if(SpecPages>1)
        {
            for(const auto KeyBox:{LibUI::specPrevious,LibUI::specNext})
            {
                Round(KeyBox.x,KeyBox.y,KeyBox.w,KeyBox.h,14,Teal);
                Hover(KeyBox.x,KeyBox.y,KeyBox.w,KeyBox.h,14);
                Arrow(KeyBox.center(),KeyBox.mid(),10,Mint,KeyBox.x==LibUI::specPrevious.x);
            }
            DrawFace(SpecPanel.center(),LibUI::specPrevious.mid()-10,
                FString::Printf(TEXT("%d / %d"),SpecPage+1,SpecPages),20,Snow,180,true,1);
        }
    }
    Round(Toolbar.x,Toolbar.y,Toolbar.w,Toolbar.h,20,Ink);
    auto StudioPair=[&](LibUI::Rect Minus,LibUI::Rect Plus,const TCHAR* Caption)
    {
        for(const auto KeyBox:{Minus,Plus})
        {
            Round(KeyBox.x,KeyBox.y,KeyBox.w,KeyBox.h,15,Teal);
            Hover(KeyBox.x,KeyBox.y,KeyBox.w,KeyBox.h,15);
            Arrow(KeyBox.center(),KeyBox.mid(),10,Mint,KeyBox.x==Minus.x);
        }
        Label((Minus.center()+Plus.center())*.5f,Minus.mid()-12,Caption,21,Snow,Plus.x-Minus.x-Minus.w-12,true);
    };
    StudioPair(LibUI::turnLeft,LibUI::turnRight,TEXT("Drehen"));
    StudioPair(LibUI::lightLeft,LibUI::lightRight,TEXT("Beleuchtung"));
    Chip(ResetButton.x,ResetButton.y,ResetButton.w,ResetButton.h,Local(TEXT("Zurücksetzen"))+TEXT("  ·  R"));
    Label(Toolbar.center(),Toolbar.y+76,TEXT("Drehen mit gedrückter linker Maustaste oder Pfeiltasten · Mausrad zoomt · A/D bewegt das Licht"),17,Soft,Toolbar.w-36,true);
    return;
}
const auto LibStorage=[](int Id)
{
    const int TrialId=LibraryModels::lab(Id),DeviceId=LibraryModels::unit(Id);
    if(LibraryModels::pack(Id)>=0) return solar::storagePacks[LibraryModels::pack(Id)].wh;
    return TrialId>=0?solar::labModels[TrialId].wh:DeviceId>=0?solar::batteryWh[DeviceId]:0;
};
const auto LibSymbol=[&](float CX,float CY,int Id,const FLinearColor& Tint)
{
    const int DeviceId=LibraryModels::unit(Id);
    if(LibStorage(Id)>0)
    {
        Round(CX-16,CY-17,32,34,5,Tint);
        Round(CX-13,CY-14,26,12,3,Ink);
        Round(CX-13,CY+1,26,13,3,Ink);
        Round(CX-6,CY-10,12,4,2,Tint);
        Line(CX-8,CY+7,CX+8,CY+7,2,Tint);
    }
    else if(LibraryModels::map(Id)>=0 || (DeviceId>=8 && DeviceId<=11) || DeviceId==20)
    {
        Round(CX-15,CY-16,30,30,6,Tint);
        Round(CX-12,CY-13,24,24,4,Ink);
        Round(CX-9,CY-2,18,6,3,Tint);
        for(int Pin=-1;Pin<=1;++Pin) Box(CX+Pin*8-2,CY+14,4,4,Tint);
    }
    else
    {
        Round(CX-19,CY-12,38,24,4,Tint);
        Round(CX-16,CY-9,32,18,3,Ink);
        for(int Rib=-1;Rib<=1;++Rib) Box(CX+Rib*6-1,CY-6,2,12,Tint);
        for(float Side:{-1.f,1.f}) for(float Pin:{-5.f,5.f}) Box(CX+Side*21-2,CY+Pin-2,4,4,Tint);
    }
};
Box(-LeftMargin/Unit,-TopMargin/Unit,1440+2*LeftMargin/Unit,810+2*TopMargin/Unit,Panel);
Typeface(34,24,TEXT("Geräteauswahl"),35,Snow,406,false,3);
Label(451,34,TEXT("Bild anklicken zum Auswählen oder Abwählen. Lupe oder V für 3D und Daten."),19,Snow,713);
Chip(LibUI::defaults.x,LibUI::defaults.y,LibUI::defaults.w,LibUI::defaults.h,TEXT("Standardwerte"));
const FString LibGroups[]={Local(TEXT("Alle")),Local(TEXT("Shop")),Local(TEXT("Weitere Marken")),Local(TEXT("Ruhmeshalle")),
    Local(TEXT("Nachrüsten")),Local(TEXT("Meine Auswahl"))+FString::Printf(TEXT("  ·  %d"),LibCount)};
for(int LibGroup=0;LibGroup<=LibUI::selectedGroup;++LibGroup)
{
    const auto Cell=LibUI::tab(LibGroup);
    Chip(Cell.x,Cell.y,Cell.w,Cell.h,LibGroups[LibGroup],false,LibPage.group==LibGroup);
    if(LibPage.group==LibGroup) Round(Cell.x+16,Cell.y+Cell.h-4,Cell.w-32,4,2,Mint);
}
for(const auto Cell:{LibUI::previous,LibUI::next})
{
    Round(Cell.x,Cell.y,Cell.w,Cell.h,12,Ink);
    if(LibPage.pages>1) Hover(Cell.x,Cell.y,Cell.w,Cell.h,12);
    Arrow(Cell.center(),Cell.mid(),7,LibPage.pages>1?Mint:Soft,Cell.x==LibUI::previous.x);
}
DrawFace(1293,105,FString::Printf(TEXT("%d / %d"),LibPage.page+1,LibPage.pages),19,Snow,95,true,1);
if(LibraryPhotos.Num()!=LibraryModels::count()) LibraryPhotos.SetNum(LibraryModels::count());
if(LibPage.end==LibPage.begin)
    Label(720,383,TEXT("Öffne den Shop und wähle ein Gerät aus."),24,Soft,1000,true);
for(int LibCell=0;LibCell<LibUI::perPage && LibPage.offset+LibCell<LibPage.end;++LibCell)
{
    const int EntryId=LibPage.id(LibPage.offset+LibCell);
    const auto Cell=LibUI::card(LibCell);
    const bool Picked=LibDraft.has(EntryId),LibFocus=LibPage.offset+LibCell==LibPage.cursor;
    const bool LockedCard=!LibraryModels::unlocked(EntryId,P.Profile);
    const float Border=LibFocus?3.f:Picked?2.f:1.f;
    Round(Cell.x,Cell.y+3,Cell.w,Cell.h,17,Edge);
    Round(Cell.x,Cell.y,Cell.w,Cell.h,17,LibFocus?Mint:Picked?Gold:Sub);
    Round(Cell.x+Border,Cell.y+Border,Cell.w-2*Border,Cell.h-2*Border,16-Border,Ink);
    auto& Photo=LibraryPhotos[EntryId];
    if(!Photo)
    {
        const auto Token=LibraryModels::key(EntryId);
        const FString File=FString(UTF8_TO_TCHAR(Token.c_str()))+TEXT(".png");
        Photo=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Products")/File);
    }
    if(Photo)
        DrawTexture(Photo.Get(),LeftMargin+Unit*(Cell.center()-105),TopMargin+Unit*(Cell.y+9),
                    210*Unit,105*Unit,0,0,1,1);
    else LibSymbol(Cell.center(),Cell.y+63,EntryId,Soft);
    const int Wh=LibStorage(EntryId),SeriesId=LibraryModels::map(EntryId);
    FString Detail=SeriesId>=0?FString::Printf(TEXT("%d kW"),solar::mapSeries::model[SeriesId].kw):
        Wh>0?Num(Wh*.001,2)+TEXT(" kWh"):Local(TEXT("Ohne Speicher"));
    const int LibTrial=LibraryModels::lab(EntryId);
    if(LibTrial>=0)
    {
        const auto& Model=solar::labModels[LibTrial];
        if(EntryId>=LibraryModels::firstRetrofit && Model.coupling==1)
            Detail=Local(TEXT("AC-Speicher"))+TEXT("   ·   ")+Detail;
        else
            Detail+=TEXT("   ·   ")+Local(TEXT("Nur im Vergleich"));
    }
    else if(LibraryModels::pack(EntryId)>=0)
        Detail+=TEXT("   ·   ")+Local(solar::storagePacks[LibraryModels::pack(EntryId)].cents?TEXT("Zusatzakku"):TEXT("Preis offen"));
    else if(LibraryModels::dock(EntryId)>=0) Detail=Local(TEXT("Nachrüsten"));
    else if(LibraryModels::unit(EntryId)==17) Detail=Local(TEXT("Wechselrichter"))+TEXT("   ·   ")+Detail;
    if((LibTrial>=0 && solar::shopstatus::trial(solar::labModels[LibTrial].key).status==solar::shopstatus::Status::SoldOut) ||
       (LibraryModels::dock(EntryId)>=0 && solar::shopstatus::joins[LibraryModels::dock(EntryId)].status==solar::shopstatus::Status::SoldOut))
        Detail+=TEXT("   ·   ")+Local(TEXT("Ausverkauft"));
    DrawFace(Cell.center(),Cell.y+120,LibName(EntryId),19,Snow,Cell.w-24,true,1);
    DrawFace(Cell.center(),Cell.y+146,Detail,16,Picked?Mint:Soft,Cell.w-26,true,0);
    const float CX=Cell.x+Cell.w-28,CY=Cell.y+28;
    if(LockedCard)
    {
        Round(CX-8,CY-12,16,19,8,Soft);
        Round(CX-5,CY-9,10,14,5,Ink);
        Round(CX-11,CY-2,22,15,4,Soft);
        Round(CX-2,CY+2,4,7,2,Chalk);
    }
    else
    {
        Round(CX-13,CY-13,26,26,7,Picked?Mint:Soft);
        if(Picked)
        {
            Line(CX-7,CY,CX-2,CY+5,3,Chalk);
            Line(CX-2,CY+5,CX+7,CY-6,3,Chalk);
        }
        else Round(CX-11,CY-11,22,22,5,Chalk);
    }
    const auto LensButton=LibUI::inspect(LibCell);
    const float LensX=LensButton.center()-3,LensY=LensButton.mid()-3;
    Round(LensButton.x,LensButton.y,LensButton.w,LensButton.h,13,Teal);
    Round(LensX-9,LensY-9,18,18,9,Mint);
    Round(LensX-6,LensY-6,12,12,6,Teal);
    Line(LensX+6,LensY+6,LensX+13,LensY+13,3,Mint);
    if(LensButton.hit(HotX,HotY)) Hover(LensButton.x,LensButton.y,LensButton.w,LensButton.h,13);
    else Hover(Cell.x,Cell.y,Cell.w,Cell.h,16);
}
const TCHAR* LibNote=P.LibraryWriteFailed?TEXT("Speichern fehlgeschlagen. Deine Auswahl ist noch offen."):
    LibLocked?TEXT("Klicke auf ein Schloss, um die Gruppe mit Münzen freizuschalten."):
    !LibCount?TEXT("Keine Auswahl. Ohne Geräte gibt es keine Empfehlungen."):
    P.FirstGuide.saved.mode==solarintro::Mode::Guided && LibDraft.keys==P.Library.keys?
        TEXT("Speichere die Vorauswahl oder ändere sie für Empfehlungen und Vergleiche."):
    TEXT("Die Modulauswahl bestimmt, welche Geräte passen.");
Typeface(259,732,LibNote,18,P.LibraryWriteFailed?Warn:Mint,846,false,1);
Label(259,762,TEXT("Tab wechselt die Gruppe. Mit den Pfeiltasten wählen, mit der Leertaste umschalten."),16,Soft,846);
Chip(LibUI::cancel.x,LibUI::cancel.y,LibUI::cancel.w,LibUI::cancel.h,Local(TEXT("Abbrechen"))+TEXT("  ·  Esc"));
Chip(LibUI::save.x,LibUI::save.y,LibUI::save.w,LibUI::save.h,Local(TEXT("Speichern"))+TEXT("  ·  Enter"),true);
